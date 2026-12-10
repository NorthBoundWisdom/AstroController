#pragma once

#include "AstroController/SurfacePlugins/ParameterContracts.h"
#include "AstroController/SurfacePlugins/SurfaceControlSession.h"

#include <QJsonObject>
#include <QJsonValue>
#include <QString>
#include <QStringList>
#include <QVector>

#include <optional>

namespace astro::plugins
{

namespace schema
{

QJsonObject stringSchema(int minLength = 1, int maxLength = 4096);
QJsonObject numberSchema();
QJsonObject integerSchema(
    std::optional<qint64> minimum = std::nullopt,
    std::optional<qint64> maximum = std::nullopt);
QJsonObject booleanSchema();
QJsonObject arraySchema(const QJsonObject& itemSchema);
QJsonObject nullableSchema(const QJsonObject& itemSchema);
QJsonObject enumSchema(const QStringList& values);
QJsonObject objectSchema(
    const QMap<QString, QJsonObject>& properties,
    const QStringList& optionalFields = {},
    bool additionalProperties = false);

/// Strict JSON Schema validator (supports type, properties, required, additionalProperties,
/// minLength, maxLength, minimum, maximum, enum, anyOf, oneOf, items; exact integers & finite numbers).
bool validate(const QJsonValue& value, const QJsonObject& schemaObject);

} // namespace schema

class SurfaceControlTools
{
public:
    static constexpr const char* kDescribe = "surface_control_describe";
    static constexpr const char* kState = "surface_control_state";
    static constexpr const char* kEvents = "surface_control_events";
    static constexpr const char* kSetInput = "surface_control_set_input";
    static constexpr const char* kHoldInput = "surface_control_hold_input";
    static constexpr const char* kReleaseInput = "surface_control_release_input";
    static constexpr const char* kReset = "surface_control_reset";

    static QVector<RemoteToolDescriptor> descriptors(Origin origin = Origin::Simulation);
    static std::optional<RemoteToolDescriptor> findDescriptor(
        const QString& toolName,
        Origin origin = Origin::Simulation);

    /// Validates arguments against the tool's strict JSON Schema and dispatches to the session.
    static Result<QJsonObject> dispatch(
        SurfaceControlSession& session,
        const QString& toolName,
        const QJsonObject& arguments,
        qint64 nowMs,
        const SessionCallAuth& auth = {});
};

} // namespace astro::plugins
