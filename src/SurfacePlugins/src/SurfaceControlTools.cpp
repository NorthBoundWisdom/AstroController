#include "AstroController/SurfacePlugins/SurfaceControlTools.h"

#include <QJsonArray>

#include <algorithm>
#include <cmath>

namespace astro::plugins
{

namespace schema
{

QJsonObject stringSchema(int minLength, int maxLength)
{
    QJsonObject obj;
    obj.insert(QStringLiteral("type"), QStringLiteral("string"));
    obj.insert(QStringLiteral("minLength"), minLength);
    obj.insert(QStringLiteral("maxLength"), maxLength);
    return obj;
}

QJsonObject numberSchema()
{
    return QJsonObject{{QStringLiteral("type"), QStringLiteral("number")}};
}

QJsonObject integerSchema(std::optional<qint64> minimum, std::optional<qint64> maximum)
{
    QJsonObject obj;
    obj.insert(QStringLiteral("type"), QStringLiteral("integer"));
    if (minimum.has_value())
    {
        obj.insert(QStringLiteral("minimum"), *minimum);
    }
    if (maximum.has_value())
    {
        obj.insert(QStringLiteral("maximum"), *maximum);
    }
    return obj;
}

QJsonObject booleanSchema()
{
    return QJsonObject{{QStringLiteral("type"), QStringLiteral("boolean")}};
}

QJsonObject arraySchema(const QJsonObject& itemSchema)
{
    return QJsonObject{
        {QStringLiteral("type"), QStringLiteral("array")},
        {QStringLiteral("items"), itemSchema},
    };
}

QJsonObject nullableSchema(const QJsonObject& itemSchema)
{
    QJsonArray choices;
    choices.append(itemSchema);
    choices.append(QJsonObject{{QStringLiteral("type"), QStringLiteral("null")}});
    return QJsonObject{{QStringLiteral("anyOf"), choices}};
}

QJsonObject enumSchema(const QStringList& values)
{
    QJsonArray arr;
    for (const QString& v : values)
    {
        arr.append(v);
    }
    return QJsonObject{
        {QStringLiteral("type"), QStringLiteral("string")},
        {QStringLiteral("enum"), arr},
    };
}

QJsonObject objectSchema(
    const QMap<QString, QJsonObject>& properties,
    const QStringList& optionalFields,
    bool additionalProperties)
{
    QJsonObject propsObj;
    QStringList required;
    for (auto it = properties.cbegin(); it != properties.cend(); ++it)
    {
        propsObj.insert(it.key(), it.value());
        if (!optionalFields.contains(it.key()))
        {
            required.append(it.key());
        }
    }
    required.sort();
    QJsonArray reqArr;
    for (const QString& key : required)
    {
        reqArr.append(key);
    }
    return QJsonObject{
        {QStringLiteral("type"), QStringLiteral("object")},
        {QStringLiteral("properties"), propsObj},
        {QStringLiteral("required"), reqArr},
        {QStringLiteral("additionalProperties"), additionalProperties},
    };
}

bool validate(const QJsonValue& value, const QJsonObject& schemaObject)
{
    if (schemaObject.contains(QStringLiteral("anyOf")))
    {
        const QJsonArray choices = schemaObject.value(QStringLiteral("anyOf")).toArray();
        bool matchedAny = false;
        for (const auto& choice : choices)
        {
            if (choice.isObject() && validate(value, choice.toObject()))
            {
                matchedAny = true;
                break;
            }
        }
        if (!matchedAny)
        {
            return false;
        }
    }

    if (schemaObject.contains(QStringLiteral("oneOf")))
    {
        const QJsonArray choices = schemaObject.value(QStringLiteral("oneOf")).toArray();
        int matchCount = 0;
        for (const auto& choice : choices)
        {
            if (choice.isObject() && validate(value, choice.toObject()))
            {
                ++matchCount;
            }
        }
        if (matchCount != 1)
        {
            return false;
        }
    }

    if (schemaObject.contains(QStringLiteral("enum")))
    {
        const QJsonArray allowed = schemaObject.value(QStringLiteral("enum")).toArray();
        bool found = false;
        for (const auto& candidate : allowed)
        {
            if (jsonValuesEqual(value, candidate))
            {
                found = true;
                break;
            }
        }
        if (!found)
        {
            return false;
        }
    }

    if (!schemaObject.contains(QStringLiteral("type")))
    {
        if (schemaObject.contains(QStringLiteral("required")))
        {
            if (!value.isObject())
            {
                return false;
            }
            const QJsonObject obj = value.toObject();
            const QJsonArray req = schemaObject.value(QStringLiteral("required")).toArray();
            for (const auto& keyVal : req)
            {
                if (!keyVal.isString() || !obj.contains(keyVal.toString()))
                {
                    return false;
                }
            }
        }
        return true;
    }

    const QString type = schemaObject.value(QStringLiteral("type")).toString();
    if (type == QLatin1String("null"))
    {
        return value.isNull();
    }
    if (type == QLatin1String("boolean"))
    {
        return value.isBool();
    }
    if (type == QLatin1String("string"))
    {
        if (!value.isString())
        {
            return false;
        }
        const QByteArray utf8 = value.toString().toUtf8();
        if (schemaObject.contains(QStringLiteral("minLength"))
            && utf8.size() < schemaObject.value(QStringLiteral("minLength")).toInt())
        {
            return false;
        }
        if (schemaObject.contains(QStringLiteral("maxLength"))
            && utf8.size() > schemaObject.value(QStringLiteral("maxLength")).toInt())
        {
            return false;
        }
        return true;
    }
    if (type == QLatin1String("number"))
    {
        const auto num = finiteDouble(value);
        if (!num.has_value())
        {
            return false;
        }
        if (schemaObject.contains(QStringLiteral("minimum"))
            && *num < schemaObject.value(QStringLiteral("minimum")).toDouble())
        {
            return false;
        }
        if (schemaObject.contains(QStringLiteral("maximum"))
            && *num > schemaObject.value(QStringLiteral("maximum")).toDouble())
        {
            return false;
        }
        return true;
    }
    if (type == QLatin1String("integer"))
    {
        const auto num = exactInt64(value);
        if (!num.has_value())
        {
            return false;
        }
        if (schemaObject.contains(QStringLiteral("minimum"))
            && *num < static_cast<qint64>(schemaObject.value(QStringLiteral("minimum")).toDouble()))
        {
            return false;
        }
        if (schemaObject.contains(QStringLiteral("maximum"))
            && *num > static_cast<qint64>(schemaObject.value(QStringLiteral("maximum")).toDouble()))
        {
            return false;
        }
        return true;
    }
    if (type == QLatin1String("array"))
    {
        if (!value.isArray())
        {
            return false;
        }
        const QJsonArray arr = value.toArray();
        if (arr.size() > 1024)
        {
            return false;
        }
        if (schemaObject.contains(QStringLiteral("items"))
            && schemaObject.value(QStringLiteral("items")).isObject())
        {
            const QJsonObject itemSchema = schemaObject.value(QStringLiteral("items")).toObject();
            for (const auto& item : arr)
            {
                if (!validate(item, itemSchema))
                {
                    return false;
                }
            }
        }
        return true;
    }
    if (type == QLatin1String("object"))
    {
        if (!value.isObject())
        {
            return false;
        }
        const QJsonObject obj = value.toObject();
        const QJsonObject props = schemaObject.value(QStringLiteral("properties")).toObject();
        const QJsonArray req = schemaObject.value(QStringLiteral("required")).toArray();
        for (const auto& keyVal : req)
        {
            if (!keyVal.isString() || !obj.contains(keyVal.toString()))
            {
                return false;
            }
        }
        const QJsonValue addPropsVal = schemaObject.value(QStringLiteral("additionalProperties"));
        const bool allowExtra = addPropsVal.isBool() ? addPropsVal.toBool() : true;
        const bool hasExtraSchema = addPropsVal.isObject();
        for (auto it = obj.cbegin(); it != obj.cend(); ++it)
        {
            if (props.contains(it.key()))
            {
                if (!validate(it.value(), props.value(it.key()).toObject()))
                {
                    return false;
                }
            }
            else if (hasExtraSchema)
            {
                if (!validate(it.value(), addPropsVal.toObject()))
                {
                    return false;
                }
            }
            else if (!allowExtra)
            {
                return false;
            }
        }
        return true;
    }
    return false;
}

} // namespace schema

namespace
{

QJsonObject expectedIdentitySchema()
{
    return schema::objectSchema({
        {QStringLiteral("instance_id"), schema::stringSchema()},
        {QStringLiteral("epoch"), schema::stringSchema()},
        {QStringLiteral("mapping_revision"), schema::stringSchema()},
        {QStringLiteral("profile_id"), schema::stringSchema()},
        {QStringLiteral("profile_version"), schema::stringSchema()},
    });
}

QJsonObject controlValueSchema()
{
    QJsonArray choices;
    choices.append(schema::numberSchema());
    choices.append(schema::booleanSchema());
    choices.append(schema::stringSchema());
    return QJsonObject{{QStringLiteral("anyOf"), choices}};
}

QJsonObject mapOfValuesSchema()
{
    return QJsonObject{
        {QStringLiteral("type"), QStringLiteral("object")},
        {QStringLiteral("additionalProperties"), controlValueSchema()},
    };
}

QJsonObject writeLimitsSchema()
{
    const QJsonObject limit = schema::integerSchema(1, 10000);
    QJsonArray winEnum;
    winEnum.append(1);
    return schema::objectSchema({
        {QStringLiteral("window_s"),
         QJsonObject{{QStringLiteral("type"), QStringLiteral("integer")},
                     {QStringLiteral("enum"), winEnum}}},
        {QStringLiteral("input_per_window"), limit},
        {QStringLiteral("feedback_per_window"), limit},
        {QStringLiteral("renew_per_window"), limit},
        {QStringLiteral("admin_per_window"), limit},
    });
}

QJsonObject rangeSchema()
{
    return schema::objectSchema(
        {
            {QStringLiteral("minimum"), schema::numberSchema()},
            {QStringLiteral("maximum"), schema::numberSchema()},
            {QStringLiteral("step"), schema::numberSchema()},
        },
        {QStringLiteral("step")});
}

QJsonObject profileSchema()
{
    const QJsonObject controlObj = schema::objectSchema(
        {
            {QStringLiteral("id"), schema::stringSchema()},
            {QStringLiteral("input_kind"), schema::stringSchema()},
            {QStringLiteral("encoding"), schema::stringSchema()},
            {QStringLiteral("range"), rangeSchema()},
            {QStringLiteral("feedback_range"), rangeSchema()},
            {QStringLiteral("feedback_kinds"), schema::arraySchema(schema::stringSchema())},
            {QStringLiteral("mapping"),
             schema::objectSchema({
                 {QStringLiteral("kind"), schema::stringSchema()},
                 {QStringLiteral("id"), schema::stringSchema()},
             })},
            {QStringLiteral("hold"),
             schema::objectSchema({
                 {QStringLiteral("rest_value"), controlValueSchema()},
                 {QStringLiteral("max_hold_s"), schema::numberSchema()},
             })},
            {QStringLiteral("accepts_input"), schema::booleanSchema()},
        },
        {QStringLiteral("range"),
         QStringLiteral("feedback_range"),
         QStringLiteral("mapping"),
         QStringLiteral("hold"),
         QStringLiteral("accepts_input")});

    return schema::objectSchema({
        {QStringLiteral("id"), schema::stringSchema()},
        {QStringLiteral("version"), schema::stringSchema()},
        {QStringLiteral("capabilities"), schema::arraySchema(schema::stringSchema())},
        {QStringLiteral("controls"), schema::arraySchema(controlObj)},
    });
}

QJsonObject discoveryOutputSchema()
{
    return schema::objectSchema(
        {
            {QStringLiteral("schema_version"), schema::integerSchema()},
            {QStringLiteral("contract_version"), schema::stringSchema()},
            {QStringLiteral("source"), schema::enumSchema({QStringLiteral("simulation"), QStringLiteral("hardware")})},
            {QStringLiteral("clock_mode"), schema::enumSchema({QStringLiteral("stepped"), QStringLiteral("realtime")})},
            {QStringLiteral("expected"), expectedIdentitySchema()},
            {QStringLiteral("latest_sequence"), schema::stringSchema()},
            {QStringLiteral("latest_input_sequence"), schema::stringSchema()},
            {QStringLiteral("profile"), profileSchema()},
            {QStringLiteral("write_limits"), writeLimitsSchema()},
        },
        {QStringLiteral("latest_input_sequence"), QStringLiteral("write_limits")});
}

QJsonObject eventOutputSchema()
{
    return schema::objectSchema(
        {
            {QStringLiteral("expected"), expectedIdentitySchema()},
            {QStringLiteral("sequence"), schema::stringSchema()},
            {QStringLiteral("input_sequence"), schema::stringSchema()},
            {QStringLiteral("writer_id"), schema::stringSchema()},
            {QStringLiteral("time_ms"), schema::integerSchema()},
            {QStringLiteral("time"), schema::numberSchema()},
            {QStringLiteral("source"), schema::stringSchema()},
            {QStringLiteral("origin"), schema::stringSchema()},
            {QStringLiteral("kind"), schema::stringSchema()},
            {QStringLiteral("control_id"), schema::stringSchema()},
            {QStringLiteral("encoding"), schema::stringSchema()},
            {QStringLiteral("value"), controlValueSchema()},
            {QStringLiteral("disposition"), schema::stringSchema()},
            {QStringLiteral("mapped_value"), controlValueSchema()},
            {QStringLiteral("reason"), schema::stringSchema()},
            {QStringLiteral("hold_deadline_ms"), schema::integerSchema()},
            {QStringLiteral("hold_deadline"), schema::numberSchema()},
        },
        {QStringLiteral("input_sequence"),
         QStringLiteral("writer_id"),
         QStringLiteral("mapped_value"),
         QStringLiteral("reason"),
         QStringLiteral("hold_deadline_ms"),
         QStringLiteral("hold_deadline")});
}

QJsonObject linkSchema()
{
    return schema::objectSchema({
        {QStringLiteral("state"),
         schema::enumSchema({QStringLiteral("connected"), QStringLiteral("disconnected")})},
    });
}

QJsonObject errorOnlySchema()
{
    return schema::objectSchema({
        {QStringLiteral("code"), schema::stringSchema()},
    });
}

QJsonObject oneOfSequenceFields()
{
    QJsonArray oneOf;
    oneOf.append(QJsonObject{
        {QStringLiteral("required"), QJsonArray{QStringLiteral("expected_sequence")}}});
    oneOf.append(QJsonObject{
        {QStringLiteral("required"), QJsonArray{QStringLiteral("expected_input_sequence")}}});
    return QJsonObject{{QStringLiteral("oneOf"), oneOf}};
}

} // namespace

QVector<RemoteToolDescriptor> SurfaceControlTools::descriptors(Origin origin)
{
    const bool isHardware = (origin == Origin::Hardware);

    // 1. surface_control_describe
    RemoteToolDescriptor describeTool;
    describeTool.name = QString::fromLatin1(kDescribe);
    describeTool.description = QStringLiteral("Describe control profile, capabilities, and identity.");
    describeTool.inputSchema = schema::objectSchema({});
    describeTool.outputSchema = discoveryOutputSchema();
    describeTool.isMutation = false;

    // 2. surface_control_state
    QMap<QString, QJsonObject> stateOutProps = {
        {QStringLiteral("discovery"), discoveryOutputSchema()},
        {QStringLiteral("server_time_ms"), schema::integerSchema()},
        {QStringLiteral("server_time"), schema::numberSchema()},
        {QStringLiteral("latest_sequence"), schema::stringSchema()},
        {QStringLiteral("latest_input_sequence"), schema::stringSchema()},
        {QStringLiteral("inputs"), mapOfValuesSchema()},
        {QStringLiteral("feedback"),
         QJsonObject{{QStringLiteral("type"), QStringLiteral("object")},
                     {QStringLiteral("additionalProperties"), mapOfValuesSchema()}}},
        {QStringLiteral("holds"),
         QJsonObject{{QStringLiteral("type"), QStringLiteral("object")},
                     {QStringLiteral("additionalProperties"), schema::integerSchema()}}},
        {QStringLiteral("faulted"), schema::booleanSchema()},
        {QStringLiteral("frozen"), schema::booleanSchema()},
        {QStringLiteral("fault_code"), schema::stringSchema()},
    };
    QStringList stateOptional = {
        QStringLiteral("latest_input_sequence"),
        QStringLiteral("holds"),
        QStringLiteral("faulted"),
        QStringLiteral("frozen"),
        QStringLiteral("fault_code"),
    };
    if (isHardware)
    {
        stateOutProps.insert(QStringLiteral("link"), linkSchema());
    }
    RemoteToolDescriptor stateTool;
    stateTool.name = QString::fromLatin1(kState);
    stateTool.description = QStringLiteral("Read current control snapshot, holds, and link status.");
    stateTool.inputSchema = schema::objectSchema({{QStringLiteral("instance_id"), schema::stringSchema()}});
    stateTool.outputSchema = schema::objectSchema(stateOutProps, stateOptional);
    stateTool.isMutation = false;

    // 3. surface_control_events
    QMap<QString, QJsonObject> eventsOutProps = {
        {QStringLiteral("expected"), expectedIdentitySchema()},
        {QStringLiteral("server_time_ms"), schema::integerSchema()},
        {QStringLiteral("server_time"), schema::numberSchema()},
        {QStringLiteral("latest_sequence"), schema::stringSchema()},
        {QStringLiteral("latest_input_sequence"), schema::stringSchema()},
        {QStringLiteral("events"), schema::arraySchema(eventOutputSchema())},
        {QStringLiteral("holds"),
         QJsonObject{{QStringLiteral("type"), QStringLiteral("object")},
                     {QStringLiteral("additionalProperties"), schema::integerSchema()}}},
    };
    QStringList eventsOptional = {
        QStringLiteral("latest_input_sequence"),
        QStringLiteral("holds"),
    };
    if (isHardware)
    {
        eventsOutProps.insert(QStringLiteral("link"), linkSchema());
    }
    RemoteToolDescriptor eventsTool;
    eventsTool.name = QString::fromLatin1(kEvents);
    eventsTool.description = QStringLiteral("Read bounded control journal events after cursor.");
    eventsTool.inputSchema = schema::objectSchema({
        {QStringLiteral("instance_id"), schema::stringSchema()},
        {QStringLiteral("epoch"), schema::stringSchema()},
        {QStringLiteral("after_sequence"), schema::stringSchema()},
        {QStringLiteral("limit"), schema::integerSchema(1, 1024)},
    });
    eventsTool.outputSchema = schema::objectSchema(eventsOutProps, eventsOptional);
    eventsTool.isMutation = false;

    // 4. surface_control_set_input
    QJsonObject setInputIn = schema::objectSchema(
        {
            {QStringLiteral("expected"), expectedIdentitySchema()},
            {QStringLiteral("expected_sequence"), schema::stringSchema()},
            {QStringLiteral("expected_input_sequence"), schema::stringSchema()},
            {QStringLiteral("expected_value"), controlValueSchema()},
            {QStringLiteral("control_id"), schema::stringSchema()},
            {QStringLiteral("encoding"), schema::stringSchema()},
            {QStringLiteral("value"), controlValueSchema()},
            {QStringLiteral("hold_ms"), schema::integerSchema(1, ControlHold::kMaxHoldMs)},
        },
        {QStringLiteral("expected_sequence"),
         QStringLiteral("expected_input_sequence"),
         QStringLiteral("expected_value"),
         QStringLiteral("hold_ms")});
    setInputIn.insert(QStringLiteral("oneOf"), oneOfSequenceFields().value(QStringLiteral("oneOf")));

    RemoteToolDescriptor setInputTool;
    setInputTool.name = QString::fromLatin1(kSetInput);
    setInputTool.description = QStringLiteral("Inject simulated control input with CAS verification.");
    setInputTool.inputSchema = setInputIn;
    setInputTool.outputSchema = isHardware ? errorOnlySchema() : eventOutputSchema();
    setInputTool.isMutation = true;

    // 5. surface_control_hold_input
    QJsonObject holdInputIn = schema::objectSchema(
        {
            {QStringLiteral("expected"), expectedIdentitySchema()},
            {QStringLiteral("expected_sequence"), schema::stringSchema()},
            {QStringLiteral("expected_input_sequence"), schema::stringSchema()},
            {QStringLiteral("control_id"), schema::stringSchema()},
            {QStringLiteral("encoding"), schema::stringSchema()},
            {QStringLiteral("value"), controlValueSchema()},
            {QStringLiteral("hold_ms"), schema::integerSchema(1, ControlHold::kMaxHoldMs)},
        },
        {QStringLiteral("expected_sequence"),
         QStringLiteral("expected_input_sequence"),
         QStringLiteral("encoding"),
         QStringLiteral("value")});

    QJsonArray holdOutChoices;
    holdOutChoices.append(eventOutputSchema());
    holdOutChoices.append(schema::objectSchema({
        {QStringLiteral("control_id"), schema::stringSchema()},
        {QStringLiteral("expires_at_ms"), schema::integerSchema()},
        {QStringLiteral("hold_deadline"), schema::numberSchema()},
        {QStringLiteral("server_time_ms"), schema::integerSchema()},
    }));

    RemoteToolDescriptor holdInputTool;
    holdInputTool.name = QString::fromLatin1(kHoldInput);
    holdInputTool.description = QStringLiteral("Acquire or renew a simulated control hold lease.");
    holdInputTool.inputSchema = holdInputIn;
    holdInputTool.outputSchema =
        isHardware ? errorOnlySchema() : QJsonObject{{QStringLiteral("anyOf"), holdOutChoices}};
    holdInputTool.isMutation = true;

    // 6. surface_control_release_input
    QJsonObject releaseIn = schema::objectSchema(
        {
            {QStringLiteral("expected"), expectedIdentitySchema()},
            {QStringLiteral("expected_sequence"), schema::stringSchema()},
            {QStringLiteral("expected_input_sequence"), schema::stringSchema()},
            {QStringLiteral("control_id"), schema::stringSchema()},
        },
        {QStringLiteral("expected_sequence"), QStringLiteral("expected_input_sequence")});
    releaseIn.insert(QStringLiteral("oneOf"), oneOfSequenceFields().value(QStringLiteral("oneOf")));

    RemoteToolDescriptor releaseTool;
    releaseTool.name = QString::fromLatin1(kReleaseInput);
    releaseTool.description = QStringLiteral("Release an active hold and restore rest value.");
    releaseTool.inputSchema = releaseIn;
    releaseTool.outputSchema = isHardware ? errorOnlySchema() : eventOutputSchema();
    releaseTool.isMutation = true;

    // 7. surface_control_reset
    RemoteToolDescriptor resetTool;
    resetTool.name = QString::fromLatin1(kReset);
    resetTool.description = QStringLiteral("Admin-only reset of simulated control session epoch.");
    resetTool.inputSchema = schema::objectSchema(
        {
            {QStringLiteral("expected"), expectedIdentitySchema()},
            {QStringLiteral("expected_sequence"), schema::stringSchema()},
            {QStringLiteral("new_epoch"), schema::stringSchema()},
        },
        {QStringLiteral("new_epoch")});
    resetTool.outputSchema = isHardware ? errorOnlySchema() : discoveryOutputSchema();
    resetTool.isMutation = true;

    return {
        describeTool,
        stateTool,
        eventsTool,
        setInputTool,
        holdInputTool,
        releaseTool,
        resetTool,
    };
}

std::optional<RemoteToolDescriptor> SurfaceControlTools::findDescriptor(
    const QString& toolName,
    Origin origin)
{
    const auto list = descriptors(origin);
    for (const auto& tool : list)
    {
        if (tool.name == toolName)
        {
            return tool;
        }
    }
    return std::nullopt;
}

Result<QJsonObject> SurfaceControlTools::dispatch(
    SurfaceControlSession& session,
    const QString& toolName,
    const QJsonObject& arguments,
    qint64 nowMs,
    const SessionCallAuth& auth)
{
    const auto toolOpt = findDescriptor(toolName, session.origin());
    if (!toolOpt.has_value())
    {
        return Result<QJsonObject>::fail(PluginError::make(
            PluginErrorCode::Unsupported,
            QStringLiteral("unsupported_tool"),
            QStringLiteral("Unknown surface_control tool '%1'.").arg(toolName)));
    }

    if (!schema::validate(arguments, toolOpt->inputSchema))
    {
        return Result<QJsonObject>::fail(PluginError::make(
            PluginErrorCode::InvalidParameter,
            QStringLiteral("invalid_argument"),
            QStringLiteral("Arguments failed JSON Schema validation for '%1'.").arg(toolName)));
    }

    if (toolName == QLatin1String(kDescribe))
    {
        return Result<QJsonObject>::ok(session.discovery().toJson());
    }

    if (toolName == QLatin1String(kState))
    {
        const QString instanceId = arguments.value(QStringLiteral("instance_id")).toString();
        if (instanceId != session.expected().instanceId)
        {
            return Result<QJsonObject>::fail(PluginError::make(
                PluginErrorCode::GenerationMismatch,
                QStringLiteral("instance_mismatch"),
                QStringLiteral("Requested instance_id does not match session.")));
        }
        auto snap = session.snapshot(nowMs);
        if (!snap)
        {
            return Result<QJsonObject>::fail(snap.error());
        }
        return Result<QJsonObject>::ok(snap.value().toJson());
    }

    if (toolName == QLatin1String(kEvents))
    {
        const QString instanceId = arguments.value(QStringLiteral("instance_id")).toString();
        const QString epoch = arguments.value(QStringLiteral("epoch")).toString();
        const QString afterSeq = arguments.value(QStringLiteral("after_sequence")).toString();
        const auto limitOpt = exactInt64(arguments.value(QStringLiteral("limit")));
        if (!limitOpt.has_value())
        {
            return Result<QJsonObject>::fail(PluginError::make(
                PluginErrorCode::InvalidParameter,
                QStringLiteral("invalid_argument")));
        }
        auto page = session.events(instanceId, epoch, afterSeq, static_cast<int>(*limitOpt), nowMs);
        if (!page)
        {
            return Result<QJsonObject>::fail(page.error());
        }
        return Result<QJsonObject>::ok(page.value().toJson());
    }

    if (toolName == QLatin1String(kSetInput))
    {
        auto exp = ControlExpected::fromJson(arguments.value(QStringLiteral("expected")).toObject());
        if (!exp)
        {
            return Result<QJsonObject>::fail(exp.error());
        }
        ControlInputRequest req;
        req.expected = exp.takeValue();
        if (arguments.contains(QStringLiteral("expected_sequence")))
        {
            req.expectedSequence = arguments.value(QStringLiteral("expected_sequence")).toString();
        }
        if (arguments.contains(QStringLiteral("expected_input_sequence")))
        {
            req.expectedInputSequence =
                arguments.value(QStringLiteral("expected_input_sequence")).toString();
        }
        if (arguments.contains(QStringLiteral("expected_value")))
        {
            req.expectedValue = arguments.value(QStringLiteral("expected_value"));
        }
        req.controlId = arguments.value(QStringLiteral("control_id")).toString();
        req.encoding = arguments.value(QStringLiteral("encoding")).toString();
        req.value = arguments.value(QStringLiteral("value"));
        if (arguments.contains(QStringLiteral("hold_ms")))
        {
            req.holdDurationMs = exactInt64(arguments.value(QStringLiteral("hold_ms")));
        }

        auto ev = session.setInput(req, nowMs, auth);
        if (!ev)
        {
            return Result<QJsonObject>::fail(ev.error());
        }
        return Result<QJsonObject>::ok(ev.value().toJson());
    }

    if (toolName == QLatin1String(kHoldInput))
    {
        auto exp = ControlExpected::fromJson(arguments.value(QStringLiteral("expected")).toObject());
        if (!exp)
        {
            return Result<QJsonObject>::fail(exp.error());
        }
        ControlHoldRequest req;
        req.expected = exp.takeValue();
        if (arguments.contains(QStringLiteral("expected_sequence")))
        {
            req.expectedSequence = arguments.value(QStringLiteral("expected_sequence")).toString();
        }
        if (arguments.contains(QStringLiteral("expected_input_sequence")))
        {
            req.expectedInputSequence =
                arguments.value(QStringLiteral("expected_input_sequence")).toString();
        }
        req.controlId = arguments.value(QStringLiteral("control_id")).toString();
        if (arguments.contains(QStringLiteral("encoding")))
        {
            req.encoding = arguments.value(QStringLiteral("encoding")).toString();
        }
        if (arguments.contains(QStringLiteral("value")))
        {
            req.value = arguments.value(QStringLiteral("value"));
        }
        req.holdDurationMs = exactInt64(arguments.value(QStringLiteral("hold_ms"))).value_or(0);
        return session.holdInput(req, nowMs, auth);
    }

    if (toolName == QLatin1String(kReleaseInput))
    {
        auto exp = ControlExpected::fromJson(arguments.value(QStringLiteral("expected")).toObject());
        if (!exp)
        {
            return Result<QJsonObject>::fail(exp.error());
        }
        ControlReleaseRequest req;
        req.expected = exp.takeValue();
        if (arguments.contains(QStringLiteral("expected_sequence")))
        {
            req.expectedSequence = arguments.value(QStringLiteral("expected_sequence")).toString();
        }
        if (arguments.contains(QStringLiteral("expected_input_sequence")))
        {
            req.expectedInputSequence =
                arguments.value(QStringLiteral("expected_input_sequence")).toString();
        }
        req.controlId = arguments.value(QStringLiteral("control_id")).toString();

        auto ev = session.releaseInput(req, nowMs, auth);
        if (!ev)
        {
            return Result<QJsonObject>::fail(ev.error());
        }
        return Result<QJsonObject>::ok(ev.value().toJson());
    }

    if (toolName == QLatin1String(kReset))
    {
        auto exp = ControlExpected::fromJson(arguments.value(QStringLiteral("expected")).toObject());
        if (!exp)
        {
            return Result<QJsonObject>::fail(exp.error());
        }
        const QString expectedSeq = arguments.value(QStringLiteral("expected_sequence")).toString();
        QString newEpoch = arguments.contains(QStringLiteral("new_epoch"))
                               ? arguments.value(QStringLiteral("new_epoch")).toString()
                               : QStringLiteral("%1.r%2")
                                     .arg(session.expected().epoch)
                                     .arg(session.sequence() + 1);
        auto disc = session.reset(exp.value(), expectedSeq, newEpoch, nowMs, auth);
        if (!disc)
        {
            return Result<QJsonObject>::fail(disc.error());
        }
        return Result<QJsonObject>::ok(disc.value().toJson());
    }

    return Result<QJsonObject>::fail(PluginError::make(
        PluginErrorCode::Unsupported,
        QStringLiteral("unsupported_tool")));
}

} // namespace astro::plugins
