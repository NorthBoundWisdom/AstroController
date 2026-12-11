#pragma once

#include "AstroController/ConsoleWorkspace/WorkspaceModels.h"
#include "AstroController/Devices/XTouchCompact/XTouchCompactProtocol.h"
#include "AstroController/Devices/XTouchCompact/XTouchCompactSafety.h"
#include "AstroController/SurfacePlugins/SurfaceControlSession.h"

#include <QByteArray>
#include <QtTypes>

#include <array>
#include <cstdint>
#include <optional>

namespace astro::devices::xtouch_compact
{

struct XTouchCompactState
{
    std::array<uint8_t, kFaderCount> faderValues{};
    std::array<uint8_t, kFaderCount> faderTargets{};
    std::array<bool, kFaderCount> faderTouched{};
    std::array<uint8_t, kEncoderCount> encoderValues{};
    std::array<RingDisplay, kEncoderCount> encoderRings{};
    std::array<RingStyle, kEncoderCount> encoderRingStyles{};
    std::array<bool, kEncoderCount> encoderPushed{};
    std::array<bool, kButtonCount> buttonPressed{};
    std::array<ButtonLight, kButtonCount> buttonLeds{};

    Layer observedLayer = Layer::Unknown;
    Layer desiredLayer = Layer::LayerA;
    bool layerMismatch = false;
    bool listenOnly = true;
    bool motorRecallEnabled = false;

    XTouchCompactState();

    bool operator==(const XTouchCompactState& other) const = default;
};

/// Deterministic in-process X-Touch Compact Standard Mode simulator with integrated motor safety.
/// NEVER opens or sends bytes to any physical MIDI endpoint.
class XTouchCompactSimulator
{
public:
    explicit XTouchCompactSimulator(
        uint8_t transmitChannel = 0,
        uint8_t receiveChannel = 0,
        ButtonLightProtocol lightProtocol = ButtonLightProtocol::Manual,
        const MotorGateConfig& motorConfig = {});

    const XTouchCompactState& state() const noexcept;
    const XTouchCompactMotorGate& motorGate() const noexcept;
    XTouchCompactMotorGate& motorGate() noexcept;

    uint8_t transmitChannel() const noexcept;
    uint8_t receiveChannel() const noexcept;
    ButtonLightProtocol lightProtocol() const noexcept;
    Layer physicalLayer() const noexcept;
    int ignoredMotorCommands() const noexcept;
    int firmwareFaderCycles() const noexcept;

    void setListenOnly(bool listenOnly) noexcept;
    void setMotorRecallEnabled(bool enabled) noexcept;
    void setDesiredLayer(Layer layer);
    void setPhysicalLayer(Layer layer) noexcept;

    // Simulated operator physical inputs (returns encoded TX MIDI bytes and updates state).
    QByteArray simulateFaderMove(int faderIndex, uint8_t value);
    QByteArray simulateFaderTouch(int faderIndex, bool touched);
    QByteArray simulateEncoderTurn(int encoderIndex, uint8_t value);
    QByteArray simulateEncoderPush(int encoderIndex, bool pressed);
    QByteArray simulateButtonPress(int buttonIndex, bool pressed);

    /// Ingests incoming TX MIDI bytes, updating state and motor gate (enforcing D32).
    std::optional<DecodedInput> ingestMIDI(const QByteArray& midiBytes);

    /// Hardware-tolerant ingress: tries configured Standard TX channel first, then any Standard TX
    /// channel (updating observed transmit channel), then read-only MC observation fallback.
    std::optional<DecodedInput> ingestHardwareMIDI(const QByteArray& midiBytes);

    // Safe feedback generation (respects listenOnly, motorGate, D32 touch/layer, and D35 remote).
    MotorGateDecision requestMotorFader(
        int faderIndex,
        uint8_t targetValue,
        qint64 nowMs,
        bool isRemote = false);

    MotorGateDecision requestLayerChange(Layer targetLayer, bool isRemote = false);

    QByteArray setButtonLed(int buttonIndex, ButtonLight light, bool isRemote = false);
    QByteArray setEncoderRing(int encoderIndex, const RingDisplay& display, bool isRemote = false);
    QByteArray setEncoderRingStyle(int encoderIndex, RingStyle style, bool isRemote = false);

    /// Applies an RX MIDI message directly to the simulated hardware state.
    /// Rejects forbidden messages when isRemote == true (Decision D35), and ignores motor
    /// commands when the corresponding fader is touched.
    bool applyRxMIDI(const QByteArray& midiBytes, bool isRemote = false);

    void reset();

private:
    void syncStateFromGate() noexcept;

    uint8_t transmitChannel_ = 0;
    uint8_t receiveChannel_ = 0;
    ButtonLightProtocol lightProtocol_ = ButtonLightProtocol::Manual;
    Layer physicalLayer_ = Layer::LayerA;
    bool mcObserved_ = false;
    int ignoredMotorCommands_ = 0;
    int firmwareFaderCycles_ = 0;

    XTouchCompactState state_;
    XTouchCompactMotorGate motorGate_;
};

/// Builds the SurfacePlugins 1.4 ControlProfile for X-Touch Compact in Factory Standard Mode.
astro::plugins::ControlProfile makeXTouchCompactControlProfile(
    uint8_t transmitChannel = 0,
    uint8_t receiveChannel = 0,
    ButtonLightProtocol lightProtocol = ButtonLightProtocol::Manual);

/// Builds the default ConsoleWorkspaceProfile for X-Touch Compact.
astro::workspace::ConsoleWorkspaceProfile makeXTouchCompactWorkspaceProfile();

} // namespace astro::devices::xtouch_compact
