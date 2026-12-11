#pragma once

#include "AstroController/ConsoleMIDI/DeviceMatcher.h"

#include <QByteArray>
#include <QString>

#include <cstdint>
#include <optional>

namespace astro::devices::xtouch_compact
{

// Behringer X-Touch Compact Factory Standard MIDI Mode constants (TX & RX).
// Verified against devices/xtouch-compact/Sources/XTouchCompactCore/FactoryStandardMap.swift.
inline constexpr int kFaderCount = 9;
inline constexpr int kEncoderCount = 16;
inline constexpr int kButtonCount = 39;
inline constexpr int kTransportButtonFirst = 34;
inline constexpr int kTransportButtonLast = 39;
inline constexpr int kRingSegmentCount = 13;

// TX (Hardware -> Host) Factory Standard Mode addresses
inline constexpr uint8_t kLayerAFaderCCBase = 1;       // CC 1..9
inline constexpr uint8_t kLayerBFaderCCBase = 28;      // CC 28..36
inline constexpr uint8_t kLayerAFaderTouchCCBase = 101; // CC 101..109
inline constexpr uint8_t kLayerBFaderTouchCCBase = 111; // CC 111..119
inline constexpr uint8_t kLayerAEncoderCCBase = 10;    // CC 10..25
inline constexpr uint8_t kLayerBEncoderCCBase = 37;    // CC 37..52
inline constexpr uint8_t kLayerAExpressionCC = 26;
inline constexpr uint8_t kLayerAFootswitchCC = 27;
inline constexpr uint8_t kLayerBExpressionCC = 63;
inline constexpr uint8_t kLayerBFootswitchCC = 64;
inline constexpr uint8_t kLayerAEncoderPushNoteBase = 0;  // Note 0..15
inline constexpr uint8_t kLayerBEncoderPushNoteBase = 55; // Note 55..70
inline constexpr uint8_t kLayerAButtonNoteBase = 16;      // Note 16..54
inline constexpr uint8_t kLayerBButtonNoteBase = 71;      // Note 71..109

// RX (Host -> Hardware) Factory Standard Mode addresses
// Note: Motor feedback is ALWAYS CC 1..9 on the global receive channel regardless of layer.
// CC 26..41 on RX are encoder ring values (NOT Layer B faders).
inline constexpr uint8_t kRxMotorFaderCCBase = 1;       // CC 1..9
inline constexpr uint8_t kRxEncoderRingStyleCCBase = 10; // CC 10..25
inline constexpr uint8_t kRxEncoderRingValueCCBase = 26; // CC 26..41
inline constexpr uint8_t kRxButtonLedNoteBase = 0;       // Note On 0..38
inline constexpr uint8_t kRxModeSwitchCC = 127;          // MC/Standard mode switch
inline constexpr uint8_t kLayerAProgramChange = 0;
inline constexpr uint8_t kLayerBProgramChange = 1;

/// Physical layer identity. INVARIANT: Unknown remains Unknown until confirmed by observation.
enum class Layer
{
    Unknown,
    LayerA,
    LayerB
};

QString layerToString(Layer layer);

enum class ControlKind
{
    Fader,
    FaderTouch,
    Encoder,
    EncoderPush,
    Button,
    Expression,
    Footswitch
};

enum class ButtonLight : uint8_t
{
    Off = 0,
    On = 1,
    Blink = 2
};

/// Manual vs Firmware 1.14 observed LED velocities (differ by 1 for On/Blink).
enum class ButtonLightProtocol
{
    Manual,     // Off = 0, On = 1, Blink = 2
    Observed114 // Off = 0, On = 2, Blink = 3
};

QString buttonLightProtocolToString(ButtonLightProtocol protocol);
uint8_t buttonLightVelocity(
    ButtonLight light,
    ButtonLightProtocol protocol = ButtonLightProtocol::Manual) noexcept;
std::optional<ButtonLight> buttonLightFromVelocity(
    uint8_t velocity,
    ButtonLightProtocol protocol = ButtonLightProtocol::Manual) noexcept;

enum class RingStyle : uint8_t
{
    Single = 0,
    Pan = 1,
    Fan = 2,
    Spread = 3,
    Trim = 4
};

struct RingDisplay
{
    enum class Mode
    {
        Off,
        Position,
        BlinkingPosition,
        AllOn,
        AllBlinking
    };

    Mode mode = Mode::Off;
    int segment = 1; // 1..13 when mode is Position or BlinkingPosition

    static RingDisplay off() noexcept;
    static RingDisplay position(int segment) noexcept;
    static RingDisplay blinkingPosition(int segment) noexcept;
    static RingDisplay allOn() noexcept;
    static RingDisplay allBlinking() noexcept;

    std::optional<uint8_t> encodedValue() const noexcept;
    static std::optional<RingDisplay> fromEncodedValue(uint8_t value) noexcept;
    static int ringSegmentForValue(uint8_t value) noexcept;

    bool operator==(const RingDisplay& other) const = default;
};

struct DecodedInput
{
    ControlKind kind = ControlKind::Button;
    int index = 0; // 1-based physical index (1..9 faders, 1..16 encoders, 1..39 buttons, 1 pedals)
    Layer layer = Layer::Unknown;
    uint8_t value = 0;
    std::optional<bool> isPressed;

    QString controlId() const;
    QString neutralElementId() const;

    bool operator==(const DecodedInput& other) const = default;
};

/// Decodes a single complete MIDI 1.0 TX message from an X-Touch Compact in Standard Mode.
/// Disjoint TX addresses directly identify LayerA or LayerB. Returns std::nullopt if unrecognized.
std::optional<DecodedInput> decodeMIDI(const QByteArray& midiBytes, uint8_t transmitChannel = 0);

/// Read-only observation fallback for an X-Touch Compact booted in Mackie Control (MC) mode
/// (Pitch Bend ch 0..8 -> faders 1..9, Note 0x68..0x70 -> fader touches 1..9).
/// Leaves Layer::Unknown so Standard-mode motor output remains gated.
std::optional<DecodedInput> decodeMCObservationMIDI(const QByteArray& midiBytes);

/// Encodes a button LED feedback message (Note On 0..38 on receiveChannel).
/// Returns empty QByteArray if buttonIndex is outside 1..39 or receiveChannel >= 16.
QByteArray encodeButtonLed(
    int buttonIndex,
    ButtonLight light,
    uint8_t receiveChannel = 0,
    ButtonLightProtocol protocol = ButtonLightProtocol::Manual);

/// Encodes an encoder LED ring value display (CC 26..41, value 0..28).
/// Returns empty QByteArray if encoderIndex is outside 1..16, display is invalid, or channel >= 16.
QByteArray encodeEncoderRing(
    int encoderIndex,
    const RingDisplay& display,
    uint8_t receiveChannel = 0);

/// Encodes a raw encoder LED ring display value (0..28) on CC 26..41.
QByteArray encodeEncoderRingValue(
    int encoderIndex,
    uint8_t rawDisplayValue,
    uint8_t receiveChannel = 0);

/// Encodes an encoder LED ring style (CC 10..25, value 0..4).
QByteArray encodeEncoderRingStyle(
    int encoderIndex,
    RingStyle style,
    uint8_t receiveChannel = 0);

/// Encodes a motorized fader target command (CC 1..9, value 0..127).
/// SAFETY: Caller MUST pass through XTouchCompactMotorGate before physical transmission.
QByteArray encodeMotorFader(
    int faderIndex,
    uint8_t value,
    uint8_t receiveChannel = 0);

/// Encodes a layer change command (Program Change 0 = LayerA, 1 = LayerB).
/// Returns empty QByteArray for Layer::Unknown or receiveChannel >= 16.
QByteArray encodeLayerChange(Layer layer, uint8_t receiveChannel = 0);

/// Decision D35: Remote hardware output CANNOT express any motorized fader CC (CC 1..9),
/// Program Change (0xC0), Pitch Bend (0xE0), mode switch (CC 127), or raw SysEx (0xF0).
/// Returns true if the message is forbidden on a remote hardware output path.
bool isForbiddenRemoteMessage(const QByteArray& midiBytes) noexcept;

/// Structured hardware endpoint matching rule for Behringer X-Touch Compact.
astro::midi::DeviceMatchRule matchRule();

} // namespace astro::devices::xtouch_compact
