#pragma once

#include "AstroController/ConsoleWorkspace/WorkspaceModels.h"
#include "AstroController/ControlSurfaceKit/DeviceContracts.h"
#include "AstroController/Devices/FaderPort/FaderPortProtocol.h"
#include "AstroController/Devices/FaderPort/FaderPortSafety.h"
#include "AstroController/SurfacePlugins/SurfaceControlSession.h"

#include <QByteArray>
#include <QMap>
#include <QString>
#include <QtTypes>

#include <optional>
#include <vector>

namespace astro::devices::faderport
{

struct FaderPortState
{
    double faderPosition01 = 0.0;
    double faderTarget01 = 0.0;
    bool faderTouched = false;
    int encoderValue = 0;
    QMap<FaderPortButton, bool> buttonStates;
    QMap<FaderPortButton, FaderPortLedState> buttonLedStates;
    QMap<FaderPortButton, FaderPortRgbColor> buttonRgbColors;
    bool connected = false;
    bool listenOnly = true;
    bool motorRecallEnabled = false;

    bool operator==(const FaderPortState& other) const = default;
};

/// In-process deterministic PreSonus FaderPort v2 simulator.
/// Never touches physical MIDI endpoints; all input events carry DeviceSource::Simulation.
class FaderPortSimulator
{
public:
    explicit FaderPortSimulator(FaderPortMotorGateConfig gateConfig = {});

    const FaderPortState& state() const noexcept
    {
        return state_;
    }

    const FaderPortMotorGate& motorGate() const noexcept
    {
        return motorGate_;
    }

    FaderPortMotorGate& motorGate() noexcept
    {
        return motorGate_;
    }

    /// DAW feedback for the simulated face only. Does not generate input, update
    /// motor gate observations or enqueue any outgoing messages.
    bool applyMockFeedback(const QByteArray& bytes);

    void setConnected(bool connected) noexcept;
    void setListenOnly(bool listenOnly) noexcept;
    void setMotorRecallEnabled(bool enabled) noexcept;

    /// Resets simulated state and motor gate back to safe listen-only defaults.
    void reset();

    /// Operator manipulation helpers: update state, record Simulation DeviceInputEvent,
    /// and return the encoded MIDI 1.0 message bytes the device would emit.
    QByteArray pressButton(FaderPortButton button, bool pressed, qint64 nowMs = 0);
    QByteArray turnEncoder(int delta, qint64 nowMs = 0);
    QByteArray moveFader(double normalized01, qint64 nowMs = 0);
    QByteArray touchFader(bool touched, qint64 nowMs = 0);
    QByteArray pressFootSwitch(bool pressed, qint64 nowMs = 0);

    /// Decodes an incoming MIDI message and applies it to simulated device state.
    std::optional<FaderPortDecodedEvent> applyIncomingMIDI(
        const QByteArray& bytes,
        qint64 nowMs = 0);

    /// Applies feedback through FaderPortMotorGate (enforcing INV-03/D35 & touch/rate guards).
    FeedbackEncodeResult applyFeedback(
        const FaderPortFeedbackCommand& command,
        bool isRemote,
        qint64 nowMs = 0);

    FeedbackEncodeResult applyFeedback(
        const astro::kit::FeedbackCommand& command,
        bool isRemote,
        qint64 nowMs = 0);

    /// Explicit local operator motor recall request.
    MotorGateResult requestLocalRecall(double target01, qint64 nowMs);

    const std::vector<astro::kit::DeviceInputEvent>& recentInputEvents() const noexcept
    {
        return recentInputEvents_;
    }

    void clearRecentInputEvents();

private:
    void initButtonMaps();
    void recordInputEvent(
        const QString& controlId,
        astro::kit::InputKind kind,
        astro::kit::DeviceValue value,
        qint64 nowMs);

    FaderPortState state_;
    FaderPortMotorGate motorGate_;
    quint64 nextSequence_ = 1;
    std::vector<astro::kit::DeviceInputEvent> recentInputEvents_;
};

/// Builds the validated SurfacePlugins ControlProfile for PreSonus FaderPort v2.
/// When hardwareOrigin is false (default), builds the simulation profile (1.3).
/// When hardwareOrigin is true, builds the hardware profile (1.4, all acceptsInput = false).
astro::plugins::ControlProfile makeFaderPortControlProfile(bool hardwareOrigin = false);

/// Builds the validated ConsoleWorkspaceProfile for PreSonus FaderPort v2.
astro::workspace::ConsoleWorkspaceProfile makeFaderPortWorkspaceProfile();

} // namespace astro::devices::faderport
