#pragma once

#include "AstroController/ConsoleMIDI/DeviceMatcher.h"

#include <QByteArray>
#include <QString>

#include <cstdint>
#include <optional>
#include <vector>

namespace astro::devices::faderport
{

// Authentic PreSonus FaderPort v2 (FP2) Native Mode MIDI protocol constants.
inline constexpr uint8_t kStatusNoteOff = 0x80;
inline constexpr uint8_t kStatusNoteOn = 0x90;
inline constexpr uint8_t kStatusRedLed = 0x91;
inline constexpr uint8_t kStatusGreenLed = 0x92;
inline constexpr uint8_t kStatusBlueLed = 0x93;
inline constexpr uint8_t kStatusControlChange = 0xB0;
inline constexpr uint8_t kStatusPitchBend = 0xE0;

inline constexpr uint8_t kCcEncoderPrimary = 0x10;   // CC 16 (Native / MCU pan/param encoder)
inline constexpr uint8_t kCcEncoderAlternate = 0x3C; // CC 60 (alternate relative encoder)
inline constexpr uint8_t kNoteFootSwitch = 0x66;
inline constexpr uint8_t kNoteFaderTouch = 0x68;

inline constexpr uint8_t kLedOff = 0x00;
inline constexpr uint8_t kLedFlash = 0x01;
inline constexpr uint8_t kLedOn = 0x7F;

inline constexpr uint16_t kFaderMax14Bit = 16383;
inline constexpr uint16_t kFaderMax10Bit = 1023;

/// Physical buttons on the PreSonus FaderPort v2 keyed by their Native Mode MIDI Note ID.
/// 24 buttons are backlit (8 of which support RGB on MIDI channels 1..3), plus EncoderPush.
enum class FaderPortButton : uint8_t
{
    Arm = 0x00,
    Bypass = 0x03,
    Link = 0x05,
    Solo = 0x08,
    Mute = 0x10,
    EncoderPush = 0x20,
    Pan = 0x2A,
    Prev = 0x2E,
    Next = 0x2F,
    Channel = 0x36,
    Scroll = 0x38,
    Master = 0x3A,
    Click = 0x3B,
    Section = 0x3C,
    Marker = 0x3D,
    Shift = 0x46,
    Read = 0x4A,
    Write = 0x4B,
    Touch = 0x4D,
    Loop = 0x56,
    Rewind = 0x5B,
    FastForward = 0x5C,
    Stop = 0x5D,
    Play = 0x5E,
    Record = 0x5F
};

enum class FaderPortLedState : uint8_t
{
    Off = kLedOff,
    Flash = kLedFlash,
    On = kLedOn
};

struct FaderPortRgbColor
{
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;

    bool operator==(const FaderPortRgbColor& other) const = default;
};

struct FaderPortButtonInfo
{
    FaderPortButton button = FaderPortButton::Arm;
    QString id;
    QString label;
    uint8_t note = 0;
    bool hasLed = true;
    bool hasRgbLed = false;

    bool operator==(const FaderPortButtonInfo& other) const = default;
};

struct FaderPortDecodedEvent
{
    enum class Kind
    {
        Unknown,
        Button,
        FootSwitch,
        FaderTouch,
        FaderMove,
        EncoderTurn
    };

    Kind kind = Kind::Unknown;
    std::optional<FaderPortButton> button;
    QString controlId;
    bool pressed = false;
    double normalizedValue = 0.0;
    uint16_t raw14Bit = 0;
    int relativeDelta = 0;

    bool operator==(const FaderPortDecodedEvent& other) const = default;
};

/// Returns the complete static button catalog for the PreSonus FaderPort v2.
const std::vector<FaderPortButtonInfo>& buttonCatalog();

/// Looks up button metadata by enum, MIDI note ID, or canonical control ID ("button.<note>").
std::optional<FaderPortButtonInfo> buttonInfo(FaderPortButton button);
std::optional<FaderPortButton> buttonFromNote(uint8_t note);
std::optional<FaderPortButton> buttonFromId(const QString& id);

/// Canonical element identifier for a button (e.g. "button.8" for Solo).
QString buttonControlId(FaderPortButton button);

/// Decodes one complete 3-byte MIDI 1.0 message received from a FaderPort v2.
std::optional<FaderPortDecodedEvent> decodeMIDI(const QByteArray& bytes);

/// Encodes a monochrome/base LED state message on channel 0 (0x90, note, vel).
/// Returns an empty QByteArray if the button has no LED (e.g. EncoderPush).
QByteArray encodeLed(FaderPortButton button, bool on);
QByteArray encodeLed(FaderPortButton button, FaderPortLedState state);

/// Encodes Native Mode RGB LED messages on channels 1/2/3 (0x91/0x92/0x93 for R/G/B).
/// RGB values are clamped to 0..127. Returns an empty vector for non-RGB buttons.
std::vector<QByteArray> encodeRgbLed(FaderPortButton button, uint8_t r, uint8_t g, uint8_t b);

/// Encodes a 14-bit Pitch Bend motor fader target message on channel 0 (0xE0, lsb, msb).
/// Non-finite inputs return an empty QByteArray; finite values are clamped to [0.0, 1.0].
QByteArray encodeMotorFader(double normalized01);

/// Encodes a raw 14-bit motor fader target (0..16383) on channel 0.
QByteArray encodeMotorFaderRaw(uint16_t raw14Bit);

/// Decodes 14-bit Pitch Bend value from LSB and MSB data bytes.
uint16_t decodePitchBend(uint8_t lsb, uint8_t msb) noexcept;

/// Encodes a relative encoder turn message (CC 16, bit 6 = CCW, bits 0..5 = steps 1..63).
QByteArray encodeEncoderDelta(int delta);

/// Encodes a fader touch Note On/Off message (Note 0x68).
QByteArray encodeFaderTouch(bool touched);

/// Encodes a button press/release Note On message (channel 0, 0x7F/0x00).
QByteArray encodeButtonInput(FaderPortButton button, bool pressed);

/// Returns true iff bytes is a Pitch Bend message on channel 0 (motor fader command).
bool isMotorMessage(const QByteArray& bytes) noexcept;

/// Structured MIDI endpoint matching rule for PreSonus FaderPort v2 hardware.
astro::midi::DeviceMatchRule matchRule();

} // namespace astro::devices::faderport
