#pragma once

#include "AstroController/ControlSurfaceKit/DeviceContracts.h"

#include <QHash>
#include <QString>
#include <QStringView>
#include <QVector>
#include <QtTypes>

#include <cstddef>
#include <functional>
#include <list>
#include <optional>

namespace astro::kit
{

/// Deterministic target key used for feedback coalescing and request-state tracking.
struct FeedbackKey
{
    QString deviceId;
    QString controlId;
    QString channel;

    bool isValid() const noexcept;

    bool operator==(const FeedbackKey& other) const = default;
};

size_t qHash(const FeedbackKey& key, size_t seed = 0) noexcept;

/// Immutable feedback command bound to a key, payload, direction, generation, and scope.
struct FeedbackCommand
{
    QString commandId;
    FeedbackKey key;
    DeviceValue value;
    EffectDirection direction = EffectDirection::ToDevice;
    DeviceSource source = DeviceSource::Simulation;
    quint64 generation = 0;
    QString scopeId;
    EndpointProvenance provenance;
    bool coalescible = true;

    bool isValid() const noexcept;

    bool operator==(const FeedbackCommand& other) const = default;
};

enum class PreflightDecision
{
    Allow,
    Defer,
    Drop,
    Deny
};

QString preflightDecisionToString(PreflightDecision decision);

/// Pure preflight evaluation outcome.
/// An Allow decision does not dispatch, record a receipt, or replace final device safety gates.
struct FeedbackPreflight
{
    PreflightDecision decision = PreflightDecision::Deny;
    QString reason;

    bool isAllowed() const noexcept;
    bool isDeferred() const noexcept;
    bool isDropped() const noexcept;
    bool isDenied() const noexcept;

    static FeedbackPreflight allow(QString reason = {});
    static FeedbackPreflight defer(QString reason);
    static FeedbackPreflight drop(QString reason);
    static FeedbackPreflight deny(QString reason);

    static FeedbackPreflight evaluate(const FeedbackCommand& command, quint64 currentGeneration,
                                      QStringView currentScopeId = {},
                                      bool transportAvailable = true, bool authorized = true,
                                      QStringView denyReason = {});

    bool operator==(const FeedbackPreflight& other) const = default;
};

/// Planned feedback command paired with its preflight decision and injected monotonic timestamp.
struct FeedbackPlan
{
    FeedbackCommand command;
    FeedbackPreflight preflight;
    qint64 plannedAtMs = 0;

    bool shouldSend() const noexcept;
    bool shouldEnqueue() const noexcept;

    bool operator==(const FeedbackPlan& other) const = default;
};

enum class FeedbackReceiptStatus
{
    Accepted,
    Rejected,
    TimedOut,
    Superseded
};

QString feedbackReceiptStatusToString(FeedbackReceiptStatus status);

/// Transport outcome receipt. Transport acceptance is never a physical DeviceObservation.
struct FeedbackReceipt
{
    FeedbackKey key;
    QString commandId;
    DeviceValue value;
    FeedbackReceiptStatus status = FeedbackReceiptStatus::Rejected;
    quint64 generation = 0;
    QString scopeId;
    qint64 timestampMs = 0;
    QString reason;

    bool isAccepted() const noexcept;
    bool hasTransportAttempt() const noexcept;
    bool matchesScope(quint64 currentGeneration, QStringView currentScopeId = {}) const noexcept;

    bool operator==(const FeedbackReceipt& other) const = default;
};

/// Configuration for FeedbackQueue's deterministic rate limiter and failure cooldown.
struct FeedbackQueueConfig
{
    bool unlimited = false;
    double ratePerSecond = 60.0;
    int burstCapacity = 8;
    qint64 failureCooldownMs = 0;

    bool isValid() const noexcept;

    static FeedbackQueueConfig makeUnlimited() noexcept;
    static FeedbackQueueConfig makeTokenBucket(double ratePerSecond, int burstCapacity,
                                               qint64 failureCooldownMs = 0) noexcept;

    bool operator==(const FeedbackQueueConfig& other) const = default;
};

/// Deterministic FIFO feedback queue with per-key coalescing, token-bucket rate limiting,
/// and failure cooldown. Uses only injected monotonic timestamps (nowMs); never reads wall clock.
class FeedbackQueue
{
public:
    static std::optional<FeedbackQueue> create(const FeedbackQueueConfig& config);

    explicit FeedbackQueue(
        const FeedbackQueueConfig& config = FeedbackQueueConfig::makeUnlimited());
    FeedbackQueue(const FeedbackQueue& other);
    FeedbackQueue& operator=(const FeedbackQueue& other);
    FeedbackQueue(FeedbackQueue&& other) noexcept = default;
    FeedbackQueue& operator=(FeedbackQueue&& other) noexcept = default;
    ~FeedbackQueue() = default;

    const FeedbackQueueConfig& config() const noexcept;

    qsizetype count() const noexcept;
    bool isEmpty() const noexcept;
    bool contains(const FeedbackKey& key) const;
    std::optional<FeedbackCommand> peek(const FeedbackKey& key) const;
    QVector<FeedbackKey> orderedKeys() const;
    QVector<FeedbackCommand> orderedCommands() const;

    /// Coalesces in place when key is already queued (preserving FIFO order for distinct keys)
    /// and returns the superseded command if one existed.
    std::optional<FeedbackCommand> enqueue(FeedbackCommand command);

    /// Removes a queued key; reinserting it later appends to the back of the FIFO.
    std::optional<FeedbackCommand> cancel(const FeedbackKey& key);

    /// Refills token bucket using injected monotonic timestamp nowMs and drains eligible commands.
    /// Backwards timestamps reset token balance to zero and re-anchor refill without throwing.
    QVector<FeedbackCommand> drain(qint64 nowMs);

    /// Records a transport failure at nowMs, activating failureCooldownMs without refunding tokens
    /// or re-enqueueing drained work. Returns false without mutation if nowMs + cooldown overflows.
    bool noteFailure(qint64 nowMs) noexcept;

    /// Resets queued commands, refill anchor, cooldown deadline, and restores full burst capacity.
    QVector<FeedbackKey> clear();

    std::optional<double> availableTokens() const noexcept;
    std::optional<qint64> lastRefillMs() const noexcept;
    std::optional<qint64> retryAfterMs() const noexcept;
    bool isInCooldown(qint64 nowMs) const noexcept;

private:
    using EntryList = std::list<FeedbackCommand>;
    using EntryIter = EntryList::iterator;

    void rebuildLookup();

    FeedbackQueueConfig config_;
    EntryList entries_;
    QHash<FeedbackKey, EntryIter> byKey_;
    std::optional<double> tokens_;
    std::optional<qint64> lastRefillMs_;
    std::optional<qint64> retryAfterMs_;
};

enum class FeedbackSuppressionPolicy
{
    ProposeEveryRequest,
    SuppressAfterProposal,
    SuppressAfterAcceptedReceipt
};

enum class WithdrawnIntentPolicy
{
    Discard,
    RetainLatest
};

/// Deterministic request deduplication, withheld-intent, and scope/generation guard state.
/// Never dispatches I/O or fabricates transport acceptance.
class FeedbackRequestState
{
public:
    explicit FeedbackRequestState(
        FeedbackSuppressionPolicy suppressionPolicy =
            FeedbackSuppressionPolicy::SuppressAfterAcceptedReceipt,
        WithdrawnIntentPolicy withdrawnPolicy = WithdrawnIntentPolicy::Discard,
        quint64 activeGeneration = 0, QString activeScopeId = {});

    FeedbackRequestState(const FeedbackRequestState& other);
    FeedbackRequestState& operator=(const FeedbackRequestState& other);
    FeedbackRequestState(FeedbackRequestState&& other) noexcept = default;
    FeedbackRequestState& operator=(FeedbackRequestState&& other) noexcept = default;
    ~FeedbackRequestState() = default;

    FeedbackSuppressionPolicy suppressionPolicy() const noexcept;
    WithdrawnIntentPolicy withdrawnPolicy() const noexcept;

    quint64 activeGeneration() const noexcept;
    const QString& activeScopeId() const noexcept;
    bool matchesActiveScope(quint64 generation, QStringView scopeId) const noexcept;

    /// Switches active generation/scope; clears caches and withheld intent whenever either changes.
    void setActiveScope(quint64 generation, QString scopeId = {});

    /// Evaluates a candidate feedback command against active generation/scope and suppression
    /// policy. Returns the command if it should proceed, or std::nullopt if rejected or suppressed.
    std::optional<FeedbackCommand> propose(const FeedbackCommand& command);

    /// Records a transport receipt. Stale generation/scope or non-Accepted receipts are never
    /// promoted to accepted state; returns true only when an in-scope Accepted receipt is recorded.
    bool recordReceipt(const FeedbackReceipt& receipt);

    /// Stores the latest withheld intent without proposing, sending, or acknowledging it.
    /// Rejects stale generation/scope or invalid commands.
    bool withhold(const FeedbackCommand& command);

    /// Removes and returns the latest withheld intent for fresh evaluation (neither proposes nor
    /// sends).
    std::optional<FeedbackCommand> release(const FeedbackKey& key);

    /// Explicitly withdraws keys: always invalidates proposed/accepted caches, and either discards
    /// or retains withheld intent according to WithdrawnIntentPolicy.
    void withdraw(const QVector<FeedbackKey>& keys);
    void withdraw(const FeedbackKey& key);

    /// Invalidates proposed/accepted caches for keys without touching withheld intent.
    void invalidate(const QVector<FeedbackKey>& keys);
    void invalidate(const FeedbackKey& key);

    /// Cancels both withheld intent and proposed/accepted caches for key.
    void cancel(const FeedbackKey& key);

    /// Clears all proposed, accepted, and withheld state.
    void clear();

    bool hasProposed(const FeedbackKey& key) const;
    bool hasAccepted(const FeedbackKey& key) const;
    bool hasWithheld(const FeedbackKey& key) const;
    std::optional<DeviceValue> lastProposedValue(const FeedbackKey& key) const;
    std::optional<DeviceValue> lastAcceptedValue(const FeedbackKey& key) const;
    QVector<FeedbackKey> withheldKeys() const;

private:
    using WithheldList = std::list<FeedbackCommand>;
    using WithheldIter = WithheldList::iterator;

    void rebuildWithheldLookup();

    FeedbackSuppressionPolicy suppressionPolicy_ =
        FeedbackSuppressionPolicy::SuppressAfterAcceptedReceipt;
    WithdrawnIntentPolicy withdrawnPolicy_ = WithdrawnIntentPolicy::Discard;
    quint64 activeGeneration_ = 0;
    QString activeScopeId_;
    QHash<FeedbackKey, DeviceValue> proposed_;
    QHash<FeedbackKey, DeviceValue> accepted_;
    WithheldList withheld_;
    QHash<FeedbackKey, WithheldIter> withheldByKey_;
};

} // namespace astro::kit

namespace std
{

template <> struct hash<astro::kit::FeedbackKey>
{
    size_t operator()(const astro::kit::FeedbackKey& key) const noexcept
    {
        return astro::kit::qHash(key);
    }
};

} // namespace std
