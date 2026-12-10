#include "AstroController/ControlSurfaceKit/DeviceContracts.h"

#include <QJsonValue>

#include <cmath>
#include <limits>

namespace astro::kit
{

namespace
{

std::optional<qint64> readStrictInt64(const QJsonValue& value)
{
    if (!value.isDouble())
    {
        return std::nullopt;
    }
    const double number = value.toDouble();
    if (!std::isfinite(number) || std::trunc(number) != number)
    {
        return std::nullopt;
    }
    if (number < -9007199254740992.0 || number > 9007199254740992.0)
    {
        return std::nullopt;
    }
    return static_cast<qint64>(number);
}

std::optional<quint64> readStrictUInt64(const QJsonValue& value)
{
    const auto signedValue = readStrictInt64(value);
    if (!signedValue.has_value() || *signedValue < 0)
    {
        return std::nullopt;
    }
    return static_cast<quint64>(*signedValue);
}

} // namespace

QString deviceSourceToString(DeviceSource source)
{
    switch (source)
    {
    case DeviceSource::Simulation:
        return QStringLiteral("simulation");
    case DeviceSource::Hardware:
        return QStringLiteral("hardware");
    }
    return QStringLiteral("simulation");
}

std::optional<DeviceSource> deviceSourceFromString(QStringView text)
{
    if (text == u"simulation")
    {
        return DeviceSource::Simulation;
    }
    if (text == u"hardware")
    {
        return DeviceSource::Hardware;
    }
    return std::nullopt;
}

QString inputKindToString(InputKind kind)
{
    switch (kind)
    {
    case InputKind::Button:
        return QStringLiteral("button");
    case InputKind::Encoder:
        return QStringLiteral("encoder");
    case InputKind::Fader:
        return QStringLiteral("fader");
    case InputKind::Touch:
        return QStringLiteral("touch");
    case InputKind::Jog:
        return QStringLiteral("jog");
    case InputKind::Switch:
        return QStringLiteral("switch");
    }
    return QStringLiteral("button");
}

std::optional<InputKind> inputKindFromString(QStringView text)
{
    if (text == u"button")
    {
        return InputKind::Button;
    }
    if (text == u"encoder")
    {
        return InputKind::Encoder;
    }
    if (text == u"fader")
    {
        return InputKind::Fader;
    }
    if (text == u"touch")
    {
        return InputKind::Touch;
    }
    if (text == u"jog")
    {
        return InputKind::Jog;
    }
    if (text == u"switch")
    {
        return InputKind::Switch;
    }
    return std::nullopt;
}

QString endpointTransportOriginToString(EndpointTransportOrigin origin)
{
    switch (origin)
    {
    case EndpointTransportOrigin::Unknown:
        return QStringLiteral("unknown");
    case EndpointTransportOrigin::PhysicalUsb:
        return QStringLiteral("physical_usb");
    case EndpointTransportOrigin::LocalVirtual:
        return QStringLiteral("local_virtual");
    case EndpointTransportOrigin::RemoteVirtual:
        return QStringLiteral("remote_virtual");
    }
    return QStringLiteral("unknown");
}

std::optional<EndpointTransportOrigin> endpointTransportOriginFromString(QStringView text)
{
    if (text == u"unknown")
    {
        return EndpointTransportOrigin::Unknown;
    }
    if (text == u"physical_usb" || text == u"physicalUSB")
    {
        return EndpointTransportOrigin::PhysicalUsb;
    }
    if (text == u"local_virtual" || text == u"localVirtual")
    {
        return EndpointTransportOrigin::LocalVirtual;
    }
    if (text == u"remote_virtual" || text == u"remoteVirtual")
    {
        return EndpointTransportOrigin::RemoteVirtual;
    }
    return std::nullopt;
}

QString effectDirectionToString(EffectDirection direction)
{
    switch (direction)
    {
    case EffectDirection::ToDevice:
        return QStringLiteral("to_device");
    case EffectDirection::FromDevice:
        return QStringLiteral("from_device");
    case EffectDirection::Internal:
        return QStringLiteral("internal");
    }
    return QStringLiteral("to_device");
}

std::optional<EffectDirection> effectDirectionFromString(QStringView text)
{
    if (text == u"to_device")
    {
        return EffectDirection::ToDevice;
    }
    if (text == u"from_device")
    {
        return EffectDirection::FromDevice;
    }
    if (text == u"internal")
    {
        return EffectDirection::Internal;
    }
    return std::nullopt;
}

QString deviceValueKindToString(DeviceValueKind kind)
{
    switch (kind)
    {
    case DeviceValueKind::None:
        return QStringLiteral("none");
    case DeviceValueKind::Normalized:
        return QStringLiteral("normalized");
    case DeviceValueKind::Raw:
        return QStringLiteral("raw");
    case DeviceValueKind::Boolean:
        return QStringLiteral("boolean");
    case DeviceValueKind::Delta:
        return QStringLiteral("delta");
    case DeviceValueKind::Text:
        return QStringLiteral("text");
    }
    return QStringLiteral("none");
}

std::optional<DeviceValueKind> deviceValueKindFromString(QStringView text)
{
    if (text == u"none")
    {
        return DeviceValueKind::None;
    }
    if (text == u"normalized")
    {
        return DeviceValueKind::Normalized;
    }
    if (text == u"raw")
    {
        return DeviceValueKind::Raw;
    }
    if (text == u"boolean")
    {
        return DeviceValueKind::Boolean;
    }
    if (text == u"delta")
    {
        return DeviceValueKind::Delta;
    }
    if (text == u"text")
    {
        return DeviceValueKind::Text;
    }
    return std::nullopt;
}

DeviceValue DeviceValue::none()
{
    return DeviceValue{};
}

DeviceValue DeviceValue::fromNormalized(double value)
{
    DeviceValue result;
    result.kind = DeviceValueKind::Normalized;
    result.numericValue = value;
    return result;
}

DeviceValue DeviceValue::fromRaw(qint64 value)
{
    DeviceValue result;
    result.kind = DeviceValueKind::Raw;
    result.rawValue = value;
    return result;
}

DeviceValue DeviceValue::fromBoolean(bool value)
{
    DeviceValue result;
    result.kind = DeviceValueKind::Boolean;
    result.boolValue = value;
    return result;
}

DeviceValue DeviceValue::fromDelta(double value)
{
    DeviceValue result;
    result.kind = DeviceValueKind::Delta;
    result.numericValue = value;
    return result;
}

DeviceValue DeviceValue::fromText(QString value)
{
    DeviceValue result;
    result.kind = DeviceValueKind::Text;
    result.textValue = std::move(value);
    return result;
}

bool DeviceValue::isNone() const noexcept
{
    return kind == DeviceValueKind::None;
}

bool DeviceValue::isFinite() const noexcept
{
    switch (kind)
    {
    case DeviceValueKind::Normalized:
    case DeviceValueKind::Delta:
        return std::isfinite(numericValue);
    case DeviceValueKind::None:
    case DeviceValueKind::Raw:
    case DeviceValueKind::Boolean:
    case DeviceValueKind::Text:
        return true;
    }
    return false;
}

std::optional<double> DeviceValue::asNormalized() const noexcept
{
    if (kind != DeviceValueKind::Normalized || !std::isfinite(numericValue))
    {
        return std::nullopt;
    }
    return numericValue;
}

std::optional<qint64> DeviceValue::asRaw() const noexcept
{
    if (kind != DeviceValueKind::Raw)
    {
        return std::nullopt;
    }
    return rawValue;
}

std::optional<bool> DeviceValue::asBoolean() const noexcept
{
    if (kind != DeviceValueKind::Boolean)
    {
        return std::nullopt;
    }
    return boolValue;
}

std::optional<double> DeviceValue::asDelta() const noexcept
{
    if (kind != DeviceValueKind::Delta || !std::isfinite(numericValue))
    {
        return std::nullopt;
    }
    return numericValue;
}

std::optional<QString> DeviceValue::asText() const
{
    if (kind != DeviceValueKind::Text)
    {
        return std::nullopt;
    }
    return textValue;
}

bool DeviceValue::operator==(const DeviceValue& other) const noexcept
{
    if (kind != other.kind)
    {
        return false;
    }
    switch (kind)
    {
    case DeviceValueKind::None:
        return true;
    case DeviceValueKind::Normalized:
    case DeviceValueKind::Delta:
        return numericValue == other.numericValue;
    case DeviceValueKind::Raw:
        return rawValue == other.rawValue;
    case DeviceValueKind::Boolean:
        return boolValue == other.boolValue;
    case DeviceValueKind::Text:
        return textValue == other.textValue;
    }
    return false;
}

QJsonObject DeviceValue::toJson() const
{
    QJsonObject object;
    object.insert(QStringLiteral("kind"), deviceValueKindToString(kind));
    switch (kind)
    {
    case DeviceValueKind::None:
        object.insert(QStringLiteral("value"), QJsonValue::Null);
        break;
    case DeviceValueKind::Normalized:
    case DeviceValueKind::Delta:
        if (std::isfinite(numericValue))
        {
            object.insert(QStringLiteral("value"), numericValue);
        }
        else
        {
            object.insert(QStringLiteral("value"), QJsonValue::Null);
        }
        break;
    case DeviceValueKind::Raw:
        object.insert(QStringLiteral("value"), static_cast<double>(rawValue));
        break;
    case DeviceValueKind::Boolean:
        object.insert(QStringLiteral("value"), boolValue);
        break;
    case DeviceValueKind::Text:
        object.insert(QStringLiteral("value"), textValue);
        break;
    }
    return object;
}

std::optional<DeviceValue> DeviceValue::fromJson(const QJsonObject& object)
{
    const QJsonValue kindValue = object.value(QStringLiteral("kind"));
    if (!kindValue.isString())
    {
        return std::nullopt;
    }
    const auto parsedKind = deviceValueKindFromString(kindValue.toString());
    if (!parsedKind.has_value())
    {
        return std::nullopt;
    }

    const QJsonValue payload = object.value(QStringLiteral("value"));
    switch (*parsedKind)
    {
    case DeviceValueKind::None:
        if (!payload.isNull() && !payload.isUndefined())
        {
            return std::nullopt;
        }
        return DeviceValue::none();
    case DeviceValueKind::Normalized:
    {
        if (!payload.isDouble())
        {
            return std::nullopt;
        }
        const double value = payload.toDouble();
        if (!std::isfinite(value))
        {
            return std::nullopt;
        }
        return DeviceValue::fromNormalized(value);
    }
    case DeviceValueKind::Delta:
    {
        if (!payload.isDouble())
        {
            return std::nullopt;
        }
        const double value = payload.toDouble();
        if (!std::isfinite(value))
        {
            return std::nullopt;
        }
        return DeviceValue::fromDelta(value);
    }
    case DeviceValueKind::Raw:
    {
        const auto parsedRaw = readStrictInt64(payload);
        if (!parsedRaw.has_value())
        {
            return std::nullopt;
        }
        return DeviceValue::fromRaw(*parsedRaw);
    }
    case DeviceValueKind::Boolean:
        if (!payload.isBool())
        {
            return std::nullopt;
        }
        return DeviceValue::fromBoolean(payload.toBool());
    case DeviceValueKind::Text:
        if (!payload.isString())
        {
            return std::nullopt;
        }
        return DeviceValue::fromText(payload.toString());
    }
    return std::nullopt;
}

bool EndpointProvenance::hasEndpointId() const noexcept
{
    return !endpointId.isEmpty();
}

bool EndpointProvenance::hasDeviceId() const noexcept
{
    return !deviceId.isEmpty();
}

bool EndpointProvenance::isKnown() const noexcept
{
    return hasEndpointId() || hasDeviceId() || transportOrigin != EndpointTransportOrigin::Unknown;
}

QJsonObject EndpointProvenance::toJson() const
{
    QJsonObject object;
    object.insert(QStringLiteral("endpointId"),
                  endpointId.isEmpty() ? QJsonValue(QJsonValue::Null) : QJsonValue(endpointId));
    object.insert(QStringLiteral("deviceId"),
                  deviceId.isEmpty() ? QJsonValue(QJsonValue::Null) : QJsonValue(deviceId));
    object.insert(QStringLiteral("connectionGeneration"),
                  static_cast<double>(connectionGeneration));
    object.insert(QStringLiteral("transportOrigin"),
                  endpointTransportOriginToString(transportOrigin));
    return object;
}

std::optional<EndpointProvenance> EndpointProvenance::fromJson(const QJsonObject& object)
{
    EndpointProvenance result;

    const QJsonValue endpointVal = object.value(QStringLiteral("endpointId"));
    if (endpointVal.isString())
    {
        const QString text = endpointVal.toString();
        if (text.isEmpty())
        {
            return std::nullopt;
        }
        result.endpointId = text;
    }
    else if (!endpointVal.isNull() && !endpointVal.isUndefined())
    {
        return std::nullopt;
    }

    const QJsonValue deviceVal = object.value(QStringLiteral("deviceId"));
    if (deviceVal.isString())
    {
        const QString text = deviceVal.toString();
        if (text.isEmpty())
        {
            return std::nullopt;
        }
        result.deviceId = text;
    }
    else if (!deviceVal.isNull() && !deviceVal.isUndefined())
    {
        return std::nullopt;
    }

    const QJsonValue genVal = object.value(QStringLiteral("connectionGeneration"));
    if (!genVal.isUndefined())
    {
        const auto parsedGen = readStrictUInt64(genVal);
        if (!parsedGen.has_value())
        {
            return std::nullopt;
        }
        result.connectionGeneration = *parsedGen;
    }

    const QJsonValue originVal = object.value(QStringLiteral("transportOrigin"));
    if (originVal.isString())
    {
        const auto parsedOrigin = endpointTransportOriginFromString(originVal.toString());
        if (!parsedOrigin.has_value())
        {
            return std::nullopt;
        }
        result.transportOrigin = *parsedOrigin;
    }
    else if (!originVal.isUndefined())
    {
        return std::nullopt;
    }

    return result;
}

bool DeviceContext::isValid() const noexcept
{
    return !id.isEmpty() && !generation.isEmpty();
}

QJsonObject DeviceContext::toJson() const
{
    QJsonObject object;
    object.insert(QStringLiteral("id"), id);
    object.insert(QStringLiteral("generation"), generation);
    object.insert(QStringLiteral("mappingRevision"), mappingRevision.isEmpty()
                                                         ? QJsonValue(QJsonValue::Null)
                                                         : QJsonValue(mappingRevision));
    return object;
}

std::optional<DeviceContext> DeviceContext::fromJson(const QJsonObject& object)
{
    const QJsonValue idVal = object.value(QStringLiteral("id"));
    const QJsonValue genVal = object.value(QStringLiteral("generation"));
    if (!idVal.isString() || !genVal.isString())
    {
        return std::nullopt;
    }

    DeviceContext context;
    context.id = idVal.toString();
    context.generation = genVal.toString();
    if (!context.isValid())
    {
        return std::nullopt;
    }

    const QJsonValue revVal = object.value(QStringLiteral("mappingRevision"));
    if (revVal.isString())
    {
        const QString text = revVal.toString();
        if (text.isEmpty())
        {
            return std::nullopt;
        }
        context.mappingRevision = text;
    }
    else if (!revVal.isNull() && !revVal.isUndefined())
    {
        return std::nullopt;
    }

    return context;
}

bool DeviceInputEvent::isValid() const noexcept
{
    return !deviceId.isEmpty() && !controlId.isEmpty() && value.isFinite();
}

bool DeviceInputEvent::isHardware() const noexcept
{
    return source == DeviceSource::Hardware;
}

bool DeviceInputEvent::isSimulation() const noexcept
{
    return source == DeviceSource::Simulation;
}

QJsonObject DeviceInputEvent::toJson() const
{
    QJsonObject object;
    object.insert(QStringLiteral("deviceId"), deviceId);
    object.insert(QStringLiteral("controlId"), controlId);
    object.insert(QStringLiteral("source"), deviceSourceToString(source));
    object.insert(QStringLiteral("kind"), inputKindToString(kind));
    object.insert(QStringLiteral("value"), value.toJson());
    object.insert(QStringLiteral("timestampMs"), static_cast<double>(timestampMs));
    object.insert(QStringLiteral("sequence"), static_cast<double>(sequence));
    object.insert(QStringLiteral("provenance"), provenance.toJson());
    return object;
}

std::optional<DeviceInputEvent> DeviceInputEvent::fromJson(const QJsonObject& object)
{
    const QJsonValue deviceVal = object.value(QStringLiteral("deviceId"));
    const QJsonValue controlVal = object.value(QStringLiteral("controlId"));
    const QJsonValue sourceVal = object.value(QStringLiteral("source"));
    const QJsonValue kindVal = object.value(QStringLiteral("kind"));
    const QJsonValue valueVal = object.value(QStringLiteral("value"));
    const QJsonValue tsVal = object.value(QStringLiteral("timestampMs"));
    const QJsonValue seqVal = object.value(QStringLiteral("sequence"));

    if (!deviceVal.isString() || !controlVal.isString() || !sourceVal.isString() ||
        !kindVal.isString() || !valueVal.isObject())
    {
        return std::nullopt;
    }

    const auto parsedSource = deviceSourceFromString(sourceVal.toString());
    const auto parsedKind = inputKindFromString(kindVal.toString());
    const auto parsedValue = DeviceValue::fromJson(valueVal.toObject());
    const auto parsedTs = readStrictInt64(tsVal);
    const auto parsedSeq = readStrictUInt64(seqVal);

    if (!parsedSource.has_value() || !parsedKind.has_value() || !parsedValue.has_value() ||
        !parsedTs.has_value() || !parsedSeq.has_value())
    {
        return std::nullopt;
    }

    EndpointProvenance parsedProvenance;
    const QJsonValue provVal = object.value(QStringLiteral("provenance"));
    if (provVal.isObject())
    {
        const auto prov = EndpointProvenance::fromJson(provVal.toObject());
        if (!prov.has_value())
        {
            return std::nullopt;
        }
        parsedProvenance = *prov;
    }
    else if (!provVal.isUndefined() && !provVal.isNull())
    {
        return std::nullopt;
    }

    DeviceInputEvent event;
    event.deviceId = deviceVal.toString();
    event.controlId = controlVal.toString();
    event.source = *parsedSource;
    event.kind = *parsedKind;
    event.value = *parsedValue;
    event.timestampMs = *parsedTs;
    event.sequence = *parsedSeq;
    event.provenance = std::move(parsedProvenance);

    if (!event.isValid())
    {
        return std::nullopt;
    }
    return event;
}

} // namespace astro::kit
