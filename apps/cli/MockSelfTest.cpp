#include "MockSelfTest.h"

#include "AstroController/ConsoleMIDI/VirtualMIDI.h"
#include "AstroController/Devices/FaderPort/FaderPortProtocol.h"

#include <QCoreApplication>
#include <QDeadlineTimer>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QProcess>
#include <QThread>

#include <atomic>

namespace
{
using namespace astro::midi;
namespace fp = astro::devices::faderport;

const QString device = QStringLiteral("faderport");

bool playLit(const QJsonObject& result)
{
    const auto buttons = result.value("state").toObject().value("buttons").toArray();
    for (const auto& item : buttons)
    {
        const auto button = item.toObject();
        if (button.value("id").toString() == fp::buttonControlId(fp::FaderPortButton::Play))
            return button.value("ledOn").toBool();
    }
    return false;
}

// The child owns the publisher. A test never connects to a device by model
// name, a previous process instance, or even a different device in that child.
class Probe
{
public:
    bool run(bool local)
    {
        QStringList args{"serve"};
        if (local)
            args.append("--local");
        child.setProcessChannelMode(QProcess::ForwardedErrorChannel);
        child.start(QCoreApplication::applicationFilePath(), args);
        if (!child.waitForStarted(3000))
            return fail(child.errorString());

        if (local)
        {
            stage = "isolation";
            const auto list = command({{"op", "list"}});
            if (list.value("devices").toArray().size() != 6)
                return fail("Expected six simulated devices");
            for (const auto& row : list.value("devices").toArray())
            {
                if (row.toObject().value("powered").toBool(true)
                    || row.toObject().value("online").toBool(true))
                    return fail("Expected all devices offline at startup");
            }
            if (command({{"op", "hardware"}}, 3000, false).isEmpty())
                return fail("Hardware command accepted");
            checks.append(stage);
        }

        stage = "power";
        const auto power = command({{"op", "power"}, {"device", device}, {"on", true}},
                                   virtualMIDIOpenTimeoutMs() + 3000);
        instance = power.value("instance").toString();
        if (instance.isEmpty() || !power.value("powered").toBool()
            || power.value("online").toBool() == local || power.value("local").toBool() != local)
            return fail("Unexpected publication state");
        checks.append(stage);

        if (!local)
        {
            stage = "discovery";
            client = createPlatformMIDITransport();
            if (!until([&] {
                input.clear();
                output.clear();
                const auto endpoints = client->listEndpoints();
                for (const auto& ep : endpoints)
                {
                    if (ours(ep) && !ep.isOffline)
                        (ep.direction == MIDIDirection::Input ? input : output) = ep.id;
                }
                bool mock = false;
                return MIDIConnectionPolicy::validate(endpoints, input, output, true, &mock) && mock;
            }))
                return fail("Child Mock MIDI pair not discovered");
            checks.append(stage);

            stage = "connect";
            client->setReceiveCallback([flag = received, id = input](const MIDIMessage& msg) {
                if (!msg.isHardwareOrigin && msg.endpointId == id && msg.data == QByteArray::fromHex("e07f5f"))
                    flag->store(true);
            });
            if (!client->openInput(input, &error) || !client->openOutput(output, &error))
                return fail("Cannot open child MIDI pair");
            checks.append(stage);
        }

        if (local)
        {
            stage = "validation";
            if (command({{"op", "fader"}, {"device", device}, {"index", 0}, {"value", -1}},
                        3000, false).isEmpty())
                return fail("Out-of-range fader accepted");
            checks.append(stage);
        }
        stage = "fader";
        const auto moved = command({{"op", "fader"}, {"device", device}, {"index", 0}, {"value", 0.75}});
        if (moved.value("state").toObject().value("faderPosition").toDouble() != 0.75)
            return fail("Unexpected fader position");
        checks.append(stage);
        if (!local)
        {
            stage = "midiInput";
            if (!until([&] { return received->load(); }))
                return fail("Fader MIDI message not received");
            checks.append(stage);

            stage = "ledFeedback";
            if (playLit(moved) || !client->send(QByteArray::fromHex("905e7f"), &error)
                || !until([&] { return playLit(command({{"op", "state"}, {"device", device}})); }))
                return fail("Play LED feedback not observed");
            checks.append(stage);
            client->closeAll();
        }

        stage = "powerOff";
        const auto off = command({{"op", "power"}, {"device", device}, {"on", false}});
        if (off.value("powered").toBool(true))
            return fail("Mock did not power off");
        checks.append(stage);
        if (!local)
        {
            stage = "removal";
            if (!until([&] {
                for (const auto& ep : client->listEndpoints())
                    if (ours(ep))
                        return false;
                return true;
            }))
                return fail("Child MIDI endpoints still present");
            checks.append(stage);
        }
        stage = "shutdown";
        return command({{"op", "shutdown"}}).value("ok").toBool();
    }

    bool finish()
    {
        if (client)
            client->closeAll();
        child.closeWriteChannel();
        if (child.state() != QProcess::NotRunning && !child.waitForFinished(3000))
        {
            child.kill();
            child.waitForFinished(2000);
            return fail("Publisher did not exit after EOF");
        }
        if (child.exitStatus() != QProcess::NormalExit || child.exitCode() != 0)
            return fail("Publisher process failed");
        return true;
    }

    QString stage = "start";
    QString error;
    QJsonArray checks;

private:
    bool ours(const MIDIEndpointInfo& ep) const
    {
        return ep.isMock && ep.isVirtual && !ep.isHardware && ep.mockPid == child.processId()
            && ep.mockInstance == instance && ep.mockDeviceId == device;
    }

    bool fail(const QString& reason)
    {
        if (error.isEmpty())
            error = reason;
        return false;
    }

    template<typename Predicate>
    bool until(Predicate predicate)
    {
        int timeout = 5000;
#ifdef Q_OS_WIN
        // Windows MIDI Services may complete device creation before WinMM
        // finishes publishing both legacy ports.
        if (stage == "discovery" || stage == "removal")
            timeout = 15000;
#endif
        QDeadlineTimer deadline(timeout);
        while (!deadline.hasExpired() && error.isEmpty())
        {
            QCoreApplication::processEvents();
            if (predicate())
                return true;
            QThread::msleep(20);
        }
        return false;
    }

    QJsonObject command(const QJsonObject& object, int timeout = 3000, bool expectOk = true)
    {
        const auto line = QJsonDocument(object).toJson(QJsonDocument::Compact) + '\n';
        if (child.write(line) != line.size())
        {
            fail(child.errorString());
            return {};
        }
        QDeadlineTimer deadline(timeout);
        while (!child.canReadLine())
        {
            if (deadline.hasExpired() || !child.waitForReadyRead(static_cast<int>(deadline.remainingTime())))
            {
                fail("Publisher response unavailable: " + child.errorString());
                return {};
            }
        }
        const auto reply = QJsonDocument::fromJson(child.readLine()).object();
        if (!reply.value("ok").isBool() || reply.value("ok").toBool() != expectOk
            || reply.value("source").toString() != "simulation")
        {
            fail(reply.value("error").toString("Invalid response from publisher"));
            return {};
        }
        return reply;
    }

    QProcess child;
    std::unique_ptr<IMIDITransport> client;
    std::shared_ptr<std::atomic_bool> received = std::make_shared<std::atomic_bool>(false);
    QString instance;
    QString input;
    QString output;
};
} // namespace

QJsonObject runMockSelfTest(bool local)
{
    QElapsedTimer timer;
    timer.start();
    Probe probe;
    const bool passed = probe.run(local);
    const bool ok = probe.finish() && passed;
    QJsonObject result{{"ok", ok}, {"local", local}, {"source", "simulation"}, {"device", device},
                       {"stage", ok ? QStringLiteral("complete") : probe.stage},
                       {"elapsedMs", timer.elapsed()}, {"checks", probe.checks}};
    if (!ok)
        result.insert("error", probe.error);
    return result;
}
