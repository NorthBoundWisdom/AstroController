#pragma once

#include "AstroController/ConsoleCapture/CaptureSession.h"
#include "AstroController/ConsoleMIDI/MIDITransport.h"
#include "AstroController/ConsoleSurfaceHost/DeviceAdapterInterface.h"
#include "AstroController/SurfacePlugins/SurfaceControlSession.h"

#include <QJsonObject>
#include <QString>
#include <QStringList>

#include <atomic>
#include <cstdio>
#include <memory>
#include <mutex>
#include <optional>

namespace astro::host
{

/// Device-agnostic monitor, probe, capture-recording, and interactive JSON control session CLI.
/// Accepts an injectable IMIDITransport* so tests run deterministically over LoopbackVirtualTransport
/// without ever touching physical hardware.
class MonitorCLI
{
public:
    MonitorCLI(
        std::shared_ptr<ISurfaceDeviceAdapter> adapter,
        astro::midi::IMIDITransport* transport);
    ~MonitorCLI();

    MonitorCLI(const MonitorCLI&) = delete;
    MonitorCLI& operator=(const MonitorCLI&) = delete;

    static QString usage(const QString& programName = QStringLiteral("astro-monitor"));

    /// Dispatches a CLI invocation (`list`, `probe`, `show`, `record`, `session`).
    int run(
        const QStringList& args,
        QString& stdoutOut,
        QString& stderrOut,
        std::FILE* sessionIn = nullptr,
        std::FILE* sessionOut = nullptr);

    /// Subcommand `list`: read-only MIDI endpoint listing (never opens ports or sends bytes).
    int runList(bool jsonOutput, QString& stdoutOut, QString& stderrOut) const;

    /// Subcommand `probe`: matches endpoints via DeviceMatcher using adapter's match rule.
    int runProbe(
        bool includeVirtual,
        bool jsonOutput,
        QString& stdoutOut,
        QString& stderrOut) const;

    /// Subcommand `show`: outputs device descriptor, profiles, capabilities, and state snapshot JSON.
    int runShow(QString& stdoutOut, QString& stderrOut) const;

    /// Starts non-blocking read-only MIDI capture recording into a JSONL file via CaptureWriter.
    /// Never opens an output endpoint or sends MIDI bytes.
    bool beginRecord(
        const QString& outputPath,
        const QString& inputEndpointId = {},
        const QString& mode = QStringLiteral("observe"),
        bool allowVirtual = false,
        QString* errorOut = nullptr);

    /// Stops an active capture recording, flushing and closing the file and closing MIDI input.
    /// Returns the number of captured records written.
    qint64 stopRecord();

    bool isRecording() const;

    /// Subcommand `session`: interactive line-delimited JSON Control Session over stdin/stdout.
    /// Supports `describe`, `state`, `set_input`, `events`, `ping`, and `quit`.
    /// Hardware origin always denies `set_input` (`permission_denied`).
    int runSession(
        std::FILE* in,
        std::FILE* out,
        astro::plugins::Origin origin = astro::plugins::Origin::Simulation,
        bool allowWrite = false);

private:
    static QJsonObject endpointToJson(const astro::midi::MIDIEndpointInfo& ep);
    static QJsonObject matchRuleToJson(const astro::midi::DeviceMatchRule& rule);

    int runRecordSubcommand(
        const QStringList& subArgs,
        QString& stdoutOut,
        QString& stderrOut,
        std::FILE* in);

    int runSessionSubcommand(
        const QStringList& subArgs,
        QString& stdoutOut,
        QString& stderrOut,
        std::FILE* in,
        std::FILE* out);

    QJsonObject handleSessionCommand(
        astro::plugins::SurfaceControlSession& session,
        const QJsonObject& commandObj,
        bool allowWrite,
        qint64 nowMs,
        bool& shouldQuit);

    std::shared_ptr<ISurfaceDeviceAdapter> adapter_;
    astro::midi::IMIDITransport* transport_ = nullptr;

    mutable std::mutex recordMutex_;
    astro::capture::CaptureWriter captureWriter_;
    bool recording_ = false;
    std::atomic<qint64> recordedCount_{0};
};

} // namespace astro::host
