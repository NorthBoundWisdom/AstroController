#include "AstroController/Devices/FaderPort/FaderPortSafety.h"

#include "AstroController/ConsoleCapture/CaptureSession.h"

#include <algorithm>
#include <cmath>

namespace astro::devices::faderport
{

namespace
{

bool isAnyMotorByteSequence(const QByteArray& bytes) noexcept
{
    return isMotorMessage(bytes) || astro::capture::isMotorOutputMessage(bytes);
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

FaderPortFeedbackCommand FaderPortFeedbackCommand::makeButtonLed(
    FaderPortButton btn,
    FaderPortLedState state)
{
    FaderPortFeedbackCommand cmd;
    cmd.kind = Kind::ButtonLed;
    cmd.button = btn;
    cmd.ledState = state;
    return cmd;
}

FaderPortFeedbackCommand FaderPortFeedbackCommand::makeButtonLed(FaderPortButton btn, bool on)
{
    return makeButtonLed(btn, on ? FaderPortLedState::On : FaderPortLedState::Off);
}

FaderPortFeedbackCommand FaderPortFeedbackCommand::makeButtonRgb(
    FaderPortButton btn,
    uint8_t r,
    uint8_t g,
    uint8_t b)
{
    FaderPortFeedbackCommand cmd;
    cmd.kind = Kind::ButtonRgb;
    cmd.button = btn;
    cmd.rgb = FaderPortRgbColor{r, g, b};
    return cmd;
}

FaderPortFeedbackCommand FaderPortFeedbackCommand::makeMotorFader(double target01)
{
    FaderPortFeedbackCommand cmd;
    cmd.kind = Kind::MotorFader;
    cmd.faderTarget01 = target01;
    return cmd;
}

FaderPortFeedbackCommand FaderPortFeedbackCommand::makeRawMidi(QByteArray bytes)
{
    FaderPortFeedbackCommand cmd;
    cmd.kind = Kind::RawMidi;
    cmd.rawBytes = std::move(bytes);
    return cmd;
}

FaderPortMotorGate::FaderPortMotorGate(FaderPortMotorGateConfig config)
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

void FaderPortMotorGate::setRecallEnabled(bool enabled) noexcept
{
    recallEnabled_ = enabled;
    if (!recallEnabled_)
    {
        resetMotionState();
    }
}

void FaderPortMotorGate::setTouched(bool touched) noexcept
{
    touched_ = touched;
    if (touched_)
    {
        lastAcceptedTarget01_.reset();
        lastDirection_ = 0;
    }
}

void FaderPortMotorGate::updateObservedPosition(double normalized01) noexcept
{
    if (!std::isfinite(normalized01))
    {
        return;
    }
    observedPosition01_ = std::clamp(normalized01, 0.0, 1.0);
}

void FaderPortMotorGate::clearObservedPosition() noexcept
{
    observedPosition01_.reset();
}

void FaderPortMotorGate::resetMotionState() noexcept
{
    lastAcceptedTarget01_.reset();
    lastDirection_ = 0;
    lastCommandTimeMs_.reset();
}

MotorGateResult FaderPortMotorGate::requestLocalRecall(double target01, qint64 nowMs)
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

FeedbackEncodeResult FaderPortMotorGate::encodeSafeFeedback(
    const FaderPortFeedbackCommand& command,
    bool isRemote,
    qint64 nowMs)
{
    switch (command.kind)
    {
    case FaderPortFeedbackCommand::Kind::MotorFader:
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

    case FaderPortFeedbackCommand::Kind::ButtonLed:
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
        if (isAnyMotorByteSequence(msg))
        {
            return {
                MotorGateDecision::BlockedRemoteForbidden,
                {},
                QStringLiteral("Display encoder unexpectedly produced motor bytes"),
            };
        }
        return {MotorGateDecision::Allowed, {msg}, {}};
    }

    case FaderPortFeedbackCommand::Kind::ButtonRgb:
    {
        const auto msgs = encodeRgbLed(
            command.button,
            command.rgb.r,
            command.rgb.g,
            command.rgb.b);
        if (msgs.empty())
        {
            return {
                MotorGateDecision::BlockedUnsupportedFeedback,
                {},
                QStringLiteral("Selected button does not support RGB LED feedback"),
            };
        }
        for (const auto& msg : msgs)
        {
            if (isAnyMotorByteSequence(msg))
            {
                return {
                    MotorGateDecision::BlockedRemoteForbidden,
                    {},
                    QStringLiteral("RGB display encoder unexpectedly produced motor bytes"),
                };
            }
        }
        return {MotorGateDecision::Allowed, msgs, {}};
    }

    case FaderPortFeedbackCommand::Kind::RawMidi:
    {
        if (command.rawBytes.isEmpty())
        {
            return {
                MotorGateDecision::BlockedUnsupportedFeedback,
                {},
                QStringLiteral("Empty raw MIDI feedback payload"),
            };
        }
        if (isAnyMotorByteSequence(command.rawBytes))
        {
            return {
                isRemote ? MotorGateDecision::BlockedRemoteForbidden
                         : MotorGateDecision::BlockedDisabled,
                {},
                QStringLiteral("Raw motor MIDI bypass is forbidden; use requestLocalRecall"),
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

FeedbackEncodeResult FaderPortMotorGate::encodeSafeFeedback(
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
            FaderPortFeedbackCommand::makeMotorFader(target01),
            false,
            nowMs);
    }

    if (const auto btn = buttonFromId(controlId); btn.has_value())
    {
        FaderPortLedState state = FaderPortLedState::Off;
        if (const auto b = command.value.asBoolean(); b.has_value())
        {
            state = *b ? FaderPortLedState::On : FaderPortLedState::Off;
        }
        else if (const auto text = command.value.asText(); text.has_value())
        {
            const QString lower = text->trimmed().toLower();
            if (lower == QLatin1String("on"))
            {
                state = FaderPortLedState::On;
            }
            else if (lower == QLatin1String("off"))
            {
                state = FaderPortLedState::Off;
            }
            else if (lower == QLatin1String("blink") || lower == QLatin1String("flash"))
            {
                state = FaderPortLedState::Flash;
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
            state = (*norm >= 0.5) ? FaderPortLedState::On : FaderPortLedState::Off;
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
            FaderPortFeedbackCommand::makeButtonLed(*btn, state),
            isRemote,
            nowMs);
    }

    return {
        MotorGateDecision::BlockedUnsupportedFeedback,
        {},
        QStringLiteral("Unsupported FaderPort feedback target: %1").arg(controlId),
    };
}

} // namespace astro::devices::faderport
