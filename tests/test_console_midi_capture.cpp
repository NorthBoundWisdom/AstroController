#include "AstroController/ConsoleCapture/CaptureSession.h"
#include "AstroController/ConsoleCapture/MIDIFramer.h"
#include "AstroController/ConsoleMIDI/AutoConnection.h"
#include "AstroController/ConsoleMIDI/DeviceMatcher.h"
#include "AstroController/ConsoleMIDI/MIDITransport.h"
#include "AstroController/ConsoleMIDI/UniversalPackets.h"
#include "AstroController/ConsoleMIDI/VirtualMIDI.h"
#include <QProcess>
#include <QUuid>
#include "AstroController/ConsoleWorkspace/ConsoleWorkspace.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest/QtTest>

#include <atomic>
#include <cmath>
#include <thread>
#include <vector>

using namespace astro::midi;
using namespace astro::capture;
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

MIDIEndpointInfo makeHardwareEndpoint(
    const QString& id,
    const QString& name,
    const QString& manufacturer,
    const QString& model,
    MIDIDirection dir,
    bool offline = false)
{
    MIDIEndpointInfo ep;
    ep.id = id;
    ep.name = name;
    ep.manufacturer = manufacturer;
    ep.model = model;
    ep.direction = dir;
    ep.isVirtual = false;
    ep.isHardware = true;
    ep.isOffline = offline;
    return ep;
}

} // namespace

class TestConsoleMidiCapture : public QObject
{
    Q_OBJECT

private slots:
    void testUniversalPacketsChannelVoiceAndWordCounts();
    void testUniversalPacketsSysEx7ChunkingAndStreaming();
    void testUniversalPacketsSkipsOtherTypesAndCapsSysEx();
    void testLoopbackVirtualTransportSafeAndDeterministic();
    void testLoopbackVirtualTransportThreadSafety();
    void testPlatformTransportReadOnlySafety();
    void testMockConnectionPolicy();
    void testNativePublication_data();
    void testNativePublication();
    void testDeviceMatcherRules();
    void testAutoConnectionStabilityAndBackoff();
    void testMidiFramerChannelSystemRunningStatusAndSysEx();
    void testMidiFramerMalformedAndAbortedSysExRecovery();
    void testCaptureWriterReaderRoundTripAndCleanReview();
    void testCaptureReviewForeignDeviceAndMotorAudit();
    void testCaptureReviewContinuityAndMalformedLines();
    void testConsoleWorkspaceBindingsMacrosAnd64StepLimit();
    void testConsoleWorkspaceScenesUndoRedoAndStoreRoundTrip();
};

void TestConsoleMidiCapture::testUniversalPacketsChannelVoiceAndWordCounts()
{
    const uint32_t ccWord = UniversalPackets::encodeChannelVoice(0xB, 3, 70, 127, 2);
    QCOMPARE(ccWord, uint32_t{0x22B3467FU});

    const auto decoded = UniversalPackets::decodeChannelVoice(ccWord);
    QVERIFY(decoded.has_value());
    QCOMPARE(decoded->statusNibble, uint8_t{0xB});
    QCOMPARE(decoded->channel, uint8_t{3});
    QCOMPARE(decoded->data1, uint8_t{70});
    QCOMPARE(decoded->data2, uint8_t{127});

    QVERIFY(!UniversalPackets::decodeChannelVoice(0x30000000U).has_value());

    QCOMPARE(UniversalPackets::wordCountForMessageType(0x0), 1);
    QCOMPARE(UniversalPackets::wordCountForMessageType(0x1), 1);
    QCOMPARE(UniversalPackets::wordCountForMessageType(0x2), 1);
    QCOMPARE(UniversalPackets::wordCountForMessageType(0x3), 2);
    QCOMPARE(UniversalPackets::wordCountForMessageType(0x4), 2);
    QCOMPARE(UniversalPackets::wordCountForMessageType(0x5), 4);
    QCOMPARE(UniversalPackets::wordCountForMessageType(0xB), 3);
    QCOMPARE(UniversalPackets::wordCountForMessageType(0xC), 3);
    QCOMPARE(UniversalPackets::wordCountForMessageType(0xF), 4);
    QCOMPARE(UniversalPackets::wordCountForFirstWord(0x20900000U), 1);
    QCOMPARE(UniversalPackets::wordCountForFirstWord(0x30000000U), 2);
    QCOMPARE(UniversalPackets::wordCountForFirstWord(0xB0000000U), 3);
    QCOMPARE(UniversalPackets::wordCountForFirstWord(0x50000000U), 4);

    // Channel voice encodeMessage checks
    const auto wCc = UniversalPackets::encodeMessage(makeBytes({0xB3, 70, 127}));
    QVERIFY(wCc.has_value());
    QCOMPARE(*wCc, (std::vector<uint32_t>{0x20B3467FU}));

    const auto wPc = UniversalPackets::encodeMessage(makeBytes({0xC1, 5}));
    QVERIFY(wPc.has_value());
    QCOMPARE(*wPc, (std::vector<uint32_t>{0x20C10500U}));

    const auto wPb = UniversalPackets::encodeMessage(makeBytes({0xE0, 0x7F, 0x7F}));
    QVERIFY(wPb.has_value());
    QCOMPARE(*wPb, (std::vector<uint32_t>{0x20E07F7FU}));

    // Invalid inputs
    QVERIFY(!UniversalPackets::encodeMessage(QByteArray{}).has_value());
    QVERIFY(!UniversalPackets::encodeMessage(makeBytes({0x90, 1})).has_value());
    QVERIFY(!UniversalPackets::encodeMessage(makeBytes({0x90, 1, 2, 3})).has_value());
    QVERIFY(!UniversalPackets::encodeMessage(makeBytes({0x90, 0x80, 0})).has_value());
    QVERIFY(!UniversalPackets::encodeMessage(makeBytes({0xF8})).has_value());
    QVERIFY(!UniversalPackets::encodeMessage(makeBytes({0xF0, 1})).has_value());
    QVERIFY(!UniversalPackets::encodeMessage(makeBytes({0xF0, 0x80, 0xF7})).has_value());
}

void TestConsoleMidiCapture::testUniversalPacketsSysEx7ChunkingAndStreaming()
{
    // Empty SysEx
    const QByteArray emptySysEx = makeBytes({0xF0, 0xF7});
    const auto emptyWords = UniversalPackets::encodeSysEx7(emptySysEx);
    QVERIFY(emptyWords.has_value());
    QCOMPARE(*emptyWords, (std::vector<uint32_t>{0x30000000U, 0U}));
    QCOMPARE(UniversalPackets::decodeSysEx7(*emptyWords), std::optional<QByteArray>{emptySysEx});

    // Exact 6-byte payload (single Complete packet, form 0)
    const QByteArray sixByteSysEx = makeBytes({0xF0, 1, 2, 3, 4, 5, 6, 0xF7});
    const auto sixWords = UniversalPackets::encodeSysEx7(sixByteSysEx);
    QVERIFY(sixWords.has_value());
    QCOMPARE(*sixWords, (std::vector<uint32_t>{0x30060102U, 0x03040506U}));
    QCOMPARE(UniversalPackets::decodeSysEx7(*sixWords), std::optional<QByteArray>{sixByteSysEx});

    // Multi-chunk LCD SysEx (21 payload bytes -> 4 packets: 6 + 6 + 6 + 3 = 8 words)
    QByteArray lcd = makeBytes({0xF0, 0x00, 0x20, 0x32, 0x41, 0x4C, 0x00, 0x03});
    lcd.append("Upper  Lower  ");
    lcd.append(static_cast<char>(0xF7));

    const auto lcdWords = UniversalPackets::encodeSysEx7(lcd);
    QVERIFY(lcdWords.has_value());
    QCOMPARE(lcdWords->size(), std::size_t{8});
    QCOMPARE((*lcdWords)[0], uint32_t{0x30160020U});
    QCOMPARE((*lcdWords)[1], uint32_t{0x32414C00U});
    QCOMPARE((*lcdWords)[2] >> 16, uint32_t{0x3026U});
    QCOMPARE((*lcdWords)[4] >> 16, uint32_t{0x3026U});
    QCOMPARE((*lcdWords)[6] >> 16, uint32_t{0x3033U});

    // Streaming split across arbitrary word boundaries
    UniversalPackets::Reader reader;
    std::vector<uint32_t> part1(lcdWords->begin(), lcdWords->begin() + 3);
    QVERIFY(reader.feed(part1).empty());

    std::vector<uint32_t> part2(lcdWords->begin() + 3, lcdWords->end());
    part2.push_back(0x20900A7FU);
    part2.push_back(0x30000000U);
    part2.push_back(0U);

    const auto messages = reader.feed(part2);
    QCOMPARE(messages.size(), std::size_t{3});
    QCOMPARE(messages[0], lcd);
    QCOMPARE(messages[1], makeBytes({0x90, 10, 127}));
    QCOMPARE(messages[2], emptySysEx);
    QCOMPARE(reader.droppedPacketCount(), 0);
}

void TestConsoleMidiCapture::testUniversalPacketsSkipsOtherTypesAndCapsSysEx()
{
    UniversalPackets::Reader reader;
    const std::vector<uint32_t> words = {
        0x10F80000U, // type 1 (1 word) -> drop
        0x40903C00U, 0xFFFF0000U, // type 4 (2 words) -> drop
        0x50000000U, 1U, 2U, 3U, // type 5 (4 words) -> drop
        0x20C20900U, // valid Program Change [0xC2, 9]
        0x30260102U, 0U, // orphan continue -> drop
        0x20000000U, // invalid status 0x00 -> drop
        0x30360102U, 0U, // orphan end -> drop
        0x30100000U, 0U, // start
        0x30100000U, 0U, // overlapping start -> drops previous
        0x30300000U, 0U  // end -> completes [0xF0, 0xF7]
    };

    const auto messages = reader.feed(words);
    QCOMPARE(messages.size(), std::size_t{2});
    QCOMPARE(messages[0], makeBytes({0xC2, 9}));
    QCOMPARE(messages[1], makeBytes({0xF0, 0xF7}));
    QCOMPARE(reader.droppedPacketCount(), 7);

    // Oversized SysEx (> 256 bytes) is dropped safely
    std::vector<uint32_t> oversized = {0x30160101U, 0x01010101U};
    for (int i = 0; i < 50; ++i)
    {
        oversized.push_back(0x30260101U);
        oversized.push_back(0x01010101U);
    }
    oversized.push_back(0x30300000U);
    oversized.push_back(0U);
    QVERIFY(reader.feed(oversized).empty());
}

void TestConsoleMidiCapture::testLoopbackVirtualTransportSafeAndDeterministic()
{
    LoopbackVirtualTransport transport;
    const auto endpoints = transport.listEndpoints();
    QCOMPARE(endpoints.size(), std::size_t{2});
    for (const auto& ep : endpoints)
    {
        QVERIFY(ep.isVirtual);
        QVERIFY(!ep.isHardware);
    }

    // Default safe: send must fail before output is opened
    QString err;
    QVERIFY(!transport.send(makeBytes({0x90, 60, 127}), &err));
    QVERIFY(!err.isEmpty());

    // Open virtual endpoints
    QVERIFY(transport.openInput(QStringLiteral("loopback-in"), &err));
    QVERIFY(transport.openOutput(QStringLiteral("loopback-out"), &err));
    QVERIFY(transport.isInputOpen());
    QVERIFY(transport.isOutputOpen());

    std::vector<MIDIMessage> received;
    transport.setReceiveCallback([&received](const MIDIMessage& msg) { received.push_back(msg); });

    const QByteArray payload = makeBytes({0xB0, 10, 64});
    QVERIFY(transport.send(payload, &err));
    QCOMPARE(transport.sentMessages().size(), std::size_t{1});
    QCOMPARE(transport.sentMessages()[0].data, payload);
    QVERIFY(!transport.sentMessages()[0].isHardwareOrigin);

    QCOMPARE(received.size(), std::size_t{1});
    QCOMPARE(received[0].data, payload);
    QCOMPARE(received[0].endpointId, QStringLiteral("loopback-in"));
    QVERIFY(!received[0].isHardwareOrigin);

    // Inject input deterministically
    QVERIFY(transport.injectInput(makeBytes({0x90, 24, 127}), 12345));
    QCOMPARE(received.size(), std::size_t{2});
    QCOMPARE(received[1].timestampMs, qint64{12345});
    QVERIFY(!received[1].isHardwareOrigin);

    // Custom virtual endpoint registration still forces isVirtual=true, isHardware=false
    MIDIEndpointInfo spoofed;
    spoofed.id = QStringLiteral("mock-fp2");
    spoofed.name = QStringLiteral("Fake Hardware");
    spoofed.direction = MIDIDirection::Input;
    spoofed.isVirtual = false;
    spoofed.isHardware = true;
    transport.registerEndpoint(spoofed);
    const auto updated = transport.listEndpoints();
    bool foundMock = false;
    for (const auto& ep : updated)
    {
        if (ep.id == QStringLiteral("mock-fp2"))
        {
            foundMock = true;
            QVERIFY(ep.isVirtual);
            QVERIFY(!ep.isHardware);
        }
    }
    QVERIFY(foundMock);

    transport.closeAll();
    QVERIFY(!transport.isInputOpen());
    QVERIFY(!transport.isOutputOpen());
    QVERIFY(!transport.send(payload, &err));
}

void TestConsoleMidiCapture::testLoopbackVirtualTransportThreadSafety()
{
    LoopbackVirtualTransport transport;
    QVERIFY(transport.openInput(QStringLiteral("loopback-in")));
    QVERIFY(transport.openOutput(QStringLiteral("loopback-out")));

    std::atomic<int> count{0};
    transport.setReceiveCallback([&count](const MIDIMessage&) { count.fetch_add(1, std::memory_order_relaxed); });

    constexpr int kPerThread = 50;
    std::thread sender1(
        [&transport]()
        {
            for (int i = 0; i < kPerThread; ++i)
            {
                transport.send(makeBytes({0xB0, 1, static_cast<uint8_t>(i & 0x7F)}));
            }
        });
    std::thread sender2(
        [&transport]()
        {
            for (int i = 0; i < kPerThread; ++i)
            {
                transport.injectInput(makeBytes({0x90, static_cast<uint8_t>(i & 0x7F), 127}), i);
            }
        });

    sender1.join();
    sender2.join();

    QCOMPARE(count.load(), kPerThread * 2);
    QCOMPARE(static_cast<int>(transport.sentMessages().size()), kPerThread);
}

void TestConsoleMidiCapture::testPlatformTransportReadOnlySafety()
{
    // SAFETY: Never open or send to any physical CoreMIDI endpoint!
    // Only instantiate the platform transport, run read-only endpoint discovery,
    // and verify send() fails safely when no output has been opened.
    auto transport = createPlatformMIDITransport();
    QVERIFY(transport != nullptr);
    QVERIFY(!transport->isInputOpen());
    QVERIFY(!transport->isOutputOpen());

    const auto endpoints = transport->listEndpoints();
    Q_UNUSED(endpoints);

    QString err;
    QVERIFY(!transport->send(makeBytes({0x90, 0x00, 0x00}), &err));
    QVERIFY(!err.isEmpty());
}

void TestConsoleMidiCapture::testMockConnectionPolicy()
{
    MIDIEndpointInfo in;
    in.id = QStringLiteral("in");
    in.direction = MIDIDirection::Input;
    in.isMock = in.isVirtual = true;
    in.mockDeviceId = QStringLiteral("test");
    in.mockInstance = MIDIConnectionPolicy::instanceId();
    in.mockPid = QCoreApplication::applicationPid() + 1;
    QVERIFY(!MIDIConnectionPolicy::visible(in, true));
    in.mockInstance = QUuid::createUuid().toString(QUuid::Id128);
    QVERIFY(!MIDIConnectionPolicy::visible(in, false));
    QVERIFY(MIDIConnectionPolicy::visible(in, true));
    DeviceMatchRule permissive;
    permissive.excludeVirtual = permissive.requireHardware = false;
    QVERIFY(!DeviceMatcher::matches(in, permissive));
    auto out = in;
    out.id = QStringLiteral("out");
    out.direction = MIDIDirection::Output;
    bool mock = false;
    auto valid = [&]
    { return MIDIConnectionPolicy::validate({in, out}, in.id, out.id, true, &mock); };
    QVERIFY(valid());
    QVERIFY(mock);
    QVERIFY(!MIDIConnectionPolicy::validate({in, out}, in.id, out.id, false, &mock));
    QVERIFY(!MIDIConnectionPolicy::validate({in, out}, in.id, {}, true, &mock));
    QVERIFY(!MIDIConnectionPolicy::validate({in, out}, {}, out.id, true, &mock));
    QVERIFY(
        !MIDIConnectionPolicy::validate({in, out}, in.id, QStringLiteral("stale"), true, &mock));
    out.mockDeviceId = QStringLiteral("other");
    QVERIFY(!valid());
    out.mockDeviceId = in.mockDeviceId;
    out.mockInstance = QUuid::createUuid().toString(QUuid::Id128);
    QVERIFY(!valid());
    out.isMock = out.isVirtual = false;
    out.isHardware = true;
    QVERIFY(!valid());
    QVERIFY(!mock);
    QVERIFY(MIDIConnectionPolicy::validate({out}, {}, out.id, false, &mock));
    QVERIFY(!mock);
}

void TestConsoleMidiCapture::testNativePublication_data()
{
    QTest::addColumn<QByteArray>("feedback");
    QTest::addColumn<QByteArray>("input");
    QTest::addColumn<int>("messageCount");
    QTest::newRow("cc") << QByteArray::fromHex("905c7f") << QByteArray::fromHex("b00020b02030")
                        << 2;
    // Manufacturer 0x7d, multiple SysEx7 packets in each direction.
    QTest::newRow("sysex7") << QByteArray::fromHex("f07d00112233445566770102030405f7")
                            << QByteArray::fromHex("f07d55001122334455667701234567f7") << 1;
}

void TestConsoleMidiCapture::testNativePublication()
{
    // Explicit opt-in: publish only a test pair. The child is allowed to open
    // only the parent's random instance ID, never an arbitrary local device.
    if (!qEnvironmentVariableIsSet("ASTRO_TEST_VIRTUAL_MIDI"))
        QSKIP("Set ASTRO_TEST_VIRTUAL_MIDI=1 to exercise system-visible ports");
    const auto parent = qEnvironmentVariable("ASTRO_MIDI_TEST_PARENT");
    const auto deviceId = QStringLiteral("test");
    const auto actor = parent.isEmpty() ? MIDIConnectionPolicy::instanceId() : parent;
    auto client = createPlatformMIDITransport();
    QString source;
    QString destination;
    auto discover = [&]
    {
        source.clear();
        destination.clear();
        for (const auto& ep : client->listEndpoints())
        {
            if (ep.isMock && !ep.isHardware && ep.mockInstance == actor &&
                ep.mockDeviceId == deviceId)
                (ep.direction == MIDIDirection::Input ? source : destination) = ep.id;
        }
        return !source.isEmpty() && !destination.isEmpty();
    };
    QFETCH(QByteArray, feedback);
    QFETCH(QByteArray, input);
    QFETCH(int, messageCount);
    std::atomic<int> received{0};
    QString error;
    if (!parent.isEmpty())
    {
        QTRY_VERIFY(discover());
        bool mock = false;
        QVERIFY(MIDIConnectionPolicy::validate(client->listEndpoints(), source, destination, true,
                                               &mock));
        QVERIFY(mock);
        client->setReceiveCallback(
            [&](const MIDIMessage& msg)
            {
                const auto expected = messageCount == 1 ? input : input.mid(3 * received.load(), 3);
                if (!msg.isHardwareOrigin && msg.data == expected)
                    ++received;
            });
        QVERIFY2(client->openInput(source, &error), qPrintable(error));
        QVERIFY2(client->openOutput(destination, &error), qPrintable(error));
        QVERIFY2(client->send(feedback, &error), qPrintable(error));
        QTRY_COMPARE(received.load(), messageCount);
        client->closeAll();
        return;
    }

    auto device = createVirtualMIDIDevice();
    QVERIFY2(device->open(
                 deviceId, QStringLiteral("Astro Test"),
                 [&](const QByteArray& bytes)
                 {
                     if (bytes == feedback)
                         ++received;
                 },
                 &error),
             qPrintable(error));
    QTRY_VERIFY(discover());
    QVERIFY(!client->openInput(source));
    QVERIFY(!client->openOutput(destination));
    QProcess child;
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("ASTRO_MIDI_TEST_PARENT"), actor);
    child.setProcessEnvironment(env);
    child.setProcessChannelMode(QProcess::ForwardedChannels);
    child.start(
        QCoreApplication::applicationFilePath(),
        {QStringLiteral("testNativePublication:") + QString::fromLatin1(QTest::currentDataTag())});
    QVERIFY(child.waitForStarted());
    QTRY_COMPARE(received.load(), 1);
    QVERIFY2(device->send(input, &error), qPrintable(error));
    QTRY_COMPARE(child.state(), QProcess::NotRunning);
    QCOMPARE(child.exitStatus(), QProcess::NormalExit);
    QCOMPARE(child.exitCode(), 0);
    device->close();
    QVERIFY(!device->send(input, &error));
    QTRY_VERIFY((discover(), source.isEmpty() && destination.isEmpty()));
}

void TestConsoleMidiCapture::testDeviceMatcherRules()
{
    const auto fp2In = makeHardwareEndpoint(
        QStringLiteral("101"),
        QStringLiteral("PreSonus FP2"),
        QStringLiteral("PreSonus"),
        QStringLiteral("FP2"),
        MIDIDirection::Input);
    const auto xtIn = makeHardwareEndpoint(
        QStringLiteral("102"),
        QStringLiteral("X-TOUCH COMPACT"),
        QStringLiteral("BEHRINGER"),
        QStringLiteral("X-TOUCH COMPACT"),
        MIDIDirection::Input);
    const auto offlineFp2 = makeHardwareEndpoint(
        QStringLiteral("103"),
        QStringLiteral("PreSonus FP2"),
        QStringLiteral("PreSonus"),
        QStringLiteral("FP2"),
        MIDIDirection::Input,
        true);

    MIDIEndpointInfo virtualFp2 = fp2In;
    virtualFp2.id = QStringLiteral("104");
    virtualFp2.isVirtual = true;
    virtualFp2.isHardware = false;

    const std::vector<MIDIEndpointInfo> all = {fp2In, xtIn, offlineFp2, virtualFp2};

    DeviceMatchRule rule;
    rule.nameSubstrings = {QStringLiteral("fp2"), QStringLiteral("faderport")};
    rule.excludeSubstrings = {QStringLiteral("x-touch")};
    rule.excludeVirtual = true;
    rule.requireHardware = true;
    rule.excludeOffline = true;
    rule.requiredDirection = MIDIDirection::Input;

    const auto matched = DeviceMatcher::match(all, rule);
    QCOMPARE(matched.size(), std::size_t{1});
    QCOMPARE(matched[0].id, QStringLiteral("101"));

    // Allowing virtual endpoints should include virtualFp2 too
    rule.excludeVirtual = false;
    rule.requireHardware = false;
    const auto matchedWithVirtual = DeviceMatcher::match(all, rule);
    QCOMPARE(matchedWithVirtual.size(), std::size_t{2});
}

void TestConsoleMidiCapture::testAutoConnectionStabilityAndBackoff()
{
    AutoConnectionConfig cfg;
    cfg.inputRule.nameSubstrings = {QStringLiteral("fp2")};
    cfg.inputRule.excludeVirtual = true;
    cfg.inputRule.requireHardware = true;
    cfg.initialBackoffMs = 250;
    cfg.maxBackoffMs = 1000;
    cfg.stabilityThresholdTicks = 2;

    AutoConnection ac(cfg);
    QCOMPARE(ac.state(), ConnectionState::Disconnected);

    const auto fp2 = makeHardwareEndpoint(
        QStringLiteral("201"),
        QStringLiteral("PreSonus FP2"),
        QStringLiteral("PreSonus"),
        QStringLiteral("FP2"),
        MIDIDirection::Input);
    const auto fp2Second = makeHardwareEndpoint(
        QStringLiteral("202"),
        QStringLiteral("PreSonus FP2 #2"),
        QStringLiteral("PreSonus"),
        QStringLiteral("FP2"),
        MIDIDirection::Input);

    // Tick 1: candidate seen, waiting for route stability (1/2)
    auto step = ac.evaluate({fp2}, 1000);
    QCOMPARE(step.state, ConnectionState::Disconnected);
    QVERIFY(!step.shouldOpenInput);

    // Tick 2: route stable (2/2) -> Connecting
    step = ac.evaluate({fp2}, 1100);
    QCOMPARE(step.state, ConnectionState::Connecting);
    QVERIFY(step.shouldOpenInput);
    QCOMPARE(step.selectedInputId, std::optional<QString>{QStringLiteral("201")});

    // First connection failure -> Backoff 250ms
    ac.notifyConnectionFailed(1100, QStringLiteral("busy"));
    QCOMPARE(ac.state(), ConnectionState::Backoff);
    QCOMPARE(ac.currentBackoffMs(), qint64{250});
    QCOMPARE(ac.nextRetryAtMs(), qint64{1350});

    // Before backoff expires: stays in Backoff
    step = ac.evaluate({fp2}, 1300);
    QCOMPARE(step.state, ConnectionState::Backoff);
    QVERIFY(!step.shouldOpenInput);

    // After backoff expires: stability counts again (tick 1, tick 2)
    step = ac.evaluate({fp2}, 1350);
    QCOMPARE(step.state, ConnectionState::Disconnected);
    step = ac.evaluate({fp2}, 1400);
    QCOMPARE(step.state, ConnectionState::Connecting);
    QVERIFY(step.shouldOpenInput);

    // Second consecutive failure -> Backoff doubles to 500ms, then 1000ms cap
    ac.notifyConnectionFailed(1400, QStringLiteral("busy again"));
    QCOMPARE(ac.currentBackoffMs(), qint64{500});
    ac.notifyConnectionFailed(2000, QStringLiteral("busy 3"));
    QCOMPARE(ac.currentBackoffMs(), qint64{1000});
    ac.notifyConnectionFailed(3500, QStringLiteral("busy 4"));
    QCOMPARE(ac.currentBackoffMs(), qint64{1000});

    // Successful connection resets backoff
    ac.notifyConnected(QStringLiteral("201"));
    QCOMPARE(ac.state(), ConnectionState::Connected);
    QCOMPARE(ac.consecutiveFailureCount(), 0);
    QCOMPARE(ac.currentBackoffMs(), qint64{250});

    // Route stability while connected: adding a second matching device does not flap
    step = ac.evaluate({fp2, fp2Second}, 4000);
    QCOMPARE(step.state, ConnectionState::Connected);
    QVERIFY(!step.shouldDisconnect);
    QCOMPARE(step.selectedInputId, std::optional<QString>{QStringLiteral("201")});

    // Removing the connected device triggers disconnect
    step = ac.evaluate({fp2Second}, 4100);
    QCOMPARE(step.state, ConnectionState::Disconnected);
    QVERIFY(step.shouldDisconnect);
}

void TestConsoleMidiCapture::testMidiFramerChannelSystemRunningStatusAndSysEx()
{
    MIDIFramer framer;

    // Running status with interleaved realtime clock (0xF8)
    const auto msgs1 = framer.feed(makeBytes({0x90, 0x01, 0x7F, 0xF8, 0x01, 0x00}));
    QCOMPARE(msgs1.size(), std::size_t{2});
    QCOMPARE(msgs1[0], makeBytes({0x90, 0x01, 0x7F}));
    QCOMPARE(msgs1[1], makeBytes({0x90, 0x01, 0x00}));
    QCOMPARE(framer.realtimeByteCount(), 1);
    QCOMPARE(framer.discardedByteCount(), 0);

    // 1-byte (0xF6 Tune Request), 2-byte (0xC0 Program Change, 0xF3 Song Select), 3-byte (0xF2 SPP)
    const auto msgs2 = framer.feed(makeBytes({0xC0, 0x04, 0xF6, 0xF3, 0x02, 0xF2, 0x10, 0x20}));
    QCOMPARE(msgs2.size(), std::size_t{4});
    QCOMPARE(msgs2[0], makeBytes({0xC0, 0x04}));
    QCOMPARE(msgs2[1], makeBytes({0xF6}));
    QCOMPARE(msgs2[2], makeBytes({0xF3, 0x02}));
    QCOMPARE(msgs2[3], makeBytes({0xF2, 0x10, 0x20}));
    QCOMPARE(framer.discardedByteCount(), 0);

    // SysEx with interleaved realtime bytes across chunked feeds
    QVERIFY(framer.feed(makeBytes({0xF0, 0x7E, 0xF8, 0x00})).empty());
    QCOMPARE(framer.pendingByteCount(), 3);
    const auto msgs3 = framer.feed(makeBytes({0xFE, 0x06, 0x01, 0xF7}));
    QCOMPARE(msgs3.size(), std::size_t{1});
    QCOMPARE(msgs3[0], makeBytes({0xF0, 0x7E, 0x00, 0x06, 0x01, 0xF7}));
    QCOMPARE(framer.pendingByteCount(), 0);
    QCOMPARE(framer.discardedByteCount(), 0);

    // Framer with emitRealtime = true emits interleaved 0xF8 without breaking SysEx
    MIDIFramer rtFramer(true);
    const auto msgsRt = rtFramer.feed(makeBytes({0xF0, 0x01, 0xF8, 0x02, 0xF7}));
    QCOMPARE(msgsRt.size(), std::size_t{2});
    QCOMPARE(msgsRt[0], makeBytes({0xF8}));
    QCOMPARE(msgsRt[1], makeBytes({0xF0, 0x01, 0x02, 0xF7}));
}

void TestConsoleMidiCapture::testMidiFramerMalformedAndAbortedSysExRecovery()
{
    MIDIFramer framer;

    // Aborted SysEx interrupted by Note On status byte
    const auto msgs = framer.feed(makeBytes({0xF0, 0x01, 0x02, 0x90, 0x3C, 0x64}));
    QCOMPARE(msgs.size(), std::size_t{1});
    QCOMPARE(msgs[0], makeBytes({0x90, 0x3C, 0x64}));
    QCOMPARE(framer.discardedByteCount(), 3); // 0xF0, 0x01, 0x02 discarded

    // Oversized SysEx (> 256 bytes) is aborted and recovers on next valid message
    QByteArray huge;
    huge.append(static_cast<char>(0xF0));
    for (int i = 0; i < 300; ++i)
    {
        huge.append(static_cast<char>(i & 0x7F));
    }
    huge.append(static_cast<char>(0xF7));
    huge.append(makeBytes({0xB0, 0x07, 0x7F}));

    const auto recovered = framer.feed(huge);
    QCOMPARE(recovered.size(), std::size_t{1});
    QCOMPARE(recovered[0], makeBytes({0xB0, 0x07, 0x7F}));
    QVERIFY(framer.discardedByteCount() > 256);
    QCOMPARE(framer.pendingByteCount(), 0);
}

void TestConsoleMidiCapture::testCaptureWriterReaderRoundTripAndCleanReview()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString path = tempDir.filePath(QStringLiteral("clean.jsonl"));

    CaptureHeader header;
    header.device = QStringLiteral("FaderPort v2");
    header.sessionId = QStringLiteral("sess-001");
    header.startedAtIso = QStringLiteral("2026-12-10T17:00:00Z");
    header.mode = QStringLiteral("simulation");
    header.endpointNames = {QStringLiteral("loopback-in"), QStringLiteral("loopback-out")};
    header.formatVersion = 1;

    CaptureWriter writer;
    QString err;
    QVERIFY(writer.open(path, header, &err));
    QVERIFY(writer.appendMessage(
        QStringLiteral("in"),
        makeBytes({0x90, 0x00, 0x7F}),
        100,
        QStringLiteral("Play press"),
        &err));
    QVERIFY(writer.appendMessage(
        QStringLiteral("in"),
        makeBytes({0x90, 0x00, 0x00}),
        150,
        QStringLiteral("Play release"),
        &err));
    // Non-motor LED feedback (Note On LED) is safe
    QVERIFY(writer.appendMessage(
        QStringLiteral("out"),
        makeBytes({0x90, 0x5E, 0x7F}),
        160,
        QStringLiteral("Play LED on"),
        &err));
    QVERIFY(writer.flush());
    writer.close();

    CaptureHeader readHeader;
    std::vector<CaptureRecord> readRecords;
    QVERIFY(CaptureReader::readAll(path, &readHeader, &readRecords, &err));
    QCOMPARE(readHeader, header);
    QCOMPARE(readRecords.size(), std::size_t{3});
    QCOMPARE(readRecords[0].seq, qint64{1});
    QCOMPARE(readRecords[0].rawHex, QStringLiteral("90 00 7F"));
    QVERIFY(!readRecords[2].isMotorCommand);

    const CaptureAuditReport report = reviewCaptureFile(path, QStringLiteral("FaderPort v2"), true);
    QVERIFY(report.valid);
    QVERIFY(report.complete);
    QVERIFY(!report.foreignDeviceDetected);
    QVERIFY(!report.unauthorizedMotorOutputDetected);
    QCOMPARE(report.totalRecords, 3);
    QCOMPARE(report.inputCount, 2);
    QCOMPARE(report.outputCount, 1);
    QCOMPARE(report.motorOutputCount, 0);
    QCOMPARE(report.unframedByteCount, 0);
    QVERIFY(report.problems.isEmpty());
}

void TestConsoleMidiCapture::testCaptureReviewForeignDeviceAndMotorAudit()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    // 1) Motor output audit: motor CC (CC 70 + CC 1), Pitch Bend (0xE0), Program Change (0xC0)
    const QString motorPath = tempDir.filePath(QStringLiteral("motor.jsonl"));
    CaptureHeader header;
    header.device = QStringLiteral("X-Touch One");
    header.sessionId = QStringLiteral("sess-motor");
    header.startedAtIso = QStringLiteral("2026-12-10T17:05:00Z");
    header.mode = QStringLiteral("hardware");
    header.formatVersion = 1;

    CaptureWriter writer;
    QVERIFY(writer.open(motorPath, header));
    QVERIFY(writer.appendMessage(QStringLiteral("in"), makeBytes({0x90, 0x01, 0x7F}), 10));
    QVERIFY(writer.appendMessage(QStringLiteral("out"), makeBytes({0xB0, 70, 64}), 20)); // Motor CC 70
    QVERIFY(writer.appendMessage(QStringLiteral("out"), makeBytes({0xB0, 1, 90}), 30)); // Motor CC 1
    QVERIFY(writer.appendMessage(QStringLiteral("out"), makeBytes({0xE0, 0x00, 0x40}), 40)); // Pitch Bend
    QVERIFY(writer.appendMessage(QStringLiteral("out"), makeBytes({0xC0, 0x01}), 50)); // Program Change
    QVERIFY(writer.appendMessage(QStringLiteral("out"), makeBytes({0xB0, 80, 127}), 60)); // Safe LED ring CC
    writer.close();

    const CaptureAuditReport motorReport =
        reviewCaptureFile(motorPath, QStringLiteral("X-Touch One"), true);
    QVERIFY(!motorReport.valid);
    QVERIFY(!motorReport.complete);
    QVERIFY(!motorReport.foreignDeviceDetected);
    QVERIFY(motorReport.unauthorizedMotorOutputDetected);
    QCOMPARE(motorReport.motorControlChangeCount, 2);
    QCOMPARE(motorReport.motorPitchBendCount, 1);
    QCOMPARE(motorReport.motorProgramChangeCount, 1);
    QCOMPARE(motorReport.motorOutputCount, 4);

    // 2) Foreign device mismatch (expected FaderPort v2, captured X-Touch One)
    const CaptureAuditReport foreignReport =
        reviewCaptureFile(motorPath, QStringLiteral("FaderPort v2"), false);
    QVERIFY(!foreignReport.valid);
    QVERIFY(foreignReport.foreignDeviceDetected);
    QCOMPARE(foreignReport.detectedDevice, QStringLiteral("X-Touch One"));

    // 3) Legacy foreign capture-start format
    const QString legacyPath = tempDir.filePath(QStringLiteral("legacy_foreign.jsonl"));
    QFile legacyFile(legacyPath);
    QVERIFY(legacyFile.open(QIODevice::WriteOnly | QIODevice::Text));
    legacyFile.write("{\"kind\":\"capture-start\",\"session\":{\"deviceModel\":\"X-TOUCH COMPACT\"}}\n");
    legacyFile.write("{\"direction\":\"IN\"}\n");
    legacyFile.close();

    const CaptureAuditReport legacyReport =
        reviewCaptureFile(legacyPath, QStringLiteral("FaderPort v2"), true);
    QVERIFY(!legacyReport.valid);
    QVERIFY(legacyReport.foreignDeviceDetected);
    QCOMPARE(legacyReport.detectedDevice, QStringLiteral("X-TOUCH COMPACT"));
}

void TestConsoleMidiCapture::testCaptureReviewContinuityAndMalformedLines()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString badPath = tempDir.filePath(QStringLiteral("bad.jsonl"));

    QFile file(badPath);
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
    file.write("{\"device\":\"BCR2000\",\"sessionId\":\"s1\",\"startedAtIso\":\"2026-12-10T00:00:00Z\","
               "\"mode\":\"simulation\",\"endpointNames\":[],\"formatVersion\":1}\n");
    file.write("{\"seq\":1,\"timestampMs\":100,\"direction\":\"in\",\"rawHex\":\"B0 01 10\",\"summary\":\"\",\"isMotorCommand\":false}\n");
    file.write("{\"seq\":3,\"timestampMs\":90,\"direction\":\"in\",\"rawHex\":\"B0 01 20\",\"summary\":\"\",\"isMotorCommand\":false}\n");
    file.write("{not valid json}\n");
    file.close();

    const CaptureAuditReport report = reviewCaptureFile(badPath, QStringLiteral("BCR2000"), true);
    QVERIFY(!report.valid);
    QVERIFY(!report.complete);
    QVERIFY(report.problems.size() >= 3); // seq gap, timestamp regression, malformed JSON
}

void TestConsoleMidiCapture::testConsoleWorkspaceBindingsMacrosAnd64StepLimit()
{
    ConsoleWorkspaceProfile profile;
    profile.deviceId = QStringLiteral("faderport-v2");
    profile.displayName = QStringLiteral("PreSonus FaderPort v2");

    ControlBinding defaultFader;
    defaultFader.controlId = QStringLiteral("fader.main");
    defaultFader.parameterId = QStringLiteral("mixer.master");
    defaultFader.label = QStringLiteral("Master");
    defaultFader.minValue = 0.0;
    defaultFader.maxValue = 1.0;
    defaultFader.inverted = false;
    defaultFader.channel = 1;
    profile.defaultBindings.push_back(defaultFader);

    ConsoleWorkspace ws(profile);
    QCOMPARE(ws.bindings().size(), std::size_t{1});

    QSignalSpy bindingsSpy(&ws, &ConsoleWorkspace::bindingsChanged);
    QSignalSpy macrosSpy(&ws, &ConsoleWorkspace::macrosChanged);

    // Upsert new binding
    ControlBinding encoder;
    encoder.controlId = QStringLiteral("encoder.pan");
    encoder.parameterId = QStringLiteral("mixer.pan");
    encoder.label = QStringLiteral("Pan");
    encoder.minValue = -1.0;
    encoder.maxValue = 1.0;
    encoder.inverted = true;
    encoder.channel = 2;

    QString err;
    QVERIFY(ws.upsertBinding(encoder, &err));
    QCOMPARE(ws.bindings().size(), std::size_t{2});
    QCOMPARE(bindingsSpy.count(), 1);
    QCOMPARE(ws.bindingForControl(QStringLiteral("encoder.pan")), std::optional<ControlBinding>{encoder});

    // Reject invalid binding (channel out of range)
    ControlBinding badBinding = encoder;
    badBinding.channel = 17;
    QVERIFY(!ws.upsertBinding(badBinding, &err));
    QVERIFY(!err.isEmpty());

    // Remove binding
    QVERIFY(ws.removeBinding(QStringLiteral("encoder.pan"), &err));
    QCOMPARE(ws.bindings().size(), std::size_t{1});

    // Macro with exactly 64 steps is accepted
    MacroDefinition macro64;
    macro64.id = QStringLiteral("macro.max");
    macro64.name = QStringLiteral("Max Valid Macro");
    for (int i = 0; i < kMaxMacroSteps; ++i)
    {
        MacroStep step;
        step.targetControlId = QStringLiteral("fader.main");
        step.value = static_cast<double>(i) / 64.0;
        step.delayMs = 5;
        macro64.steps.push_back(step);
    }
    QVERIFY(ws.upsertMacro(macro64, &err));
    QCOMPARE(macrosSpy.count(), 1);
    QCOMPARE(ws.macroById(QStringLiteral("macro.max"))->steps.size(), std::size_t{64});

    // Macro with 65 steps MUST be rejected
    MacroDefinition macro65 = macro64;
    macro65.id = QStringLiteral("macro.too_many");
    macro65.steps.push_back(MacroStep{QStringLiteral("fader.main"), 1.0, 0});
    QVERIFY(!ws.upsertMacro(macro65, &err));
    QVERIFY(err.contains(QStringLiteral("64")));
    QVERIFY(!ws.macroById(QStringLiteral("macro.too_many")).has_value());

    // Empty macro MUST be rejected
    MacroDefinition macroEmpty;
    macroEmpty.id = QStringLiteral("macro.empty");
    macroEmpty.name = QStringLiteral("Empty");
    QVERIFY(!ws.upsertMacro(macroEmpty, &err));

    QVERIFY(ws.removeMacro(QStringLiteral("macro.max"), &err));
    QVERIFY(ws.macros().empty());
}

void TestConsoleMidiCapture::testConsoleWorkspaceScenesUndoRedoAndStoreRoundTrip()
{
    ConsoleWorkspaceProfile profile;
    profile.deviceId = QStringLiteral("xtouch-one");
    profile.displayName = QStringLiteral("Behringer X-Touch One");

    ConsoleWorkspace ws(profile);
    QString err;

    // Set values and save scene
    QVERIFY(ws.setValue(QStringLiteral("fader.main"), 0.85, &err));
    QVERIFY(ws.setValue(QStringLiteral("encoder.pan"), -0.25, &err));
    QVERIFY(ws.saveScene(QStringLiteral("scene.live"), QStringLiteral("Live Mix"), &err));
    QCOMPARE(ws.activeSceneId(), QStringLiteral("scene.live"));

    // Modify values then recall scene
    QVERIFY(ws.setValue(QStringLiteral("fader.main"), 0.10, &err));
    QCOMPARE(ws.valueFor(QStringLiteral("fader.main")), std::optional<double>{0.10});
    QVERIFY(ws.recallScene(QStringLiteral("scene.live"), &err));
    QCOMPARE(ws.valueFor(QStringLiteral("fader.main")), std::optional<double>{0.85});

    // Undo / Redo
    QVERIFY(ws.canUndo());
    QVERIFY(ws.undo());
    QCOMPARE(ws.valueFor(QStringLiteral("fader.main")), std::optional<double>{0.10});
    QVERIFY(ws.canRedo());
    QVERIFY(ws.redo());
    QCOMPARE(ws.valueFor(QStringLiteral("fader.main")), std::optional<double>{0.85});

    // Verify undo stack is strictly bounded to kMaxUndoDepth (64)
    ws.clearUndoHistory();
    for (int i = 1; i <= 80; ++i)
    {
        QVERIFY(ws.setValue(QStringLiteral("fader.main"), static_cast<double>(i) * 0.01, &err));
    }
    QCOMPARE(ws.undoCount(), kMaxUndoDepth);

    // JSON round-trip and ConsoleWorkspaceStore persistence
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString storePath = tempDir.filePath(QStringLiteral("nested/workspace.json"));
    ConsoleWorkspaceStore store(storePath);

    QJsonObject prefs;
    prefs.insert(QStringLiteral("theme"), QStringLiteral("dark"));
    ws.setPreferences(prefs);

    QVERIFY(store.save(ws, &err));

    ConsoleWorkspace restored(profile);
    QVERIFY(store.loadInto(restored, &err));
    QCOMPARE(restored.configuration(), ws.configuration());
    QCOMPARE(restored.currentValues(), ws.currentValues());
    QCOMPARE(restored.preferences().value(QStringLiteral("theme")).toString(), QStringLiteral("dark"));

    // In-memory QJsonObject round-trip
    const QJsonObject json = ws.toJson();
    ConsoleWorkspace fromMem;
    QVERIFY(fromMem.fromJson(json, &err));
    QCOMPARE(fromMem.configuration(), ws.configuration());
    QCOMPARE(fromMem.currentValues(), ws.currentValues());

    // Standard store path resolves cleanly under AppConfigLocation
    const auto stdStore = ConsoleWorkspaceStore::standardStore(QStringLiteral("AstroControllerTest"));
    QVERIFY(stdStore.filePath().endsWith(QStringLiteral("AstroControllerTest/workspace.json")));
}

QTEST_MAIN(TestConsoleMidiCapture)
#include "test_console_midi_capture.moc"
