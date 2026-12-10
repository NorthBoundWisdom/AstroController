#include "AstroController/ConsoleMIDI/UniversalPackets.h"

#include <algorithm>

namespace astro::midi
{

uint32_t UniversalPackets::encodeChannelVoice(
    uint8_t statusNibble,
    uint8_t channel,
    uint8_t data1,
    uint8_t data2,
    uint8_t group) noexcept
{
    return (uint32_t{0x2U} << 28)
        | (uint32_t{static_cast<uint8_t>(group & 0x0FU)} << 24)
        | (uint32_t{static_cast<uint8_t>(statusNibble & 0x0FU)} << 20)
        | (uint32_t{static_cast<uint8_t>(channel & 0x0FU)} << 16)
        | (uint32_t{static_cast<uint8_t>(data1 & 0x7FU)} << 8)
        | uint32_t{static_cast<uint8_t>(data2 & 0x7FU)};
}

std::optional<ChannelVoiceMessage> UniversalPackets::decodeChannelVoice(uint32_t word) noexcept
{
    if (((word >> 28) & 0x0FU) != 0x02U)
    {
        return std::nullopt;
    }

    ChannelVoiceMessage message;
    message.statusNibble = static_cast<uint8_t>((word >> 20) & 0x0FU);
    message.channel = static_cast<uint8_t>((word >> 16) & 0x0FU);
    message.data1 = static_cast<uint8_t>((word >> 8) & 0x7FU);
    message.data2 = static_cast<uint8_t>(word & 0x7FU);
    return message;
}

int UniversalPackets::wordCountForMessageType(uint8_t messageType) noexcept
{
    switch (messageType & 0x0FU)
    {
    case 0x00:
    case 0x01:
    case 0x02:
    case 0x06:
    case 0x07:
        return 1;
    case 0x03:
    case 0x04:
    case 0x08:
    case 0x09:
    case 0x0A:
        return 2;
    case 0x0B:
    case 0x0C:
        return 3;
    case 0x05:
    case 0x0D:
    case 0x0E:
    case 0x0F:
        return 4;
    default:
        return 1;
    }
}

int UniversalPackets::wordCountForFirstWord(uint32_t word) noexcept
{
    return wordCountForMessageType(static_cast<uint8_t>((word >> 28) & 0x0FU));
}

std::optional<std::vector<uint32_t>> UniversalPackets::encodeSysEx7(
    const QByteArray& sysexMessage,
    uint8_t group)
{
    if (sysexMessage.size() < 2)
    {
        return std::nullopt;
    }

    const auto firstByte = static_cast<uint8_t>(sysexMessage.front());
    const auto lastByte = static_cast<uint8_t>(sysexMessage.back());
    if (firstByte != 0xF0U || lastByte != 0xF7U)
    {
        return std::nullopt;
    }

    const qsizetype payloadSize = sysexMessage.size() - 2;
    for (qsizetype i = 1; i <= payloadSize; ++i)
    {
        if (static_cast<uint8_t>(sysexMessage[i]) >= 0x80U)
        {
            return std::nullopt;
        }
    }

    const uint32_t groupBits = uint32_t{static_cast<uint8_t>(group & 0x0FU)} << 24;
    std::vector<uint32_t> words;

    if (payloadSize == 0)
    {
        words.push_back(0x30000000U | groupBits);
        words.push_back(0U);
        return words;
    }

    const qsizetype chunkCount = (payloadSize + 5) / 6;
    words.reserve(static_cast<std::size_t>(chunkCount) * 2U);

    for (qsizetype chunkIndex = 0; chunkIndex < chunkCount; ++chunkIndex)
    {
        const qsizetype offset = 1 + chunkIndex * 6;
        const qsizetype count = std::min<qsizetype>(6, payloadSize - chunkIndex * 6);

        uint32_t form = 0U;
        if (chunkCount == 1)
        {
            form = 0U; // Complete SysEx7 in one packet
        }
        else if (chunkIndex == 0)
        {
            form = 1U; // Start
        }
        else if (chunkIndex == chunkCount - 1)
        {
            form = 3U; // End
        }
        else
        {
            form = 2U; // Continue
        }

        uint32_t b[6] = {0U, 0U, 0U, 0U, 0U, 0U};
        for (qsizetype j = 0; j < count; ++j)
        {
            b[j] = static_cast<uint8_t>(sysexMessage[offset + j]);
        }

        const uint32_t word0 = 0x30000000U | groupBits | (form << 20)
            | (static_cast<uint32_t>(count) << 16) | (b[0] << 8) | b[1];
        const uint32_t word1 = (b[2] << 24) | (b[3] << 16) | (b[4] << 8) | b[5];
        words.push_back(word0);
        words.push_back(word1);
    }

    return words;
}

std::optional<std::vector<uint32_t>> UniversalPackets::encodeMessage(
    const QByteArray& midi1Message,
    uint8_t group)
{
    if (midi1Message.isEmpty())
    {
        return std::nullopt;
    }

    const auto status = static_cast<uint8_t>(midi1Message[0]);
    if (status == 0xF0U)
    {
        return encodeSysEx7(midi1Message, group);
    }

    if (status < 0x80U || status > 0xEFU)
    {
        return std::nullopt;
    }

    const qsizetype expectedLength = (status >= 0xC0U && status <= 0xDFU) ? 2 : 3;
    if (midi1Message.size() != expectedLength)
    {
        return std::nullopt;
    }

    for (qsizetype i = 1; i < expectedLength; ++i)
    {
        if (static_cast<uint8_t>(midi1Message[i]) >= 0x80U)
        {
            return std::nullopt;
        }
    }

    const auto data1 = static_cast<uint8_t>(midi1Message[1]);
    const auto data2 = (expectedLength == 3) ? static_cast<uint8_t>(midi1Message[2]) : uint8_t{0};
    const uint32_t word = encodeChannelVoice(
        static_cast<uint8_t>((status >> 4) & 0x0FU),
        static_cast<uint8_t>(status & 0x0FU),
        data1,
        data2,
        group);

    return std::vector<uint32_t>{word};
}

std::optional<QByteArray> UniversalPackets::decodeSysEx7(const std::vector<uint32_t>& words)
{
    if (words.empty() || (words.size() % 2U) != 0U)
    {
        return std::nullopt;
    }

    Reader reader;
    const auto messages = reader.feed(words);
    if (reader.droppedPacketCount() > 0 || messages.size() != 1U)
    {
        return std::nullopt;
    }

    const QByteArray& msg = messages.front();
    if (msg.size() < 2 || static_cast<uint8_t>(msg.front()) != 0xF0U
        || static_cast<uint8_t>(msg.back()) != 0xF7U)
    {
        return std::nullopt;
    }

    return msg;
}

void UniversalPackets::Reader::reset() noexcept
{
    skipWords_ = 0;
    pendingFirstWord_.reset();
    pendingSysEx_.reset();
    droppedPacketCount_ = 0;
}

std::vector<QByteArray> UniversalPackets::Reader::feed(const std::vector<uint32_t>& words)
{
    return feed(words.data(), words.size());
}

std::vector<QByteArray> UniversalPackets::Reader::feed(const uint32_t* words, std::size_t count)
{
    std::vector<QByteArray> messages;
    if (words == nullptr || count == 0U)
    {
        return messages;
    }

    for (std::size_t i = 0; i < count; ++i)
    {
        const uint32_t word = words[i];
        if (skipWords_ > 0)
        {
            --skipWords_;
            continue;
        }

        if (pendingFirstWord_.has_value())
        {
            const uint32_t first = *pendingFirstWord_;
            pendingFirstWord_.reset();
            if (auto completed = processSysEx7Packet(first, word); completed.has_value())
            {
                messages.push_back(std::move(*completed));
            }
            continue;
        }

        const auto messageType = static_cast<uint8_t>((word >> 28) & 0x0FU);
        switch (messageType)
        {
        case 0x02U:
        {
            const auto status = static_cast<uint8_t>((word >> 16) & 0xFFU);
            if (status < 0x80U || status > 0xEFU)
            {
                ++droppedPacketCount_;
                continue;
            }
            const auto data1 = static_cast<uint8_t>((word >> 8) & 0x7FU);
            const auto data2 = static_cast<uint8_t>(word & 0x7FU);
            QByteArray msg;
            msg.append(static_cast<char>(status));
            msg.append(static_cast<char>(data1));
            if (status < 0xC0U || status > 0xDFU)
            {
                msg.append(static_cast<char>(data2));
            }
            messages.push_back(std::move(msg));
            break;
        }
        case 0x03U:
            pendingFirstWord_ = word;
            break;
        default:
        {
            ++droppedPacketCount_;
            const int totalWords = wordCountForMessageType(messageType);
            skipWords_ = std::max(0, totalWords - 1);
            break;
        }
        }
    }

    return messages;
}

std::optional<QByteArray> UniversalPackets::Reader::processSysEx7Packet(
    uint32_t first,
    uint32_t second)
{
    const uint32_t form = (first >> 20) & 0x0FU;
    const int byteCount = static_cast<int>((first >> 16) & 0x0FU);

    if (byteCount > 6 || form > 3U)
    {
        ++droppedPacketCount_;
        pendingSysEx_.reset();
        return std::nullopt;
    }

    const uint8_t payload[6] = {
        static_cast<uint8_t>((first >> 8) & 0x7FU),
        static_cast<uint8_t>(first & 0x7FU),
        static_cast<uint8_t>((second >> 24) & 0x7FU),
        static_cast<uint8_t>((second >> 16) & 0x7FU),
        static_cast<uint8_t>((second >> 8) & 0x7FU),
        static_cast<uint8_t>(second & 0x7FU)
    };

    if (form <= 1U)
    {
        if (pendingSysEx_.has_value())
        {
            ++droppedPacketCount_;
        }
        QByteArray started;
        started.append(static_cast<char>(0xF0U));
        pendingSysEx_ = std::move(started);
    }

    if (!pendingSysEx_.has_value())
    {
        ++droppedPacketCount_;
        return std::nullopt;
    }

    QByteArray& buffer = *pendingSysEx_;
    for (int i = 0; i < byteCount; ++i)
    {
        buffer.append(static_cast<char>(payload[i]));
    }

    if (buffer.size() >= kMaximumSysExLength)
    {
        ++droppedPacketCount_;
        pendingSysEx_.reset();
        return std::nullopt;
    }

    if (form == 0U || form == 3U)
    {
        buffer.append(static_cast<char>(0xF7U));
        QByteArray finished = std::move(buffer);
        pendingSysEx_.reset();
        return finished;
    }

    return std::nullopt;
}

} // namespace astro::midi
