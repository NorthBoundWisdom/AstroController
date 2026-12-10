#pragma once

#include <QByteArray>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace astro::midi
{

struct ChannelVoiceMessage
{
    uint8_t statusNibble = 0;
    uint8_t channel = 0;
    uint8_t data1 = 0;
    uint8_t data2 = 0;

    bool operator==(const ChannelVoiceMessage& other) const = default;
};

/// Pure MIDI 1.0 <-> Universal MIDI Packet (UMP) conversion and streaming reassembly.
class UniversalPackets
{
public:
    static constexpr int kMaximumSysExLength = 256;

    /// Encodes a MIDI 1.0 channel-voice Universal MIDI Packet word (message type 0x2).
    static uint32_t encodeChannelVoice(
        uint8_t statusNibble,
        uint8_t channel,
        uint8_t data1,
        uint8_t data2,
        uint8_t group = 0) noexcept;

    /// Decodes a MIDI 1.0 channel-voice Universal MIDI Packet word (message type 0x2).
    static std::optional<ChannelVoiceMessage> decodeChannelVoice(uint32_t word) noexcept;

    /// Number of 32-bit words occupied by a UMP packet with the given 4-bit message type (0x0..0xF).
    static int wordCountForMessageType(uint8_t messageType) noexcept;

    /// Number of 32-bit words occupied by a UMP packet starting with `word`.
    static int wordCountForFirstWord(uint32_t word) noexcept;

    /// Encodes one complete MIDI 1.0 channel voice or SysEx (0xF0..0xF7) message into UMP words.
    static std::optional<std::vector<uint32_t>> encodeMessage(
        const QByteArray& midi1Message,
        uint8_t group = 0);

    /// Encodes a complete MIDI 1.0 SysEx message (0xF0 ... 0xF7) into 6-byte UMP SysEx7 packets.
    static std::optional<std::vector<uint32_t>> encodeSysEx7(
        const QByteArray& sysexMessage,
        uint8_t group = 0);

    /// Reassembles a single complete MIDI 1.0 SysEx message from UMP SysEx7 words.
    static std::optional<QByteArray> decodeSysEx7(const std::vector<uint32_t>& words);

    /// Stateful streaming reassembler from 32-bit UMP words to MIDI 1.0 byte messages.
    class Reader
    {
    public:
        Reader() = default;

        std::vector<QByteArray> feed(const std::vector<uint32_t>& words);
        std::vector<QByteArray> feed(const uint32_t* words, std::size_t count);

        int droppedPacketCount() const noexcept { return droppedPacketCount_; }
        void reset() noexcept;

    private:
        std::optional<QByteArray> processSysEx7Packet(uint32_t first, uint32_t second);

        int skipWords_ = 0;
        std::optional<uint32_t> pendingFirstWord_;
        std::optional<QByteArray> pendingSysEx_;
        int droppedPacketCount_ = 0;
    };
};

} // namespace astro::midi
