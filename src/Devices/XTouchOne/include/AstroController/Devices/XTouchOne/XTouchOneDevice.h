#pragma once

#include "AstroController/ConsoleWorkspace/WorkspaceModels.h"
#include "AstroController/ControlSurfaceKit/DeviceContracts.h"
#include "AstroController/Devices/XTouchOne/XTouchOneProtocol.h"
#include "AstroController/Devices/XTouchOne/XTouchOneSafety.h"
#include "AstroController/SurfacePlugins/SurfaceControlSession.h"

#include <QByteArray>
#include <QMap>
#include <QString>
#include <QtTypes>

#include <array>
#include <optional>
#include <vector>

namespace astro::devices::xtouch_one
{

struct XTouchOneState
{
    double faderPosition01 = 0.0;
    double faderTarget01 = 0.0;
    bool faderTouched = false;
    int encoderRingPos = 0;
    int jogDelta = 0;
    std::array<char, kSevenSegDigitCount> sevenSegText = {
        ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' '};
    QString lcdTopLine = QStringLiteral("       ");
    QString lcdBottomLine = QStringLiteral("       ");
    uint8_t lcdColorIndex = static_cast<uint8_t>(XTouchOneLcdColor::White);
    int meterLevel = 0;
    QMap<XTouchOneButton, bool> buttonStates;
    QMap<XTouchOneButton, XTouchOneLedState> buttonLeds;
    bool connected = false;
    bool listenOnly = true;
    bool motorRecallEnabled = false;

    bool operator==(const XTouchOneState& other) const = default;
};

/// In-process deterministic Behringer X-Touch One (Mackie Control) simulator.
/// Never touches physical MIDI endpoints; all input events carry DeviceSource::Simulation.
class XTouchOneSimulator
{
public:
    explicit XTouchOneSimulator(XTouchOneMotorGateConfig gateConfig = {});

    const XTouchOneState& state() const noexcept
    {
        return state_;
    }

    const XTouchOneMotorGate& motorGate() const noexcept
    {
        return motorGate_;
    }

    XTouchOneMotorGate& motorGate() noexcept
    {
        return motorGate_;
    }

    /// DAW feedback for the simulated face only. Does not generate input, update
    /// motor gate observations or enqueue any outgoing messages.
    bool applyMockFeedback(const QByteArray& bytes);

    void setConnected(bool connected) noexcept;
    void setListenOnly(bool listenOnly) noexcept;
    void setMotorRecallEnabled(bool enabled) noexcept;
    void setProtocolMode(XTouchOneProtocolMode mode) noexcept
    {
        protocolMode_ = mode;
        lastMidiEncoderRaw_.reset();
    }
    XTouchOneProtocolMode protocolMode() const noexcept
    {
        return protocolMode_;
    }

    /// Resets simulated state and motor gate back to safe listen-only defaults.
    void reset();

    /// Operator manipulation helpers: update state, record Simulation DeviceInputEvent,
    /// and return the encoded MIDI 1.0 message bytes the device would emit.
    QByteArray pressButton(XTouchOneButton button, bool pressed, qint64 nowMs = 0);
    QByteArray turnEncoder(int delta, qint64 nowMs = 0);
    QByteArray turnJog(int delta, qint64 nowMs = 0);
    QByteArray moveFader(double normalized01, qint64 nowMs = 0);
    QByteArray touchFader(bool touched, qint64 nowMs = 0);

    /// Decodes an incoming MIDI message and applies it to simulated device state.
    std::optional<XTouchOneDecodedEvent> applyIncomingMIDI(
        const QByteArray& bytes,
        qint64 nowMs = 0);

    /// Applies feedback through XTouchOneMotorGate (enforcing INV-03/D35 & touch/rate guards).
    FeedbackEncodeResult applyFeedback(
        const XTouchOneFeedbackCommand& command,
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
    void applySevenSegTextToState(const QString& text);
    void applyLcdLinesToState(const QString& topLine, const QString& bottomLine, uint8_t colorIndex);
    void recordInputEvent(
        const QString& controlId,
        astro::kit::InputKind kind,
        astro::kit::DeviceValue value,
        qint64 nowMs);

    XTouchOneState state_;
    XTouchOneMotorGate motorGate_;
    XTouchOneProtocolMode protocolMode_ = XTouchOneProtocolMode::Auto;
    std::optional<uint8_t> lastMidiEncoderRaw_;
    quint64 nextSequence_ = 1;
    std::vector<astro::kit::DeviceInputEvent> recentInputEvents_;
};

/// Builds the validated SurfacePlugins ControlProfile for Behringer X-Touch One (MC).
/// When hardwareOrigin is false (default), builds the simulation profile (1.3).
/// When hardwareOrigin is true, builds the hardware profile (1.4, all acceptsInput = false).
astro::plugins::ControlProfile makeXTouchOneControlProfile(bool hardwareOrigin = false);

/// Builds the validated ConsoleWorkspaceProfile for Behringer X-Touch One.
astro::workspace::ConsoleWorkspaceProfile makeXTouchOneWorkspaceProfile();

} // namespace astro::devices::xtouch_one
