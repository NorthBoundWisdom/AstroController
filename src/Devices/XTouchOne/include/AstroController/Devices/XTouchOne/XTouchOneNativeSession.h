#pragma once

#include "AstroController/ConsoleMIDI/MIDITransport.h"
#include "AstroController/Devices/XTouchOne/XTouchOneProtocol.h"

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

namespace astro::devices::xtouch_one
{

struct XTouchOneNativeSessionConfig
{
    bool isHardware = false;
    bool attachMockMidi = false;
    XTouchOneProtocolMode mode = XTouchOneProtocolMode::MidiRel;
    uint8_t channel = 1; // 1..16
    QString inputEndpointId;
    QString outputEndpointId;
    bool allowDisplayWrite = false;
    bool allowRecall = false;
    int faderRateHz = 10; // 1..20
};

struct XTouchOneNativeLogEntry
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

struct XTouchOneNativeSendResult
{
    bool accepted = false;
    bool attempted = true;
    QString reason;

    static XTouchOneNativeSendResult ok()
    {
        return {true, true, {}};
    }
    static XTouchOneNativeSendResult rejected(QString why)
    {
        return {false, true, std::move(why)};
    }
    static XTouchOneNativeSendResult notAttempted(QString why)
    {
        return {false, false, std::move(why)};
    }
};

/// Cross-platform Behringer X-Touch One native MIDI (Midi / MidiRel / CChg / CChgRel)
/// local control session.
///
/// Owns protocol framing, display encoding (button LEDs, encoder ring, meter, Behringer
/// SysEx LCD scribble strip & 7-segment display), rate-limited display coalescing,
/// touch-gated local fader recall, and line-delimited JSON request handling.
/// Zero UI or platform-specific dependencies.
class XTouchOneNativeSession
{
public:
    using WriteFn = std::function<XTouchOneNativeSendResult(const QByteArray&)>;

    static constexpr int kLogLimit = 200;
    static constexpr std::size_t kMaxRequestBytes = 8192;

    explicit XTouchOneNativeSession(const XTouchOneNativeSessionConfig& config);

    static std::optional<XTouchOneProtocolMode> parseNativeMode(const QString& text);
    static QString nativeModeName(XTouchOneProtocolMode mode);

    /// Validates that `bytes` is a safe native-mode display payload (never motor CC 70 or Program Change).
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
        const XTouchOneNativeSessionConfig& config,
        astro::midi::IMIDITransport* transport,
        std::FILE* inStream,
        std::FILE* outStream,
        QString* errorOut = nullptr);

private:
    struct PendingDisplay
    {
        QString targetId;
        QByteArray bytes;
    };

    uint8_t channelNibble() const noexcept
    {
        return static_cast<uint8_t>((config_.channel >= 1 && config_.channel <= 16 ? config_.channel : 1) - 1);
    }

    uint8_t buttonStatus() const noexcept
    {
        return (config_.mode == XTouchOneProtocolMode::CChg
                || config_.mode == XTouchOneProtocolMode::CChgRel)
            ? kStatusControlChange
            : kStatusNoteOn;
    }

    bool isRelativeEncoderMode() const noexcept
    {
        return config_.mode == XTouchOneProtocolMode::MidiRel
            || config_.mode == XTouchOneProtocolMode::CChgRel;
    }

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
        bool invertUpper,
        bool invertLower,
        QString& targetIdOut,
        QByteArray& bytesOut,
        QString& errorOut) const;

    bool parseSimulatedAction(
        const QStringList& args,
        QByteArray& bytesOut,
        std::optional<uint8_t>& mockFaderOut,
        QString& errorOut) const;

    XTouchOneNativeSendResult deliverBytes(
        const QString& targetId,
        const QByteArray& bytes,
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

    XTouchOneNativeSessionConfig config_;
    bool connected_ = false;
    bool displayAuthorized_ = false;
    quint64 generation_ = 0;

    std::optional<uint8_t> observedFader_;
    uint8_t mockFader_ = 0;
    std::optional<bool> faderTouched_;
    bool initialReleaseConfirmed_ = false;
    std::optional<double> lastRecallSec_;
    std::set<QString> pressed_;

    // Rate-limited, coalescing display queue (50/s, burst 10 on hardware; unlimited in simulation).
    std::deque<PendingDisplay> pendingQueue_;
    std::map<QString, QByteArray> lastAcceptedDisplay_;
    double displayTokens_ = 10.0;
    double lastTokenRefillSec_ = 0.0;
    double displayCooldownUntilSec_ = 0.0;

    int nextLogId_ = 0;
    std::deque<XTouchOneNativeLogEntry> log_;
};

} // namespace astro::devices::xtouch_one
