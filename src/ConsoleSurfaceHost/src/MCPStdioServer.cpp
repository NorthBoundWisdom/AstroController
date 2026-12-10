#include "AstroController/ConsoleSurfaceHost/MCPStdioServer.h"

#include "AstroController/ConsoleCapture/CaptureSession.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QUuid>

#include <algorithm>
#include <cmath>
#include <cstring>

namespace astro::host
{

using namespace astro::plugins;

namespace
{

class RobotPluginHostWrapper final : public ControlPlugin
{
public:
    explicit RobotPluginHostWrapper(RobotPlugin plugin)
        : plugin_(std::move(plugin))
    {
    }

    PluginManifest manifest() const override
    {
        return plugin_.manifest();
    }

    SurfaceDescriptor surface() const override
    {
        return plugin_.surface();
    }

    PluginSnapshot snapshot() const override
    {
        return plugin_.snapshot();
    }

    QVector<RemoteToolDescriptor> tools() const override
    {
        return plugin_.tools();
    }

    Result<PluginUpdate> handle(const PluginInput& input, double timeSec) override
    {
        return plugin_.handle(input, timeSec);
    }

    Result<QJsonObject> callTool(
        const QString& name,
        const QJsonObject& arguments,
        double timeSec) override
    {
        if (name == QLatin1String("surface_robot_snapshot"))
        {
            return Result<QJsonObject>::ok(plugin_.simulator().snapshot().toJson());
        }
        return ControlPlugin::callTool(name, arguments, timeSec);
    }

private:
    RobotPlugin plugin_;
};

class ChassisPluginHostWrapper final : public ControlPlugin
{
public:
    explicit ChassisPluginHostWrapper(ChassisPlugin plugin)
        : plugin_(std::move(plugin))
    {
    }

    PluginManifest manifest() const override
    {
        return plugin_.manifest();
    }

    SurfaceDescriptor surface() const override
    {
        return plugin_.surface();
    }

    PluginSnapshot snapshot() const override
    {
        return plugin_.snapshot();
    }

    QVector<RemoteToolDescriptor> tools() const override
    {
        return plugin_.tools();
    }

    Result<PluginUpdate> handle(const PluginInput& input, double timeSec) override
    {
        return plugin_.handle(input, timeSec);
    }

    Result<QJsonObject> callTool(
        const QString& name,
        const QJsonObject& arguments,
        double timeSec) override
    {
        if (name == QLatin1String("surface_chassis_snapshot"))
        {
            return Result<QJsonObject>::ok(plugin_.simulator().snapshot().toJson());
        }
        return ControlPlugin::callTool(name, arguments, timeSec);
    }

private:
    ChassisPlugin plugin_;
};

class OutputPluginHostWrapper final : public ControlPlugin
{
public:
    explicit OutputPluginHostWrapper(ParameterOutputPlugin plugin)
        : plugin_(std::move(plugin))
    {
    }

    PluginManifest manifest() const override
    {
        return plugin_.manifest();
    }

    SurfaceDescriptor surface() const override
    {
        return plugin_.surface();
    }

    PluginSnapshot snapshot() const override
    {
        return plugin_.snapshot();
    }

    QVector<RemoteToolDescriptor> tools() const override
    {
        return plugin_.tools();
    }

    Result<PluginUpdate> handle(const PluginInput& input, double timeSec) override
    {
        return plugin_.handle(input, timeSec);
    }

    Result<QJsonObject> callTool(
        const QString& name,
        const QJsonObject& arguments,
        double timeSec) override
    {
        auto snapshotJson = [&]() -> QJsonObject {
            return QJsonObject{
                {QStringLiteral("started"), plugin_.isStarted()},
                {QStringLiteral("requested_enabled"), plugin_.requestedEnabled()},
                {QStringLiteral("status"), toQString(plugin_.gate().status())},
            };
        };

        if (name == QLatin1String("surface_output_snapshot"))
        {
            return Result<QJsonObject>::ok(snapshotJson());
        }
        if (name == QLatin1String("surface_output_enable"))
        {
            if (auto r = plugin_.setEnabled(true); !r)
            {
                return Result<QJsonObject>::fail(r.error());
            }
            plugin_.evaluate({}, timeSec);
            return Result<QJsonObject>::ok(snapshotJson());
        }
        if (name == QLatin1String("surface_output_disable"))
        {
            if (auto r = plugin_.setEnabled(false); !r)
            {
                return Result<QJsonObject>::fail(r.error());
            }
            plugin_.evaluate({}, timeSec);
            return Result<QJsonObject>::ok(snapshotJson());
        }
        return ControlPlugin::callTool(name, arguments, timeSec);
    }

private:
    ParameterOutputPlugin plugin_;
};

QString generateUuid()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

bool isValidJsonRpcId(const QJsonValue& id)
{
    if (id.isString())
    {
        return true;
    }
    return exactInt64(id).has_value();
}

bool isHardwareForbiddenTool(const QString& toolName)
{
    return toolName == QLatin1String(SurfaceControlTools::kSetInput)
        || toolName == QLatin1String(SurfaceControlTools::kHoldInput)
        || toolName == QLatin1String(SurfaceControlTools::kReleaseInput)
        || toolName == QLatin1String(SurfaceControlTools::kReset);
}

ControlProfile normalizeProfileForOrigin(ControlProfile profile, Origin origin)
{
    profile.capabilities.removeAll(QStringLiteral("hardware"));
    profile.capabilities.removeAll(QStringLiteral("simulation"));

    if (origin == Origin::Hardware)
    {
        profile.capabilities.removeAll(QStringLiteral("input.hold"));
        if (!profile.capabilities.contains(QStringLiteral("controls.input_declared")))
        {
            profile.capabilities.append(QStringLiteral("controls.input_declared"));
        }
        for (auto& control : profile.controls)
        {
            control.hold.reset();
            control.acceptsInput = false;
        }
        profile.capabilities.append(QStringLiteral("hardware"));
    }
    else
    {
        const bool declaresInputPolicy =
            profile.capabilities.contains(QStringLiteral("controls.input_declared"));
        for (auto& control : profile.controls)
        {
            if (declaresInputPolicy && !control.acceptsInput.has_value())
            {
                control.acceptsInput = true;
            }
            else if (!declaresInputPolicy)
            {
                control.acceptsInput.reset();
            }
        }
        profile.capabilities.append(QStringLiteral("simulation"));
    }

    auto ensureCap = [&](const QString& cap) {
        if (!profile.capabilities.contains(cap))
        {
            profile.capabilities.append(cap);
        }
    };

    bool hasAnyHold = false;
    for (const auto& control : profile.controls)
    {
        ensureCap(QStringLiteral("input.") + toQString(control.inputKind));
        for (const auto fb : control.feedbackKinds)
        {
            ensureCap(QStringLiteral("feedback.") + toQString(fb));
        }
        if (control.hold.has_value())
        {
            hasAnyHold = true;
            ensureCap(QStringLiteral("input.hold"));
        }
    }
    if (!hasAnyHold)
    {
        profile.capabilities.removeAll(QStringLiteral("input.hold"));
    }

    return profile;
}

QString sessionWriterId(const SurfaceControlSession& session, const QString& preferred)
{
    return session.profile().capabilities.contains(QStringLiteral("events.writer_id"))
        ? preferred
        : QString{};
}

ControlProfile makeFallbackProfile(const QString& deviceId, Origin origin)
{
    ControlProfile profile;
    profile.id = deviceId.isEmpty() ? QStringLiteral("surface.default") : deviceId;
    profile.version = QStringLiteral("1.0");
    profile.capabilities = {
        origin == Origin::Hardware ? QStringLiteral("hardware") : QStringLiteral("simulation")};

    ControlDescriptor ctrl;
    ctrl.id = QStringLiteral("control.1");
    ctrl.inputKind = ControlInputKind::Absolute;
    ctrl.encoding = ControlEncoding::Scalar;
    ctrl.range = ControlValueRange{0.0, 1.0, std::nullopt};
    ctrl.feedbackKinds = {ControlFeedbackKind::Value};
    profile.controls.append(ctrl);
    return profile;
}

} // namespace

QString toQString(HardwareOutputPolicy policy)
{
    switch (policy)
    {
    case HardwareOutputPolicy::Observe:
        return QStringLiteral("observe");
    case HardwareOutputPolicy::Write:
        return QStringLiteral("write");
    }
    return QStringLiteral("observe");
}

std::optional<HardwareOutputPolicy> hardwareOutputPolicyFromString(const QString& text)
{
    const QString lowered = text.trimmed().toLower();
    if (lowered == QLatin1String("observe"))
    {
        return HardwareOutputPolicy::Observe;
    }
    if (lowered == QLatin1String("write"))
    {
        return HardwareOutputPolicy::Write;
    }
    return std::nullopt;
}

MCPStdioServer::MCPStdioServer(SurfaceControlSession&& session)
    : session_(std::move(session))
{
    clock_.start();
}

Result<MCPStdioServer> MCPStdioServer::create(
    const MCPServerConfig& config,
    std::shared_ptr<ISurfaceDeviceAdapter> adapter)
{
    MCPServerConfig effectiveConfig = config;
    QString displayName;
    ControlProfile rawProfile;

    if (adapter != nullptr)
    {
        const DeviceDescriptor desc = adapter->descriptor();
        if (effectiveConfig.deviceId.isEmpty())
        {
            effectiveConfig.deviceId = desc.id;
        }
        displayName = desc.displayName;
        if (!effectiveConfig.controlProfile.has_value())
        {
            rawProfile = desc.controlProfile;
        }
    }

    if (effectiveConfig.controlProfile.has_value())
    {
        rawProfile = *effectiveConfig.controlProfile;
    }
    else if (rawProfile.controls.isEmpty())
    {
        rawProfile = makeFallbackProfile(effectiveConfig.deviceId, effectiveConfig.origin);
    }

    if (displayName.isEmpty())
    {
        displayName = effectiveConfig.deviceId.isEmpty() ? QStringLiteral("AstroController Surface")
                                                         : effectiveConfig.deviceId;
    }

    if (effectiveConfig.serverName.trimmed().isEmpty())
    {
        effectiveConfig.serverName = QStringLiteral("astro-surface-mcp");
    }
    if (effectiveConfig.serverVersion.trimmed().isEmpty())
    {
        effectiveConfig.serverVersion = QStringLiteral("2.0.0");
    }
    if (effectiveConfig.instanceId.trimmed().isEmpty())
    {
        effectiveConfig.instanceId = generateUuid();
    }
    if (effectiveConfig.initialEpoch.trimmed().isEmpty())
    {
        effectiveConfig.initialEpoch = generateUuid();
    }

    const ControlProfile normalizedProfile =
        normalizeProfileForOrigin(rawProfile, effectiveConfig.origin);

    SurfaceControlSessionConfig sessionConfig;
    sessionConfig.instanceId = effectiveConfig.instanceId;
    sessionConfig.epoch = effectiveConfig.initialEpoch;
    sessionConfig.origin = effectiveConfig.origin;
    sessionConfig.clockMode = effectiveConfig.clockMode;
    sessionConfig.profile = normalizedProfile;
    if (normalizedProfile.capabilities.contains(QStringLiteral("events.input_retention")))
    {
        sessionConfig.inputEventCapacity = SurfaceControlSession::kDefaultEventCapacity;
    }
    if (normalizedProfile.capabilities.contains(QStringLiteral("writes.independent_limits")))
    {
        sessionConfig.writeLimits = ControlWriteLimits{};
    }

    auto sessionRes = SurfaceControlSession::create(sessionConfig);
    if (!sessionRes)
    {
        return Result<MCPStdioServer>::fail(sessionRes.error());
    }

    MCPStdioServer server(sessionRes.takeValue());
    server.config_ = effectiveConfig;
    server.deviceDisplayName_ = displayName;
    server.adapter_ = std::move(adapter);

    // Simulation business plugins are ONLY available in Simulation origin mode (D35).
    const bool anySimPluginEnabled = effectiveConfig.enableAgentSim
        || effectiveConfig.enableRobotSim || effectiveConfig.enableChassisSim
        || effectiveConfig.enableOutputSim;

    if (effectiveConfig.origin == Origin::Simulation && anySimPluginEnabled)
    {
        auto regRes = RemoteRegistry::create(effectiveConfig.initialEpoch);
        if (!regRes)
        {
            return Result<MCPStdioServer>::fail(regRes.error());
        }
        RemoteRegistry registry = regRes.takeValue();

        auto registerAndStart =
            [&](const QString& instId, std::shared_ptr<ControlPlugin> plugin) -> Result<void> {
            if (auto r = registry.registerPlugin(instId, std::move(plugin)); !r)
            {
                return r;
            }
            if (auto r = registry.handle(instId, PluginInput::start(), 0.0); !r)
            {
                return Result<void>::fail(r.error());
            }
            server.pluginInstanceIds_.append(instId);
            return Result<void>::ok();
        };

        if (effectiveConfig.enableAgentSim)
        {
            auto agentRes = AgentPlugin::create(
                AgentStateMachine::kDefaultSlotCount,
                AgentApprovalPolicy::AnyOrigin,
                0.0);
            if (!agentRes)
            {
                return Result<MCPStdioServer>::fail(agentRes.error());
            }
            auto ptr = std::make_shared<AgentPlugin>(agentRes.takeValue());
            if (auto r = registerAndStart(QStringLiteral("agent.default"), ptr); !r)
            {
                return Result<MCPStdioServer>::fail(r.error());
            }
        }

        if (effectiveConfig.enableRobotSim)
        {
            auto robotRes = RobotPlugin::create(effectiveConfig.instanceId + QStringLiteral(".robot"));
            if (!robotRes)
            {
                return Result<MCPStdioServer>::fail(robotRes.error());
            }
            auto ptr = std::make_shared<RobotPluginHostWrapper>(robotRes.takeValue());
            if (auto r = registerAndStart(QStringLiteral("robot.reference"), ptr); !r)
            {
                return Result<MCPStdioServer>::fail(r.error());
            }
        }

        if (effectiveConfig.enableChassisSim)
        {
            auto chassisRes =
                ChassisPlugin::create(effectiveConfig.instanceId + QStringLiteral(".chassis"));
            if (!chassisRes)
            {
                return Result<MCPStdioServer>::fail(chassisRes.error());
            }
            auto ptr = std::make_shared<ChassisPluginHostWrapper>(chassisRes.takeValue());
            if (auto r = registerAndStart(QStringLiteral("chassis.reference"), ptr); !r)
            {
                return Result<MCPStdioServer>::fail(r.error());
            }
        }

        if (effectiveConfig.enableOutputSim)
        {
            MotionLimit defaultLimit{
                QStringLiteral("output.value"),
                0.0,
                1.0,
                0.1,
                0.25,
            };
            auto outputRes = ParameterOutputPlugin::create(
                {defaultLimit},
                0.3,
                MotionOutputPrecision::Float32);
            if (!outputRes)
            {
                return Result<MCPStdioServer>::fail(outputRes.error());
            }
            auto ptr = std::make_shared<OutputPluginHostWrapper>(outputRes.takeValue());
            if (auto r = registerAndStart(QStringLiteral("output.parameters"), ptr); !r)
            {
                return Result<MCPStdioServer>::fail(r.error());
            }
        }

        server.registry_ = std::move(registry);
    }

    return Result<MCPStdioServer>::ok(std::move(server));
}

QVector<RemoteToolDescriptor> MCPStdioServer::toolDescriptors() const
{
    QVector<RemoteToolDescriptor> list = SurfaceControlTools::descriptors(config_.origin);
    if (registry_.has_value())
    {
        const QVector<RemoteToolDescriptor> pluginTools = registry_->tools();
        for (const auto& t : pluginTools)
        {
            list.append(t);
        }
    }
    return list;
}

QJsonObject MCPStdioServer::makeSuccess(const QJsonValue& id, const QJsonObject& result)
{
    return QJsonObject{
        {QStringLiteral("jsonrpc"), QStringLiteral("2.0")},
        {QStringLiteral("id"), id},
        {QStringLiteral("result"), result},
    };
}

QJsonObject MCPStdioServer::makeError(const QJsonValue& id, int code, const QString& message)
{
    return QJsonObject{
        {QStringLiteral("jsonrpc"), QStringLiteral("2.0")},
        {QStringLiteral("id"), id},
        {QStringLiteral("error"),
         QJsonObject{
             {QStringLiteral("code"), code},
             {QStringLiteral("message"), message},
         }},
    };
}

QJsonObject MCPStdioServer::makeToolResult(const QJsonObject& payload, bool isError)
{
    const QString text =
        QString::fromUtf8(QJsonDocument(payload).toJson(QJsonDocument::Compact));
    QJsonArray content;
    content.append(QJsonObject{
        {QStringLiteral("type"), QStringLiteral("text")},
        {QStringLiteral("text"), text},
    });

    QJsonObject result{
        {QStringLiteral("content"), content},
        {QStringLiteral("isError"), isError},
    };
    if (!isError)
    {
        result.insert(QStringLiteral("structuredContent"), payload);
    }
    return result;
}

QJsonObject MCPStdioServer::makeToolErrorResult(const QString& code, const QString& message)
{
    QJsonObject payload{
        {QStringLiteral("code"), code},
    };
    if (!message.isEmpty())
    {
        payload.insert(QStringLiteral("message"), message);
    }
    return makeToolResult(payload, true);
}

std::optional<QJsonObject> MCPStdioServer::handleMessage(const QJsonObject& request, qint64 nowMs)
{
    const QJsonValue versionVal = request.value(QStringLiteral("jsonrpc"));
    const QJsonValue methodVal = request.value(QStringLiteral("method"));
    if (!versionVal.isString() || versionVal.toString() != QLatin1String("2.0")
        || !methodVal.isString() || methodVal.toString().isEmpty())
    {
        return makeError(QJsonValue::Null, kErrorInvalidRequest, QStringLiteral("Invalid request"));
    }

    const QString method = methodVal.toString();
    const bool hasId = request.contains(QStringLiteral("id"));
    if (!hasId)
    {
        if (method == QLatin1String("notifications/initialized") && initialized_)
        {
            ready_ = true;
        }
        return std::nullopt;
    }

    const QJsonValue id = request.value(QStringLiteral("id"));
    if (!isValidJsonRpcId(id))
    {
        return makeError(
            QJsonValue::Null,
            kErrorInvalidRequest,
            QStringLiteral("Invalid request identifier"));
    }

    QJsonObject params;
    if (request.contains(QStringLiteral("params")))
    {
        const QJsonValue paramsVal = request.value(QStringLiteral("params"));
        if (!paramsVal.isObject())
        {
            return makeError(id, kErrorInvalidParams, QStringLiteral("Invalid parameters"));
        }
        params = paramsVal.toObject();
    }

    if (method == QLatin1String("ping"))
    {
        return makeSuccess(id, QJsonObject{});
    }

    if (method == QLatin1String("initialize"))
    {
        if (initialized_)
        {
            return makeError(id, kErrorInvalidRequest, QStringLiteral("Server already initialized"));
        }
        const QJsonValue protoVal = params.value(QStringLiteral("protocolVersion"));
        if (!protoVal.isString() || protoVal.toString().isEmpty())
        {
            return makeError(
                id,
                kErrorInvalidParams,
                QStringLiteral("Missing required string parameter 'protocolVersion'"));
        }
        initialized_ = true;

        const QString instructions = config_.origin == Origin::Hardware
            ? QStringLiteral("Read the %1 input stream and write authorized display targets.")
                  .arg(deviceDisplayName_)
            : QStringLiteral("Drive an isolated %1 simulation through stdio.")
                  .arg(deviceDisplayName_);

        QJsonObject initResult{
            {QStringLiteral("protocolVersion"), QString::fromLatin1(kProtocolVersion)},
            {QStringLiteral("capabilities"),
             QJsonObject{{QStringLiteral("tools"), QJsonObject{}}}},
            {QStringLiteral("serverInfo"),
             QJsonObject{
                 {QStringLiteral("name"), config_.serverName},
                 {QStringLiteral("version"), config_.serverVersion},
             }},
            {QStringLiteral("instructions"), instructions},
        };
        return makeSuccess(id, initResult);
    }

    if (!ready_)
    {
        return makeError(id, kErrorNotInitialized, QStringLiteral("Server not initialized"));
    }

    if (method == QLatin1String("tools/list"))
    {
        QJsonArray toolsArr;
        const QVector<RemoteToolDescriptor> list = toolDescriptors();
        for (const auto& descriptor : list)
        {
            QJsonObject toolObj{
                {QStringLiteral("name"), descriptor.name},
                {QStringLiteral("inputSchema"), descriptor.inputSchema},
                {QStringLiteral("outputSchema"), descriptor.outputSchema},
                {QStringLiteral("annotations"),
                 QJsonObject{{QStringLiteral("readOnlyHint"), !descriptor.isMutation}}},
            };
            if (!descriptor.description.isEmpty())
            {
                toolObj.insert(QStringLiteral("description"), descriptor.description);
            }
            toolsArr.append(toolObj);
        }
        return makeSuccess(id, QJsonObject{{QStringLiteral("tools"), toolsArr}});
    }

    if (method == QLatin1String("tools/call"))
    {
        const QJsonValue nameVal = params.value(QStringLiteral("name"));
        if (!nameVal.isString() || nameVal.toString().isEmpty())
        {
            return makeError(id, kErrorInvalidParams, QStringLiteral("Missing tool name"));
        }
        const QString toolName = nameVal.toString();

        QJsonObject arguments;
        if (params.contains(QStringLiteral("arguments")))
        {
            const QJsonValue argsVal = params.value(QStringLiteral("arguments"));
            if (!argsVal.isObject())
            {
                return makeError(
                    id,
                    kErrorInvalidParams,
                    QStringLiteral("Tool arguments must be a JSON object"));
            }
            arguments = argsVal.toObject();
        }

        const QVector<RemoteToolDescriptor> list = toolDescriptors();
        const auto it = std::find_if(
            list.cbegin(),
            list.cend(),
            [&](const RemoteToolDescriptor& d) { return d.name == toolName; });
        if (it == list.cend())
        {
            return makeError(
                id,
                kErrorInvalidParams,
                QStringLiteral("Unknown tool '%1'").arg(toolName));
        }

        const QJsonObject toolResult = handleToolCall(toolName, arguments, nowMs);
        return makeSuccess(id, toolResult);
    }

    return makeError(id, kErrorMethodNotFound, QStringLiteral("Method not found"));
}

QJsonObject MCPStdioServer::handleToolCall(
    const QString& toolName,
    const QJsonObject& arguments,
    qint64 nowMs)
{
    const QVector<RemoteToolDescriptor> list = toolDescriptors();
    const auto descIt = std::find_if(
        list.cbegin(),
        list.cend(),
        [&](const RemoteToolDescriptor& d) { return d.name == toolName; });
    if (descIt == list.cend())
    {
        return makeToolErrorResult(QStringLiteral("unsupported_tool"));
    }

    // Decision D35: Hardware origin unconditionally forbids remote control input,
    // hold, release, and reset regardless of allowWrite/allowAdmin flags.
    if (config_.origin == Origin::Hardware && isHardwareForbiddenTool(toolName))
    {
        return makeToolErrorResult(
            QStringLiteral("permission_denied"),
            QStringLiteral("Remote control mutation is forbidden in hardware origin mode (D35)."));
    }

    // Default read-only gate: reject all mutation tools unless allowWrite is enabled.
    if (descIt->isMutation && !config_.allowWrite)
    {
        return makeToolErrorResult(
            QStringLiteral("permission_denied"),
            QStringLiteral("Write operations require allowWrite=true."));
    }

    // Admin gate on session reset (Decision D15).
    if (toolName == QLatin1String(SurfaceControlTools::kReset) && !config_.allowAdmin)
    {
        return makeToolErrorResult(
            QStringLiteral("permission_denied"),
            QStringLiteral("Reset requires allowAdmin=true."));
    }

    // Dispatch to SurfaceControlSession for surface_control_* tools.
    if (SurfaceControlTools::findDescriptor(toolName, config_.origin).has_value())
    {
        const QString writerId = sessionWriterId(session_, QStringLiteral("mcp.stdio"));
        if (config_.origin == Origin::Simulation && nowMs >= 0)
        {
            auto expired = session_.expireDueHolds(nowMs, writerId);
            if (!expired)
            {
                return makeToolErrorResult(expired.error().effectiveCode(), expired.error().message);
            }
            if (adapter_ != nullptr)
            {
                for (const auto& ev : expired.value())
                {
                    adapter_->applyLocalSimulatedInput(ev.controlId, ev.value);
                }
            }
        }

        SessionCallAuth auth;
        auth.allowWrite = config_.allowWrite;
        auth.allowAdmin = config_.allowAdmin;
        auth.writerId = writerId;

        auto res = SurfaceControlTools::dispatch(session_, toolName, arguments, nowMs, auth);
        if (!res)
        {
            return makeToolErrorResult(res.error().effectiveCode(), res.error().message);
        }

        // Mirror accepted simulated inputs to the device adapter.
        if (config_.origin == Origin::Simulation && adapter_ != nullptr
            && (toolName == QLatin1String(SurfaceControlTools::kSetInput)
                || toolName == QLatin1String(SurfaceControlTools::kHoldInput)
                || toolName == QLatin1String(SurfaceControlTools::kReleaseInput)))
        {
            const QJsonObject& obj = res.value();
            if (obj.contains(QStringLiteral("control_id")) && obj.contains(QStringLiteral("value")))
            {
                adapter_->applyLocalSimulatedInput(
                    obj.value(QStringLiteral("control_id")).toString(),
                    obj.value(QStringLiteral("value")));
            }
        }

        return makeToolResult(res.value(), false);
    }

    // Dispatch to enabled simulation business plugins via RemoteRegistry.
    if (registry_.has_value())
    {
        if (nowMs < 0)
        {
            return makeToolErrorResult(QStringLiteral("invalid_time"));
        }
        const double timeSec = std::max(lastPluginTimeSec_, static_cast<double>(nowMs) / 1000.0);
        for (const QString& instId : pluginInstanceIds_)
        {
            auto adv = registry_->handle(instId, PluginInput::advance(), timeSec);
            if (!adv)
            {
                return makeToolErrorResult(adv.error().effectiveCode(), adv.error().message);
            }
        }
        lastPluginTimeSec_ = timeSec;

        auto res = registry_->call(toolName, arguments, timeSec);
        if (!res)
        {
            return makeToolErrorResult(res.error().effectiveCode(), res.error().message);
        }
        return makeToolResult(res.value(), false);
    }

    return makeToolErrorResult(QStringLiteral("unsupported_tool"));
}

std::optional<QJsonObject> MCPStdioServer::handleLine(const QByteArray& rawLine, qint64 nowMs)
{
    if (rawLine.size() > kMaxLineBytes)
    {
        return makeError(QJsonValue::Null, kErrorParseError, QStringLiteral("Parse error"));
    }

    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(rawLine, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject())
    {
        return makeError(QJsonValue::Null, kErrorParseError, QStringLiteral("Parse error"));
    }

    return handleMessage(doc.object(), nowMs);
}

int MCPStdioServer::runStdioLoop(std::FILE* in, std::FILE* out)
{
    if (in == nullptr || out == nullptr)
    {
        return 2;
    }

    QByteArray lineBuffer;
    char chunk[4096];

    while (std::fgets(chunk, static_cast<int>(sizeof(chunk)), in) != nullptr)
    {
        const std::size_t len = std::strlen(chunk);
        const bool hasNewline = (len > 0 && chunk[len - 1] == '\n');

        if (lineBuffer.size() <= kMaxLineBytes + 1)
        {
            lineBuffer.append(chunk, static_cast<qsizetype>(len));
        }

        if (!hasNewline)
        {
            continue;
        }

        while (!lineBuffer.isEmpty()
               && (lineBuffer.endsWith('\n') || lineBuffer.endsWith('\r')))
        {
            lineBuffer.chop(1);
        }

        if (!lineBuffer.trimmed().isEmpty())
        {
            const qint64 nowMs = clock_.isValid() ? clock_.elapsed() : 0;
            const auto response = handleLine(lineBuffer, nowMs);
            if (response.has_value())
            {
                QByteArray encoded = QJsonDocument(*response).toJson(QJsonDocument::Compact);
                encoded.append('\n');
                std::fwrite(encoded.constData(), 1, static_cast<std::size_t>(encoded.size()), out);
                std::fflush(out);
            }
        }

        lineBuffer.clear();
    }

    // Handle trailing line without newline before EOF.
    if (!lineBuffer.trimmed().isEmpty())
    {
        const qint64 nowMs = clock_.isValid() ? clock_.elapsed() : 0;
        const auto response = handleLine(lineBuffer, nowMs);
        if (response.has_value())
        {
            QByteArray encoded = QJsonDocument(*response).toJson(QJsonDocument::Compact);
            encoded.append('\n');
            std::fwrite(encoded.constData(), 1, static_cast<std::size_t>(encoded.size()), out);
            std::fflush(out);
        }
    }

    return 0;
}

Result<std::optional<ControlEvent>> MCPStdioServer::ingestHardwareMIDI(
    const QByteArray& bytes,
    qint64 nowMs)
{
    if (config_.origin != Origin::Hardware)
    {
        return Result<std::optional<ControlEvent>>::fail(PluginError::make(
            PluginErrorCode::PermissionDenied,
            QStringLiteral("hardware_origin_required"),
            QStringLiteral("Hardware MIDI ingestion requires Origin::Hardware.")));
    }
    if (adapter_ == nullptr)
    {
        return Result<std::optional<ControlEvent>>::ok(std::nullopt);
    }

    const auto decoded = adapter_->handleIncomingHardwareMIDI(bytes, nowMs);
    if (!decoded.has_value())
    {
        return Result<std::optional<ControlEvent>>::ok(std::nullopt);
    }

    // Simulation events must never masquerade as hardware observations.
    if (!decoded->isHardware())
    {
        return Result<std::optional<ControlEvent>>::fail(PluginError::make(
            PluginErrorCode::PermissionDenied,
            QStringLiteral("simulation_masquerade_denied"),
            QStringLiteral("Non-hardware DeviceInputEvent rejected in hardware ingestion path.")));
    }

    ControlHardwareObservation obs;
    obs.expected = session_.expected();
    obs.controlId = decoded->controlId;
    if (decoded->value.asBoolean().has_value())
    {
        obs.encoding = QStringLiteral("boolean");
        obs.value = *decoded->value.asBoolean();
    }
    else if (decoded->value.asDelta().has_value())
    {
        obs.encoding = QStringLiteral("signed_delta");
        obs.value = *decoded->value.asDelta();
    }
    else if (decoded->value.asNormalized().has_value())
    {
        obs.encoding = QStringLiteral("scalar");
        obs.value = *decoded->value.asNormalized();
    }
    else if (decoded->value.asRaw().has_value())
    {
        obs.encoding = QStringLiteral("scalar");
        obs.value = static_cast<double>(*decoded->value.asRaw());
    }
    else
    {
        return Result<std::optional<ControlEvent>>::ok(std::nullopt);
    }

    auto ev = session_.recordHardwareInput(
        obs,
        nowMs,
        ControlDisposition::Accepted,
        std::nullopt,
        std::nullopt,
        sessionWriterId(session_, QStringLiteral("hardware.input")));
    if (!ev)
    {
        return Result<std::optional<ControlEvent>>::fail(ev.error());
    }
    return Result<std::optional<ControlEvent>>::ok(ev.takeValue());
}

std::optional<QByteArray> MCPStdioServer::planHardwareDisplayFeedback(
    const QString& controlId,
    const QJsonValue& value) const
{
    // Decisions D32 / D35: Hardware display feedback requires BOTH Write output policy
    // AND explicit display feedback permission.
    if (config_.hardwareOutputPolicy != HardwareOutputPolicy::Write
        || !config_.allowDisplayFeedback || adapter_ == nullptr)
    {
        return std::nullopt;
    }

    const auto encoded = adapter_->encodeRemoteSafeFeedback(controlId, value, true);
    if (!encoded.has_value() || encoded->isEmpty())
    {
        return std::nullopt;
    }

    // Defense-in-depth: NEVER allow motor-movement MIDI bytes on remote feedback path.
    if (astro::capture::isMotorOutputMessage(*encoded))
    {
        return std::nullopt;
    }

    return encoded;
}

} // namespace astro::host
