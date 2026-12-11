#pragma once

#include "AstroController/ControlSurfaceKit/FeedbackPlanning.h"
#include "AstroController/Devices/XTouchOne/XTouchOneProtocol.h"

#include <QByteArray>
#include <QString>
#include <QtTypes>

#include <optional>
#include <vector>

namespace astro::devices::xtouch_one
{

struct XTouchOneMotorGateConfig
{
    /// 128 / 16383 (~0.78 mm on 100 mm travel) deadband.
    double deadband = 128.0 / static_cast<double>(kFaderMax14Bit);
    /// 256 / 16383 (~1.57 mm) reversal hysteresis guard.
    double reversalHysteresis = 256.0 / static_cast<double>(kFaderMax14Bit);
    /// Minimum interval between accepted motor recall commands (10 Hz default).
    qint64 minIntervalMs = 100;

    bool operator==(const XTouchOneMotorGateConfig& other) const = default;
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

struct XTouchOneFeedbackCommand
{
    enum class Kind
    {
        ButtonLed,
        EncoderRing,
        SevenSeg,
        ScribbleStrip,
        Meter,
        MotorFader,
        RawMidi
    };

    Kind kind = Kind::ButtonLed;
    XTouchOneButton button = XTouchOneButton::Rec;
    XTouchOneLedState ledState = XTouchOneLedState::Off;
    uint8_t encoderRingPos = 0;
    XTouchOneRingMode encoderRingMode = XTouchOneRingMode::SingleDot;
    bool encoderRingCenterLed = false;
    QString sevenSegText;
    QString lcdTopLine;
    QString lcdBottomLine;
    uint8_t lcdColorIndex = static_cast<uint8_t>(XTouchOneLcdColor::White);
    uint8_t meterLevel = 0;
    bool meterClip = false;
    double faderTarget01 = 0.0;
    QByteArray rawBytes;

    static XTouchOneFeedbackCommand makeButtonLed(XTouchOneButton btn, XTouchOneLedState state);
    static XTouchOneFeedbackCommand makeButtonLed(XTouchOneButton btn, bool on);
    static XTouchOneFeedbackCommand makeEncoderRing(
        uint8_t pos,
        XTouchOneRingMode mode = XTouchOneRingMode::SingleDot,
        bool centerLed = false);
    static XTouchOneFeedbackCommand makeSevenSeg(QString text);
    static XTouchOneFeedbackCommand makeScribbleStrip(
        QString topLine,
        QString bottomLine,
        uint8_t colorIndex = static_cast<uint8_t>(XTouchOneLcdColor::White));
    static XTouchOneFeedbackCommand makeMeter(uint8_t level0to8, bool clip = false);
    static XTouchOneFeedbackCommand makeMotorFader(double target01);
    static XTouchOneFeedbackCommand makeRawMidi(QByteArray bytes);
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

/// Safety gate for Behringer X-Touch One motorized fader and display feedback.
/// Enforces:
/// - Default recallEnabled = false (listen-only / no automatic motor recall).
/// - Touch-gated: isTouched == true ALWAYS blocks motor output and resets tracking.
/// - Deadband, reversal hysteresis, and monotonic rate limit on injected nowMs.
/// - INV-03 / D35: remote feedback NEVER emits motor motion bytes (Pitch Bend / Program Change).
class XTouchOneMotorGate
{
public:
    explicit XTouchOneMotorGate(XTouchOneMotorGateConfig config = {});

    const XTouchOneMotorGateConfig& config() const noexcept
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
        const XTouchOneFeedbackCommand& command,
        bool isRemote,
        qint64 nowMs = 0);

    /// ControlSurfaceKit FeedbackCommand overload enforcing the exact same invariants.
    FeedbackEncodeResult encodeSafeFeedback(
        const astro::kit::FeedbackCommand& command,
        bool isRemote,
        qint64 nowMs = 0);

private:
    XTouchOneMotorGateConfig config_;
    bool recallEnabled_ = false;
    bool touched_ = false;
    std::optional<double> observedPosition01_;
    std::optional<double> lastAcceptedTarget01_;
    int lastDirection_ = 0;
    std::optional<qint64> lastCommandTimeMs_;
};

} // namespace astro::devices::xtouch_one
