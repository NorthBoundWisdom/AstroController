#pragma once

#include <QJsonObject>
#include <QString>
#include <QStringView>
#include <QtTypes>

#include <optional>

namespace astro::kit
{

enum class DeviceSource
{
    Simulation,
    Hardware
};

enum class InputKind
{
    Button,
    Encoder,
    Fader,
    Touch,
    Jog,
    Switch
};

enum class EndpointTransportOrigin
{
    Unknown,
    PhysicalUsb,
    LocalVirtual,
    RemoteVirtual
};

enum class EffectDirection
{
    ToDevice,
    FromDevice,
    Internal
};

enum class DeviceValueKind
{
    None,
    Normalized,
    Raw,
    Boolean,
    Delta,
    Text
};

QString deviceSourceToString(DeviceSource source);
std::optional<DeviceSource> deviceSourceFromString(QStringView text);

QString inputKindToString(InputKind kind);
std::optional<InputKind> inputKindFromString(QStringView text);

QString endpointTransportOriginToString(EndpointTransportOrigin origin);
std::optional<EndpointTransportOrigin> endpointTransportOriginFromString(QStringView text);

QString effectDirectionToString(EffectDirection direction);
std::optional<EffectDirection> effectDirectionFromString(QStringView text);

QString deviceValueKindToString(DeviceValueKind kind);
std::optional<DeviceValueKind> deviceValueKindFromString(QStringView text);

/// A device-domain value payload (never a business parameter definition or store).
struct DeviceValue
{
    DeviceValueKind kind = DeviceValueKind::None;
    double numericValue = 0.0;
    qint64 rawValue = 0;
    bool boolValue = false;
    QString textValue;

    static DeviceValue none();
    static DeviceValue fromNormalized(double value);
    static DeviceValue fromRaw(qint64 value);
    static DeviceValue fromBoolean(bool value);
    static DeviceValue fromDelta(double value);
    static DeviceValue fromText(QString value);

    bool isNone() const noexcept;
    bool isFinite() const noexcept;

    std::optional<double> asNormalized() const noexcept;
    std::optional<qint64> asRaw() const noexcept;
    std::optional<bool> asBoolean() const noexcept;
    std::optional<double> asDelta() const noexcept;
    std::optional<QString> asText() const;

    bool operator==(const DeviceValue& other) const noexcept;

    QJsonObject toJson() const;
    static std::optional<DeviceValue> fromJson(const QJsonObject& object);
};

/// Provenance captured at receipt or planning time; never reconstructed from current state.
/// Provenance alone grants neither route identity nor hardware qualification.
struct EndpointProvenance
{
    QString endpointId;
    QString deviceId;
    quint64 connectionGeneration = 0;
    EndpointTransportOrigin transportOrigin = EndpointTransportOrigin::Unknown;

    bool hasEndpointId() const noexcept;
    bool hasDeviceId() const noexcept;
    bool isKnown() const noexcept;

    bool operator==(const EndpointProvenance& other) const = default;

    QJsonObject toJson() const;
    static std::optional<EndpointProvenance> fromJson(const QJsonObject& object);
};

/// Opaque device context identifier; does not interpret business semantics.
struct DeviceContext
{
    QString id;
    QString generation;
    QString mappingRevision;

    bool isValid() const noexcept;

    bool operator==(const DeviceContext& other) const = default;

    QJsonObject toJson() const;
    static std::optional<DeviceContext> fromJson(const QJsonObject& object);
};

/// Immutable input fact emitted by either a simulated surface or physical hardware.
/// Source is always explicit: Simulation must never masquerade as Hardware.
struct DeviceInputEvent
{
    QString deviceId;
    QString controlId;
    DeviceSource source = DeviceSource::Simulation;
    InputKind kind = InputKind::Button;
    DeviceValue value;
    qint64 timestampMs = 0;
    quint64 sequence = 0;
    EndpointProvenance provenance;

    bool isValid() const noexcept;
    bool isHardware() const noexcept;
    bool isSimulation() const noexcept;

    bool operator==(const DeviceInputEvent& other) const = default;

    QJsonObject toJson() const;
    static std::optional<DeviceInputEvent> fromJson(const QJsonObject& object);
};

} // namespace astro::kit
