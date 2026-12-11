#include "AstroController/Devices/XTouchOne/XTouchOneSafety.h"

#include "AstroController/ConsoleCapture/CaptureSession.h"

#include <algorithm>
#include <cmath>

namespace astro::devices::xtouch_one
{

namespace
{

bool isProhibitedMcMotorOrPresetByte(const QByteArray& bytes) noexcept
{
    if (isMotorMessage(bytes))
    {
        return true;
    }
    if (bytes.isEmpty())
    {
        return false;
    }
    const uint8_t kind = static_cast<uint8_t>(bytes[0]) & 0xF0;
    // Pitch Bend on any channel (0xE0..0xEF) or Program Change (0xC0..0xCF) are forbidden
    // on remote/display paths (D35: X-Touch hardware output must never express motor or PC).
    return kind == 0xE0 || kind == 0xC0;
}

int signOf(double delta) noexcept
{
    if (delta > 0.0)
    {
        return 1;
    }
    if (delta < 0.0)
    {
        return -1;
    }
    return 0;
}

} // namespace

XTouchOneFeedbackCommand XTouchOneFeedbackCommand::makeButtonLed(
    XTouchOneButton btn,
    XTouchOneLedState state)
{
    XTouchOneFeedbackCommand cmd;
    cmd.kind = Kind::ButtonLed;
    cmd.button = btn;
    cmd.ledState = state;
    return cmd;
}

XTouchOneFeedbackCommand XTouchOneFeedbackCommand::makeButtonLed(XTouchOneButton btn, bool on)
{
    return makeButtonLed(btn, on ? XTouchOneLedState::On : XTouchOneLedState::Off);
}

XTouchOneFeedbackCommand XTouchOneFeedbackCommand::makeEncoderRing(
    uint8_t pos,
    XTouchOneRingMode mode,
    bool centerLed)
{
    XTouchOneFeedbackCommand cmd;
    cmd.kind = Kind::EncoderRing;
    cmd.encoderRingPos = pos;
    cmd.encoderRingMode = mode;
    cmd.encoderRingCenterLed = centerLed;
    return cmd;
}

XTouchOneFeedbackCommand XTouchOneFeedbackCommand::makeSevenSeg(QString text)
{
    XTouchOneFeedbackCommand cmd;
    cmd.kind = Kind::SevenSeg;
    cmd.sevenSegText = std::move(text);
    return cmd;
}

XTouchOneFeedbackCommand XTouchOneFeedbackCommand::makeScribbleStrip(
    QString topLine,
    QString bottomLine,
    uint8_t colorIndex)
{
    XTouchOneFeedbackCommand cmd;
    cmd.kind = Kind::ScribbleStrip;
    cmd.lcdTopLine = std::move(topLine);
    cmd.lcdBottomLine = std::move(bottomLine);
    cmd.lcdColorIndex = colorIndex;
    return cmd;
}

XTouchOneFeedbackCommand XTouchOneFeedbackCommand::makeMeter(uint8_t level0to8, bool clip)
{
    XTouchOneFeedbackCommand cmd;
    cmd.kind = Kind::Meter;
    cmd.meterLevel = level0to8;
    cmd.meterClip = clip;
    return cmd;
}

XTouchOneFeedbackCommand XTouchOneFeedbackCommand::makeMotorFader(double target01)
{
    XTouchOneFeedbackCommand cmd;
    cmd.kind = Kind::MotorFader;
    cmd.faderTarget01 = target01;
    return cmd;
}

XTouchOneFeedbackCommand XTouchOneFeedbackCommand::makeRawMidi(QByteArray bytes)
{
    XTouchOneFeedbackCommand cmd;
    cmd.kind = Kind::RawMidi;
    cmd.rawBytes = std::move(bytes);
    return cmd;
}

XTouchOneMotorGate::XTouchOneMotorGate(XTouchOneMotorGateConfig config)
    : config_(config)
{
    if (!std::isfinite(config_.deadband) || config_.deadband < 0.0)
    {
        config_.deadband = 128.0 / static_cast<double>(kFaderMax14Bit);
    }
    if (!std::isfinite(config_.reversalHysteresis) || config_.reversalHysteresis < config_.deadband)
    {
        config_.reversalHysteresis = std::max(
            config_.deadband,
            256.0 / static_cast<double>(kFaderMax14Bit));
    }
    if (config_.minIntervalMs < 0)
    {
        config_.minIntervalMs = 0;
    }
}

void XTouchOneMotorGate::setRecallEnabled(bool enabled) noexcept
{
    recallEnabled_ = enabled;
    if (!recallEnabled_)
    {
        resetMotionState();
    }
}

void XTouchOneMotorGate::setTouched(bool touched) noexcept
{
    touched_ = touched;
    if (touched_)
    {
        lastAcceptedTarget01_.reset();
        lastDirection_ = 0;
    }
}

void XTouchOneMotorGate::updateObservedPosition(double normalized01) noexcept
{
    if (!std::isfinite(normalized01))
    {
        return;
    }
    observedPosition01_ = std::clamp(normalized01, 0.0, 1.0);
}

void XTouchOneMotorGate::clearObservedPosition() noexcept
{
    observedPosition01_.reset();
}

void XTouchOneMotorGate::resetMotionState() noexcept
{
    lastAcceptedTarget01_.reset();
    lastDirection_ = 0;
    lastCommandTimeMs_.reset();
}

MotorGateResult XTouchOneMotorGate::requestLocalRecall(double target01, qint64 nowMs)
{
    if (!recallEnabled_)
    {
        return {
            MotorGateDecision::BlockedDisabled,
            {},
            QStringLiteral("Motor recall is disabled (listen-only default)"),
        };
    }

    if (touched_)
    {
        return {
            MotorGateDecision::BlockedTouched,
            {},
            QStringLiteral("Motor recall blocked while fader is touched"),
        };
    }

    if (!std::isfinite(target01) || target01 < 0.0 || target01 > 1.0)
    {
        return {
            MotorGateDecision::BlockedInvalidTarget,
            {},
            QStringLiteral("Motor fader target must be finite within [0.0, 1.0]"),
        };
    }

    if (observedPosition01_.has_value()
        && std::abs(target01 - *observedPosition01_) <= config_.deadband)
    {
        return {
            MotorGateDecision::SuppressedDeadband,
            {},
            QStringLiteral("Motor target within deadband of observed fader position"),
        };
    }

    if (lastAcceptedTarget01_.has_value())
    {
        const double delta = target01 - *lastAcceptedTarget01_;
        if (std::abs(delta) <= config_.deadband)
        {
            return {
                MotorGateDecision::SuppressedDeadband,
                {},
                QStringLiteral("Motor target within deadband of last accepted target"),
            };
        }
        const int nextDir = signOf(delta);
        if (lastDirection_ != 0 && nextDir != 0 && nextDir != lastDirection_
            && std::abs(delta) <= config_.reversalHysteresis)
        {
            return {
                MotorGateDecision::SuppressedHysteresis,
                {},
                QStringLiteral("Motor direction reversal blocked by hysteresis guard"),
            };
        }
    }

    if (lastCommandTimeMs_.has_value())
    {
        if (nowMs < *lastCommandTimeMs_ || (nowMs - *lastCommandTimeMs_) < config_.minIntervalMs)
        {
            return {
                MotorGateDecision::SuppressedRateLimit,
                {},
                QStringLiteral("Motor recall suppressed by minimum interval rate limit"),
            };
        }
    }

    const QByteArray bytes = encodeMotorFader(target01);
    if (bytes.isEmpty())
    {
        return {
            MotorGateDecision::BlockedInvalidTarget,
            {},
            QStringLiteral("Failed to encode motor fader target"),
        };
    }

    const double referenceStart = lastAcceptedTarget01_.value_or(
        observedPosition01_.value_or(target01));
    lastDirection_ = signOf(target01 - referenceStart);
    lastAcceptedTarget01_ = target01;
    lastCommandTimeMs_ = nowMs;

    return {
        MotorGateDecision::Allowed,
        bytes,
        {},
    };
}

FeedbackEncodeResult XTouchOneMotorGate::encodeSafeFeedback(
    const XTouchOneFeedbackCommand& command,
    bool isRemote,
    qint64 nowMs)
{
    switch (command.kind)
    {
    case XTouchOneFeedbackCommand::Kind::MotorFader:
    {
        if (isRemote)
        {
            return {
                MotorGateDecision::BlockedRemoteForbidden,
                {},
                QStringLiteral("INV-03/D35: Remote surfaces cannot emit motor commands"),
            };
        }
        const MotorGateResult gate = requestLocalRecall(command.faderTarget01, nowMs);
        if (!gate.allowed())
        {
            return {gate.decision, {}, gate.reason};
        }
        return {MotorGateDecision::Allowed, {gate.midiBytes}, {}};
    }

    case XTouchOneFeedbackCommand::Kind::ButtonLed:
    {
        const QByteArray msg = encodeLed(command.button, command.ledState);
        if (msg.isEmpty())
        {
            return {
                MotorGateDecision::BlockedUnsupportedFeedback,
                {},
                QStringLiteral("Selected button does not have a controllable LED"),
            };
        }
        if (isProhibitedMcMotorOrPresetByte(msg))
        {
            return {
                MotorGateDecision::BlockedRemoteForbidden,
                {},
                QStringLiteral("Display encoder unexpectedly produced motor bytes"),
            };
        }
        return {MotorGateDecision::Allowed, {msg}, {}};
    }

    case XTouchOneFeedbackCommand::Kind::EncoderRing:
    {
        const QByteArray msg = encodeEncoderRing(
            command.encoderRingPos,
            command.encoderRingMode,
            command.encoderRingCenterLed);
        return {MotorGateDecision::Allowed, {msg}, {}};
    }

    case XTouchOneFeedbackCommand::Kind::SevenSeg:
    {
        auto msgs = encodeSevenSeg(command.sevenSegText);
        for (const auto& msg : msgs)
        {
            if (isProhibitedMcMotorOrPresetByte(msg))
            {
                return {
                    MotorGateDecision::BlockedRemoteForbidden,
                    {},
                    QStringLiteral("7-segment encoder unexpectedly produced motor bytes"),
                };
            }
        }
        return {MotorGateDecision::Allowed, std::move(msgs), {}};
    }

    case XTouchOneFeedbackCommand::Kind::ScribbleStrip:
    {
        auto msgs = encodeScribbleStrip(
            command.lcdTopLine,
            command.lcdBottomLine,
            command.lcdColorIndex);
        return {MotorGateDecision::Allowed, std::move(msgs), {}};
    }

    case XTouchOneFeedbackCommand::Kind::Meter:
    {
        const QByteArray msg = encodeMeter(command.meterLevel, command.meterClip);
        return {MotorGateDecision::Allowed, {msg}, {}};
    }

    case XTouchOneFeedbackCommand::Kind::RawMidi:
    {
        if (command.rawBytes.isEmpty())
        {
            return {
                MotorGateDecision::BlockedUnsupportedFeedback,
                {},
                QStringLiteral("Empty raw MIDI feedback payload"),
            };
        }
        if (isProhibitedMcMotorOrPresetByte(command.rawBytes)
            || astro::capture::isMotorOutputMessage(command.rawBytes))
        {
            return {
                isRemote ? MotorGateDecision::BlockedRemoteForbidden
                         : MotorGateDecision::BlockedDisabled,
                {},
                QStringLiteral("Raw motor/preset MIDI bypass is forbidden; use requestLocalRecall"),
            };
        }
        return {MotorGateDecision::Allowed, {command.rawBytes}, {}};
    }
    }

    return {
        MotorGateDecision::BlockedUnsupportedFeedback,
        {},
        QStringLiteral("Unknown feedback command kind"),
    };
}

FeedbackEncodeResult XTouchOneMotorGate::encodeSafeFeedback(
    const astro::kit::FeedbackCommand& command,
    bool isRemote,
    qint64 nowMs)
{
    if (!command.isValid())
    {
        return {
            MotorGateDecision::BlockedUnsupportedFeedback,
            {},
            QStringLiteral("Invalid ControlSurfaceKit FeedbackCommand"),
        };
    }

    const QString& controlId = command.key.controlId;
    const QString& channel = command.key.channel;

    if (controlId == QLatin1String("fader") || controlId == QLatin1String("fader.motor")
        || channel == QLatin1String("motor"))
    {
        if (isRemote)
        {
            return {
                MotorGateDecision::BlockedRemoteForbidden,
                {},
                QStringLiteral("INV-03/D35: Remote surfaces cannot command fader motor"),
            };
        }

        double target01 = -1.0;
        if (const auto norm = command.value.asNormalized(); norm.has_value())
        {
            target01 = *norm;
        }
        else if (const auto raw = command.value.asRaw(); raw.has_value())
        {
            target01 = static_cast<double>(*raw) / static_cast<double>(kFaderMax14Bit);
        }
        else
        {
            return {
                MotorGateDecision::BlockedInvalidTarget,
                {},
                QStringLiteral("Motor feedback requires a normalized or raw numeric value"),
            };
        }

        return encodeSafeFeedback(
            XTouchOneFeedbackCommand::makeMotorFader(target01),
            false,
            nowMs);
    }

    if (controlId == QLatin1String("encoder.turn") || controlId == QLatin1String("encoder.ring"))
    {
        uint8_t pos = 0;
        if (const auto raw = command.value.asRaw(); raw.has_value())
        {
            pos = static_cast<uint8_t>(std::clamp<qint64>(*raw, 0, kMaxEncoderRingPos));
        }
        else if (const auto norm = command.value.asNormalized(); norm.has_value())
        {
            pos = static_cast<uint8_t>(
                std::lround(std::clamp(*norm, 0.0, 1.0) * static_cast<double>(kMaxEncoderRingPos)));
        }
        else
        {
            return {
                MotorGateDecision::BlockedUnsupportedFeedback,
                {},
                QStringLiteral("Encoder ring feedback requires numeric value"),
            };
        }
        return encodeSafeFeedback(XTouchOneFeedbackCommand::makeEncoderRing(pos), isRemote, nowMs);
    }

    if (controlId == QLatin1String("meter"))
    {
        uint8_t level = 0;
        if (const auto raw = command.value.asRaw(); raw.has_value())
        {
            level = static_cast<uint8_t>(std::clamp<qint64>(*raw, 0, kMaxMeterLevel));
        }
        else if (const auto norm = command.value.asNormalized(); norm.has_value())
        {
            level = static_cast<uint8_t>(
                std::lround(std::clamp(*norm, 0.0, 1.0) * static_cast<double>(kMaxMeterLevel)));
        }
        else
        {
            return {
                MotorGateDecision::BlockedUnsupportedFeedback,
                {},
                QStringLiteral("Meter feedback requires numeric value"),
            };
        }
        return encodeSafeFeedback(XTouchOneFeedbackCommand::makeMeter(level), isRemote, nowMs);
    }

    if (controlId == QLatin1String("seven_seg") || controlId == QLatin1String("segment-display"))
    {
        const auto text = command.value.asText();
        if (!text.has_value())
        {
            return {
                MotorGateDecision::BlockedUnsupportedFeedback,
                {},
                QStringLiteral("7-segment feedback requires text value"),
            };
        }
        return encodeSafeFeedback(XTouchOneFeedbackCommand::makeSevenSeg(*text), isRemote, nowMs);
    }

    if (controlId == QLatin1String("lcd"))
    {
        const auto text = command.value.asText();
        if (!text.has_value())
        {
            return {
                MotorGateDecision::BlockedUnsupportedFeedback,
                {},
                QStringLiteral("LCD feedback requires text value"),
            };
        }
        const QStringList lines = text->split(QLatin1Char('\n'));
        const QString top = lines.value(0);
        const QString bottom = lines.value(1);
        return encodeSafeFeedback(
            XTouchOneFeedbackCommand::makeScribbleStrip(top, bottom),
            isRemote,
            nowMs);
    }

    if (const auto btn = buttonFromId(controlId); btn.has_value())
    {
        XTouchOneLedState state = XTouchOneLedState::Off;
        if (const auto b = command.value.asBoolean(); b.has_value())
        {
            state = *b ? XTouchOneLedState::On : XTouchOneLedState::Off;
        }
        else if (const auto text = command.value.asText(); text.has_value())
        {
            const QString lower = text->trimmed().toLower();
            if (lower == QLatin1String("on"))
            {
                state = XTouchOneLedState::On;
            }
            else if (lower == QLatin1String("off"))
            {
                state = XTouchOneLedState::Off;
            }
            else if (lower == QLatin1String("blink") || lower == QLatin1String("flash"))
            {
                state = XTouchOneLedState::Flash;
            }
            else
            {
                return {
                    MotorGateDecision::BlockedUnsupportedFeedback,
                    {},
                    QStringLiteral("Unsupported LED indicator state: %1").arg(*text),
                };
            }
        }
        else if (const auto norm = command.value.asNormalized(); norm.has_value())
        {
            state = (*norm >= 0.5) ? XTouchOneLedState::On : XTouchOneLedState::Off;
        }
        else
        {
            return {
                MotorGateDecision::BlockedUnsupportedFeedback,
                {},
                QStringLiteral("Unsupported button LED feedback value type"),
            };
        }

        return encodeSafeFeedback(
            XTouchOneFeedbackCommand::makeButtonLed(*btn, state),
            isRemote,
            nowMs);
    }

    return {
        MotorGateDecision::BlockedUnsupportedFeedback,
        {},
        QStringLiteral("Unsupported X-Touch One feedback target: %1").arg(controlId),
    };
}

} // namespace astro::devices::xtouch_one
