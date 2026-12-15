#include "AstroController/Devices/FaderPort/FaderPortProtocol.h"

#include <algorithm>
#include <cmath>

namespace astro::devices::faderport
{

namespace
{

uint8_t clamp7Bit(uint8_t value) noexcept
{
    return value > 127 ? 127 : value;
}

QByteArray make3ByteMessage(uint8_t status, uint8_t data1, uint8_t data2)
{
    QByteArray out(3, Qt::Uninitialized);
    out[0] = static_cast<char>(status);
    out[1] = static_cast<char>(data1 & 0x7F);
    out[2] = static_cast<char>(data2 & 0x7F);
    return out;
}

} // namespace

QString buttonControlId(FaderPortButton button)
{
    return QStringLiteral("button.%1").arg(static_cast<unsigned int>(button));
}

const std::vector<FaderPortButtonInfo>& buttonCatalog()
{
    static const std::vector<FaderPortButtonInfo> kCatalog = {
        {FaderPortButton::Arm, buttonControlId(FaderPortButton::Arm), QStringLiteral("Arm"), 0x00, true, false},
        {FaderPortButton::Bypass, buttonControlId(FaderPortButton::Bypass), QStringLiteral("Bypass"), 0x03, true, true},
        {FaderPortButton::Link, buttonControlId(FaderPortButton::Link), QStringLiteral("Link"), 0x05, true, true},
        {FaderPortButton::Solo, buttonControlId(FaderPortButton::Solo), QStringLiteral("Solo"), 0x08, true, false},
        {FaderPortButton::Mute, buttonControlId(FaderPortButton::Mute), QStringLiteral("Mute"), 0x10, true, false},
        {FaderPortButton::EncoderPush, buttonControlId(FaderPortButton::EncoderPush), QStringLiteral("Push"), 0x20, false, false},
        {FaderPortButton::Pan, buttonControlId(FaderPortButton::Pan), QStringLiteral("Pan"), 0x2A, true, true},
        {FaderPortButton::Prev, buttonControlId(FaderPortButton::Prev), QStringLiteral("Prev"), 0x2E, true, false},
        {FaderPortButton::Next, buttonControlId(FaderPortButton::Next), QStringLiteral("Next"), 0x2F, true, false},
        {FaderPortButton::Channel, buttonControlId(FaderPortButton::Channel), QStringLiteral("Channel"), 0x36, true, true},
        {FaderPortButton::Scroll, buttonControlId(FaderPortButton::Scroll), QStringLiteral("Scroll"), 0x38, true, true},
        {FaderPortButton::Master, buttonControlId(FaderPortButton::Master), QStringLiteral("Master"), 0x3A, true, false},
        {FaderPortButton::Click, buttonControlId(FaderPortButton::Click), QStringLiteral("Click"), 0x3B, true, false},
        {FaderPortButton::Section, buttonControlId(FaderPortButton::Section), QStringLiteral("Section"), 0x3C, true, false},
        {FaderPortButton::Marker, buttonControlId(FaderPortButton::Marker), QStringLiteral("Marker"), 0x3D, true, false},
        {FaderPortButton::Shift, buttonControlId(FaderPortButton::Shift), QStringLiteral("SHIFT"), 0x46, true, false},
        {FaderPortButton::Read, buttonControlId(FaderPortButton::Read), QStringLiteral("Read"), 0x4A, true, true},
        {FaderPortButton::Write, buttonControlId(FaderPortButton::Write), QStringLiteral("Write"), 0x4B, true, true},
        {FaderPortButton::Touch, buttonControlId(FaderPortButton::Touch), QStringLiteral("Touch"), 0x4D, true, true},
        {FaderPortButton::Loop, buttonControlId(FaderPortButton::Loop), QStringLiteral("Loop"), 0x56, true, false},
        {FaderPortButton::Rewind, buttonControlId(FaderPortButton::Rewind), QStringLiteral("Rew"), 0x5B, true, false},
        {FaderPortButton::FastForward, buttonControlId(FaderPortButton::FastForward), QStringLiteral("Fwd"), 0x5C, true, false},
        {FaderPortButton::Stop, buttonControlId(FaderPortButton::Stop), QStringLiteral("Stop"), 0x5D, true, false},
        {FaderPortButton::Play, buttonControlId(FaderPortButton::Play), QStringLiteral("Play"), 0x5E, true, false},
        {FaderPortButton::Record, buttonControlId(FaderPortButton::Record), QStringLiteral("Rec"), 0x5F, true, false},
    };
    return kCatalog;
}

std::optional<FaderPortButtonInfo> buttonInfo(FaderPortButton button)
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

std::optional<FaderPortButton> buttonFromNote(uint8_t note)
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

std::optional<FaderPortButton> buttonFromId(const QString& id)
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

std::optional<FaderPortDecodedEvent> decodeMIDI(const QByteArray& bytes)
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

    // Native / MCU inputs arrive on MIDI channel 0.
    if ((status & 0x0F) != 0)
    {
        return std::nullopt;
    }

    const uint8_t kind = status & 0xF0;

    if (kind == kStatusPitchBend)
    {
        FaderPortDecodedEvent event;
        event.kind = FaderPortDecodedEvent::Kind::FaderMove;
        event.controlId = QStringLiteral("fader");
        event.raw14Bit = decodePitchBend(data1, data2);
        event.normalizedValue = static_cast<double>(event.raw14Bit) / static_cast<double>(kFaderMax14Bit);
        return event;
    }

    if (kind == kStatusNoteOn || kind == kStatusNoteOff)
    {
        const bool pressed = (kind == kStatusNoteOn) && (data2 > 0);
        if (data1 == kNoteFaderTouch)
        {
            FaderPortDecodedEvent event;
            event.kind = FaderPortDecodedEvent::Kind::FaderTouch;
            event.controlId = QStringLiteral("fader.touch");
            event.pressed = pressed;
            return event;
        }
        if (data1 == kNoteFootSwitch)
        {
            FaderPortDecodedEvent event;
            event.kind = FaderPortDecodedEvent::Kind::FootSwitch;
            event.controlId = QStringLiteral("foot-switch");
            event.pressed = pressed;
            return event;
        }
        if (const auto btn = buttonFromNote(data1); btn.has_value())
        {
            FaderPortDecodedEvent event;
            event.kind = FaderPortDecodedEvent::Kind::Button;
            event.button = *btn;
            event.controlId = buttonControlId(*btn);
            event.pressed = pressed;
            return event;
        }
        return std::nullopt;
    }

    if (kind == kStatusControlChange
        && (data1 == kCcEncoderPrimary || data1 == kCcEncoderAlternate))
    {
        const int magnitude = static_cast<int>(data2 & 0x3F);
        if (magnitude == 0)
        {
            return std::nullopt;
        }
        const bool ccw = (data2 & 0x40) != 0;
        FaderPortDecodedEvent event;
        event.kind = FaderPortDecodedEvent::Kind::EncoderTurn;
        event.controlId = QStringLiteral("encoder.turn");
        event.relativeDelta = ccw ? -magnitude : magnitude;
        return event;
    }

    return std::nullopt;
}

QByteArray encodeLed(FaderPortButton button, bool on)
{
    return encodeLed(button, on ? FaderPortLedState::On : FaderPortLedState::Off);
}

QByteArray encodeLed(FaderPortButton button, FaderPortLedState state)
{
    const auto info = buttonInfo(button);
    if (!info.has_value() || !info->hasLed)
    {
        return {};
    }
    return make3ByteMessage(kStatusNoteOn, info->note, static_cast<uint8_t>(state));
}

std::vector<QByteArray> encodeRgbLed(FaderPortButton button, uint8_t r, uint8_t g, uint8_t b)
{
    const auto info = buttonInfo(button);
    if (!info.has_value() || !info->hasRgbLed)
    {
        return {};
    }
    return {
        make3ByteMessage(kStatusRedLed, info->note, clamp7Bit(r)),
        make3ByteMessage(kStatusGreenLed, info->note, clamp7Bit(g)),
        make3ByteMessage(kStatusBlueLed, info->note, clamp7Bit(b)),
    };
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

QByteArray encodeEncoderDelta(int delta)
{
    if (delta == 0)
    {
        return {};
    }
    const int absSteps = std::clamp(std::abs(delta), 1, 63);
    const auto value = static_cast<uint8_t>(delta < 0 ? (0x40 | absSteps) : absSteps);
    return make3ByteMessage(kStatusControlChange, kCcEncoderPrimary, value);
}

QByteArray encodeFaderTouch(bool touched)
{
    return make3ByteMessage(kStatusNoteOn, kNoteFaderTouch, touched ? 0x7F : 0x00);
}

QByteArray encodeButtonInput(FaderPortButton button, bool pressed)
{
    const auto info = buttonInfo(button);
    if (!info.has_value())
    {
        return {};
    }
    return make3ByteMessage(kStatusNoteOn, info->note, pressed ? 0x7F : 0x00);
}

bool isMotorMessage(const QByteArray& bytes) noexcept
{
    if (bytes.size() != 3)
    {
        return false;
    }
    const auto status = static_cast<uint8_t>(bytes[0]);
    const auto data1 = static_cast<uint8_t>(bytes[1]);
    const auto data2 = static_cast<uint8_t>(bytes[2]);
    return status == kStatusPitchBend && data1 < 0x80 && data2 < 0x80;
}

astro::midi::DeviceMatchRule matchRule()
{
    astro::midi::DeviceMatchRule rule;
    rule.nameSubstrings = {QStringLiteral("PreSonus FP2"), QStringLiteral("FaderPort")};
    rule.excludeSubstrings = {
        QStringLiteral("FaderPort 8"),
        QStringLiteral("FaderPort 16"),
        QStringLiteral("X-Touch"),
        QStringLiteral("BCR2000"),
        QStringLiteral("Command8"),
    };
    rule.excludeVirtual = true;
    rule.requireHardware = true;
    rule.excludeOffline = true;
    return rule;
}

} // namespace astro::devices::faderport
