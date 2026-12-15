#include "AstroController/Devices/XTouchCompact/XTouchCompactProtocol.h"

#include <algorithm>
#include <cmath>

namespace astro::devices::xtouch_compact
{

namespace
{

std::optional<DecodedInput> decodeControlChangeOnLayer(
    uint8_t controller,
    uint8_t value,
    Layer layer)
{
    const uint8_t faderBase = (layer == Layer::LayerA) ? kLayerAFaderCCBase : kLayerBFaderCCBase;
    const uint8_t touchBase =
        (layer == Layer::LayerA) ? kLayerAFaderTouchCCBase : kLayerBFaderTouchCCBase;
    const uint8_t encoderBase =
        (layer == Layer::LayerA) ? kLayerAEncoderCCBase : kLayerBEncoderCCBase;
    const uint8_t expressionCC =
        (layer == Layer::LayerA) ? kLayerAExpressionCC : kLayerBExpressionCC;
    const uint8_t footswitchCC =
        (layer == Layer::LayerA) ? kLayerAFootswitchCC : kLayerBFootswitchCC;

    if (controller >= faderBase && controller <= static_cast<uint8_t>(faderBase + kFaderCount - 1))
    {
        return DecodedInput{
            ControlKind::Fader,
            static_cast<int>(controller - faderBase) + 1,
            layer,
            value,
            std::nullopt};
    }

    if (controller >= touchBase && controller <= static_cast<uint8_t>(touchBase + kFaderCount - 1))
    {
        return DecodedInput{
            ControlKind::FaderTouch,
            static_cast<int>(controller - touchBase) + 1,
            layer,
            value,
            value > 0U};
    }

    if (controller >= encoderBase
        && controller <= static_cast<uint8_t>(encoderBase + kEncoderCount - 1))
    {
        return DecodedInput{
            ControlKind::Encoder,
            static_cast<int>(controller - encoderBase) + 1,
            layer,
            value,
            std::nullopt};
    }

    if (controller == expressionCC)
    {
        return DecodedInput{ControlKind::Expression, 1, layer, value, std::nullopt};
    }

    if (controller == footswitchCC)
    {
        return DecodedInput{ControlKind::Footswitch, 1, layer, value, value > 0U};
    }

    return std::nullopt;
}

std::optional<DecodedInput> decodeNoteOnLayer(
    uint8_t note,
    uint8_t velocity,
    bool pressed,
    Layer layer)
{
    const uint8_t pushBase =
        (layer == Layer::LayerA) ? kLayerAEncoderPushNoteBase : kLayerBEncoderPushNoteBase;
    const uint8_t buttonBase =
        (layer == Layer::LayerA) ? kLayerAButtonNoteBase : kLayerBButtonNoteBase;

    if (note >= pushBase && note <= static_cast<uint8_t>(pushBase + kEncoderCount - 1))
    {
        return DecodedInput{
            ControlKind::EncoderPush,
            static_cast<int>(note - pushBase) + 1,
            layer,
            velocity,
            pressed};
    }

    if (note >= buttonBase && note <= static_cast<uint8_t>(buttonBase + kButtonCount - 1))
    {
        return DecodedInput{
            ControlKind::Button,
            static_cast<int>(note - buttonBase) + 1,
            layer,
            velocity,
            pressed};
    }

    return std::nullopt;
}

} // namespace

QString layerToString(Layer layer)
{
    switch (layer)
    {
    case Layer::Unknown:
        return QStringLiteral("unknown");
    case Layer::LayerA:
        return QStringLiteral("a");
    case Layer::LayerB:
        return QStringLiteral("b");
    }
    return QStringLiteral("unknown");
}

QString buttonLightProtocolToString(ButtonLightProtocol protocol)
{
    switch (protocol)
    {
    case ButtonLightProtocol::Manual:
        return QStringLiteral("manual");
    case ButtonLightProtocol::Observed114:
        return QStringLiteral("observed114");
    }
    return QStringLiteral("manual");
}

uint8_t buttonLightVelocity(ButtonLight light, ButtonLightProtocol protocol) noexcept
{
    switch (light)
    {
    case ButtonLight::Off:
        return 0U;
    case ButtonLight::On:
        return (protocol == ButtonLightProtocol::Manual) ? 1U : 2U;
    case ButtonLight::Blink:
        return (protocol == ButtonLightProtocol::Manual) ? 2U : 3U;
    }
    return 0U;
}

std::optional<ButtonLight> buttonLightFromVelocity(
    uint8_t velocity,
    ButtonLightProtocol protocol) noexcept
{
    if (velocity == 0U)
    {
        return ButtonLight::Off;
    }
    if (protocol == ButtonLightProtocol::Manual)
    {
        if (velocity == 1U)
        {
            return ButtonLight::On;
        }
        if (velocity == 2U)
        {
            return ButtonLight::Blink;
        }
        return std::nullopt;
    }
    if (velocity == 2U)
    {
        return ButtonLight::On;
    }
    if (velocity == 3U)
    {
        return ButtonLight::Blink;
    }
    return std::nullopt;
}

RingDisplay RingDisplay::off() noexcept
{
    return RingDisplay{Mode::Off, 1};
}

RingDisplay RingDisplay::position(int segment) noexcept
{
    return RingDisplay{Mode::Position, segment};
}

RingDisplay RingDisplay::blinkingPosition(int segment) noexcept
{
    return RingDisplay{Mode::BlinkingPosition, segment};
}

RingDisplay RingDisplay::allOn() noexcept
{
    return RingDisplay{Mode::AllOn, 1};
}

RingDisplay RingDisplay::allBlinking() noexcept
{
    return RingDisplay{Mode::AllBlinking, 1};
}

std::optional<uint8_t> RingDisplay::encodedValue() const noexcept
{
    switch (mode)
    {
    case Mode::Off:
        return static_cast<uint8_t>(0U);
    case Mode::Position:
        if (segment < 1 || segment > kRingSegmentCount)
        {
            return std::nullopt;
        }
        return static_cast<uint8_t>(segment);
    case Mode::BlinkingPosition:
        if (segment < 1 || segment > kRingSegmentCount)
        {
            return std::nullopt;
        }
        return static_cast<uint8_t>(segment + kRingSegmentCount);
    case Mode::AllOn:
        return static_cast<uint8_t>(27U);
    case Mode::AllBlinking:
        return static_cast<uint8_t>(28U);
    }
    return std::nullopt;
}

std::optional<RingDisplay> RingDisplay::fromEncodedValue(uint8_t value) noexcept
{
    if (value == 0U)
    {
        return off();
    }
    if (value >= 1U && value <= 13U)
    {
        return position(static_cast<int>(value));
    }
    if (value >= 14U && value <= 26U)
    {
        return blinkingPosition(static_cast<int>(value - 13U));
    }
    if (value == 27U)
    {
        return allOn();
    }
    if (value == 28U)
    {
        return allBlinking();
    }
    return std::nullopt;
}

int RingDisplay::ringSegmentForValue(uint8_t value) noexcept
{
    const int clamped = std::min<int>(static_cast<int>(value), 127);
    return 1 + (clamped * 12 + 63) / 127;
}

QString DecodedInput::controlId() const
{
    const QString prefix = layerToString(layer);
    switch (kind)
    {
    case ControlKind::Fader:
        return QStringLiteral("%1.fader.%2").arg(prefix).arg(index);
    case ControlKind::FaderTouch:
        return QStringLiteral("%1.touch.%2").arg(prefix).arg(index);
    case ControlKind::Encoder:
        return QStringLiteral("%1.encoder.%2").arg(prefix).arg(index);
    case ControlKind::EncoderPush:
        return QStringLiteral("%1.push.%2").arg(prefix).arg(index);
    case ControlKind::Button:
        return QStringLiteral("%1.button.%2").arg(prefix).arg(index);
    case ControlKind::Expression:
        return QStringLiteral("%1.expression.1").arg(prefix);
    case ControlKind::Footswitch:
        return QStringLiteral("%1.footswitch.1").arg(prefix);
    }
    return QString();
}

QString DecodedInput::neutralElementId() const
{
    switch (kind)
    {
    case ControlKind::Fader:
        return QStringLiteral("fader.position.%1").arg(index);
    case ControlKind::FaderTouch:
        return QStringLiteral("fader.touch.%1").arg(index);
    case ControlKind::Encoder:
        return QStringLiteral("encoder.rotate.%1").arg(index);
    case ControlKind::EncoderPush:
        return QStringLiteral("encoder.press.%1").arg(index);
    case ControlKind::Button:
        return QStringLiteral("button.press.%1").arg(index);
    case ControlKind::Expression:
        return QStringLiteral("pedal.expression.position");
    case ControlKind::Footswitch:
        return QStringLiteral("pedal.footswitch.press");
    }
    return QString();
}

std::optional<DecodedInput> decodeMIDI(const QByteArray& midiBytes, uint8_t transmitChannel)
{
    if (transmitChannel >= 16U || midiBytes.size() != 3)
    {
        return std::nullopt;
    }

    const auto status = static_cast<uint8_t>(midiBytes[0]);
    const auto data1 = static_cast<uint8_t>(midiBytes[1]);
    const auto data2 = static_cast<uint8_t>(midiBytes[2]);

    if ((status & 0x80U) == 0U || data1 >= 128U || data2 >= 128U)
    {
        return std::nullopt;
    }

    const auto statusType = static_cast<uint8_t>(status & 0xF0U);
    const auto channel = static_cast<uint8_t>(status & 0x0FU);
    if (channel != transmitChannel)
    {
        return std::nullopt;
    }

    if (statusType == 0xB0U)
    {
        if (auto decoded = decodeControlChangeOnLayer(data1, data2, Layer::LayerA))
        {
            return decoded;
        }
        return decodeControlChangeOnLayer(data1, data2, Layer::LayerB);
    }

    if (statusType == 0x90U || statusType == 0x80U)
    {
        const bool pressed = (statusType == 0x90U) && (data2 > 0U);
        if (auto decoded = decodeNoteOnLayer(data1, data2, pressed, Layer::LayerA))
        {
            return decoded;
        }
        return decodeNoteOnLayer(data1, data2, pressed, Layer::LayerB);
    }

    return std::nullopt;
}

std::optional<DecodedInput> decodeMCObservationMIDI(const QByteArray& midiBytes)
{
    if (midiBytes.size() != 3)
    {
        return std::nullopt;
    }

    const auto status = static_cast<uint8_t>(midiBytes[0]);
    const auto data1 = static_cast<uint8_t>(midiBytes[1]);
    const auto data2 = static_cast<uint8_t>(midiBytes[2]);
    if ((status & 0x80U) == 0U || data1 >= 128U || data2 >= 128U)
    {
        return std::nullopt;
    }

    const auto statusType = static_cast<uint8_t>(status & 0xF0U);
    const auto channel = static_cast<uint8_t>(status & 0x0FU);

    // MC Mode motorized faders 1..9 transmit 14-bit Pitch Bend on channels 0..8 (0xE0..0xE8).
    if (statusType == 0xE0U && channel < static_cast<uint8_t>(kFaderCount))
    {
        const uint16_t raw14 =
            static_cast<uint16_t>((data1 & 0x7FU) | (static_cast<uint16_t>(data2 & 0x7FU) << 7));
        const auto val7 = static_cast<uint8_t>(std::clamp<long>(
            std::lround(static_cast<double>(raw14) * 127.0 / 16383.0), 0L, 127L));
        return DecodedInput{
            ControlKind::Fader,
            static_cast<int>(channel) + 1,
            Layer::Unknown,
            val7,
            std::nullopt};
    }

    // MC Mode fader touches 1..9 transmit Note On/Off 0x68..0x70 on channel 0.
    if ((statusType == 0x90U || statusType == 0x80U) && channel == 0U && data1 >= 0x68U
        && data1 <= static_cast<uint8_t>(0x68U + kFaderCount - 1))
    {
        const bool pressed = (statusType == 0x90U) && (data2 > 0U);
        return DecodedInput{
            ControlKind::FaderTouch,
            static_cast<int>(data1 - 0x68U) + 1,
            Layer::Unknown,
            pressed ? static_cast<uint8_t>(127U) : static_cast<uint8_t>(0U),
            pressed};
    }

    return std::nullopt;
}

QByteArray encodeButtonLed(
    int buttonIndex,
    ButtonLight light,
    uint8_t receiveChannel,
    ButtonLightProtocol protocol)
{
    if (buttonIndex < 1 || buttonIndex > kButtonCount || receiveChannel >= 16U)
    {
        return {};
    }

    QByteArray out(3, '\0');
    out[0] = static_cast<char>(0x90U | (receiveChannel & 0x0FU));
    out[1] = static_cast<char>(kRxButtonLedNoteBase + static_cast<uint8_t>(buttonIndex - 1));
    out[2] = static_cast<char>(buttonLightVelocity(light, protocol));
    return out;
}

QByteArray encodeEncoderRing(int encoderIndex, const RingDisplay& display, uint8_t receiveChannel)
{
    const auto encoded = display.encodedValue();
    if (!encoded.has_value())
    {
        return {};
    }
    return encodeEncoderRingValue(encoderIndex, *encoded, receiveChannel);
}

QByteArray encodeEncoderRingValue(
    int encoderIndex,
    uint8_t rawDisplayValue,
    uint8_t receiveChannel)
{
    if (encoderIndex < 1 || encoderIndex > kEncoderCount || rawDisplayValue > 28U
        || receiveChannel >= 16U)
    {
        return {};
    }

    QByteArray out(3, '\0');
    out[0] = static_cast<char>(0xB0U | (receiveChannel & 0x0FU));
    out[1] = static_cast<char>(kRxEncoderRingValueCCBase + static_cast<uint8_t>(encoderIndex - 1));
    out[2] = static_cast<char>(rawDisplayValue);
    return out;
}

QByteArray encodeEncoderRingStyle(int encoderIndex, RingStyle style, uint8_t receiveChannel)
{
    if (encoderIndex < 1 || encoderIndex > kEncoderCount || receiveChannel >= 16U)
    {
        return {};
    }

    QByteArray out(3, '\0');
    out[0] = static_cast<char>(0xB0U | (receiveChannel & 0x0FU));
    out[1] = static_cast<char>(kRxEncoderRingStyleCCBase + static_cast<uint8_t>(encoderIndex - 1));
    out[2] = static_cast<char>(static_cast<uint8_t>(style));
    return out;
}

QByteArray encodeMotorFader(int faderIndex, uint8_t value, uint8_t receiveChannel)
{
    if (faderIndex < 1 || faderIndex > kFaderCount || value >= 128U || receiveChannel >= 16U)
    {
        return {};
    }

    QByteArray out(3, '\0');
    out[0] = static_cast<char>(0xB0U | (receiveChannel & 0x0FU));
    out[1] = static_cast<char>(kRxMotorFaderCCBase + static_cast<uint8_t>(faderIndex - 1));
    out[2] = static_cast<char>(value);
    return out;
}

QByteArray encodeLayerChange(Layer layer, uint8_t receiveChannel)
{
    if (layer == Layer::Unknown || receiveChannel >= 16U)
    {
        return {};
    }

    QByteArray out(2, '\0');
    out[0] = static_cast<char>(0xC0U | (receiveChannel & 0x0FU));
    out[1] = static_cast<char>(
        layer == Layer::LayerA ? kLayerAProgramChange : kLayerBProgramChange);
    return out;
}

bool isForbiddenRemoteMessage(const QByteArray& midiBytes) noexcept
{
    if (midiBytes.isEmpty())
    {
        return false;
    }

    const auto status = static_cast<uint8_t>(midiBytes[0]);
    if (status == 0xF0U)
    {
        return true;
    }

    const auto statusType = static_cast<uint8_t>(status & 0xF0U);

    // Decision D35: Program Change (layer recall moving all 9 motors) is strictly forbidden.
    if (statusType == 0xC0U)
    {
        return true;
    }

    // Pitch Bend (MCU motorized faders) is strictly forbidden.
    if (statusType == 0xE0U)
    {
        return true;
    }

    // Motorized fader CCs (CC 1..9) and MC/Standard mode switch (CC 127) are strictly forbidden.
    if (statusType == 0xB0U && midiBytes.size() >= 2)
    {
        const auto controller = static_cast<uint8_t>(midiBytes[1]);
        if ((controller >= kRxMotorFaderCCBase
             && controller <= static_cast<uint8_t>(kRxMotorFaderCCBase + kFaderCount - 1))
            || controller == kRxModeSwitchCC)
        {
            return true;
        }
    }

    return false;
}

astro::midi::DeviceMatchRule matchRule()
{
    astro::midi::DeviceMatchRule rule;
    rule.nameSubstrings = {QStringLiteral("X-TOUCH COMPACT")};
    rule.excludeSubstrings = {
        QStringLiteral("X-TOUCH ONE"),
        QStringLiteral("X-TOUCH MINI"),
        QStringLiteral("X-TOUCH EXTENDER"),
        QStringLiteral("BCR2000"),
        QStringLiteral("FADERPORT"),
        QStringLiteral("COMMAND8")};
    rule.excludeVirtual = true;
    rule.requireHardware = true;
    rule.excludeOffline = true;
    return rule;
}

} // namespace astro::devices::xtouch_compact
