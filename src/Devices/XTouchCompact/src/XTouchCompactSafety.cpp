#include "AstroController/Devices/XTouchCompact/XTouchCompactSafety.h"

#include <cmath>
#include <cstdlib>

namespace astro::devices::xtouch_compact
{

namespace
{

int signum(int value) noexcept
{
    if (value > 0)
    {
        return 1;
    }
    if (value < 0)
    {
        return -1;
    }
    return 0;
}

MotorGateDecision makeDenied(MotorDecisionKind kind, QString reason)
{
    return MotorGateDecision{kind, false, {}, std::move(reason), 0};
}

} // namespace

XTouchCompactMotorGate::XTouchCompactMotorGate(const MotorGateConfig& config)
    : config_(config)
    , faderRequests_(
          astro::kit::FeedbackSuppressionPolicy::SuppressAfterProposal,
          astro::kit::WithdrawnIntentPolicy::RetainLatest,
          scopeGeneration_,
          layerToString(desiredLayer_))
{
}

const MotorGateConfig& XTouchCompactMotorGate::config() const noexcept
{
    return config_;
}

bool XTouchCompactMotorGate::recallEnabled() const noexcept
{
    return config_.recallEnabled;
}

void XTouchCompactMotorGate::setRecallEnabled(bool enabled) noexcept
{
    config_.recallEnabled = enabled;
    if (!enabled)
    {
        cancelAllPendingMotorIntents();
    }
}

Layer XTouchCompactMotorGate::desiredLayer() const noexcept
{
    return desiredLayer_;
}

Layer XTouchCompactMotorGate::observedLayer() const noexcept
{
    return observedLayer_;
}

bool XTouchCompactMotorGate::layerMismatch() const noexcept
{
    return layerMismatch_;
}

bool XTouchCompactMotorGate::isTouched(int faderIndex) const noexcept
{
    if (faderIndex < 1 || faderIndex > kFaderCount)
    {
        return false;
    }
    const auto idx = static_cast<std::size_t>(faderIndex - 1);
    return touched_[idx] || safetyTouched_[idx];
}

bool XTouchCompactMotorGate::anyFaderTouched() const noexcept
{
    for (int i = 1; i <= kFaderCount; ++i)
    {
        if (isTouched(i))
        {
            return true;
        }
    }
    return false;
}

std::optional<uint8_t> XTouchCompactMotorGate::observedFader(int faderIndex) const noexcept
{
    if (faderIndex < 1 || faderIndex > kFaderCount)
    {
        return std::nullopt;
    }
    return observedFaders_[static_cast<std::size_t>(faderIndex - 1)];
}

bool XTouchCompactMotorGate::hasWithheldIntent(int faderIndex) const
{
    if (faderIndex < 1 || faderIndex > kFaderCount)
    {
        return false;
    }
    return faderRequests_.hasWithheld(faderKey(faderIndex));
}

void XTouchCompactMotorGate::setTouchState(int faderIndex, bool touched, Layer inputLayer)
{
    if (faderIndex < 1 || faderIndex > kFaderCount)
    {
        return;
    }

    const auto idx = static_cast<std::size_t>(faderIndex - 1);
    touched_[idx] = touched;

    // Decision D32: releasing touch (touched == false) MUST NOT clear layerMismatch!
    if (inputLayer != Layer::Unknown)
    {
        updateLayerMismatchFromObservation(inputLayer, std::optional<bool>{touched});
    }
}

void XTouchCompactMotorGate::setSafetyTouch(int faderIndex, bool touched) noexcept
{
    if (faderIndex < 1 || faderIndex > kFaderCount)
    {
        return;
    }
    safetyTouched_[static_cast<std::size_t>(faderIndex - 1)] = touched;
}

void XTouchCompactMotorGate::observeInput(const DecodedInput& input)
{
    if (input.layer != Layer::Unknown)
    {
        updateLayerMismatchFromObservation(input.layer, input.isPressed);
    }

    if (input.kind == ControlKind::Fader && input.index >= 1 && input.index <= kFaderCount)
    {
        const auto idx = static_cast<std::size_t>(input.index - 1);
        observedFaders_[idx] = input.value;
        observedIsCurrent_[idx] = true;
        // A physical fader movement cancels any queued motor intent for that fader.
        faderRequests_.cancel(faderKey(input.index));
    }
    else if (input.kind == ControlKind::FaderTouch && input.index >= 1
             && input.index <= kFaderCount)
    {
        const auto idx = static_cast<std::size_t>(input.index - 1);
        touched_[idx] = input.isPressed.value_or(input.value > 0U);
    }
}

void XTouchCompactMotorGate::setDesiredLayer(Layer layer)
{
    if (layer == Layer::Unknown)
    {
        return;
    }

    desiredLayer_ = layer;
    ++scopeGeneration_;
    faderRequests_.setActiveScope(scopeGeneration_, layerToString(desiredLayer_));
    invalidateMotorHistory();

    if (observedLayer_ != Layer::Unknown)
    {
        layerMismatch_ = (observedLayer_ != desiredLayer_);
    }
    else
    {
        layerMismatch_ = false;
    }
}

MotorGateDecision XTouchCompactMotorGate::requestLayerAssertion(
    Layer targetLayer,
    bool isRemote,
    uint8_t receiveChannel)
{
    // Decision D35: Remote hardware output can NEVER emit Program Change (layer switch).
    if (isRemote)
    {
        return makeDenied(
            MotorDecisionKind::DeniedRemote,
            QStringLiteral("remote_program_change_forbidden"));
    }

    if (targetLayer == Layer::Unknown || receiveChannel >= 16U)
    {
        return makeDenied(
            MotorDecisionKind::DeniedInvalidInput,
            QStringLiteral("invalid_layer_or_channel"));
    }

    // Decision D32: Layer switch assertions enforce touch gate across ALL paths.
    if (anyFaderTouched())
    {
        return makeDenied(
            MotorDecisionKind::DeniedTouched,
            QStringLiteral("faders_touched"));
    }

    // Program Change cycles all 9 physical motors on X-Touch Compact.
    if (!config_.recallEnabled)
    {
        return makeDenied(
            MotorDecisionKind::DeniedRecallDisabled,
            QStringLiteral("motor_recall_disabled"));
    }

    const QByteArray bytes = encodeLayerChange(targetLayer, receiveChannel);
    if (bytes.isEmpty())
    {
        return makeDenied(
            MotorDecisionKind::DeniedInvalidInput,
            QStringLiteral("encode_layer_failed"));
    }

    desiredLayer_ = targetLayer;
    // Delivery invalidates prior observed layer evidence until a fresh non-release input arrives.
    observedLayer_ = Layer::Unknown;
    layerMismatch_ = false;
    ++scopeGeneration_;
    faderRequests_.setActiveScope(scopeGeneration_, layerToString(desiredLayer_));
    invalidateMotorHistory();

    return MotorGateDecision{
        MotorDecisionKind::Allowed,
        true,
        bytes,
        QStringLiteral("allowed"),
        scopeGeneration_};
}

MotorGateDecision XTouchCompactMotorGate::evaluateMotorCommand(
    int faderIndex,
    uint8_t targetValue,
    qint64 nowMs,
    bool isRemote,
    uint8_t receiveChannel)
{
    // Decision D35: Remote paths can NEVER emit motorized fader CCs.
    if (isRemote)
    {
        return makeDenied(
            MotorDecisionKind::DeniedRemote,
            QStringLiteral("remote_motor_cc_forbidden"));
    }

    if (faderIndex < 1 || faderIndex > kFaderCount || targetValue >= 128U
        || receiveChannel >= 16U)
    {
        return makeDenied(
            MotorDecisionKind::DeniedInvalidInput,
            QStringLiteral("invalid_fader_or_value"));
    }

    if (!config_.recallEnabled)
    {
        return makeDenied(
            MotorDecisionKind::DeniedRecallDisabled,
            QStringLiteral("motor_recall_disabled"));
    }

    if (layerMismatch_)
    {
        faderRequests_.cancel(faderKey(faderIndex));
        return makeDenied(
            MotorDecisionKind::DeniedLayerMismatch,
            QStringLiteral("layer_mismatch"));
    }

    if (config_.requireObservedLayer && observedLayer_ == Layer::Unknown)
    {
        return makeDenied(
            MotorDecisionKind::DeniedUnknownLayer,
            QStringLiteral("layer_unknown"));
    }

    const auto idx = static_cast<std::size_t>(faderIndex - 1);
    astro::kit::FeedbackCommand cmd;
    cmd.commandId = QStringLiteral("motor.%1.%2.%3")
                        .arg(faderIndex)
                        .arg(static_cast<int>(targetValue))
                        .arg(nowMs);
    cmd.key = faderKey(faderIndex);
    cmd.value = astro::kit::DeviceValue::fromRaw(static_cast<qint64>(targetValue));
    cmd.direction = astro::kit::EffectDirection::ToDevice;
    cmd.source = astro::kit::DeviceSource::Hardware;
    cmd.generation = scopeGeneration_;
    cmd.scopeId = layerToString(desiredLayer_);

    // Per-fader touch gate: never drive motor against the operator's hand; withhold intent.
    if (isTouched(faderIndex))
    {
        faderRequests_.withhold(cmd);
        return makeDenied(
            MotorDecisionKind::DeniedTouched,
            QStringLiteral("fader_touched"));
    }

    // Rate-limit check on injected monotonic timestamp nowMs.
    if (lastAttemptMs_[idx].has_value())
    {
        const qint64 elapsed = nowMs - *lastAttemptMs_[idx];
        if (elapsed < config_.minIntervalMs)
        {
            return makeDenied(
                MotorDecisionKind::SuppressedRateLimit,
                QStringLiteral("rate_limited"));
        }
    }

    // Deadband & reversal guard (hysteresis) matching CompactMotorProtection.swift.
    const std::optional<int> reference =
        (observedIsCurrent_[idx] && observedFaders_[idx].has_value())
            ? std::optional<int>{static_cast<int>(*observedFaders_[idx])}
            : lastTarget_[idx];

    int delta = 0;
    if (reference.has_value())
    {
        delta = static_cast<int>(targetValue) - *reference;
        if (std::abs(delta) <= config_.deadband)
        {
            return makeDenied(
                MotorDecisionKind::SuppressedDeadband,
                QStringLiteral("within_deadband"));
        }
        if (lastDirection_[idx] != 0 && (delta * lastDirection_[idx] < 0)
            && std::abs(delta) <= config_.reversalGuard)
        {
            return makeDenied(
                MotorDecisionKind::SuppressedReversalGuard,
                QStringLiteral("reversal_guard"));
        }
    }

    // Deduplication via ControlSurfaceKit::FeedbackRequestState.
    if (observedIsCurrent_[idx])
    {
        // A fresh physical report moved the fader away from a previously proposed value.
        faderRequests_.invalidate(cmd.key);
    }

    const auto proposed = faderRequests_.propose(cmd);
    if (!proposed.has_value())
    {
        return makeDenied(
            MotorDecisionKind::SuppressedDuplicate,
            QStringLiteral("duplicate_proposal"));
    }

    const QByteArray bytes = encodeMotorFader(faderIndex, targetValue, receiveChannel);
    if (bytes.isEmpty())
    {
        faderRequests_.invalidate(cmd.key);
        return makeDenied(
            MotorDecisionKind::DeniedInvalidInput,
            QStringLiteral("encode_motor_failed"));
    }

    ++revisions_[idx];
    lastAttemptMs_[idx] = nowMs;
    lastTarget_[idx] = static_cast<int>(targetValue);
    lastDirection_[idx] = signum(delta);
    observedIsCurrent_[idx] = false;

    return MotorGateDecision{
        MotorDecisionKind::Allowed,
        true,
        bytes,
        QStringLiteral("allowed"),
        revisions_[idx]};
}

MotorGateDecision XTouchCompactMotorGate::reconcileReleasedFader(
    int faderIndex,
    qint64 nowMs,
    bool isRemote,
    uint8_t receiveChannel)
{
    if (isRemote)
    {
        return makeDenied(
            MotorDecisionKind::DeniedRemote,
            QStringLiteral("remote_motor_cc_forbidden"));
    }

    if (faderIndex < 1 || faderIndex > kFaderCount)
    {
        return makeDenied(
            MotorDecisionKind::DeniedInvalidInput,
            QStringLiteral("invalid_fader"));
    }

    if (layerMismatch_)
    {
        faderRequests_.cancel(faderKey(faderIndex));
        return makeDenied(
            MotorDecisionKind::DeniedLayerMismatch,
            QStringLiteral("layer_mismatch"));
    }

    if (isTouched(faderIndex))
    {
        return makeDenied(
            MotorDecisionKind::DeniedTouched,
            QStringLiteral("fader_touched"));
    }

    const auto released = faderRequests_.release(faderKey(faderIndex));
    if (!released.has_value())
    {
        return makeDenied(
            MotorDecisionKind::SuppressedDuplicate,
            QStringLiteral("no_withheld_intent"));
    }

    const auto rawVal = released->value.asRaw();
    if (!rawVal.has_value() || *rawVal < 0 || *rawVal > 127)
    {
        return makeDenied(
            MotorDecisionKind::DeniedInvalidInput,
            QStringLiteral("invalid_withheld_value"));
    }

    return evaluateMotorCommand(
        faderIndex,
        static_cast<uint8_t>(*rawVal),
        nowMs,
        isRemote,
        receiveChannel);
}

void XTouchCompactMotorGate::recordTransportReceipt(
    int faderIndex,
    uint8_t targetValue,
    bool accepted,
    qint64 nowMs)
{
    if (faderIndex < 1 || faderIndex > kFaderCount)
    {
        return;
    }

    const auto idx = static_cast<std::size_t>(faderIndex - 1);
    astro::kit::FeedbackReceipt receipt;
    receipt.key = faderKey(faderIndex);
    receipt.value = astro::kit::DeviceValue::fromRaw(static_cast<qint64>(targetValue));
    receipt.status = accepted ? astro::kit::FeedbackReceiptStatus::Accepted
                              : astro::kit::FeedbackReceiptStatus::Rejected;
    receipt.generation = scopeGeneration_;
    receipt.scopeId = layerToString(desiredLayer_);
    receipt.timestampMs = nowMs;
    faderRequests_.recordReceipt(receipt);

    if (lastAttemptMs_[idx].has_value() && nowMs > *lastAttemptMs_[idx])
    {
        lastAttemptMs_[idx] = nowMs;
    }

    if (!accepted)
    {
        lastTarget_[idx].reset();
        lastDirection_[idx] = 0;
        faderRequests_.invalidate(faderKey(faderIndex));
    }
}

bool XTouchCompactMotorGate::validateOutboundMessage(
    const QByteArray& midiBytes,
    bool isRemote) const noexcept
{
    if (isRemote && isForbiddenRemoteMessage(midiBytes))
    {
        return false;
    }
    return true;
}

void XTouchCompactMotorGate::reset(bool preserveTouches)
{
    if (!preserveTouches)
    {
        touched_.fill(false);
        safetyTouched_.fill(false);
    }
    observedLayer_ = Layer::Unknown;
    layerMismatch_ = false;
    observedFaders_.fill(std::nullopt);
    observedIsCurrent_.fill(false);
    ++scopeGeneration_;
    faderRequests_.setActiveScope(scopeGeneration_, layerToString(desiredLayer_));
    invalidateMotorHistory();
}

const astro::kit::FeedbackRequestState& XTouchCompactMotorGate::requestState() const noexcept
{
    return faderRequests_;
}

astro::kit::FeedbackKey XTouchCompactMotorGate::faderKey(int faderIndex)
{
    return astro::kit::FeedbackKey{
        QStringLiteral("xtouch-compact"),
        QStringLiteral("fader.%1").arg(faderIndex),
        QStringLiteral("motor")};
}

void XTouchCompactMotorGate::cancelAllPendingMotorIntents()
{
    for (int i = 1; i <= kFaderCount; ++i)
    {
        faderRequests_.cancel(faderKey(i));
    }
}

void XTouchCompactMotorGate::invalidateMotorHistory()
{
    for (std::size_t i = 0; i < static_cast<std::size_t>(kFaderCount); ++i)
    {
        ++revisions_[i];
        lastTarget_[i].reset();
        lastDirection_[i] = 0;
        lastAttemptMs_[i].reset();
        observedIsCurrent_[i] = false;
    }
    faderRequests_.clear();
}

void XTouchCompactMotorGate::updateLayerMismatchFromObservation(
    Layer inputLayer,
    std::optional<bool> isPressed)
{
    if (inputLayer == Layer::Unknown)
    {
        return;
    }

    // Decision D32: A release gesture (isPressed == false, including fader touch release)
    // ends an earlier gesture and CANNOT prove the physical device returned to desiredLayer.
    // Once layerMismatch is true, it persists until a fresh non-release observation confirms
    // layer alignment.
    if (layerMismatch_ && isPressed.has_value() && !*isPressed)
    {
        return;
    }

    observedLayer_ = inputLayer;
    layerMismatch_ = (observedLayer_ != desiredLayer_);
    if (layerMismatch_)
    {
        cancelAllPendingMotorIntents();
    }
}

ButtonLight agentIndicatorLight(astro::plugins::IndicatorSemantic semantic) noexcept
{
    switch (semantic)
    {
    case astro::plugins::IndicatorSemantic::Active:
        return ButtonLight::On;
    case astro::plugins::IndicatorSemantic::Attention:
        return ButtonLight::Blink;
    case astro::plugins::IndicatorSemantic::Idle:
    case astro::plugins::IndicatorSemantic::Queued:
    case astro::plugins::IndicatorSemantic::Done:
    case astro::plugins::IndicatorSemantic::Stopped:
    case astro::plugins::IndicatorSemantic::Fault:
        return ButtonLight::Off;
    }
    return ButtonLight::Off;
}

ButtonLight agentIndicatorLight(astro::plugins::AgentRunState state) noexcept
{
    return agentIndicatorLight(astro::plugins::indicatorSemanticFor(state));
}

} // namespace astro::devices::xtouch_compact
