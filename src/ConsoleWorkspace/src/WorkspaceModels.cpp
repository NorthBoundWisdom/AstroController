#include "AstroController/ConsoleWorkspace/WorkspaceModels.h"

#include <QJsonArray>
#include <QSet>

#include <cmath>

namespace astro::workspace
{

bool isValidNameOrId(const QString& text)
{
    if (text.isEmpty() || text.size() > 64)
    {
        return false;
    }
    if (text.trimmed() != text)
    {
        return false;
    }
    for (const QChar ch : text)
    {
        if (ch.category() == QChar::Other_Control)
        {
            return false;
        }
    }
    return true;
}

bool ControlBinding::isValid(QString* errorOut) const
{
    if (!isValidNameOrId(controlId))
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Invalid controlId in ControlBinding");
        }
        return false;
    }
    if (!isValidNameOrId(parameterId))
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Invalid parameterId in ControlBinding");
        }
        return false;
    }
    if (!label.isEmpty() && !isValidNameOrId(label))
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Invalid label in ControlBinding");
        }
        return false;
    }
    if (!std::isfinite(minValue) || !std::isfinite(maxValue) || minValue > maxValue)
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Invalid min/max range in ControlBinding");
        }
        return false;
    }
    if (channel < 1 || channel > 16)
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("MIDI channel must be in 1..16");
        }
        return false;
    }
    return true;
}

QJsonObject ControlBinding::toJson() const
{
    QJsonObject obj;
    obj.insert(QStringLiteral("controlId"), controlId);
    obj.insert(QStringLiteral("parameterId"), parameterId);
    obj.insert(QStringLiteral("label"), label);
    obj.insert(QStringLiteral("min"), minValue);
    obj.insert(QStringLiteral("max"), maxValue);
    obj.insert(QStringLiteral("inverted"), inverted);
    obj.insert(QStringLiteral("channel"), channel);
    return obj;
}

std::optional<ControlBinding> ControlBinding::fromJson(
    const QJsonObject& obj,
    QString* errorOut)
{
    ControlBinding binding;
    binding.controlId = obj.value(QStringLiteral("controlId")).toString();
    binding.parameterId = obj.value(QStringLiteral("parameterId")).toString();
    binding.label = obj.value(QStringLiteral("label")).toString();
    binding.minValue = obj.value(QStringLiteral("min")).toDouble(0.0);
    binding.maxValue = obj.value(QStringLiteral("max")).toDouble(1.0);
    binding.inverted = obj.value(QStringLiteral("inverted")).toBool(false);
    binding.channel = obj.value(QStringLiteral("channel")).toInt(1);

    if (!binding.isValid(errorOut))
    {
        return std::nullopt;
    }
    return binding;
}

bool MacroStep::isValid(QString* errorOut) const
{
    if (!isValidNameOrId(targetControlId))
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Invalid targetControlId in MacroStep");
        }
        return false;
    }
    if (!std::isfinite(value))
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("MacroStep value must be finite");
        }
        return false;
    }
    if (delayMs < 0)
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("MacroStep delayMs cannot be negative");
        }
        return false;
    }
    return true;
}

QJsonObject MacroStep::toJson() const
{
    QJsonObject obj;
    obj.insert(QStringLiteral("targetControlId"), targetControlId);
    obj.insert(QStringLiteral("value"), value);
    obj.insert(QStringLiteral("delayMs"), delayMs);
    return obj;
}

std::optional<MacroStep> MacroStep::fromJson(const QJsonObject& obj, QString* errorOut)
{
    if (!obj.contains(QStringLiteral("targetControlId")) || !obj.contains(QStringLiteral("value")))
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("MacroStep missing required fields");
        }
        return std::nullopt;
    }

    MacroStep step;
    step.targetControlId = obj.value(QStringLiteral("targetControlId")).toString();
    step.value = obj.value(QStringLiteral("value")).toDouble();
    step.delayMs = obj.value(QStringLiteral("delayMs")).toInt(0);

    if (!step.isValid(errorOut))
    {
        return std::nullopt;
    }
    return step;
}

bool MacroDefinition::isValid(QString* errorOut) const
{
    if (!isValidNameOrId(id))
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Invalid macro id");
        }
        return false;
    }
    if (!isValidNameOrId(name))
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Invalid macro name");
        }
        return false;
    }
    if (steps.empty())
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Macro must contain at least 1 step");
        }
        return false;
    }
    if (static_cast<int>(steps.size()) > kMaxMacroSteps)
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Macro exceeds maximum step limit (%1)")
                            .arg(kMaxMacroSteps);
        }
        return false;
    }
    for (const MacroStep& step : steps)
    {
        if (!step.isValid(errorOut))
        {
            return false;
        }
    }
    return true;
}

QJsonObject MacroDefinition::toJson() const
{
    QJsonArray stepsArr;
    for (const MacroStep& step : steps)
    {
        stepsArr.append(step.toJson());
    }

    QJsonObject obj;
    obj.insert(QStringLiteral("id"), id);
    obj.insert(QStringLiteral("name"), name);
    obj.insert(QStringLiteral("steps"), stepsArr);
    return obj;
}

std::optional<MacroDefinition> MacroDefinition::fromJson(
    const QJsonObject& obj,
    QString* errorOut)
{
    MacroDefinition macro;
    macro.id = obj.value(QStringLiteral("id")).toString();
    macro.name = obj.value(QStringLiteral("name")).toString();

    const QJsonValue stepsVal = obj.value(QStringLiteral("steps"));
    if (!stepsVal.isArray())
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Macro 'steps' must be an array");
        }
        return std::nullopt;
    }

    const QJsonArray arr = stepsVal.toArray();
    if (arr.size() > kMaxMacroSteps)
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Macro exceeds maximum step limit (%1)")
                            .arg(kMaxMacroSteps);
        }
        return std::nullopt;
    }

    macro.steps.reserve(static_cast<std::size_t>(arr.size()));
    for (const QJsonValue& item : arr)
    {
        if (!item.isObject())
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("Macro step entry must be an object");
            }
            return std::nullopt;
        }
        auto step = MacroStep::fromJson(item.toObject(), errorOut);
        if (!step.has_value())
        {
            return std::nullopt;
        }
        macro.steps.push_back(std::move(*step));
    }

    if (!macro.isValid(errorOut))
    {
        return std::nullopt;
    }
    return macro;
}

bool ConsoleScene::isValid(QString* errorOut) const
{
    if (!isValidNameOrId(id))
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Invalid scene id");
        }
        return false;
    }
    if (!isValidNameOrId(name))
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Invalid scene name");
        }
        return false;
    }
    for (auto it = values.cbegin(); it != values.cend(); ++it)
    {
        if (!isValidNameOrId(it.key()) || !std::isfinite(it.value()))
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("Invalid snapshot entry in ConsoleScene");
            }
            return false;
        }
    }
    return true;
}

QJsonObject ConsoleScene::toJson() const
{
    QJsonObject valuesObj;
    for (auto it = values.cbegin(); it != values.cend(); ++it)
    {
        valuesObj.insert(it.key(), it.value());
    }

    QJsonObject obj;
    obj.insert(QStringLiteral("id"), id);
    obj.insert(QStringLiteral("name"), name);
    obj.insert(QStringLiteral("values"), valuesObj);
    return obj;
}

std::optional<ConsoleScene> ConsoleScene::fromJson(const QJsonObject& obj, QString* errorOut)
{
    ConsoleScene scene;
    scene.id = obj.value(QStringLiteral("id")).toString();
    scene.name = obj.value(QStringLiteral("name")).toString();

    const QJsonValue valuesVal = obj.value(QStringLiteral("values"));
    if (valuesVal.isObject())
    {
        const QJsonObject valuesObj = valuesVal.toObject();
        for (auto it = valuesObj.constBegin(); it != valuesObj.constEnd(); ++it)
        {
            if (!it.value().isDouble())
            {
                if (errorOut != nullptr)
                {
                    *errorOut = QStringLiteral("Scene value must be numeric");
                }
                return std::nullopt;
            }
            scene.values.insert(it.key(), it.value().toDouble());
        }
    }
    else if (!valuesVal.isUndefined() && !valuesVal.isNull())
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Scene 'values' must be an object");
        }
        return std::nullopt;
    }

    if (!scene.isValid(errorOut))
    {
        return std::nullopt;
    }
    return scene;
}

bool ConsoleWorkspaceProfile::isValid(QString* errorOut) const
{
    if (!isValidNameOrId(deviceId))
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Invalid deviceId in ConsoleWorkspaceProfile");
        }
        return false;
    }
    if (!isValidNameOrId(displayName))
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Invalid displayName in ConsoleWorkspaceProfile");
        }
        return false;
    }
    QSet<QString> seenControls;
    for (const ControlBinding& binding : defaultBindings)
    {
        if (!binding.isValid(errorOut))
        {
            return false;
        }
        if (seenControls.contains(binding.controlId))
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("Duplicate default binding for control: %1")
                                .arg(binding.controlId);
            }
            return false;
        }
        seenControls.insert(binding.controlId);
    }
    return true;
}

QJsonObject ConsoleWorkspaceProfile::toJson() const
{
    QJsonArray bindingsArr;
    for (const ControlBinding& binding : defaultBindings)
    {
        bindingsArr.append(binding.toJson());
    }

    QJsonObject obj;
    obj.insert(QStringLiteral("deviceId"), deviceId);
    obj.insert(QStringLiteral("displayName"), displayName);
    obj.insert(QStringLiteral("defaultBindings"), bindingsArr);
    return obj;
}

std::optional<ConsoleWorkspaceProfile> ConsoleWorkspaceProfile::fromJson(
    const QJsonObject& obj,
    QString* errorOut)
{
    ConsoleWorkspaceProfile profile;
    profile.deviceId = obj.value(QStringLiteral("deviceId")).toString();
    profile.displayName = obj.value(QStringLiteral("displayName")).toString();

    const QJsonValue bindingsVal = obj.value(QStringLiteral("defaultBindings"));
    if (bindingsVal.isArray())
    {
        for (const QJsonValue& item : bindingsVal.toArray())
        {
            if (!item.isObject())
            {
                if (errorOut != nullptr)
                {
                    *errorOut = QStringLiteral("Profile binding must be an object");
                }
                return std::nullopt;
            }
            auto binding = ControlBinding::fromJson(item.toObject(), errorOut);
            if (!binding.has_value())
            {
                return std::nullopt;
            }
            profile.defaultBindings.push_back(std::move(*binding));
        }
    }

    if (!profile.isValid(errorOut))
    {
        return std::nullopt;
    }
    return profile;
}

bool ConsoleConfiguration::isValid(QString* errorOut) const
{
    if (version != 1)
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Unsupported ConsoleConfiguration version: %1").arg(version);
        }
        return false;
    }

    QSet<QString> seenControls;
    for (const ControlBinding& binding : bindings)
    {
        if (!binding.isValid(errorOut))
        {
            return false;
        }
        if (seenControls.contains(binding.controlId))
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("Duplicate binding for controlId: %1")
                                .arg(binding.controlId);
            }
            return false;
        }
        seenControls.insert(binding.controlId);
    }

    QSet<QString> seenMacros;
    for (const MacroDefinition& macro : macros)
    {
        if (!macro.isValid(errorOut))
        {
            return false;
        }
        if (seenMacros.contains(macro.id))
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("Duplicate macro id: %1").arg(macro.id);
            }
            return false;
        }
        seenMacros.insert(macro.id);
    }

    QSet<QString> seenScenes;
    for (const ConsoleScene& scene : scenes)
    {
        if (!scene.isValid(errorOut))
        {
            return false;
        }
        if (seenScenes.contains(scene.id))
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("Duplicate scene id: %1").arg(scene.id);
            }
            return false;
        }
        seenScenes.insert(scene.id);
    }

    if (!activeSceneId.isEmpty() && !seenScenes.contains(activeSceneId))
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("activeSceneId does not refer to a known scene: %1")
                            .arg(activeSceneId);
        }
        return false;
    }

    return true;
}

QJsonObject ConsoleConfiguration::toJson() const
{
    QJsonArray bindingsArr;
    for (const ControlBinding& b : bindings)
    {
        bindingsArr.append(b.toJson());
    }

    QJsonArray macrosArr;
    for (const MacroDefinition& m : macros)
    {
        macrosArr.append(m.toJson());
    }

    QJsonArray scenesArr;
    for (const ConsoleScene& s : scenes)
    {
        scenesArr.append(s.toJson());
    }

    QJsonObject obj;
    obj.insert(QStringLiteral("version"), version);
    obj.insert(QStringLiteral("deviceId"), deviceId);
    obj.insert(QStringLiteral("activeSceneId"), activeSceneId);
    obj.insert(QStringLiteral("bindings"), bindingsArr);
    obj.insert(QStringLiteral("macros"), macrosArr);
    obj.insert(QStringLiteral("scenes"), scenesArr);
    obj.insert(QStringLiteral("preferences"), preferences);
    return obj;
}

std::optional<ConsoleConfiguration> ConsoleConfiguration::fromJson(
    const QJsonObject& obj,
    QString* errorOut)
{
    ConsoleConfiguration config;
    config.version = obj.value(QStringLiteral("version")).toInt(1);
    config.deviceId = obj.value(QStringLiteral("deviceId")).toString();
    config.activeSceneId = obj.value(QStringLiteral("activeSceneId")).toString();

    const QJsonValue bindingsVal = obj.value(QStringLiteral("bindings"));
    if (bindingsVal.isArray())
    {
        for (const QJsonValue& item : bindingsVal.toArray())
        {
            if (!item.isObject())
            {
                if (errorOut != nullptr)
                {
                    *errorOut = QStringLiteral("Binding entry must be an object");
                }
                return std::nullopt;
            }
            auto b = ControlBinding::fromJson(item.toObject(), errorOut);
            if (!b.has_value())
            {
                return std::nullopt;
            }
            config.bindings.push_back(std::move(*b));
        }
    }

    const QJsonValue macrosVal = obj.value(QStringLiteral("macros"));
    if (macrosVal.isArray())
    {
        for (const QJsonValue& item : macrosVal.toArray())
        {
            if (!item.isObject())
            {
                if (errorOut != nullptr)
                {
                    *errorOut = QStringLiteral("Macro entry must be an object");
                }
                return std::nullopt;
            }
            auto m = MacroDefinition::fromJson(item.toObject(), errorOut);
            if (!m.has_value())
            {
                return std::nullopt;
            }
            config.macros.push_back(std::move(*m));
        }
    }

    const QJsonValue scenesVal = obj.value(QStringLiteral("scenes"));
    if (scenesVal.isArray())
    {
        for (const QJsonValue& item : scenesVal.toArray())
        {
            if (!item.isObject())
            {
                if (errorOut != nullptr)
                {
                    *errorOut = QStringLiteral("Scene entry must be an object");
                }
                return std::nullopt;
            }
            auto s = ConsoleScene::fromJson(item.toObject(), errorOut);
            if (!s.has_value())
            {
                return std::nullopt;
            }
            config.scenes.push_back(std::move(*s));
        }
    }

    const QJsonValue prefsVal = obj.value(QStringLiteral("preferences"));
    if (prefsVal.isObject())
    {
        config.preferences = prefsVal.toObject();
    }

    if (!config.isValid(errorOut))
    {
        return std::nullopt;
    }
    return config;
}

} // namespace astro::workspace
