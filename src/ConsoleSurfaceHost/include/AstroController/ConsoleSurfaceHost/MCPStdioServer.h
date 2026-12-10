#pragma once

#include "AstroController/ConsoleSurfaceHost/DeviceAdapterInterface.h"
#include "AstroController/SurfacePlugins/BusinessPlugins.h"
#include "AstroController/SurfacePlugins/ParameterContracts.h"
#include "AstroController/SurfacePlugins/SurfaceControlSession.h"
#include "AstroController/SurfacePlugins/SurfaceControlTools.h"

#include <QByteArray>
#include <QElapsedTimer>
#include <QJsonObject>
#include <QString>
#include <QVector>

#include <cstdio>
#include <memory>
#include <optional>

namespace astro::host
{

/// Hardware output safety policy (Decisions D32 / D35).
/// Always defaults to Observe (read-only; no bytes emitted to physical hardware).
enum class HardwareOutputPolicy
{
    Observe,
    Write
};

QString toQString(HardwareOutputPolicy policy);
std::optional<HardwareOutputPolicy> hardwareOutputPolicyFromString(const QString& text);

struct MCPServerConfig
{
    QString deviceId;
    QString serverName = QStringLiteral("astro-surface-mcp");
    QString serverVersion = QStringLiteral("2.0.0");
    QString instanceId;
    QString initialEpoch;
    astro::plugins::Origin origin = astro::plugins::Origin::Simulation;
    bool allowWrite = false;
    bool allowAdmin = false;
    HardwareOutputPolicy hardwareOutputPolicy = HardwareOutputPolicy::Observe;
    bool allowDisplayFeedback = false;
    bool enableAgentSim = false;
    bool enableRobotSim = false;
    bool enableChassisSim = false;
    bool enableOutputSim = false;
    astro::plugins::ClockMode clockMode = astro::plugins::ClockMode::Stepped;
    std::optional<astro::plugins::ControlProfile> controlProfile;
};

/// Device-agnostic MCP 2025-11-25 JSON-RPC 2.0 stdio server.
/// Bridges SurfaceControlSession, optional simulation business plugins via RemoteRegistry,
/// and an optional ISurfaceDeviceAdapter while strictly enforcing D32/D35 safety boundaries.
class MCPStdioServer
{
public:
    static constexpr const char* kProtocolVersion = "2025-11-25";
    static constexpr qsizetype kMaxLineBytes = 64 * 1024;

    static constexpr int kErrorParseError = -32700;
    static constexpr int kErrorInvalidRequest = -32600;
    static constexpr int kErrorMethodNotFound = -32601;
    static constexpr int kErrorInvalidParams = -32602;
    static constexpr int kErrorNotInitialized = -32002;

    static astro::plugins::Result<MCPStdioServer> create(
        const MCPServerConfig& config,
        std::shared_ptr<ISurfaceDeviceAdapter> adapter = nullptr);

    MCPStdioServer(MCPStdioServer&&) noexcept = default;
    MCPStdioServer& operator=(MCPStdioServer&&) noexcept = default;
    MCPStdioServer(const MCPStdioServer&) = delete;
    MCPStdioServer& operator=(const MCPStdioServer&) = delete;
    ~MCPStdioServer() = default;

    const MCPServerConfig& config() const noexcept
    {
        return config_;
    }

    bool isInitialized() const noexcept
    {
        return initialized_;
    }

    bool isReady() const noexcept
    {
        return ready_;
    }

    const astro::plugins::SurfaceControlSession& session() const noexcept
    {
        return session_;
    }

    astro::plugins::SurfaceControlSession& session() noexcept
    {
        return session_;
    }

    const std::optional<astro::plugins::RemoteRegistry>& registry() const noexcept
    {
        return registry_;
    }

    QVector<astro::plugins::RemoteToolDescriptor> toolDescriptors() const;

    /// Handles a parsed JSON-RPC 2.0 message object.
    /// Returns std::nullopt for notifications (no response expected).
    std::optional<QJsonObject> handleMessage(const QJsonObject& request, qint64 nowMs);

    /// Parses and handles a single raw UTF-8 JSON line, emitting -32700 on parse errors.
    std::optional<QJsonObject> handleLine(const QByteArray& rawLine, qint64 nowMs);

    /// Runs the blocking line-delimited JSON-RPC loop over stdio handles until EOF.
    int runStdioLoop(std::FILE* in, std::FILE* out);

    /// Trusted local hardware MIDI ingestion (Hardware origin only).
    astro::plugins::Result<std::optional<astro::plugins::ControlEvent>> ingestHardwareMIDI(
        const QByteArray& bytes,
        qint64 nowMs);

    /// Plans remote-safe hardware display feedback bytes.
    /// Enforces both HardwareOutputPolicy::Write and allowDisplayFeedback == true,
    /// and rejects any motor-movement MIDI bytes as defense-in-depth.
    std::optional<QByteArray> planHardwareDisplayFeedback(
        const QString& controlId,
        const QJsonValue& value) const;

private:
    explicit MCPStdioServer(astro::plugins::SurfaceControlSession&& session);

    static QJsonObject makeSuccess(const QJsonValue& id, const QJsonObject& result);
    static QJsonObject makeError(const QJsonValue& id, int code, const QString& message);
    static QJsonObject makeToolResult(const QJsonObject& payload, bool isError);
    static QJsonObject makeToolErrorResult(const QString& code, const QString& message = {});

    QJsonObject handleToolCall(
        const QString& toolName,
        const QJsonObject& arguments,
        qint64 nowMs);

    MCPServerConfig config_;
    QString deviceDisplayName_;
    std::shared_ptr<ISurfaceDeviceAdapter> adapter_;
    astro::plugins::SurfaceControlSession session_;
    std::optional<astro::plugins::RemoteRegistry> registry_;
    QStringList pluginInstanceIds_;
    double lastPluginTimeSec_ = 0.0;
    bool initialized_ = false;
    bool ready_ = false;
    QElapsedTimer clock_;
};

} // namespace astro::host
