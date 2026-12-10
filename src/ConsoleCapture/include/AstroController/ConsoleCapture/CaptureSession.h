#pragma once

#include <QByteArray>
#include <QFile>
#include <QJsonObject>
#include <QString>
#include <QStringList>

#include <cstdint>
#include <optional>
#include <vector>

namespace astro::capture
{

struct CaptureHeader
{
    QString device;
    QString sessionId;
    QString startedAtIso;
    QString mode;
    QStringList endpointNames;
    int formatVersion = 1;

    QJsonObject toJson() const;
    static std::optional<CaptureHeader> fromJson(
        const QJsonObject& obj,
        QString* errorOut = nullptr);

    bool operator==(const CaptureHeader& other) const = default;
};

struct CaptureRecord
{
    qint64 seq = 0;
    qint64 timestampMs = 0;
    QString direction; // "in" or "out"
    QString rawHex;
    QString summary;
    bool isMotorCommand = false;

    QJsonObject toJson() const;
    static std::optional<CaptureRecord> fromJson(
        const QJsonObject& obj,
        QString* errorOut = nullptr);

    static QString bytesToHex(const QByteArray& bytes);
    static std::optional<QByteArray> hexToBytes(const QString& hex);

    bool operator==(const CaptureRecord& other) const = default;
};

enum class MotorOutputKind
{
    None,
    MotorControlChange,
    PitchBend,
    ProgramChange
};

/// Classifies whether a complete outgoing MIDI 1.0 message can drive motorized hardware
/// (motor fader CCs 1..9 or CC 70, Pitch Bend 0xE0, or Program Change 0xC0).
MotorOutputKind classifyMotorOutput(const QByteArray& midiMessage) noexcept;
bool isMotorOutputMessage(const QByteArray& midiMessage) noexcept;

/// Strict JSONL capture writer: line 1 is CaptureHeader, subsequent lines are CaptureRecord objects.
class CaptureWriter
{
public:
    CaptureWriter() = default;
    ~CaptureWriter();

    CaptureWriter(const CaptureWriter&) = delete;
    CaptureWriter& operator=(const CaptureWriter&) = delete;

    bool open(const QString& filePath, const CaptureHeader& header, QString* errorOut = nullptr);
    bool writeRecord(const CaptureRecord& record, QString* errorOut = nullptr);
    bool appendMessage(
        const QString& direction,
        const QByteArray& rawBytes,
        qint64 timestampMs,
        const QString& summary = {},
        QString* errorOut = nullptr);

    bool flush();
    void close();

    bool isOpen() const;
    qint64 recordCount() const noexcept { return recordCount_; }
    QString filePath() const { return filePath_; }

private:
    bool writeJsonLine(const QJsonObject& obj, QString* errorOut);

    QFile file_;
    QString filePath_;
    qint64 recordCount_ = 0;
    qint64 nextSeq_ = 1;
};

/// Strict JSONL capture reader: parses header on line 1 and CaptureRecord entries on lines 2..N.
class CaptureReader
{
public:
    static constexpr qint64 kMaximumCaptureBytes = 64 * 1024 * 1024;

    CaptureReader() = default;

    bool open(const QString& filePath, QString* errorOut = nullptr);
    void close();

    bool isOpen() const { return file_.isOpen(); }
    const CaptureHeader& header() const noexcept { return header_; }

    /// Reads the next record; returns std::nullopt at EOF or on error (check errorOut).
    std::optional<CaptureRecord> readNext(bool* eofOut = nullptr, QString* errorOut = nullptr);

    static bool readAll(
        const QString& filePath,
        CaptureHeader* headerOut,
        std::vector<CaptureRecord>* recordsOut,
        QString* errorOut = nullptr);

private:
    QFile file_;
    CaptureHeader header_;
    int currentLine_ = 0;
};

struct CaptureAuditReport
{
    bool valid = false;
    bool complete = false;
    bool foreignDeviceDetected = false;
    bool unauthorizedMotorOutputDetected = false;
    QString detectedDevice;
    QString expectedDevice;
    int totalRecords = 0;
    int inputCount = 0;
    int outputCount = 0;
    int motorOutputCount = 0;
    int motorControlChangeCount = 0;
    int motorPitchBendCount = 0;
    int motorProgramChangeCount = 0;
    int unframedByteCount = 0;
    QStringList problems;

    QString summaryText() const;
};

/// Offline review and safety audit of a JSONL capture file.
/// Validates header, record continuity, framing integrity, foreign-device mismatches,
/// and outgoing motor-output commands (motor CCs, Pitch Bend, Program Change).
CaptureAuditReport reviewCaptureFile(
    const QString& path,
    const QString& expectedDevice = {},
    bool requireComplete = false,
    bool allowMotorOutput = false);

} // namespace astro::capture
