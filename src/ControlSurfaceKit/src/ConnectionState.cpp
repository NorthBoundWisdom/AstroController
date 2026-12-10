#include "AstroController/ControlSurfaceKit/ConnectionState.h"

#include <QJsonValue>

#include <cmath>

namespace astro::kit
{

namespace
{

std::optional<quint64> readStrictUInt64(const QJsonValue& value)
{
    if (!value.isDouble())
    {
        return std::nullopt;
    }
    const double number = value.toDouble();
    if (!std::isfinite(number) || std::trunc(number) != number || number < 0.0 ||
        number > 9007199254740992.0)
    {
        return std::nullopt;
    }
    return static_cast<quint64>(number);
}

} // namespace

QString connectionPhaseToString(ConnectionPhase phase)
{
    switch (phase)
    {
    case ConnectionPhase::Disconnected:
        return QStringLiteral("disconnected");
    case ConnectionPhase::Connecting:
        return QStringLiteral("connecting");
    case ConnectionPhase::Connected:
        return QStringLiteral("connected");
    case ConnectionPhase::Faulted:
        return QStringLiteral("faulted");
    }
    return QStringLiteral("disconnected");
}

std::optional<ConnectionPhase> connectionPhaseFromString(QStringView text)
{
    if (text == u"disconnected")
    {
        return ConnectionPhase::Disconnected;
    }
    if (text == u"connecting")
    {
        return ConnectionPhase::Connecting;
    }
    if (text == u"connected")
    {
        return ConnectionPhase::Connected;
    }
    if (text == u"faulted")
    {
        return ConnectionPhase::Faulted;
    }
    return std::nullopt;
}

bool ConnectionRoute::isEmpty() const noexcept
{
    return inputEndpointId.isEmpty() && outputEndpointId.isEmpty() &&
           !transportGeneration.has_value() && !provenance.isKnown() && routeQualifier.isEmpty();
}

bool ConnectionRoute::isSameRoute(const ConnectionRoute& other) const noexcept
{
    return *this == other;
}

QJsonObject ConnectionRoute::toJson() const
{
    QJsonObject object;
    object.insert(QStringLiteral("inputEndpointId"), inputEndpointId.isEmpty()
                                                         ? QJsonValue(QJsonValue::Null)
                                                         : QJsonValue(inputEndpointId));
    object.insert(QStringLiteral("outputEndpointId"), outputEndpointId.isEmpty()
                                                          ? QJsonValue(QJsonValue::Null)
                                                          : QJsonValue(outputEndpointId));
    if (transportGeneration.has_value())
    {
        object.insert(QStringLiteral("transportGeneration"),
                      static_cast<double>(*transportGeneration));
    }
    else
    {
        object.insert(QStringLiteral("transportGeneration"), QJsonValue::Null);
    }
    object.insert(QStringLiteral("provenance"), provenance.toJson());
    object.insert(QStringLiteral("routeQualifier"), routeQualifier.isEmpty()
                                                        ? QJsonValue(QJsonValue::Null)
                                                        : QJsonValue(routeQualifier));
    return object;
}

std::optional<ConnectionRoute> ConnectionRoute::fromJson(const QJsonObject& object)
{
    ConnectionRoute route;

    const QJsonValue inVal = object.value(QStringLiteral("inputEndpointId"));
    if (inVal.isString())
    {
        if (inVal.toString().isEmpty())
        {
            return std::nullopt;
        }
        route.inputEndpointId = inVal.toString();
    }
    else if (!inVal.isNull() && !inVal.isUndefined())
    {
        return std::nullopt;
    }

    const QJsonValue outVal = object.value(QStringLiteral("outputEndpointId"));
    if (outVal.isString())
    {
        if (outVal.toString().isEmpty())
        {
            return std::nullopt;
        }
        route.outputEndpointId = outVal.toString();
    }
    else if (!outVal.isNull() && !outVal.isUndefined())
    {
        return std::nullopt;
    }

    const QJsonValue genVal = object.value(QStringLiteral("transportGeneration"));
    if (!genVal.isNull() && !genVal.isUndefined())
    {
        const auto parsedGen = readStrictUInt64(genVal);
        if (!parsedGen.has_value())
        {
            return std::nullopt;
        }
        route.transportGeneration = *parsedGen;
    }

    const QJsonValue provVal = object.value(QStringLiteral("provenance"));
    if (provVal.isObject())
    {
        const auto parsedProv = EndpointProvenance::fromJson(provVal.toObject());
        if (!parsedProv.has_value())
        {
            return std::nullopt;
        }
        route.provenance = *parsedProv;
    }
    else if (!provVal.isNull() && !provVal.isUndefined())
    {
        return std::nullopt;
    }

    const QJsonValue qualVal = object.value(QStringLiteral("routeQualifier"));
    if (qualVal.isString())
    {
        route.routeQualifier = qualVal.toString();
    }
    else if (!qualVal.isNull() && !qualVal.isUndefined())
    {
        return std::nullopt;
    }

    return route;
}

bool ConnectionTransition::routeChanged() const noexcept
{
    return !currentRoute.isSameRoute(previousRoute);
}

bool ConnectionTransition::phaseChanged() const noexcept
{
    return previousPhase != currentPhase;
}

bool ConnectionTransition::invalidatesScope() const noexcept
{
    return routeChanged() || phaseChanged();
}

bool ConnectionTransition::clearPending() const noexcept
{
    return routeChanged() || currentPhase != ConnectionPhase::Connected;
}

bool ConnectionTransition::becameAvailable() const noexcept
{
    return currentPhase == ConnectionPhase::Connected &&
           (previousPhase != ConnectionPhase::Connected || routeChanged());
}

ConnectionState::ConnectionState(ConnectionPhase phase, ConnectionRoute route,
                                 quint64 initialGeneration, QString faultReason)
    : phase_(phase), route_(std::move(route)), generation_(initialGeneration),
      faultReason_(phase == ConnectionPhase::Faulted ? std::move(faultReason) : QString{})
{
}

ConnectionPhase ConnectionState::phase() const noexcept
{
    return phase_;
}

const ConnectionRoute& ConnectionState::route() const noexcept
{
    return route_;
}

quint64 ConnectionState::generation() const noexcept
{
    return generation_;
}

const QString& ConnectionState::faultReason() const noexcept
{
    return faultReason_;
}

bool ConnectionState::isConnected() const noexcept
{
    return phase_ == ConnectionPhase::Connected;
}

bool ConnectionState::isFaulted() const noexcept
{
    return phase_ == ConnectionPhase::Faulted;
}

bool ConnectionState::isSameRoute(const ConnectionRoute& other) const noexcept
{
    return route_.isSameRoute(other);
}

ConnectionTransition ConnectionState::transitionTo(ConnectionPhase nextPhase,
                                                   const ConnectionRoute& nextRoute,
                                                   QString faultReason)
{
    const bool routeChanged = !route_.isSameRoute(nextRoute);
    const bool phaseChanged = phase_ != nextPhase;
    const bool changed = routeChanged || phaseChanged;

    quint64 nextGeneration = generation_;
    if (changed)
    {
        if (nextRoute.transportGeneration.has_value() &&
            *nextRoute.transportGeneration > generation_)
        {
            nextGeneration = *nextRoute.transportGeneration;
        }
        else
        {
            nextGeneration = generation_ + 1;
        }
    }

    const QString effectiveFault =
        (nextPhase == ConnectionPhase::Faulted) ? std::move(faultReason) : QString{};

    ConnectionTransition transition;
    transition.previousPhase = phase_;
    transition.currentPhase = nextPhase;
    transition.previousRoute = route_;
    transition.currentRoute = nextRoute;
    transition.previousGeneration = generation_;
    transition.currentGeneration = nextGeneration;
    transition.faultReason = effectiveFault;

    phase_ = nextPhase;
    route_ = nextRoute;
    generation_ = nextGeneration;
    faultReason_ = effectiveFault;

    return transition;
}

ConnectionTransition ConnectionState::beginConnecting(const ConnectionRoute& route)
{
    return transitionTo(ConnectionPhase::Connecting, route);
}

ConnectionTransition ConnectionState::markConnected(const ConnectionRoute& route)
{
    return transitionTo(ConnectionPhase::Connected, route);
}

ConnectionTransition ConnectionState::markDisconnected()
{
    return transitionTo(ConnectionPhase::Disconnected, route_);
}

ConnectionTransition ConnectionState::markDisconnected(const ConnectionRoute& route)
{
    return transitionTo(ConnectionPhase::Disconnected, route);
}

ConnectionTransition ConnectionState::markFaulted(QString reason)
{
    return transitionTo(ConnectionPhase::Faulted, route_, std::move(reason));
}

ConnectionTransition ConnectionState::markFaulted(const ConnectionRoute& route, QString reason)
{
    return transitionTo(ConnectionPhase::Faulted, route, std::move(reason));
}

} // namespace astro::kit
