#pragma once

#include "AstroController/ControlSurfaceKit/FeedbackPlanning.h"
#include "AstroController/Devices/XTouchCompact/XTouchCompactProtocol.h"
#include "AstroController/SurfacePlugins/BusinessPlugins.h"

#include <QByteArray>
#include <QString>
#include <QtTypes>

#include <array>
#include <cstdint>
#include <optional>

namespace astro::devices::xtouch_compact
{

struct MotorGateConfig
{
    bool recallEnabled = false;       // Safety default: never auto-recall motors.
    bool requireObservedLayer = false; // Strict hardware mode requires confirmed observedLayer.
    int deadband = 1;                 // Suppresses |delta| <= deadband (CompactMotorProtection).
    int reversalGuard = 2;            // Suppresses small direction reversals |delta| <= reversalGuard.
    qint64 minIntervalMs = 100;       // Minimum interval per fader (100 ms = 10 Hz).

    bool operator==(const MotorGateConfig& other) const = default;
};

enum class MotorDecisionKind
{
    Allowed,
    DeniedRecallDisabled,
    DeniedRemote,
    DeniedTouched,
    DeniedLayerMismatch,
    DeniedUnknownLayer,
    SuppressedDeadband,
    SuppressedReversalGuard,
    SuppressedRateLimit,
    SuppressedDuplicate,
    DeniedInvalidInput
};

struct MotorGateDecision
{
    MotorDecisionKind kind = MotorDecisionKind::DeniedRecallDisabled;
    bool allowed = false;
    QByteArray midiBytes;
    QString reason;
    quint64 attemptRevision = 0;

    bool operator==(const MotorGateDecision& other) const = default;
};

/// Safety gate for X-Touch Compact motorized faders and layer assertions.
/// Uses astro::kit::FeedbackRequestState for deterministic deduplication and withheld intents.
///
/// Key invariants:
/// - recallEnabled defaults to false.
/// - Decision D32: releasing touch MUST NOT clear a layerMismatch; layer switch assertions
///   enforce the touch gate across ALL paths; layer mismatch persists until confirmed alignment.
/// - Decision D35: remote feedback paths (isRemote == true) can NEVER emit motor CCs or
///   Program Change messages.
class XTouchCompactMotorGate
{
public:
    explicit XTouchCompactMotorGate(const MotorGateConfig& config = {});

    const MotorGateConfig& config() const noexcept;

    bool recallEnabled() const noexcept;
    void setRecallEnabled(bool enabled) noexcept;

    Layer desiredLayer() const noexcept;
    Layer observedLayer() const noexcept;
    bool layerMismatch() const noexcept;

    bool isTouched(int faderIndex) const noexcept;
    bool anyFaderTouched() const noexcept;

    std::optional<uint8_t> observedFader(int faderIndex) const noexcept;
    bool hasWithheldIntent(int faderIndex) const;

    /// Updates touch state for faderIndex (1..9).
    /// Decision D32: releasing touch (touched == false) NEVER clears layerMismatch!
    void setTouchState(
        int faderIndex,
        bool touched,
        Layer inputLayer = Layer::Unknown);

    /// Independent hardware safety touch override (survives transport switches).
    void setSafetyTouch(int faderIndex, bool touched) noexcept;

    /// Records a decoded physical/simulated TX input observation.
    /// Decision D32: a release gesture (isPressed == false) cannot clear layerMismatch.
    void observeInput(const DecodedInput& input);

    /// Updates host desired layer without claiming the hardware switched layers.
    void setDesiredLayer(Layer layer);

    /// Evaluates a layer assertion (Program Change 0/1).
    /// Decision D35: remote paths ALWAYS denied.
    /// Decision D32: touch gate enforced across ALL paths (any touched fader denies assertion).
    MotorGateDecision requestLayerAssertion(
        Layer targetLayer,
        bool isRemote = false,
        uint8_t receiveChannel = 0);

    /// Evaluates a motorized fader command (CC 1..9) using injected monotonic nowMs.
    /// Decision D35: remote paths ALWAYS denied.
    MotorGateDecision evaluateMotorCommand(
        int faderIndex,
        uint8_t targetValue,
        qint64 nowMs,
        bool isRemote = false,
        uint8_t receiveChannel = 0);

    /// Attempts to reconcile a previously withheld motor intent after touch release.
    MotorGateDecision reconcileReleasedFader(
        int faderIndex,
        qint64 nowMs,
        bool isRemote = false,
        uint8_t receiveChannel = 0);

    /// Records transport receipt for a previously allowed motor attempt.
    void recordTransportReceipt(
        int faderIndex,
        uint8_t targetValue,
        bool accepted,
        qint64 nowMs);

    /// Decision D35 outbound safety filter: returns false if isRemote and message is forbidden.
    bool validateOutboundMessage(const QByteArray& midiBytes, bool isRemote) const noexcept;

    /// Resets transient motor state. By default preserves active physical touch flags.
    void reset(bool preserveTouches = true);

    const astro::kit::FeedbackRequestState& requestState() const noexcept;

private:
    static astro::kit::FeedbackKey faderKey(int faderIndex);
    void cancelAllPendingMotorIntents();
    void invalidateMotorHistory();
    void updateLayerMismatchFromObservation(Layer inputLayer, std::optional<bool> isPressed);

    MotorGateConfig config_;
    Layer desiredLayer_ = Layer::LayerA;
    Layer observedLayer_ = Layer::Unknown;
    bool layerMismatch_ = false;
    quint64 scopeGeneration_ = 1;

    std::array<bool, kFaderCount> touched_{};
    std::array<bool, kFaderCount> safetyTouched_{};
    std::array<std::optional<uint8_t>, kFaderCount> observedFaders_{};
    std::array<bool, kFaderCount> observedIsCurrent_{};
    std::array<std::optional<qint64>, kFaderCount> lastAttemptMs_{};
    std::array<std::optional<int>, kFaderCount> lastTarget_{};
    std::array<int, kFaderCount> lastDirection_{};
    std::array<quint64, kFaderCount> revisions_{};

    astro::kit::FeedbackRequestState faderRequests_;
};

/// Decision D5: X-Touch Compact Agent indicator mapping.
/// - Running / Active -> ButtonLight::On
/// - WaitingApproval / Attention -> ButtonLight::Blink
/// - All other states -> ButtonLight::Off
ButtonLight agentIndicatorLight(astro::plugins::IndicatorSemantic semantic) noexcept;
ButtonLight agentIndicatorLight(astro::plugins::AgentRunState state) noexcept;

} // namespace astro::devices::xtouch_compact
