#pragma once

#include "AstroController/ControlSurfaceKit/FeedbackPlanning.h"
#include "AstroController/Devices/BCR2000/BCR2000Protocol.h"

#include <QByteArray>
#include <QHash>
#include <QString>
#include <QStringView>
#include <QVector>
#include <QtTypes>

#include <cstdint>
#include <optional>

namespace astro::devices::bcr2000
{

/// BCR2000 Provider 1.0 compatibility policy (`--hardware-output observe|write`, default `observe`).
enum class HardwareOutputMode
{
    Observe,
    Write
};

QString hardwareOutputModeToString(HardwareOutputMode mode);
std::optional<HardwareOutputMode> hardwareOutputModeFromString(QStringView text);

struct FeedbackPolicy
{
    HardwareOutputMode hardwareOutput = HardwareOutputMode::Observe; // Default: observe!
    bool displayPermission = false; // Decision D35: requires BOTH write AND displayPermission!
    double ratePerSecond = 120.0;
    int burstCapacity = 4;
    qint64 failureCooldownMs = 1000;
    qint64 echoWindowMs = 180;

    bool isValid() const noexcept;
    bool canWriteHardwareDisplay() const noexcept;

    bool operator==(const FeedbackPolicy& other) const = default;
};

/// Decision D33: Echo suppression window for BCR2000 hardware feedback.
/// Echo evidence is recorded ONLY AFTER transport accepts the send (`recordAcceptedSend`),
/// NEVER during enqueueing, draining, or failed send attempts.
/// Buttons are never suppressed as echoes (BCR2000 firmware 1.10 never echoes button LEDs).
class EchoWindow
{
public:
    explicit EchoWindow(qint64 windowMs = 180) noexcept;

    qint64 windowMs() const noexcept;
    void setWindowMs(qint64 windowMs) noexcept;

    /// Records echo evidence ONLY AFTER the transport has accepted the outbound MIDI message.
    void recordAcceptedSend(
        uint8_t channel,
        uint8_t controller,
        uint8_t value,
        qint64 acceptedAtMs,
        bool isButton = false);

    /// Returns true if an incoming MIDI input matches a recently accepted encoder feedback send.
    bool isEcho(
        uint8_t channel,
        uint8_t controller,
        uint8_t value,
        qint64 receivedAtMs,
        bool isButton = false) const noexcept;

    qsizetype trackedCount() const noexcept;
    void clear();

private:
    struct Record
    {
        uint8_t value = 0;
        qint64 acceptedAtMs = 0;
    };

    static quint16 makeKey(uint8_t channel, uint8_t controller) noexcept;

    qint64 windowMs_ = 180;
    QHash<quint16, Record> recent_;
};

/// Coalescing, rate-limited BCR2000 feedback controller backed by ControlSurfaceKit::FeedbackQueue.
///
/// Key invariants:
/// - Decision D33: EchoWindow records evidence ONLY via recordAcceptedSend() AFTER transport accept.
/// - Decision D35: Hardware display/LED output requires BOTH hardwareOutput == Write (default Observe)
///   AND displayPermission == true.
class BCR2000FeedbackController
{
public:
    enum class EnqueueResult
    {
        Queued,
        DeniedObserveOnly,
        DeniedNoDisplayPermission,
        DeniedInvalid
    };

    struct QueuedFeedback
    {
        astro::kit::FeedbackCommand command;
        QByteArray midiBytes;
        uint8_t channel = 0;
        uint8_t controller = 0;
        uint8_t value = 0;
        bool isButton = false;

        bool operator==(const QueuedFeedback& other) const = default;
    };

    explicit BCR2000FeedbackController(const FeedbackPolicy& policy = {});

    const FeedbackPolicy& policy() const noexcept;

    HardwareOutputMode hardwareOutputMode() const noexcept;
    void setHardwareOutputMode(HardwareOutputMode mode) noexcept;

    bool displayPermission() const noexcept;
    void setDisplayPermission(bool granted) noexcept;

    /// Decision D35: True iff hardwareOutput == Write AND displayPermission == true.
    bool isHardwareDisplayAllowed() const noexcept;

    /// Enqueues coalescing feedback into ControlSurfaceKit::FeedbackQueue.
    /// Never records echo evidence (Decision D33).
    EnqueueResult enqueueFeedback(
        const QString& controlId,
        uint8_t channel,
        uint8_t controller,
        uint8_t value,
        bool isButton = false,
        astro::kit::DeviceSource source = astro::kit::DeviceSource::Hardware);

    /// Drains rate-limited coalesced feedback eligible at injected monotonic nowMs.
    /// Never records echo evidence until caller invokes recordAcceptedSend() (Decision D33).
    QVector<QueuedFeedback> drain(qint64 nowMs);

    /// Decision D33: Records echo evidence ONLY AFTER transport accepts the outbound send.
    void recordAcceptedSend(
        uint8_t channel,
        uint8_t controller,
        uint8_t value,
        qint64 acceptedAtMs,
        bool isButton = false);

    void recordAcceptedSend(const QueuedFeedback& sent, qint64 acceptedAtMs);

    /// Records a transport send failure at nowMs, activating cooldown without recording echo.
    bool noteTransportFailure(qint64 nowMs) noexcept;

    /// Checks whether an incoming MIDI input is an echo of a previously accepted send.
    bool isFeedbackEcho(
        uint8_t channel,
        uint8_t controller,
        uint8_t value,
        qint64 receivedAtMs,
        bool isButton = false) const noexcept;

    qsizetype pendingCount() const noexcept;
    void clear();

    const astro::kit::FeedbackQueue& queue() const noexcept;
    const EchoWindow& echoWindow() const noexcept;

private:
    static astro::kit::FeedbackQueue makeQueue(const FeedbackPolicy& policy);

    FeedbackPolicy policy_;
    astro::kit::FeedbackQueue queue_;
    QHash<astro::kit::FeedbackKey, QueuedFeedback> payloads_;
    EchoWindow echoWindow_;
    quint64 generation_ = 1;
    quint64 sequence_ = 0;
};

} // namespace astro::devices::bcr2000
