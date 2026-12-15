#pragma once

#include "AstroController/ControlSurfaceKit/FeedbackPlanning.h"
#include "AstroController/Devices/Command8/Command8Protocol.h"
#include "AstroController/SurfacePlugins/BusinessPlugins.h"

#include <QByteArray>
#include <QString>
#include <QtTypes>

#include <array>
#include <optional>
#include <vector>

namespace astro::devices::command8
{

struct Command8MotorGateConfig
{
    /// 8 / 1023 (~0.78 mm on 100 mm travel) deadband.
    double deadband = 8.0 / static_cast<double>(kFaderMax10Bit);
    /// 16 / 1023 (~1.56 mm) reversal hysteresis guard.
    double reversalHysteresis = 16.0 / static_cast<double>(kFaderMax10Bit);
    /// Minimum interval per strip between accepted motor recall commands (10 Hz default).
    qint64 minIntervalMs = 100;

    bool operator==(const Command8MotorGateConfig& other) const = default;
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

struct Command8FeedbackCommand
{
    enum class Kind
    {
        Heartbeat,
        ButtonLed,
        StripSelectGreenLed,
        StripRecArmLed,
        Meter,
        EncoderRing,
        LcdCell,
        MotorFader,
        RawMidi
    };

    Kind kind = Kind::ButtonLed;
    QString buttonId;
    int stripIndex = 0;
    int lcdRow = 0;
    bool ledOn = false;
    uint8_t meterLevel = 0;
    uint16_t ringMask = 0;
    QString lcdText;
    double faderTarget01 = 0.0;
    QByteArray rawBytes;

    static Command8FeedbackCommand makeHeartbeat();
    static Command8FeedbackCommand makeButtonLed(QString buttonId, bool on);
    static Command8FeedbackCommand makeStripSelectGreenLed(int stripIndex, bool on);
    static Command8FeedbackCommand makeStripRecArmLed(int stripIndex, bool on);
    static Command8FeedbackCommand makeMeter(int stripIndex, uint8_t level0to6);
    static Command8FeedbackCommand makeEncoderRingMask(int stripIndex, uint16_t mask11Bit);
    static Command8FeedbackCommand makeEncoderRing(int stripIndex, double norm01,
                                                   Command8RingMode mode);
    static Command8FeedbackCommand makeLcdCell(int row, int stripIndex, QString text);
    static Command8FeedbackCommand makeMotorFader(int stripIndex, double target01);
    static Command8FeedbackCommand makeRawMidi(QByteArray bytes);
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

/// Safety gate for Digidesign / Avid Command|8 8-strip motorized faders and display feedback.
/// Enforces:
/// - Default recallEnabled = false (listen-only / no automatic motor recall).
/// - Per-strip capacitive touch-gating: touched[i] == true ALWAYS blocks motor output and resets
/// history.
/// - Per-strip deadband, reversal hysteresis, and monotonic rate limit on injected nowMs.
/// - INV-03 / D35: remote feedback NEVER emits motor commands (`B0 00..3F`, Pitch Bend, Program
/// Change).
class Command8MotorGate
{
public:
    explicit Command8MotorGate(Command8MotorGateConfig config = {});

    const Command8MotorGateConfig& config() const noexcept
    {
        return config_;
    }

    bool isRecallEnabled() const noexcept
    {
        return recallEnabled_;
    }

    void setRecallEnabled(bool enabled) noexcept;

    bool isTouched(int stripIndex) const noexcept;
    bool anyFaderTouched() const noexcept;

    void setTouched(int stripIndex, bool touched) noexcept;

    void updateObservedPosition(int stripIndex, double normalized01) noexcept;
    void clearObservedPosition(int stripIndex) noexcept;

    std::optional<double> observedPosition(int stripIndex) const noexcept;
    std::optional<double> lastAcceptedTarget(int stripIndex) const noexcept;
    std::optional<qint64> lastCommandTimeMs(int stripIndex) const noexcept;

    void resetMotionState() noexcept;

    MotorGateResult requestLocalRecall(int stripIndex, double target01, qint64 nowMs);

    FeedbackEncodeResult encodeSafeFeedback(const Command8FeedbackCommand& command, bool isRemote,
                                            qint64 nowMs = 0);

    FeedbackEncodeResult encodeSafeFeedback(const astro::kit::FeedbackCommand& command,
                                            bool isRemote, qint64 nowMs = 0);

private:
    static bool validStrip(int stripIndex) noexcept
    {
        return stripIndex >= 0 && stripIndex < kStripCount;
    }

    Command8MotorGateConfig config_;
    bool recallEnabled_ = false;
    std::array<bool, kStripCount> touched_{};
    std::array<std::optional<double>, kStripCount> observedPosition01_{};
    std::array<std::optional<double>, kStripCount> lastAcceptedTarget01_{};
    std::array<int, kStripCount> lastDirection_{};
    std::array<std::optional<qint64>, kStripCount> lastCommandTimeMs_{};
};

/// Decision D5: Command|8 Agent indicator state mapping for a channel strip.
struct Command8AgentStripLights
{
    bool selectGreen = false;
    bool soloAmber = false;
    bool muteRed = false;
    bool recArmRed = false;

    bool operator==(const Command8AgentStripLights& other) const = default;
};

Command8AgentStripLights agentIndicatorLights(astro::plugins::AgentRunState state) noexcept;

} // namespace astro::devices::command8
