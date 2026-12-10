#pragma once

#include "AstroController/ControlSurfaceKit/DeviceContracts.h"

#include <QJsonObject>
#include <QString>
#include <QStringView>
#include <QtTypes>

#include <optional>

namespace astro::kit
{

enum class ConnectionPhase
{
    Disconnected,
    Connecting,
    Connected,
    Faulted
};

QString connectionPhaseToString(ConnectionPhase phase);
std::optional<ConnectionPhase> connectionPhaseFromString(QStringView text);

/// Transport route identity pairing input/output endpoint IDs with captured provenance.
struct ConnectionRoute
{
    QString inputEndpointId;
    QString outputEndpointId;
    std::optional<quint64> transportGeneration;
    EndpointProvenance provenance;
    QString routeQualifier;

    bool isEmpty() const noexcept;
    bool isSameRoute(const ConnectionRoute& other) const noexcept;

    bool operator==(const ConnectionRoute& other) const = default;

    QJsonObject toJson() const;
    static std::optional<ConnectionRoute> fromJson(const QJsonObject& object);
};

/// Result of applying a phase/route transition to ConnectionState.
struct ConnectionTransition
{
    ConnectionPhase previousPhase = ConnectionPhase::Disconnected;
    ConnectionPhase currentPhase = ConnectionPhase::Disconnected;
    ConnectionRoute previousRoute;
    ConnectionRoute currentRoute;
    quint64 previousGeneration = 0;
    quint64 currentGeneration = 0;
    QString faultReason;

    bool routeChanged() const noexcept;
    bool phaseChanged() const noexcept;
    bool invalidatesScope() const noexcept;
    bool clearPending() const noexcept;
    bool becameAvailable() const noexcept;

    bool operator==(const ConnectionTransition& other) const = default;
};

/// Pure value owner of connection lifecycle transitions and monotonic generation bumps.
/// Emits no device I/O and never fabricates physical observations.
class ConnectionState
{
public:
    ConnectionState() = default;
    explicit ConnectionState(ConnectionPhase phase, ConnectionRoute route = {},
                             quint64 initialGeneration = 0, QString faultReason = {});

    ConnectionPhase phase() const noexcept;
    const ConnectionRoute& route() const noexcept;
    quint64 generation() const noexcept;
    const QString& faultReason() const noexcept;

    bool isConnected() const noexcept;
    bool isFaulted() const noexcept;
    bool isSameRoute(const ConnectionRoute& other) const noexcept;

    ConnectionTransition transitionTo(ConnectionPhase nextPhase, const ConnectionRoute& nextRoute,
                                      QString faultReason = {});

    ConnectionTransition beginConnecting(const ConnectionRoute& route);
    ConnectionTransition markConnected(const ConnectionRoute& route);
    ConnectionTransition markDisconnected();
    ConnectionTransition markDisconnected(const ConnectionRoute& route);
    ConnectionTransition markFaulted(QString reason);
    ConnectionTransition markFaulted(const ConnectionRoute& route, QString reason);

    bool operator==(const ConnectionState& other) const = default;

private:
    ConnectionPhase phase_ = ConnectionPhase::Disconnected;
    ConnectionRoute route_;
    quint64 generation_ = 0;
    QString faultReason_;
};

} // namespace astro::kit
