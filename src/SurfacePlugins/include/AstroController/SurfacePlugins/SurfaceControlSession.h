#pragma once

#include "AstroController/SurfacePlugins/ParameterContracts.h"

#include <QJsonObject>
#include <QJsonValue>
#include <QMap>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>

#include <cstdint>
#include <optional>

namespace astro::plugins
{

enum class Origin
{
    Simulation,
    Hardware
};

QString toQString(Origin origin);
std::optional<Origin> originFromString(const QString& text);

enum class ClockMode
{
    Stepped,
    Realtime
};

QString toQString(ClockMode mode);

enum class ControlInputKind
{
    Absolute,
    Relative,
    Button
};

QString toQString(ControlInputKind kind);
std::optional<ControlInputKind> controlInputKindFromString(const QString& text);

enum class ControlEncoding
{
    Scalar,
    SignedDelta,
    Boolean
};

QString toQString(ControlEncoding encoding);
std::optional<ControlEncoding> controlEncodingFromString(const QString& text);

enum class ControlFeedbackKind
{
    Value,
    Indicator
};

QString toQString(ControlFeedbackKind kind);
std::optional<ControlFeedbackKind> controlFeedbackKindFromString(const QString& text);

enum class ControlDisposition
{
    Accepted,
    Ignored
};

QString toQString(ControlDisposition disposition);

enum class ControlEventKind
{
    Input,
    Feedback,
    Actual
};

QString toQString(ControlEventKind kind);

enum class WriteClass
{
    Input,
    Feedback,
    Renew,
    Admin
};

enum class ControlLinkState
{
    Connected,
    Disconnected
};

QString toQString(ControlLinkState state);

struct ControlValueRange
{
    double minimum = 0.0;
    double maximum = 1.0;
    std::optional<double> step;

    Result<void> validate() const;
    bool contains(double value) const;

    bool operator==(const ControlValueRange& other) const = default;
    QJsonObject toJson() const;
};

struct ControlMapping
{
    enum class Kind
    {
        Parameter,
        Action
    };

    Kind kind = Kind::Parameter;
    QString id;

    bool operator==(const ControlMapping& other) const = default;
    QJsonObject toJson() const;
};

struct ControlHold
{
    static constexpr qint64 kMaxHoldMs = 10000;

    QJsonValue restValue;
    qint64 maxHoldMs = kMaxHoldMs;

    bool operator==(const ControlHold& other) const;
    QJsonObject toJson() const;
};

struct ControlDescriptor
{
    QString id;
    ControlInputKind inputKind = ControlInputKind::Absolute;
    ControlEncoding encoding = ControlEncoding::Scalar;
    std::optional<ControlValueRange> range;
    std::optional<ControlValueRange> feedbackRange;
    QVector<ControlFeedbackKind> feedbackKinds;
    std::optional<ControlMapping> mapping;
    std::optional<ControlHold> hold;
    std::optional<bool> acceptsInput;

    bool admits(const QJsonValue& value) const;

    bool operator==(const ControlDescriptor& other) const;
    QJsonObject toJson() const;
};

struct ControlProfile
{
    QString id;
    QString version;
    QVector<ControlDescriptor> controls;
    QStringList capabilities;

    static const QSet<QString>& registeredCapabilities();
    static bool isHostPrivateCapability(const QString& value);

    Result<void> validate() const;
    QString mappingRevision() const;
    const ControlDescriptor* findControl(const QString& controlId) const;

    bool operator==(const ControlProfile& other) const = default;
    QJsonObject toJson() const;
};

struct ControlWriteLimits
{
    qint64 windowMs = 1000;
    int inputPerWindow = 60;
    int feedbackPerWindow = 120;
    int renewPerWindow = 60;
    int adminPerWindow = 10;

    Result<void> validate() const;
    int limitFor(WriteClass writeClass) const;

    bool operator==(const ControlWriteLimits& other) const = default;
    QJsonObject toJson() const;
};

struct ControlExpected
{
    QString instanceId;
    QString epoch;
    QString mappingRevision;
    QString profileId;
    QString profileVersion;

    bool operator==(const ControlExpected& other) const = default;

    QJsonObject toJson() const;
    static Result<ControlExpected> fromJson(const QJsonObject& json);
};

struct SessionCallAuth
{
    bool allowWrite = true;
    bool allowAdmin = false;
    QString writerId;
};

struct ControlInputRequest
{
    ControlExpected expected;
    std::optional<QString> expectedSequence;
    std::optional<QString> expectedInputSequence;
    std::optional<QJsonValue> expectedValue;
    QString controlId;
    QString encoding;
    QJsonValue value;
    std::optional<qint64> holdDurationMs;
};

struct ControlHoldRequest
{
    ControlExpected expected;
    std::optional<QString> expectedSequence;
    std::optional<QString> expectedInputSequence;
    QString controlId;
    QString encoding;
    std::optional<QJsonValue> value;
    qint64 holdDurationMs = 0;
};

struct ControlReleaseRequest
{
    ControlExpected expected;
    std::optional<QString> expectedSequence;
    std::optional<QString> expectedInputSequence;
    QString controlId;
};

struct ControlFeedbackRequest
{
    ControlExpected expected;
    std::optional<QString> expectedSequence;
    QString controlId;
    QString kind;
    QJsonValue value;
};

struct ControlHardwareObservation
{
    ControlExpected expected;
    QString controlId;
    QString encoding;
    QJsonValue value;
};

struct ActiveHold
{
    QString controlId;
    qint64 expiresAtMs = 0;
    QJsonValue restValue;

    bool operator==(const ActiveHold& other) const;
    QJsonObject toJson() const;
};

struct ControlHoldExpiry
{
    QString controlId;
    QJsonValue restValue;
    qint64 deadlineMs = 0;
};

struct ControlRenewResult
{
    QString controlId;
    qint64 expiresAtMs = 0;
    qint64 serverTimeMs = 0;

    QJsonObject toJson() const;
};

struct ControlEvent
{
    ControlExpected expected;
    QString sequence;
    std::optional<QString> inputSequence;
    std::optional<QString> writerId;
    qint64 timeMs = 0;
    PluginSource source = PluginSource::Simulation;
    InputOrigin origin = InputOrigin::Remote;
    ControlEventKind kind = ControlEventKind::Input;
    QString controlId;
    QString encoding;
    QJsonValue value;
    ControlDisposition disposition = ControlDisposition::Accepted;
    std::optional<QJsonValue> mappedValue;
    std::optional<QString> reason;
    std::optional<qint64> holdDeadlineMs;

    QJsonObject toJson() const;
};

struct ControlDiscovery
{
    int schemaVersion = 1;
    QString contractVersion;
    Origin origin = Origin::Simulation;
    ClockMode clockMode = ClockMode::Stepped;
    ControlExpected expected;
    ControlProfile profile;
    QString latestSequence;
    std::optional<QString> latestInputSequence;
    std::optional<ControlWriteLimits> writeLimits;

    QJsonObject toJson() const;
};

struct ControlSnapshot
{
    ControlDiscovery discovery;
    qint64 serverTimeMs = 0;
    QString latestSequence;
    std::optional<QString> latestInputSequence;
    QMap<QString, QJsonValue> inputs;
    QMap<QString, QMap<QString, QJsonValue>> feedback;
    QMap<QString, qint64> holds;
    std::optional<ControlLinkState> linkState;
    bool faulted = false;
    bool frozen = false;
    QString faultCode;

    QJsonObject toJson() const;
};

struct ControlEventPage
{
    ControlExpected expected;
    qint64 serverTimeMs = 0;
    QString latestSequence;
    std::optional<QString> latestInputSequence;
    QVector<ControlEvent> events;
    QMap<QString, qint64> holds;
    std::optional<ControlLinkState> linkState;

    QJsonObject toJson() const;
};

struct SurfaceControlSessionConfig
{
    QString instanceId;
    QString epoch;
    std::optional<QString> mappingRevision;
    Origin origin = Origin::Simulation;
    ClockMode clockMode = ClockMode::Stepped;
    ControlProfile profile;
    int eventCapacity = 1024;
    qint64 actualThrottleMs = 250; // 4Hz default (D14)
    qint64 maxCatchUpMs = 2000;    // 2s catch-up fault boundary (D15)
    std::optional<ControlWriteLimits> writeLimits;
    std::optional<int> inputEventCapacity;
};

class SurfaceControlSession
{
public:
    static constexpr int kDefaultEventCapacity = 1024;
    static constexpr qint64 kDefaultActualThrottleMs = 250;
    static constexpr qint64 kDefaultMaxCatchUpMs = 2000;
    static constexpr const char* kHoldExpiredReason = "hold_expired";

    static Result<SurfaceControlSession> create(const SurfaceControlSessionConfig& config);

    Origin origin() const noexcept
    {
        return m_origin;
    }

    ClockMode clockMode() const noexcept
    {
        return m_clockMode;
    }

    QString contractVersion() const;

    const ControlExpected& expected() const noexcept
    {
        return m_expected;
    }

    const ControlProfile& profile() const noexcept
    {
        return m_profile;
    }

    std::uint64_t sequence() const noexcept
    {
        return m_sequence;
    }

    std::uint64_t inputSequence() const noexcept
    {
        return m_inputSequence;
    }

    int eventCapacity() const noexcept
    {
        return m_eventCapacity;
    }

    std::optional<ControlLinkState> linkState() const noexcept
    {
        return m_linkState;
    }

    bool isFaulted() const noexcept
    {
        return m_faulted;
    }

    bool isFrozen() const noexcept
    {
        return m_frozen;
    }

    const QString& faultCode() const noexcept
    {
        return m_faultCode;
    }

    std::optional<qint64> nextHoldDeadlineMs() const;

    ControlDiscovery discovery() const;
    Result<ControlSnapshot> snapshot(qint64 nowMs) const;
    Result<ControlEventPage> events(
        const QString& instanceId,
        const QString& epoch,
        const QString& afterSequence,
        int limit,
        qint64 nowMs) const;

    Result<void> validateExpected(const ControlExpected& identity) const;
    Result<void> validateNoPendingExpiry(qint64 nowMs) const;
    QVector<ControlHoldExpiry> dueHoldExpiries(qint64 nowMs) const;

    /// Trusted host bootstrap (simulation only; never creates input events).
    Result<void> seedInputs(const QMap<QString, QJsonValue>& values, qint64 nowMs);

    /// Remote control input (D35: ALWAYS returns permission_denied when origin == Hardware).
    Result<ControlEvent> setInput(
        const ControlInputRequest& request,
        qint64 nowMs,
        const SessionCallAuth& auth = {},
        ControlDisposition disposition = ControlDisposition::Accepted,
        std::optional<QJsonValue> mappedValue = std::nullopt,
        std::optional<QString> reason = std::nullopt);

    /// Acquire or renew a hold lease (D35: ALWAYS returns permission_denied when origin == Hardware).
    Result<QJsonObject> holdInput(
        const ControlHoldRequest& request,
        qint64 nowMs,
        const SessionCallAuth& auth = {});

    /// Silent lease renewal (D35: ALWAYS returns permission_denied when origin == Hardware).
    Result<ControlRenewResult> renewHold(
        const ControlExpected& identity,
        const QString& controlId,
        qint64 holdDurationMs,
        qint64 nowMs,
        const SessionCallAuth& auth = {});

    /// Explicit release of an active hold (D35: ALWAYS returns permission_denied when origin == Hardware).
    Result<ControlEvent> releaseInput(
        const ControlReleaseRequest& request,
        qint64 nowMs,
        const SessionCallAuth& auth = {});

    /// Expire all due holds at nowMs in deterministic (deadline, controlId) order.
    Result<QVector<ControlEvent>> expireDueHolds(qint64 nowMs, const QString& writerId = {});

    /// Record feedback observation (allowed for both simulation & hardware display feedback).
    Result<ControlEvent> recordFeedback(
        const ControlFeedbackRequest& request,
        qint64 nowMs,
        InputOrigin inputOrigin = InputOrigin::Remote,
        const SessionCallAuth& auth = {},
        ControlDisposition disposition = ControlDisposition::Accepted,
        std::optional<QString> reason = std::nullopt);

    /// D14 bounded actual telemetry recording: idle suppressed, 4Hz throttled, immediate first/last.
    Result<std::optional<ControlEvent>> recordActualTelemetry(
        const QString& controlId,
        const QJsonValue& value,
        bool motionActive,
        qint64 nowMs,
        const QString& writerId = {});

    /// Trusted local hardware input observation (origin == Hardware && connected only).
    Result<ControlEvent> recordHardwareInput(
        const ControlHardwareObservation& observation,
        qint64 nowMs,
        ControlDisposition disposition = ControlDisposition::Accepted,
        std::optional<QJsonValue> mappedValue = std::nullopt,
        std::optional<QString> reason = std::nullopt,
        const QString& writerId = {});

    /// Trusted local hardware link/epoch transition.
    Result<void> transitionHardware(
        const QString& newEpoch,
        ControlLinkState newLinkState,
        qint64 nowMs,
        const std::optional<ControlProfile>& newProfile = std::nullopt);

    /// D15 stepped clock advance: rejected in Realtime mode; gap > maxCatchUpMs faults/revokes/freezes.
    Result<QVector<ControlEvent>> advance(qint64 nowMs, const QString& writerId = {});

    /// D15/D35 reset: requires allowWrite && allowAdmin (default false); Hardware returns permission_denied.
    Result<ControlDiscovery> reset(
        const ControlExpected& oldExpected,
        const QString& expectedSequence,
        const QString& newEpoch,
        qint64 nowMs,
        const SessionCallAuth& auth = {},
        const std::optional<ControlProfile>& newProfile = std::nullopt);

private:
    SurfaceControlSession() = default;

    struct BudgetBucket
    {
        qint64 windowStartMs = 0;
        int count = 0;
        bool initialized = false;
    };

    struct ActualTrack
    {
        QJsonValue lastValue;
        bool hasValue = false;
        bool motionActive = false;
        std::optional<qint64> lastEventMs;
    };

    std::optional<QString> publicInputSequence() const;
    Result<void> validateReadTime(qint64 nowMs) const;
    Result<void> validateWriteTime(qint64 nowMs) const;
    Result<void> validateSequence(const QString& value) const;
    Result<void> validateInputSequence(const QString& value) const;
    Result<void> validateWriterId(const QString& writerId) const;
    Result<void> consumeWriteBudget(WriteClass writeClass, const QString& writerId, qint64 nowMs);
    Result<void> validateHoldDuration(qint64 durationMs, const ControlDescriptor& control) const;
    ControlEvent appendEvent(
        ControlEventKind kind,
        const QString& controlId,
        const QString& encoding,
        const QJsonValue& value,
        ControlDisposition disposition,
        const std::optional<QJsonValue>& mappedValue,
        const std::optional<QString>& reason,
        InputOrigin inputOrigin,
        qint64 nowMs,
        const std::optional<qint64>& holdDeadlineMs,
        const QString& writerId);

    Origin m_origin = Origin::Simulation;
    ClockMode m_clockMode = ClockMode::Stepped;
    ControlExpected m_expected;
    ControlProfile m_profile;
    int m_eventCapacity = kDefaultEventCapacity;
    qint64 m_actualThrottleMs = kDefaultActualThrottleMs;
    qint64 m_maxCatchUpMs = kDefaultMaxCatchUpMs;
    std::optional<ControlWriteLimits> m_writeLimits;
    std::optional<int> m_inputEventCapacity;

    std::uint64_t m_sequence = 0;
    std::uint64_t m_inputSequence = 0;
    QVector<ControlEvent> m_records;
    QVector<ControlEvent> m_inputRecords;
    QMap<QString, QJsonValue> m_inputs;
    QMap<QString, QMap<QString, QJsonValue>> m_feedback;
    QMap<QString, ActiveHold> m_holds;
    QMap<QString, ActualTrack> m_actualTracks;
    QMap<QString, BudgetBucket> m_budgets;
    std::optional<qint64> m_lastTimeMs;
    std::optional<ControlLinkState> m_linkState;
    bool m_seeded = false;
    bool m_faulted = false;
    bool m_frozen = false;
    QString m_faultCode;
};

} // namespace astro::plugins
