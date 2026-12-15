#include "DeviceAdapterRegistry.h"

#include "AstroController/ConsoleSurfaceHost/MCPStdioServer.h"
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
        "usage: astro-surface [options]\n"
        "options:\n"
        "  --device <faderport|xtouch-one|xtouch-compact|bcr2000|command8>  Target surface (default: faderport)\n"
        "  --origin <simulation|hardware>                          Session origin (default: simulation)\n"
        "  --write                                                 Enable write tools in simulation mode (default: off)\n"
        "  --admin                                                 Enable admin reset in simulation mode (default: off)\n"
        "  --hardware-output <observe|write>                       Hardware output policy (default: observe)\n"
        "  --allow-display-feedback                                Authorize remote-safe display feedback (default: off)\n"
        "  --agent-sim                                             Enable simulated Agent business plugin\n"
        "  --robot-sim                                             Enable simulated Robot business plugin\n"
        "  --chassis-sim                                           Enable simulated Chassis business plugin\n"
        "  --output-sim                                            Enable simulated ParameterOutput business plugin\n"
        "  --help, -h                                              Show this help message\n";
    std::fputs(kUsage, stream);
}

void writeUtf8(std::FILE* stream, const QString& text)
{
    const QByteArray utf8 = text.toUtf8();
    if (!utf8.isEmpty())
    {
        std::fwrite(utf8.constData(), 1, static_cast<std::size_t>(utf8.size()), stream);
    }
}

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    const QStringList args = app.arguments().mid(1);

    astro::host::MCPServerConfig config;
    config.deviceId = QStringLiteral("faderport");
    config.origin = astro::plugins::Origin::Simulation;
    config.allowWrite = false;
    config.allowAdmin = false;
    config.hardwareOutputPolicy = astro::host::HardwareOutputPolicy::Observe;
    config.allowDisplayFeedback = false;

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
            config.deviceId = normalized;
        }
        else if (arg == QLatin1String("--origin"))
        {
            if (i + 1 >= args.size())
            {
                std::fputs("error: missing value after --origin\n", stderr);
                printUsage(stderr);
                return 2;
            }
            const auto parsed = astro::plugins::originFromString(args.at(++i));
            if (!parsed.has_value())
            {
                std::fputs("error: invalid --origin (expected simulation or hardware)\n", stderr);
                return 2;
            }
            config.origin = *parsed;
        }
        else if (arg == QLatin1String("--write"))
        {
            config.allowWrite = true;
        }
        else if (arg == QLatin1String("--admin"))
        {
            config.allowAdmin = true;
        }
        else if (arg == QLatin1String("--hardware-output"))
        {
            if (i + 1 >= args.size())
            {
                std::fputs("error: missing value after --hardware-output\n", stderr);
                printUsage(stderr);
                return 2;
            }
            const auto policy = astro::host::hardwareOutputPolicyFromString(args.at(++i));
            if (!policy.has_value())
            {
                std::fputs("error: invalid --hardware-output (expected observe or write)\n", stderr);
                return 2;
            }
            config.hardwareOutputPolicy = *policy;
        }
        else if (arg == QLatin1String("--allow-display-feedback"))
        {
            config.allowDisplayFeedback = true;
        }
        else if (arg == QLatin1String("--agent-sim"))
        {
            config.enableAgentSim = true;
        }
        else if (arg == QLatin1String("--robot-sim"))
        {
            config.enableRobotSim = true;
        }
        else if (arg == QLatin1String("--chassis-sim"))
        {
            config.enableChassisSim = true;
        }
        else if (arg == QLatin1String("--output-sim"))
        {
            config.enableOutputSim = true;
        }
        else
        {
            writeUtf8(stderr, QStringLiteral("error: unknown option '%1'\n").arg(arg));
            printUsage(stderr);
            return 2;
        }
    }

    const bool hardwareOrigin = (config.origin == astro::plugins::Origin::Hardware);
    std::shared_ptr<astro::host::ISurfaceDeviceAdapter> adapter =
        astro::cli::createDeviceAdapter(config.deviceId, hardwareOrigin);
    if (adapter == nullptr)
    {
        writeUtf8(stderr, QStringLiteral("error: failed to construct adapter for '%1'\n").arg(config.deviceId));
        return 1;
    }

    auto serverRes = astro::host::MCPStdioServer::create(config, std::move(adapter));
    if (!serverRes)
    {
        writeUtf8(
            stderr,
            QStringLiteral("error: failed to start MCP server (%1): %2\n")
                .arg(serverRes.error().effectiveCode(), serverRes.error().message));
        return 1;
    }

    astro::host::MCPStdioServer server = serverRes.takeValue();
    return server.runStdioLoop(stdin, stdout);
}
