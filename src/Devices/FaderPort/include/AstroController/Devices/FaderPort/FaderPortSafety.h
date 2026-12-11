#pragma once

#include "AstroController/ControlSurfaceKit/FeedbackPlanning.h"
#include "AstroController/Devices/FaderPort/FaderPortProtocol.h"

#include <QByteArray>
#include <QString>
#include <QtTypes>

#include <optional>
#include <vector>

namespace astro::devices::faderport
{

struct FaderPortMotorGateConfig
{
    /// 128 / 16383 (~0.78 mm on 100 mm travel) deadband.
    double deadband = 128.0 / static_cast<double>(kFaderMax14Bit);
    /// 256 / 16383 (~1.57 mm) reversal hysteresis guard.
    double reversalHysteresis = 256.0 / static_cast<double>(kFaderMax14Bit);
    /// Minimum interval between accepted motor recall commands (10 Hz default).
    qint64 minIntervalMs = 100;

    bool operator==(const FaderPortMotorGateConfig& other) const = default;
};

enum class MotorGateDecision
{
    Allowed,
    BlockedDisabled,
    BlockedTouched,
    BlockedRemoteForbidden,
    BlockedInvalidTarget,
    BlockedUnsupportedFeedback,
    SuppressedDeadband,
    SuppressedHysteresis,
    SuppressedRateLimit
};

struct MotorGateResult
{
    MotorGateDecision decision = MotorGateDecision::BlockedDisabled;
    QByteArray midiBytes;
    QString reason;

    bool allowed() const noexcept
    {
        return decision == MotorGateDecision::Allowed && !midiBytes.isEmpty();
    }

    bool operator==(const MotorGateResult& other) const = default;
};

struct FaderPortFeedbackCommand
{
    enum class Kind
    {
        ButtonLed,
        ButtonRgb,
        MotorFader,
        RawMidi
    };

    Kind kind = Kind::ButtonLed;
    FaderPortButton button = FaderPortButton::Arm;
    FaderPortLedState ledState = FaderPortLedState::Off;
    FaderPortRgbColor rgb;
    double faderTarget01 = 0.0;
    QByteArray rawBytes;

    static FaderPortFeedbackCommand makeButtonLed(FaderPortButton btn, FaderPortLedState state);
    static FaderPortFeedbackCommand makeButtonLed(FaderPortButton btn, bool on);
    static FaderPortFeedbackCommand makeButtonRgb(FaderPortButton btn, uint8_t r, uint8_t g, uint8_t b);
    static FaderPortFeedbackCommand makeMotorFader(double target01);
    static FaderPortFeedbackCommand makeRawMidi(QByteArray bytes);
};

struct FeedbackEncodeResult
{
    MotorGateDecision decision = MotorGateDecision::BlockedUnsupportedFeedback;
    std::vector<QByteArray> messages;
    QString reason;

    bool allowed() const noexcept
    {
        return decision == MotorGateDecision::Allowed && !messages.empty();
    }

    bool operator==(const FeedbackEncodeResult& other) const = default;
};

/// Safety gate for PreSonus FaderPort v2 motorized fader and display feedback.
/// Enforces:
/// - Default recallEnabled = false (listen-only / no automatic motor recall).
/// - Touch-gated: isTouched == true ALWAYS blocks motor output and resets tracking.
/// - Deadband, reversal hysteresis, and monotonic rate limit on injected nowMs.
/// - INV-03 / D35: remote feedback NEVER emits motor commands (Pitch Bend or any motor byte).
class FaderPortMotorGate
{
public:
    explicit FaderPortMotorGate(FaderPortMotorGateConfig config = {});

    const FaderPortMotorGateConfig& config() const noexcept
    {
        return config_;
    }

    bool isRecallEnabled() const noexcept
    {
        return recallEnabled_;
    }

    void setRecallEnabled(bool enabled) noexcept;

    bool isTouched() const noexcept
    {
        return touched_;
    }

    /// Updates capacitive fader touch state. Touch-begin immediately clears motion history.
    void setTouched(bool touched) noexcept;

    /// Updates last observed physical/simulated fader position in [0.0, 1.0].
    void updateObservedPosition(double normalized01) noexcept;

    /// Clears observed position back to unknown (e.g. when attaching fresh hardware).
    void clearObservedPosition() noexcept;

    std::optional<double> observedPosition() const noexcept
    {
        return observedPosition01_;
    }

    std::optional<double> lastAcceptedTarget() const noexcept
    {
        return lastAcceptedTarget01_;
    }

    std::optional<qint64> lastCommandTimeMs() const noexcept
    {
        return lastCommandTimeMs_;
    }

    /// Resets transient motion/timing history without enabling recall.
    void resetMotionState() noexcept;

    /// Explicit local operator recall path. Checks enabled, touch, finiteness/range,
    /// deadband, reversal hysteresis, and rate limit using injected monotonic nowMs.
    MotorGateResult requestLocalRecall(double target01, qint64 nowMs);

    /// Encodes feedback safely. When isRemote == true, motor commands and any raw motor
    /// MIDI bytes are unconditionally refused (INV-03 / D35).
    FeedbackEncodeResult encodeSafeFeedback(
        const FaderPortFeedbackCommand& command,
        bool isRemote,
        qint64 nowMs = 0);

    /// ControlSurfaceKit FeedbackCommand overload enforcing the exact same invariants.
    FeedbackEncodeResult encodeSafeFeedback(
        const astro::kit::FeedbackCommand& command,
        bool isRemote,
        qint64 nowMs = 0);

private:
    FaderPortMotorGateConfig config_;
    bool recallEnabled_ = false;
    bool touched_ = false;
    std::optional<double> observedPosition01_;
    std::optional<double> lastAcceptedTarget01_;
    int lastDirection_ = 0;
    std::optional<qint64> lastCommandTimeMs_;
};

} // namespace astro::devices::faderport
