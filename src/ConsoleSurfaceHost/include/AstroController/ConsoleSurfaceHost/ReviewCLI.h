#pragma once

#include "AstroController/ConsoleCapture/CaptureSession.h"

#include <QJsonObject>
#include <QString>
#include <QStringList>

#include <optional>

namespace astro::host
{

struct ReviewOptions
{
    QString capturePath;
    QString expectedDevice;
    bool requireComplete = false;
    bool allowMotorOutput = false;
    bool jsonOutput = false;

    bool operator==(const ReviewOptions& other) const = default;
};

/// Offline capture review & safety audit CLI helper.
/// Never opens MIDI endpoints or touches hardware.
class ReviewCLI
{
public:
    static QString usage(const QString& programName = QStringLiteral("astro-review"));

    /// Parses command-line arguments (excluding argv[0]) into ReviewOptions.
    static std::optional<ReviewOptions> parseArgs(
        const QStringList& args,
        QString* errorOut = nullptr);

    /// Serializes a CaptureAuditReport into a deterministic JSON object.
    static QJsonObject reportToJson(const astro::capture::CaptureAuditReport& report);

    /// Executes offline capture review using astro::capture::reviewCaptureFile.
    /// Returns 0 if valid, 1 if audit failed (invalid/incomplete/foreign/motor), 2 on usage/I/O error.
    static int run(const ReviewOptions& options, QString& stdoutOut, QString& stderrOut);

    /// Parses CLI arguments and executes review.
    static int run(const QStringList& args, QString& stdoutOut, QString& stderrOut);
};

} // namespace astro::host
