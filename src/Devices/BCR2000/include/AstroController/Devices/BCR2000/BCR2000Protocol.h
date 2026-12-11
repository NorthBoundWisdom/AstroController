#pragma once

#include "AstroController/ConsoleMIDI/DeviceMatcher.h"
#include "AstroController/SurfacePlugins/BusinessPlugins.h"

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QVector>

#include <array>
#include <cstdint>
#include <optional>

namespace astro::devices::bcr2000
{

// Behringer BCR2000 physical panel geometry and default deterministic MIDI map constants.
// Verified against devices/bcr2000/Sources/BCRSurfaceDomain/BCRLayout.swift & HardwareMap.swift.
inline constexpr int kEncoderGroupCount = 4;        // Groups 0..3 (panel labels 1..4)
inline constexpr int kTopEncoderPerGroupCount = 8;  // 8 push encoders per group
inline constexpr int kTopEncoderLogicalCount = 32;  // 4 groups * 8 push encoders
inline constexpr int kLowerEncoderRowCount = 3;     // 3 lower rows
inline constexpr int kLowerEncoderPerRowCount = 8;  // 8 encoders per row
inline constexpr int kLowerEncoderCount = 24;       // 3 rows * 8 lower encoders
inline constexpr int kVisibleEncoderCount = 32;     // 8 active top + 24 lower
inline constexpr int kTotalLogicalEncoderCount = 56; // 32 logical top + 24 lower
inline constexpr int kTopButtonRowCount = 2;        // 2 rows of 8 LED buttons
inline constexpr int kTopButtonPerRowCount = 8;
inline constexpr int kTopButtonCount = 16;          // 2 * 8 LED buttons
inline constexpr int kFunctionButtonCount = 4;      // 4 user/function buttons
inline constexpr int kButtonCount = 20;             // 16 top + 4 function buttons
inline constexpr int kSevenSegmentDigits = 4;       // 4-digit 7-segment display
inline constexpr int kRingLedCount = 15;            // 15 LEDs per encoder ring
inline constexpr uint8_t kButtonLedThreshold = 64;  // Firmware 1.10: >= 64 lit, < 64 dark

// Default deterministic CC map (matching HardwareMap::mockPreset() panel order, channel 0):
inline constexpr uint8_t kTopEncoderCCBase = 1;       // CC 1..32 (4 groups x 8)
inline constexpr uint8_t kTopEncoderPushCCBase = 33;  // CC 33..64 (4 groups x 8)
inline constexpr uint8_t kTopButtonCCBase = 65;       // CC 65..80 (2 rows x 8)
inline constexpr uint8_t kLowerEncoderCCBase = 81;    // CC 81..104 (3 rows x 8)
inline constexpr uint8_t kFunctionButtonCCBase = 105; // CC 105..108 (4 user buttons)

// Behringer BCR2000 SysEx identification bytes: F0 00 20 32 <devId> 15 <cmd> ... F7
inline constexpr uint8_t kSysExManufacturer0 = 0x00;
inline constexpr uint8_t kSysExManufacturer1 = 0x20;
inline constexpr uint8_t kSysExManufacturer2 = 0x32;
inline constexpr uint8_t kSysExModelBCR2000 = 0x15;
inline constexpr uint8_t kSysExCommandBCL = 0x20;

enum class Section
{
    PushEncoder,
    PushEncoderButton,
    Button,
    Encoder,
    UserButton
};

enum class LedRingMode : uint8_t
{
    Single = 0,
    Pan = 1,
    Fan = 2,
    Spread = 3,
    Trim = 4,
    Off = 5
};

QString ledRingModeToString(LedRingMode mode);
std::optional<LedRingMode> ledRingModeFromString(QStringView text);

/// Decision D5: BCR2000 7-state Agent LED mapping verified against BCRIndicatorPresentation.swift:
/// - IndicatorSemantic::Idle      (AgentRunState::Idle)            -> 0
/// - IndicatorSemantic::Queued    (AgentRunState::Paused)          -> 40
/// - IndicatorSemantic::Active    (AgentRunState::Running)         -> 127
/// - IndicatorSemantic::Attention (AgentRunState::WaitingApproval) -> 96
/// - IndicatorSemantic::Done      (AgentRunState::Completed)       -> 72
/// - IndicatorSemantic::Stopped   (AgentRunState::Offline)         -> 20
/// - IndicatorSemantic::Fault     (AgentRunState::Failed)          -> 8
uint8_t agentIndicatorValue(astro::plugins::IndicatorSemantic semantic) noexcept;
uint8_t agentIndicatorValue(astro::plugins::AgentRunState state) noexcept;

/// Firmware 1.10 button LED threshold (>= 64 is lit, < 64 is dark).
bool isButtonLedLit(uint8_t value) noexcept;

/// Computes the 4 physical seven-segment bitmasks (bits 0..6 = a..g) for display text.
std::array<uint8_t, kSevenSegmentDigits> sevenSegmentMasks(const QString& text) noexcept;

struct DecodedInput
{
    Section section = Section::Button;
    int groupOrRow = 1; // 1..4 for top push encoders, 1..2 for top buttons, 1..3 for lower encoders, 1 for user buttons
    int index = 1;      // 1..8 (or 1..4 for user buttons)
    uint8_t channel = 0;
    uint8_t controller = 0;
    uint8_t value = 0;
    bool isNote = false;
    std::optional<bool> isPressed;
    bool isPulse = false;

    bool isContinuous() const noexcept;
    QString controlId() const;

    bool operator==(const DecodedInput& other) const = default;
};

struct BCLEasyParBinding
{
    QString messageType; // "CC", "NRPN", "NOTE"
    int channel = 1;     // 1..16
    int number = 0;      // 0..127 (or 0..16383 for NRPN)
    int value1 = 0;
    std::optional<int> value2;
    QString mode;
    int line = 0;

    bool operator==(const BCLEasyParBinding& other) const = default;
};

struct BCLElement
{
    enum class Kind
    {
        Encoder,
        Button
    };

    Kind kind = Kind::Encoder;
    int number = 0; // Encoder 1..56, Button 1..64
    int line = 0;
    std::optional<BCLEasyParBinding> easypar;
    std::optional<LedRingMode> ringMode;
    QString rawMode;
    std::optional<int> defaultValue;
    bool hasUnsupportedEasypar = false;
    bool hasCustomTx = false;

    bool operator==(const BCLElement& other) const = default;
};

struct BCLPreset
{
    bool valid = false;
    QString revision;
    QString name;
    int encoderGroups = kEncoderGroupCount;
    QVector<BCLElement> elements;
    QStringList errors;
    QStringList warnings;

    int encoderCount() const noexcept;
    int buttonCount() const noexcept;
    bool hasDuplicateAddresses() const;
    QString alignmentPreview() const;

    bool operator==(const BCLPreset& other) const = default;
};

enum class ButtonPressMode
{
    Momentary,
    Pulse,
};

struct BCR2000HardwareMapEntry
{
    Section section = Section::Button;
    int groupOrRow = 1; // 1..4 top encoders, 1..2 top buttons, 1..3 lower encoders, 1 user buttons
    int index = 1;      // 1..8 (or 1..4 for user buttons)
    bool isNote = false;
    uint8_t channel = 0; // 0..15
    uint8_t number = 0;  // 0..127
    std::optional<LedRingMode> ringMode;
    ButtonPressMode pressMode = ButtonPressMode::Momentary;

    bool operator==(const BCR2000HardwareMapEntry& other) const = default;
};

struct BCR2000HardwareMap
{
    int version = 7;
    QString name;
    QVector<BCR2000HardwareMapEntry> entries;

    /// Deterministic mock preset map (CC 1..108 on a single channel).
    static BCR2000HardwareMap mockDefault(uint8_t channel = 0);

    /// Authentic Behringer BCR2000 factory Preset 1 map (matching devices/bcr2000/presets/p1-golden/hardware-map.json).
    static BCR2000HardwareMap factoryP1Default();

    /// Loads a hardware-map.json document (version 1..7).
    static std::optional<BCR2000HardwareMap> fromHardwareMapJson(const QByteArray& jsonBytes);

    /// Builds a hardware map from a parsed BCLPreset (.easypar CC / NOTE entries).
    static std::optional<BCR2000HardwareMap> fromBCLPreset(const BCLPreset& preset);

    std::optional<BCR2000HardwareMapEntry> findByMidi(
        bool isNote,
        uint8_t channel,
        uint8_t number) const noexcept;

    std::optional<BCR2000HardwareMapEntry> findByControl(
        Section section,
        int groupOrRow,
        int index) const noexcept;

    bool isEmpty() const noexcept { return entries.isEmpty(); }

    bool operator==(const BCR2000HardwareMap& other) const = default;
};

/// Parses a BCR2000 BCL preset text block ($rev, $preset, $encoder, $button, $end) cleanly
/// without throwing. Populates errors/warnings and alignmentPreview() diagnostics.
BCLPreset parseBCLPreset(const QString& text) noexcept;

/// Decodes a single complete MIDI 1.0 message using the deterministic mock BCR2000 CC map.
std::optional<DecodedInput> decodeMIDI(const QByteArray& midiBytes, uint8_t expectedChannel = 0);

/// Decodes a single complete MIDI 1.0 message (CC or Note On/Off, any channel 0..15) using map.
std::optional<DecodedInput> decodeMIDI(
    const QByteArray& midiBytes,
    const BCR2000HardwareMap& map);

/// Encodes a control value/LED message according to the supplied hardware map.
QByteArray encodeMappedControl(
    Section section,
    int groupOrRow,
    int index,
    uint8_t value,
    const BCR2000HardwareMap& map);

/// Encodes an encoder LED ring value (logicalEncoderIndex 1..56: 1..32 top push encoders,
/// 33..56 lower encoders) as a 3-byte CC message. Returns empty on invalid arguments.
QByteArray encodeEncoderValue(
    int logicalEncoderIndex,
    uint8_t value,
    uint8_t channel = 0);

/// Encodes a button LED feedback message (buttonIndex 1..20: 1..16 top buttons, 17..20 function
/// buttons) as a 3-byte CC message. Returns empty on invalid arguments.
QByteArray encodeButtonLed(
    int buttonIndex,
    uint8_t value,
    uint8_t channel = 0);

QByteArray encodeButtonLed(
    int buttonIndex,
    bool lit,
    uint8_t channel = 0);

/// Encodes up to 4 characters for the BCR2000 4-digit 7-segment display into a valid Behringer
/// BCR2000 SysEx frame (F0 00 20 32 <deviceId> 15 20 00 00 ... F7).
QByteArray encodeDisplayText(const QString& text, uint8_t deviceId = 0);

/// Structured hardware endpoint matching rule for Behringer BCR2000.
astro::midi::DeviceMatchRule matchRule();

} // namespace astro::devices::bcr2000
