#include "AstroController/ConsoleCapture/MIDIFramer.h"

namespace astro::capture
{

MIDIFramer::MIDIFramer(bool emitRealtime) noexcept
    : emitRealtime_(emitRealtime)
{
}

void MIDIFramer::reset() noexcept
{
    pending_.clear();
    expectedLength_ = 0;
    runningStatus_.reset();
    discardedByteCount_ = 0;
    realtimeByteCount_ = 0;
}

std::vector<QByteArray> MIDIFramer::feed(const QByteArray& bytes)
{
    return feed(
        reinterpret_cast<const uint8_t*>(bytes.constData()),
        static_cast<std::size_t>(bytes.size()));
}

std::vector<QByteArray> MIDIFramer::feed(const uint8_t* data, std::size_t size)
{
    std::vector<QByteArray> messages;
    if (data == nullptr || size == 0U)
    {
        return messages;
    }

    for (std::size_t i = 0; i < size; ++i)
    {
        const uint8_t byte = data[i];

        // System Real-Time messages (0xF8..0xFF) are 1-byte and may interleave anywhere
        // without altering running status or any in-flight message / SysEx.
        if (byte >= 0xF8U)
        {
            ++realtimeByteCount_;
            if (emitRealtime_)
            {
                QByteArray rt(1, static_cast<char>(byte));
                messages.push_back(std::move(rt));
            }
            continue;
        }

        if (byte >= 0x80U)
        {
            if (byte == 0xF7U && !pending_.isEmpty() && static_cast<uint8_t>(pending_[0]) == 0xF0U)
            {
                pending_.append(static_cast<char>(byte));
                messages.push_back(std::move(pending_));
                pending_.clear();
                expectedLength_ = 0;
            }
            else
            {
                beginStatus(byte, messages);
            }
            continue;
        }

        // Data byte (0x00..0x7F)
        if (!pending_.isEmpty() && static_cast<uint8_t>(pending_[0]) == 0xF0U)
        {
            pending_.append(static_cast<char>(byte));
            if (pending_.size() >= kMaximumSysExLength)
            {
                discardPending();
            }
            continue;
        }

        if (pending_.isEmpty())
        {
            if (!runningStatus_.has_value())
            {
                ++discardedByteCount_;
                continue;
            }
            pending_.append(static_cast<char>(*runningStatus_));
        }

        pending_.append(static_cast<char>(byte));
        if (pending_.size() == expectedLength_)
        {
            messages.push_back(std::move(pending_));
            pending_.clear();
        }
    }

    return messages;
}

void MIDIFramer::beginStatus(uint8_t status, std::vector<QByteArray>& outMessages)
{
    discardPending();

    if (status < 0xF0U)
    {
        runningStatus_ = status;
    }
    else
    {
        runningStatus_.reset();
    }

    if (status == 0xF6U)
    {
        // Tune Request (1-byte system common message)
        expectedLength_ = 0;
        QByteArray tuneReq(1, static_cast<char>(status));
        outMessages.push_back(std::move(tuneReq));
        return;
    }

    if ((status >= 0xC0U && status <= 0xDFU) || status == 0xF1U || status == 0xF3U)
    {
        expectedLength_ = 2;
        pending_.append(static_cast<char>(status));
        return;
    }

    if (status == 0xF0U)
    {
        expectedLength_ = 0;
        pending_.append(static_cast<char>(status));
        return;
    }

    if (status == 0xF4U || status == 0xF5U || status == 0xF7U)
    {
        // Undefined system common or stray EOX
        expectedLength_ = 0;
        ++discardedByteCount_;
        return;
    }

    // 3-byte channel voice (0x80..0xBF, 0xE0..0xEF) and Song Position Pointer (0xF2)
    expectedLength_ = 3;
    pending_.append(static_cast<char>(status));
}

void MIDIFramer::discardPending() noexcept
{
    discardedByteCount_ += static_cast<int>(pending_.size());
    pending_.clear();
}

} // namespace astro::capture
