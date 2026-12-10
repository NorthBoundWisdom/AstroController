#include "AstroController/SurfacePlugins/SurfaceControlSession.h"

#include <QJsonArray>

#include <algorithm>
#include <cmath>
#include <limits>

namespace astro::plugins
{

namespace
{

PluginError contractError(
    const QString& domainCode,
    PluginErrorCode code = PluginErrorCode::InvalidParameter,
    const QString& message = {})
{
    return PluginError::make(code, domainCode, message);
}

std::optional<std::uint64_t> parseCanonicalUint64(const QString& text)
{
    if (text.isEmpty() || text.size() > 20)
    {
        return std::nullopt;
    }
    for (const QChar ch : text)
    {
        if (ch < QLatin1Char('0') || ch > QLatin1Char('9'))
        {
            return std::nullopt;
        }
    }
    bool ok = false;
    const std::uint64_t parsed = text.toULongLong(&ok, 10);
    if (!ok || QString::number(parsed) != text)
    {
        return std::nullopt;
    }
    return parsed;
}

QString budgetKey(const QString& writerId, WriteClass writeClass)
{
    QString cls;
    switch (writeClass)
    {
    case WriteClass::Input:
        cls = QStringLiteral("input");
        break;
    case WriteClass::Feedback:
        cls = QStringLiteral("feedback");
        break;
    case WriteClass::Renew:
        cls = QStringLiteral("renew");
        break;
    case WriteClass::Admin:
        cls = QStringLiteral("admin");
        break;
    }
    return writerId + QLatin1Char(':') + cls;
}

} // namespace

QString toQString(Origin origin)
{
    return origin == Origin::Hardware ? QStringLiteral("hardware") : QStringLiteral("simulation");
}

std::optional<Origin> originFromString(const QString& text)
{
    if (text == QLatin1String("simulation"))
    {
        return Origin::Simulation;
    }
    if (text == QLatin1String("hardware"))
    {
        return Origin::Hardware;
    }
    return std::nullopt;
}

QString toQString(ClockMode mode)
{
    return mode == ClockMode::Realtime ? QStringLiteral("realtime") : QStringLiteral("stepped");
}

QString toQString(ControlInputKind kind)
{
    switch (kind)
    {
    case ControlInputKind::Absolute:
        return QStringLiteral("absolute");
    case ControlInputKind::Relative:
        return QStringLiteral("relative");
    case ControlInputKind::Button:
        return QStringLiteral("button");
    }
    return QStringLiteral("absolute");
}

std::optional<ControlInputKind> controlInputKindFromString(const QString& text)
{
    if (text == QLatin1String("absolute"))
    {
        return ControlInputKind::Absolute;
    }
    if (text == QLatin1String("relative"))
    {
        return ControlInputKind::Relative;
    }
    if (text == QLatin1String("button"))
    {
        return ControlInputKind::Button;
    }
    return std::nullopt;
}

QString toQString(ControlEncoding encoding)
{
    switch (encoding)
    {
    case ControlEncoding::Scalar:
        return QStringLiteral("scalar");
    case ControlEncoding::SignedDelta:
        return QStringLiteral("signedDelta");
    case ControlEncoding::Boolean:
        return QStringLiteral("boolean");
    }
    return QStringLiteral("scalar");
}

std::optional<ControlEncoding> controlEncodingFromString(const QString& text)
{
    if (text == QLatin1String("scalar"))
    {
        return ControlEncoding::Scalar;
    }
    if (text == QLatin1String("signedDelta"))
    {
        return ControlEncoding::SignedDelta;
    }
    if (text == QLatin1String("boolean"))
    {
        return ControlEncoding::Boolean;
    }
    return std::nullopt;
}

QString toQString(ControlFeedbackKind kind)
{
    return kind == ControlFeedbackKind::Indicator ? QStringLiteral("indicator")
                                                  : QStringLiteral("value");
}

std::optional<ControlFeedbackKind> controlFeedbackKindFromString(const QString& text)
{
    if (text == QLatin1String("value"))
    {
        return ControlFeedbackKind::Value;
    }
    if (text == QLatin1String("indicator"))
    {
        return ControlFeedbackKind::Indicator;
    }
    return std::nullopt;
}

QString toQString(ControlDisposition disposition)
{
    return disposition == ControlDisposition::Accepted ? QStringLiteral("accepted")
                                                       : QStringLiteral("ignored");
}

QString toQString(ControlEventKind kind)
{
    switch (kind)
    {
    case ControlEventKind::Input:
        return QStringLiteral("input");
    case ControlEventKind::Feedback:
        return QStringLiteral("feedback");
    case ControlEventKind::Actual:
        return QStringLiteral("actual");
    }
    return QStringLiteral("input");
}

QString toQString(ControlLinkState state)
{
    return state == ControlLinkState::Connected ? QStringLiteral("connected")
                                                : QStringLiteral("disconnected");
}

Result<void> ControlValueRange::validate() const
{
    if (!std::isfinite(minimum) || !std::isfinite(maximum) || !(minimum < maximum))
    {
        return Result<void>::fail(contractError(QStringLiteral("invalid_profile")));
    }
    if (step.has_value() && (!std::isfinite(*step) || !(*step > 0.0)))
    {
        return Result<void>::fail(contractError(QStringLiteral("invalid_profile")));
    }
    return Result<void>::ok();
}

bool ControlValueRange::contains(double value) const
{
    if (!std::isfinite(value) || value < minimum || value > maximum)
    {
        return false;
    }
    if (!step.has_value())
    {
        return true;
    }
    if (value == minimum || value == maximum)
    {
        return true;
    }
    const double q = value / *step;
    return std::isfinite(q) && (std::round(q) * (*step) == value);
}

QJsonObject ControlValueRange::toJson() const
{
    QJsonObject obj;
    obj.insert(QStringLiteral("minimum"), minimum);
    obj.insert(QStringLiteral("maximum"), maximum);
    if (step.has_value())
    {
        obj.insert(QStringLiteral("step"), *step);
    }
    return obj;
}

QJsonObject ControlMapping::toJson() const
{
    return QJsonObject{
        {QStringLiteral("kind"),
         kind == Kind::Parameter ? QStringLiteral("parameter") : QStringLiteral("action")},
        {QStringLiteral("id"), id},
    };
}

bool ControlHold::operator==(const ControlHold& other) const
{
    return maxHoldMs == other.maxHoldMs && jsonValuesEqual(restValue, other.restValue);
}

QJsonObject ControlHold::toJson() const
{
    return QJsonObject{
        {QStringLiteral("rest_value"), normalizeJsonValue(restValue)},
        {QStringLiteral("max_hold_s"), static_cast<double>(maxHoldMs) / 1000.0},
    };
}

bool ControlDescriptor::admits(const QJsonValue& value) const
{
    switch (encoding)
    {
    case ControlEncoding::Boolean:
        return value.isBool();
    case ControlEncoding::Scalar:
    case ControlEncoding::SignedDelta:
    {
        const auto num = finiteDouble(value);
        return num.has_value() && range.has_value() && range->contains(*num);
    }
    }
    return false;
}

bool ControlDescriptor::operator==(const ControlDescriptor& other) const
{
    return id == other.id && inputKind == other.inputKind && encoding == other.encoding
           && range == other.range && feedbackRange == other.feedbackRange
           && feedbackKinds == other.feedbackKinds && mapping == other.mapping
           && hold == other.hold && acceptsInput == other.acceptsInput;
}

QJsonObject ControlDescriptor::toJson() const
{
    QJsonObject obj;
    obj.insert(QStringLiteral("id"), id);
    obj.insert(QStringLiteral("input_kind"), toQString(inputKind));
    obj.insert(QStringLiteral("encoding"), toQString(encoding));
    QJsonArray fbKinds;
    for (const auto kind : feedbackKinds)
    {
        fbKinds.append(toQString(kind));
    }
    obj.insert(QStringLiteral("feedback_kinds"), fbKinds);
    if (range.has_value())
    {
        obj.insert(QStringLiteral("range"), range->toJson());
    }
    if (feedbackRange.has_value())
    {
        obj.insert(QStringLiteral("feedback_range"), feedbackRange->toJson());
    }
    if (mapping.has_value())
    {
        obj.insert(QStringLiteral("mapping"), mapping->toJson());
    }
    if (hold.has_value())
    {
        obj.insert(QStringLiteral("hold"), hold->toJson());
    }
    if (acceptsInput.has_value())
    {
        obj.insert(QStringLiteral("accepts_input"), *acceptsInput);
    }
    return obj;
}

const QSet<QString>& ControlProfile::registeredCapabilities()
{
    static const QSet<QString> kCaps = {
        QStringLiteral("simulation"),
        QStringLiteral("hardware"),
        QStringLiteral("controls.stable_ids"),
        QStringLiteral("controls.layered"),
        QStringLiteral("input.absolute"),
        QStringLiteral("input.relative"),
        QStringLiteral("input.button"),
        QStringLiteral("input.hold"),
        QStringLiteral("feedback.value"),
        QStringLiteral("feedback.indicator"),
        QStringLiteral("feedback.unsequenced"),
        QStringLiteral("controls.input_declared"),
        QStringLiteral("input.independent_sequence"),
        QStringLiteral("events.writer_id"),
        QStringLiteral("writes.independent_limits"),
        QStringLiteral("events.input_retention"),
        QStringLiteral("session.owned_virtual_rehearsal"),
    };
    return kCaps;
}

bool ControlProfile::isHostPrivateCapability(const QString& value)
{
    const QStringList parts = value.split(QLatin1Char('.'), Qt::KeepEmptyParts);
    if (parts.size() < 3 || parts.first() != QLatin1String("x"))
    {
        return false;
    }
    for (const QString& part : parts)
    {
        if (part.isEmpty())
        {
            return false;
        }
    }
    return true;
}

Result<void> ControlProfile::validate() const
{
    if (!isValidControlIdentifier(id) || version.isEmpty() || version.toUtf8().size() > 64
        || controls.isEmpty() || controls.size() > 4096)
    {
        return Result<void>::fail(contractError(QStringLiteral("invalid_profile")));
    }

    QSet<QString> seenControlIds;
    for (const auto& control : controls)
    {
        if (!isValidControlIdentifier(control.id) || seenControlIds.contains(control.id))
        {
            return Result<void>::fail(contractError(QStringLiteral("invalid_profile")));
        }
        seenControlIds.insert(control.id);

        QSet<int> seenFb;
        for (const auto fb : control.feedbackKinds)
        {
            const int key = static_cast<int>(fb);
            if (seenFb.contains(key))
            {
                return Result<void>::fail(contractError(QStringLiteral("invalid_profile")));
            }
            seenFb.insert(key);
        }
        if (control.mapping.has_value() && !isValidControlIdentifier(control.mapping->id))
        {
            return Result<void>::fail(contractError(QStringLiteral("invalid_profile")));
        }
        if (control.feedbackRange.has_value())
        {
            if (auto r = control.feedbackRange->validate(); !r)
            {
                return r;
            }
            if (!control.feedbackKinds.contains(ControlFeedbackKind::Value)
                || control.encoding == ControlEncoding::Boolean)
            {
                return Result<void>::fail(contractError(QStringLiteral("invalid_profile")));
            }
        }

        if (control.inputKind == ControlInputKind::Button
            && control.encoding == ControlEncoding::Boolean)
        {
            if (control.range.has_value())
            {
                return Result<void>::fail(contractError(QStringLiteral("invalid_profile")));
            }
        }
        else if ((control.inputKind == ControlInputKind::Absolute
                  && control.encoding == ControlEncoding::Scalar)
                 || (control.inputKind == ControlInputKind::Relative
                     && control.encoding == ControlEncoding::SignedDelta))
        {
            if (!control.range.has_value())
            {
                return Result<void>::fail(contractError(QStringLiteral("invalid_profile")));
            }
            if (auto r = control.range->validate(); !r)
            {
                return r;
            }
            if (control.inputKind == ControlInputKind::Relative
                && !(control.range->minimum < 0.0 && control.range->maximum > 0.0))
            {
                return Result<void>::fail(contractError(QStringLiteral("invalid_profile")));
            }
        }
        else
        {
            return Result<void>::fail(contractError(QStringLiteral("unsupported_encoding")));
        }

        if (control.hold.has_value())
        {
            if (control.inputKind == ControlInputKind::Relative || control.hold->maxHoldMs <= 0
                || control.hold->maxHoldMs > ControlHold::kMaxHoldMs
                || !control.admits(control.hold->restValue))
            {
                return Result<void>::fail(contractError(QStringLiteral("invalid_profile")));
            }
        }
    }

    QSet<QString> declared;
    for (const QString& cap : capabilities)
    {
        if (!isValidControlIdentifier(cap) || declared.contains(cap))
        {
            return Result<void>::fail(contractError(QStringLiteral("invalid_profile")));
        }
        if (!registeredCapabilities().contains(cap) && !isHostPrivateCapability(cap))
        {
            return Result<void>::fail(contractError(QStringLiteral("invalid_profile")));
        }
        declared.insert(cap);
    }

    const bool declaresInputPolicy = declared.contains(QStringLiteral("controls.input_declared"));
    for (const auto& control : controls)
    {
        if (control.acceptsInput.has_value() != declaresInputPolicy)
        {
            return Result<void>::fail(contractError(QStringLiteral("invalid_profile")));
        }
    }

    if (declared.contains(QStringLiteral("events.input_retention"))
        && !declared.contains(QStringLiteral("input.independent_sequence")))
    {
        return Result<void>::fail(contractError(QStringLiteral("invalid_profile")));
    }
    if (declared.contains(QStringLiteral("session.owned_virtual_rehearsal"))
        && !declared.contains(QStringLiteral("hardware")))
    {
        return Result<void>::fail(contractError(QStringLiteral("invalid_profile")));
    }
    if (declared.contains(QStringLiteral("hardware")))
    {
        if (declared.contains(QStringLiteral("simulation")) || !declaresInputPolicy
            || declared.contains(QStringLiteral("input.hold")))
        {
            return Result<void>::fail(contractError(QStringLiteral("invalid_profile")));
        }
        for (const auto& control : controls)
        {
            if (control.acceptsInput.value_or(true) || control.hold.has_value())
            {
                return Result<void>::fail(contractError(QStringLiteral("invalid_profile")));
            }
        }
    }

    QSet<QString> required;
    bool hasAnyHold = false;
    for (const auto& control : controls)
    {
        required.insert(QStringLiteral("input.") + toQString(control.inputKind));
        for (const auto fb : control.feedbackKinds)
        {
            required.insert(QStringLiteral("feedback.") + toQString(fb));
        }
        if (control.hold.has_value())
        {
            required.insert(QStringLiteral("input.hold"));
            hasAnyHold = true;
        }
    }
    for (const QString& req : required)
    {
        if (!declared.contains(req))
        {
            return Result<void>::fail(contractError(QStringLiteral("invalid_profile")));
        }
    }
    if (declared.contains(QStringLiteral("input.hold")) && !hasAnyHold)
    {
        return Result<void>::fail(contractError(QStringLiteral("invalid_profile")));
    }

    return Result<void>::ok();
}

QString ControlProfile::mappingRevision() const
{
    QVector<ControlDescriptor> sorted = controls;
    std::sort(sorted.begin(), sorted.end(), [](const ControlDescriptor& a, const ControlDescriptor& b) {
        return a.id.toUcs4() < b.id.toUcs4();
    });

    QJsonArray rows;
    for (const auto& control : sorted)
    {
        QJsonObject row;
        row.insert(QStringLiteral("id"), control.id);
        row.insert(QStringLiteral("input_kind"), toQString(control.inputKind));
        row.insert(QStringLiteral("encoding"), toQString(control.encoding));

        QStringList fbNames;
        for (const auto fb : control.feedbackKinds)
        {
            fbNames.append(toQString(fb));
        }
        fbNames.sort();
        QJsonArray fbArr;
        for (const QString& name : fbNames)
        {
            fbArr.append(name);
        }
        row.insert(QStringLiteral("feedback_kinds"), fbArr);

        if (control.range.has_value())
        {
            row.insert(QStringLiteral("range"), control.range->toJson());
        }
        if (control.feedbackRange.has_value())
        {
            row.insert(QStringLiteral("feedback_range"), control.feedbackRange->toJson());
        }
        if (control.mapping.has_value())
        {
            row.insert(QStringLiteral("mapping"), control.mapping->toJson());
        }
        if (control.acceptsInput.has_value())
        {
            row.insert(QStringLiteral("accepts_input"), *control.acceptsInput);
        }
        if (control.hold.has_value())
        {
            row.insert(QStringLiteral("hold"), control.hold->toJson());
        }
        rows.append(row);
    }

    return fnv1a64Hex(canonicalJson(rows));
}

const ControlDescriptor* ControlProfile::findControl(const QString& controlId) const
{
    for (const auto& control : controls)
    {
        if (control.id == controlId)
        {
            return &control;
        }
    }
    return nullptr;
}

QJsonObject ControlProfile::toJson() const
{
    QJsonArray ctrlArr;
    for (const auto& control : controls)
    {
        ctrlArr.append(control.toJson());
    }
    QJsonArray capArr;
    for (const QString& cap : capabilities)
    {
        capArr.append(cap);
    }
    return QJsonObject{
        {QStringLiteral("id"), id},
        {QStringLiteral("version"), version},
        {QStringLiteral("controls"), ctrlArr},
        {QStringLiteral("capabilities"), capArr},
    };
}

Result<void> ControlWriteLimits::validate() const
{
    auto validLimit = [](int n) { return n >= 1 && n <= 10000; };
    if (windowMs != 1000 || !validLimit(inputPerWindow) || !validLimit(feedbackPerWindow)
        || !validLimit(renewPerWindow) || !validLimit(adminPerWindow))
    {
        return Result<void>::fail(contractError(QStringLiteral("invalid_argument")));
    }
    return Result<void>::ok();
}

int ControlWriteLimits::limitFor(WriteClass writeClass) const
{
    switch (writeClass)
    {
    case WriteClass::Input:
        return inputPerWindow;
    case WriteClass::Feedback:
        return feedbackPerWindow;
    case WriteClass::Renew:
        return renewPerWindow;
    case WriteClass::Admin:
        return adminPerWindow;
    }
    return inputPerWindow;
}

QJsonObject ControlWriteLimits::toJson() const
{
    return QJsonObject{
        {QStringLiteral("window_s"), static_cast<int>(windowMs / 1000)},
        {QStringLiteral("input_per_window"), inputPerWindow},
        {QStringLiteral("feedback_per_window"), feedbackPerWindow},
        {QStringLiteral("renew_per_window"), renewPerWindow},
        {QStringLiteral("admin_per_window"), adminPerWindow},
    };
}

QJsonObject ControlExpected::toJson() const
{
    return QJsonObject{
        {QStringLiteral("instance_id"), instanceId},
        {QStringLiteral("epoch"), epoch},
        {QStringLiteral("mapping_revision"), mappingRevision},
        {QStringLiteral("profile_id"), profileId},
        {QStringLiteral("profile_version"), profileVersion},
    };
}

Result<ControlExpected> ControlExpected::fromJson(const QJsonObject& json)
{
    const QStringList keys = {
        QStringLiteral("instance_id"),
        QStringLiteral("epoch"),
        QStringLiteral("mapping_revision"),
        QStringLiteral("profile_id"),
        QStringLiteral("profile_version"),
    };
    if (json.size() != keys.size())
    {
        return Result<ControlExpected>::fail(contractError(QStringLiteral("invalid_argument")));
    }
    for (const QString& key : keys)
    {
        const auto val = json.value(key);
        if (!val.isString() || val.toString().isEmpty())
        {
            return Result<ControlExpected>::fail(contractError(QStringLiteral("invalid_argument")));
        }
    }
    ControlExpected expected;
    expected.instanceId = json.value(QStringLiteral("instance_id")).toString();
    expected.epoch = json.value(QStringLiteral("epoch")).toString();
    expected.mappingRevision = json.value(QStringLiteral("mapping_revision")).toString();
    expected.profileId = json.value(QStringLiteral("profile_id")).toString();
    expected.profileVersion = json.value(QStringLiteral("profile_version")).toString();
    return Result<ControlExpected>::ok(std::move(expected));
}

bool ActiveHold::operator==(const ActiveHold& other) const
{
    return controlId == other.controlId && expiresAtMs == other.expiresAtMs
           && jsonValuesEqual(restValue, other.restValue);
}

QJsonObject ActiveHold::toJson() const
{
    return QJsonObject{
        {QStringLiteral("control_id"), controlId},
        {QStringLiteral("expires_at_ms"), expiresAtMs},
        {QStringLiteral("rest_value"), normalizeJsonValue(restValue)},
    };
}

QJsonObject ControlRenewResult::toJson() const
{
    return QJsonObject{
        {QStringLiteral("control_id"), controlId},
        {QStringLiteral("expires_at_ms"), expiresAtMs},
        {QStringLiteral("hold_deadline"), static_cast<double>(expiresAtMs) / 1000.0},
        {QStringLiteral("server_time_ms"), serverTimeMs},
    };
}

QJsonObject ControlEvent::toJson() const
{
    QJsonObject obj;
    obj.insert(QStringLiteral("expected"), expected.toJson());
    obj.insert(QStringLiteral("sequence"), sequence);
    if (inputSequence.has_value())
    {
        obj.insert(QStringLiteral("input_sequence"), *inputSequence);
    }
    if (writerId.has_value())
    {
        obj.insert(QStringLiteral("writer_id"), *writerId);
    }
    obj.insert(QStringLiteral("time_ms"), timeMs);
    obj.insert(QStringLiteral("time"), static_cast<double>(timeMs) / 1000.0);
    obj.insert(QStringLiteral("source"), toQString(source));
    obj.insert(QStringLiteral("origin"), toQString(origin));
    obj.insert(QStringLiteral("kind"), toQString(kind));
    obj.insert(QStringLiteral("control_id"), controlId);
    obj.insert(QStringLiteral("encoding"), encoding);
    obj.insert(QStringLiteral("value"), normalizeJsonValue(value));
    obj.insert(QStringLiteral("disposition"), toQString(disposition));
    if (mappedValue.has_value())
    {
        obj.insert(QStringLiteral("mapped_value"), normalizeJsonValue(*mappedValue));
    }
    if (reason.has_value())
    {
        obj.insert(QStringLiteral("reason"), *reason);
    }
    if (holdDeadlineMs.has_value())
    {
        obj.insert(QStringLiteral("hold_deadline_ms"), *holdDeadlineMs);
        obj.insert(QStringLiteral("hold_deadline"), static_cast<double>(*holdDeadlineMs) / 1000.0);
    }
    return obj;
}

QJsonObject ControlDiscovery::toJson() const
{
    QJsonObject obj;
    obj.insert(QStringLiteral("schema_version"), schemaVersion);
    obj.insert(QStringLiteral("contract_version"), contractVersion);
    obj.insert(QStringLiteral("source"), toQString(origin));
    obj.insert(QStringLiteral("clock_mode"), toQString(clockMode));
    obj.insert(QStringLiteral("expected"), expected.toJson());
    obj.insert(QStringLiteral("profile"), profile.toJson());
    obj.insert(QStringLiteral("latest_sequence"), latestSequence);
    if (latestInputSequence.has_value())
    {
        obj.insert(QStringLiteral("latest_input_sequence"), *latestInputSequence);
    }
    if (writeLimits.has_value())
    {
        obj.insert(QStringLiteral("write_limits"), writeLimits->toJson());
    }
    return obj;
}

QJsonObject ControlSnapshot::toJson() const
{
    QJsonObject obj;
    obj.insert(QStringLiteral("discovery"), discovery.toJson());
    obj.insert(QStringLiteral("server_time_ms"), serverTimeMs);
    obj.insert(QStringLiteral("server_time"), static_cast<double>(serverTimeMs) / 1000.0);
    obj.insert(QStringLiteral("latest_sequence"), latestSequence);
    if (latestInputSequence.has_value())
    {
        obj.insert(QStringLiteral("latest_input_sequence"), *latestInputSequence);
    }
    QJsonObject inputsObj;
    for (auto it = inputs.cbegin(); it != inputs.cend(); ++it)
    {
        inputsObj.insert(it.key(), normalizeJsonValue(it.value()));
    }
    obj.insert(QStringLiteral("inputs"), inputsObj);

    QJsonObject fbObj;
    for (auto it = feedback.cbegin(); it != feedback.cend(); ++it)
    {
        QJsonObject inner;
        for (auto innerIt = it.value().cbegin(); innerIt != it.value().cend(); ++innerIt)
        {
            inner.insert(innerIt.key(), normalizeJsonValue(innerIt.value()));
        }
        fbObj.insert(it.key(), inner);
    }
    obj.insert(QStringLiteral("feedback"), fbObj);

    if (!holds.isEmpty())
    {
        QJsonObject holdsObj;
        for (auto it = holds.cbegin(); it != holds.cend(); ++it)
        {
            holdsObj.insert(it.key(), it.value());
        }
        obj.insert(QStringLiteral("holds"), holdsObj);
    }
    if (linkState.has_value())
    {
        obj.insert(QStringLiteral("link"), QJsonObject{{QStringLiteral("state"), toQString(*linkState)}});
    }
    if (faulted)
    {
        obj.insert(QStringLiteral("faulted"), true);
        obj.insert(QStringLiteral("fault_code"), faultCode);
    }
    if (frozen)
    {
        obj.insert(QStringLiteral("frozen"), true);
    }
    return obj;
}

QJsonObject ControlEventPage::toJson() const
{
    QJsonObject obj;
    obj.insert(QStringLiteral("expected"), expected.toJson());
    obj.insert(QStringLiteral("server_time_ms"), serverTimeMs);
    obj.insert(QStringLiteral("server_time"), static_cast<double>(serverTimeMs) / 1000.0);
    obj.insert(QStringLiteral("latest_sequence"), latestSequence);
    if (latestInputSequence.has_value())
    {
        obj.insert(QStringLiteral("latest_input_sequence"), *latestInputSequence);
    }
    QJsonArray arr;
    for (const auto& ev : events)
    {
        arr.append(ev.toJson());
    }
    obj.insert(QStringLiteral("events"), arr);
    if (!holds.isEmpty())
    {
        QJsonObject holdsObj;
        for (auto it = holds.cbegin(); it != holds.cend(); ++it)
        {
            holdsObj.insert(it.key(), it.value());
        }
        obj.insert(QStringLiteral("holds"), holdsObj);
    }
    if (linkState.has_value())
    {
        obj.insert(QStringLiteral("link"), QJsonObject{{QStringLiteral("state"), toQString(*linkState)}});
    }
    return obj;
}

Result<SurfaceControlSession> SurfaceControlSession::create(const SurfaceControlSessionConfig& config)
{
    if (config.instanceId.isEmpty() || config.epoch.isEmpty() || config.eventCapacity <= 0
        || config.eventCapacity > 65536 || config.actualThrottleMs <= 0 || config.maxCatchUpMs <= 0)
    {
        return Result<SurfaceControlSession>::fail(contractError(QStringLiteral("invalid_argument")));
    }

    if (auto valid = config.profile.validate(); !valid)
    {
        return Result<SurfaceControlSession>::fail(valid.error());
    }

    const bool profileHasHardware = config.profile.capabilities.contains(QStringLiteral("hardware"));
    const bool profileHasSimulation = config.profile.capabilities.contains(QStringLiteral("simulation"));
    if (config.origin == Origin::Hardware && !profileHasHardware)
    {
        return Result<SurfaceControlSession>::fail(contractError(QStringLiteral("invalid_profile")));
    }
    if (config.origin == Origin::Simulation && profileHasHardware)
    {
        return Result<SurfaceControlSession>::fail(contractError(QStringLiteral("invalid_profile")));
    }
    if (profileHasHardware && profileHasSimulation)
    {
        return Result<SurfaceControlSession>::fail(contractError(QStringLiteral("invalid_profile")));
    }

    const bool hasInputRetention =
        config.profile.capabilities.contains(QStringLiteral("events.input_retention"));
    if (hasInputRetention != config.inputEventCapacity.has_value())
    {
        return Result<SurfaceControlSession>::fail(contractError(QStringLiteral("invalid_profile")));
    }
    if (config.inputEventCapacity.has_value()
        && (*config.inputEventCapacity < 1 || *config.inputEventCapacity > 65536))
    {
        return Result<SurfaceControlSession>::fail(contractError(QStringLiteral("invalid_argument")));
    }

    if (config.writeLimits.has_value())
    {
        if (auto r = config.writeLimits->validate(); !r)
        {
            return Result<SurfaceControlSession>::fail(r.error());
        }
    }
    const bool hasWriteLimitsCap =
        config.profile.capabilities.contains(QStringLiteral("writes.independent_limits"));
    if (hasWriteLimitsCap != config.writeLimits.has_value())
    {
        return Result<SurfaceControlSession>::fail(contractError(QStringLiteral("invalid_profile")));
    }

    const QString mappingRev = config.mappingRevision.has_value() ? *config.mappingRevision
                                                                  : config.profile.mappingRevision();
    if (mappingRev.isEmpty())
    {
        return Result<SurfaceControlSession>::fail(contractError(QStringLiteral("invalid_argument")));
    }

    SurfaceControlSession session;
    session.m_origin = config.origin;
    session.m_clockMode = config.clockMode;
    session.m_profile = config.profile;
    session.m_eventCapacity = config.eventCapacity;
    session.m_actualThrottleMs = config.actualThrottleMs;
    session.m_maxCatchUpMs = config.maxCatchUpMs;
    session.m_writeLimits = config.writeLimits;
    session.m_inputEventCapacity = config.inputEventCapacity;
    session.m_expected = ControlExpected{
        config.instanceId,
        config.epoch,
        mappingRev,
        config.profile.id,
        config.profile.version,
    };
    if (config.origin == Origin::Hardware)
    {
        session.m_linkState = ControlLinkState::Disconnected;
    }
    return Result<SurfaceControlSession>::ok(std::move(session));
}

QString SurfaceControlSession::contractVersion() const
{
    if (m_profile.capabilities.contains(QStringLiteral("events.input_retention"))
        || m_profile.capabilities.contains(QStringLiteral("session.owned_virtual_rehearsal")))
    {
        return QStringLiteral("1.5");
    }
    return m_origin == Origin::Hardware ? QStringLiteral("1.4") : QStringLiteral("1.3");
}

std::optional<QString> SurfaceControlSession::publicInputSequence() const
{
    if (m_profile.capabilities.contains(QStringLiteral("input.independent_sequence")))
    {
        return QString::number(m_inputSequence);
    }
    return std::nullopt;
}

std::optional<qint64> SurfaceControlSession::nextHoldDeadlineMs() const
{
    if (m_holds.isEmpty())
    {
        return std::nullopt;
    }
    std::optional<qint64> earliest;
    for (auto it = m_holds.cbegin(); it != m_holds.cend(); ++it)
    {
        if (!earliest.has_value() || it.value().expiresAtMs < *earliest)
        {
            earliest = it.value().expiresAtMs;
        }
    }
    return earliest;
}

ControlDiscovery SurfaceControlSession::discovery() const
{
    ControlDiscovery disc;
    disc.schemaVersion = 1;
    disc.contractVersion = contractVersion();
    disc.origin = m_origin;
    disc.clockMode = m_clockMode;
    disc.expected = m_expected;
    disc.profile = m_profile;
    disc.latestSequence = QString::number(m_sequence);
    disc.latestInputSequence = publicInputSequence();
    disc.writeLimits = m_writeLimits;
    return disc;
}

Result<ControlSnapshot> SurfaceControlSession::snapshot(qint64 nowMs) const
{
    if (auto r = validateReadTime(nowMs); !r)
    {
        return Result<ControlSnapshot>::fail(r.error());
    }
    if (auto r = validateNoPendingExpiry(nowMs); !r)
    {
        return Result<ControlSnapshot>::fail(r.error());
    }

    ControlSnapshot snap;
    snap.discovery = discovery();
    snap.serverTimeMs = nowMs;
    snap.latestSequence = QString::number(m_sequence);
    snap.latestInputSequence = publicInputSequence();
    snap.inputs = m_inputs;
    snap.feedback = m_feedback;
    for (auto it = m_holds.cbegin(); it != m_holds.cend(); ++it)
    {
        snap.holds.insert(it.key(), it.value().expiresAtMs);
    }
    snap.linkState = m_linkState;
    snap.faulted = m_faulted;
    snap.frozen = m_frozen;
    snap.faultCode = m_faultCode;
    return Result<ControlSnapshot>::ok(std::move(snap));
}

Result<ControlEventPage> SurfaceControlSession::events(
    const QString& instanceId,
    const QString& epoch,
    const QString& afterSequence,
    int limit,
    qint64 nowMs) const
{
    if (auto r = validateReadTime(nowMs); !r)
    {
        return Result<ControlEventPage>::fail(r.error());
    }
    if (auto r = validateNoPendingExpiry(nowMs); !r)
    {
        return Result<ControlEventPage>::fail(r.error());
    }
    if (instanceId != m_expected.instanceId)
    {
        return Result<ControlEventPage>::fail(
            contractError(QStringLiteral("instance_mismatch"), PluginErrorCode::GenerationMismatch));
    }
    if (epoch != m_expected.epoch)
    {
        return Result<ControlEventPage>::fail(
            contractError(QStringLiteral("stale_epoch"), PluginErrorCode::GenerationMismatch));
    }
    const auto cursorOpt = parseCanonicalUint64(afterSequence);
    if (!cursorOpt.has_value() || limit <= 0 || limit > 1024)
    {
        return Result<ControlEventPage>::fail(contractError(QStringLiteral("invalid_argument")));
    }
    const std::uint64_t cursor = *cursorOpt;
    const std::uint64_t first = m_records.isEmpty()
                                    ? m_sequence
                                    : parseCanonicalUint64(m_records.first().sequence).value_or(m_sequence);
    if (cursor > m_sequence || (cursor < first && (first - cursor) > 1))
    {
        return Result<ControlEventPage>::fail(
            contractError(QStringLiteral("event_gap"), PluginErrorCode::GenerationMismatch));
    }

    ControlEventPage page;
    page.expected = m_expected;
    page.serverTimeMs = nowMs;
    page.latestSequence = QString::number(m_sequence);
    page.latestInputSequence = publicInputSequence();
    page.linkState = m_linkState;
    for (auto it = m_holds.cbegin(); it != m_holds.cend(); ++it)
    {
        page.holds.insert(it.key(), it.value().expiresAtMs);
    }
    for (const auto& ev : m_records)
    {
        const std::uint64_t seq = parseCanonicalUint64(ev.sequence).value_or(0);
        if (seq > cursor)
        {
            page.events.append(ev);
            if (page.events.size() >= limit)
            {
                break;
            }
        }
    }
    return Result<ControlEventPage>::ok(std::move(page));
}

Result<void> SurfaceControlSession::validateExpected(const ControlExpected& identity) const
{
    if (identity.instanceId != m_expected.instanceId)
    {
        return Result<void>::fail(
            contractError(QStringLiteral("instance_mismatch"), PluginErrorCode::GenerationMismatch));
    }
    if (identity.profileId != m_expected.profileId
        || identity.profileVersion != m_expected.profileVersion)
    {
        return Result<void>::fail(
            contractError(QStringLiteral("unsupported_profile"), PluginErrorCode::Unsupported));
    }
    if (identity.mappingRevision != m_expected.mappingRevision)
    {
        return Result<void>::fail(
            contractError(QStringLiteral("stale_mapping"), PluginErrorCode::GenerationMismatch));
    }
    if (identity.epoch != m_expected.epoch)
    {
        return Result<void>::fail(
            contractError(QStringLiteral("stale_epoch"), PluginErrorCode::GenerationMismatch));
    }
    return Result<void>::ok();
}

Result<void> SurfaceControlSession::validateNoPendingExpiry(qint64 nowMs) const
{
    for (auto it = m_holds.cbegin(); it != m_holds.cend(); ++it)
    {
        if (it.value().expiresAtMs <= nowMs)
        {
            return Result<void>::fail(contractError(
                QStringLiteral("hold_expiry_pending"),
                PluginErrorCode::InvalidTransition));
        }
    }
    return Result<void>::ok();
}

QVector<ControlHoldExpiry> SurfaceControlSession::dueHoldExpiries(qint64 nowMs) const
{
    QVector<ControlHoldExpiry> due;
    for (auto it = m_holds.cbegin(); it != m_holds.cend(); ++it)
    {
        if (it.value().expiresAtMs <= nowMs)
        {
            due.append(ControlHoldExpiry{
                it.key(),
                normalizeJsonValue(it.value().restValue),
                it.value().expiresAtMs,
            });
        }
    }
    std::sort(due.begin(), due.end(), [](const ControlHoldExpiry& a, const ControlHoldExpiry& b) {
        if (a.deadlineMs != b.deadlineMs)
        {
            return a.deadlineMs < b.deadlineMs;
        }
        return a.controlId < b.controlId;
    });
    return due;
}

Result<void> SurfaceControlSession::seedInputs(const QMap<QString, QJsonValue>& values, qint64 nowMs)
{
    if (m_origin == Origin::Hardware)
    {
        return Result<void>::fail(contractError(
            QStringLiteral("permission_denied"),
            PluginErrorCode::PermissionDenied,
            QStringLiteral("Hardware sessions cannot be seeded with simulated inputs.")));
    }
    if (m_sequence != 0 || m_seeded)
    {
        return Result<void>::fail(
            contractError(QStringLiteral("invalid_transition"), PluginErrorCode::InvalidTransition));
    }
    if (auto r = validateWriteTime(nowMs); !r)
    {
        return r;
    }

    QMap<QString, QJsonValue> normalized;
    for (auto it = values.cbegin(); it != values.cend(); ++it)
    {
        const auto* control = m_profile.findControl(it.key());
        if (control == nullptr)
        {
            return Result<void>::fail(
                contractError(QStringLiteral("unsupported_control"), PluginErrorCode::Unsupported));
        }
        if (!control->admits(it.value()))
        {
            return Result<void>::fail(contractError(QStringLiteral("invalid_value")));
        }
        normalized.insert(it.key(), normalizeJsonValue(it.value()));
    }
    m_inputs = std::move(normalized);
    m_seeded = true;
    m_lastTimeMs = nowMs;
    return Result<void>::ok();
}

Result<ControlEvent> SurfaceControlSession::setInput(
    const ControlInputRequest& request,
    qint64 nowMs,
    const SessionCallAuth& auth,
    ControlDisposition disposition,
    std::optional<QJsonValue> mappedValue,
    std::optional<QString> reason)
{
    // CRITICAL SAFETY INVARIANT (D11/D35): Hardware origin never accepts remote input injection.
    if (m_origin == Origin::Hardware)
    {
        return Result<ControlEvent>::fail(contractError(
            QStringLiteral("permission_denied"),
            PluginErrorCode::PermissionDenied,
            QStringLiteral("Remote input is forbidden on hardware origin.")));
    }
    if (!auth.allowWrite)
    {
        return Result<ControlEvent>::fail(
            contractError(QStringLiteral("permission_denied"), PluginErrorCode::PermissionDenied));
    }
    if (m_frozen || m_faulted)
    {
        return Result<ControlEvent>::fail(
            contractError(QStringLiteral("session_frozen"), PluginErrorCode::InvalidTransition));
    }

    if (auto r = validateExpected(request.expected); !r)
    {
        return Result<ControlEvent>::fail(r.error());
    }

    const bool hasGlobalCas = request.expectedSequence.has_value();
    const bool hasInputCas = request.expectedInputSequence.has_value();
    if (hasGlobalCas == hasInputCas)
    {
        return Result<ControlEvent>::fail(contractError(QStringLiteral("invalid_argument")));
    }
    if (hasGlobalCas)
    {
        if (auto r = validateSequence(*request.expectedSequence); !r)
        {
            return Result<ControlEvent>::fail(r.error());
        }
    }
    if (hasInputCas)
    {
        if (!m_profile.capabilities.contains(QStringLiteral("input.independent_sequence")))
        {
            return Result<ControlEvent>::fail(contractError(QStringLiteral("invalid_argument")));
        }
        if (auto r = validateInputSequence(*request.expectedInputSequence); !r)
        {
            return Result<ControlEvent>::fail(r.error());
        }
    }

    if (auto r = validateWriterId(auth.writerId); !r)
    {
        return Result<ControlEvent>::fail(r.error());
    }
    if (m_sequence == std::numeric_limits<std::uint64_t>::max()
        || m_inputSequence == std::numeric_limits<std::uint64_t>::max())
    {
        return Result<ControlEvent>::fail(
            contractError(QStringLiteral("sequence_exhausted"), PluginErrorCode::InvalidTransition));
    }
    if (auto r = validateWriteTime(nowMs); !r)
    {
        return Result<ControlEvent>::fail(r.error());
    }
    if (auto r = validateNoPendingExpiry(nowMs); !r)
    {
        return Result<ControlEvent>::fail(r.error());
    }

    const auto* control = m_profile.findControl(request.controlId);
    if (control == nullptr)
    {
        return Result<ControlEvent>::fail(
            contractError(QStringLiteral("unsupported_control"), PluginErrorCode::Unsupported));
    }
    if (control->acceptsInput.has_value() && !(*control->acceptsInput))
    {
        return Result<ControlEvent>::fail(
            contractError(QStringLiteral("permission_denied"), PluginErrorCode::PermissionDenied));
    }
    if (request.encoding != toQString(control->encoding))
    {
        return Result<ControlEvent>::fail(
            contractError(QStringLiteral("unsupported_encoding"), PluginErrorCode::Unsupported));
    }
    if (!control->admits(request.value))
    {
        return Result<ControlEvent>::fail(contractError(QStringLiteral("invalid_value")));
    }
    if (request.holdDurationMs.has_value())
    {
        if (auto r = validateHoldDuration(*request.holdDurationMs, *control); !r)
        {
            return Result<ControlEvent>::fail(r.error());
        }
    }
    if (request.expectedValue.has_value())
    {
        if (!m_inputs.contains(request.controlId)
            || !jsonValuesEqual(m_inputs.value(request.controlId), *request.expectedValue))
        {
            return Result<ControlEvent>::fail(
                contractError(QStringLiteral("stale_value"), PluginErrorCode::GenerationMismatch));
        }
    }
    if (disposition == ControlDisposition::Ignored && !reason.has_value())
    {
        return Result<ControlEvent>::fail(contractError(QStringLiteral("invalid_result")));
    }

    if (auto r = consumeWriteBudget(WriteClass::Input, auth.writerId, nowMs); !r)
    {
        return Result<ControlEvent>::fail(r.error());
    }

    const QJsonValue normalizedVal = normalizeJsonValue(request.value);
    std::optional<qint64> deadlineMs;
    if (disposition == ControlDisposition::Accepted && control->hold.has_value())
    {
        if (request.holdDurationMs.has_value()
            && !jsonValuesEqual(normalizedVal, control->hold->restValue))
        {
            deadlineMs = nowMs + *request.holdDurationMs;
            m_holds.insert(
                request.controlId,
                ActiveHold{request.controlId, *deadlineMs, normalizeJsonValue(control->hold->restValue)});
        }
        else
        {
            m_holds.remove(request.controlId);
        }
    }

    const ControlEvent event = appendEvent(
        ControlEventKind::Input,
        request.controlId,
        request.encoding,
        normalizedVal,
        disposition,
        mappedValue,
        reason,
        InputOrigin::Remote,
        nowMs,
        deadlineMs,
        auth.writerId);
    if (disposition == ControlDisposition::Accepted)
    {
        m_inputs.insert(request.controlId, normalizedVal);
    }
    return Result<ControlEvent>::ok(event);
}

Result<QJsonObject> SurfaceControlSession::holdInput(
    const ControlHoldRequest& request,
    qint64 nowMs,
    const SessionCallAuth& auth)
{
    // CRITICAL SAFETY INVARIANT (D11/D35): Hardware origin never accepts remote holds/renewals.
    if (m_origin == Origin::Hardware)
    {
        return Result<QJsonObject>::fail(contractError(
            QStringLiteral("permission_denied"),
            PluginErrorCode::PermissionDenied,
            QStringLiteral("Remote hold/renew is forbidden on hardware origin.")));
    }

    // If no value is supplied, treat as silent renewal of an existing hold lease.
    if (!request.value.has_value())
    {
        auto renewed = renewHold(request.expected, request.controlId, request.holdDurationMs, nowMs, auth);
        if (!renewed)
        {
            return Result<QJsonObject>::fail(renewed.error());
        }
        return Result<QJsonObject>::ok(renewed.value().toJson());
    }

    ControlInputRequest inputReq;
    inputReq.expected = request.expected;
    inputReq.expectedSequence = request.expectedSequence;
    inputReq.expectedInputSequence = request.expectedInputSequence;
    inputReq.controlId = request.controlId;
    inputReq.encoding = request.encoding;
    inputReq.value = *request.value;
    inputReq.holdDurationMs = request.holdDurationMs;

    auto ev = setInput(inputReq, nowMs, auth);
    if (!ev)
    {
        return Result<QJsonObject>::fail(ev.error());
    }
    return Result<QJsonObject>::ok(ev.value().toJson());
}

Result<ControlRenewResult> SurfaceControlSession::renewHold(
    const ControlExpected& identity,
    const QString& controlId,
    qint64 holdDurationMs,
    qint64 nowMs,
    const SessionCallAuth& auth)
{
    // CRITICAL SAFETY INVARIANT (D11/D35): Hardware origin never accepts remote renewals.
    if (m_origin == Origin::Hardware)
    {
        return Result<ControlRenewResult>::fail(contractError(
            QStringLiteral("permission_denied"),
            PluginErrorCode::PermissionDenied,
            QStringLiteral("Remote hold renewal is forbidden on hardware origin.")));
    }
    if (!auth.allowWrite)
    {
        return Result<ControlRenewResult>::fail(
            contractError(QStringLiteral("permission_denied"), PluginErrorCode::PermissionDenied));
    }
    if (m_frozen || m_faulted)
    {
        return Result<ControlRenewResult>::fail(
            contractError(QStringLiteral("session_frozen"), PluginErrorCode::InvalidTransition));
    }
    if (auto r = validateExpected(identity); !r)
    {
        return Result<ControlRenewResult>::fail(r.error());
    }
    if (auto r = validateWriterId(auth.writerId); !r)
    {
        return Result<ControlRenewResult>::fail(r.error());
    }
    if (auto r = validateReadTime(nowMs); !r)
    {
        return Result<ControlRenewResult>::fail(r.error());
    }
    if (auto r = validateNoPendingExpiry(nowMs); !r)
    {
        return Result<ControlRenewResult>::fail(r.error());
    }
    const auto* control = m_profile.findControl(controlId);
    if (control == nullptr)
    {
        return Result<ControlRenewResult>::fail(
            contractError(QStringLiteral("unsupported_control"), PluginErrorCode::Unsupported));
    }
    if (auto r = validateHoldDuration(holdDurationMs, *control); !r)
    {
        return Result<ControlRenewResult>::fail(r.error());
    }
    auto holdIt = m_holds.find(controlId);
    if (holdIt == m_holds.end() || holdIt->expiresAtMs <= nowMs)
    {
        return Result<ControlRenewResult>::fail(
            contractError(QStringLiteral("hold_expired"), PluginErrorCode::OwnershipExpired));
    }
    if (auto r = consumeWriteBudget(WriteClass::Renew, auth.writerId, nowMs); !r)
    {
        return Result<ControlRenewResult>::fail(r.error());
    }

    const qint64 newDeadline = nowMs + holdDurationMs;
    holdIt->expiresAtMs = newDeadline;
    m_lastTimeMs = nowMs;
    return Result<ControlRenewResult>::ok(ControlRenewResult{controlId, newDeadline, nowMs});
}

Result<ControlEvent> SurfaceControlSession::releaseInput(
    const ControlReleaseRequest& request,
    qint64 nowMs,
    const SessionCallAuth& auth)
{
    // CRITICAL SAFETY INVARIANT (D11/D35): Hardware origin never accepts remote release.
    if (m_origin == Origin::Hardware)
    {
        return Result<ControlEvent>::fail(contractError(
            QStringLiteral("permission_denied"),
            PluginErrorCode::PermissionDenied,
            QStringLiteral("Remote release is forbidden on hardware origin.")));
    }
    if (!auth.allowWrite)
    {
        return Result<ControlEvent>::fail(
            contractError(QStringLiteral("permission_denied"), PluginErrorCode::PermissionDenied));
    }
    if (m_frozen || m_faulted)
    {
        return Result<ControlEvent>::fail(
            contractError(QStringLiteral("session_frozen"), PluginErrorCode::InvalidTransition));
    }
    if (auto r = validateExpected(request.expected); !r)
    {
        return Result<ControlEvent>::fail(r.error());
    }
    const auto* control = m_profile.findControl(request.controlId);
    if (control == nullptr)
    {
        return Result<ControlEvent>::fail(
            contractError(QStringLiteral("unsupported_control"), PluginErrorCode::Unsupported));
    }
    if (!control->hold.has_value())
    {
        return Result<ControlEvent>::fail(
            contractError(QStringLiteral("unsupported_hold"), PluginErrorCode::Unsupported));
    }

    ControlInputRequest inputReq;
    inputReq.expected = request.expected;
    inputReq.expectedSequence = request.expectedSequence;
    inputReq.expectedInputSequence = request.expectedInputSequence;
    inputReq.controlId = request.controlId;
    inputReq.encoding = toQString(control->encoding);
    inputReq.value = control->hold->restValue;
    return setInput(inputReq, nowMs, auth);
}

Result<QVector<ControlEvent>> SurfaceControlSession::expireDueHolds(
    qint64 nowMs,
    const QString& writerId)
{
    if (auto r = validateWriteTime(nowMs); !r)
    {
        return Result<QVector<ControlEvent>>::fail(r.error());
    }
    if (auto r = validateWriterId(writerId); !r)
    {
        return Result<QVector<ControlEvent>>::fail(r.error());
    }

    const QVector<ControlHoldExpiry> due = dueHoldExpiries(nowMs);
    QVector<ControlEvent> emitted;
    emitted.reserve(due.size());
    for (const auto& expiry : due)
    {
        if (m_sequence == std::numeric_limits<std::uint64_t>::max()
            || m_inputSequence == std::numeric_limits<std::uint64_t>::max())
        {
            return Result<QVector<ControlEvent>>::fail(contractError(
                QStringLiteral("sequence_exhausted"),
                PluginErrorCode::InvalidTransition));
        }
        const auto* control = m_profile.findControl(expiry.controlId);
        if (control == nullptr || !control->hold.has_value())
        {
            return Result<QVector<ControlEvent>>::fail(contractError(
                QStringLiteral("invalid_transition"),
                PluginErrorCode::InvalidTransition));
        }
        m_holds.remove(expiry.controlId);
        m_inputs.insert(expiry.controlId, expiry.restValue);
        emitted.append(appendEvent(
            ControlEventKind::Input,
            expiry.controlId,
            toQString(control->encoding),
            expiry.restValue,
            ControlDisposition::Accepted,
            std::nullopt,
            QString::fromLatin1(kHoldExpiredReason),
            InputOrigin::Remote,
            nowMs,
            std::nullopt,
            writerId));
    }
    return Result<QVector<ControlEvent>>::ok(std::move(emitted));
}

Result<ControlEvent> SurfaceControlSession::recordFeedback(
    const ControlFeedbackRequest& request,
    qint64 nowMs,
    InputOrigin inputOrigin,
    const SessionCallAuth& auth,
    ControlDisposition disposition,
    std::optional<QString> reason)
{
    if (!auth.allowWrite)
    {
        return Result<ControlEvent>::fail(
            contractError(QStringLiteral("permission_denied"), PluginErrorCode::PermissionDenied));
    }
    if (m_frozen || m_faulted)
    {
        return Result<ControlEvent>::fail(
            contractError(QStringLiteral("session_frozen"), PluginErrorCode::InvalidTransition));
    }
    if (auto r = validateExpected(request.expected); !r)
    {
        return Result<ControlEvent>::fail(r.error());
    }
    if (request.expectedSequence.has_value())
    {
        if (auto r = validateSequence(*request.expectedSequence); !r)
        {
            return Result<ControlEvent>::fail(r.error());
        }
    }
    else if (!m_profile.capabilities.contains(QStringLiteral("feedback.unsequenced")))
    {
        return Result<ControlEvent>::fail(contractError(QStringLiteral("invalid_argument")));
    }

    if (auto r = validateWriterId(auth.writerId); !r)
    {
        return Result<ControlEvent>::fail(r.error());
    }
    if (auto r = validateWriteTime(nowMs); !r)
    {
        return Result<ControlEvent>::fail(r.error());
    }
    if (auto r = validateNoPendingExpiry(nowMs); !r)
    {
        return Result<ControlEvent>::fail(r.error());
    }

    const auto* control = m_profile.findControl(request.controlId);
    if (control == nullptr)
    {
        return Result<ControlEvent>::fail(
            contractError(QStringLiteral("unsupported_control"), PluginErrorCode::Unsupported));
    }
    const auto fbKind = controlFeedbackKindFromString(request.kind);
    if (!fbKind.has_value() || !control->feedbackKinds.contains(*fbKind))
    {
        return Result<ControlEvent>::fail(
            contractError(QStringLiteral("unsupported_feedback"), PluginErrorCode::Unsupported));
    }
    if (*fbKind == ControlFeedbackKind::Indicator)
    {
        const QString v = request.value.isString() ? request.value.toString() : QString();
        if (v != QLatin1String("off") && v != QLatin1String("on") && v != QLatin1String("blink"))
        {
            return Result<ControlEvent>::fail(contractError(QStringLiteral("invalid_value")));
        }
    }
    else
    {
        if (control->encoding == ControlEncoding::Boolean)
        {
            if (!request.value.isBool())
            {
                return Result<ControlEvent>::fail(contractError(QStringLiteral("invalid_value")));
            }
        }
        else
        {
            const auto num = finiteDouble(request.value);
            const auto& effectiveRange =
                control->feedbackRange.has_value() ? control->feedbackRange : control->range;
            if (!num.has_value() || !effectiveRange.has_value() || !effectiveRange->contains(*num))
            {
                return Result<ControlEvent>::fail(contractError(QStringLiteral("invalid_value")));
            }
        }
    }

    if (disposition == ControlDisposition::Ignored && !reason.has_value())
    {
        return Result<ControlEvent>::fail(contractError(QStringLiteral("invalid_result")));
    }
    if (auto r = consumeWriteBudget(WriteClass::Feedback, auth.writerId, nowMs); !r)
    {
        return Result<ControlEvent>::fail(r.error());
    }

    const QJsonValue normalizedVal = normalizeJsonValue(request.value);
    const ControlEvent event = appendEvent(
        ControlEventKind::Feedback,
        request.controlId,
        request.kind,
        normalizedVal,
        disposition,
        std::nullopt,
        reason,
        inputOrigin,
        nowMs,
        std::nullopt,
        auth.writerId);
    if (disposition == ControlDisposition::Accepted)
    {
        m_feedback[request.controlId].insert(request.kind, normalizedVal);
    }
    return Result<ControlEvent>::ok(event);
}

Result<std::optional<ControlEvent>> SurfaceControlSession::recordActualTelemetry(
    const QString& controlId,
    const QJsonValue& value,
    bool motionActive,
    qint64 nowMs,
    const QString& writerId)
{
    if (auto r = validateWriteTime(nowMs); !r)
    {
        return Result<std::optional<ControlEvent>>::fail(r.error());
    }
    if (auto r = validateWriterId(writerId); !r)
    {
        return Result<std::optional<ControlEvent>>::fail(r.error());
    }
    const auto* control = m_profile.findControl(controlId);
    if (control == nullptr)
    {
        return Result<std::optional<ControlEvent>>::fail(
            contractError(QStringLiteral("unsupported_control"), PluginErrorCode::Unsupported));
    }
    if (!control->admits(value))
    {
        return Result<std::optional<ControlEvent>>::fail(
            contractError(QStringLiteral("invalid_value")));
    }

    const QJsonValue normalizedVal = normalizeJsonValue(value);
    ActualTrack& track = m_actualTracks[controlId];
    const bool firstSample = !track.hasValue;
    const bool valueChanged = firstSample || !jsonValuesEqual(track.lastValue, normalizedVal);
    const bool motionTransition = (track.motionActive != motionActive);
    const bool idleUnchanged = !valueChanged && !motionActive && !motionTransition;

    track.lastValue = normalizedVal;
    track.hasValue = true;
    track.motionActive = motionActive;
    m_lastTimeMs = nowMs;

    // Decision D14: idle does not enter journal; first/last transitions are immediate;
    // continuous actual changes are throttled at 4Hz (250ms default).
    if (idleUnchanged)
    {
        return Result<std::optional<ControlEvent>>::ok(std::nullopt);
    }

    const bool immediate = firstSample || motionTransition;
    const bool throttleDue =
        !track.lastEventMs.has_value() || (nowMs - *track.lastEventMs) >= m_actualThrottleMs;

    if (!immediate && !(valueChanged && throttleDue))
    {
        return Result<std::optional<ControlEvent>>::ok(std::nullopt);
    }

    track.lastEventMs = nowMs;
    const ControlEvent event = appendEvent(
        ControlEventKind::Actual,
        controlId,
        toQString(control->encoding),
        normalizedVal,
        ControlDisposition::Accepted,
        std::nullopt,
        std::nullopt,
        m_origin == Origin::Hardware ? InputOrigin::Hardware : InputOrigin::Interface,
        nowMs,
        std::nullopt,
        writerId);
    return Result<std::optional<ControlEvent>>::ok(event);
}

Result<ControlEvent> SurfaceControlSession::recordHardwareInput(
    const ControlHardwareObservation& observation,
    qint64 nowMs,
    ControlDisposition disposition,
    std::optional<QJsonValue> mappedValue,
    std::optional<QString> reason,
    const QString& writerId)
{
    if (auto r = validateExpected(observation.expected); !r)
    {
        return Result<ControlEvent>::fail(r.error());
    }
    if (m_origin != Origin::Hardware || m_linkState != ControlLinkState::Connected)
    {
        return Result<ControlEvent>::fail(
            contractError(QStringLiteral("invalid_transition"), PluginErrorCode::InvalidTransition));
    }
    if (auto r = validateWriteTime(nowMs); !r)
    {
        return Result<ControlEvent>::fail(r.error());
    }
    if (auto r = validateWriterId(writerId); !r)
    {
        return Result<ControlEvent>::fail(r.error());
    }
    if (m_inputSequence == std::numeric_limits<std::uint64_t>::max())
    {
        return Result<ControlEvent>::fail(
            contractError(QStringLiteral("sequence_exhausted"), PluginErrorCode::InvalidTransition));
    }
    const auto* control = m_profile.findControl(observation.controlId);
    if (control == nullptr)
    {
        return Result<ControlEvent>::fail(
            contractError(QStringLiteral("unsupported_control"), PluginErrorCode::Unsupported));
    }
    if (observation.encoding != toQString(control->encoding))
    {
        return Result<ControlEvent>::fail(
            contractError(QStringLiteral("unsupported_encoding"), PluginErrorCode::Unsupported));
    }
    if (!control->admits(observation.value))
    {
        return Result<ControlEvent>::fail(contractError(QStringLiteral("invalid_value")));
    }
    if (disposition == ControlDisposition::Ignored && !reason.has_value())
    {
        return Result<ControlEvent>::fail(contractError(QStringLiteral("invalid_result")));
    }

    const QJsonValue normalizedVal = normalizeJsonValue(observation.value);
    const ControlEvent event = appendEvent(
        ControlEventKind::Input,
        observation.controlId,
        observation.encoding,
        normalizedVal,
        disposition,
        mappedValue,
        reason,
        InputOrigin::Hardware,
        nowMs,
        std::nullopt,
        writerId);
    if (disposition == ControlDisposition::Accepted)
    {
        m_inputs.insert(observation.controlId, normalizedVal);
    }
    return Result<ControlEvent>::ok(event);
}

Result<void> SurfaceControlSession::transitionHardware(
    const QString& newEpoch,
    ControlLinkState newLinkState,
    qint64 nowMs,
    const std::optional<ControlProfile>& newProfile)
{
    if (m_origin != Origin::Hardware || newEpoch.isEmpty() || newEpoch == m_expected.epoch)
    {
        return Result<void>::fail(
            contractError(QStringLiteral("invalid_transition"), PluginErrorCode::InvalidTransition));
    }
    if (auto r = validateWriteTime(nowMs); !r)
    {
        return r;
    }

    const ControlProfile targetProfile = newProfile.value_or(m_profile);
    if (!targetProfile.capabilities.contains(QStringLiteral("hardware")))
    {
        return Result<void>::fail(contractError(QStringLiteral("invalid_profile")));
    }

    SurfaceControlSessionConfig cfg;
    cfg.instanceId = m_expected.instanceId;
    cfg.epoch = newEpoch;
    cfg.origin = Origin::Hardware;
    cfg.clockMode = m_clockMode;
    cfg.profile = targetProfile;
    cfg.eventCapacity = m_eventCapacity;
    cfg.actualThrottleMs = m_actualThrottleMs;
    cfg.maxCatchUpMs = m_maxCatchUpMs;
    cfg.writeLimits = m_writeLimits;
    cfg.inputEventCapacity = m_inputEventCapacity;

    auto next = create(cfg);
    if (!next)
    {
        return Result<void>::fail(next.error());
    }
    next.value().m_lastTimeMs = nowMs;
    next.value().m_linkState = newLinkState;
    *this = std::move(next.value());
    return Result<void>::ok();
}

Result<QVector<ControlEvent>> SurfaceControlSession::advance(qint64 nowMs, const QString& writerId)
{
    // Decision D15: realtime mode rejects explicit advance.
    if (m_clockMode == ClockMode::Realtime)
    {
        return Result<QVector<ControlEvent>>::fail(contractError(
            QStringLiteral("realtime_advance_rejected"),
            PluginErrorCode::Unsupported,
            QStringLiteral("Manual clock advance is forbidden in realtime mode.")));
    }
    if (auto r = validateReadTime(nowMs); !r)
    {
        return Result<QVector<ControlEvent>>::fail(r.error());
    }
    if (m_frozen || m_faulted)
    {
        return Result<QVector<ControlEvent>>::fail(
            contractError(QStringLiteral("session_frozen"), PluginErrorCode::InvalidTransition));
    }

    // Decision D15: catch-up gap > 2s faults, revokes active holds, and freezes session.
    if (m_lastTimeMs.has_value() && (nowMs - *m_lastTimeMs) > m_maxCatchUpMs)
    {
        m_faulted = true;
        m_frozen = true;
        m_faultCode = QStringLiteral("host_clock_gap");
        m_holds.clear();
        m_lastTimeMs = nowMs;
        return Result<QVector<ControlEvent>>::fail(contractError(
            QStringLiteral("host_clock_gap"),
            PluginErrorCode::InvalidTransition,
            QStringLiteral("Clock catch-up exceeded 2s; session faulted, holds revoked, and frozen.")));
    }

    auto expired = expireDueHolds(nowMs, writerId);
    if (!expired)
    {
        return expired;
    }
    m_lastTimeMs = nowMs;
    return expired;
}

Result<ControlDiscovery> SurfaceControlSession::reset(
    const ControlExpected& oldExpected,
    const QString& expectedSequence,
    const QString& newEpoch,
    qint64 nowMs,
    const SessionCallAuth& auth,
    const std::optional<ControlProfile>& newProfile)
{
    // CRITICAL SAFETY INVARIANT (D11/D35): Hardware origin never permits remote reset.
    if (m_origin == Origin::Hardware)
    {
        return Result<ControlDiscovery>::fail(contractError(
            QStringLiteral("permission_denied"),
            PluginErrorCode::PermissionDenied,
            QStringLiteral("Remote reset is forbidden on hardware origin.")));
    }
    // Decision D15: reset requires both write and independent admin permission (default false).
    if (!auth.allowWrite || !auth.allowAdmin)
    {
        return Result<ControlDiscovery>::fail(contractError(
            QStringLiteral("permission_denied"),
            PluginErrorCode::PermissionDenied,
            QStringLiteral("Session reset requires write and admin privileges.")));
    }
    if (auto r = validateExpected(oldExpected); !r)
    {
        return Result<ControlDiscovery>::fail(r.error());
    }
    if (auto r = validateSequence(expectedSequence); !r)
    {
        return Result<ControlDiscovery>::fail(r.error());
    }
    if (auto r = validateWriterId(auth.writerId); !r)
    {
        return Result<ControlDiscovery>::fail(r.error());
    }
    if (auto r = validateWriteTime(nowMs); !r)
    {
        return Result<ControlDiscovery>::fail(r.error());
    }
    if (!m_faulted && !m_frozen)
    {
        if (auto r = validateNoPendingExpiry(nowMs); !r)
        {
            return Result<ControlDiscovery>::fail(r.error());
        }
    }
    if (newEpoch.isEmpty() || newEpoch == m_expected.epoch)
    {
        return Result<ControlDiscovery>::fail(contractError(QStringLiteral("invalid_argument")));
    }
    if (auto r = consumeWriteBudget(WriteClass::Admin, auth.writerId, nowMs); !r)
    {
        return Result<ControlDiscovery>::fail(r.error());
    }

    const QMap<QString, BudgetBucket> preservedBudgets = m_budgets;

    SurfaceControlSessionConfig cfg;
    cfg.instanceId = m_expected.instanceId;
    cfg.epoch = newEpoch;
    cfg.origin = m_origin;
    cfg.clockMode = m_clockMode;
    cfg.profile = newProfile.value_or(m_profile);
    cfg.eventCapacity = m_eventCapacity;
    cfg.actualThrottleMs = m_actualThrottleMs;
    cfg.maxCatchUpMs = m_maxCatchUpMs;
    cfg.writeLimits = m_writeLimits;
    cfg.inputEventCapacity = m_inputEventCapacity;

    auto next = create(cfg);
    if (!next)
    {
        return Result<ControlDiscovery>::fail(next.error());
    }
    next.value().m_lastTimeMs = nowMs;
    next.value().m_budgets = preservedBudgets;
    *this = std::move(next.value());
    return Result<ControlDiscovery>::ok(discovery());
}

Result<void> SurfaceControlSession::validateReadTime(qint64 nowMs) const
{
    if (m_lastTimeMs.has_value() && nowMs < *m_lastTimeMs)
    {
        return Result<void>::fail(
            contractError(QStringLiteral("invalid_time"), PluginErrorCode::InvalidTime));
    }
    return Result<void>::ok();
}

Result<void> SurfaceControlSession::validateWriteTime(qint64 nowMs) const
{
    if (auto r = validateReadTime(nowMs); !r)
    {
        return r;
    }
    if (m_sequence == std::numeric_limits<std::uint64_t>::max())
    {
        return Result<void>::fail(
            contractError(QStringLiteral("sequence_exhausted"), PluginErrorCode::InvalidTransition));
    }
    return Result<void>::ok();
}

Result<void> SurfaceControlSession::validateSequence(const QString& value) const
{
    const auto parsed = parseCanonicalUint64(value);
    if (!parsed.has_value())
    {
        return Result<void>::fail(contractError(QStringLiteral("invalid_argument")));
    }
    if (*parsed != m_sequence)
    {
        return Result<void>::fail(
            contractError(QStringLiteral("stale_sequence"), PluginErrorCode::GenerationMismatch));
    }
    return Result<void>::ok();
}

Result<void> SurfaceControlSession::validateInputSequence(const QString& value) const
{
    const auto parsed = parseCanonicalUint64(value);
    if (!parsed.has_value())
    {
        return Result<void>::fail(contractError(QStringLiteral("invalid_argument")));
    }
    if (*parsed != m_inputSequence)
    {
        return Result<void>::fail(contractError(
            QStringLiteral("stale_input_sequence"),
            PluginErrorCode::GenerationMismatch));
    }
    return Result<void>::ok();
}

Result<void> SurfaceControlSession::validateWriterId(const QString& writerId) const
{
    if (m_profile.capabilities.contains(QStringLiteral("events.writer_id")))
    {
        if (!isValidControlIdentifier(writerId))
        {
            return Result<void>::fail(contractError(QStringLiteral("invalid_argument")));
        }
    }
    else if (!writerId.isEmpty())
    {
        return Result<void>::fail(contractError(QStringLiteral("invalid_argument")));
    }
    return Result<void>::ok();
}

Result<void> SurfaceControlSession::consumeWriteBudget(
    WriteClass writeClass,
    const QString& writerId,
    qint64 nowMs)
{
    if (!m_writeLimits.has_value())
    {
        return Result<void>::ok();
    }
    const int limit = m_writeLimits->limitFor(writeClass);
    const qint64 windowMs = m_writeLimits->windowMs;
    const QString key = budgetKey(writerId, writeClass);
    BudgetBucket& bucket = m_budgets[key];

    if (!bucket.initialized || (nowMs - bucket.windowStartMs) >= windowMs)
    {
        bucket.windowStartMs = nowMs;
        bucket.count = 0;
        bucket.initialized = true;
    }
    if (bucket.count >= limit)
    {
        return Result<void>::fail(contractError(
            QStringLiteral("rate_limited"),
            PluginErrorCode::PermissionDenied,
            QStringLiteral("Write budget exceeded for this class in the current window.")));
    }
    ++bucket.count;
    return Result<void>::ok();
}

Result<void> SurfaceControlSession::validateHoldDuration(
    qint64 durationMs,
    const ControlDescriptor& control) const
{
    if (!control.hold.has_value())
    {
        return Result<void>::fail(
            contractError(QStringLiteral("unsupported_hold"), PluginErrorCode::Unsupported));
    }
    if (durationMs <= 0 || durationMs > control.hold->maxHoldMs)
    {
        return Result<void>::fail(contractError(QStringLiteral("invalid_argument")));
    }
    return Result<void>::ok();
}

ControlEvent SurfaceControlSession::appendEvent(
    ControlEventKind kind,
    const QString& controlId,
    const QString& encoding,
    const QJsonValue& value,
    ControlDisposition disposition,
    const std::optional<QJsonValue>& mappedValue,
    const std::optional<QString>& reason,
    InputOrigin inputOrigin,
    qint64 nowMs,
    const std::optional<qint64>& holdDeadlineMs,
    const QString& writerId)
{
    ++m_sequence;
    if (kind == ControlEventKind::Input)
    {
        ++m_inputSequence;
    }

    ControlEvent ev;
    ev.expected = m_expected;
    ev.sequence = QString::number(m_sequence);
    ev.inputSequence = publicInputSequence();
    if (!writerId.isEmpty())
    {
        ev.writerId = writerId;
    }
    ev.timeMs = nowMs;
    ev.source = (m_origin == Origin::Hardware) ? PluginSource::Hardware : PluginSource::Simulation;
    ev.origin = inputOrigin;
    ev.kind = kind;
    ev.controlId = controlId;
    ev.encoding = encoding;
    ev.value = value;
    ev.disposition = disposition;
    if (mappedValue.has_value())
    {
        ev.mappedValue = normalizeJsonValue(*mappedValue);
    }
    ev.reason = reason;
    ev.holdDeadlineMs = holdDeadlineMs;

    if (kind == ControlEventKind::Input && m_inputEventCapacity.has_value())
    {
        m_inputRecords.append(ev);
        if (m_inputRecords.size() > *m_inputEventCapacity)
        {
            m_inputRecords.remove(0, m_inputRecords.size() - *m_inputEventCapacity);
        }
    }

    m_records.append(ev);
    if (m_records.size() > m_eventCapacity)
    {
        m_records.remove(0, m_records.size() - m_eventCapacity);
    }
    m_lastTimeMs = nowMs;
    return ev;
}

} // namespace astro::plugins
