#include "AstroController/Devices/XTouchCompact/XTouchCompactDevice.h"

#include <array>

namespace astro::devices::xtouch_compact
{

XTouchCompactState::XTouchCompactState()
{
    encoderRingStyles.fill(RingStyle::Single);
    buttonLeds.fill(ButtonLight::Off);
    for (auto& ring : encoderRings)
    {
        ring = RingDisplay::off();
    }
}

XTouchCompactSimulator::XTouchCompactSimulator(
    uint8_t transmitChannel,
    uint8_t receiveChannel,
    ButtonLightProtocol lightProtocol,
    const MotorGateConfig& motorConfig)
    : transmitChannel_(transmitChannel < 16U ? transmitChannel : 0U)
    , receiveChannel_(receiveChannel < 16U ? receiveChannel : 0U)
    , lightProtocol_(lightProtocol)
    , motorGate_(motorConfig)
{
    syncStateFromGate();
}

const XTouchCompactState& XTouchCompactSimulator::state() const noexcept
{
    return state_;
}

const XTouchCompactMotorGate& XTouchCompactSimulator::motorGate() const noexcept
{
    return motorGate_;
}

XTouchCompactMotorGate& XTouchCompactSimulator::motorGate() noexcept
{
    return motorGate_;
}

uint8_t XTouchCompactSimulator::transmitChannel() const noexcept
{
    return transmitChannel_;
}

uint8_t XTouchCompactSimulator::receiveChannel() const noexcept
{
    return receiveChannel_;
}

ButtonLightProtocol XTouchCompactSimulator::lightProtocol() const noexcept
{
    return lightProtocol_;
}

Layer XTouchCompactSimulator::physicalLayer() const noexcept
{
    return physicalLayer_;
}

int XTouchCompactSimulator::ignoredMotorCommands() const noexcept
{
    return ignoredMotorCommands_;
}

int XTouchCompactSimulator::firmwareFaderCycles() const noexcept
{
    return firmwareFaderCycles_;
}

void XTouchCompactSimulator::setListenOnly(bool listenOnly) noexcept
{
    state_.listenOnly = listenOnly;
}

void XTouchCompactSimulator::setMotorRecallEnabled(bool enabled) noexcept
{
    motorGate_.setRecallEnabled(enabled);
    syncStateFromGate();
}

void XTouchCompactSimulator::setDesiredLayer(Layer layer)
{
    motorGate_.setDesiredLayer(layer);
    syncStateFromGate();
}

void XTouchCompactSimulator::setPhysicalLayer(Layer layer) noexcept
{
    if (layer == Layer::Unknown)
    {
        return;
    }
    physicalLayer_ = layer;
    ++firmwareFaderCycles_;
}

QByteArray XTouchCompactSimulator::simulateFaderMove(int faderIndex, uint8_t value)
{
    if (faderIndex < 1 || faderIndex > kFaderCount || value >= 128U)
    {
        return {};
    }

    const uint8_t base =
        (physicalLayer_ == Layer::LayerA) ? kLayerAFaderCCBase : kLayerBFaderCCBase;
    QByteArray tx(3, '\0');
    tx[0] = static_cast<char>(0xB0U | (transmitChannel_ & 0x0FU));
    tx[1] = static_cast<char>(base + static_cast<uint8_t>(faderIndex - 1));
    tx[2] = static_cast<char>(value);

    (void)ingestMIDI(tx);
    return tx;
}

QByteArray XTouchCompactSimulator::simulateFaderTouch(int faderIndex, bool touched)
{
    if (faderIndex < 1 || faderIndex > kFaderCount)
    {
        return {};
    }

    const uint8_t base =
        (physicalLayer_ == Layer::LayerA) ? kLayerAFaderTouchCCBase : kLayerBFaderTouchCCBase;
    QByteArray tx(3, '\0');
    tx[0] = static_cast<char>(0xB0U | (transmitChannel_ & 0x0FU));
    tx[1] = static_cast<char>(base + static_cast<uint8_t>(faderIndex - 1));
    tx[2] = static_cast<char>(touched ? 127U : 0U);

    (void)ingestMIDI(tx);
    return tx;
}

QByteArray XTouchCompactSimulator::simulateEncoderTurn(int encoderIndex, uint8_t value)
{
    if (encoderIndex < 1 || encoderIndex > kEncoderCount || value >= 128U)
    {
        return {};
    }

    const uint8_t base =
        (physicalLayer_ == Layer::LayerA) ? kLayerAEncoderCCBase : kLayerBEncoderCCBase;
    QByteArray tx(3, '\0');
    tx[0] = static_cast<char>(0xB0U | (transmitChannel_ & 0x0FU));
    tx[1] = static_cast<char>(base + static_cast<uint8_t>(encoderIndex - 1));
    tx[2] = static_cast<char>(value);

    (void)ingestMIDI(tx);
    return tx;
}

QByteArray XTouchCompactSimulator::simulateEncoderPush(int encoderIndex, bool pressed)
{
    if (encoderIndex < 1 || encoderIndex > kEncoderCount)
    {
        return {};
    }

    const uint8_t base =
        (physicalLayer_ == Layer::LayerA) ? kLayerAEncoderPushNoteBase : kLayerBEncoderPushNoteBase;
    QByteArray tx(3, '\0');
    tx[0] = static_cast<char>((pressed ? 0x90U : 0x80U) | (transmitChannel_ & 0x0FU));
    tx[1] = static_cast<char>(base + static_cast<uint8_t>(encoderIndex - 1));
    tx[2] = static_cast<char>(pressed ? 127U : 0U);

    (void)ingestMIDI(tx);
    return tx;
}

QByteArray XTouchCompactSimulator::simulateButtonPress(int buttonIndex, bool pressed)
{
    if (buttonIndex < 1 || buttonIndex > kButtonCount)
    {
        return {};
    }

    const uint8_t base =
        (physicalLayer_ == Layer::LayerA) ? kLayerAButtonNoteBase : kLayerBButtonNoteBase;
    QByteArray tx(3, '\0');
    tx[0] = static_cast<char>((pressed ? 0x90U : 0x80U) | (transmitChannel_ & 0x0FU));
    tx[1] = static_cast<char>(base + static_cast<uint8_t>(buttonIndex - 1));
    tx[2] = static_cast<char>(pressed ? 127U : 0U);

    (void)ingestMIDI(tx);
    return tx;
}

std::optional<DecodedInput> XTouchCompactSimulator::ingestMIDI(const QByteArray& midiBytes)
{
    const auto decoded = decodeMIDI(midiBytes, transmitChannel_);
    if (!decoded.has_value())
    {
        return std::nullopt;
    }

    motorGate_.observeInput(*decoded);

    switch (decoded->kind)
    {
    case ControlKind::Fader:
        if (decoded->index >= 1 && decoded->index <= kFaderCount)
        {
            state_.faderValues[static_cast<std::size_t>(decoded->index - 1)] = decoded->value;
        }
        break;
    case ControlKind::FaderTouch:
        if (decoded->index >= 1 && decoded->index <= kFaderCount)
        {
            state_.faderTouched[static_cast<std::size_t>(decoded->index - 1)] =
                decoded->isPressed.value_or(decoded->value > 0U);
        }
        break;
    case ControlKind::Encoder:
        if (decoded->index >= 1 && decoded->index <= kEncoderCount)
        {
            const auto idx = static_cast<std::size_t>(decoded->index - 1);
            state_.encoderValues[idx] = decoded->value;
            state_.encoderRings[idx] =
                RingDisplay::position(RingDisplay::ringSegmentForValue(decoded->value));
        }
        break;
    case ControlKind::EncoderPush:
        if (decoded->index >= 1 && decoded->index <= kEncoderCount)
        {
            state_.encoderPushed[static_cast<std::size_t>(decoded->index - 1)] =
                decoded->isPressed.value_or(false);
        }
        break;
    case ControlKind::Button:
        if (decoded->index >= 1 && decoded->index <= kButtonCount)
        {
            const auto idx = static_cast<std::size_t>(decoded->index - 1);
            const bool pressed = decoded->isPressed.value_or(false);
            state_.buttonPressed[idx] = pressed;
            if (pressed && decoded->index >= kTransportButtonFirst
                && decoded->index <= kTransportButtonLast)
            {
                for (int b = kTransportButtonFirst; b <= kTransportButtonLast; ++b)
                {
                    state_.buttonLeds[static_cast<std::size_t>(b - 1)] = ButtonLight::Off;
                }
            }
            state_.buttonLeds[idx] = pressed ? ButtonLight::On : ButtonLight::Off;
        }
        break;
    case ControlKind::Expression:
    case ControlKind::Footswitch:
        break;
    }

    syncStateFromGate();
    return decoded;
}

std::optional<DecodedInput> XTouchCompactSimulator::ingestHardwareMIDI(const QByteArray& midiBytes)
{
    auto applyMcObservation = [this](const DecodedInput& mc) {
        if (mc.kind == ControlKind::Fader && mc.index >= 1 && mc.index <= kFaderCount)
        {
            state_.faderValues[static_cast<std::size_t>(mc.index - 1)] = mc.value;
        }
        else if (mc.kind == ControlKind::FaderTouch && mc.index >= 1 && mc.index <= kFaderCount)
        {
            const bool touched = mc.isPressed.value_or(mc.value > 0U);
            state_.faderTouched[static_cast<std::size_t>(mc.index - 1)] = touched;
            motorGate_.setTouchState(mc.index, touched, Layer::Unknown);
        }
        syncStateFromGate();
    };

    // Once MC-mode Pitch Bend has been observed, prefer MC observation decoding first so
    // MC fader touches (Note 0x68..0x70) do not collide with Standard Layer B buttons (Note 71..109).
    if (mcObserved_)
    {
        if (const auto mc = decodeMCObservationMIDI(midiBytes); mc.has_value())
        {
            applyMcObservation(*mc);
            return mc;
        }
    }

    if (auto standard = ingestMIDI(midiBytes); standard.has_value())
    {
        mcObserved_ = false;
        return standard;
    }

    // If hardware global TX channel differs from transmitChannel_, accept Standard Mode on that channel.
    if (midiBytes.size() == 3)
    {
        const auto status = static_cast<uint8_t>(midiBytes[0]);
        const auto statusType = static_cast<uint8_t>(status & 0xF0U);
        const auto ch = static_cast<uint8_t>(status & 0x0FU);
        if ((statusType == 0xB0U || statusType == 0x90U || statusType == 0x80U)
            && ch != transmitChannel_)
        {
            if (auto decodedOther = decodeMIDI(midiBytes, ch); decodedOther.has_value())
            {
                transmitChannel_ = ch;
                mcObserved_ = false;
                return ingestMIDI(midiBytes);
            }
        }
    }

    // Fallback for read-only observation when a physical unit is booted in MC mode (Pitch Bend / Touch).
    const auto mc = decodeMCObservationMIDI(midiBytes);
    if (!mc.has_value())
    {
        return std::nullopt;
    }

    mcObserved_ = true;
    applyMcObservation(*mc);
    return mc;
}

MotorGateDecision XTouchCompactSimulator::requestMotorFader(
    int faderIndex,
    uint8_t targetValue,
    qint64 nowMs,
    bool isRemote)
{
    if (faderIndex >= 1 && faderIndex <= kFaderCount && targetValue < 128U)
    {
        state_.faderTargets[static_cast<std::size_t>(faderIndex - 1)] = targetValue;
    }

    if (isRemote)
    {
        return MotorGateDecision{
            MotorDecisionKind::DeniedRemote,
            false,
            {},
            QStringLiteral("remote_motor_cc_forbidden"),
            0};
    }

    if (state_.listenOnly)
    {
        return MotorGateDecision{
            MotorDecisionKind::DeniedRecallDisabled,
            false,
            {},
            QStringLiteral("listen_only"),
            0};
    }

    const MotorGateDecision decision =
        motorGate_.evaluateMotorCommand(faderIndex, targetValue, nowMs, isRemote, receiveChannel_);

    if (decision.allowed)
    {
        (void)applyRxMIDI(decision.midiBytes, false);
        motorGate_.recordTransportReceipt(faderIndex, targetValue, true, nowMs);
    }

    syncStateFromGate();
    return decision;
}

MotorGateDecision XTouchCompactSimulator::requestLayerChange(Layer targetLayer, bool isRemote)
{
    if (isRemote)
    {
        return MotorGateDecision{
            MotorDecisionKind::DeniedRemote,
            false,
            {},
            QStringLiteral("remote_program_change_forbidden"),
            0};
    }

    if (state_.listenOnly)
    {
        return MotorGateDecision{
            MotorDecisionKind::DeniedRecallDisabled,
            false,
            {},
            QStringLiteral("listen_only"),
            0};
    }

    const MotorGateDecision decision =
        motorGate_.requestLayerAssertion(targetLayer, isRemote, receiveChannel_);
    if (decision.allowed)
    {
        (void)applyRxMIDI(decision.midiBytes, false);
    }

    syncStateFromGate();
    return decision;
}

QByteArray XTouchCompactSimulator::setButtonLed(
    int buttonIndex,
    ButtonLight light,
    bool isRemote)
{
    if (state_.listenOnly)
    {
        return {};
    }

    const QByteArray bytes = encodeButtonLed(buttonIndex, light, receiveChannel_, lightProtocol_);
    if (bytes.isEmpty() || !motorGate_.validateOutboundMessage(bytes, isRemote))
    {
        return {};
    }

    (void)applyRxMIDI(bytes, isRemote);
    return bytes;
}

QByteArray XTouchCompactSimulator::setEncoderRing(
    int encoderIndex,
    const RingDisplay& display,
    bool isRemote)
{
    if (state_.listenOnly)
    {
        return {};
    }

    const QByteArray bytes = encodeEncoderRing(encoderIndex, display, receiveChannel_);
    if (bytes.isEmpty() || !motorGate_.validateOutboundMessage(bytes, isRemote))
    {
        return {};
    }

    (void)applyRxMIDI(bytes, isRemote);
    return bytes;
}

QByteArray XTouchCompactSimulator::setEncoderRingStyle(
    int encoderIndex,
    RingStyle style,
    bool isRemote)
{
    if (state_.listenOnly)
    {
        return {};
    }

    const QByteArray bytes = encodeEncoderRingStyle(encoderIndex, style, receiveChannel_);
    if (bytes.isEmpty() || !motorGate_.validateOutboundMessage(bytes, isRemote))
    {
        return {};
    }

    (void)applyRxMIDI(bytes, isRemote);
    return bytes;
}

bool XTouchCompactSimulator::applyRxMIDI(const QByteArray& midiBytes, bool isRemote)
{
    if (midiBytes.isEmpty() || !motorGate_.validateOutboundMessage(midiBytes, isRemote))
    {
        return false;
    }

    const auto status = static_cast<uint8_t>(midiBytes[0]);
    const auto statusType = static_cast<uint8_t>(status & 0xF0U);
    const auto channel = static_cast<uint8_t>(status & 0x0FU);
    if (channel != receiveChannel_)
    {
        return false;
    }

    if (statusType == 0xB0U && midiBytes.size() == 3)
    {
        const auto controller = static_cast<uint8_t>(midiBytes[1]);
        const auto value = static_cast<uint8_t>(midiBytes[2]);
        if (value >= 128U)
        {
            return false;
        }

        if (controller >= kRxMotorFaderCCBase
            && controller <= static_cast<uint8_t>(kRxMotorFaderCCBase + kFaderCount - 1))
        {
            const int faderIndex = static_cast<int>(controller - kRxMotorFaderCCBase) + 1;
            if (motorGate_.isTouched(faderIndex))
            {
                ++ignoredMotorCommands_;
                return false;
            }
            state_.faderValues[static_cast<std::size_t>(faderIndex - 1)] = value;
            return true;
        }

        if (controller >= kRxEncoderRingStyleCCBase
            && controller <= static_cast<uint8_t>(kRxEncoderRingStyleCCBase + kEncoderCount - 1))
        {
            if (value > static_cast<uint8_t>(RingStyle::Trim))
            {
                return false;
            }
            const auto idx = static_cast<std::size_t>(controller - kRxEncoderRingStyleCCBase);
            state_.encoderRingStyles[idx] = static_cast<RingStyle>(value);
            state_.encoderRings[idx] =
                RingDisplay::position(RingDisplay::ringSegmentForValue(state_.encoderValues[idx]));
            return true;
        }

        if (controller >= kRxEncoderRingValueCCBase
            && controller <= static_cast<uint8_t>(kRxEncoderRingValueCCBase + kEncoderCount - 1))
        {
            const auto display = RingDisplay::fromEncodedValue(value);
            if (!display.has_value())
            {
                return false;
            }
            const auto idx = static_cast<std::size_t>(controller - kRxEncoderRingValueCCBase);
            state_.encoderRings[idx] = *display;
            return true;
        }
        return false;
    }

    if (statusType == 0x90U && midiBytes.size() == 3)
    {
        const auto note = static_cast<uint8_t>(midiBytes[1]);
        const auto velocity = static_cast<uint8_t>(midiBytes[2]);
        if (note >= static_cast<uint8_t>(kButtonCount))
        {
            return false;
        }
        const auto light = buttonLightFromVelocity(velocity, lightProtocol_);
        if (!light.has_value())
        {
            return false;
        }
        state_.buttonLeds[static_cast<std::size_t>(note)] = *light;
        return true;
    }

    if (statusType == 0xC0U && midiBytes.size() == 2)
    {
        const auto program = static_cast<uint8_t>(midiBytes[1]);
        if (program > kLayerBProgramChange)
        {
            return false;
        }
        setPhysicalLayer(program == kLayerAProgramChange ? Layer::LayerA : Layer::LayerB);
        return true;
    }

    return false;
}

void XTouchCompactSimulator::reset()
{
    state_ = XTouchCompactState{};
    physicalLayer_ = Layer::LayerA;
    mcObserved_ = false;
    ignoredMotorCommands_ = 0;
    firmwareFaderCycles_ = 0;
    motorGate_.reset(false);
    syncStateFromGate();
}

void XTouchCompactSimulator::syncStateFromGate() noexcept
{
    state_.observedLayer = motorGate_.observedLayer();
    state_.desiredLayer = motorGate_.desiredLayer();
    state_.layerMismatch = motorGate_.layerMismatch();
    state_.motorRecallEnabled = motorGate_.recallEnabled();
    for (int i = 1; i <= kFaderCount; ++i)
    {
        state_.faderTouched[static_cast<std::size_t>(i - 1)] = motorGate_.isTouched(i);
    }
}

astro::plugins::ControlProfile makeXTouchCompactControlProfile(
    uint8_t transmitChannel,
    uint8_t receiveChannel,
    ButtonLightProtocol lightProtocol)
{
    const uint8_t txCh = transmitChannel < 16U ? transmitChannel : 0U;
    const uint8_t rxCh = receiveChannel < 16U ? receiveChannel : 0U;

    astro::plugins::ControlProfile profile;
    profile.id = QStringLiteral("xtouch.compact.standard.hardware");
    profile.version = QStringLiteral("1.4");

    struct ControlGroupSpec
    {
        const char* kindName;
        int count;
        bool absolute;
        bool encoderFeedback;
        bool buttonFeedback;
    };

    constexpr std::array<ControlGroupSpec, 7> kGroups = {{
        {"fader", kFaderCount, true, false, false},
        {"touch", kFaderCount, false, false, false},
        {"encoder", kEncoderCount, true, true, false},
        {"push", kEncoderCount, false, false, false},
        {"button", kButtonCount, false, false, true},
        {"expression", 1, true, false, false},
        {"footswitch", 1, false, false, false},
    }};

    for (const Layer layer : {Layer::LayerA, Layer::LayerB})
    {
        const QString layerPrefix = layerToString(layer);
        for (const auto& group : kGroups)
        {
            for (int index = 1; index <= group.count; ++index)
            {
                astro::plugins::ControlDescriptor desc;
                desc.id = QStringLiteral("%1.%2.%3")
                              .arg(layerPrefix, QLatin1String(group.kindName))
                              .arg(index);
                desc.inputKind = group.absolute ? astro::plugins::ControlInputKind::Absolute
                                                : astro::plugins::ControlInputKind::Button;
                desc.encoding = group.absolute ? astro::plugins::ControlEncoding::Scalar
                                               : astro::plugins::ControlEncoding::Boolean;
                if (group.absolute)
                {
                    desc.range = astro::plugins::ControlValueRange{0.0, 127.0, 1.0};
                }
                if (group.encoderFeedback)
                {
                    desc.feedbackRange = astro::plugins::ControlValueRange{0.0, 28.0, 1.0};
                    desc.feedbackKinds.append(astro::plugins::ControlFeedbackKind::Value);
                }
                else if (group.buttonFeedback)
                {
                    desc.feedbackKinds.append(astro::plugins::ControlFeedbackKind::Indicator);
                }
                // Decision D35: Hardware profile never accepts remote input injection.
                desc.acceptsInput = false;
                profile.controls.append(std::move(desc));
            }
        }
    }

    profile.capabilities = {
        QStringLiteral("hardware"),
        QStringLiteral("controls.stable_ids"),
        QStringLiteral("controls.layered"),
        QStringLiteral("controls.input_declared"),
        QStringLiteral("input.absolute"),
        QStringLiteral("input.button"),
        QStringLiteral("feedback.value"),
        QStringLiteral("feedback.indicator"),
        QStringLiteral("feedback.unsequenced"),
        QStringLiteral("input.independent_sequence"),
        QStringLiteral("events.writer_id"),
        QStringLiteral("x.xtouch.tx_%1.rx_%2.led_%3")
            .arg(static_cast<int>(txCh) + 1)
            .arg(static_cast<int>(rxCh) + 1)
            .arg(buttonLightProtocolToString(lightProtocol))};

    return profile;
}

astro::workspace::ConsoleWorkspaceProfile makeXTouchCompactWorkspaceProfile()
{
    astro::workspace::ConsoleWorkspaceProfile profile;
    profile.deviceId = QStringLiteral("xtouch-compact");
    profile.displayName = QStringLiteral("Behringer X-Touch Compact");

    for (int fader = 1; fader <= kFaderCount; ++fader)
    {
        astro::workspace::ControlBinding binding;
        binding.controlId = QStringLiteral("a.fader.%1").arg(fader);
        binding.parameterId = (fader == kFaderCount)
                                  ? QStringLiteral("master.gain")
                                  : QStringLiteral("channel.%1.level").arg(fader);
        binding.label = (fader == kFaderCount) ? QStringLiteral("Master Fader")
                                               : QStringLiteral("Fader %1").arg(fader);
        binding.minValue = 0.0;
        binding.maxValue = 1.0;
        binding.channel = 1;
        profile.defaultBindings.push_back(std::move(binding));
    }

    for (int encoder = 1; encoder <= kEncoderCount; ++encoder)
    {
        astro::workspace::ControlBinding binding;
        binding.controlId = QStringLiteral("a.encoder.%1").arg(encoder);
        binding.parameterId = QStringLiteral("encoder.%1.value").arg(encoder);
        binding.label = QStringLiteral("Encoder %1").arg(encoder);
        binding.minValue = 0.0;
        binding.maxValue = 1.0;
        binding.channel = 1;
        profile.defaultBindings.push_back(std::move(binding));
    }

    for (int slot = 1; slot <= 8; ++slot)
    {
        astro::workspace::ControlBinding binding;
        binding.controlId = QStringLiteral("a.button.%1").arg(slot);
        binding.parameterId = QStringLiteral("agent.slot.%1").arg(slot);
        binding.label = QStringLiteral("Agent Slot %1").arg(slot);
        binding.minValue = 0.0;
        binding.maxValue = 1.0;
        binding.channel = 1;
        profile.defaultBindings.push_back(std::move(binding));
    }

    return profile;
}

} // namespace astro::devices::xtouch_compact
