#include "AstroController/ConsoleSurfaceHost/ReviewCLI.h"

#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>

namespace astro::host
{

QString ReviewCLI::usage(const QString& programName)
{
    return QStringLiteral(
               "usage: %1 [--expected-device <id>] [--require-complete] "
               "[--allow-motor-output] [--json] <capture.jsonl>\n")
        .arg(programName);
}

std::optional<ReviewOptions> ReviewCLI::parseArgs(const QStringList& args, QString* errorOut)
{
    ReviewOptions options;
    QStringList positional;

    for (int i = 0; i < args.size(); ++i)
    {
        const QString& arg = args.at(i);
        if (arg == QLatin1String("--require-complete"))
        {
            options.requireComplete = true;
        }
        else if (arg == QLatin1String("--allow-motor-output"))
        {
            options.allowMotorOutput = true;
        }
        else if (arg == QLatin1String("--json"))
        {
            options.jsonOutput = true;
        }
        else if (arg == QLatin1String("--expected-device"))
        {
            if (i + 1 >= args.size() || args.at(i + 1).startsWith(QLatin1String("--")))
            {
                if (errorOut != nullptr)
                {
                    *errorOut = QStringLiteral("Missing value for --expected-device");
                }
                return std::nullopt;
            }
            options.expectedDevice = args.at(++i);
        }
        else if (arg.startsWith(QLatin1String("--")))
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("Unknown option: %1").arg(arg);
            }
            return std::nullopt;
        }
        else
        {
            positional.append(arg);
        }
    }

    if (positional.size() != 1)
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Expected exactly one capture file path");
        }
        return std::nullopt;
    }

    options.capturePath = positional.first();
    return options;
}

QJsonObject ReviewCLI::reportToJson(const astro::capture::CaptureAuditReport& report)
{
    QJsonArray problemsArr;
    for (const QString& problem : report.problems)
    {
        problemsArr.append(problem);
    }

    return QJsonObject{
        {QStringLiteral("valid"), report.valid},
        {QStringLiteral("complete"), report.complete},
        {QStringLiteral("foreignDeviceDetected"), report.foreignDeviceDetected},
        {QStringLiteral("unauthorizedMotorOutputDetected"),
         report.unauthorizedMotorOutputDetected},
        {QStringLiteral("detectedDevice"), report.detectedDevice},
        {QStringLiteral("expectedDevice"), report.expectedDevice},
        {QStringLiteral("totalRecords"), report.totalRecords},
        {QStringLiteral("inputCount"), report.inputCount},
        {QStringLiteral("outputCount"), report.outputCount},
        {QStringLiteral("motorOutputCount"), report.motorOutputCount},
        {QStringLiteral("motorControlChangeCount"), report.motorControlChangeCount},
        {QStringLiteral("motorPitchBendCount"), report.motorPitchBendCount},
        {QStringLiteral("motorProgramChangeCount"), report.motorProgramChangeCount},
        {QStringLiteral("unframedByteCount"), report.unframedByteCount},
        {QStringLiteral("problems"), problemsArr},
    };
}

int ReviewCLI::run(const ReviewOptions& options, QString& stdoutOut, QString& stderrOut)
{
    stdoutOut.clear();
    stderrOut.clear();

    if (options.capturePath.trimmed().isEmpty())
    {
        stderrOut = usage();
        return 2;
    }

    const QFileInfo fi(options.capturePath);
    if (!fi.exists() || !fi.isFile())
    {
        stderrOut = QStringLiteral("Capture file does not exist: %1\n").arg(options.capturePath);
        return 2;
    }

    const astro::capture::CaptureAuditReport report = astro::capture::reviewCaptureFile(
        options.capturePath,
        options.expectedDevice,
        options.requireComplete,
        options.allowMotorOutput);

    if (options.jsonOutput)
    {
        stdoutOut = QString::fromUtf8(
                        QJsonDocument(reportToJson(report)).toJson(QJsonDocument::Indented));
    }
    else
    {
        stdoutOut = report.summaryText();
    }

    if (report.valid)
    {
        return 0;
    }

    if (!report.problems.isEmpty())
    {
        stderrOut = report.problems.join(QLatin1Char('\n')) + QLatin1Char('\n');
    }
    else
    {
        stderrOut = QStringLiteral("Capture audit failed (incomplete or invalid).\n");
    }
    return 1;
}

int ReviewCLI::run(const QStringList& args, QString& stdoutOut, QString& stderrOut)
{
    stdoutOut.clear();
    stderrOut.clear();

    QString parseErr;
    const auto opts = parseArgs(args, &parseErr);
    if (!opts.has_value())
    {
        stderrOut = parseErr + QLatin1Char('\n') + usage();
        return 2;
    }
    return run(*opts, stdoutOut, stderrOut);
}

} // namespace astro::host
