#include "AstroController/Devices/Command8/Command8Protocol.h"

#include <algorithm>
#include <cmath>

namespace astro::devices::command8
{

namespace
{

QByteArray make3ByteMessage(uint8_t status, uint8_t data1, uint8_t data2)
{
    QByteArray out(3, Qt::Uninitialized);
    out[0] = static_cast<char>(status);
    out[1] = static_cast<char>(data1 & 0x7F);
    out[2] = static_cast<char>(data2 & 0x7F);
    return out;
}

bool validStrip(int stripIndex) noexcept
{
    return stripIndex >= 0 && stripIndex < kStripCount;
}

} // namespace

QString faderControlId(int stripIndex)
{
    return QStringLiteral("fader.%1").arg(stripIndex + 1);
}

QString faderTouchControlId(int stripIndex)
{
    return QStringLiteral("fader.touch.%1").arg(stripIndex + 1);
}

QString encoderControlId(int stripIndex)
{
    return QStringLiteral("encoder.%1").arg(stripIndex + 1);
}

QString stripSelectControlId(int stripIndex)
{
    return QStringLiteral("strip.%1.select").arg(stripIndex + 1);
}

QString stripSoloControlId(int stripIndex)
{
    return QStringLiteral("strip.%1.solo").arg(stripIndex + 1);
}

QString stripMuteControlId(int stripIndex)
{
    return QStringLiteral("strip.%1.mute").arg(stripIndex + 1);
}

QString stripSelectGreenLedId(int stripIndex)
{
    return QStringLiteral("strip.%1.select_green").arg(stripIndex + 1);
}

QString stripRecArmLedId(int stripIndex)
{
    return QStringLiteral("strip.%1.rec_arm").arg(stripIndex + 1);
}

QString meterControlId(int stripIndex)
{
    return QStringLiteral("meter.%1").arg(stripIndex + 1);
}

QString encoderRingControlId(int stripIndex)
{
    return QStringLiteral("ring.%1").arg(stripIndex + 1);
}

QString lcdCellControlId(int row, int stripIndex)
{
    return QStringLiteral("lcd.%1.%2")
        .arg(row == 0 ? QStringLiteral("top") : QStringLiteral("bottom"))
        .arg(stripIndex + 1);
}

std::optional<int> parseStripIndexFromId(const QString& controlId, const QString& prefix)
{
    if (!controlId.startsWith(prefix))
    {
        return std::nullopt;
    }
    bool ok = false;
    const int oneBased = controlId.mid(prefix.size()).toInt(&ok);
    if (!ok || oneBased < 1 || oneBased > kStripCount)
    {
        return std::nullopt;
    }
    return oneBased - 1;
}

const std::vector<Command8ButtonInfo>& buttonCatalog()
{
    static const std::vector<Command8ButtonInfo> kCatalog = []()
    {
        std::vector<Command8ButtonInfo> list;
        list.reserve(81);

        // 8 channel strips x 3 physical buttons (Select, Solo, Mute) = 24 strip buttons.
        for (int s = 0; s < kStripCount; ++s)
        {
            const auto sub = static_cast<uint8_t>(s);
            list.push_back({
                stripSelectControlId(s),
                QStringLiteral("SEL %1").arg(s + 1),
                kNoteStripSelect,
                sub,
                Command8ButtonSection::Strip,
                s,
                true,
                QStringLiteral("#34D399"),
            });
            list.push_back({
                stripSoloControlId(s),
                QStringLiteral("S %1").arg(s + 1),
                kNoteStripSolo,
                sub,
                Command8ButtonSection::Strip,
                s,
                true,
                QStringLiteral("#FBBF24"),
            });
            list.push_back({
                stripMuteControlId(s),
                QStringLiteral("M %1").arg(s + 1),
                kNoteStripMute,
                sub,
                Command8ButtonSection::Strip,
                s,
                true,
                QStringLiteral("#EF4444"),
            });
        }

        auto addGlobal = [&list](const char* id, const char* label, uint8_t note, uint8_t subId,
                                 Command8ButtonSection section, bool hasLed, const char* accentHex)
        {
            list.push_back({
                QString::fromLatin1(id),
                QString::fromLatin1(label),
                note,
                subId,
                section,
                -1,
                hasLed,
                QString::fromLatin1(accentHex),
            });
        };

        // Bank column 10 (subId 10): Mode / Console View / Modifiers (14 buttons)
        addGlobal("mode.pan", "PAN", 0x00, kSubIdBank10, Command8ButtonSection::Mode, true,
                  "#38BDF8");
        addGlobal("mode.send", "SEND", 0x01, kSubIdBank10, Command8ButtonSection::Mode, true,
                  "#38BDF8");
        addGlobal("mode.insert", "INSERT", 0x02, kSubIdBank10, Command8ButtonSection::Mode, true,
                  "#38BDF8");
        addGlobal("view.a", "VIEW A", 0x03, kSubIdBank10, Command8ButtonSection::Mode, true,
                  "#60A5FA");
        addGlobal("view.b", "VIEW B", 0x04, kSubIdBank10, Command8ButtonSection::Mode, true,
                  "#60A5FA");
        addGlobal("view.c", "VIEW C", 0x05, kSubIdBank10, Command8ButtonSection::Mode, true,
                  "#60A5FA");
        addGlobal("view.d", "VIEW D", 0x06, kSubIdBank10, Command8ButtonSection::Mode, true,
                  "#60A5FA");
        addGlobal("view.e", "VIEW E", 0x07, kSubIdBank10, Command8ButtonSection::Mode, true,
                  "#60A5FA");
        addGlobal("mod.shift", "SHIFT", 0x08, kSubIdBank10, Command8ButtonSection::Mode, true,
                  "#F59E0B");
        addGlobal("mod.opt", "OPT/ALT", 0x09, kSubIdBank10, Command8ButtonSection::Mode, true,
                  "#F59E0B");
        addGlobal("mod.ctl", "CTL", 0x0A, kSubIdBank10, Command8ButtonSection::Mode, true,
                  "#F59E0B");
        addGlobal("mod.cmd", "CMD", 0x0B, kSubIdBank10, Command8ButtonSection::Mode, true,
                  "#F59E0B");
        addGlobal("mod.default", "DEFAULT", 0x0C, kSubIdBank10, Command8ButtonSection::Mode, true,
                  "#94A3B8");
        addGlobal("mod.mon", "MON/Ø", 0x0D, kSubIdBank10, Command8ButtonSection::Mode, true,
                  "#F59E0B");

        // Bank column 11 (subId 11): Plug-In / Page / Display controls (9 buttons)
        addGlobal("plugin.eq", "EQ", 0x00, kSubIdBank11, Command8ButtonSection::Display, true,
                  "#38BDF8");
        addGlobal("plugin.dyn", "DYN", 0x01, kSubIdBank11, Command8ButtonSection::Display, true,
                  "#38BDF8");
        addGlobal("plugin.insert", "INS", 0x02, kSubIdBank11, Command8ButtonSection::Display, true,
                  "#38BDF8");
        addGlobal("plugin.pan_send_pre", "PAN/PRE", 0x03, kSubIdBank11,
                  Command8ButtonSection::Display, true, "#38BDF8");
        addGlobal("page.prev", "PAGE <", 0x04, kSubIdBank11, Command8ButtonSection::Display, true,
                  "#A78BFA");
        addGlobal("page.next", "PAGE >", 0x05, kSubIdBank11, Command8ButtonSection::Display, true,
                  "#A78BFA");
        addGlobal("plugin.bypass", "BYPASS", 0x06, kSubIdBank11, Command8ButtonSection::Display,
                  true, "#F59E0B");
        addGlobal("ui.esc", "ESC", 0x07, kSubIdBank11, Command8ButtonSection::Display, true,
                  "#94A3B8");
        addGlobal("ui.display_mode", "DISP", 0x08, kSubIdBank11, Command8ButtonSection::Display,
                  true, "#34D399");

        // Bank column 12 (subId 12): Utility & Rec/Meter controls (7 buttons)
        addGlobal("ui.enter", "ENTER", 0x00, kSubIdBank12, Command8ButtonSection::Utility, true,
                  "#34D399");
        addGlobal("edit.undo", "UNDO", 0x01, kSubIdBank12, Command8ButtonSection::Utility, true,
                  "#F59E0B");
        addGlobal("mode.standalone", "STD ALN", 0x02, kSubIdBank12, Command8ButtonSection::Utility,
                  true, "#38BDF8");
        addGlobal("strip.rec_mode", "REC ARM", 0x03, kSubIdBank12, Command8ButtonSection::Utility,
                  true, "#EF4444");
        addGlobal("ui.pan_meter", "PAN/MTR", 0x04, kSubIdBank12, Command8ButtonSection::Utility,
                  true, "#34D399");
        addGlobal("ui.pan_meter_l", "MTR L", 0x05, kSubIdBank12, Command8ButtonSection::Utility,
                  true, "#34D399");
        addGlobal("ui.pan_meter_r", "MTR R", 0x06, kSubIdBank12, Command8ButtonSection::Utility,
                  true, "#34D399");

        // Bank column 13 (subId 13): Flip / Bank / Nudge / Arrows / F1-F5 (14 buttons)
        addGlobal("fader.flip", "FLIP", 0x00, kSubIdBank13, Command8ButtonSection::Navigation, true,
                  "#F59E0B");
        addGlobal("fader.master_mode", "MASTER", 0x01, kSubIdBank13,
                  Command8ButtonSection::Navigation, true, "#38BDF8");
        addGlobal("nav.bank", "BANK", 0x02, kSubIdBank13, Command8ButtonSection::Navigation, true,
                  "#A78BFA");
        addGlobal("nav.nudge", "NUDGE", 0x03, kSubIdBank13, Command8ButtonSection::Navigation, true,
                  "#A78BFA");
        addGlobal("nav.zoom", "ZOOM", 0x04, kSubIdBank13, Command8ButtonSection::Navigation, true,
                  "#38BDF8");
        addGlobal("nav.left", "◀", 0x05, kSubIdBank13, Command8ButtonSection::Navigation, false,
                  "#CBD5E1");
        addGlobal("nav.right", "▶", 0x06, kSubIdBank13, Command8ButtonSection::Navigation, false,
                  "#CBD5E1");
        addGlobal("nav.up", "▲", 0x07, kSubIdBank13, Command8ButtonSection::Navigation, false,
                  "#CBD5E1");
        addGlobal("nav.down", "▼", 0x08, kSubIdBank13, Command8ButtonSection::Navigation, false,
                  "#CBD5E1");
        addGlobal("func.f1", "F1", 0x09, kSubIdBank13, Command8ButtonSection::Navigation, true,
                  "#60A5FA");
        addGlobal("func.f2", "F2", 0x0A, kSubIdBank13, Command8ButtonSection::Navigation, true,
                  "#60A5FA");
        addGlobal("func.f3", "F3", 0x0B, kSubIdBank13, Command8ButtonSection::Navigation, true,
                  "#60A5FA");
        addGlobal("func.f4", "F4", 0x0C, kSubIdBank13, Command8ButtonSection::Navigation, true,
                  "#60A5FA");
        addGlobal("func.f5", "F5", 0x0D, kSubIdBank13, Command8ButtonSection::Navigation, true,
                  "#60A5FA");

        // Bank column 14 (subId 14): Window & Transport controls (13 buttons)
        addGlobal("win.plugin", "PLUG-IN", 0x00, kSubIdBank14, Command8ButtonSection::Transport,
                  true, "#38BDF8");
        addGlobal("win.mix", "MIX", 0x01, kSubIdBank14, Command8ButtonSection::Transport, true,
                  "#38BDF8");
        addGlobal("win.edit", "EDIT", 0x02, kSubIdBank14, Command8ButtonSection::Transport, true,
                  "#38BDF8");
        addGlobal("transport.loop_play", "LOOP PL", 0x03, kSubIdBank14,
                  Command8ButtonSection::Transport, true, "#34D399");
        addGlobal("transport.loop_rec", "LOOP RC", 0x04, kSubIdBank14,
                  Command8ButtonSection::Transport, true, "#EF4444");
        addGlobal("transport.quick_punch", "Q-PUNCH", 0x05, kSubIdBank14,
                  Command8ButtonSection::Transport, true, "#EF4444");
        addGlobal("transport.rtz", "RTZ", 0x06, kSubIdBank14, Command8ButtonSection::Transport,
                  false, "#CBD5E1");
        addGlobal("transport.rew", "REW", 0x07, kSubIdBank14, Command8ButtonSection::Transport,
                  false, "#CBD5E1");
        addGlobal("transport.fwd", "FWD", 0x08, kSubIdBank14, Command8ButtonSection::Transport,
                  false, "#CBD5E1");
        addGlobal("transport.stop", "STOP", 0x09, kSubIdBank14, Command8ButtonSection::Transport,
                  false, "#F59E0B");
        addGlobal("transport.play", "PLAY", 0x0A, kSubIdBank14, Command8ButtonSection::Transport,
                  false, "#22C55E");
        addGlobal("transport.rec", "REC", 0x0B, kSubIdBank14, Command8ButtonSection::Transport,
                  false, "#EF4444");
        addGlobal("nav.mem_loc", "MEM LOC", 0x0C, kSubIdBank14, Command8ButtonSection::Transport,
                  true, "#A78BFA");

        return list;
    }();
    return kCatalog;
}

std::optional<Command8ButtonInfo> buttonInfoById(const QString& id)
{
    for (const auto& info : buttonCatalog())
    {
        if (info.id == id)
        {
            return info;
        }
    }
    return std::nullopt;
}

std::optional<Command8ButtonInfo> buttonInfoByMatrix(uint8_t note, uint8_t subId)
{
    for (const auto& info : buttonCatalog())
    {
        if (info.note == note && info.subId == subId)
        {
            return info;
        }
    }
    return std::nullopt;
}

uint16_t decodeFader10Bit(uint8_t cc, uint8_t value) noexcept
{
    const uint16_t low3 = static_cast<uint16_t>((cc >> 3) & 0x07U);
    const uint16_t high7 = static_cast<uint16_t>(value & 0x7FU);
    return static_cast<uint16_t>((high7 << 3) | low3);
}

QByteArray encodeHeartbeat()
{
    return make3ByteMessage(kStatusNoteOn, kHeartbeatNote, kHeartbeatVelocity);
}

bool isHeartbeatMessage(const QByteArray& bytes) noexcept
{
    return bytes.size() == 3 && static_cast<uint8_t>(bytes[0]) == kStatusNoteOn &&
           static_cast<uint8_t>(bytes[1]) == kHeartbeatNote &&
           static_cast<uint8_t>(bytes[2]) == kHeartbeatVelocity;
}

std::optional<Command8DecodedEvent> decodeMIDI(const QByteArray& bytes)
{
    if (bytes.size() != 3)
    {
        return std::nullopt;
    }

    const auto status = static_cast<uint8_t>(bytes[0]);
    const auto data1 = static_cast<uint8_t>(bytes[1]);
    const auto data2 = static_cast<uint8_t>(bytes[2]);
    if (data1 >= 0x80U || data2 >= 0x80U)
    {
        return std::nullopt;
    }

    // Command|8 Native Mode communicates exclusively on MIDI channel 1 (low nibble 0).
    if ((status & 0x0FU) != 0U)
    {
        return std::nullopt;
    }

    if (status == kStatusNoteOn)
    {
        if (data1 == kHeartbeatNote && data2 == kHeartbeatVelocity)
        {
            Command8DecodedEvent ev;
            ev.kind = Command8DecodedEvent::Kind::Heartbeat;
            ev.controlId = QStringLiteral("system.heartbeat");
            ev.note = data1;
            ev.subId = data2;
            ev.pressed = true;
            return ev;
        }

        const bool pressed = (data2 & kVelocityActiveBit) != 0U;
        const auto subId = static_cast<uint8_t>(data2 & kVelocitySubIdMask);

        if (data1 == kNoteStripFaderTouch && subId < static_cast<uint8_t>(kStripCount))
        {
            Command8DecodedEvent ev;
            ev.kind = Command8DecodedEvent::Kind::FaderTouch;
            ev.stripIndex = static_cast<int>(subId);
            ev.controlId = faderTouchControlId(ev.stripIndex);
            ev.note = data1;
            ev.subId = subId;
            ev.pressed = pressed;
            return ev;
        }

        if (subId == kSubIdFootSwitch && data1 == 0x00U)
        {
            Command8DecodedEvent ev;
            ev.kind = Command8DecodedEvent::Kind::FootSwitch;
            ev.controlId = QStringLiteral("foot-switch");
            ev.note = data1;
            ev.subId = subId;
            ev.pressed = pressed;
            return ev;
        }

        if (const auto btn = buttonInfoByMatrix(data1, subId); btn.has_value())
        {
            Command8DecodedEvent ev;
            ev.kind = Command8DecodedEvent::Kind::Button;
            ev.controlId = btn->id;
            ev.stripIndex = btn->stripIndex;
            ev.note = data1;
            ev.subId = subId;
            ev.pressed = pressed;
            return ev;
        }

        return std::nullopt;
    }

    if (status == kStatusControlChange)
    {
        if (data1 <= kMaxFaderCc)
        {
            const int strip = static_cast<int>(data1 & 0x07U);
            const uint16_t raw10 = decodeFader10Bit(data1, data2);
            Command8DecodedEvent ev;
            ev.kind = Command8DecodedEvent::Kind::FaderMove;
            ev.stripIndex = strip;
            ev.controlId = faderControlId(strip);
            ev.raw10Bit = raw10;
            ev.normalizedValue = static_cast<double>(raw10) / static_cast<double>(kFaderMax10Bit);
            return ev;
        }

        if (data1 >= kCcEncoderBase && data1 < static_cast<uint8_t>(kCcEncoderBase + kStripCount))
        {
            const int delta = static_cast<int>(data2) - static_cast<int>(kEncoderCenterByte);
            if (delta == 0)
            {
                return std::nullopt;
            }
            const int strip = static_cast<int>(data1 - kCcEncoderBase);
            Command8DecodedEvent ev;
            ev.kind = Command8DecodedEvent::Kind::EncoderTurn;
            ev.stripIndex = strip;
            ev.controlId = encoderControlId(strip);
            ev.relativeDelta = delta;
            return ev;
        }
    }

    return std::nullopt;
}

QByteArray encodeMotorFaderRaw(int stripIndex, uint16_t raw10Bit)
{
    if (!validStrip(stripIndex))
    {
        return {};
    }
    const uint16_t clamped = std::min<uint16_t>(raw10Bit, kFaderMax10Bit);
    const auto cc =
        static_cast<uint8_t>(((clamped & 0x07U) << 3) | static_cast<uint8_t>(stripIndex));
    const auto val = static_cast<uint8_t>((clamped >> 3) & 0x7FU);
    return make3ByteMessage(kStatusControlChange, cc, val);
}

QByteArray encodeMotorFader(int stripIndex, double normalized01)
{
    if (!validStrip(stripIndex) || !std::isfinite(normalized01))
    {
        return {};
    }
    const double clamped = std::clamp(normalized01, 0.0, 1.0);
    const auto raw =
        static_cast<uint16_t>(std::lround(clamped * static_cast<double>(kFaderMax10Bit)));
    return encodeMotorFaderRaw(stripIndex, raw);
}

QByteArray encodeFaderTouch(int stripIndex, bool touched)
{
    if (!validStrip(stripIndex))
    {
        return {};
    }
    const auto vel = static_cast<uint8_t>((touched ? kVelocityActiveBit : 0x00U) |
                                          static_cast<uint8_t>(stripIndex));
    return make3ByteMessage(kStatusNoteOn, kNoteStripFaderTouch, vel);
}

QByteArray encodeEncoderDelta(int stripIndex, int delta)
{
    if (!validStrip(stripIndex) || delta == 0)
    {
        return {};
    }
    const int clamped = std::clamp(delta, -63, 63);
    const auto cc = static_cast<uint8_t>(kCcEncoderBase + stripIndex);
    const auto val = static_cast<uint8_t>(static_cast<int>(kEncoderCenterByte) + clamped);
    return make3ByteMessage(kStatusControlChange, cc, val);
}

QByteArray encodeButtonMatrix(uint8_t note, uint8_t subId, bool active)
{
    if (note >= 0x80U || subId > kVelocitySubIdMask)
    {
        return {};
    }
    // Never collide with the `90 00 7F` heartbeat sentinel.
    const auto vel = static_cast<uint8_t>((active ? kVelocityActiveBit : 0x00U) | subId);
    if (note == kHeartbeatNote && vel == kHeartbeatVelocity)
    {
        return {};
    }
    return make3ByteMessage(kStatusNoteOn, note, vel);
}

QByteArray encodeButtonInput(const QString& buttonId, bool pressed)
{
    const auto info = buttonInfoById(buttonId);
    if (!info.has_value())
    {
        return {};
    }
    return encodeButtonMatrix(info->note, info->subId, pressed);
}

QByteArray encodeButtonLed(const QString& buttonId, bool on)
{
    const auto info = buttonInfoById(buttonId);
    if (!info.has_value() || !info->hasLed)
    {
        return {};
    }
    return encodeButtonMatrix(info->note, info->subId, on);
}

QByteArray encodeStripSelectGreenLed(int stripIndex, bool on)
{
    if (!validStrip(stripIndex))
    {
        return {};
    }
    return encodeButtonMatrix(kNoteStripSelectGreenLed, static_cast<uint8_t>(stripIndex), on);
}

QByteArray encodeStripRecArmLed(int stripIndex, bool on)
{
    if (!validStrip(stripIndex))
    {
        return {};
    }
    return encodeButtonMatrix(kNoteStripRecArmLed, static_cast<uint8_t>(stripIndex), on);
}

QByteArray encodeMeterMask(int stripIndex, uint8_t bitmask6)
{
    if (!validStrip(stripIndex))
    {
        return {};
    }
    const auto note = static_cast<uint8_t>(kMeterNoteFlag | (bitmask6 & 0x3FU));
    return make3ByteMessage(kStatusNoteOn, note, static_cast<uint8_t>(stripIndex));
}

QByteArray encodeMeter(int stripIndex, uint8_t level0to6)
{
    if (!validStrip(stripIndex))
    {
        return {};
    }
    const uint8_t clamped = std::min<uint8_t>(level0to6, static_cast<uint8_t>(kMaxMeterLevel));
    const uint8_t mask = (clamped == 0U) ? 0U : static_cast<uint8_t>((1U << clamped) - 1U);
    return encodeMeterMask(stripIndex, mask);
}

uint16_t ringBitmaskForValue(double normalized01, Command8RingMode mode) noexcept
{
    if (mode == Command8RingMode::Off || !std::isfinite(normalized01))
    {
        return 0U;
    }
    const double clamped = std::clamp(normalized01, 0.0, 1.0);
    const int pos =
        static_cast<int>(std::lround(clamped * static_cast<double>(kEncoderRingLedCount - 1)));
    constexpr int kCenter = 5; // 6th LED (0-based index 5 = bit 5 = 0x020)

    uint16_t mask = 0U;
    switch (mode)
    {
    case Command8RingMode::Off:
        return 0U;
    case Command8RingMode::Dot:
        return static_cast<uint16_t>(1U << pos);
    case Command8RingMode::Fill:
        return static_cast<uint16_t>((1U << (pos + 1)) - 1U);
    case Command8RingMode::Pan:
        if (pos >= kCenter)
        {
            for (int i = kCenter; i <= pos; ++i)
            {
                mask |= static_cast<uint16_t>(1U << i);
            }
        }
        else
        {
            for (int i = pos; i <= kCenter; ++i)
            {
                mask |= static_cast<uint16_t>(1U << i);
            }
        }
        return mask;
    case Command8RingMode::Spread:
    {
        const int span = static_cast<int>(std::lround(clamped * static_cast<double>(kCenter)));
        for (int i = kCenter - span; i <= kCenter + span; ++i)
        {
            mask |= static_cast<uint16_t>(1U << i);
        }
        return mask;
    }
    }
    return 0U;
}

QByteArray encodeEncoderRingMask(int stripIndex, uint16_t ledMask11Bit)
{
    if (!validStrip(stripIndex))
    {
        return {};
    }
    const uint16_t mask = static_cast<uint16_t>(ledMask11Bit & kEncoderRingMaskMax);
    const auto aa =
        static_cast<uint8_t>((((mask >> 7) & 0x0FU) << 3) | static_cast<uint8_t>(stripIndex));
    const auto ll = static_cast<uint8_t>(mask & 0x7FU);

    QByteArray out(7, Qt::Uninitialized);
    out[0] = static_cast<char>(kStatusSysExStart);
    out[1] = static_cast<char>(kSysExManufacturerDigidesign);
    out[2] = static_cast<char>(kSysExDeviceCommand8);
    out[3] = static_cast<char>(kSysExCommandRing);
    out[4] = static_cast<char>(aa & 0x7FU);
    out[5] = static_cast<char>(ll & 0x7FU);
    out[6] = static_cast<char>(kStatusSysExEnd);
    return out;
}

QByteArray encodeEncoderRing(int stripIndex, double normalized01, Command8RingMode mode)
{
    if (!validStrip(stripIndex))
    {
        return {};
    }
    return encodeEncoderRingMask(stripIndex, ringBitmaskForValue(normalized01, mode));
}

QString formatLcdCellText(const QString& text)
{
    QString out;
    out.reserve(kLcdCellChars);
    for (int i = 0; i < text.size() && out.size() < kLcdCellChars; ++i)
    {
        const ushort code = text.at(i).unicode();
        if (code >= 0x20U && code <= 0x7EU)
        {
            out.append(QChar(code));
        }
        else
        {
            out.append(QLatin1Char(' '));
        }
    }
    while (out.size() < kLcdCellChars)
    {
        out.append(QLatin1Char(' '));
    }
    return out;
}

QByteArray encodeLcdCell(int row, int stripIndex, const QString& text)
{
    if ((row != 0 && row != 1) || !validStrip(stripIndex))
    {
        return {};
    }
    const auto cell =
        static_cast<uint8_t>((row == 0 ? kLcdTopRowBase : kLcdBottomRowBase) + stripIndex);
    const QString padded = formatLcdCellText(text);

    QByteArray out(15, Qt::Uninitialized);
    out[0] = static_cast<char>(kStatusSysExStart);
    out[1] = static_cast<char>(kSysExManufacturerDigidesign);
    out[2] = static_cast<char>(kSysExDeviceCommand8);
    out[3] = static_cast<char>(kSysExCommandLcd);
    out[4] = static_cast<char>(cell);
    out[5] = static_cast<char>(0x7F);
    out[6] = static_cast<char>(0x00);
    for (int i = 0; i < kLcdCellChars; ++i)
    {
        out[7 + i] = static_cast<char>(padded.at(i).toLatin1() & 0x7F);
    }
    out[14] = static_cast<char>(kStatusSysExEnd);
    return out;
}

bool isMotorMessage(const QByteArray& bytes) noexcept
{
    if (bytes.isEmpty())
    {
        return false;
    }
    const auto status = static_cast<uint8_t>(bytes[0]);
    const auto statusType = static_cast<uint8_t>(status & 0xF0U);

    // Command|8 Native Mode motorized faders: `B0 cc vv` with cc in 0x00..0x3F.
    if (status == kStatusControlChange && bytes.size() == 3)
    {
        const auto cc = static_cast<uint8_t>(bytes[1]);
        const auto val = static_cast<uint8_t>(bytes[2]);
        if (cc <= kMaxFaderCc && val < 0x80U)
        {
            return true;
        }
    }

    // Defense-in-depth: never allow Pitch Bend or Program Change as non-motor display bytes.
    if (statusType == 0xE0U && bytes.size() == 3)
    {
        return true;
    }
    if (statusType == 0xC0U && bytes.size() == 2)
    {
        return true;
    }
    return false;
}

bool isSafeDisplayMessage(const QByteArray& bytes) noexcept
{
    if (bytes.isEmpty() || isMotorMessage(bytes))
    {
        return false;
    }

    const auto status = static_cast<uint8_t>(bytes[0]);

    // Heartbeat, Button LEDs, Strip SelectGreen/RecArm LEDs, and Meters all use Note On ch 1
    // (`0x90`).
    if (status == kStatusNoteOn && bytes.size() == 3)
    {
        const auto d1 = static_cast<uint8_t>(bytes[1]);
        const auto d2 = static_cast<uint8_t>(bytes[2]);
        return d1 < 0x80U && d2 < 0x80U;
    }

    // Digidesign Command|8 SysEx: encoder rings (7 bytes, cmd 0x00) and LCD cells (15 bytes, cmd
    // 0x40).
    if (status == kStatusSysExStart && static_cast<uint8_t>(bytes.back()) == kStatusSysExEnd &&
        bytes.size() >= 7 && static_cast<uint8_t>(bytes[1]) == kSysExManufacturerDigidesign &&
        static_cast<uint8_t>(bytes[2]) == kSysExDeviceCommand8)
    {
        const auto cmd = static_cast<uint8_t>(bytes[3]);
        if (cmd == kSysExCommandRing && bytes.size() == 7)
        {
            return static_cast<uint8_t>(bytes[4]) < 0x80U && static_cast<uint8_t>(bytes[5]) < 0x80U;
        }
        if (cmd == kSysExCommandLcd && bytes.size() == 15)
        {
            for (int i = 4; i < 14; ++i)
            {
                if (static_cast<uint8_t>(bytes[i]) >= 0x80U)
                {
                    return false;
                }
            }
            return true;
        }
    }

    return false;
}

bool physicalControlPort(const astro::midi::MIDIEndpointInfo& ep)
{
    return ep.direction == astro::midi::MIDIDirection::Input && ep.isHardware && !ep.isVirtual &&
           !ep.isOffline && !ep.physicalDeviceId.isEmpty() && !ep.transportInstance.isEmpty() &&
           ep.usbVendorId == 0x0dba && ep.usbProductId == 0x8000 && ep.portIndex == 1;
}

astro::midi::DeviceMatchRule matchRule()
{
    astro::midi::DeviceMatchRule rule;
    rule.nameSubstrings = {
        QStringLiteral("Command8"),
        QStringLiteral("Command|8"),
        QStringLiteral("Command 8"),
    };
    // Hardware-verified on macOS: Port 1 is the control surface; Port 2/3 are rear DIN MIDI jacks.
    rule.excludeSubstrings = {
        QStringLiteral("Port 2"),  QStringLiteral("Port 3"),    QStringLiteral("MIDI 2"),
        QStringLiteral("MIDI 3"),  QStringLiteral("FaderPort"), QStringLiteral("X-Touch"),
        QStringLiteral("BCR2000"),
    };
    rule.excludeVirtual = true;
    rule.requireHardware = true;
    rule.excludeOffline = true;
    return rule;
}

} // namespace astro::devices::command8
