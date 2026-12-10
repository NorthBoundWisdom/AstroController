#include "AstroController/SurfacePlugins/BusinessPlugins.h"
#include "AstroController/SurfacePlugins/ParameterContracts.h"
#include "AstroController/SurfacePlugins/SurfaceControlSession.h"
#include "AstroController/SurfacePlugins/SurfaceControlTools.h"

#include <QJsonDocument>
#include <QtTest/QtTest>

#include <cmath>
#include <limits>
#include <memory>

using namespace astro::plugins;

namespace
{

ControlProfile makeSimulationProfile()
{
    ControlDescriptor fader;
    fader.id = QStringLiteral("fader.1");
    fader.inputKind = ControlInputKind::Absolute;
    fader.encoding = ControlEncoding::Scalar;
    fader.range = ControlValueRange{0.0, 1.0, std::nullopt};
    fader.feedbackKinds = {ControlFeedbackKind::Value};
    fader.acceptsInput = true;

    ControlDescriptor button;
    button.id = QStringLiteral("button.hold");
    button.inputKind = ControlInputKind::Button;
    button.encoding = ControlEncoding::Boolean;
    button.feedbackKinds = {ControlFeedbackKind::Indicator};
    button.hold = ControlHold{QJsonValue(false), 5000};
    button.acceptsInput = true;

    ControlDescriptor readonlyCtrl;
    readonlyCtrl.id = QStringLiteral("led.status");
    readonlyCtrl.inputKind = ControlInputKind::Button;
    readonlyCtrl.encoding = ControlEncoding::Boolean;
    readonlyCtrl.feedbackKinds = {ControlFeedbackKind::Indicator};
    readonlyCtrl.acceptsInput = false;

    ControlProfile profile;
    profile.id = QStringLiteral("sim.console");
    profile.version = QStringLiteral("1.0");
    profile.controls = {fader, button, readonlyCtrl};
    profile.capabilities = {
        QStringLiteral("simulation"),
        QStringLiteral("controls.input_declared"),
        QStringLiteral("input.absolute"),
        QStringLiteral("input.button"),
        QStringLiteral("input.hold"),
        QStringLiteral("feedback.value"),
        QStringLiteral("feedback.indicator"),
        QStringLiteral("feedback.unsequenced"),
        QStringLiteral("input.independent_sequence"),
        QStringLiteral("events.writer_id"),
        QStringLiteral("writes.independent_limits"),
    };
    return profile;
}

ControlProfile makeHardwareProfile()
{
    ControlDescriptor fader;
    fader.id = QStringLiteral("fader.1");
    fader.inputKind = ControlInputKind::Absolute;
    fader.encoding = ControlEncoding::Scalar;
    fader.range = ControlValueRange{0.0, 1.0, std::nullopt};
    fader.feedbackKinds = {ControlFeedbackKind::Value};
    fader.acceptsInput = false;

    ControlDescriptor button;
    button.id = QStringLiteral("button.1");
    button.inputKind = ControlInputKind::Button;
    button.encoding = ControlEncoding::Boolean;
    button.feedbackKinds = {ControlFeedbackKind::Indicator};
    button.acceptsInput = false;

    ControlProfile profile;
    profile.id = QStringLiteral("hw.console");
    profile.version = QStringLiteral("1.0");
    profile.controls = {fader, button};
    profile.capabilities = {
        QStringLiteral("hardware"),
        QStringLiteral("controls.input_declared"),
        QStringLiteral("input.absolute"),
        QStringLiteral("input.button"),
        QStringLiteral("feedback.value"),
        QStringLiteral("feedback.indicator"),
        QStringLiteral("feedback.unsequenced"),
        QStringLiteral("input.independent_sequence"),
    };
    return profile;
}

SurfaceControlSession makeSimSession(
    ClockMode clockMode = ClockMode::Stepped,
    int capacity = 1024,
    ControlWriteLimits limits = ControlWriteLimits{1000, 3, 5, 2, 2})
{
    SurfaceControlSessionConfig cfg;
    cfg.instanceId = QStringLiteral("console.sim.1");
    cfg.epoch = QStringLiteral("epoch.1");
    cfg.origin = Origin::Simulation;
    cfg.clockMode = clockMode;
    cfg.profile = makeSimulationProfile();
    cfg.eventCapacity = capacity;
    cfg.actualThrottleMs = 250;
    cfg.maxCatchUpMs = 2000;
    cfg.writeLimits = limits;
    auto created = SurfaceControlSession::create(cfg);
    Q_ASSERT(created.isOk());
    return created.takeValue();
}

SurfaceControlSession makeHwSession()
{
    SurfaceControlSessionConfig cfg;
    cfg.instanceId = QStringLiteral("console.hw.1");
    cfg.epoch = QStringLiteral("hw.epoch.1");
    cfg.origin = Origin::Hardware;
    cfg.clockMode = ClockMode::Realtime;
    cfg.profile = makeHardwareProfile();
    cfg.eventCapacity = 1024;
    auto created = SurfaceControlSession::create(cfg);
    Q_ASSERT(created.isOk());
    return created.takeValue();
}

} // namespace

class TestSurfacePlugins : public QObject
{
    Q_OBJECT

private slots:
    void testD3ParameterClamping();
    void testParameterContractsJsonDeterminism();
    void testD4AgentSevenStatesAndEightSlots();
    void testD5AgentApprovalPolicies();
    void testD11D13MotionSafetyGateFloat32ExactnessAndRecovery();
    void testD13MotionSafetyGateDoubleChannel();
    void testD14D24SessionCasHoldsJournalAndBudgets();
    void testD15RealtimeAdvanceCatchUpFaultAndAdminReset();
    void testD35HardwareOriginRemoteDenial();
    void testMcpSevenToolSchemasAndDispatch();
    void testRobotChassisAndRemoteRegistry();
};

void TestSurfacePlugins::testD3ParameterClamping()
{
    // Zero-anchored grid including non-grid endpoints [0.3, 1.7] with step 0.5.
    // Valid points: 0.3 (min endpoint), 0.5, 1.0, 1.5, 1.7 (max endpoint).
    ParameterDefinition stepped;
    stepped.id = QStringLiteral("gain");
    stepped.name = QStringLiteral("Gain");
    stepped.minValue = 0.3;
    stepped.maxValue = 1.7;
    stepped.defaultValue = 1.0;
    stepped.kind = ParameterKind::Continuous;
    stepped.step = 0.5;
    QVERIFY(stepped.validate().isOk());

    // Below min clamps to min endpoint
    auto r1 = stepped.clampValue(-2.0);
    QVERIFY(r1.isOk());
    QCOMPARE(r1.value(), 0.3);

    // Above max clamps to max endpoint
    auto r2 = stepped.clampValue(9.0);
    QVERIFY(r2.isOk());
    QCOMPARE(r2.value(), 1.7);

    // Exact endpoints admitted
    QCOMPARE(stepped.clampValue(0.3).value(), 0.3);
    QCOMPARE(stepped.clampValue(1.7).value(), 1.7);

    // Tie broken toward lower candidate: 0.75 is halfway between 0.5 and 1.0 -> 0.5
    QCOMPARE(stepped.clampValue(0.75).value(), 0.5);
    // 1.25 is halfway between 1.0 and 1.5 -> 1.0
    QCOMPARE(stepped.clampValue(1.25).value(), 1.0);
    // 0.76 snaps to 1.0
    QCOMPARE(stepped.clampValue(0.76).value(), 1.0);

    // Negative zero-anchored tie: [-1.0, 1.0] step 0.5 -> -0.25 halfway between -0.5 and 0.0 -> -0.5
    ParameterDefinition bipolar;
    bipolar.id = QStringLiteral("pan");
    bipolar.name = QStringLiteral("Pan");
    bipolar.minValue = -1.0;
    bipolar.maxValue = 1.0;
    bipolar.defaultValue = 0.0;
    bipolar.step = 0.5;
    QCOMPARE(bipolar.clampValue(-0.25).value(), -0.5);
    QCOMPARE(bipolar.clampValue(0.25).value(), 0.0);

    // Toggle midpoint boundary: >= midpoint -> maxValue, < midpoint -> minValue
    ParameterDefinition toggle;
    toggle.id = QStringLiteral("mute");
    toggle.name = QStringLiteral("Mute");
    toggle.minValue = 2.0;
    toggle.maxValue = 10.0;
    toggle.defaultValue = 2.0;
    toggle.kind = ParameterKind::Toggle;
    QCOMPARE(toggle.midpoint(), 6.0);
    QCOMPARE(toggle.clampValue(5.9999).value(), 2.0);
    QCOMPARE(toggle.clampValue(6.0).value(), 10.0);
    QCOMPARE(toggle.clampValue(99.0).value(), 10.0);
    QCOMPARE(toggle.clampValue(-99.0).value(), 2.0);

    // Discrete without explicit step defaults to step = 1.0
    ParameterDefinition discrete;
    discrete.id = QStringLiteral("mode");
    discrete.name = QStringLiteral("Mode");
    discrete.minValue = 0.0;
    discrete.maxValue = 4.0;
    discrete.defaultValue = 0.0;
    discrete.kind = ParameterKind::Discrete;
    QCOMPARE(discrete.clampValue(1.5).value(), 1.0);
    QCOMPARE(discrete.clampValue(1.6).value(), 2.0);

    // Non-finite values MUST be rejected with InvalidParameter
    auto nanRes = stepped.clampValue(std::numeric_limits<double>::quiet_NaN());
    QVERIFY(nanRes.isError());
    QCOMPARE(nanRes.error().code, PluginErrorCode::InvalidParameter);

    auto infRes = stepped.clampValue(std::numeric_limits<double>::infinity());
    QVERIFY(infRes.isError());
    QCOMPARE(infRes.error().code, PluginErrorCode::InvalidParameter);

    auto negInfRes = stepped.clampValue(-std::numeric_limits<double>::infinity());
    QVERIFY(negInfRes.isError());
    QCOMPARE(negInfRes.error().code, PluginErrorCode::InvalidParameter);
}

void TestSurfacePlugins::testParameterContractsJsonDeterminism()
{
    ParameterDefinition def;
    def.id = QStringLiteral("synth.cutoff");
    def.name = QStringLiteral("Cutoff");
    def.group = QStringLiteral("Filter");
    def.unit = QStringLiteral("Hz");
    def.minValue = 20.0;
    def.maxValue = 20000.0;
    def.defaultValue = 1000.0;
    def.kind = ParameterKind::Continuous;
    def.writable = true;
    def.externallyProtected = false;
    def.step = 10.0;

    const QJsonObject json = def.toJson();
    const QByteArray bytes1 = canonicalJson(json);
    const QByteArray bytes2 = canonicalJson(def.toJson());
    QCOMPARE(bytes1, bytes2);

    auto roundTrip = ParameterDefinition::fromJson(json);
    QVERIFY(roundTrip.isOk());
    QCOMPARE(roundTrip.value(), def);

    IndicatorState ind{IndicatorSemantic::Attention, 0.6};
    auto indRound = IndicatorState::fromJson(ind.toJson());
    QVERIFY(indRound.isOk());
    QCOMPARE(indRound.value(), ind);

    PluginError err = PluginError::make(
        PluginErrorCode::PermissionDenied,
        QStringLiteral("permission_denied"),
        QStringLiteral("Denied"),
        QJsonObject{{QStringLiteral("origin"), QStringLiteral("hardware")}});
    auto errRound = PluginError::fromJson(err.toJson());
    QVERIFY(errRound.has_value());
    QCOMPARE(*errRound, err);
}

void TestSurfacePlugins::testD4AgentSevenStatesAndEightSlots()
{
    auto created = AgentPlugin::create();
    QVERIFY(created.isOk());
    AgentPlugin agent = created.takeValue();

    // Default 8 slots
    QCOMPARE(agent.agentSlots().size(), 8);
    QVERIFY(agent.slot(1).has_value());
    QVERIFY(agent.slot(8).has_value());
    QVERIFY(!agent.slot(0).has_value());
    QVERIFY(!agent.slot(9).has_value());

    // Start plugin
    QVERIFY(agent.handle(PluginInput::start(), 0.0).isOk());

    // Out-of-range slot returns IndexOutOfRange
    auto oobLow = agent.handle(
        PluginInput::invoke(ActionReference{QStringLiteral("agent"), QStringLiteral("agent.primary"), 0},
                            InputOrigin::Interface),
        1.0);
    QVERIFY(oobLow.isError());
    QCOMPARE(oobLow.error().code, PluginErrorCode::IndexOutOfRange);

    auto oobHigh = agent.handle(
        PluginInput::invoke(ActionReference{QStringLiteral("agent"), QStringLiteral("agent.primary"), 9},
                            InputOrigin::Interface),
        1.0);
    QVERIFY(oobHigh.isError());
    QCOMPARE(oobHigh.error().code, PluginErrorCode::IndexOutOfRange);

    // Regressing clock rejected atomically
    auto regress = agent.transitionSlot(1, AgentRunState::Running, -0.5);
    QVERIFY(regress.isError());
    QCOMPARE(regress.error().code, PluginErrorCode::InvalidTime);
    QCOMPARE(agent.slot(1)->state, AgentRunState::Idle);

    // Exercise all 7 states and verify names & semantics
    QCOMPARE(toQString(AgentRunState::Idle), QStringLiteral("idle"));
    QCOMPARE(toQString(AgentRunState::Running), QStringLiteral("running"));
    QCOMPARE(toQString(AgentRunState::WaitingApproval), QStringLiteral("waiting_approval"));
    QCOMPARE(toQString(AgentRunState::Paused), QStringLiteral("paused"));
    QCOMPARE(toQString(AgentRunState::Completed), QStringLiteral("completed"));
    QCOMPARE(toQString(AgentRunState::Failed), QStringLiteral("failed"));
    QCOMPARE(toQString(AgentRunState::Offline), QStringLiteral("offline"));

    QVERIFY(agent.transitionSlot(1, AgentRunState::Running, 1.0).isOk());
    QCOMPARE(agent.snapshot().indicators.value(QStringLiteral("agent.slot.1")).semantic,
             IndicatorSemantic::Active);

    QVERIFY(agent.transitionSlot(1, AgentRunState::WaitingApproval, 2.0).isOk());
    QCOMPARE(agent.snapshot().indicators.value(QStringLiteral("agent.slot.1")).semantic,
             IndicatorSemantic::Attention);

    QVERIFY(agent.transitionSlot(1, AgentRunState::Paused, 3.0).isOk());
    QCOMPARE(agent.snapshot().indicators.value(QStringLiteral("agent.slot.1")).semantic,
             IndicatorSemantic::Queued);

    QVERIFY(agent.transitionSlot(1, AgentRunState::Running, 4.0).isOk());
    QVERIFY(agent.transitionSlot(1, AgentRunState::Completed, 5.0).isOk());
    QCOMPARE(agent.snapshot().indicators.value(QStringLiteral("agent.slot.1")).semantic,
             IndicatorSemantic::Done);

    QVERIFY(agent.transitionSlot(1, AgentRunState::Failed, 6.0).isOk());
    QCOMPARE(agent.snapshot().indicators.value(QStringLiteral("agent.slot.1")).semantic,
             IndicatorSemantic::Fault);

    QVERIFY(agent.transitionSlot(1, AgentRunState::Offline, 7.0).isOk());
    QCOMPARE(agent.snapshot().indicators.value(QStringLiteral("agent.slot.1")).semantic,
             IndicatorSemantic::Stopped);
}

void TestSurfacePlugins::testD5AgentApprovalPolicies()
{
    auto ifaceAgentRes = AgentPlugin::create(8, AgentApprovalPolicy::InterfaceOnly, 0.0);
    QVERIFY(ifaceAgentRes.isOk());
    AgentPlugin ifaceAgent = ifaceAgentRes.takeValue();
    QVERIFY(ifaceAgent.handle(PluginInput::start(), 0.0).isOk());
    QVERIFY(ifaceAgent.transitionSlot(1, AgentRunState::Running, 1.0).isOk());
    QVERIFY(ifaceAgent.transitionSlot(1, AgentRunState::WaitingApproval, 2.0).isOk());

    // Remote and hardware approval MUST fail under InterfaceOnly
    auto remoteTry = ifaceAgent.handle(
        PluginInput::invoke(ActionReference{QStringLiteral("agent"), QStringLiteral("agent.primary"), 1},
                            InputOrigin::Remote),
        3.0);
    QVERIFY(remoteTry.isError());
    QCOMPARE(remoteTry.error().code, PluginErrorCode::PermissionDenied);

    auto hwTry = ifaceAgent.handle(
        PluginInput::invoke(ActionReference{QStringLiteral("agent"), QStringLiteral("agent.primary"), 1},
                            InputOrigin::Hardware),
        3.0);
    QVERIFY(hwTry.isError());
    QCOMPARE(hwTry.error().code, PluginErrorCode::PermissionDenied);

    // Interface approval succeeds
    auto uiTry = ifaceAgent.handle(
        PluginInput::invoke(ActionReference{QStringLiteral("agent"), QStringLiteral("agent.primary"), 1},
                            InputOrigin::Interface),
        3.0);
    QVERIFY(uiTry.isOk());
    QCOMPARE(ifaceAgent.slot(1)->state, AgentRunState::Running);

    // AnyOrigin allows Remote approval
    auto anyAgentRes = AgentPlugin::create(8, AgentApprovalPolicy::AnyOrigin, 0.0);
    QVERIFY(anyAgentRes.isOk());
    AgentPlugin anyAgent = anyAgentRes.takeValue();
    QVERIFY(anyAgent.handle(PluginInput::start(), 0.0).isOk());
    QVERIFY(anyAgent.transitionSlot(2, AgentRunState::Running, 1.0).isOk());
    QVERIFY(anyAgent.transitionSlot(2, AgentRunState::WaitingApproval, 2.0).isOk());
    auto anyRemote = anyAgent.handle(
        PluginInput::invoke(ActionReference{QStringLiteral("agent"), QStringLiteral("agent.primary"), 2},
                            InputOrigin::Remote),
        3.0);
    QVERIFY(anyRemote.isOk());
    QCOMPARE(anyAgent.slot(2)->state, AgentRunState::Running);
}

void TestSurfacePlugins::testD11D13MotionSafetyGateFloat32ExactnessAndRecovery()
{
    MotionLimit lim{QStringLiteral("axis.x"), -10.0, 10.0, 0.5, 2.0};
    auto gateRes = MotionSafetyGate::create({lim}, 0.3, MotionOutputPrecision::Float32);
    QVERIFY(gateRes.isOk());
    MotionSafetyGate gate = gateRes.takeValue();

    // Disconnected initially
    auto d0 = gate.evaluate({{QStringLiteral("axis.x"), 0.5}}, true, 0.0);
    QCOMPARE(d0.status, MotionGateStatus::Disconnected);

    gate.setConnected(true, 0.0);
    // Waiting heartbeat
    auto d1 = gate.evaluate({{QStringLiteral("axis.x"), 0.5}}, true, 0.1);
    QCOMPARE(d1.status, MotionGateStatus::WaitingHeartbeat);

    // Heartbeat received
    gate.receiveHeartbeat(0.1);
    // Off-on cycle: first disable
    auto d2 = gate.evaluate({{QStringLiteral("axis.x"), 0.5}}, false, 0.12);
    QCOMPARE(d2.status, MotionGateStatus::Disabled);

    // D13: 0.1 is NOT exact in IEEE-754 Float32 (double(float(0.1)) != 0.1) — NO epsilon relaxation!
    gate.receiveActual({ParameterSample{QStringLiteral("axis.x"), 0.1, 0.13}});
    auto dInexact = gate.evaluate({{QStringLiteral("axis.x"), 0.5}}, true, 0.15);
    QCOMPARE(dInexact.status, MotionGateStatus::InvalidActual);
    QCOMPARE(dInexact.parameterId, std::optional<QString>(QStringLiteral("axis.x")));
    QVERIFY(!gate.isArmed());

    // Supply fresh Float32-exact actual (0.25), but MUST still require off/on cycle to rearm!
    gate.receiveActual({ParameterSample{QStringLiteral("axis.x"), 0.25, 0.16}});
    auto dNeedRearm = gate.evaluate({{QStringLiteral("axis.x"), 0.5}}, true, 0.17);
    QCOMPARE(dNeedRearm.status, MotionGateStatus::WaitingRearm);
    QVERIFY(!gate.isArmed());

    // Off-on cycle
    auto dOff = gate.evaluate({{QStringLiteral("axis.x"), 0.5}}, false, 0.18);
    QCOMPARE(dOff.status, MotionGateStatus::Disabled);

    auto dReady = gate.evaluate({{QStringLiteral("axis.x"), 1.0}}, true, 0.20);
    QCOMPARE(dReady.status, MotionGateStatus::Ready);
    QVERIFY(gate.isArmed());
    QVERIFY(dReady.command.has_value());
    QVERIFY(dReady.command->enabled);
    // First ready frame holds exact actual baseline (zero movement on arming frame)
    QCOMPARE(dReady.command->values.value(QStringLiteral("axis.x")), 0.25);

    // Next cycle 0.1s later: maxVelocity * 0.1 = 0.2 -> moves from 0.25 to 0.45 (velocity limited)
    gate.receiveHeartbeat(0.30);
    gate.receiveActual({ParameterSample{QStringLiteral("axis.x"), 0.25, 0.30}});
    auto dMove = gate.evaluate({{QStringLiteral("axis.x"), 5.0}}, true, 0.30);
    QCOMPARE(dMove.status, MotionGateStatus::Ready);
    QVERIFY(dMove.limited);
    QVERIFY(dMove.command->values.value(QStringLiteral("axis.x")) <= 0.45);
    QVERIFY(dMove.command->values.value(QStringLiteral("axis.x")) > 0.25);

    // Inject NaN actual -> InvalidActual + revoke arming!
    gate.receiveActual({ParameterSample{
        QStringLiteral("axis.x"),
        std::numeric_limits<double>::quiet_NaN(),
        0.35,
    }});
    QVERIFY(!gate.isArmed());
    auto dNan = gate.evaluate({{QStringLiteral("axis.x"), 0.5}}, true, 0.36);
    QCOMPARE(dNan.status, MotionGateStatus::InvalidActual);
    QCOMPARE(dNan.parameterId, std::optional<QString>(QStringLiteral("axis.x")));

    // Fresh finite Float32-exact actual + off/on recovers
    gate.receiveHeartbeat(0.40);
    gate.receiveActual({ParameterSample{QStringLiteral("axis.x"), 0.5, 0.40}});
    QCOMPARE(gate.evaluate({{QStringLiteral("axis.x"), 0.5}}, true, 0.41).status,
             MotionGateStatus::WaitingRearm);
    QCOMPARE(gate.evaluate({{QStringLiteral("axis.x"), 0.5}}, false, 0.42).status,
             MotionGateStatus::Disabled);
    auto dRecovered = gate.evaluate({{QStringLiteral("axis.x"), 0.5}}, true, 0.43);
    QCOMPARE(dRecovered.status, MotionGateStatus::Ready);
    QCOMPARE(dRecovered.command->values.value(QStringLiteral("axis.x")), 0.5);

    // Heartbeat timeout expires after 0.3s
    auto dExpired = gate.evaluate({{QStringLiteral("axis.x"), 0.5}}, true, 0.75);
    QCOMPARE(dExpired.status, MotionGateStatus::HeartbeatExpired);
    QVERIFY(!gate.isArmed());
}

void TestSurfacePlugins::testD13MotionSafetyGateDoubleChannel()
{
    MotionLimit lim{QStringLiteral("axis.y"), -1.0, 1.0, 0.5, 2.0};
    auto gateRes = MotionSafetyGate::create({lim}, 0.3, MotionOutputPrecision::Double);
    QVERIFY(gateRes.isOk());
    MotionSafetyGate gate = gateRes.takeValue();

    gate.setConnected(true, 0.0);
    gate.receiveHeartbeat(0.05);
    // 0.1 is NOT exact in Float32, but Double channel MUST accept it cleanly!
    gate.receiveActual({ParameterSample{QStringLiteral("axis.y"), 0.1, 0.05}});
    QCOMPARE(gate.evaluate({{QStringLiteral("axis.y"), 0.1}}, false, 0.06).status,
             MotionGateStatus::Disabled);
    auto dReady = gate.evaluate({{QStringLiteral("axis.y"), 0.1}}, true, 0.07);
    QCOMPARE(dReady.status, MotionGateStatus::Ready);
    QCOMPARE(dReady.command->values.value(QStringLiteral("axis.y")), 0.1);
}

void TestSurfacePlugins::testD14D24SessionCasHoldsJournalAndBudgets()
{
    SurfaceControlSession session = makeSimSession(ClockMode::Stepped, 8, ControlWriteLimits{1000, 3, 2, 2, 1});
    QCOMPARE(session.contractVersion(), QStringLiteral("1.3"));
    QCOMPARE(session.origin(), Origin::Simulation);

    const SessionCallAuth writerA{true, false, QStringLiteral("writer.alpha")};
    QVERIFY(session.seedInputs({{QStringLiteral("fader.1"), 0.25}}, 0).isOk());

    // Expected value pin mismatch -> stale_value
    ControlInputRequest badPin;
    badPin.expected = session.expected();
    badPin.expectedInputSequence = QStringLiteral("0");
    badPin.expectedValue = 0.99;
    badPin.controlId = QStringLiteral("fader.1");
    badPin.encoding = QStringLiteral("scalar");
    badPin.value = 0.5;
    auto badPinRes = session.setInput(badPin, 100, writerA);
    QVERIFY(badPinRes.isError());
    QCOMPARE(badPinRes.error().domainCode, QStringLiteral("stale_value"));

    // Valid input with expected_input_sequence CAS + value pin
    ControlInputRequest req1;
    req1.expected = session.expected();
    req1.expectedInputSequence = QStringLiteral("0");
    req1.expectedValue = 0.25;
    req1.controlId = QStringLiteral("fader.1");
    req1.encoding = QStringLiteral("scalar");
    req1.value = 0.5;
    auto ev1 = session.setInput(req1, 100, writerA);
    QVERIFY(ev1.isOk());
    QCOMPARE(ev1.value().sequence, QStringLiteral("1"));
    QCOMPARE(ev1.value().inputSequence, std::optional<QString>(QStringLiteral("1")));
    QCOMPARE(ev1.value().writerId, std::optional<QString>(QStringLiteral("writer.alpha")));

    // Replay stale expected_input_sequence -> stale_input_sequence
    auto replay = session.setInput(req1, 120, writerA);
    QVERIFY(replay.isError());
    QCOMPARE(replay.error().domainCode, QStringLiteral("stale_input_sequence"));

    // Hold acquire (consumes 2nd Input budget in window [100..1100))
    ControlHoldRequest holdReq;
    holdReq.expected = session.expected();
    holdReq.expectedInputSequence = QStringLiteral("1");
    holdReq.controlId = QStringLiteral("button.hold");
    holdReq.encoding = QStringLiteral("boolean");
    holdReq.value = true;
    holdReq.holdDurationMs = 500;
    auto holdRes = session.holdInput(holdReq, 200, writerA);
    QVERIFY(holdRes.isOk());
    QCOMPARE(session.nextHoldDeadlineMs(), std::optional<qint64>(700));

    // Renew hold uses Renew budget (independent of Input budget)
    auto ren1 = session.renewHold(session.expected(), QStringLiteral("button.hold"), 500, 400, writerA);
    QVERIFY(ren1.isOk());
    QCOMPARE(ren1.value().expiresAtMs, 900);
    auto ren2 = session.renewHold(session.expected(), QStringLiteral("button.hold"), 500, 500, writerA);
    QVERIFY(ren2.isOk());
    // 3rd renew in same 1000ms window exceeds renewPerWindow=2 -> rate_limited
    auto ren3 = session.renewHold(session.expected(), QStringLiteral("button.hold"), 500, 600, writerA);
    QVERIFY(ren3.isError());
    QCOMPARE(ren3.error().domainCode, QStringLiteral("rate_limited"));

    // Snapshot fails closed when hold expired and unprocessed (deadline 1000 <= 1000)
    auto pendingSnap = session.snapshot(1000);
    QVERIFY(pendingSnap.isError());
    QCOMPARE(pendingSnap.error().domainCode, QStringLiteral("hold_expiry_pending"));

    // Expire due holds restores rest_value (false) with reason "hold_expired"
    auto expired = session.expireDueHolds(1000, QStringLiteral("writer.alpha"));
    QVERIFY(expired.isOk());
    QCOMPARE(expired.value().size(), 1);
    QCOMPARE(expired.value().first().reason, std::optional<QString>(QStringLiteral("hold_expired")));
    QCOMPARE(expired.value().first().value.toBool(), false);
    QVERIFY(!session.nextHoldDeadlineMs().has_value());

    // D14 Actual telemetry: first immediate, 4Hz (250ms) throttled, idle suppressed, last immediate
    auto a1 = session.recordActualTelemetry(QStringLiteral("fader.1"), 0.5, true, 1100, QStringLiteral("writer.alpha"));
    QVERIFY(a1.isOk() && a1.value().has_value()); // First -> immediate
    auto a2 = session.recordActualTelemetry(QStringLiteral("fader.1"), 0.55, true, 1200, QStringLiteral("writer.alpha"));
    QVERIFY(a2.isOk() && !a2.value().has_value()); // Within 250ms -> throttled
    auto a3 = session.recordActualTelemetry(QStringLiteral("fader.1"), 0.6, true, 1350, QStringLiteral("writer.alpha"));
    QVERIFY(a3.isOk() && a3.value().has_value()); // >= 250ms -> emitted
    auto aLast = session.recordActualTelemetry(QStringLiteral("fader.1"), 0.6, false, 1400, QStringLiteral("writer.alpha"));
    QVERIFY(aLast.isOk() && aLast.value().has_value()); // Stopping transition -> immediate last!
    auto aIdle = session.recordActualTelemetry(QStringLiteral("fader.1"), 0.6, false, 1700, QStringLiteral("writer.alpha"));
    QVERIFY(aIdle.isOk() && !aIdle.value().has_value()); // Idle unchanged -> suppressed
}

void TestSurfacePlugins::testD15RealtimeAdvanceCatchUpFaultAndAdminReset()
{
    // Realtime mode rejects advance
    SurfaceControlSession rtSession = makeSimSession(ClockMode::Realtime);
    auto rtAdv = rtSession.advance(100, QStringLiteral("writer.rt"));
    QVERIFY(rtAdv.isError());
    QCOMPARE(rtAdv.error().code, PluginErrorCode::Unsupported);
    QCOMPARE(rtAdv.error().domainCode, QStringLiteral("realtime_advance_rejected"));

    // Stepped mode: hold active, then catch-up gap > 2000ms faults, revokes holds, and freezes
    SurfaceControlSession stepped = makeSimSession(ClockMode::Stepped);
    const SessionCallAuth normalAuth{true, false, QStringLiteral("writer.a")};
    const SessionCallAuth adminAuth{true, true, QStringLiteral("writer.admin")};

    ControlHoldRequest holdReq;
    holdReq.expected = stepped.expected();
    holdReq.expectedSequence = QStringLiteral("0");
    holdReq.controlId = QStringLiteral("button.hold");
    holdReq.encoding = QStringLiteral("boolean");
    holdReq.value = true;
    holdReq.holdDurationMs = 5000;
    QVERIFY(stepped.holdInput(holdReq, 1000, normalAuth).isOk());
    QVERIFY(stepped.nextHoldDeadlineMs().has_value());

    // Advance by 2500ms (> 2000ms limit) -> faults/revokes/freezes
    auto stall = stepped.advance(3500, QStringLiteral("writer.a"));
    QVERIFY(stall.isError());
    QCOMPARE(stall.error().domainCode, QStringLiteral("host_clock_gap"));
    QVERIFY(stepped.isFaulted());
    QVERIFY(stepped.isFrozen());
    QCOMPARE(stepped.faultCode(), QStringLiteral("host_clock_gap"));
    QVERIFY(!stepped.nextHoldDeadlineMs().has_value()); // Holds revoked!

    // Frozen session rejects further writes
    ControlInputRequest afterFreeze;
    afterFreeze.expected = stepped.expected();
    afterFreeze.expectedSequence = QString::number(stepped.sequence());
    afterFreeze.controlId = QStringLiteral("fader.1");
    afterFreeze.encoding = QStringLiteral("scalar");
    afterFreeze.value = 0.5;
    auto frozenWrite = stepped.setInput(afterFreeze, 3600, normalAuth);
    QVERIFY(frozenWrite.isError());
    QCOMPARE(frozenWrite.error().domainCode, QStringLiteral("session_frozen"));

    // Reset without admin privilege (default allowAdmin = false) -> permission_denied
    auto resetNoAdmin = stepped.reset(
        stepped.expected(),
        QString::number(stepped.sequence()),
        QStringLiteral("epoch.2"),
        3700,
        normalAuth);
    QVERIFY(resetNoAdmin.isError());
    QCOMPARE(resetNoAdmin.error().code, PluginErrorCode::PermissionDenied);
    QCOMPARE(resetNoAdmin.error().domainCode, QStringLiteral("permission_denied"));

    // Reset WITH write + admin succeeds and clears fault/frozen state
    auto resetOk = stepped.reset(
        stepped.expected(),
        QString::number(stepped.sequence()),
        QStringLiteral("epoch.2"),
        3800,
        adminAuth);
    QVERIFY(resetOk.isOk());
    QVERIFY(!stepped.isFaulted());
    QVERIFY(!stepped.isFrozen());
    QCOMPARE(stepped.expected().epoch, QStringLiteral("epoch.2"));
    QCOMPARE(stepped.sequence(), std::uint64_t{0});
}

void TestSurfacePlugins::testD35HardwareOriginRemoteDenial()
{
    SurfaceControlSession hw = makeHwSession();
    QCOMPARE(hw.origin(), Origin::Hardware);
    QCOMPARE(hw.contractVersion(), QStringLiteral("1.4"));
    QCOMPARE(hw.linkState(), std::optional<ControlLinkState>(ControlLinkState::Disconnected));

    const SessionCallAuth adminAuth{true, true, {}};

    // Direct API: remote setInput, holdInput, renewHold, releaseInput, reset ALL return permission_denied
    ControlInputRequest inReq;
    inReq.expected = hw.expected();
    inReq.expectedSequence = QStringLiteral("0");
    inReq.controlId = QStringLiteral("fader.1");
    inReq.encoding = QStringLiteral("scalar");
    inReq.value = 0.5;
    auto r1 = hw.setInput(inReq, 100, adminAuth);
    QVERIFY(r1.isError());
    QCOMPARE(r1.error().code, PluginErrorCode::PermissionDenied);
    QCOMPARE(r1.error().domainCode, QStringLiteral("permission_denied"));

    ControlHoldRequest holdReq;
    holdReq.expected = hw.expected();
    holdReq.expectedSequence = QStringLiteral("0");
    holdReq.controlId = QStringLiteral("button.1");
    holdReq.encoding = QStringLiteral("boolean");
    holdReq.value = true;
    holdReq.holdDurationMs = 1000;
    auto r2 = hw.holdInput(holdReq, 100, adminAuth);
    QVERIFY(r2.isError());
    QCOMPARE(r2.error().domainCode, QStringLiteral("permission_denied"));

    auto r3 = hw.renewHold(hw.expected(), QStringLiteral("button.1"), 1000, 100, adminAuth);
    QVERIFY(r3.isError());
    QCOMPARE(r3.error().domainCode, QStringLiteral("permission_denied"));

    ControlReleaseRequest relReq;
    relReq.expected = hw.expected();
    relReq.expectedSequence = QStringLiteral("0");
    relReq.controlId = QStringLiteral("button.1");
    auto r4 = hw.releaseInput(relReq, 100, adminAuth);
    QVERIFY(r4.isError());
    QCOMPARE(r4.error().domainCode, QStringLiteral("permission_denied"));

    auto r5 = hw.reset(hw.expected(), QStringLiteral("0"), QStringLiteral("hw.epoch.2"), 100, adminAuth);
    QVERIFY(r5.isError());
    QCOMPARE(r5.error().domainCode, QStringLiteral("permission_denied"));

    // Also verify via MCP tool dispatch!
    auto dReset = SurfaceControlTools::dispatch(
        hw,
        QString::fromLatin1(SurfaceControlTools::kReset),
        QJsonObject{
            {QStringLiteral("expected"), hw.expected().toJson()},
            {QStringLiteral("expected_sequence"), QStringLiteral("0")},
        },
        100,
        adminAuth);
    QVERIFY(dReset.isError());
    QCOMPARE(dReset.error().domainCode, QStringLiteral("permission_denied"));

    // Trusted local hardware transition + observation works cleanly
    QVERIFY(hw.transitionHardware(QStringLiteral("hw.epoch.2"), ControlLinkState::Connected, 200).isOk());
    ControlHardwareObservation obs{hw.expected(), QStringLiteral("fader.1"), QStringLiteral("scalar"), 0.75};
    auto hwEv = hw.recordHardwareInput(obs, 250);
    QVERIFY(hwEv.isOk());
    QCOMPARE(hwEv.value().origin, InputOrigin::Hardware);
    QCOMPARE(hwEv.value().source, PluginSource::Hardware);
}

void TestSurfacePlugins::testMcpSevenToolSchemasAndDispatch()
{
    const auto tools = SurfaceControlTools::descriptors(Origin::Simulation);
    QCOMPARE(tools.size(), 7);

    QStringList names;
    for (const auto& t : tools)
    {
        names.append(t.name);
        QVERIFY(!t.inputSchema.isEmpty());
        QVERIFY(!t.outputSchema.isEmpty());
    }
    QVERIFY(names.contains(QStringLiteral("surface_control_describe")));
    QVERIFY(names.contains(QStringLiteral("surface_control_state")));
    QVERIFY(names.contains(QStringLiteral("surface_control_events")));
    QVERIFY(names.contains(QStringLiteral("surface_control_set_input")));
    QVERIFY(names.contains(QStringLiteral("surface_control_hold_input")));
    QVERIFY(names.contains(QStringLiteral("surface_control_release_input")));
    QVERIFY(names.contains(QStringLiteral("surface_control_reset")));

    SurfaceControlSession session = makeSimSession();
    const SessionCallAuth auth{true, false, QStringLiteral("mcp.client")};
    const SessionCallAuth adminAuth{true, true, QStringLiteral("mcp.admin")};

    // 1. describe
    auto desc = SurfaceControlTools::dispatch(session, QStringLiteral("surface_control_describe"), {}, 0, auth);
    QVERIFY(desc.isOk());
    QCOMPARE(desc.value().value(QStringLiteral("contract_version")).toString(), QStringLiteral("1.3"));

    // Extra field rejected by strict schema
    auto badDesc = SurfaceControlTools::dispatch(
        session,
        QStringLiteral("surface_control_describe"),
        QJsonObject{{QStringLiteral("unexpected"), true}},
        0,
        auth);
    QVERIFY(badDesc.isError());
    QCOMPARE(badDesc.error().domainCode, QStringLiteral("invalid_argument"));

    // 2. state
    auto st = SurfaceControlTools::dispatch(
        session,
        QStringLiteral("surface_control_state"),
        QJsonObject{{QStringLiteral("instance_id"), session.expected().instanceId}},
        10,
        auth);
    QVERIFY(st.isOk());
    QCOMPARE(st.value().value(QStringLiteral("latest_sequence")).toString(), QStringLiteral("0"));

    // 3. set_input (rejects both expected_sequence and expected_input_sequence together via oneOf)
    auto badOneOf = SurfaceControlTools::dispatch(
        session,
        QStringLiteral("surface_control_set_input"),
        QJsonObject{
            {QStringLiteral("expected"), session.expected().toJson()},
            {QStringLiteral("expected_sequence"), QStringLiteral("0")},
            {QStringLiteral("expected_input_sequence"), QStringLiteral("0")},
            {QStringLiteral("control_id"), QStringLiteral("fader.1")},
            {QStringLiteral("encoding"), QStringLiteral("scalar")},
            {QStringLiteral("value"), 0.5},
        },
        20,
        auth);
    QVERIFY(badOneOf.isError());
    QCOMPARE(badOneOf.error().domainCode, QStringLiteral("invalid_argument"));

    auto setOk = SurfaceControlTools::dispatch(
        session,
        QStringLiteral("surface_control_set_input"),
        QJsonObject{
            {QStringLiteral("expected"), session.expected().toJson()},
            {QStringLiteral("expected_input_sequence"), QStringLiteral("0")},
            {QStringLiteral("control_id"), QStringLiteral("fader.1")},
            {QStringLiteral("encoding"), QStringLiteral("scalar")},
            {QStringLiteral("value"), 0.5},
        },
        20,
        auth);
    QVERIFY(setOk.isOk());
    QCOMPARE(setOk.value().value(QStringLiteral("sequence")).toString(), QStringLiteral("1"));

    // 4. hold_input
    auto holdOk = SurfaceControlTools::dispatch(
        session,
        QStringLiteral("surface_control_hold_input"),
        QJsonObject{
            {QStringLiteral("expected"), session.expected().toJson()},
            {QStringLiteral("expected_input_sequence"), QStringLiteral("1")},
            {QStringLiteral("control_id"), QStringLiteral("button.hold")},
            {QStringLiteral("encoding"), QStringLiteral("boolean")},
            {QStringLiteral("value"), true},
            {QStringLiteral("hold_ms"), 2000},
        },
        30,
        auth);
    QVERIFY(holdOk.isOk());

    // 5. release_input
    auto relOk = SurfaceControlTools::dispatch(
        session,
        QStringLiteral("surface_control_release_input"),
        QJsonObject{
            {QStringLiteral("expected"), session.expected().toJson()},
            {QStringLiteral("expected_input_sequence"), QStringLiteral("2")},
            {QStringLiteral("control_id"), QStringLiteral("button.hold")},
        },
        40,
        auth);
    QVERIFY(relOk.isOk());
    QCOMPARE(relOk.value().value(QStringLiteral("value")).toBool(), false);

    // 6. events (fractional limit rejected by exact integer check D16)
    auto badLimit = SurfaceControlTools::dispatch(
        session,
        QStringLiteral("surface_control_events"),
        QJsonObject{
            {QStringLiteral("instance_id"), session.expected().instanceId},
            {QStringLiteral("epoch"), session.expected().epoch},
            {QStringLiteral("after_sequence"), QStringLiteral("0")},
            {QStringLiteral("limit"), 1.5},
        },
        50,
        auth);
    QVERIFY(badLimit.isError());

    auto evsOk = SurfaceControlTools::dispatch(
        session,
        QStringLiteral("surface_control_events"),
        QJsonObject{
            {QStringLiteral("instance_id"), session.expected().instanceId},
            {QStringLiteral("epoch"), session.expected().epoch},
            {QStringLiteral("after_sequence"), QStringLiteral("0")},
            {QStringLiteral("limit"), 10},
        },
        50,
        auth);
    QVERIFY(evsOk.isOk());
    QCOMPARE(evsOk.value().value(QStringLiteral("events")).toArray().size(), 3);

    // 7. reset
    auto resetOk = SurfaceControlTools::dispatch(
        session,
        QStringLiteral("surface_control_reset"),
        QJsonObject{
            {QStringLiteral("expected"), session.expected().toJson()},
            {QStringLiteral("expected_sequence"), QStringLiteral("3")},
            {QStringLiteral("new_epoch"), QStringLiteral("epoch.reset")},
        },
        60,
        adminAuth);
    QVERIFY(resetOk.isOk());
    QCOMPARE(resetOk.value().value(QStringLiteral("expected")).toObject().value(QStringLiteral("epoch")).toString(),
             QStringLiteral("epoch.reset"));
}

void TestSurfacePlugins::testRobotChassisAndRemoteRegistry()
{
    auto agentRes = AgentPlugin::create();
    auto robotRes = RobotPlugin::create(QStringLiteral("robot.reference"));
    auto chassisRes = ChassisPlugin::create(QStringLiteral("chassis.reference"));
    MotionLimit lim{QStringLiteral("param.a"), 0.0, 1.0, 0.2, 1.0};
    auto outputRes = ParameterOutputPlugin::create({lim});
    QVERIFY(agentRes.isOk() && robotRes.isOk() && chassisRes.isOk() && outputRes.isOk());

    auto agentPtr = std::make_shared<AgentPlugin>(agentRes.takeValue());
    auto robotPtr = std::make_shared<RobotPlugin>(robotRes.takeValue());
    auto chassisPtr = std::make_shared<ChassisPlugin>(chassisRes.takeValue());
    auto outputPtr = std::make_shared<ParameterOutputPlugin>(outputRes.takeValue());

    // Robot catch-up > 2s faults with host_clock_gap
    QVERIFY(robotPtr->handle(PluginInput::start(), 0.0).isOk());
    QVERIFY(robotPtr->handle(PluginInput::advance(), 3.0).isOk());
    QCOMPARE(robotPtr->simulator().snapshot().metadata.fault,
             std::optional<QString>(QStringLiteral("host_clock_gap")));
    QCOMPARE(robotPtr->snapshot().indicators.value(QStringLiteral("robot.state")).semantic,
             IndicatorSemantic::Fault);

    // Chassis start & drive integration
    QVERIFY(chassisPtr->handle(PluginInput::start(), 0.0).isOk());
    auto& csim = chassisPtr->simulator();
    QVERIFY(csim.initialize({0.0, 0.0, 0.0}, csim.control().generation()).isOk());
    auto grant = csim.acquire(csim.control().generation(), QStringLiteral("op"), 2.0, QStringLiteral("tok.1"));
    QVERIFY(grant.isOk());
    QVERIFY(csim.enable(DeviceCommandProof{grant.value().generation, grant.value().controlToken, 1}).isOk());
    QVERIFY(csim.drive(DeviceCommandProof{grant.value().generation, grant.value().controlToken, 2}, 0.5, 0.0, 1.0).isOk());
    QVERIFY(chassisPtr->handle(PluginInput::advance(), 0.5).isOk());
    QVERIFY(csim.snapshot().actual.has_value());
    QVERIFY(csim.snapshot().actual->poseMRad.at(0) > 0.0);

    // Static explicit registration in RemoteRegistry
    auto regRes = RemoteRegistry::create(QStringLiteral("reg.epoch.1"));
    QVERIFY(regRes.isOk());
    RemoteRegistry registry = regRes.takeValue();

    QVERIFY(registry
                .registerPlugins({
                    {QStringLiteral("agent.mock"), agentPtr},
                    {QStringLiteral("robot.reference"), robotPtr},
                    {QStringLiteral("chassis.reference"), chassisPtr},
                    {QStringLiteral("output.parameters"), outputPtr},
                })
                .isOk());

    // Duplicate instance ID rejected
    QVERIFY(registry.registerPlugin(QStringLiteral("agent.mock"), agentPtr).isError());

    // Capability discovery
    auto caps = registry.call(QStringLiteral("surface_capabilities"), {}, 1.0);
    QVERIFY(caps.isOk());
    QCOMPARE(caps.value().value(QStringLiteral("instances")).toArray().size(), 4);

    // Handle + journal event check
    QVERIFY(registry.handle(QStringLiteral("agent.mock"), PluginInput::start(), 1.0).isOk());
    auto evPage = registry.call(
        QStringLiteral("surface_events"),
        QJsonObject{
            {QStringLiteral("epoch"), QStringLiteral("reg.epoch.1")},
            {QStringLiteral("after"), QStringLiteral("0")},
            {QStringLiteral("limit"), 10},
        },
        1.0);
    QVERIFY(evPage.isOk());
    QCOMPARE(evPage.value().value(QStringLiteral("gap")).toBool(), false);
    QCOMPARE(evPage.value().value(QStringLiteral("events")).toArray().size(), 1);
}

QTEST_MAIN(TestSurfacePlugins)
#include "test_surface_plugins.moc"
