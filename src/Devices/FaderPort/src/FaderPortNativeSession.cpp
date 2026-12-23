#include "AstroController/Devices/FaderPort/FaderPortNativeSession.h"

#include "AstroController/ConsoleMIDI/DeviceMatcher.h"
#include "AstroController/ConsoleMIDI/VirtualMIDI.h"

#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonValue>

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstring>
#include <mutex>
#include <thread>

namespace astro::devices::faderport
{

namespace
{

constexpr double kHardwareDisplayPerSecond = 50.0;
constexpr double kHardwareDisplayBurst = 10.0;
constexpr double kHardwareDisplayFailureCooldownSec = 1.0;

std::optional<bool> parseBoolText(const QString& raw)
{
    if (raw == QLatin1String("true"))
    {
        return true;
    }
    if (raw == QLatin1String("false"))
    {
        return false;
    }
    return std::nullopt;
}

std::optional<uint8_t> parseUint8Strict(const QString& raw, uint8_t maxValue)
{
    if (raw.isEmpty())
    {
        return std::nullopt;
    }
    for (const QChar ch : raw)
    {
        if (!ch.isDigit())
        {
            return std::nullopt;
        }
    }
    bool ok = false;
    const unsigned int val = raw.toUInt(&ok, 10);
    if (!ok || val > maxValue)
    {
        return std::nullopt;
    }
    return static_cast<uint8_t>(val);
}

std::optional<uint16_t> parseUint16Strict(const QString& raw, uint16_t maxValue)
{
    if (raw.isEmpty())
    {
        return std::nullopt;
    }
    for (const QChar ch : raw)
    {
        if (!ch.isDigit())
        {
            return std::nullopt;
        }
    }
    bool ok = false;
    const unsigned int val = raw.toUInt(&ok, 10);
    if (!ok || val > maxValue)
    {
        return std::nullopt;
    }
    return static_cast<uint16_t>(val);
}

std::optional<int> parseSignedIntStrict(const QString& raw, int minValue, int maxValue)
{
    if (raw.isEmpty())
    {
        return std::nullopt;
    }
    int start = 0;
    if (raw[0] == QLatin1Char('-') || raw[0] == QLatin1Char('+'))
    {
        start = 1;
    }
    if (start >= raw.size())
    {
        return std::nullopt;
    }
    for (int i = start; i < raw.size(); ++i)
    {
        if (!raw[i].isDigit())
        {
            return std::nullopt;
        }
    }
    bool ok = false;
    const int val = raw.toInt(&ok, 10);
    if (!ok || val < minValue || val > maxValue)
    {
        return std::nullopt;
    }
    return val;
}

std::optional<FaderPortLedState> parseLedState(const QString& raw)
{
    if (raw == QLatin1String("off"))
    {
        return FaderPortLedState::Off;
    }
    if (raw == QLatin1String("flash"))
    {
        return FaderPortLedState::Flash;
    }
    if (raw == QLatin1String("on"))
    {
        return FaderPortLedState::On;
    }
    return std::nullopt;
}

QJsonArray bytesToJsonArray(const QByteArray& bytes)
{
    QJsonArray arr;
    for (const char c : bytes)
    {
        arr.append(static_cast<int>(static_cast<uint8_t>(c)));
    }
    return arr;
}

bool endpointStillOnline(
    const std::vector<astro::midi::MIDIEndpointInfo>& endpoints,
    const QString& endpointId,
    astro::midi::MIDIDirection direction)
{
    for (const auto& ep : endpoints)
    {
        if (ep.id == endpointId && ep.direction == direction)
        {
            return !ep.isOffline && !ep.isVirtual && !ep.isMock && ep.isHardware;
        }
    }
    return false;
}

bool mockEndpointStillOnline(
    const std::vector<astro::midi::MIDIEndpointInfo>& endpoints,
    const QString& endpointId,
    astro::midi::MIDIDirection direction)
{
    for (const auto& ep : endpoints)
    {
        if (ep.id == endpointId && ep.direction == direction)
        {
            return ep.isMock && ep.mockDeviceId == QLatin1String("faderport")
                && astro::midi::MIDIConnectionPolicy::visible(ep, /*allowMockConnections=*/true);
        }
    }
    return false;
}

} // namespace

FaderPortNativeSession::FaderPortNativeSession(const FaderPortNativeSessionConfig& config)
    : config_(config)
{
    config_.channel = 1;
    if (config_.faderRateHz < 1 || config_.faderRateHz > 20)
    {
        config_.faderRateHz = 10;
    }
    if (!usesMidiTransport())
    {
        connected_ = true;
        displayAuthorized_ = true;
        config_.allowDisplayWrite = true;
        config_.allowRecall = true;
        generation_ = 1;
    }
}

std::optional<FaderPortProtocolMode> FaderPortNativeSession::parseNativeMode(const QString& text)
{
    if (text == QLatin1String("Native"))
    {
        return FaderPortProtocolMode::Native;
    }
    if (text == QLatin1String("MCU"))
    {
        return FaderPortProtocolMode::MCU;
    }
    return std::nullopt;
}

QString FaderPortNativeSession::nativeModeName(FaderPortProtocolMode mode)
{
    switch (mode)
    {
    case FaderPortProtocolMode::Native:
        return QStringLiteral("Native");
    case FaderPortProtocolMode::MCU:
        return QStringLiteral("MCU");
    default:
        return QStringLiteral("Native");
    }
}

bool FaderPortNativeSession::isDisplayPayload(const QByteArray& bytes) const noexcept
{
    if (bytes.size() != 3 || isMotorMessage(bytes))
    {
        return false;
    }
    const auto b0 = static_cast<uint8_t>(bytes[0]);
    const auto b1 = static_cast<uint8_t>(bytes[1]);
    const auto b2 = static_cast<uint8_t>(bytes[2]);
    if (b1 >= 0x80U || b2 >= 0x80U)
    {
        return false;
    }
    // Never allow motor Pitch Bend or Program Change through the display path.
    const uint8_t kind = b0 & 0xF0U;
    if (kind == kStatusPitchBend || kind == 0xC0U)
    {
        return false;
    }

    const auto btn = buttonFromNote(b1);
    if (!btn.has_value())
    {
        return false;
    }
    const auto info = buttonInfo(*btn);
    if (!info.has_value())
    {
        return false;
    }

    if (b0 == kStatusNoteOn)
    {
        return info->hasLed && (b2 == kLedOff || b2 == kLedFlash || b2 == kLedOn);
    }
    if (config_.mode == FaderPortProtocolMode::Native
        && (b0 == kStatusRedLed || b0 == kStatusGreenLed || b0 == kStatusBlueLed))
    {
        return info->hasRgbLed;
    }
    return false;
}

void FaderPortNativeSession::resetGenerationState()
{
    observedFader_.reset();
    faderTouched_.reset();
    initialReleaseConfirmed_ = false;
    lastRecallSec_.reset();
    pressed_.clear();
    pendingQueue_.clear();
    lastAcceptedDisplay_.clear();
    displayTokens_ = kHardwareDisplayBurst;
    displayCooldownUntilSec_ = 0.0;
}

void FaderPortNativeSession::attachHardware(double nowSec)
{
    ++generation_;
    connected_ = true;
    displayAuthorized_ = config_.allowDisplayWrite && !config_.outputEndpointId.isEmpty();
    lastTokenRefillSec_ = nowSec;
    resetGenerationState();
    appendLog(QStringLiteral("note"), {}, QStringLiteral("attached"), nowSec);
}

void FaderPortNativeSession::detachHardware(double nowSec, const QString& noteText)
{
    if (!connected_)
    {
        return;
    }
    ++generation_;
    connected_ = false;
    displayAuthorized_ = false;
    resetGenerationState();
    appendLog(
        QStringLiteral("note"),
        {},
        noteText.isEmpty() ? QStringLiteral("detached") : noteText,
        nowSec);
}

void FaderPortNativeSession::withdrawDisplay(double nowSec, const QString& noteText)
{
    if (!displayAuthorized_)
    {
        return;
    }
    displayAuthorized_ = false;
    pendingQueue_.clear();
    lastAcceptedDisplay_.clear();
    appendLog(
        QStringLiteral("note"),
        {},
        noteText.isEmpty()
            ? QStringLiteral("display authorization withdrawn after endpoint loss")
            : noteText,
        nowSec);
}

void FaderPortNativeSession::receiveMidi(const QByteArray& bytes, double nowSec)
{
    if (!connected_)
    {
        return;
    }
    const auto decoded = decodeMIDI(bytes);
    if (!decoded.has_value())
    {
        return;
    }

    switch (decoded->kind)
    {
    case FaderPortDecodedEvent::Kind::Button: {
        const QString& elementId = decoded->controlId;
        if (decoded->pressed)
        {
            pressed_.insert(elementId);
        }
        else
        {
            pressed_.erase(elementId);
        }
        const QString detail = decoded->pressed
            ? QStringLiteral("%1 press true").arg(elementId)
            : QStringLiteral("%1 release false").arg(elementId);
        appendLog(QStringLiteral("input"), bytes, detail, nowSec);
        return;
    }
    case FaderPortDecodedEvent::Kind::FaderTouch: {
        faderTouched_ = decoded->pressed;
        initialReleaseConfirmed_ = false;
        const QString detail = decoded->pressed
            ? QStringLiteral("fader contactBegan true")
            : QStringLiteral("fader contactEnded false");
        appendLog(QStringLiteral("input"), bytes, detail, nowSec);
        return;
    }
    case FaderPortDecodedEvent::Kind::FaderMove: {
        observedFader_ = decoded->raw14Bit;
        if (!config_.isHardware)
        {
            mockFader_ = decoded->raw14Bit;
        }
        appendLog(
            QStringLiteral("input"),
            bytes,
            QStringLiteral("fader absolute %1").arg(decoded->raw14Bit),
            nowSec);
        return;
    }
    case FaderPortDecodedEvent::Kind::EncoderTurn: {
        appendLog(
            QStringLiteral("input"),
            bytes,
            QStringLiteral("encoder.turn relative %1").arg(decoded->relativeDelta),
            nowSec);
        return;
    }
    case FaderPortDecodedEvent::Kind::FootSwitch: {
        if (decoded->pressed)
        {
            pressed_.insert(QStringLiteral("foot-switch"));
        }
        else
        {
            pressed_.erase(QStringLiteral("foot-switch"));
        }
        const QString detail = decoded->pressed
            ? QStringLiteral("foot-switch press true")
            : QStringLiteral("foot-switch release false");
        appendLog(QStringLiteral("input"), bytes, detail, nowSec);
        return;
    }
    case FaderPortDecodedEvent::Kind::Unknown:
        return;
    }
}

void FaderPortNativeSession::pump(double nowSec, const WriteFn& writeFn)
{
    if (!isDisplayAvailable() || pendingQueue_.empty())
    {
        return;
    }

    if (usesMidiTransport())
    {
        if (nowSec < displayCooldownUntilSec_)
        {
            return;
        }
        const double elapsed = std::max(0.0, nowSec - lastTokenRefillSec_);
        displayTokens_ = std::min(
            kHardwareDisplayBurst,
            displayTokens_ + elapsed * kHardwareDisplayPerSecond);
        lastTokenRefillSec_ = nowSec;
    }

    while (!pendingQueue_.empty())
    {
        if (usesMidiTransport())
        {
            if (displayTokens_ < 1.0)
            {
                break;
            }
            displayTokens_ -= 1.0;
        }

        const PendingDisplay item = pendingQueue_.front();
        pendingQueue_.pop_front();

        const auto res = deliverMessages(item.targetId, item.messages, true, nowSec, writeFn);
        if (res.accepted)
        {
            lastAcceptedDisplay_[item.targetId] = item.messages;
        }
        else if (usesMidiTransport())
        {
            displayCooldownUntilSec_ = nowSec + kHardwareDisplayFailureCooldownSec;
            break;
        }
    }
}

FaderPortNativeSendResult FaderPortNativeSession::deliverMessages(
    const QString& targetId,
    const std::vector<QByteArray>& messages,
    bool isDisplay,
    double nowSec,
    const WriteFn& writeFn)
{
    FaderPortNativeSendResult res = FaderPortNativeSendResult::ok();
    QByteArray combinedBytes;

    if (messages.empty())
    {
        res = FaderPortNativeSendResult::notAttempted(QStringLiteral("empty payload"));
    }
    else
    {
        for (const QByteArray& bytes : messages)
        {
            combinedBytes.append(bytes);
            if (isDisplay && !isDisplayPayload(bytes))
            {
                res = FaderPortNativeSendResult::notAttempted(
                    QStringLiteral("refused by final display gate"));
                break;
            }
        }
        if (res.accepted)
        {
            if (!usesMidiTransport())
            {
                res = FaderPortNativeSendResult::ok();
            }
            else if (!writeFn)
            {
                res = FaderPortNativeSendResult::notAttempted(QStringLiteral("no transport"));
            }
            else
            {
                for (const QByteArray& bytes : messages)
                {
                    res = writeFn(bytes);
                    if (!res.accepted)
                    {
                        break;
                    }
                }
            }
        }
    }

    QString outcome;
    std::optional<QString> reason;
    if (res.accepted)
    {
        outcome = QStringLiteral("accepted");
    }
    else if (res.attempted)
    {
        outcome = QStringLiteral("rejected");
        reason = res.reason.isEmpty() ? QStringLiteral("transport rejected") : res.reason;
    }
    else
    {
        outcome = QStringLiteral("notAttempted");
        reason = res.reason.isEmpty() ? QStringLiteral("not attempted") : res.reason;
    }

    appendLog(
        QStringLiteral("output"),
        combinedBytes,
        QStringLiteral("%1 %2").arg(targetId, outcome),
        nowSec,
        outcome,
        reason);
    return res;
}

bool FaderPortNativeSession::parseDisplayCommand(
    const QStringList& args,
    QString& targetIdOut,
    std::vector<QByteArray>& messagesOut,
    QString& errorOut) const
{
    messagesOut.clear();
    if (args.isEmpty())
    {
        errorOut = QStringLiteral("invalid display arguments");
        return false;
    }

    const QString& kind = args[0];
    if (kind == QLatin1String("led") && args.size() == 3)
    {
        const auto note = parseUint8Strict(args[1], 127U);
        if (!note.has_value())
        {
            errorOut = QStringLiteral("invalid LED note");
            return false;
        }
        const auto btn = buttonFromNote(*note);
        const auto info = btn.has_value() ? buttonInfo(*btn) : std::nullopt;
        if (!info.has_value() || !info->hasLed)
        {
            errorOut = QStringLiteral("unsupported LED button note");
            return false;
        }
        const auto state = parseLedState(args[2]);
        if (!state.has_value())
        {
            errorOut = QStringLiteral("invalid LED state (expected off|flash|on)");
            return false;
        }
        const QByteArray encoded = encodeLed(*btn, *state);
        if (encoded.isEmpty())
        {
            errorOut = QStringLiteral("failed to encode LED command");
            return false;
        }
        targetIdOut = QStringLiteral("led.%1").arg(*note);
        messagesOut.push_back(encoded);
        return true;
    }

    if (kind == QLatin1String("rgb") && (args.size() == 5 || args.size() == 6))
    {
        if (config_.mode != FaderPortProtocolMode::Native)
        {
            errorOut = QStringLiteral("RGB LED output requires Native mode");
            return false;
        }
        const auto note = parseUint8Strict(args[1], 127U);
        const auto r = parseUint8Strict(args[2], 127U);
        const auto g = parseUint8Strict(args[3], 127U);
        const auto b = parseUint8Strict(args[4], 127U);
        if (!note.has_value() || !r.has_value() || !g.has_value() || !b.has_value())
        {
            errorOut = QStringLiteral("invalid RGB LED arguments (note/r/g/b must be 0..127)");
            return false;
        }
        const auto btn = buttonFromNote(*note);
        const auto info = btn.has_value() ? buttonInfo(*btn) : std::nullopt;
        if (!info.has_value() || !info->hasRgbLed)
        {
            errorOut = QStringLiteral("button note does not support RGB LED");
            return false;
        }

        messagesOut = encodeRgbLed(*btn, *r, *g, *b);
        if (messagesOut.size() != 3)
        {
            errorOut = QStringLiteral("failed to encode RGB LED messages");
            return false;
        }

        if (args.size() == 6)
        {
            const auto state = parseLedState(args[5]);
            if (!state.has_value())
            {
                errorOut = QStringLiteral("invalid LED state (expected off|flash|on)");
                return false;
            }
            messagesOut.push_back(encodeLed(*btn, *state));
            // Share the led.<note> coalescing slot so RGB+state and plain LED off never reorder.
            targetIdOut = QStringLiteral("led.%1").arg(*note);
        }
        else
        {
            targetIdOut = QStringLiteral("rgb.%1").arg(*note);
        }
        return true;
    }

    errorOut = QStringLiteral("invalid display command");
    return false;
}

bool FaderPortNativeSession::parseSimulatedAction(
    const QStringList& args,
    QByteArray& bytesOut,
    std::optional<uint16_t>& mockFaderOut,
    QString& errorOut) const
{
    mockFaderOut.reset();
    if (args.isEmpty())
    {
        errorOut = QStringLiteral("invalid simulated action");
        return false;
    }

    const QString& kind = args[0];
    if (kind == QLatin1String("button") && args.size() == 3)
    {
        const auto note = parseUint8Strict(args[1], 127U);
        const auto pressed = parseBoolText(args[2]);
        if (!note.has_value() || !pressed.has_value())
        {
            errorOut = QStringLiteral("invalid button action");
            return false;
        }
        const auto btn = buttonFromNote(*note);
        if (!btn.has_value())
        {
            errorOut = QStringLiteral("unsupported button note");
            return false;
        }
        bytesOut = encodeButtonInput(*btn, *pressed);
        return true;
    }

    if (kind == QLatin1String("fader-touch") && args.size() == 2)
    {
        const auto touched = parseBoolText(args[1]);
        if (!touched.has_value())
        {
            errorOut = QStringLiteral("invalid fader-touch action");
            return false;
        }
        bytesOut = encodeFaderTouch(*touched);
        return true;
    }

    if (kind == QLatin1String("fader") && args.size() == 2)
    {
        const auto raw = parseUint16Strict(args[1], kFaderMax14Bit);
        if (!raw.has_value())
        {
            errorOut = QStringLiteral("invalid fader value (expected 0..16383)");
            return false;
        }
        bytesOut = encodeMotorFaderRaw(*raw);
        mockFaderOut = *raw;
        return true;
    }

    if (kind == QLatin1String("encoder") && args.size() == 2)
    {
        const auto delta = parseSignedIntStrict(args[1], -63, 63);
        if (!delta.has_value() || *delta == 0)
        {
            errorOut = QStringLiteral("invalid encoder delta (expected -63..-1 or 1..63)");
            return false;
        }
        bytesOut = encodeEncoderDelta(*delta);
        return true;
    }

    if (kind == QLatin1String("foot-switch") && args.size() == 2)
    {
        const auto pressed = parseBoolText(args[1]);
        if (!pressed.has_value())
        {
            errorOut = QStringLiteral("invalid foot-switch action");
            return false;
        }
        bytesOut = QByteArray(3, Qt::Uninitialized);
        bytesOut[0] = static_cast<char>(kStatusNoteOn);
        bytesOut[1] = static_cast<char>(kNoteFootSwitch);
        bytesOut[2] = static_cast<char>(*pressed ? 0x7FU : 0x00U);
        return true;
    }

    errorOut = QStringLiteral("invalid simulated action");
    return false;
}

void FaderPortNativeSession::appendLog(
    const QString& kind,
    const QByteArray& bytes,
    const QString& detail,
    double nowSec,
    std::optional<QString> outcome,
    std::optional<QString> reason)
{
    FaderPortNativeLogEntry entry;
    entry.id = ++nextLogId_;
    entry.atSec = nowSec;
    entry.generation = generation_;
    entry.kind = kind;
    entry.bytes = bytes;
    entry.detail = detail;
    entry.outcome = std::move(outcome);
    entry.reason = std::move(reason);
    log_.push_back(std::move(entry));
    while (static_cast<int>(log_.size()) > kLogLimit)
    {
        log_.pop_front();
    }
}

QJsonObject FaderPortNativeSession::buildStatusJson() const
{
    QJsonArray pendingArr;
    for (const auto& item : pendingQueue_)
    {
        pendingArr.append(item.targetId);
    }

    QJsonArray pressedArr;
    for (const auto& elem : pressed_)
    {
        pressedArr.append(elem);
    }

    QJsonObject status{
        {QStringLiteral("source"),
         config_.isHardware ? QStringLiteral("hardware") : QStringLiteral("simulation")},
        {QStringLiteral("mode"), nativeModeName(config_.mode)},
        {QStringLiteral("channel"), static_cast<int>(config_.channel)},
        {QStringLiteral("generation"), static_cast<qint64>(generation_)},
        {QStringLiteral("connected"), connected_},
        {QStringLiteral("inputID"),
         config_.inputEndpointId.isEmpty() ? QJsonValue(QJsonValue::Null)
                                           : QJsonValue(config_.inputEndpointId)},
        {QStringLiteral("outputID"),
         config_.outputEndpointId.isEmpty() ? QJsonValue(QJsonValue::Null)
                                            : QJsonValue(config_.outputEndpointId)},
        {QStringLiteral("displayWrite"), isDisplayAvailable()},
        {QStringLiteral("pendingDisplayTargets"), pendingArr},
        {QStringLiteral("faderRecall"), config_.allowRecall && isDisplayAvailable()},
        {QStringLiteral("faderRecallReady"), faderRecallReady()},
        {QStringLiteral("faderMax"), static_cast<int>(kFaderMax14Bit)},
        {QStringLiteral("pressed"), pressedArr},
        {QStringLiteral("cursor"), nextLogId_},
    };

    if (!usesMidiTransport())
    {
        status.insert(QStringLiteral("faderPosition"), static_cast<int>(mockFader_));
    }
    else if (observedFader_.has_value())
    {
        status.insert(QStringLiteral("faderPosition"), static_cast<int>(*observedFader_));
    }
    else
    {
        status.insert(QStringLiteral("faderPosition"), QJsonValue::Null);
    }

    if (faderTouched_.has_value())
    {
        status.insert(QStringLiteral("faderTouched"), *faderTouched_);
    }
    else
    {
        status.insert(QStringLiteral("faderTouched"), QJsonValue::Null);
    }

    return status;
}

QJsonObject FaderPortNativeSession::makeOkReply(const QString& id, const QJsonObject& result)
{
    return QJsonObject{
        {QStringLiteral("id"), id},
        {QStringLiteral("ok"), true},
        {QStringLiteral("result"), result},
    };
}

QJsonObject FaderPortNativeSession::makeErrorReply(
    const std::optional<QString>& id,
    const QString& code,
    const QString& message)
{
    QJsonObject obj{
        {QStringLiteral("ok"), false},
        {QStringLiteral("error"),
         QJsonObject{
             {QStringLiteral("code"), code},
             {QStringLiteral("message"), message},
         }},
    };
    if (id.has_value())
    {
        obj.insert(QStringLiteral("id"), *id);
    }
    else
    {
        obj.insert(QStringLiteral("id"), QJsonValue::Null);
    }
    return obj;
}

QJsonObject FaderPortNativeSession::handleLine(
    const QByteArray& line,
    double nowSec,
    const WriteFn& writeFn,
    bool& shouldQuit)
{
    shouldQuit = false;
    if (static_cast<std::size_t>(line.size()) > kMaxRequestBytes)
    {
        return makeErrorReply(
            std::nullopt,
            QStringLiteral("invalid_request"),
            QStringLiteral("request exceeds 8192 bytes"));
    }

    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(line, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject())
    {
        return makeErrorReply(
            std::nullopt,
            QStringLiteral("invalid_request"),
            QStringLiteral("expected a JSON request with string id and op"));
    }

    return handleCommand(doc.object(), nowSec, writeFn, shouldQuit);
}

QJsonObject FaderPortNativeSession::handleCommand(
    const QJsonObject& commandObj,
    double nowSec,
    const WriteFn& writeFn,
    bool& shouldQuit)
{
    shouldQuit = false;

    const QJsonValue idVal = commandObj.value(QStringLiteral("id"));
    const QJsonValue opVal = commandObj.value(QStringLiteral("op"));
    if (!idVal.isString() || !opVal.isString())
    {
        return makeErrorReply(
            std::nullopt,
            QStringLiteral("invalid_request"),
            QStringLiteral("expected a JSON request with string id and op"));
    }

    const QString id = idVal.toString();
    const QString op = opVal.toString();

    QStringList args;
    if (commandObj.contains(QStringLiteral("args")))
    {
        const QJsonValue argsVal = commandObj.value(QStringLiteral("args"));
        if (!argsVal.isArray())
        {
            return makeErrorReply(
                id,
                QStringLiteral("invalid_arguments"),
                QStringLiteral("args must be an array of strings"));
        }
        for (const QJsonValue& item : argsVal.toArray())
        {
            if (!item.isString())
            {
                return makeErrorReply(
                    id,
                    QStringLiteral("invalid_arguments"),
                    QStringLiteral("args must be an array of strings"));
            }
            args.append(item.toString());
        }
    }

    pump(nowSec, writeFn);

    if (op == QLatin1String("status"))
    {
        return makeOkReply(id, buildStatusJson());
    }

    if (op == QLatin1String("events"))
    {
        const QJsonValue afterVal = commandObj.value(QStringLiteral("after"));
        int after = 0;
        if (!afterVal.isUndefined() && !afterVal.isNull())
        {
            if (!afterVal.isDouble())
            {
                return makeErrorReply(
                    id,
                    QStringLiteral("invalid_arguments"),
                    QStringLiteral("invalid event cursor"));
            }
            const double rawAfter = afterVal.toDouble(-1.0);
            if (rawAfter < 0.0 || rawAfter != static_cast<double>(static_cast<int>(rawAfter)))
            {
                return makeErrorReply(
                    id,
                    QStringLiteral("invalid_arguments"),
                    QStringLiteral("invalid event cursor"));
            }
            after = static_cast<int>(rawAfter);
        }
        if (after < 0 || after > nextLogId_)
        {
            return makeErrorReply(
                id,
                QStringLiteral("invalid_arguments"),
                QStringLiteral("invalid event cursor"));
        }

        const int firstId = log_.empty() ? (nextLogId_ + 1) : log_.front().id;
        const bool truncated = (firstId - 1) > after;

        QJsonArray entriesArr;
        for (const auto& entry : log_)
        {
            if (entry.id <= after)
            {
                continue;
            }
            QJsonObject entryObj{
                {QStringLiteral("id"), entry.id},
                {QStringLiteral("at"), entry.atSec},
                {QStringLiteral("generation"), static_cast<qint64>(entry.generation)},
                {QStringLiteral("kind"), entry.kind},
                {QStringLiteral("bytes"), bytesToJsonArray(entry.bytes)},
                {QStringLiteral("detail"), entry.detail},
            };
            if (entry.outcome.has_value())
            {
                entryObj.insert(QStringLiteral("outcome"), *entry.outcome);
            }
            if (entry.reason.has_value())
            {
                entryObj.insert(QStringLiteral("reason"), *entry.reason);
            }
            entriesArr.append(entryObj);
        }

        return makeOkReply(
            id,
            QJsonObject{
                {QStringLiteral("cursor"), nextLogId_},
                {QStringLiteral("truncated"), truncated},
                {QStringLiteral("entries"), entriesArr},
            });
    }

    if (op == QLatin1String("display"))
    {
        if (!isDisplayAvailable())
        {
            return makeErrorReply(
                id,
                QStringLiteral("display_unavailable"),
                QStringLiteral("display output is not authorized"));
        }

        QString targetId;
        std::vector<QByteArray> messages;
        QString parseErr;
        if (!parseDisplayCommand(args, targetId, messages, parseErr))
        {
            return makeErrorReply(id, QStringLiteral("invalid_arguments"), parseErr);
        }

        bool replacedPending = false;
        for (auto& existing : pendingQueue_)
        {
            if (existing.targetId == targetId)
            {
                existing.messages = messages;
                replacedPending = true;
                break;
            }
        }

        QString state = QStringLiteral("queued");
        if (!replacedPending)
        {
            const auto it = lastAcceptedDisplay_.find(targetId);
            if (it != lastAcceptedDisplay_.end() && it->second == messages)
            {
                state = QStringLiteral("alreadyAccepted");
            }
            else
            {
                pendingQueue_.push_back(PendingDisplay{targetId, std::move(messages)});
            }
        }

        pump(nowSec, writeFn);
        return makeOkReply(
            id,
            QJsonObject{
                {QStringLiteral("state"), state},
                {QStringLiteral("target"), targetId},
            });
    }

    if (op == QLatin1String("act"))
    {
        if (config_.isHardware)
        {
            return makeErrorReply(
                id,
                QStringLiteral("simulation_only"),
                QStringLiteral("act is only permitted in simulation sessions"));
        }
        QByteArray bytes;
        std::optional<uint16_t> mockFader;
        QString parseErr;
        if (!parseSimulatedAction(args, bytes, mockFader, parseErr))
        {
            return makeErrorReply(id, QStringLiteral("invalid_arguments"), parseErr);
        }
        receiveMidi(bytes, nowSec);
        if (mockFader.has_value())
        {
            mockFader_ = *mockFader;
        }
        return makeOkReply(id, QJsonObject{{QStringLiteral("state"), QStringLiteral("applied")}});
    }

    if (op == QLatin1String("confirm-fader-released"))
    {
        if (!config_.allowRecall || !isDisplayAvailable() || args.size() != 1)
        {
            return makeErrorReply(
                id,
                QStringLiteral("recall_refused"),
                QStringLiteral("motor output unavailable or generation changed"));
        }
        bool okGen = false;
        const quint64 requestedGen = args[0].toULongLong(&okGen, 10);
        if (!okGen || requestedGen != generation_ || faderTouched_.value_or(false))
        {
            return makeErrorReply(
                id,
                QStringLiteral("recall_refused"),
                QStringLiteral("motor output unavailable or generation changed"));
        }
        initialReleaseConfirmed_ = true;
        return makeOkReply(id, QJsonObject{{QStringLiteral("state"), QStringLiteral("confirmed")}});
    }

    if (op == QLatin1String("recall"))
    {
        if (!config_.allowRecall)
        {
            return makeErrorReply(
                id,
                QStringLiteral("simulation_only"),
                QStringLiteral("motor recall is not enabled"));
        }
        const int expectedArgs = config_.isHardware ? 2 : 1;
        if (args.size() != expectedArgs)
        {
            return makeErrorReply(
                id,
                QStringLiteral("invalid_arguments"),
                QStringLiteral("recall requires a 0 to 16383 target and, on hardware, a generation"));
        }
        const auto target = parseUint16Strict(args[0], kFaderMax14Bit);
        if (!target.has_value())
        {
            return makeErrorReply(
                id,
                QStringLiteral("invalid_arguments"),
                QStringLiteral("recall requires a 0 to 16383 target and, on hardware, a generation"));
        }
        if (config_.isHardware)
        {
            bool okGen = false;
            const quint64 requestedGen = args[1].toULongLong(&okGen, 10);
            if (!isDisplayAvailable() || !okGen || requestedGen != generation_)
            {
                return makeErrorReply(
                    id,
                    QStringLiteral("recall_refused"),
                    QStringLiteral("endpoint or generation changed"));
            }
        }
        else if (usesMidiTransport() && !isDisplayAvailable())
        {
            return makeErrorReply(
                id,
                QStringLiteral("recall_refused"),
                QStringLiteral("endpoint or generation changed"));
        }

        if (faderTouched_.value_or(false))
        {
            appendLog(
                QStringLiteral("note"),
                {},
                QStringLiteral("recall suppressed: fader_touched"),
                nowSec);
            return makeOkReply(
                id,
                QJsonObject{
                    {QStringLiteral("state"), QStringLiteral("suppressed")},
                    {QStringLiteral("reason"), QStringLiteral("fader_touched")},
                });
        }
        if (!faderRecallReady())
        {
            appendLog(
                QStringLiteral("note"),
                {},
                QStringLiteral("recall suppressed: fader_contact_unknown"),
                nowSec);
            return makeOkReply(
                id,
                QJsonObject{
                    {QStringLiteral("state"), QStringLiteral("suppressed")},
                    {QStringLiteral("reason"), QStringLiteral("fader_contact_unknown")},
                });
        }

        const double minIntervalSec = 1.0 / static_cast<double>(config_.faderRateHz);
        if (lastRecallSec_.has_value() && (nowSec - *lastRecallSec_) < minIntervalSec)
        {
            appendLog(
                QStringLiteral("note"),
                {},
                QStringLiteral("recall suppressed: rate_limited"),
                nowSec);
            return makeOkReply(
                id,
                QJsonObject{
                    {QStringLiteral("state"), QStringLiteral("suppressed")},
                    {QStringLiteral("reason"), QStringLiteral("rate_limited")},
                });
        }

        const QByteArray motorBytes = encodeMotorFaderRaw(*target);
        const auto sendRes =
            deliverMessages(QStringLiteral("fader"), {motorBytes}, false, nowSec, writeFn);
        if (!sendRes.accepted)
        {
            return makeErrorReply(
                id,
                QStringLiteral("recall_refused"),
                sendRes.reason.isEmpty() ? QStringLiteral("motor write was not accepted") : sendRes.reason);
        }

        lastRecallSec_ = nowSec;
        if (!config_.isHardware)
        {
            mockFader_ = *target;
            if (config_.attachMockMidi)
            {
                observedFader_ = *target;
            }
        }
        return makeOkReply(id, QJsonObject{{QStringLiteral("state"), QStringLiteral("applied")}});
    }

    if (op == QLatin1String("quit"))
    {
        shouldQuit = true;
        return makeOkReply(id, QJsonObject{{QStringLiteral("state"), QStringLiteral("closing")}});
    }

    return makeErrorReply(
        id,
        QStringLiteral("invalid_request"),
        QStringLiteral("unknown operation: %1").arg(op));
}

int FaderPortNativeSession::runInteractive(
    const FaderPortNativeSessionConfig& config,
    astro::midi::IMIDITransport* transport,
    std::FILE* inStream,
    std::FILE* outStream,
    QString* errorOut)
{
    if (inStream == nullptr || outStream == nullptr)
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("session requires valid input and output streams");
        }
        return 2;
    }

    if (config.isHardware && config.attachMockMidi)
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("cannot combine hardware and mock MIDI attachment");
        }
        return 2;
    }

    FaderPortNativeSession session(config);
    QElapsedTimer clock;
    clock.start();
    auto nowSec = [&clock]() -> double {
        return static_cast<double>(clock.nsecsElapsed()) / 1e9;
    };

    if (config.isHardware)
    {
        if (transport == nullptr)
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("hardware session requires a MIDI transport");
            }
            return 2;
        }
        if (config.inputEndpointId.isEmpty())
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("hardware session requires --input <endpoint-id>");
            }
            return 2;
        }

        const auto endpoints = transport->listEndpoints();
        const astro::midi::DeviceMatchRule rule = matchRule();

        auto findMatched = [&](const QString& id, astro::midi::MIDIDirection dir)
            -> std::optional<astro::midi::MIDIEndpointInfo> {
            for (const auto& ep : endpoints)
            {
                if (ep.id == id && ep.direction == dir && !ep.isOffline && !ep.isVirtual
                    && !ep.isMock && ep.isHardware
                    && astro::midi::DeviceMatcher::matches(ep, rule))
                {
                    return ep;
                }
            }
            return std::nullopt;
        };

        const auto inputEp = findMatched(config.inputEndpointId, astro::midi::MIDIDirection::Input);
        if (!inputEp.has_value())
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("hardware sessions require an online FaderPort v2 input source");
            }
            return 1;
        }

        if (config.allowDisplayWrite)
        {
            if (config.outputEndpointId.isEmpty())
            {
                if (errorOut != nullptr)
                {
                    *errorOut = QStringLiteral("--write requires --output <endpoint-id>");
                }
                return 2;
            }
            const auto outputEp =
                findMatched(config.outputEndpointId, astro::midi::MIDIDirection::Output);
            if (!outputEp.has_value())
            {
                if (errorOut != nullptr)
                {
                    *errorOut = QStringLiteral("--output requires an online FaderPort v2 destination");
                }
                return 1;
            }
            if (!inputEp->deviceId.isEmpty() && !outputEp->deviceId.isEmpty()
                && inputEp->deviceId != outputEp->deviceId)
            {
                if (errorOut != nullptr)
                {
                    *errorOut = QStringLiteral("input and output must belong to the same MIDI device");
                }
                return 1;
            }
        }
    }
    else if (config.attachMockMidi)
    {
        if (transport == nullptr)
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("mock MIDI session requires a MIDI transport");
            }
            return 2;
        }
        if (config.inputEndpointId.isEmpty() || config.outputEndpointId.isEmpty())
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("mock MIDI session requires paired --input and --output endpoints");
            }
            return 2;
        }
        if (config.allowRecall && !config.allowDisplayWrite)
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("--allow-recall requires --write and --output");
            }
            return 2;
        }

        const auto endpoints = transport->listEndpoints();
        bool isMock = false;
        QString policyErr;
        if (!astro::midi::MIDIConnectionPolicy::validate(
                endpoints,
                config.inputEndpointId,
                config.outputEndpointId,
                /*allowMockConnections=*/true,
                &isMock,
                &policyErr)
            || !isMock)
        {
            if (errorOut != nullptr)
            {
                *errorOut = (!isMock && policyErr.isEmpty())
                    ? QStringLiteral("simulation mock MIDI session only accepts paired AstroController Mock endpoints")
                    : (policyErr.isEmpty()
                           ? QStringLiteral("invalid mock MIDI endpoint pair")
                           : policyErr);
            }
            return 1;
        }

        if (!mockEndpointStillOnline(endpoints, config.inputEndpointId, astro::midi::MIDIDirection::Input)
            || !mockEndpointStillOnline(endpoints, config.outputEndpointId, astro::midi::MIDIDirection::Output))
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("mock MIDI endpoints must match device 'faderport'");
            }
            return 1;
        }
    }

    struct SharedState
    {
        std::mutex mutex;
        std::condition_variable cv;
        std::deque<QByteArray> stdinLines;
        std::deque<QByteArray> midiFrames;
        bool stdinEof = false;
    };
    auto shared = std::make_shared<SharedState>();

    const bool useTransport = config.isHardware || config.attachMockMidi;
    if (useTransport)
    {
        const bool expectMock = config.attachMockMidi;
        const QString expectedInputId = config.inputEndpointId;
        transport->setReceiveCallback([shared, expectMock, expectedInputId](const astro::midi::MIDIMessage& msg) {
            if (msg.data.isEmpty())
            {
                return;
            }
            if (expectMock && (msg.isHardwareOrigin || msg.endpointId != expectedInputId))
            {
                return;
            }
            {
                std::lock_guard<std::mutex> lock(shared->mutex);
                shared->midiFrames.push_back(msg.data);
            }
            shared->cv.notify_one();
        });

        QString openErr;
        if (!transport->openInput(config.inputEndpointId, &openErr))
        {
            transport->setReceiveCallback({});
            if (errorOut != nullptr)
            {
                *errorOut = openErr.isEmpty()
                    ? QStringLiteral("failed to open FaderPort v2 input endpoint")
                    : openErr;
            }
            return 1;
        }

        if (config.allowDisplayWrite && !config.outputEndpointId.isEmpty())
        {
            if (!transport->openOutput(config.outputEndpointId, &openErr))
            {
                transport->setReceiveCallback({});
                transport->closeAll();
                if (errorOut != nullptr)
                {
                    *errorOut = openErr.isEmpty()
                        ? QStringLiteral("failed to open FaderPort v2 output endpoint")
                        : openErr;
                }
                return 1;
            }
        }

        session.attachHardware(nowSec());
    }

    std::thread stdinThread([shared, inStream]() {
        QByteArray current;
        bool overflowed = false;
        char buf[1024];
        while (std::fgets(buf, static_cast<int>(sizeof(buf)), inStream) != nullptr)
        {
            const std::size_t len = std::strlen(buf);
            const bool hasNewline = (len > 0 && buf[len - 1] == '\n');
            const std::size_t payloadLen = hasNewline ? (len - 1) : len;

            if (!overflowed)
            {
                if (static_cast<std::size_t>(current.size()) + payloadLen
                    > FaderPortNativeSession::kMaxRequestBytes)
                {
                    overflowed = true;
                }
                else if (payloadLen > 0)
                {
                    current.append(buf, static_cast<qsizetype>(payloadLen));
                }
            }

            if (hasNewline)
            {
                QByteArray lineToPush;
                if (overflowed)
                {
                    lineToPush = QByteArray(
                        static_cast<qsizetype>(FaderPortNativeSession::kMaxRequestBytes + 1),
                        ' ');
                }
                else
                {
                    lineToPush = current.trimmed();
                }
                current.clear();
                overflowed = false;

                if (!lineToPush.isEmpty())
                {
                    {
                        std::lock_guard<std::mutex> lock(shared->mutex);
                        shared->stdinLines.push_back(std::move(lineToPush));
                    }
                    shared->cv.notify_one();
                }
            }
        }

        if (!current.trimmed().isEmpty() || overflowed)
        {
            QByteArray lineToPush = overflowed
                ? QByteArray(
                      static_cast<qsizetype>(FaderPortNativeSession::kMaxRequestBytes + 1),
                      ' ')
                : current.trimmed();
            std::lock_guard<std::mutex> lock(shared->mutex);
            shared->stdinLines.push_back(std::move(lineToPush));
        }

        {
            std::lock_guard<std::mutex> lock(shared->mutex);
            shared->stdinEof = true;
        }
        shared->cv.notify_one();
    });

    auto writeFn = [transport](const QByteArray& bytes) -> FaderPortNativeSendResult {
        if (transport == nullptr || !transport->isOutputOpen() || !transport->isInputOpen())
        {
            return FaderPortNativeSendResult::notAttempted(QStringLiteral("endpoint unavailable"));
        }
        QString sendErr;
        if (transport->send(bytes, &sendErr))
        {
            return FaderPortNativeSendResult::ok();
        }
        return FaderPortNativeSendResult::rejected(sendErr);
    };

    double lastPresenceCheckSec = nowSec();
    bool shouldQuit = false;

    while (!shouldQuit)
    {
        std::deque<QByteArray> localMidi;
        std::deque<QByteArray> localLines;
        bool eof = false;

        {
            std::unique_lock<std::mutex> lock(shared->mutex);
            shared->cv.wait_for(lock, std::chrono::milliseconds(20), [&shared]() {
                return !shared->midiFrames.empty()
                    || !shared->stdinLines.empty()
                    || shared->stdinEof;
            });
            localMidi.swap(shared->midiFrames);
            localLines.swap(shared->stdinLines);
            eof = shared->stdinEof;
        }

        const double t = nowSec();

        for (const QByteArray& frame : localMidi)
        {
            session.receiveMidi(frame, t);
        }

        if (useTransport && session.isConnected() && (t - lastPresenceCheckSec) >= 0.2)
        {
            lastPresenceCheckSec = t;
            const auto currentEndpoints = transport->listEndpoints();
            bool inputOnline = false;
            bool outputOnline = false;
            if (config.isHardware)
            {
                inputOnline = endpointStillOnline(
                    currentEndpoints,
                    config.inputEndpointId,
                    astro::midi::MIDIDirection::Input);
                outputOnline = endpointStillOnline(
                    currentEndpoints,
                    config.outputEndpointId,
                    astro::midi::MIDIDirection::Output);
            }
            else
            {
                bool stillMock = false;
                const bool pairValid = astro::midi::MIDIConnectionPolicy::validate(
                    currentEndpoints,
                    config.inputEndpointId,
                    config.outputEndpointId,
                    /*allowMockConnections=*/true,
                    &stillMock,
                    nullptr);
                inputOnline = transport->isInputOpen()
                    && mockEndpointStillOnline(
                        currentEndpoints,
                        config.inputEndpointId,
                        astro::midi::MIDIDirection::Input);
                outputOnline = pairValid && stillMock
                    && mockEndpointStillOnline(
                        currentEndpoints,
                        config.outputEndpointId,
                        astro::midi::MIDIDirection::Output);
            }
            if (!inputOnline)
            {
                session.detachHardware(t, QStringLiteral("input endpoint lost"));
                transport->setReceiveCallback({});
                transport->closeAll();
            }
            else if (session.isDisplayAvailable() && !outputOnline)
            {
                session.withdrawDisplay(t);
            }
        }

        session.pump(t, writeFn);

        for (const QByteArray& line : localLines)
        {
            const QJsonObject reply = session.handleLine(line, nowSec(), writeFn, shouldQuit);
            QByteArray encoded = QJsonDocument(reply).toJson(QJsonDocument::Compact);
            encoded.append('\n');
            std::fwrite(encoded.constData(), 1, static_cast<std::size_t>(encoded.size()), outStream);
            std::fflush(outStream);
            if (shouldQuit)
            {
                break;
            }
        }

        if (eof && localLines.empty())
        {
            break;
        }
    }

    if (useTransport && transport != nullptr)
    {
        transport->setReceiveCallback({});
        transport->closeAll();
    }

    if (stdinThread.joinable())
    {
        if (shouldQuit)
        {
            stdinThread.detach();
        }
        else
        {
            stdinThread.join();
        }
    }

    return 0;
}

} // namespace astro::devices::faderport
