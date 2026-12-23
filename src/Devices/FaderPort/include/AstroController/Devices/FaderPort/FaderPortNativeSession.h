#pragma once

#include "AstroController/ConsoleMIDI/MIDITransport.h"
#include "AstroController/Devices/FaderPort/FaderPortProtocol.h"

#include <QByteArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QtTypes>

#include <cstdio>
#include <deque>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <vector>

namespace astro::devices::faderport
{

enum class FaderPortProtocolMode
{
    Native,
    MCU
};

struct FaderPortNativeSessionConfig
{
    bool isHardware = false;
    bool attachMockMidi = false;
    FaderPortProtocolMode mode = FaderPortProtocolMode::Native;
    uint8_t channel = 1; // FaderPort v2 Native/MCU operates on MIDI channel 1.
    QString inputEndpointId;
    QString outputEndpointId;
    bool allowDisplayWrite = false;
    bool allowRecall = false;
    int faderRateHz = 10; // 1..20
};

struct FaderPortNativeLogEntry
{
    int id = 0;
    double atSec = 0.0;
    quint64 generation = 0;
    QString kind; // "input", "output", "note"
    QByteArray bytes;
    QString detail;
    std::optional<QString> outcome; // "accepted", "rejected", "notAttempted"
    std::optional<QString> reason;
};

struct FaderPortNativeSendResult
{
    bool accepted = false;
    bool attempted = true;
    QString reason;

    static FaderPortNativeSendResult ok()
    {
        return {true, true, {}};
    }
    static FaderPortNativeSendResult rejected(QString why)
    {
        return {false, true, std::move(why)};
    }
    static FaderPortNativeSendResult notAttempted(QString why)
    {
        return {false, false, std::move(why)};
    }
};

/// Cross-platform PreSonus FaderPort v2 native MIDI (Native / MCU) local control session.
///
/// Mirrors XTouchOneNativeSession's line-delimited JSON contract (`status`, `events`,
/// `display`, `confirm-fader-released`, `recall`, `act`, `quit`) while exposing FaderPort v2's
/// 25 buttons, relative encoder, foot switch, 14-bit motorized fader, monochrome LEDs, and
/// Native-mode RGB button backlighting.
class FaderPortNativeSession
{
public:
    using WriteFn = std::function<FaderPortNativeSendResult(const QByteArray&)>;

    static constexpr int kLogLimit = 200;
    static constexpr std::size_t kMaxRequestBytes = 8192;

    explicit FaderPortNativeSession(const FaderPortNativeSessionConfig& config);

    static std::optional<FaderPortProtocolMode> parseNativeMode(const QString& text);
    static QString nativeModeName(FaderPortProtocolMode mode);

    /// Validates that `bytes` is a safe FaderPort LED/RGB display payload (never motor Pitch Bend).
    bool isDisplayPayload(const QByteArray& bytes) const noexcept;

    /// Attaches a hardware connection (increments generation, clears stale observations/queues).
    void attachHardware(double nowSec);

    /// Detaches hardware connection (increments generation, clears queues & display authorization).
    void detachHardware(double nowSec, const QString& noteText = {});

    /// Withdraws hardware display write authorization without detaching input.
    void withdrawDisplay(double nowSec, const QString& noteText = {});

    /// Feeds one complete MIDI 1.0 message received from hardware or simulation.
    void receiveMidi(const QByteArray& bytes, double nowSec);

    /// Drains rate-limited display queue through `writeFn` (or auto-accepts in simulation).
    void pump(double nowSec, const WriteFn& writeFn);

    /// Handles one decoded JSON command object and returns the complete JSON reply object.
    QJsonObject handleCommand(
        const QJsonObject& commandObj,
        double nowSec,
        const WriteFn& writeFn,
        bool& shouldQuit);

    /// Handles one raw JSON line (enforcing kMaxRequestBytes and JSON object parsing).
    QJsonObject handleLine(
        const QByteArray& line,
        double nowSec,
        const WriteFn& writeFn,
        bool& shouldQuit);

    bool isConnected() const noexcept
    {
        return connected_;
    }

    bool usesMidiTransport() const noexcept
    {
        return config_.isHardware || config_.attachMockMidi;
    }

    bool isDisplayAvailable() const noexcept
    {
        return !usesMidiTransport() || (connected_ && displayAuthorized_);
    }

    quint64 generation() const noexcept
    {
        return generation_;
    }

    /// Runs the interactive cross-platform stdin/stdout JSON session loop over an optional
    /// real MIDI transport (required when config.isHardware == true).
    static int runInteractive(
        const FaderPortNativeSessionConfig& config,
        astro::midi::IMIDITransport* transport,
        std::FILE* inStream,
        std::FILE* outStream,
        QString* errorOut = nullptr);

private:
    struct PendingDisplay
    {
        QString targetId;
        std::vector<QByteArray> messages;
    };

    bool faderRecallReady() const noexcept
    {
        if (!isDisplayAvailable() || !config_.allowRecall)
        {
            return false;
        }
        if (faderTouched_.has_value())
        {
            return !*faderTouched_;
        }
        return initialReleaseConfirmed_;
    }

    bool parseDisplayCommand(
        const QStringList& args,
        QString& targetIdOut,
        std::vector<QByteArray>& messagesOut,
        QString& errorOut) const;

    bool parseSimulatedAction(
        const QStringList& args,
        QByteArray& bytesOut,
        std::optional<uint16_t>& mockFaderOut,
        QString& errorOut) const;

    FaderPortNativeSendResult deliverMessages(
        const QString& targetId,
        const std::vector<QByteArray>& messages,
        bool isDisplay,
        double nowSec,
        const WriteFn& writeFn);

    void appendLog(
        const QString& kind,
        const QByteArray& bytes,
        const QString& detail,
        double nowSec,
        std::optional<QString> outcome = std::nullopt,
        std::optional<QString> reason = std::nullopt);

    void resetGenerationState();

    QJsonObject buildStatusJson() const;

    static QJsonObject makeOkReply(const QString& id, const QJsonObject& result);
    static QJsonObject makeErrorReply(
        const std::optional<QString>& id,
        const QString& code,
        const QString& message);

    FaderPortNativeSessionConfig config_;
    bool connected_ = false;
    bool displayAuthorized_ = false;
    quint64 generation_ = 0;

    std::optional<uint16_t> observedFader_;
    uint16_t mockFader_ = 0;
    std::optional<bool> faderTouched_;
    bool initialReleaseConfirmed_ = false;
    std::optional<double> lastRecallSec_;
    std::set<QString> pressed_;

    // Rate-limited, coalescing display queue (50/s, burst 10 on hardware; unlimited in simulation).
    std::deque<PendingDisplay> pendingQueue_;
    std::map<QString, std::vector<QByteArray>> lastAcceptedDisplay_;
    double displayTokens_ = 10.0;
    double lastTokenRefillSec_ = 0.0;
    double displayCooldownUntilSec_ = 0.0;

    int nextLogId_ = 0;
    std::deque<FaderPortNativeLogEntry> log_;
};

} // namespace astro::devices::faderport
