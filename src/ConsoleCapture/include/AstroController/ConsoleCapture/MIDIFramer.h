#pragma once

#include <QByteArray>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace astro::capture
{

/// Splits a raw MIDI 1.0 byte stream into complete messages.
/// Supports running status, 1/2/3-byte channel & system messages, SysEx (0xF0..0xF7),
/// interleaved realtime bytes (0xF8..0xFF), and recovery from malformed/aborted SysEx.
class MIDIFramer
{
public:
    static constexpr int kMaximumSysExLength = 256;

    explicit MIDIFramer(bool emitRealtime = false) noexcept;

    std::vector<QByteArray> feed(const QByteArray& bytes);
    std::vector<QByteArray> feed(const uint8_t* data, std::size_t size);

    /// Resets partial message state, running status, and counters.
    void reset() noexcept;

    bool emitRealtime() const noexcept { return emitRealtime_; }
    int discardedByteCount() const noexcept { return discardedByteCount_; }
    int pendingByteCount() const noexcept { return static_cast<int>(pending_.size()); }
    int realtimeByteCount() const noexcept { return realtimeByteCount_; }

private:
    void beginStatus(uint8_t status, std::vector<QByteArray>& outMessages);
    void discardPending() noexcept;

    bool emitRealtime_ = false;
    QByteArray pending_;
    int expectedLength_ = 0;
    std::optional<uint8_t> runningStatus_;
    int discardedByteCount_ = 0;
    int realtimeByteCount_ = 0;
};

} // namespace astro::capture
