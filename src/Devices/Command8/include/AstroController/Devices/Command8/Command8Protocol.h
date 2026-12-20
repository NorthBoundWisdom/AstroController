#pragma once

#include "AstroController/ConsoleMIDI/DeviceMatcher.h"

#include <QByteArray>
#include <QString>

#include <cstdint>
#include <optional>
#include <vector>

namespace astro::devices::command8
{

// Authentic Digidesign / Avid Command|8 Native Mode MIDI protocol constants (USB cable 0 = Port 1).
inline constexpr int kStripCount = 8;
inline constexpr int kLcdRowCount = 2;
inline constexpr int kLcdCellChars = 7;
inline constexpr int kEncoderRingLedCount = 11;
inline constexpr int kMaxMeterLevel = 6;

inline constexpr uint8_t kStatusNoteOn = 0x90;
inline constexpr uint8_t kStatusControlChange = 0xB0;
inline constexpr uint8_t kStatusSysExStart = 0xF0;
inline constexpr uint8_t kStatusSysExEnd = 0xF7;

// Single-byte Digidesign SysEx manufacturer ID (0x13) and Command|8 device ID (0x01).
inline constexpr uint8_t kSysExManufacturerDigidesign = 0x13;
inline constexpr uint8_t kSysExDeviceCommand8 = 0x01;
inline constexpr uint8_t kSysExCommandRing = 0x00;
inline constexpr uint8_t kSysExCommandLcd = 0x40;

// Online handshake / keepalive heartbeat (`90 00 7F`, hardware-verified on Command8 Port 1).
inline constexpr uint8_t kHeartbeatNote = 0x00;
inline constexpr uint8_t kHeartbeatVelocity = 0x7F;

// Strip note addresses on MIDI channel 1 (`90 note (0x40|strip)` = on/pressed, `90 note strip` =
// off/released).
inline constexpr uint8_t kNoteStripSelect = 0x00;
inline constexpr uint8_t kNoteStripSelectGreenLed = 0x01; // Output-only green LED above Select
inline constexpr uint8_t kNoteStripSolo = 0x02;
inline constexpr uint8_t kNoteStripMute = 0x03;
inline constexpr uint8_t kNoteStripRecArmLed = 0x04; // Output-only red record-arm LED
inline constexpr uint8_t kNoteStripFaderTouch = 0x05;

// Global bank sub-IDs ("columns" in velocity bits 0..5; bit 6 = pressed/lit).
inline constexpr uint8_t kSubIdBank10 = 10;
inline constexpr uint8_t kSubIdBank11 = 11;
inline constexpr uint8_t kSubIdBank12 = 12;
inline constexpr uint8_t kSubIdBank13 = 13;
inline constexpr uint8_t kSubIdBank14 = 14;
inline constexpr uint8_t kSubIdFootSwitch = 16;

inline constexpr uint8_t kVelocityActiveBit = 0x40;
inline constexpr uint8_t kVelocitySubIdMask = 0x3F;

// Motorized fader 10-bit resolution (CC 0x00..0x3F on channel 1).
inline constexpr uint16_t kFaderMax10Bit = 1023;
inline constexpr uint8_t kMaxFaderCc = 0x3F;

// Endless rotary encoders (relative CC 0x40..0x47 on channel 1; 0x41 = +1 CW, 0x3F = -1 CCW).
inline constexpr uint8_t kCcEncoderBase = 0x40;
inline constexpr uint8_t kEncoderCenterByte = 0x40;

// Meter output (`90 (0x40 | mask) strip`, strip 0..7).
inline constexpr uint8_t kMeterNoteFlag = 0x40;

// LCD cell base offsets (top row 0x00..0x07, bottom row 0x10..0x17).
inline constexpr uint8_t kLcdTopRowBase = 0x00;
inline constexpr uint8_t kLcdBottomRowBase = 0x10;

// Encoder 11-LED ring bitmask bounds (bit 0 = leftmost, bit 5 = center 0x020, bit 10 = rightmost).
inline constexpr uint16_t kEncoderRingMaskMax = 0x07FF;
inline constexpr uint16_t kEncoderRingCenterBit = 0x0020;

enum class Command8ButtonSection
{
    Strip,
    Mode,
    Display,
    Utility,
    Navigation,
    Transport
};

enum class Command8RingMode
{
    Off,
    Dot,
    Fill,
    Pan,
    Spread
};

struct Command8ButtonInfo
{
    QString id;
    QString label;
    uint8_t note = 0;
    uint8_t subId = 0;
    Command8ButtonSection section = Command8ButtonSection::Mode;
    int stripIndex = -1; // 0..7 for strip buttons, -1 for global buttons
    bool hasLed = true;
    QString accentHex;

    bool operator==(const Command8ButtonInfo& other) const = default;
};

struct Command8DecodedEvent
{
    enum class Kind
    {
        Unknown,
        Heartbeat,
        Button,
        FootSwitch,
        FaderTouch,
        FaderMove,
        EncoderTurn
    };

    Kind kind = Kind::Unknown;
    QString controlId;
    int stripIndex = -1; // 0..7 for strip-scoped events, -1 otherwise
    uint8_t note = 0;
    uint8_t subId = 0;
    bool pressed = false;
    double normalizedValue = 0.0;
    uint16_t raw10Bit = 0;
    int relativeDelta = 0;

    bool operator==(const Command8DecodedEvent& other) const = default;
};

/// Returns the complete static physical button catalog (24 strip + 57 global = 81 buttons).
const std::vector<Command8ButtonInfo>& buttonCatalog();

/// Looks up button metadata by canonical ID (e.g. "strip.1.select", "transport.play") or (note,
/// subId).
std::optional<Command8ButtonInfo> buttonInfoById(const QString& id);
std::optional<Command8ButtonInfo> buttonInfoByMatrix(uint8_t note, uint8_t subId);

/// Canonical control ID helpers (1-based strip numbering 1..8).
QString faderControlId(int stripIndex);
QString faderTouchControlId(int stripIndex);
QString encoderControlId(int stripIndex);
QString stripSelectControlId(int stripIndex);
QString stripSoloControlId(int stripIndex);
QString stripMuteControlId(int stripIndex);
QString stripSelectGreenLedId(int stripIndex);
QString stripRecArmLedId(int stripIndex);
QString meterControlId(int stripIndex);
QString encoderRingControlId(int stripIndex);
QString lcdCellControlId(int row, int stripIndex);

/// Parses a 1-based strip index from prefixed IDs like "fader.3" -> 2 (0-based).
std::optional<int> parseStripIndexFromId(const QString& controlId, const QString& prefix);

/// Decodes one complete MIDI 1.0 message received from a Command|8 on Port 1 (channel 1).
std::optional<Command8DecodedEvent> decodeMIDI(const QByteArray& bytes);

/// Encodes the online handshake / keepalive heartbeat (`90 00 7F`).
QByteArray encodeHeartbeat();

/// Returns true iff `bytes` is the exact `90 00 7F` Command|8 heartbeat/online message.
bool isHeartbeatMessage(const QByteArray& bytes) noexcept;

/// Encodes a 10-bit motorized fader position (0..1023) for strip 0..7 (`B0 ((p&7)<<3)|strip,
/// p>>3`).
QByteArray encodeMotorFaderRaw(int stripIndex, uint16_t raw10Bit);
QByteArray encodeMotorFader(int stripIndex, double normalized01);

/// Decodes 10-bit fader position and strip index (0..7) from `B0 cc vv` (`cc <= 0x3F`).
uint16_t decodeFader10Bit(uint8_t cc, uint8_t value) noexcept;

/// Encodes capacitive fader touch (`90 05 (0x40|strip)` / `90 05 strip`).
QByteArray encodeFaderTouch(int stripIndex, bool touched);

/// Encodes relative encoder movement (`B0 (0x40+strip) (0x40+delta)`).
QByteArray encodeEncoderDelta(int stripIndex, int delta);

/// Encodes physical button press/release or LED on/off (`90 note (0x40|subId)` / `90 note subId`).
QByteArray encodeButtonMatrix(uint8_t note, uint8_t subId, bool active);
QByteArray encodeButtonInput(const QString& buttonId, bool pressed);
QByteArray encodeButtonLed(const QString& buttonId, bool on);

/// Encodes output-only strip status LEDs (note 1 green Select LED, note 4 red Rec-Arm LED).
QByteArray encodeStripSelectGreenLed(int stripIndex, bool on);
QByteArray encodeStripRecArmLed(int stripIndex, bool on);

/// Encodes strip level meter (`90 (0x40|mask) strip`, level 0..6 where 0 clears).
QByteArray encodeMeter(int stripIndex, uint8_t level0to6);
QByteArray encodeMeterMask(int stripIndex, uint8_t bitmask6);

/// Computes an 11-LED ring bitmask (bits 0..10) for a normalized value in [0.0, 1.0].
uint16_t ringBitmaskForValue(double normalized01, Command8RingMode mode) noexcept;

/// Encodes 11-LED encoder ring SysEx (`F0 13 01 00 aa ll F7`).
QByteArray encodeEncoderRingMask(int stripIndex, uint16_t ledMask11Bit);
QByteArray encodeEncoderRing(int stripIndex, double normalized01, Command8RingMode mode);

/// Normalizes a string to exactly 7 printable ASCII characters (padded/truncated).
QString formatLcdCellText(const QString& text);

/// Encodes one 7-character LCD scribble-strip cell (`F0 13 01 40 cell 7F 00 c1..c7 F7`).
/// `row` is 0 (top, cells 0x00..0x07) or 1 (bottom, cells 0x10..0x17); `stripIndex` is 0..7.
QByteArray encodeLcdCell(int row, int stripIndex, const QString& text);

/// Returns true iff `bytes` can move a motorized fader on Command|8 (`B0 00..3F vv`),
/// or is a Pitch Bend (`E0`) / Program Change (`C0`) motor command (defense-in-depth).
bool isMotorMessage(const QByteArray& bytes) noexcept;

/// Returns true iff `bytes` is a safe non-motor Command|8 display/heartbeat message.
bool isSafeDisplayMessage(const QByteArray& bytes) noexcept;

/// Structured MIDI endpoint matching rule for Digidesign/Avid Command|8 Port 1 (excludes DIN Port
/// 2/3).
astro::midi::DeviceMatchRule matchRule();

/// Verify USB identity independently of the name-based discovery rule.
bool physicalControlPort(const astro::midi::MIDIEndpointInfo& endpoint);

} // namespace astro::devices::command8
