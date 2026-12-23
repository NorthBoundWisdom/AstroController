#include "AstroController/Devices/FaderPort/FaderPortDevice.h"

#include <algorithm>
#include <cmath>

namespace astro::devices::faderport
{

namespace
{

constexpr const char* kDeviceId = "faderport-v2";

} // namespace

FaderPortSimulator::FaderPortSimulator(FaderPortMotorGateConfig gateConfig)
    : motorGate_(gateConfig)
{
    initButtonMaps();
    state_.connected = true;
    state_.listenOnly = true;
    state_.motorRecallEnabled = false;
    motorGate_.setRecallEnabled(false);
    motorGate_.updateObservedPosition(state_.faderPosition01);
}

void FaderPortSimulator::initButtonMaps()
{
    state_.buttonStates.clear();
    state_.buttonLedStates.clear();
    state_.buttonRgbColors.clear();
    for (const auto& info : buttonCatalog())
    {
        state_.buttonStates.insert(info.button, false);
        if (info.hasLed)
        {
            state_.buttonLedStates.insert(info.button, FaderPortLedState::Off);
        }
        if (info.hasRgbLed)
        {
            FaderPortRgbColor defaultRgb{28, 95, 127};
            switch (info.button)
            {
            case FaderPortButton::Bypass:
            case FaderPortButton::Link:
                defaultRgb = FaderPortRgbColor{28, 95, 127}; // Studio sky blue
                break;
            case FaderPortButton::Touch:
            case FaderPortButton::Pan:
                defaultRgb = FaderPortRgbColor{127, 80, 0}; // Warm amber
                break;
            case FaderPortButton::Write:
                defaultRgb = FaderPortRgbColor{127, 20, 20}; // Automation red
                break;
            case FaderPortButton::Read:
            case FaderPortButton::Channel:
                defaultRgb = FaderPortRgbColor{20, 110, 68}; // Studio emerald
                break;
            case FaderPortButton::Scroll:
                defaultRgb = FaderPortRgbColor{84, 68, 127}; // Soft violet
                break;
            default:
                defaultRgb = FaderPortRgbColor{127, 127, 127};
                break;
            }
            state_.buttonRgbColors.insert(info.button, defaultRgb);
        }
    }
}

bool FaderPortSimulator::applyMockFeedback(const QByteArray& bytes)
{
    if (bytes.size() != 3)
    {
        return false;
    }
    const auto status = static_cast<uint8_t>(bytes[0]);
    const auto address = static_cast<uint8_t>(bytes[1]);
    const auto value = static_cast<uint8_t>(bytes[2]);
    if (address > 127 || value > 127)
    {
        return false;
    }
    if (status == kStatusPitchBend && !state_.faderTouched)
    {
        state_.faderTarget01 = static_cast<double>(decodePitchBend(address, value)) / kFaderMax14Bit;
        state_.faderPosition01 = state_.faderTarget01;
        return true;
    }
    const auto button = buttonFromNote(address);
    if (!button)
    {
        return false;
    }
    if (state_.buttonLedStates.contains(*button) &&
        (status == kStatusNoteOff ||
         (status == kStatusNoteOn && (value == kLedOff || value == kLedOn || value == kLedFlash))))
    {
        state_.buttonLedStates[*button] = status == kStatusNoteOff
            ? FaderPortLedState::Off
            : static_cast<FaderPortLedState>(value);
        return true;
    }
    auto rgb = state_.buttonRgbColors.find(*button);
    if (rgb == state_.buttonRgbColors.end())
    {
        return false;
    }
    switch (status)
    {
    case kStatusRedLed:
        rgb->r = value;
        return true;
    case kStatusGreenLed:
        rgb->g = value;
        return true;
    case kStatusBlueLed:
        rgb->b = value;
        return true;
    default:
        return false;
    }
}

void FaderPortSimulator::setConnected(bool connected) noexcept
{
    state_.connected = connected;
    if (!connected)
    {
        motorGate_.resetMotionState();
    }
}

void FaderPortSimulator::setListenOnly(bool listenOnly) noexcept
{
    state_.listenOnly = listenOnly;
    if (listenOnly)
    {
        state_.motorRecallEnabled = false;
        motorGate_.setRecallEnabled(false);
    }
}

void FaderPortSimulator::setMotorRecallEnabled(bool enabled) noexcept
{
    state_.motorRecallEnabled = enabled;
    if (enabled)
    {
        state_.listenOnly = false;
    }
    motorGate_.setRecallEnabled(enabled);
}

void FaderPortSimulator::reset()
{
    state_ = FaderPortState{};
    initButtonMaps();
    state_.connected = true;
    state_.listenOnly = true;
    state_.motorRecallEnabled = false;
    motorGate_.setRecallEnabled(false);
    motorGate_.setTouched(false);
    motorGate_.resetMotionState();
    motorGate_.updateObservedPosition(0.0);
    recentInputEvents_.clear();
    nextSequence_ = 1;
}

void FaderPortSimulator::recordInputEvent(
    const QString& controlId,
    astro::kit::InputKind kind,
    astro::kit::DeviceValue value,
    qint64 nowMs)
{
    astro::kit::DeviceInputEvent ev;
    ev.deviceId = QString::fromLatin1(kDeviceId);
    ev.controlId = controlId;
    ev.source = astro::kit::DeviceSource::Simulation;
    ev.kind = kind;
    ev.value = std::move(value);
    ev.timestampMs = nowMs;
    ev.sequence = nextSequence_++;
    ev.provenance.deviceId = ev.deviceId;
    ev.provenance.transportOrigin = astro::kit::EndpointTransportOrigin::LocalVirtual;
    recentInputEvents_.push_back(std::move(ev));
}

QByteArray FaderPortSimulator::pressButton(FaderPortButton button, bool pressed, qint64 nowMs)
{
    state_.buttonStates.insert(button, pressed);
    recordInputEvent(
        buttonControlId(button),
        astro::kit::InputKind::Button,
        astro::kit::DeviceValue::fromBoolean(pressed),
        nowMs);
    return encodeButtonInput(button, pressed);
}

QByteArray FaderPortSimulator::turnEncoder(int delta, qint64 nowMs)
{
    if (delta == 0)
    {
        return {};
    }
    const int clampedDelta = std::clamp(delta, -63, 63);
    state_.encoderValue += clampedDelta;
    recordInputEvent(
        QStringLiteral("encoder.turn"),
        astro::kit::InputKind::Encoder,
        astro::kit::DeviceValue::fromDelta(static_cast<double>(clampedDelta)),
        nowMs);
    return encodeEncoderDelta(clampedDelta);
}

QByteArray FaderPortSimulator::moveFader(double normalized01, qint64 nowMs)
{
    if (!std::isfinite(normalized01))
    {
        return {};
    }
    const double clamped = std::clamp(normalized01, 0.0, 1.0);
    state_.faderPosition01 = clamped;
    motorGate_.updateObservedPosition(clamped);
    recordInputEvent(
        QStringLiteral("fader"),
        astro::kit::InputKind::Fader,
        astro::kit::DeviceValue::fromNormalized(clamped),
        nowMs);
    return encodeMotorFader(clamped);
}

QByteArray FaderPortSimulator::touchFader(bool touched, qint64 nowMs)
{
    state_.faderTouched = touched;
    motorGate_.setTouched(touched);
    recordInputEvent(
        QStringLiteral("fader.touch"),
        astro::kit::InputKind::Touch,
        astro::kit::DeviceValue::fromBoolean(touched),
        nowMs);
    return encodeFaderTouch(touched);
}

QByteArray FaderPortSimulator::pressFootSwitch(bool pressed, qint64 nowMs)
{
    recordInputEvent(
        QStringLiteral("foot-switch"),
        astro::kit::InputKind::Switch,
        astro::kit::DeviceValue::fromBoolean(pressed),
        nowMs);
    QByteArray msg(3, Qt::Uninitialized);
    msg[0] = static_cast<char>(kStatusNoteOn);
    msg[1] = static_cast<char>(kNoteFootSwitch);
    msg[2] = static_cast<char>(pressed ? 0x7F : 0x00);
    return msg;
}

std::optional<FaderPortDecodedEvent> FaderPortSimulator::applyIncomingMIDI(
    const QByteArray& bytes,
    qint64 nowMs)
{
    const auto decoded = decodeMIDI(bytes);
    if (!decoded.has_value())
    {
        return std::nullopt;
    }

    switch (decoded->kind)
    {
    case FaderPortDecodedEvent::Kind::Button:
        if (decoded->button.has_value())
        {
            state_.buttonStates.insert(*decoded->button, decoded->pressed);
            recordInputEvent(
                decoded->controlId,
                astro::kit::InputKind::Button,
                astro::kit::DeviceValue::fromBoolean(decoded->pressed),
                nowMs);
        }
        break;
    case FaderPortDecodedEvent::Kind::FootSwitch:
        recordInputEvent(
            decoded->controlId,
            astro::kit::InputKind::Switch,
            astro::kit::DeviceValue::fromBoolean(decoded->pressed),
            nowMs);
        break;
    case FaderPortDecodedEvent::Kind::FaderTouch:
        state_.faderTouched = decoded->pressed;
        motorGate_.setTouched(decoded->pressed);
        recordInputEvent(
            decoded->controlId,
            astro::kit::InputKind::Touch,
            astro::kit::DeviceValue::fromBoolean(decoded->pressed),
            nowMs);
        break;
    case FaderPortDecodedEvent::Kind::FaderMove:
        state_.faderPosition01 = decoded->normalizedValue;
        motorGate_.updateObservedPosition(decoded->normalizedValue);
        recordInputEvent(
            decoded->controlId,
            astro::kit::InputKind::Fader,
            astro::kit::DeviceValue::fromNormalized(decoded->normalizedValue),
            nowMs);
        break;
    case FaderPortDecodedEvent::Kind::EncoderTurn:
        state_.encoderValue += decoded->relativeDelta;
        recordInputEvent(
            decoded->controlId,
            astro::kit::InputKind::Encoder,
            astro::kit::DeviceValue::fromDelta(static_cast<double>(decoded->relativeDelta)),
            nowMs);
        break;
    case FaderPortDecodedEvent::Kind::Unknown:
        return std::nullopt;
    }

    return decoded;
}

FeedbackEncodeResult FaderPortSimulator::applyFeedback(
    const FaderPortFeedbackCommand& command,
    bool isRemote,
    qint64 nowMs)
{
    const FeedbackEncodeResult result = motorGate_.encodeSafeFeedback(command, isRemote, nowMs);
    if (!result.allowed())
    {
        return result;
    }

    switch (command.kind)
    {
    case FaderPortFeedbackCommand::Kind::ButtonLed:
        state_.buttonLedStates.insert(command.button, command.ledState);
        break;
    case FaderPortFeedbackCommand::Kind::ButtonRgb:
        state_.buttonRgbColors.insert(
            command.button,
            FaderPortRgbColor{
                static_cast<uint8_t>(std::min<uint8_t>(command.rgb.r, 127)),
                static_cast<uint8_t>(std::min<uint8_t>(command.rgb.g, 127)),
                static_cast<uint8_t>(std::min<uint8_t>(command.rgb.b, 127)),
            });
        break;
    case FaderPortFeedbackCommand::Kind::MotorFader:
        state_.faderTarget01 = std::clamp(command.faderTarget01, 0.0, 1.0);
        state_.faderPosition01 = state_.faderTarget01;
        motorGate_.updateObservedPosition(state_.faderPosition01);
        break;
    case FaderPortFeedbackCommand::Kind::RawMidi:
        break;
    }

    return result;
}

FeedbackEncodeResult FaderPortSimulator::applyFeedback(
    const astro::kit::FeedbackCommand& command,
    bool isRemote,
    qint64 nowMs)
{
    const FeedbackEncodeResult result = motorGate_.encodeSafeFeedback(command, isRemote, nowMs);
    if (!result.allowed())
    {
        return result;
    }

    const QString& controlId = command.key.controlId;
    if (controlId == QLatin1String("fader") || controlId == QLatin1String("fader.motor")
        || command.key.channel == QLatin1String("motor"))
    {
        if (const auto target = motorGate_.lastAcceptedTarget(); target.has_value())
        {
            state_.faderTarget01 = *target;
            state_.faderPosition01 = *target;
            motorGate_.updateObservedPosition(state_.faderPosition01);
        }
    }
    else if (const auto btn = buttonFromId(controlId); btn.has_value())
    {
        const QByteArray& msg = result.messages.front();
        if (msg.size() == 3)
        {
            const auto vel = static_cast<uint8_t>(msg[2]);
            const FaderPortLedState ledState = (vel == kLedOn)
                                                   ? FaderPortLedState::On
                                                   : (vel == kLedFlash ? FaderPortLedState::Flash
                                                                       : FaderPortLedState::Off);
            state_.buttonLedStates.insert(*btn, ledState);
        }
    }

    return result;
}

MotorGateResult FaderPortSimulator::requestLocalRecall(double target01, qint64 nowMs)
{
    const MotorGateResult result = motorGate_.requestLocalRecall(target01, nowMs);
    if (result.allowed())
    {
        state_.faderTarget01 = std::clamp(target01, 0.0, 1.0);
        state_.faderPosition01 = state_.faderTarget01;
        motorGate_.updateObservedPosition(state_.faderPosition01);
    }
    return result;
}

void FaderPortSimulator::clearRecentInputEvents()
{
    recentInputEvents_.clear();
}

astro::plugins::ControlProfile makeFaderPortControlProfile(bool hardwareOrigin)
{
    using namespace astro::plugins;

    ControlProfile profile;
    profile.id = hardwareOrigin ? QStringLiteral("faderport.v2.hardware")
                                : QStringLiteral("faderport.v2.simulation");
    profile.version = hardwareOrigin ? QStringLiteral("1.4") : QStringLiteral("1.3");

    const bool acceptsInput = !hardwareOrigin;

    for (const auto& info : buttonCatalog())
    {
        ControlDescriptor desc;
        desc.id = info.id;
        desc.inputKind = ControlInputKind::Button;
        desc.encoding = ControlEncoding::Boolean;
        if (info.hasLed)
        {
            desc.feedbackKinds = {ControlFeedbackKind::Indicator};
        }
        desc.acceptsInput = acceptsInput;
        profile.controls.push_back(std::move(desc));
    }

    {
        ControlDescriptor foot;
        foot.id = QStringLiteral("foot-switch");
        foot.inputKind = ControlInputKind::Button;
        foot.encoding = ControlEncoding::Boolean;
        foot.acceptsInput = acceptsInput;
        profile.controls.push_back(std::move(foot));
    }

    {
        ControlDescriptor touch;
        touch.id = QStringLiteral("fader.touch");
        touch.inputKind = ControlInputKind::Button;
        touch.encoding = ControlEncoding::Boolean;
        touch.acceptsInput = acceptsInput;
        if (!hardwareOrigin)
        {
            touch.hold = ControlHold{QJsonValue(false), ControlHold::kMaxHoldMs};
        }
        profile.controls.push_back(std::move(touch));
    }

    {
        // Fader declares NO remote feedback (motor control is strictly local-only, INV-03/D35).
        ControlDescriptor fader;
        fader.id = QStringLiteral("fader");
        fader.inputKind = ControlInputKind::Absolute;
        fader.encoding = ControlEncoding::Scalar;
        fader.range = ControlValueRange{0.0, static_cast<double>(kFaderMax14Bit), 1.0};
        fader.acceptsInput = acceptsInput;
        profile.controls.push_back(std::move(fader));
    }

    {
        ControlDescriptor encoder;
        encoder.id = QStringLiteral("encoder.turn");
        encoder.inputKind = ControlInputKind::Relative;
        encoder.encoding = ControlEncoding::SignedDelta;
        encoder.range = ControlValueRange{-63.0, 63.0, 1.0};
        encoder.acceptsInput = acceptsInput;
        profile.controls.push_back(std::move(encoder));
    }

    profile.capabilities = {
        hardwareOrigin ? QStringLiteral("hardware") : QStringLiteral("simulation"),
        QStringLiteral("controls.stable_ids"),
        QStringLiteral("controls.input_declared"),
        QStringLiteral("input.absolute"),
        QStringLiteral("input.relative"),
        QStringLiteral("input.button"),
        QStringLiteral("feedback.indicator"),
        QStringLiteral("feedback.unsequenced"),
        QStringLiteral("input.independent_sequence"),
        QStringLiteral("events.writer_id"),
        QStringLiteral("x.faderport.native.ch1"),
    };
    if (!hardwareOrigin)
    {
        profile.capabilities.push_back(QStringLiteral("input.hold"));
    }

    return profile;
}

astro::workspace::ConsoleWorkspaceProfile makeFaderPortWorkspaceProfile()
{
    using namespace astro::workspace;

    ConsoleWorkspaceProfile profile;
    profile.deviceId = QString::fromLatin1(kDeviceId);
    profile.displayName = QStringLiteral("PreSonus FaderPort v2");
    profile.defaultBindings = {
        {QStringLiteral("fader"), QStringLiteral("level"), QStringLiteral("Fader"), 0.0, 1.0, false, 1},
        {QStringLiteral("encoder.turn"), QStringLiteral("pan"), QStringLiteral("Encoder"), 0.0, 1.0, false, 1},
        {buttonControlId(FaderPortButton::Solo), QStringLiteral("solo"), QStringLiteral("Solo"), 0.0, 1.0, false, 1},
        {buttonControlId(FaderPortButton::Mute), QStringLiteral("mute"), QStringLiteral("Mute"), 0.0, 1.0, false, 1},
        {buttonControlId(FaderPortButton::Arm), QStringLiteral("arm"), QStringLiteral("Arm"), 0.0, 1.0, false, 1},
        {buttonControlId(FaderPortButton::Play), QStringLiteral("play"), QStringLiteral("Play"), 0.0, 1.0, false, 1},
        {buttonControlId(FaderPortButton::Stop), QStringLiteral("stop"), QStringLiteral("Stop"), 0.0, 1.0, false, 1},
        {buttonControlId(FaderPortButton::Record), QStringLiteral("record"), QStringLiteral("Rec"), 0.0, 1.0, false, 1},
    };
    return profile;
}

} // namespace astro::devices::faderport
