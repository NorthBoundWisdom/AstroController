#include "AstroController/ConsoleWorkspace/ConsoleWorkspace.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>
#include <cmath>

namespace astro::workspace
{

ConsoleWorkspace::ConsoleWorkspace(QObject* parent)
    : QObject(parent)
{
}

ConsoleWorkspace::ConsoleWorkspace(const ConsoleWorkspaceProfile& profile, QObject* parent)
    : QObject(parent)
    , profile_(profile)
{
    config_.deviceId = profile.deviceId;
    config_.bindings = profile.defaultBindings;
}

void ConsoleWorkspace::setProfile(const ConsoleWorkspaceProfile& profile, bool resetToDefaults)
{
    profile_ = profile;
    if (resetToDefaults)
    {
        ConsoleConfiguration fresh;
        fresh.version = 1;
        fresh.deviceId = profile.deviceId;
        fresh.bindings = profile.defaultBindings;
        config_ = std::move(fresh);
        currentValues_.clear();
        clearUndoHistory();
        emit bindingsChanged();
        emit macrosChanged();
        emit scenesChanged();
        emit activeSceneChanged(config_.activeSceneId);
        emit valuesChanged();
        emit configurationChanged();
    }
    else if (config_.deviceId.isEmpty())
    {
        config_.deviceId = profile.deviceId;
    }
}

bool ConsoleWorkspace::setConfiguration(const ConsoleConfiguration& config, QString* errorOut)
{
    if (!config.isValid(errorOut))
    {
        return false;
    }

    pushUndoSnapshot();
    config_ = config;
    emit bindingsChanged();
    emit macrosChanged();
    emit scenesChanged();
    emit activeSceneChanged(config_.activeSceneId);
    emit configurationChanged();
    return true;
}

std::optional<double> ConsoleWorkspace::valueFor(const QString& key) const
{
    const auto it = currentValues_.constFind(key);
    if (it == currentValues_.constEnd())
    {
        return std::nullopt;
    }
    return it.value();
}

bool ConsoleWorkspace::setValue(const QString& key, double value, QString* errorOut)
{
    if (!isValidNameOrId(key))
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Invalid value key");
        }
        return false;
    }
    if (!std::isfinite(value))
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Value must be finite");
        }
        return false;
    }

    const auto existing = currentValues_.constFind(key);
    if (existing != currentValues_.constEnd() && existing.value() == value)
    {
        return true;
    }

    pushUndoSnapshot();
    currentValues_.insert(key, value);
    emit valuesChanged();
    return true;
}

std::optional<ControlBinding> ConsoleWorkspace::bindingForControl(const QString& controlId) const
{
    const auto it = std::find_if(
        config_.bindings.cbegin(),
        config_.bindings.cend(),
        [&controlId](const ControlBinding& b) { return b.controlId == controlId; });
    if (it == config_.bindings.cend())
    {
        return std::nullopt;
    }
    return *it;
}

bool ConsoleWorkspace::upsertBinding(const ControlBinding& binding, QString* errorOut)
{
    if (!binding.isValid(errorOut))
    {
        return false;
    }

    pushUndoSnapshot();
    const auto it = std::find_if(
        config_.bindings.begin(),
        config_.bindings.end(),
        [&binding](const ControlBinding& existing) { return existing.controlId == binding.controlId; });

    if (it != config_.bindings.end())
    {
        *it = binding;
    }
    else
    {
        config_.bindings.push_back(binding);
    }

    emit bindingsChanged();
    emit configurationChanged();
    return true;
}

bool ConsoleWorkspace::removeBinding(const QString& controlId, QString* errorOut)
{
    const auto it = std::find_if(
        config_.bindings.begin(),
        config_.bindings.end(),
        [&controlId](const ControlBinding& existing) { return existing.controlId == controlId; });

    if (it == config_.bindings.end())
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Binding not found for controlId: %1").arg(controlId);
        }
        return false;
    }

    pushUndoSnapshot();
    config_.bindings.erase(it);
    emit bindingsChanged();
    emit configurationChanged();
    return true;
}

std::optional<MacroDefinition> ConsoleWorkspace::macroById(const QString& macroId) const
{
    const auto it = std::find_if(
        config_.macros.cbegin(),
        config_.macros.cend(),
        [&macroId](const MacroDefinition& m) { return m.id == macroId; });
    if (it == config_.macros.cend())
    {
        return std::nullopt;
    }
    return *it;
}

bool ConsoleWorkspace::upsertMacro(const MacroDefinition& macro, QString* errorOut)
{
    if (!macro.isValid(errorOut))
    {
        return false;
    }

    pushUndoSnapshot();
    const auto it = std::find_if(
        config_.macros.begin(),
        config_.macros.end(),
        [&macro](const MacroDefinition& existing) { return existing.id == macro.id; });

    if (it != config_.macros.end())
    {
        *it = macro;
    }
    else
    {
        config_.macros.push_back(macro);
    }

    emit macrosChanged();
    emit configurationChanged();
    return true;
}

bool ConsoleWorkspace::removeMacro(const QString& macroId, QString* errorOut)
{
    const auto it = std::find_if(
        config_.macros.begin(),
        config_.macros.end(),
        [&macroId](const MacroDefinition& existing) { return existing.id == macroId; });

    if (it == config_.macros.end())
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Macro not found: %1").arg(macroId);
        }
        return false;
    }

    pushUndoSnapshot();
    config_.macros.erase(it);
    emit macrosChanged();
    emit configurationChanged();
    return true;
}

std::optional<ConsoleScene> ConsoleWorkspace::sceneById(const QString& sceneId) const
{
    const auto it = std::find_if(
        config_.scenes.cbegin(),
        config_.scenes.cend(),
        [&sceneId](const ConsoleScene& s) { return s.id == sceneId; });
    if (it == config_.scenes.cend())
    {
        return std::nullopt;
    }
    return *it;
}

bool ConsoleWorkspace::saveScene(const QString& sceneId, const QString& name, QString* errorOut)
{
    ConsoleScene scene;
    scene.id = sceneId;
    scene.name = name;
    scene.values = currentValues_;
    return saveScene(scene, errorOut);
}

bool ConsoleWorkspace::saveScene(const ConsoleScene& scene, QString* errorOut)
{
    if (!scene.isValid(errorOut))
    {
        return false;
    }

    pushUndoSnapshot();
    const auto it = std::find_if(
        config_.scenes.begin(),
        config_.scenes.end(),
        [&scene](const ConsoleScene& existing) { return existing.id == scene.id; });

    if (it != config_.scenes.end())
    {
        *it = scene;
    }
    else
    {
        config_.scenes.push_back(scene);
    }

    config_.activeSceneId = scene.id;
    emit scenesChanged();
    emit activeSceneChanged(config_.activeSceneId);
    emit configurationChanged();
    return true;
}

bool ConsoleWorkspace::recallScene(const QString& sceneId, QString* errorOut)
{
    const auto scene = sceneById(sceneId);
    if (!scene.has_value())
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Scene not found: %1").arg(sceneId);
        }
        return false;
    }

    pushUndoSnapshot();
    for (auto it = scene->values.cbegin(); it != scene->values.cend(); ++it)
    {
        currentValues_.insert(it.key(), it.value());
    }
    config_.activeSceneId = scene->id;

    emit valuesChanged();
    emit activeSceneChanged(config_.activeSceneId);
    emit configurationChanged();
    return true;
}

bool ConsoleWorkspace::removeScene(const QString& sceneId, QString* errorOut)
{
    const auto it = std::find_if(
        config_.scenes.begin(),
        config_.scenes.end(),
        [&sceneId](const ConsoleScene& existing) { return existing.id == sceneId; });

    if (it == config_.scenes.end())
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Scene not found: %1").arg(sceneId);
        }
        return false;
    }

    pushUndoSnapshot();
    config_.scenes.erase(it);
    if (config_.activeSceneId == sceneId)
    {
        config_.activeSceneId.clear();
        emit activeSceneChanged(config_.activeSceneId);
    }

    emit scenesChanged();
    emit configurationChanged();
    return true;
}

void ConsoleWorkspace::setPreferences(const QJsonObject& preferences)
{
    if (config_.preferences == preferences)
    {
        return;
    }
    pushUndoSnapshot();
    config_.preferences = preferences;
    emit configurationChanged();
}

bool ConsoleWorkspace::undo()
{
    if (undoStack_.empty())
    {
        return false;
    }

    redoStack_.push_back(Snapshot{config_, currentValues_});
    if (static_cast<int>(redoStack_.size()) > kMaxUndoDepth)
    {
        redoStack_.pop_front();
    }

    Snapshot previous = std::move(undoStack_.back());
    undoStack_.pop_back();
    config_ = std::move(previous.config);
    currentValues_ = std::move(previous.values);

    emit bindingsChanged();
    emit macrosChanged();
    emit scenesChanged();
    emit activeSceneChanged(config_.activeSceneId);
    emit valuesChanged();
    emit configurationChanged();
    emit undoRedoStateChanged();
    return true;
}

bool ConsoleWorkspace::redo()
{
    if (redoStack_.empty())
    {
        return false;
    }

    undoStack_.push_back(Snapshot{config_, currentValues_});
    if (static_cast<int>(undoStack_.size()) > kMaxUndoDepth)
    {
        undoStack_.pop_front();
    }

    Snapshot next = std::move(redoStack_.back());
    redoStack_.pop_back();
    config_ = std::move(next.config);
    currentValues_ = std::move(next.values);

    emit bindingsChanged();
    emit macrosChanged();
    emit scenesChanged();
    emit activeSceneChanged(config_.activeSceneId);
    emit valuesChanged();
    emit configurationChanged();
    emit undoRedoStateChanged();
    return true;
}

void ConsoleWorkspace::clearUndoHistory()
{
    const bool hadEntries = !undoStack_.empty() || !redoStack_.empty();
    undoStack_.clear();
    redoStack_.clear();
    if (hadEntries)
    {
        emit undoRedoStateChanged();
    }
}

QJsonObject ConsoleWorkspace::toJson() const
{
    QJsonObject valuesObj;
    for (auto it = currentValues_.cbegin(); it != currentValues_.cend(); ++it)
    {
        valuesObj.insert(it.key(), it.value());
    }

    QJsonObject obj;
    obj.insert(QStringLiteral("version"), 1);
    obj.insert(QStringLiteral("configuration"), config_.toJson());
    obj.insert(QStringLiteral("values"), valuesObj);
    return obj;
}

bool ConsoleWorkspace::fromJson(const QJsonObject& obj, QString* errorOut)
{
    if (obj.value(QStringLiteral("version")).toInt(1) != 1)
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Unsupported workspace document version");
        }
        return false;
    }

    const QJsonValue configVal = obj.value(QStringLiteral("configuration"));
    const QJsonObject configObj = configVal.isObject() ? configVal.toObject() : obj;
    auto parsedConfig = ConsoleConfiguration::fromJson(configObj, errorOut);
    if (!parsedConfig.has_value())
    {
        return false;
    }

    QMap<QString, double> parsedValues;
    const QJsonValue valuesVal = obj.value(QStringLiteral("values"));
    if (valuesVal.isObject())
    {
        const QJsonObject valuesObj = valuesVal.toObject();
        for (auto it = valuesObj.constBegin(); it != valuesObj.constEnd(); ++it)
        {
            if (!isValidNameOrId(it.key()) || !it.value().isDouble()
                || !std::isfinite(it.value().toDouble()))
            {
                if (errorOut != nullptr)
                {
                    *errorOut = QStringLiteral("Invalid stored value entry for key: %1")
                                    .arg(it.key());
                }
                return false;
            }
            parsedValues.insert(it.key(), it.value().toDouble());
        }
    }

    config_ = std::move(*parsedConfig);
    currentValues_ = std::move(parsedValues);
    clearUndoHistory();

    emit bindingsChanged();
    emit macrosChanged();
    emit scenesChanged();
    emit activeSceneChanged(config_.activeSceneId);
    emit valuesChanged();
    emit configurationChanged();
    return true;
}

void ConsoleWorkspace::pushUndoSnapshot()
{
    undoStack_.push_back(Snapshot{config_, currentValues_});
    if (static_cast<int>(undoStack_.size()) > kMaxUndoDepth)
    {
        undoStack_.pop_front();
    }
    redoStack_.clear();
    emit undoRedoStateChanged();
}

ConsoleWorkspaceStore::ConsoleWorkspaceStore(QString filePath)
    : filePath_(std::move(filePath))
{
}

ConsoleWorkspaceStore ConsoleWorkspaceStore::standardStore(const QString& directoryName)
{
    QString baseDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    if (baseDir.isEmpty())
    {
        baseDir = QDir::homePath() + QStringLiteral("/.config");
    }
    const QString fullPath =
        QDir(baseDir).filePath(directoryName + QStringLiteral("/workspace.json"));
    return ConsoleWorkspaceStore(fullPath);
}

bool ConsoleWorkspaceStore::save(
    const ConsoleConfiguration& config,
    const QMap<QString, double>& values,
    QString* errorOut) const
{
    if (!config.isValid(errorOut))
    {
        return false;
    }

    QJsonObject valuesObj;
    for (auto it = values.cbegin(); it != values.cend(); ++it)
    {
        if (!isValidNameOrId(it.key()) || !std::isfinite(it.value()))
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("Invalid value entry in workspace store");
            }
            return false;
        }
        valuesObj.insert(it.key(), it.value());
    }

    QJsonObject docObj;
    docObj.insert(QStringLiteral("version"), 1);
    docObj.insert(QStringLiteral("configuration"), config.toJson());
    docObj.insert(QStringLiteral("values"), valuesObj);

    const QByteArray payload = QJsonDocument(docObj).toJson(QJsonDocument::Indented);
    if (payload.size() > kMaxConfigurationBytes)
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Workspace configuration exceeds maximum file size");
        }
        return false;
    }

    const QFileInfo fi(filePath_);
    if (!fi.dir().exists() && !QDir().mkpath(fi.dir().absolutePath()))
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Failed to create workspace config directory: %1")
                            .arg(fi.dir().absolutePath());
        }
        return false;
    }

    QSaveFile saveFile(filePath_);
    if (!saveFile.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Failed to open workspace file for saving: %1")
                            .arg(saveFile.errorString());
        }
        return false;
    }

    if (saveFile.write(payload) != payload.size() || !saveFile.commit())
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Failed to commit workspace file: %1")
                            .arg(saveFile.errorString());
        }
        return false;
    }

    return true;
}

bool ConsoleWorkspaceStore::save(const ConsoleWorkspace& workspace, QString* errorOut) const
{
    return save(workspace.configuration(), workspace.currentValues(), errorOut);
}

bool ConsoleWorkspaceStore::load(
    ConsoleConfiguration* configOut,
    QMap<QString, double>* valuesOut,
    QString* errorOut) const
{
    const QFileInfo fi(filePath_);
    if (!fi.exists() || !fi.isFile())
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Workspace file does not exist: %1").arg(filePath_);
        }
        return false;
    }

    if (fi.size() > kMaxConfigurationBytes)
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Workspace file exceeds maximum size limit");
        }
        return false;
    }

    QFile file(filePath_);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Failed to open workspace file: %1")
                            .arg(file.errorString());
        }
        return false;
    }

    const QByteArray raw = file.read(kMaxConfigurationBytes + 1);
    if (raw.size() > kMaxConfigurationBytes)
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Workspace file exceeds maximum size limit");
        }
        return false;
    }

    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(raw, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject())
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Failed to parse workspace JSON: %1")
                            .arg(parseError.errorString());
        }
        return false;
    }

    const QJsonObject root = doc.object();
    if (root.value(QStringLiteral("version")).toInt(1) != 1)
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Unsupported workspace file version");
        }
        return false;
    }

    const QJsonObject configObj = root.value(QStringLiteral("configuration")).isObject()
        ? root.value(QStringLiteral("configuration")).toObject()
        : root;

    auto config = ConsoleConfiguration::fromJson(configObj, errorOut);
    if (!config.has_value())
    {
        return false;
    }

    QMap<QString, double> values;
    if (root.value(QStringLiteral("values")).isObject())
    {
        const QJsonObject valuesObj = root.value(QStringLiteral("values")).toObject();
        for (auto it = valuesObj.constBegin(); it != valuesObj.constEnd(); ++it)
        {
            if (!isValidNameOrId(it.key()) || !it.value().isDouble()
                || !std::isfinite(it.value().toDouble()))
            {
                if (errorOut != nullptr)
                {
                    *errorOut = QStringLiteral("Invalid value entry in workspace file");
                }
                return false;
            }
            values.insert(it.key(), it.value().toDouble());
        }
    }

    if (configOut != nullptr)
    {
        *configOut = std::move(*config);
    }
    if (valuesOut != nullptr)
    {
        *valuesOut = std::move(values);
    }
    return true;
}

bool ConsoleWorkspaceStore::loadInto(ConsoleWorkspace& workspace, QString* errorOut) const
{
    ConsoleConfiguration config;
    QMap<QString, double> values;
    if (!load(&config, &values, errorOut))
    {
        return false;
    }

    QJsonObject doc;
    doc.insert(QStringLiteral("version"), 1);
    doc.insert(QStringLiteral("configuration"), config.toJson());
    QJsonObject valuesObj;
    for (auto it = values.cbegin(); it != values.cend(); ++it)
    {
        valuesObj.insert(it.key(), it.value());
    }
    doc.insert(QStringLiteral("values"), valuesObj);
    return workspace.fromJson(doc, errorOut);
}

} // namespace astro::workspace
