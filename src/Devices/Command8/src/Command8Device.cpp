#include "AstroController/Devices/Command8/Command8Device.h"

#include <algorithm>
#include <bit>
#include <cmath>

namespace astro::devices::command8
{

namespace
{

constexpr const char* kDeviceId = "command8";

bool validStrip(int stripIndex) noexcept
{
    return stripIndex >= 0 && stripIndex < kStripCount;
}

} // namespace

Command8Simulator::Command8Simulator(Command8MotorGateConfig gateConfig) : motorGate_(gateConfig)
{
    initDefaultState();
}

void Command8Simulator::initDefaultState()
{
    state_ = Command8State{};
    for (int s = 0; s < kStripCount; ++s)
    {
        const auto idx = static_cast<std::size_t>(s);
        state_.faderPositions01[idx] = 0.0;
        state_.faderTargets01[idx] = 0.0;
        state_.faderTouched[idx] = false;
        state_.encoderValues01[idx] = 0.5;
        state_.encoderRingModes[idx] = Command8RingMode::Pan;
        state_.encoderRingMasks[idx] = ringBitmaskForValue(0.5, Command8RingMode::Pan);
        state_.meterLevels[idx] = 0;
        state_.stripSelectGreenLeds[idx] = false;
        state_.stripRecArmLeds[idx] = false;
        state_.lcdTopCells[idx] = formatLcdCellText(QStringLiteral("CH %1").arg(s + 1));
        state_.lcdBottomCells[idx] = formatLcdCellText(QStringLiteral("PAN 0"));
        motorGate_.updateObservedPosition(s, 0.0);
        motorGate_.setTouched(s, false);
    }

    state_.buttonStates.clear();
    state_.buttonLedStates.clear();
    for (const auto& info : buttonCatalog())
    {
        state_.buttonStates.insert(info.id, false);
        if (info.hasLed)
        {
            state_.buttonLedStates.insert(info.id, false);
        }
    }

    state_.online = false;
    state_.lastHeartbeatMs = -1;
    state_.connected = true;
    state_.listenOnly = true;
    state_.motorRecallEnabled = false;
    motorGate_.setRecallEnabled(false);
    motorGate_.resetMotionState();
}

bool Command8Simulator::applyMockFeedback(const QByteArray& bytes, qint64 nowMs)
{
    if (bytes.size() == 3 && static_cast<uint8_t>(bytes[0]) == kStatusControlChange)
    {
        const auto event = decodeMIDI(bytes);
        if (!event || event->kind != Command8DecodedEvent::Kind::FaderMove ||
            state_.faderTouched[event->stripIndex])
        {
            return false;
        }
        state_.faderPositions01[event->stripIndex] = event->normalizedValue;
        state_.faderTargets01[event->stripIndex] = event->normalizedValue;
        return true;
    }
    if (!isSafeDisplayMessage(bytes))
    {
        return false;
    }
    if (static_cast<uint8_t>(bytes[0]) == kStatusSysExStart)
    {
        const auto address = static_cast<uint8_t>(bytes[4]);
        const auto strip = address & 7;
        if (bytes[3] == kSysExCommandRing)
        {
            state_.encoderRingMasks[strip] = static_cast<uint16_t>(((address >> 3) << 7) | bytes[5]);
            return true;
        }
        const auto row = address & 0x78;
        if ((row != kLcdTopRowBase && row != kLcdBottomRowBase) || bytes[5] != 0x7F || bytes[6] != 0)
        {
            return false;
        }
        const auto text = QString::fromLatin1(bytes.constData() + 7, kLcdCellChars);
        if (formatLcdCellText(text) != text)
        {
            return false;
        }
        (row == kLcdTopRowBase ? state_.lcdTopCells : state_.lcdBottomCells)[strip] = text;
        return true;
    }
    const auto note = static_cast<uint8_t>(bytes[1]);
    const auto value = static_cast<uint8_t>(bytes[2]);
    if (note == kHeartbeatNote && value == kHeartbeatVelocity)
    {
        state_.online = true;
        state_.lastHeartbeatMs = nowMs;
        return true;
    }
    if ((note & kMeterNoteFlag) && value < kStripCount)
    {
        state_.meterLevels[value] = static_cast<uint8_t>(std::popcount(static_cast<unsigned>(note & 0x3F)));
        return true;
    }
    const auto index = static_cast<uint8_t>(value & kVelocitySubIdMask);
    const bool lit = (value & kVelocityActiveBit) != 0;
    if (index < kStripCount && (note == kNoteStripSelectGreenLed || note == kNoteStripRecArmLed))
    {
        (note == kNoteStripSelectGreenLed ? state_.stripSelectGreenLeds : state_.stripRecArmLeds)[index] = lit;
        return true;
    }
    if (const auto info = buttonInfoByMatrix(note, index); info && info->hasLed)
    {
        state_.buttonLedStates[info->id] = lit;
        return true;
    }
    return false;
}

void Command8Simulator::setConnected(bool connected) noexcept
{
    state_.connected = connected;
    if (!connected)
    {
        state_.online = false;
        motorGate_.resetMotionState();
    }
}

void Command8Simulator::setListenOnly(bool listenOnly) noexcept
{
    state_.listenOnly = listenOnly;
    if (listenOnly)
    {
        state_.motorRecallEnabled = false;
        motorGate_.setRecallEnabled(false);
    }
}

void Command8Simulator::setMotorRecallEnabled(bool enabled) noexcept
{
    state_.motorRecallEnabled = enabled;
    if (enabled)
    {
        state_.listenOnly = false;
    }
    motorGate_.setRecallEnabled(enabled);
}

void Command8Simulator::reset()
{
    initDefaultState();
    recentInputEvents_.clear();
    nextSequence_ = 1;
}

void Command8Simulator::recordInputEvent(const QString& controlId, astro::kit::InputKind kind,
                                         astro::kit::DeviceValue value, qint64 nowMs)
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

QByteArray Command8Simulator::pressButton(const QString& buttonId, bool pressed, qint64 nowMs)
{
    const auto info = buttonInfoById(buttonId);
    if (!info.has_value())
    {
        return {};
    }
    state_.buttonStates.insert(info->id, pressed);
    recordInputEvent(info->id, astro::kit::InputKind::Button,
                     astro::kit::DeviceValue::fromBoolean(pressed), nowMs);
    return encodeButtonMatrix(info->note, info->subId, pressed);
}

QByteArray Command8Simulator::turnEncoder(int stripIndex, int delta, qint64 nowMs)
{
    if (!validStrip(stripIndex) || delta == 0)
    {
        return {};
    }
    const int clampedDelta = std::clamp(delta, -63, 63);
    const auto idx = static_cast<std::size_t>(stripIndex);
    const double nextVal = std::clamp(
        state_.encoderValues01[idx] + static_cast<double>(clampedDelta) * 0.04, 0.0, 1.0);
    state_.encoderValues01[idx] = nextVal;
    state_.encoderRingMasks[idx] = ringBitmaskForValue(nextVal, state_.encoderRingModes[idx]);
    recordInputEvent(encoderControlId(stripIndex), astro::kit::InputKind::Encoder,
                     astro::kit::DeviceValue::fromDelta(static_cast<double>(clampedDelta)), nowMs);
    return encodeEncoderDelta(stripIndex, clampedDelta);
}

QByteArray Command8Simulator::moveFader(int stripIndex, double normalized01, qint64 nowMs)
{
    if (!validStrip(stripIndex) || !std::isfinite(normalized01))
    {
        return {};
    }
    const double clamped = std::clamp(normalized01, 0.0, 1.0);
    const auto idx = static_cast<std::size_t>(stripIndex);
    state_.faderPositions01[idx] = clamped;
    motorGate_.updateObservedPosition(stripIndex, clamped);
    recordInputEvent(faderControlId(stripIndex), astro::kit::InputKind::Fader,
                     astro::kit::DeviceValue::fromNormalized(clamped), nowMs);
    return encodeMotorFader(stripIndex, clamped);
}

QByteArray Command8Simulator::touchFader(int stripIndex, bool touched, qint64 nowMs)
{
    if (!validStrip(stripIndex))
    {
        return {};
    }
    const auto idx = static_cast<std::size_t>(stripIndex);
    state_.faderTouched[idx] = touched;
    motorGate_.setTouched(stripIndex, touched);
    recordInputEvent(faderTouchControlId(stripIndex), astro::kit::InputKind::Touch,
                     astro::kit::DeviceValue::fromBoolean(touched), nowMs);
    return encodeFaderTouch(stripIndex, touched);
}

QByteArray Command8Simulator::pressFootSwitch(bool pressed, qint64 nowMs)
{
    recordInputEvent(QStringLiteral("foot-switch"), astro::kit::InputKind::Switch,
                     astro::kit::DeviceValue::fromBoolean(pressed), nowMs);
    return encodeButtonMatrix(0x00, kSubIdFootSwitch, pressed);
}

QByteArray Command8Simulator::sendHeartbeat(qint64 nowMs)
{
    state_.online = true;
    state_.lastHeartbeatMs = nowMs;
    return encodeHeartbeat();
}

std::optional<Command8DecodedEvent> Command8Simulator::applyIncomingMIDI(const QByteArray& bytes,
                                                                         qint64 nowMs)
{
    const auto decoded = decodeMIDI(bytes);
    if (!decoded.has_value())
    {
        return std::nullopt;
    }

    switch (decoded->kind)
    {
    case Command8DecodedEvent::Kind::Heartbeat:
        state_.online = true;
        state_.lastHeartbeatMs = nowMs;
        break;
    case Command8DecodedEvent::Kind::Button:
        state_.buttonStates.insert(decoded->controlId, decoded->pressed);
        recordInputEvent(decoded->controlId, astro::kit::InputKind::Button,
                         astro::kit::DeviceValue::fromBoolean(decoded->pressed), nowMs);
        break;
    case Command8DecodedEvent::Kind::FootSwitch:
        recordInputEvent(decoded->controlId, astro::kit::InputKind::Switch,
                         astro::kit::DeviceValue::fromBoolean(decoded->pressed), nowMs);
        break;
    case Command8DecodedEvent::Kind::FaderTouch:
        if (validStrip(decoded->stripIndex))
        {
            const auto idx = static_cast<std::size_t>(decoded->stripIndex);
            state_.faderTouched[idx] = decoded->pressed;
            motorGate_.setTouched(decoded->stripIndex, decoded->pressed);
            recordInputEvent(decoded->controlId, astro::kit::InputKind::Touch,
                             astro::kit::DeviceValue::fromBoolean(decoded->pressed), nowMs);
        }
        break;
    case Command8DecodedEvent::Kind::FaderMove:
        if (validStrip(decoded->stripIndex))
        {
            const auto idx = static_cast<std::size_t>(decoded->stripIndex);
            state_.faderPositions01[idx] = decoded->normalizedValue;
            motorGate_.updateObservedPosition(decoded->stripIndex, decoded->normalizedValue);
            recordInputEvent(decoded->controlId, astro::kit::InputKind::Fader,
                             astro::kit::DeviceValue::fromNormalized(decoded->normalizedValue),
                             nowMs);
        }
        break;
    case Command8DecodedEvent::Kind::EncoderTurn:
        if (validStrip(decoded->stripIndex))
        {
            const auto idx = static_cast<std::size_t>(decoded->stripIndex);
            const double nextVal = std::clamp(
                state_.encoderValues01[idx] + static_cast<double>(decoded->relativeDelta) * 0.04,
                0.0, 1.0);
            state_.encoderValues01[idx] = nextVal;
            state_.encoderRingMasks[idx] =
                ringBitmaskForValue(nextVal, state_.encoderRingModes[idx]);
            recordInputEvent(
                decoded->controlId, astro::kit::InputKind::Encoder,
                astro::kit::DeviceValue::fromDelta(static_cast<double>(decoded->relativeDelta)),
                nowMs);
        }
        break;
    case Command8DecodedEvent::Kind::Unknown:
        return std::nullopt;
    }

    return decoded;
}

FeedbackEncodeResult Command8Simulator::applyFeedback(const Command8FeedbackCommand& command,
                                                      bool isRemote, qint64 nowMs)
{
    const FeedbackEncodeResult result = motorGate_.encodeSafeFeedback(command, isRemote, nowMs);
    if (!result.allowed())
    {
        return result;
    }

    switch (command.kind)
    {
    case Command8FeedbackCommand::Kind::Heartbeat:
        state_.online = true;
        state_.lastHeartbeatMs = nowMs;
        break;
    case Command8FeedbackCommand::Kind::ButtonLed:
        state_.buttonLedStates.insert(command.buttonId, command.ledOn);
        break;
    case Command8FeedbackCommand::Kind::StripSelectGreenLed:
        if (validStrip(command.stripIndex))
        {
            state_.stripSelectGreenLeds[static_cast<std::size_t>(command.stripIndex)] =
                command.ledOn;
        }
        break;
    case Command8FeedbackCommand::Kind::StripRecArmLed:
        if (validStrip(command.stripIndex))
        {
            state_.stripRecArmLeds[static_cast<std::size_t>(command.stripIndex)] = command.ledOn;
        }
        break;
    case Command8FeedbackCommand::Kind::Meter:
        if (validStrip(command.stripIndex))
        {
            state_.meterLevels[static_cast<std::size_t>(command.stripIndex)] =
                std::min<uint8_t>(command.meterLevel, static_cast<uint8_t>(kMaxMeterLevel));
        }
        break;
    case Command8FeedbackCommand::Kind::EncoderRing:
        if (validStrip(command.stripIndex))
        {
            state_.encoderRingMasks[static_cast<std::size_t>(command.stripIndex)] =
                static_cast<uint16_t>(command.ringMask & kEncoderRingMaskMax);
        }
        break;
    case Command8FeedbackCommand::Kind::LcdCell:
        if (validStrip(command.stripIndex))
        {
            const auto idx = static_cast<std::size_t>(command.stripIndex);
            if (command.lcdRow == 0)
            {
                state_.lcdTopCells[idx] = formatLcdCellText(command.lcdText);
            }
            else if (command.lcdRow == 1)
            {
                state_.lcdBottomCells[idx] = formatLcdCellText(command.lcdText);
            }
        }
        break;
    case Command8FeedbackCommand::Kind::MotorFader:
        if (validStrip(command.stripIndex))
        {
            const auto idx = static_cast<std::size_t>(command.stripIndex);
            state_.faderTargets01[idx] = std::clamp(command.faderTarget01, 0.0, 1.0);
            state_.faderPositions01[idx] = state_.faderTargets01[idx];
            motorGate_.updateObservedPosition(command.stripIndex, state_.faderPositions01[idx]);
        }
        break;
    case Command8FeedbackCommand::Kind::RawMidi:
        break;
    }

    return result;
}

FeedbackEncodeResult Command8Simulator::applyFeedback(const astro::kit::FeedbackCommand& command,
                                                      bool isRemote, qint64 nowMs)
{
    const FeedbackEncodeResult result = motorGate_.encodeSafeFeedback(command, isRemote, nowMs);
    if (!result.allowed())
    {
        return result;
    }

    const QString& controlId = command.key.controlId;
    if (const auto strip = parseStripIndexFromId(controlId, QStringLiteral("fader."));
        strip.has_value())
    {
        if (const auto target = motorGate_.lastAcceptedTarget(*strip); target.has_value())
        {
            const auto idx = static_cast<std::size_t>(*strip);
            state_.faderTargets01[idx] = *target;
            state_.faderPositions01[idx] = *target;
            motorGate_.updateObservedPosition(*strip, *target);
        }
    }
    else if (buttonInfoById(controlId).has_value())
    {
        const QByteArray& msg = result.messages.front();
        if (msg.size() == 3)
        {
            const bool lit = (static_cast<uint8_t>(msg[2]) & kVelocityActiveBit) != 0U;
            state_.buttonLedStates.insert(controlId, lit);
        }
    }
    else if (const auto strip = parseStripIndexFromId(controlId, QStringLiteral("meter."));
             strip.has_value())
    {
        uint8_t level = 0;
        if (command.value.kind == astro::kit::DeviceValueKind::Raw)
        {
            level =
                static_cast<uint8_t>(std::clamp<qint64>(command.value.rawValue, 0, kMaxMeterLevel));
        }
        else if (command.value.kind == astro::kit::DeviceValueKind::Normalized &&
                 std::isfinite(command.value.numericValue))
        {
            level = static_cast<uint8_t>(std::clamp(
                std::lround(command.value.numericValue * static_cast<double>(kMaxMeterLevel)), 0L,
                static_cast<long>(kMaxMeterLevel)));
        }
        state_.meterLevels[static_cast<std::size_t>(*strip)] = level;
    }
    else if (const auto strip = parseStripIndexFromId(controlId, QStringLiteral("ring."));
             strip.has_value())
    {
        if (command.value.kind == astro::kit::DeviceValueKind::Raw)
        {
            state_.encoderRingMasks[static_cast<std::size_t>(*strip)] = static_cast<uint16_t>(
                std::clamp<qint64>(command.value.rawValue, 0, kEncoderRingMaskMax));
        }
        else if (command.value.kind == astro::kit::DeviceValueKind::Normalized)
        {
            state_.encoderRingMasks[static_cast<std::size_t>(*strip)] =
                ringBitmaskForValue(command.value.numericValue, Command8RingMode::Pan);
        }
    }
    else if (const auto topStrip = parseStripIndexFromId(controlId, QStringLiteral("lcd.top."));
             topStrip.has_value())
    {
        state_.lcdTopCells[static_cast<std::size_t>(*topStrip)] =
            formatLcdCellText(command.value.textValue);
    }
    else if (const auto botStrip = parseStripIndexFromId(controlId, QStringLiteral("lcd.bottom."));
             botStrip.has_value())
    {
        state_.lcdBottomCells[static_cast<std::size_t>(*botStrip)] =
            formatLcdCellText(command.value.textValue);
    }

    return result;
}

MotorGateResult Command8Simulator::requestLocalRecall(int stripIndex, double target01, qint64 nowMs)
{
    const MotorGateResult result = motorGate_.requestLocalRecall(stripIndex, target01, nowMs);
    if (result.allowed() && validStrip(stripIndex))
    {
        const auto idx = static_cast<std::size_t>(stripIndex);
        state_.faderTargets01[idx] = std::clamp(target01, 0.0, 1.0);
        state_.faderPositions01[idx] = state_.faderTargets01[idx];
        motorGate_.updateObservedPosition(stripIndex, state_.faderPositions01[idx]);
    }
    return result;
}

void Command8Simulator::clearRecentInputEvents()
{
    recentInputEvents_.clear();
}

astro::plugins::ControlProfile makeCommand8ControlProfile(bool hardwareOrigin)
{
    using namespace astro::plugins;

    ControlProfile profile;
    profile.id = hardwareOrigin ? QStringLiteral("command8.native.hardware")
                                : QStringLiteral("command8.native.simulation");
    profile.version = hardwareOrigin ? QStringLiteral("1.4") : QStringLiteral("1.3");

    const bool acceptsInput = !hardwareOrigin;

    // 8 motorized touch faders (NO remote motor feedback, INV-03 / D35)
    for (int s = 0; s < kStripCount; ++s)
    {
        ControlDescriptor fader;
        fader.id = faderControlId(s);
        fader.inputKind = ControlInputKind::Absolute;
        fader.encoding = ControlEncoding::Scalar;
        fader.range = ControlValueRange{0.0, static_cast<double>(kFaderMax10Bit), 1.0};
        fader.acceptsInput = acceptsInput;
        profile.controls.push_back(std::move(fader));

        ControlDescriptor touch;
        touch.id = faderTouchControlId(s);
        touch.inputKind = ControlInputKind::Button;
        touch.encoding = ControlEncoding::Boolean;
        touch.acceptsInput = acceptsInput;
        if (!hardwareOrigin)
        {
            touch.hold = ControlHold{QJsonValue(false), ControlHold::kMaxHoldMs};
        }
        profile.controls.push_back(std::move(touch));

        ControlDescriptor encoder;
        encoder.id = encoderControlId(s);
        encoder.inputKind = ControlInputKind::Relative;
        encoder.encoding = ControlEncoding::SignedDelta;
        encoder.range = ControlValueRange{-63.0, 63.0, 1.0};
        encoder.acceptsInput = acceptsInput;
        profile.controls.push_back(std::move(encoder));
    }

    // 79 physical buttons (24 strip + 55 global)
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

    // Foot switch
    {
        ControlDescriptor foot;
        foot.id = QStringLiteral("foot-switch");
        foot.inputKind = ControlInputKind::Button;
        foot.encoding = ControlEncoding::Boolean;
        foot.acceptsInput = acceptsInput;
        profile.controls.push_back(std::move(foot));
    }

    // Output-only strip LEDs, meters, 11-LED encoder rings, and 2x8 LCD scribble strip cells
    for (int s = 0; s < kStripCount; ++s)
    {
        ControlDescriptor selGreen;
        selGreen.id = stripSelectGreenLedId(s);
        selGreen.inputKind = ControlInputKind::Button;
        selGreen.encoding = ControlEncoding::Boolean;
        selGreen.feedbackKinds = {ControlFeedbackKind::Indicator};
        selGreen.acceptsInput = false;
        profile.controls.push_back(std::move(selGreen));

        ControlDescriptor recArm;
        recArm.id = stripRecArmLedId(s);
        recArm.inputKind = ControlInputKind::Button;
        recArm.encoding = ControlEncoding::Boolean;
        recArm.feedbackKinds = {ControlFeedbackKind::Indicator};
        recArm.acceptsInput = false;
        profile.controls.push_back(std::move(recArm));

        ControlDescriptor meter;
        meter.id = meterControlId(s);
        meter.inputKind = ControlInputKind::Absolute;
        meter.encoding = ControlEncoding::Scalar;
        meter.range = ControlValueRange{0.0, static_cast<double>(kMaxMeterLevel), 1.0};
        meter.feedbackKinds = {ControlFeedbackKind::Value};
        meter.acceptsInput = false;
        profile.controls.push_back(std::move(meter));

        ControlDescriptor ring;
        ring.id = encoderRingControlId(s);
        ring.inputKind = ControlInputKind::Absolute;
        ring.encoding = ControlEncoding::Scalar;
        ring.range = ControlValueRange{0.0, static_cast<double>(kEncoderRingMaskMax), 1.0};
        ring.feedbackKinds = {ControlFeedbackKind::Value};
        ring.acceptsInput = false;
        profile.controls.push_back(std::move(ring));

        for (int row = 0; row < kLcdRowCount; ++row)
        {
            ControlDescriptor lcd;
            lcd.id = lcdCellControlId(row, s);
            lcd.inputKind = ControlInputKind::Button;
            lcd.encoding = ControlEncoding::Boolean;
            lcd.feedbackKinds = {ControlFeedbackKind::Indicator};
            lcd.acceptsInput = false;
            profile.controls.push_back(std::move(lcd));
        }
    }

    profile.capabilities = {
        hardwareOrigin ? QStringLiteral("hardware") : QStringLiteral("simulation"),
        QStringLiteral("controls.stable_ids"),
        QStringLiteral("controls.input_declared"),
        QStringLiteral("input.absolute"),
        QStringLiteral("input.relative"),
        QStringLiteral("input.button"),
        QStringLiteral("feedback.value"),
        QStringLiteral("feedback.indicator"),
        QStringLiteral("feedback.unsequenced"),
        QStringLiteral("input.independent_sequence"),
        QStringLiteral("events.writer_id"),
        QStringLiteral("x.command8.native.port1"),
    };
    if (!hardwareOrigin)
    {
        profile.capabilities.push_back(QStringLiteral("input.hold"));
    }

    return profile;
}

astro::workspace::ConsoleWorkspaceProfile makeCommand8WorkspaceProfile()
{
    using namespace astro::workspace;

    ConsoleWorkspaceProfile profile;
    profile.deviceId = QString::fromLatin1(kDeviceId);
    profile.displayName = QStringLiteral("Avid / Digidesign Command|8");
    for (int s = 0; s < kStripCount; ++s)
    {
        profile.defaultBindings.push_back({
            faderControlId(s),
            QStringLiteral("ch%1.level").arg(s + 1),
            QStringLiteral("Fader %1").arg(s + 1),
            0.0,
            1.0,
            false,
            1,
        });
        profile.defaultBindings.push_back({
            encoderControlId(s),
            QStringLiteral("ch%1.pan").arg(s + 1),
            QStringLiteral("Pan %1").arg(s + 1),
            0.0,
            1.0,
            false,
            1,
        });
    }
    profile.defaultBindings.push_back({QStringLiteral("transport.play"), QStringLiteral("play"),
                                       QStringLiteral("Play"), 0.0, 1.0, false, 1});
    profile.defaultBindings.push_back({QStringLiteral("transport.stop"), QStringLiteral("stop"),
                                       QStringLiteral("Stop"), 0.0, 1.0, false, 1});
    profile.defaultBindings.push_back({QStringLiteral("transport.rec"), QStringLiteral("record"),
                                       QStringLiteral("Rec"), 0.0, 1.0, false, 1});
    return profile;
}

} // namespace astro::devices::command8
