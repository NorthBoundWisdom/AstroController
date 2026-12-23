#include "AstroController/Devices/XTouchOne/XTouchOneDevice.h"

#include <algorithm>
#include <cmath>

namespace astro::devices::xtouch_one
{

namespace
{

constexpr const char* kDeviceId = "xtouch-one";

QString formatLcdLine(const QString& text)
{
    QString out(kLcdLineLength, QLatin1Char(' '));
    const int count = std::min<int>(kLcdLineLength, static_cast<int>(text.size()));
    for (int i = 0; i < count; ++i)
    {
        const ushort ch = text.at(i).unicode();
        out[i] = (ch >= 0x20 && ch <= 0x7E) ? QChar(ch) : QLatin1Char(' ');
    }
    return out;
}

} // namespace

XTouchOneSimulator::XTouchOneSimulator(XTouchOneMotorGateConfig gateConfig)
    : motorGate_(gateConfig)
{
    initButtonMaps();
    state_.connected = true;
    state_.listenOnly = true;
    state_.motorRecallEnabled = false;
    protocolMode_ = XTouchOneProtocolMode::Auto;
    lastMidiEncoderRaw_.reset();
    motorGate_.setRecallEnabled(false);
    motorGate_.updateObservedPosition(state_.faderPosition01);
}

void XTouchOneSimulator::initButtonMaps()
{
    state_.buttonStates.clear();
    state_.buttonLeds.clear();
    for (const auto& info : buttonCatalog())
    {
        state_.buttonStates.insert(info.button, false);
        if (info.hasLed)
        {
            state_.buttonLeds.insert(info.button, XTouchOneLedState::Off);
        }
    }
}

bool XTouchOneSimulator::applyMockFeedback(const QByteArray& bytes)
{
    // The virtual X-Touch One speaks MCU, just like the simulator's transmit path.
    if (bytes.size() == 2 && static_cast<uint8_t>(bytes[0]) == kStatusChannelPressure)
    {
        const auto level = static_cast<uint8_t>(bytes[1]);
        if (level > 12 && level != 0x0E)
        {
            return false;
        }
        state_.meterLevel = level == 0x0E ? kMaxMeterLevel : (level * kMaxMeterLevel + 6) / 12;
        return true;
    }
    if (bytes.size() == 15 && bytes.startsWith(QByteArray::fromHex("f000006614"))
        && static_cast<uint8_t>(bytes.back()) == 0xF7)
    {
        const auto offset = static_cast<uint8_t>(bytes[6]);
        if (bytes[5] == 0x72 && offset <= 7)
        {
            for (int i = 7; i < 14; ++i)
            {
                if (static_cast<uint8_t>(bytes[i]) > 127)
                {
                    return false;
                }
            }
            state_.lcdColorIndex = offset;
            return true;
        }
        if (bytes[5] != 0x12 || (offset != kLcdTopOffset && offset != kLcdBottomOffset))
        {
            return false;
        }
        const auto text = QString::fromLatin1(bytes.constData() + 7, kLcdLineLength);
        if (formatLcdLine(text) != text)
        {
            return false;
        }
        (offset == kLcdTopOffset ? state_.lcdTopLine : state_.lcdBottomLine) = text;
        return true;
    }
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
    if (status == kStatusControlChange)
    {
        if (address == kCcEncoderRing && (value & 0x0F) <= kMaxEncoderRingPos)
        {
            state_.encoderRingPos = value & 0x0F;
            return true;
        }
        if (address >= kCcSevenSegFirst && address <= kCcSevenSegLast)
        {
            const auto glyph = value & 0x3F;
            state_.sevenSegText[kCcSevenSegLast - address] = static_cast<char>(glyph < 32 ? glyph + '@' : glyph);
            return true;
        }
    }
    const auto button = buttonFromNote(address);
    if (button && state_.buttonLeds.contains(*button) &&
        (status == kStatusNoteOff ||
         (status == kStatusNoteOn && (value == kLedOff || value == kLedOn || value == kLedFlash))))
    {
        state_.buttonLeds[*button] = status == kStatusNoteOff
            ? XTouchOneLedState::Off
            : static_cast<XTouchOneLedState>(value);
        return true;
    }
    return false;
}

void XTouchOneSimulator::setConnected(bool connected) noexcept
{
    state_.connected = connected;
    if (!connected)
    {
        motorGate_.resetMotionState();
    }
}

void XTouchOneSimulator::setListenOnly(bool listenOnly) noexcept
{
    state_.listenOnly = listenOnly;
    if (listenOnly)
    {
        state_.motorRecallEnabled = false;
        motorGate_.setRecallEnabled(false);
    }
}

void XTouchOneSimulator::setMotorRecallEnabled(bool enabled) noexcept
{
    state_.motorRecallEnabled = enabled;
    if (enabled)
    {
        state_.listenOnly = false;
    }
    motorGate_.setRecallEnabled(enabled);
}

void XTouchOneSimulator::reset()
{
    state_ = XTouchOneState{};
    initButtonMaps();
    state_.connected = true;
    state_.listenOnly = true;
    state_.motorRecallEnabled = false;
    protocolMode_ = XTouchOneProtocolMode::Auto;
    lastMidiEncoderRaw_.reset();
    motorGate_.setRecallEnabled(false);
    motorGate_.setTouched(false);
    motorGate_.resetMotionState();
    motorGate_.updateObservedPosition(0.0);
    recentInputEvents_.clear();
    nextSequence_ = 1;
}

void XTouchOneSimulator::applySevenSegTextToState(const QString& text)
{
    state_.sevenSegText.fill(' ');
    const QByteArray latin1 = text.toLatin1();
    int cursor = 0;
    for (int i = 0; i < latin1.size() && cursor < kSevenSegDigitCount; ++i)
    {
        const char ch = latin1[i];
        if (ch == '.' && cursor > 0)
        {
            continue;
        }
        state_.sevenSegText[static_cast<std::size_t>(cursor)] =
            (static_cast<unsigned char>(ch) >= 0x20 && static_cast<unsigned char>(ch) <= 0x7E)
                ? ch
                : ' ';
        ++cursor;
    }
}

void XTouchOneSimulator::applyLcdLinesToState(
    const QString& topLine,
    const QString& bottomLine,
    uint8_t colorIndex)
{
    state_.lcdTopLine = formatLcdLine(topLine);
    state_.lcdBottomLine = formatLcdLine(bottomLine);
    state_.lcdColorIndex = static_cast<uint8_t>(colorIndex & 0x07);
}

void XTouchOneSimulator::recordInputEvent(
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

QByteArray XTouchOneSimulator::pressButton(XTouchOneButton button, bool pressed, qint64 nowMs)
{
    state_.buttonStates.insert(button, pressed);
    recordInputEvent(
        buttonControlId(button),
        astro::kit::InputKind::Button,
        astro::kit::DeviceValue::fromBoolean(pressed),
        nowMs);
    return encodeButtonInput(button, pressed);
}

QByteArray XTouchOneSimulator::turnEncoder(int delta, qint64 nowMs)
{
    if (delta == 0)
    {
        return {};
    }
    const int clampedDelta = std::clamp(delta, -63, 63);
    state_.encoderRingPos = std::clamp(
        state_.encoderRingPos + clampedDelta,
        0,
        static_cast<int>(kMaxEncoderRingPos));
    recordInputEvent(
        QStringLiteral("encoder.turn"),
        astro::kit::InputKind::Encoder,
        astro::kit::DeviceValue::fromDelta(static_cast<double>(clampedDelta)),
        nowMs);
    return encodeEncoderDelta(clampedDelta);
}

QByteArray XTouchOneSimulator::turnJog(int delta, qint64 nowMs)
{
    if (delta == 0)
    {
        return {};
    }
    const int clampedDelta = std::clamp(delta, -63, 63);
    state_.jogDelta = clampedDelta;
    recordInputEvent(
        QStringLiteral("jog"),
        astro::kit::InputKind::Jog,
        astro::kit::DeviceValue::fromDelta(static_cast<double>(clampedDelta)),
        nowMs);
    return encodeJogDelta(clampedDelta);
}

QByteArray XTouchOneSimulator::moveFader(double normalized01, qint64 nowMs)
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

QByteArray XTouchOneSimulator::touchFader(bool touched, qint64 nowMs)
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

std::optional<XTouchOneDecodedEvent> XTouchOneSimulator::applyIncomingMIDI(
    const QByteArray& bytes,
    qint64 nowMs)
{
    // Auto-latch native MIDI/CChg vs MCU protocol mode when unambiguous hardware messages arrive.
    if (bytes.size() == 3)
    {
        const auto status = static_cast<uint8_t>(bytes[0]);
        const auto kind = static_cast<uint8_t>(status & 0xF0);
        const auto data1 = static_cast<uint8_t>(bytes[1]);
        const auto data2 = static_cast<uint8_t>(bytes[2]);

        if (protocolMode_ == XTouchOneProtocolMode::Auto)
        {
            if ((kind == kStatusControlChange
                 && (data1 == kCcMidiFader || data1 == kCcMidiEncoder || data1 == kCcMidiJog
                     || data1 == kCcMidiFootSwitch))
                || ((kind == kStatusNoteOn || kind == kStatusNoteOff)
                    && (data1 == kNoteMidiFaderTouch
                        || (data1 < 35 && !buttonFromNote(data1).has_value()))))
            {
                protocolMode_ = XTouchOneProtocolMode::Midi;
            }
            else if (kind == kStatusControlChange
                     && (data1 == kCcMidiFaderTouch || (data1 < 35 && data1 != kCcEncoderTurn)))
            {
                protocolMode_ = XTouchOneProtocolMode::CChg;
            }
            else if (kind == kStatusPitchBend
                     || ((kind == kStatusNoteOn || kind == kStatusNoteOff)
                         && (data1 == kNoteFaderTouch || data1 == kNoteMasterFaderTouch
                             || (data1 >= 0x35 && data1 <= 0x65)))
                     || (kind == kStatusControlChange && (data1 == kCcEncoderTurn || data1 == kCcJogWheel)))
            {
                protocolMode_ = XTouchOneProtocolMode::Mcu;
            }
        }

        // Detect MidiRel / CChgRel mode automatically: consecutive identical 65 (+1) or 1 (-1)
        // packets on CC 80 cannot happen on an absolute encoder moving continuously.
        if (kind == kStatusControlChange && data1 == kCcMidiEncoder)
        {
            if ((protocolMode_ == XTouchOneProtocolMode::Midi
                 || protocolMode_ == XTouchOneProtocolMode::CChg)
                && (data2 == 65 || data2 == 1)
                && lastMidiEncoderRaw_.has_value()
                && *lastMidiEncoderRaw_ == data2)
            {
                protocolMode_ = (protocolMode_ == XTouchOneProtocolMode::CChg)
                    ? XTouchOneProtocolMode::CChgRel
                    : XTouchOneProtocolMode::MidiRel;
            }
            lastMidiEncoderRaw_ = data2;
        }
    }

    const auto decoded = decodeMIDI(bytes, protocolMode_);
    if (!decoded.has_value())
    {
        return std::nullopt;
    }

    switch (decoded->kind)
    {
    case XTouchOneDecodedEvent::Kind::Button:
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
    case XTouchOneDecodedEvent::Kind::FaderTouch:
        state_.faderTouched = decoded->pressed;
        motorGate_.setTouched(decoded->pressed);
        recordInputEvent(
            decoded->controlId,
            astro::kit::InputKind::Touch,
            astro::kit::DeviceValue::fromBoolean(decoded->pressed),
            nowMs);
        break;
    case XTouchOneDecodedEvent::Kind::FaderMove:
        state_.faderPosition01 = decoded->normalizedValue;
        motorGate_.updateObservedPosition(decoded->normalizedValue);
        recordInputEvent(
            decoded->controlId,
            astro::kit::InputKind::Fader,
            astro::kit::DeviceValue::fromNormalized(decoded->normalizedValue),
            nowMs);
        break;
    case XTouchOneDecodedEvent::Kind::EncoderTurn:
        if (decoded->isAbsoluteEncoder)
        {
            state_.encoderRingPos = std::clamp(
                static_cast<int>(std::lround(
                    decoded->normalizedValue * static_cast<double>(kMaxEncoderRingPos))),
                0,
                static_cast<int>(kMaxEncoderRingPos));
            recordInputEvent(
                decoded->controlId,
                astro::kit::InputKind::Encoder,
                astro::kit::DeviceValue::fromNormalized(decoded->normalizedValue),
                nowMs);
        }
        else
        {
            state_.encoderRingPos = std::clamp(
                state_.encoderRingPos + decoded->relativeDelta,
                0,
                static_cast<int>(kMaxEncoderRingPos));
            recordInputEvent(
                decoded->controlId,
                astro::kit::InputKind::Encoder,
                astro::kit::DeviceValue::fromDelta(static_cast<double>(decoded->relativeDelta)),
                nowMs);
        }
        break;
    case XTouchOneDecodedEvent::Kind::JogTurn:
        state_.jogDelta = decoded->relativeDelta;
        recordInputEvent(
            decoded->controlId,
            astro::kit::InputKind::Jog,
            astro::kit::DeviceValue::fromDelta(static_cast<double>(decoded->relativeDelta)),
            nowMs);
        break;
    case XTouchOneDecodedEvent::Kind::FootSwitch:
        recordInputEvent(
            decoded->controlId,
            astro::kit::InputKind::Switch,
            astro::kit::DeviceValue::fromBoolean(decoded->pressed),
            nowMs);
        break;
    case XTouchOneDecodedEvent::Kind::Unknown:
        return std::nullopt;
    }

    return decoded;
}

FeedbackEncodeResult XTouchOneSimulator::applyFeedback(
    const XTouchOneFeedbackCommand& command,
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
    case XTouchOneFeedbackCommand::Kind::ButtonLed:
        state_.buttonLeds.insert(command.button, command.ledState);
        break;
    case XTouchOneFeedbackCommand::Kind::EncoderRing:
        state_.encoderRingPos = std::min<int>(
            static_cast<int>(command.encoderRingPos),
            static_cast<int>(kMaxEncoderRingPos));
        break;
    case XTouchOneFeedbackCommand::Kind::SevenSeg:
        applySevenSegTextToState(command.sevenSegText);
        break;
    case XTouchOneFeedbackCommand::Kind::ScribbleStrip:
        applyLcdLinesToState(command.lcdTopLine, command.lcdBottomLine, command.lcdColorIndex);
        break;
    case XTouchOneFeedbackCommand::Kind::Meter:
        state_.meterLevel = command.meterClip
                                ? static_cast<int>(kMaxMeterLevel)
                                : std::min<int>(
                                      static_cast<int>(command.meterLevel),
                                      static_cast<int>(kMaxMeterLevel));
        break;
    case XTouchOneFeedbackCommand::Kind::MotorFader:
        state_.faderTarget01 = std::clamp(command.faderTarget01, 0.0, 1.0);
        state_.faderPosition01 = state_.faderTarget01;
        motorGate_.updateObservedPosition(state_.faderPosition01);
        break;
    case XTouchOneFeedbackCommand::Kind::RawMidi:
        break;
    }

    return result;
}

FeedbackEncodeResult XTouchOneSimulator::applyFeedback(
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
    else if (controlId == QLatin1String("encoder.turn") || controlId == QLatin1String("encoder.ring"))
    {
        const QByteArray& msg = result.messages.front();
        if (msg.size() == 3)
        {
            state_.encoderRingPos = static_cast<int>(static_cast<uint8_t>(msg[2]) & 0x0F);
        }
    }
    else if (controlId == QLatin1String("meter"))
    {
        if (const auto raw = command.value.asRaw(); raw.has_value())
        {
            state_.meterLevel = static_cast<int>(std::clamp<qint64>(*raw, 0, kMaxMeterLevel));
        }
        else if (const auto norm = command.value.asNormalized(); norm.has_value())
        {
            state_.meterLevel = static_cast<int>(
                std::lround(std::clamp(*norm, 0.0, 1.0) * static_cast<double>(kMaxMeterLevel)));
        }
    }
    else if (controlId == QLatin1String("seven_seg") || controlId == QLatin1String("segment-display"))
    {
        if (const auto text = command.value.asText(); text.has_value())
        {
            applySevenSegTextToState(*text);
        }
    }
    else if (controlId == QLatin1String("lcd"))
    {
        if (const auto text = command.value.asText(); text.has_value())
        {
            const QStringList lines = text->split(QLatin1Char('\n'));
            applyLcdLinesToState(lines.value(0), lines.value(1), state_.lcdColorIndex);
        }
    }
    else if (const auto btn = buttonFromId(controlId); btn.has_value())
    {
        const QByteArray& msg = result.messages.front();
        if (msg.size() == 3)
        {
            const auto vel = static_cast<uint8_t>(msg[2]);
            const XTouchOneLedState ledState = (vel == kLedOn)
                                                   ? XTouchOneLedState::On
                                                   : (vel == kLedFlash ? XTouchOneLedState::Flash
                                                                       : XTouchOneLedState::Off);
            state_.buttonLeds.insert(*btn, ledState);
        }
    }

    return result;
}

MotorGateResult XTouchOneSimulator::requestLocalRecall(double target01, qint64 nowMs)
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

void XTouchOneSimulator::clearRecentInputEvents()
{
    recentInputEvents_.clear();
}

astro::plugins::ControlProfile makeXTouchOneControlProfile(bool hardwareOrigin)
{
    using namespace astro::plugins;

    ControlProfile profile;
    profile.id = hardwareOrigin ? QStringLiteral("xtouch.one.mc.hardware")
                                : QStringLiteral("xtouch.one.mc.simulation");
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
        encoder.feedbackRange = ControlValueRange{0.0, static_cast<double>(kMaxEncoderRingPos), 1.0};
        encoder.feedbackKinds = {ControlFeedbackKind::Value};
        encoder.acceptsInput = acceptsInput;
        profile.controls.push_back(std::move(encoder));
    }

    {
        ControlDescriptor jog;
        jog.id = QStringLiteral("jog");
        jog.inputKind = ControlInputKind::Relative;
        jog.encoding = ControlEncoding::SignedDelta;
        jog.range = ControlValueRange{-63.0, 63.0, 1.0};
        jog.acceptsInput = acceptsInput;
        profile.controls.push_back(std::move(jog));
    }

    {
        // Display-only 8-segment LED meter (device never reports meter input).
        ControlDescriptor meter;
        meter.id = QStringLiteral("meter");
        meter.inputKind = ControlInputKind::Absolute;
        meter.encoding = ControlEncoding::Scalar;
        meter.range = ControlValueRange{0.0, static_cast<double>(kMaxMeterLevel), 1.0};
        meter.feedbackKinds = {ControlFeedbackKind::Value};
        meter.acceptsInput = false;
        profile.controls.push_back(std::move(meter));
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
        QStringLiteral("x.xtouch-one.mc.ch1"),
    };
    if (!hardwareOrigin)
    {
        profile.capabilities.push_back(QStringLiteral("input.hold"));
    }

    return profile;
}

astro::workspace::ConsoleWorkspaceProfile makeXTouchOneWorkspaceProfile()
{
    using namespace astro::workspace;

    ConsoleWorkspaceProfile profile;
    profile.deviceId = QString::fromLatin1(kDeviceId);
    profile.displayName = QStringLiteral("Behringer X-Touch One");
    profile.defaultBindings = {
        {QStringLiteral("fader"), QStringLiteral("level"), QStringLiteral("Fader"), 0.0, 1.0, false, 1},
        {QStringLiteral("encoder.turn"), QStringLiteral("pan"), QStringLiteral("Encoder"), 0.0, 1.0, false, 1},
        {QStringLiteral("jog"), QStringLiteral("scrub"), QStringLiteral("Jog Wheel"), 0.0, 1.0, false, 1},
        {buttonControlId(XTouchOneButton::Rec), QStringLiteral("rec"), QStringLiteral("Rec"), 0.0, 1.0, false, 1},
        {buttonControlId(XTouchOneButton::Solo), QStringLiteral("solo"), QStringLiteral("Solo"), 0.0, 1.0, false, 1},
        {buttonControlId(XTouchOneButton::Mute), QStringLiteral("mute"), QStringLiteral("Mute"), 0.0, 1.0, false, 1},
        {buttonControlId(XTouchOneButton::Select), QStringLiteral("select"), QStringLiteral("Select"), 0.0, 1.0, false, 1},
        {buttonControlId(XTouchOneButton::Play), QStringLiteral("play"), QStringLiteral("Play"), 0.0, 1.0, false, 1},
        {buttonControlId(XTouchOneButton::Stop), QStringLiteral("stop"), QStringLiteral("Stop"), 0.0, 1.0, false, 1},
        {buttonControlId(XTouchOneButton::Record), QStringLiteral("record"), QStringLiteral("Record"), 0.0, 1.0, false, 1},
    };
    return profile;
}

} // namespace astro::devices::xtouch_one
