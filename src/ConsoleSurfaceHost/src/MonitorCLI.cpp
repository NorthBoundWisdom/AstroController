#include "AstroController/ConsoleSurfaceHost/MonitorCLI.h"

#include "AstroController/ConsoleMIDI/DeviceMatcher.h"

#include <QDateTime>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QUuid>

#include <cstring>

namespace astro::host
{

using namespace astro::capture;
using namespace astro::midi;
using namespace astro::plugins;

namespace
{

QString directionToString(MIDIDirection dir)
{
    return dir == MIDIDirection::Input ? QStringLiteral("input") : QStringLiteral("output");
}

ControlProfile normalizeSessionProfile(ControlProfile profile, Origin origin)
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

} // namespace

MonitorCLI::MonitorCLI(
    std::shared_ptr<ISurfaceDeviceAdapter> adapter,
    IMIDITransport* transport)
    : adapter_(std::move(adapter))
    , transport_(transport)
{
}

MonitorCLI::~MonitorCLI()
{
    stopRecord();
}

QString MonitorCLI::usage(const QString& programName)
{
    return QStringLiteral(
               "usage: %1 <subcommand> [options]\n"
               "subcommands:\n"
               "  list [--json]\n"
               "  probe [--include-virtual] [--json]\n"
               "  show\n"
               "  record --out <capture.jsonl> [--input <endpoint-id>] [--mode <mode>] "
               "[--include-virtual]\n"
               "  session [--origin simulation|hardware] [--write]\n")
        .arg(programName);
}

QJsonObject MonitorCLI::endpointToJson(const MIDIEndpointInfo& ep)
{
    QJsonObject obj{
        {QStringLiteral("id"), ep.id},
        {QStringLiteral("name"), ep.name},
        {QStringLiteral("manufacturer"), ep.manufacturer},
        {QStringLiteral("model"), ep.model},
        {QStringLiteral("direction"), directionToString(ep.direction)},
        {QStringLiteral("isVirtual"), ep.isVirtual},
        {QStringLiteral("isHardware"), ep.isHardware},
        {QStringLiteral("isOffline"), ep.isOffline},
        {QStringLiteral("isMock"), ep.isMock},
    };
    if (!ep.deviceId.isEmpty())
    {
        obj.insert(QStringLiteral("deviceId"), ep.deviceId);
    }
    if (ep.isMock)
    {
        obj.insert(QStringLiteral("mockDeviceId"), ep.mockDeviceId);
        obj.insert(QStringLiteral("mockInstance"), ep.mockInstance);
        obj.insert(QStringLiteral("mockPid"), static_cast<qint64>(ep.mockPid));
    }
    return obj;
}

QJsonObject MonitorCLI::matchRuleToJson(const DeviceMatchRule& rule)
{
    auto toArr = [](const QStringList& list) {
        QJsonArray arr;
        for (const QString& item : list)
        {
            arr.append(item);
        }
        return arr;
    };

    QJsonObject obj{
        {QStringLiteral("nameSubstrings"), toArr(rule.nameSubstrings)},
        {QStringLiteral("manufacturerSubstrings"), toArr(rule.manufacturerSubstrings)},
        {QStringLiteral("excludeSubstrings"), toArr(rule.excludeSubstrings)},
        {QStringLiteral("excludeVirtual"), rule.excludeVirtual},
        {QStringLiteral("requireHardware"), rule.requireHardware},
        {QStringLiteral("excludeOffline"), rule.excludeOffline},
    };
    if (rule.requiredDirection.has_value())
    {
        obj.insert(QStringLiteral("requiredDirection"), directionToString(*rule.requiredDirection));
    }
    return obj;
}

int MonitorCLI::run(
    const QStringList& args,
    QString& stdoutOut,
    QString& stderrOut,
    std::FILE* sessionIn,
    std::FILE* sessionOut)
{
    stdoutOut.clear();
    stderrOut.clear();

    if (args.isEmpty())
    {
        stderrOut = usage();
        return 2;
    }

    const QString subcommand = args.first();
    const QStringList subArgs = args.mid(1);

    if (subcommand == QLatin1String("list"))
    {
        bool jsonOutput = false;
        for (const QString& arg : subArgs)
        {
            if (arg == QLatin1String("--json"))
            {
                jsonOutput = true;
            }
            else
            {
                stderrOut = QStringLiteral("Unknown option for list: %1\n").arg(arg) + usage();
                return 2;
            }
        }
        return runList(jsonOutput, stdoutOut, stderrOut);
    }

    if (subcommand == QLatin1String("probe"))
    {
        bool includeVirtual = false;
        bool jsonOutput = false;
        for (const QString& arg : subArgs)
        {
            if (arg == QLatin1String("--include-virtual"))
            {
                includeVirtual = true;
            }
            else if (arg == QLatin1String("--json"))
            {
                jsonOutput = true;
            }
            else
            {
                stderrOut = QStringLiteral("Unknown option for probe: %1\n").arg(arg) + usage();
                return 2;
            }
        }
        return runProbe(includeVirtual, jsonOutput, stdoutOut, stderrOut);
    }

    if (subcommand == QLatin1String("show"))
    {
        if (!subArgs.isEmpty())
        {
            stderrOut = QStringLiteral("show takes no extra arguments\n") + usage();
            return 2;
        }
        return runShow(stdoutOut, stderrOut);
    }

    if (subcommand == QLatin1String("record"))
    {
        return runRecordSubcommand(subArgs, stdoutOut, stderrOut, sessionIn);
    }

    if (subcommand == QLatin1String("session"))
    {
        return runSessionSubcommand(subArgs, stdoutOut, stderrOut, sessionIn, sessionOut);
    }

    stderrOut = QStringLiteral("Unknown subcommand: %1\n").arg(subcommand) + usage();
    return 2;
}

int MonitorCLI::runList(bool jsonOutput, QString& stdoutOut, QString& stderrOut) const
{
    stdoutOut.clear();
    stderrOut.clear();

    if (transport_ == nullptr)
    {
        stderrOut = QStringLiteral("No MIDI transport configured.\n");
        return 2;
    }

    // Strictly read-only discovery: never opens any port or transmits bytes.
    const std::vector<MIDIEndpointInfo> endpoints = transport_->listEndpoints();

    if (jsonOutput)
    {
        QJsonArray arr;
        for (const auto& ep : endpoints)
        {
            arr.append(endpointToJson(ep));
        }
        const QJsonObject root{
            {QStringLiteral("count"), static_cast<int>(endpoints.size())},
            {QStringLiteral("endpoints"), arr},
        };
        stdoutOut = QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Indented));
        return 0;
    }

    QStringList lines;
    for (const auto& ep : endpoints)
    {
        lines.append(QStringLiteral("[%1] %2  name=\"%3\"  manufacturer=\"%4\"  origin=%5  status=%6")
                         .arg(directionToString(ep.direction))
                         .arg(ep.id)
                         .arg(ep.name)
                         .arg(ep.manufacturer)
                         .arg(ep.isHardware ? QStringLiteral("hardware") : QStringLiteral("virtual"))
                         .arg(ep.isOffline ? QStringLiteral("offline") : QStringLiteral("online")));
    }
    if (lines.isEmpty())
    {
        stdoutOut = QStringLiteral("No MIDI endpoints found.\n");
    }
    else
    {
        stdoutOut = lines.join(QLatin1Char('\n')) + QLatin1Char('\n');
    }
    return 0;
}

int MonitorCLI::runProbe(
    bool includeVirtual,
    bool jsonOutput,
    QString& stdoutOut,
    QString& stderrOut) const
{
    stdoutOut.clear();
    stderrOut.clear();

    if (adapter_ == nullptr || transport_ == nullptr)
    {
        stderrOut = QStringLiteral("MonitorCLI requires both a device adapter and MIDI transport.\n");
        return 2;
    }

    const DeviceDescriptor desc = adapter_->descriptor();
    DeviceMatchRule rule = desc.matchRule;
    if (includeVirtual)
    {
        rule.excludeVirtual = false;
        rule.requireHardware = false;
    }

    const std::vector<MIDIEndpointInfo> allEndpoints = transport_->listEndpoints();
    const std::vector<MIDIEndpointInfo> matched = DeviceMatcher::match(allEndpoints, rule);

    if (jsonOutput)
    {
        QJsonArray arr;
        for (const auto& ep : matched)
        {
            auto info = endpointToJson(ep);
            if (ep.direction == astro::midi::MIDIDirection::Input)
            {
                if (const auto verified = adapter_->physicalInputVerified(ep))
                {
                    if (!ep.physicalDeviceId.isEmpty())
                        info.insert(QStringLiteral("deviceId"), ep.physicalDeviceId);
                    info.insert(QStringLiteral("physicalPortVerified"), *verified);
                    info.insert(QStringLiteral("usbVendorId"), ep.usbVendorId);
                    info.insert(QStringLiteral("usbProductId"), ep.usbProductId);
                    info.insert(QStringLiteral("portIndex"), ep.portIndex);
                }
            }
            arr.append(info);
        }
        const QJsonObject root{
            {QStringLiteral("deviceId"), desc.id},
            {QStringLiteral("displayName"), desc.displayName},
            {QStringLiteral("matchedCount"), static_cast<int>(matched.size())},
            {QStringLiteral("endpoints"), arr},
        };
        stdoutOut = QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Indented));
    }
    else
    {
        QStringList lines;
        lines.append(QStringLiteral("probe %1 (%2): %3 matched endpoint(s)")
                         .arg(desc.id, desc.displayName)
                         .arg(matched.size()));
        for (const auto& ep : matched)
        {
            lines.append(QStringLiteral("  [%1] %2  \"%3\"")
                             .arg(directionToString(ep.direction), ep.id, ep.name));
        }
        stdoutOut = lines.join(QLatin1Char('\n')) + QLatin1Char('\n');
    }

    return matched.empty() ? 1 : 0;
}

int MonitorCLI::runShow(QString& stdoutOut, QString& stderrOut) const
{
    stdoutOut.clear();
    stderrOut.clear();

    if (adapter_ == nullptr)
    {
        stderrOut = QStringLiteral("No device adapter configured.\n");
        return 2;
    }

    const DeviceDescriptor desc = adapter_->descriptor();
    const QJsonObject root{
        {QStringLiteral("id"), desc.id},
        {QStringLiteral("displayName"), desc.displayName},
        {QStringLiteral("matchRule"), matchRuleToJson(desc.matchRule)},
        {QStringLiteral("controlProfile"), desc.controlProfile.toJson()},
        {QStringLiteral("workspaceProfile"), desc.workspaceProfile.toJson()},
        {QStringLiteral("stateSnapshot"), adapter_->stateSnapshot()},
    };

    stdoutOut = QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return 0;
}

bool MonitorCLI::beginRecord(
    const QString& outputPath,
    const QString& inputEndpointId,
    const QString& mode,
    bool allowVirtual,
    QString* errorOut)
{
    if (adapter_ == nullptr || transport_ == nullptr)
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("MonitorCLI requires both adapter and transport.");
        }
        return false;
    }

    stopRecord();

    const DeviceDescriptor desc = adapter_->descriptor();
    const std::vector<MIDIEndpointInfo> endpoints = transport_->listEndpoints();

    QString targetEndpointId = inputEndpointId;
    QString targetEndpointName;

    if (targetEndpointId.isEmpty())
    {
        DeviceMatchRule rule = desc.matchRule;
        rule.requiredDirection = MIDIDirection::Input;
        if (allowVirtual)
        {
            rule.excludeVirtual = false;
            rule.requireHardware = false;
        }
        const auto matched = DeviceMatcher::match(endpoints, rule);
        if (matched.empty())
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("No matching input MIDI endpoint found for recording.");
            }
            return false;
        }
        targetEndpointId = matched.front().id;
        targetEndpointName = matched.front().name;
    }
    else
    {
        bool found = false;
        for (const auto& ep : endpoints)
        {
            if (ep.id == targetEndpointId && ep.direction == MIDIDirection::Input && !ep.isMock)
            {
                found = true;
                targetEndpointName = ep.name;
                break;
            }
        }
        if (!found)
        {
            if (errorOut != nullptr)
            {
                *errorOut =
                    QStringLiteral("Input MIDI endpoint '%1' not found.").arg(targetEndpointId);
            }
            return false;
        }
    }

    CaptureHeader header;
    header.device = desc.id;
    header.sessionId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    header.startedAtIso = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    header.mode = mode.isEmpty() ? QStringLiteral("observe") : mode;
    header.endpointNames = {targetEndpointName};
    header.formatVersion = 1;

    {
        std::lock_guard<std::mutex> lock(recordMutex_);
        if (!captureWriter_.open(outputPath, header, errorOut))
        {
            return false;
        }
        recordedCount_.store(0);
        recording_ = true;
    }

    transport_->setReceiveCallback([this](const MIDIMessage& msg) {
        QString summary;
        if (adapter_ != nullptr)
        {
            const auto decoded = adapter_->handleIncomingHardwareMIDI(msg.data, msg.timestampMs);
            if (decoded.has_value())
            {
                summary = decoded->controlId;
            }
        }

        std::lock_guard<std::mutex> lock(recordMutex_);
        if (recording_ && captureWriter_.isOpen())
        {
            if (captureWriter_.appendMessage(
                    QStringLiteral("in"),
                    msg.data,
                    msg.timestampMs,
                    summary))
            {
                recordedCount_.fetch_add(1);
            }
        }
    });

    // Read-only capture: open ONLY the input endpoint, NEVER open output.
    QString openErr;
    if (!transport_->openInput(targetEndpointId, &openErr))
    {
        transport_->setReceiveCallback(nullptr);
        std::lock_guard<std::mutex> lock(recordMutex_);
        captureWriter_.close();
        recording_ = false;
        if (errorOut != nullptr)
        {
            *errorOut = openErr;
        }
        return false;
    }

    return true;
}

qint64 MonitorCLI::stopRecord()
{
    if (transport_ != nullptr)
    {
        transport_->setReceiveCallback(nullptr);
        if (transport_->isInputOpen())
        {
            transport_->closeAll();
        }
    }

    std::lock_guard<std::mutex> lock(recordMutex_);
    const qint64 count = captureWriter_.recordCount();
    if (captureWriter_.isOpen())
    {
        captureWriter_.flush();
        captureWriter_.close();
    }
    recording_ = false;
    return count;
}

bool MonitorCLI::isRecording() const
{
    std::lock_guard<std::mutex> lock(recordMutex_);
    return recording_;
}

int MonitorCLI::runRecordSubcommand(
    const QStringList& subArgs,
    QString& stdoutOut,
    QString& stderrOut,
    std::FILE* in)
{
    QString outputPath;
    QString inputEndpointId;
    QString mode = QStringLiteral("observe");
    bool includeVirtual = false;

    for (int i = 0; i < subArgs.size(); ++i)
    {
        const QString& arg = subArgs.at(i);
        if (arg == QLatin1String("--out") || arg == QLatin1String("--output"))
        {
            if (i + 1 >= subArgs.size())
            {
                stderrOut = QStringLiteral("Missing path after %1\n").arg(arg);
                return 2;
            }
            outputPath = subArgs.at(++i);
        }
        else if (arg == QLatin1String("--input"))
        {
            if (i + 1 >= subArgs.size())
            {
                stderrOut = QStringLiteral("Missing endpoint ID after --input\n");
                return 2;
            }
            inputEndpointId = subArgs.at(++i);
        }
        else if (arg == QLatin1String("--mode"))
        {
            if (i + 1 >= subArgs.size())
            {
                stderrOut = QStringLiteral("Missing value after --mode\n");
                return 2;
            }
            mode = subArgs.at(++i);
        }
        else if (arg == QLatin1String("--include-virtual"))
        {
            includeVirtual = true;
        }
        else
        {
            stderrOut = QStringLiteral("Unknown option for record: %1\n").arg(arg) + usage();
            return 2;
        }
    }

    if (outputPath.isEmpty())
    {
        stderrOut = QStringLiteral("record requires --out <capture.jsonl>\n") + usage();
        return 2;
    }

    QString err;
    if (!beginRecord(outputPath, inputEndpointId, mode, includeVirtual, &err))
    {
        stderrOut = err + QLatin1Char('\n');
        return 1;
    }

    if (in != nullptr)
    {
        char lineBuf[256];
        while (std::fgets(lineBuf, static_cast<int>(sizeof(lineBuf)), in) != nullptr)
        {
            const QString line = QString::fromUtf8(lineBuf).trimmed();
            if (line == QLatin1String("quit") || line == QLatin1String("stop"))
            {
                break;
            }
        }
    }

    const qint64 count = stopRecord();
    stdoutOut = QStringLiteral("recorded %1 message(s) to %2\n").arg(count).arg(outputPath);
    return 0;
}

int MonitorCLI::runSessionSubcommand(
    const QStringList& subArgs,
    QString& stdoutOut,
    QString& stderrOut,
    std::FILE* in,
    std::FILE* out)
{
    Origin origin = Origin::Simulation;
    bool allowWrite = false;

    for (int i = 0; i < subArgs.size(); ++i)
    {
        const QString& arg = subArgs.at(i);
        if (arg == QLatin1String("--write"))
        {
            allowWrite = true;
        }
        else if (arg == QLatin1String("--origin"))
        {
            if (i + 1 >= subArgs.size())
            {
                stderrOut = QStringLiteral("Missing value after --origin\n");
                return 2;
            }
            const auto parsedOrigin = originFromString(subArgs.at(++i));
            if (!parsedOrigin.has_value())
            {
                stderrOut = QStringLiteral("Invalid --origin (expected simulation or hardware)\n");
                return 2;
            }
            origin = *parsedOrigin;
        }
        else
        {
            stderrOut = QStringLiteral("Unknown option for session: %1\n").arg(arg) + usage();
            return 2;
        }
    }

    if (in == nullptr || out == nullptr)
    {
        stderrOut = QStringLiteral("session requires valid input and output streams.\n");
        return 2;
    }

    const int rc = runSession(in, out, origin, allowWrite);
    if (rc == 0)
    {
        stdoutOut = QStringLiteral("session closed\n");
    }
    return rc;
}

QJsonObject MonitorCLI::handleSessionCommand(
    SurfaceControlSession& session,
    const QJsonObject& commandObj,
    bool allowWrite,
    qint64 nowMs,
    bool& shouldQuit)
{
    shouldQuit = false;
    const QString cmd = commandObj.value(QStringLiteral("command")).toString().trimmed();
    if (cmd.isEmpty())
    {
        return QJsonObject{
            {QStringLiteral("ok"), false},
            {QStringLiteral("error"), QStringLiteral("missing_command")},
        };
    }

    if (cmd == QLatin1String("ping"))
    {
        return QJsonObject{
            {QStringLiteral("ok"), true},
            {QStringLiteral("command"), QStringLiteral("ping")},
            {QStringLiteral("pong"), true},
            {QStringLiteral("server_time_ms"), nowMs},
        };
    }

    if (cmd == QLatin1String("quit"))
    {
        shouldQuit = true;
        return QJsonObject{
            {QStringLiteral("ok"), true},
            {QStringLiteral("command"), QStringLiteral("quit")},
        };
    }

    if (cmd == QLatin1String("describe"))
    {
        QJsonObject result = session.discovery().toJson();
        if (adapter_ != nullptr)
        {
            const DeviceDescriptor desc = adapter_->descriptor();
            result.insert(QStringLiteral("device_id"), desc.id);
            result.insert(QStringLiteral("display_name"), desc.displayName);
        }
        return QJsonObject{
            {QStringLiteral("ok"), true},
            {QStringLiteral("command"), QStringLiteral("describe")},
            {QStringLiteral("result"), result},
        };
    }

    if (cmd == QLatin1String("state"))
    {
        if (session.origin() == Origin::Simulation)
        {
            (void)session.expireDueHolds(
                nowMs,
                sessionWriterId(session, QStringLiteral("monitor.session")));
        }
        auto snap = session.snapshot(nowMs);
        if (!snap)
        {
            return QJsonObject{
                {QStringLiteral("ok"), false},
                {QStringLiteral("command"), QStringLiteral("state")},
                {QStringLiteral("error"), snap.error().effectiveCode()},
            };
        }
        QJsonObject result = snap.value().toJson();
        if (adapter_ != nullptr)
        {
            result.insert(QStringLiteral("adapter_state"), adapter_->stateSnapshot());
        }
        return QJsonObject{
            {QStringLiteral("ok"), true},
            {QStringLiteral("command"), QStringLiteral("state")},
            {QStringLiteral("result"), result},
        };
    }

    if (cmd == QLatin1String("events"))
    {
        const QString afterSeq = commandObj.contains(QStringLiteral("after_sequence"))
            ? commandObj.value(QStringLiteral("after_sequence")).toString()
            : QStringLiteral("0");
        const int limit = commandObj.contains(QStringLiteral("limit"))
            ? commandObj.value(QStringLiteral("limit")).toInt(100)
            : 100;

        auto page = session.events(
            session.expected().instanceId,
            session.expected().epoch,
            afterSeq,
            limit,
            nowMs);
        if (!page)
        {
            return QJsonObject{
                {QStringLiteral("ok"), false},
                {QStringLiteral("command"), QStringLiteral("events")},
                {QStringLiteral("error"), page.error().effectiveCode()},
            };
        }
        return QJsonObject{
            {QStringLiteral("ok"), true},
            {QStringLiteral("command"), QStringLiteral("events")},
            {QStringLiteral("result"), page.value().toJson()},
        };
    }

    if (cmd == QLatin1String("set_input"))
    {
        // Hardware origin unconditionally refuses remote input (D35).
        if (session.origin() == Origin::Hardware || !allowWrite)
        {
            return QJsonObject{
                {QStringLiteral("ok"), false},
                {QStringLiteral("command"), QStringLiteral("set_input")},
                {QStringLiteral("error"), QStringLiteral("permission_denied")},
            };
        }

        const QString controlId = commandObj.value(QStringLiteral("control_id")).toString();
        if (controlId.isEmpty() || !commandObj.contains(QStringLiteral("value")))
        {
            return QJsonObject{
                {QStringLiteral("ok"), false},
                {QStringLiteral("command"), QStringLiteral("set_input")},
                {QStringLiteral("error"), QStringLiteral("invalid_argument")},
            };
        }

        QString encoding = commandObj.value(QStringLiteral("encoding")).toString();
        if (encoding.isEmpty())
        {
            const ControlDescriptor* ctrl = session.profile().findControl(controlId);
            if (ctrl != nullptr)
            {
                encoding = toQString(ctrl->encoding);
            }
            else
            {
                encoding = QStringLiteral("scalar");
            }
        }

        ControlInputRequest req;
        req.expected = session.expected();
        req.expectedSequence = commandObj.contains(QStringLiteral("expected_sequence"))
            ? commandObj.value(QStringLiteral("expected_sequence")).toString()
            : QString::number(session.sequence());
        req.controlId = controlId;
        req.encoding = encoding;
        req.value = commandObj.value(QStringLiteral("value"));

        SessionCallAuth auth;
        auth.allowWrite = allowWrite;
        auth.allowAdmin = false;
        auth.writerId = sessionWriterId(session, QStringLiteral("monitor.session"));

        auto ev = session.setInput(req, nowMs, auth);
        if (!ev)
        {
            return QJsonObject{
                {QStringLiteral("ok"), false},
                {QStringLiteral("command"), QStringLiteral("set_input")},
                {QStringLiteral("error"), ev.error().effectiveCode()},
            };
        }

        if (adapter_ != nullptr)
        {
            adapter_->applyLocalSimulatedInput(ev.value().controlId, ev.value().value);
        }

        return QJsonObject{
            {QStringLiteral("ok"), true},
            {QStringLiteral("command"), QStringLiteral("set_input")},
            {QStringLiteral("result"), ev.value().toJson()},
        };
    }

    return QJsonObject{
        {QStringLiteral("ok"), false},
        {QStringLiteral("command"), cmd},
        {QStringLiteral("error"), QStringLiteral("unknown_command")},
    };
}

int MonitorCLI::runSession(
    std::FILE* in,
    std::FILE* out,
    Origin origin,
    bool allowWrite)
{
    if (in == nullptr || out == nullptr || adapter_ == nullptr)
    {
        return 2;
    }

    const DeviceDescriptor desc = adapter_->descriptor();
    SurfaceControlSessionConfig cfg;
    cfg.instanceId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    cfg.epoch = QUuid::createUuid().toString(QUuid::WithoutBraces);
    cfg.origin = origin;
    cfg.clockMode = ClockMode::Stepped;
    cfg.profile = normalizeSessionProfile(desc.controlProfile, origin);

    auto sessionRes = SurfaceControlSession::create(cfg);
    if (!sessionRes)
    {
        return 2;
    }
    SurfaceControlSession session = sessionRes.takeValue();

    QElapsedTimer timer;
    timer.start();

    QByteArray lineBuffer;
    char chunk[4096];

    auto processLine = [&](const QByteArray& trimmedLine) -> bool {
        const qint64 nowMs = timer.elapsed();
        QJsonParseError parseError{};
        const QJsonDocument doc = QJsonDocument::fromJson(trimmedLine, &parseError);

        QJsonObject response;
        bool shouldQuit = false;
        if (parseError.error != QJsonParseError::NoError || !doc.isObject())
        {
            response = QJsonObject{
                {QStringLiteral("ok"), false},
                {QStringLiteral("error"), QStringLiteral("parse_error")},
            };
        }
        else
        {
            response = handleSessionCommand(session, doc.object(), allowWrite, nowMs, shouldQuit);
        }

        QByteArray encoded = QJsonDocument(response).toJson(QJsonDocument::Compact);
        encoded.append('\n');
        std::fwrite(encoded.constData(), 1, static_cast<std::size_t>(encoded.size()), out);
        std::fflush(out);
        return shouldQuit;
    };

    while (std::fgets(chunk, static_cast<int>(sizeof(chunk)), in) != nullptr)
    {
        const std::size_t len = std::strlen(chunk);
        const bool hasNewline = (len > 0 && chunk[len - 1] == '\n');
        lineBuffer.append(chunk, static_cast<qsizetype>(len));

        if (!hasNewline)
        {
            continue;
        }

        const QByteArray trimmed = lineBuffer.trimmed();
        lineBuffer.clear();

        if (trimmed.isEmpty())
        {
            continue;
        }

        if (processLine(trimmed))
        {
            break;
        }
    }

    if (!lineBuffer.trimmed().isEmpty())
    {
        processLine(lineBuffer.trimmed());
    }

    return 0;
}

QString sessionWriterId(const SurfaceControlSession& session, const QString& preferred)
{
    return session.profile().capabilities.contains(QStringLiteral("events.writer_id"))
        ? preferred
        : QString{};
}

} // namespace astro::host
