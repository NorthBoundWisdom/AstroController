#pragma once

#include "AstroController/ConsoleMIDI/DeviceMatcher.h"

#include <QByteArray>
#include <QString>

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace astro::devices::xtouch_one
{

// Authentic Behringer X-Touch One Mackie Control (MC) MIDI protocol constants.
inline constexpr uint8_t kStatusNoteOff = 0x80;
inline constexpr uint8_t kStatusNoteOn = 0x90;
inline constexpr uint8_t kStatusControlChange = 0xB0;
inline constexpr uint8_t kStatusChannelPressure = 0xD0;
inline constexpr uint8_t kStatusPitchBend = 0xE0;

inline constexpr uint8_t kCcEncoderTurn = 0x10;      // CC 16: V-Pot 1 relative turn (MCU)
inline constexpr uint8_t kCcEncoderRing = 0x30;      // CC 48: V-Pot 1 11-segment LED ring (MCU)
inline constexpr uint8_t kCcJogWheel = 0x3C;         // CC 60: Jog wheel relative turn (MCU)
inline constexpr uint8_t kCcSevenSegFirst = 0x40;    // CC 64: rightmost timecode digit (index 11)
inline constexpr uint8_t kCcSevenSegLast = 0x4B;     // CC 75: leftmost assignment digit (index 0)
inline constexpr uint8_t kNoteFaderTouch = 0x68;     // Note 104: capacitive fader touch (MCU ch 1)
inline constexpr uint8_t kNoteMasterFaderTouch = 0x70; // Note 112: master fader touch (MCU)

// Behringer X-Touch One native MIDI / MidiRel / CChg / CChgRel mode addresses (ch 1).
inline constexpr uint8_t kCcMidiFootSwitch = 64;     // CC 64: foot switch
inline constexpr uint8_t kCcMidiFader = 70;          // CC 70 (0x46): 7-bit motorized fader
inline constexpr uint8_t kCcMidiEncoder = 80;        // CC 80 (0x50): encoder abs/rel + ring LED
inline constexpr uint8_t kCcMidiJog = 88;            // CC 88 (0x58): jog wheel relative
inline constexpr uint8_t kCcMidiMeter = 90;          // CC 90 (0x5A): 8-segment LED meter
inline constexpr uint8_t kNoteMidiFaderTouch = 110;  // Note 110 (0x6E): capacitive fader touch
inline constexpr uint8_t kCcMidiFaderTouch = 110;    // CC 110 (0x6E): capacitive fader touch (CChg)

enum class XTouchOneProtocolMode
{
    Auto,
    Mcu,
    Midi,
    MidiRel,
    CChg,
    CChgRel
};

QString protocolModeToString(XTouchOneProtocolMode mode);

inline constexpr uint8_t kLedOff = 0x00;
inline constexpr uint8_t kLedFlash = 0x01;
inline constexpr uint8_t kLedOn = 0x7F;

inline constexpr uint16_t kFaderMax14Bit = 16383;
inline constexpr int kSevenSegDigitCount = 12;
inline constexpr int kLcdLineLength = 7;
inline constexpr uint8_t kLcdTopOffset = 0x00;
inline constexpr uint8_t kLcdBottomOffset = 0x38;
inline constexpr uint8_t kMaxEncoderRingPos = 11;
inline constexpr uint8_t kMaxMeterLevel = 8;

/// All 35 physical buttons on the Behringer X-Touch One in Mackie Control (MC) mode.
enum class XTouchOneButton : uint8_t
{
    Rec = 0x00,
    Solo = 0x08,
    Mute = 0x10,
    Select = 0x18,
    EncoderPush = 0x20,
    BankLeft = 0x2E,
    BankRight = 0x2F,
    ChannelLeft = 0x30,
    ChannelRight = 0x31,
    Master = 0x32,
    BpmTime = 0x35,
    F1 = 0x36,
    F2 = 0x37,
    F3 = 0x38,
    F4 = 0x39,
    F5 = 0x3A,
    F6 = 0x3B,
    Marker = 0x54,
    Nudge = 0x55,
    Cycle = 0x56,
    Drop = 0x57,
    Replace = 0x58,
    Click = 0x59,
    GlobalSolo = 0x5A,
    Rewind = 0x5B,
    FastForward = 0x5C,
    Stop = 0x5D,
    Play = 0x5E,
    Record = 0x5F,
    Up = 0x60,
    Down = 0x61,
    Left = 0x62,
    Right = 0x63,
    Zoom = 0x64,
    Scrub = 0x65
};

enum class XTouchOneLedState : uint8_t
{
    Off = kLedOff,
    Flash = kLedFlash,
    On = kLedOn
};

enum class XTouchOneRingMode : uint8_t
{
    SingleDot = 0,
    BoostCut = 1,
    Wrap = 2,
    Spread = 3
};

enum class XTouchOneLcdColor : uint8_t
{
    Black = 0,
    Red = 1,
    Green = 2,
    Yellow = 3,
    Blue = 4,
    Magenta = 5,
    Cyan = 6,
    White = 7
};

struct XTouchOneButtonInfo
{
    XTouchOneButton button = XTouchOneButton::Rec;
    QString id;
    QString label;
    uint8_t note = 0;
    bool hasLed = true;

    bool operator==(const XTouchOneButtonInfo& other) const = default;
};

struct XTouchOneDecodedEvent
{
    enum class Kind
    {
        Unknown,
        Button,
        FaderTouch,
        FaderMove,
        EncoderTurn,
        JogTurn,
        FootSwitch
    };

    Kind kind = Kind::Unknown;
    std::optional<XTouchOneButton> button;
    QString controlId;
    bool pressed = false;
    double normalizedValue = 0.0;
    uint16_t raw14Bit = 0;
    int relativeDelta = 0;
    bool isAbsoluteEncoder = false;

    bool operator==(const XTouchOneDecodedEvent& other) const = default;
};

/// Returns the complete static catalog of all 35 X-Touch One MC buttons.
const std::vector<XTouchOneButtonInfo>& buttonCatalog();

/// Lookup helpers by enum, MC note ID, MIDI/CC address (0..34), or canonical control ID ("button.<note>").
std::optional<XTouchOneButtonInfo> buttonInfo(XTouchOneButton button);
std::optional<XTouchOneButton> buttonFromNote(uint8_t note);
std::optional<XTouchOneButton> buttonFromMidiAddress(uint8_t address);
std::optional<uint8_t> midiAddressForButton(XTouchOneButton button);
std::optional<XTouchOneButton> buttonFromId(const QString& id);

/// Canonical element identifier for a button (e.g. "button.94" for Play).
QString buttonControlId(XTouchOneButton button);

/// Decodes one complete 3-byte MIDI 1.0 message received from an X-Touch One (MCU or native MIDI/CChg mode).
std::optional<XTouchOneDecodedEvent> decodeMIDI(
    const QByteArray& bytes,
    XTouchOneProtocolMode mode = XTouchOneProtocolMode::Auto);

/// Encodes a button LED feedback message on channel 0 (MCU Note On, or native MIDI/CChg mode).
QByteArray encodeLed(XTouchOneButton button, bool on);
QByteArray encodeLed(XTouchOneButton button, XTouchOneLedState state);
QByteArray encodeLedMidi(XTouchOneButton button, XTouchOneLedState state, bool ccMode = false);

/// Encodes the 11-segment V-Pot LED ring message (CC 48 / 0x30 MCU, or CC 80 MIDI/CChg).
/// Position is clamped to 0..11 (0 = off, 1..11 = LED segments).
QByteArray encodeEncoderRing(
    uint8_t position,
    XTouchOneRingMode mode = XTouchOneRingMode::SingleDot,
    bool centerLed = false);
QByteArray encodeEncoderRingMidi(uint8_t position);

/// Encodes one 7-segment digit (digitIndex 0 = leftmost CC 75 .. 11 = rightmost CC 64).
QByteArray encodeSevenSegDigit(int digitIndex, char ch, bool dot = false);

/// Encodes up to 12 characters across the 12-digit 7-segment display (CC 75..64).
std::vector<QByteArray> encodeSevenSeg(const QString& text);

/// Encodes one 7-character LCD scribble strip line SysEx (`F0 00 00 66 14 12 <offset> <7 ascii> F7`).
QByteArray encodeScribbleLine(bool bottomLine, const QString& text);

/// Encodes Behringer X-Touch MC LCD backlight color SysEx (`F0 00 00 66 14 72 <c0..c7> F7`).
QByteArray encodeScribbleColor(uint8_t colorIndex);

/// Encodes full 2-line x 7-char LCD scribble strip (top line, bottom line, backlight color SysEx).
std::vector<QByteArray> encodeScribbleStrip(
    const QString& topLine,
    const QString& bottomLine,
    uint8_t colorIndex = static_cast<uint8_t>(XTouchOneLcdColor::White));

/// Encodes the 8-segment LED meter via Channel Pressure (0xD0 MCU) or CC 90 (MIDI/CChg).
/// level is clamped to 0..8 and mapped monotonically to MCU meter range 0..12.
QByteArray encodeMeter(uint8_t level0to8, bool clip = false);
QByteArray encodeMeterMidi(uint8_t level0to8, bool clip = false);

/// Encodes a 14-bit Pitch Bend motor fader target message on channel 0 (0xE0, lsb, msb).
/// Non-finite inputs return an empty QByteArray; finite values are clamped to [0.0, 1.0].
QByteArray encodeMotorFader(double normalized01);

/// Encodes a 7-bit native MIDI-mode motor fader target message (CC 70 / 0xB0 0x46 0..127).
QByteArray encodeMotorFaderMidi(double normalized01);

/// Encodes a raw 14-bit motor fader target (0..16383) on channel 0.
QByteArray encodeMotorFaderRaw(uint16_t raw14Bit);

/// Decodes 14-bit Pitch Bend value from LSB and MSB data bytes.
uint16_t decodePitchBend(uint8_t lsb, uint8_t msb) noexcept;

/// Encodes relative encoder / jog wheel turns (CC 16 / CC 60).
QByteArray encodeEncoderDelta(int delta);
QByteArray encodeJogDelta(int delta);

/// Encodes fader touch (Note 0x68) and button press/release (Note On ch 0).
QByteArray encodeFaderTouch(bool touched);
QByteArray encodeButtonInput(XTouchOneButton button, bool pressed);

/// Returns true iff bytes is a motor fader command for the given protocol mode
/// (Pitch Bend in MCU mode; Pitch Bend or CC 70 in native MIDI/CChg modes).
bool isMotorMessage(
    const QByteArray& bytes,
    XTouchOneProtocolMode mode = XTouchOneProtocolMode::Mcu) noexcept;

/// Structured MIDI endpoint matching rule for Behringer X-Touch One hardware.
astro::midi::DeviceMatchRule matchRule();

} // namespace astro::devices::xtouch_one
