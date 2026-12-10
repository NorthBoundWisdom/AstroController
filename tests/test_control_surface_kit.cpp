#include <QtTest/QtTest>

#include "AstroController/ControlSurfaceKit/BindingContext.h"
#include "AstroController/ControlSurfaceKit/ConnectionState.h"
#include "AstroController/ControlSurfaceKit/DeviceContracts.h"
#include "AstroController/ControlSurfaceKit/FeedbackPlanning.h"

#include <limits>
#include <stdexcept>

using namespace astro::kit;

class TestControlSurfaceKit : public QObject
{
    Q_OBJECT

private slots:
    void testDeviceContractsSourceSeparationAndJson();
    void testDeviceValueTypesAndFiniteValidation();
    void testBindingContextOrderedFirstMatch();
    void testContextResourceIndexOrderOwnershipAndCopyIndependence();
    void testConnectionStateMonotonicGenerationAndRouteEquality();
    void testFeedbackPreflightPlanAndReceipts();
    void testFeedbackQueueCoalescingRateLimitAndCooldown();
    void testFeedbackRequestStateSuppressionPolicies();
    void testFeedbackRequestStateWithholdReleaseWithdrawCancelClear();
    void testFeedbackRequestStateStaleGenerationAndScopeRejection();
};

void TestControlSurfaceKit::testDeviceContractsSourceSeparationAndJson()
{
    EndpointProvenance simProv;
    simProv.endpointId = QStringLiteral("sim.in.0");
    simProv.deviceId = QStringLiteral("bcr2000.sim");
    simProv.connectionGeneration = 2;
    simProv.transportOrigin = EndpointTransportOrigin::LocalVirtual;

    DeviceInputEvent simEvent;
    simEvent.deviceId = QStringLiteral("bcr2000.sim");
    simEvent.controlId = QStringLiteral("enc.1");
    simEvent.source = DeviceSource::Simulation;
    simEvent.kind = InputKind::Encoder;
    simEvent.value = DeviceValue::fromDelta(1.0);
    simEvent.timestampMs = 1000;
    simEvent.sequence = 42;
    simEvent.provenance = simProv;

    QVERIFY(simEvent.isValid());
    QVERIFY(simEvent.isSimulation());
    QVERIFY(!simEvent.isHardware());

    EndpointProvenance hwProv;
    hwProv.endpointId = QStringLiteral("usb.in.1");
    hwProv.deviceId = QStringLiteral("faderport.hw");
    hwProv.connectionGeneration = 7;
    hwProv.transportOrigin = EndpointTransportOrigin::PhysicalUsb;

    DeviceInputEvent hwEvent = simEvent;
    hwEvent.deviceId = QStringLiteral("faderport.hw");
    hwEvent.controlId = QStringLiteral("fader.main");
    hwEvent.source = DeviceSource::Hardware;
    hwEvent.kind = InputKind::Fader;
    hwEvent.value = DeviceValue::fromNormalized(0.75);
    hwEvent.provenance = hwProv;

    QVERIFY(hwEvent.isValid());
    QVERIFY(hwEvent.isHardware());
    QVERIFY(!hwEvent.isSimulation());
    QVERIFY(simEvent != hwEvent);

    // JSON round-trip preserves exact source and all fields.
    const QJsonObject hwJson = hwEvent.toJson();
    QCOMPARE(hwJson.value(QStringLiteral("source")).toString(), QStringLiteral("hardware"));
    const auto parsedHw = DeviceInputEvent::fromJson(hwJson);
    QVERIFY(parsedHw.has_value());
    QCOMPARE(*parsedHw, hwEvent);

    const QJsonObject simJson = simEvent.toJson();
    QCOMPARE(simJson.value(QStringLiteral("source")).toString(), QStringLiteral("simulation"));
    const auto parsedSim = DeviceInputEvent::fromJson(simJson);
    QVERIFY(parsedSim.has_value());
    QCOMPARE(*parsedSim, simEvent);

    // Missing or bogus source must be rejected (never silently promoted to Hardware).
    QJsonObject missingSource = hwJson;
    missingSource.remove(QStringLiteral("source"));
    QVERIFY(!DeviceInputEvent::fromJson(missingSource).has_value());

    QJsonObject bogusSource = hwJson;
    bogusSource.insert(QStringLiteral("source"), QStringLiteral("remote_hw"));
    QVERIFY(!DeviceInputEvent::fromJson(bogusSource).has_value());

    // All InputKind & EffectDirection string conversions round-trip cleanly.
    const QVector<InputKind> kinds = {
        InputKind::Button, InputKind::Encoder, InputKind::Fader,
        InputKind::Touch,  InputKind::Jog,     InputKind::Switch,
    };
    for (const InputKind kind : kinds)
    {
        const auto parsed = inputKindFromString(inputKindToString(kind));
        QVERIFY(parsed.has_value());
        QCOMPARE(*parsed, kind);
    }

    const QVector<EffectDirection> directions = {
        EffectDirection::ToDevice,
        EffectDirection::FromDevice,
        EffectDirection::Internal,
    };
    for (const EffectDirection dir : directions)
    {
        const auto parsed = effectDirectionFromString(effectDirectionToString(dir));
        QVERIFY(parsed.has_value());
        QCOMPARE(*parsed, dir);
    }

    // Empty endpointId string in JSON is rejected; null represents unknown.
    QJsonObject emptyEndpointProv = hwProv.toJson();
    emptyEndpointProv.insert(QStringLiteral("endpointId"), QStringLiteral(""));
    QVERIFY(!EndpointProvenance::fromJson(emptyEndpointProv).has_value());

    EndpointProvenance unknownProv;
    QVERIFY(!unknownProv.isKnown());
    const auto parsedUnknown = EndpointProvenance::fromJson(unknownProv.toJson());
    QVERIFY(parsedUnknown.has_value());
    QCOMPARE(*parsedUnknown, unknownProv);
}

void TestControlSurfaceKit::testDeviceValueTypesAndFiniteValidation()
{
    const DeviceValue noneVal = DeviceValue::none();
    const DeviceValue normVal = DeviceValue::fromNormalized(0.5);
    const DeviceValue rawVal = DeviceValue::fromRaw(127);
    const DeviceValue boolVal = DeviceValue::fromBoolean(true);
    const DeviceValue deltaVal = DeviceValue::fromDelta(-2.5);
    const DeviceValue textVal = DeviceValue::fromText(QStringLiteral("VOL"));

    QVERIFY(noneVal.isNone());
    QCOMPARE(normVal.asNormalized(), std::optional<double>(0.5));
    QCOMPARE(rawVal.asRaw(), std::optional<qint64>(127));
    QCOMPARE(boolVal.asBoolean(), std::optional<bool>(true));
    QCOMPARE(deltaVal.asDelta(), std::optional<double>(-2.5));
    QCOMPARE(textVal.asText(), std::optional<QString>(QStringLiteral("VOL")));

    QVERIFY(!normVal.asRaw().has_value());
    QVERIFY(!rawVal.asNormalized().has_value());
    QVERIFY(!boolVal.asDelta().has_value());

    for (const DeviceValue& val : {noneVal, normVal, rawVal, boolVal, deltaVal, textVal})
    {
        QVERIFY(val.isFinite());
        const auto parsed = DeviceValue::fromJson(val.toJson());
        QVERIFY(parsed.has_value());
        QCOMPARE(*parsed, val);
    }

    const DeviceValue nanVal =
        DeviceValue::fromNormalized(std::numeric_limits<double>::quiet_NaN());
    const DeviceValue infVal = DeviceValue::fromDelta(std::numeric_limits<double>::infinity());
    const DeviceValue negInfVal =
        DeviceValue::fromNormalized(-std::numeric_limits<double>::infinity());

    QVERIFY(!nanVal.isFinite());
    QVERIFY(!infVal.isFinite());
    QVERIFY(!negInfVal.isFinite());
    QVERIFY(!nanVal.asNormalized().has_value());
    QVERIFY(!infVal.asDelta().has_value());

    DeviceInputEvent badEvent;
    badEvent.deviceId = QStringLiteral("dev");
    badEvent.controlId = QStringLiteral("fader.1");
    badEvent.value = nanVal;
    QVERIFY(!badEvent.isValid());

    // Non-finite values serialized to null in JSON cannot decode back as Normalized.
    QVERIFY(!DeviceValue::fromJson(nanVal.toJson()).has_value());
}

void TestControlSurfaceKit::testBindingContextOrderedFirstMatch()
{
    DeviceContext ctx;
    ctx.id = QStringLiteral("ctx.main");
    ctx.generation = QStringLiteral("gen.1");
    ctx.mappingRevision = QStringLiteral("rev.1");

    BindingContext bindings(ctx);

    // Invalid rule (empty controlId or targetId) is rejected.
    QVERIFY(!bindings.addRule(BindingRule{QStringLiteral("bad"), QString{}, QString{}, QString{},
                                          std::nullopt, QStringLiteral("t"), true}));
    QVERIFY(!bindings.addRule(BindingRule{QStringLiteral("bad2"), QStringLiteral("fader.1"),
                                          QString{}, QString{}, std::nullopt, QString{}, true}));

    // Disabled rule is skipped even if earlier.
    QVERIFY(bindings.addRule(BindingRule{
        QStringLiteral("r.disabled"),
        QStringLiteral("fader.1"),
        QStringLiteral("layerA"),
        QStringLiteral("mix"),
        InputKind::Fader,
        QStringLiteral("target.disabled"),
        false,
    }));

    // Specific layer + mode + kind rule.
    QVERIFY(bindings.addRule(BindingRule{
        QStringLiteral("r.specific"),
        QStringLiteral("fader.1"),
        QStringLiteral("layerA"),
        QStringLiteral("mix"),
        InputKind::Fader,
        QStringLiteral("target.layerA.mix"),
        true,
    }));

    // Duplicate specificity after r.specific: first match MUST win.
    QVERIFY(bindings.addRule(BindingRule{
        QStringLiteral("r.duplicate"),
        QStringLiteral("fader.1"),
        QStringLiteral("layerA"),
        QStringLiteral("mix"),
        InputKind::Fader,
        QStringLiteral("target.shadowed"),
        true,
    }));

    // Wildcard mode rule for layerA.
    QVERIFY(bindings.addRule(BindingRule{
        QStringLiteral("r.layerA.anyMode"),
        QStringLiteral("fader.1"),
        QStringLiteral("layerA"),
        QString{},
        std::nullopt,
        QStringLiteral("target.layerA.fallback"),
        true,
    }));

    // Global wildcard rule placed BEFORE a later specific rule on button.1 to prove strict order.
    QVERIFY(bindings.addRule(BindingRule{
        QStringLiteral("r.btn.global"),
        QStringLiteral("button.1"),
        QString{},
        QString{},
        std::nullopt,
        QStringLiteral("target.btn.global"),
        true,
    }));
    QVERIFY(bindings.addRule(BindingRule{
        QStringLiteral("r.btn.specific"),
        QStringLiteral("button.1"),
        QStringLiteral("layerB"),
        QStringLiteral("edit"),
        InputKind::Button,
        QStringLiteral("target.btn.specific"),
        true,
    }));

    QCOMPARE(bindings.resolveTarget(u"fader.1", u"layerA", u"mix", InputKind::Fader),
             std::optional<QString>(QStringLiteral("target.layerA.mix")));

    // Different mode falls through to wildcard mode rule.
    QCOMPARE(bindings.resolveTarget(u"fader.1", u"layerA", u"pan", InputKind::Fader),
             std::optional<QString>(QStringLiteral("target.layerA.fallback")));

    // Different inputKind skips kind-specific rule and hits kind-agnostic fallback.
    QCOMPARE(bindings.resolveTarget(u"fader.1", u"layerA", u"mix", InputKind::Touch),
             std::optional<QString>(QStringLiteral("target.layerA.fallback")));

    // Unmatched layer returns nullopt.
    QVERIFY(!bindings.resolveTarget(u"fader.1", u"layerB", u"mix", InputKind::Fader).has_value());

    // Strict ordered first-match: earlier wildcard beats later specific rule.
    QCOMPARE(bindings.resolveTarget(u"button.1", u"layerB", u"edit", InputKind::Button),
             std::optional<QString>(QStringLiteral("target.btn.global")));

    // resolveAll returns both in exact order.
    const QVector<BindingRule> allBtn =
        bindings.resolveAll(u"button.1", u"layerB", u"edit", InputKind::Button);
    QCOMPARE(allBtn.size(), 2);
    QCOMPARE(allBtn.at(0).ruleId, QStringLiteral("r.btn.global"));
    QCOMPARE(allBtn.at(1).ruleId, QStringLiteral("r.btn.specific"));

    // Removing the earlier wildcard exposes the later specific rule.
    QVERIFY(bindings.removeRule(u"r.btn.global"));
    QCOMPARE(bindings.resolveTarget(u"button.1", u"layerB", u"edit", InputKind::Button),
             std::optional<QString>(QStringLiteral("target.btn.specific")));

    // Rule JSON round-trip.
    const auto resolved = bindings.resolve(u"fader.1", u"layerA", u"mix", InputKind::Fader);
    QVERIFY(resolved.has_value());
    const auto parsedRule = BindingRule::fromJson(resolved->toJson());
    QVERIFY(parsedRule.has_value());
    QCOMPARE(*parsedRule, *resolved);
}

void TestControlSurfaceKit::testContextResourceIndexOrderOwnershipAndCopyIndependence()
{
    ContextResourceIndex index;
    QVERIFY(index.isEmpty());
    QVERIFY(!index.upsert(QString{}, QStringLiteral("ownerA"), QStringLiteral("scope1"), 1));

    QVERIFY(index.upsert(QStringLiteral("res.1"), QStringLiteral("ownerA"),
                         QStringLiteral("scope1"), 1));
    QVERIFY(index.upsert(QStringLiteral("res.2"), QStringLiteral("ownerB"),
                         QStringLiteral("scope1"), 1));
    QVERIFY(index.upsert(QStringLiteral("res.3"), QStringLiteral("ownerA"),
                         QStringLiteral("scope2"), 2));

    // Replacing existing resource updates metadata in place without moving it to the back.
    QVERIFY(index.upsert(QStringLiteral("res.1"), QStringLiteral("ownerC"),
                         QStringLiteral("scope2"), 2));
    QCOMPARE(index.orderedIds(), (QVector<QString>{QStringLiteral("res.1"), QStringLiteral("res.2"),
                                                   QStringLiteral("res.3")}));
    QCOMPARE(index.ownerOf(QStringLiteral("res.1")),
             std::optional<QString>(QStringLiteral("ownerC")));
    QCOMPARE(index.scopeOf(QStringLiteral("res.1")),
             std::optional<QString>(QStringLiteral("scope2")));

    // Value copy independence (iterator map must not alias original list).
    ContextResourceIndex copy = index;
    QVERIFY(copy.remove(QStringLiteral("res.2")));
    QVERIFY(index.contains(QStringLiteral("res.2")));
    QVERIFY(!copy.contains(QStringLiteral("res.2")));

    // Remove and reinsert appends to back.
    QVERIFY(index.remove(QStringLiteral("res.1")));
    QVERIFY(!index.remove(QStringLiteral("res.1")));
    QVERIFY(index.upsert(QStringLiteral("res.1"), QStringLiteral("ownerA"),
                         QStringLiteral("scope2"), 2));
    QCOMPARE(index.orderedIds(), (QVector<QString>{QStringLiteral("res.2"), QStringLiteral("res.3"),
                                                   QStringLiteral("res.1")}));

    // Ownership query returns deterministic order.
    QCOMPARE(index.resourcesByOwner(u"ownerA"),
             (QVector<QString>{QStringLiteral("res.3"), QStringLiteral("res.1")}));

    // Negative removeFirst is a safe no-op.
    QVERIFY(index.removeFirst(-5).isEmpty());
    QCOMPARE(index.count(), 3);

    // invalidateScope removes mismatching resources in registration order.
    const QVector<QString> revokedScope = index.invalidateScope(u"scope2");
    QCOMPARE(revokedScope, (QVector<QString>{QStringLiteral("res.2")}));
    QCOMPARE(index.orderedIds(),
             (QVector<QString>{QStringLiteral("res.3"), QStringLiteral("res.1")}));

    // removeByOwner removes all matching resources in order.
    const QVector<QString> removedOwner = index.removeByOwner(u"ownerA");
    QCOMPARE(removedOwner, (QVector<QString>{QStringLiteral("res.3"), QStringLiteral("res.1")}));
    QVERIFY(index.isEmpty());

    // invalidateGeneration test.
    index.upsert(QStringLiteral("g1"), QStringLiteral("o"), QStringLiteral("s"), 10);
    index.upsert(QStringLiteral("g2"), QStringLiteral("o"), QStringLiteral("s"), 11);
    index.upsert(QStringLiteral("g3"), QStringLiteral("o"), QStringLiteral("s"), 10);
    QCOMPARE(index.invalidateGeneration(11),
             (QVector<QString>{QStringLiteral("g1"), QStringLiteral("g3")}));
    QCOMPARE(index.orderedIds(), (QVector<QString>{QStringLiteral("g2")}));
}

void TestControlSurfaceKit::testConnectionStateMonotonicGenerationAndRouteEquality()
{
    ConnectionRoute routeA;
    routeA.inputEndpointId = QStringLiteral("midi.in.1");
    routeA.outputEndpointId = QStringLiteral("midi.out.1");
    routeA.provenance.endpointId = QStringLiteral("midi.out.1");
    routeA.provenance.deviceId = QStringLiteral("bcr2000");
    routeA.provenance.transportOrigin = EndpointTransportOrigin::PhysicalUsb;

    ConnectionRoute routeB = routeA;
    routeB.outputEndpointId = QStringLiteral("midi.out.2");

    QVERIFY(routeA.isSameRoute(routeA));
    QVERIFY(!routeA.isSameRoute(routeB));

    ConnectionState state;
    QCOMPARE(state.phase(), ConnectionPhase::Disconnected);
    QCOMPARE(state.generation(), quint64{0});

    // Disconnected -> Connecting (route changes + phase changes -> gen 1)
    const ConnectionTransition t1 = state.beginConnecting(routeA);
    QVERIFY(t1.routeChanged());
    QVERIFY(t1.phaseChanged());
    QVERIFY(t1.invalidatesScope());
    QVERIFY(t1.clearPending());
    QVERIFY(!t1.becameAvailable());
    QCOMPARE(t1.previousGeneration, quint64{0});
    QCOMPARE(t1.currentGeneration, quint64{1});

    // Connecting -> Connected on same route (phase changes -> gen 2, becameAvailable)
    const ConnectionTransition t2 = state.markConnected(routeA);
    QVERIFY(!t2.routeChanged());
    QVERIFY(t2.phaseChanged());
    QVERIFY(t2.invalidatesScope());
    QVERIFY(!t2.clearPending());
    QVERIFY(t2.becameAvailable());
    QCOMPARE(state.generation(), quint64{2});
    QVERIFY(state.isConnected());
    QVERIFY(state.isSameRoute(routeA));

    // Idempotent Connected on identical route keeps generation unchanged.
    const ConnectionTransition tRepeat = state.markConnected(routeA);
    QVERIFY(!tRepeat.routeChanged());
    QVERIFY(!tRepeat.phaseChanged());
    QVERIFY(!tRepeat.invalidatesScope());
    QVERIFY(!tRepeat.clearPending());
    QVERIFY(!tRepeat.becameAvailable());
    QCOMPARE(state.generation(), quint64{2});

    // Connected -> Connected on DIFFERENT route bumps generation and clears pending.
    const ConnectionTransition tSwap = state.markConnected(routeB);
    QVERIFY(tSwap.routeChanged());
    QVERIFY(!tSwap.phaseChanged());
    QVERIFY(tSwap.invalidatesScope());
    QVERIFY(tSwap.clearPending());
    QVERIFY(tSwap.becameAvailable());
    QCOMPARE(state.generation(), quint64{3});

    // Higher transportGeneration is adopted monotonically.
    ConnectionRoute routeHighGen = routeB;
    routeHighGen.transportGeneration = 10;
    const ConnectionTransition tHigh = state.markConnected(routeHighGen);
    QVERIFY(tHigh.routeChanged());
    QCOMPARE(state.generation(), quint64{10});

    // Lower transportGeneration MUST NOT regress generation (strictly monotonic).
    ConnectionRoute routeLowGen = routeB;
    routeLowGen.transportGeneration = 4;
    const ConnectionTransition tLow = state.markConnected(routeLowGen);
    QVERIFY(tLow.routeChanged());
    QCOMPARE(state.generation(), quint64{11});

    // Connected -> Faulted bumps generation and records faultReason.
    const ConnectionTransition tFault = state.markFaulted(QStringLiteral("usb_stall"));
    QVERIFY(!tFault.routeChanged());
    QVERIFY(tFault.phaseChanged());
    QVERIFY(tFault.clearPending());
    QVERIFY(state.isFaulted());
    QCOMPARE(state.faultReason(), QStringLiteral("usb_stall"));
    QCOMPARE(state.generation(), quint64{12});

    // Faulted -> Disconnected clears faultReason and bumps generation.
    const ConnectionTransition tDisc = state.markDisconnected();
    QVERIFY(tDisc.phaseChanged());
    QVERIFY(state.faultReason().isEmpty());
    QCOMPARE(state.generation(), quint64{13});

    // ConnectionRoute JSON round-trip.
    const auto parsedRoute = ConnectionRoute::fromJson(routeHighGen.toJson());
    QVERIFY(parsedRoute.has_value());
    QCOMPARE(*parsedRoute, routeHighGen);
}

void TestControlSurfaceKit::testFeedbackPreflightPlanAndReceipts()
{
    FeedbackCommand cmd;
    cmd.commandId = QStringLiteral("cmd.1");
    cmd.key =
        FeedbackKey{QStringLiteral("bcr2000"), QStringLiteral("enc.1"), QStringLiteral("ring")};
    cmd.value = DeviceValue::fromNormalized(0.6);
    cmd.direction = EffectDirection::ToDevice;
    cmd.source = DeviceSource::Hardware;
    cmd.generation = 5;
    cmd.scopeId = QStringLiteral("scope.A");
    cmd.coalescible = true;

    const FeedbackPreflight allowed = FeedbackPreflight::evaluate(cmd, 5, u"scope.A", true, true);
    QVERIFY(allowed.isAllowed());

    const FeedbackPlan plan{cmd, allowed, 1234};
    QVERIFY(plan.shouldSend());
    QVERIFY(plan.shouldEnqueue());

    const FeedbackPreflight staleGen = FeedbackPreflight::evaluate(cmd, 6, u"scope.A", true, true);
    QVERIFY(staleGen.isDropped());
    QCOMPARE(staleGen.reason, QStringLiteral("stale_generation"));

    const FeedbackPreflight staleScope =
        FeedbackPreflight::evaluate(cmd, 5, u"scope.B", true, true);
    QVERIFY(staleScope.isDropped());
    QCOMPARE(staleScope.reason, QStringLiteral("stale_scope"));

    const FeedbackPreflight denied =
        FeedbackPreflight::evaluate(cmd, 5, u"scope.A", true, false, u"motor_locked");
    QVERIFY(denied.isDenied());
    QCOMPARE(denied.reason, QStringLiteral("motor_locked"));

    const FeedbackPreflight deferred = FeedbackPreflight::evaluate(cmd, 5, u"scope.A", false, true);
    QVERIFY(deferred.isDeferred());
    QCOMPARE(deferred.reason, QStringLiteral("transport_unavailable"));

    FeedbackReceipt accepted;
    accepted.key = cmd.key;
    accepted.commandId = cmd.commandId;
    accepted.value = cmd.value;
    accepted.status = FeedbackReceiptStatus::Accepted;
    accepted.generation = 5;
    accepted.scopeId = QStringLiteral("scope.A");
    accepted.timestampMs = 1250;
    QVERIFY(accepted.isAccepted());
    QVERIFY(accepted.hasTransportAttempt());
    QVERIFY(accepted.matchesScope(5, u"scope.A"));
    QVERIFY(!accepted.matchesScope(6, u"scope.A"));

    FeedbackReceipt superseded = accepted;
    superseded.status = FeedbackReceiptStatus::Superseded;
    QVERIFY(!superseded.isAccepted());
    QVERIFY(!superseded.hasTransportAttempt());
}

void TestControlSurfaceKit::testFeedbackQueueCoalescingRateLimitAndCooldown()
{
    auto makeCmd = [](const QString& control, int rawVal) -> FeedbackCommand
    {
        FeedbackCommand cmd;
        cmd.commandId = QStringLiteral("%1#%2").arg(control).arg(rawVal);
        cmd.key = FeedbackKey{QStringLiteral("xtouch"), control, QStringLiteral("led")};
        cmd.value = DeviceValue::fromRaw(rawVal);
        return cmd;
    };

    // Invalid configs are rejected.
    QVERIFY(!FeedbackQueue::create(FeedbackQueueConfig::makeTokenBucket(0.0, 2, 0)).has_value());
    QVERIFY(!FeedbackQueue::create(FeedbackQueueConfig::makeTokenBucket(10.0, 0, 0)).has_value());
    QVERIFY(!FeedbackQueue::create(FeedbackQueueConfig::makeTokenBucket(10.0, 1'000'001, 0))
                 .has_value());
    QVERIFY(!FeedbackQueue::create(FeedbackQueueConfig::makeTokenBucket(10.0, 2, -1)).has_value());
    QVERIFY(!FeedbackQueue::create(FeedbackQueueConfig::makeTokenBucket(
                                       std::numeric_limits<double>::quiet_NaN(), 2, 0))
                 .has_value());

    bool threw = false;
    try
    {
        FeedbackQueue badQueue(FeedbackQueueConfig::makeTokenBucket(-5.0, 2, 0));
        Q_UNUSED(badQueue);
    }
    catch (const std::invalid_argument&)
    {
        threw = true;
    }
    QVERIFY(threw);

    // Per-key coalescing preserves FIFO order for distinct keys; cancel+reinsert appends.
    {
        FeedbackQueue unlimited(FeedbackQueueConfig::makeUnlimited());
        const FeedbackCommand a1 = makeCmd(QStringLiteral("a"), 1);
        const FeedbackCommand b1 = makeCmd(QStringLiteral("b"), 10);
        const FeedbackCommand a2 = makeCmd(QStringLiteral("a"), 2);

        QVERIFY(!unlimited.enqueue(a1).has_value());
        QVERIFY(!unlimited.enqueue(b1).has_value());
        const auto superseded = unlimited.enqueue(a2);
        QVERIFY(superseded.has_value());
        QCOMPARE(superseded->value, DeviceValue::fromRaw(1));

        QCOMPARE(unlimited.orderedKeys(), (QVector<FeedbackKey>{a1.key, b1.key}));
        const auto cancelled = unlimited.cancel(a1.key);
        QVERIFY(cancelled.has_value());
        QCOMPARE(cancelled->value, DeviceValue::fromRaw(2));

        const FeedbackCommand a3 = makeCmd(QStringLiteral("a"), 3);
        unlimited.enqueue(a3);
        const QVector<FeedbackCommand> drained = unlimited.drain(-42);
        QCOMPARE(drained.size(), 2);
        QCOMPARE(drained.at(0).value, DeviceValue::fromRaw(10));
        QCOMPARE(drained.at(1).value, DeviceValue::fromRaw(3));
        QVERIFY(unlimited.isEmpty());
    }

    // Token-bucket rate limiting: 2 tokens/sec, burst 2, cooldown 1000 ms.
    {
        FeedbackQueue queue(FeedbackQueueConfig::makeTokenBucket(2.0, 2, 1000));
        for (const QString& name : {QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("c"),
                                    QStringLiteral("d"), QStringLiteral("e")})
        {
            queue.enqueue(makeCmd(name, 1));
        }

        // Initial burst drains 2 at t = 1000 ms.
        QVector<FeedbackCommand> d1 = queue.drain(1000);
        QCOMPARE(d1.size(), 2);
        QCOMPARE(d1.at(0).key.controlId, QStringLiteral("a"));
        QCOMPARE(d1.at(1).key.controlId, QStringLiteral("b"));
        QCOMPARE(queue.availableTokens(), std::optional<double>(0.0));

        // +250 ms -> 0.5 tokens, cannot drain yet.
        QVERIFY(queue.drain(1250).isEmpty());
        QCOMPARE(queue.availableTokens(), std::optional<double>(0.5));

        // +250 ms (total 500 ms) -> 1.0 token, drains "c".
        QVector<FeedbackCommand> d2 = queue.drain(1500);
        QCOMPARE(d2.size(), 1);
        QCOMPARE(d2.at(0).key.controlId, QStringLiteral("c"));
        QCOMPARE(queue.availableTokens(), std::optional<double>(0.0));

        // Long jump saturates at burst = 2 and drains "d", "e".
        QVector<FeedbackCommand> d3 = queue.drain(100'000);
        QCOMPARE(d3.size(), 2);
        QCOMPARE(d3.at(0).key.controlId, QStringLiteral("d"));
        QCOMPARE(d3.at(1).key.controlId, QStringLiteral("e"));
        QCOMPARE(queue.availableTokens(), std::optional<double>(0.0));
    }

    // Backwards time resets positive balance to 0 and re-anchors refill.
    {
        FeedbackQueue queue(FeedbackQueueConfig::makeTokenBucket(2.0, 4, 1000));
        queue.enqueue(makeCmd(QStringLiteral("first"), 1));
        QCOMPARE(queue.drain(8000).size(), 1);
        QCOMPARE(queue.availableTokens(), std::optional<double>(3.0));

        queue.enqueue(makeCmd(QStringLiteral("second"), 2));
        QVERIFY(queue.drain(7000).isEmpty());
        QCOMPARE(queue.availableTokens(), std::optional<double>(0.0));
        QCOMPARE(queue.lastRefillMs(), std::optional<qint64>(7000));

        const QVector<FeedbackCommand> afterAnchor = queue.drain(7500);
        QCOMPARE(afterAnchor.size(), 1);
        QCOMPARE(afterAnchor.at(0).key.controlId, QStringLiteral("second"));
    }

    // Failure cooldown does not refund tokens, does not re-enqueue, and still refills during
    // cooldown.
    {
        FeedbackQueue queue(FeedbackQueueConfig::makeTokenBucket(2.0, 2, 1000));
        queue.enqueue(makeCmd(QStringLiteral("a"), 1));
        queue.enqueue(makeCmd(QStringLiteral("b"), 2));
        QCOMPARE(queue.drain(0).size(), 2);
        QVERIFY(queue.noteFailure(0));
        QCOMPARE(queue.availableTokens(), std::optional<double>(0.0));
        QVERIFY(queue.isEmpty());
        QVERIFY(queue.isInCooldown(500));

        queue.enqueue(makeCmd(QStringLiteral("c"), 3));
        QVERIFY(queue.drain(500).isEmpty());
        QCOMPARE(queue.availableTokens(), std::optional<double>(1.0));
        QCOMPARE(queue.retryAfterMs(), std::optional<qint64>(1000));

        // Cooldown expires at t = 1000 ms (tokens refilled to 2, drains "c" leaving 1).
        const QVector<FeedbackCommand> d = queue.drain(1000);
        QCOMPARE(d.size(), 1);
        QCOMPARE(d.at(0).key.controlId, QStringLiteral("c"));
        QCOMPARE(queue.availableTokens(), std::optional<double>(1.0));

        // Overflowing noteFailure is atomic and leaves retryAfterMs untouched.
        QVERIFY(!queue.noteFailure(std::numeric_limits<qint64>::max()));
        QCOMPARE(queue.retryAfterMs(), std::optional<qint64>(1000));

        // Clear restores burst and resets refill/cooldown state.
        queue.enqueue(makeCmd(QStringLiteral("d"), 4));
        const QVector<FeedbackKey> cleared = queue.clear();
        QCOMPARE(cleared.size(), 1);
        QCOMPARE(queue.availableTokens(), std::optional<double>(2.0));
        QVERIFY(!queue.lastRefillMs().has_value());
        QVERIFY(!queue.retryAfterMs().has_value());
    }

    // Copy independence.
    {
        FeedbackQueue original(FeedbackQueueConfig::makeTokenBucket(1.0, 2, 500));
        original.enqueue(makeCmd(QStringLiteral("x"), 10));
        FeedbackQueue copy = original;
        copy.enqueue(makeCmd(QStringLiteral("x"), 20));
        QCOMPARE(copy.drain(0).at(0).value, DeviceValue::fromRaw(20));
        QCOMPARE(original.peek(makeCmd(QStringLiteral("x"), 10).key)->value,
                 DeviceValue::fromRaw(10));
        QCOMPARE(original.availableTokens(), std::optional<double>(2.0));
    }
}

void TestControlSurfaceKit::testFeedbackRequestStateSuppressionPolicies()
{
    auto makeCmd = [](int rawVal) -> FeedbackCommand
    {
        FeedbackCommand cmd;
        cmd.commandId = QStringLiteral("cmd.%1").arg(rawVal);
        cmd.key =
            FeedbackKey{QStringLiteral("bcr2000"), QStringLiteral("enc.1"), QStringLiteral("ring")};
        cmd.value = DeviceValue::fromRaw(rawVal);
        cmd.generation = 3;
        cmd.scopeId = QStringLiteral("scope.1");
        return cmd;
    };

    auto makeReceipt = [](int rawVal, FeedbackReceiptStatus status) -> FeedbackReceipt
    {
        FeedbackReceipt r;
        r.key =
            FeedbackKey{QStringLiteral("bcr2000"), QStringLiteral("enc.1"), QStringLiteral("ring")};
        r.value = DeviceValue::fromRaw(rawVal);
        r.status = status;
        r.generation = 3;
        r.scopeId = QStringLiteral("scope.1");
        return r;
    };

    // 1. SuppressAfterProposal suppresses duplicate value immediately after propose().
    {
        FeedbackRequestState state(FeedbackSuppressionPolicy::SuppressAfterProposal,
                                   WithdrawnIntentPolicy::Discard, 3, QStringLiteral("scope.1"));
        const FeedbackCommand cmd10 = makeCmd(10);
        const FeedbackCommand cmd20 = makeCmd(20);

        QCOMPARE(state.propose(cmd10), std::optional<FeedbackCommand>(cmd10));
        QVERIFY(!state.propose(cmd10).has_value());
        QVERIFY(state.hasProposed(cmd10.key));
        QVERIFY(!state.hasAccepted(cmd10.key));

        // Different value passes and updates proposed cache.
        QCOMPARE(state.propose(cmd20), std::optional<FeedbackCommand>(cmd20));
        QVERIFY(!state.propose(cmd20).has_value());
    }

    // 2. SuppressAfterAcceptedReceipt keeps proposing until an Accepted receipt arrives.
    {
        FeedbackRequestState state(FeedbackSuppressionPolicy::SuppressAfterAcceptedReceipt,
                                   WithdrawnIntentPolicy::RetainLatest, 3,
                                   QStringLiteral("scope.1"));
        const FeedbackCommand cmd10 = makeCmd(10);
        const FeedbackCommand cmd20 = makeCmd(20);

        QCOMPARE(state.propose(cmd10), std::optional<FeedbackCommand>(cmd10));
        QCOMPARE(state.propose(cmd10), std::optional<FeedbackCommand>(cmd10));
        QVERIFY(!state.hasProposed(cmd10.key));

        // Rejected, TimedOut, and Superseded receipts NEVER suppress future proposals.
        QVERIFY(!state.recordReceipt(makeReceipt(10, FeedbackReceiptStatus::Rejected)));
        QVERIFY(!state.recordReceipt(makeReceipt(10, FeedbackReceiptStatus::TimedOut)));
        QVERIFY(!state.recordReceipt(makeReceipt(10, FeedbackReceiptStatus::Superseded)));
        QCOMPARE(state.propose(cmd10), std::optional<FeedbackCommand>(cmd10));

        // Accepted receipt suppresses identical value.
        QVERIFY(state.recordReceipt(makeReceipt(10, FeedbackReceiptStatus::Accepted)));
        QVERIFY(!state.propose(cmd10).has_value());

        // Changed value is proposed immediately.
        QCOMPARE(state.propose(cmd20), std::optional<FeedbackCommand>(cmd20));
    }

    // 3. ProposeEveryRequest never suppresses even after Accepted receipt.
    {
        FeedbackRequestState state(FeedbackSuppressionPolicy::ProposeEveryRequest,
                                   WithdrawnIntentPolicy::Discard, 3, QStringLiteral("scope.1"));
        const FeedbackCommand cmd10 = makeCmd(10);
        QCOMPARE(state.propose(cmd10), std::optional<FeedbackCommand>(cmd10));
        QVERIFY(state.recordReceipt(makeReceipt(10, FeedbackReceiptStatus::Accepted)));
        QCOMPARE(state.propose(cmd10), std::optional<FeedbackCommand>(cmd10));
    }
}

void TestControlSurfaceKit::testFeedbackRequestStateWithholdReleaseWithdrawCancelClear()
{
    auto makeCmd = [](const QString& control, int rawVal) -> FeedbackCommand
    {
        FeedbackCommand cmd;
        cmd.key = FeedbackKey{QStringLiteral("faderport"), control, QStringLiteral("motor")};
        cmd.value = DeviceValue::fromRaw(rawVal);
        cmd.generation = 1;
        cmd.scopeId = QStringLiteral("live");
        return cmd;
    };

    for (const WithdrawnIntentPolicy policy :
         {WithdrawnIntentPolicy::Discard, WithdrawnIntentPolicy::RetainLatest})
    {
        FeedbackRequestState state(FeedbackSuppressionPolicy::SuppressAfterProposal, policy, 1,
                                   QStringLiteral("live"));
        const FeedbackCommand oldA = makeCmd(QStringLiteral("f1"), 100);
        const FeedbackCommand wA1 = makeCmd(QStringLiteral("f1"), 200);
        const FeedbackCommand wB = makeCmd(QStringLiteral("f2"), 300);
        const FeedbackCommand wA2 = makeCmd(QStringLiteral("f1"), 400);

        QVERIFY(state.propose(oldA).has_value());
        FeedbackReceipt accepted;
        accepted.key = oldA.key;
        accepted.value = oldA.value;
        accepted.status = FeedbackReceiptStatus::Accepted;
        accepted.generation = 1;
        accepted.scopeId = QStringLiteral("live");
        QVERIFY(state.recordReceipt(accepted));

        // Withhold preserves order and keeps latest value without proposing/acknowledging.
        QVERIFY(state.withhold(wA1));
        QVERIFY(state.withhold(wB));
        QVERIFY(state.withhold(wA2));
        QCOMPARE(state.withheldKeys(), (QVector<FeedbackKey>{wA1.key, wB.key}));

        // Withdraw always clears proposed & accepted caches; discards or retains withheld per
        // policy.
        state.withdraw(wA1.key);
        QVERIFY(!state.hasProposed(wA1.key));
        QVERIFY(!state.hasAccepted(wA1.key));

        const auto releasedA = state.release(wA1.key);
        if (policy == WithdrawnIntentPolicy::RetainLatest)
        {
            QVERIFY(releasedA.has_value());
            QCOMPARE(releasedA->value, DeviceValue::fromRaw(400));
        }
        else
        {
            QVERIFY(!releasedA.has_value());
        }
        // Release itself never proposes or acknowledges.
        QVERIFY(!state.hasProposed(wA1.key));
        QVERIFY(!state.hasAccepted(wA1.key));

        // Cancel clears withheld + caches for f2.
        state.cancel(wB.key);
        QVERIFY(!state.hasWithheld(wB.key));
        QVERIFY(state.withheldKeys().isEmpty());
    }

    // Clear wipes everything; copy independence holds.
    FeedbackRequestState state(FeedbackSuppressionPolicy::SuppressAfterAcceptedReceipt,
                               WithdrawnIntentPolicy::RetainLatest, 1, QStringLiteral("live"));
    const FeedbackCommand c1 = makeCmd(QStringLiteral("f1"), 50);
    QVERIFY(state.withhold(c1));
    FeedbackReceipt r;
    r.key = c1.key;
    r.value = c1.value;
    r.status = FeedbackReceiptStatus::Accepted;
    r.generation = 1;
    r.scopeId = QStringLiteral("live");
    QVERIFY(state.recordReceipt(r));

    FeedbackRequestState copy = state;
    copy.clear();
    QVERIFY(!copy.hasAccepted(c1.key));
    QVERIFY(!copy.release(c1.key).has_value());
    QVERIFY(state.hasAccepted(c1.key));
    QCOMPARE(state.release(c1.key), std::optional<FeedbackCommand>(c1));
}

void TestControlSurfaceKit::testFeedbackRequestStateStaleGenerationAndScopeRejection()
{
    FeedbackRequestState state(FeedbackSuppressionPolicy::SuppressAfterAcceptedReceipt,
                               WithdrawnIntentPolicy::RetainLatest, 10, QStringLiteral("page.A"));

    FeedbackCommand currentCmd;
    currentCmd.key =
        FeedbackKey{QStringLiteral("bcr2000"), QStringLiteral("enc.2"), QStringLiteral("ring")};
    currentCmd.value = DeviceValue::fromNormalized(0.5);
    currentCmd.generation = 10;
    currentCmd.scopeId = QStringLiteral("page.A");

    FeedbackCommand staleGenCmd = currentCmd;
    staleGenCmd.generation = 9;

    FeedbackCommand staleScopeCmd = currentCmd;
    staleScopeCmd.scopeId = QStringLiteral("page.B");

    // Stale generation and stale scope are rejected across propose, withhold, and recordReceipt.
    QVERIFY(!state.propose(staleGenCmd).has_value());
    QVERIFY(!state.propose(staleScopeCmd).has_value());
    QVERIFY(!state.withhold(staleGenCmd));
    QVERIFY(!state.withhold(staleScopeCmd));

    FeedbackReceipt staleGenReceipt;
    staleGenReceipt.key = currentCmd.key;
    staleGenReceipt.value = currentCmd.value;
    staleGenReceipt.status = FeedbackReceiptStatus::Accepted;
    staleGenReceipt.generation = 9;
    staleGenReceipt.scopeId = QStringLiteral("page.A");
    QVERIFY(!state.recordReceipt(staleGenReceipt));

    FeedbackReceipt staleScopeReceipt = staleGenReceipt;
    staleScopeReceipt.generation = 10;
    staleScopeReceipt.scopeId = QStringLiteral("page.B");
    QVERIFY(!state.recordReceipt(staleScopeReceipt));

    // In-scope command & receipt succeed.
    QCOMPARE(state.propose(currentCmd), std::optional<FeedbackCommand>(currentCmd));
    QVERIFY(state.withhold(currentCmd));

    FeedbackReceipt okReceipt = staleGenReceipt;
    okReceipt.generation = 10;
    okReceipt.scopeId = QStringLiteral("page.A");
    QVERIFY(state.recordReceipt(okReceipt));
    QVERIFY(!state.propose(currentCmd).has_value());

    // Advancing generation or scope clears accepted cache and withheld intents (no stale replay).
    state.setActiveScope(11, QStringLiteral("page.A"));
    QVERIFY(!state.hasAccepted(currentCmd.key));
    QVERIFY(!state.hasWithheld(currentCmd.key));
    QVERIFY(!state.release(currentCmd.key).has_value());

    // Old generation command is now rejected.
    QVERIFY(!state.propose(currentCmd).has_value());

    // New generation command succeeds cleanly.
    FeedbackCommand nextGenCmd = currentCmd;
    nextGenCmd.generation = 11;
    QCOMPARE(state.propose(nextGenCmd), std::optional<FeedbackCommand>(nextGenCmd));
}

QTEST_MAIN(TestControlSurfaceKit)
#include "test_control_surface_kit.moc"
