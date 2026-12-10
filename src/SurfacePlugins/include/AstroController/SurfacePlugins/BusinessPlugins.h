#pragma once

#include "AstroController/SurfacePlugins/ParameterContracts.h"
#include "AstroController/SurfacePlugins/SurfaceControlTools.h"

#include <QJsonObject>
#include <QMap>
#include <QSet>
#include <QString>
#include <QVector>

#include <cstdint>
#include <memory>
#include <optional>

namespace astro::plugins
{

// ============================================================================
// AgentPlugin (Decisions D4 / D5)
// ============================================================================

enum class AgentRunState
{
    Idle,
    Running,
    WaitingApproval,
    Paused,
    Completed,
    Failed,
    Offline
};

QString toQString(AgentRunState state);
std::optional<AgentRunState> agentRunStateFromString(const QString& text);
IndicatorSemantic indicatorSemanticFor(AgentRunState state);
bool isAgentStateActive(AgentRunState state);

enum class AgentApprovalPolicy
{
    AnyOrigin,
    LocalOrigins,
    InterfaceOnly
};

QString toQString(AgentApprovalPolicy policy);

struct AgentSlot
{
    int id = 1;
    AgentRunState state = AgentRunState::Idle;
    double progress = 0.0;
    QString statusKey = QStringLiteral("agent.awaitingTask");
    double lastUpdated = 0.0;

    bool operator==(const AgentSlot& other) const = default;
    QJsonObject toJson() const;
};

class AgentStateMachine
{
public:
    static constexpr int kDefaultSlotCount = 8;

    static Result<AgentStateMachine> create(int slotCount = kDefaultSlotCount, double initialTimeSec = 0.0);

    static bool allowsTransition(AgentRunState from, AgentRunState to);

    const QVector<AgentSlot>& agentSlots() const noexcept
    {
        return m_slots;
    }

    std::optional<AgentSlot> slot(int slotId) const;

    Result<AgentSlot> transition(
        int slotId,
        AgentRunState toState,
        std::optional<double> progress,
        std::optional<QString> statusKey,
        double timeSec);

    Result<AgentSlot> updateProgress(
        int slotId,
        double progress,
        const QString& statusKey,
        double timeSec);

private:
    QVector<AgentSlot> m_slots;
};

class AgentPlugin final : public ControlPlugin
{
public:
    static constexpr const char* kPluginId = "agent";
    static constexpr const char* kPrimaryActionId = "agent.primary";

    static Result<AgentPlugin> create(
        int slotCount = AgentStateMachine::kDefaultSlotCount,
        AgentApprovalPolicy approvalPolicy = AgentApprovalPolicy::AnyOrigin,
        double initialTimeSec = 0.0);

    static QString indicatorIdForSlot(int slotId);

    AgentApprovalPolicy approvalPolicy() const noexcept
    {
        return m_approvalPolicy;
    }

    bool isStarted() const noexcept
    {
        return m_isStarted;
    }

    const QVector<AgentSlot>& agentSlots() const noexcept
    {
        return m_machine.agentSlots();
    }

    std::optional<AgentSlot> slot(int slotId) const
    {
        return m_machine.slot(slotId);
    }

    PluginManifest manifest() const override;
    SurfaceDescriptor surface() const override;
    PluginSnapshot snapshot() const override;
    QVector<RemoteToolDescriptor> tools() const override;

    Result<PluginUpdate> handle(const PluginInput& input, double timeSec) override;
    Result<QJsonObject> callTool(
        const QString& name,
        const QJsonObject& arguments,
        double timeSec) override;

    Result<PluginUpdate> transitionSlot(
        int slotId,
        AgentRunState toState,
        double timeSec,
        InputOrigin origin = InputOrigin::Interface,
        std::optional<double> progress = std::nullopt,
        std::optional<QString> statusKey = std::nullopt);

    Result<PluginUpdate> interrupt(int slotId, double timeSec);

private:
    struct Stage
    {
        double offset = 0.0;
        AgentRunState state = AgentRunState::Running;
        double progress = 0.0;
        QString statusKey;
    };

    struct Timeline
    {
        double anchor = 0.0;
        QVector<Stage> stages;
    };

    Result<void> checkApprovalPermission(InputOrigin origin) const;
    static PluginEvent makeSlotEvent(const AgentSlot& slot);
    static QVector<Stage> initialStages();
    static QVector<Stage> approvedStages();

    AgentApprovalPolicy m_approvalPolicy = AgentApprovalPolicy::AnyOrigin;
    AgentStateMachine m_machine;
    bool m_isStarted = false;
    double m_lastTime = 0.0;
    QMap<int, Timeline> m_timelines;
};

// ============================================================================
// Shared Simulation Control & Event Policy (Decisions D14 / D15 / D16)
// ============================================================================

struct DeviceCommandProof
{
    QString generation;
    QString token;
    int sequence = 0;
};

struct DeviceControlGrant
{
    QString generation;
    QString controlToken;
    double expiresAtSec = 0.0;

    QJsonObject toJson() const;
};

struct DeviceMetadata
{
    int schemaVersion = 1;
    QString deviceId;
    QString modelId;
    QString frameId;
    PluginSource source = PluginSource::Simulation;
    QString generation;
    std::uint64_t sequence = 0;
    double simulatedTimeSec = 0.0;
    QString state;
    bool initialized = false;
    bool enabled = false;
    std::optional<QString> fault;
    std::optional<QString> controlOwner;
    std::optional<double> controlExpiresAtSec;
    int lastCommandSequence = 0;

    QJsonObject toJson() const;
};

class DeviceControl
{
public:
    static constexpr int kRecentTokenCapacity = 256; // Decision D16

    explicit DeviceControl(QString namespaceId = QStringLiteral("device"));

    const QString& generation() const noexcept
    {
        return m_generation;
    }

    std::uint64_t revision() const noexcept
    {
        return m_revision;
    }

    double timeSec() const noexcept
    {
        return m_time;
    }

    bool initialized() const noexcept
    {
        return m_initialized;
    }

    bool enabled() const noexcept
    {
        return m_enabled;
    }

    const std::optional<QString>& fault() const noexcept
    {
        return m_fault;
    }

    const std::optional<QString>& owner() const noexcept
    {
        return m_owner;
    }

    const std::optional<double>& expiresAtSec() const noexcept
    {
        return m_expires;
    }

    int lastCommandSequence() const noexcept
    {
        return m_lastCommandSequence;
    }

    int retainedTokenCount() const noexcept
    {
        return static_cast<int>(m_tokenOrder.size());
    }

    Result<void> checkGeneration(const QString& expected) const;
    Result<void> initialize(const QString& expectedGeneration);
    Result<DeviceControlGrant> acquire(
        const QString& expectedGeneration,
        const QString& owner,
        double ttlSec,
        const QString& controlToken);
    Result<void> validate(const DeviceCommandProof& proof) const;
    Result<void> accept(const DeviceCommandProof& proof);
    Result<void> enable(const DeviceCommandProof& proof);
    void disable();
    void revoke();
    Result<void> release(const DeviceCommandProof& proof);
    Result<void> renew(const DeviceCommandProof& proof, double ttlSec);
    Result<bool> advance(double dtSec);
    bool expireIfDue();
    Result<void> injectFault(const QString& code, const QString& expectedGeneration);
    Result<void> reset(const QString& expectedGeneration);

    DeviceMetadata metadata(
        const QString& deviceId,
        const QString& modelId,
        const QString& state,
        const QString& frameId) const;

private:
    QString nextGeneration();
    void changed();

    QString m_namespace;
    QString m_generation;
    std::uint64_t m_generationCounter = 0;
    QSet<QString> m_usedTokens;
    QVector<QString> m_tokenOrder;
    std::uint64_t m_revision = 0;
    double m_time = 0.0;
    bool m_initialized = false;
    bool m_enabled = false;
    std::optional<QString> m_fault;
    int m_lastCommandSequence = 0;
    std::optional<QString> m_owner;
    std::optional<double> m_expires;
    std::optional<QString> m_token;
};

struct SimulationEventState
{
    QString generation;
    QString phase;
    bool initialized = false;
    bool enabled = false;
    std::optional<QString> fault;
    std::optional<QString> owner;
    std::optional<double> expires;
    bool motionActive = false;
    std::optional<QVector<double>> actual;

    bool operator==(const SimulationEventState& other) const = default;
    bool criticalChangeFrom(const SimulationEventState& old) const;
};

class SimulationEventPolicy
{
public:
    static Result<SimulationEventPolicy> create(
        SimulationEventState initial,
        double motionIntervalSec = 0.25);

    Result<std::optional<PluginEvent>> update(
        const SimulationEventState& state,
        double timeSec,
        const QString& code);

private:
    double m_motionInterval = 0.25;
    SimulationEventState m_observed;
    std::optional<double> m_lastUpdateTime;
    std::optional<double> m_lastMotionEventTime;
};

// ============================================================================
// RobotPlugin
// ============================================================================

struct RobotModel
{
    QString id;
    QVector<double> minimum;
    QVector<double> maximum;
    double maximumSpeedRadSec = 2.0;
    double maximumAccelerationRadSec2 = 4.0;
    QVector<double> dhAMeters;
    QVector<double> dhDMeters;
    QVector<double> dhAlphaRad;

    static RobotModel reference();
    Result<void> validate() const;
    Result<void> validateJoints(const QVector<double>& values) const;
    QVector<double> forwardKinematics(const QVector<double>& joints) const;
};

struct RobotActual
{
    QVector<double> jointsRad;
    QVector<double> jointVelocityRadSec;
    QVector<double> baseFromToolRowMajorM;

    QJsonObject toJson() const;
};

struct RobotSnapshot
{
    DeviceMetadata metadata;
    std::optional<RobotActual> actual;
    std::optional<QVector<double>> targetJointsRad;
    bool motionActive = false;
    bool stopped = false;
    std::uint64_t traceDropped = 0;

    QJsonObject toJson() const;
};

class RobotSimulator
{
public:
    static Result<RobotSimulator> create(
        const QString& instanceId,
        const QString& deviceId = QStringLiteral("robot.reference"),
        const RobotModel& model = RobotModel::reference());

    const DeviceControl& control() const noexcept
    {
        return m_control;
    }

    const RobotModel& model() const noexcept
    {
        return m_model;
    }

    Result<void> initialize(const QVector<double>& jointsRad, const QString& generation);
    Result<DeviceControlGrant> acquire(
        const QString& generation,
        const QString& owner,
        double ttlSec,
        const QString& controlToken);
    Result<void> enable(const DeviceCommandProof& proof);
    Result<void> renew(const DeviceCommandProof& proof, double ttlSec);
    Result<void> release(const DeviceCommandProof& proof);
    Result<void> move(
        const DeviceCommandProof& proof,
        const QVector<double>& targetJointsRad,
        double durationSec,
        double validForSec);
    Result<void> stop(const DeviceCommandProof& proof, bool disable = false);
    void revokeControl();
    Result<void> advance(double dtSec);
    Result<void> fault(const QString& code, const QString& generation);
    Result<void> reset(const QString& generation);
    RobotSnapshot snapshot() const;

private:
    struct Plan
    {
        double start = 0.0;
        double duration = 0.0;
        QVector<double> initial;
        QVector<double> initialVelocity;
        QVector<double> target;
        bool stopping = false;
    };

    void beginStop();
    void integrate(double timeSec);
    std::optional<RobotActual> currentActual() const;
    void recordTrace();

    QString m_deviceId;
    RobotModel m_model;
    DeviceControl m_control;
    std::optional<QVector<double>> m_joints;
    QVector<double> m_velocity;
    std::optional<QVector<double>> m_target;
    std::optional<Plan> m_plan;
    QString m_phase = QStringLiteral("uninitialized");
    std::uint64_t m_traceCount = 0;
    std::uint64_t m_dropped = 0;
};

class RobotPlugin final : public ControlPlugin
{
public:
    static Result<RobotPlugin> create(
        const QString& instanceId,
        const QString& deviceId = QStringLiteral("robot.reference"),
        const RobotModel& model = RobotModel::reference(),
        double motionEventIntervalSec = 0.25,
        double maxCatchUpGapSec = 2.0);

    RobotSimulator& simulator() noexcept
    {
        return m_simulator;
    }

    const RobotSimulator& simulator() const noexcept
    {
        return m_simulator;
    }

    bool acceptsWrites() const noexcept
    {
        return m_started && !m_stopping;
    }

    Result<void> advanceSimulation(double dtSec);
    Result<std::optional<PluginEvent>> simulationEvent(double timeSec);

    PluginManifest manifest() const override;
    SurfaceDescriptor surface() const override;
    PluginSnapshot snapshot() const override;
    QVector<RemoteToolDescriptor> tools() const override;
    Result<PluginUpdate> handle(const PluginInput& input, double timeSec) override;

private:
    static SimulationEventState buildEventState(const RobotSnapshot& snap);

    RobotSimulator m_simulator;
    bool m_started = false;
    bool m_stopping = false;
    std::optional<double> m_lastTime;
    SimulationEventPolicy m_eventPolicy;
    double m_maxCatchUpGap = 2.0;
};

// ============================================================================
// ChassisPlugin
// ============================================================================

struct AckermannModel
{
    QString id;
    double wheelbaseM = 1.0;
    double trackM = 0.6;
    double wheelRadiusM = 0.1;
    double maximumSpeedMS = 1.0;
    double maximumAccelerationMS2 = 1.0;
    double maximumSteeringRad = 0.5;
    double maximumSteeringRateRadSec = 1.0;

    static AckermannModel reference();
    Result<void> validate() const;
};

struct ChassisActual
{
    QVector<double> poseMRad;
    double speedMS = 0.0;
    double steeringAngleRad = 0.0;
    double yawRateRadSec = 0.0;
    QVector<double> rearWheelVelocityRadSec;

    QJsonObject toJson() const;
};

struct ChassisSnapshot
{
    DeviceMetadata metadata;
    std::optional<ChassisActual> actual;
    double targetSpeedMS = 0.0;
    double targetSteeringAngleRad = 0.0;
    std::optional<double> commandExpiresAtSec;
    bool stopped = false;
    std::uint64_t traceDropped = 0;

    QJsonObject toJson() const;
};

class ChassisSimulator
{
public:
    static Result<ChassisSimulator> create(
        const QString& instanceId,
        const QString& deviceId = QStringLiteral("chassis.reference"),
        const AckermannModel& model = AckermannModel::reference());

    const DeviceControl& control() const noexcept
    {
        return m_control;
    }

    const AckermannModel& model() const noexcept
    {
        return m_model;
    }

    Result<void> initialize(const QVector<double>& poseMRad, const QString& generation);
    Result<DeviceControlGrant> acquire(
        const QString& generation,
        const QString& owner,
        double ttlSec,
        const QString& controlToken);
    Result<void> enable(const DeviceCommandProof& proof);
    Result<void> renew(const DeviceCommandProof& proof, double ttlSec);
    Result<void> release(const DeviceCommandProof& proof);
    Result<void> drive(
        const DeviceCommandProof& proof,
        double speedMS,
        double steeringRad,
        double validForSec);
    Result<void> stop(const DeviceCommandProof& proof, bool disable = false);
    void revokeControl();
    Result<void> advance(double dtSec);
    Result<void> fault(const QString& code, const QString& generation);
    Result<void> reset(const QString& generation);
    ChassisSnapshot snapshot() const;

private:
    void beginStop();
    void integrate(double dtSec);
    std::optional<ChassisActual> currentActual() const;
    void recordTrace();

    QString m_deviceId;
    AckermannModel m_model;
    DeviceControl m_control;
    std::optional<QVector<double>> m_pose;
    double m_speed = 0.0;
    double m_steering = 0.0;
    double m_targetSpeed = 0.0;
    double m_targetSteering = 0.0;
    std::optional<double> m_commandExpiry;
    QString m_phase = QStringLiteral("uninitialized");
    std::uint64_t m_traceCount = 0;
    std::uint64_t m_dropped = 0;
};

class ChassisPlugin final : public ControlPlugin
{
public:
    static Result<ChassisPlugin> create(
        const QString& instanceId,
        const QString& deviceId = QStringLiteral("chassis.reference"),
        const AckermannModel& model = AckermannModel::reference(),
        double motionEventIntervalSec = 0.25,
        double maxCatchUpGapSec = 2.0);

    ChassisSimulator& simulator() noexcept
    {
        return m_simulator;
    }

    const ChassisSimulator& simulator() const noexcept
    {
        return m_simulator;
    }

    bool acceptsWrites() const noexcept
    {
        return m_started && !m_stopping;
    }

    Result<void> advanceSimulation(double dtSec);
    Result<std::optional<PluginEvent>> simulationEvent(double timeSec);

    PluginManifest manifest() const override;
    SurfaceDescriptor surface() const override;
    PluginSnapshot snapshot() const override;
    QVector<RemoteToolDescriptor> tools() const override;
    Result<PluginUpdate> handle(const PluginInput& input, double timeSec) override;

private:
    static SimulationEventState buildEventState(const ChassisSnapshot& snap);

    ChassisSimulator m_simulator;
    bool m_started = false;
    bool m_stopping = false;
    std::optional<double> m_lastTime;
    SimulationEventPolicy m_eventPolicy;
    double m_maxCatchUpGap = 2.0;
};

// ============================================================================
// MotionSafetyGate & ParameterOutputPlugin (Decisions D11 / D13)
// ============================================================================

enum class MotionGateStatus
{
    Disconnected,
    Disabled,
    WaitingHeartbeat,
    HeartbeatExpired,
    WaitingActual,
    ActualOutOfLimits,
    InvalidTarget,
    InvalidActual,
    ClockError,
    WaitingRearm,
    Ready
};

QString toQString(MotionGateStatus status);

enum class MotionOutputPrecision
{
    Double,
    Float32
};

struct MotionLimit
{
    QString parameterId;
    double minimum = 0.0;
    double maximum = 1.0;
    double maximumChange = 0.1;
    double maximumVelocity = 1.0;

    Result<void> validate() const;
    bool operator==(const MotionLimit& other) const = default;
};

struct ParameterSample
{
    QString parameterId;
    double value = 0.0;
    double receivedAt = 0.0;

    bool operator==(const ParameterSample& other) const = default;
};

struct ParameterOutputFrame
{
    bool enabled = false;
    QMap<QString, double> values;

    bool operator==(const ParameterOutputFrame& other) const = default;
};

struct MotionSafetyDecision
{
    MotionGateStatus status = MotionGateStatus::Disconnected;
    QString reason;
    std::optional<ParameterOutputFrame> command;
    bool limited = false;
    std::optional<QString> parameterId;

    bool operator==(const MotionSafetyDecision& other) const = default;
};

class MotionSafetyGate
{
public:
    static Result<MotionSafetyGate> create(
        const QVector<MotionLimit>& limits,
        double heartbeatTimeoutSec = 0.3,
        MotionOutputPrecision precision = MotionOutputPrecision::Double);

    MotionGateStatus status() const noexcept
    {
        return m_status;
    }

    MotionOutputPrecision precision() const noexcept
    {
        return m_precision;
    }

    double heartbeatTimeout() const noexcept
    {
        return m_heartbeatTimeout;
    }

    const QVector<MotionLimit>& limits() const noexcept
    {
        return m_limits;
    }

    const QMap<QString, double>& outputs() const noexcept
    {
        return m_outputs;
    }

    const QMap<QString, double>& baseline() const noexcept
    {
        return m_baseline;
    }

    bool isArmed() const noexcept
    {
        return m_armed;
    }

    void setConnected(bool value, double nowSec);
    void receiveHeartbeat(double nowSec);
    void receiveActual(const QVector<ParameterSample>& samples);

    MotionSafetyDecision evaluate(
        const QMap<QString, double>& targets,
        bool enabled,
        double nowSec);

private:
    double quantize(double value, double lower, double upper, double previous) const;

    QVector<MotionLimit> m_limits;
    QSet<QString> m_allowedIds;
    double m_heartbeatTimeout = 0.3;
    MotionOutputPrecision m_precision = MotionOutputPrecision::Double;

    MotionGateStatus m_status = MotionGateStatus::Disconnected;
    QMap<QString, double> m_outputs;
    QMap<QString, double> m_baseline;
    bool m_observedDisabled = false;
    bool m_armed = false;
    bool m_connected = false;
    std::optional<double> m_connectedAt;
    std::optional<double> m_heartbeat;
    QMap<QString, ParameterSample> m_actual;
    QMap<QString, double> m_invalidActualAt;
    std::optional<double> m_lastStep;
    std::optional<QString> m_clockFault;
};

class ParameterOutputPlugin final : public ControlPlugin
{
public:
    static Result<ParameterOutputPlugin> create(
        const QVector<MotionLimit>& limits,
        double heartbeatTimeoutSec = 0.3,
        MotionOutputPrecision precision = MotionOutputPrecision::Double);

    const MotionSafetyGate& gate() const noexcept
    {
        return m_gate;
    }

    bool isStarted() const noexcept
    {
        return m_isStarted;
    }

    bool requestedEnabled() const noexcept
    {
        return m_requestedEnabled;
    }

    const std::optional<MotionSafetyDecision>& lastDecision() const noexcept
    {
        return m_decision;
    }

    void setConnected(bool connected, double timeSec);
    void receiveHeartbeat(double timeSec);
    void receiveActual(const QVector<ParameterSample>& samples);
    Result<void> setEnabled(bool enabled);
    MotionSafetyDecision evaluate(const QMap<QString, double>& targets, double timeSec);

    PluginManifest manifest() const override;
    SurfaceDescriptor surface() const override;
    PluginSnapshot snapshot() const override;
    QVector<RemoteToolDescriptor> tools() const override;
    Result<PluginUpdate> handle(const PluginInput& input, double timeSec) override;

private:
    MotionSafetyGate m_gate;
    bool m_isStarted = false;
    bool m_requestedEnabled = false;
    std::optional<MotionSafetyDecision> m_decision;
    std::optional<double> m_lastTime;
};

// ============================================================================
// RemoteEventJournal & RemoteRegistry (Static explicit plugin assembly)
// ============================================================================

struct RemoteEventRecord
{
    std::uint64_t sequence = 0;
    double timeSec = 0.0;
    QString instanceId;
    PluginEvent event;

    QJsonObject toJson() const;
};

struct RemoteEventPage
{
    QString epoch;
    bool gap = false;
    QVector<RemoteEventRecord> events;
    std::uint64_t latestSequence = 0;

    QJsonObject toJson() const;
};

class RemoteEventJournal
{
public:
    static Result<RemoteEventJournal> create(const QString& epoch, int capacity = 1024);

    const QString& epoch() const noexcept
    {
        return m_epoch;
    }

    int capacity() const noexcept
    {
        return m_capacity;
    }

    std::uint64_t latestSequence() const noexcept
    {
        return m_sequence;
    }

    Result<void> append(const QString& instanceId, const PluginEvent& event, double timeSec);
    Result<RemoteEventPage> read(
        const QString& requestedEpoch,
        std::uint64_t afterCursor,
        int limit = 128) const;

private:
    QString m_epoch;
    int m_capacity = 1024;
    QVector<RemoteEventRecord> m_records;
    std::uint64_t m_sequence = 0;
};

class RemoteRegistry
{
public:
    static Result<RemoteRegistry> create(const QString& epoch, int eventCapacity = 1024);

    Result<void> registerPlugin(const QString& instanceId, std::shared_ptr<ControlPlugin> plugin);
    Result<void> registerPlugins(
        const QVector<std::pair<QString, std::shared_ptr<ControlPlugin>>>& plugins);

    std::shared_ptr<ControlPlugin> findPlugin(const QString& instanceId) const;
    QStringList instanceIds() const;
    std::optional<PluginSnapshot> snapshot(const QString& instanceId) const;
    std::optional<SurfaceDescriptor> surface(const QString& instanceId) const;

    QVector<RemoteToolDescriptor> tools() const;
    QJsonObject capabilities() const;

    const RemoteEventJournal& journal() const noexcept
    {
        return m_journal;
    }

    Result<PluginUpdate> handle(const QString& instanceId, const PluginInput& input, double timeSec);
    Result<QJsonObject> call(
        const QString& toolName,
        const QJsonObject& arguments,
        double timeSec);

private:
    Result<void> validateWriteTime(double timeSec) const;

    QMap<QString, std::shared_ptr<ControlPlugin>> m_plugins;
    RemoteEventJournal m_journal;
    std::optional<double> m_lastCommittedTime;
};

} // namespace astro::plugins
