#include "AstroController/Devices/BCR2000/BCR2000Safety.h"

#include <cmath>

namespace astro::devices::bcr2000
{

QString hardwareOutputModeToString(HardwareOutputMode mode)
{
    switch (mode)
    {
    case HardwareOutputMode::Observe:
        return QStringLiteral("observe");
    case HardwareOutputMode::Write:
        return QStringLiteral("write");
    }
    return QStringLiteral("observe");
}

std::optional<HardwareOutputMode> hardwareOutputModeFromString(QStringView text)
{
    const QString lowered = text.toString().trimmed().toLower();
    if (lowered == QLatin1String("observe"))
    {
        return HardwareOutputMode::Observe;
    }
    if (lowered == QLatin1String("write"))
    {
        return HardwareOutputMode::Write;
    }
    return std::nullopt;
}

bool FeedbackPolicy::isValid() const noexcept
{
    return std::isfinite(ratePerSecond) && ratePerSecond > 0.0 && ratePerSecond <= 1000.0
           && burstCapacity >= 1 && burstCapacity <= 128 && failureCooldownMs >= 0
           && failureCooldownMs <= 30000 && echoWindowMs >= 0 && echoWindowMs <= 5000;
}

bool FeedbackPolicy::canWriteHardwareDisplay() const noexcept
{
    return hardwareOutput == HardwareOutputMode::Write && displayPermission;
}

EchoWindow::EchoWindow(qint64 windowMs) noexcept
    : windowMs_(windowMs >= 0 ? windowMs : 0)
{
}

qint64 EchoWindow::windowMs() const noexcept
{
    return windowMs_;
}

void EchoWindow::setWindowMs(qint64 windowMs) noexcept
{
    windowMs_ = (windowMs >= 0) ? windowMs : 0;
}

void EchoWindow::recordAcceptedSend(
    uint8_t channel,
    uint8_t controller,
    uint8_t value,
    qint64 acceptedAtMs,
    bool isButton)
{
    // BCR2000 buttons never echo LED feedback; suppressing buttons would drop genuine presses.
    if (isButton || channel >= 16U || controller >= 128U || value >= 128U)
    {
        return;
    }
    recent_.insert(makeKey(channel, controller), Record{value, acceptedAtMs});
}

bool EchoWindow::isEcho(
    uint8_t channel,
    uint8_t controller,
    uint8_t value,
    qint64 receivedAtMs,
    bool isButton) const noexcept
{
    if (isButton || windowMs_ <= 0 || channel >= 16U || controller >= 128U || value >= 128U)
    {
        return false;
    }

    const auto it = recent_.constFind(makeKey(channel, controller));
    if (it == recent_.cend())
    {
        return false;
    }

    if (it->value != value)
    {
        return false;
    }

    if (receivedAtMs < it->acceptedAtMs)
    {
        return false;
    }

    return (receivedAtMs - it->acceptedAtMs) < windowMs_;
}

qsizetype EchoWindow::trackedCount() const noexcept
{
    return recent_.size();
}

void EchoWindow::clear()
{
    recent_.clear();
}

quint16 EchoWindow::makeKey(uint8_t channel, uint8_t controller) noexcept
{
    return static_cast<quint16>((static_cast<quint16>(channel & 0x0FU) << 8U)
                                | static_cast<quint16>(controller & 0x7FU));
}

astro::kit::FeedbackQueue BCR2000FeedbackController::makeQueue(const FeedbackPolicy& policy)
{
    const FeedbackPolicy effective = policy.isValid() ? policy : FeedbackPolicy{};
    const auto cfg = astro::kit::FeedbackQueueConfig::makeTokenBucket(
        effective.ratePerSecond,
        effective.burstCapacity,
        effective.failureCooldownMs);
    auto created = astro::kit::FeedbackQueue::create(cfg);
    if (created.has_value())
    {
        return std::move(*created);
    }
    return astro::kit::FeedbackQueue(astro::kit::FeedbackQueueConfig::makeTokenBucket(120.0, 4, 1000));
}

BCR2000FeedbackController::BCR2000FeedbackController(const FeedbackPolicy& policy)
    : policy_(policy.isValid() ? policy : FeedbackPolicy{})
    , queue_(makeQueue(policy_))
    , echoWindow_(policy_.echoWindowMs)
{
}

const FeedbackPolicy& BCR2000FeedbackController::policy() const noexcept
{
    return policy_;
}

HardwareOutputMode BCR2000FeedbackController::hardwareOutputMode() const noexcept
{
    return policy_.hardwareOutput;
}

void BCR2000FeedbackController::setHardwareOutputMode(HardwareOutputMode mode) noexcept
{
    policy_.hardwareOutput = mode;
}

bool BCR2000FeedbackController::displayPermission() const noexcept
{
    return policy_.displayPermission;
}

void BCR2000FeedbackController::setDisplayPermission(bool granted) noexcept
{
    policy_.displayPermission = granted;
}

bool BCR2000FeedbackController::isHardwareDisplayAllowed() const noexcept
{
    return policy_.canWriteHardwareDisplay();
}

BCR2000FeedbackController::EnqueueResult BCR2000FeedbackController::enqueueFeedback(
    const QString& controlId,
    uint8_t channel,
    uint8_t controller,
    uint8_t value,
    bool isButton,
    astro::kit::DeviceSource source)
{
    if (controlId.trimmed().isEmpty() || channel >= 16U || controller >= 128U || value >= 128U)
    {
        return EnqueueResult::DeniedInvalid;
    }

    // Decision D35: Hardware display/LED feedback requires BOTH hardwareOutput == Write
    // AND displayPermission == true.
    if (source == astro::kit::DeviceSource::Hardware)
    {
        if (policy_.hardwareOutput != HardwareOutputMode::Write)
        {
            return EnqueueResult::DeniedObserveOnly;
        }
        if (!policy_.displayPermission)
        {
            return EnqueueResult::DeniedNoDisplayPermission;
        }
    }

    astro::kit::FeedbackKey key{
        QStringLiteral("bcr2000"),
        controlId,
        QStringLiteral("ch%1.cc%2").arg(static_cast<int>(channel)).arg(static_cast<int>(controller))};

    astro::kit::FeedbackCommand cmd;
    cmd.commandId = QStringLiteral("bcr.fb.%1").arg(++sequence_);
    cmd.key = key;
    cmd.value = astro::kit::DeviceValue::fromRaw(static_cast<qint64>(value));
    cmd.direction = astro::kit::EffectDirection::ToDevice;
    cmd.source = source;
    cmd.generation = generation_;
    cmd.scopeId = QStringLiteral("bcr2000");
    cmd.coalescible = true;

    QByteArray midiBytes(3, '\0');
    midiBytes[0] = static_cast<char>(0xB0U | (channel & 0x0FU));
    midiBytes[1] = static_cast<char>(controller);
    midiBytes[2] = static_cast<char>(value);

    // Coalesce in-place via ControlSurfaceKit::FeedbackQueue.
    (void)queue_.enqueue(cmd);
    payloads_.insert(key, QueuedFeedback{cmd, midiBytes, channel, controller, value, isButton});
    return EnqueueResult::Queued;
}

QVector<BCR2000FeedbackController::QueuedFeedback> BCR2000FeedbackController::drain(qint64 nowMs)
{
    const QVector<astro::kit::FeedbackCommand> drained = queue_.drain(nowMs);
    QVector<QueuedFeedback> ready;
    ready.reserve(drained.size());

    for (const auto& cmd : drained)
    {
        const auto it = payloads_.find(cmd.key);
        if (it == payloads_.end())
        {
            continue;
        }
        QueuedFeedback item = *it;
        payloads_.erase(it);

        // Re-check Decision D35 gate at drain time in case policy changed while queued.
        if (item.command.source == astro::kit::DeviceSource::Hardware
            && !isHardwareDisplayAllowed())
        {
            continue;
        }
        ready.append(std::move(item));
    }

    return ready;
}

void BCR2000FeedbackController::recordAcceptedSend(
    uint8_t channel,
    uint8_t controller,
    uint8_t value,
    qint64 acceptedAtMs,
    bool isButton)
{
    // Decision D33: Echo evidence is recorded strictly after transport accepts the send.
    echoWindow_.recordAcceptedSend(channel, controller, value, acceptedAtMs, isButton);
}

void BCR2000FeedbackController::recordAcceptedSend(const QueuedFeedback& sent, qint64 acceptedAtMs)
{
    recordAcceptedSend(sent.channel, sent.controller, sent.value, acceptedAtMs, sent.isButton);
}

bool BCR2000FeedbackController::noteTransportFailure(qint64 nowMs) noexcept
{
    // Failure activates cooldown in FeedbackQueue and NEVER records echo evidence.
    return queue_.noteFailure(nowMs);
}

bool BCR2000FeedbackController::isFeedbackEcho(
    uint8_t channel,
    uint8_t controller,
    uint8_t value,
    qint64 receivedAtMs,
    bool isButton) const noexcept
{
    return echoWindow_.isEcho(channel, controller, value, receivedAtMs, isButton);
}

qsizetype BCR2000FeedbackController::pendingCount() const noexcept
{
    return queue_.count();
}

void BCR2000FeedbackController::clear()
{
    (void)queue_.clear();
    payloads_.clear();
    echoWindow_.clear();
    ++generation_;
}

const astro::kit::FeedbackQueue& BCR2000FeedbackController::queue() const noexcept
{
    return queue_;
}

const EchoWindow& BCR2000FeedbackController::echoWindow() const noexcept
{
    return echoWindow_;
}

} // namespace astro::devices::bcr2000
