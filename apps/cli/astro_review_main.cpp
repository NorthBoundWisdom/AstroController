#include "AstroController/ConsoleSurfaceHost/ReviewCLI.h"

#include <QCoreApplication>
#include <QString>
#include <QStringList>

#include <cstdio>

namespace
{

void printUsage(std::FILE* stream)
{
    static constexpr const char* kUsage =
        "usage: astro-review <capture.jsonl> [--device <id>] [--require-complete] "
        "[--allow-motor-output] [--json] [--help]\n";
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
    const QStringList rawArgs = app.arguments().mid(1);

    if (rawArgs.isEmpty())
    {
        printUsage(stderr);
        return 2;
    }

    QStringList forwarded;
    forwarded.reserve(rawArgs.size());
    for (int i = 0; i < rawArgs.size(); ++i)
    {
        const QString& arg = rawArgs.at(i);
        if (arg == QLatin1String("--help") || arg == QLatin1String("-h"))
        {
            printUsage(stdout);
            return 0;
        }
        if (arg == QLatin1String("--device"))
        {
            forwarded.append(QStringLiteral("--expected-device"));
            if (i + 1 < rawArgs.size())
            {
                forwarded.append(rawArgs.at(++i));
            }
        }
        else
        {
            forwarded.append(arg);
        }
    }

    QString parseErr;
    const auto options = astro::host::ReviewCLI::parseArgs(forwarded, &parseErr);
    if (!options.has_value())
    {
        writeUtf8(stderr, parseErr + QLatin1Char('\n'));
        printUsage(stderr);
        return 2;
    }

    QString stdoutOut;
    QString stderrOut;
    const int rc = astro::host::ReviewCLI::run(*options, stdoutOut, stderrOut);
    writeUtf8(stdout, stdoutOut);
    writeUtf8(stderr, stderrOut);
    return rc;
}
