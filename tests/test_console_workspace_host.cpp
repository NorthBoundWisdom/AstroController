#include "AstroController/ConsoleCapture/CaptureSession.h"
#include "AstroController/ConsoleMIDI/MIDITransport.h"
#include "AstroController/ConsoleSurfaceHost/DeviceAdapterInterface.h"
#include "AstroController/ConsoleSurfaceHost/MCPStdioServer.h"
#include "AstroController/ConsoleSurfaceHost/MonitorCLI.h"
#include "AstroController/ConsoleSurfaceHost/ReviewCLI.h"
#include "AstroController/SurfacePlugins/SurfaceControlTools.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QTemporaryDir>
#include <QtTest/QtTest>

#include <cstdio>
#include <memory>

using namespace astro::capture;
using namespace astro::host;
using namespace astro::kit;
using namespace astro::midi;
using namespace astro::plugins;
using namespace astro::workspace;

namespace
{

QByteArray makeBytes(std::initializer_list<uint8_t> values)
{
    QByteArray out;
    out.reserve(static_cast<qsizetype>(values.size()));
    for (uint8_t v : values)
    {
        out.append(static_cast<char>(v));
    }
    return out;
}

class MockSurfaceAdapter final : public ISurfaceDeviceAdapter
{
public:
    explicit MockSurfaceAdapter(bool emitMotorBytesOnFeedback = false)
        : emitMotorBytesOnFeedback_(emitMotorBytesOnFeedback)
    {
        values_.insert(QStringLiteral("fader.1"), 0.0);
        values_.insert(QStringLiteral("button.play"), false);
    }

    DeviceDescriptor descriptor() const override
    {
        DeviceDescriptor desc;
        desc.id = QStringLiteral("mock.surface");
        desc.displayName = QStringLiteral("Mock Control Surface");

        desc.matchRule.nameSubstrings = {QStringLiteral("Mock Surface")};
        desc.matchRule.manufacturerSubstrings = {QStringLiteral("AstroTest")};
        desc.matchRule.excludeVirtual = true;
        desc.matchRule.requireHardware = true;
        desc.matchRule.excludeOffline = true;

        ControlProfile profile;
        profile.id = QStringLiteral("mock.surface.profile");
        profile.version = QStringLiteral("1.0");
        profile.capabilities = {QStringLiteral("simulation")};

        ControlDescriptor fader;
        fader.id = QStringLiteral("fader.1");
        fader.inputKind = ControlInputKind::Absolute;
        fader.encoding = ControlEncoding::Scalar;
        fader.range = ControlValueRange{0.0, 1.0, std::nullopt};
        fader.feedbackKinds = {ControlFeedbackKind::Value};

        ControlDescriptor button;
        button.id = QStringLiteral("button.play");
        button.inputKind = ControlInputKind::Button;
        button.encoding = ControlEncoding::Boolean;
        button.feedbackKinds = {ControlFeedbackKind::Indicator};
        button.hold = ControlHold{QJsonValue(false), 5000};

        profile.controls = {fader, button};
        desc.controlProfile = profile;

        ConsoleWorkspaceProfile ws;
        ws.deviceId = desc.id;
        ws.displayName = desc.displayName;
        ws.defaultBindings = {
            ControlBinding{QStringLiteral("fader.1"), QStringLiteral("gain.1"), QStringLiteral("Fader 1"), 0.0, 1.0, false, 1},
        };
        desc.workspaceProfile = ws;

        return desc;
    }

    QJsonObject stateSnapshot() const override
    {
        QJsonObject vals;
        for (auto it = values_.cbegin(); it != values_.cend(); ++it)
        {
            vals.insert(it.key(), it.value());
        }
        return QJsonObject{
            {QStringLiteral("deviceId"), QStringLiteral("mock.surface")},
            {QStringLiteral("values"), vals},
            {QStringLiteral("simulatedInputCount"), simulatedInputCount_},
        };
    }

    bool applyLocalSimulatedInput(const QString& controlId, const QJsonValue& value) override
    {
        if (!values_.contains(controlId))
        {
            return false;
        }
        values_.insert(controlId, value);
        ++simulatedInputCount_;
        return true;
    }

    std::optional<DeviceInputEvent> handleIncomingHardwareMIDI(
        const QByteArray& bytes,
        qint64 nowMs) override
    {
        if (bytes.size() == 3 && static_cast<uint8_t>(bytes[0]) == 0xB0
            && static_cast<uint8_t>(bytes[1]) == 0x10)
        {
            DeviceInputEvent ev;
            ev.deviceId = QStringLiteral("mock.surface");
            ev.controlId = QStringLiteral("fader.1");
            ev.source = masqueradeSimulationOnHardware_ ? DeviceSource::Simulation
                                                        : DeviceSource::Hardware;
            ev.kind = InputKind::Fader;
            ev.value = DeviceValue::fromNormalized(
                static_cast<double>(static_cast<uint8_t>(bytes[2])) / 127.0);
            ev.timestampMs = nowMs;
            ev.sequence = ++hwSeq_;
            return ev;
        }
        return std::nullopt;
    }

    std::optional<QByteArray> encodeRemoteSafeFeedback(
        const QString& controlId,
        const QJsonValue& value,
        bool allowDisplay) const override
    {
        if (!allowDisplay)
        {
            return std::nullopt;
        }
        if (emitMotorBytesOnFeedback_)
        {
            // Deliberately emit a Pitch Bend (motor) message to verify host defense-in-depth blocks it.
            return makeBytes({0xE0, 0x00, 0x40});
        }
        if (controlId == QLatin1String("button.play"))
        {
            const uint8_t led = value.toBool() ? 0x7F : 0x00;
            // Safe LED Note On (not a motor command).
            return makeBytes({0x90, 0x20, led});
        }
        return std::nullopt;
    }

    void setMasqueradeSimulationOnHardware(bool enable)
    {
        masqueradeSimulationOnHardware_ = enable;
    }

    int simulatedInputCount() const noexcept
    {
        return simulatedInputCount_;
    }

    QJsonValue currentValue(const QString& controlId) const
    {
        return values_.value(controlId);
    }

private:
    QMap<QString, QJsonValue> values_;
    int simulatedInputCount_ = 0;
    quint64 hwSeq_ = 0;
    bool emitMotorBytesOnFeedback_ = false;
    bool masqueradeSimulationOnHardware_ = false;
};

QJsonObject rpcRequest(const QJsonValue& id, const QString& method, const QJsonObject& params = {})
{
    QJsonObject req{
        {QStringLiteral("jsonrpc"), QStringLiteral("2.0")},
        {QStringLiteral("id"), id},
        {QStringLiteral("method"), method},
    };
    if (!params.isEmpty())
    {
        req.insert(QStringLiteral("params"), params);
    }
    return req;
}

QJsonObject rpcNotification(const QString& method, const QJsonObject& params = {})
{
    QJsonObject req{
        {QStringLiteral("jsonrpc"), QStringLiteral("2.0")},
        {QStringLiteral("method"), method},
    };
    if (!params.isEmpty())
    {
        req.insert(QStringLiteral("params"), params);
    }
    return req;
}

void initializeServer(MCPStdioServer& server, qint64 nowMs = 10)
{
    const auto initResp = server.handleMessage(
        rpcRequest(1, QStringLiteral("initialize"), QJsonObject{{QStringLiteral("protocolVersion"), QStringLiteral("2025-11-25")}}),
        nowMs);
    QVERIFY(initResp.has_value());
    QVERIFY(initResp->contains(QStringLiteral("result")));
    const auto notifResp =
        server.handleMessage(rpcNotification(QStringLiteral("notifications/initialized")), nowMs);
    QVERIFY(!notifResp.has_value());
    QVERIFY(server.isInitialized());
    QVERIFY(server.isReady());
}

QJsonObject extractToolTextJson(const QJsonObject& rpcResponse)
{
    const QJsonObject result = rpcResponse.value(QStringLiteral("result")).toObject();
    const QJsonArray content = result.value(QStringLiteral("content")).toArray();
    if (content.isEmpty())
    {
        return {};
    }
    const QByteArray text = content.first().toObject().value(QStringLiteral("text")).toString().toUtf8();
    return QJsonDocument::fromJson(text).object();
}

} // namespace

class TestConsoleWorkspaceHost : public QObject
{
    Q_OBJECT

private slots:
    void testMcpLifecycleAndJsonRpcErrors();
    void testMcpSurfaceControlToolsSimulationFlow();
    void testMcpDefaultReadOnlyAndAdminGates();
    void testMcpHardwareOriginUnconditionalDenialAndSafety();
    void testMcpSimulationPluginsDispatch();
    void testMcpStdioLoopRoundTrip();
    void testReviewCliCleanMotorAndForeignCaptures();
    void testMonitorCliListProbeShowRecordAndSession();
};

void TestConsoleWorkspaceHost::testMcpLifecycleAndJsonRpcErrors()
{
    auto adapter = std::make_shared<MockSurfaceAdapter>();
    MCPServerConfig cfg;
    cfg.deviceId = QStringLiteral("mock.surface");
    cfg.serverName = QStringLiteral("mock-mcp-test");
    cfg.serverVersion = QStringLiteral("2.0.0");

    auto srvRes = MCPStdioServer::create(cfg, adapter);
    QVERIFY(srvRes.isOk());
    MCPStdioServer server = srvRes.takeValue();

    // Parse error (-32700) on malformed JSON and oversized lines.
    const auto parseErr = server.handleLine(QByteArrayLiteral("{not valid json"), 0);
    QVERIFY(parseErr.has_value());
    QCOMPARE(parseErr->value(QStringLiteral("error")).toObject().value(QStringLiteral("code")).toInt(),
             MCPStdioServer::kErrorParseError);

    const QByteArray oversized(MCPStdioServer::kMaxLineBytes + 16, ' ');
    const auto oversizedErr = server.handleLine(oversized, 0);
    QVERIFY(oversizedErr.has_value());
    QCOMPARE(oversizedErr->value(QStringLiteral("error")).toObject().value(QStringLiteral("code")).toInt(),
             MCPStdioServer::kErrorParseError);

    // Invalid request (-32600): wrong jsonrpc version, invalid id type.
    const auto badVer = server.handleMessage(
        QJsonObject{{QStringLiteral("jsonrpc"), QStringLiteral("1.0")},
                    {QStringLiteral("id"), 1},
                    {QStringLiteral("method"), QStringLiteral("ping")}},
        0);
    QVERIFY(badVer.has_value());
    QCOMPARE(badVer->value(QStringLiteral("error")).toObject().value(QStringLiteral("code")).toInt(),
             MCPStdioServer::kErrorInvalidRequest);

    const auto badId = server.handleMessage(
        QJsonObject{{QStringLiteral("jsonrpc"), QStringLiteral("2.0")},
                    {QStringLiteral("id"), true},
                    {QStringLiteral("method"), QStringLiteral("ping")}},
        0);
    QVERIFY(badId.has_value());
    QCOMPARE(badId->value(QStringLiteral("error")).toObject().value(QStringLiteral("code")).toInt(),
             MCPStdioServer::kErrorInvalidRequest);

    // Ping succeeds even before initialize.
    const auto pingPre = server.handleMessage(rpcRequest(QStringLiteral("p0"), QStringLiteral("ping")), 0);
    QVERIFY(pingPre.has_value());
    QVERIFY(pingPre->value(QStringLiteral("result")).isObject());
    QVERIFY(pingPre->value(QStringLiteral("result")).toObject().isEmpty());

    // tools/list rejected before initialize + notifications/initialized (-32002).
    const auto earlyList = server.handleMessage(rpcRequest(2, QStringLiteral("tools/list")), 0);
    QVERIFY(earlyList.has_value());
    QCOMPARE(earlyList->value(QStringLiteral("error")).toObject().value(QStringLiteral("code")).toInt(),
             MCPStdioServer::kErrorNotInitialized);

    // initialize with missing protocolVersion -> -32602.
    const auto badInit = server.handleMessage(rpcRequest(3, QStringLiteral("initialize"), {}), 0);
    QVERIFY(badInit.has_value());
    QCOMPARE(badInit->value(QStringLiteral("error")).toObject().value(QStringLiteral("code")).toInt(),
             MCPStdioServer::kErrorInvalidParams);

    // Valid initialize -> protocolVersion "2025-11-25", serverInfo, capabilities { "tools": {} }.
    const auto initResp = server.handleMessage(
        rpcRequest(4, QStringLiteral("initialize"), QJsonObject{{QStringLiteral("protocolVersion"), QStringLiteral("2025-11-25")}}),
        10);
    QVERIFY(initResp.has_value());
    const QJsonObject initRes = initResp->value(QStringLiteral("result")).toObject();
    QCOMPARE(initRes.value(QStringLiteral("protocolVersion")).toString(), QStringLiteral("2025-11-25"));
    QCOMPARE(initRes.value(QStringLiteral("serverInfo")).toObject().value(QStringLiteral("name")).toString(),
             QStringLiteral("mock-mcp-test"));
    QVERIFY(initRes.value(QStringLiteral("capabilities")).toObject().contains(QStringLiteral("tools")));
    QVERIFY(initRes.value(QStringLiteral("capabilities")).toObject().value(QStringLiteral("tools")).isObject());

    // notifications/initialized returns no response and makes server ready.
    const auto notif = server.handleMessage(rpcNotification(QStringLiteral("notifications/initialized")), 10);
    QVERIFY(!notif.has_value());
    QVERIFY(server.isReady());

    // Unknown method -> -32601.
    const auto unknownMethod = server.handleMessage(rpcRequest(5, QStringLiteral("resources/list")), 10);
    QVERIFY(unknownMethod.has_value());
    QCOMPARE(unknownMethod->value(QStringLiteral("error")).toObject().value(QStringLiteral("code")).toInt(),
             MCPStdioServer::kErrorMethodNotFound);

    // Non-object params -> -32602.
    const auto badParams = server.handleMessage(
        QJsonObject{{QStringLiteral("jsonrpc"), QStringLiteral("2.0")},
                    {QStringLiteral("id"), 6},
                    {QStringLiteral("method"), QStringLiteral("tools/call")},
                    {QStringLiteral("params"), QJsonArray{1, 2}}},
        10);
    QVERIFY(badParams.has_value());
    QCOMPARE(badParams->value(QStringLiteral("error")).toObject().value(QStringLiteral("code")).toInt(),
             MCPStdioServer::kErrorInvalidParams);

    // Unknown tool -> -32602.
    const auto unknownTool = server.handleMessage(
        rpcRequest(7, QStringLiteral("tools/call"), QJsonObject{{QStringLiteral("name"), QStringLiteral("no_such_tool")}}),
        10);
    QVERIFY(unknownTool.has_value());
    QCOMPARE(unknownTool->value(QStringLiteral("error")).toObject().value(QStringLiteral("code")).toInt(),
             MCPStdioServer::kErrorInvalidParams);
}

void TestConsoleWorkspaceHost::testMcpSurfaceControlToolsSimulationFlow()
{
    auto adapter = std::make_shared<MockSurfaceAdapter>();
    MCPServerConfig cfg;
    cfg.deviceId = QStringLiteral("mock.surface");
    cfg.origin = Origin::Simulation;
    cfg.allowWrite = true;
    cfg.allowAdmin = true;

    auto srvRes = MCPStdioServer::create(cfg, adapter);
    QVERIFY(srvRes.isOk());
    MCPStdioServer server = srvRes.takeValue();
    initializeServer(server, 100);

    // tools/list returns all 7 surface_control_* tools.
    const auto listResp = server.handleMessage(rpcRequest(10, QStringLiteral("tools/list")), 100);
    QVERIFY(listResp.has_value());
    const QJsonArray tools = listResp->value(QStringLiteral("result")).toObject().value(QStringLiteral("tools")).toArray();
    QCOMPARE(tools.size(), 7);

    // 1. surface_control_describe
    const auto descResp = server.handleMessage(
        rpcRequest(
            11,
            QStringLiteral("tools/call"),
            QJsonObject{{QStringLiteral("name"), QStringLiteral("surface_control_describe")},
                        {QStringLiteral("arguments"), QJsonObject{}}}),
        100);
    QVERIFY(descResp.has_value());
    const QJsonObject descRes = descResp->value(QStringLiteral("result")).toObject();
    QCOMPARE(descRes.value(QStringLiteral("isError")).toBool(), false);
    const QJsonObject disc = descRes.value(QStringLiteral("structuredContent")).toObject();
    const QJsonObject expectedObj = disc.value(QStringLiteral("expected")).toObject();
    const QString instanceId = expectedObj.value(QStringLiteral("instance_id")).toString();
    const QString epoch = expectedObj.value(QStringLiteral("epoch")).toString();
    QVERIFY(!instanceId.isEmpty());
    QVERIFY(!epoch.isEmpty());

    // 2. surface_control_set_input
    const auto setResp = server.handleMessage(
        rpcRequest(
            12,
            QStringLiteral("tools/call"),
            QJsonObject{
                {QStringLiteral("name"), QStringLiteral("surface_control_set_input")},
                {QStringLiteral("arguments"),
                 QJsonObject{
                     {QStringLiteral("expected"), expectedObj},
                     {QStringLiteral("expected_sequence"), QStringLiteral("0")},
                     {QStringLiteral("control_id"), QStringLiteral("fader.1")},
                     {QStringLiteral("encoding"), QStringLiteral("scalar")},
                     {QStringLiteral("value"), 0.75},
                 }},
            }),
        150);
    QVERIFY(setResp.has_value());
    const QJsonObject setRes = setResp->value(QStringLiteral("result")).toObject();
    QCOMPARE(setRes.value(QStringLiteral("isError")).toBool(), false);
    QCOMPARE(setRes.value(QStringLiteral("structuredContent")).toObject().value(QStringLiteral("sequence")).toString(),
             QStringLiteral("1"));
    QCOMPARE(adapter->simulatedInputCount(), 1);
    QCOMPARE(adapter->currentValue(QStringLiteral("fader.1")).toDouble(), 0.75);

    // 3. surface_control_state
    const auto stateResp = server.handleMessage(
        rpcRequest(
            13,
            QStringLiteral("tools/call"),
            QJsonObject{
                {QStringLiteral("name"), QStringLiteral("surface_control_state")},
                {QStringLiteral("arguments"), QJsonObject{{QStringLiteral("instance_id"), instanceId}}},
            }),
        200);
    QVERIFY(stateResp.has_value());
    const QJsonObject stateData =
        stateResp->value(QStringLiteral("result")).toObject().value(QStringLiteral("structuredContent")).toObject();
    QCOMPARE(stateData.value(QStringLiteral("inputs")).toObject().value(QStringLiteral("fader.1")).toDouble(), 0.75);

    // 4. surface_control_events
    const auto eventsResp = server.handleMessage(
        rpcRequest(
            14,
            QStringLiteral("tools/call"),
            QJsonObject{
                {QStringLiteral("name"), QStringLiteral("surface_control_events")},
                {QStringLiteral("arguments"),
                 QJsonObject{
                     {QStringLiteral("instance_id"), instanceId},
                     {QStringLiteral("epoch"), epoch},
                     {QStringLiteral("after_sequence"), QStringLiteral("0")},
                     {QStringLiteral("limit"), 10},
                 }},
            }),
        210);
    QVERIFY(eventsResp.has_value());
    const QJsonObject eventsData =
        eventsResp->value(QStringLiteral("result")).toObject().value(QStringLiteral("structuredContent")).toObject();
    QCOMPARE(eventsData.value(QStringLiteral("events")).toArray().size(), 1);

    // 5. surface_control_reset (admin=true)
    const auto resetResp = server.handleMessage(
        rpcRequest(
            15,
            QStringLiteral("tools/call"),
            QJsonObject{
                {QStringLiteral("name"), QStringLiteral("surface_control_reset")},
                {QStringLiteral("arguments"),
                 QJsonObject{
                     {QStringLiteral("expected"), expectedObj},
                     {QStringLiteral("expected_sequence"), QStringLiteral("1")},
                     {QStringLiteral("new_epoch"), QStringLiteral("epoch.after.reset")},
                 }},
            }),
        250);
    QVERIFY(resetResp.has_value());
    const QJsonObject resetRes = resetResp->value(QStringLiteral("result")).toObject();
    QCOMPARE(resetRes.value(QStringLiteral("isError")).toBool(), false);
    QCOMPARE(resetRes.value(QStringLiteral("structuredContent"))
                 .toObject()
                 .value(QStringLiteral("expected"))
                 .toObject()
                 .value(QStringLiteral("epoch"))
                 .toString(),
             QStringLiteral("epoch.after.reset"));
}

void TestConsoleWorkspaceHost::testMcpDefaultReadOnlyAndAdminGates()
{
    auto adapter = std::make_shared<MockSurfaceAdapter>();

    // Default config: allowWrite == false, allowAdmin == false, hardwareOutputPolicy == Observe.
    MCPServerConfig defaultCfg;
    QCOMPARE(defaultCfg.allowWrite, false);
    QCOMPARE(defaultCfg.allowAdmin, false);
    QCOMPARE(defaultCfg.hardwareOutputPolicy, HardwareOutputPolicy::Observe);
    QCOMPARE(defaultCfg.allowDisplayFeedback, false);

    defaultCfg.enableAgentSim = true;
    defaultCfg.enableOutputSim = true;

    auto roRes = MCPStdioServer::create(defaultCfg, adapter);
    QVERIFY(roRes.isOk());
    MCPStdioServer roServer = roRes.takeValue();
    initializeServer(roServer, 0);

    const QJsonObject expectedObj = roServer.session().expected().toJson();

    // Mutating surface_control_set_input rejected when allowWrite == false.
    const auto deniedInput = roServer.handleMessage(
        rpcRequest(
            20,
            QStringLiteral("tools/call"),
            QJsonObject{
                {QStringLiteral("name"), QStringLiteral("surface_control_set_input")},
                {QStringLiteral("arguments"),
                 QJsonObject{
                     {QStringLiteral("expected"), expectedObj},
                     {QStringLiteral("expected_sequence"), QStringLiteral("0")},
                     {QStringLiteral("control_id"), QStringLiteral("fader.1")},
                     {QStringLiteral("encoding"), QStringLiteral("scalar")},
                     {QStringLiteral("value"), 0.5},
                 }},
            }),
        10);
    QVERIFY(deniedInput.has_value());
    QCOMPARE(deniedInput->value(QStringLiteral("result")).toObject().value(QStringLiteral("isError")).toBool(), true);
    QCOMPARE(extractToolTextJson(*deniedInput).value(QStringLiteral("code")).toString(),
             QStringLiteral("permission_denied"));

    // Mutating plugin tool rejected when allowWrite == false.
    const auto deniedPlugin = roServer.handleMessage(
        rpcRequest(
            21,
            QStringLiteral("tools/call"),
            QJsonObject{
                {QStringLiteral("name"), QStringLiteral("surface_agent_primary")},
                {QStringLiteral("arguments"),
                 QJsonObject{{QStringLiteral("instance_id"), QStringLiteral("agent.default")},
                             {QStringLiteral("slot"), 1}}},
            }),
        20);
    QVERIFY(deniedPlugin.has_value());
    QCOMPARE(deniedPlugin->value(QStringLiteral("result")).toObject().value(QStringLiteral("isError")).toBool(), true);
    QCOMPARE(extractToolTextJson(*deniedPlugin).value(QStringLiteral("code")).toString(),
             QStringLiteral("permission_denied"));

    // Now test allowWrite = true, allowAdmin = false: set_input allowed, reset denied!
    MCPServerConfig writeNoAdminCfg;
    writeNoAdminCfg.allowWrite = true;
    writeNoAdminCfg.allowAdmin = false;
    auto wnaRes = MCPStdioServer::create(writeNoAdminCfg, adapter);
    QVERIFY(wnaRes.isOk());
    MCPStdioServer wnaServer = wnaRes.takeValue();
    initializeServer(wnaServer, 0);

    const auto resetDenied = wnaServer.handleMessage(
        rpcRequest(
            22,
            QStringLiteral("tools/call"),
            QJsonObject{
                {QStringLiteral("name"), QStringLiteral("surface_control_reset")},
                {QStringLiteral("arguments"),
                 QJsonObject{
                     {QStringLiteral("expected"), wnaServer.session().expected().toJson()},
                     {QStringLiteral("expected_sequence"), QStringLiteral("0")},
                 }},
            }),
        30);
    QVERIFY(resetDenied.has_value());
    QCOMPARE(resetDenied->value(QStringLiteral("result")).toObject().value(QStringLiteral("isError")).toBool(), true);
    QCOMPARE(extractToolTextJson(*resetDenied).value(QStringLiteral("code")).toString(),
             QStringLiteral("permission_denied"));
}

void TestConsoleWorkspaceHost::testMcpHardwareOriginUnconditionalDenialAndSafety()
{
    auto adapter = std::make_shared<MockSurfaceAdapter>();

    // Even if allowWrite and allowAdmin are forced true, Origin::Hardware MUST return
    // permission_denied for set_input, hold_input, release_input, and reset (Decision D35).
    MCPServerConfig hwCfg;
    hwCfg.origin = Origin::Hardware;
    hwCfg.allowWrite = true;
    hwCfg.allowAdmin = true;
    hwCfg.enableAgentSim = true; // Must NOT expose simulation plugins in Hardware mode.

    auto hwRes = MCPStdioServer::create(hwCfg, adapter);
    QVERIFY(hwRes.isOk());
    MCPStdioServer hwServer = hwRes.takeValue();
    initializeServer(hwServer, 0);

    // Simulation plugins must not be registered in Hardware mode.
    QVERIFY(!hwServer.registry().has_value());
    QCOMPARE(hwServer.toolDescriptors().size(), 7);

    const QJsonObject expectedObj = hwServer.session().expected().toJson();

    const QStringList forbiddenTools = {
        QStringLiteral("surface_control_set_input"),
        QStringLiteral("surface_control_hold_input"),
        QStringLiteral("surface_control_release_input"),
        QStringLiteral("surface_control_reset"),
    };

    int reqId = 100;
    for (const QString& tool : forbiddenTools)
    {
        QJsonObject args{
            {QStringLiteral("expected"), expectedObj},
            {QStringLiteral("expected_sequence"), QStringLiteral("0")},
        };
        if (tool != QLatin1String("surface_control_reset"))
        {
            args.insert(QStringLiteral("control_id"), QStringLiteral("button.play"));
        }
        if (tool == QLatin1String("surface_control_set_input"))
        {
            args.insert(QStringLiteral("encoding"), QStringLiteral("boolean"));
            args.insert(QStringLiteral("value"), true);
        }
        else if (tool == QLatin1String("surface_control_hold_input"))
        {
            args.insert(QStringLiteral("encoding"), QStringLiteral("boolean"));
            args.insert(QStringLiteral("value"), true);
            args.insert(QStringLiteral("hold_ms"), 1000);
        }

        const auto resp = hwServer.handleMessage(
            rpcRequest(
                reqId++,
                QStringLiteral("tools/call"),
                QJsonObject{{QStringLiteral("name"), tool}, {QStringLiteral("arguments"), args}}),
            50);
        QVERIFY(resp.has_value());
        QCOMPARE(resp->value(QStringLiteral("result")).toObject().value(QStringLiteral("isError")).toBool(),
                 true);
        QCOMPARE(extractToolTextJson(*resp).value(QStringLiteral("code")).toString(),
                 QStringLiteral("permission_denied"));
    }

    // Hardware display feedback requires BOTH HardwareOutputPolicy::Write AND allowDisplayFeedback.
    QVERIFY(!hwServer.planHardwareDisplayFeedback(QStringLiteral("button.play"), true).has_value());

    MCPServerConfig displayCfg;
    displayCfg.origin = Origin::Hardware;
    displayCfg.hardwareOutputPolicy = HardwareOutputPolicy::Write;
    displayCfg.allowDisplayFeedback = true;
    auto dispRes = MCPStdioServer::create(displayCfg, adapter);
    QVERIFY(dispRes.isOk());
    MCPStdioServer dispServer = dispRes.takeValue();

    const auto safeLedBytes =
        dispServer.planHardwareDisplayFeedback(QStringLiteral("button.play"), true);
    QVERIFY(safeLedBytes.has_value());
    QCOMPARE(*safeLedBytes, makeBytes({0x90, 0x20, 0x7F}));

    // Defense-in-depth: even if an adapter tries to emit motor bytes, host blocks it!
    auto rogueAdapter = std::make_shared<MockSurfaceAdapter>(/*emitMotorBytesOnFeedback=*/true);
    auto rogueRes = MCPStdioServer::create(displayCfg, rogueAdapter);
    QVERIFY(rogueRes.isOk());
    QVERIFY(!rogueRes.value().planHardwareDisplayFeedback(QStringLiteral("button.play"), true).has_value());

    // Anti-masquerade: simulation-tagged DeviceInputEvent rejected on hardware ingestion path.
    QVERIFY(dispServer.session()
                .transitionHardware(QStringLiteral("hw.connected.1"), ControlLinkState::Connected, 10)
                .isOk());
    adapter->setMasqueradeSimulationOnHardware(true);
    const auto spoofed = dispServer.ingestHardwareMIDI(makeBytes({0xB0, 0x10, 0x40}), 20);
    QVERIFY(spoofed.isError());
    QCOMPARE(spoofed.error().effectiveCode(), QStringLiteral("simulation_masquerade_denied"));

    // Genuine hardware event accepted.
    adapter->setMasqueradeSimulationOnHardware(false);
    const auto genuine = dispServer.ingestHardwareMIDI(makeBytes({0xB0, 0x10, 0x40}), 30);
    QVERIFY(genuine.isOk());
    QVERIFY(genuine.value().has_value());
    QCOMPARE(genuine.value()->controlId, QStringLiteral("fader.1"));
}

void TestConsoleWorkspaceHost::testMcpSimulationPluginsDispatch()
{
    auto adapter = std::make_shared<MockSurfaceAdapter>();
    MCPServerConfig cfg;
    cfg.origin = Origin::Simulation;
    cfg.allowWrite = true;
    cfg.enableAgentSim = true;
    cfg.enableRobotSim = true;
    cfg.enableChassisSim = true;
    cfg.enableOutputSim = true;

    auto srvRes = MCPStdioServer::create(cfg, adapter);
    QVERIFY(srvRes.isOk());
    MCPStdioServer server = srvRes.takeValue();
    initializeServer(server, 0);

    // tools/list must include surface_control_* AND agent/robot/chassis/output plugin tools.
    const auto listResp = server.handleMessage(rpcRequest(1, QStringLiteral("tools/list")), 10);
    QVERIFY(listResp.has_value());
    const QJsonArray tools = listResp->value(QStringLiteral("result")).toObject().value(QStringLiteral("tools")).toArray();
    QSet<QString> names;
    for (const auto& t : tools)
    {
        names.insert(t.toObject().value(QStringLiteral("name")).toString());
    }

    QVERIFY(names.contains(QStringLiteral("surface_control_describe")));
    QVERIFY(names.contains(QStringLiteral("surface_agent_snapshot")));
    QVERIFY(names.contains(QStringLiteral("surface_agent_primary")));
    QVERIFY(names.contains(QStringLiteral("surface_robot_snapshot")));
    QVERIFY(names.contains(QStringLiteral("surface_chassis_snapshot")));
    QVERIFY(names.contains(QStringLiteral("surface_output_snapshot")));
    QVERIFY(names.contains(QStringLiteral("surface_output_enable")));
    QVERIFY(names.contains(QStringLiteral("surface_output_disable")));
    QVERIFY(names.contains(QStringLiteral("surface_capabilities")));
    QVERIFY(names.contains(QStringLiteral("surface_events")));

    // Call surface_capabilities
    const auto capsResp = server.handleMessage(
        rpcRequest(2, QStringLiteral("tools/call"), QJsonObject{{QStringLiteral("name"), QStringLiteral("surface_capabilities")}}),
        100);
    QVERIFY(capsResp.has_value());
    QCOMPARE(capsResp->value(QStringLiteral("result"))
                 .toObject()
                 .value(QStringLiteral("structuredContent"))
                 .toObject()
                 .value(QStringLiteral("instances"))
                 .toArray()
                 .size(),
             4);

    // Call agent primary action on slot 1
    const auto agentResp = server.handleMessage(
        rpcRequest(
            3,
            QStringLiteral("tools/call"),
            QJsonObject{
                {QStringLiteral("name"), QStringLiteral("surface_agent_primary")},
                {QStringLiteral("arguments"),
                 QJsonObject{{QStringLiteral("instance_id"), QStringLiteral("agent.default")},
                             {QStringLiteral("slot"), 1}}},
            }),
        200);
    QVERIFY(agentResp.has_value());
    QCOMPARE(agentResp->value(QStringLiteral("result")).toObject().value(QStringLiteral("isError")).toBool(), false);
    const QJsonArray slotsArr = agentResp->value(QStringLiteral("result"))
                                    .toObject()
                                    .value(QStringLiteral("structuredContent"))
                                    .toObject()
                                    .value(QStringLiteral("slots"))
                                    .toArray();
    QCOMPARE(slotsArr.size(), 8);
    QCOMPARE(slotsArr.first().toObject().value(QStringLiteral("state")).toString(), QStringLiteral("running"));

    // Call robot snapshot
    const auto robotResp = server.handleMessage(
        rpcRequest(
            4,
            QStringLiteral("tools/call"),
            QJsonObject{
                {QStringLiteral("name"), QStringLiteral("surface_robot_snapshot")},
                {QStringLiteral("arguments"),
                 QJsonObject{{QStringLiteral("instance_id"), QStringLiteral("robot.reference")}}},
            }),
        300);
    QVERIFY(robotResp.has_value());
    QCOMPARE(robotResp->value(QStringLiteral("result")).toObject().value(QStringLiteral("isError")).toBool(), false);
    QVERIFY(robotResp->value(QStringLiteral("result"))
                .toObject()
                .value(QStringLiteral("structuredContent"))
                .toObject()
                .contains(QStringLiteral("metadata")));

    // Call chassis snapshot
    const auto chassisResp = server.handleMessage(
        rpcRequest(
            5,
            QStringLiteral("tools/call"),
            QJsonObject{
                {QStringLiteral("name"), QStringLiteral("surface_chassis_snapshot")},
                {QStringLiteral("arguments"),
                 QJsonObject{{QStringLiteral("instance_id"), QStringLiteral("chassis.reference")}}},
            }),
        400);
    QVERIFY(chassisResp.has_value());
    QCOMPARE(chassisResp->value(QStringLiteral("result")).toObject().value(QStringLiteral("isError")).toBool(), false);

    // Call output snapshot & disable
    const auto outputResp = server.handleMessage(
        rpcRequest(
            6,
            QStringLiteral("tools/call"),
            QJsonObject{
                {QStringLiteral("name"), QStringLiteral("surface_output_snapshot")},
                {QStringLiteral("arguments"),
                 QJsonObject{{QStringLiteral("instance_id"), QStringLiteral("output.parameters")}}},
            }),
        500);
    QVERIFY(outputResp.has_value());
    QCOMPARE(outputResp->value(QStringLiteral("result")).toObject().value(QStringLiteral("isError")).toBool(), false);
    QCOMPARE(outputResp->value(QStringLiteral("result"))
                 .toObject()
                 .value(QStringLiteral("structuredContent"))
                 .toObject()
                 .value(QStringLiteral("started"))
                 .toBool(),
             true);
}

namespace
{

std::FILE* openTempFile()
{
#if defined(_MSC_VER)
    std::FILE* f = nullptr;
    if (tmpfile_s(&f) != 0)
    {
        return nullptr;
    }
    return f;
#else
    return std::tmpfile();
#endif
}

} // namespace

void TestConsoleWorkspaceHost::testMcpStdioLoopRoundTrip()
{
    auto adapter = std::make_shared<MockSurfaceAdapter>();
    MCPServerConfig cfg;
    auto srvRes = MCPStdioServer::create(cfg, adapter);
    QVERIFY(srvRes.isOk());
    MCPStdioServer server = srvRes.takeValue();

    std::FILE* in = openTempFile();
    std::FILE* out = openTempFile();
    QVERIFY(in != nullptr && out != nullptr);

    const QByteArray inputLines =
        "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{\"protocolVersion\":\"2025-11-25\"}}\n"
        "{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}\n"
        "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"ping\"}\n"
        "not-json\n";
    std::fwrite(inputLines.constData(), 1, static_cast<std::size_t>(inputLines.size()), in);
    std::rewind(in);

    QCOMPARE(server.runStdioLoop(in, out), 0);
    std::rewind(out);

    QList<QJsonObject> responses;
    char buf[4096];
    while (std::fgets(buf, static_cast<int>(sizeof(buf)), out) != nullptr)
    {
        const QJsonDocument doc = QJsonDocument::fromJson(QByteArray(buf).trimmed());
        QVERIFY(doc.isObject());
        responses.append(doc.object());
    }
    std::fclose(in);
    std::fclose(out);

    // 3 responses (initialize, ping, parse error); notification emits no line.
    QCOMPARE(responses.size(), 3);
    QCOMPARE(responses[0].value(QStringLiteral("id")).toInt(), 1);
    QCOMPARE(responses[1].value(QStringLiteral("id")).toInt(), 2);
    QCOMPARE(responses[2].value(QStringLiteral("error")).toObject().value(QStringLiteral("code")).toInt(),
             MCPStdioServer::kErrorParseError);
}

void TestConsoleWorkspaceHost::testReviewCliCleanMotorAndForeignCaptures()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    // 1. Clean capture (input + safe LED note on output, no motor bytes).
    const QString cleanPath = tempDir.filePath(QStringLiteral("clean.jsonl"));
    {
        CaptureWriter writer;
        CaptureHeader header;
        header.device = QStringLiteral("mock.surface");
        header.sessionId = QStringLiteral("sess-clean");
        header.startedAtIso = QStringLiteral("2026-12-10T00:00:00Z");
        header.mode = QStringLiteral("observe");
        header.endpointNames = {QStringLiteral("Mock Surface In")};
        QVERIFY(writer.open(cleanPath, header));
        QVERIFY(writer.appendMessage(QStringLiteral("in"), makeBytes({0xB0, 0x10, 0x40}), 100));
        QVERIFY(writer.appendMessage(QStringLiteral("out"), makeBytes({0x90, 0x20, 0x7F}), 120));
        writer.close();
    }

    QString outText;
    QString errText;
    ReviewOptions cleanOpts;
    cleanOpts.capturePath = cleanPath;
    cleanOpts.expectedDevice = QStringLiteral("mock.surface");
    cleanOpts.requireComplete = true;
    cleanOpts.jsonOutput = true;

    QCOMPARE(ReviewCLI::run(cleanOpts, outText, errText), 0);
    QVERIFY(errText.isEmpty());
    const QJsonObject cleanJson = QJsonDocument::fromJson(outText.toUtf8()).object();
    QCOMPARE(cleanJson.value(QStringLiteral("valid")).toBool(), true);
    QCOMPARE(cleanJson.value(QStringLiteral("complete")).toBool(), true);
    QCOMPARE(cleanJson.value(QStringLiteral("motorOutputCount")).toInt(), 0);

    // 2. Foreign device mismatch fails with exit code 1.
    ReviewOptions foreignOpts = cleanOpts;
    foreignOpts.expectedDevice = QStringLiteral("other.device");
    QCOMPARE(ReviewCLI::run(foreignOpts, outText, errText), 1);
    const QJsonObject foreignJson = QJsonDocument::fromJson(outText.toUtf8()).object();
    QCOMPARE(foreignJson.value(QStringLiteral("foreignDeviceDetected")).toBool(), true);
    QVERIFY(!errText.isEmpty());

    // 3. Unauthorized motor output (Pitch Bend 0xE0) fails by default (allowMotorOutput = false).
    const QString motorPath = tempDir.filePath(QStringLiteral("motor.jsonl"));
    {
        CaptureWriter writer;
        CaptureHeader header;
        header.device = QStringLiteral("mock.surface");
        header.sessionId = QStringLiteral("sess-motor");
        header.startedAtIso = QStringLiteral("2026-12-10T00:00:00Z");
        header.mode = QStringLiteral("write");
        QVERIFY(writer.open(motorPath, header));
        QVERIFY(writer.appendMessage(QStringLiteral("out"), makeBytes({0xE0, 0x00, 0x40}), 100));
        writer.close();
    }

    ReviewOptions motorOpts;
    motorOpts.capturePath = motorPath;
    motorOpts.expectedDevice = QStringLiteral("mock.surface");
    motorOpts.jsonOutput = true;
    QCOMPARE(motorOpts.allowMotorOutput, false);
    QCOMPARE(ReviewCLI::run(motorOpts, outText, errText), 1);
    const QJsonObject motorJson = QJsonDocument::fromJson(outText.toUtf8()).object();
    QCOMPARE(motorJson.value(QStringLiteral("unauthorizedMotorOutputDetected")).toBool(), true);
    QCOMPARE(motorJson.value(QStringLiteral("motorPitchBendCount")).toInt(), 1);

    // Explicitly allowing motor output passes audit.
    motorOpts.allowMotorOutput = true;
    QCOMPARE(ReviewCLI::run(motorOpts, outText, errText), 0);

    // Missing file returns exit code 2.
    ReviewOptions missingOpts;
    missingOpts.capturePath = tempDir.filePath(QStringLiteral("does-not-exist.jsonl"));
    QCOMPARE(ReviewCLI::run(missingOpts, outText, errText), 2);
}

void TestConsoleWorkspaceHost::testMonitorCliListProbeShowRecordAndSession()
{
    auto adapter = std::make_shared<MockSurfaceAdapter>();
    LoopbackVirtualTransport transport(/*registerDefaultPair=*/false);

    MIDIEndpointInfo inEp;
    inEp.id = QStringLiteral("virt-mock-in");
    inEp.name = QStringLiteral("Mock Surface Port 1");
    inEp.manufacturer = QStringLiteral("AstroTest");
    inEp.model = QStringLiteral("Mock");
    inEp.direction = MIDIDirection::Input;
    transport.registerEndpoint(inEp);

    MIDIEndpointInfo otherEp;
    otherEp.id = QStringLiteral("virt-other-in");
    otherEp.name = QStringLiteral("Unrelated Keyboard");
    otherEp.manufacturer = QStringLiteral("OtherCorp");
    otherEp.direction = MIDIDirection::Input;
    transport.registerEndpoint(otherEp);

    MIDIEndpointInfo astroMockEp;
    astroMockEp.id = QStringLiteral("12345|astro.m1.fakeuuid00000000000000.9999.faderport");
    astroMockEp.name = QStringLiteral("Astro FaderPort v2");
    astroMockEp.direction = MIDIDirection::Input;
    astroMockEp.isMock = true;
    astroMockEp.mockDeviceId = QStringLiteral("faderport");
    astroMockEp.mockInstance = QStringLiteral("00112233445566778899aabbccddeeff");
    astroMockEp.mockPid = 9999;
    transport.registerEndpoint(astroMockEp);

    MonitorCLI monitor(adapter, &transport);

    // 1. list (--json) — read-only, never opens ports or sends MIDI, exposes mock metadata.
    QString outText;
    QString errText;
    QCOMPARE(monitor.run({QStringLiteral("list"), QStringLiteral("--json")}, outText, errText), 0);
    const QJsonObject listJson = QJsonDocument::fromJson(outText.toUtf8()).object();
    QCOMPARE(listJson.value(QStringLiteral("count")).toInt(), 3);
    const QJsonArray listEndpoints = listJson.value(QStringLiteral("endpoints")).toArray();
    QCOMPARE(listEndpoints.size(), 3);
    bool sawNonMock = false;
    bool sawAstroMock = false;
    for (const QJsonValue& itemVal : listEndpoints)
    {
        const QJsonObject item = itemVal.toObject();
        QVERIFY(item.contains(QStringLiteral("isMock")));
        if (item.value(QStringLiteral("id")).toString() == astroMockEp.id)
        {
            sawAstroMock = true;
            QCOMPARE(item.value(QStringLiteral("isMock")).toBool(), true);
            QCOMPARE(item.value(QStringLiteral("mockDeviceId")).toString(), QStringLiteral("faderport"));
            QCOMPARE(item.value(QStringLiteral("mockInstance")).toString(), astroMockEp.mockInstance);
            QCOMPARE(item.value(QStringLiteral("mockPid")).toInteger(), qint64{9999});
        }
        else
        {
            sawNonMock = true;
            QCOMPARE(item.value(QStringLiteral("isMock")).toBool(), false);
            QVERIFY(!item.contains(QStringLiteral("mockDeviceId")));
            QVERIFY(!item.contains(QStringLiteral("mockInstance")));
            QVERIFY(!item.contains(QStringLiteral("mockPid")));
        }
    }
    QVERIFY(sawNonMock);
    QVERIFY(sawAstroMock);
    QVERIFY(!transport.isInputOpen());
    QVERIFY(!transport.isOutputOpen());
    QVERIFY(transport.sentMessages().empty());

    // 2. probe: strict hardware match returns 1 on virtual-only loopback; --include-virtual matches Mock Surface only.
    QCOMPARE(monitor.run({QStringLiteral("probe"), QStringLiteral("--json")}, outText, errText), 1);
    QCOMPARE(
        monitor.run(
            {QStringLiteral("probe"), QStringLiteral("--include-virtual"), QStringLiteral("--json")},
            outText,
            errText),
        0);
    const QJsonObject probeJson = QJsonDocument::fromJson(outText.toUtf8()).object();
    QCOMPARE(probeJson.value(QStringLiteral("matchedCount")).toInt(), 1);
    QCOMPARE(probeJson.value(QStringLiteral("endpoints")).toArray().first().toObject().value(QStringLiteral("id")).toString(),
             QStringLiteral("virt-mock-in"));

    // 3. show
    QCOMPARE(monitor.run({QStringLiteral("show")}, outText, errText), 0);
    const QJsonObject showJson = QJsonDocument::fromJson(outText.toUtf8()).object();
    QCOMPARE(showJson.value(QStringLiteral("id")).toString(), QStringLiteral("mock.surface"));
    QCOMPARE(showJson.value(QStringLiteral("displayName")).toString(), QStringLiteral("Mock Control Surface"));
    QVERIFY(showJson.contains(QStringLiteral("controlProfile")));
    QVERIFY(showJson.contains(QStringLiteral("workspaceProfile")));

    // 4. record over loopback -> verify with ReviewCLI (zero bytes transmitted!)
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString capPath = tempDir.filePath(QStringLiteral("recorded.jsonl"));
    QString recErr;
    MIDIEndpointInfo published = inEp;
    published.id = QStringLiteral("astro-published");
    published.isMock = true;
    transport.registerEndpoint(published);
    QVERIFY(!monitor.beginRecord(capPath, published.id, QStringLiteral("observe"), true, &recErr));
    QVERIFY(!transport.isInputOpen());
    QVERIFY(monitor.beginRecord(capPath, QStringLiteral("virt-mock-in"), QStringLiteral("observe"), true, &recErr));
    QVERIFY(monitor.isRecording());
    QVERIFY(transport.isInputOpen());
    QVERIFY(!transport.isOutputOpen());

    QVERIFY(transport.injectInput(makeBytes({0xB0, 0x10, 0x20}), 100));
    QVERIFY(transport.injectInput(makeBytes({0xB0, 0x10, 0x60}), 200));

    QCOMPARE(monitor.stopRecord(), qint64{2});
    QVERIFY(!monitor.isRecording());
    QVERIFY(transport.sentMessages().empty());

    ReviewOptions reviewOpts;
    reviewOpts.capturePath = capPath;
    reviewOpts.expectedDevice = QStringLiteral("mock.surface");
    reviewOpts.requireComplete = true;
    QCOMPARE(ReviewCLI::run(reviewOpts, outText, errText), 0);

    // 5. Interactive JSON session (simulation + write)
    {
        std::FILE* in = openTempFile();
        std::FILE* out = openTempFile();
        QVERIFY(in != nullptr && out != nullptr);

        const QByteArray cmds =
            "{\"command\":\"ping\"}\n"
            "{\"command\":\"describe\"}\n"
            "{\"command\":\"set_input\",\"control_id\":\"fader.1\",\"value\":0.42}\n"
            "{\"command\":\"state\"}\n"
            "{\"command\":\"events\"}\n"
            "{\"command\":\"quit\"}\n";
        std::fwrite(cmds.constData(), 1, static_cast<std::size_t>(cmds.size()), in);
        std::rewind(in);

        QCOMPARE(monitor.runSession(in, out, Origin::Simulation, true), 0);
        std::rewind(out);

        QList<QJsonObject> replies;
        char buf[4096];
        while (std::fgets(buf, static_cast<int>(sizeof(buf)), out) != nullptr)
        {
            const QJsonDocument doc = QJsonDocument::fromJson(QByteArray(buf).trimmed());
            QVERIFY(doc.isObject());
            replies.append(doc.object());
        }
        std::fclose(in);
        std::fclose(out);

        QCOMPARE(replies.size(), 6);
        QCOMPARE(replies[0].value(QStringLiteral("pong")).toBool(), true);
        QCOMPARE(replies[1].value(QStringLiteral("ok")).toBool(), true);
        QCOMPARE(replies[2].value(QStringLiteral("ok")).toBool(), true);
        QCOMPARE(replies[3]
                     .value(QStringLiteral("result"))
                     .toObject()
                     .value(QStringLiteral("inputs"))
                     .toObject()
                     .value(QStringLiteral("fader.1"))
                     .toDouble(),
                 0.42);
        QCOMPARE(replies[4]
                     .value(QStringLiteral("result"))
                     .toObject()
                     .value(QStringLiteral("events"))
                     .toArray()
                     .size(),
                 1);
        QCOMPARE(replies[5].value(QStringLiteral("command")).toString(), QStringLiteral("quit"));
    }

    // 6. Interactive JSON session in Hardware mode strictly denies set_input even if allowWrite=true
    {
        std::FILE* in = openTempFile();
        std::FILE* out = openTempFile();
        QVERIFY(in != nullptr && out != nullptr);

        const QByteArray cmds =
            "{\"command\":\"set_input\",\"control_id\":\"fader.1\",\"value\":0.5}\n"
            "{\"command\":\"quit\"}\n";
        std::fwrite(cmds.constData(), 1, static_cast<std::size_t>(cmds.size()), in);
        std::rewind(in);

        QCOMPARE(monitor.runSession(in, out, Origin::Hardware, true), 0);
        std::rewind(out);

        char buf[4096];
        QVERIFY(std::fgets(buf, static_cast<int>(sizeof(buf)), out) != nullptr);
        const QJsonObject firstReply = QJsonDocument::fromJson(QByteArray(buf).trimmed()).object();
        QCOMPARE(firstReply.value(QStringLiteral("ok")).toBool(), false);
        QCOMPARE(firstReply.value(QStringLiteral("error")).toString(), QStringLiteral("permission_denied"));

        std::fclose(in);
        std::fclose(out);
    }
}

QTEST_MAIN(TestConsoleWorkspaceHost)
#include "test_console_workspace_host.moc"
