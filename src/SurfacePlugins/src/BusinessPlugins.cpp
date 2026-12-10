#include "AstroController/SurfacePlugins/BusinessPlugins.h"

#include <QJsonArray>

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace astro::plugins
{

namespace
{

PluginError simError(const QString& domainCode, const QString& message)
{
    PluginErrorCode code = PluginErrorCode::InvalidTransition;
    if (domainCode == QLatin1String("not_initialized"))
    {
        code = PluginErrorCode::NotInitialized;
    }
    else if (domainCode == QLatin1String("stale_generation"))
    {
        code = PluginErrorCode::GenerationMismatch;
    }
    else if (domainCode == QLatin1String("control_expired"))
    {
        code = PluginErrorCode::OwnershipExpired;
    }
    else if (domainCode == QLatin1String("invalid_control"))
    {
        code = PluginErrorCode::PermissionDenied;
    }
    else if (domainCode == QLatin1String("unsupported"))
    {
        code = PluginErrorCode::Unsupported;
    }
    else if (domainCode == QLatin1String("invalid_argument"))
    {
        code = PluginErrorCode::InvalidParameter;
    }
    return PluginError::make(code, domainCode, message);
}

bool allFinite(const QVector<double>& values)
{
    return std::all_of(values.cbegin(), values.cend(), [](double v) { return std::isfinite(v); });
}

QJsonArray doubleArray(const QVector<double>& values)
{
    QJsonArray arr;
    for (double v : values)
    {
        arr.append(v);
    }
    return arr;
}

bool isValidToolName(const QString& name)
{
    if (!name.startsWith(QLatin1String("surface_")))
    {
        return false;
    }
    const QByteArray utf8 = name.toUtf8();
    if (utf8.isEmpty() || utf8.size() > 64)
    {
        return false;
    }
    for (const char ch : utf8)
    {
        const auto b = static_cast<unsigned char>(ch);
        const bool ok = (b >= 'A' && b <= 'Z') || (b >= 'a' && b <= 'z')
                        || (b >= '0' && b <= '9') || b == '_' || b == '-';
        if (!ok)
        {
            return false;
        }
    }
    return true;
}

} // namespace

// ============================================================================
// AgentPlugin
// ============================================================================

QString toQString(AgentRunState state)
{
    switch (state)
    {
    case AgentRunState::Idle:
        return QStringLiteral("idle");
    case AgentRunState::Running:
        return QStringLiteral("running");
    case AgentRunState::WaitingApproval:
        return QStringLiteral("waiting_approval");
    case AgentRunState::Paused:
        return QStringLiteral("paused");
    case AgentRunState::Completed:
        return QStringLiteral("completed");
    case AgentRunState::Failed:
        return QStringLiteral("failed");
    case AgentRunState::Offline:
        return QStringLiteral("offline");
    }
    return QStringLiteral("idle");
}

std::optional<AgentRunState> agentRunStateFromString(const QString& text)
{
    if (text == QLatin1String("idle"))
    {
        return AgentRunState::Idle;
    }
    if (text == QLatin1String("running"))
    {
        return AgentRunState::Running;
    }
    if (text == QLatin1String("waiting_approval") || text == QLatin1String("waitingApproval"))
    {
        return AgentRunState::WaitingApproval;
    }
    if (text == QLatin1String("paused"))
    {
        return AgentRunState::Paused;
    }
    if (text == QLatin1String("completed"))
    {
        return AgentRunState::Completed;
    }
    if (text == QLatin1String("failed"))
    {
        return AgentRunState::Failed;
    }
    if (text == QLatin1String("offline"))
    {
        return AgentRunState::Offline;
    }
    return std::nullopt;
}

IndicatorSemantic indicatorSemanticFor(AgentRunState state)
{
    switch (state)
    {
    case AgentRunState::Idle:
        return IndicatorSemantic::Idle;
    case AgentRunState::Running:
        return IndicatorSemantic::Active;
    case AgentRunState::WaitingApproval:
        return IndicatorSemantic::Attention;
    case AgentRunState::Paused:
        return IndicatorSemantic::Queued;
    case AgentRunState::Completed:
        return IndicatorSemantic::Done;
    case AgentRunState::Failed:
        return IndicatorSemantic::Fault;
    case AgentRunState::Offline:
        return IndicatorSemantic::Stopped;
    }
    return IndicatorSemantic::Idle;
}

bool isAgentStateActive(AgentRunState state)
{
    return state == AgentRunState::Running || state == AgentRunState::WaitingApproval;
}

QString toQString(AgentApprovalPolicy policy)
{
    switch (policy)
    {
    case AgentApprovalPolicy::AnyOrigin:
        return QStringLiteral("anyOrigin");
    case AgentApprovalPolicy::LocalOrigins:
        return QStringLiteral("localOrigins");
    case AgentApprovalPolicy::InterfaceOnly:
        return QStringLiteral("interfaceOnly");
    }
    return QStringLiteral("anyOrigin");
}

QJsonObject AgentSlot::toJson() const
{
    return QJsonObject{
        {QStringLiteral("id"), id},
        {QStringLiteral("state"), toQString(state)},
        {QStringLiteral("progress"), progress},
        {QStringLiteral("status_key"), statusKey},
        {QStringLiteral("last_updated"), lastUpdated},
    };
}

Result<AgentStateMachine> AgentStateMachine::create(int slotCount, double initialTimeSec)
{
    if (slotCount <= 0)
    {
        return Result<AgentStateMachine>::fail(PluginError::make(
            PluginErrorCode::InvalidParameter,
            QStringLiteral("invalidParameter"),
            QStringLiteral("slotCount must be positive."),
            QJsonObject{{QStringLiteral("slotCount"), slotCount}}));
    }
    if (!std::isfinite(initialTimeSec))
    {
        return Result<AgentStateMachine>::fail(PluginError::make(PluginErrorCode::InvalidTime));
    }

    AgentStateMachine machine;
    machine.m_slots.reserve(slotCount);
    for (int i = 1; i <= slotCount; ++i)
    {
        machine.m_slots.append(AgentSlot{
            i,
            AgentRunState::Idle,
            0.0,
            QStringLiteral("agent.awaitingTask"),
            initialTimeSec,
        });
    }
    return Result<AgentStateMachine>::ok(std::move(machine));
}

bool AgentStateMachine::allowsTransition(AgentRunState from, AgentRunState to)
{
    if (from == to || to == AgentRunState::Failed || to == AgentRunState::Offline)
    {
        return true;
    }
    switch (from)
    {
    case AgentRunState::Idle:
        return to == AgentRunState::Running || to == AgentRunState::Paused;
    case AgentRunState::Running:
        return to == AgentRunState::WaitingApproval || to == AgentRunState::Paused
               || to == AgentRunState::Completed;
    case AgentRunState::WaitingApproval:
        return to == AgentRunState::Running || to == AgentRunState::Paused;
    case AgentRunState::Paused:
        return to == AgentRunState::Running || to == AgentRunState::Idle;
    case AgentRunState::Completed:
        return to == AgentRunState::Running || to == AgentRunState::Idle;
    case AgentRunState::Failed:
        return to == AgentRunState::Running || to == AgentRunState::Idle;
    case AgentRunState::Offline:
        return to == AgentRunState::Idle || to == AgentRunState::Running;
    }
    return false;
}

std::optional<AgentSlot> AgentStateMachine::slot(int slotId) const
{
    if (slotId < 1 || slotId > m_slots.size())
    {
        return std::nullopt;
    }
    return m_slots.at(slotId - 1);
}

Result<AgentSlot> AgentStateMachine::transition(
    int slotId,
    AgentRunState toState,
    std::optional<double> progress,
    std::optional<QString> statusKey,
    double timeSec)
{
    if (slotId < 1 || slotId > m_slots.size())
    {
        return Result<AgentSlot>::fail(PluginError::make(
            PluginErrorCode::IndexOutOfRange,
            QStringLiteral("indexOutOfRange"),
            QStringLiteral("Agent slot index %1 is out of range.").arg(slotId),
            QJsonObject{{QStringLiteral("index"), slotId}}));
    }
    AgentSlot& target = m_slots[slotId - 1];
    if (!std::isfinite(timeSec) || timeSec < target.lastUpdated)
    {
        return Result<AgentSlot>::fail(PluginError::make(PluginErrorCode::InvalidTime));
    }
    if (!allowsTransition(target.state, toState))
    {
        return Result<AgentSlot>::fail(PluginError::make(
            PluginErrorCode::InvalidTransition,
            QStringLiteral("invalidTransition"),
            QStringLiteral("Disallowed agent slot transition."),
            QJsonObject{
                {QStringLiteral("index"), slotId},
                {QStringLiteral("from"), toQString(target.state)},
                {QStringLiteral("to"), toQString(toState)},
            }));
    }
    if (progress.has_value() && !std::isfinite(*progress))
    {
        return Result<AgentSlot>::fail(PluginError::make(
            PluginErrorCode::InvalidParameter,
            QStringLiteral("invalidParameter"),
            QStringLiteral("Progress must be finite."),
            QJsonObject{{QStringLiteral("field"), QStringLiteral("progress")}}));
    }

    target.state = toState;
    if (progress.has_value())
    {
        target.progress = std::clamp(*progress, 0.0, 1.0);
    }
    if (statusKey.has_value())
    {
        target.statusKey = *statusKey;
    }
    target.lastUpdated = timeSec;
    return Result<AgentSlot>::ok(target);
}

Result<AgentSlot> AgentStateMachine::updateProgress(
    int slotId,
    double progress,
    const QString& statusKey,
    double timeSec)
{
    const auto current = slot(slotId);
    if (!current.has_value())
    {
        return Result<AgentSlot>::fail(PluginError::make(
            PluginErrorCode::IndexOutOfRange,
            QStringLiteral("indexOutOfRange"),
            QStringLiteral("Agent slot index out of range."),
            QJsonObject{{QStringLiteral("index"), slotId}}));
    }
    if (current->state != AgentRunState::Running)
    {
        return Result<AgentSlot>::fail(PluginError::make(PluginErrorCode::InvalidTransition));
    }
    return transition(slotId, AgentRunState::Running, progress, statusKey, timeSec);
}

Result<AgentPlugin> AgentPlugin::create(
    int slotCount,
    AgentApprovalPolicy approvalPolicy,
    double initialTimeSec)
{
    auto machine = AgentStateMachine::create(slotCount, initialTimeSec);
    if (!machine)
    {
        return Result<AgentPlugin>::fail(machine.error());
    }
    AgentPlugin plugin;
    plugin.m_machine = machine.takeValue();
    plugin.m_approvalPolicy = approvalPolicy;
    plugin.m_lastTime = initialTimeSec;
    return Result<AgentPlugin>::ok(std::move(plugin));
}

QString AgentPlugin::indicatorIdForSlot(int slotId)
{
    return QStringLiteral("agent.slot.%1").arg(slotId);
}

PluginManifest AgentPlugin::manifest() const
{
    return PluginManifest{
        QString::fromLatin1(kPluginId),
        QStringLiteral("0.1.0"),
        QStringLiteral("1.0"),
        PluginSource::Mock,
    };
}

SurfaceDescriptor AgentPlugin::surface() const
{
    SurfaceDescriptor desc;
    desc.actions.append(ActionDescriptor{
        QString::fromLatin1(kPrimaryActionId),
        QStringLiteral("agent.primary"),
        static_cast<int>(m_machine.agentSlots().size()),
    });
    for (const auto& slot : m_machine.agentSlots())
    {
        desc.indicators.append(IndicatorDescriptor{
            indicatorIdForSlot(slot.id),
            QStringLiteral("agent.slot"),
        });
    }
    return desc;
}

PluginSnapshot AgentPlugin::snapshot() const
{
    PluginSnapshot snap;
    snap.isStarted = m_isStarted;
    for (const auto& slot : m_machine.agentSlots())
    {
        snap.indicators.insert(
            indicatorIdForSlot(slot.id),
            IndicatorState{indicatorSemanticFor(slot.state), slot.progress});
    }
    return snap;
}

QVector<RemoteToolDescriptor> AgentPlugin::tools() const
{
    const QJsonObject slotObj = schema::objectSchema({
        {QStringLiteral("id"), schema::integerSchema()},
        {QStringLiteral("state"), schema::stringSchema()},
        {QStringLiteral("progress"), schema::numberSchema()},
        {QStringLiteral("status_key"), schema::stringSchema()},
        {QStringLiteral("last_updated"), schema::numberSchema()},
    });
    const QJsonObject outputSchema = schema::objectSchema({
        {QStringLiteral("slots"), schema::arraySchema(slotObj)},
    });

    RemoteToolDescriptor snapTool;
    snapTool.name = QStringLiteral("surface_agent_snapshot");
    snapTool.inputSchema = schema::objectSchema({{QStringLiteral("instance_id"), schema::stringSchema()}});
    snapTool.outputSchema = outputSchema;
    snapTool.isMutation = false;

    RemoteToolDescriptor primaryTool;
    primaryTool.name = QStringLiteral("surface_agent_primary");
    primaryTool.inputSchema = schema::objectSchema({
        {QStringLiteral("instance_id"), schema::stringSchema()},
        {QStringLiteral("slot"), schema::integerSchema(1)},
    });
    primaryTool.outputSchema = outputSchema;
    primaryTool.isMutation = true;

    RemoteToolDescriptor interruptTool;
    interruptTool.name = QStringLiteral("surface_agent_interrupt");
    interruptTool.inputSchema = primaryTool.inputSchema;
    interruptTool.outputSchema = outputSchema;
    interruptTool.isMutation = true;

    return {snapTool, primaryTool, interruptTool};
}

Result<PluginUpdate> AgentPlugin::handle(const PluginInput& input, double timeSec)
{
    if (!std::isfinite(timeSec) || timeSec < m_lastTime)
    {
        return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::InvalidTime));
    }

    // Copy-and-commit so failed calls mutate neither state nor clock.
    AgentPlugin next = *this;
    QVector<PluginEvent> events;

    switch (input.kind)
    {
    case PluginInput::Kind::Start:
        next.m_isStarted = true;
        break;
    case PluginInput::Kind::Stop:
        for (const auto& s : next.m_machine.agentSlots())
        {
            if (isAgentStateActive(s.state))
            {
                auto res = next.m_machine.transition(
                    s.id,
                    AgentRunState::Paused,
                    std::nullopt,
                    QStringLiteral("agent.stopped"),
                    timeSec);
                if (!res)
                {
                    return Result<PluginUpdate>::fail(res.error());
                }
                events.append(makeSlotEvent(res.value()));
            }
        }
        next.m_timelines.clear();
        next.m_isStarted = false;
        break;
    case PluginInput::Kind::Advance:
        if (next.m_isStarted)
        {
            const QList<int> ids = next.m_timelines.keys();
            for (const int id : ids)
            {
                Timeline tl = next.m_timelines.value(id);
                while (!tl.stages.isEmpty() && timeSec >= tl.anchor + tl.stages.first().offset)
                {
                    const Stage stage = tl.stages.first();
                    auto res = next.m_machine.transition(
                        id,
                        stage.state,
                        stage.progress,
                        stage.statusKey,
                        tl.anchor + stage.offset);
                    if (!res)
                    {
                        return Result<PluginUpdate>::fail(res.error());
                    }
                    events.append(makeSlotEvent(res.value()));
                    tl.stages.removeFirst();
                }
                if (tl.stages.isEmpty())
                {
                    next.m_timelines.remove(id);
                }
                else
                {
                    next.m_timelines.insert(id, tl);
                }
            }
        }
        break;
    case PluginInput::Kind::Invoke:
    {
        if (!next.m_isStarted)
        {
            return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::Stopped));
        }
        if (input.action.pluginId != QLatin1String(kPluginId)
            || input.action.actionId != QLatin1String(kPrimaryActionId))
        {
            return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::UnknownAction));
        }
        if (!input.action.index.has_value())
        {
            return Result<PluginUpdate>::fail(PluginError::make(
                PluginErrorCode::IndexOutOfRange,
                QStringLiteral("indexOutOfRange"),
                QStringLiteral("Missing slot index.")));
        }
        const int slotId = *input.action.index;
        const auto currentOpt = next.m_machine.slot(slotId);
        if (!currentOpt.has_value())
        {
            return Result<PluginUpdate>::fail(PluginError::make(
                PluginErrorCode::IndexOutOfRange,
                QStringLiteral("indexOutOfRange"),
                QStringLiteral("Slot index out of range."),
                QJsonObject{{QStringLiteral("index"), slotId}}));
        }
        switch (currentOpt->state)
        {
        case AgentRunState::Idle:
        case AgentRunState::Paused:
        case AgentRunState::Completed:
        case AgentRunState::Failed:
        case AgentRunState::Offline:
        {
            auto res = next.m_machine.transition(
                slotId,
                AgentRunState::Running,
                0.0,
                QStringLiteral("agent.mock.running"),
                timeSec);
            if (!res)
            {
                return Result<PluginUpdate>::fail(res.error());
            }
            events.append(makeSlotEvent(res.value()));
            next.m_timelines.insert(slotId, Timeline{timeSec, initialStages()});
            break;
        }
        case AgentRunState::Running:
        {
            auto res = next.m_machine.transition(
                slotId,
                AgentRunState::Paused,
                std::nullopt,
                QStringLiteral("agent.paused"),
                timeSec);
            if (!res)
            {
                return Result<PluginUpdate>::fail(res.error());
            }
            events.append(makeSlotEvent(res.value()));
            next.m_timelines.remove(slotId);
            break;
        }
        case AgentRunState::WaitingApproval:
        {
            if (auto perm = next.checkApprovalPermission(input.origin); !perm)
            {
                return Result<PluginUpdate>::fail(perm.error());
            }
            auto res = next.m_machine.transition(
                slotId,
                AgentRunState::Running,
                0.64,
                QStringLiteral("agent.mock.approved"),
                timeSec);
            if (!res)
            {
                return Result<PluginUpdate>::fail(res.error());
            }
            events.append(makeSlotEvent(res.value()));
            next.m_timelines.insert(slotId, Timeline{timeSec, approvedStages()});
            break;
        }
        }
        break;
    }
    case PluginInput::Kind::ParameterChanged:
        if (!next.m_isStarted)
        {
            return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::Stopped));
        }
        return Result<PluginUpdate>::fail(PluginError::make(
            PluginErrorCode::InvalidParameter,
            QStringLiteral("invalidParameter"),
            QStringLiteral("AgentPlugin does not accept parameters."),
            QJsonObject{{QStringLiteral("parameter"), input.parameterId}}));
    }

    next.m_lastTime = timeSec;
    *this = std::move(next);
    return Result<PluginUpdate>::ok(PluginUpdate{{}, snapshot().indicators, events});
}

Result<QJsonObject> AgentPlugin::callTool(
    const QString& name,
    const QJsonObject& arguments,
    double timeSec)
{
    if (name == QLatin1String("surface_agent_snapshot"))
    {
        QJsonArray arr;
        for (const auto& s : m_machine.agentSlots())
        {
            arr.append(s.toJson());
        }
        return Result<QJsonObject>::ok(QJsonObject{{QStringLiteral("slots"), arr}});
    }
    if (name == QLatin1String("surface_agent_primary"))
    {
        const auto slotOpt = exactInt64(arguments.value(QStringLiteral("slot")));
        if (!slotOpt.has_value())
        {
            return Result<QJsonObject>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
        }
        auto res = handle(
            PluginInput::invoke(
                ActionReference{
                    QString::fromLatin1(kPluginId),
                    QString::fromLatin1(kPrimaryActionId),
                    static_cast<int>(*slotOpt),
                },
                InputOrigin::Remote),
            timeSec);
        if (!res)
        {
            return Result<QJsonObject>::fail(res.error());
        }
        return callTool(QStringLiteral("surface_agent_snapshot"), {}, timeSec);
    }
    if (name == QLatin1String("surface_agent_interrupt"))
    {
        const auto slotOpt = exactInt64(arguments.value(QStringLiteral("slot")));
        if (!slotOpt.has_value())
        {
            return Result<QJsonObject>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
        }
        auto res = interrupt(static_cast<int>(*slotOpt), timeSec);
        if (!res)
        {
            return Result<QJsonObject>::fail(res.error());
        }
        return callTool(QStringLiteral("surface_agent_snapshot"), {}, timeSec);
    }
    return ControlPlugin::callTool(name, arguments, timeSec);
}

Result<PluginUpdate> AgentPlugin::transitionSlot(
    int slotId,
    AgentRunState toState,
    double timeSec,
    InputOrigin origin,
    std::optional<double> progress,
    std::optional<QString> statusKey)
{
    if (!std::isfinite(timeSec) || timeSec < m_lastTime)
    {
        return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::InvalidTime));
    }
    const auto currentOpt = m_machine.slot(slotId);
    if (!currentOpt.has_value())
    {
        return Result<PluginUpdate>::fail(PluginError::make(
            PluginErrorCode::IndexOutOfRange,
            QStringLiteral("indexOutOfRange"),
            QStringLiteral("Slot index out of range."),
            QJsonObject{{QStringLiteral("index"), slotId}}));
    }
    if (currentOpt->state == AgentRunState::WaitingApproval && toState == AgentRunState::Running)
    {
        if (auto perm = checkApprovalPermission(origin); !perm)
        {
            return Result<PluginUpdate>::fail(perm.error());
        }
    }

    AgentPlugin next = *this;
    auto res = next.m_machine.transition(slotId, toState, progress, statusKey, timeSec);
    if (!res)
    {
        return Result<PluginUpdate>::fail(res.error());
    }
    next.m_timelines.remove(slotId);
    next.m_lastTime = timeSec;
    *this = std::move(next);
    return Result<PluginUpdate>::ok(
        PluginUpdate{{}, snapshot().indicators, {makeSlotEvent(res.value())}});
}

Result<PluginUpdate> AgentPlugin::interrupt(int slotId, double timeSec)
{
    if (!std::isfinite(timeSec) || timeSec < m_lastTime)
    {
        return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::InvalidTime));
    }
    if (!m_isStarted)
    {
        return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::Stopped));
    }
    const auto currentOpt = m_machine.slot(slotId);
    if (!currentOpt.has_value())
    {
        return Result<PluginUpdate>::fail(PluginError::make(
            PluginErrorCode::IndexOutOfRange,
            QStringLiteral("indexOutOfRange"),
            QStringLiteral("Slot index out of range."),
            QJsonObject{{QStringLiteral("index"), slotId}}));
    }

    AgentPlugin next = *this;
    QVector<PluginEvent> events;
    if (isAgentStateActive(currentOpt->state))
    {
        auto res = next.m_machine.transition(
            slotId,
            AgentRunState::Paused,
            std::nullopt,
            QStringLiteral("agent.interrupted"),
            timeSec);
        if (!res)
        {
            return Result<PluginUpdate>::fail(res.error());
        }
        events.append(makeSlotEvent(res.value()));
        next.m_timelines.remove(slotId);
    }
    next.m_lastTime = timeSec;
    *this = std::move(next);
    return Result<PluginUpdate>::ok(PluginUpdate{{}, snapshot().indicators, events});
}

Result<void> AgentPlugin::checkApprovalPermission(InputOrigin origin) const
{
    if (m_approvalPolicy == AgentApprovalPolicy::InterfaceOnly && origin != InputOrigin::Interface)
    {
        return Result<void>::fail(PluginError::make(
            PluginErrorCode::PermissionDenied,
            QStringLiteral("permissionDenied"),
            QStringLiteral("Approval requires interface origin."),
            QJsonObject{{QStringLiteral("requiredOrigin"), QStringLiteral("interface")}}));
    }
    if (m_approvalPolicy == AgentApprovalPolicy::LocalOrigins && origin == InputOrigin::Remote)
    {
        return Result<void>::fail(PluginError::make(
            PluginErrorCode::PermissionDenied,
            QStringLiteral("permissionDenied"),
            QStringLiteral("Approval forbids remote origin."),
            QJsonObject{
                {QStringLiteral("allowedOrigins"),
                 QJsonArray{QStringLiteral("hardware"), QStringLiteral("interface")}},
            }));
    }
    return Result<void>::ok();
}

PluginEvent AgentPlugin::makeSlotEvent(const AgentSlot& slot)
{
    return PluginEvent{
        QStringLiteral("agent.updated"),
        QJsonObject{
            {QStringLiteral("slot"), slot.id},
            {QStringLiteral("state"), toQString(slot.state)},
            {QStringLiteral("progress"), slot.progress},
            {QStringLiteral("statusKey"), slot.statusKey},
            {QStringLiteral("time"), slot.lastUpdated},
        },
    };
}

QVector<AgentPlugin::Stage> AgentPlugin::initialStages()
{
    return {
        {0.45, AgentRunState::Running, 0.08, QStringLiteral("agent.mock.analyze")},
        {1.00, AgentRunState::Running, 0.20, QStringLiteral("agent.mock.context")},
        {1.55, AgentRunState::Running, 0.34, QStringLiteral("agent.mock.plan")},
        {2.10, AgentRunState::Running, 0.48, QStringLiteral("agent.mock.patch")},
        {2.65, AgentRunState::Running, 0.58, QStringLiteral("agent.mock.prepare")},
        {2.65, AgentRunState::WaitingApproval, 0.60, QStringLiteral("agent.mock.awaitingApproval")},
    };
}

QVector<AgentPlugin::Stage> AgentPlugin::approvedStages()
{
    return {
        {0.60, AgentRunState::Running, 0.72, QStringLiteral("agent.mock.test")},
        {1.20, AgentRunState::Running, 0.84, QStringLiteral("agent.mock.build")},
        {1.80, AgentRunState::Running, 0.94, QStringLiteral("agent.mock.summarize")},
        {2.25, AgentRunState::Completed, 1.00, QStringLiteral("agent.mock.completed")},
    };
}

// ============================================================================
// DeviceControl & SimulationEventPolicy
// ============================================================================

QJsonObject DeviceControlGrant::toJson() const
{
    return QJsonObject{
        {QStringLiteral("generation"), generation},
        {QStringLiteral("control_token"), controlToken},
        {QStringLiteral("expires_at_s"), expiresAtSec},
    };
}

QJsonObject DeviceMetadata::toJson() const
{
    QJsonObject obj{
        {QStringLiteral("schema_version"), schemaVersion},
        {QStringLiteral("device_id"), deviceId},
        {QStringLiteral("model_id"), modelId},
        {QStringLiteral("frame_id"), frameId},
        {QStringLiteral("source"), toQString(source)},
        {QStringLiteral("generation"), generation},
        {QStringLiteral("sequence"), static_cast<qint64>(sequence)},
        {QStringLiteral("simulated_time_s"), simulatedTimeSec},
        {QStringLiteral("state"), state},
        {QStringLiteral("initialized"), initialized},
        {QStringLiteral("enabled"), enabled},
        {QStringLiteral("fault"), fault.has_value() ? QJsonValue(*fault) : QJsonValue(QJsonValue::Null)},
        {QStringLiteral("control_owner"),
         controlOwner.has_value() ? QJsonValue(*controlOwner) : QJsonValue(QJsonValue::Null)},
        {QStringLiteral("control_expires_at_s"),
         controlExpiresAtSec.has_value() ? QJsonValue(*controlExpiresAtSec) : QJsonValue(QJsonValue::Null)},
        {QStringLiteral("last_command_sequence"), lastCommandSequence},
    };
    return obj;
}

DeviceControl::DeviceControl(QString namespaceId)
    : m_namespace(std::move(namespaceId))
    , m_generation(m_namespace + QStringLiteral(".generation.0"))
{
}

QString DeviceControl::nextGeneration()
{
    ++m_generationCounter;
    m_usedTokens.clear();
    m_tokenOrder.clear();
    return QStringLiteral("%1.generation.%2").arg(m_namespace).arg(m_generationCounter);
}

void DeviceControl::changed()
{
    ++m_revision;
}

Result<void> DeviceControl::checkGeneration(const QString& expected) const
{
    if (expected != m_generation)
    {
        return Result<void>::fail(
            simError(QStringLiteral("stale_generation"), QStringLiteral("simulation.the_device_generation_changed")));
    }
    return Result<void>::ok();
}

Result<void> DeviceControl::initialize(const QString& expectedGeneration)
{
    if (auto r = checkGeneration(expectedGeneration); !r)
    {
        return r;
    }
    if (m_fault.has_value())
    {
        return Result<void>::fail(simError(
            QStringLiteral("faulted"),
            QStringLiteral("simulation.clear_the_simulated_fault_before_initialization")));
    }
    m_generation = nextGeneration();
    m_initialized = true;
    m_enabled = false;
    m_owner.reset();
    m_expires.reset();
    m_token.reset();
    m_lastCommandSequence = 0;
    changed();
    return Result<void>::ok();
}

Result<DeviceControlGrant> DeviceControl::acquire(
    const QString& expectedGeneration,
    const QString& owner,
    double ttlSec,
    const QString& controlToken)
{
    if (auto r = checkGeneration(expectedGeneration); !r)
    {
        return Result<DeviceControlGrant>::fail(r.error());
    }
    if (!m_initialized)
    {
        return Result<DeviceControlGrant>::fail(simError(
            QStringLiteral("not_initialized"),
            QStringLiteral("simulation.initialize_the_device_first")));
    }
    if (m_fault.has_value())
    {
        return Result<DeviceControlGrant>::fail(
            simError(QStringLiteral("faulted"), QStringLiteral("simulation.the_device_has_a_fault")));
    }
    const QByteArray ownerUtf8 = owner.toUtf8();
    const bool validOwner = !ownerUtf8.isEmpty() && ownerUtf8.size() <= 128
                            && std::all_of(ownerUtf8.cbegin(), ownerUtf8.cend(), [](char ch) {
                                   return static_cast<unsigned char>(ch) >= 32;
                               });
    if (!validOwner)
    {
        return Result<DeviceControlGrant>::fail(
            simError(QStringLiteral("invalid_argument"), QStringLiteral("simulation.invalid_control_owner")));
    }
    if (!std::isfinite(ttlSec) || ttlSec < 0.1 || ttlSec > 5.0)
    {
        return Result<DeviceControlGrant>::fail(simError(
            QStringLiteral("invalid_argument"),
            QStringLiteral("simulation.control_ttl_must_be_within_0_1_5_seconds")));
    }
    if (m_token.has_value())
    {
        return Result<DeviceControlGrant>::fail(
            simError(QStringLiteral("busy"), QStringLiteral("simulation.control_is_already_owned")));
    }
    if (controlToken.isEmpty() || controlToken.toUtf8().size() > 512
        || m_usedTokens.contains(controlToken))
    {
        return Result<DeviceControlGrant>::fail(
            simError(QStringLiteral("invalid_argument"), QStringLiteral("simulation.invalid_control_token")));
    }

    m_usedTokens.insert(controlToken);
    m_tokenOrder.append(controlToken);
    if (m_tokenOrder.size() > kRecentTokenCapacity)
    {
        m_usedTokens.remove(m_tokenOrder.takeFirst());
    }
    m_owner = owner;
    m_expires = m_time + ttlSec;
    m_token = controlToken;
    m_lastCommandSequence = 0;
    changed();
    return Result<DeviceControlGrant>::ok(DeviceControlGrant{m_generation, controlToken, *m_expires});
}

Result<void> DeviceControl::validate(const DeviceCommandProof& proof) const
{
    if (auto r = checkGeneration(proof.generation); !r)
    {
        return r;
    }
    if (!m_initialized)
    {
        return Result<void>::fail(simError(
            QStringLiteral("not_initialized"),
            QStringLiteral("simulation.initialize_the_device_first")));
    }
    if (m_fault.has_value())
    {
        return Result<void>::fail(
            simError(QStringLiteral("faulted"), QStringLiteral("simulation.the_device_has_a_fault")));
    }
    if (!m_token.has_value() || !m_expires.has_value() || !(*m_expires > m_time))
    {
        return Result<void>::fail(simError(
            QStringLiteral("control_expired"),
            QStringLiteral("simulation.control_is_absent_or_expired")));
    }
    if (proof.token != *m_token)
    {
        return Result<void>::fail(simError(
            QStringLiteral("invalid_control"),
            QStringLiteral("simulation.control_token_does_not_own_this_device")));
    }
    if (proof.sequence <= m_lastCommandSequence)
    {
        return Result<void>::fail(simError(
            QStringLiteral("stale_sequence"),
            QStringLiteral("simulation.command_sequence_must_strictly_increase")));
    }
    return Result<void>::ok();
}

Result<void> DeviceControl::accept(const DeviceCommandProof& proof)
{
    if (auto r = validate(proof); !r)
    {
        return r;
    }
    m_lastCommandSequence = proof.sequence;
    changed();
    return Result<void>::ok();
}

Result<void> DeviceControl::enable(const DeviceCommandProof& proof)
{
    if (auto r = accept(proof); !r)
    {
        return r;
    }
    m_enabled = true;
    changed();
    return Result<void>::ok();
}

void DeviceControl::disable()
{
    m_enabled = false;
    changed();
}

void DeviceControl::revoke()
{
    m_enabled = false;
    m_owner.reset();
    m_expires.reset();
    m_token.reset();
    m_generation = nextGeneration();
    m_lastCommandSequence = 0;
    changed();
}

Result<void> DeviceControl::release(const DeviceCommandProof& proof)
{
    if (auto r = accept(proof); !r)
    {
        return r;
    }
    m_owner.reset();
    m_expires.reset();
    m_token.reset();
    m_enabled = false;
    changed();
    return Result<void>::ok();
}

Result<void> DeviceControl::renew(const DeviceCommandProof& proof, double ttlSec)
{
    if (!std::isfinite(ttlSec) || ttlSec < 0.1 || ttlSec > 5.0)
    {
        return Result<void>::fail(
            simError(QStringLiteral("invalid_argument"), QStringLiteral("simulation.invalid_control_ttl")));
    }
    if (auto r = accept(proof); !r)
    {
        return r;
    }
    m_expires = m_time + ttlSec;
    changed();
    return Result<void>::ok();
}

Result<bool> DeviceControl::advance(double dtSec)
{
    if (!std::isfinite(dtSec) || dtSec <= 0.0 || dtSec > 0.1)
    {
        return Result<bool>::fail(simError(
            QStringLiteral("invalid_argument"),
            QStringLiteral("simulation.advance_must_be_within_0_0_1_seconds")));
    }
    const double next = m_time + dtSec;
    if (!std::isfinite(next) || !(next > m_time))
    {
        return Result<bool>::fail(simError(
            QStringLiteral("invalid_argument"),
            QStringLiteral("simulation.time_step_is_not_representable_at_this_simulation_time")));
    }
    m_time = next;
    const bool expired = expireIfDue();
    changed();
    return Result<bool>::ok(expired);
}

bool DeviceControl::expireIfDue()
{
    if (!m_expires.has_value() || m_time < *m_expires)
    {
        return false;
    }
    m_owner.reset();
    m_expires.reset();
    m_token.reset();
    m_enabled = false;
    changed();
    return true;
}

Result<void> DeviceControl::injectFault(const QString& code, const QString& expectedGeneration)
{
    if (auto r = checkGeneration(expectedGeneration); !r)
    {
        return r;
    }
    const QByteArray utf8 = code.toUtf8();
    const bool validCode = !utf8.isEmpty() && utf8.size() <= 64
                           && std::all_of(utf8.cbegin(), utf8.cend(), [](char ch) {
                                  const auto b = static_cast<unsigned char>(ch);
                                  return (b >= 'A' && b <= 'Z') || (b >= 'a' && b <= 'z')
                                         || (b >= '0' && b <= '9') || b == '_';
                              });
    if (!validCode)
    {
        return Result<void>::fail(simError(
            QStringLiteral("invalid_argument"),
            QStringLiteral("simulation.invalid_simulated_fault_code")));
    }
    m_fault = code;
    m_enabled = false;
    m_owner.reset();
    m_expires.reset();
    m_token.reset();
    m_generation = nextGeneration();
    m_lastCommandSequence = 0;
    changed();
    return Result<void>::ok();
}

Result<void> DeviceControl::reset(const QString& expectedGeneration)
{
    if (auto r = checkGeneration(expectedGeneration); !r)
    {
        return r;
    }
    m_generation = nextGeneration();
    m_initialized = false;
    m_enabled = false;
    m_fault.reset();
    m_owner.reset();
    m_expires.reset();
    m_token.reset();
    m_lastCommandSequence = 0;
    changed();
    return Result<void>::ok();
}

DeviceMetadata DeviceControl::metadata(
    const QString& deviceId,
    const QString& modelId,
    const QString& state,
    const QString& frameId) const
{
    DeviceMetadata meta;
    meta.deviceId = deviceId;
    meta.modelId = modelId;
    meta.frameId = frameId;
    meta.generation = m_generation;
    meta.sequence = m_revision;
    meta.simulatedTimeSec = m_time;
    meta.state = state;
    meta.initialized = m_initialized;
    meta.enabled = m_enabled;
    meta.fault = m_fault;
    meta.controlOwner = m_owner;
    meta.controlExpiresAtSec = m_expires;
    meta.lastCommandSequence = m_lastCommandSequence;
    return meta;
}

bool SimulationEventState::criticalChangeFrom(const SimulationEventState& old) const
{
    return generation != old.generation || phase != old.phase || initialized != old.initialized
           || enabled != old.enabled || fault != old.fault || owner != old.owner
           || expires != old.expires || motionActive != old.motionActive;
}

Result<SimulationEventPolicy> SimulationEventPolicy::create(
    SimulationEventState initial,
    double motionIntervalSec)
{
    if (!std::isfinite(motionIntervalSec) || motionIntervalSec < 0.25)
    {
        return Result<SimulationEventPolicy>::fail(
            PluginError::make(PluginErrorCode::InvalidParameter));
    }
    SimulationEventPolicy policy;
    policy.m_observed = std::move(initial);
    policy.m_motionInterval = motionIntervalSec;
    return Result<SimulationEventPolicy>::ok(std::move(policy));
}

Result<std::optional<PluginEvent>> SimulationEventPolicy::update(
    const SimulationEventState& state,
    double timeSec,
    const QString& code)
{
    if (!std::isfinite(timeSec) || (m_lastUpdateTime.has_value() && timeSec < *m_lastUpdateTime))
    {
        return Result<std::optional<PluginEvent>>::fail(
            PluginError::make(PluginErrorCode::InvalidTime));
    }
    const bool critical = state.criticalChangeFrom(m_observed);
    const bool actualChanged = !(state == m_observed);
    const bool due =
        !m_lastMotionEventTime.has_value() || timeSec >= (*m_lastMotionEventTime + m_motionInterval);

    m_observed = state;
    m_lastUpdateTime = timeSec;
    if (!critical && !(actualChanged && due))
    {
        return Result<std::optional<PluginEvent>>::ok(std::nullopt);
    }
    m_lastMotionEventTime = timeSec;
    return Result<std::optional<PluginEvent>>::ok(PluginEvent{
        code,
        QJsonObject{
            {QStringLiteral("phase"), state.phase},
            {QStringLiteral("motion_active"), state.motionActive},
        },
    });
}

// ============================================================================
// RobotPlugin
// ============================================================================

RobotModel RobotModel::reference()
{
    constexpr double kPi = std::numbers::pi;
    RobotModel m;
    m.id = QStringLiteral("reference-six-joint-v1");
    m.minimum = QVector<double>(6, -kPi);
    m.maximum = QVector<double>(6, kPi);
    m.maximumSpeedRadSec = 2.0;
    m.maximumAccelerationRadSec2 = 4.0;
    m.dhAMeters = {0.0, 0.3, 0.25, 0.0, 0.0, 0.0};
    m.dhDMeters = {0.32, 0.0, 0.0, 0.32, 0.0, 0.1};
    m.dhAlphaRad = {kPi / 2.0, 0.0, 0.0, kPi / 2.0, -kPi / 2.0, 0.0};
    return m;
}

Result<void> RobotModel::validate() const
{
    const auto n = minimum.size();
    if (n < 1 || n > 12 || maximum.size() != n || dhAMeters.size() != n || dhDMeters.size() != n
        || dhAlphaRad.size() != n)
    {
        return Result<void>::fail(simError(
            QStringLiteral("invalid_argument"),
            QStringLiteral("simulation.invalid_joint_chain_dimensions")));
    }
    if (!allFinite(minimum) || !allFinite(maximum) || !allFinite(dhAMeters)
        || !allFinite(dhDMeters) || !allFinite(dhAlphaRad))
    {
        return Result<void>::fail(simError(
            QStringLiteral("invalid_argument"),
            QStringLiteral("simulation.invalid_joint_chain_limits")));
    }
    for (qsizetype i = 0; i < n; ++i)
    {
        if (!(minimum.at(i) < maximum.at(i)))
        {
            return Result<void>::fail(simError(
                QStringLiteral("invalid_argument"),
                QStringLiteral("simulation.invalid_joint_chain_limits")));
        }
    }
    if (!std::isfinite(maximumSpeedRadSec) || maximumSpeedRadSec <= 0.0
        || !std::isfinite(maximumAccelerationRadSec2) || maximumAccelerationRadSec2 <= 0.0)
    {
        return Result<void>::fail(simError(
            QStringLiteral("invalid_argument"),
            QStringLiteral("simulation.invalid_joint_dynamics")));
    }
    return Result<void>::ok();
}

Result<void> RobotModel::validateJoints(const QVector<double>& values) const
{
    if (values.size() != minimum.size() || !allFinite(values))
    {
        return Result<void>::fail(simError(
            QStringLiteral("invalid_argument"),
            QStringLiteral("simulation.finite_joint_vector_with_the_model_dimension_is_required")));
    }
    for (qsizetype i = 0; i < values.size(); ++i)
    {
        if (values.at(i) < minimum.at(i) || values.at(i) > maximum.at(i))
        {
            return Result<void>::fail(simError(
                QStringLiteral("invalid_argument"),
                QStringLiteral("simulation.joint_target_exceeds_model_limits")));
        }
    }
    return Result<void>::ok();
}

QVector<double> RobotModel::forwardKinematics(const QVector<double>& joints) const
{
    QVector<double> mat = {
        1.0, 0.0, 0.0, 0.0,
        0.0, 1.0, 0.0, 0.0,
        0.0, 0.0, 1.0, 0.0,
        0.0, 0.0, 0.0, 1.0,
    };
    for (qsizetype i = 0; i < joints.size(); ++i)
    {
        const double c = std::cos(joints.at(i));
        const double s = std::sin(joints.at(i));
        const double ca = std::cos(dhAlphaRad.at(i));
        const double sa = std::sin(dhAlphaRad.at(i));
        const double next[16] = {
            c, -s * ca, s * sa, dhAMeters.at(i) * c,
            s, c * ca, -c * sa, dhAMeters.at(i) * s,
            0.0, sa, ca, dhDMeters.at(i),
            0.0, 0.0, 0.0, 1.0,
        };
        QVector<double> result(16, 0.0);
        for (int r = 0; r < 4; ++r)
        {
            for (int col = 0; col < 4; ++col)
            {
                double sum = 0.0;
                for (int k = 0; k < 4; ++k)
                {
                    sum += mat.at(r * 4 + k) * next[k * 4 + col];
                }
                result[r * 4 + col] = sum;
            }
        }
        mat = std::move(result);
    }
    return mat;
}

QJsonObject RobotActual::toJson() const
{
    return QJsonObject{
        {QStringLiteral("joints_rad"), doubleArray(jointsRad)},
        {QStringLiteral("joint_velocity_rad_s"), doubleArray(jointVelocityRadSec)},
        {QStringLiteral("base_from_tool_row_major_m"), doubleArray(baseFromToolRowMajorM)},
    };
}

QJsonObject RobotSnapshot::toJson() const
{
    return QJsonObject{
        {QStringLiteral("metadata"), metadata.toJson()},
        {QStringLiteral("actual"),
         actual.has_value() ? QJsonValue(actual->toJson()) : QJsonValue(QJsonValue::Null)},
        {QStringLiteral("target_joints_rad"),
         targetJointsRad.has_value() ? QJsonValue(doubleArray(*targetJointsRad))
                                     : QJsonValue(QJsonValue::Null)},
        {QStringLiteral("motion_active"), motionActive},
        {QStringLiteral("stopped"), stopped},
        {QStringLiteral("trace_dropped"), static_cast<qint64>(traceDropped)},
    };
}

Result<RobotSimulator> RobotSimulator::create(
    const QString& instanceId,
    const QString& deviceId,
    const RobotModel& model)
{
    if (auto r = model.validate(); !r)
    {
        return Result<RobotSimulator>::fail(r.error());
    }
    RobotSimulator sim;
    sim.m_deviceId = deviceId;
    sim.m_model = model;
    sim.m_control = DeviceControl(instanceId);
    return Result<RobotSimulator>::ok(std::move(sim));
}

Result<void> RobotSimulator::initialize(
    const QVector<double>& jointsRad,
    const QString& generation)
{
    if (m_plan.has_value())
    {
        return Result<void>::fail(
            simError(QStringLiteral("busy"), QStringLiteral("simulation.stop_the_robot_before_initializing")));
    }
    if (auto r = m_model.validateJoints(jointsRad); !r)
    {
        return r;
    }
    if (auto r = m_control.initialize(generation); !r)
    {
        return r;
    }
    m_joints = jointsRad;
    m_velocity = QVector<double>(jointsRad.size(), 0.0);
    m_target.reset();
    m_phase = QStringLiteral("disabled");
    m_traceCount = 0;
    m_dropped = 0;
    recordTrace();
    return Result<void>::ok();
}

Result<DeviceControlGrant> RobotSimulator::acquire(
    const QString& generation,
    const QString& owner,
    double ttlSec,
    const QString& controlToken)
{
    return m_control.acquire(generation, owner, ttlSec, controlToken);
}

Result<void> RobotSimulator::enable(const DeviceCommandProof& proof)
{
    if (m_plan.has_value())
    {
        return Result<void>::fail(
            simError(QStringLiteral("busy"), QStringLiteral("simulation.the_robot_is_still_stopping")));
    }
    if (auto r = m_control.enable(proof); !r)
    {
        return r;
    }
    m_phase = QStringLiteral("idle");
    return Result<void>::ok();
}

Result<void> RobotSimulator::renew(const DeviceCommandProof& proof, double ttlSec)
{
    return m_control.renew(proof, ttlSec);
}

Result<void> RobotSimulator::release(const DeviceCommandProof& proof)
{
    if (m_plan.has_value())
    {
        return Result<void>::fail(
            simError(QStringLiteral("busy"), QStringLiteral("simulation.stop_before_releasing_control")));
    }
    if (auto r = m_control.release(proof); !r)
    {
        return r;
    }
    m_phase = QStringLiteral("disabled");
    return Result<void>::ok();
}

Result<void> RobotSimulator::move(
    const DeviceCommandProof& proof,
    const QVector<double>& targetJointsRad,
    double durationSec,
    double validForSec)
{
    if (auto r = m_control.validate(proof); !r)
    {
        return r;
    }
    if (!m_control.enabled())
    {
        return Result<void>::fail(
            simError(QStringLiteral("disabled"), QStringLiteral("simulation.enable_the_robot_before_motion")));
    }
    if (m_plan.has_value())
    {
        return Result<void>::fail(simError(
            QStringLiteral("busy"),
            QStringLiteral("simulation.stop_or_finish_the_current_motion_first")));
    }
    if (auto r = m_model.validateJoints(targetJointsRad); !r)
    {
        return r;
    }
    const double expires = m_control.expiresAtSec().value_or(0.0);
    if (!std::isfinite(durationSec) || !std::isfinite(validForSec) || durationSec <= 0.0
        || validForSec < durationSec || validForSec > 5.0
        || (expires - m_control.timeSec()) < durationSec)
    {
        return Result<void>::fail(simError(
            QStringLiteral("command_expired"),
            QStringLiteral("simulation.the_complete_move_must_fit_its_validity_and_control_window")));
    }
    if (!m_joints.has_value())
    {
        return Result<void>::fail(simError(
            QStringLiteral("not_initialized"),
            QStringLiteral("simulation.actual_joints_are_unknown")));
    }

    double distance = 0.0;
    for (qsizetype i = 0; i < m_joints->size(); ++i)
    {
        distance = std::max(distance, std::abs(m_joints->at(i) - targetJointsRad.at(i)));
    }
    const double minDuration = std::max(
        1.875 * distance / m_model.maximumSpeedRadSec,
        std::sqrt(5.773502692 * distance / m_model.maximumAccelerationRadSec2));
    if (durationSec < minDuration)
    {
        return Result<void>::fail(simError(
            QStringLiteral("invalid_argument"),
            QStringLiteral("simulation.requested_duration_exceeds_model_velocity_or_acceleration_limits")));
    }

    if (auto r = m_control.accept(proof); !r)
    {
        return r;
    }
    m_target = targetJointsRad;
    if (distance == 0.0)
    {
        m_phase = QStringLiteral("stopped");
        recordTrace();
        return Result<void>::ok();
    }
    m_plan = Plan{
        m_control.timeSec(),
        durationSec,
        *m_joints,
        QVector<double>(m_joints->size(), 0.0),
        targetJointsRad,
        false,
    };
    m_phase = QStringLiteral("running");
    recordTrace();
    return Result<void>::ok();
}

Result<void> RobotSimulator::stop(const DeviceCommandProof& proof, bool disable)
{
    if (auto r = m_control.accept(proof); !r)
    {
        return r;
    }
    if (disable)
    {
        m_control.disable();
    }
    beginStop();
    return Result<void>::ok();
}

void RobotSimulator::revokeControl()
{
    m_control.revoke();
    beginStop();
}

void RobotSimulator::beginStop()
{
    if (!m_joints.has_value())
    {
        m_plan.reset();
        return;
    }
    double maxVel = 0.0;
    for (double v : m_velocity)
    {
        maxVel = std::max(maxVel, std::abs(v));
    }
    const double duration = maxVel / m_model.maximumAccelerationRadSec2;
    if (duration <= 1e-12)
    {
        m_velocity = QVector<double>(m_joints->size(), 0.0);
        m_plan.reset();
        m_target.reset();
        m_phase = m_control.enabled() ? QStringLiteral("stopped") : QStringLiteral("disabled");
        recordTrace();
        return;
    }
    QVector<double> end(m_joints->size(), 0.0);
    for (qsizetype i = 0; i < m_joints->size(); ++i)
    {
        end[i] = m_joints->at(i) + m_velocity.at(i) * duration / 2.0;
    }
    m_plan = Plan{m_control.timeSec(), duration, *m_joints, m_velocity, end, true};
    m_target.reset();
    m_phase = QStringLiteral("stopping");
    recordTrace();
}

Result<void> RobotSimulator::advance(double dtSec)
{
    if (!std::isfinite(dtSec) || dtSec <= 0.0 || dtSec > 0.1)
    {
        return Result<void>::fail(
            simError(QStringLiteral("invalid_argument"), QStringLiteral("simulation.invalid_robot_time_step")));
    }
    if (!std::isfinite(m_control.timeSec() + dtSec) || !(m_control.timeSec() + dtSec > m_control.timeSec()))
    {
        return Result<void>::fail(simError(
            QStringLiteral("invalid_argument"),
            QStringLiteral("simulation.time_step_is_not_representable")));
    }

    double remaining = dtSec;
    if (m_control.expiresAtSec().has_value())
    {
        const double expiry = *m_control.expiresAtSec();
        if (expiry > m_control.timeSec() && expiry < m_control.timeSec() + dtSec)
        {
            const double first = expiry - m_control.timeSec();
            integrate(m_control.timeSec() + first);
            auto exp = m_control.advance(first);
            if (!exp)
            {
                return Result<void>::fail(exp.error());
            }
            if (exp.value())
            {
                beginStop();
            }
            remaining -= first;
        }
    }
    if (remaining > 0.0 && m_control.timeSec() + remaining > m_control.timeSec())
    {
        integrate(m_control.timeSec() + remaining);
        auto exp = m_control.advance(remaining);
        if (!exp)
        {
            return Result<void>::fail(exp.error());
        }
        if (exp.value())
        {
            beginStop();
        }
    }
    recordTrace();
    return Result<void>::ok();
}

void RobotSimulator::integrate(double timeSec)
{
    if (!m_plan.has_value())
    {
        return;
    }
    const Plan plan = *m_plan;
    const double t = std::clamp((timeSec - plan.start) / plan.duration, 0.0, 1.0);
    if (plan.stopping)
    {
        const double elapsed = t * plan.duration;
        QVector<double> j(plan.initial.size(), 0.0);
        QVector<double> v(plan.initialVelocity.size(), 0.0);
        for (qsizetype i = 0; i < plan.initial.size(); ++i)
        {
            j[i] = plan.initial.at(i)
                   + plan.initialVelocity.at(i) * (elapsed - elapsed * elapsed / (2.0 * plan.duration));
            v[i] = plan.initialVelocity.at(i) * (1.0 - t);
        }
        m_joints = std::move(j);
        m_velocity = std::move(v);
    }
    else
    {
        auto poly = [](double u) { return u * u * u * (10.0 + u * (-15.0 + 6.0 * u)); };
        const double blend = (t < 0.5) ? poly(t) : (1.0 - poly(1.0 - t));
        QVector<double> j(plan.initial.size(), 0.0);
        QVector<double> v(plan.initial.size(), 0.0);
        for (qsizetype i = 0; i < plan.initial.size(); ++i)
        {
            const double delta = plan.target.at(i) - plan.initial.at(i);
            j[i] = plan.initial.at(i) + delta * blend;
            v[i] = delta * 30.0 * t * t * (1.0 - t) * (1.0 - t) / plan.duration;
        }
        m_joints = std::move(j);
        m_velocity = std::move(v);
    }
    if (t >= 1.0)
    {
        m_joints = plan.target;
        m_velocity = QVector<double>(plan.target.size(), 0.0);
        m_plan.reset();
        m_phase = m_control.enabled() ? QStringLiteral("stopped") : QStringLiteral("disabled");
    }
}

Result<void> RobotSimulator::fault(const QString& code, const QString& generation)
{
    if (auto r = m_control.injectFault(code, generation); !r)
    {
        return r;
    }
    m_plan.reset();
    std::fill(m_velocity.begin(), m_velocity.end(), 0.0);
    m_target.reset();
    m_phase = QStringLiteral("fault");
    recordTrace();
    return Result<void>::ok();
}

Result<void> RobotSimulator::reset(const QString& generation)
{
    if (m_plan.has_value())
    {
        return Result<void>::fail(
            simError(QStringLiteral("busy"), QStringLiteral("simulation.stop_before_resetting")));
    }
    if (auto r = m_control.reset(generation); !r)
    {
        return r;
    }
    m_joints.reset();
    m_velocity.clear();
    m_target.reset();
    m_phase = QStringLiteral("uninitialized");
    m_traceCount = 0;
    m_dropped = 0;
    return Result<void>::ok();
}

std::optional<RobotActual> RobotSimulator::currentActual() const
{
    if (!m_joints.has_value() || m_control.fault() == QStringLiteral("telemetry_unavailable"))
    {
        return std::nullopt;
    }
    return RobotActual{*m_joints, m_velocity, m_model.forwardKinematics(*m_joints)};
}

void RobotSimulator::recordTrace()
{
    if (!currentActual().has_value())
    {
        return;
    }
    if (m_traceCount >= 512)
    {
        ++m_dropped;
    }
    else
    {
        ++m_traceCount;
    }
}

RobotSnapshot RobotSimulator::snapshot() const
{
    const auto act = currentActual();
    const bool zeroVel = std::all_of(m_velocity.cbegin(), m_velocity.cend(), [](double v) {
        return std::abs(v) <= 1e-12;
    });
    return RobotSnapshot{
        m_control.metadata(m_deviceId, m_model.id, m_phase, QStringLiteral("reference_robot_base_v1")),
        act,
        m_target,
        m_plan.has_value(),
        act.has_value() && !m_plan.has_value() && zeroVel,
        m_dropped,
    };
}

Result<RobotPlugin> RobotPlugin::create(
    const QString& instanceId,
    const QString& deviceId,
    const RobotModel& model,
    double motionEventIntervalSec,
    double maxCatchUpGapSec)
{
    if (!std::isfinite(maxCatchUpGapSec) || maxCatchUpGapSec <= 0.0)
    {
        return Result<RobotPlugin>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
    }
    auto sim = RobotSimulator::create(instanceId, deviceId, model);
    if (!sim)
    {
        return Result<RobotPlugin>::fail(sim.error());
    }
    auto policy = SimulationEventPolicy::create(buildEventState(sim.value().snapshot()), motionEventIntervalSec);
    if (!policy)
    {
        return Result<RobotPlugin>::fail(policy.error());
    }
    RobotPlugin plugin;
    plugin.m_simulator = sim.takeValue();
    plugin.m_eventPolicy = policy.takeValue();
    plugin.m_maxCatchUpGap = maxCatchUpGapSec;
    return Result<RobotPlugin>::ok(std::move(plugin));
}

SimulationEventState RobotPlugin::buildEventState(const RobotSnapshot& snap)
{
    SimulationEventState state;
    state.generation = snap.metadata.generation;
    state.phase = snap.metadata.state;
    state.initialized = snap.metadata.initialized;
    state.enabled = snap.metadata.enabled;
    state.fault = snap.metadata.fault;
    state.owner = snap.metadata.controlOwner;
    state.expires = snap.metadata.controlExpiresAtSec;
    state.motionActive = snap.motionActive;
    if (snap.actual.has_value())
    {
        QVector<double> flat = snap.actual->jointsRad;
        flat.append(snap.actual->jointVelocityRadSec);
        flat.append(snap.actual->baseFromToolRowMajorM);
        state.actual = std::move(flat);
    }
    return state;
}

Result<void> RobotPlugin::advanceSimulation(double dtSec)
{
    if (auto r = m_simulator.advance(dtSec); !r)
    {
        return r;
    }
    if (m_stopping && !m_simulator.snapshot().motionActive)
    {
        m_started = false;
        m_stopping = false;
    }
    return Result<void>::ok();
}

Result<std::optional<PluginEvent>> RobotPlugin::simulationEvent(double timeSec)
{
    return m_eventPolicy.update(
        buildEventState(m_simulator.snapshot()),
        timeSec,
        QStringLiteral("robot.simulation.updated"));
}

PluginManifest RobotPlugin::manifest() const
{
    return PluginManifest{
        QStringLiteral("robot"),
        QStringLiteral("0.1.0"),
        QStringLiteral("1.0"),
        PluginSource::Simulation,
    };
}

SurfaceDescriptor RobotPlugin::surface() const
{
    SurfaceDescriptor desc;
    desc.actions.append(ActionDescriptor{QStringLiteral("robot.stop"), QStringLiteral("robot.stop"), std::nullopt});
    desc.indicators.append(IndicatorDescriptor{QStringLiteral("robot.state"), QStringLiteral("robot.state")});
    return desc;
}

PluginSnapshot RobotPlugin::snapshot() const
{
    const RobotSnapshot s = m_simulator.snapshot();
    IndicatorSemantic sem = IndicatorSemantic::Idle;
    if (s.metadata.fault.has_value())
    {
        sem = IndicatorSemantic::Fault;
    }
    else if (m_stopping || s.motionActive)
    {
        sem = IndicatorSemantic::Active;
    }
    else if (s.stopped)
    {
        sem = IndicatorSemantic::Stopped;
    }
    PluginSnapshot snap;
    snap.isStarted = m_started;
    snap.indicators.insert(QStringLiteral("robot.state"), IndicatorState{sem, std::nullopt});
    return snap;
}

QVector<RemoteToolDescriptor> RobotPlugin::tools() const
{
    RemoteToolDescriptor snapTool;
    snapTool.name = QStringLiteral("surface_robot_snapshot");
    snapTool.inputSchema = schema::objectSchema({{QStringLiteral("instance_id"), schema::stringSchema()}});
    snapTool.outputSchema = QJsonObject{{QStringLiteral("type"), QStringLiteral("object")}};
    snapTool.isMutation = false;
    return {snapTool};
}

Result<PluginUpdate> RobotPlugin::handle(const PluginInput& input, double timeSec)
{
    if (!std::isfinite(timeSec) || (m_lastTime.has_value() && timeSec < *m_lastTime))
    {
        return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::InvalidTime));
    }

    RobotPlugin next = *this;
    switch (input.kind)
    {
    case PluginInput::Kind::Start:
        if (next.m_stopping)
        {
            return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::Stopped));
        }
        next.m_started = true;
        break;
    case PluginInput::Kind::Stop:
        next.m_simulator.revokeControl();
        next.m_stopping = next.m_simulator.snapshot().motionActive;
        next.m_started = next.m_stopping;
        break;
    case PluginInput::Kind::Advance:
        if (next.m_lastTime.has_value() && next.m_started)
        {
            const double gap = timeSec - *next.m_lastTime;
            if (gap > next.m_maxCatchUpGap)
            {
                const bool wasStopping = next.m_stopping;
                if (auto r = next.m_simulator.fault(
                        QStringLiteral("host_clock_gap"),
                        next.m_simulator.control().generation());
                    !r)
                {
                    return Result<PluginUpdate>::fail(r.error());
                }
                if (wasStopping)
                {
                    next.m_started = false;
                }
                next.m_stopping = false;
            }
            else
            {
                const double end = next.m_simulator.control().timeSec() + gap;
                if (!std::isfinite(end))
                {
                    return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::InvalidTime));
                }
                while (next.m_simulator.control().timeSec() < end)
                {
                    const double dt = std::min(0.1, end - next.m_simulator.control().timeSec());
                    if (auto r = next.advanceSimulation(dt); !r)
                    {
                        return Result<PluginUpdate>::fail(r.error());
                    }
                }
            }
            if (next.m_stopping && !next.m_simulator.snapshot().motionActive)
            {
                next.m_started = false;
                next.m_stopping = false;
            }
        }
        break;
    case PluginInput::Kind::Invoke:
        if (!next.acceptsWrites())
        {
            return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::Stopped));
        }
        if (input.action.pluginId != QLatin1String("robot")
            || input.action.actionId != QLatin1String("robot.stop"))
        {
            return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::UnknownAction));
        }
        if (input.action.index.has_value())
        {
            return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::IndexOutOfRange));
        }
        next.m_simulator.revokeControl();
        break;
    case PluginInput::Kind::ParameterChanged:
        if (!next.acceptsWrites())
        {
            return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::Stopped));
        }
        return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
    }

    auto ev = next.simulationEvent(timeSec);
    if (!ev)
    {
        return Result<PluginUpdate>::fail(ev.error());
    }
    next.m_lastTime = timeSec;
    *this = std::move(next);
    QVector<PluginEvent> events;
    if (ev.value().has_value())
    {
        events.append(*ev.value());
    }
    return Result<PluginUpdate>::ok(PluginUpdate{{}, snapshot().indicators, events});
}

// ============================================================================
// ChassisPlugin
// ============================================================================

AckermannModel AckermannModel::reference()
{
    AckermannModel m;
    m.id = QStringLiteral("reference-ackermann-v1");
    m.wheelbaseM = 1.0;
    m.trackM = 0.6;
    m.wheelRadiusM = 0.1;
    m.maximumSpeedMS = 1.0;
    m.maximumAccelerationMS2 = 1.0;
    m.maximumSteeringRad = 0.5;
    m.maximumSteeringRateRadSec = 1.0;
    return m;
}

Result<void> AckermannModel::validate() const
{
    const QVector<double> vals = {
        wheelbaseM,
        trackM,
        wheelRadiusM,
        maximumSpeedMS,
        maximumAccelerationMS2,
        maximumSteeringRad,
        maximumSteeringRateRadSec,
    };
    const bool valid = std::all_of(vals.cbegin(), vals.cend(), [](double v) {
                           return std::isfinite(v) && v > 0.0;
                       })
                       && maximumSteeringRad < (std::numbers::pi / 2.0);
    if (!valid)
    {
        return Result<void>::fail(
            simError(QStringLiteral("invalid_argument"), QStringLiteral("simulation.invalid_ackermann_model")));
    }
    return Result<void>::ok();
}

QJsonObject ChassisActual::toJson() const
{
    return QJsonObject{
        {QStringLiteral("pose_m_rad"), doubleArray(poseMRad)},
        {QStringLiteral("speed_m_s"), speedMS},
        {QStringLiteral("steering_angle_rad"), steeringAngleRad},
        {QStringLiteral("yaw_rate_rad_s"), yawRateRadSec},
        {QStringLiteral("rear_wheel_velocity_rad_s"), doubleArray(rearWheelVelocityRadSec)},
    };
}

QJsonObject ChassisSnapshot::toJson() const
{
    return QJsonObject{
        {QStringLiteral("metadata"), metadata.toJson()},
        {QStringLiteral("actual"),
         actual.has_value() ? QJsonValue(actual->toJson()) : QJsonValue(QJsonValue::Null)},
        {QStringLiteral("target_speed_m_s"), targetSpeedMS},
        {QStringLiteral("target_steering_angle_rad"), targetSteeringAngleRad},
        {QStringLiteral("command_expires_at_s"),
         commandExpiresAtSec.has_value() ? QJsonValue(*commandExpiresAtSec) : QJsonValue(QJsonValue::Null)},
        {QStringLiteral("stopped"), stopped},
        {QStringLiteral("trace_dropped"), static_cast<qint64>(traceDropped)},
    };
}

Result<ChassisSimulator> ChassisSimulator::create(
    const QString& instanceId,
    const QString& deviceId,
    const AckermannModel& model)
{
    if (auto r = model.validate(); !r)
    {
        return Result<ChassisSimulator>::fail(r.error());
    }
    ChassisSimulator sim;
    sim.m_deviceId = deviceId;
    sim.m_model = model;
    sim.m_control = DeviceControl(instanceId);
    return Result<ChassisSimulator>::ok(std::move(sim));
}

Result<void> ChassisSimulator::initialize(const QVector<double>& poseMRad, const QString& generation)
{
    if (!(m_speed == 0.0 && std::abs(m_steering - m_targetSteering) <= 1e-12))
    {
        return Result<void>::fail(simError(
            QStringLiteral("busy"),
            QStringLiteral("simulation.stop_before_initializing_the_chassis")));
    }
    if (poseMRad.size() != 3 || !allFinite(poseMRad))
    {
        return Result<void>::fail(simError(
            QStringLiteral("invalid_argument"),
            QStringLiteral("simulation.finite_x_y_yaw_pose_required")));
    }
    if (auto r = m_control.initialize(generation); !r)
    {
        return r;
    }
    m_pose = poseMRad;
    m_speed = 0.0;
    m_steering = 0.0;
    m_targetSpeed = 0.0;
    m_targetSteering = 0.0;
    m_commandExpiry.reset();
    m_phase = QStringLiteral("disabled");
    m_traceCount = 0;
    m_dropped = 0;
    recordTrace();
    return Result<void>::ok();
}

Result<DeviceControlGrant> ChassisSimulator::acquire(
    const QString& generation,
    const QString& owner,
    double ttlSec,
    const QString& controlToken)
{
    return m_control.acquire(generation, owner, ttlSec, controlToken);
}

Result<void> ChassisSimulator::enable(const DeviceCommandProof& proof)
{
    if (auto r = m_control.validate(proof); !r)
    {
        return r;
    }
    if (!snapshot().stopped)
    {
        return Result<void>::fail(simError(
            QStringLiteral("busy"),
            QStringLiteral("simulation.the_chassis_is_still_stopping_or_steering")));
    }
    if (auto r = m_control.enable(proof); !r)
    {
        return r;
    }
    m_phase = QStringLiteral("idle");
    return Result<void>::ok();
}

Result<void> ChassisSimulator::renew(const DeviceCommandProof& proof, double ttlSec)
{
    return m_control.renew(proof, ttlSec);
}

Result<void> ChassisSimulator::release(const DeviceCommandProof& proof)
{
    if (!snapshot().stopped)
    {
        return Result<void>::fail(simError(
            QStringLiteral("busy"),
            QStringLiteral("simulation.stop_before_releasing_chassis_control")));
    }
    if (auto r = m_control.release(proof); !r)
    {
        return r;
    }
    m_targetSpeed = 0.0;
    m_targetSteering = m_steering;
    m_commandExpiry.reset();
    m_phase = QStringLiteral("disabled");
    return Result<void>::ok();
}

Result<void> ChassisSimulator::drive(
    const DeviceCommandProof& proof,
    double speedMS,
    double steeringRad,
    double validForSec)
{
    if (auto r = m_control.validate(proof); !r)
    {
        return r;
    }
    if (!m_control.enabled())
    {
        return Result<void>::fail(
            simError(QStringLiteral("disabled"), QStringLiteral("simulation.enable_the_chassis_before_motion")));
    }
    if (m_phase == QLatin1String("stopping"))
    {
        return Result<void>::fail(simError(
            QStringLiteral("busy"),
            QStringLiteral("simulation.a_requested_stop_must_finish_before_a_new_drive")));
    }
    if (!std::isfinite(speedMS) || !std::isfinite(steeringRad)
        || std::abs(speedMS) > m_model.maximumSpeedMS
        || std::abs(steeringRad) > m_model.maximumSteeringRad)
    {
        return Result<void>::fail(simError(
            QStringLiteral("invalid_argument"),
            QStringLiteral("simulation.speed_or_steering_exceeds_model_limits")));
    }
    const double expires = m_control.expiresAtSec().value_or(0.0);
    if (!std::isfinite(validForSec) || validForSec <= 0.0 || validForSec > 5.0
        || (expires - m_control.timeSec()) < validForSec)
    {
        return Result<void>::fail(simError(
            QStringLiteral("command_expired"),
            QStringLiteral("simulation.drive_must_fit_the_control_validity_window")));
    }
    if (auto r = m_control.accept(proof); !r)
    {
        return r;
    }
    m_targetSpeed = speedMS;
    m_targetSteering = steeringRad;
    m_commandExpiry = m_control.timeSec() + validForSec;
    m_phase = QStringLiteral("running");
    return Result<void>::ok();
}

Result<void> ChassisSimulator::stop(const DeviceCommandProof& proof, bool disable)
{
    if (auto r = m_control.accept(proof); !r)
    {
        return r;
    }
    if (disable)
    {
        m_control.disable();
    }
    beginStop();
    return Result<void>::ok();
}

void ChassisSimulator::revokeControl()
{
    m_control.revoke();
    beginStop();
}

void ChassisSimulator::beginStop()
{
    m_targetSpeed = 0.0;
    m_targetSteering = m_steering;
    m_commandExpiry.reset();
    if (std::abs(m_speed) > 1e-12)
    {
        m_phase = QStringLiteral("stopping");
    }
    else
    {
        m_phase = m_control.enabled() ? QStringLiteral("stopped") : QStringLiteral("disabled");
    }
}

Result<void> ChassisSimulator::advance(double dtSec)
{
    if (!std::isfinite(dtSec) || dtSec <= 0.0 || dtSec > 0.1)
    {
        return Result<void>::fail(simError(
            QStringLiteral("invalid_argument"),
            QStringLiteral("simulation.invalid_chassis_time_step")));
    }
    if (!std::isfinite(m_control.timeSec() + dtSec)
        || !(m_control.timeSec() + dtSec > m_control.timeSec()))
    {
        return Result<void>::fail(simError(
            QStringLiteral("invalid_argument"),
            QStringLiteral("simulation.time_step_is_not_representable")));
    }

    const double endTime = m_control.timeSec() + dtSec;
    double remaining = dtSec;
    while (remaining > 0.0)
    {
        if (m_control.expireIfDue())
        {
            beginStop();
        }
        if (m_commandExpiry.has_value() && m_control.timeSec() >= *m_commandExpiry)
        {
            beginStop();
        }
        if (m_control.timeSec() >= endTime)
        {
            break;
        }
        const double untilLease = m_control.expiresAtSec().has_value()
                                      ? std::max(0.0, *m_control.expiresAtSec() - m_control.timeSec())
                                      : remaining;
        const double untilCommand = m_commandExpiry.has_value()
                                        ? std::max(0.0, *m_commandExpiry - m_control.timeSec())
                                        : remaining;
        const double step = std::min({remaining, untilLease, untilCommand});
        if (!(step > 0.0) || !(m_control.timeSec() + step > m_control.timeSec()))
        {
            return Result<void>::fail(simError(
                QStringLiteral("invalid_argument"),
                QStringLiteral("simulation.simulation_boundary_cannot_advance")));
        }
        integrate(step);
        auto exp = m_control.advance(step);
        if (!exp)
        {
            return Result<void>::fail(exp.error());
        }
        if (exp.value())
        {
            beginStop();
        }
        remaining -= step;
        if (m_commandExpiry.has_value() && m_control.timeSec() >= *m_commandExpiry)
        {
            beginStop();
        }
    }
    recordTrace();
    return Result<void>::ok();
}

void ChassisSimulator::integrate(double dtSec)
{
    if (!m_pose.has_value() || m_control.fault().has_value())
    {
        return;
    }
    auto approach = [](double current, double target, double delta) {
        if (current < target)
        {
            return std::min(current + delta, target);
        }
        return std::max(current - delta, target);
    };
    const double nextSpeed =
        approach(m_speed, m_control.enabled() ? m_targetSpeed : 0.0, m_model.maximumAccelerationMS2 * dtSec);
    const double nextSteering =
        approach(m_steering, m_targetSteering, m_model.maximumSteeringRateRadSec * dtSec);
    const double v = (m_speed + nextSpeed) / 2.0;
    const double angle = (m_steering + nextSteering) / 2.0;
    const double omega = v * std::tan(angle) / m_model.wheelbaseM;
    const double delta = omega * dtSec;
    const double dx = (std::abs(omega) < 1e-12) ? (v * dtSec) : (v * std::sin(delta) / omega);
    const double dy = (std::abs(omega) < 1e-12) ? 0.0 : (v * (1.0 - std::cos(delta)) / omega);

    QVector<double>& pose = *m_pose;
    pose[0] += std::cos(pose[2]) * dx - std::sin(pose[2]) * dy;
    pose[1] += std::sin(pose[2]) * dx + std::cos(pose[2]) * dy;
    pose[2] += delta;
    m_speed = nextSpeed;
    m_steering = nextSteering;

    if (m_targetSpeed == 0.0 && m_speed == 0.0 && std::abs(m_steering - m_targetSteering) <= 1e-12)
    {
        m_phase = m_control.enabled() ? QStringLiteral("stopped") : QStringLiteral("disabled");
    }
}

Result<void> ChassisSimulator::fault(const QString& code, const QString& generation)
{
    if (auto r = m_control.injectFault(code, generation); !r)
    {
        return r;
    }
    m_speed = 0.0;
    m_targetSpeed = 0.0;
    m_targetSteering = m_steering;
    m_commandExpiry.reset();
    m_phase = QStringLiteral("fault");
    recordTrace();
    return Result<void>::ok();
}

Result<void> ChassisSimulator::reset(const QString& generation)
{
    if (!(m_speed == 0.0 && std::abs(m_steering - m_targetSteering) <= 1e-12))
    {
        return Result<void>::fail(
            simError(QStringLiteral("busy"), QStringLiteral("simulation.stop_before_resetting")));
    }
    if (auto r = m_control.reset(generation); !r)
    {
        return r;
    }
    m_pose.reset();
    m_speed = 0.0;
    m_steering = 0.0;
    m_targetSpeed = 0.0;
    m_targetSteering = 0.0;
    m_commandExpiry.reset();
    m_phase = QStringLiteral("uninitialized");
    m_traceCount = 0;
    m_dropped = 0;
    return Result<void>::ok();
}

std::optional<ChassisActual> ChassisSimulator::currentActual() const
{
    if (!m_pose.has_value() || m_control.fault() == QStringLiteral("telemetry_unavailable"))
    {
        return std::nullopt;
    }
    const double curvature = std::tan(m_steering) / m_model.wheelbaseM;
    return ChassisActual{
        *m_pose,
        m_speed,
        m_steering,
        m_speed * curvature,
        {
            m_speed * (1.0 - curvature * m_model.trackM / 2.0) / m_model.wheelRadiusM,
            m_speed * (1.0 + curvature * m_model.trackM / 2.0) / m_model.wheelRadiusM,
        },
    };
}

void ChassisSimulator::recordTrace()
{
    if (!currentActual().has_value())
    {
        return;
    }
    if (m_traceCount >= 512)
    {
        ++m_dropped;
    }
    else
    {
        ++m_traceCount;
    }
}

ChassisSnapshot ChassisSimulator::snapshot() const
{
    const auto act = currentActual();
    return ChassisSnapshot{
        m_control.metadata(
            m_deviceId,
            m_model.id,
            m_phase,
            QStringLiteral("chassis_x_forward_y_left_z_up_v1")),
        act,
        m_targetSpeed,
        m_targetSteering,
        m_commandExpiry,
        act.has_value() && m_speed == 0.0 && std::abs(m_steering - m_targetSteering) <= 1e-12,
        m_dropped,
    };
}

Result<ChassisPlugin> ChassisPlugin::create(
    const QString& instanceId,
    const QString& deviceId,
    const AckermannModel& model,
    double motionEventIntervalSec,
    double maxCatchUpGapSec)
{
    if (!std::isfinite(maxCatchUpGapSec) || maxCatchUpGapSec <= 0.0)
    {
        return Result<ChassisPlugin>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
    }
    auto sim = ChassisSimulator::create(instanceId, deviceId, model);
    if (!sim)
    {
        return Result<ChassisPlugin>::fail(sim.error());
    }
    auto policy = SimulationEventPolicy::create(buildEventState(sim.value().snapshot()), motionEventIntervalSec);
    if (!policy)
    {
        return Result<ChassisPlugin>::fail(policy.error());
    }
    ChassisPlugin plugin;
    plugin.m_simulator = sim.takeValue();
    plugin.m_eventPolicy = policy.takeValue();
    plugin.m_maxCatchUpGap = maxCatchUpGapSec;
    return Result<ChassisPlugin>::ok(std::move(plugin));
}

SimulationEventState ChassisPlugin::buildEventState(const ChassisSnapshot& snap)
{
    SimulationEventState state;
    state.generation = snap.metadata.generation;
    state.phase = snap.metadata.state;
    state.initialized = snap.metadata.initialized;
    state.enabled = snap.metadata.enabled;
    state.fault = snap.metadata.fault;
    state.owner = snap.metadata.controlOwner;
    state.expires = snap.metadata.controlExpiresAtSec;
    state.motionActive =
        (snap.metadata.state == QLatin1String("running") || snap.metadata.state == QLatin1String("stopping"));
    if (snap.actual.has_value())
    {
        QVector<double> flat = snap.actual->poseMRad;
        flat.append(snap.actual->speedMS);
        flat.append(snap.actual->steeringAngleRad);
        flat.append(snap.actual->yawRateRadSec);
        flat.append(snap.actual->rearWheelVelocityRadSec);
        state.actual = std::move(flat);
    }
    return state;
}

Result<void> ChassisPlugin::advanceSimulation(double dtSec)
{
    if (auto r = m_simulator.advance(dtSec); !r)
    {
        return r;
    }
    const auto snap = m_simulator.snapshot();
    if (m_stopping && !(!snap.stopped && snap.actual.has_value()))
    {
        m_started = false;
        m_stopping = false;
    }
    return Result<void>::ok();
}

Result<std::optional<PluginEvent>> ChassisPlugin::simulationEvent(double timeSec)
{
    return m_eventPolicy.update(
        buildEventState(m_simulator.snapshot()),
        timeSec,
        QStringLiteral("chassis.simulation.updated"));
}

PluginManifest ChassisPlugin::manifest() const
{
    return PluginManifest{
        QStringLiteral("chassis"),
        QStringLiteral("0.1.0"),
        QStringLiteral("1.0"),
        PluginSource::Simulation,
    };
}

SurfaceDescriptor ChassisPlugin::surface() const
{
    SurfaceDescriptor desc;
    desc.actions.append(ActionDescriptor{QStringLiteral("chassis.stop"), QStringLiteral("chassis.stop"), std::nullopt});
    desc.indicators.append(IndicatorDescriptor{QStringLiteral("chassis.state"), QStringLiteral("chassis.state")});
    return desc;
}

PluginSnapshot ChassisPlugin::snapshot() const
{
    const ChassisSnapshot s = m_simulator.snapshot();
    IndicatorSemantic sem = IndicatorSemantic::Idle;
    if (s.metadata.fault.has_value())
    {
        sem = IndicatorSemantic::Fault;
    }
    else if (m_stopping || (!s.stopped && s.actual.has_value()))
    {
        sem = IndicatorSemantic::Active;
    }
    else if (s.stopped)
    {
        sem = IndicatorSemantic::Stopped;
    }
    PluginSnapshot snap;
    snap.isStarted = m_started;
    snap.indicators.insert(QStringLiteral("chassis.state"), IndicatorState{sem, std::nullopt});
    return snap;
}

QVector<RemoteToolDescriptor> ChassisPlugin::tools() const
{
    RemoteToolDescriptor snapTool;
    snapTool.name = QStringLiteral("surface_chassis_snapshot");
    snapTool.inputSchema = schema::objectSchema({{QStringLiteral("instance_id"), schema::stringSchema()}});
    snapTool.outputSchema = QJsonObject{{QStringLiteral("type"), QStringLiteral("object")}};
    snapTool.isMutation = false;
    return {snapTool};
}

Result<PluginUpdate> ChassisPlugin::handle(const PluginInput& input, double timeSec)
{
    if (!std::isfinite(timeSec) || (m_lastTime.has_value() && timeSec < *m_lastTime))
    {
        return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::InvalidTime));
    }

    ChassisPlugin next = *this;
    switch (input.kind)
    {
    case PluginInput::Kind::Start:
        if (next.m_stopping)
        {
            return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::Stopped));
        }
        next.m_started = true;
        break;
    case PluginInput::Kind::Stop:
    {
        next.m_simulator.revokeControl();
        const auto snap = next.m_simulator.snapshot();
        next.m_stopping = (!snap.stopped && snap.actual.has_value());
        next.m_started = next.m_stopping;
        break;
    }
    case PluginInput::Kind::Advance:
        if (next.m_lastTime.has_value() && next.m_started)
        {
            const double gap = timeSec - *next.m_lastTime;
            if (gap > next.m_maxCatchUpGap)
            {
                const bool wasStopping = next.m_stopping;
                if (auto r = next.m_simulator.fault(
                        QStringLiteral("host_clock_gap"),
                        next.m_simulator.control().generation());
                    !r)
                {
                    return Result<PluginUpdate>::fail(r.error());
                }
                if (wasStopping)
                {
                    next.m_started = false;
                }
                next.m_stopping = false;
            }
            else
            {
                const double end = next.m_simulator.control().timeSec() + gap;
                if (!std::isfinite(end))
                {
                    return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::InvalidTime));
                }
                while (next.m_simulator.control().timeSec() < end)
                {
                    const double dt = std::min(0.1, end - next.m_simulator.control().timeSec());
                    if (auto r = next.advanceSimulation(dt); !r)
                    {
                        return Result<PluginUpdate>::fail(r.error());
                    }
                }
            }
            if (next.m_stopping && next.m_simulator.snapshot().stopped)
            {
                next.m_started = false;
                next.m_stopping = false;
            }
        }
        break;
    case PluginInput::Kind::Invoke:
        if (!next.acceptsWrites())
        {
            return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::Stopped));
        }
        if (input.action.pluginId != QLatin1String("chassis")
            || input.action.actionId != QLatin1String("chassis.stop"))
        {
            return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::UnknownAction));
        }
        if (input.action.index.has_value())
        {
            return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::IndexOutOfRange));
        }
        next.m_simulator.revokeControl();
        break;
    case PluginInput::Kind::ParameterChanged:
        if (!next.acceptsWrites())
        {
            return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::Stopped));
        }
        return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
    }

    auto ev = next.simulationEvent(timeSec);
    if (!ev)
    {
        return Result<PluginUpdate>::fail(ev.error());
    }
    next.m_lastTime = timeSec;
    *this = std::move(next);
    QVector<PluginEvent> events;
    if (ev.value().has_value())
    {
        events.append(*ev.value());
    }
    return Result<PluginUpdate>::ok(PluginUpdate{{}, snapshot().indicators, events});
}

// ============================================================================
// MotionSafetyGate & ParameterOutputPlugin (Decisions D11 / D13)
// ============================================================================

QString toQString(MotionGateStatus status)
{
    switch (status)
    {
    case MotionGateStatus::Disconnected:
        return QStringLiteral("disconnected");
    case MotionGateStatus::Disabled:
        return QStringLiteral("disabled");
    case MotionGateStatus::WaitingHeartbeat:
        return QStringLiteral("waitingHeartbeat");
    case MotionGateStatus::HeartbeatExpired:
        return QStringLiteral("heartbeatExpired");
    case MotionGateStatus::WaitingActual:
        return QStringLiteral("waitingActual");
    case MotionGateStatus::ActualOutOfLimits:
        return QStringLiteral("actualOutOfLimits");
    case MotionGateStatus::InvalidTarget:
        return QStringLiteral("invalidTarget");
    case MotionGateStatus::InvalidActual:
        return QStringLiteral("invalidActual");
    case MotionGateStatus::ClockError:
        return QStringLiteral("clockError");
    case MotionGateStatus::WaitingRearm:
        return QStringLiteral("waitingRearm");
    case MotionGateStatus::Ready:
        return QStringLiteral("ready");
    }
    return QStringLiteral("disconnected");
}

Result<void> MotionLimit::validate() const
{
    if (parameterId.trimmed().isEmpty() || !std::isfinite(minimum) || !std::isfinite(maximum)
        || !(minimum < maximum) || !std::isfinite(maximum - minimum)
        || !std::isfinite(maximumChange) || !(maximumChange > 0.0)
        || !std::isfinite(maximumVelocity) || !(maximumVelocity > 0.0))
    {
        return Result<void>::fail(PluginError::make(
            PluginErrorCode::InvalidParameter,
            QStringLiteral("invalid_argument"),
            QStringLiteral("output.reason.001")));
    }
    return Result<void>::ok();
}

Result<MotionSafetyGate> MotionSafetyGate::create(
    const QVector<MotionLimit>& limits,
    double heartbeatTimeoutSec,
    MotionOutputPrecision precision)
{
    if (limits.isEmpty() || !std::isfinite(heartbeatTimeoutSec) || heartbeatTimeoutSec <= 0.0
        || heartbeatTimeoutSec > 0.45)
    {
        return Result<MotionSafetyGate>::fail(PluginError::make(
            PluginErrorCode::InvalidParameter,
            QStringLiteral("invalid_argument"),
            QStringLiteral("output.reason.002")));
    }
    QSet<QString> ids;
    for (const auto& limit : limits)
    {
        if (auto r = limit.validate(); !r)
        {
            return Result<MotionSafetyGate>::fail(r.error());
        }
        if (ids.contains(limit.parameterId))
        {
            return Result<MotionSafetyGate>::fail(PluginError::make(
                PluginErrorCode::InvalidParameter,
                QStringLiteral("invalid_argument"),
                QStringLiteral("output.reason.002")));
        }
        ids.insert(limit.parameterId);
    }

    MotionSafetyGate gate;
    gate.m_limits = limits;
    gate.m_allowedIds = std::move(ids);
    gate.m_heartbeatTimeout = heartbeatTimeoutSec;
    gate.m_precision = precision;
    return Result<MotionSafetyGate>::ok(std::move(gate));
}

void MotionSafetyGate::setConnected(bool value, double nowSec)
{
    if (!std::isfinite(nowSec))
    {
        m_clockFault = QStringLiteral("output.clock.nonfinite");
        m_armed = false;
        m_observedDisabled = false;
        return;
    }
    if (value != m_connected)
    {
        m_observedDisabled = false;
        m_armed = false;
        m_heartbeat.reset();
        m_actual.clear();
        m_invalidActualAt.clear();
        m_lastStep = nowSec;
        m_connectedAt = value ? std::optional<double>(nowSec) : std::nullopt;
        m_clockFault.reset();
    }
    m_connected = value;
}

void MotionSafetyGate::receiveHeartbeat(double nowSec)
{
    if (!m_connected)
    {
        return;
    }
    if (!std::isfinite(nowSec))
    {
        m_clockFault = QStringLiteral("output.clock.nonfinite");
        m_armed = false;
        m_observedDisabled = false;
        return;
    }
    if (m_heartbeat.has_value() && nowSec < *m_heartbeat)
    {
        m_clockFault = QStringLiteral("output.clock.regressed");
        m_armed = false;
        m_observedDisabled = false;
        return;
    }
    if (m_heartbeat.has_value() && (nowSec - *m_heartbeat) >= m_heartbeatTimeout)
    {
        m_armed = false;
        m_observedDisabled = false;
    }
    m_heartbeat = nowSec;
}

void MotionSafetyGate::receiveActual(const QVector<ParameterSample>& samples)
{
    for (const auto& sample : samples)
    {
        if (!m_allowedIds.contains(sample.parameterId))
        {
            continue;
        }
        if (!std::isfinite(sample.value) || !std::isfinite(sample.receivedAt))
        {
            // Decision D13: invalid/NaN/Inf actual immediately revokes arming & requires fresh actual + off/on cycle.
            m_armed = false;
            m_observedDisabled = false;
            m_actual.remove(sample.parameterId);
            m_invalidActualAt.insert(sample.parameterId, sample.receivedAt);
            continue;
        }
        if (m_actual.contains(sample.parameterId)
            && sample.receivedAt < m_actual.value(sample.parameterId).receivedAt)
        {
            continue;
        }
        if (m_invalidActualAt.contains(sample.parameterId))
        {
            const double badAt = m_invalidActualAt.value(sample.parameterId);
            if (std::isfinite(badAt) && sample.receivedAt < badAt)
            {
                continue;
            }
            m_invalidActualAt.remove(sample.parameterId);
        }
        m_actual.insert(sample.parameterId, sample);
    }
}

MotionSafetyDecision MotionSafetyGate::evaluate(
    const QMap<QString, double>& targets,
    bool enabled,
    double nowSec)
{
    const MotionGateStatus previous = m_status;
    if (!std::isfinite(nowSec))
    {
        m_status = MotionGateStatus::ClockError;
        m_clockFault = QStringLiteral("output.clock.nonfinite");
        m_armed = false;
        m_observedDisabled = false;
        return MotionSafetyDecision{
            MotionGateStatus::ClockError,
            QStringLiteral("output.clock.nonfinite"),
            m_connected ? std::optional<ParameterOutputFrame>(ParameterOutputFrame{false, {}})
                        : std::nullopt,
            false,
            std::nullopt,
        };
    }

    const double elapsed = m_lastStep.has_value() ? (nowSec - *m_lastStep) : 0.0;
    m_lastStep = nowSec;

    auto stopped = [&](MotionGateStatus state,
                       const QString& reason,
                       std::optional<QString> paramId = std::nullopt) -> MotionSafetyDecision {
        std::optional<ParameterOutputFrame> cmd;
        if (previous == MotionGateStatus::Ready || (m_connected && m_heartbeat.has_value()))
        {
            cmd = ParameterOutputFrame{false, {}};
        }
        return MotionSafetyDecision{state, reason, cmd, false, std::move(paramId)};
    };

    if (elapsed < 0.0)
    {
        m_clockFault = QStringLiteral("output.reason.004");
    }

    std::optional<MotionSafetyDecision> closed;
    if (!m_connected)
    {
        closed = stopped(MotionGateStatus::Disconnected, QStringLiteral("output.reason.005"));
    }
    else if (m_clockFault.has_value())
    {
        closed = stopped(MotionGateStatus::ClockError, *m_clockFault);
    }
    else if (m_heartbeat.has_value())
    {
        const double age = nowSec - *m_heartbeat;
        if (age < 0.0)
        {
            closed = stopped(MotionGateStatus::ClockError, QStringLiteral("output.reason.006"));
        }
        else if (age >= m_heartbeatTimeout)
        {
            closed = stopped(MotionGateStatus::HeartbeatExpired, QStringLiteral("output.reason.007"));
        }
    }
    else if (m_connectedAt.has_value() && (nowSec - *m_connectedAt) >= m_heartbeatTimeout)
    {
        closed = stopped(MotionGateStatus::HeartbeatExpired, QStringLiteral("output.reason.008"));
    }
    else
    {
        closed = stopped(MotionGateStatus::WaitingHeartbeat, QStringLiteral("output.reason.009"));
    }

    if (closed.has_value())
    {
        m_armed = false;
        m_observedDisabled = false;
        m_status = closed->status;
        return *closed;
    }

    if (!enabled)
    {
        m_armed = false;
        m_observedDisabled = true;
        const MotionSafetyDecision res =
            stopped(MotionGateStatus::Disabled, QStringLiteral("output.reason.010"));
        m_status = res.status;
        return res;
    }

    for (const auto& limit : m_limits)
    {
        if (m_invalidActualAt.contains(limit.parameterId))
        {
            m_armed = false;
            m_observedDisabled = false;
            const MotionSafetyDecision res = stopped(
                MotionGateStatus::InvalidActual,
                QStringLiteral("output.reason.003"),
                limit.parameterId);
            m_status = res.status;
            return res;
        }
        const auto sampleIt = m_actual.constFind(limit.parameterId);
        if (sampleIt == m_actual.cend() || (nowSec - sampleIt->receivedAt) < 0.0
            || (nowSec - sampleIt->receivedAt) >= m_heartbeatTimeout)
        {
            m_armed = false;
            m_observedDisabled = false;
            const MotionSafetyDecision res = stopped(
                MotionGateStatus::WaitingActual,
                QStringLiteral("output.reason.011"),
                limit.parameterId);
            m_status = res.status;
            return res;
        }
        if (sampleIt->value < limit.minimum || sampleIt->value > limit.maximum)
        {
            m_armed = false;
            m_observedDisabled = false;
            const MotionSafetyDecision res = stopped(
                MotionGateStatus::ActualOutOfLimits,
                QStringLiteral("output.reason.012"),
                limit.parameterId);
            m_status = res.status;
            return res;
        }
        const auto targetIt = targets.constFind(limit.parameterId);
        if (targetIt == targets.cend() || !std::isfinite(*targetIt))
        {
            m_armed = false;
            m_observedDisabled = false;
            const MotionSafetyDecision res = stopped(
                MotionGateStatus::InvalidTarget,
                QStringLiteral("output.reason.013"),
                limit.parameterId);
            m_status = res.status;
            return res;
        }

        // Decision D13: OSC Float32 exact finite check on first/arming frame. NO epsilon relaxation!
        if (m_precision == MotionOutputPrecision::Float32 && previous != MotionGateStatus::Ready)
        {
            const float wire = static_cast<float>(sampleIt->value);
            if (!std::isfinite(wire) || static_cast<double>(wire) != sampleIt->value)
            {
                m_armed = false;
                m_observedDisabled = false;
                const MotionSafetyDecision res = stopped(
                    MotionGateStatus::InvalidActual,
                    QStringLiteral("output.actual_not_float32_representable"),
                    limit.parameterId);
                m_status = res.status;
                return res;
            }
        }
    }

    if (!m_armed)
    {
        if (!m_observedDisabled)
        {
            const MotionSafetyDecision res =
                stopped(MotionGateStatus::WaitingRearm, QStringLiteral("output.reason.014"));
            m_status = res.status;
            return res;
        }
        m_armed = true;
        m_observedDisabled = false;
    }

    if (previous != MotionGateStatus::Ready)
    {
        m_outputs.clear();
        for (const auto& limit : m_limits)
        {
            m_outputs.insert(limit.parameterId, m_actual.value(limit.parameterId).value);
        }
        m_baseline = m_outputs;
    }

    bool limited = false;
    for (const auto& limit : m_limits)
    {
        const double prevOut = m_outputs.value(limit.parameterId);
        const double target = targets.value(limit.parameterId);
        const double distance = (previous == MotionGateStatus::Ready)
                                    ? std::min(limit.maximumChange, limit.maximumVelocity * elapsed)
                                    : 0.0;
        const double lower = std::max(limit.minimum, prevOut - distance);
        const double upper = std::min(limit.maximum, prevOut + distance);
        const double candidate = std::clamp(target, lower, upper);
        const double nextOut = quantize(candidate, lower, upper, prevOut);
        m_outputs.insert(limit.parameterId, nextOut);
        if (nextOut != target)
        {
            limited = true;
        }
    }

    m_status = MotionGateStatus::Ready;
    return MotionSafetyDecision{
        MotionGateStatus::Ready,
        limited ? QStringLiteral("output.reason.015") : QStringLiteral("output.reason.016"),
        ParameterOutputFrame{true, m_outputs},
        limited,
        std::nullopt,
    };
}

double MotionSafetyGate::quantize(
    double value,
    double lower,
    double upper,
    double previous) const
{
    if (m_precision != MotionOutputPrecision::Float32)
    {
        return value;
    }
    float result = static_cast<float>(value);
    if (static_cast<double>(result) > upper)
    {
        result = std::nextafter(result, -std::numeric_limits<float>::infinity());
    }
    if (static_cast<double>(result) < lower)
    {
        result = std::nextafter(result, std::numeric_limits<float>::infinity());
    }
    const double output = static_cast<double>(result);
    if (std::isfinite(output) && output >= lower && output <= upper)
    {
        return output;
    }
    return previous;
}

Result<ParameterOutputPlugin> ParameterOutputPlugin::create(
    const QVector<MotionLimit>& limits,
    double heartbeatTimeoutSec,
    MotionOutputPrecision precision)
{
    auto gate = MotionSafetyGate::create(limits, heartbeatTimeoutSec, precision);
    if (!gate)
    {
        return Result<ParameterOutputPlugin>::fail(gate.error());
    }
    ParameterOutputPlugin plugin;
    plugin.m_gate = gate.takeValue();
    return Result<ParameterOutputPlugin>::ok(std::move(plugin));
}

void ParameterOutputPlugin::setConnected(bool connected, double timeSec)
{
    m_gate.setConnected(connected, timeSec);
}

void ParameterOutputPlugin::receiveHeartbeat(double timeSec)
{
    m_gate.receiveHeartbeat(timeSec);
}

void ParameterOutputPlugin::receiveActual(const QVector<ParameterSample>& samples)
{
    m_gate.receiveActual(samples);
}

Result<void> ParameterOutputPlugin::setEnabled(bool enabled)
{
    if (!m_isStarted)
    {
        return Result<void>::fail(PluginError::make(PluginErrorCode::Stopped));
    }
    m_requestedEnabled = enabled;
    return Result<void>::ok();
}

MotionSafetyDecision ParameterOutputPlugin::evaluate(
    const QMap<QString, double>& targets,
    double timeSec)
{
    const MotionSafetyDecision res = m_gate.evaluate(targets, m_isStarted && m_requestedEnabled, timeSec);
    m_decision = res;
    return res;
}

PluginManifest ParameterOutputPlugin::manifest() const
{
    return PluginManifest{
        QStringLiteral("output"),
        QStringLiteral("0.1.0"),
        QStringLiteral("1.0"),
        PluginSource::Simulation,
    };
}

SurfaceDescriptor ParameterOutputPlugin::surface() const
{
    SurfaceDescriptor desc;
    desc.actions.append(ActionDescriptor{QStringLiteral("output.disable"), QStringLiteral("output.disable"), std::nullopt});
    desc.indicators.append(IndicatorDescriptor{QStringLiteral("output.state"), QStringLiteral("output.state")});
    return desc;
}

PluginSnapshot ParameterOutputPlugin::snapshot() const
{
    const MotionGateStatus st = m_gate.status();
    IndicatorSemantic sem = IndicatorSemantic::Attention;
    if (st == MotionGateStatus::Ready)
    {
        sem = IndicatorSemantic::Active;
    }
    else if (st == MotionGateStatus::Disabled || st == MotionGateStatus::Disconnected)
    {
        sem = IndicatorSemantic::Idle;
    }
    PluginSnapshot snap;
    snap.isStarted = m_isStarted;
    snap.indicators.insert(QStringLiteral("output.state"), IndicatorState{sem, std::nullopt});
    return snap;
}

QVector<RemoteToolDescriptor> ParameterOutputPlugin::tools() const
{
    const QJsonObject outSchema = schema::objectSchema({
        {QStringLiteral("started"), schema::booleanSchema()},
        {QStringLiteral("requested_enabled"), schema::booleanSchema()},
        {QStringLiteral("status"), schema::stringSchema()},
    });
    const QJsonObject inSchema =
        schema::objectSchema({{QStringLiteral("instance_id"), schema::stringSchema()}});

    RemoteToolDescriptor snapTool{QStringLiteral("surface_output_snapshot"), {}, inSchema, outSchema, false};
    RemoteToolDescriptor enableTool{QStringLiteral("surface_output_enable"), {}, inSchema, outSchema, true};
    RemoteToolDescriptor disableTool{QStringLiteral("surface_output_disable"), {}, inSchema, outSchema, true};
    return {snapTool, enableTool, disableTool};
}

Result<PluginUpdate> ParameterOutputPlugin::handle(const PluginInput& input, double timeSec)
{
    if (!std::isfinite(timeSec) || (m_lastTime.has_value() && timeSec < *m_lastTime))
    {
        return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::InvalidTime));
    }

    switch (input.kind)
    {
    case PluginInput::Kind::Start:
        m_isStarted = true;
        break;
    case PluginInput::Kind::Stop:
        m_requestedEnabled = false;
        evaluate({}, timeSec);
        m_isStarted = false;
        break;
    case PluginInput::Kind::Advance:
        break;
    case PluginInput::Kind::Invoke:
        if (!m_isStarted)
        {
            return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::Stopped));
        }
        if (input.action.pluginId != QLatin1String("output")
            || input.action.actionId != QLatin1String("output.disable"))
        {
            return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::UnknownAction));
        }
        if (input.action.index.has_value())
        {
            return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::IndexOutOfRange));
        }
        m_requestedEnabled = false;
        evaluate({}, timeSec);
        break;
    case PluginInput::Kind::ParameterChanged:
        if (!m_isStarted)
        {
            return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::Stopped));
        }
        return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
    }

    m_lastTime = timeSec;
    return Result<PluginUpdate>::ok(PluginUpdate{{}, snapshot().indicators, {}});
}

// ============================================================================
// RemoteEventJournal & RemoteRegistry
// ============================================================================

QJsonObject RemoteEventRecord::toJson() const
{
    return QJsonObject{
        {QStringLiteral("sequence"), static_cast<qint64>(sequence)},
        {QStringLiteral("time"), timeSec},
        {QStringLiteral("instanceID"), instanceId},
        {QStringLiteral("event"), event.toJson()},
    };
}

QJsonObject RemoteEventPage::toJson() const
{
    QJsonArray arr;
    for (const auto& rec : events)
    {
        arr.append(rec.toJson());
    }
    return QJsonObject{
        {QStringLiteral("epoch"), epoch},
        {QStringLiteral("gap"), gap},
        {QStringLiteral("latestSequence"), static_cast<qint64>(latestSequence)},
        {QStringLiteral("events"), arr},
    };
}

Result<RemoteEventJournal> RemoteEventJournal::create(const QString& epoch, int capacity)
{
    if (epoch.isEmpty() || capacity <= 0 || capacity > 65536)
    {
        return Result<RemoteEventJournal>::fail(
            PluginError::make(PluginErrorCode::InvalidParameter));
    }
    RemoteEventJournal j;
    j.m_epoch = epoch;
    j.m_capacity = capacity;
    return Result<RemoteEventJournal>::ok(std::move(j));
}

Result<void> RemoteEventJournal::append(
    const QString& instanceId,
    const PluginEvent& event,
    double timeSec)
{
    if (!std::isfinite(timeSec)
        || (!m_records.isEmpty() && timeSec < m_records.last().timeSec)
        || m_sequence == std::numeric_limits<std::uint64_t>::max())
    {
        return Result<void>::fail(PluginError::make(PluginErrorCode::InvalidTime));
    }
    ++m_sequence;
    m_records.append(RemoteEventRecord{m_sequence, timeSec, instanceId, event});
    if (m_records.size() > m_capacity)
    {
        m_records.remove(0, m_records.size() - m_capacity);
    }
    return Result<void>::ok();
}

Result<RemoteEventPage> RemoteEventJournal::read(
    const QString& requestedEpoch,
    std::uint64_t afterCursor,
    int limit) const
{
    if (limit <= 0 || limit > 65536)
    {
        return Result<RemoteEventPage>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
    }
    const std::uint64_t first = m_records.isEmpty() ? m_sequence : m_records.first().sequence;
    const bool epochMismatch = (requestedEpoch != m_epoch);
    const bool gap = epochMismatch || afterCursor > m_sequence
                     || (afterCursor < first && (first - afterCursor) > 1);

    QVector<RemoteEventRecord> out;
    for (const auto& rec : m_records)
    {
        if (rec.sequence > afterCursor || epochMismatch)
        {
            out.append(rec);
            if (out.size() >= limit)
            {
                break;
            }
        }
    }
    return Result<RemoteEventPage>::ok(RemoteEventPage{m_epoch, gap, std::move(out), m_sequence});
}

Result<RemoteRegistry> RemoteRegistry::create(const QString& epoch, int eventCapacity)
{
    auto journal = RemoteEventJournal::create(epoch, eventCapacity);
    if (!journal)
    {
        return Result<RemoteRegistry>::fail(journal.error());
    }
    RemoteRegistry reg;
    reg.m_journal = journal.takeValue();
    return Result<RemoteRegistry>::ok(std::move(reg));
}

Result<void> RemoteRegistry::registerPlugins(
    const QVector<std::pair<QString, std::shared_ptr<ControlPlugin>>>& plugins)
{
    RemoteRegistry next = *this;
    for (const auto& [instanceId, plugin] : plugins)
    {
        if (auto r = next.registerPlugin(instanceId, plugin); !r)
        {
            return r;
        }
    }
    *this = std::move(next);
    return Result<void>::ok();
}

Result<void> RemoteRegistry::registerPlugin(
    const QString& instanceId,
    std::shared_ptr<ControlPlugin> plugin)
{
    if (instanceId.isEmpty() || !plugin || m_plugins.contains(instanceId))
    {
        return Result<void>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
    }

    const PluginManifest man = plugin->manifest();
    if (man.contractVersion != QLatin1String("1.0") || !isValidPluginIdentifier(man.id))
    {
        return Result<void>::fail(PluginError::make(PluginErrorCode::Unsupported));
    }

    const SurfaceDescriptor surf = plugin->surface();
    const QString prefix = man.id + QLatin1Char('.');
    QSet<QString> ids;
    auto checkId = [&](const QString& id) -> bool {
        if (ids.contains(id) || !id.startsWith(prefix) || id.size() <= prefix.size()
            || !isValidPluginIdentifier(id))
        {
            return false;
        }
        ids.insert(id);
        return true;
    };

    for (const auto& p : surf.parameters)
    {
        if (!p.validate() || !checkId(p.id))
        {
            return Result<void>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
        }
    }
    for (const auto& a : surf.actions)
    {
        if (a.nameKey.isEmpty() || (a.indexCount.has_value() && *a.indexCount <= 0)
            || !checkId(a.id))
        {
            return Result<void>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
        }
    }
    for (const auto& ind : surf.indicators)
    {
        if (ind.nameKey.isEmpty() || !checkId(ind.id))
        {
            return Result<void>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
        }
    }

    const QVector<RemoteToolDescriptor> candidateTools = plugin->tools();
    for (auto it = m_plugins.cbegin(); it != m_plugins.cend(); ++it)
    {
        const PluginManifest oldMan = it.value()->manifest();
        const SurfaceDescriptor oldSurf = it.value()->surface();
        if (oldMan.id == man.id)
        {
            if (!(oldMan == man) || !(oldSurf == surf) || !(it.value()->tools() == candidateTools))
            {
                return Result<void>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
            }
        }
        else
        {
            for (const auto& p : oldSurf.parameters)
            {
                if (ids.contains(p.id))
                {
                    return Result<void>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
                }
            }
            for (const auto& a : oldSurf.actions)
            {
                if (ids.contains(a.id))
                {
                    return Result<void>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
                }
            }
            for (const auto& ind : oldSurf.indicators)
            {
                if (ids.contains(ind.id))
                {
                    return Result<void>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
                }
            }
        }
    }

    QMap<QString, RemoteToolDescriptor> existingTools;
    for (const auto& t : tools())
    {
        existingTools.insert(t.name, t);
    }

    QSet<QString> seenToolNames;
    for (const auto& t : candidateTools)
    {
        if (seenToolNames.contains(t.name) || !isValidToolName(t.name)
            || t.name == QLatin1String("surface_capabilities")
            || t.name == QLatin1String("surface_events"))
        {
            return Result<void>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
        }
        if (existingTools.contains(t.name) && !(existingTools.value(t.name) == t))
        {
            return Result<void>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
        }
        seenToolNames.insert(t.name);
    }

    m_plugins.insert(instanceId, std::move(plugin));
    return Result<void>::ok();
}

std::shared_ptr<ControlPlugin> RemoteRegistry::findPlugin(const QString& instanceId) const
{
    return m_plugins.value(instanceId, nullptr);
}

QStringList RemoteRegistry::instanceIds() const
{
    return m_plugins.keys();
}

std::optional<PluginSnapshot> RemoteRegistry::snapshot(const QString& instanceId) const
{
    const auto plugin = findPlugin(instanceId);
    if (!plugin)
    {
        return std::nullopt;
    }
    return plugin->snapshot();
}

std::optional<SurfaceDescriptor> RemoteRegistry::surface(const QString& instanceId) const
{
    const auto plugin = findPlugin(instanceId);
    if (!plugin)
    {
        return std::nullopt;
    }
    return plugin->surface();
}

QVector<RemoteToolDescriptor> RemoteRegistry::tools() const
{
    QMap<QString, RemoteToolDescriptor> result;
    for (auto it = m_plugins.cbegin(); it != m_plugins.cend(); ++it)
    {
        for (const auto& t : it.value()->tools())
        {
            result.insert(t.name, t);
        }
    }

    RemoteToolDescriptor capTool;
    capTool.name = QStringLiteral("surface_capabilities");
    capTool.inputSchema = schema::objectSchema({});
    capTool.outputSchema = schema::objectSchema({
        {QStringLiteral("instances"),
         schema::arraySchema(schema::objectSchema({
             {QStringLiteral("instance_id"), schema::stringSchema()},
             {QStringLiteral("manifest"),
              schema::objectSchema({
                  {QStringLiteral("id"), schema::stringSchema()},
                  {QStringLiteral("version"), schema::stringSchema()},
                  {QStringLiteral("contractVersion"), schema::stringSchema()},
                  {QStringLiteral("source"), schema::stringSchema()},
              })},
             {QStringLiteral("tools"), schema::arraySchema(schema::stringSchema())},
         }))},
    });
    capTool.isMutation = false;
    result.insert(capTool.name, capTool);

    RemoteToolDescriptor evTool;
    evTool.name = QStringLiteral("surface_events");
    evTool.inputSchema = schema::objectSchema({
        {QStringLiteral("epoch"), schema::stringSchema()},
        {QStringLiteral("after"), schema::stringSchema()},
        {QStringLiteral("limit"), schema::integerSchema(1, 65536)},
    });
    evTool.outputSchema = schema::objectSchema({
        {QStringLiteral("epoch"), schema::stringSchema()},
        {QStringLiteral("gap"), schema::booleanSchema()},
        {QStringLiteral("latestSequence"), schema::integerSchema()},
        {QStringLiteral("events"),
         schema::arraySchema(schema::objectSchema({
             {QStringLiteral("sequence"), schema::integerSchema()},
             {QStringLiteral("time"), schema::numberSchema()},
             {QStringLiteral("instanceID"), schema::stringSchema()},
             {QStringLiteral("event"),
              schema::objectSchema({
                  {QStringLiteral("code"), schema::stringSchema()},
                  {QStringLiteral("fields"), QJsonObject{{QStringLiteral("type"), QStringLiteral("object")}}},
              })},
         }))},
    });
    evTool.isMutation = false;
    result.insert(evTool.name, evTool);

    QVector<RemoteToolDescriptor> sorted;
    sorted.reserve(result.size());
    for (auto it = result.cbegin(); it != result.cend(); ++it)
    {
        sorted.append(it.value());
    }
    return sorted;
}

QJsonObject RemoteRegistry::capabilities() const
{
    QJsonArray instances;
    for (auto it = m_plugins.cbegin(); it != m_plugins.cend(); ++it)
    {
        QJsonArray toolNames;
        for (const auto& t : it.value()->tools())
        {
            toolNames.append(t.name);
        }
        instances.append(QJsonObject{
            {QStringLiteral("instance_id"), it.key()},
            {QStringLiteral("manifest"), it.value()->manifest().toJson()},
            {QStringLiteral("surface"), it.value()->surface().toJson()},
            {QStringLiteral("tools"), toolNames},
        });
    }
    return QJsonObject{{QStringLiteral("instances"), instances}};
}

Result<PluginUpdate> RemoteRegistry::handle(
    const QString& instanceId,
    const PluginInput& input,
    double timeSec)
{
    if (auto r = validateWriteTime(timeSec); !r)
    {
        return Result<PluginUpdate>::fail(r.error());
    }
    const auto plugin = findPlugin(instanceId);
    if (!plugin)
    {
        return Result<PluginUpdate>::fail(PluginError::make(PluginErrorCode::Unsupported));
    }
    const PluginSnapshot before = plugin->snapshot();
    auto update = plugin->handle(input, timeSec);
    if (!update)
    {
        return update;
    }
    if (!(before == plugin->snapshot()) || !update.value().events.isEmpty())
    {
        if (auto r = m_journal.append(
                instanceId,
                PluginEvent{QStringLiteral("surface.state.updated"), {}},
                timeSec);
            !r)
        {
            return Result<PluginUpdate>::fail(r.error());
        }
    }
    m_lastCommittedTime = timeSec;
    return update;
}

Result<QJsonObject> RemoteRegistry::call(
    const QString& toolName,
    const QJsonObject& arguments,
    double timeSec)
{
    if (!std::isfinite(timeSec))
    {
        return Result<QJsonObject>::fail(PluginError::make(PluginErrorCode::InvalidTime));
    }
    if (toolName == QLatin1String("surface_capabilities"))
    {
        if (!arguments.isEmpty())
        {
            return Result<QJsonObject>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
        }
        return Result<QJsonObject>::ok(capabilities());
    }
    if (toolName == QLatin1String("surface_events"))
    {
        const auto epochVal = arguments.value(QStringLiteral("epoch"));
        const auto afterVal = arguments.value(QStringLiteral("after"));
        const auto limitOpt = exactInt64(arguments.value(QStringLiteral("limit")));
        if (arguments.size() != 3 || !epochVal.isString() || !afterVal.isString()
            || !limitOpt.has_value())
        {
            return Result<QJsonObject>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
        }
        bool ok = false;
        const std::uint64_t cursor = afterVal.toString().toULongLong(&ok, 10);
        if (!ok || QString::number(cursor) != afterVal.toString())
        {
            return Result<QJsonObject>::fail(PluginError::make(PluginErrorCode::InvalidParameter));
        }
        auto page = m_journal.read(epochVal.toString(), cursor, static_cast<int>(*limitOpt));
        if (!page)
        {
            return Result<QJsonObject>::fail(page.error());
        }
        return Result<QJsonObject>::ok(page.value().toJson());
    }

    const auto idVal = arguments.value(QStringLiteral("instance_id"));
    if (!idVal.isString())
    {
        return Result<QJsonObject>::fail(PluginError::make(PluginErrorCode::Unsupported));
    }
    const QString instanceId = idVal.toString();
    const auto plugin = findPlugin(instanceId);
    if (!plugin)
    {
        return Result<QJsonObject>::fail(PluginError::make(PluginErrorCode::Unsupported));
    }
    bool isMutation = false;
    bool foundTool = false;
    for (const auto& t : plugin->tools())
    {
        if (t.name == toolName)
        {
            foundTool = true;
            isMutation = t.isMutation;
            if (!schema::validate(arguments, t.inputSchema))
            {
                return Result<QJsonObject>::fail(
                    PluginError::make(PluginErrorCode::InvalidParameter));
            }
            break;
        }
    }
    if (!foundTool)
    {
        return Result<QJsonObject>::fail(PluginError::make(PluginErrorCode::Unsupported));
    }
    if (isMutation)
    {
        if (auto r = validateWriteTime(timeSec); !r)
        {
            return Result<QJsonObject>::fail(r.error());
        }
    }
    auto response = plugin->callTool(toolName, arguments, timeSec);
    if (!response)
    {
        return response;
    }
    if (isMutation)
    {
        if (auto r = m_journal.append(instanceId, PluginEvent{toolName, {}}, timeSec); !r)
        {
            return Result<QJsonObject>::fail(r.error());
        }
        m_lastCommittedTime = timeSec;
    }
    return response;
}

Result<void> RemoteRegistry::validateWriteTime(double timeSec) const
{
    if (!std::isfinite(timeSec)
        || (m_lastCommittedTime.has_value() && timeSec < *m_lastCommittedTime))
    {
        return Result<void>::fail(PluginError::make(PluginErrorCode::InvalidTime));
    }
    return Result<void>::ok();
}

} // namespace astro::plugins
