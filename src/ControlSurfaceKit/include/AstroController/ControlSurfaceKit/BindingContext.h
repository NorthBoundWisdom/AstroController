#pragma once

#include "AstroController/ControlSurfaceKit/DeviceContracts.h"

#include <QHash>
#include <QJsonObject>
#include <QString>
#include <QStringView>
#include <QVector>
#include <QtTypes>

#include <list>
#include <optional>

namespace astro::kit
{

/// Configuration-level binding rule referencing an opaque target ID.
/// Business parameter definitions and action payloads stay outside ControlSurfaceKit.
struct BindingRule
{
    QString ruleId;
    QString controlId;
    QString layer;
    QString mode;
    std::optional<InputKind> inputKind;
    QString targetId;
    bool enabled = true;

    bool isValid() const noexcept;
    bool matches(QStringView queryControlId, QStringView queryLayer = {},
                 QStringView queryMode = {},
                 std::optional<InputKind> queryKind = std::nullopt) const noexcept;

    bool operator==(const BindingRule& other) const = default;

    QJsonObject toJson() const;
    static std::optional<BindingRule> fromJson(const QJsonObject& object);
};

/// Ordered first-match binding lookup across control, layer, mode, and optional input kind.
/// Preserves exact caller rule order while indexing by controlId for O(1) bucket selection.
class BindingContext
{
public:
    BindingContext() = default;
    explicit BindingContext(DeviceContext context, QVector<BindingRule> rules = {});

    const DeviceContext& context() const noexcept;
    void setContext(DeviceContext context);

    const QVector<BindingRule>& rules() const noexcept;
    qsizetype ruleCount() const noexcept;
    bool isEmpty() const noexcept;

    bool addRule(BindingRule rule);
    bool removeRule(QStringView ruleId);
    void setRules(QVector<BindingRule> rules);
    void clear();

    std::optional<BindingRule> resolve(QStringView controlId, QStringView layer = {},
                                       QStringView mode = {},
                                       std::optional<InputKind> inputKind = std::nullopt) const;

    std::optional<QString> resolveTarget(QStringView controlId, QStringView layer = {},
                                         QStringView mode = {},
                                         std::optional<InputKind> inputKind = std::nullopt) const;

    QVector<BindingRule> resolveAll(QStringView controlId, QStringView layer = {},
                                    QStringView mode = {},
                                    std::optional<InputKind> inputKind = std::nullopt) const;

    bool operator==(const BindingContext& other) const noexcept;

private:
    void rebuildIndex();

    DeviceContext context_;
    QVector<BindingRule> rules_;
    QHash<QString, QVector<qsizetype>> controlIndex_;
};

/// Metadata tracked for each resource registered in ContextResourceIndex.
struct ContextResourceEntry
{
    QString resourceId;
    QString ownerId;
    QString scopeKey;
    quint64 generation = 0;

    bool isValid() const noexcept;
    bool operator==(const ContextResourceEntry& other) const = default;
};

/// Fast O(1) resource lookup and ownership index preserving deterministic registration order.
/// Replacing an existing resource updates it in place without moving it behind later resources.
class ContextResourceIndex
{
public:
    ContextResourceIndex() = default;
    ContextResourceIndex(const ContextResourceIndex& other);
    ContextResourceIndex& operator=(const ContextResourceIndex& other);
    ContextResourceIndex(ContextResourceIndex&& other) noexcept = default;
    ContextResourceIndex& operator=(ContextResourceIndex&& other) noexcept = default;
    ~ContextResourceIndex() = default;

    qsizetype count() const noexcept;
    bool isEmpty() const noexcept;

    bool contains(const QString& resourceId) const;
    std::optional<ContextResourceEntry> find(const QString& resourceId) const;
    std::optional<QString> ownerOf(const QString& resourceId) const;
    std::optional<QString> scopeOf(const QString& resourceId) const;

    /// Inserts a new resource at the back or updates an existing one in place.
    /// Returns false without mutation if resourceId is empty.
    bool upsert(ContextResourceEntry entry);
    bool upsert(QString resourceId, QString ownerId, QString scopeKey = {}, quint64 generation = 0);

    bool remove(const QString& resourceId);
    QVector<QString> removeFirst(qsizetype count);
    QVector<QString> removeByOwner(QStringView ownerId);
    QVector<QString> invalidateScope(QStringView currentScopeKey);
    QVector<QString> invalidateGeneration(quint64 currentGeneration);
    QVector<QString> clear();

    QVector<QString> orderedIds() const;
    QVector<QString> resourcesByOwner(QStringView ownerId) const;

    bool operator==(const ContextResourceIndex& other) const;

private:
    using EntryList = std::list<ContextResourceEntry>;
    using EntryIter = EntryList::iterator;

    void rebuildLookup();

    EntryList entries_;
    QHash<QString, EntryIter> byId_;
};

} // namespace astro::kit
