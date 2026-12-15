#include "AstroController/Devices/Command8/Command8Safety.h"

#include "AstroController/ConsoleCapture/CaptureSession.h"

#include <algorithm>
#include <cmath>

namespace astro::devices::command8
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

Command8FeedbackCommand Command8FeedbackCommand::makeHeartbeat()
{
    Command8FeedbackCommand cmd;
    cmd.kind = Kind::Heartbeat;
    return cmd;
}

Command8FeedbackCommand Command8FeedbackCommand::makeButtonLed(QString buttonId, bool on)
{
    Command8FeedbackCommand cmd;
    cmd.kind = Kind::ButtonLed;
    cmd.buttonId = std::move(buttonId);
    cmd.ledOn = on;
    return cmd;
}

Command8FeedbackCommand Command8FeedbackCommand::makeStripSelectGreenLed(int stripIndex, bool on)
{
    Command8FeedbackCommand cmd;
    cmd.kind = Kind::StripSelectGreenLed;
    cmd.stripIndex = stripIndex;
    cmd.ledOn = on;
    return cmd;
}

Command8FeedbackCommand Command8FeedbackCommand::makeStripRecArmLed(int stripIndex, bool on)
{
    Command8FeedbackCommand cmd;
    cmd.kind = Kind::StripRecArmLed;
    cmd.stripIndex = stripIndex;
    cmd.ledOn = on;
    return cmd;
}

Command8FeedbackCommand Command8FeedbackCommand::makeMeter(int stripIndex, uint8_t level0to6)
{
    Command8FeedbackCommand cmd;
    cmd.kind = Kind::Meter;
    cmd.stripIndex = stripIndex;
    cmd.meterLevel = level0to6;
    return cmd;
}

Command8FeedbackCommand Command8FeedbackCommand::makeEncoderRingMask(int stripIndex,
                                                                     uint16_t mask11Bit)
{
    Command8FeedbackCommand cmd;
    cmd.kind = Kind::EncoderRing;
    cmd.stripIndex = stripIndex;
    cmd.ringMask = static_cast<uint16_t>(mask11Bit & kEncoderRingMaskMax);
    return cmd;
}

Command8FeedbackCommand Command8FeedbackCommand::makeEncoderRing(int stripIndex, double norm01,
                                                                 Command8RingMode mode)
{
    return makeEncoderRingMask(stripIndex, ringBitmaskForValue(norm01, mode));
}

Command8FeedbackCommand Command8FeedbackCommand::makeLcdCell(int row, int stripIndex, QString text)
{
    Command8FeedbackCommand cmd;
    cmd.kind = Kind::LcdCell;
    cmd.lcdRow = row;
    cmd.stripIndex = stripIndex;
    cmd.lcdText = std::move(text);
    return cmd;
}

Command8FeedbackCommand Command8FeedbackCommand::makeMotorFader(int stripIndex, double target01)
{
    Command8FeedbackCommand cmd;
    cmd.kind = Kind::MotorFader;
    cmd.stripIndex = stripIndex;
    cmd.faderTarget01 = target01;
    return cmd;
}

Command8FeedbackCommand Command8FeedbackCommand::makeRawMidi(QByteArray bytes)
{
    Command8FeedbackCommand cmd;
    cmd.kind = Kind::RawMidi;
    cmd.rawBytes = std::move(bytes);
    return cmd;
}

Command8MotorGate::Command8MotorGate(Command8MotorGateConfig config) : config_(config)
{
    if (!std::isfinite(config_.deadband) || config_.deadband < 0.0)
    {
        config_.deadband = 8.0 / static_cast<double>(kFaderMax10Bit);
    }
    if (!std::isfinite(config_.reversalHysteresis) || config_.reversalHysteresis < config_.deadband)
    {
        config_.reversalHysteresis =
            std::max(config_.deadband, 16.0 / static_cast<double>(kFaderMax10Bit));
    }
    if (config_.minIntervalMs < 0)
    {
        config_.minIntervalMs = 0;
    }
}

void Command8MotorGate::setRecallEnabled(bool enabled) noexcept
{
    recallEnabled_ = enabled;
    if (!recallEnabled_)
    {
        resetMotionState();
    }
}

bool Command8MotorGate::isTouched(int stripIndex) const noexcept
{
    return validStrip(stripIndex) && touched_[static_cast<std::size_t>(stripIndex)];
}

bool Command8MotorGate::anyFaderTouched() const noexcept
{
    return std::any_of(touched_.begin(), touched_.end(), [](bool v) { return v; });
}

void Command8MotorGate::setTouched(int stripIndex, bool touched) noexcept
{
    if (!validStrip(stripIndex))
    {
        return;
    }
    const auto idx = static_cast<std::size_t>(stripIndex);
    touched_[idx] = touched;
    if (touched)
    {
        lastAcceptedTarget01_[idx].reset();
        lastDirection_[idx] = 0;
    }
}

void Command8MotorGate::updateObservedPosition(int stripIndex, double normalized01) noexcept
{
    if (!validStrip(stripIndex) || !std::isfinite(normalized01))
    {
        return;
    }
    observedPosition01_[static_cast<std::size_t>(stripIndex)] = std::clamp(normalized01, 0.0, 1.0);
}

void Command8MotorGate::clearObservedPosition(int stripIndex) noexcept
{
    if (!validStrip(stripIndex))
    {
        return;
    }
    observedPosition01_[static_cast<std::size_t>(stripIndex)].reset();
}

std::optional<double> Command8MotorGate::observedPosition(int stripIndex) const noexcept
{
    if (!validStrip(stripIndex))
    {
        return std::nullopt;
    }
    return observedPosition01_[static_cast<std::size_t>(stripIndex)];
}

std::optional<double> Command8MotorGate::lastAcceptedTarget(int stripIndex) const noexcept
{
    if (!validStrip(stripIndex))
    {
        return std::nullopt;
    }
    return lastAcceptedTarget01_[static_cast<std::size_t>(stripIndex)];
}

std::optional<qint64> Command8MotorGate::lastCommandTimeMs(int stripIndex) const noexcept
{
    if (!validStrip(stripIndex))
    {
        return std::nullopt;
    }
    return lastCommandTimeMs_[static_cast<std::size_t>(stripIndex)];
}

void Command8MotorGate::resetMotionState() noexcept
{
    for (std::size_t i = 0; i < static_cast<std::size_t>(kStripCount); ++i)
    {
        lastAcceptedTarget01_[i].reset();
        lastDirection_[i] = 0;
        lastCommandTimeMs_[i].reset();
    }
}

MotorGateResult Command8MotorGate::requestLocalRecall(int stripIndex, double target01, qint64 nowMs)
{
    if (!validStrip(stripIndex))
    {
        return {
            MotorGateDecision::BlockedInvalidTarget,
            {},
            QStringLiteral("Motor recall strip index out of range (expected 0..7)"),
        };
    }

    if (!recallEnabled_)
    {
        return {
            MotorGateDecision::BlockedDisabled,
            {},
            QStringLiteral("Motor recall is disabled (listen-only default)"),
        };
    }

    const auto idx = static_cast<std::size_t>(stripIndex);
    if (touched_[idx])
    {
        return {
            MotorGateDecision::BlockedTouched,
            {},
            QStringLiteral("Motor recall blocked while fader %1 is touched").arg(stripIndex + 1),
        };
    }

    if (!std::isfinite(target01) || target01 < 0.0 || target01 > 1.0)
    {
        return {
            MotorGateDecision::BlockedInvalidTarget,
            {},
            QStringLiteral("Motor recall target must be finite within [0.0, 1.0]"),
        };
    }

    if (lastCommandTimeMs_[idx].has_value() && config_.minIntervalMs > 0)
    {
        const qint64 elapsed = nowMs - *lastCommandTimeMs_[idx];
        if (elapsed >= 0 && elapsed < config_.minIntervalMs)
        {
            return {
                MotorGateDecision::SuppressedRateLimit,
                {},
                QStringLiteral("Motor recall suppressed by per-strip rate limit"),
            };
        }
    }

    const std::optional<double> reference = lastAcceptedTarget01_[idx].has_value()
                                                ? lastAcceptedTarget01_[idx]
                                                : observedPosition01_[idx];
    if (reference.has_value())
    {
        const double delta = target01 - *reference;
        const double absDelta = std::abs(delta);
        if (absDelta <= config_.deadband)
        {
            return {
                MotorGateDecision::SuppressedDeadband,
                {},
                QStringLiteral("Motor recall suppressed within deadband"),
            };
        }
        const int dir = signOf(delta);
        if (lastDirection_[idx] != 0 && dir != 0 && dir != lastDirection_[idx] &&
            absDelta <= config_.reversalHysteresis)
        {
            return {
                MotorGateDecision::SuppressedHysteresis,
                {},
                QStringLiteral("Motor recall suppressed by reversal hysteresis guard"),
            };
        }
        if (dir != 0)
        {
            lastDirection_[idx] = dir;
        }
    }

    const QByteArray bytes = encodeMotorFader(stripIndex, target01);
    if (bytes.isEmpty())
    {
        return {
            MotorGateDecision::BlockedInvalidTarget,
            {},
            QStringLiteral("Failed to encode motor fader command"),
        };
    }

    lastAcceptedTarget01_[idx] = target01;
    lastCommandTimeMs_[idx] = nowMs;
    return {
        MotorGateDecision::Allowed,
        bytes,
        QStringLiteral("Allowed"),
    };
}

FeedbackEncodeResult Command8MotorGate::encodeSafeFeedback(const Command8FeedbackCommand& command,
                                                           bool isRemote, qint64 nowMs)
{
    switch (command.kind)
    {
    case Command8FeedbackCommand::Kind::Heartbeat:
    {
        const QByteArray msg = encodeHeartbeat();
        return {MotorGateDecision::Allowed, {msg}, QStringLiteral("Allowed")};
    }
    case Command8FeedbackCommand::Kind::ButtonLed:
    {
        const QByteArray msg = encodeButtonLed(command.buttonId, command.ledOn);
        if (msg.isEmpty())
        {
            return {
                MotorGateDecision::BlockedUnsupportedFeedback,
                {},
                QStringLiteral("Button has no addressable LED: %1").arg(command.buttonId),
            };
        }
        return {MotorGateDecision::Allowed, {msg}, QStringLiteral("Allowed")};
    }
    case Command8FeedbackCommand::Kind::StripSelectGreenLed:
    {
        const QByteArray msg = encodeStripSelectGreenLed(command.stripIndex, command.ledOn);
        if (msg.isEmpty())
        {
            return {
                MotorGateDecision::BlockedInvalidTarget,
                {},
                QStringLiteral("Invalid strip index for select green LED"),
            };
        }
        return {MotorGateDecision::Allowed, {msg}, QStringLiteral("Allowed")};
    }
    case Command8FeedbackCommand::Kind::StripRecArmLed:
    {
        const QByteArray msg = encodeStripRecArmLed(command.stripIndex, command.ledOn);
        if (msg.isEmpty())
        {
            return {
                MotorGateDecision::BlockedInvalidTarget,
                {},
                QStringLiteral("Invalid strip index for rec-arm LED"),
            };
        }
        return {MotorGateDecision::Allowed, {msg}, QStringLiteral("Allowed")};
    }
    case Command8FeedbackCommand::Kind::Meter:
    {
        const QByteArray msg = encodeMeter(command.stripIndex, command.meterLevel);
        if (msg.isEmpty())
        {
            return {
                MotorGateDecision::BlockedInvalidTarget,
                {},
                QStringLiteral("Invalid strip index for meter"),
            };
        }
        return {MotorGateDecision::Allowed, {msg}, QStringLiteral("Allowed")};
    }
    case Command8FeedbackCommand::Kind::EncoderRing:
    {
        const QByteArray msg = encodeEncoderRingMask(command.stripIndex, command.ringMask);
        if (msg.isEmpty())
        {
            return {
                MotorGateDecision::BlockedInvalidTarget,
                {},
                QStringLiteral("Invalid strip index for encoder ring"),
            };
        }
        return {MotorGateDecision::Allowed, {msg}, QStringLiteral("Allowed")};
    }
    case Command8FeedbackCommand::Kind::LcdCell:
    {
        const QByteArray msg = encodeLcdCell(command.lcdRow, command.stripIndex, command.lcdText);
        if (msg.isEmpty())
        {
            return {
                MotorGateDecision::BlockedInvalidTarget,
                {},
                QStringLiteral("Invalid row or strip index for LCD cell"),
            };
        }
        return {MotorGateDecision::Allowed, {msg}, QStringLiteral("Allowed")};
    }
    case Command8FeedbackCommand::Kind::MotorFader:
    {
        if (isRemote)
        {
            return {
                MotorGateDecision::BlockedRemoteForbidden,
                {},
                QStringLiteral(
                    "Remote motor fader commands are unconditionally forbidden (INV-03/D35)"),
            };
        }
        const MotorGateResult res =
            requestLocalRecall(command.stripIndex, command.faderTarget01, nowMs);
        if (!res.allowed())
        {
            return {res.decision, {}, res.reason};
        }
        return {MotorGateDecision::Allowed, {res.midiBytes}, res.reason};
    }
    case Command8FeedbackCommand::Kind::RawMidi:
    {
        if (command.rawBytes.isEmpty())
        {
            return {
                MotorGateDecision::BlockedInvalidTarget,
                {},
                QStringLiteral("Empty raw MIDI feedback"),
            };
        }
        if (isAnyMotorByteSequence(command.rawBytes))
        {
            if (isRemote)
            {
                return {
                    MotorGateDecision::BlockedRemoteForbidden,
                    {},
                    QStringLiteral("Remote raw MIDI contains forbidden motor command (INV-03/D35)"),
                };
            }
            return {
                MotorGateDecision::BlockedUnsupportedFeedback,
                {},
                QStringLiteral("Motor commands must use requestLocalRecall(), not RawMidi"),
            };
        }
        if (!isSafeDisplayMessage(command.rawBytes))
        {
            return {
                MotorGateDecision::BlockedUnsupportedFeedback,
                {},
                QStringLiteral("Unsupported raw MIDI feedback payload for Command|8"),
            };
        }
        return {MotorGateDecision::Allowed, {command.rawBytes}, QStringLiteral("Allowed")};
    }
    }

    return {
        MotorGateDecision::BlockedUnsupportedFeedback,
        {},
        QStringLiteral("Unsupported feedback command"),
    };
}

FeedbackEncodeResult
Command8MotorGate::encodeSafeFeedback(const astro::kit::FeedbackCommand& command, bool isRemote,
                                      qint64 nowMs)
{
    const QString& controlId = command.key.controlId;

    if (const auto faderStrip = parseStripIndexFromId(controlId, QStringLiteral("fader."));
        faderStrip.has_value() || command.key.channel == QLatin1String("motor"))
    {
        if (isRemote)
        {
            return {
                MotorGateDecision::BlockedRemoteForbidden,
                {},
                QStringLiteral(
                    "Remote motor fader commands are unconditionally forbidden (INV-03/D35)"),
            };
        }
        const int strip = faderStrip.value_or(0);
        double target01 = 0.0;
        if (command.value.kind == astro::kit::DeviceValueKind::Normalized)
        {
            target01 = command.value.numericValue;
        }
        else if (command.value.kind == astro::kit::DeviceValueKind::Raw)
        {
            target01 =
                static_cast<double>(command.value.rawValue) / static_cast<double>(kFaderMax10Bit);
        }
        else
        {
            return {
                MotorGateDecision::BlockedInvalidTarget,
                {},
                QStringLiteral("Motor fader feedback requires normalized or raw value"),
            };
        }
        return encodeSafeFeedback(Command8FeedbackCommand::makeMotorFader(strip, target01),
                                  /*isRemote=*/false, nowMs);
    }

    if (buttonInfoById(controlId).has_value())
    {
        bool on = false;
        if (command.value.kind == astro::kit::DeviceValueKind::Boolean)
        {
            on = command.value.boolValue;
        }
        else if (command.value.kind == astro::kit::DeviceValueKind::Raw)
        {
            on = command.value.rawValue > 0;
        }
        else if (command.value.kind == astro::kit::DeviceValueKind::Normalized)
        {
            on = command.value.numericValue > 0.0;
        }
        return encodeSafeFeedback(Command8FeedbackCommand::makeButtonLed(controlId, on), isRemote,
                                  nowMs);
    }

    if (const auto strip = parseStripIndexFromId(controlId, QStringLiteral("meter."));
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
        return encodeSafeFeedback(Command8FeedbackCommand::makeMeter(*strip, level), isRemote,
                                  nowMs);
    }

    if (const auto strip = parseStripIndexFromId(controlId, QStringLiteral("ring."));
        strip.has_value())
    {
        if (command.value.kind == astro::kit::DeviceValueKind::Raw)
        {
            return encodeSafeFeedback(
                Command8FeedbackCommand::makeEncoderRingMask(
                    *strip, static_cast<uint16_t>(std::clamp<qint64>(command.value.rawValue, 0,
                                                                     kEncoderRingMaskMax))),
                isRemote, nowMs);
        }
        if (command.value.kind == astro::kit::DeviceValueKind::Normalized)
        {
            return encodeSafeFeedback(
                Command8FeedbackCommand::makeEncoderRing(*strip, command.value.numericValue,
                                                         Command8RingMode::Pan),
                isRemote, nowMs);
        }
    }

    if (const auto topStrip = parseStripIndexFromId(controlId, QStringLiteral("lcd.top."));
        topStrip.has_value() && command.value.kind == astro::kit::DeviceValueKind::Text)
    {
        return encodeSafeFeedback(
            Command8FeedbackCommand::makeLcdCell(0, *topStrip, command.value.textValue), isRemote,
            nowMs);
    }

    if (const auto botStrip = parseStripIndexFromId(controlId, QStringLiteral("lcd.bottom."));
        botStrip.has_value() && command.value.kind == astro::kit::DeviceValueKind::Text)
    {
        return encodeSafeFeedback(
            Command8FeedbackCommand::makeLcdCell(1, *botStrip, command.value.textValue), isRemote,
            nowMs);
    }

    return {
        MotorGateDecision::BlockedUnsupportedFeedback,
        {},
        QStringLiteral("Unsupported feedback controlId: %1").arg(controlId),
    };
}

Command8AgentStripLights agentIndicatorLights(astro::plugins::AgentRunState state) noexcept
{
    using astro::plugins::AgentRunState;
    switch (state)
    {
    case AgentRunState::Running:
        return {true, false, false, false};
    case AgentRunState::WaitingApproval:
        return {false, true, false, false};
    case AgentRunState::Failed:
        return {false, false, true, true};
    case AgentRunState::Paused:
        return {false, true, true, false};
    case AgentRunState::Completed:
        return {true, false, false, false};
    case AgentRunState::Idle:
    case AgentRunState::Offline:
        return {};
    }
    return {};
}

} // namespace astro::devices::command8
