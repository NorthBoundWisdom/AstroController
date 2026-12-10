#pragma once

#include "AstroController/ConsoleMIDI/DeviceMatcher.h"

#include <QString>

#include <optional>
#include <vector>

namespace astro::midi
{

enum class ConnectionState
{
    Disconnected,
    Connecting,
    Connected,
    Backoff
};

struct AutoConnectionConfig
{
    DeviceMatchRule inputRule;
    std::optional<DeviceMatchRule> outputRule;
    QString preferredInputId;
    QString preferredOutputId;
    qint64 initialBackoffMs = 250;
    qint64 maxBackoffMs = 5000;
    int stabilityThresholdTicks = 2;
};

struct AutoConnectionStep
{
    ConnectionState state = ConnectionState::Disconnected;
    std::optional<QString> selectedInputId;
    std::optional<QString> selectedOutputId;
    bool shouldOpenInput = false;
    bool shouldOpenOutput = false;
    bool shouldDisconnect = false;
    qint64 nextRetryAtMs = 0;
    QString reason;
};

/// Deterministic connection state machine handling endpoint selection, route stability,
/// disconnect detection, and exponential reconnect backoff.
class AutoConnection
{
public:
    explicit AutoConnection(AutoConnectionConfig config = {});

    const AutoConnectionConfig& config() const noexcept { return config_; }
    void setConfig(AutoConnectionConfig config);

    ConnectionState state() const noexcept { return state_; }
    std::optional<QString> connectedInputId() const { return connectedInputId_; }
    std::optional<QString> connectedOutputId() const { return connectedOutputId_; }
    int consecutiveFailureCount() const noexcept { return consecutiveFailures_; }
    qint64 currentBackoffMs() const noexcept { return currentBackoffMs_; }
    qint64 nextRetryAtMs() const noexcept { return nextRetryAtMs_; }

    /// Evaluates the current endpoint snapshot at `nowMs` and returns the next action to take.
    AutoConnectionStep evaluate(const std::vector<MIDIEndpointInfo>& endpoints, qint64 nowMs);

    /// Confirms that the transport successfully opened the requested endpoint(s).
    void notifyConnected(const QString& inputId, const QString& outputId = {});

    /// Records a failed open attempt and enters exponential backoff.
    void notifyConnectionFailed(qint64 nowMs, const QString& reason = {});

    /// Records an external disconnect event and enters backoff or disconnected state.
    void notifyDisconnected(qint64 nowMs, const QString& reason = {});

    /// Resets state machine, stability counters, and backoff.
    void reset();

    /// Selects a single unambiguous endpoint ID (preferred if online, else the sole match).
    static std::optional<QString> selectCandidate(
        const QString& preferredId,
        const std::vector<MIDIEndpointInfo>& matched);

private:
    static bool isEndpointOnline(
        const std::vector<MIDIEndpointInfo>& endpoints,
        const QString& endpointId,
        MIDIDirection direction);

    AutoConnectionConfig config_;
    ConnectionState state_ = ConnectionState::Disconnected;
    std::optional<QString> connectedInputId_;
    std::optional<QString> connectedOutputId_;
    std::optional<QString> pendingCandidateInputId_;
    std::optional<QString> pendingCandidateOutputId_;
    int stableTickCount_ = 0;
    int consecutiveFailures_ = 0;
    qint64 currentBackoffMs_ = 250;
    qint64 nextRetryAtMs_ = 0;
    QString lastFailureReason_;
};

} // namespace astro::midi
