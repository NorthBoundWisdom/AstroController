#pragma once

#include "AstroController/ConsoleMIDI/MIDITransport.h"
#include "AstroController/Devices/Command8/Command8Protocol.h"

#include <QByteArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QtTypes>

#include <array>
#include <cstdio>
#include <deque>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <vector>

namespace astro::devices::command8
{

enum class Command8ProtocolMode
{
    Native
};

struct Command8NativeSessionConfig
{
    bool isHardware = false;
    bool attachMockMidi = false;
    Command8ProtocolMode mode = Command8ProtocolMode::Native;
    uint8_t channel = 1; // Command|8 Native Mode operates exclusively on MIDI channel 1 (Port 1).
    QString inputEndpointId;
    QString outputEndpointId;
    bool allowDisplayWrite = false;
    bool allowRecall = false;
    int faderRateHz = 10;              // 1..20 per strip
    double heartbeatIntervalSec = 4.0; // Periodic online keepalive when display write is authorized
};

struct Command8NativeLogEntry
{
    int id = 0;
    double atSec = 0.0;
    quint64 generation = 0;
    QString kind; // "input", "output", "note"
    QByteArray bytes;
    QString detail;
    QString controlId;
    bool pressed = false;
    QString endpointId;
    bool isHardwareOrigin = false;
    std::optional<QString> outcome; // "accepted", "rejected", "notAttempted"
    std::optional<QString> reason;
};

struct Command8NativeSendResult
{
    bool accepted = false;
    bool attempted = true;
    QString reason;

    static Command8NativeSendResult ok()
    {
        return {true, true, {}};
    }
    static Command8NativeSendResult rejected(QString why)
    {
        return {false, true, std::move(why)};
    }
    static Command8NativeSendResult notAttempted(QString why)
    {
        return {false, false, std::move(why)};
    }
};

/// Cross-platform Digidesign / Avid Command|8 Native Mode local control session.
///
/// Mirrors FaderPortNativeSession / XTouchOneNativeSession's line-delimited JSON contract
/// (`status`, `events`, `heartbeat`, `display`, `confirm-fader-released`, `recall`, `act`, `quit`)
/// while supporting Command|8's 8 motorized 10-bit faders, 8 relative encoders with 11-LED rings,
/// 2x8x7-char backlit LCD scribble strip, 8 strip meters, 79 physical buttons, and `90 00 7F`
/// online handshake / keepalive.
class Command8NativeSession
{
public:
    using WriteFn = std::function<Command8NativeSendResult(const QByteArray&)>;

    static constexpr int kLogLimit = 200;
    static constexpr std::size_t kMaxRequestBytes = 8192;

    explicit Command8NativeSession(const Command8NativeSessionConfig& config);

    static std::optional<Command8ProtocolMode> parseNativeMode(const QString& text);
    static QString nativeModeName(Command8ProtocolMode mode);

    /// Validates that `bytes` is a safe Command|8 display or heartbeat payload (never motor CC
    /// 0..63).
    bool isDisplayPayload(const QByteArray& bytes) const noexcept;

    void attachHardware(double nowSec);
    void detachHardware(double nowSec, const QString& noteText = {});
    void withdrawDisplay(double nowSec, const QString& noteText = {});

    void receiveMidi(const QByteArray& bytes, double nowSec);
    void pump(double nowSec, const WriteFn& writeFn);

    QJsonObject handleCommand(const QJsonObject& commandObj, double nowSec, const WriteFn& writeFn,
                              bool& shouldQuit);

    QJsonObject handleLine(const QByteArray& line, double nowSec, const WriteFn& writeFn,
                           bool& shouldQuit);

    bool isConnected() const noexcept
    {
        return connected_;
    }

    bool isOnline() const noexcept
    {
        return online_;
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

    static int runInteractive(const Command8NativeSessionConfig& config,
                              astro::midi::IMIDITransport* transport, std::FILE* inStream,
                              std::FILE* outStream, QString* errorOut = nullptr);

private:
    struct PendingDisplay
    {
        QString targetId;
        std::vector<QByteArray> messages;
    };

    bool faderRecallReady(int stripIndex) const noexcept;

    bool parseDisplayCommand(const QStringList& args, QString& targetIdOut,
                             std::vector<QByteArray>& messagesOut, QString& errorOut) const;

    bool parseSimulatedAction(const QStringList& args, QByteArray& bytesOut,
                              QString& errorOut) const;

    Command8NativeSendResult deliverMessages(const QString& targetId,
                                             const std::vector<QByteArray>& messages,
                                             bool isDisplay, double nowSec, const WriteFn& writeFn);

    void appendLog(const QString& kind, const QByteArray& bytes, const QString& detail,
                   double nowSec, std::optional<QString> outcome = std::nullopt,
                   std::optional<QString> reason = std::nullopt);

    void appendEntry(Command8NativeLogEntry entry);
    void receiveInput(const QByteArray& bytes, double receivedAtSec,
                      const astro::midi::MIDIMessage* origin);

    void resetGenerationState();
    QJsonObject buildStatusJson() const;

    static QJsonObject makeOkReply(const QString& id, const QJsonObject& result);
    static QJsonObject makeErrorReply(const std::optional<QString>& id, const QString& code,
                                      const QString& message);

    Command8NativeSessionConfig config_;
    std::optional<astro::midi::MIDIEndpointInfo> inputEndpoint_;
    bool connected_ = false;
    bool displayAuthorized_ = false;
    bool online_ = false;
    quint64 generation_ = 0;

    std::array<std::optional<uint16_t>, kStripCount> observedFaders_{};
    std::array<std::optional<bool>, kStripCount> faderTouched_{};
    std::array<bool, kStripCount> initialReleaseConfirmed_{};
    std::array<std::optional<double>, kStripCount> lastRecallSec_{};
    std::set<QString> pressed_;

    std::optional<double> lastHeartbeatSentSec_;
    std::optional<double> lastHeartbeatEchoSec_;

    std::deque<PendingDisplay> pendingQueue_;
    std::map<QString, std::vector<QByteArray>> lastAcceptedDisplay_;
    double displayTokens_ = 16.0;
    double lastTokenRefillSec_ = 0.0;
    double displayCooldownUntilSec_ = 0.0;

    int nextLogId_ = 0;
    std::deque<Command8NativeLogEntry> log_;
};

} // namespace astro::devices::command8
