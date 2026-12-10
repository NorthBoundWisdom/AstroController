#pragma once

#include <QJsonObject>
#include <QMap>
#include <QString>

#include <cstddef>
#include <optional>
#include <vector>

namespace astro::workspace
{

inline constexpr int kMaxMacroSteps = 64;
inline constexpr int kMaxUndoDepth = 64;
inline constexpr qint64 kMaxConfigurationBytes = 4 * 1024 * 1024;

/// Validates a non-empty trimmed identifier or display name (1..64 chars, no control characters).
bool isValidNameOrId(const QString& text);

struct ControlBinding
{
    QString controlId;
    QString parameterId;
    QString label;
    double minValue = 0.0;
    double maxValue = 1.0;
    bool inverted = false;
    int channel = 1;

    bool isValid(QString* errorOut = nullptr) const;
    QJsonObject toJson() const;
    static std::optional<ControlBinding> fromJson(
        const QJsonObject& obj,
        QString* errorOut = nullptr);

    bool operator==(const ControlBinding& other) const = default;
};

struct MacroStep
{
    QString targetControlId;
    double value = 0.0;
    int delayMs = 0;

    bool isValid(QString* errorOut = nullptr) const;
    QJsonObject toJson() const;
    static std::optional<MacroStep> fromJson(const QJsonObject& obj, QString* errorOut = nullptr);

    bool operator==(const MacroStep& other) const = default;
};

struct MacroDefinition
{
    QString id;
    QString name;
    std::vector<MacroStep> steps;

    bool isValid(QString* errorOut = nullptr) const;
    QJsonObject toJson() const;
    static std::optional<MacroDefinition> fromJson(
        const QJsonObject& obj,
        QString* errorOut = nullptr);

    bool operator==(const MacroDefinition& other) const = default;
};

struct ConsoleScene
{
    QString id;
    QString name;
    QMap<QString, double> values;

    bool isValid(QString* errorOut = nullptr) const;
    QJsonObject toJson() const;
    static std::optional<ConsoleScene> fromJson(
        const QJsonObject& obj,
        QString* errorOut = nullptr);

    bool operator==(const ConsoleScene& other) const = default;
};

struct ConsoleWorkspaceProfile
{
    QString deviceId;
    QString displayName;
    std::vector<ControlBinding> defaultBindings;

    bool isValid(QString* errorOut = nullptr) const;
    QJsonObject toJson() const;
    static std::optional<ConsoleWorkspaceProfile> fromJson(
        const QJsonObject& obj,
        QString* errorOut = nullptr);

    bool operator==(const ConsoleWorkspaceProfile& other) const = default;
};

struct ConsoleConfiguration
{
    int version = 1;
    QString deviceId;
    QString activeSceneId;
    std::vector<ControlBinding> bindings;
    std::vector<MacroDefinition> macros;
    std::vector<ConsoleScene> scenes;
    QJsonObject preferences;

    bool isValid(QString* errorOut = nullptr) const;
    QJsonObject toJson() const;
    static std::optional<ConsoleConfiguration> fromJson(
        const QJsonObject& obj,
        QString* errorOut = nullptr);

    bool operator==(const ConsoleConfiguration& other) const = default;
};

} // namespace astro::workspace
