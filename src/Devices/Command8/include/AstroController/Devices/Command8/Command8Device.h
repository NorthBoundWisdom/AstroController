#pragma once

#include "AstroController/ConsoleWorkspace/WorkspaceModels.h"
#include "AstroController/ControlSurfaceKit/DeviceContracts.h"
#include "AstroController/Devices/Command8/Command8Protocol.h"
#include "AstroController/Devices/Command8/Command8Safety.h"
#include "AstroController/SurfacePlugins/SurfaceControlSession.h"

#include <QByteArray>
#include <QMap>
#include <QString>
#include <QtTypes>

#include <array>
#include <optional>
#include <vector>

namespace astro::devices::command8
{

struct Command8State
{
    std::array<double, kStripCount> faderPositions01{};
    std::array<double, kStripCount> faderTargets01{};
    std::array<bool, kStripCount> faderTouched{};
    std::array<double, kStripCount> encoderValues01{};
    std::array<uint16_t, kStripCount> encoderRingMasks{};
    std::array<Command8RingMode, kStripCount> encoderRingModes{};
    std::array<uint8_t, kStripCount> meterLevels{};
    std::array<bool, kStripCount> stripSelectGreenLeds{};
    std::array<bool, kStripCount> stripRecArmLeds{};
    std::array<QString, kStripCount> lcdTopCells;
    std::array<QString, kStripCount> lcdBottomCells;
    QMap<QString, bool> buttonStates;
    QMap<QString, bool> buttonLedStates;
    bool online = false;
    qint64 lastHeartbeatMs = -1;
    bool connected = false;
    bool listenOnly = true;
    bool motorRecallEnabled = false;

    bool operator==(const Command8State& other) const = default;
};

/// In-process deterministic Digidesign / Avid Command|8 simulator.
/// Never touches physical MIDI endpoints; all simulated input events carry
/// DeviceSource::Simulation.
class Command8Simulator
{
public:
    explicit Command8Simulator(Command8MotorGateConfig gateConfig = {});

    const Command8State& state() const noexcept
    {
        return state_;
    }

    const Command8MotorGate& motorGate() const noexcept
    {
        return motorGate_;
    }

    Command8MotorGate& motorGate() noexcept
    {
        return motorGate_;
    }

    /// DAW feedback for the simulated face only. Does not generate input, update
    /// motor gate observations or enqueue any outgoing messages.
    bool applyMockFeedback(const QByteArray& bytes, qint64 nowMs);

    void setConnected(bool connected) noexcept;
    void setListenOnly(bool listenOnly) noexcept;
    void setMotorRecallEnabled(bool enabled) noexcept;

    /// Resets simulated state and motor gate back to safe listen-only defaults.
    void reset();

    /// Operator manipulation helpers: update state, record Simulation DeviceInputEvent,
    /// and return the encoded MIDI 1.0 message bytes the Command|8 would emit on Port 1.
    QByteArray pressButton(const QString& buttonId, bool pressed, qint64 nowMs = 0);
    QByteArray turnEncoder(int stripIndex, int delta, qint64 nowMs = 0);
    QByteArray moveFader(int stripIndex, double normalized01, qint64 nowMs = 0);
    QByteArray touchFader(int stripIndex, bool touched, qint64 nowMs = 0);
    QByteArray pressFootSwitch(bool pressed, qint64 nowMs = 0);
    QByteArray sendHeartbeat(qint64 nowMs = 0);

    /// Decodes an incoming MIDI message and applies it to simulated device state.
    std::optional<Command8DecodedEvent> applyIncomingMIDI(const QByteArray& bytes,
                                                          qint64 nowMs = 0);

    /// Applies feedback through Command8MotorGate (enforcing INV-03/D35 & touch/rate guards).
    FeedbackEncodeResult applyFeedback(const Command8FeedbackCommand& command, bool isRemote,
                                       qint64 nowMs = 0);

    FeedbackEncodeResult applyFeedback(const astro::kit::FeedbackCommand& command, bool isRemote,
                                       qint64 nowMs = 0);

    /// Explicit local operator motor recall request for strip 0..7.
    MotorGateResult requestLocalRecall(int stripIndex, double target01, qint64 nowMs);

    const std::vector<astro::kit::DeviceInputEvent>& recentInputEvents() const noexcept
    {
        return recentInputEvents_;
    }

    void clearRecentInputEvents();

private:
    void initDefaultState();
    void recordInputEvent(const QString& controlId, astro::kit::InputKind kind,
                          astro::kit::DeviceValue value, qint64 nowMs);

    Command8State state_;
    Command8MotorGate motorGate_;
    quint64 nextSequence_ = 1;
    std::vector<astro::kit::DeviceInputEvent> recentInputEvents_;
};

/// Builds the validated SurfacePlugins ControlProfile for Digidesign / Avid Command|8.
/// When hardwareOrigin is false (default), builds the simulation profile (1.3).
/// When hardwareOrigin is true, builds the hardware profile (1.4, all acceptsInput = false).
astro::plugins::ControlProfile makeCommand8ControlProfile(bool hardwareOrigin = false);

/// Builds the validated ConsoleWorkspaceProfile for Digidesign / Avid Command|8.
astro::workspace::ConsoleWorkspaceProfile makeCommand8WorkspaceProfile();

} // namespace astro::devices::command8
