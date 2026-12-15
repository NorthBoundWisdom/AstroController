#include "AstroController/ConsoleCapture/CaptureSession.h"
#include "AstroController/ConsoleCapture/MIDIFramer.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>

namespace astro::capture
{

namespace
{

bool isDirectionValid(const QString& direction)
{
    return direction == QLatin1String("in") || direction == QLatin1String("out");
}

} // namespace

QJsonObject CaptureHeader::toJson() const
{
    QJsonArray endpointsArray;
    for (const QString& name : endpointNames)
    {
        endpointsArray.append(name);
    }

    QJsonObject obj;
    obj.insert(QStringLiteral("device"), device);
    obj.insert(QStringLiteral("sessionId"), sessionId);
    obj.insert(QStringLiteral("startedAtIso"), startedAtIso);
    obj.insert(QStringLiteral("mode"), mode);
    obj.insert(QStringLiteral("endpointNames"), endpointsArray);
    obj.insert(QStringLiteral("formatVersion"), formatVersion);
    return obj;
}

std::optional<CaptureHeader> CaptureHeader::fromJson(const QJsonObject& obj, QString* errorOut)
{
    const QJsonValue deviceVal = obj.value(QStringLiteral("device"));
    const QJsonValue sessionIdVal = obj.value(QStringLiteral("sessionId"));
    const QJsonValue startedAtVal = obj.value(QStringLiteral("startedAtIso"));
    const QJsonValue modeVal = obj.value(QStringLiteral("mode"));
    const QJsonValue versionVal = obj.value(QStringLiteral("formatVersion"));

    if (!deviceVal.isString() || deviceVal.toString().trimmed().isEmpty())
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Capture header missing valid 'device' field");
        }
        return std::nullopt;
    }

    if (!versionVal.isDouble() || versionVal.toInt(-1) != 1)
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Unsupported or missing capture 'formatVersion'");
        }
        return std::nullopt;
    }

    if (!modeVal.isString() || modeVal.toString().trimmed().isEmpty())
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Capture header missing valid 'mode' field");
        }
        return std::nullopt;
    }

    CaptureHeader header;
    header.device = deviceVal.toString();
    header.sessionId = sessionIdVal.isString() ? sessionIdVal.toString() : QString{};
    header.startedAtIso = startedAtVal.isString() ? startedAtVal.toString() : QString{};
    header.mode = modeVal.toString();
    header.formatVersion = versionVal.toInt();

    const QJsonValue endpointsVal = obj.value(QStringLiteral("endpointNames"));
    if (endpointsVal.isArray())
    {
        const QJsonArray arr = endpointsVal.toArray();
        for (const QJsonValue& item : arr)
        {
            if (!item.isString())
            {
                if (errorOut != nullptr)
                {
                    *errorOut = QStringLiteral("Capture header 'endpointNames' contains non-string entry");
                }
                return std::nullopt;
            }
            header.endpointNames.append(item.toString());
        }
    }
    else if (!endpointsVal.isUndefined() && !endpointsVal.isNull())
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Capture header 'endpointNames' must be an array");
        }
        return std::nullopt;
    }

    return header;
}

QString CaptureRecord::bytesToHex(const QByteArray& bytes)
{
    QStringList tokens;
    tokens.reserve(bytes.size());
    for (qsizetype i = 0; i < bytes.size(); ++i)
    {
        const auto b = static_cast<uint8_t>(bytes[i]);
        tokens.append(QStringLiteral("%1").arg(b, 2, 16, QLatin1Char('0')).toUpper());
    }
    return tokens.join(QLatin1Char(' '));
}

std::optional<QByteArray> CaptureRecord::hexToBytes(const QString& hex)
{
    const QString trimmed = hex.trimmed();
    if (trimmed.isEmpty())
    {
        return std::nullopt;
    }

    QByteArray out;
    if (trimmed.contains(QLatin1Char(' ')))
    {
        const QStringList parts = trimmed.split(QLatin1Char(' '), Qt::SkipEmptyParts);
        out.reserve(parts.size());
        for (const QString& part : parts)
        {
            if (part.size() != 2)
            {
                return std::nullopt;
            }
            bool ok = false;
            const unsigned int val = part.toUInt(&ok, 16);
            if (!ok || val > 0xFFU)
            {
                return std::nullopt;
            }
            out.append(static_cast<char>(val));
        }
    }
    else
    {
        if ((trimmed.size() % 2) != 0)
        {
            return std::nullopt;
        }
        out.reserve(trimmed.size() / 2);
        for (qsizetype i = 0; i < trimmed.size(); i += 2)
        {
            bool ok = false;
            const unsigned int val = trimmed.mid(i, 2).toUInt(&ok, 16);
            if (!ok || val > 0xFFU)
            {
                return std::nullopt;
            }
            out.append(static_cast<char>(val));
        }
    }

    return out;
}

QJsonObject CaptureRecord::toJson() const
{
    QJsonObject obj;
    obj.insert(QStringLiteral("seq"), seq);
    obj.insert(QStringLiteral("timestampMs"), timestampMs);
    obj.insert(QStringLiteral("direction"), direction);
    obj.insert(QStringLiteral("rawHex"), rawHex);
    obj.insert(QStringLiteral("summary"), summary);
    obj.insert(QStringLiteral("isMotorCommand"), isMotorCommand);
    return obj;
}

std::optional<CaptureRecord> CaptureRecord::fromJson(const QJsonObject& obj, QString* errorOut)
{
    const QJsonValue seqVal = obj.value(QStringLiteral("seq"));
    const QJsonValue tsVal = obj.value(QStringLiteral("timestampMs"));
    const QJsonValue dirVal = obj.value(QStringLiteral("direction"));
    const QJsonValue hexVal = obj.value(QStringLiteral("rawHex"));

    if (!seqVal.isDouble() || !tsVal.isDouble())
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Capture record missing numeric 'seq' or 'timestampMs'");
        }
        return std::nullopt;
    }

    if (!dirVal.isString() || !isDirectionValid(dirVal.toString()))
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Capture record has invalid 'direction' (expected 'in' or 'out')");
        }
        return std::nullopt;
    }

    if (!hexVal.isString() || !hexToBytes(hexVal.toString()).has_value())
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Capture record has missing or malformed 'rawHex'");
        }
        return std::nullopt;
    }

    CaptureRecord record;
    record.seq = static_cast<qint64>(seqVal.toDouble());
    record.timestampMs = static_cast<qint64>(tsVal.toDouble());
    record.direction = dirVal.toString();
    record.rawHex = hexVal.toString().trimmed();
    record.summary = obj.value(QStringLiteral("summary")).toString();
    record.isMotorCommand = obj.value(QStringLiteral("isMotorCommand")).toBool(false);
    return record;
}

MotorOutputKind classifyMotorOutput(const QByteArray& midiMessage) noexcept
{
    if (midiMessage.isEmpty())
    {
        return MotorOutputKind::None;
    }

    const auto status = static_cast<uint8_t>(midiMessage[0]);
    const auto statusType = static_cast<uint8_t>(status & 0xF0U);

    // Pitch Bend (0xE0): motorized fader target on FaderPort v2 and Mackie Control mode.
    if (statusType == 0xE0U && midiMessage.size() == 3)
    {
        return MotorOutputKind::PitchBend;
    }

    // Program Change (0xC0): layer/preset recall causing motorized fader movement on X-Touch Compact.
    if (statusType == 0xC0U && midiMessage.size() == 2)
    {
        return MotorOutputKind::ProgramChange;
    }

    // Motor Control Change (0xB0):
    // - CC 1..9: X-Touch Compact motorized faders 1..9 in Standard mode
    // - CC 70: X-Touch One motorized fader in Standard mode
    if (statusType == 0xB0U && midiMessage.size() == 3)
    {
        const auto controller = static_cast<uint8_t>(midiMessage[1]);
        if ((controller >= 1U && controller <= 9U) || controller == 70U)
        {
            return MotorOutputKind::MotorControlChange;
        }
    }

    return MotorOutputKind::None;
}

bool isMotorOutputMessage(const QByteArray& midiMessage) noexcept
{
    return classifyMotorOutput(midiMessage) != MotorOutputKind::None;
}

CaptureWriter::~CaptureWriter()
{
    close();
}

bool CaptureWriter::open(
    const QString& filePath,
    const CaptureHeader& header,
    QString* errorOut)
{
    close();

    if (header.device.trimmed().isEmpty() || header.mode.trimmed().isEmpty()
        || header.formatVersion != 1)
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Invalid capture header");
        }
        return false;
    }

    const QFileInfo fi(filePath);
    if (!fi.dir().exists() && !QDir().mkpath(fi.dir().absolutePath()))
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Failed to create capture directory: %1")
                            .arg(fi.dir().absolutePath());
        }
        return false;
    }

    file_.setFileName(filePath);
    if (!file_.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Failed to open capture file for writing: %1")
                            .arg(file_.errorString());
        }
        return false;
    }

    filePath_ = filePath;
    recordCount_ = 0;
    nextSeq_ = 1;

    if (!writeJsonLine(header.toJson(), errorOut))
    {
        close();
        return false;
    }

    return true;
}

bool CaptureWriter::writeRecord(const CaptureRecord& record, QString* errorOut)
{
    if (!file_.isOpen())
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("CaptureWriter is not open");
        }
        return false;
    }

    if (!isDirectionValid(record.direction))
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Invalid capture record direction: %1").arg(record.direction);
        }
        return false;
    }

    const auto decodedBytes = CaptureRecord::hexToBytes(record.rawHex);
    if (!decodedBytes.has_value())
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Invalid capture record rawHex: %1").arg(record.rawHex);
        }
        return false;
    }

    CaptureRecord normalized = record;
    normalized.rawHex = CaptureRecord::bytesToHex(*decodedBytes);
    if (normalized.direction == QLatin1String("out") && isMotorOutputMessage(*decodedBytes))
    {
        normalized.isMotorCommand = true;
    }

    if (!writeJsonLine(normalized.toJson(), errorOut))
    {
        return false;
    }

    ++recordCount_;
    if (normalized.seq >= nextSeq_)
    {
        nextSeq_ = normalized.seq + 1;
    }
    return true;
}

bool CaptureWriter::appendMessage(
    const QString& direction,
    const QByteArray& rawBytes,
    qint64 timestampMs,
    const QString& summary,
    QString* errorOut)
{
    CaptureRecord record;
    record.seq = nextSeq_;
    record.timestampMs = timestampMs;
    record.direction = direction;
    record.rawHex = CaptureRecord::bytesToHex(rawBytes);
    record.summary = summary;
    record.isMotorCommand = (direction == QLatin1String("out")) && isMotorOutputMessage(rawBytes);
    return writeRecord(record, errorOut);
}

bool CaptureWriter::flush()
{
    return file_.isOpen() && file_.flush();
}

void CaptureWriter::close()
{
    if (file_.isOpen())
    {
        file_.flush();
        file_.close();
    }
    filePath_.clear();
}

bool CaptureWriter::isOpen() const
{
    return file_.isOpen();
}

bool CaptureWriter::writeJsonLine(const QJsonObject& obj, QString* errorOut)
{
    QByteArray line = QJsonDocument(obj).toJson(QJsonDocument::Compact);
    line.append('\n');
    const qint64 written = file_.write(line);
    if (written != line.size())
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Failed to write JSONL line: %1").arg(file_.errorString());
        }
        return false;
    }
    return true;
}

bool CaptureReader::open(const QString& filePath, QString* errorOut)
{
    close();

    const QFileInfo fi(filePath);
    if (!fi.exists() || !fi.isFile())
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Capture file does not exist: %1").arg(filePath);
        }
        return false;
    }

    if (fi.size() > kMaximumCaptureBytes)
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Capture file exceeds maximum size limit (%1 bytes)")
                            .arg(kMaximumCaptureBytes);
        }
        return false;
    }

    file_.setFileName(filePath);
    if (!file_.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Failed to open capture file: %1").arg(file_.errorString());
        }
        return false;
    }

    currentLine_ = 0;
    QByteArray firstLine;
    while (!file_.atEnd())
    {
        ++currentLine_;
        firstLine = file_.readLine().trimmed();
        if (!firstLine.isEmpty())
        {
            break;
        }
    }

    if (firstLine.isEmpty())
    {
        close();
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Capture file is empty");
        }
        return false;
    }

    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(firstLine, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject())
    {
        close();
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Invalid JSON in capture header (line %1): %2")
                            .arg(currentLine_)
                            .arg(parseError.errorString());
        }
        return false;
    }

    auto parsedHeader = CaptureHeader::fromJson(doc.object(), errorOut);
    if (!parsedHeader.has_value())
    {
        close();
        return false;
    }

    header_ = std::move(*parsedHeader);
    return true;
}

void CaptureReader::close()
{
    if (file_.isOpen())
    {
        file_.close();
    }
    currentLine_ = 0;
}

std::optional<CaptureRecord> CaptureReader::readNext(bool* eofOut, QString* errorOut)
{
    if (eofOut != nullptr)
    {
        *eofOut = false;
    }

    if (!file_.isOpen())
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("CaptureReader is not open");
        }
        return std::nullopt;
    }

    while (!file_.atEnd())
    {
        ++currentLine_;
        const QByteArray line = file_.readLine().trimmed();
        if (line.isEmpty())
        {
            continue;
        }

        QJsonParseError parseError{};
        const QJsonDocument doc = QJsonDocument::fromJson(line, &parseError);
        if (parseError.error != QJsonParseError::NoError || !doc.isObject())
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("Malformed JSON on line %1: %2")
                                .arg(currentLine_)
                                .arg(parseError.errorString());
            }
            return std::nullopt;
        }

        QString recordErr;
        auto record = CaptureRecord::fromJson(doc.object(), &recordErr);
        if (!record.has_value())
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("Invalid capture record on line %1: %2")
                                .arg(currentLine_)
                                .arg(recordErr);
            }
            return std::nullopt;
        }

        return record;
    }

    if (eofOut != nullptr)
    {
        *eofOut = true;
    }
    return std::nullopt;
}

bool CaptureReader::readAll(
    const QString& filePath,
    CaptureHeader* headerOut,
    std::vector<CaptureRecord>* recordsOut,
    QString* errorOut)
{
    CaptureReader reader;
    if (!reader.open(filePath, errorOut))
    {
        return false;
    }

    if (headerOut != nullptr)
    {
        *headerOut = reader.header();
    }

    std::vector<CaptureRecord> records;
    while (true)
    {
        bool eof = false;
        QString err;
        auto rec = reader.readNext(&eof, &err);
        if (eof)
        {
            break;
        }
        if (!rec.has_value())
        {
            if (errorOut != nullptr)
            {
                *errorOut = err;
            }
            return false;
        }
        records.push_back(std::move(*rec));
    }

    if (recordsOut != nullptr)
    {
        *recordsOut = std::move(records);
    }
    return true;
}

QString CaptureAuditReport::summaryText() const
{
    QStringList lines;
    lines.append(QStringLiteral("device: %1 (expected: %2)")
                     .arg(detectedDevice.isEmpty() ? QStringLiteral("unknown") : detectedDevice)
                     .arg(expectedDevice.isEmpty() ? QStringLiteral("any") : expectedDevice));
    lines.append(QStringLiteral("records: %1 total (%2 in, %3 out), unframed bytes: %4")
                     .arg(totalRecords)
                     .arg(inputCount)
                     .arg(outputCount)
                     .arg(unframedByteCount));
    lines.append(QStringLiteral("motor outputs: %1 total (CC: %2, PitchBend: %3, ProgramChange: %4)")
                     .arg(motorOutputCount)
                     .arg(motorControlChangeCount)
                     .arg(motorPitchBendCount)
                     .arg(motorProgramChangeCount));

    if (foreignDeviceDetected)
    {
        lines.append(QStringLiteral("flag: foreign device detected"));
    }
    if (unauthorizedMotorOutputDetected)
    {
        lines.append(QStringLiteral("flag: unauthorized motor output detected"));
    }
    for (const QString& problem : problems)
    {
        lines.append(QStringLiteral("problem: %1").arg(problem));
    }
    lines.append(QStringLiteral("result: %1, %2")
                     .arg(valid ? QStringLiteral("valid") : QStringLiteral("invalid"))
                     .arg(complete ? QStringLiteral("complete") : QStringLiteral("incomplete")));
    return lines.join(QLatin1Char('\n')) + QLatin1Char('\n');
}

CaptureAuditReport reviewCaptureFile(
    const QString& path,
    const QString& expectedDevice,
    bool requireComplete,
    bool allowMotorOutput)
{
    CaptureAuditReport report;
    report.expectedDevice = expectedDevice;

    const QFileInfo fi(path);
    if (!fi.exists() || !fi.isFile())
    {
        report.problems.append(QStringLiteral("Capture file does not exist: %1").arg(path));
        return report;
    }

    if (fi.size() > CaptureReader::kMaximumCaptureBytes)
    {
        report.problems.append(QStringLiteral("Capture file exceeds maximum size limit"));
        return report;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        report.problems.append(QStringLiteral("Failed to open capture file: %1").arg(file.errorString()));
        return report;
    }

    int lineNumber = 0;
    QByteArray headerLine;
    while (!file.atEnd())
    {
        ++lineNumber;
        headerLine = file.readLine().trimmed();
        if (!headerLine.isEmpty())
        {
            break;
        }
    }

    if (headerLine.isEmpty())
    {
        report.problems.append(QStringLiteral("Capture file is empty"));
        return report;
    }

    QJsonParseError parseError{};
    const QJsonDocument headerDoc = QJsonDocument::fromJson(headerLine, &parseError);
    if (parseError.error != QJsonParseError::NoError || !headerDoc.isObject())
    {
        report.problems.append(
            QStringLiteral("Line %1: invalid JSON header (%2)")
                .arg(lineNumber)
                .arg(parseError.errorString()));
        return report;
    }

    const QJsonObject headerObj = headerDoc.object();

    // Detect legacy/foreign capture-start format from other devices (e.g. X-Touch Compact).
    if (headerObj.value(QStringLiteral("kind")).toString() == QLatin1String("capture-start"))
    {
        const QString foreignModel =
            headerObj.value(QStringLiteral("session")).toObject().value(QStringLiteral("deviceModel")).toString();
        report.detectedDevice = foreignModel;
        report.foreignDeviceDetected = true;
        report.problems.append(
            QStringLiteral("Foreign capture format detected (deviceModel: %1)")
                .arg(foreignModel.isEmpty() ? QStringLiteral("unknown") : foreignModel));
        return report;
    }

    QString headerError;
    const auto header = CaptureHeader::fromJson(headerObj, &headerError);
    if (!header.has_value())
    {
        report.problems.append(QStringLiteral("Line %1: %2").arg(lineNumber).arg(headerError));
        return report;
    }

    report.detectedDevice = header->device;
    if (!expectedDevice.isEmpty()
        && header->device.compare(expectedDevice, Qt::CaseInsensitive) != 0)
    {
        report.foreignDeviceDetected = true;
        report.problems.append(
            QStringLiteral("Foreign device detected: expected '%1', found '%2'")
                .arg(expectedDevice, header->device));
    }

    const bool isCommand8Capture =
        header->device.compare(QLatin1String("command8"), Qt::CaseInsensitive) == 0
        || header->device.compare(QLatin1String("command-8"), Qt::CaseInsensitive) == 0
        || header->device.compare(QLatin1String("command|8"), Qt::CaseInsensitive) == 0;

    MIDIFramer inputFramer;
    MIDIFramer outputFramer;
    std::optional<CaptureRecord> previous;

    while (!file.atEnd())
    {
        ++lineNumber;
        const QByteArray rawLine = file.readLine().trimmed();
        if (rawLine.isEmpty())
        {
            continue;
        }

        QJsonParseError lineErr{};
        const QJsonDocument doc = QJsonDocument::fromJson(rawLine, &lineErr);
        if (lineErr.error != QJsonParseError::NoError || !doc.isObject())
        {
            report.problems.append(
                QStringLiteral("Line %1: malformed JSON record (%2)")
                    .arg(lineNumber)
                    .arg(lineErr.errorString()));
            continue;
        }

        QString recordErr;
        const auto record = CaptureRecord::fromJson(doc.object(), &recordErr);
        if (!record.has_value())
        {
            report.problems.append(QStringLiteral("Line %1: %2").arg(lineNumber).arg(recordErr));
            continue;
        }

        ++report.totalRecords;

        if (previous.has_value())
        {
            if (record->seq != previous->seq + 1)
            {
                report.problems.append(
                    QStringLiteral("Line %1: sequence discontinuity (%2 follows %3)")
                        .arg(lineNumber)
                        .arg(record->seq)
                        .arg(previous->seq));
            }
            if (record->timestampMs < previous->timestampMs)
            {
                report.problems.append(
                    QStringLiteral("Line %1: timestamp regressed (%2 < %3)")
                        .arg(lineNumber)
                        .arg(record->timestampMs)
                        .arg(previous->timestampMs));
            }
        }
        previous = *record;

        const auto bytes = CaptureRecord::hexToBytes(record->rawHex);
        if (!bytes.has_value())
        {
            report.problems.append(QStringLiteral("Line %1: invalid hex bytes").arg(lineNumber));
            continue;
        }

        if (record->direction == QLatin1String("in"))
        {
            const auto framed = inputFramer.feed(*bytes);
            report.inputCount += static_cast<int>(framed.size());
        }
        else
        {
            const auto framed = outputFramer.feed(*bytes);
            report.outputCount += static_cast<int>(framed.size());

            bool matchedMotorInFrame = false;
            for (const QByteArray& msg : framed)
            {
                MotorOutputKind motorKind = classifyMotorOutput(msg);
                // Command|8 Native Mode motorized faders use channel-1 CC 0..63 (`B0 00..3F vv`).
                if (motorKind == MotorOutputKind::None && isCommand8Capture
                    && msg.size() == 3 && static_cast<uint8_t>(msg[0]) == 0xB0U
                    && static_cast<uint8_t>(msg[1]) <= 0x3FU)
                {
                    motorKind = MotorOutputKind::MotorControlChange;
                }
                switch (motorKind)
                {
                case MotorOutputKind::MotorControlChange:
                    ++report.motorControlChangeCount;
                    ++report.motorOutputCount;
                    matchedMotorInFrame = true;
                    break;
                case MotorOutputKind::PitchBend:
                    ++report.motorPitchBendCount;
                    ++report.motorOutputCount;
                    matchedMotorInFrame = true;
                    break;
                case MotorOutputKind::ProgramChange:
                    ++report.motorProgramChangeCount;
                    ++report.motorOutputCount;
                    matchedMotorInFrame = true;
                    break;
                case MotorOutputKind::None:
                    break;
                }
            }

            if (!matchedMotorInFrame && record->isMotorCommand)
            {
                ++report.motorOutputCount;
            }
        }
    }

    report.unframedByteCount = inputFramer.discardedByteCount() + inputFramer.pendingByteCount()
        + outputFramer.discardedByteCount() + outputFramer.pendingByteCount();

    if (report.unframedByteCount > 0)
    {
        report.problems.append(
            QStringLiteral("Unframed or truncated MIDI bytes detected: %1")
                .arg(report.unframedByteCount));
    }

    if (report.motorOutputCount > 0 && !allowMotorOutput)
    {
        report.unauthorizedMotorOutputDetected = true;
        report.problems.append(
            QStringLiteral("Unauthorized motor output detected: %1 message(s) (CC=%2, PitchBend=%3, ProgramChange=%4)")
                .arg(report.motorOutputCount)
                .arg(report.motorControlChangeCount)
                .arg(report.motorPitchBendCount)
                .arg(report.motorProgramChangeCount));
    }

    report.complete = report.problems.isEmpty() && !report.foreignDeviceDetected
        && !report.unauthorizedMotorOutputDetected && report.unframedByteCount == 0
        && report.totalRecords > 0;

    if (requireComplete)
    {
        report.valid = report.complete;
    }
    else
    {
        report.valid = report.problems.isEmpty() && !report.foreignDeviceDetected
            && !report.unauthorizedMotorOutputDetected;
    }

    return report;
}

} // namespace astro::capture
