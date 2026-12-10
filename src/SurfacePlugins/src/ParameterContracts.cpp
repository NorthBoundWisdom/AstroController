#include "AstroController/SurfacePlugins/ParameterContracts.h"

#include <QJsonDocument>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <limits>

namespace astro::plugins
{

namespace
{

QByteArray quoteJsonString(const QString& text)
{
    QByteArray out;
    out.reserve(text.size() + 2);
    out.append('"');
    const QByteArray utf8 = text.toUtf8();
    for (int i = 0; i < utf8.size(); ++i)
    {
        const auto byte = static_cast<unsigned char>(utf8.at(i));
        switch (byte)
        {
        case '"':
            out.append("\\\"");
            break;
        case '\\':
            out.append("\\\\");
            break;
        case '\b':
            out.append("\\b");
            break;
        case '\f':
            out.append("\\f");
            break;
        case '\n':
            out.append("\\n");
            break;
        case '\r':
            out.append("\\r");
            break;
        case '\t':
            out.append("\\t");
            break;
        default:
            if (byte < 0x20)
            {
                char buf[7];
                std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned int>(byte));
                out.append(buf, 6);
            }
            else
            {
                out.append(static_cast<char>(byte));
            }
            break;
        }
    }
    out.append('"');
    return out;
}

QByteArray formatCanonicalNumber(double value)
{
    if (!std::isfinite(value))
    {
        return QByteArrayLiteral("null");
    }
    if (value == 0.0)
    {
        value = 0.0;
    }
    constexpr double kMaxExactInt = 9007199254740992.0; // 2^53
    if (std::trunc(value) == value && std::abs(value) < kMaxExactInt)
    {
        return QByteArray::number(static_cast<qint64>(value));
    }
    char buffer[64];
    auto [ptr, ec] = std::to_chars(buffer, buffer + sizeof(buffer), value);
    if (ec == std::errc())
    {
        return QByteArray(buffer, static_cast<qsizetype>(ptr - buffer));
    }
    return QByteArray::number(value, 'g', 17);
}

} // namespace

QString toQString(PluginErrorCode code)
{
    switch (code)
    {
    case PluginErrorCode::InvalidParameter:
        return QStringLiteral("invalidParameter");
    case PluginErrorCode::Unsupported:
        return QStringLiteral("unsupported");
    case PluginErrorCode::PermissionDenied:
        return QStringLiteral("permissionDenied");
    case PluginErrorCode::OwnershipExpired:
        return QStringLiteral("ownershipExpired");
    case PluginErrorCode::GenerationMismatch:
        return QStringLiteral("generationMismatch");
    case PluginErrorCode::NotInitialized:
        return QStringLiteral("notInitialized");
    case PluginErrorCode::OutcomeUnknown:
        return QStringLiteral("outcomeUnknown");
    case PluginErrorCode::UnknownAction:
        return QStringLiteral("unknownAction");
    case PluginErrorCode::IndexOutOfRange:
        return QStringLiteral("indexOutOfRange");
    case PluginErrorCode::Stopped:
        return QStringLiteral("stopped");
    case PluginErrorCode::InvalidTime:
        return QStringLiteral("invalidTime");
    case PluginErrorCode::InvalidTransition:
        return QStringLiteral("invalidTransition");
    }
    return QStringLiteral("outcomeUnknown");
}

std::optional<PluginErrorCode> pluginErrorCodeFromString(const QString& text)
{
    if (text == QLatin1String("invalidParameter"))
    {
        return PluginErrorCode::InvalidParameter;
    }
    if (text == QLatin1String("unsupported"))
    {
        return PluginErrorCode::Unsupported;
    }
    if (text == QLatin1String("permissionDenied"))
    {
        return PluginErrorCode::PermissionDenied;
    }
    if (text == QLatin1String("ownershipExpired"))
    {
        return PluginErrorCode::OwnershipExpired;
    }
    if (text == QLatin1String("generationMismatch"))
    {
        return PluginErrorCode::GenerationMismatch;
    }
    if (text == QLatin1String("notInitialized"))
    {
        return PluginErrorCode::NotInitialized;
    }
    if (text == QLatin1String("outcomeUnknown"))
    {
        return PluginErrorCode::OutcomeUnknown;
    }
    if (text == QLatin1String("unknownAction"))
    {
        return PluginErrorCode::UnknownAction;
    }
    if (text == QLatin1String("indexOutOfRange"))
    {
        return PluginErrorCode::IndexOutOfRange;
    }
    if (text == QLatin1String("stopped"))
    {
        return PluginErrorCode::Stopped;
    }
    if (text == QLatin1String("invalidTime"))
    {
        return PluginErrorCode::InvalidTime;
    }
    if (text == QLatin1String("invalidTransition"))
    {
        return PluginErrorCode::InvalidTransition;
    }
    return std::nullopt;
}

QJsonObject PluginError::toJson() const
{
    QJsonObject obj;
    obj.insert(QStringLiteral("code"), toQString(code));
    if (!domainCode.isEmpty())
    {
        obj.insert(QStringLiteral("domain_code"), domainCode);
    }
    if (!message.isEmpty())
    {
        obj.insert(QStringLiteral("message"), message);
    }
    if (!fields.isEmpty())
    {
        obj.insert(QStringLiteral("fields"), fields);
    }
    return obj;
}

std::optional<PluginError> PluginError::fromJson(const QJsonObject& json)
{
    const auto codeVal = json.value(QStringLiteral("code"));
    if (!codeVal.isString())
    {
        return std::nullopt;
    }
    const auto parsedCode = pluginErrorCodeFromString(codeVal.toString());
    if (!parsedCode.has_value())
    {
        return std::nullopt;
    }
    PluginError err;
    err.code = *parsedCode;
    const auto domainVal = json.value(QStringLiteral("domain_code"));
    if (domainVal.isString())
    {
        err.domainCode = domainVal.toString();
    }
    else
    {
        err.domainCode = codeVal.toString();
    }
    const auto messageVal = json.value(QStringLiteral("message"));
    if (messageVal.isString())
    {
        err.message = messageVal.toString();
    }
    const auto fieldsVal = json.value(QStringLiteral("fields"));
    if (fieldsVal.isObject())
    {
        err.fields = fieldsVal.toObject();
    }
    return err;
}

QString toQString(ParameterKind kind)
{
    switch (kind)
    {
    case ParameterKind::Continuous:
        return QStringLiteral("continuous");
    case ParameterKind::Discrete:
        return QStringLiteral("discrete");
    case ParameterKind::Toggle:
        return QStringLiteral("toggle");
    }
    return QStringLiteral("continuous");
}

std::optional<ParameterKind> parameterKindFromString(const QString& text)
{
    if (text == QLatin1String("continuous"))
    {
        return ParameterKind::Continuous;
    }
    if (text == QLatin1String("discrete"))
    {
        return ParameterKind::Discrete;
    }
    if (text == QLatin1String("toggle"))
    {
        return ParameterKind::Toggle;
    }
    return std::nullopt;
}

Result<void> ParameterDefinition::validate() const
{
    if (id.trimmed().isEmpty() || name.trimmed().isEmpty())
    {
        return Result<void>::fail(PluginError::make(
            PluginErrorCode::InvalidParameter,
            QStringLiteral("invalidParameter"),
            QStringLiteral("Parameter identifier and name must be non-empty."),
            QJsonObject{{QStringLiteral("field"), QStringLiteral("identifierOrName")}}));
    }
    if (!std::isfinite(minValue) || !std::isfinite(maxValue) || !(minValue < maxValue)
        || !std::isfinite(maxValue - minValue))
    {
        return Result<void>::fail(PluginError::make(
            PluginErrorCode::InvalidParameter,
            QStringLiteral("invalidParameter"),
            QStringLiteral("Parameter range must be finite with minValue < maxValue."),
            QJsonObject{{QStringLiteral("field"), QStringLiteral("range")}}));
    }
    if (!std::isfinite(defaultValue))
    {
        return Result<void>::fail(PluginError::make(
            PluginErrorCode::InvalidParameter,
            QStringLiteral("invalidParameter"),
            QStringLiteral("Parameter defaultValue must be finite."),
            QJsonObject{{QStringLiteral("field"), QStringLiteral("defaultValue")}}));
    }
    if (step.has_value())
    {
        const double s = *step;
        if (!std::isfinite(s) || !(s > 0.0) || !std::isfinite(minValue / s)
            || !std::isfinite(maxValue / s))
        {
            return Result<void>::fail(PluginError::make(
                PluginErrorCode::InvalidParameter,
                QStringLiteral("invalidParameter"),
                QStringLiteral("Parameter step must be finite, positive, and divide endpoints."),
                QJsonObject{{QStringLiteral("field"), QStringLiteral("step")}}));
        }
    }
    return Result<void>::ok();
}

Result<double> ParameterDefinition::clampValue(double value) const
{
    if (auto valid = validate(); !valid)
    {
        return Result<double>::fail(valid.error());
    }
    if (!std::isfinite(value))
    {
        return Result<double>::fail(PluginError::make(
            PluginErrorCode::InvalidParameter,
            QStringLiteral("invalidParameter"),
            QStringLiteral("Parameter value must be finite."),
            QJsonObject{{QStringLiteral("parameter"), id}}));
    }

    const double bounded = std::min(std::max(value, minValue), maxValue);
    if (kind == ParameterKind::Toggle)
    {
        double result = (bounded >= midpoint()) ? maxValue : minValue;
        if (result == 0.0)
        {
            result = 0.0;
        }
        return Result<double>::ok(result);
    }

    std::optional<double> effectiveStep = step;
    if (!effectiveStep.has_value() && kind == ParameterKind::Discrete)
    {
        effectiveStep = 1.0;
    }
    if (!effectiveStep.has_value())
    {
        double result = bounded;
        if (result == 0.0)
        {
            result = 0.0;
        }
        return Result<double>::ok(result);
    }

    const double s = *effectiveStep;
    const double quotient = bounded / s;
    double lower = std::min(std::max(std::floor(quotient) * s, minValue), maxValue);
    double upper = std::min(std::max(std::ceil(quotient) * s, minValue), maxValue);
    if (lower == 0.0)
    {
        lower = 0.0;
    }
    if (upper == 0.0)
    {
        upper = 0.0;
    }

    const double distLower = std::abs(bounded - lower);
    const double distUpper = std::abs(upper - bounded);
    const double chosen = (distLower <= distUpper) ? lower : upper;
    return Result<double>::ok(chosen == 0.0 ? 0.0 : chosen);
}

Result<double> ParameterDefinition::normalizedValue(double value) const
{
    auto clamped = clampValue(value);
    if (!clamped)
    {
        return clamped;
    }
    return Result<double>::ok((clamped.value() - minValue) / (maxValue - minValue));
}

QJsonObject ParameterDefinition::toJson() const
{
    QJsonObject obj;
    obj.insert(QStringLiteral("id"), id);
    obj.insert(QStringLiteral("name"), name);
    obj.insert(QStringLiteral("group"), group);
    obj.insert(QStringLiteral("unit"), unit);
    obj.insert(QStringLiteral("minValue"), minValue);
    obj.insert(QStringLiteral("maxValue"), maxValue);
    obj.insert(QStringLiteral("defaultValue"), defaultValue);
    obj.insert(QStringLiteral("kind"), toQString(kind));
    obj.insert(QStringLiteral("writable"), writable);
    obj.insert(QStringLiteral("externallyProtected"), externallyProtected);
    if (step.has_value())
    {
        obj.insert(QStringLiteral("step"), *step);
    }
    return obj;
}

Result<ParameterDefinition> ParameterDefinition::fromJson(const QJsonObject& json)
{
    ParameterDefinition def;
    const auto idVal = json.value(QStringLiteral("id"));
    if (!idVal.isString())
    {
        return Result<ParameterDefinition>::fail(PluginError::make(
            PluginErrorCode::InvalidParameter,
            QStringLiteral("invalidParameter"),
            QStringLiteral("Missing parameter id."),
            QJsonObject{{QStringLiteral("field"), QStringLiteral("id")}}));
    }
    def.id = idVal.toString();

    const auto nameVal = json.contains(QStringLiteral("name"))
                             ? json.value(QStringLiteral("name"))
                             : json.value(QStringLiteral("nameKey"));
    if (!nameVal.isString())
    {
        return Result<ParameterDefinition>::fail(PluginError::make(
            PluginErrorCode::InvalidParameter,
            QStringLiteral("invalidParameter"),
            QStringLiteral("Missing parameter name."),
            QJsonObject{{QStringLiteral("field"), QStringLiteral("name")}}));
    }
    def.name = nameVal.toString();

    if (json.contains(QStringLiteral("group")))
    {
        if (!json.value(QStringLiteral("group")).isString())
        {
            return Result<ParameterDefinition>::fail(
                PluginError::make(PluginErrorCode::InvalidParameter));
        }
        def.group = json.value(QStringLiteral("group")).toString();
    }
    if (json.contains(QStringLiteral("unit")))
    {
        if (!json.value(QStringLiteral("unit")).isString())
        {
            return Result<ParameterDefinition>::fail(
                PluginError::make(PluginErrorCode::InvalidParameter));
        }
        def.unit = json.value(QStringLiteral("unit")).toString();
    }

    const auto minVal = finiteDouble(json.contains(QStringLiteral("minValue"))
                                         ? json.value(QStringLiteral("minValue"))
                                         : json.value(QStringLiteral("minimum")));
    const auto maxVal = finiteDouble(json.contains(QStringLiteral("maxValue"))
                                         ? json.value(QStringLiteral("maxValue"))
                                         : json.value(QStringLiteral("maximum")));
    const auto defVal = finiteDouble(json.value(QStringLiteral("defaultValue")));
    if (!minVal.has_value() || !maxVal.has_value() || !defVal.has_value())
    {
        return Result<ParameterDefinition>::fail(PluginError::make(
            PluginErrorCode::InvalidParameter,
            QStringLiteral("invalidParameter"),
            QStringLiteral("Numeric parameter bounds/defaultValue must be finite.")));
    }
    def.minValue = *minVal;
    def.maxValue = *maxVal;
    def.defaultValue = *defVal;

    if (json.contains(QStringLiteral("kind")))
    {
        const auto kindVal = json.value(QStringLiteral("kind"));
        if (!kindVal.isString())
        {
            return Result<ParameterDefinition>::fail(
                PluginError::make(PluginErrorCode::InvalidParameter));
        }
        const auto parsedKind = parameterKindFromString(kindVal.toString());
        if (!parsedKind.has_value())
        {
            return Result<ParameterDefinition>::fail(
                PluginError::make(PluginErrorCode::InvalidParameter));
        }
        def.kind = *parsedKind;
    }

    if (json.contains(QStringLiteral("writable")))
    {
        const auto val = json.value(QStringLiteral("writable"));
        if (!val.isBool())
        {
            return Result<ParameterDefinition>::fail(
                PluginError::make(PluginErrorCode::InvalidParameter));
        }
        def.writable = val.toBool();
    }
    else if (json.contains(QStringLiteral("agentWritable")))
    {
        const auto val = json.value(QStringLiteral("agentWritable"));
        if (!val.isBool())
        {
            return Result<ParameterDefinition>::fail(
                PluginError::make(PluginErrorCode::InvalidParameter));
        }
        def.writable = val.toBool();
    }

    if (json.contains(QStringLiteral("externallyProtected")))
    {
        const auto val = json.value(QStringLiteral("externallyProtected"));
        if (!val.isBool())
        {
            return Result<ParameterDefinition>::fail(
                PluginError::make(PluginErrorCode::InvalidParameter));
        }
        def.externallyProtected = val.toBool();
    }

    if (json.contains(QStringLiteral("step")) && !json.value(QStringLiteral("step")).isNull())
    {
        const auto stepVal = finiteDouble(json.value(QStringLiteral("step")));
        if (!stepVal.has_value())
        {
            return Result<ParameterDefinition>::fail(
                PluginError::make(PluginErrorCode::InvalidParameter));
        }
        def.step = *stepVal;
    }

    if (auto valid = def.validate(); !valid)
    {
        return Result<ParameterDefinition>::fail(valid.error());
    }
    return Result<ParameterDefinition>::ok(std::move(def));
}

QString toQString(PluginSource source)
{
    switch (source)
    {
    case PluginSource::Mock:
        return QStringLiteral("mock");
    case PluginSource::Simulation:
        return QStringLiteral("simulation");
    case PluginSource::Hardware:
        return QStringLiteral("hardware");
    }
    return QStringLiteral("simulation");
}

std::optional<PluginSource> pluginSourceFromString(const QString& text)
{
    if (text == QLatin1String("mock"))
    {
        return PluginSource::Mock;
    }
    if (text == QLatin1String("simulation"))
    {
        return PluginSource::Simulation;
    }
    if (text == QLatin1String("hardware"))
    {
        return PluginSource::Hardware;
    }
    return std::nullopt;
}

QString toQString(InputOrigin origin)
{
    switch (origin)
    {
    case InputOrigin::Hardware:
        return QStringLiteral("hardware");
    case InputOrigin::Interface:
        return QStringLiteral("interface");
    case InputOrigin::Remote:
        return QStringLiteral("remote");
    }
    return QStringLiteral("interface");
}

std::optional<InputOrigin> inputOriginFromString(const QString& text)
{
    if (text == QLatin1String("hardware"))
    {
        return InputOrigin::Hardware;
    }
    if (text == QLatin1String("interface"))
    {
        return InputOrigin::Interface;
    }
    if (text == QLatin1String("remote"))
    {
        return InputOrigin::Remote;
    }
    return std::nullopt;
}

QString toQString(IndicatorSemantic semantic)
{
    switch (semantic)
    {
    case IndicatorSemantic::Idle:
        return QStringLiteral("idle");
    case IndicatorSemantic::Queued:
        return QStringLiteral("queued");
    case IndicatorSemantic::Active:
        return QStringLiteral("active");
    case IndicatorSemantic::Attention:
        return QStringLiteral("attention");
    case IndicatorSemantic::Done:
        return QStringLiteral("done");
    case IndicatorSemantic::Stopped:
        return QStringLiteral("stopped");
    case IndicatorSemantic::Fault:
        return QStringLiteral("fault");
    }
    return QStringLiteral("idle");
}

std::optional<IndicatorSemantic> indicatorSemanticFromString(const QString& text)
{
    if (text == QLatin1String("idle"))
    {
        return IndicatorSemantic::Idle;
    }
    if (text == QLatin1String("queued"))
    {
        return IndicatorSemantic::Queued;
    }
    if (text == QLatin1String("active"))
    {
        return IndicatorSemantic::Active;
    }
    if (text == QLatin1String("attention"))
    {
        return IndicatorSemantic::Attention;
    }
    if (text == QLatin1String("done"))
    {
        return IndicatorSemantic::Done;
    }
    if (text == QLatin1String("stopped"))
    {
        return IndicatorSemantic::Stopped;
    }
    if (text == QLatin1String("fault"))
    {
        return IndicatorSemantic::Fault;
    }
    return std::nullopt;
}

QJsonObject IndicatorState::toJson() const
{
    QJsonObject obj;
    obj.insert(QStringLiteral("semantic"), toQString(semantic));
    if (progress.has_value())
    {
        obj.insert(QStringLiteral("progress"), *progress);
    }
    return obj;
}

Result<IndicatorState> IndicatorState::fromJson(const QJsonObject& json)
{
    const auto semanticVal = json.value(QStringLiteral("semantic"));
    if (!semanticVal.isString())
    {
        return Result<IndicatorState>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
    }
    const auto parsed = indicatorSemanticFromString(semanticVal.toString());
    if (!parsed.has_value())
    {
        return Result<IndicatorState>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
    }
    IndicatorState state;
    state.semantic = *parsed;
    if (json.contains(QStringLiteral("progress")) && !json.value(QStringLiteral("progress")).isNull())
    {
        const auto prog = finiteDouble(json.value(QStringLiteral("progress")));
        if (!prog.has_value())
        {
            return Result<IndicatorState>::fail(
                PluginError::make(PluginErrorCode::InvalidParameter));
        }
        state.progress = *prog;
    }
    return Result<IndicatorState>::ok(state);
}

QJsonObject PluginManifest::toJson() const
{
    return QJsonObject{
        {QStringLiteral("id"), id},
        {QStringLiteral("version"), version},
        {QStringLiteral("contractVersion"), contractVersion},
        {QStringLiteral("source"), toQString(source)},
    };
}

Result<PluginManifest> PluginManifest::fromJson(const QJsonObject& json)
{
    const auto idVal = json.value(QStringLiteral("id"));
    const auto verVal = json.value(QStringLiteral("version"));
    const auto cvVal = json.value(QStringLiteral("contractVersion"));
    const auto srcVal = json.value(QStringLiteral("source"));
    if (!idVal.isString() || !verVal.isString() || !cvVal.isString() || !srcVal.isString())
    {
        return Result<PluginManifest>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
    }
    const auto src = pluginSourceFromString(srcVal.toString());
    if (!src.has_value())
    {
        return Result<PluginManifest>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
    }
    PluginManifest manifest;
    manifest.id = idVal.toString();
    manifest.version = verVal.toString();
    manifest.contractVersion = cvVal.toString();
    manifest.source = *src;
    return Result<PluginManifest>::ok(std::move(manifest));
}

QJsonObject ActionDescriptor::toJson() const
{
    QJsonObject obj;
    obj.insert(QStringLiteral("id"), id);
    obj.insert(QStringLiteral("nameKey"), nameKey);
    if (indexCount.has_value())
    {
        obj.insert(QStringLiteral("indexCount"), *indexCount);
    }
    return obj;
}

Result<ActionDescriptor> ActionDescriptor::fromJson(const QJsonObject& json)
{
    if (!json.value(QStringLiteral("id")).isString()
        || !json.value(QStringLiteral("nameKey")).isString())
    {
        return Result<ActionDescriptor>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
    }
    ActionDescriptor desc;
    desc.id = json.value(QStringLiteral("id")).toString();
    desc.nameKey = json.value(QStringLiteral("nameKey")).toString();
    if (json.contains(QStringLiteral("indexCount"))
        && !json.value(QStringLiteral("indexCount")).isNull())
    {
        const auto count = exactInt64(json.value(QStringLiteral("indexCount")));
        if (!count.has_value() || *count <= 0
            || *count > std::numeric_limits<int>::max())
        {
            return Result<ActionDescriptor>::fail(
                PluginError::make(PluginErrorCode::InvalidParameter));
        }
        desc.indexCount = static_cast<int>(*count);
    }
    return Result<ActionDescriptor>::ok(std::move(desc));
}

QJsonObject IndicatorDescriptor::toJson() const
{
    return QJsonObject{
        {QStringLiteral("id"), id},
        {QStringLiteral("nameKey"), nameKey},
    };
}

Result<IndicatorDescriptor> IndicatorDescriptor::fromJson(const QJsonObject& json)
{
    if (!json.value(QStringLiteral("id")).isString()
        || !json.value(QStringLiteral("nameKey")).isString())
    {
        return Result<IndicatorDescriptor>::fail(
            PluginError::make(PluginErrorCode::InvalidParameter));
    }
    IndicatorDescriptor desc;
    desc.id = json.value(QStringLiteral("id")).toString();
    desc.nameKey = json.value(QStringLiteral("nameKey")).toString();
    return Result<IndicatorDescriptor>::ok(std::move(desc));
}

QJsonObject SurfaceDescriptor::toJson() const
{
    QJsonArray params;
    for (const auto& p : parameters)
    {
        params.append(p.toJson());
    }
    QJsonArray acts;
    for (const auto& a : actions)
    {
        acts.append(a.toJson());
    }
    QJsonArray inds;
    for (const auto& ind : indicators)
    {
        inds.append(ind.toJson());
    }
    return QJsonObject{
        {QStringLiteral("parameters"), params},
        {QStringLiteral("actions"), acts},
        {QStringLiteral("indicators"), inds},
    };
}

Result<SurfaceDescriptor> SurfaceDescriptor::fromJson(const QJsonObject& json)
{
    SurfaceDescriptor desc;
    if (json.contains(QStringLiteral("parameters")))
    {
        if (!json.value(QStringLiteral("parameters")).isArray())
        {
            return Result<SurfaceDescriptor>::fail(
                PluginError::make(PluginErrorCode::InvalidParameter));
        }
        const QJsonArray arr = json.value(QStringLiteral("parameters")).toArray();
        for (const auto& item : arr)
        {
            if (!item.isObject())
            {
                return Result<SurfaceDescriptor>::fail(
                    PluginError::make(PluginErrorCode::InvalidParameter));
            }
            auto parsed = ParameterDefinition::fromJson(item.toObject());
            if (!parsed)
            {
                return Result<SurfaceDescriptor>::fail(parsed.error());
            }
            desc.parameters.append(parsed.takeValue());
        }
    }
    if (json.contains(QStringLiteral("actions")))
    {
        if (!json.value(QStringLiteral("actions")).isArray())
        {
            return Result<SurfaceDescriptor>::fail(
                PluginError::make(PluginErrorCode::InvalidParameter));
        }
        const QJsonArray arr = json.value(QStringLiteral("actions")).toArray();
        for (const auto& item : arr)
        {
            if (!item.isObject())
            {
                return Result<SurfaceDescriptor>::fail(
                    PluginError::make(PluginErrorCode::InvalidParameter));
            }
            auto parsed = ActionDescriptor::fromJson(item.toObject());
            if (!parsed)
            {
                return Result<SurfaceDescriptor>::fail(parsed.error());
            }
            desc.actions.append(parsed.takeValue());
        }
    }
    if (json.contains(QStringLiteral("indicators")))
    {
        if (!json.value(QStringLiteral("indicators")).isArray())
        {
            return Result<SurfaceDescriptor>::fail(
                PluginError::make(PluginErrorCode::InvalidParameter));
        }
        const QJsonArray arr = json.value(QStringLiteral("indicators")).toArray();
        for (const auto& item : arr)
        {
            if (!item.isObject())
            {
                return Result<SurfaceDescriptor>::fail(
                    PluginError::make(PluginErrorCode::InvalidParameter));
            }
            auto parsed = IndicatorDescriptor::fromJson(item.toObject());
            if (!parsed)
            {
                return Result<SurfaceDescriptor>::fail(parsed.error());
            }
            desc.indicators.append(parsed.takeValue());
        }
    }
    return Result<SurfaceDescriptor>::ok(std::move(desc));
}

QJsonObject PluginEvent::toJson() const
{
    return QJsonObject{
        {QStringLiteral("code"), code},
        {QStringLiteral("fields"), fields},
    };
}

Result<PluginEvent> PluginEvent::fromJson(const QJsonObject& json)
{
    const auto codeVal = json.value(QStringLiteral("code"));
    if (!codeVal.isString() || codeVal.toString().isEmpty())
    {
        return Result<PluginEvent>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
    }
    PluginEvent ev;
    ev.code = codeVal.toString();
    if (json.contains(QStringLiteral("fields")))
    {
        if (!json.value(QStringLiteral("fields")).isObject())
        {
            return Result<PluginEvent>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
        }
        ev.fields = json.value(QStringLiteral("fields")).toObject();
    }
    return Result<PluginEvent>::ok(std::move(ev));
}

QJsonObject PluginSnapshot::toJson() const
{
    QJsonObject inds;
    for (auto it = indicators.cbegin(); it != indicators.cend(); ++it)
    {
        inds.insert(it.key(), it.value().toJson());
    }
    return QJsonObject{
        {QStringLiteral("isStarted"), isStarted},
        {QStringLiteral("indicators"), inds},
    };
}

QJsonObject RemoteToolDescriptor::toJson() const
{
    QJsonObject obj;
    obj.insert(QStringLiteral("name"), name);
    if (!description.isEmpty())
    {
        obj.insert(QStringLiteral("description"), description);
    }
    obj.insert(QStringLiteral("inputSchema"), inputSchema);
    obj.insert(QStringLiteral("outputSchema"), outputSchema);
    obj.insert(QStringLiteral("isMutation"), isMutation);
    return obj;
}

Result<QJsonObject> ControlPlugin::callTool(
    const QString& name,
    const QJsonObject& /*arguments*/,
    double /*timeSec*/)
{
    return Result<QJsonObject>::fail(PluginError::make(
        PluginErrorCode::Unsupported,
        QStringLiteral("unsupported_tool"),
        QStringLiteral("Tool '%1' is not supported by plugin '%2'.").arg(name, manifest().id)));
}

QByteArray canonicalJson(const QJsonValue& value)
{
    if (value.isNull() || value.isUndefined())
    {
        return QByteArrayLiteral("null");
    }
    if (value.isBool())
    {
        return value.toBool() ? QByteArrayLiteral("true") : QByteArrayLiteral("false");
    }
    if (value.isDouble())
    {
        return formatCanonicalNumber(value.toDouble());
    }
    if (value.isString())
    {
        return quoteJsonString(value.toString());
    }
    if (value.isArray())
    {
        const QJsonArray arr = value.toArray();
        QByteArray out;
        out.append('[');
        for (int i = 0; i < arr.size(); ++i)
        {
            if (i > 0)
            {
                out.append(',');
            }
            out.append(canonicalJson(arr.at(i)));
        }
        out.append(']');
        return out;
    }
    if (value.isObject())
    {
        const QJsonObject obj = value.toObject();
        QStringList keys = obj.keys();
        std::sort(keys.begin(), keys.end(), [](const QString& a, const QString& b) {
            return a.toUcs4() < b.toUcs4();
        });
        QByteArray out;
        out.append('{');
        for (int i = 0; i < keys.size(); ++i)
        {
            if (i > 0)
            {
                out.append(',');
            }
            out.append(quoteJsonString(keys.at(i)));
            out.append(':');
            out.append(canonicalJson(obj.value(keys.at(i))));
        }
        out.append('}');
        return out;
    }
    return QByteArrayLiteral("null");
}

QString fnv1a64Hex(const QByteArray& bytes)
{
    std::uint64_t hash = 0xcbf29ce484222325ULL;
    for (const char ch : bytes)
    {
        hash ^= static_cast<std::uint64_t>(static_cast<unsigned char>(ch));
        hash *= 0x00000100000001b3ULL;
    }
    return QStringLiteral("%1").arg(hash, 16, 16, QLatin1Char('0'));
}

bool isValidPluginIdentifier(const QString& value)
{
    if (value.isEmpty())
    {
        return false;
    }
    const QStringList parts = value.split(QLatin1Char('.'), Qt::KeepEmptyParts);
    if (parts.isEmpty() || parts.first().isEmpty())
    {
        return false;
    }
    const QByteArray firstUtf8 = parts.first().toUtf8();
    const auto firstByte = static_cast<unsigned char>(firstUtf8.at(0));
    if (firstByte < 'a' || firstByte > 'z')
    {
        return false;
    }
    for (const QString& part : parts)
    {
        if (part.isEmpty())
        {
            return false;
        }
        const QByteArray utf8 = part.toUtf8();
        for (const char ch : utf8)
        {
            const auto b = static_cast<unsigned char>(ch);
            const bool valid = (b >= 'a' && b <= 'z') || (b >= '0' && b <= '9') || b == '_'
                               || b == '-';
            if (!valid)
            {
                return false;
            }
        }
    }
    return true;
}

bool isValidControlIdentifier(const QString& value)
{
    const QByteArray utf8 = value.toUtf8();
    if (utf8.isEmpty() || utf8.size() > 128)
    {
        return false;
    }
    for (const char ch : utf8)
    {
        const auto b = static_cast<unsigned char>(ch);
        const bool valid = (b >= 'A' && b <= 'Z') || (b >= 'a' && b <= 'z')
                           || (b >= '0' && b <= '9') || b == '-' || b == '.' || b == '_';
        if (!valid)
        {
            return false;
        }
    }
    return true;
}

std::optional<qint64> exactInt64(const QJsonValue& value)
{
    if (!value.isDouble())
    {
        return std::nullopt;
    }
    const double d = value.toDouble();
    if (!std::isfinite(d) || std::trunc(d) != d)
    {
        return std::nullopt;
    }
    // 2^53 is the largest contiguous exact integer range in IEEE-754 double.
    constexpr double kMaxExact = 9007199254740992.0;
    if (d < -kMaxExact || d > kMaxExact)
    {
        return std::nullopt;
    }
    return static_cast<qint64>(d);
}

std::optional<double> finiteDouble(const QJsonValue& value)
{
    if (!value.isDouble())
    {
        return std::nullopt;
    }
    const double d = value.toDouble();
    if (!std::isfinite(d))
    {
        return std::nullopt;
    }
    return d;
}

QJsonValue normalizeJsonValue(const QJsonValue& value)
{
    if (value.isDouble())
    {
        const double d = value.toDouble();
        if (d == 0.0)
        {
            return QJsonValue(0);
        }
        if (const auto exact = exactInt64(value); exact.has_value())
        {
            return QJsonValue(*exact);
        }
        return value;
    }
    if (value.isArray())
    {
        const QJsonArray arr = value.toArray();
        QJsonArray out;
        for (const auto& item : arr)
        {
            out.append(normalizeJsonValue(item));
        }
        return out;
    }
    if (value.isObject())
    {
        const QJsonObject obj = value.toObject();
        QJsonObject out;
        for (auto it = obj.cbegin(); it != obj.cend(); ++it)
        {
            out.insert(it.key(), normalizeJsonValue(it.value()));
        }
        return out;
    }
    return value;
}

bool jsonValuesEqual(const QJsonValue& lhs, const QJsonValue& rhs)
{
    return canonicalJson(normalizeJsonValue(lhs)) == canonicalJson(normalizeJsonValue(rhs));
}

} // namespace astro::plugins
