#include "AstroController/ControlSurfaceKit/BindingContext.h"

#include <QJsonValue>

#include <algorithm>

namespace astro::kit
{

bool BindingRule::isValid() const noexcept
{
    return !controlId.isEmpty() && !targetId.isEmpty();
}

bool BindingRule::matches(QStringView queryControlId, QStringView queryLayer, QStringView queryMode,
                          std::optional<InputKind> queryKind) const noexcept
{
    if (!enabled || !isValid())
    {
        return false;
    }
    if (controlId != queryControlId)
    {
        return false;
    }
    if (!layer.isEmpty() && layer != queryLayer)
    {
        return false;
    }
    if (!mode.isEmpty() && mode != queryMode)
    {
        return false;
    }
    if (inputKind.has_value())
    {
        if (!queryKind.has_value() || *inputKind != *queryKind)
        {
            return false;
        }
    }
    return true;
}

QJsonObject BindingRule::toJson() const
{
    QJsonObject object;
    object.insert(QStringLiteral("ruleId"), ruleId);
    object.insert(QStringLiteral("controlId"), controlId);
    object.insert(QStringLiteral("layer"), layer);
    object.insert(QStringLiteral("mode"), mode);
    if (inputKind.has_value())
    {
        object.insert(QStringLiteral("inputKind"), inputKindToString(*inputKind));
    }
    else
    {
        object.insert(QStringLiteral("inputKind"), QJsonValue::Null);
    }
    object.insert(QStringLiteral("targetId"), targetId);
    object.insert(QStringLiteral("enabled"), enabled);
    return object;
}

std::optional<BindingRule> BindingRule::fromJson(const QJsonObject& object)
{
    const QJsonValue controlVal = object.value(QStringLiteral("controlId"));
    const QJsonValue targetVal = object.value(QStringLiteral("targetId"));
    if (!controlVal.isString() || !targetVal.isString())
    {
        return std::nullopt;
    }

    BindingRule rule;
    rule.controlId = controlVal.toString();
    rule.targetId = targetVal.toString();

    const QJsonValue ruleIdVal = object.value(QStringLiteral("ruleId"));
    if (ruleIdVal.isString())
    {
        rule.ruleId = ruleIdVal.toString();
    }
    else if (!ruleIdVal.isUndefined() && !ruleIdVal.isNull())
    {
        return std::nullopt;
    }

    const QJsonValue layerVal = object.value(QStringLiteral("layer"));
    if (layerVal.isString())
    {
        rule.layer = layerVal.toString();
    }
    else if (!layerVal.isUndefined() && !layerVal.isNull())
    {
        return std::nullopt;
    }

    const QJsonValue modeVal = object.value(QStringLiteral("mode"));
    if (modeVal.isString())
    {
        rule.mode = modeVal.toString();
    }
    else if (!modeVal.isUndefined() && !modeVal.isNull())
    {
        return std::nullopt;
    }

    const QJsonValue kindVal = object.value(QStringLiteral("inputKind"));
    if (kindVal.isString())
    {
        const auto parsedKind = inputKindFromString(kindVal.toString());
        if (!parsedKind.has_value())
        {
            return std::nullopt;
        }
        rule.inputKind = *parsedKind;
    }
    else if (!kindVal.isUndefined() && !kindVal.isNull())
    {
        return std::nullopt;
    }

    const QJsonValue enabledVal = object.value(QStringLiteral("enabled"));
    if (enabledVal.isBool())
    {
        rule.enabled = enabledVal.toBool();
    }
    else if (!enabledVal.isUndefined())
    {
        return std::nullopt;
    }

    if (!rule.isValid())
    {
        return std::nullopt;
    }
    return rule;
}

BindingContext::BindingContext(DeviceContext context, QVector<BindingRule> rules)
    : context_(std::move(context))
{
    setRules(std::move(rules));
}

const DeviceContext& BindingContext::context() const noexcept
{
    return context_;
}

void BindingContext::setContext(DeviceContext context)
{
    context_ = std::move(context);
}

const QVector<BindingRule>& BindingContext::rules() const noexcept
{
    return rules_;
}

qsizetype BindingContext::ruleCount() const noexcept
{
    return rules_.size();
}

bool BindingContext::isEmpty() const noexcept
{
    return rules_.isEmpty();
}

bool BindingContext::addRule(BindingRule rule)
{
    if (!rule.isValid())
    {
        return false;
    }
    const qsizetype index = rules_.size();
    controlIndex_[rule.controlId].push_back(index);
    rules_.push_back(std::move(rule));
    return true;
}

bool BindingContext::removeRule(QStringView ruleId)
{
    if (ruleId.isEmpty())
    {
        return false;
    }
    const auto it = std::find_if(rules_.begin(), rules_.end(), [ruleId](const BindingRule& rule)
                                 { return rule.ruleId == ruleId; });
    if (it == rules_.end())
    {
        return false;
    }
    rules_.erase(it);
    rebuildIndex();
    return true;
}

void BindingContext::setRules(QVector<BindingRule> rules)
{
    rules_.clear();
    rules_.reserve(rules.size());
    for (BindingRule& rule : rules)
    {
        if (rule.isValid())
        {
            rules_.push_back(std::move(rule));
        }
    }
    rebuildIndex();
}

void BindingContext::clear()
{
    rules_.clear();
    controlIndex_.clear();
}

std::optional<BindingRule> BindingContext::resolve(QStringView controlId, QStringView layer,
                                                   QStringView mode,
                                                   std::optional<InputKind> inputKind) const
{
    const auto it = controlIndex_.constFind(controlId.toString());
    if (it == controlIndex_.constEnd())
    {
        return std::nullopt;
    }
    for (const qsizetype index : it.value())
    {
        const BindingRule& rule = rules_.at(index);
        if (rule.matches(controlId, layer, mode, inputKind))
        {
            return rule;
        }
    }
    return std::nullopt;
}

std::optional<QString> BindingContext::resolveTarget(QStringView controlId, QStringView layer,
                                                     QStringView mode,
                                                     std::optional<InputKind> inputKind) const
{
    const auto matched = resolve(controlId, layer, mode, inputKind);
    if (!matched.has_value())
    {
        return std::nullopt;
    }
    return matched->targetId;
}

QVector<BindingRule> BindingContext::resolveAll(QStringView controlId, QStringView layer,
                                                QStringView mode,
                                                std::optional<InputKind> inputKind) const
{
    QVector<BindingRule> matches;
    const auto it = controlIndex_.constFind(controlId.toString());
    if (it == controlIndex_.constEnd())
    {
        return matches;
    }
    for (const qsizetype index : it.value())
    {
        const BindingRule& rule = rules_.at(index);
        if (rule.matches(controlId, layer, mode, inputKind))
        {
            matches.push_back(rule);
        }
    }
    return matches;
}

bool BindingContext::operator==(const BindingContext& other) const noexcept
{
    return context_ == other.context_ && rules_ == other.rules_;
}

void BindingContext::rebuildIndex()
{
    controlIndex_.clear();
    for (qsizetype i = 0; i < rules_.size(); ++i)
    {
        controlIndex_[rules_.at(i).controlId].push_back(i);
    }
}

bool ContextResourceEntry::isValid() const noexcept
{
    return !resourceId.isEmpty();
}

ContextResourceIndex::ContextResourceIndex(const ContextResourceIndex& other)
    : entries_(other.entries_)
{
    rebuildLookup();
}

ContextResourceIndex& ContextResourceIndex::operator=(const ContextResourceIndex& other)
{
    if (this == &other)
    {
        return *this;
    }
    entries_ = other.entries_;
    rebuildLookup();
    return *this;
}

qsizetype ContextResourceIndex::count() const noexcept
{
    return static_cast<qsizetype>(entries_.size());
}

bool ContextResourceIndex::isEmpty() const noexcept
{
    return entries_.empty();
}

bool ContextResourceIndex::contains(const QString& resourceId) const
{
    return byId_.contains(resourceId);
}

std::optional<ContextResourceEntry> ContextResourceIndex::find(const QString& resourceId) const
{
    const auto it = byId_.constFind(resourceId);
    if (it == byId_.constEnd())
    {
        return std::nullopt;
    }
    return *it.value();
}

std::optional<QString> ContextResourceIndex::ownerOf(const QString& resourceId) const
{
    const auto it = byId_.constFind(resourceId);
    if (it == byId_.constEnd())
    {
        return std::nullopt;
    }
    return it.value()->ownerId;
}

std::optional<QString> ContextResourceIndex::scopeOf(const QString& resourceId) const
{
    const auto it = byId_.constFind(resourceId);
    if (it == byId_.constEnd())
    {
        return std::nullopt;
    }
    return it.value()->scopeKey;
}

bool ContextResourceIndex::upsert(ContextResourceEntry entry)
{
    if (!entry.isValid())
    {
        return false;
    }

    const auto existing = byId_.find(entry.resourceId);
    if (existing != byId_.end())
    {
        *(existing.value()) = std::move(entry);
        return true;
    }

    const QString key = entry.resourceId;
    entries_.push_back(std::move(entry));
    auto insertedIter = std::prev(entries_.end());
    byId_.insert(key, insertedIter);
    return true;
}

bool ContextResourceIndex::upsert(QString resourceId, QString ownerId, QString scopeKey,
                                  quint64 generation)
{
    ContextResourceEntry entry;
    entry.resourceId = std::move(resourceId);
    entry.ownerId = std::move(ownerId);
    entry.scopeKey = std::move(scopeKey);
    entry.generation = generation;
    return upsert(std::move(entry));
}

bool ContextResourceIndex::remove(const QString& resourceId)
{
    const auto it = byId_.find(resourceId);
    if (it == byId_.end())
    {
        return false;
    }
    entries_.erase(it.value());
    byId_.erase(it);
    return true;
}

QVector<QString> ContextResourceIndex::removeFirst(qsizetype count)
{
    QVector<QString> removed;
    if (count <= 0)
    {
        return removed;
    }

    const qsizetype toRemove = std::min(count, this->count());
    removed.reserve(toRemove);
    for (qsizetype i = 0; i < toRemove; ++i)
    {
        const QString id = entries_.front().resourceId;
        removed.push_back(id);
        byId_.remove(id);
        entries_.pop_front();
    }
    return removed;
}

QVector<QString> ContextResourceIndex::removeByOwner(QStringView ownerId)
{
    QVector<QString> removed;
    for (auto it = entries_.begin(); it != entries_.end();)
    {
        if (it->ownerId == ownerId)
        {
            removed.push_back(it->resourceId);
            byId_.remove(it->resourceId);
            it = entries_.erase(it);
        }
        else
        {
            ++it;
        }
    }
    return removed;
}

QVector<QString> ContextResourceIndex::invalidateScope(QStringView currentScopeKey)
{
    QVector<QString> removed;
    for (auto it = entries_.begin(); it != entries_.end();)
    {
        if (it->scopeKey != currentScopeKey)
        {
            removed.push_back(it->resourceId);
            byId_.remove(it->resourceId);
            it = entries_.erase(it);
        }
        else
        {
            ++it;
        }
    }
    return removed;
}

QVector<QString> ContextResourceIndex::invalidateGeneration(quint64 currentGeneration)
{
    QVector<QString> removed;
    for (auto it = entries_.begin(); it != entries_.end();)
    {
        if (it->generation != currentGeneration)
        {
            removed.push_back(it->resourceId);
            byId_.remove(it->resourceId);
            it = entries_.erase(it);
        }
        else
        {
            ++it;
        }
    }
    return removed;
}

QVector<QString> ContextResourceIndex::clear()
{
    QVector<QString> removed = orderedIds();
    entries_.clear();
    byId_.clear();
    return removed;
}

QVector<QString> ContextResourceIndex::orderedIds() const
{
    QVector<QString> result;
    result.reserve(count());
    for (const ContextResourceEntry& entry : entries_)
    {
        result.push_back(entry.resourceId);
    }
    return result;
}

QVector<QString> ContextResourceIndex::resourcesByOwner(QStringView ownerId) const
{
    QVector<QString> result;
    for (const ContextResourceEntry& entry : entries_)
    {
        if (entry.ownerId == ownerId)
        {
            result.push_back(entry.resourceId);
        }
    }
    return result;
}

bool ContextResourceIndex::operator==(const ContextResourceIndex& other) const
{
    return entries_ == other.entries_;
}

void ContextResourceIndex::rebuildLookup()
{
    byId_.clear();
    byId_.reserve(static_cast<qsizetype>(entries_.size()));
    for (auto it = entries_.begin(); it != entries_.end(); ++it)
    {
        byId_.insert(it->resourceId, it);
    }
}

} // namespace astro::kit
