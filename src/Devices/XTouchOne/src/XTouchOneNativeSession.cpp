#include "AstroController/Devices/XTouchOne/XTouchOneNativeSession.h"

#include "AstroController/ConsoleMIDI/DeviceMatcher.h"
#include "AstroController/ConsoleMIDI/VirtualMIDI.h"

#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonValue>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstring>
#include <mutex>
#include <thread>

namespace astro::devices::xtouch_one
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

std::optional<uint8_t> parseHexByteStrict(const QString& raw, uint8_t maxValue)
{
    if (raw.size() != 2)
    {
        return std::nullopt;
    }
    for (const QChar ch : raw)
    {
        const ushort u = ch.unicode();
        const bool isHex = (u >= '0' && u <= '9')
            || (u >= 'a' && u <= 'f')
            || (u >= 'A' && u <= 'F');
        if (!isHex)
        {
            return std::nullopt;
        }
    }
    bool ok = false;
    const unsigned int val = raw.toUInt(&ok, 16);
    if (!ok || val > maxValue)
    {
        return std::nullopt;
    }
    return static_cast<uint8_t>(val);
}

std::optional<uint8_t> parseLcdColor(const QString& raw)
{
    const QString lowered = raw.toLower();
    if (lowered == QLatin1String("black"))
    {
        return 0;
    }
    if (lowered == QLatin1String("red"))
    {
        return 1;
    }
    if (lowered == QLatin1String("green"))
    {
        return 2;
    }
    if (lowered == QLatin1String("yellow"))
    {
        return 3;
    }
    if (lowered == QLatin1String("blue"))
    {
        return 4;
    }
    if (lowered == QLatin1String("magenta"))
    {
        return 5;
    }
    if (lowered == QLatin1String("cyan"))
    {
        return 6;
    }
    if (lowered == QLatin1String("white"))
    {
        return 7;
    }
    return std::nullopt;
}

bool encodeLcdLine7(const QString& text, QByteArray& out)
{
    const QByteArray utf8 = text.toUtf8();
    if (utf8.size() > 7)
    {
        return false;
    }
    for (const char c : utf8)
    {
        const auto byte = static_cast<uint8_t>(c);
        if (byte < 0x20U || byte > 0x7EU)
        {
            return false;
        }
    }
    out.append(utf8);
    if (utf8.size() < 7)
    {
        out.append(QByteArray(7 - utf8.size(), ' '));
    }
    return true;
}

std::optional<bool> decodeSwitchByte(uint8_t data) noexcept
{
    if (data == 0U)
    {
        return false;
    }
    if (data == 127U)
    {
        return true;
    }
    return std::nullopt;
}

std::optional<int> decodeRelativeDelta(uint8_t data) noexcept
{
    if (data == 65U)
    {
        return 1;
    }
    if (data == 1U)
    {
        return -1;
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
            return ep.isMock && ep.mockDeviceId == QLatin1String("xtouch-one")
                && astro::midi::MIDIConnectionPolicy::visible(ep, /*allowMockConnections=*/true);
        }
    }
    return false;
}

} // namespace

XTouchOneNativeSession::XTouchOneNativeSession(const XTouchOneNativeSessionConfig& config)
    : config_(config)
{
    if (config_.channel < 1 || config_.channel > 16)
    {
        config_.channel = 1;
    }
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

std::optional<XTouchOneProtocolMode> XTouchOneNativeSession::parseNativeMode(const QString& text)
{
    if (text == QLatin1String("Midi"))
    {
        return XTouchOneProtocolMode::Midi;
    }
    if (text == QLatin1String("MidiRel"))
    {
        return XTouchOneProtocolMode::MidiRel;
    }
    if (text == QLatin1String("CChg"))
    {
        return XTouchOneProtocolMode::CChg;
    }
    if (text == QLatin1String("CChgRel"))
    {
        return XTouchOneProtocolMode::CChgRel;
    }
    return std::nullopt;
}

QString XTouchOneNativeSession::nativeModeName(XTouchOneProtocolMode mode)
{
    switch (mode)
    {
    case XTouchOneProtocolMode::Midi:
        return QStringLiteral("Midi");
    case XTouchOneProtocolMode::MidiRel:
        return QStringLiteral("MidiRel");
    case XTouchOneProtocolMode::CChg:
        return QStringLiteral("CChg");
    case XTouchOneProtocolMode::CChgRel:
        return QStringLiteral("CChgRel");
    default:
        return QStringLiteral("MidiRel");
    }
}

bool XTouchOneNativeSession::isDisplayPayload(const QByteArray& bytes) const noexcept
{
    if (bytes.isEmpty())
    {
        return false;
    }
    const auto b0 = static_cast<uint8_t>(bytes[0]);
    if (b0 == 0xF0U)
    {
        // Behringer X-Touch One native SysEx: F0 00 20 32 41 <cmd> ... F7
        if (bytes.size() <= 7)
        {
            return false;
        }
        if (static_cast<uint8_t>(bytes[1]) != 0x00U
            || static_cast<uint8_t>(bytes[2]) != 0x20U
            || static_cast<uint8_t>(bytes[3]) != 0x32U
            || static_cast<uint8_t>(bytes[4]) != 0x41U
            || static_cast<uint8_t>(bytes[bytes.size() - 1]) != 0xF7U)
        {
            return false;
        }
        for (qsizetype i = 1; i + 1 < bytes.size(); ++i)
        {
            if (static_cast<uint8_t>(bytes[i]) >= 0x80U)
            {
                return false;
            }
        }
        const auto cmd = static_cast<uint8_t>(bytes[5]);
        return (cmd == 0x4CU && bytes.size() == 23) || (cmd == 0x37U && bytes.size() == 21);
    }

    if (bytes.size() != 3)
    {
        return false;
    }
    const auto b1 = static_cast<uint8_t>(bytes[1]);
    const auto b2 = static_cast<uint8_t>(bytes[2]);
    if ((b0 & 0x0FU) != channelNibble() || b1 >= 0x80U || b2 >= 0x80U)
    {
        return false;
    }

    const uint8_t status = b0 & 0xF0U;
    // Never allow Program Change or motorized fader CC 70 through the display path.
    if (status == 0xC0U || status == 0xE0U)
    {
        return false;
    }
    if (status == buttonStatus() && b1 <= 34U)
    {
        return true;
    }
    return status == kStatusControlChange && (b1 == kCcMidiEncoder || b1 == kCcMidiMeter);
}

void XTouchOneNativeSession::resetGenerationState()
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

void XTouchOneNativeSession::attachHardware(double nowSec)
{
    ++generation_;
    connected_ = true;
    displayAuthorized_ = config_.allowDisplayWrite && !config_.outputEndpointId.isEmpty();
    lastTokenRefillSec_ = nowSec;
    resetGenerationState();
    appendLog(QStringLiteral("note"), {}, QStringLiteral("attached"), nowSec);
}

void XTouchOneNativeSession::detachHardware(double nowSec, const QString& noteText)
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

void XTouchOneNativeSession::withdrawDisplay(double nowSec, const QString& noteText)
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

void XTouchOneNativeSession::receiveMidi(const QByteArray& bytes, double nowSec)
{
    if (!connected_ || bytes.size() != 3)
    {
        return;
    }
    const auto b0 = static_cast<uint8_t>(bytes[0]);
    const auto b1 = static_cast<uint8_t>(bytes[1]);
    const auto b2 = static_cast<uint8_t>(bytes[2]);
    if ((b0 & 0x0FU) != channelNibble() || b1 >= 0x80U || b2 >= 0x80U)
    {
        return;
    }
    const uint8_t status = b0 & 0xF0U;

    // 1. Buttons 0..34
    if (status == buttonStatus() && b1 <= 34U)
    {
        const auto state = decodeSwitchByte(b2);
        if (!state.has_value())
        {
            return;
        }
        const QString elementId = QStringLiteral("button.%1").arg(b1);
        if (*state)
        {
            pressed_.insert(elementId);
        }
        else
        {
            pressed_.erase(elementId);
        }
        const QString detail = *state
            ? QStringLiteral("%1 press true").arg(elementId)
            : QStringLiteral("%1 release false").arg(elementId);
        appendLog(QStringLiteral("input"), bytes, detail, nowSec);
        return;
    }

    // 2. Capacitive fader touch (Note 110 in Midi/MidiRel; CC 110 in CChg/CChgRel — accept both)
    if ((status == kStatusNoteOn || status == kStatusControlChange) && b1 == kNoteMidiFaderTouch)
    {
        const auto touched = decodeSwitchByte(b2);
        if (!touched.has_value())
        {
            return;
        }
        faderTouched_ = *touched;
        initialReleaseConfirmed_ = false;
        const QString detail = *touched
            ? QStringLiteral("fader contactBegan true")
            : QStringLiteral("fader contactEnded false");
        appendLog(QStringLiteral("input"), bytes, detail, nowSec);
        return;
    }

    // 3. Control Change inputs (fader, encoder, jog, foot switch)
    if (status == kStatusControlChange)
    {
        if (b1 == kCcMidiFader)
        {
            observedFader_ = b2;
            if (!config_.isHardware)
            {
                mockFader_ = b2;
            }
            appendLog(
                QStringLiteral("input"),
                bytes,
                QStringLiteral("fader absolute %1").arg(b2),
                nowSec);
            return;
        }
        if (b1 == kCcMidiEncoder)
        {
            if (isRelativeEncoderMode())
            {
                const auto delta = decodeRelativeDelta(b2);
                if (!delta.has_value())
                {
                    return;
                }
                appendLog(
                    QStringLiteral("input"),
                    bytes,
                    QStringLiteral("encoder.turn relative %1").arg(*delta),
                    nowSec);
            }
            else
            {
                appendLog(
                    QStringLiteral("input"),
                    bytes,
                    QStringLiteral("encoder.turn absolute %1").arg(b2),
                    nowSec);
            }
            return;
        }
        if (b1 == kCcMidiJog)
        {
            const auto delta = decodeRelativeDelta(b2);
            if (!delta.has_value())
            {
                return;
            }
            appendLog(
                QStringLiteral("input"),
                bytes,
                QStringLiteral("jog relative %1").arg(*delta),
                nowSec);
            return;
        }
        if (b1 == kCcMidiFootSwitch)
        {
            const auto pressed = decodeSwitchByte(b2);
            if (!pressed.has_value())
            {
                return;
            }
            if (*pressed)
            {
                pressed_.insert(QStringLiteral("foot-switch"));
            }
            else
            {
                pressed_.erase(QStringLiteral("foot-switch"));
            }
            const QString detail = *pressed
                ? QStringLiteral("foot-switch press true")
                : QStringLiteral("foot-switch release false");
            appendLog(QStringLiteral("input"), bytes, detail, nowSec);
            return;
        }
    }
}

void XTouchOneNativeSession::pump(double nowSec, const WriteFn& writeFn)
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

        const auto res = deliverBytes(item.targetId, item.bytes, true, nowSec, writeFn);
        if (res.accepted)
        {
            lastAcceptedDisplay_[item.targetId] = item.bytes;
        }
        else if (usesMidiTransport())
        {
            displayCooldownUntilSec_ = nowSec + kHardwareDisplayFailureCooldownSec;
            break;
        }
    }
}

XTouchOneNativeSendResult XTouchOneNativeSession::deliverBytes(
    const QString& targetId,
    const QByteArray& bytes,
    bool isDisplay,
    double nowSec,
    const WriteFn& writeFn)
{
    XTouchOneNativeSendResult res;
    if (isDisplay && !isDisplayPayload(bytes))
    {
        res = XTouchOneNativeSendResult::notAttempted(QStringLiteral("refused by final display gate"));
    }
    else if (!usesMidiTransport())
    {
        res = XTouchOneNativeSendResult::ok();
    }
    else if (!writeFn)
    {
        res = XTouchOneNativeSendResult::notAttempted(QStringLiteral("no transport"));
    }
    else
    {
        res = writeFn(bytes);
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
        bytes,
        QStringLiteral("%1 %2").arg(targetId, outcome),
        nowSec,
        outcome,
        reason);
    return res;
}

bool XTouchOneNativeSession::parseDisplayCommand(
    const QStringList& args,
    bool invertUpper,
    bool invertLower,
    QString& targetIdOut,
    QByteArray& bytesOut,
    QString& errorOut) const
{
    if (args.isEmpty())
    {
        errorOut = QStringLiteral("invalid display arguments");
        return false;
    }

    const QString& kind = args[0];
    if (kind == QLatin1String("led") && args.size() == 3)
    {
        const auto addr = parseUint8Strict(args[1], 34U);
        if (!addr.has_value())
        {
            errorOut = QStringLiteral("invalid LED address");
            return false;
        }
        uint8_t value = 0;
        if (args[2] == QLatin1String("off"))
        {
            value = 0U;
        }
        else if (args[2] == QLatin1String("flash"))
        {
            value = 64U;
        }
        else if (args[2] == QLatin1String("on"))
        {
            value = 127U;
        }
        else
        {
            errorOut = QStringLiteral("invalid LED state");
            return false;
        }
        targetIdOut = QStringLiteral("button.%1").arg(*addr);
        bytesOut.resize(3);
        bytesOut[0] = static_cast<char>(buttonStatus() | channelNibble());
        bytesOut[1] = static_cast<char>(*addr);
        bytesOut[2] = static_cast<char>(value);
        return true;
    }

    if (kind == QLatin1String("ring") && args.size() == 2)
    {
        const auto val = parseUint8Strict(args[1], 127U);
        if (!val.has_value())
        {
            errorOut = QStringLiteral("invalid encoder ring value");
            return false;
        }
        targetIdOut = QStringLiteral("encoder.turn");
        bytesOut.resize(3);
        bytesOut[0] = static_cast<char>(kStatusControlChange | channelNibble());
        bytesOut[1] = static_cast<char>(kCcMidiEncoder);
        bytesOut[2] = static_cast<char>(*val);
        return true;
    }

    if (kind == QLatin1String("meter") && args.size() == 2)
    {
        const auto val = parseUint8Strict(args[1], 127U);
        if (!val.has_value())
        {
            errorOut = QStringLiteral("invalid meter value");
            return false;
        }
        targetIdOut = QStringLiteral("meter");
        bytesOut.resize(3);
        bytesOut[0] = static_cast<char>(kStatusControlChange | channelNibble());
        bytesOut[1] = static_cast<char>(kCcMidiMeter);
        bytesOut[2] = static_cast<char>(*val);
        return true;
    }

    if (kind == QLatin1String("lcd") && (args.size() == 3 || args.size() == 4))
    {
        uint8_t color = 7U; // white
        if (args.size() == 4)
        {
            const auto parsedColor = parseLcdColor(args[3]);
            if (!parsedColor.has_value())
            {
                errorOut = QStringLiteral("invalid LCD color");
                return false;
            }
            color = *parsedColor;
        }
        const uint8_t flags = static_cast<uint8_t>(
            color | (invertUpper ? 0x10U : 0U) | (invertLower ? 0x20U : 0U));

        QByteArray sysex;
        sysex.reserve(23);
        sysex.append(static_cast<char>(0xF0U));
        sysex.append(static_cast<char>(0x00U));
        sysex.append(static_cast<char>(0x20U));
        sysex.append(static_cast<char>(0x32U));
        sysex.append(static_cast<char>(0x41U));
        sysex.append(static_cast<char>(0x4CU));
        sysex.append(static_cast<char>(0x00U));
        sysex.append(static_cast<char>(flags));
        if (!encodeLcdLine7(args[1], sysex) || !encodeLcdLine7(args[2], sysex))
        {
            errorOut = QStringLiteral("invalid LCD line (max 7 printable ASCII chars)");
            return false;
        }
        sysex.append(static_cast<char>(0xF7U));

        targetIdOut = QStringLiteral("lcd");
        bytesOut = std::move(sysex);
        return true;
    }

    if (kind == QLatin1String("segments") && (args.size() == 2 || args.size() == 4))
    {
        const QString& masksHex = args[1];
        if (masksHex.size() != 24)
        {
            errorOut = QStringLiteral("segments requires exactly 12 hexadecimal segment masks");
            return false;
        }
        QByteArray sysex;
        sysex.reserve(21);
        sysex.append(static_cast<char>(0xF0U));
        sysex.append(static_cast<char>(0x00U));
        sysex.append(static_cast<char>(0x20U));
        sysex.append(static_cast<char>(0x32U));
        sysex.append(static_cast<char>(0x41U));
        sysex.append(static_cast<char>(0x37U));
        for (int i = 0; i < 24; i += 2)
        {
            const auto mask = parseHexByteStrict(masksHex.mid(i, 2), 0x7FU);
            if (!mask.has_value())
            {
                errorOut = QStringLiteral("invalid display arguments");
                return false;
            }
            sysex.append(static_cast<char>(*mask));
        }
        uint8_t dotsLow = 0U;
        uint8_t dotsHigh = 0U;
        if (args.size() == 4)
        {
            const auto lo = parseHexByteStrict(args[2], 0x7FU);
            const auto hi = parseHexByteStrict(args[3], 0x1FU);
            if (!lo.has_value() || !hi.has_value())
            {
                errorOut = QStringLiteral("invalid display arguments");
                return false;
            }
            dotsLow = *lo;
            dotsHigh = *hi;
        }
        sysex.append(static_cast<char>(dotsLow));
        sysex.append(static_cast<char>(dotsHigh));
        sysex.append(static_cast<char>(0xF7U));

        targetIdOut = QStringLiteral("segment-display");
        bytesOut = std::move(sysex);
        return true;
    }

    errorOut = QStringLiteral("invalid display arguments");
    return false;
}

bool XTouchOneNativeSession::parseSimulatedAction(
    const QStringList& args,
    QByteArray& bytesOut,
    std::optional<uint8_t>& mockFaderOut,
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
        const auto addr = parseUint8Strict(args[1], 34U);
        const auto pressed = parseBoolText(args[2]);
        if (!addr.has_value() || !pressed.has_value())
        {
            errorOut = QStringLiteral("invalid simulated action");
            return false;
        }
        bytesOut.resize(3);
        bytesOut[0] = static_cast<char>(buttonStatus() | channelNibble());
        bytesOut[1] = static_cast<char>(*addr);
        bytesOut[2] = static_cast<char>(*pressed ? 127U : 0U);
        return true;
    }

    if (kind == QLatin1String("foot") && args.size() == 2)
    {
        const auto pressed = parseBoolText(args[1]);
        if (!pressed.has_value())
        {
            errorOut = QStringLiteral("invalid simulated action");
            return false;
        }
        bytesOut.resize(3);
        bytesOut[0] = static_cast<char>(kStatusControlChange | channelNibble());
        bytesOut[1] = static_cast<char>(kCcMidiFootSwitch);
        bytesOut[2] = static_cast<char>(*pressed ? 127U : 0U);
        return true;
    }

    if (kind == QLatin1String("touch") && args.size() == 2)
    {
        const auto touched = parseBoolText(args[1]);
        if (!touched.has_value())
        {
            errorOut = QStringLiteral("invalid simulated action");
            return false;
        }
        bytesOut.resize(3);
        bytesOut[0] = static_cast<char>(kStatusNoteOn | channelNibble());
        bytesOut[1] = static_cast<char>(kNoteMidiFaderTouch);
        bytesOut[2] = static_cast<char>(*touched ? 127U : 0U);
        return true;
    }

    if (kind == QLatin1String("fader") && args.size() == 2)
    {
        const auto pos = parseUint8Strict(args[1], 127U);
        if (!pos.has_value())
        {
            errorOut = QStringLiteral("invalid simulated action");
            return false;
        }
        bytesOut.resize(3);
        bytesOut[0] = static_cast<char>(kStatusControlChange | channelNibble());
        bytesOut[1] = static_cast<char>(kCcMidiFader);
        bytesOut[2] = static_cast<char>(*pos);
        mockFaderOut = *pos;
        return true;
    }

    if ((kind == QLatin1String("encoder") || kind == QLatin1String("jog")) && args.size() == 2)
    {
        uint8_t deltaByte = 0;
        if (args[1] == QLatin1String("cw"))
        {
            deltaByte = 65U;
        }
        else if (args[1] == QLatin1String("ccw"))
        {
            deltaByte = 1U;
        }
        else
        {
            errorOut = QStringLiteral("invalid simulated action");
            return false;
        }
        bytesOut.resize(3);
        bytesOut[0] = static_cast<char>(kStatusControlChange | channelNibble());
        bytesOut[1] = static_cast<char>(kind == QLatin1String("encoder") ? kCcMidiEncoder : kCcMidiJog);
        bytesOut[2] = static_cast<char>(deltaByte);
        return true;
    }

    errorOut = QStringLiteral("invalid simulated action");
    return false;
}

void XTouchOneNativeSession::appendLog(
    const QString& kind,
    const QByteArray& bytes,
    const QString& detail,
    double nowSec,
    std::optional<QString> outcome,
    std::optional<QString> reason)
{
    XTouchOneNativeLogEntry entry;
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

QJsonObject XTouchOneNativeSession::buildStatusJson() const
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

QJsonObject XTouchOneNativeSession::makeOkReply(const QString& id, const QJsonObject& result)
{
    return QJsonObject{
        {QStringLiteral("id"), id},
        {QStringLiteral("ok"), true},
        {QStringLiteral("result"), result},
    };
}

QJsonObject XTouchOneNativeSession::makeErrorReply(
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

QJsonObject XTouchOneNativeSession::handleLine(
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

QJsonObject XTouchOneNativeSession::handleCommand(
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
        const bool invertUpper = commandObj.value(QStringLiteral("invertUpper")).toBool(false);
        const bool invertLower = commandObj.value(QStringLiteral("invertLower")).toBool(false);

        QString targetId;
        QByteArray bytes;
        QString parseErr;
        if (!parseDisplayCommand(args, invertUpper, invertLower, targetId, bytes, parseErr))
        {
            return makeErrorReply(id, QStringLiteral("invalid_arguments"), parseErr);
        }

        bool replacedPending = false;
        for (auto& existing : pendingQueue_)
        {
            if (existing.targetId == targetId)
            {
                existing.bytes = bytes;
                replacedPending = true;
                break;
            }
        }

        QString state = QStringLiteral("queued");
        if (!replacedPending)
        {
            const auto it = lastAcceptedDisplay_.find(targetId);
            if (it != lastAcceptedDisplay_.end() && it->second == bytes)
            {
                state = QStringLiteral("alreadyAccepted");
            }
            else
            {
                pendingQueue_.push_back(PendingDisplay{targetId, bytes});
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
        std::optional<uint8_t> mockFader;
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
                QStringLiteral("recall requires a 0 to 127 target and, on hardware, a generation"));
        }
        const auto target = parseUint8Strict(args[0], 127U);
        if (!target.has_value())
        {
            return makeErrorReply(
                id,
                QStringLiteral("invalid_arguments"),
                QStringLiteral("recall requires a 0 to 127 target and, on hardware, a generation"));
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

        QByteArray motorBytes(3, Qt::Uninitialized);
        motorBytes[0] = static_cast<char>(kStatusControlChange | channelNibble());
        motorBytes[1] = static_cast<char>(kCcMidiFader);
        motorBytes[2] = static_cast<char>(*target);

        const auto sendRes = deliverBytes(QStringLiteral("fader"), motorBytes, false, nowSec, writeFn);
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

int XTouchOneNativeSession::runInteractive(
    const XTouchOneNativeSessionConfig& config,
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

    XTouchOneNativeSession session(config);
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
                *errorOut = QStringLiteral("hardware sessions require an online X-Touch One input source");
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
                    *errorOut = QStringLiteral("--output requires an online X-Touch One destination");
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
                *errorOut = QStringLiteral("mock MIDI endpoints must match device 'xtouch-one'");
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
                    ? QStringLiteral("failed to open X-Touch One input endpoint")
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
                        ? QStringLiteral("failed to open X-Touch One output endpoint")
                        : openErr;
                }
                return 1;
            }
        }

        session.attachHardware(nowSec());
    }

    // Background stdin reader thread so MIDI arrival, hot-unplug checks, and display pumping
    // work identically across macOS, Windows, and Linux without platform-specific poll hacks.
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
                    > XTouchOneNativeSession::kMaxRequestBytes)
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
                        static_cast<qsizetype>(XTouchOneNativeSession::kMaxRequestBytes + 1),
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
                      static_cast<qsizetype>(XTouchOneNativeSession::kMaxRequestBytes + 1),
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

    auto writeFn = [transport](const QByteArray& bytes) -> XTouchOneNativeSendResult {
        if (transport == nullptr || !transport->isOutputOpen() || !transport->isInputOpen())
        {
            return XTouchOneNativeSendResult::notAttempted(QStringLiteral("endpoint unavailable"));
        }
        QString sendErr;
        if (transport->send(bytes, &sendErr))
        {
            return XTouchOneNativeSendResult::ok();
        }
        return XTouchOneNativeSendResult::rejected(sendErr);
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

        // Periodically verify hardware or mock endpoints remain online (hot-unplug safety).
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
            // When exiting via "quit" before stdin reaches EOF, detach to avoid blocking on stdin.
            stdinThread.detach();
        }
        else
        {
            stdinThread.join();
        }
    }

    return 0;
}

} // namespace astro::devices::xtouch_one
