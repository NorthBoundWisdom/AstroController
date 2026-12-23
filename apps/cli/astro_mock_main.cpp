#include "MockSelfTest.h"

#include "AstroController/ConsoleMIDI/VirtualMIDI.h"
#include "AstroController/ConsoleUI/ConsoleAppController.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>
#include <cstdio>
#include <thread>

namespace
{
using namespace astro;
using namespace astro::midi;

// Local simulation consumes outgoing messages in memory. It never creates
// native endpoints and the response explicitly reports online=false.
class LocalPort final : public IVirtualMIDIDevice
{
public:
    bool open(const QString&, const QString&, ReceiveCallback, QString*) override { return true; }
    bool send(const QByteArray&, QString*) override { return true; }
    void close() override {}
};

QJsonObject failure(const QString& error)
{
    return {{"ok", false}, {"error", error}};
}

QJsonObject stateFor(const ui::ConsoleAppController& controller)
{
    const auto id = controller.activeDeviceId();
    if (id == "faderport")
        return QJsonObject::fromVariantMap(controller.faderPortState());
    if (id == "xtouch-one")
        return QJsonObject::fromVariantMap(controller.xTouchOneState());
    if (id == "xtouch-compact")
        return QJsonObject::fromVariantMap(controller.xTouchCompactState());
    if (id == "bcr2000")
        return QJsonObject::fromVariantMap(controller.bcr2000State());
    if (id == "command8")
        return QJsonObject::fromVariantMap(controller.command8State());
    return QJsonObject::fromVariantMap(controller.miraboxState());
}

class Session
{
public:
    explicit Session(bool local)
        : local_(local)
        , controller_(std::make_unique<LoopbackVirtualTransport>(false), nullptr,
                      [local]() -> std::unique_ptr<IVirtualMIDIDevice> {
                          if (local)
                              return std::make_unique<LocalPort>();
                          return createVirtualMIDIDevice();
                      })
    {}

    QJsonObject handle(const QJsonObject& request)
    {
        const auto op = request.value("op").toString();
        if (op == "shutdown" && request.size() == 1)
        {
            done = true;
            return {};
        }
        if (op == "list" && request.size() == 1)
        {
            QJsonArray devices;
            for (const auto& entry : controller_.availableDevices())
            {
                const auto info = QJsonObject::fromVariantMap(entry.toMap());
                auto row = power(info.value("id").toString());
                row.insert("id", info.value("id"));
                row.insert("name", info.value("name"));
                devices.append(row);
            }
            return {{"devices", devices}};
        }
        const auto device = request.value("device").toString();
        if (!controller_.mockPowerStates().contains(device))
            return failure("Expected a device id from list");

        controller_.selectDevice(device);
        if (op == "power" && request.size() == 3 && request.value("on").isBool())
        {
            controller_.setMockPower(device, request.value("on").toBool());
        }
        else if (op == "state" && request.size() == 2)
        {
            // Available even when powered off, including after publication errors.
        }
        else
        {
            const auto status = power(device);
            if (!status.value("powered").toBool())
                return failure("Device is powered off");
            if (!status.value("error").toString().isEmpty())
                return failure(status.value("error").toString());

            const auto state = stateFor(controller_);
            const auto index = request.value("index").toInt(-1);
            const auto value = request.value("value").toDouble(-1);
            const auto ticks = request.value("delta").toInt();
            const bool single = device == "faderport" || device == "xtouch-one";
            const auto strips = state.value("strips").toArray().size();
            const auto faders = single ? 1 : strips + state.value("faders").toArray().size();
            const auto encoders = single ? 1 : strips + state.value("encoders").toArray().size()
                + state.value("topEncoders").toArray().size() + state.value("lowerEncoders").toArray().size();
            if (request.size() != 4)
                return failure("Invalid command or fields");
            if (op == "button" && request.value("pressed").isBool())
            {
                const auto id = request.value("id").toString();
                const auto buttons = state.value(device == "mirabox-m18" ? "keys" : "buttons").toArray();
                if (id.isEmpty() || std::none_of(buttons.begin(), buttons.end(), [&](const QJsonValue& row) {
                        return row.toObject().value("id").toString() == id;
                    }))
                    return failure("Unknown button id");
                controller_.pressButton(id, request.value("pressed").toBool());
            }
            else if (op == "fader" && index >= 0 && index < faders && value >= 0 && value <= 1)
            {
                controller_.setFader(index, value);
            }
            else if (op == "encoder" && index >= 0 && index < encoders
                     && ticks != 0 && ticks >= -63 && ticks <= 63)
            {
                // Relative encoders use ten steps per UI unit. Absolute encoders use 7-bit values.
                controller_.nudgeEncoder(index, ticks / (single || strips ? 10.0 : 127.0));
            }
            else
            {
                return failure("Invalid command, control index or value");
            }
        }
        auto result = power(device);
        result.insert("device", device);
        result.insert("state", stateFor(controller_));
        if (!result.value("error").toString().isEmpty())
            result.insert("ok", false);
        return result;
    }

    bool done = false;

private:
    QJsonObject power(const QString& device) const
    {
        auto row = QJsonObject::fromVariantMap(controller_.mockPowerStates().value(device).toMap());
        if (local_ || device == "mirabox-m18")
        {
            row.insert("online", false);
            row.insert("portName", "");
        }
        return row;
    }

    const bool local_;
    ui::ConsoleAppController controller_;
};

bool writeLine(const QJsonObject& reply)
{
    const auto bytes = QJsonDocument(reply).toJson(QJsonDocument::Compact) + '\n';
    return std::fwrite(bytes.constData(), 1, bytes.size(), stdout) == size_t(bytes.size())
        && std::fflush(stdout) == 0;
}

int serve(QCoreApplication& app, bool local)
{
    Session session(local);
    // Keep the Qt event loop free for native MIDI callbacks while stdin waits.
    // A single blocking handoff prevents an unbounded queue of pending requests.
    std::thread input([&] {
        constexpr qsizetype limit = 8192;
        QByteArray line;
        int status = 0;
        for (;;)
        {
            const int ch = std::fgetc(stdin);
            if (ch == EOF && line.isEmpty())
                break;
            if (ch != EOF && ch != '\n')
            {
                if (line.size() <= limit)
                    line.append(static_cast<char>(ch));
                continue;
            }

            QJsonObject reply;
            bool done = false;
            QMetaObject::invokeMethod(&app, [&] {
                const auto doc = QJsonDocument::fromJson(line);
                if (line.size() > limit)
                    reply = failure("Request exceeds 8192 bytes");
                else if (!doc.isObject())
                    reply = failure("Expected JSON object");
                else
                    reply = session.handle(doc.object());
                if (!reply.contains("ok"))
                    reply.insert("ok", true);
                reply.insert("local", local);
                reply.insert("source", "simulation");
                reply.insert("instance", MIDIConnectionPolicy::instanceId());
                done = session.done;
            }, Qt::BlockingQueuedConnection);
            if (!writeLine(reply))
            {
                status = 1;
                break;
            }
            if (done || ch == EOF)
                break;
            line.clear();
        }
        if (std::ferror(stdin))
            status = 1;
        QMetaObject::invokeMethod(&app, [status] { QCoreApplication::exit(status); }, Qt::QueuedConnection);
    });
    const int result = app.exec();
    input.join();
    return result;
}
} // namespace

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    auto args = app.arguments().mid(1);
    const bool local = args.removeOne("--local");
    if (args == QStringList{"serve"})
        return serve(app, local);
    if (args == QStringList{"self-test"})
    {
        const auto report = runMockSelfTest(local);
        return writeLine(report) && report.value("ok").toBool() ? 0 : 1;
    }
    const bool help = args == QStringList{"--help"} || args == QStringList{"-h"};
    std::fputs("Usage: astro-mock serve|self-test [--local]\n"
               "serve reads one JSON object per line. Operations:\n"
               "  list, shutdown, state(device), power(device,on), button(device,id,pressed),\n"
               "  fader(device,index,value 0..1), encoder(device,index,delta +/-1..63)\n"
               "Use zero-based indices. --local suppresses system MIDI publication.\n",
               help ? stdout : stderr);
    return help ? 0 : 2;
}
