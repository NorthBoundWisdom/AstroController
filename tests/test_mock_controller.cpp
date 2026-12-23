#include "AstroController/ConsoleMIDI/VirtualMIDI.h"
#include "AstroController/ConsoleUI/ConsoleAppController.h"

#include <QGuiApplication>
#include <QProcess>
#include <QTextStream>
#include <QUuid>
#include <QtTest/QtTest>

using namespace astro::midi;
using astro::ui::ConsoleAppController;

namespace
{

struct Port
{
    IVirtualMIDIDevice::ReceiveCallback receive;
    QList<QByteArray> sent;
    bool closed = false;
};

class FakeDevice final : public IVirtualMIDIDevice
{
public:
    using Ports = QMap<QString, std::shared_ptr<Port>>;
    FakeDevice(Ports& ports, bool fail) : ports_(ports), fail_(fail) {}

    bool open(const QString& id, const QString&, ReceiveCallback receive, QString* error) override
    {
        port_ = ports_[id] = std::make_shared<Port>();
        port_->receive = std::move(receive);
        if (fail_)
        {
            *error = QStringLiteral("Unavailable");
            return false;
        }
        return true;
    }
    void close() override { port_->closed = true; }
    bool send(const QByteArray& bytes, QString*) override
    {
        port_->sent.append(bytes);
        return true;
    }

private:
    Ports& ports_;
    bool fail_;
    std::shared_ptr<Port> port_;
};

class FakeHid final : public astro::devices::mirabox_m18::IMiraboxHidTransport
{
public:
    bool isSupported() const override { return true; }
    std::vector<astro::devices::mirabox_m18::MiraboxHidDeviceInfo> enumerate() override
    {
        astro::devices::mirabox_m18::MiraboxHidDeviceInfo info;
        info.id = QStringLiteral("fake-m18");
        return {info};
    }
    bool open(const QString& id, QString*) override
    {
        active = id;
        return true;
    }
    void close() override { active.clear(); }
    bool isOpen() const override { return !active.isEmpty(); }
    QString openedId() const override { return active; }
    bool writeReport(const QByteArray& report, QString*) override
    {
        reports.append(report);
        return isOpen();
    }
    void setReportCallback(ReportCallback) override {}
    void setRemovalCallback(RemovalCallback callback) override { removed = std::move(callback); }
    QString active;
    QList<QByteArray> reports;
    RemovalCallback removed;
};

MIDIEndpointInfo endpoint(const QString& id, MIDIDirection dir, const QString& instance)
{
    MIDIEndpointInfo ep;
    ep.id = id;
    ep.name = QStringLiteral("Astro FaderPort v2");
    ep.direction = dir;
    ep.isMock = true;
    ep.isVirtual = true;
    ep.mockInstance = instance;
    ep.mockDeviceId = QStringLiteral("faderport");
    ep.mockPid = QCoreApplication::applicationPid() + 1;
    return ep;
}

double position(const ConsoleAppController& controller)
{
    return controller.faderPortState().value(QStringLiteral("faderPosition")).toDouble();
}

// Test process never opens any endpoint other than a Mock published by its own child.
class IsolatedClient final : public IMIDITransport
{
public:
    explicit IsolatedClient(qint64 pid) : pid_(pid) {}
    std::vector<MIDIEndpointInfo> listEndpoints() const override
    {
        auto endpoints = native_->listEndpoints();
        std::erase_if(endpoints, [this](const auto& ep) {
            return !ep.isMock || ep.mockPid != pid_ || ep.mockDeviceId != QStringLiteral("faderport");
        });
        return endpoints;
    }
    bool openInput(const QString& id, QString* error) override
    {
        return valid(id, MIDIDirection::Input) && native_->openInput(id, error);
    }
    bool openOutput(const QString& id, QString* error) override
    {
        return valid(id, MIDIDirection::Output) && native_->openOutput(id, error);
    }
    void closeAll() override { native_->closeAll(); }
    bool send(const QByteArray& bytes, QString* error) override
    {
        return valid(openedOutputId(), MIDIDirection::Output) && native_->send(bytes, error);
    }
    void setReceiveCallback(ReceiveCallback cb) override { native_->setReceiveCallback(std::move(cb)); }
    bool isInputOpen() const override { return native_->isInputOpen(); }
    bool isOutputOpen() const override { return native_->isOutputOpen(); }
    QString openedInputId() const override { return native_->openedInputId(); }
    QString openedOutputId() const override { return native_->openedOutputId(); }

private:
    bool valid(const QString& id, MIDIDirection dir) const
    {
        for (const auto& ep : listEndpoints())
        {
            if (ep.direction == dir && ep.id == id)
                return true;
        }
        return false;
    }
    qint64 pid_;
    std::unique_ptr<IMIDITransport> native_ = createPlatformMIDITransport();
};

int publishForClient(QGuiApplication& app)
{
    ConsoleAppController controller(std::make_unique<LoopbackVirtualTransport>(false));
    controller.setMockPower(QStringLiteral("faderport"), true);
    const auto error = controller.mockPowerStates().value(QStringLiteral("faderport"))
        .toMap().value(QStringLiteral("error")).toString();
    if (!error.isEmpty())
    {
        QTextStream(stdout) << "Unavailable " << error << Qt::endl;
        return 2;
    }
    QTimer tick;
    QObject::connect(&tick, &QTimer::timeout, &app, [&]() {
        if (controller.litButtonCount() == 1)
        {
            app.exit(0);
            return;
        }
        controller.setFader(0, 0.75);
    });
    tick.start(60);
    QTimer::singleShot(15000, &app, [&]() { app.exit(3); });
    QTextStream(stdout) << "Ready" << Qt::endl;
    return app.exec();
}

} // namespace

class TestMockController : public QObject
{
    Q_OBJECT

private slots:
    void powerAndRouting()
    {
        FakeDevice::Ports ports;
        auto transport = std::make_unique<LoopbackVirtualTransport>(false);
        const auto* loop = transport.get();
        ConsoleAppController controller(std::move(transport), nullptr, [&]() {
            return std::make_unique<FakeDevice>(ports, false);
        });
        const QString fp = QStringLiteral("faderport");
        QCOMPARE(controller.mockPowerStates().size(), 6);
        QVERIFY(!controller.connected());
        QVERIFY(!controller.canSendOutput());
        controller.setFader(0, 0.9);
        QCOMPARE(position(controller), 0.0);
        for (const auto& id : controller.mockPowerStates().keys())
        {
            controller.setMockPower(id, true);
        }
        QCOMPARE(ports.size(), 5);
        QVERIFY(controller.canSendOutput());
        QVERIFY(!ports.contains(QStringLiteral("mirabox-m18")));
        auto first = ports.value(fp);
        QVERIFY(first);
        controller.setFader(0, 0.25);
        QCOMPARE(first->sent.size(), 1);
        QCOMPARE(first->sent.front().at(0), static_cast<char>(0xE0));
        controller.selectDevice(QStringLiteral("xtouch-one"));
        controller.setFader(0, 0.5);
        QCOMPARE(ports.value(QStringLiteral("xtouch-one"))->sent.size(), 1);
        QVERIFY(!first->closed);
        first->receive(QByteArray::fromHex("905e"));
        first->receive(QByteArray::fromHex("7fe07f7f"));
        QTRY_VERIFY(controller.midiLog().size() >= 4);
        QCOMPARE(controller.litButtonCount(), 0);
        controller.selectDevice(fp);
        QCOMPARE(controller.litButtonCount(), 1);
        QVERIFY(position(controller) > 0.99);
        QCOMPARE(first->sent.size(), 1);
        first->receive(QByteArray::fromHex("905d7f"));
        controller.setMockPower(fp, false);
        QVERIFY(first->closed);
        controller.setMockPower(fp, true);
        first->receive(QByteArray::fromHex("905e7f"));
        QCoreApplication::processEvents();
        QCOMPARE(controller.litButtonCount(), 0);
        controller.setMode(QStringLiteral("hardware"));
        for (const auto& port : ports)
            QVERIFY(port->closed);
        QVERIFY(!controller.canSendOutput());
        QVERIFY(loop->sentMessages().empty());
        controller.setMode(QStringLiteral("mock"));
        QVERIFY(!controller.connected());
    }

    void retry()
    {
        FakeDevice::Ports ports;
        bool fail = true;
        ConsoleAppController controller(std::make_unique<LoopbackVirtualTransport>(false), nullptr, [&]() {
            return std::make_unique<FakeDevice>(ports, fail);
        });
        const auto id = controller.activeDeviceId();
        controller.setMockPower(id, true);
        QVERIFY(controller.connected());
        QVERIFY(!controller.mockPowerStates().value(id).toMap().value(QStringLiteral("online")).toBool());
        controller.setFader(0, 0.5);
        QCOMPARE(position(controller), 0.5);
        fail = false;
        controller.setMockPower(id, true);
        QVERIFY(controller.mockPowerStates().value(id).toMap().value(QStringLiteral("online")).toBool());
        QCOMPARE(position(controller), 0.5);
    }

    void connectionIsolation()
    {
        auto transport = std::make_unique<LoopbackVirtualTransport>(false);
        auto* loop = transport.get();
        const QString uuid = QUuid::createUuid().toString(QUuid::Id128);
        const QString in = QStringLiteral("in");
        const QString out = QStringLiteral("out");
        loop->registerEndpoint(endpoint(in, MIDIDirection::Input, uuid));
        loop->registerEndpoint(endpoint(out, MIDIDirection::Output, uuid));
        loop->registerEndpoint(endpoint(QStringLiteral("own"), MIDIDirection::Input, MIDIConnectionPolicy::instanceId()));
        loop->registerEndpoint(endpoint(QStringLiteral("other"), MIDIDirection::Output, QUuid::createUuid().toString(QUuid::Id128)));
        ConsoleAppController controller(std::move(transport));
        controller.setMode(QStringLiteral("hardware"));
        QVERIFY(controller.midiInputEndpoints().isEmpty());
        QVERIFY(!controller.connectHardware(in, out));
        controller.setAllowMockConnections(true);
        QCOMPARE(controller.midiInputEndpoints().size(), 1);
        QVERIFY(!controller.autoConnectHardware());
        QVERIFY(controller.connectHardware(in, out));
        QVERIFY(controller.connectedToMock());
        QVERIFY(controller.canSendOutput());
        QVERIFY(loop->sentMessages().empty());
        controller.toggleButtonLed(astro::devices::faderport::buttonControlId(
            astro::devices::faderport::FaderPortButton::Play));
        QVERIFY(!loop->sentMessages().empty());
        loop->clearSentMessages();
        QVERIFY(!controller.connectHardware(QStringLiteral("own"), out));
        QVERIFY(!controller.connectHardware(in, QStringLiteral("other")));
        QVERIFY(!controller.connectHardware(in, {}));
        QCOMPARE(controller.selectedInputEndpointId(), in);
        QCOMPARE(controller.selectedOutputEndpointId(), out);
        QVERIFY(loop->injectInput(QByteArray::fromHex("e07f7f")));
        QTRY_VERIFY(position(controller) > 0.99);
        QCOMPARE(controller.midiLog().last().toMap().value(QStringLiteral("source")).toString(),
                 QStringLiteral("simulation"));
        QVERIFY(loop->injectInput(QByteArray::fromHex("e00040")));
        controller.setAllowMockConnections(false);
        QVERIFY(!controller.connectedToMock());
        QVERIFY(!controller.connected());
        QVERIFY(!controller.connectHardware(in, out));
        controller.setAllowMockConnections(true);
        QVERIFY(controller.connectHardware(in, out));
        QCoreApplication::processEvents();
        QCOMPARE(position(controller), 0.0);
        loop->removeEndpoint(out, MIDIDirection::Output);
        QVERIFY(!controller.canSendOutput());
        controller.allLedsOff();
        QVERIFY(loop->sentMessages().empty());
        QTRY_VERIFY(!controller.connectedToMock());
        QVERIFY(!loop->isInputOpen());
    }

    void outputRequiresOpenEndpoint()
    {
        auto transport = std::make_unique<LoopbackVirtualTransport>(false);
        auto* loop = transport.get();
        MIDIEndpointInfo input;
        input.id = QStringLiteral("in");
        input.direction = MIDIDirection::Input;
        loop->registerEndpoint(input);
        auto output = input;
        output.id = QStringLiteral("out");
        output.direction = MIDIDirection::Output;
        loop->registerEndpoint(output);
        ConsoleAppController controller(std::move(transport));
        QVERIFY(controller.metaObject()->indexOfProperty("listenOnly") == -1);
        controller.setMode(QStringLiteral("hardware"));
        QVERIFY(!controller.canSendOutput());
        QVERIFY(controller.connectHardware(input.id, {}));
        QVERIFY(controller.connected());
        QVERIFY(!controller.canSendOutput());
        const auto play = astro::devices::faderport::buttonControlId(
            astro::devices::faderport::FaderPortButton::Play);
        controller.toggleButtonLed(play);
        controller.recallMotor(0, 0.9);
        QVERIFY(loop->sentMessages().empty());

        QVERIFY(controller.connectHardware({}, output.id));
        QVERIFY(controller.canSendOutput());
        controller.setFader(0, 0.9);
        controller.sendCommand8Heartbeat();
        controller.resetDeviceState();
        QVERIFY(controller.canSendOutput());
        QVERIFY(loop->sentMessages().empty());
        controller.toggleButtonLed(play);
        QVERIFY(!loop->sentMessages().empty());
        loop->clearSentMessages();

        controller.selectDevice(QStringLiteral("command8"));
        QVERIFY(controller.connectHardware(input.id, {}));
        controller.sendCommand8Heartbeat();
        QVERIFY(loop->sentMessages().empty());
        QVERIFY(controller.connectHardware({}, output.id));
        QCOMPARE(loop->sentMessages().size(), size_t{1});
        QCOMPARE(loop->sentMessages().front().data, QByteArray::fromHex("90007f"));
        controller.disconnectHardware();
        QVERIFY(!controller.canSendOutput());
        controller.sendCommand8Heartbeat();
        QCOMPARE(loop->sentMessages().size(), size_t{1});
    }

    void hidOutputLifecycle()
    {
        using namespace astro::devices::mirabox_m18;
        ConsoleAppController controller(std::make_unique<LoopbackVirtualTransport>(false));
        auto fake = std::make_unique<FakeHid>();
        auto* hid = fake.get();
        controller.setMiraboxHidTransport(std::move(fake));
        controller.selectDevice(QStringLiteral("mirabox-m18"));
        controller.setMode(QStringLiteral("hardware"));
        QVERIFY(controller.canSendOutput());
        QVERIFY(hid->reports.size() > kLcdKeyCount);
        QCOMPARE(hid->reports.front(), encodeWake());
        controller.sendMiraboxKeepAlive();
        QCOMPARE(hid->reports.back(), encodeKeepAlive());
        const auto previousRemoval = hid->removed;
        hid->reports.clear();
        QVERIFY(controller.connectHardware({}, {}));
        QVERIFY(hid->reports.size() > kLcdKeyCount);
        QCOMPARE(hid->reports.front(), encodeWake());
        previousRemoval();
        QCoreApplication::processEvents();
        QVERIFY(controller.canSendOutput());
        hid->reports.clear();
        hid->removed();
        QCoreApplication::processEvents();
        QVERIFY(!controller.canSendOutput());
        controller.sendMiraboxKeepAlive();
        QVERIFY(hid->reports.isEmpty());
        QTRY_VERIFY_WITH_TIMEOUT(controller.canSendOutput(), 4000);
        QVERIFY(hid->reports.size() > kLcdKeyCount);
        QCOMPARE(hid->reports.front(), encodeWake());
        controller.disconnectHardware();
        hid->reports.clear();
        controller.sendMiraboxKeepAlive();
        controller.setMiraboxBrightness(10);
        QVERIFY(!controller.canSendOutput());
        QVERIFY(hid->reports.isEmpty());
    }

    void simultaneousNativePorts()
    {
        if (!qEnvironmentVariableIsSet("ASTRO_TEST_MOCK_MIDI"))
            QSKIP("Set ASTRO_TEST_MOCK_MIDI for native publication tests");
        const auto observer = createPlatformMIDITransport();
        ConsoleAppController controller(std::make_unique<LoopbackVirtualTransport>(false));
        QMap<QString, QString> names{
            {QStringLiteral("faderport"), QStringLiteral("Astro FaderPort v2")},
            {QStringLiteral("xtouch-one"), QStringLiteral("Astro X-Touch One")},
            {QStringLiteral("xtouch-compact"), QStringLiteral("Astro X-Touch Compact")},
            {QStringLiteral("bcr2000"), QStringLiteral("Astro BCR2000")},
            {QStringLiteral("command8"), QStringLiteral("Astro Command8")}
        };
        auto matches = [&]() {
            QSet<QString> inputs;
            QSet<QString> outputs;
            for (const auto& ep : observer->listEndpoints())
            {
                if (!ep.isMock || ep.mockInstance != MIDIConnectionPolicy::instanceId())
                    continue;
                if (!names.contains(ep.mockDeviceId) || !ep.isVirtual || ep.isHardware ||
                    ep.isOffline || MIDIConnectionPolicy::visible(ep, true))
                    return false;
#ifdef Q_OS_MACOS
                if (ep.name != names.value(ep.mockDeviceId))
                    return false;
#endif
                auto& found = ep.direction == MIDIDirection::Input ? inputs : outputs;
                if (found.contains(ep.mockDeviceId))
                    return false;
                found.insert(ep.mockDeviceId);
            }
            return inputs.size() == names.size() && outputs.size() == names.size();
        };
        for (const auto& id : controller.mockPowerStates().keys())
        {
            controller.setMockPower(id, true);
            const auto info = controller.mockPowerStates().value(id).toMap();
            QVERIFY2(info.value(QStringLiteral("online")).toBool(),
                     qPrintable(info.value(QStringLiteral("error")).toString()));
            QCOMPARE(info.value(QStringLiteral("portName")).toString(), names.value(id));
        }
        QTRY_VERIFY(matches());
        controller.setMockPower(QStringLiteral("command8"), false);
        names.remove(QStringLiteral("command8"));
        QTRY_VERIFY(matches());
        controller.setMode(QStringLiteral("hardware"));
        names.clear();
        QTRY_VERIFY(matches());
    }

    void nativePair()
    {
        if (!qEnvironmentVariableIsSet("ASTRO_TEST_MOCK_MIDI"))
            QSKIP("Set ASTRO_TEST_MOCK_MIDI for the isolated native two-process test");
        QProcess child;
        child.start(QCoreApplication::applicationFilePath(), {QStringLiteral("--mock-publisher")});
        QVERIFY(child.waitForStarted(5000));
        QVERIFY(child.waitForReadyRead(5000));
        const auto ready = child.readLine().trimmed();
        QVERIFY2(ready == "Ready", ready.constData());
        ConsoleAppController controller(std::make_unique<IsolatedClient>(child.processId()));
        controller.setMode(QStringLiteral("hardware"));
        QVERIFY(controller.midiInputEndpoints().isEmpty());
        controller.setAllowMockConnections(true);
        QTRY_VERIFY_WITH_TIMEOUT((controller.refreshMidiEndpoints(),
                                  !controller.midiInputEndpoints().isEmpty() && !controller.midiOutputEndpoints().isEmpty()), 5000);
        QVERIFY(!controller.autoConnectHardware());
        QVERIFY(controller.connectHardware(
            controller.midiInputEndpoints().front().toMap().value(QStringLiteral("id")).toString(),
            controller.midiOutputEndpoints().front().toMap().value(QStringLiteral("id")).toString()));
        QVERIFY(controller.connectedToMock());
        QTRY_VERIFY(position(controller) > 0.7);
        QVERIFY(controller.canSendOutput());
        controller.toggleButtonLed(astro::devices::faderport::buttonControlId(
            astro::devices::faderport::FaderPortButton::Play));
        QVERIFY(child.waitForFinished(5000));
        QCOMPARE(child.exitStatus(), QProcess::NormalExit);
        QCOMPARE(child.exitCode(), 0);
        QTRY_VERIFY(!controller.connectedToMock());
    }
};

int main(int argc, char** argv)
{
    QGuiApplication app(argc, argv);
    if (app.arguments().contains(QStringLiteral("--mock-publisher")))
        return publishForClient(app);
    TestMockController tests;
    return QTest::qExec(&tests, argc, argv);
}

#include "test_mock_controller.moc"
