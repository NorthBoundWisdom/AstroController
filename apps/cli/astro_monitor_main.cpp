#include "DeviceAdapterRegistry.h"

#include "AstroController/ConsoleMIDI/MIDITransport.h"
#include "AstroController/ConsoleSurfaceHost/MonitorCLI.h"
#include "AstroController/Devices/Command8/Command8NativeSession.h"
#include "AstroController/Devices/FaderPort/FaderPortNativeSession.h"
#include "AstroController/Devices/XTouchOne/XTouchOneNativeSession.h"
#include "AstroController/SurfacePlugins/SurfaceControlSession.h"

#include <QCoreApplication>
#include <QString>
#include <QStringList>

#include <cstdio>
#include <memory>

namespace
{

void printUsage(std::FILE* stream)
{
    static constexpr const char* kUsage =
        "usage: astro-monitor <subcommand> [options]\n"
        "subcommands:\n"
        "  list     List MIDI endpoints (read-only; never opens ports or sends bytes)\n"
        "  probe    Match MIDI endpoints against the selected device rule\n"
        "  show     Print device descriptor, control/workspace profiles, and state snapshot\n"
        "  record   Record read-only incoming MIDI capture to JSONL\n"
        "  session  Run interactive line-delimited JSON control session over stdin/stdout\n"
        "options:\n"
        "  --device <faderport|xtouch-one|xtouch-compact|bcr2000|command8>  Target surface (default: faderport)\n"
        "  --origin, --source <simulation|hardware>                Session origin (default: simulation)\n"
        "  --loopback                                              Use deterministic LoopbackVirtualTransport\n"
        "  --output, --out <path-or-endpoint-id>                   Output JSONL path (record) or MIDI endpoint ID (session)\n"
        "  --input <endpoint-id>                                   Explicit input MIDI endpoint ID\n"
        "  --mode <mode>                                           Capture mode (record) or Native|MCU / Midi|MidiRel|CChg|CChgRel (session)\n"
        "  --channel <1-16>                                        MIDI channel for native device session (default: 1)\n"
        "  --include-virtual                                       Include virtual endpoints in probe/record\n"
        "  --write                                                 Allow write / hardware display output in session\n"
        "  --allow-recall                                          Allow touch-gated local fader recall in hardware session\n"
        "  --json                                                  Format output as JSON\n"
        "  --help, -h                                              Show this help message\n";
    std::fputs(kUsage, stream);
}

void writeUtf8(std::FILE* stream, const QString& text)
{
    const QByteArray utf8 = text.toUtf8();
    if (!utf8.isEmpty())
    {
        std::fwrite(utf8.constData(), 1, static_cast<std::size_t>(utf8.size()), stream);
        std::fflush(stream);
    }
}

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    const QStringList args = app.arguments().mid(1);

    if (args.isEmpty())
    {
        printUsage(stderr);
        return 2;
    }

    QString subcommand;
    QString deviceId = QStringLiteral("faderport");
    astro::plugins::Origin origin = astro::plugins::Origin::Simulation;
    bool loopback = false;
    bool includeVirtual = false;
    bool jsonOutput = false;
    bool allowWrite = false;
    bool allowRecall = false;
    bool useNativeSession = false;
    bool modeSpecified = false;
    int midiChannel = 1;
    QString outputPath;
    QString inputEndpointId;
    QString recordMode = QStringLiteral("observe");

    for (int i = 0; i < args.size(); ++i)
    {
        const QString& arg = args.at(i);
        if (arg == QLatin1String("--help") || arg == QLatin1String("-h"))
        {
            printUsage(stdout);
            return 0;
        }
        if (arg == QLatin1String("--device"))
        {
            if (i + 1 >= args.size())
            {
                std::fputs("error: missing value after --device\n", stderr);
                printUsage(stderr);
                return 2;
            }
            const QString normalized = astro::cli::normalizeDeviceId(args.at(++i));
            if (normalized.isEmpty())
            {
                writeUtf8(
                    stderr,
                    QStringLiteral("error: unsupported device '%1' (expected: %2)\n")
                        .arg(args.at(i), astro::cli::supportedDeviceIds().join(QStringLiteral(", "))));
                return 2;
            }
            deviceId = normalized;
        }
        else if (arg == QLatin1String("--origin") || arg == QLatin1String("--source"))
        {
            if (i + 1 >= args.size())
            {
                writeUtf8(stderr, QStringLiteral("error: missing value after %1\n").arg(arg));
                printUsage(stderr);
                return 2;
            }
            const auto parsed = astro::plugins::originFromString(args.at(++i));
            if (!parsed.has_value())
            {
                writeUtf8(
                    stderr,
                    QStringLiteral("error: invalid %1 (expected simulation or hardware)\n").arg(arg));
                return 2;
            }
            origin = *parsed;
            if (arg == QLatin1String("--source"))
            {
                useNativeSession = true;
            }
        }
        else if (arg == QLatin1String("--loopback"))
        {
            loopback = true;
        }
        else if (arg == QLatin1String("--include-virtual"))
        {
            includeVirtual = true;
        }
        else if (arg == QLatin1String("--json"))
        {
            jsonOutput = true;
        }
        else if (arg == QLatin1String("--write"))
        {
            allowWrite = true;
        }
        else if (arg == QLatin1String("--allow-recall"))
        {
            allowRecall = true;
            useNativeSession = true;
        }
        else if (arg == QLatin1String("--channel"))
        {
            if (i + 1 >= args.size())
            {
                std::fputs("error: missing value after --channel\n", stderr);
                return 2;
            }
            bool okCh = false;
            const int ch = args.at(++i).toInt(&okCh);
            if (!okCh || ch < 1 || ch > 16)
            {
                std::fputs("error: invalid --channel (expected 1-16)\n", stderr);
                return 2;
            }
            midiChannel = ch;
            useNativeSession = true;
        }
        else if (arg == QLatin1String("--output") || arg == QLatin1String("--out"))
        {
            if (i + 1 >= args.size())
            {
                writeUtf8(stderr, QStringLiteral("error: missing path after %1\n").arg(arg));
                return 2;
            }
            outputPath = args.at(++i);
        }
        else if (arg == QLatin1String("--input"))
        {
            if (i + 1 >= args.size())
            {
                std::fputs("error: missing endpoint ID after --input\n", stderr);
                return 2;
            }
            inputEndpointId = args.at(++i);
        }
        else if (arg == QLatin1String("--mode"))
        {
            if (i + 1 >= args.size())
            {
                std::fputs("error: missing value after --mode\n", stderr);
                return 2;
            }
            recordMode = args.at(++i);
            modeSpecified = true;
        }
        else if (arg.startsWith(QLatin1String("-")))
        {
            writeUtf8(stderr, QStringLiteral("error: unknown option '%1'\n").arg(arg));
            printUsage(stderr);
            return 2;
        }
        else if (subcommand.isEmpty())
        {
            subcommand = arg;
        }
        else
        {
            writeUtf8(stderr, QStringLiteral("error: unexpected positional argument '%1'\n").arg(arg));
            printUsage(stderr);
            return 2;
        }
    }

    if (subcommand.isEmpty())
    {
        std::fputs("error: missing subcommand\n", stderr);
        printUsage(stderr);
        return 2;
    }

    const bool hardwareOrigin = (origin == astro::plugins::Origin::Hardware);
    std::shared_ptr<astro::host::ISurfaceDeviceAdapter> adapter =
        astro::cli::createDeviceAdapter(deviceId, hardwareOrigin);
    if (adapter == nullptr)
    {
        writeUtf8(stderr, QStringLiteral("error: failed to construct adapter for '%1'\n").arg(deviceId));
        return 1;
    }

    std::unique_ptr<astro::midi::IMIDITransport> transport;
    if (loopback)
    {
        auto virtualTransport = std::make_unique<astro::midi::LoopbackVirtualTransport>(false);
        virtualTransport->registerEndpoint(
            astro::cli::makeLoopbackEndpoint(deviceId, astro::midi::MIDIDirection::Input));
        virtualTransport->registerEndpoint(
            astro::cli::makeLoopbackEndpoint(deviceId, astro::midi::MIDIDirection::Output));
        transport = std::move(virtualTransport);
    }
    else
    {
        // Safe read-only platform transport; list/probe never open ports or transmit MIDI bytes.
        transport = astro::midi::createPlatformMIDITransport();
    }

    astro::host::MonitorCLI monitor(std::move(adapter), transport.get());
    QString stdoutOut;
    QString stderrOut;
    int rc = 2;

    if (subcommand == QLatin1String("list"))
    {
        rc = monitor.runList(jsonOutput, stdoutOut, stderrOut);
    }
    else if (subcommand == QLatin1String("probe"))
    {
        rc = monitor.runProbe(includeVirtual || loopback, jsonOutput, stdoutOut, stderrOut);
    }
    else if (subcommand == QLatin1String("show"))
    {
        rc = monitor.runShow(stdoutOut, stderrOut);
    }
    else if (subcommand == QLatin1String("record"))
    {
        QStringList recordArgs;
        recordArgs.append(QStringLiteral("record"));
        if (!outputPath.isEmpty())
        {
            recordArgs.append(QStringLiteral("--out"));
            recordArgs.append(outputPath);
        }
        if (!inputEndpointId.isEmpty())
        {
            recordArgs.append(QStringLiteral("--input"));
            recordArgs.append(inputEndpointId);
        }
        if (!recordMode.isEmpty())
        {
            recordArgs.append(QStringLiteral("--mode"));
            recordArgs.append(recordMode);
        }
        if (includeVirtual || loopback)
        {
            recordArgs.append(QStringLiteral("--include-virtual"));
        }
        rc = monitor.run(recordArgs, stdoutOut, stderrOut, stdin, stdout);
    }
    else if (subcommand == QLatin1String("session"))
    {
        const bool nativeFaderPort = (deviceId == QLatin1String("faderport"))
            && (useNativeSession || modeSpecified || !inputEndpointId.isEmpty() || !outputPath.isEmpty());
        if (nativeFaderPort)
        {
            using astro::devices::faderport::FaderPortNativeSession;
            using astro::devices::faderport::FaderPortNativeSessionConfig;

            if (midiChannel != 1)
            {
                std::fputs("error: FaderPort v2 native session only supports --channel 1\n", stderr);
                return 2;
            }

            FaderPortNativeSessionConfig nativeCfg;
            nativeCfg.isHardware = hardwareOrigin;
            nativeCfg.channel = 1;
            if (modeSpecified)
            {
                const auto parsedMode = FaderPortNativeSession::parseNativeMode(recordMode);
                if (!parsedMode.has_value())
                {
                    std::fputs("error: --mode must be Native or MCU for faderport session\n", stderr);
                    return 2;
                }
                nativeCfg.mode = *parsedMode;
            }
            else
            {
                nativeCfg.mode = astro::devices::faderport::FaderPortProtocolMode::Native;
            }

            if (!nativeCfg.isHardware)
            {
                if (inputEndpointId.isEmpty() && outputPath.isEmpty())
                {
                    if (allowWrite || allowRecall)
                    {
                        std::fputs("error: a simulation session takes no MIDI endpoints or --write\n", stderr);
                        return 2;
                    }
                    nativeCfg.attachMockMidi = false;
                    nativeCfg.allowDisplayWrite = true;
                    nativeCfg.allowRecall = true;
                }
                else
                {
                    if (inputEndpointId.isEmpty())
                    {
                        std::fputs("error: mock MIDI simulation session requires --input <endpoint-id>\n", stderr);
                        return 2;
                    }
                    if (outputPath.isEmpty())
                    {
                        std::fputs("error: mock MIDI simulation session requires paired --output <endpoint-id>\n", stderr);
                        return 2;
                    }
                    if (allowRecall && !allowWrite)
                    {
                        std::fputs("error: --allow-recall requires --write and --output\n", stderr);
                        return 2;
                    }
                    nativeCfg.attachMockMidi = true;
                    nativeCfg.inputEndpointId = inputEndpointId;
                    nativeCfg.outputEndpointId = outputPath;
                    nativeCfg.allowDisplayWrite = allowWrite;
                    nativeCfg.allowRecall = allowRecall;
                }
            }
            else
            {
                if (inputEndpointId.isEmpty())
                {
                    std::fputs("error: hardware session requires --input <endpoint-id>\n", stderr);
                    return 2;
                }
                if (allowWrite && outputPath.isEmpty())
                {
                    std::fputs("error: --write requires --output <endpoint-id>\n", stderr);
                    return 2;
                }
                if (!allowWrite && !outputPath.isEmpty())
                {
                    std::fputs("error: --output requires --write\n", stderr);
                    return 2;
                }
                if (allowRecall && (!allowWrite || outputPath.isEmpty()))
                {
                    std::fputs("error: --allow-recall requires --write and --output\n", stderr);
                    return 2;
                }
                nativeCfg.inputEndpointId = inputEndpointId;
                nativeCfg.outputEndpointId = outputPath;
                nativeCfg.allowDisplayWrite = allowWrite;
                nativeCfg.allowRecall = allowRecall;
            }

            QString nativeErr;
            rc = FaderPortNativeSession::runInteractive(
                nativeCfg,
                transport.get(),
                stdin,
                stdout,
                &nativeErr);
            if (!nativeErr.isEmpty())
            {
                writeUtf8(stderr, QStringLiteral("error: %1\n").arg(nativeErr));
            }
            return rc;
        }

        const bool nativeXTouchOne = (deviceId == QLatin1String("xtouch-one"))
            && (useNativeSession || modeSpecified || !inputEndpointId.isEmpty() || !outputPath.isEmpty());
        if (nativeXTouchOne)
        {
            using astro::devices::xtouch_one::XTouchOneNativeSession;
            using astro::devices::xtouch_one::XTouchOneNativeSessionConfig;

            XTouchOneNativeSessionConfig nativeCfg;
            nativeCfg.isHardware = hardwareOrigin;
            nativeCfg.channel = static_cast<uint8_t>(midiChannel);
            if (modeSpecified)
            {
                const auto parsedMode = XTouchOneNativeSession::parseNativeMode(recordMode);
                if (!parsedMode.has_value())
                {
                    std::fputs(
                        "error: --mode (Midi|MidiRel|CChg|CChgRel) and --channel (1-16) must match the device mode\n",
                        stderr);
                    return 2;
                }
                nativeCfg.mode = *parsedMode;
            }
            else
            {
                nativeCfg.mode = astro::devices::xtouch_one::XTouchOneProtocolMode::MidiRel;
            }

            if (!nativeCfg.isHardware)
            {
                if (inputEndpointId.isEmpty() && outputPath.isEmpty())
                {
                    if (allowWrite || allowRecall)
                    {
                        std::fputs("error: a simulation session takes no MIDI endpoints or --write\n", stderr);
                        return 2;
                    }
                    nativeCfg.attachMockMidi = false;
                    nativeCfg.allowDisplayWrite = true;
                    nativeCfg.allowRecall = true;
                }
                else
                {
                    if (inputEndpointId.isEmpty())
                    {
                        std::fputs("error: mock MIDI simulation session requires --input <endpoint-id>\n", stderr);
                        return 2;
                    }
                    if (outputPath.isEmpty())
                    {
                        std::fputs("error: mock MIDI simulation session requires paired --output <endpoint-id>\n", stderr);
                        return 2;
                    }
                    if (allowRecall && !allowWrite)
                    {
                        std::fputs("error: --allow-recall requires --write and --output\n", stderr);
                        return 2;
                    }
                    nativeCfg.attachMockMidi = true;
                    nativeCfg.inputEndpointId = inputEndpointId;
                    nativeCfg.outputEndpointId = outputPath;
                    nativeCfg.allowDisplayWrite = allowWrite;
                    nativeCfg.allowRecall = allowRecall;
                }
            }
            else
            {
                if (inputEndpointId.isEmpty())
                {
                    std::fputs("error: hardware session requires --input <endpoint-id>\n", stderr);
                    return 2;
                }
                if (allowWrite && outputPath.isEmpty())
                {
                    std::fputs("error: --write requires --output <endpoint-id>\n", stderr);
                    return 2;
                }
                if (!allowWrite && !outputPath.isEmpty())
                {
                    std::fputs("error: --output requires --write\n", stderr);
                    return 2;
                }
                if (allowRecall && (!allowWrite || outputPath.isEmpty()))
                {
                    std::fputs("error: --allow-recall requires --write and --output\n", stderr);
                    return 2;
                }
                nativeCfg.inputEndpointId = inputEndpointId;
                nativeCfg.outputEndpointId = outputPath;
                nativeCfg.allowDisplayWrite = allowWrite;
                nativeCfg.allowRecall = allowRecall;
            }

            QString nativeErr;
            rc = XTouchOneNativeSession::runInteractive(
                nativeCfg,
                transport.get(),
                stdin,
                stdout,
                &nativeErr);
            if (!nativeErr.isEmpty())
            {
                writeUtf8(stderr, QStringLiteral("error: %1\n").arg(nativeErr));
            }
            return rc;
        }

        const bool nativeCommand8 = (deviceId == QLatin1String("command8"))
            && (useNativeSession || modeSpecified || !inputEndpointId.isEmpty() || !outputPath.isEmpty());
        if (nativeCommand8)
        {
            using astro::devices::command8::Command8NativeSession;
            using astro::devices::command8::Command8NativeSessionConfig;

            if (midiChannel != 1)
            {
                std::fputs("error: Command|8 native session only supports --channel 1\n", stderr);
                return 2;
            }

            Command8NativeSessionConfig nativeCfg;
            nativeCfg.isHardware = hardwareOrigin;
            nativeCfg.channel = 1;
            if (modeSpecified)
            {
                const auto parsedMode = Command8NativeSession::parseNativeMode(recordMode);
                if (!parsedMode.has_value())
                {
                    std::fputs("error: --mode must be Native for command8 session\n", stderr);
                    return 2;
                }
                nativeCfg.mode = *parsedMode;
            }

            if (!nativeCfg.isHardware)
            {
                if (inputEndpointId.isEmpty() && outputPath.isEmpty())
                {
                    if (allowWrite || allowRecall)
                    {
                        std::fputs("error: a simulation session takes no MIDI endpoints or --write\n", stderr);
                        return 2;
                    }
                    nativeCfg.attachMockMidi = false;
                    nativeCfg.allowDisplayWrite = true;
                    nativeCfg.allowRecall = true;
                }
                else
                {
                    if (inputEndpointId.isEmpty())
                    {
                        std::fputs("error: mock MIDI simulation session requires --input <endpoint-id>\n", stderr);
                        return 2;
                    }
                    if (outputPath.isEmpty())
                    {
                        std::fputs("error: mock MIDI simulation session requires paired --output <endpoint-id>\n", stderr);
                        return 2;
                    }
                    if (allowRecall && !allowWrite)
                    {
                        std::fputs("error: --allow-recall requires --write and --output\n", stderr);
                        return 2;
                    }
                    nativeCfg.attachMockMidi = true;
                    nativeCfg.inputEndpointId = inputEndpointId;
                    nativeCfg.outputEndpointId = outputPath;
                    nativeCfg.allowDisplayWrite = allowWrite;
                    nativeCfg.allowRecall = allowRecall;
                }
            }
            else
            {
                if (inputEndpointId.isEmpty())
                {
                    std::fputs("error: hardware session requires --input <endpoint-id>\n", stderr);
                    return 2;
                }
                if (allowWrite && outputPath.isEmpty())
                {
                    std::fputs("error: --write requires --output <endpoint-id>\n", stderr);
                    return 2;
                }
                if (!allowWrite && !outputPath.isEmpty())
                {
                    std::fputs("error: --output requires --write\n", stderr);
                    return 2;
                }
                if (allowRecall && (!allowWrite || outputPath.isEmpty()))
                {
                    std::fputs("error: --allow-recall requires --write and --output\n", stderr);
                    return 2;
                }
                nativeCfg.inputEndpointId = inputEndpointId;
                nativeCfg.outputEndpointId = outputPath;
                nativeCfg.allowDisplayWrite = allowWrite;
                nativeCfg.allowRecall = allowRecall;
            }

            QString nativeErr;
            rc = Command8NativeSession::runInteractive(
                nativeCfg,
                transport.get(),
                stdin,
                stdout,
                &nativeErr);
            if (!nativeErr.isEmpty())
            {
                writeUtf8(stderr, QStringLiteral("error: %1\n").arg(nativeErr));
            }
            return rc;
        }

        // runSession writes compact JSON response lines directly to stdout.
        rc = monitor.runSession(stdin, stdout, origin, allowWrite);
        return rc;
    }
    else
    {
        writeUtf8(stderr, QStringLiteral("error: unknown subcommand '%1'\n").arg(subcommand));
        printUsage(stderr);
        return 2;
    }

    writeUtf8(stdout, stdoutOut);
    writeUtf8(stderr, stderrOut);
    return rc;
}
