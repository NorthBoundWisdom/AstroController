#include "AstroController/Devices/XTouchOne/XTouchOneProtocol.h"

#include <algorithm>
#include <cctype>
#include <cmath>

namespace astro::devices::xtouch_one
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

uint8_t encodeMcuSevenSegChar(char ch) noexcept
{
    const unsigned char upper = static_cast<unsigned char>(
        std::toupper(static_cast<unsigned char>(ch)));
    if (upper >= '@' && upper <= '_')
    {
        return static_cast<uint8_t>(upper - '@'); // 0x00..0x1F (A=0x01 .. Z=0x1A)
    }
    if (upper >= ' ' && upper <= '?')
    {
        return static_cast<uint8_t>(upper); // 0x20..0x3F (' '=0x20, '-'=0x2D, '0'..'9'=0x30..0x39)
    }
    return 0x20; // space fallback
}

QByteArray padAsciiLine(const QString& text, int width)
{
    QByteArray out(width, ' ');
    const QByteArray utf8 = text.toLatin1();
    const int count = std::min<int>(width, static_cast<int>(utf8.size()));
    for (int i = 0; i < count; ++i)
    {
        const auto ch = static_cast<uint8_t>(utf8[i]);
        out[i] = (ch >= 0x20 && ch <= 0x7E) ? static_cast<char>(ch) : ' ';
    }
    return out;
}

} // namespace

QString protocolModeToString(XTouchOneProtocolMode mode)
{
    switch (mode)
    {
    case XTouchOneProtocolMode::Auto:
        return QStringLiteral("Auto");
    case XTouchOneProtocolMode::Mcu:
        return QStringLiteral("MCU");
    case XTouchOneProtocolMode::Midi:
        return QStringLiteral("MIDI");
    case XTouchOneProtocolMode::MidiRel:
        return QStringLiteral("MidiRel");
    case XTouchOneProtocolMode::CChg:
        return QStringLiteral("CChg");
    case XTouchOneProtocolMode::CChgRel:
        return QStringLiteral("CChgRel");
    }
    return QStringLiteral("Auto");
}

QString buttonControlId(XTouchOneButton button)
{
    return QStringLiteral("button.%1").arg(static_cast<unsigned int>(button));
}

const std::vector<XTouchOneButtonInfo>& buttonCatalog()
{
    static const std::vector<XTouchOneButtonInfo> kCatalog = {
        {XTouchOneButton::EncoderPush, buttonControlId(XTouchOneButton::EncoderPush), QStringLiteral("ENCODER PUSH"), 0x20, false},
        {XTouchOneButton::BpmTime, buttonControlId(XTouchOneButton::BpmTime), QStringLiteral("BPM/TIME"), 0x35, true},
        {XTouchOneButton::Master, buttonControlId(XTouchOneButton::Master), QStringLiteral("MASTER"), 0x32, true},
        {XTouchOneButton::Select, buttonControlId(XTouchOneButton::Select), QStringLiteral("SELECT"), 0x18, true},
        {XTouchOneButton::Mute, buttonControlId(XTouchOneButton::Mute), QStringLiteral("MUTE"), 0x10, true},
        {XTouchOneButton::Solo, buttonControlId(XTouchOneButton::Solo), QStringLiteral("SOLO"), 0x08, true},
        {XTouchOneButton::Rec, buttonControlId(XTouchOneButton::Rec), QStringLiteral("REC"), 0x00, true},
        {XTouchOneButton::F1, buttonControlId(XTouchOneButton::F1), QStringLiteral("F1"), 0x36, true},
        {XTouchOneButton::F2, buttonControlId(XTouchOneButton::F2), QStringLiteral("F2"), 0x37, true},
        {XTouchOneButton::F3, buttonControlId(XTouchOneButton::F3), QStringLiteral("F3"), 0x38, true},
        {XTouchOneButton::F4, buttonControlId(XTouchOneButton::F4), QStringLiteral("F4"), 0x39, true},
        {XTouchOneButton::F5, buttonControlId(XTouchOneButton::F5), QStringLiteral("F5"), 0x3A, true},
        {XTouchOneButton::F6, buttonControlId(XTouchOneButton::F6), QStringLiteral("F6"), 0x3B, true},
        {XTouchOneButton::Marker, buttonControlId(XTouchOneButton::Marker), QStringLiteral("MARKER"), 0x54, true},
        {XTouchOneButton::Nudge, buttonControlId(XTouchOneButton::Nudge), QStringLiteral("NUDGE"), 0x55, true},
        {XTouchOneButton::Cycle, buttonControlId(XTouchOneButton::Cycle), QStringLiteral("CYCLE"), 0x56, true},
        {XTouchOneButton::Drop, buttonControlId(XTouchOneButton::Drop), QStringLiteral("DROP"), 0x57, true},
        {XTouchOneButton::Replace, buttonControlId(XTouchOneButton::Replace), QStringLiteral("REPLACE"), 0x58, true},
        {XTouchOneButton::Click, buttonControlId(XTouchOneButton::Click), QStringLiteral("CLICK"), 0x59, true},
        {XTouchOneButton::GlobalSolo, buttonControlId(XTouchOneButton::GlobalSolo), QStringLiteral("GLOBAL SOLO"), 0x5A, true},
        {XTouchOneButton::Rewind, buttonControlId(XTouchOneButton::Rewind), QStringLiteral("REW"), 0x5B, true},
        {XTouchOneButton::FastForward, buttonControlId(XTouchOneButton::FastForward), QStringLiteral("FWD"), 0x5C, true},
        {XTouchOneButton::Stop, buttonControlId(XTouchOneButton::Stop), QStringLiteral("STOP"), 0x5D, true},
        {XTouchOneButton::Play, buttonControlId(XTouchOneButton::Play), QStringLiteral("PLAY"), 0x5E, true},
        {XTouchOneButton::Record, buttonControlId(XTouchOneButton::Record), QStringLiteral("RECORD"), 0x5F, true},
        {XTouchOneButton::BankLeft, buttonControlId(XTouchOneButton::BankLeft), QStringLiteral("BANK <"), 0x2E, true},
        {XTouchOneButton::BankRight, buttonControlId(XTouchOneButton::BankRight), QStringLiteral("BANK >"), 0x2F, true},
        {XTouchOneButton::ChannelLeft, buttonControlId(XTouchOneButton::ChannelLeft), QStringLiteral("CH <"), 0x30, true},
        {XTouchOneButton::ChannelRight, buttonControlId(XTouchOneButton::ChannelRight), QStringLiteral("CH >"), 0x31, true},
        {XTouchOneButton::Scrub, buttonControlId(XTouchOneButton::Scrub), QStringLiteral("SCRUB"), 0x65, true},
        {XTouchOneButton::Up, buttonControlId(XTouchOneButton::Up), QStringLiteral("UP"), 0x60, true},
        {XTouchOneButton::Down, buttonControlId(XTouchOneButton::Down), QStringLiteral("DOWN"), 0x61, true},
        {XTouchOneButton::Left, buttonControlId(XTouchOneButton::Left), QStringLiteral("LEFT"), 0x62, true},
        {XTouchOneButton::Right, buttonControlId(XTouchOneButton::Right), QStringLiteral("RIGHT"), 0x63, true},
        {XTouchOneButton::Zoom, buttonControlId(XTouchOneButton::Zoom), QStringLiteral("ZOOM"), 0x64, true},
    };
    return kCatalog;
}

std::optional<XTouchOneButtonInfo> buttonInfo(XTouchOneButton button)
{
    for (const auto& info : buttonCatalog())
    {
        if (info.button == button)
        {
            return info;
        }
    }
    return std::nullopt;
}

std::optional<XTouchOneButton> buttonFromNote(uint8_t note)
{
    for (const auto& info : buttonCatalog())
    {
        if (info.note == note)
        {
            return info.button;
        }
    }
    return std::nullopt;
}

std::optional<XTouchOneButton> buttonFromMidiAddress(uint8_t address)
{
    static constexpr std::array<XTouchOneButton, 35> kMidiAddressMap = {
        XTouchOneButton::EncoderPush, // 0
        XTouchOneButton::BpmTime,     // 1
        XTouchOneButton::Master,      // 2
        XTouchOneButton::Select,      // 3
        XTouchOneButton::Mute,        // 4
        XTouchOneButton::Solo,        // 5
        XTouchOneButton::Rec,         // 6
        XTouchOneButton::F1,          // 7
        XTouchOneButton::F2,          // 8
        XTouchOneButton::F3,          // 9
        XTouchOneButton::F4,          // 10
        XTouchOneButton::F5,          // 11
        XTouchOneButton::F6,          // 12
        XTouchOneButton::Marker,      // 13
        XTouchOneButton::Nudge,       // 14
        XTouchOneButton::Cycle,       // 15
        XTouchOneButton::Drop,        // 16
        XTouchOneButton::Replace,     // 17
        XTouchOneButton::Click,       // 18
        XTouchOneButton::GlobalSolo,  // 19
        XTouchOneButton::Rewind,      // 20
        XTouchOneButton::FastForward, // 21
        XTouchOneButton::Stop,        // 22
        XTouchOneButton::Play,        // 23
        XTouchOneButton::Record,      // 24
        XTouchOneButton::BankLeft,    // 25
        XTouchOneButton::BankRight,   // 26
        XTouchOneButton::ChannelLeft, // 27
        XTouchOneButton::ChannelRight,// 28
        XTouchOneButton::Scrub,       // 29
        XTouchOneButton::Up,          // 30
        XTouchOneButton::Left,        // 31
        XTouchOneButton::Zoom,        // 32
        XTouchOneButton::Right,       // 33
        XTouchOneButton::Down,        // 34
    };
    if (address >= kMidiAddressMap.size())
    {
        return std::nullopt;
    }
    return kMidiAddressMap[address];
}

std::optional<uint8_t> midiAddressForButton(XTouchOneButton button)
{
    for (uint8_t addr = 0; addr < 35; ++addr)
    {
        if (buttonFromMidiAddress(addr) == button)
        {
            return addr;
        }
    }
    return std::nullopt;
}

std::optional<XTouchOneButton> buttonFromId(const QString& id)
{
    for (const auto& info : buttonCatalog())
    {
        if (info.id == id)
        {
            return info.button;
        }
    }
    return std::nullopt;
}

uint16_t decodePitchBend(uint8_t lsb, uint8_t msb) noexcept
{
    return static_cast<uint16_t>((lsb & 0x7F) | (static_cast<uint16_t>(msb & 0x7F) << 7));
}

std::optional<XTouchOneDecodedEvent> decodeMIDI(
    const QByteArray& bytes,
    XTouchOneProtocolMode mode)
{
    if (bytes.size() != 3)
    {
        return std::nullopt;
    }

    const auto status = static_cast<uint8_t>(bytes[0]);
    const auto data1 = static_cast<uint8_t>(bytes[1]);
    const auto data2 = static_cast<uint8_t>(bytes[2]);
    if (data1 >= 0x80 || data2 >= 0x80)
    {
        return std::nullopt;
    }

    const uint8_t kind = status & 0xF0;
    const uint8_t channel = status & 0x0F;

    const bool allowMcu = (mode == XTouchOneProtocolMode::Auto || mode == XTouchOneProtocolMode::Mcu);
    const bool allowMidi = (mode != XTouchOneProtocolMode::Mcu);
    const bool preferMidiButtons = (mode == XTouchOneProtocolMode::Midi || mode == XTouchOneProtocolMode::MidiRel);
    const bool preferCcButtons = (mode == XTouchOneProtocolMode::CChg || mode == XTouchOneProtocolMode::CChgRel);
    const bool relativeMidiEncoder = (mode == XTouchOneProtocolMode::MidiRel || mode == XTouchOneProtocolMode::CChgRel);

    // 1. MCU 14-bit Pitch Bend fader (channel 0 = Track 1, channel 8 = Master fader in MC mode).
    if (allowMcu && kind == kStatusPitchBend && (channel == 0 || channel == 8))
    {
        XTouchOneDecodedEvent event;
        event.kind = XTouchOneDecodedEvent::Kind::FaderMove;
        event.controlId = QStringLiteral("fader");
        event.raw14Bit = decodePitchBend(data1, data2);
        event.normalizedValue = static_cast<double>(event.raw14Bit) / static_cast<double>(kFaderMax14Bit);
        return event;
    }

    // 2. Behringer native MIDI / CChg mode Control Change messages (fader CC 70, touch CC 110,
    //    encoder CC 80, jog CC 88, foot switch CC 64, CChg buttons CC 0..34).
    if (allowMidi && kind == kStatusControlChange)
    {
        if (data1 == kCcMidiFootSwitch)
        {
            XTouchOneDecodedEvent event;
            event.kind = XTouchOneDecodedEvent::Kind::FootSwitch;
            event.controlId = QStringLiteral("foot-switch");
            event.pressed = (data2 > 0);
            return event;
        }
        if (data1 == kCcMidiFader)
        {
            XTouchOneDecodedEvent event;
            event.kind = XTouchOneDecodedEvent::Kind::FaderMove;
            event.controlId = QStringLiteral("fader");
            event.normalizedValue = static_cast<double>(data2) / 127.0;
            event.raw14Bit = static_cast<uint16_t>(
                std::lround(event.normalizedValue * static_cast<double>(kFaderMax14Bit)));
            return event;
        }
        if (data1 == kCcMidiFaderTouch)
        {
            XTouchOneDecodedEvent event;
            event.kind = XTouchOneDecodedEvent::Kind::FaderTouch;
            event.controlId = QStringLiteral("fader.touch");
            event.pressed = (data2 > 0);
            return event;
        }
        if (data1 == kCcMidiEncoder)
        {
            XTouchOneDecodedEvent event;
            event.kind = XTouchOneDecodedEvent::Kind::EncoderTurn;
            event.controlId = QStringLiteral("encoder.turn");
            if (relativeMidiEncoder)
            {
                if (data2 == 65)
                {
                    event.relativeDelta = 1;
                }
                else if (data2 == 1)
                {
                    event.relativeDelta = -1;
                }
                else
                {
                    const int mag = static_cast<int>(data2 & 0x3F);
                    if (mag == 0)
                    {
                        return std::nullopt;
                    }
                    event.relativeDelta = (data2 & 0x40) != 0 ? mag : -mag;
                }
            }
            else
            {
                event.isAbsoluteEncoder = true;
                event.normalizedValue = static_cast<double>(data2) / 127.0;
            }
            return event;
        }
        if (data1 == kCcMidiJog)
        {
            int delta = 0;
            if (data2 == 65)
            {
                delta = 1;
            }
            else if (data2 == 1)
            {
                delta = -1;
            }
            else if (data2 > 64)
            {
                delta = static_cast<int>(data2 - 64);
            }
            else if (data2 > 0)
            {
                delta = -static_cast<int>(data2);
            }
            else
            {
                return std::nullopt;
            }
            XTouchOneDecodedEvent event;
            event.kind = XTouchOneDecodedEvent::Kind::JogTurn;
            event.controlId = QStringLiteral("jog");
            event.relativeDelta = delta;
            return event;
        }
        if ((preferCcButtons || (mode == XTouchOneProtocolMode::Auto && data1 != kCcEncoderTurn))
            && data1 < 35)
        {
            if (const auto btn = buttonFromMidiAddress(data1); btn.has_value())
            {
                XTouchOneDecodedEvent event;
                event.kind = XTouchOneDecodedEvent::Kind::Button;
                event.button = *btn;
                event.controlId = buttonControlId(*btn);
                event.pressed = (data2 > 0);
                return event;
            }
        }
    }

    // 3. Note On / Note Off: fader touch (MCU Note 0x68/0x70, MIDI Note 110) and buttons.
    if (kind == kStatusNoteOn || kind == kStatusNoteOff)
    {
        const bool pressed = (kind == kStatusNoteOn) && (data2 > 0);
        if (allowMcu && channel == 0 && (data1 == kNoteFaderTouch || data1 == kNoteMasterFaderTouch))
        {
            XTouchOneDecodedEvent event;
            event.kind = XTouchOneDecodedEvent::Kind::FaderTouch;
            event.controlId = QStringLiteral("fader.touch");
            event.pressed = pressed;
            return event;
        }
        if (allowMidi && data1 == kNoteMidiFaderTouch)
        {
            XTouchOneDecodedEvent event;
            event.kind = XTouchOneDecodedEvent::Kind::FaderTouch;
            event.controlId = QStringLiteral("fader.touch");
            event.pressed = pressed;
            return event;
        }
        if (preferMidiButtons)
        {
            if (const auto btn = buttonFromMidiAddress(data1); btn.has_value())
            {
                XTouchOneDecodedEvent event;
                event.kind = XTouchOneDecodedEvent::Kind::Button;
                event.button = *btn;
                event.controlId = buttonControlId(*btn);
                event.pressed = pressed;
                return event;
            }
            return std::nullopt;
        }
        if (allowMcu && channel == 0)
        {
            if (const auto btn = buttonFromNote(data1); btn.has_value())
            {
                XTouchOneDecodedEvent event;
                event.kind = XTouchOneDecodedEvent::Kind::Button;
                event.button = *btn;
                event.controlId = buttonControlId(*btn);
                event.pressed = pressed;
                return event;
            }
        }
        if (allowMidi)
        {
            if (const auto btn = buttonFromMidiAddress(data1); btn.has_value())
            {
                XTouchOneDecodedEvent event;
                event.kind = XTouchOneDecodedEvent::Kind::Button;
                event.button = *btn;
                event.controlId = buttonControlId(*btn);
                event.pressed = pressed;
                return event;
            }
        }
        return std::nullopt;
    }

    // 4. MCU relative encoder (CC 16) and jog wheel (CC 60) on channel 0.
    if (allowMcu && channel == 0 && kind == kStatusControlChange
        && (data1 == kCcEncoderTurn || data1 == kCcJogWheel))
    {
        const int magnitude = static_cast<int>(data2 & 0x3F);
        if (magnitude == 0)
        {
            return std::nullopt;
        }
        const bool ccw = (data2 & 0x40) != 0;
        XTouchOneDecodedEvent event;
        event.kind = (data1 == kCcEncoderTurn) ? XTouchOneDecodedEvent::Kind::EncoderTurn
                                               : XTouchOneDecodedEvent::Kind::JogTurn;
        event.controlId = (data1 == kCcEncoderTurn) ? QStringLiteral("encoder.turn")
                                                    : QStringLiteral("jog");
        event.relativeDelta = ccw ? -magnitude : magnitude;
        return event;
    }

    return std::nullopt;
}

QByteArray encodeLed(XTouchOneButton button, bool on)
{
    return encodeLed(button, on ? XTouchOneLedState::On : XTouchOneLedState::Off);
}

QByteArray encodeLed(XTouchOneButton button, XTouchOneLedState state)
{
    const auto info = buttonInfo(button);
    if (!info.has_value() || !info->hasLed)
    {
        return {};
    }
    return make3ByteMessage(kStatusNoteOn, info->note, static_cast<uint8_t>(state));
}

QByteArray encodeLedMidi(XTouchOneButton button, XTouchOneLedState state, bool ccMode)
{
    const auto addr = midiAddressForButton(button);
    if (!addr.has_value())
    {
        return {};
    }
    const uint8_t vel = (state == XTouchOneLedState::On)
        ? uint8_t{127}
        : (state == XTouchOneLedState::Flash ? uint8_t{64} : uint8_t{0});
    return make3ByteMessage(ccMode ? kStatusControlChange : kStatusNoteOn, *addr, vel);
}

QByteArray encodeEncoderRing(uint8_t position, XTouchOneRingMode mode, bool centerLed)
{
    const uint8_t clampedPos = std::min<uint8_t>(position, kMaxEncoderRingPos);
    const auto modeBits = static_cast<uint8_t>((static_cast<uint8_t>(mode) & 0x03) << 4);
    const auto centerBit = static_cast<uint8_t>(centerLed ? 0x40 : 0x00);
    const auto value = static_cast<uint8_t>(centerBit | modeBits | clampedPos);
    return make3ByteMessage(kStatusControlChange, kCcEncoderRing, value);
}

QByteArray encodeEncoderRingMidi(uint8_t position)
{
    const uint8_t clampedPos = std::min<uint8_t>(position, kMaxEncoderRingPos);
    const auto val7 = static_cast<uint8_t>(std::lround(
        static_cast<double>(clampedPos) * 127.0 / static_cast<double>(kMaxEncoderRingPos)));
    return make3ByteMessage(kStatusControlChange, kCcMidiEncoder, val7);
}

QByteArray encodeSevenSegDigit(int digitIndex, char ch, bool dot)
{
    if (digitIndex < 0 || digitIndex >= kSevenSegDigitCount)
    {
        return {};
    }
    const auto cc = static_cast<uint8_t>(kCcSevenSegLast - digitIndex);
    const auto encoded = static_cast<uint8_t>(encodeMcuSevenSegChar(ch) | (dot ? 0x40 : 0x00));
    return make3ByteMessage(kStatusControlChange, cc, encoded);
}

std::vector<QByteArray> encodeSevenSeg(const QString& text)
{
    std::array<char, kSevenSegDigitCount> chars;
    chars.fill(' ');
    std::array<bool, kSevenSegDigitCount> dots;
    dots.fill(false);

    int cursor = 0;
    const QByteArray latin1 = text.toLatin1();
    for (int i = 0; i < latin1.size(); ++i)
    {
        const char ch = latin1[i];
        if (ch == '.' && cursor > 0 && !dots[static_cast<std::size_t>(cursor - 1)])
        {
            dots[static_cast<std::size_t>(cursor - 1)] = true;
            continue;
        }
        if (cursor >= kSevenSegDigitCount)
        {
            break;
        }
        chars[static_cast<std::size_t>(cursor)] = ch;
        ++cursor;
    }

    std::vector<QByteArray> messages;
    messages.reserve(kSevenSegDigitCount);
    for (int i = 0; i < kSevenSegDigitCount; ++i)
    {
        messages.push_back(encodeSevenSegDigit(
            i,
            chars[static_cast<std::size_t>(i)],
            dots[static_cast<std::size_t>(i)]));
    }
    return messages;
}

QByteArray encodeScribbleLine(bool bottomLine, const QString& text)
{
    // Mackie Control Universal LCD SysEx: F0 00 00 66 14 12 <offset> <7 ASCII bytes> F7
    QByteArray sysex;
    sysex.reserve(15);
    sysex.append(static_cast<char>(0xF0));
    sysex.append(static_cast<char>(0x00));
    sysex.append(static_cast<char>(0x00));
    sysex.append(static_cast<char>(0x66));
    sysex.append(static_cast<char>(0x14));
    sysex.append(static_cast<char>(0x12));
    sysex.append(static_cast<char>(bottomLine ? kLcdBottomOffset : kLcdTopOffset));
    sysex.append(padAsciiLine(text, kLcdLineLength));
    sysex.append(static_cast<char>(0xF7));
    return sysex;
}

QByteArray encodeScribbleColor(uint8_t colorIndex)
{
    // Behringer X-Touch MC LCD backlight color SysEx: F0 00 00 66 14 72 <c0..c7> F7
    const auto clampedColor = static_cast<uint8_t>(colorIndex & 0x07);
    QByteArray sysex;
    sysex.reserve(15);
    sysex.append(static_cast<char>(0xF0));
    sysex.append(static_cast<char>(0x00));
    sysex.append(static_cast<char>(0x00));
    sysex.append(static_cast<char>(0x66));
    sysex.append(static_cast<char>(0x14));
    sysex.append(static_cast<char>(0x72));
    sysex.append(static_cast<char>(clampedColor));
    for (int i = 1; i < 8; ++i)
    {
        sysex.append(static_cast<char>(0x00));
    }
    sysex.append(static_cast<char>(0xF7));
    return sysex;
}

std::vector<QByteArray> encodeScribbleStrip(
    const QString& topLine,
    const QString& bottomLine,
    uint8_t colorIndex)
{
    return {
        encodeScribbleLine(false, topLine),
        encodeScribbleLine(true, bottomLine),
        encodeScribbleColor(colorIndex),
    };
}

QByteArray encodeMeter(uint8_t level0to8, bool clip)
{
    // Mackie Control Channel Pressure meter: [0xD0, (channel << 4) | value]
    // Channel 0, value 0..12 (0x0..0xC), or 0x0E for overload/clip.
    uint8_t nibble = 0;
    if (clip)
    {
        nibble = 0x0E;
    }
    else
    {
        const uint8_t clamped = std::min<uint8_t>(level0to8, kMaxMeterLevel);
        nibble = static_cast<uint8_t>((clamped * 12) / kMaxMeterLevel);
    }

    QByteArray out(2, Qt::Uninitialized);
    out[0] = static_cast<char>(kStatusChannelPressure);
    out[1] = static_cast<char>(nibble & 0x7F);
    return out;
}

QByteArray encodeMeterMidi(uint8_t level0to8, bool clip)
{
    const uint8_t val7 = clip
        ? uint8_t{127}
        : static_cast<uint8_t>(std::lround(
              static_cast<double>(std::min<uint8_t>(level0to8, kMaxMeterLevel)) * 127.0
              / static_cast<double>(kMaxMeterLevel)));
    return make3ByteMessage(kStatusControlChange, kCcMidiMeter, val7);
}

QByteArray encodeMotorFaderRaw(uint16_t raw14Bit)
{
    const uint16_t clamped = std::min<uint16_t>(raw14Bit, kFaderMax14Bit);
    const auto lsb = static_cast<uint8_t>(clamped & 0x7F);
    const auto msb = static_cast<uint8_t>((clamped >> 7) & 0x7F);
    return make3ByteMessage(kStatusPitchBend, lsb, msb);
}

QByteArray encodeMotorFader(double normalized01)
{
    if (!std::isfinite(normalized01))
    {
        return {};
    }
    const double clamped = std::clamp(normalized01, 0.0, 1.0);
    const auto raw = static_cast<uint16_t>(
        std::lround(clamped * static_cast<double>(kFaderMax14Bit)));
    return encodeMotorFaderRaw(raw);
}

QByteArray encodeMotorFaderMidi(double normalized01)
{
    if (!std::isfinite(normalized01))
    {
        return {};
    }
    const double clamped = std::clamp(normalized01, 0.0, 1.0);
    const auto val7 = static_cast<uint8_t>(std::lround(clamped * 127.0));
    return make3ByteMessage(kStatusControlChange, kCcMidiFader, val7);
}

QByteArray encodeEncoderDelta(int delta)
{
    if (delta == 0)
    {
        return {};
    }
    const int absSteps = std::clamp(std::abs(delta), 1, 63);
    const auto value = static_cast<uint8_t>(delta < 0 ? (0x40 | absSteps) : absSteps);
    return make3ByteMessage(kStatusControlChange, kCcEncoderTurn, value);
}

QByteArray encodeJogDelta(int delta)
{
    if (delta == 0)
    {
        return {};
    }
    const int absSteps = std::clamp(std::abs(delta), 1, 63);
    const auto value = static_cast<uint8_t>(delta < 0 ? (0x40 | absSteps) : absSteps);
    return make3ByteMessage(kStatusControlChange, kCcJogWheel, value);
}

QByteArray encodeFaderTouch(bool touched)
{
    return make3ByteMessage(kStatusNoteOn, kNoteFaderTouch, touched ? 0x7F : 0x00);
}

QByteArray encodeButtonInput(XTouchOneButton button, bool pressed)
{
    const auto info = buttonInfo(button);
    if (!info.has_value())
    {
        return {};
    }
    return make3ByteMessage(kStatusNoteOn, info->note, pressed ? 0x7F : 0x00);
}

bool isMotorMessage(const QByteArray& bytes, XTouchOneProtocolMode mode) noexcept
{
    if (bytes.size() != 3)
    {
        return false;
    }
    const auto status = static_cast<uint8_t>(bytes[0]);
    const auto data1 = static_cast<uint8_t>(bytes[1]);
    const auto data2 = static_cast<uint8_t>(bytes[2]);
    if (data1 >= 0x80 || data2 >= 0x80)
    {
        return false;
    }
    const uint8_t kind = status & 0xF0;
    if (kind == kStatusPitchBend)
    {
        return true;
    }
    if (mode != XTouchOneProtocolMode::Mcu
        && kind == kStatusControlChange
        && data1 == kCcMidiFader)
    {
        return true;
    }
    return false;
}

astro::midi::DeviceMatchRule matchRule()
{
    astro::midi::DeviceMatchRule rule;
    rule.nameSubstrings = {QStringLiteral("X-Touch One"), QStringLiteral("X-TOUCH ONE")};
    rule.excludeSubstrings = {
        QStringLiteral("X-Touch Compact"),
        QStringLiteral("X-Touch Mini"),
        QStringLiteral("X-Touch Extender"),
        QStringLiteral("FaderPort"),
        QStringLiteral("BCR2000"),
        QStringLiteral("Command8"),
    };
    rule.excludeVirtual = true;
    rule.requireHardware = true;
    rule.excludeOffline = true;
    return rule;
}

} // namespace astro::devices::xtouch_one
