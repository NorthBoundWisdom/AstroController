#pragma once

#include "AstroController/ConsoleCapture/CaptureSession.h"
#include "AstroController/ConsoleMIDI/MIDITransport.h"
#include "AstroController/ConsoleWorkspace/ConsoleWorkspace.h"
#include "AstroController/Devices/BCR2000/BCR2000Device.h"
#include "AstroController/Devices/Command8/Command8Device.h"
#include "AstroController/Devices/FaderPort/FaderPortDevice.h"
#include "AstroController/Devices/MiraboxM18/MiraboxM18Device.h"
#include "AstroController/Devices/MiraboxM18/MiraboxM18HidTransport.h"
#include "AstroController/Devices/XTouchCompact/XTouchCompactDevice.h"
#include "AstroController/Devices/XTouchOne/XTouchOneDevice.h"
#include "AstroController/SurfacePlugins/BusinessPlugins.h"

#include <QElapsedTimer>
#include <QMap>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

#include <atomic>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <vector>

namespace astro::midi { class IVirtualMIDIDevice; }

namespace astro::ui
{

class MockDeviceManager;

/// Central desktop UI controller bridging QML panels/shell to all device adapters,
/// ConsoleWorkspace, AgentPlugin, CaptureWriter, and platform MIDI transport.
///
/// Safety invariants:
/// - Starts in Mock with all devices powered off.
/// - A connected output enables feedback. Motor recall requires an explicit local action.
/// - Dispatches background CoreMIDI/ALSA/WinMM callbacks onto the Qt main thread via QueuedConnection.
class ConsoleAppController : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString activeDeviceId READ activeDeviceId WRITE selectDevice NOTIFY activeDeviceChanged)
    Q_PROPERTY(QString activeDeviceTitle READ activeDeviceTitle NOTIFY activeDeviceChanged)
    Q_PROPERTY(QString activeDeviceHeaderTitle READ activeDeviceHeaderTitle NOTIFY activeDeviceChanged)
    Q_PROPERTY(QString activeDeviceSubtitle READ activeDeviceSubtitle NOTIFY activeDeviceChanged)
    Q_PROPERTY(QVariantList availableDevices READ availableDevices CONSTANT)

    Q_PROPERTY(QVariantMap mockPowerStates READ mockPowerStates NOTIFY mockPowerStatesChanged)
    Q_PROPERTY(bool allowMockConnections READ allowMockConnections WRITE setAllowMockConnections NOTIFY allowMockConnectionsChanged)
    Q_PROPERTY(bool connectedToMock READ connectedToMock NOTIFY connectionChanged)
    Q_PROPERTY(QString mode READ mode WRITE setMode NOTIFY modeChanged)
    Q_PROPERTY(bool canSendOutput READ canSendOutput NOTIFY connectionChanged)

    Q_PROPERTY(bool connected READ connected NOTIFY connectionChanged)
    Q_PROPERTY(QString connectionSummary READ connectionSummary NOTIFY connectionChanged)
    Q_PROPERTY(QVariantList midiInputEndpoints READ midiInputEndpoints NOTIFY midiEndpointsChanged)
    Q_PROPERTY(QVariantList midiOutputEndpoints READ midiOutputEndpoints NOTIFY midiEndpointsChanged)
    Q_PROPERTY(QString selectedInputEndpointId READ selectedInputEndpointId NOTIFY connectionChanged)
    Q_PROPERTY(QString selectedOutputEndpointId READ selectedOutputEndpointId NOTIFY connectionChanged)

    Q_PROPERTY(QString activeTab READ activeTab WRITE setActiveTab NOTIFY activeTabChanged)

    Q_PROPERTY(QString selectedControlId READ selectedControlId NOTIFY selectedControlChanged)
    Q_PROPERTY(QString selectedControlLabel READ selectedControlLabel NOTIFY selectedControlChanged)
    Q_PROPERTY(double selectedControlValue READ selectedControlValue NOTIFY selectedControlChanged)
    Q_PROPERTY(QString selectedControlMeta READ selectedControlMeta NOTIFY selectedControlChanged)
    Q_PROPERTY(QVariantMap selectedControlInfo READ selectedControlInfo NOTIFY selectedControlChanged)

    Q_PROPERTY(int litButtonCount READ litButtonCount NOTIFY deviceStateChanged)
    Q_PROPERTY(int totalButtonCount READ totalButtonCount NOTIFY deviceStateChanged)
    Q_PROPERTY(QString heldControlsSummary READ heldControlsSummary NOTIFY deviceStateChanged)

    Q_PROPERTY(QVariantList midiLog READ midiLog NOTIFY midiLogChanged)
    Q_PROPERTY(QVariantList parameterList READ parameterList NOTIFY parameterListChanged)
    Q_PROPERTY(QVariantList agentSlots READ agentSlots NOTIFY agentSlotsChanged)
    Q_PROPERTY(QVariantList workspaceBindings READ workspaceBindings NOTIFY workspaceChanged)
    Q_PROPERTY(QVariantList workspaceScenes READ workspaceScenes NOTIFY workspaceChanged)

    Q_PROPERTY(bool captureActive READ captureActive NOTIFY captureChanged)
    Q_PROPERTY(QString capturePath READ capturePath NOTIFY captureChanged)
    Q_PROPERTY(int captureRecordCount READ captureRecordCount NOTIFY captureChanged)

    Q_PROPERTY(QVariantMap faderPortState READ faderPortState NOTIFY faderPortStateChanged)
    Q_PROPERTY(QVariantMap xTouchOneState READ xTouchOneState NOTIFY xTouchOneStateChanged)
    Q_PROPERTY(QVariantMap xTouchCompactState READ xTouchCompactState NOTIFY xTouchCompactStateChanged)
    Q_PROPERTY(QVariantMap bcr2000State READ bcr2000State NOTIFY bcr2000StateChanged)
    Q_PROPERTY(QVariantMap command8State READ command8State NOTIFY command8StateChanged)
    Q_PROPERTY(QVariantMap miraboxState READ miraboxState NOTIFY miraboxStateChanged)

public:
    explicit ConsoleAppController(
        std::unique_ptr<astro::midi::IMIDITransport> transport = nullptr,
        QObject* parent = nullptr,
        std::function<std::unique_ptr<midi::IVirtualMIDIDevice>()> virtualFactory = {});
    ~ConsoleAppController() override;

    QString activeDeviceId() const { return activeDeviceId_; }
    QString activeDeviceTitle() const;
    QString activeDeviceHeaderTitle() const;
    QString activeDeviceSubtitle() const;
    QVariantList availableDevices() const { return availableDevices_; }

    QVariantMap mockPowerStates() const;
    bool allowMockConnections() const { return allowMockConnections_; }
    bool connectedToMock() const { return connectedToMock_; }
    Q_INVOKABLE void setMockPower(const QString& id, bool enabled);
    Q_INVOKABLE void setAllowMockConnections(bool enabled);

    QString mode() const { return mode_; }
    bool canSendOutput() const;

    bool connected() const;
    QString connectionSummary() const;
    QVariantList midiInputEndpoints() const { return midiInputEndpoints_; }
    QVariantList midiOutputEndpoints() const { return midiOutputEndpoints_; }
    QString selectedInputEndpointId() const { return selectedInputEndpointId_; }
    QString selectedOutputEndpointId() const { return selectedOutputEndpointId_; }

    QString activeTab() const { return activeTab_; }

    QString selectedControlId() const { return selectedControlId_; }
    QString selectedControlLabel() const { return selectedControlLabel_; }
    double selectedControlValue() const { return selectedControlValue_; }
    QString selectedControlMeta() const { return selectedControlMeta_; }
    QVariantMap selectedControlInfo() const { return selectedControlInfo_; }

    int litButtonCount() const;
    int totalButtonCount() const;
    QString heldControlsSummary() const;

    QVariantList midiLog() const;
    QVariantList parameterList() const { return parameterList_; }
    QVariantList agentSlots() const { return agentSlots_; }
    QVariantList workspaceBindings() const { return workspaceBindings_; }
    QVariantList workspaceScenes() const { return workspaceScenes_; }

    bool captureActive() const { return captureActive_; }
    QString capturePath() const { return capturePath_; }
    int captureRecordCount() const { return captureRecordCount_; }

    QVariantMap faderPortState() const { return faderPortState_; }
    QVariantMap xTouchOneState() const { return xTouchOneState_; }
    QVariantMap xTouchCompactState() const { return xTouchCompactState_; }
    QVariantMap bcr2000State() const { return bcr2000State_; }
    QVariantMap command8State() const { return command8State_; }
    QVariantMap miraboxState() const { return miraboxState_; }

    /// Replaces the Mirabox HID transport (tests inject fakes; default is created lazily).
    void setMiraboxHidTransport(std::unique_ptr<astro::devices::mirabox_m18::IMiraboxHidTransport> transport);

    Q_INVOKABLE void selectDevice(const QString& deviceId);
    Q_INVOKABLE void setMode(const QString& mode);
    Q_INVOKABLE void setActiveTab(const QString& tab);
    Q_INVOKABLE void selectControl(
        const QString& controlId,
        const QString& label,
        double value,
        const QString& meta);

    Q_INVOKABLE void pressButton(const QString& buttonId, bool pressed);
    Q_INVOKABLE void toggleButtonLed(const QString& buttonId);
    Q_INVOKABLE void setFaderPortButtonRgb(const QString& buttonId, int r, int g, int b);
    Q_INVOKABLE void setFader(int index, double value01);
    Q_INVOKABLE void setFaderTouch(int index, bool touched);
    Q_INVOKABLE void recallMotor(int index, double target01);
    Q_INVOKABLE void nudgeEncoder(int index, double delta);
    Q_INVOKABLE void pushEncoder(int index, bool pressed);
    Q_INVOKABLE void nudgeJog(double delta);
    Q_INVOKABLE void setActiveLayer(const QString& layer);
    Q_INVOKABLE void setEncoderGroup(int group);

    Q_INVOKABLE void refreshMidiEndpoints();
    Q_INVOKABLE bool connectHardware(const QString& inputId, const QString& outputId);
    Q_INVOKABLE bool autoConnectHardware();
    Q_INVOKABLE void disconnectHardware();

    Q_INVOKABLE void clearMidiLog();
    Q_INVOKABLE void triggerAgentState(int slotIndex, const QString& state);
    Q_INVOKABLE void saveCurrentScene(const QString& name);
    Q_INVOKABLE void recallScene(const QString& sceneId);
    Q_INVOKABLE void toggleCapture();
    Q_INVOKABLE void resetDeviceState();
    Q_INVOKABLE void allLedsOff();
    Q_INVOKABLE void lightHalfLeds();
    Q_INVOKABLE void zeroEncoder(int index);
    Q_INVOKABLE void setParameterValue(const QString& controlId, double value01);
    Q_INVOKABLE void sendCommand8Heartbeat();
    Q_INVOKABLE void setCommand8LcdCell(int row, int stripIndex, const QString& text);
    Q_INVOKABLE void setMiraboxKeyFace(int keyIndex, const QString& text, const QString& backgroundHex);
    Q_INVOKABLE void setMiraboxBrightness(int percent);
    Q_INVOKABLE void setMiraboxLedColor(const QString& hex);
    Q_INVOKABLE void pushMiraboxFaces();
    Q_INVOKABLE void sendMiraboxKeepAlive();

signals:
    void activeDeviceChanged();
    void mockPowerStatesChanged();
    void allowMockConnectionsChanged();
    void modeChanged();
    void connectionChanged();
    void midiEndpointsChanged();
    void activeTabChanged();
    void selectedControlChanged();
    void midiLogChanged();
    void parameterListChanged();
    void agentSlotsChanged();
    void workspaceChanged();
    void captureChanged();
    void faderPortStateChanged();
    void xTouchOneStateChanged();
    void xTouchCompactStateChanged();
    void bcr2000StateChanged();
    void command8StateChanged();
    void miraboxStateChanged();
    void deviceStateChanged();

private:
    static constexpr std::size_t kMaxMidiLogEntries = 200;

    qint64 nowMs() const;
    void setupAvailableDevices();
    void resetSimulator(const QString& id, bool online);
    bool applyMockFeedback(const QString& id, const QByteArray& bytes);
    void publishMockInput(const QByteArray& bytes, const QString& summary);
    bool physicalSession() const { return mode_ == QStringLiteral("hardware") && !connectedToMock_; }
    void installReceiveCallback();
    void checkMidiConnection();
    void clearMidiSession();
    bool connectMidiPair(const QString& inputId, const QString& outputId, bool manual);
    void loadDeviceWorkspace(const QString& deviceId);
    void saveDeviceWorkspaceSnapshot();
    void syncSafetyToSimulators();
    void selectDefaultControlForActiveDevice();
    void rebuildSelectedControlInfo();
    void rebuildDeviceState(const QString& deviceId);
    void rebuildAllDeviceStates();
    void rebuildFaderPortState();
    void rebuildXTouchOneState();
    void rebuildXTouchCompactState();
    void rebuildBcr2000State();
    void rebuildCommand8State();
    void updateCommand8HeartbeatTimer();
    void rebuildMiraboxState();
    bool isMiraboxHardwareActive() const;
    bool connectMiraboxHid();
    void closeMiraboxHid();
    void handleMiraboxReport(const QByteArray& report);
    void handleMiraboxRemoval();
    void updateMiraboxOutputSession();
    void pollMiraboxReconnect();
    void updateMiraboxReconnectTimer();
    bool ensureMiraboxHardwareInitialized(QString* errorOut = nullptr);
    void setMiraboxActionFeedback(
        const QString& text,
        const QString& tone,
        int writtenKey = -1,
        bool isRepaint = false);
    struct MiraboxKeyImageCache
    {
        astro::devices::mirabox_m18::MiraboxKeyFace face;
        bool toggled = false;
        bool valid = false;
        QByteArray jpeg;
        QString dataUrl;
    };
    const MiraboxKeyImageCache& miraboxKeyImage(int keyIndex);
    bool writeMiraboxReports(
        const astro::devices::mirabox_m18::MiraboxOutputResult& result,
        const QString& summary,
        QString* errorOut = nullptr);
    void rebuildParameterList();
    void rebuildWorkspaceLists();
    void rebuildAgentSlots();

    void appendMidiLog(
        const QString& direction,
        const QByteArray& bytes,
        const QString& summary,
        bool emitSignals = true,
        const QString& sourceId = {});
    bool sendHardwareBytesIfAllowed(
        const QByteArray& bytes,
        const QString& summary);
    void handleHardwareMidiMessage(const astro::midi::MIDIMessage& message, bool deferUiFlush = false);
    void drainHardwareMidiQueue();
    void scheduleHardwareUiFlush();
    void flushHardwareUiUpdates();
    void scheduleBcrPulseRelease(
        astro::devices::bcr2000::Section section,
        int groupOrRow,
        int index);
    void releaseExpiredBcrPulses();
    void updateWorkspaceValue(const QString& key, double value01, bool rebuildParams = true);

    std::optional<astro::devices::faderport::FaderPortButton> resolveFaderPortButton(
        const QString& buttonId) const;
    std::optional<astro::devices::xtouch_one::XTouchOneButton> resolveXTouchOneButton(
        const QString& buttonId) const;
    std::optional<int> resolveIndexedButton(
        const QString& buttonId,
        int maxCount) const;

    std::unique_ptr<MockDeviceManager> mockDevices_;
    bool allowMockConnections_ = false;
    bool connectedToMock_ = false;
    QTimer midiConnectionTimer_;
    struct ReceiveQueue
    {
        std::mutex mutex;
        bool closed = false;
        std::vector<midi::MIDIMessage> pending;
    };
    std::shared_ptr<ReceiveQueue> receiver_;
    QElapsedTimer clock_;
    QString activeDeviceId_ = QStringLiteral("faderport");
    QVariantList availableDevices_;
    QString mode_ = QStringLiteral("mock");
    bool connecting_ = false;
    QString activeTab_ = QStringLiteral("values");

    QString selectedControlId_;
    QString selectedControlLabel_;
    double selectedControlValue_ = 0.0;
    QString selectedControlMeta_;
    QVariantMap selectedControlInfo_;

    std::unique_ptr<astro::midi::IMIDITransport> transport_;
    std::vector<astro::midi::MIDIEndpointInfo> cachedEndpoints_;
    QVariantList midiInputEndpoints_;
    QVariantList midiOutputEndpoints_;
    QString selectedInputEndpointId_;
    QString selectedOutputEndpointId_;
    QString lastConnectionNote_;

    astro::devices::faderport::FaderPortSimulator faderPort_;
    astro::devices::xtouch_one::XTouchOneSimulator xTouchOne_;
    astro::devices::xtouch_compact::XTouchCompactSimulator xTouchCompact_;
    astro::devices::bcr2000::BCR2000Simulator bcr2000_;
    astro::devices::command8::Command8Simulator command8_;
    astro::devices::mirabox_m18::MiraboxM18Simulator mirabox_;
    std::unique_ptr<astro::devices::mirabox_m18::IMiraboxHidTransport> miraboxHid_;
    astro::devices::mirabox_m18::MiraboxHidDeviceInfo miraboxHidInfo_;
    QString miraboxHidNote_;
    quint64 miraboxSession_ = 0;
    QTimer miraboxKeepAliveTimer_;
    QTimer miraboxReconnectTimer_;
    QString miraboxLastActionText_;
    QString miraboxLastActionTone_;
    int miraboxActionSeq_ = 0;
    int miraboxRepaintSeq_ = 0;
    int miraboxLastWrittenKey_ = -1;
    std::array<MiraboxKeyImageCache, astro::devices::mirabox_m18::kLcdKeyCount> miraboxImageCache_{};

    double faderPortEncoder01_ = 0.5;
    double xTouchOneJogAngle_ = 0.0;
    QMap<QString, int> halfLedsNextParity_;

    astro::workspace::ConsoleWorkspace workspace_;
    QMap<QString, astro::workspace::ConsoleConfiguration> savedConfigurations_;
    QMap<QString, QMap<QString, double>> savedValues_;
    int nextSceneCounter_ = 1;

    std::optional<astro::plugins::AgentPlugin> agentPlugin_;

    astro::capture::CaptureWriter captureWriter_;
    bool captureActive_ = false;
    QString capturePath_;
    int captureRecordCount_ = 0;

    std::deque<QVariantMap> midiLog_;
    qint64 midiLogSeq_ = 0;

    struct PendingBcrPulse
    {
        astro::devices::bcr2000::Section section = astro::devices::bcr2000::Section::Button;
        int groupOrRow = 1;
        int index = 1;
        qint64 releaseAtMs = 0;
    };

    QTimer hardwareUiFlushTimer_;
    QTimer bcrPulseTimer_;
    QTimer command8HeartbeatTimer_;
    QVector<PendingBcrPulse> pendingBcrPulses_;
    qint64 lastHardwareUiFlushMs_ = -1000;
    bool dirtyDeviceState_ = false;
    bool dirtyActiveDevice_ = false;
    bool dirtyParameters_ = false;
    bool dirtyMidiLog_ = false;
    bool dirtyCapture_ = false;
    bool parameterListDirty_ = false;

    QVariantList parameterList_;
    QVariantList agentSlots_;
    QVariantList workspaceBindings_;
    QVariantList workspaceScenes_;

    QVariantMap faderPortState_;
    QVariantMap xTouchOneState_;
    QVariantMap xTouchCompactState_;
    QVariantMap bcr2000State_;
    QVariantMap command8State_;
    QVariantMap miraboxState_;
};

} // namespace astro::ui
