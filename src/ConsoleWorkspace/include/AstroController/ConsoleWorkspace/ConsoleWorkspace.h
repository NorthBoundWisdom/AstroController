#pragma once

#include "AstroController/ConsoleWorkspace/WorkspaceModels.h"

#include <QJsonObject>
#include <QMap>
#include <QObject>
#include <QString>

#include <deque>
#include <optional>
#include <vector>

namespace astro::workspace
{

/// Host-side workspace model managing control bindings, macros (<= 64 steps), scenes,
/// live snapshot values, bounded undo/redo history, and JSON serialization.
/// Never issues actuator or motor commands.
class ConsoleWorkspace : public QObject
{
    Q_OBJECT

public:
    explicit ConsoleWorkspace(QObject* parent = nullptr);
    explicit ConsoleWorkspace(const ConsoleWorkspaceProfile& profile, QObject* parent = nullptr);

    const ConsoleWorkspaceProfile& profile() const noexcept { return profile_; }
    void setProfile(const ConsoleWorkspaceProfile& profile, bool resetToDefaults = false);

    const ConsoleConfiguration& configuration() const noexcept { return config_; }
    bool setConfiguration(const ConsoleConfiguration& config, QString* errorOut = nullptr);

    // Live host-side values (used for scene snapshots and recalls)
    const QMap<QString, double>& currentValues() const noexcept { return currentValues_; }
    std::optional<double> valueFor(const QString& key) const;
    bool setValue(const QString& key, double value, QString* errorOut = nullptr);

    // Binding CRUD
    const std::vector<ControlBinding>& bindings() const noexcept { return config_.bindings; }
    std::optional<ControlBinding> bindingForControl(const QString& controlId) const;
    bool upsertBinding(const ControlBinding& binding, QString* errorOut = nullptr);
    bool removeBinding(const QString& controlId, QString* errorOut = nullptr);

    // Macro CRUD (enforces 1..64 steps)
    const std::vector<MacroDefinition>& macros() const noexcept { return config_.macros; }
    std::optional<MacroDefinition> macroById(const QString& macroId) const;
    bool upsertMacro(const MacroDefinition& macro, QString* errorOut = nullptr);
    bool removeMacro(const QString& macroId, QString* errorOut = nullptr);

    // Scene CRUD & recall
    const std::vector<ConsoleScene>& scenes() const noexcept { return config_.scenes; }
    std::optional<ConsoleScene> sceneById(const QString& sceneId) const;
    QString activeSceneId() const { return config_.activeSceneId; }
    bool saveScene(const QString& sceneId, const QString& name, QString* errorOut = nullptr);
    bool saveScene(const ConsoleScene& scene, QString* errorOut = nullptr);
    bool recallScene(const QString& sceneId, QString* errorOut = nullptr);
    bool removeScene(const QString& sceneId, QString* errorOut = nullptr);

    // Preferences
    QJsonObject preferences() const { return config_.preferences; }
    void setPreferences(const QJsonObject& preferences);

    // Bounded undo/redo stack (up to kMaxUndoDepth = 64 entries)
    bool canUndo() const noexcept { return !undoStack_.empty(); }
    bool canRedo() const noexcept { return !redoStack_.empty(); }
    int undoCount() const noexcept { return static_cast<int>(undoStack_.size()); }
    int redoCount() const noexcept { return static_cast<int>(redoStack_.size()); }
    bool undo();
    bool redo();
    void clearUndoHistory();

    // Serialization
    QJsonObject toJson() const;
    bool fromJson(const QJsonObject& obj, QString* errorOut = nullptr);

signals:
    void configurationChanged();
    void bindingsChanged();
    void macrosChanged();
    void scenesChanged();
    void activeSceneChanged(const QString& sceneId);
    void valuesChanged();
    void undoRedoStateChanged();

private:
    struct Snapshot
    {
        ConsoleConfiguration config;
        QMap<QString, double> values;
    };

    void pushUndoSnapshot();

    ConsoleWorkspaceProfile profile_;
    ConsoleConfiguration config_;
    QMap<QString, double> currentValues_;
    std::deque<Snapshot> undoStack_;
    std::deque<Snapshot> redoStack_;
};

/// Persists workspace configuration and values as JSON under QStandardPaths::AppConfigLocation
/// or an explicit file path (for deterministic tests).
class ConsoleWorkspaceStore
{
public:
    explicit ConsoleWorkspaceStore(QString filePath);

    static ConsoleWorkspaceStore standardStore(
        const QString& directoryName = QStringLiteral("AstroController"));

    const QString& filePath() const noexcept { return filePath_; }

    bool save(
        const ConsoleConfiguration& config,
        const QMap<QString, double>& values = {},
        QString* errorOut = nullptr) const;

    bool save(const ConsoleWorkspace& workspace, QString* errorOut = nullptr) const;

    bool load(
        ConsoleConfiguration* configOut,
        QMap<QString, double>* valuesOut = nullptr,
        QString* errorOut = nullptr) const;

    bool loadInto(ConsoleWorkspace& workspace, QString* errorOut = nullptr) const;

private:
    QString filePath_;
};

} // namespace astro::workspace
