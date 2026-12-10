#include "AstroController/ControlSurfaceKit/FeedbackPlanning.h"

#include <QHashFunctions>

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace astro::kit
{

bool FeedbackKey::isValid() const noexcept
{
    return !deviceId.isEmpty() && !controlId.isEmpty();
}

size_t qHash(const FeedbackKey& key, size_t seed) noexcept
{
    return qHashMulti(seed, key.deviceId, key.controlId, key.channel);
}

bool FeedbackCommand::isValid() const noexcept
{
    return key.isValid() && value.isFinite();
}

QString preflightDecisionToString(PreflightDecision decision)
{
    switch (decision)
    {
    case PreflightDecision::Allow:
        return QStringLiteral("allow");
    case PreflightDecision::Defer:
        return QStringLiteral("defer");
    case PreflightDecision::Drop:
        return QStringLiteral("drop");
    case PreflightDecision::Deny:
        return QStringLiteral("deny");
    }
    return QStringLiteral("deny");
}

bool FeedbackPreflight::isAllowed() const noexcept
{
    return decision == PreflightDecision::Allow;
}

bool FeedbackPreflight::isDeferred() const noexcept
{
    return decision == PreflightDecision::Defer;
}

bool FeedbackPreflight::isDropped() const noexcept
{
    return decision == PreflightDecision::Drop;
}

bool FeedbackPreflight::isDenied() const noexcept
{
    return decision == PreflightDecision::Deny;
}

FeedbackPreflight FeedbackPreflight::allow(QString reason)
{
    return FeedbackPreflight{PreflightDecision::Allow, std::move(reason)};
}

FeedbackPreflight FeedbackPreflight::defer(QString reason)
{
    return FeedbackPreflight{PreflightDecision::Defer, std::move(reason)};
}

FeedbackPreflight FeedbackPreflight::drop(QString reason)
{
    return FeedbackPreflight{PreflightDecision::Drop, std::move(reason)};
}

FeedbackPreflight FeedbackPreflight::deny(QString reason)
{
    return FeedbackPreflight{PreflightDecision::Deny, std::move(reason)};
}

FeedbackPreflight FeedbackPreflight::evaluate(const FeedbackCommand& command,
                                              quint64 currentGeneration, QStringView currentScopeId,
                                              bool transportAvailable, bool authorized,
                                              QStringView denyReason)
{
    if (!command.isValid())
    {
        return deny(QStringLiteral("invalid_command"));
    }
    if (command.generation != currentGeneration)
    {
        return drop(QStringLiteral("stale_generation"));
    }
    if (command.scopeId != currentScopeId)
    {
        return drop(QStringLiteral("stale_scope"));
    }
    if (!authorized)
    {
        return deny(denyReason.isEmpty() ? QStringLiteral("unauthorized") : denyReason.toString());
    }
    if (!transportAvailable)
    {
        return defer(QStringLiteral("transport_unavailable"));
    }
    return allow();
}

bool FeedbackPlan::shouldSend() const noexcept
{
    return preflight.isAllowed();
}

bool FeedbackPlan::shouldEnqueue() const noexcept
{
    return preflight.isAllowed() && command.coalescible;
}

QString feedbackReceiptStatusToString(FeedbackReceiptStatus status)
{
    switch (status)
    {
    case FeedbackReceiptStatus::Accepted:
        return QStringLiteral("accepted");
    case FeedbackReceiptStatus::Rejected:
        return QStringLiteral("rejected");
    case FeedbackReceiptStatus::TimedOut:
        return QStringLiteral("timed_out");
    case FeedbackReceiptStatus::Superseded:
        return QStringLiteral("superseded");
    }
    return QStringLiteral("rejected");
}

bool FeedbackReceipt::isAccepted() const noexcept
{
    return status == FeedbackReceiptStatus::Accepted;
}

bool FeedbackReceipt::hasTransportAttempt() const noexcept
{
    return status == FeedbackReceiptStatus::Accepted || status == FeedbackReceiptStatus::Rejected ||
           status == FeedbackReceiptStatus::TimedOut;
}

bool FeedbackReceipt::matchesScope(quint64 currentGeneration,
                                   QStringView currentScopeId) const noexcept
{
    return generation == currentGeneration && scopeId == currentScopeId;
}

bool FeedbackQueueConfig::isValid() const noexcept
{
    if (unlimited)
    {
        return true;
    }
    return std::isfinite(ratePerSecond) && ratePerSecond > 0.0 && burstCapacity > 0 &&
           burstCapacity <= 1'000'000 && failureCooldownMs >= 0;
}

FeedbackQueueConfig FeedbackQueueConfig::makeUnlimited() noexcept
{
    FeedbackQueueConfig cfg;
    cfg.unlimited = true;
    return cfg;
}

FeedbackQueueConfig FeedbackQueueConfig::makeTokenBucket(double ratePerSecond, int burstCapacity,
                                                         qint64 failureCooldownMs) noexcept
{
    FeedbackQueueConfig cfg;
    cfg.unlimited = false;
    cfg.ratePerSecond = ratePerSecond;
    cfg.burstCapacity = burstCapacity;
    cfg.failureCooldownMs = failureCooldownMs;
    return cfg;
}

std::optional<FeedbackQueue> FeedbackQueue::create(const FeedbackQueueConfig& config)
{
    if (!config.isValid())
    {
        return std::nullopt;
    }
    return FeedbackQueue(config);
}

FeedbackQueue::FeedbackQueue(const FeedbackQueueConfig& config) : config_(config)
{
    if (!config_.isValid())
    {
        throw std::invalid_argument("Invalid FeedbackQueueConfig");
    }
    if (!config_.unlimited)
    {
        tokens_ = static_cast<double>(config_.burstCapacity);
    }
}

FeedbackQueue::FeedbackQueue(const FeedbackQueue& other)
    : config_(other.config_), entries_(other.entries_), tokens_(other.tokens_),
      lastRefillMs_(other.lastRefillMs_), retryAfterMs_(other.retryAfterMs_)
{
    rebuildLookup();
}

FeedbackQueue& FeedbackQueue::operator=(const FeedbackQueue& other)
{
    if (this == &other)
    {
        return *this;
    }
    config_ = other.config_;
    entries_ = other.entries_;
    tokens_ = other.tokens_;
    lastRefillMs_ = other.lastRefillMs_;
    retryAfterMs_ = other.retryAfterMs_;
    rebuildLookup();
    return *this;
}

const FeedbackQueueConfig& FeedbackQueue::config() const noexcept
{
    return config_;
}

qsizetype FeedbackQueue::count() const noexcept
{
    return static_cast<qsizetype>(entries_.size());
}

bool FeedbackQueue::isEmpty() const noexcept
{
    return entries_.empty();
}

bool FeedbackQueue::contains(const FeedbackKey& key) const
{
    return byKey_.contains(key);
}

std::optional<FeedbackCommand> FeedbackQueue::peek(const FeedbackKey& key) const
{
    const auto it = byKey_.constFind(key);
    if (it == byKey_.constEnd())
    {
        return std::nullopt;
    }
    return *it.value();
}

QVector<FeedbackKey> FeedbackQueue::orderedKeys() const
{
    QVector<FeedbackKey> keys;
    keys.reserve(count());
    for (const FeedbackCommand& command : entries_)
    {
        keys.push_back(command.key);
    }
    return keys;
}

QVector<FeedbackCommand> FeedbackQueue::orderedCommands() const
{
    QVector<FeedbackCommand> result;
    result.reserve(count());
    for (const FeedbackCommand& command : entries_)
    {
        result.push_back(command);
    }
    return result;
}

std::optional<FeedbackCommand> FeedbackQueue::enqueue(FeedbackCommand command)
{
    const auto existing = byKey_.find(command.key);
    if (existing != byKey_.end())
    {
        FeedbackCommand previous = std::move(*(existing.value()));
        *(existing.value()) = std::move(command);
        return previous;
    }

    const FeedbackKey key = command.key;
    entries_.push_back(std::move(command));
    byKey_.insert(key, std::prev(entries_.end()));
    return std::nullopt;
}

std::optional<FeedbackCommand> FeedbackQueue::cancel(const FeedbackKey& key)
{
    const auto it = byKey_.find(key);
    if (it == byKey_.end())
    {
        return std::nullopt;
    }
    FeedbackCommand removed = std::move(*(it.value()));
    entries_.erase(it.value());
    byKey_.erase(it);
    return removed;
}

QVector<FeedbackCommand> FeedbackQueue::drain(qint64 nowMs)
{
    if (!config_.unlimited)
    {
        if (lastRefillMs_.has_value())
        {
            const qint64 elapsedMs = nowMs - *lastRefillMs_;
            if (elapsedMs < 0)
            {
                tokens_ = 0.0;
            }
            else
            {
                const double added =
                    (static_cast<double>(elapsedMs) / 1000.0) * config_.ratePerSecond;
                tokens_ = std::min(static_cast<double>(config_.burstCapacity), *tokens_ + added);
            }
        }
        lastRefillMs_ = nowMs;
    }

    if (retryAfterMs_.has_value() && nowMs < *retryAfterMs_)
    {
        return {};
    }

    const qsizetype available =
        config_.unlimited ? count()
                          : std::max<qsizetype>(0, static_cast<qsizetype>(std::floor(*tokens_)));
    const qsizetype amount = std::min(count(), available);

    QVector<FeedbackCommand> drained;
    drained.reserve(amount);
    for (qsizetype i = 0; i < amount; ++i)
    {
        FeedbackCommand command = std::move(entries_.front());
        byKey_.remove(command.key);
        entries_.pop_front();
        drained.push_back(std::move(command));
    }

    if (!config_.unlimited && tokens_.has_value())
    {
        *tokens_ -= static_cast<double>(drained.size());
    }

    return drained;
}

bool FeedbackQueue::noteFailure(qint64 nowMs) noexcept
{
    if (config_.unlimited)
    {
        return true;
    }
    if (nowMs > std::numeric_limits<qint64>::max() - config_.failureCooldownMs)
    {
        return false;
    }
    retryAfterMs_ = nowMs + config_.failureCooldownMs;
    return true;
}

QVector<FeedbackKey> FeedbackQueue::clear()
{
    QVector<FeedbackKey> removed = orderedKeys();
    entries_.clear();
    byKey_.clear();
    lastRefillMs_.reset();
    retryAfterMs_.reset();
    if (!config_.unlimited)
    {
        tokens_ = static_cast<double>(config_.burstCapacity);
    }
    return removed;
}

std::optional<double> FeedbackQueue::availableTokens() const noexcept
{
    return tokens_;
}

std::optional<qint64> FeedbackQueue::lastRefillMs() const noexcept
{
    return lastRefillMs_;
}

std::optional<qint64> FeedbackQueue::retryAfterMs() const noexcept
{
    return retryAfterMs_;
}

bool FeedbackQueue::isInCooldown(qint64 nowMs) const noexcept
{
    return retryAfterMs_.has_value() && nowMs < *retryAfterMs_;
}

void FeedbackQueue::rebuildLookup()
{
    byKey_.clear();
    byKey_.reserve(static_cast<qsizetype>(entries_.size()));
    for (auto it = entries_.begin(); it != entries_.end(); ++it)
    {
        byKey_.insert(it->key, it);
    }
}

FeedbackRequestState::FeedbackRequestState(FeedbackSuppressionPolicy suppressionPolicy,
                                           WithdrawnIntentPolicy withdrawnPolicy,
                                           quint64 activeGeneration, QString activeScopeId)
    : suppressionPolicy_(suppressionPolicy), withdrawnPolicy_(withdrawnPolicy),
      activeGeneration_(activeGeneration), activeScopeId_(std::move(activeScopeId))
{
}

FeedbackRequestState::FeedbackRequestState(const FeedbackRequestState& other)
    : suppressionPolicy_(other.suppressionPolicy_), withdrawnPolicy_(other.withdrawnPolicy_),
      activeGeneration_(other.activeGeneration_), activeScopeId_(other.activeScopeId_),
      proposed_(other.proposed_), accepted_(other.accepted_), withheld_(other.withheld_)
{
    rebuildWithheldLookup();
}

FeedbackRequestState& FeedbackRequestState::operator=(const FeedbackRequestState& other)
{
    if (this == &other)
    {
        return *this;
    }
    suppressionPolicy_ = other.suppressionPolicy_;
    withdrawnPolicy_ = other.withdrawnPolicy_;
    activeGeneration_ = other.activeGeneration_;
    activeScopeId_ = other.activeScopeId_;
    proposed_ = other.proposed_;
    accepted_ = other.accepted_;
    withheld_ = other.withheld_;
    rebuildWithheldLookup();
    return *this;
}

FeedbackSuppressionPolicy FeedbackRequestState::suppressionPolicy() const noexcept
{
    return suppressionPolicy_;
}

WithdrawnIntentPolicy FeedbackRequestState::withdrawnPolicy() const noexcept
{
    return withdrawnPolicy_;
}

quint64 FeedbackRequestState::activeGeneration() const noexcept
{
    return activeGeneration_;
}

const QString& FeedbackRequestState::activeScopeId() const noexcept
{
    return activeScopeId_;
}

bool FeedbackRequestState::matchesActiveScope(quint64 generation,
                                              QStringView scopeId) const noexcept
{
    return generation == activeGeneration_ && scopeId == activeScopeId_;
}

void FeedbackRequestState::setActiveScope(quint64 generation, QString scopeId)
{
    if (generation == activeGeneration_ && scopeId == activeScopeId_)
    {
        return;
    }
    activeGeneration_ = generation;
    activeScopeId_ = std::move(scopeId);
    clear();
}

std::optional<FeedbackCommand> FeedbackRequestState::propose(const FeedbackCommand& command)
{
    if (!command.isValid() || !matchesActiveScope(command.generation, command.scopeId))
    {
        return std::nullopt;
    }

    switch (suppressionPolicy_)
    {
    case FeedbackSuppressionPolicy::ProposeEveryRequest:
        return command;
    case FeedbackSuppressionPolicy::SuppressAfterProposal:
    {
        const auto it = proposed_.constFind(command.key);
        if (it != proposed_.constEnd() && it.value() == command.value)
        {
            return std::nullopt;
        }
        proposed_.insert(command.key, command.value);
        return command;
    }
    case FeedbackSuppressionPolicy::SuppressAfterAcceptedReceipt:
    {
        const auto it = accepted_.constFind(command.key);
        if (it != accepted_.constEnd() && it.value() == command.value)
        {
            return std::nullopt;
        }
        return command;
    }
    }
    return std::nullopt;
}

bool FeedbackRequestState::recordReceipt(const FeedbackReceipt& receipt)
{
    if (!receipt.key.isValid() || !receipt.value.isFinite() ||
        !matchesActiveScope(receipt.generation, receipt.scopeId))
    {
        return false;
    }
    if (!receipt.isAccepted())
    {
        return false;
    }
    accepted_.insert(receipt.key, receipt.value);
    return true;
}

bool FeedbackRequestState::withhold(const FeedbackCommand& command)
{
    if (!command.isValid() || !matchesActiveScope(command.generation, command.scopeId))
    {
        return false;
    }
    const auto existing = withheldByKey_.find(command.key);
    if (existing != withheldByKey_.end())
    {
        *(existing.value()) = command;
        return true;
    }
    const FeedbackKey key = command.key;
    withheld_.push_back(command);
    withheldByKey_.insert(key, std::prev(withheld_.end()));
    return true;
}

std::optional<FeedbackCommand> FeedbackRequestState::release(const FeedbackKey& key)
{
    const auto it = withheldByKey_.find(key);
    if (it == withheldByKey_.end())
    {
        return std::nullopt;
    }
    FeedbackCommand command = std::move(*(it.value()));
    withheld_.erase(it.value());
    withheldByKey_.erase(it);
    if (!matchesActiveScope(command.generation, command.scopeId))
    {
        return std::nullopt;
    }
    return command;
}

void FeedbackRequestState::withdraw(const QVector<FeedbackKey>& keys)
{
    invalidate(keys);
    if (withdrawnPolicy_ == WithdrawnIntentPolicy::Discard)
    {
        for (const FeedbackKey& key : keys)
        {
            (void)release(key);
        }
    }
}

void FeedbackRequestState::withdraw(const FeedbackKey& key)
{
    withdraw(QVector<FeedbackKey>{key});
}

void FeedbackRequestState::invalidate(const QVector<FeedbackKey>& keys)
{
    for (const FeedbackKey& key : keys)
    {
        proposed_.remove(key);
        accepted_.remove(key);
    }
}

void FeedbackRequestState::invalidate(const FeedbackKey& key)
{
    proposed_.remove(key);
    accepted_.remove(key);
}

void FeedbackRequestState::cancel(const FeedbackKey& key)
{
    (void)release(key);
    invalidate(key);
}

void FeedbackRequestState::clear()
{
    proposed_.clear();
    accepted_.clear();
    withheld_.clear();
    withheldByKey_.clear();
}

bool FeedbackRequestState::hasProposed(const FeedbackKey& key) const
{
    return proposed_.contains(key);
}

bool FeedbackRequestState::hasAccepted(const FeedbackKey& key) const
{
    return accepted_.contains(key);
}

bool FeedbackRequestState::hasWithheld(const FeedbackKey& key) const
{
    return withheldByKey_.contains(key);
}

std::optional<DeviceValue> FeedbackRequestState::lastProposedValue(const FeedbackKey& key) const
{
    const auto it = proposed_.constFind(key);
    if (it == proposed_.constEnd())
    {
        return std::nullopt;
    }
    return it.value();
}

std::optional<DeviceValue> FeedbackRequestState::lastAcceptedValue(const FeedbackKey& key) const
{
    const auto it = accepted_.constFind(key);
    if (it == accepted_.constEnd())
    {
        return std::nullopt;
    }
    return it.value();
}

QVector<FeedbackKey> FeedbackRequestState::withheldKeys() const
{
    QVector<FeedbackKey> keys;
    keys.reserve(static_cast<qsizetype>(withheld_.size()));
    for (const FeedbackCommand& command : withheld_)
    {
        keys.push_back(command.key);
    }
    return keys;
}

void FeedbackRequestState::rebuildWithheldLookup()
{
    withheldByKey_.clear();
    withheldByKey_.reserve(static_cast<qsizetype>(withheld_.size()));
    for (auto it = withheld_.begin(); it != withheld_.end(); ++it)
    {
        withheldByKey_.insert(it->key, it);
    }
}

} // namespace astro::kit
