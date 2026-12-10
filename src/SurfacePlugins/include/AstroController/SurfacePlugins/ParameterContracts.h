#pragma once

#include <QByteArray>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QMap>
#include <QString>
#include <QVector>

#include <cstdint>
#include <optional>
#include <utility>
#include <variant>

namespace astro::plugins
{

enum class PluginErrorCode
{
    InvalidParameter,
    Unsupported,
    PermissionDenied,
    OwnershipExpired,
    GenerationMismatch,
    NotInitialized,
    OutcomeUnknown,
    UnknownAction,
    IndexOutOfRange,
    Stopped,
    InvalidTime,
    InvalidTransition
};

QString toQString(PluginErrorCode code);
std::optional<PluginErrorCode> pluginErrorCodeFromString(const QString& text);

struct PluginError
{
    PluginErrorCode code = PluginErrorCode::InvalidParameter;
    QString domainCode;
    QString message;
    QJsonObject fields;

    static PluginError make(
        PluginErrorCode code,
        QString domainCode = {},
        QString message = {},
        QJsonObject fields = {})
    {
        PluginError err;
        err.code = code;
        err.domainCode = domainCode.isEmpty() ? toQString(code) : std::move(domainCode);
        err.message = std::move(message);
        err.fields = std::move(fields);
        return err;
    }

    QString effectiveCode() const
    {
        return domainCode.isEmpty() ? toQString(code) : domainCode;
    }

    bool operator==(const PluginError& other) const = default;

    QJsonObject toJson() const;
    static std::optional<PluginError> fromJson(const QJsonObject& json);
};

template <typename T>
class Result
{
public:
    static Result ok(T value)
    {
        return Result(std::move(value));
    }

    static Result fail(PluginError error)
    {
        return Result(std::move(error));
    }

    bool isOk() const noexcept
    {
        return std::holds_alternative<T>(m_storage);
    }

    bool isError() const noexcept
    {
        return !isOk();
    }

    explicit operator bool() const noexcept
    {
        return isOk();
    }

    const T& value() const
    {
        return std::get<T>(m_storage);
    }

    T& value()
    {
        return std::get<T>(m_storage);
    }

    T&& takeValue()
    {
        return std::get<T>(std::move(m_storage));
    }

    const PluginError& error() const
    {
        return std::get<PluginError>(m_storage);
    }

private:
    explicit Result(T value)
        : m_storage(std::move(value))
    {
    }

    explicit Result(PluginError error)
        : m_storage(std::move(error))
    {
    }

    std::variant<T, PluginError> m_storage;
};

template <>
class Result<void>
{
public:
    static Result ok()
    {
        return Result();
    }

    static Result fail(PluginError error)
    {
        return Result(std::move(error));
    }

    bool isOk() const noexcept
    {
        return !m_error.has_value();
    }

    bool isError() const noexcept
    {
        return m_error.has_value();
    }

    explicit operator bool() const noexcept
    {
        return isOk();
    }

    const PluginError& error() const
    {
        return *m_error;
    }

private:
    Result() = default;

    explicit Result(PluginError error)
        : m_error(std::move(error))
    {
    }

    std::optional<PluginError> m_error;
};

enum class ParameterKind
{
    Continuous,
    Discrete,
    Toggle
};

QString toQString(ParameterKind kind);
std::optional<ParameterKind> parameterKindFromString(const QString& text);

struct ParameterDefinition
{
    QString id;
    QString name;
    QString group;
    QString unit;
    double minValue = 0.0;
    double maxValue = 1.0;
    double defaultValue = 0.0;
    ParameterKind kind = ParameterKind::Continuous;
    bool writable = true;
    bool externallyProtected = false;
    std::optional<double> step;

    double midpoint() const noexcept
    {
        return minValue + (maxValue - minValue) / 2.0;
    }

    Result<void> validate() const;

    /// Decision D3: optional step; zero-anchored grid including endpoints (minValue, maxValue);
    /// ties broken toward lower candidate; toggle midpoint boundary (>= midpoint -> maxValue).
    /// Non-finite input is rejected with PluginErrorCode::InvalidParameter.
    Result<double> clampValue(double value) const;

    Result<double> normalizedValue(double value) const;

    bool operator==(const ParameterDefinition& other) const = default;

    QJsonObject toJson() const;
    static Result<ParameterDefinition> fromJson(const QJsonObject& json);
};

enum class PluginSource
{
    Mock,
    Simulation,
    Hardware
};

QString toQString(PluginSource source);
std::optional<PluginSource> pluginSourceFromString(const QString& text);

enum class InputOrigin
{
    Hardware,
    Interface,
    Remote
};

QString toQString(InputOrigin origin);
std::optional<InputOrigin> inputOriginFromString(const QString& text);

enum class IndicatorSemantic
{
    Idle,
    Queued,
    Active,
    Attention,
    Done,
    Stopped,
    Fault
};

QString toQString(IndicatorSemantic semantic);
std::optional<IndicatorSemantic> indicatorSemanticFromString(const QString& text);

struct IndicatorState
{
    IndicatorSemantic semantic = IndicatorSemantic::Idle;
    std::optional<double> progress;

    bool operator==(const IndicatorState& other) const = default;

    QJsonObject toJson() const;
    static Result<IndicatorState> fromJson(const QJsonObject& json);
};

struct PluginManifest
{
    QString id;
    QString version;
    QString contractVersion = QStringLiteral("1.0");
    PluginSource source = PluginSource::Mock;

    bool operator==(const PluginManifest& other) const = default;

    QJsonObject toJson() const;
    static Result<PluginManifest> fromJson(const QJsonObject& json);
};

struct ActionReference
{
    QString pluginId;
    QString actionId;
    std::optional<int> index;

    bool operator==(const ActionReference& other) const = default;
};

struct ActionDescriptor
{
    QString id;
    QString nameKey;
    std::optional<int> indexCount;

    bool operator==(const ActionDescriptor& other) const = default;

    QJsonObject toJson() const;
    static Result<ActionDescriptor> fromJson(const QJsonObject& json);
};

struct IndicatorDescriptor
{
    QString id;
    QString nameKey;

    bool operator==(const IndicatorDescriptor& other) const = default;

    QJsonObject toJson() const;
    static Result<IndicatorDescriptor> fromJson(const QJsonObject& json);
};

struct SurfaceDescriptor
{
    QVector<ParameterDefinition> parameters;
    QVector<ActionDescriptor> actions;
    QVector<IndicatorDescriptor> indicators;

    bool operator==(const SurfaceDescriptor& other) const = default;

    QJsonObject toJson() const;
    static Result<SurfaceDescriptor> fromJson(const QJsonObject& json);
};

struct ParameterWrite
{
    QString id;
    double value = 0.0;
    InputOrigin origin = InputOrigin::Interface;

    bool operator==(const ParameterWrite& other) const = default;
};

struct PluginEvent
{
    QString code;
    QJsonObject fields;

    bool operator==(const PluginEvent& other) const = default;

    QJsonObject toJson() const;
    static Result<PluginEvent> fromJson(const QJsonObject& json);
};

struct PluginUpdate
{
    QVector<ParameterWrite> parameterWrites;
    QMap<QString, IndicatorState> indicators;
    QVector<PluginEvent> events;

    bool operator==(const PluginUpdate& other) const = default;
};

struct PluginSnapshot
{
    bool isStarted = false;
    QMap<QString, IndicatorState> indicators;

    bool operator==(const PluginSnapshot& other) const = default;

    QJsonObject toJson() const;
};

struct PluginInput
{
    enum class Kind
    {
        Start,
        Stop,
        Advance,
        Invoke,
        ParameterChanged
    };

    Kind kind = Kind::Advance;
    ActionReference action;
    QString parameterId;
    double value = 0.0;
    InputOrigin origin = InputOrigin::Interface;

    static PluginInput start()
    {
        PluginInput input;
        input.kind = Kind::Start;
        return input;
    }

    static PluginInput stop()
    {
        PluginInput input;
        input.kind = Kind::Stop;
        return input;
    }

    static PluginInput advance()
    {
        PluginInput input;
        input.kind = Kind::Advance;
        return input;
    }

    static PluginInput invoke(ActionReference ref, InputOrigin origin)
    {
        PluginInput input;
        input.kind = Kind::Invoke;
        input.action = std::move(ref);
        input.origin = origin;
        return input;
    }

    static PluginInput parameterChanged(QString parameterId, double value, InputOrigin origin)
    {
        PluginInput input;
        input.kind = Kind::ParameterChanged;
        input.parameterId = std::move(parameterId);
        input.value = value;
        input.origin = origin;
        return input;
    }
};

struct RemoteToolDescriptor
{
    QString name;
    QString description;
    QJsonObject inputSchema;
    QJsonObject outputSchema;
    bool isMutation = false;

    bool operator==(const RemoteToolDescriptor& other) const = default;

    QJsonObject toJson() const;
};

class ControlPlugin
{
public:
    virtual ~ControlPlugin() = default;

    virtual PluginManifest manifest() const = 0;
    virtual SurfaceDescriptor surface() const = 0;
    virtual PluginSnapshot snapshot() const = 0;
    virtual QVector<RemoteToolDescriptor> tools() const
    {
        return {};
    }

    virtual Result<PluginUpdate> handle(const PluginInput& input, double timeSec) = 0;
    virtual Result<QJsonObject> callTool(
        const QString& name,
        const QJsonObject& arguments,
        double timeSec);
};

// Deterministic JSON & identifier utilities
QByteArray canonicalJson(const QJsonValue& value);
QString fnv1a64Hex(const QByteArray& bytes);
bool isValidPluginIdentifier(const QString& value);
bool isValidControlIdentifier(const QString& value);
std::optional<qint64> exactInt64(const QJsonValue& value);
std::optional<double> finiteDouble(const QJsonValue& value);
QJsonValue normalizeJsonValue(const QJsonValue& value);
bool jsonValuesEqual(const QJsonValue& lhs, const QJsonValue& rhs);

} // namespace astro::plugins
