#include "AstroController/ConsoleMIDI/AutoConnection.h"

#include <algorithm>

namespace astro::midi
{

AutoConnection::AutoConnection(AutoConnectionConfig config)
    : config_(std::move(config))
    , currentBackoffMs_(std::max<qint64>(1, config_.initialBackoffMs))
{
    if (config_.stabilityThresholdTicks < 1)
    {
        config_.stabilityThresholdTicks = 1;
    }
    if (config_.maxBackoffMs < config_.initialBackoffMs)
    {
        config_.maxBackoffMs = config_.initialBackoffMs;
    }
}

void AutoConnection::setConfig(AutoConnectionConfig config)
{
    config_ = std::move(config);
    if (config_.stabilityThresholdTicks < 1)
    {
        config_.stabilityThresholdTicks = 1;
    }
    if (config_.initialBackoffMs < 1)
    {
        config_.initialBackoffMs = 1;
    }
    if (config_.maxBackoffMs < config_.initialBackoffMs)
    {
        config_.maxBackoffMs = config_.initialBackoffMs;
    }
    reset();
}

std::optional<QString> AutoConnection::selectCandidate(
    const QString& preferredId,
    const std::vector<MIDIEndpointInfo>& matched)
{
    if (!preferredId.isEmpty())
    {
        const auto it = std::find_if(
            matched.begin(),
            matched.end(),
            [&preferredId](const MIDIEndpointInfo& ep) { return ep.id == preferredId; });
        if (it != matched.end())
        {
            return it->id;
        }
        return std::nullopt;
    }

    if (matched.size() == 1U)
    {
        return matched.front().id;
    }

    return std::nullopt;
}

bool AutoConnection::isEndpointOnline(
    const std::vector<MIDIEndpointInfo>& endpoints,
    const QString& endpointId,
    MIDIDirection direction)
{
    return std::any_of(
        endpoints.begin(),
        endpoints.end(),
        [&endpointId, direction](const MIDIEndpointInfo& ep)
        {
            return ep.id == endpointId && ep.direction == direction && !ep.isOffline;
        });
}

AutoConnectionStep AutoConnection::evaluate(
    const std::vector<MIDIEndpointInfo>& endpoints,
    qint64 nowMs)
{
    AutoConnectionStep step;

    if (state_ == ConnectionState::Connected)
    {
        const bool inputStillOnline = connectedInputId_.has_value()
            && isEndpointOnline(endpoints, *connectedInputId_, MIDIDirection::Input);
        const bool outputStillOnline = !connectedOutputId_.has_value()
            || isEndpointOnline(endpoints, *connectedOutputId_, MIDIDirection::Output);

        if (inputStillOnline && outputStillOnline)
        {
            step.state = ConnectionState::Connected;
            step.selectedInputId = connectedInputId_;
            step.selectedOutputId = connectedOutputId_;
            step.reason = QStringLiteral("Route remains stable and online");
            return step;
        }

        // Currently connected endpoint disappeared or went offline.
        state_ = ConnectionState::Disconnected;
        connectedInputId_.reset();
        connectedOutputId_.reset();
        pendingCandidateInputId_.reset();
        pendingCandidateOutputId_.reset();
        stableTickCount_ = 0;

        step.state = ConnectionState::Disconnected;
        step.shouldDisconnect = true;
        step.reason = QStringLiteral("Connected endpoint went offline or was removed");
        return step;
    }

    if (state_ == ConnectionState::Backoff)
    {
        if (nowMs < nextRetryAtMs_)
        {
            step.state = ConnectionState::Backoff;
            step.nextRetryAtMs = nextRetryAtMs_;
            step.reason = lastFailureReason_.isEmpty()
                ? QStringLiteral("Waiting for reconnect backoff")
                : lastFailureReason_;
            return step;
        }
        state_ = ConnectionState::Disconnected;
    }

    DeviceMatchRule inputRule = config_.inputRule;
    inputRule.requiredDirection = MIDIDirection::Input;
    const auto matchedInputs = DeviceMatcher::match(endpoints, inputRule);
    const auto candidateInput = selectCandidate(config_.preferredInputId, matchedInputs);

    if (!candidateInput.has_value())
    {
        state_ = ConnectionState::Disconnected;
        pendingCandidateInputId_.reset();
        pendingCandidateOutputId_.reset();
        stableTickCount_ = 0;

        step.state = ConnectionState::Disconnected;
        step.reason = matchedInputs.empty()
            ? QStringLiteral("No matching input endpoint found")
            : QStringLiteral("Ambiguous input endpoints without preferred ID");
        return step;
    }

    std::optional<QString> candidateOutput;
    if (config_.outputRule.has_value())
    {
        DeviceMatchRule outputRule = *config_.outputRule;
        outputRule.requiredDirection = MIDIDirection::Output;
        const auto matchedOutputs = DeviceMatcher::match(endpoints, outputRule);
        candidateOutput = selectCandidate(config_.preferredOutputId, matchedOutputs);
        if (!candidateOutput.has_value())
        {
            state_ = ConnectionState::Disconnected;
            pendingCandidateInputId_.reset();
            pendingCandidateOutputId_.reset();
            stableTickCount_ = 0;

            step.state = ConnectionState::Disconnected;
            step.reason = QStringLiteral("Matching output endpoint unavailable or ambiguous");
            return step;
        }
    }

    if (pendingCandidateInputId_ == candidateInput && pendingCandidateOutputId_ == candidateOutput)
    {
        ++stableTickCount_;
    }
    else
    {
        pendingCandidateInputId_ = candidateInput;
        pendingCandidateOutputId_ = candidateOutput;
        stableTickCount_ = 1;
    }

    if (stableTickCount_ < config_.stabilityThresholdTicks)
    {
        state_ = ConnectionState::Disconnected;
        step.state = ConnectionState::Disconnected;
        step.selectedInputId = candidateInput;
        step.selectedOutputId = candidateOutput;
        step.reason = QStringLiteral("Waiting for route stability (%1/%2)")
                          .arg(stableTickCount_)
                          .arg(config_.stabilityThresholdTicks);
        return step;
    }

    state_ = ConnectionState::Connecting;
    step.state = ConnectionState::Connecting;
    step.selectedInputId = candidateInput;
    step.selectedOutputId = candidateOutput;
    step.shouldOpenInput = true;
    step.shouldOpenOutput = candidateOutput.has_value();
    step.reason = QStringLiteral("Candidate route stable; ready to connect");
    return step;
}

void AutoConnection::notifyConnected(const QString& inputId, const QString& outputId)
{
    state_ = ConnectionState::Connected;
    connectedInputId_ = inputId;
    if (!outputId.isEmpty())
    {
        connectedOutputId_ = outputId;
    }
    else
    {
        connectedOutputId_.reset();
    }
    pendingCandidateInputId_.reset();
    pendingCandidateOutputId_.reset();
    stableTickCount_ = 0;
    consecutiveFailures_ = 0;
    currentBackoffMs_ = std::max<qint64>(1, config_.initialBackoffMs);
    nextRetryAtMs_ = 0;
    lastFailureReason_.clear();
}

void AutoConnection::notifyConnectionFailed(qint64 nowMs, const QString& reason)
{
    state_ = ConnectionState::Backoff;
    connectedInputId_.reset();
    connectedOutputId_.reset();
    pendingCandidateInputId_.reset();
    pendingCandidateOutputId_.reset();
    stableTickCount_ = 0;

    if (consecutiveFailures_ == 0)
    {
        currentBackoffMs_ = std::max<qint64>(1, config_.initialBackoffMs);
    }
    else
    {
        const qint64 doubled = (currentBackoffMs_ <= config_.maxBackoffMs / 2)
            ? (currentBackoffMs_ * 2)
            : config_.maxBackoffMs;
        currentBackoffMs_ = std::min(doubled, config_.maxBackoffMs);
    }

    ++consecutiveFailures_;
    nextRetryAtMs_ = nowMs + currentBackoffMs_;
    lastFailureReason_ = reason;
}

void AutoConnection::notifyDisconnected(qint64 nowMs, const QString& reason)
{
    connectedInputId_.reset();
    connectedOutputId_.reset();
    pendingCandidateInputId_.reset();
    pendingCandidateOutputId_.reset();
    stableTickCount_ = 0;

    if (reason.isEmpty())
    {
        state_ = ConnectionState::Disconnected;
        nextRetryAtMs_ = 0;
        lastFailureReason_.clear();
    }
    else
    {
        notifyConnectionFailed(nowMs, reason);
    }
}

void AutoConnection::reset()
{
    state_ = ConnectionState::Disconnected;
    connectedInputId_.reset();
    connectedOutputId_.reset();
    pendingCandidateInputId_.reset();
    pendingCandidateOutputId_.reset();
    stableTickCount_ = 0;
    consecutiveFailures_ = 0;
    currentBackoffMs_ = std::max<qint64>(1, config_.initialBackoffMs);
    nextRetryAtMs_ = 0;
    lastFailureReason_.clear();
}

} // namespace astro::midi
