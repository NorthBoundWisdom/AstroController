#include "AstroController/Devices/Command8/Command8NativeSession.h"

#include "AstroController/ConsoleCapture/CaptureSession.h"
#include "AstroController/ConsoleMIDI/DeviceMatcher.h"
#include "AstroController/ConsoleMIDI/VirtualMIDI.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstring>
#include <mutex>
#include <thread>

namespace astro::devices::command8
{

namespace
{

QString bytesToHexString(const QByteArray& bytes)
{
    QStringList parts;
    parts.reserve(bytes.size());
    for (qsizetype i = 0; i < bytes.size(); ++i)
    {
        parts.append(QStringLiteral("%1")
                         .arg(static_cast<unsigned int>(static_cast<uint8_t>(bytes[i])), 2, 16,
                              QLatin1Char('0'))
                         .toUpper());
    }
    return parts.join(QLatin1Char(' '));
}

std::optional<int> parseStripOneBased(const QString& token)
{
    bool ok = false;
    const int n = token.toInt(&ok);
    if (!ok || n < 1 || n > kStripCount)
    {
        return std::nullopt;
    }
    return n - 1;
}

std::optional<bool> parseOnOff(const QString& token)
{
    const QString low = token.trimmed().toLower();
    if (low == QLatin1String("on") || low == QLatin1String("1") || low == QLatin1String("true") ||
        low == QLatin1String("down"))
    {
        return true;
    }
    if (low == QLatin1String("off") || low == QLatin1String("0") || low == QLatin1String("false") ||
        low == QLatin1String("up"))
    {
        return false;
    }
    return std::nullopt;
}

bool endpointStillOnline(const std::vector<astro::midi::MIDIEndpointInfo>& endpoints,
                         const QString& endpointId, astro::midi::MIDIDirection direction)
{
    for (const auto& ep : endpoints)
    {
        if (ep.id == endpointId && ep.direction == direction && !ep.isOffline && !ep.isVirtual &&
            !ep.isMock && ep.isHardware)
        {
            return true;
        }
    }
    return false;
}

bool mockEndpointStillOnline(const std::vector<astro::midi::MIDIEndpointInfo>& endpoints,
                             const QString& endpointId, astro::midi::MIDIDirection direction)
{
    for (const auto& ep : endpoints)
    {
        if (ep.id == endpointId && ep.direction == direction)
        {
            return ep.isMock && ep.mockDeviceId == QLatin1String("command8") &&
                   astro::midi::MIDIConnectionPolicy::visible(ep, /*allowMockConnections=*/true);
        }
    }
    return false;
}

} // namespace

Command8NativeSession::Command8NativeSession(const Command8NativeSessionConfig& config)
    : config_(config)
{
    config_.faderRateHz = std::clamp(config_.faderRateHz, 1, 20);
    if (!std::isfinite(config_.heartbeatIntervalSec) || config_.heartbeatIntervalSec < 0.5)
    {
        config_.heartbeatIntervalSec = 4.0;
    }
    if (!usesMidiTransport())
    {
        connected_ = true;
        displayAuthorized_ = true;
        online_ = true;
    }
}

std::optional<Command8ProtocolMode> Command8NativeSession::parseNativeMode(const QString& text)
{
    const QString low = text.trimmed().toLower();
    if (low.isEmpty() || low == QLatin1String("native") || low == QLatin1String("protools") ||
        low == QLatin1String("command8"))
    {
        return Command8ProtocolMode::Native;
    }
    return std::nullopt;
}

QString Command8NativeSession::nativeModeName(Command8ProtocolMode /*mode*/)
{
    return QStringLiteral("Native");
}

bool Command8NativeSession::isDisplayPayload(const QByteArray& bytes) const noexcept
{
    if (bytes.isEmpty() || isMotorMessage(bytes) || astro::capture::isMotorOutputMessage(bytes))
    {
        return false;
    }
    return isSafeDisplayMessage(bytes);
}

void Command8NativeSession::resetGenerationState()
{
    observedFaders_.fill(std::nullopt);
    faderTouched_.fill(std::nullopt);
    initialReleaseConfirmed_.fill(false);
    lastRecallSec_.fill(std::nullopt);
    pressed_.clear();
    pendingQueue_.clear();
    lastAcceptedDisplay_.clear();
    lastHeartbeatSentSec_.reset();
    lastHeartbeatEchoSec_.reset();
    online_ = connected_ && !config_.isHardware;
    displayTokens_ = 16.0;
    displayCooldownUntilSec_ = 0.0;
}

void Command8NativeSession::attachHardware(double nowSec)
{
    ++generation_;
    connected_ = true;
    displayAuthorized_ = config_.allowDisplayWrite && !config_.outputEndpointId.isEmpty();
    resetGenerationState();
    lastTokenRefillSec_ = nowSec;
    appendLog(QStringLiteral("note"), {},
              QStringLiteral("%1 attached (generation %2, write=%3, recall=%4)")
                  .arg(config_.isHardware ? QStringLiteral("hardware") : QStringLiteral("mock"))
                  .arg(generation_)
                  .arg(displayAuthorized_ ? QStringLiteral("on") : QStringLiteral("off"))
                  .arg(config_.allowRecall ? QStringLiteral("on") : QStringLiteral("off")),
              nowSec);
}

void Command8NativeSession::detachHardware(double nowSec, const QString& noteText)
{
    ++generation_;
    connected_ = false;
    inputEndpoint_.reset();
    displayAuthorized_ = false;
    resetGenerationState();
    appendLog(QStringLiteral("note"), {},
              noteText.isEmpty() ? QStringLiteral("hardware detached") : noteText, nowSec);
}

void Command8NativeSession::withdrawDisplay(double nowSec, const QString& noteText)
{
    displayAuthorized_ = false;
    pendingQueue_.clear();
    appendLog(QStringLiteral("note"), {},
              noteText.isEmpty() ? QStringLiteral("hardware output unavailable") : noteText,
              nowSec);
}

void Command8NativeSession::appendLog(const QString& kind, const QByteArray& bytes,
                                      const QString& detail, double nowSec,
                                      std::optional<QString> outcome, std::optional<QString> reason)
{
    Command8NativeLogEntry entry;
    entry.atSec = nowSec;
    entry.kind = kind;
    entry.bytes = bytes;
    entry.detail = detail;
    entry.outcome = std::move(outcome);
    entry.reason = std::move(reason);
    appendEntry(std::move(entry));
}

void Command8NativeSession::appendEntry(Command8NativeLogEntry entry)
{
    entry.id = ++nextLogId_;
    entry.generation = generation_;
    log_.push_back(std::move(entry));
    while (static_cast<int>(log_.size()) > kLogLimit)
    {
        log_.pop_front();
    }
}

void Command8NativeSession::receiveMidi(const QByteArray& bytes, double nowSec)
{
    receiveInput(bytes, nowSec, nullptr);
}

void Command8NativeSession::receiveInput(const QByteArray& bytes, double nowSec,
                                         const astro::midi::MIDIMessage* origin)
{
    const auto decoded = decodeMIDI(bytes);
    auto record = [&](QString detail)
    {
        Command8NativeLogEntry entry;
        entry.kind = QStringLiteral("input");
        entry.bytes = bytes;
        entry.atSec = nowSec;
        entry.detail = std::move(detail);
        if (origin)
        {
            entry.endpointId = origin->endpointId;
            entry.isHardwareOrigin = origin->isHardwareOrigin;
        }
        if (decoded && decoded->kind == Command8DecodedEvent::Kind::Button)
        {
            entry.controlId = decoded->controlId;
            entry.pressed = decoded->pressed;
        }
        appendEntry(std::move(entry));
    };
    if (!decoded.has_value())
    {
        record(QStringLiteral("raw %1").arg(bytesToHexString(bytes)));
        return;
    }

    switch (decoded->kind)
    {
    case Command8DecodedEvent::Kind::Heartbeat:
        online_ = true;
        lastHeartbeatEchoSec_ = nowSec;
        record(QStringLiteral("heartbeat online"));
        break;
    case Command8DecodedEvent::Kind::Button:
        if (decoded->pressed)
        {
            pressed_.insert(decoded->controlId);
        }
        else
        {
            pressed_.erase(decoded->controlId);
        }
        record(QStringLiteral("button %1 %2")
                   .arg(decoded->controlId,
                        decoded->pressed ? QStringLiteral("down") : QStringLiteral("up")));
        break;
    case Command8DecodedEvent::Kind::FootSwitch:
        record(QStringLiteral("foot-switch %1")
                   .arg(decoded->pressed ? QStringLiteral("down") : QStringLiteral("up")));
        break;
    case Command8DecodedEvent::Kind::FaderTouch:
        if (decoded->stripIndex >= 0 && decoded->stripIndex < kStripCount)
        {
            const auto idx = static_cast<std::size_t>(decoded->stripIndex);
            faderTouched_[idx] = decoded->pressed;
            if (!decoded->pressed)
            {
                initialReleaseConfirmed_[idx] = true;
            }
        }
        record(QStringLiteral("fader.%1 touch %2")
                   .arg(decoded->stripIndex + 1)
                   .arg(decoded->pressed ? QStringLiteral("down") : QStringLiteral("up")));
        break;
    case Command8DecodedEvent::Kind::FaderMove:
        if (decoded->stripIndex >= 0 && decoded->stripIndex < kStripCount)
        {
            observedFaders_[static_cast<std::size_t>(decoded->stripIndex)] = decoded->raw10Bit;
        }
        record(
            QStringLiteral("fader.%1 move %2").arg(decoded->stripIndex + 1).arg(decoded->raw10Bit));
        break;
    case Command8DecodedEvent::Kind::EncoderTurn:
        record(QStringLiteral("encoder.%1 delta %2%3")
                   .arg(decoded->stripIndex + 1)
                   .arg(decoded->relativeDelta > 0 ? QStringLiteral("+") : QString())
                   .arg(decoded->relativeDelta));
        break;
    case Command8DecodedEvent::Kind::Unknown:
        break;
    }
}

bool Command8NativeSession::faderRecallReady(int stripIndex) const noexcept
{
    if (stripIndex < 0 || stripIndex >= kStripCount || !isDisplayAvailable() ||
        !config_.allowRecall)
    {
        return false;
    }
    const auto idx = static_cast<std::size_t>(stripIndex);
    if (faderTouched_[idx].has_value())
    {
        return !*faderTouched_[idx];
    }
    return initialReleaseConfirmed_[idx];
}

Command8NativeSendResult
Command8NativeSession::deliverMessages(const QString& targetId,
                                       const std::vector<QByteArray>& messages, bool isDisplay,
                                       double nowSec, const WriteFn& writeFn)
{
    if (messages.empty())
    {
        return Command8NativeSendResult::notAttempted(QStringLiteral("empty payload"));
    }

    if (isDisplay)
    {
        for (const QByteArray& msg : messages)
        {
            if (!isDisplayPayload(msg))
            {
                appendLog(QStringLiteral("output"), msg,
                          QStringLiteral("refused non-display payload on %1").arg(targetId), nowSec,
                          QStringLiteral("notAttempted"),
                          QStringLiteral("forbidden motor or invalid payload"));
                return Command8NativeSendResult::notAttempted(QStringLiteral("forbidden payload"));
            }
        }
    }

    if (!usesMidiTransport())
    {
        for (const QByteArray& msg : messages)
        {
            appendLog(QStringLiteral("output"), msg, QStringLiteral("sim %1").arg(targetId), nowSec,
                      QStringLiteral("accepted"));
        }
        if (isDisplay)
        {
            lastAcceptedDisplay_[targetId] = messages;
        }
        return Command8NativeSendResult::ok();
    }

    if (!isDisplayAvailable())
    {
        return Command8NativeSendResult::notAttempted(
            QStringLiteral("display output not authorized"));
    }

    for (const QByteArray& msg : messages)
    {
        const Command8NativeSendResult res =
            writeFn ? writeFn(msg)
                    : Command8NativeSendResult::notAttempted(QStringLiteral("no transport writer"));
        appendLog(QStringLiteral("output"), msg, targetId, nowSec,
                  res.accepted ? QStringLiteral("accepted")
                               : (res.attempted ? QStringLiteral("rejected")
                                                : QStringLiteral("notAttempted")),
                  res.reason.isEmpty() ? std::nullopt : std::optional<QString>(res.reason));
        if (!res.accepted)
        {
            return res;
        }
    }

    if (isDisplay)
    {
        lastAcceptedDisplay_[targetId] = messages;
    }
    return Command8NativeSendResult::ok();
}

void Command8NativeSession::pump(double nowSec, const WriteFn& writeFn)
{
    // Periodic online keepalive ONLY when display write is explicitly enabled (--write).
    if (usesMidiTransport() && isDisplayAvailable())
    {
        if (!lastHeartbeatSentSec_.has_value() ||
            (nowSec - *lastHeartbeatSentSec_) >= config_.heartbeatIntervalSec)
        {
            lastHeartbeatSentSec_ = nowSec;
            (void)deliverMessages(QStringLiteral("heartbeat"), {encodeHeartbeat()},
                                  /*isDisplay=*/true, nowSec, writeFn);
        }
    }

    if (pendingQueue_.empty())
    {
        return;
    }

    if (!usesMidiTransport())
    {
        while (!pendingQueue_.empty())
        {
            PendingDisplay item = std::move(pendingQueue_.front());
            pendingQueue_.pop_front();
            (void)deliverMessages(item.targetId, item.messages, true, nowSec, writeFn);
        }
        return;
    }

    if (!isDisplayAvailable() || nowSec < displayCooldownUntilSec_)
    {
        return;
    }

    const double elapsed = std::max(0.0, nowSec - lastTokenRefillSec_);
    lastTokenRefillSec_ = nowSec;
    displayTokens_ = std::min(16.0, displayTokens_ + elapsed * 50.0);

    while (!pendingQueue_.empty() && displayTokens_ >= 1.0)
    {
        PendingDisplay item = std::move(pendingQueue_.front());
        pendingQueue_.pop_front();
        displayTokens_ -= 1.0;

        const Command8NativeSendResult res =
            deliverMessages(item.targetId, item.messages, true, nowSec, writeFn);
        if (!res.accepted)
        {
            displayCooldownUntilSec_ = nowSec + 0.1;
            break;
        }
    }
}

bool Command8NativeSession::parseDisplayCommand(const QStringList& args, QString& targetIdOut,
                                                std::vector<QByteArray>& messagesOut,
                                                QString& errorOut) const
{
    messagesOut.clear();
    if (args.size() < 3)
    {
        errorOut = QStringLiteral(
            "display requires: led <id> on|off | select-green <1-8> on|off | rec-arm <1-8> on|off "
            "| "
            "meter <1-8> <0-6> | ring <1-8> <0-100|mask:0x...> | lcd top|bottom <1-8> <text>");
        return false;
    }

    const QString sub = args.at(0).trimmed().toLower();
    if (sub == QLatin1String("led"))
    {
        const QString btnId = args.at(1).trimmed();
        const auto state = parseOnOff(args.at(2));
        if (!state.has_value())
        {
            errorOut = QStringLiteral("display led expects on|off");
            return false;
        }
        const QByteArray msg = encodeButtonLed(btnId, *state);
        if (msg.isEmpty())
        {
            errorOut = QStringLiteral("unknown or non-LED Command|8 button: %1").arg(btnId);
            return false;
        }
        targetIdOut = QStringLiteral("led.%1").arg(btnId);
        messagesOut = {msg};
        return true;
    }

    if (sub == QLatin1String("select-green") || sub == QLatin1String("rec-arm"))
    {
        const auto strip = parseStripOneBased(args.at(1));
        const auto state = parseOnOff(args.at(2));
        if (!strip.has_value() || !state.has_value())
        {
            errorOut = QStringLiteral("expected <1-8> <on|off>");
            return false;
        }
        const QByteArray msg = (sub == QLatin1String("select-green"))
                                   ? encodeStripSelectGreenLed(*strip, *state)
                                   : encodeStripRecArmLed(*strip, *state);
        targetIdOut = QStringLiteral("%1.%2").arg(sub).arg(*strip + 1);
        messagesOut = {msg};
        return true;
    }

    if (sub == QLatin1String("meter"))
    {
        const auto strip = parseStripOneBased(args.at(1));
        bool okLvl = false;
        const int lvl = args.at(2).toInt(&okLvl);
        if (!strip.has_value() || !okLvl || lvl < 0 || lvl > kMaxMeterLevel)
        {
            errorOut = QStringLiteral("display meter expects <1-8> <0-6>");
            return false;
        }
        targetIdOut = meterControlId(*strip);
        messagesOut = {encodeMeter(*strip, static_cast<uint8_t>(lvl))};
        return true;
    }

    if (sub == QLatin1String("ring"))
    {
        const auto strip = parseStripOneBased(args.at(1));
        if (!strip.has_value())
        {
            errorOut = QStringLiteral("display ring expects strip 1..8");
            return false;
        }
        const QString valStr = args.at(2).trimmed();
        uint16_t mask = 0;
        if (valStr.startsWith(QLatin1String("mask:"), Qt::CaseInsensitive))
        {
            bool okMask = false;
            const uint parsed = valStr.mid(5).toUInt(&okMask, 0);
            if (!okMask || parsed > kEncoderRingMaskMax)
            {
                errorOut = QStringLiteral("display ring mask must be 0..0x7FF");
                return false;
            }
            mask = static_cast<uint16_t>(parsed);
        }
        else
        {
            bool okPct = false;
            const double pct = valStr.toDouble(&okPct);
            if (!okPct || !std::isfinite(pct) || pct < 0.0 || pct > 100.0)
            {
                errorOut = QStringLiteral("display ring expects 0..100 or mask:0x...");
                return false;
            }
            mask = ringBitmaskForValue(pct / 100.0, Command8RingMode::Pan);
        }
        targetIdOut = encoderRingControlId(*strip);
        messagesOut = {encodeEncoderRingMask(*strip, mask)};
        return true;
    }

    if (sub == QLatin1String("lcd"))
    {
        if (args.size() < 4)
        {
            errorOut = QStringLiteral("display lcd expects top|bottom <1-8> <text>");
            return false;
        }
        const QString rowStr = args.at(1).trimmed().toLower();
        int row = -1;
        if (rowStr == QLatin1String("top") || rowStr == QLatin1String("0"))
        {
            row = 0;
        }
        else if (rowStr == QLatin1String("bottom") || rowStr == QLatin1String("1"))
        {
            row = 1;
        }
        const auto strip = parseStripOneBased(args.at(2));
        if (row < 0 || !strip.has_value())
        {
            errorOut = QStringLiteral("display lcd expects top|bottom <1-8> <text>");
            return false;
        }
        const QString text = args.mid(3).join(QLatin1Char(' '));
        targetIdOut = lcdCellControlId(row, *strip);
        messagesOut = {encodeLcdCell(row, *strip, text)};
        return true;
    }

    errorOut = QStringLiteral("unknown display subcommand: %1").arg(sub);
    return false;
}

bool Command8NativeSession::parseSimulatedAction(const QStringList& args, QByteArray& bytesOut,
                                                 QString& errorOut) const
{
    if (args.isEmpty())
    {
        errorOut = QStringLiteral("act requires an action (fader|touch|encoder|button|heartbeat)");
        return false;
    }

    const QString verb = args.at(0).trimmed().toLower();
    if (verb == QLatin1String("heartbeat"))
    {
        bytesOut = encodeHeartbeat();
        return true;
    }
    if (verb == QLatin1String("fader"))
    {
        if (args.size() < 3)
        {
            errorOut = QStringLiteral("act fader expects <1-8> <0-1023>");
            return false;
        }
        const auto strip = parseStripOneBased(args.at(1));
        bool okVal = false;
        const int raw = args.at(2).toInt(&okVal);
        if (!strip.has_value() || !okVal || raw < 0 || raw > static_cast<int>(kFaderMax10Bit))
        {
            errorOut = QStringLiteral("act fader expects strip 1..8 and value 0..1023");
            return false;
        }
        bytesOut = encodeMotorFaderRaw(*strip, static_cast<uint16_t>(raw));
        return true;
    }
    if (verb == QLatin1String("touch"))
    {
        if (args.size() < 3)
        {
            errorOut = QStringLiteral("act touch expects <1-8> <on|off>");
            return false;
        }
        const auto strip = parseStripOneBased(args.at(1));
        const auto on = parseOnOff(args.at(2));
        if (!strip.has_value() || !on.has_value())
        {
            errorOut = QStringLiteral("act touch expects strip 1..8 and on|off");
            return false;
        }
        bytesOut = encodeFaderTouch(*strip, *on);
        return true;
    }
    if (verb == QLatin1String("encoder"))
    {
        if (args.size() < 3)
        {
            errorOut = QStringLiteral("act encoder expects <1-8> <delta>");
            return false;
        }
        const auto strip = parseStripOneBased(args.at(1));
        bool okDelta = false;
        const int delta = args.at(2).toInt(&okDelta);
        if (!strip.has_value() || !okDelta || delta == 0 || delta < -63 || delta > 63)
        {
            errorOut = QStringLiteral("act encoder expects strip 1..8 and non-zero delta -63..63");
            return false;
        }
        bytesOut = encodeEncoderDelta(*strip, delta);
        return true;
    }
    if (verb == QLatin1String("button"))
    {
        if (args.size() < 3)
        {
            errorOut = QStringLiteral("act button expects <button-id> <down|up>");
            return false;
        }
        const auto down = parseOnOff(args.at(2));
        if (!down.has_value())
        {
            errorOut = QStringLiteral("act button expects down|up");
            return false;
        }
        bytesOut = encodeButtonInput(args.at(1).trimmed(), *down);
        if (bytesOut.isEmpty())
        {
            errorOut = QStringLiteral("unknown Command|8 button: %1").arg(args.at(1));
            return false;
        }
        return true;
    }

    errorOut = QStringLiteral("unknown simulated action: %1").arg(verb);
    return false;
}

QJsonObject Command8NativeSession::buildStatusJson() const
{
    QJsonArray fadersArr;
    QJsonArray touchesArr;
    QJsonArray recallReadyArr;
    for (int s = 0; s < kStripCount; ++s)
    {
        const auto idx = static_cast<std::size_t>(s);
        fadersArr.append(observedFaders_[idx].has_value()
                             ? QJsonValue(static_cast<int>(*observedFaders_[idx]))
                             : QJsonValue(QJsonValue::Null));
        touchesArr.append(faderTouched_[idx].has_value() ? QJsonValue(*faderTouched_[idx])
                                                         : QJsonValue(QJsonValue::Null));
        recallReadyArr.append(faderRecallReady(s));
    }

    QJsonArray pressedArr;
    for (const QString& id : pressed_)
    {
        pressedArr.append(id);
    }

    QJsonObject st;
    st.insert(QStringLiteral("device"), QStringLiteral("command8"));
    st.insert(QStringLiteral("source"),
              config_.isHardware ? QStringLiteral("hardware") : QStringLiteral("simulation"));
    st.insert(QStringLiteral("mode"), nativeModeName(config_.mode));
    st.insert(QStringLiteral("channel"), static_cast<int>(config_.channel));
    st.insert(QStringLiteral("connected"), connected_);
    st.insert(QStringLiteral("online"), online_);
    st.insert(QStringLiteral("displayAvailable"), isDisplayAvailable());
    st.insert(QStringLiteral("displayWrite"), isDisplayAvailable());
    st.insert(QStringLiteral("allowRecall"), config_.allowRecall);
    st.insert(QStringLiteral("faderRecall"), config_.allowRecall && isDisplayAvailable());
    st.insert(QStringLiteral("generation"), static_cast<qint64>(generation_));
    if (inputEndpoint_)
    {
        const auto& ep = *inputEndpoint_;
        QJsonObject epObj{{QStringLiteral("id"), ep.id},
                          {QStringLiteral("deviceId"),
                           ep.physicalDeviceId.isEmpty() ? ep.deviceId : ep.physicalDeviceId},
                          {QStringLiteral("name"), ep.name},
                          {QStringLiteral("manufacturer"), ep.manufacturer},
                          {QStringLiteral("model"), ep.model},
                          {QStringLiteral("direction"), QStringLiteral("input")},
                          {QStringLiteral("isHardware"), ep.isHardware},
                          {QStringLiteral("isVirtual"), ep.isVirtual},
                          {QStringLiteral("isOffline"), ep.isOffline},
                          {QStringLiteral("isMock"), ep.isMock},
                          {QStringLiteral("usbVendorId"), ep.usbVendorId},
                          {QStringLiteral("usbProductId"), ep.usbProductId},
                          {QStringLiteral("portIndex"), ep.portIndex},
                          {QStringLiteral("physicalPortVerified"), physicalControlPort(ep)}};
        if (ep.isMock)
        {
            epObj.insert(QStringLiteral("mockDeviceId"), ep.mockDeviceId);
            epObj.insert(QStringLiteral("mockInstance"), ep.mockInstance);
            epObj.insert(QStringLiteral("mockPid"), static_cast<qint64>(ep.mockPid));
        }
        st.insert(QStringLiteral("inputEndpoint"), epObj);
    }
    st.insert(QStringLiteral("faders"), fadersArr);
    st.insert(QStringLiteral("faderTouched"), touchesArr);
    st.insert(QStringLiteral("faderRecallReady"), recallReadyArr);
    st.insert(QStringLiteral("pressed"), pressedArr);
    st.insert(QStringLiteral("pendingDisplayCount"), static_cast<int>(pendingQueue_.size()));
    st.insert(QStringLiteral("logCount"), static_cast<int>(log_.size()));
    if (lastHeartbeatEchoSec_.has_value())
    {
        st.insert(QStringLiteral("lastHeartbeatEchoSec"), *lastHeartbeatEchoSec_);
    }
    return st;
}

QJsonObject Command8NativeSession::makeOkReply(const QString& id, const QJsonObject& result)
{
    QJsonObject obj;
    if (!id.isEmpty())
    {
        obj.insert(QStringLiteral("id"), id);
    }
    obj.insert(QStringLiteral("ok"), true);
    obj.insert(QStringLiteral("result"), result);
    return obj;
}

QJsonObject Command8NativeSession::makeErrorReply(const std::optional<QString>& id,
                                                  const QString& code, const QString& message)
{
    QJsonObject obj;
    if (id.has_value() && !id->isEmpty())
    {
        obj.insert(QStringLiteral("id"), *id);
    }
    obj.insert(QStringLiteral("ok"), false);
    obj.insert(QStringLiteral("error"), QJsonObject{
                                            {QStringLiteral("code"), code},
                                            {QStringLiteral("message"), message},
                                        });
    return obj;
}

QJsonObject Command8NativeSession::handleCommand(const QJsonObject& commandObj, double nowSec,
                                                 const WriteFn& writeFn, bool& shouldQuit)
{
    shouldQuit = false;
    const QString id = commandObj.value(QStringLiteral("id")).toString();
    const QString op = commandObj.value(QStringLiteral("op")).toString().trimmed().toLower();
    if (op.isEmpty())
    {
        return makeErrorReply(id, QStringLiteral("invalid_request"),
                              QStringLiteral("missing 'op'"));
    }

    QStringList args;
    const QJsonValue argsVal = commandObj.value(QStringLiteral("args"));
    if (argsVal.isArray())
    {
        for (const QJsonValue& item : argsVal.toArray())
        {
            args.append(item.toVariant().toString());
        }
    }

    if (op == QLatin1String("status"))
    {
        return makeOkReply(id, buildStatusJson());
    }

    if (op == QLatin1String("events"))
    {
        const int afterId = commandObj.value(QStringLiteral("after")).toInt(0);
        QJsonArray arr;
        for (const auto& entry : log_)
        {
            if (entry.id <= afterId)
            {
                continue;
            }
            QJsonObject item;
            item.insert(QStringLiteral("id"), entry.id);
            item.insert(QStringLiteral("atSec"), entry.atSec);
            item.insert(QStringLiteral("generation"), static_cast<qint64>(entry.generation));
            item.insert(QStringLiteral("kind"), entry.kind);
            item.insert(QStringLiteral("bytes"), bytesToHexString(entry.bytes));
            item.insert(QStringLiteral("detail"), entry.detail);
            if (entry.kind == QLatin1String("input"))
            {
                item.insert(QStringLiteral("endpointId"), entry.endpointId);
                item.insert(QStringLiteral("isHardwareOrigin"), entry.isHardwareOrigin);
                item.insert(QStringLiteral("receivedAtSec"), entry.atSec);
                if (!entry.controlId.isEmpty())
                {
                    item.insert(QStringLiteral("controlId"), entry.controlId);
                    item.insert(QStringLiteral("pressed"), entry.pressed);
                }
            }
            if (entry.outcome.has_value())
            {
                item.insert(QStringLiteral("outcome"), *entry.outcome);
            }
            if (entry.reason.has_value())
            {
                item.insert(QStringLiteral("reason"), *entry.reason);
            }
            arr.append(item);
        }
        return makeOkReply(
            id, QJsonObject{
                    {QStringLiteral("events"), arr},
                    {QStringLiteral("lastId"), nextLogId_},
                    {QStringLiteral("serverTimeSec"), nowSec},
                    {QStringLiteral("lostEvents"), !log_.empty() && afterId < log_.front().id - 1},
                });
    }

    if (op == QLatin1String("heartbeat"))
    {
        if (!isDisplayAvailable())
        {
            return makeErrorReply(
                id, QStringLiteral("display_unavailable"),
                QStringLiteral("hardware display write not enabled (pass --write and --output)"));
        }
        lastHeartbeatSentSec_ = nowSec;
        const Command8NativeSendResult res =
            deliverMessages(QStringLiteral("heartbeat"), {encodeHeartbeat()},
                            /*isDisplay=*/true, nowSec, writeFn);
        if (!res.accepted)
        {
            return makeErrorReply(id, QStringLiteral("send_failed"),
                                  res.reason.isEmpty() ? QStringLiteral("heartbeat send failed")
                                                       : res.reason);
        }
        return makeOkReply(id, QJsonObject{
                                   {QStringLiteral("sent"), QStringLiteral("90 00 7F")},
                                   {QStringLiteral("online"), online_},
                               });
    }

    if (op == QLatin1String("display"))
    {
        if (!isDisplayAvailable())
        {
            return makeErrorReply(
                id, QStringLiteral("display_unavailable"),
                QStringLiteral("hardware display write not enabled (pass --write and --output)"));
        }
        QString targetId;
        std::vector<QByteArray> msgs;
        QString parseErr;
        if (!parseDisplayCommand(args, targetId, msgs, parseErr))
        {
            return makeErrorReply(id, QStringLiteral("invalid_args"), parseErr);
        }

        // Coalesce pending display updates targeting the same indicator/cell.
        bool coalesced = false;
        for (auto& pending : pendingQueue_)
        {
            if (pending.targetId == targetId)
            {
                pending.messages = msgs;
                coalesced = true;
                break;
            }
        }
        if (!coalesced)
        {
            pendingQueue_.push_back(PendingDisplay{targetId, msgs});
        }
        pump(nowSec, writeFn);

        return makeOkReply(id, QJsonObject{
                                   {QStringLiteral("target"), targetId},
                                   {QStringLiteral("queued"), !pendingQueue_.empty()},
                               });
    }

    if (op == QLatin1String("confirm-fader-released"))
    {
        if (args.isEmpty())
        {
            initialReleaseConfirmed_.fill(true);
            return makeOkReply(id,
                               QJsonObject{{QStringLiteral("confirmed"), QStringLiteral("all")}});
        }
        const auto strip = parseStripOneBased(args.at(0));
        if (!strip.has_value())
        {
            return makeErrorReply(
                id, QStringLiteral("invalid_args"),
                QStringLiteral("confirm-fader-released expects strip 1..8 or empty for all"));
        }
        initialReleaseConfirmed_[static_cast<std::size_t>(*strip)] = true;
        return makeOkReply(id, QJsonObject{
                                   {QStringLiteral("strip"), *strip + 1},
                                   {QStringLiteral("recallReady"), faderRecallReady(*strip)},
                               });
    }

    if (op == QLatin1String("recall"))
    {
        if (!config_.allowRecall)
        {
            return makeErrorReply(id, QStringLiteral("recall_disabled"),
                                  QStringLiteral("motor recall is disabled (pass --allow-recall)"));
        }
        if (args.size() < 2)
        {
            return makeErrorReply(id, QStringLiteral("invalid_args"),
                                  QStringLiteral("recall expects <strip 1-8> <value 0-1023>"));
        }
        const auto strip = parseStripOneBased(args.at(0));
        bool okVal = false;
        const int raw = args.at(1).toInt(&okVal);
        if (!strip.has_value() || !okVal || raw < 0 || raw > static_cast<int>(kFaderMax10Bit))
        {
            return makeErrorReply(id, QStringLiteral("invalid_args"),
                                  QStringLiteral("recall expects strip 1..8 and value 0..1023"));
        }
        if (!faderRecallReady(*strip))
        {
            return makeErrorReply(
                id, QStringLiteral("fader_not_ready"),
                QStringLiteral("fader %1 is touched or release not confirmed").arg(*strip + 1));
        }

        const auto idx = static_cast<std::size_t>(*strip);
        const double minInterval = 1.0 / static_cast<double>(config_.faderRateHz);
        if (lastRecallSec_[idx].has_value() && (nowSec - *lastRecallSec_[idx]) < minInterval)
        {
            return makeErrorReply(id, QStringLiteral("rate_limited"),
                                  QStringLiteral("fader %1 recall rate-limited").arg(*strip + 1));
        }

        const QByteArray msg = encodeMotorFaderRaw(*strip, static_cast<uint16_t>(raw));
        const Command8NativeSendResult res =
            deliverMessages(QStringLiteral("recall.fader.%1").arg(*strip + 1), {msg},
                            /*isDisplay=*/false, nowSec, writeFn);
        if (!res.accepted)
        {
            return makeErrorReply(id, QStringLiteral("send_failed"),
                                  res.reason.isEmpty() ? QStringLiteral("recall send failed")
                                                       : res.reason);
        }
        lastRecallSec_[idx] = nowSec;
        if (!config_.isHardware)
        {
            observedFaders_[idx] = static_cast<uint16_t>(raw);
        }
        return makeOkReply(id, QJsonObject{
                                   {QStringLiteral("strip"), *strip + 1},
                                   {QStringLiteral("value"), raw},
                                   {QStringLiteral("bytes"), bytesToHexString(msg)},
                               });
    }

    if (op == QLatin1String("act"))
    {
        if (config_.isHardware)
        {
            return makeErrorReply(
                id, QStringLiteral("simulation_only"),
                QStringLiteral("act is only permitted in simulation sessions (D35)"));
        }
        QByteArray simBytes;
        QString err;
        if (!parseSimulatedAction(args, simBytes, err))
        {
            return makeErrorReply(id, QStringLiteral("invalid_args"), err);
        }
        receiveMidi(simBytes, nowSec);
        return makeOkReply(id, QJsonObject{
                                   {QStringLiteral("bytes"), bytesToHexString(simBytes)},
                               });
    }

    if (op == QLatin1String("quit"))
    {
        shouldQuit = true;
        return makeOkReply(id, QJsonObject{{QStringLiteral("bye"), true}});
    }

    return makeErrorReply(id, QStringLiteral("unknown_op"),
                          QStringLiteral("unknown command '%1'").arg(op));
}

QJsonObject Command8NativeSession::handleLine(const QByteArray& line, double nowSec,
                                              const WriteFn& writeFn, bool& shouldQuit)
{
    shouldQuit = false;
    if (static_cast<std::size_t>(line.size()) > kMaxRequestBytes)
    {
        return makeErrorReply(std::nullopt, QStringLiteral("request_too_large"),
                              QStringLiteral("request exceeds maximum size limit"));
    }

    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(line, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject())
    {
        return makeErrorReply(std::nullopt, QStringLiteral("parse_error"),
                              QStringLiteral("invalid JSON object: %1").arg(err.errorString()));
    }
    return handleCommand(doc.object(), nowSec, writeFn, shouldQuit);
}

int Command8NativeSession::runInteractive(const Command8NativeSessionConfig& config,
                                          astro::midi::IMIDITransport* transport,
                                          std::FILE* inStream, std::FILE* outStream,
                                          QString* errorOut)
{
    if (inStream == nullptr || outStream == nullptr)
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("invalid input/output streams");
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

    const auto startSteady = std::chrono::steady_clock::now();
    auto nowSec = [&startSteady]() -> double
    {
        const auto elapsed = std::chrono::steady_clock::now() - startSteady;
        return std::chrono::duration<double>(elapsed).count();
    };

    Command8NativeSession session(config);

    if (config.isHardware)
    {
        if (transport == nullptr)
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("hardware session requires a MIDI transport");
            }
            return 1;
        }

        const auto endpoints = transport->listEndpoints();
        const auto rule = matchRule();

        auto findMatched = [&endpoints, &rule](const QString& id, astro::midi::MIDIDirection dir)
            -> std::optional<astro::midi::MIDIEndpointInfo>
        {
            for (const auto& ep : endpoints)
            {
                if (ep.id == id && ep.direction == dir && !ep.isOffline && !ep.isVirtual &&
                    !ep.isMock && ep.isHardware && astro::midi::DeviceMatcher::matches(ep, rule))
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
                *errorOut = QStringLiteral("--input requires an online Command|8 Port 1 source");
            }
            return 1;
        }

        session.inputEndpoint_ = inputEp;
        if (config.allowDisplayWrite)
        {
            const auto outputEp =
                findMatched(config.outputEndpointId, astro::midi::MIDIDirection::Output);
            if (!outputEp.has_value())
            {
                if (errorOut != nullptr)
                {
                    *errorOut =
                        QStringLiteral("--output requires an online Command|8 Port 1 destination");
                }
                return 1;
            }
            if (!inputEp->deviceId.isEmpty() && !outputEp->deviceId.isEmpty() &&
                inputEp->deviceId != outputEp->deviceId)
            {
                if (errorOut != nullptr)
                {
                    *errorOut =
                        QStringLiteral("input and output must belong to the same MIDI device");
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
                *errorOut = QStringLiteral(
                    "mock MIDI session requires paired --input and --output endpoints");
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
                endpoints, config.inputEndpointId, config.outputEndpointId,
                /*allowMockConnections=*/true, &isMock, &policyErr) ||
            !isMock)
        {
            if (errorOut != nullptr)
            {
                *errorOut =
                    (!isMock && policyErr.isEmpty())
                        ? QStringLiteral("simulation mock MIDI session only accepts paired "
                                         "AstroController Mock endpoints")
                        : (policyErr.isEmpty() ? QStringLiteral("invalid mock MIDI endpoint pair")
                                               : policyErr);
            }
            return 1;
        }

        auto findMockEp = [&endpoints](const QString& id, astro::midi::MIDIDirection dir)
            -> std::optional<astro::midi::MIDIEndpointInfo>
        {
            for (const auto& ep : endpoints)
            {
                if (ep.id == id && ep.direction == dir && ep.isMock &&
                    ep.mockDeviceId == QLatin1String("command8") &&
                    astro::midi::MIDIConnectionPolicy::visible(ep, /*allowMockConnections=*/true))
                {
                    return ep;
                }
            }
            return std::nullopt;
        };

        const auto inputEp = findMockEp(config.inputEndpointId, astro::midi::MIDIDirection::Input);
        const auto outputEp =
            findMockEp(config.outputEndpointId, astro::midi::MIDIDirection::Output);
        if (!inputEp.has_value() || !outputEp.has_value())
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("mock MIDI endpoints must match device 'command8'");
            }
            return 1;
        }
        session.inputEndpoint_ = inputEp;
    }

    struct SharedState
    {
        std::mutex mutex;
        std::condition_variable cv;
        std::deque<QByteArray> stdinLines;
        std::deque<astro::midi::MIDIMessage> midiFrames;
        bool inputLost = false;
        bool stdinEof = false;
    };
    auto shared = std::make_shared<SharedState>();

    const bool useTransport = config.isHardware || config.attachMockMidi;
    if (useTransport)
    {
        transport->setReceiveCallback(
            [shared](const astro::midi::MIDIMessage& msg)
            {
                if (msg.data.isEmpty())
                {
                    return;
                }
                {
                    std::lock_guard<std::mutex> lock(shared->mutex);
                    if (shared->midiFrames.size() >= 1024)
                    {
                        shared->inputLost = true;
                    }
                    else if (!shared->inputLost)
                    {
                        shared->midiFrames.push_back(msg);
                    }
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
                                ? QStringLiteral("failed to open Command|8 input endpoint")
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
                                    ? QStringLiteral("failed to open Command|8 output endpoint")
                                    : openErr;
                }
                return 1;
            }
        }

        const auto opened = transport->listEndpoints();
        if (!transport->isInputOpen() || transport->openedInputId() != config.inputEndpointId ||
            !session.inputEndpoint_.has_value() ||
            std::find(opened.begin(), opened.end(), *session.inputEndpoint_) == opened.end())
        {
            transport->setReceiveCallback({});
            transport->closeAll();
            if (errorOut)
                *errorOut = QStringLiteral("Command|8 endpoint changed during open");
            return 1;
        }
        session.attachHardware(nowSec());
    }

    std::thread stdinThread(
        [shared, inStream]()
        {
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
                    if (static_cast<std::size_t>(current.size()) + payloadLen >
                        Command8NativeSession::kMaxRequestBytes)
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
                    QByteArray lineToPush =
                        overflowed ? QByteArray(static_cast<qsizetype>(
                                                    Command8NativeSession::kMaxRequestBytes + 1),
                                                ' ')
                                   : current.trimmed();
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
                QByteArray lineToPush =
                    overflowed ? QByteArray(static_cast<qsizetype>(
                                                Command8NativeSession::kMaxRequestBytes + 1),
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

    auto writeFn = [transport](const QByteArray& bytes) -> Command8NativeSendResult
    {
        if (transport == nullptr || !transport->isOutputOpen() || !transport->isInputOpen())
        {
            return Command8NativeSendResult::notAttempted(QStringLiteral("endpoint unavailable"));
        }
        QString sendErr;
        if (transport->send(bytes, &sendErr))
        {
            return Command8NativeSendResult::ok();
        }
        return Command8NativeSendResult::rejected(sendErr);
    };

    double lastPresenceCheckSec = nowSec();
    bool shouldQuit = false;

    while (!shouldQuit)
    {
        std::deque<astro::midi::MIDIMessage> localMidi;
        bool inputLost = false;
        std::deque<QByteArray> localLines;
        bool eof = false;

        {
            std::unique_lock<std::mutex> lock(shared->mutex);
            shared->cv.wait_for(lock, std::chrono::milliseconds(20),
                                [&shared]()
                                {
                                    return !shared->midiFrames.empty() ||
                                           !shared->stdinLines.empty() || shared->stdinEof;
                                });
            localMidi.swap(shared->midiFrames);
            inputLost = shared->inputLost;
            localLines.swap(shared->stdinLines);
            eof = shared->stdinEof;
        }

        const double t = nowSec();
        if (useTransport && session.isConnected() &&
            (inputLost || !localLines.empty() || (t - lastPresenceCheckSec) >= 0.2))
        {
            lastPresenceCheckSec = t;
            const auto currentEndpoints = transport->listEndpoints();
            bool inputOk = !inputLost && transport->isInputOpen() &&
                           transport->openedInputId() == config.inputEndpointId &&
                           session.inputEndpoint_.has_value() &&
                           std::find(currentEndpoints.begin(), currentEndpoints.end(),
                                     *session.inputEndpoint_) != currentEndpoints.end();
            bool outputOk = false;
            if (config.isHardware)
            {
                outputOk = endpointStillOnline(currentEndpoints, config.outputEndpointId,
                                               astro::midi::MIDIDirection::Output);
            }
            else
            {
                bool stillMock = false;
                const bool pairValid = astro::midi::MIDIConnectionPolicy::validate(
                    currentEndpoints, config.inputEndpointId, config.outputEndpointId,
                    /*allowMockConnections=*/true, &stillMock, nullptr);
                inputOk = inputOk &&
                          mockEndpointStillOnline(currentEndpoints, config.inputEndpointId,
                                                  astro::midi::MIDIDirection::Input);
                outputOk = pairValid && stillMock &&
                           mockEndpointStillOnline(currentEndpoints, config.outputEndpointId,
                                                   astro::midi::MIDIDirection::Output);
            }
            if (!inputOk)
            {
                session.detachHardware(t, QStringLiteral("input endpoint changed or input lost"));
                transport->setReceiveCallback({});
                transport->closeAll();
            }
            else if (session.isDisplayAvailable() && !outputOk)
            {
                session.withdrawDisplay(t);
            }
        }

        for (const auto& frame : localMidi)
        {
            if (!session.isConnected())
                break;
            if (config.isHardware)
            {
                const double receivedAt =
                    std::chrono::duration<double>(frame.receivedAt - startSteady).count();
                if (!frame.isHardwareOrigin || frame.endpointId != config.inputEndpointId ||
                    receivedAt < 0.0 || receivedAt > t)
                {
                    session.detachHardware(
                        t, QStringLiteral("invalid input provenance or arrival time"));
                    transport->setReceiveCallback({});
                    transport->closeAll();
                    break;
                }
                session.receiveInput(frame.data, receivedAt, &frame);
            }
            else if (config.attachMockMidi)
            {
                if (frame.isHardwareOrigin || frame.endpointId != config.inputEndpointId)
                {
                    session.detachHardware(t, QStringLiteral("invalid mock input provenance"));
                    transport->setReceiveCallback({});
                    transport->closeAll();
                    break;
                }
                double receivedAt = t;
                if (frame.receivedAt != std::chrono::steady_clock::time_point{})
                {
                    const double stamped =
                        std::chrono::duration<double>(frame.receivedAt - startSteady).count();
                    if (stamped >= 0.0 && stamped <= t)
                    {
                        receivedAt = stamped;
                    }
                }
                session.receiveInput(frame.data, receivedAt, &frame);
            }
        }

        session.pump(t, writeFn);

        for (const QByteArray& line : localLines)
        {
            const QJsonObject reply = session.handleLine(line, nowSec(), writeFn, shouldQuit);
            QByteArray encoded = QJsonDocument(reply).toJson(QJsonDocument::Compact);
            encoded.append('\n');
            std::fwrite(encoded.constData(), 1, static_cast<std::size_t>(encoded.size()),
                        outStream);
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

} // namespace astro::devices::command8
