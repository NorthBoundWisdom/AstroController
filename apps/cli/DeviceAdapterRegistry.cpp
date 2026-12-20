#include "DeviceAdapterRegistry.h"

#include "AstroController/ConsoleCapture/CaptureSession.h"
#include "AstroController/Devices/BCR2000/BCR2000Device.h"
#include "AstroController/Devices/Command8/Command8Device.h"
#include "AstroController/Devices/FaderPort/FaderPortDevice.h"
#include "AstroController/Devices/XTouchCompact/XTouchCompactDevice.h"
#include "AstroController/Devices/XTouchOne/XTouchOneDevice.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QStringList>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace astro::cli
{

namespace
{

using astro::host::DeviceDescriptor;
using astro::host::ISurfaceDeviceAdapter;
using astro::kit::DeviceInputEvent;
using astro::kit::DeviceSource;
using astro::kit::DeviceValue;
using astro::kit::InputKind;

uint8_t clampMidi7Bit(double v) noexcept
{
    if (!std::isfinite(v))
    {
        return 0;
    }
    const double clamped = std::clamp(std::round(v), 0.0, 127.0);
    return static_cast<uint8_t>(clamped);
}

astro::plugins::ControlProfile adaptHardwareProfileToSimulation(
    astro::plugins::ControlProfile profile,
    const QString& simulationProfileId)
{
    profile.id = simulationProfileId;
    profile.version = QStringLiteral("1.3");
    profile.capabilities.removeAll(QStringLiteral("hardware"));
    if (!profile.capabilities.contains(QStringLiteral("simulation")))
    {
        profile.capabilities.prepend(QStringLiteral("simulation"));
    }
    for (auto& control : profile.controls)
    {
        control.acceptsInput = true;
    }
    return profile;
}

bool isForbiddenMotorByteStream(const QByteArray& bytes) noexcept
{
    return bytes.isEmpty() || astro::capture::isMotorOutputMessage(bytes);
}

class FaderPortDeviceAdapter final : public ISurfaceDeviceAdapter
{
public:
    explicit FaderPortDeviceAdapter(bool hardwareOrigin)
        : hardwareOrigin_(hardwareOrigin)
    {
    }

    DeviceDescriptor descriptor() const override
    {
        DeviceDescriptor desc;
        desc.id = QStringLiteral("faderport");
        desc.displayName = QStringLiteral("PreSonus FaderPort v2");
        desc.matchRule = astro::devices::faderport::matchRule();
        desc.controlProfile = astro::devices::faderport::makeFaderPortControlProfile(hardwareOrigin_);
        desc.workspaceProfile = astro::devices::faderport::makeFaderPortWorkspaceProfile();
        return desc;
    }

    QJsonObject stateSnapshot() const override
    {
        const auto& st = sim_.state();
        QJsonArray pressedButtons;
        for (auto it = st.buttonStates.cbegin(); it != st.buttonStates.cend(); ++it)
        {
            if (it.value())
            {
                pressedButtons.append(astro::devices::faderport::buttonControlId(it.key()));
            }
        }

        QJsonObject litLeds;
        for (auto it = st.buttonLedStates.cbegin(); it != st.buttonLedStates.cend(); ++it)
        {
            if (it.value() != astro::devices::faderport::FaderPortLedState::Off)
            {
                litLeds.insert(
                    astro::devices::faderport::buttonControlId(it.key()),
                    it.value() == astro::devices::faderport::FaderPortLedState::On
                        ? QStringLiteral("on")
                        : QStringLiteral("flash"));
            }
        }

        return QJsonObject{
            {QStringLiteral("deviceId"), QStringLiteral("faderport")},
            {QStringLiteral("faderPosition01"), st.faderPosition01},
            {QStringLiteral("faderTarget01"), st.faderTarget01},
            {QStringLiteral("faderTouched"), st.faderTouched},
            {QStringLiteral("encoderValue"), st.encoderValue},
            {QStringLiteral("connected"), st.connected},
            {QStringLiteral("listenOnly"), st.listenOnly},
            {QStringLiteral("motorRecallEnabled"), st.motorRecallEnabled},
            {QStringLiteral("pressedButtons"), pressedButtons},
            {QStringLiteral("litLeds"), litLeds},
        };
    }

    bool applyLocalSimulatedInput(const QString& controlId, const QJsonValue& value) override
    {
        using namespace astro::devices::faderport;

        if (controlId == QLatin1String("fader"))
        {
            if (!value.isDouble() || !std::isfinite(value.toDouble()))
            {
                return false;
            }
            const double norm = std::clamp(
                value.toDouble() / static_cast<double>(kFaderMax14Bit),
                0.0,
                1.0);
            (void)sim_.moveFader(norm);
            return true;
        }
        if (controlId == QLatin1String("fader.touch"))
        {
            if (!value.isBool())
            {
                return false;
            }
            (void)sim_.touchFader(value.toBool());
            return true;
        }
        if (controlId == QLatin1String("foot-switch"))
        {
            if (!value.isBool())
            {
                return false;
            }
            (void)sim_.pressFootSwitch(value.toBool());
            return true;
        }
        if (controlId == QLatin1String("encoder.turn"))
        {
            if (!value.isDouble() || !std::isfinite(value.toDouble()))
            {
                return false;
            }
            (void)sim_.turnEncoder(static_cast<int>(std::lround(value.toDouble())));
            return true;
        }
        if (const auto btn = buttonFromId(controlId); btn.has_value())
        {
            if (!value.isBool())
            {
                return false;
            }
            (void)sim_.pressButton(*btn, value.toBool());
            return true;
        }
        return false;
    }

    std::optional<DeviceInputEvent> handleIncomingHardwareMIDI(
        const QByteArray& bytes,
        qint64 nowMs) override
    {
        using namespace astro::devices::faderport;

        const auto decoded = sim_.applyIncomingMIDI(bytes, nowMs);
        if (!decoded.has_value())
        {
            return std::nullopt;
        }

        DeviceInputEvent event;
        event.source = DeviceSource::Hardware;
        event.deviceId = QStringLiteral("faderport");
        event.controlId = decoded->controlId;
        event.timestampMs = nowMs;
        event.sequence = nextHardwareSeq_++;

        switch (decoded->kind)
        {
        case FaderPortDecodedEvent::Kind::Button:
            event.kind = InputKind::Button;
            event.value = DeviceValue::fromBoolean(decoded->pressed);
            return event;
        case FaderPortDecodedEvent::Kind::FootSwitch:
            event.kind = InputKind::Switch;
            event.value = DeviceValue::fromBoolean(decoded->pressed);
            return event;
        case FaderPortDecodedEvent::Kind::FaderTouch:
            event.kind = InputKind::Touch;
            event.value = DeviceValue::fromBoolean(decoded->pressed);
            return event;
        case FaderPortDecodedEvent::Kind::FaderMove:
            event.kind = InputKind::Fader;
            event.value = DeviceValue::fromRaw(static_cast<qint64>(decoded->raw14Bit));
            return event;
        case FaderPortDecodedEvent::Kind::EncoderTurn:
            event.kind = InputKind::Encoder;
            event.value = DeviceValue::fromDelta(static_cast<double>(decoded->relativeDelta));
            return event;
        case FaderPortDecodedEvent::Kind::Unknown:
            break;
        }
        return std::nullopt;
    }

    std::optional<QByteArray> encodeRemoteSafeFeedback(
        const QString& controlId,
        const QJsonValue& value,
        bool allowDisplay) const override
    {
        using namespace astro::devices::faderport;

        if (!allowDisplay)
        {
            return std::nullopt;
        }

        // Strict D32/D35 guard: remote feedback NEVER emits motor fader bytes.
        if (controlId == QLatin1String("fader") || controlId == QLatin1String("fader.motor"))
        {
            return std::nullopt;
        }

        const auto btn = buttonFromId(controlId);
        if (!btn.has_value())
        {
            return std::nullopt;
        }

        FaderPortLedState state = FaderPortLedState::Off;
        if (value.isBool())
        {
            state = value.toBool() ? FaderPortLedState::On : FaderPortLedState::Off;
        }
        else if (value.isString())
        {
            const QString mode = value.toString().trimmed().toLower();
            if (mode == QLatin1String("on"))
            {
                state = FaderPortLedState::On;
            }
            else if (mode == QLatin1String("flash") || mode == QLatin1String("blink"))
            {
                state = FaderPortLedState::Flash;
            }
            else if (mode == QLatin1String("off"))
            {
                state = FaderPortLedState::Off;
            }
            else
            {
                return std::nullopt;
            }
        }
        else if (value.isDouble() && std::isfinite(value.toDouble()))
        {
            state = value.toDouble() > 0.0 ? FaderPortLedState::On : FaderPortLedState::Off;
        }
        else
        {
            return std::nullopt;
        }

        const QByteArray encoded = encodeLed(*btn, state);
        if (isForbiddenMotorByteStream(encoded) || isMotorMessage(encoded))
        {
            return std::nullopt;
        }
        return encoded;
    }

private:
    bool hardwareOrigin_ = false;
    astro::devices::faderport::FaderPortSimulator sim_;
    quint64 nextHardwareSeq_ = 1;
};

class XTouchOneDeviceAdapter final : public ISurfaceDeviceAdapter
{
public:
    explicit XTouchOneDeviceAdapter(bool hardwareOrigin)
        : hardwareOrigin_(hardwareOrigin)
    {
    }

    DeviceDescriptor descriptor() const override
    {
        DeviceDescriptor desc;
        desc.id = QStringLiteral("xtouch-one");
        desc.displayName = QStringLiteral("Behringer X-Touch One");
        desc.matchRule = astro::devices::xtouch_one::matchRule();
        desc.controlProfile = astro::devices::xtouch_one::makeXTouchOneControlProfile(hardwareOrigin_);
        desc.workspaceProfile = astro::devices::xtouch_one::makeXTouchOneWorkspaceProfile();
        return desc;
    }

    QJsonObject stateSnapshot() const override
    {
        const auto& st = sim_.state();
        QString sevenSeg;
        sevenSeg.reserve(static_cast<qsizetype>(st.sevenSegText.size()));
        for (char c : st.sevenSegText)
        {
            sevenSeg.append(QLatin1Char(c));
        }

        return QJsonObject{
            {QStringLiteral("deviceId"), QStringLiteral("xtouch-one")},
            {QStringLiteral("faderPosition01"), st.faderPosition01},
            {QStringLiteral("faderTarget01"), st.faderTarget01},
            {QStringLiteral("faderTouched"), st.faderTouched},
            {QStringLiteral("encoderRingPos"), st.encoderRingPos},
            {QStringLiteral("jogDelta"), st.jogDelta},
            {QStringLiteral("sevenSegText"), sevenSeg},
            {QStringLiteral("lcdTopLine"), st.lcdTopLine},
            {QStringLiteral("lcdBottomLine"), st.lcdBottomLine},
            {QStringLiteral("lcdColorIndex"), static_cast<int>(st.lcdColorIndex)},
            {QStringLiteral("meterLevel"), st.meterLevel},
            {QStringLiteral("connected"), st.connected},
            {QStringLiteral("listenOnly"), st.listenOnly},
            {QStringLiteral("motorRecallEnabled"), st.motorRecallEnabled},
        };
    }

    bool applyLocalSimulatedInput(const QString& controlId, const QJsonValue& value) override
    {
        using namespace astro::devices::xtouch_one;

        if (controlId == QLatin1String("fader"))
        {
            if (!value.isDouble() || !std::isfinite(value.toDouble()))
            {
                return false;
            }
            const double norm = std::clamp(
                value.toDouble() / static_cast<double>(kFaderMax14Bit),
                0.0,
                1.0);
            (void)sim_.moveFader(norm);
            return true;
        }
        if (controlId == QLatin1String("fader.touch"))
        {
            if (!value.isBool())
            {
                return false;
            }
            (void)sim_.touchFader(value.toBool());
            return true;
        }
        if (controlId == QLatin1String("encoder.turn"))
        {
            if (!value.isDouble() || !std::isfinite(value.toDouble()))
            {
                return false;
            }
            (void)sim_.turnEncoder(static_cast<int>(std::lround(value.toDouble())));
            return true;
        }
        if (controlId == QLatin1String("jog"))
        {
            if (!value.isDouble() || !std::isfinite(value.toDouble()))
            {
                return false;
            }
            (void)sim_.turnJog(static_cast<int>(std::lround(value.toDouble())));
            return true;
        }
        if (const auto btn = buttonFromId(controlId); btn.has_value())
        {
            if (!value.isBool())
            {
                return false;
            }
            (void)sim_.pressButton(*btn, value.toBool());
            return true;
        }
        return false;
    }

    std::optional<DeviceInputEvent> handleIncomingHardwareMIDI(
        const QByteArray& bytes,
        qint64 nowMs) override
    {
        using namespace astro::devices::xtouch_one;

        const auto decoded = sim_.applyIncomingMIDI(bytes, nowMs);
        if (!decoded.has_value())
        {
            return std::nullopt;
        }

        DeviceInputEvent event;
        event.source = DeviceSource::Hardware;
        event.deviceId = QStringLiteral("xtouch-one");
        event.controlId = decoded->controlId;
        event.timestampMs = nowMs;
        event.sequence = nextHardwareSeq_++;

        switch (decoded->kind)
        {
        case XTouchOneDecodedEvent::Kind::Button:
            event.kind = InputKind::Button;
            event.value = DeviceValue::fromBoolean(decoded->pressed);
            return event;
        case XTouchOneDecodedEvent::Kind::FaderTouch:
            event.kind = InputKind::Touch;
            event.value = DeviceValue::fromBoolean(decoded->pressed);
            return event;
        case XTouchOneDecodedEvent::Kind::FaderMove:
            event.kind = InputKind::Fader;
            event.value = DeviceValue::fromRaw(static_cast<qint64>(decoded->raw14Bit));
            return event;
        case XTouchOneDecodedEvent::Kind::EncoderTurn:
            event.kind = InputKind::Encoder;
            event.value = DeviceValue::fromDelta(static_cast<double>(decoded->relativeDelta));
            return event;
        case XTouchOneDecodedEvent::Kind::JogTurn:
            event.kind = InputKind::Jog;
            event.value = DeviceValue::fromDelta(static_cast<double>(decoded->relativeDelta));
            return event;
        case XTouchOneDecodedEvent::Kind::FootSwitch:
            event.kind = InputKind::Switch;
            event.value = DeviceValue::fromBoolean(decoded->pressed);
            return event;
        case XTouchOneDecodedEvent::Kind::Unknown:
            break;
        }
        return std::nullopt;
    }

    std::optional<QByteArray> encodeRemoteSafeFeedback(
        const QString& controlId,
        const QJsonValue& value,
        bool allowDisplay) const override
    {
        using namespace astro::devices::xtouch_one;

        if (!allowDisplay)
        {
            return std::nullopt;
        }

        // Strict D32/D35 guard: remote feedback NEVER emits motor fader bytes.
        if (controlId == QLatin1String("fader") || controlId == QLatin1String("fader.motor"))
        {
            return std::nullopt;
        }

        const auto protoMode = sim_.protocolMode();
        const bool isMidiMode = (protoMode == XTouchOneProtocolMode::Midi
                                 || protoMode == XTouchOneProtocolMode::MidiRel);
        const bool isCcMode = (protoMode == XTouchOneProtocolMode::CChg
                               || protoMode == XTouchOneProtocolMode::CChgRel);
        const bool isNativeMidi = isMidiMode || isCcMode;

        QByteArray encoded;
        if (controlId == QLatin1String("encoder.turn")
            || controlId == QLatin1String("encoder.ring"))
        {
            if (!value.isDouble() || !std::isfinite(value.toDouble()))
            {
                return std::nullopt;
            }
            const auto pos = static_cast<uint8_t>(std::clamp(
                std::lround(value.toDouble()),
                0L,
                static_cast<long>(kMaxEncoderRingPos)));
            encoded = isNativeMidi ? encodeEncoderRingMidi(pos) : encodeEncoderRing(pos);
        }
        else if (controlId == QLatin1String("meter"))
        {
            if (!value.isDouble() || !std::isfinite(value.toDouble()))
            {
                return std::nullopt;
            }
            const auto lvl = static_cast<uint8_t>(std::clamp(
                std::lround(value.toDouble()),
                0L,
                static_cast<long>(kMaxMeterLevel)));
            encoded = isNativeMidi ? encodeMeterMidi(lvl) : encodeMeter(lvl);
        }
        else if (const auto btn = buttonFromId(controlId); btn.has_value())
        {
            XTouchOneLedState state = XTouchOneLedState::Off;
            if (value.isBool())
            {
                state = value.toBool() ? XTouchOneLedState::On : XTouchOneLedState::Off;
            }
            else if (value.isString())
            {
                const QString mode = value.toString().trimmed().toLower();
                if (mode == QLatin1String("on"))
                {
                    state = XTouchOneLedState::On;
                }
                else if (mode == QLatin1String("flash") || mode == QLatin1String("blink"))
                {
                    state = XTouchOneLedState::Flash;
                }
                else if (mode == QLatin1String("off"))
                {
                    state = XTouchOneLedState::Off;
                }
                else
                {
                    return std::nullopt;
                }
            }
            else if (value.isDouble() && std::isfinite(value.toDouble()))
            {
                state = value.toDouble() > 0.0 ? XTouchOneLedState::On : XTouchOneLedState::Off;
            }
            else
            {
                return std::nullopt;
            }
            encoded = isNativeMidi ? encodeLedMidi(*btn, state, isCcMode) : encodeLed(*btn, state);
        }
        else
        {
            return std::nullopt;
        }

        if (isForbiddenMotorByteStream(encoded) || isMotorMessage(encoded, protoMode))
        {
            return std::nullopt;
        }
        return encoded;
    }

private:
    bool hardwareOrigin_ = false;
    astro::devices::xtouch_one::XTouchOneSimulator sim_;
    quint64 nextHardwareSeq_ = 1;
};

class XTouchCompactDeviceAdapter final : public ISurfaceDeviceAdapter
{
public:
    explicit XTouchCompactDeviceAdapter(bool hardwareOrigin)
        : hardwareOrigin_(hardwareOrigin)
    {
    }

    DeviceDescriptor descriptor() const override
    {
        DeviceDescriptor desc;
        desc.id = QStringLiteral("xtouch-compact");
        desc.displayName = QStringLiteral("Behringer X-Touch Compact");
        desc.matchRule = astro::devices::xtouch_compact::matchRule();
        auto profile = astro::devices::xtouch_compact::makeXTouchCompactControlProfile();
        if (!hardwareOrigin_)
        {
            profile = adaptHardwareProfileToSimulation(
                std::move(profile),
                QStringLiteral("xtouch.compact.standard.simulation"));
        }
        desc.controlProfile = std::move(profile);
        desc.workspaceProfile = astro::devices::xtouch_compact::makeXTouchCompactWorkspaceProfile();
        return desc;
    }

    QJsonObject stateSnapshot() const override
    {
        const auto& st = sim_.state();
        QJsonArray faders;
        for (uint8_t v : st.faderValues)
        {
            faders.append(static_cast<int>(v));
        }
        QJsonArray touches;
        for (bool t : st.faderTouched)
        {
            touches.append(t);
        }
        QJsonArray encoders;
        for (uint8_t v : st.encoderValues)
        {
            encoders.append(static_cast<int>(v));
        }

        return QJsonObject{
            {QStringLiteral("deviceId"), QStringLiteral("xtouch-compact")},
            {QStringLiteral("observedLayer"),
             astro::devices::xtouch_compact::layerToString(st.observedLayer)},
            {QStringLiteral("desiredLayer"),
             astro::devices::xtouch_compact::layerToString(st.desiredLayer)},
            {QStringLiteral("layerMismatch"), st.layerMismatch},
            {QStringLiteral("listenOnly"), st.listenOnly},
            {QStringLiteral("motorRecallEnabled"), st.motorRecallEnabled},
            {QStringLiteral("faderValues"), faders},
            {QStringLiteral("faderTouched"), touches},
            {QStringLiteral("encoderValues"), encoders},
        };
    }

    bool applyLocalSimulatedInput(const QString& controlId, const QJsonValue& value) override
    {
        using namespace astro::devices::xtouch_compact;

        const QStringList parts = controlId.split(QLatin1Char('.'));
        if (parts.size() != 3)
        {
            return false;
        }

        Layer layer = Layer::Unknown;
        if (parts.at(0) == QLatin1String("a"))
        {
            layer = Layer::LayerA;
        }
        else if (parts.at(0) == QLatin1String("b"))
        {
            layer = Layer::LayerB;
        }
        else
        {
            return false;
        }

        bool ok = false;
        const int index = parts.at(2).toInt(&ok);
        if (!ok || index <= 0)
        {
            return false;
        }

        sim_.setPhysicalLayer(layer);
        const QString& kind = parts.at(1);
        if (kind == QLatin1String("fader"))
        {
            if (!value.isDouble() || index > kFaderCount)
            {
                return false;
            }
            return !sim_.simulateFaderMove(index, clampMidi7Bit(value.toDouble())).isEmpty();
        }
        if (kind == QLatin1String("touch"))
        {
            if (!value.isBool() || index > kFaderCount)
            {
                return false;
            }
            return !sim_.simulateFaderTouch(index, value.toBool()).isEmpty();
        }
        if (kind == QLatin1String("encoder"))
        {
            if (!value.isDouble() || index > kEncoderCount)
            {
                return false;
            }
            return !sim_.simulateEncoderTurn(index, clampMidi7Bit(value.toDouble())).isEmpty();
        }
        if (kind == QLatin1String("push"))
        {
            if (!value.isBool() || index > kEncoderCount)
            {
                return false;
            }
            return !sim_.simulateEncoderPush(index, value.toBool()).isEmpty();
        }
        if (kind == QLatin1String("button"))
        {
            if (!value.isBool() || index > kButtonCount)
            {
                return false;
            }
            return !sim_.simulateButtonPress(index, value.toBool()).isEmpty();
        }
        if (kind == QLatin1String("expression"))
        {
            return index == 1 && value.isDouble() && std::isfinite(value.toDouble());
        }
        if (kind == QLatin1String("footswitch"))
        {
            return index == 1 && value.isBool();
        }
        return false;
    }

    std::optional<DeviceInputEvent> handleIncomingHardwareMIDI(
        const QByteArray& bytes,
        qint64 nowMs) override
    {
        const auto decoded = sim_.ingestHardwareMIDI(bytes);
        if (!decoded.has_value())
        {
            return std::nullopt;
        }

        DeviceInputEvent event;
        event.source = DeviceSource::Hardware;
        event.deviceId = QStringLiteral("xtouch-compact");
        event.controlId = decoded->controlId();
        event.timestampMs = nowMs;
        event.sequence = nextHardwareSeq_++;

        using astro::devices::xtouch_compact::ControlKind;
        switch (decoded->kind)
        {
        case ControlKind::Fader:
            event.kind = InputKind::Fader;
            event.value = DeviceValue::fromRaw(static_cast<qint64>(decoded->value));
            break;
        case ControlKind::FaderTouch:
            event.kind = InputKind::Touch;
            event.value = DeviceValue::fromBoolean(decoded->isPressed.value_or(decoded->value >= 64));
            break;
        case ControlKind::Encoder:
        case ControlKind::Expression:
            event.kind = InputKind::Encoder;
            event.value = DeviceValue::fromRaw(static_cast<qint64>(decoded->value));
            break;
        case ControlKind::EncoderPush:
        case ControlKind::Button:
            event.kind = InputKind::Button;
            event.value = DeviceValue::fromBoolean(decoded->isPressed.value_or(decoded->value >= 64));
            break;
        case ControlKind::Footswitch:
            event.kind = InputKind::Switch;
            event.value = DeviceValue::fromBoolean(decoded->isPressed.value_or(decoded->value >= 64));
            break;
        }
        return event;
    }

    std::optional<QByteArray> encodeRemoteSafeFeedback(
        const QString& controlId,
        const QJsonValue& value,
        bool allowDisplay) const override
    {
        using namespace astro::devices::xtouch_compact;

        if (!allowDisplay)
        {
            return std::nullopt;
        }

        const QStringList parts = controlId.split(QLatin1Char('.'));
        if (parts.size() != 3)
        {
            return std::nullopt;
        }

        const QString& kind = parts.at(1);
        // Decision D35: remote feedback NEVER emits motor fader CCs or Program Change.
        if (kind == QLatin1String("fader") || kind == QLatin1String("layer"))
        {
            return std::nullopt;
        }

        bool ok = false;
        const int index = parts.at(2).toInt(&ok);
        if (!ok || index <= 0)
        {
            return std::nullopt;
        }

        QByteArray encoded;
        if (kind == QLatin1String("button") && index <= kButtonCount)
        {
            ButtonLight light = ButtonLight::Off;
            if (value.isBool())
            {
                light = value.toBool() ? ButtonLight::On : ButtonLight::Off;
            }
            else if (value.isString())
            {
                const QString mode = value.toString().trimmed().toLower();
                if (mode == QLatin1String("on"))
                {
                    light = ButtonLight::On;
                }
                else if (mode == QLatin1String("blink") || mode == QLatin1String("flash"))
                {
                    light = ButtonLight::Blink;
                }
                else if (mode == QLatin1String("off"))
                {
                    light = ButtonLight::Off;
                }
                else
                {
                    return std::nullopt;
                }
            }
            else if (value.isDouble() && std::isfinite(value.toDouble()))
            {
                light = value.toDouble() > 0.0 ? ButtonLight::On : ButtonLight::Off;
            }
            else
            {
                return std::nullopt;
            }
            encoded = encodeButtonLed(index, light, sim_.receiveChannel(), sim_.lightProtocol());
        }
        else if (kind == QLatin1String("encoder") && index <= kEncoderCount)
        {
            if (!value.isDouble() || !std::isfinite(value.toDouble()))
            {
                return std::nullopt;
            }
            const auto rawVal = static_cast<uint8_t>(std::clamp(std::lround(value.toDouble()), 0L, 28L));
            encoded = encodeEncoderRingValue(index, rawVal, sim_.receiveChannel());
        }
        else
        {
            return std::nullopt;
        }

        if (isForbiddenMotorByteStream(encoded) || isForbiddenRemoteMessage(encoded))
        {
            return std::nullopt;
        }
        return encoded;
    }

private:
    bool hardwareOrigin_ = false;
    astro::devices::xtouch_compact::XTouchCompactSimulator sim_;
    quint64 nextHardwareSeq_ = 1;
};

class BCR2000DeviceAdapter final : public ISurfaceDeviceAdapter
{
public:
    explicit BCR2000DeviceAdapter(bool hardwareOrigin)
        : hardwareOrigin_(hardwareOrigin)
    {
        if (hardwareOrigin_)
        {
            sim_.setHardwareMap(astro::devices::bcr2000::BCR2000HardwareMap::factoryP1Default());
        }
    }

    DeviceDescriptor descriptor() const override
    {
        DeviceDescriptor desc;
        desc.id = QStringLiteral("bcr2000");
        desc.displayName = QStringLiteral("Behringer BCR2000");
        desc.matchRule = astro::devices::bcr2000::matchRule();
        auto profile = astro::devices::bcr2000::makeBCR2000ControlProfile(false);
        if (!hardwareOrigin_)
        {
            profile = adaptHardwareProfileToSimulation(
                std::move(profile),
                QStringLiteral("bcr2000.simulation"));
        }
        desc.controlProfile = std::move(profile);
        desc.workspaceProfile = astro::devices::bcr2000::makeBCR2000WorkspaceProfile();
        return desc;
    }

    QJsonObject stateSnapshot() const override
    {
        const auto& st = sim_.state();
        QJsonArray visibleTop;
        for (int i = 1; i <= astro::devices::bcr2000::kTopEncoderPerGroupCount; ++i)
        {
            visibleTop.append(static_cast<int>(st.visibleTopEncoderValue(i)));
        }

        return QJsonObject{
            {QStringLiteral("deviceId"), QStringLiteral("bcr2000")},
            {QStringLiteral("activeGroup"), st.activeGroup},
            {QStringLiteral("sevenSegText"), st.sevenSegText},
            {QStringLiteral("presetName"), st.presetName},
            {QStringLiteral("listenOnly"), st.listenOnly},
            {QStringLiteral("sentCount"), sim_.sentCount()},
            {QStringLiteral("receivedCount"), sim_.receivedCount()},
            {QStringLiteral("visibleTopEncoders"), visibleTop},
        };
    }

    bool applyLocalSimulatedInput(const QString& controlId, const QJsonValue& value) override
    {
        using namespace astro::devices::bcr2000;

        const QStringList parts = controlId.split(QLatin1Char('.'));
        if (parts.size() != 3)
        {
            return false;
        }

        bool okA = false;
        bool okB = false;
        const int groupOrRow = parts.at(1).toInt(&okA);
        const int index = parts.at(2).toInt(&okB);
        if (!okA || !okB || groupOrRow <= 0 || index <= 0)
        {
            return false;
        }

        const QString& section = parts.at(0);
        if (section == QLatin1String("pushEncoder"))
        {
            if (!value.isDouble() || groupOrRow > kEncoderGroupCount
                || index > kTopEncoderPerGroupCount)
            {
                return false;
            }
            (void)sim_.setActiveGroup(groupOrRow - 1);
            return !sim_.simulateTopEncoderTurn(index, clampMidi7Bit(value.toDouble())).isEmpty();
        }
        if (section == QLatin1String("pushEncoderButton"))
        {
            if (!value.isBool() || groupOrRow > kEncoderGroupCount
                || index > kTopEncoderPerGroupCount)
            {
                return false;
            }
            (void)sim_.setActiveGroup(groupOrRow - 1);
            return !sim_.simulateTopEncoderPush(index, value.toBool()).isEmpty();
        }
        if (section == QLatin1String("button"))
        {
            if (!value.isBool() || groupOrRow > kTopButtonRowCount
                || index > kTopButtonPerRowCount)
            {
                return false;
            }
            const int btnIndex = (groupOrRow - 1) * kTopButtonPerRowCount + index;
            return !sim_.simulateButtonPress(btnIndex, value.toBool()).isEmpty();
        }
        if (section == QLatin1String("encoder"))
        {
            if (!value.isDouble() || groupOrRow > kLowerEncoderRowCount
                || index > kLowerEncoderPerRowCount)
            {
                return false;
            }
            const int encIndex = (groupOrRow - 1) * kLowerEncoderPerRowCount + index;
            return !sim_.simulateLowerEncoderTurn(encIndex, clampMidi7Bit(value.toDouble()))
                        .isEmpty();
        }
        if (section == QLatin1String("userButton"))
        {
            if (!value.isBool() || groupOrRow != 1 || index > kFunctionButtonCount)
            {
                return false;
            }
            return !sim_.simulateButtonPress(kTopButtonCount + index, value.toBool()).isEmpty();
        }
        return false;
    }

    std::optional<DeviceInputEvent> handleIncomingHardwareMIDI(
        const QByteArray& bytes,
        qint64 nowMs) override
    {
        const auto decoded = sim_.ingestMIDI(bytes, nowMs);
        if (!decoded.has_value())
        {
            return std::nullopt;
        }

        DeviceInputEvent event;
        event.source = DeviceSource::Hardware;
        event.deviceId = QStringLiteral("bcr2000");
        event.controlId = decoded->controlId();
        event.timestampMs = nowMs;
        event.sequence = nextHardwareSeq_++;

        if (decoded->isContinuous())
        {
            event.kind = InputKind::Encoder;
            event.value = DeviceValue::fromRaw(static_cast<qint64>(decoded->value));
        }
        else
        {
            event.kind = InputKind::Button;
            event.value = DeviceValue::fromBoolean(
                decoded->isPressed.value_or(
                    astro::devices::bcr2000::isButtonLedLit(decoded->value)));
        }
        return event;
    }

    std::optional<QByteArray> encodeRemoteSafeFeedback(
        const QString& controlId,
        const QJsonValue& value,
        bool allowDisplay) const override
    {
        using namespace astro::devices::bcr2000;

        if (!allowDisplay)
        {
            return std::nullopt;
        }

        if (controlId == QLatin1String("display") || controlId == QLatin1String("seven_seg"))
        {
            if (!value.isString())
            {
                return std::nullopt;
            }
            const QByteArray sysex = encodeDisplayText(value.toString());
            return sysex.isEmpty() ? std::nullopt : std::optional<QByteArray>(sysex);
        }

        const QStringList parts = controlId.split(QLatin1Char('.'));
        if (parts.size() != 3)
        {
            return std::nullopt;
        }

        bool okA = false;
        bool okB = false;
        const int groupOrRow = parts.at(1).toInt(&okA);
        const int index = parts.at(2).toInt(&okB);
        if (!okA || !okB || groupOrRow <= 0 || index <= 0)
        {
            return std::nullopt;
        }

        const QString& section = parts.at(0);
        const auto& hmap = sim_.hardwareMap();
        QByteArray encoded;
        if (section == QLatin1String("pushEncoder") && groupOrRow <= kEncoderGroupCount
            && index <= kTopEncoderPerGroupCount)
        {
            if (!value.isDouble() || !std::isfinite(value.toDouble()))
            {
                return std::nullopt;
            }
            encoded = encodeMappedControl(
                Section::PushEncoder, groupOrRow, index, clampMidi7Bit(value.toDouble()), hmap);
        }
        else if (section == QLatin1String("encoder") && groupOrRow <= kLowerEncoderRowCount
                 && index <= kLowerEncoderPerRowCount)
        {
            if (!value.isDouble() || !std::isfinite(value.toDouble()))
            {
                return std::nullopt;
            }
            encoded = encodeMappedControl(
                Section::Encoder, groupOrRow, index, clampMidi7Bit(value.toDouble()), hmap);
        }
        else if (section == QLatin1String("button") && groupOrRow <= kTopButtonRowCount
                 && index <= kTopButtonPerRowCount)
        {
            uint8_t val = 0;
            if (value.isBool())
            {
                val = value.toBool() ? 127U : 0U;
            }
            else if (value.isDouble() && std::isfinite(value.toDouble()))
            {
                val = clampMidi7Bit(value.toDouble());
            }
            else
            {
                return std::nullopt;
            }
            encoded = encodeMappedControl(Section::Button, groupOrRow, index, val, hmap);
        }
        else if (section == QLatin1String("userButton") && groupOrRow == 1
                 && index <= kFunctionButtonCount)
        {
            uint8_t val = 0;
            if (value.isBool())
            {
                val = value.toBool() ? 127U : 0U;
            }
            else if (value.isDouble() && std::isfinite(value.toDouble()))
            {
                val = clampMidi7Bit(value.toDouble());
            }
            else
            {
                return std::nullopt;
            }
            encoded = encodeMappedControl(Section::UserButton, 1, index, val, hmap);
        }
        else
        {
            return std::nullopt;
        }

        if (encoded.isEmpty())
        {
            return std::nullopt;
        }

        // Defense-in-depth: never emit Pitch Bend or Program Change.
        const auto statusType = static_cast<uint8_t>(encoded[0]) & 0xF0U;
        if (statusType == 0xE0U || statusType == 0xC0U)
        {
            return std::nullopt;
        }
        return encoded;
    }

private:
    bool hardwareOrigin_ = false;
    astro::devices::bcr2000::BCR2000Simulator sim_;
    quint64 nextHardwareSeq_ = 1;
};

class Command8DeviceAdapter final : public ISurfaceDeviceAdapter
{
public:
    explicit Command8DeviceAdapter(bool hardwareOrigin)
        : hardwareOrigin_(hardwareOrigin)
    {
    }

    DeviceDescriptor descriptor() const override
    {
        DeviceDescriptor desc;
        desc.id = QStringLiteral("command8");
        desc.displayName = QStringLiteral("Avid / Digidesign Command|8");
        desc.matchRule = astro::devices::command8::matchRule();
        desc.controlProfile = astro::devices::command8::makeCommand8ControlProfile(hardwareOrigin_);
        desc.workspaceProfile = astro::devices::command8::makeCommand8WorkspaceProfile();
        return desc;
    }

    std::optional<bool>
    physicalInputVerified(const astro::midi::MIDIEndpointInfo& ep) const override
    {
        return astro::devices::command8::physicalControlPort(ep);
    }

    QJsonObject stateSnapshot() const override
    {
        using namespace astro::devices::command8;
        const auto& st = sim_.state();

        QJsonArray faders;
        QJsonArray touches;
        QJsonArray encoders;
        QJsonArray meters;
        QJsonArray lcdTop;
        QJsonArray lcdBottom;
        for (int s = 0; s < kStripCount; ++s)
        {
            const auto idx = static_cast<std::size_t>(s);
            faders.append(st.faderPositions01[idx]);
            touches.append(st.faderTouched[idx]);
            encoders.append(st.encoderValues01[idx]);
            meters.append(static_cast<int>(st.meterLevels[idx]));
            lcdTop.append(st.lcdTopCells[idx]);
            lcdBottom.append(st.lcdBottomCells[idx]);
        }

        QJsonArray pressedButtons;
        for (auto it = st.buttonStates.cbegin(); it != st.buttonStates.cend(); ++it)
        {
            if (it.value())
            {
                pressedButtons.append(it.key());
            }
        }

        QJsonArray litLeds;
        for (auto it = st.buttonLedStates.cbegin(); it != st.buttonLedStates.cend(); ++it)
        {
            if (it.value())
            {
                litLeds.append(it.key());
            }
        }

        return QJsonObject{
            {QStringLiteral("deviceId"), QStringLiteral("command8")},
            {QStringLiteral("online"), st.online},
            {QStringLiteral("connected"), st.connected},
            {QStringLiteral("listenOnly"), st.listenOnly},
            {QStringLiteral("motorRecallEnabled"), st.motorRecallEnabled},
            {QStringLiteral("faderPositions01"), faders},
            {QStringLiteral("faderTouched"), touches},
            {QStringLiteral("encoderValues01"), encoders},
            {QStringLiteral("meterLevels"), meters},
            {QStringLiteral("lcdTopCells"), lcdTop},
            {QStringLiteral("lcdBottomCells"), lcdBottom},
            {QStringLiteral("pressedButtons"), pressedButtons},
            {QStringLiteral("litLeds"), litLeds},
        };
    }

    bool applyLocalSimulatedInput(const QString& controlId, const QJsonValue& value) override
    {
        using namespace astro::devices::command8;

        if (const auto strip = parseStripIndexFromId(controlId, QStringLiteral("fader.")); strip.has_value())
        {
            if (!value.isDouble() || !std::isfinite(value.toDouble()))
            {
                return false;
            }
            const double norm = std::clamp(
                value.toDouble() / static_cast<double>(kFaderMax10Bit),
                0.0,
                1.0);
            return !sim_.moveFader(*strip, norm).isEmpty();
        }
        if (const auto strip = parseStripIndexFromId(controlId, QStringLiteral("fader.touch.")); strip.has_value())
        {
            if (!value.isBool())
            {
                return false;
            }
            return !sim_.touchFader(*strip, value.toBool()).isEmpty();
        }
        if (const auto strip = parseStripIndexFromId(controlId, QStringLiteral("encoder.")); strip.has_value())
        {
            if (!value.isDouble() || !std::isfinite(value.toDouble()))
            {
                return false;
            }
            const int delta = static_cast<int>(std::lround(value.toDouble()));
            if (delta == 0)
            {
                return true;
            }
            return !sim_.turnEncoder(*strip, delta).isEmpty();
        }
        if (controlId == QLatin1String("foot-switch"))
        {
            if (!value.isBool())
            {
                return false;
            }
            return !sim_.pressFootSwitch(value.toBool()).isEmpty();
        }
        if (buttonInfoById(controlId).has_value())
        {
            if (!value.isBool())
            {
                return false;
            }
            return !sim_.pressButton(controlId, value.toBool()).isEmpty();
        }
        return false;
    }

    std::optional<DeviceInputEvent> handleIncomingHardwareMIDI(
        const QByteArray& bytes,
        qint64 nowMs) override
    {
        using namespace astro::devices::command8;

        const auto decoded = sim_.applyIncomingMIDI(bytes, nowMs);
        if (!decoded.has_value() || decoded->kind == Command8DecodedEvent::Kind::Heartbeat)
        {
            return std::nullopt;
        }

        DeviceInputEvent event;
        event.source = DeviceSource::Hardware;
        event.deviceId = QStringLiteral("command8");
        event.controlId = decoded->controlId;
        event.timestampMs = nowMs;
        event.sequence = nextHardwareSeq_++;

        switch (decoded->kind)
        {
        case Command8DecodedEvent::Kind::Button:
            event.kind = InputKind::Button;
            event.value = DeviceValue::fromBoolean(decoded->pressed);
            return event;
        case Command8DecodedEvent::Kind::FootSwitch:
            event.kind = InputKind::Switch;
            event.value = DeviceValue::fromBoolean(decoded->pressed);
            return event;
        case Command8DecodedEvent::Kind::FaderTouch:
            event.kind = InputKind::Touch;
            event.value = DeviceValue::fromBoolean(decoded->pressed);
            return event;
        case Command8DecodedEvent::Kind::FaderMove:
            event.kind = InputKind::Fader;
            event.value = DeviceValue::fromRaw(static_cast<qint64>(decoded->raw10Bit));
            return event;
        case Command8DecodedEvent::Kind::EncoderTurn:
            event.kind = InputKind::Encoder;
            event.value = DeviceValue::fromDelta(static_cast<double>(decoded->relativeDelta));
            return event;
        case Command8DecodedEvent::Kind::Heartbeat:
        case Command8DecodedEvent::Kind::Unknown:
            break;
        }
        return std::nullopt;
    }

    std::optional<QByteArray> encodeRemoteSafeFeedback(
        const QString& controlId,
        const QJsonValue& value,
        bool allowDisplay) const override
    {
        using namespace astro::devices::command8;

        if (!allowDisplay)
        {
            return std::nullopt;
        }

        // Strict D32/D35 guard: remote feedback NEVER emits motor fader CC 0..63 or Pitch Bend.
        if (controlId.startsWith(QLatin1String("fader.")))
        {
            return std::nullopt;
        }

        QByteArray encoded;
        if (buttonInfoById(controlId).has_value())
        {
            bool on = false;
            if (value.isBool())
            {
                on = value.toBool();
            }
            else if (value.isString())
            {
                const QString m = value.toString().trimmed().toLower();
                if (m == QLatin1String("on") || m == QLatin1String("flash") || m == QLatin1String("blink"))
                {
                    on = true;
                }
                else if (m == QLatin1String("off"))
                {
                    on = false;
                }
                else
                {
                    return std::nullopt;
                }
            }
            else if (value.isDouble() && std::isfinite(value.toDouble()))
            {
                on = value.toDouble() > 0.0;
            }
            else
            {
                return std::nullopt;
            }
            encoded = encodeButtonLed(controlId, on);
        }
        else if (const auto strip = parseStripIndexFromId(controlId, QStringLiteral("meter.")); strip.has_value())
        {
            if (!value.isDouble() || !std::isfinite(value.toDouble()))
            {
                return std::nullopt;
            }
            const auto lvl = static_cast<uint8_t>(std::clamp(
                std::lround(value.toDouble()),
                0L,
                static_cast<long>(kMaxMeterLevel)));
            encoded = encodeMeter(*strip, lvl);
        }
        else if (const auto strip = parseStripIndexFromId(controlId, QStringLiteral("ring.")); strip.has_value())
        {
            if (!value.isDouble() || !std::isfinite(value.toDouble()))
            {
                return std::nullopt;
            }
            const auto mask = static_cast<uint16_t>(std::clamp(
                std::lround(value.toDouble()),
                0L,
                static_cast<long>(kEncoderRingMaskMax)));
            encoded = encodeEncoderRingMask(*strip, mask);
        }
        else if (const auto strip = parseStripIndexFromId(controlId, QStringLiteral("lcd.top.")); strip.has_value())
        {
            if (!value.isString())
            {
                return std::nullopt;
            }
            encoded = encodeLcdCell(0, *strip, value.toString());
        }
        else if (const auto strip = parseStripIndexFromId(controlId, QStringLiteral("lcd.bottom.")); strip.has_value())
        {
            if (!value.isString())
            {
                return std::nullopt;
            }
            encoded = encodeLcdCell(1, *strip, value.toString());
        }
        else if (controlId.startsWith(QLatin1String("strip.")) && controlId.endsWith(QLatin1String(".select_green")))
        {
            const QStringList parts = controlId.split(QLatin1Char('.'));
            bool ok = false;
            const int n = parts.size() == 3 ? parts.at(1).toInt(&ok) : 0;
            if (!ok || n < 1 || n > kStripCount || !value.isBool())
            {
                return std::nullopt;
            }
            encoded = encodeStripSelectGreenLed(n - 1, value.toBool());
        }
        else if (controlId.startsWith(QLatin1String("strip.")) && controlId.endsWith(QLatin1String(".rec_arm")))
        {
            const QStringList parts = controlId.split(QLatin1Char('.'));
            bool ok = false;
            const int n = parts.size() == 3 ? parts.at(1).toInt(&ok) : 0;
            if (!ok || n < 1 || n > kStripCount || !value.isBool())
            {
                return std::nullopt;
            }
            encoded = encodeStripRecArmLed(n - 1, value.toBool());
        }
        else
        {
            return std::nullopt;
        }

        if (encoded.isEmpty() || isForbiddenMotorByteStream(encoded) || isMotorMessage(encoded))
        {
            return std::nullopt;
        }
        return encoded;
    }

private:
    bool hardwareOrigin_ = false;
    astro::devices::command8::Command8Simulator sim_;
    quint64 nextHardwareSeq_ = 1;
};

} // namespace

QStringList supportedDeviceIds()
{
    return {
        QStringLiteral("faderport"),
        QStringLiteral("xtouch-one"),
        QStringLiteral("xtouch-compact"),
        QStringLiteral("bcr2000"),
        QStringLiteral("command8"),
    };
}

QString normalizeDeviceId(const QString& deviceId)
{
    const QString lowered = deviceId.trimmed().toLower();
    if (lowered == QLatin1String("faderport") || lowered == QLatin1String("faderport-v2")
        || lowered == QLatin1String("fp2"))
    {
        return QStringLiteral("faderport");
    }
    if (lowered == QLatin1String("xtouch-one") || lowered == QLatin1String("xtouch_one")
        || lowered == QLatin1String("x-touch-one"))
    {
        return QStringLiteral("xtouch-one");
    }
    if (lowered == QLatin1String("xtouch-compact") || lowered == QLatin1String("xtouch_compact")
        || lowered == QLatin1String("x-touch-compact"))
    {
        return QStringLiteral("xtouch-compact");
    }
    if (lowered == QLatin1String("bcr2000") || lowered == QLatin1String("bcr-2000"))
    {
        return QStringLiteral("bcr2000");
    }
    if (lowered == QLatin1String("command8") || lowered == QLatin1String("command-8")
        || lowered == QLatin1String("command|8") || lowered == QLatin1String("c8")
        || lowered == QLatin1String("avid-command8") || lowered == QLatin1String("digidesign-command8"))
    {
        return QStringLiteral("command8");
    }
    return {};
}

std::unique_ptr<ISurfaceDeviceAdapter> createDeviceAdapter(
    const QString& deviceId,
    bool hardwareOrigin)
{
    const QString canonical = normalizeDeviceId(deviceId);
    if (canonical == QLatin1String("faderport"))
    {
        return std::make_unique<FaderPortDeviceAdapter>(hardwareOrigin);
    }
    if (canonical == QLatin1String("xtouch-one"))
    {
        return std::make_unique<XTouchOneDeviceAdapter>(hardwareOrigin);
    }
    if (canonical == QLatin1String("xtouch-compact"))
    {
        return std::make_unique<XTouchCompactDeviceAdapter>(hardwareOrigin);
    }
    if (canonical == QLatin1String("bcr2000"))
    {
        return std::make_unique<BCR2000DeviceAdapter>(hardwareOrigin);
    }
    if (canonical == QLatin1String("command8"))
    {
        return std::make_unique<Command8DeviceAdapter>(hardwareOrigin);
    }
    return nullptr;
}

astro::midi::MIDIEndpointInfo makeLoopbackEndpoint(
    const QString& deviceId,
    astro::midi::MIDIDirection direction)
{
    const QString canonical = normalizeDeviceId(deviceId);
    const QString dirSuffix =
        direction == astro::midi::MIDIDirection::Input ? QStringLiteral("in") : QStringLiteral("out");

    astro::midi::MIDIEndpointInfo info;
    info.id = QStringLiteral("loopback.%1.%2").arg(canonical.isEmpty() ? QStringLiteral("surface") : canonical, dirSuffix);
    info.direction = direction;
    info.isVirtual = true;
    info.isHardware = false;
    info.isOffline = false;

    if (canonical == QLatin1String("faderport"))
    {
        info.name = QStringLiteral("PreSonus FP2 Loopback");
        info.manufacturer = QStringLiteral("PreSonus");
        info.model = QStringLiteral("FaderPort v2");
    }
    else if (canonical == QLatin1String("xtouch-one"))
    {
        info.name = QStringLiteral("X-Touch One Loopback");
        info.manufacturer = QStringLiteral("Behringer");
        info.model = QStringLiteral("X-Touch One");
    }
    else if (canonical == QLatin1String("xtouch-compact"))
    {
        info.name = QStringLiteral("X-TOUCH COMPACT Loopback");
        info.manufacturer = QStringLiteral("Behringer");
        info.model = QStringLiteral("X-Touch Compact");
    }
    else if (canonical == QLatin1String("bcr2000"))
    {
        info.name = QStringLiteral("BCR2000 Loopback");
        info.manufacturer = QStringLiteral("Behringer");
        info.model = QStringLiteral("BCR2000");
    }
    else if (canonical == QLatin1String("command8"))
    {
        info.name = QStringLiteral("Command8 Port 1 Loopback");
        info.manufacturer = QStringLiteral("Digidesign Inc");
        info.model = QStringLiteral("Command8");
    }
    else
    {
        info.name = QStringLiteral("AstroController Loopback");
        info.manufacturer = QStringLiteral("AstroController");
        info.model = QStringLiteral("Virtual");
    }
    return info;
}

} // namespace astro::cli
