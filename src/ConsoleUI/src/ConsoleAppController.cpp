#include "AstroController/ConsoleUI/ConsoleAppController.h"

#include "AstroController/ConsoleMIDI/DeviceMatcher.h"
#include "MockDeviceManager.h"
#include "AstroController/ConsoleUI/MiraboxKeyRenderer.h"
#include "AstroController/Devices/BCR2000/BCR2000Protocol.h"
#include "AstroController/Devices/Command8/Command8Protocol.h"
#include "AstroController/Devices/FaderPort/FaderPortProtocol.h"
#include "AstroController/Devices/XTouchCompact/XTouchCompactProtocol.h"
#include "AstroController/Devices/XTouchOne/XTouchOneProtocol.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QMetaObject>
#include <QPointer>
#include <QScopedValueRollback>
#include <QStandardPaths>
#include <QUuid>

#include <algorithm>
#include <cmath>
#include <limits>

namespace astro::ui
{

namespace
{

QString normalizeDeviceId(const QString& raw)
{
    const QString key = raw.trimmed().toLower();
    if (key == QStringLiteral("faderport") || key == QStringLiteral("fp2")
        || key == QStringLiteral("faderport-v2"))
    {
        return QStringLiteral("faderport");
    }
    if (key == QStringLiteral("xtouch-one") || key == QStringLiteral("xtouchone")
        || key == QStringLiteral("x-touch-one"))
    {
        return QStringLiteral("xtouch-one");
    }
    if (key == QStringLiteral("xtouch-compact") || key == QStringLiteral("xtouchcompact")
        || key == QStringLiteral("x-touch-compact"))
    {
        return QStringLiteral("xtouch-compact");
    }
    if (key == QStringLiteral("bcr2000") || key == QStringLiteral("bcr-2000")
        || key == QStringLiteral("bcr"))
    {
        return QStringLiteral("bcr2000");
    }
    if (key == QStringLiteral("command8") || key == QStringLiteral("command-8")
        || key == QStringLiteral("command|8") || key == QStringLiteral("c8")
        || key == QStringLiteral("avid-command8") || key == QStringLiteral("digidesign-command8"))
    {
        return QStringLiteral("command8");
    }
    if (key == QStringLiteral("mirabox-m18") || key == QStringLiteral("mirabox")
        || key == QStringLiteral("m18") || key == QStringLiteral("streamdock")
        || key == QStringLiteral("stream-dock"))
    {
        return QStringLiteral("mirabox-m18");
    }
    return {};
}

QString xTouchOneLcdColorHex(uint8_t colorIndex)
{
    switch (colorIndex & 0x07U)
    {
    case 0:
        return QStringLiteral("#111419");
    case 1:
        return QStringLiteral("#EF4444");
    case 2:
        return QStringLiteral("#22C55E");
    case 3:
        return QStringLiteral("#F59E0B");
    case 4:
        return QStringLiteral("#3B82F6");
    case 5:
        return QStringLiteral("#D946EF");
    case 6:
        return QStringLiteral("#38BDF8");
    case 7:
    default:
        return QStringLiteral("#E2E8F0");
    }
}

QString xTouchCompactRingStyleName(astro::devices::xtouch_compact::RingStyle style)
{
    using astro::devices::xtouch_compact::RingStyle;
    switch (style)
    {
    case RingStyle::Single:
        return QStringLiteral("single");
    case RingStyle::Pan:
        return QStringLiteral("pan");
    case RingStyle::Fan:
        return QStringLiteral("fan");
    case RingStyle::Spread:
        return QStringLiteral("spread");
    case RingStyle::Trim:
        return QStringLiteral("trim");
    }
    return QStringLiteral("single");
}

QString xTouchCompactButtonLabel(int zeroBasedIndex)
{
    static constexpr const char* kTransportLabels[6] = {
        "REW", "FF", "STOP", "PLAY", "LOOP", "REC"
    };
    if (zeroBasedIndex >= 33 && zeroBasedIndex < 39)
    {
        return QString::fromLatin1(kTransportLabels[zeroBasedIndex - 33]);
    }
    if (zeroBasedIndex < 8)
    {
        return QStringLiteral("R1·%1").arg(zeroBasedIndex + 1);
    }
    if (zeroBasedIndex < 16)
    {
        return QStringLiteral("R2·%1").arg(zeroBasedIndex - 7);
    }
    if (zeroBasedIndex < 24)
    {
        return QStringLiteral("R3·%1").arg(zeroBasedIndex - 15);
    }
    if (zeroBasedIndex < 32)
    {
        return QStringLiteral("R4·%1").arg(zeroBasedIndex - 23);
    }
    return QStringLiteral("MAIN");
}

QString formatRgbHex(const astro::devices::faderport::FaderPortRgbColor& color, bool /*ledOn*/)
{
    if (color.r == 0 && color.g == 0 && color.b == 0)
    {
        return QString();
    }
    const int r = std::clamp(static_cast<int>(color.r) * 255 / 127, 0, 255);
    const int g = std::clamp(static_cast<int>(color.g) * 255 / 127, 0, 255);
    const int b = std::clamp(static_cast<int>(color.b) * 255 / 127, 0, 255);
    return QStringLiteral("#%1%2%3")
        .arg(r, 2, 16, QLatin1Char('0'))
        .arg(g, 2, 16, QLatin1Char('0'))
        .arg(b, 2, 16, QLatin1Char('0'))
        .toUpper();
}

std::optional<astro::plugins::AgentRunState> parseAgentStateText(const QString& text)
{
    if (auto parsed = astro::plugins::agentRunStateFromString(text))
    {
        return parsed;
    }
    const QString lowered = text.trimmed().toLower();
    if (lowered == QStringLiteral("idle"))
    {
        return astro::plugins::AgentRunState::Idle;
    }
    if (lowered == QStringLiteral("running"))
    {
        return astro::plugins::AgentRunState::Running;
    }
    if (lowered == QStringLiteral("waitingapproval")
        || lowered == QStringLiteral("waiting_approval")
        || lowered == QStringLiteral("approval"))
    {
        return astro::plugins::AgentRunState::WaitingApproval;
    }
    if (lowered == QStringLiteral("paused"))
    {
        return astro::plugins::AgentRunState::Paused;
    }
    if (lowered == QStringLiteral("completed") || lowered == QStringLiteral("done"))
    {
        return astro::plugins::AgentRunState::Completed;
    }
    if (lowered == QStringLiteral("failed") || lowered == QStringLiteral("fault"))
    {
        return astro::plugins::AgentRunState::Failed;
    }
    if (lowered == QStringLiteral("offline") || lowered == QStringLiteral("stopped"))
    {
        return astro::plugins::AgentRunState::Offline;
    }
    return std::nullopt;
}

astro::devices::bcr2000::BCR2000HardwareMap loadBcrHardwareMap()
{
    static const QStringList kCandidatePaths = {
        QStringLiteral("devices/bcr2000/presets/p1-golden/hardware-map.json"),
        QStringLiteral("../devices/bcr2000/presets/p1-golden/hardware-map.json"),
        QStringLiteral("../../devices/bcr2000/presets/p1-golden/hardware-map.json"),
    };
    for (const QString& path : kCandidatePaths)
    {
        QFile f(path);
        if (f.exists() && f.open(QIODevice::ReadOnly))
        {
            if (auto parsed =
                    astro::devices::bcr2000::BCR2000HardwareMap::fromHardwareMapJson(f.readAll());
                parsed.has_value())
            {
                if (parsed->name.isEmpty())
                {
                    parsed->name = QStringLiteral("Factory P1 (hardware-map.json)");
                }
                return *parsed;
            }
        }
    }
    return astro::devices::bcr2000::BCR2000HardwareMap::factoryP1Default();
}

} // namespace

ConsoleAppController::ConsoleAppController(
    std::unique_ptr<astro::midi::IMIDITransport> transport,
    QObject* parent,
    std::function<std::unique_ptr<midi::IVirtualMIDIDevice>()> virtualFactory)
    : QObject(parent)
    , transport_(transport ? std::move(transport) : astro::midi::createPlatformMIDITransport())
{
    clock_.start();
    setupAvailableDevices();

    // Initialize BCR2000 local display metadata (zero MIDI I/O)
    bcr2000_.setPresetName(QStringLiteral("AstroController Default"));
    bcr2000_.setSevenSegText(QStringLiteral("P-01"));

    // Initialize AgentPlugin (8 deterministic slots, Decisions D4/D5)
    auto createdAgent = astro::plugins::AgentPlugin::create(
        astro::plugins::AgentStateMachine::kDefaultSlotCount,
        astro::plugins::AgentApprovalPolicy::AnyOrigin,
        0.0);
    if (createdAgent.isOk())
    {
        agentPlugin_ = createdAgent.takeValue();
        (void)agentPlugin_->handle(astro::plugins::PluginInput::start(), 0.0);
    }

    // Coalesce high-rate hardware MIDI UI refreshes to ~60 Hz (leading-edge immediate + 16ms trailing)
    hardwareUiFlushTimer_.setSingleShot(true);
    hardwareUiFlushTimer_.setInterval(16);
    connect(&hardwareUiFlushTimer_, &QTimer::timeout, this, &ConsoleAppController::flushHardwareUiUpdates);

    // Release transient visual press state for BCR2000 pulse/increment buttons (no hardware release event)
    bcrPulseTimer_.setSingleShot(true);
    connect(&bcrPulseTimer_, &QTimer::timeout, this, &ConsoleAppController::releaseExpiredBcrPulses);

    // Periodic Command|8 online keepalive (`90 00 7F`, 4s) — runs with an open output
    command8HeartbeatTimer_.setInterval(4000);
    connect(&command8HeartbeatTimer_, &QTimer::timeout, this, &ConsoleAppController::sendCommand8Heartbeat);

    // Mirabox M18 firmware keep-alive (`CRT CONNECT`, 10s) — runs with an open output
    miraboxKeepAliveTimer_.setInterval(astro::devices::mirabox_m18::kKeepAliveIntervalMs);
    connect(&miraboxKeepAliveTimer_, &QTimer::timeout, this, &ConsoleAppController::sendMiraboxKeepAlive);

    // Hotplug recovery for M18 USB re-enumeration
    miraboxReconnectTimer_.setInterval(1500);
    connect(&miraboxReconnectTimer_, &QTimer::timeout, this, &ConsoleAppController::pollMiraboxReconnect);

    midiConnectionTimer_.setInterval(1000);
    connect(&midiConnectionTimer_, &QTimer::timeout, this, &ConsoleAppController::checkMidiConnection);
    mockDevices_ = std::make_unique<MockDeviceManager>(
        availableDevices_, std::move(virtualFactory),
        [this](const QString& id, const QByteArray& bytes) {
            if (mode_ != QStringLiteral("mock") || !mockDevices_->powered(id))
            {
                return;
            }
            if (bytes.isEmpty())
            {
                appendMidiLog(QStringLiteral("out"), {}, id + QStringLiteral(" MIDI 接收溢出或数据无效，已丢弃"), false, id);
                scheduleHardwareUiFlush();
                return;
            }
            const bool applied = applyMockFeedback(id, bytes);
            appendMidiLog(QStringLiteral("out"), bytes,
                          QStringLiteral("%1 DAW → Mock %2").arg(id, applied
                              ? QStringLiteral("反馈") : QStringLiteral("未识别")), false, id);
            if (applied && id == activeDeviceId_)
            {
                dirtyDeviceState_ = true;
                dirtyParameters_ = true;
                dirtyActiveDevice_ = true;
            }
            scheduleHardwareUiFlush();
        });
    faderPort_.setConnected(false);
    xTouchOne_.setConnected(false);
    command8_.setConnected(false);
    mirabox_.setConnected(false);
    syncSafetyToSimulators();

    loadDeviceWorkspace(activeDeviceId_);
    rebuildAllDeviceStates();
    selectDefaultControlForActiveDevice();
    rebuildAgentSlots();
    refreshMidiEndpoints();
}

ConsoleAppController::~ConsoleAppController()
{
    hardwareUiFlushTimer_.stop();
    bcrPulseTimer_.stop();
    pendingBcrPulses_.clear();
    miraboxKeepAliveTimer_.stop();
    miraboxReconnectTimer_.stop();
    closeMiraboxHid();
    mockDevices_.reset();
    clearMidiSession();
    if (captureActive_)
    {
        captureWriter_.close();
        captureActive_ = false;
    }
}

qint64 ConsoleAppController::nowMs() const
{
    return clock_.isValid() ? clock_.elapsed() : 0;
}

void ConsoleAppController::setupAvailableDevices()
{
    availableDevices_.clear();
    availableDevices_.append(QVariantMap{
        {QStringLiteral("id"), QStringLiteral("faderport")},
        {QStringLiteral("name"), QStringLiteral("FaderPort v2")},
        {QStringLiteral("subtitle"), QStringLiteral("PreSonus 1-Fader Native Mode")}
    });
    availableDevices_.append(QVariantMap{
        {QStringLiteral("id"), QStringLiteral("xtouch-one")},
        {QStringLiteral("name"), QStringLiteral("X-Touch One")},
        {QStringLiteral("subtitle"), QStringLiteral("Behringer MCU Single Fader")}
    });
    availableDevices_.append(QVariantMap{
        {QStringLiteral("id"), QStringLiteral("xtouch-compact")},
        {QStringLiteral("name"), QStringLiteral("X-Touch Compact")},
        {QStringLiteral("subtitle"), QStringLiteral("Behringer 9-Fader Standard Mode")}
    });
    availableDevices_.append(QVariantMap{
        {QStringLiteral("id"), QStringLiteral("bcr2000")},
        {QStringLiteral("name"), QStringLiteral("BCR2000")},
        {QStringLiteral("subtitle"), QStringLiteral("Behringer 32-Encoder Rotary Matrix")}
    });
    availableDevices_.append(QVariantMap{
        {QStringLiteral("id"), QStringLiteral("command8")},
        {QStringLiteral("name"), QStringLiteral("Command|8")},
        {QStringLiteral("subtitle"), QStringLiteral("Avid / Digidesign 8-Fader Native Mode")}
    });
    availableDevices_.append(QVariantMap{
        {QStringLiteral("id"), QStringLiteral("mirabox-m18")},
        {QStringLiteral("name"), QStringLiteral("Mirabox M18")},
        {QStringLiteral("subtitle"), QStringLiteral("Stream Dock 15 LCD Keys · USB HID")}
    });
}

QString ConsoleAppController::activeDeviceTitle() const
{
    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        return QStringLiteral("PreSonus FaderPort v2");
    }
    if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
        return QStringLiteral("Behringer X-Touch One");
    }
    if (activeDeviceId_ == QStringLiteral("xtouch-compact"))
    {
        return QStringLiteral("Behringer X-Touch Compact");
    }
    if (activeDeviceId_ == QStringLiteral("bcr2000"))
    {
        return QStringLiteral("Behringer BCR2000");
    }
    if (activeDeviceId_ == QStringLiteral("command8"))
    {
        return QStringLiteral("Avid / Digidesign Command|8");
    }
    if (activeDeviceId_ == QStringLiteral("mirabox-m18"))
    {
        return QStringLiteral("Mirabox M18 Stream Dock");
    }
    return activeDeviceId_;
}

QString ConsoleAppController::activeDeviceHeaderTitle() const
{
    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        return QStringLiteral("PRESONUS FADERPORT CONSOLE");
    }
    if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
        return QStringLiteral("BEHRINGER X-TOUCH ONE CONSOLE");
    }
    if (activeDeviceId_ == QStringLiteral("xtouch-compact"))
    {
        return QStringLiteral("BEHRINGER X-TOUCH COMPACT CONSOLE");
    }
    if (activeDeviceId_ == QStringLiteral("bcr2000"))
    {
        return QStringLiteral("BEHRINGER BCR2000 CONSOLE");
    }
    if (activeDeviceId_ == QStringLiteral("command8"))
    {
        return QStringLiteral("AVID / DIGIDESIGN COMMAND|8 CONSOLE");
    }
    if (activeDeviceId_ == QStringLiteral("mirabox-m18"))
    {
        return QStringLiteral("MIRABOX M18 STREAM DOCK");
    }
    return activeDeviceId_.toUpper();
}

QString ConsoleAppController::activeDeviceSubtitle() const
{
    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        return QStringLiteral("Native · Ch 1");
    }
    if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
        const auto pm = xTouchOne_.protocolMode();
        return (pm == astro::devices::xtouch_one::XTouchOneProtocolMode::Auto)
            ? QStringLiteral("MCU / MIDI")
            : astro::devices::xtouch_one::protocolModeToString(pm);
    }
    if (activeDeviceId_ == QStringLiteral("xtouch-compact"))
    {
        return QStringLiteral("Standard · Ch %1")
            .arg(static_cast<int>(xTouchCompact_.transmitChannel()) + 1);
    }
    if (activeDeviceId_ == QStringLiteral("bcr2000"))
    {
        return physicalSession()
            ? QStringLiteral("P1 映射")
            : QStringLiteral("模拟预设");
    }
    if (activeDeviceId_ == QStringLiteral("command8"))
    {
        return command8_.state().online
            ? QStringLiteral("Native · Online")
            : QStringLiteral("Native · Offline");
    }
    if (activeDeviceId_ == QStringLiteral("mirabox-m18"))
    {
        if (mode_ != QStringLiteral("hardware"))
        {
            return QStringLiteral("HID · 模拟");
        }
        return (miraboxHid_ && miraboxHid_->isOpen())
            ? QStringLiteral("HID · 已连接")
            : QStringLiteral("HID · 未连接");
    }
    return QString();
}

bool ConsoleAppController::canSendOutput() const
{
    if (mode_ == QStringLiteral("mock"))
    {
        return mockDevices_ && mockDevices_->powered(activeDeviceId_);
    }
    if (isMiraboxHardwareActive())
    {
        return miraboxHid_ && miraboxHid_->isOpen() && !miraboxHidInfo_.id.isEmpty()
            && miraboxHid_->openedId() == miraboxHidInfo_.id;
    }
    if (!transport_ || selectedOutputEndpointId_.isEmpty() || !transport_->isOutputOpen()
        || transport_->openedOutputId() != selectedOutputEndpointId_)
    {
        return false;
    }
    return !connectedToMock_ || (allowMockConnections_ && !selectedInputEndpointId_.isEmpty()
        && transport_->isInputOpen() && transport_->openedInputId() == selectedInputEndpointId_);
}

int ConsoleAppController::litButtonCount() const
{
    int count = 0;
    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        const auto& st = faderPort_.state();
        for (const auto& info : astro::devices::faderport::buttonCatalog())
        {
            if (st.buttonLedStates.value(info.button, astro::devices::faderport::FaderPortLedState::Off)
                != astro::devices::faderport::FaderPortLedState::Off)
            {
                ++count;
            }
        }
    }
    else if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
        const auto& st = xTouchOne_.state();
        for (const auto& info : astro::devices::xtouch_one::buttonCatalog())
        {
            if (st.buttonLeds.value(info.button, astro::devices::xtouch_one::XTouchOneLedState::Off)
                != astro::devices::xtouch_one::XTouchOneLedState::Off)
            {
                ++count;
            }
        }
    }
    else if (activeDeviceId_ == QStringLiteral("xtouch-compact"))
    {
        const auto& st = xTouchCompact_.state();
        for (int i = 0; i < astro::devices::xtouch_compact::kButtonCount; ++i)
        {
            if (st.buttonLeds[static_cast<std::size_t>(i)] != astro::devices::xtouch_compact::ButtonLight::Off)
            {
                ++count;
            }
        }
    }
    else if (activeDeviceId_ == QStringLiteral("bcr2000"))
    {
        const auto& st = bcr2000_.state();
        for (int i = 0; i < astro::devices::bcr2000::kButtonCount; ++i)
        {
            if (astro::devices::bcr2000::isButtonLedLit(st.buttonLeds[static_cast<std::size_t>(i)]))
            {
                ++count;
            }
        }
    }
    else if (activeDeviceId_ == QStringLiteral("command8"))
    {
        const auto& st = command8_.state();
        for (auto it = st.buttonLedStates.cbegin(); it != st.buttonLedStates.cend(); ++it)
        {
            if (it.value())
            {
                ++count;
            }
        }
    }
    else if (activeDeviceId_ == QStringLiteral("mirabox-m18"))
    {
        for (const auto& led : mirabox_.state().leds)
        {
            if (led.r != 0 || led.g != 0 || led.b != 0)
            {
                ++count;
            }
        }
    }
    return count;
}

int ConsoleAppController::totalButtonCount() const
{
    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        return static_cast<int>(astro::devices::faderport::buttonCatalog().size());
    }
    if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
        return static_cast<int>(astro::devices::xtouch_one::buttonCatalog().size());
    }
    if (activeDeviceId_ == QStringLiteral("xtouch-compact"))
    {
        return astro::devices::xtouch_compact::kButtonCount;
    }
    if (activeDeviceId_ == QStringLiteral("bcr2000"))
    {
        return astro::devices::bcr2000::kButtonCount;
    }
    if (activeDeviceId_ == QStringLiteral("command8"))
    {
        const auto& buttons = astro::devices::command8::buttonCatalog();
        return static_cast<int>(std::count_if(buttons.begin(), buttons.end(),
                                              [](const auto& button) { return button.hasLed; }));
    }
    if (activeDeviceId_ == QStringLiteral("mirabox-m18"))
    {
        return astro::devices::mirabox_m18::kLedCount;
    }
    return 0;
}

QString ConsoleAppController::heldControlsSummary() const
{
    QStringList held;
    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        const auto& st = faderPort_.state();
        if (st.faderTouched)
        {
            held.append(QStringLiteral("电动推子"));
        }
        for (const auto& info : astro::devices::faderport::buttonCatalog())
        {
            if (st.buttonStates.value(info.button, false))
            {
                held.append(info.label);
            }
        }
    }
    else if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
        const auto& st = xTouchOne_.state();
        if (st.faderTouched)
        {
            held.append(QStringLiteral("电动推子"));
        }
        for (const auto& info : astro::devices::xtouch_one::buttonCatalog())
        {
            if (st.buttonStates.value(info.button, false))
            {
                held.append(info.label);
            }
        }
    }
    else if (activeDeviceId_ == QStringLiteral("xtouch-compact"))
    {
        const auto& st = xTouchCompact_.state();
        for (int i = 0; i < astro::devices::xtouch_compact::kFaderCount; ++i)
        {
            if (st.faderTouched[static_cast<std::size_t>(i)])
            {
                held.append(i < 8 ? QStringLiteral("推子 %1").arg(i + 1) : QStringLiteral("主推子"));
            }
        }
        for (int i = 0; i < astro::devices::xtouch_compact::kButtonCount; ++i)
        {
            if (st.buttonPressed[static_cast<std::size_t>(i)])
            {
                held.append(xTouchCompactButtonLabel(i));
            }
        }
    }
    else if (activeDeviceId_ == QStringLiteral("bcr2000"))
    {
        const auto& st = bcr2000_.state();
        for (int i = 0; i < astro::devices::bcr2000::kTopEncoderPerGroupCount; ++i)
        {
            if (st.topPushStates[static_cast<std::size_t>(i)])
            {
                held.append(QStringLiteral("G%1·E%2 按压").arg(st.activeGroup + 1).arg(i + 1));
            }
        }
        for (int i = 0; i < astro::devices::bcr2000::kButtonCount; ++i)
        {
            if (st.buttonStates[static_cast<std::size_t>(i)])
            {
                held.append(i < 16 ? QStringLiteral("B%1").arg(i + 1) : QStringLiteral("U%1").arg(i - 15));
            }
        }
    }
    else if (activeDeviceId_ == QStringLiteral("command8"))
    {
        const auto& st = command8_.state();
        for (int s = 0; s < astro::devices::command8::kStripCount; ++s)
        {
            if (st.faderTouched[static_cast<std::size_t>(s)])
            {
                held.append(QStringLiteral("推子 %1").arg(s + 1));
            }
        }
        for (const auto& info : astro::devices::command8::buttonCatalog())
        {
            if (st.buttonStates.value(info.id, false))
            {
                held.append(info.label);
            }
        }
    }
    else if (activeDeviceId_ == QStringLiteral("mirabox-m18"))
    {
        const auto& st = mirabox_.state();
        for (const auto& info : astro::devices::mirabox_m18::keyCatalog())
        {
            if (st.pressed[static_cast<std::size_t>(info.index)])
            {
                held.append(info.label);
            }
        }
    }
    return held.isEmpty() ? QStringLiteral("无") : held.join(QStringLiteral("、"));
}

bool ConsoleAppController::connected() const
{
    if (mode_ == QStringLiteral("mock"))
    {
        return mockDevices_->powered(activeDeviceId_);
    }
    if (activeDeviceId_ == QStringLiteral("mirabox-m18"))
    {
        return miraboxHid_ && miraboxHid_->isOpen();
    }
    return transport_ && (transport_->isInputOpen() || transport_->isOutputOpen());
}

QString ConsoleAppController::connectionSummary() const
{
    if (mode_ == QStringLiteral("mock"))
    {
        return connected() ? QStringLiteral("Simulation Active (%1)").arg(activeDeviceTitle())
                           : QStringLiteral("Mock · 已关机");
    }
    if (activeDeviceId_ == QStringLiteral("mirabox-m18"))
    {
        if (!miraboxHid_ || !miraboxHid_->isOpen())
        {
            return miraboxHidNote_.isEmpty()
                ? QStringLiteral("Hardware Disconnected (Mirabox HID not open)")
                : miraboxHidNote_;
        }
        const QString name = miraboxHidInfo_.modelName.isEmpty()
            ? miraboxHidInfo_.product
            : miraboxHidInfo_.modelName;
        return QStringLiteral("HID: %1 (%2:%3)")
            .arg(name)
            .arg(miraboxHidInfo_.vendorId, 4, 16, QLatin1Char('0'))
            .arg(miraboxHidInfo_.productId, 4, 16, QLatin1Char('0'));
    }
    if (!transport_)
    {
        return QStringLiteral("No MIDI Transport");
    }
    const bool inOpen = transport_->isInputOpen();
    const bool outOpen = transport_->isOutputOpen();
    if (!inOpen && !outOpen)
    {
        return lastConnectionNote_.isEmpty()
            ? QStringLiteral("Hardware Disconnected (No Endpoints Open)")
            : lastConnectionNote_;
    }

    auto endpointNameFor = [this](const QString& id, astro::midi::MIDIDirection dir) -> QString {
        for (const auto& ep : cachedEndpoints_)
        {
            if (ep.id == id && ep.direction == dir)
            {
                return ep.name;
            }
        }
        return id;
    };

    QStringList parts;
    if (connectedToMock_)
    {
        parts.append(QStringLiteral("Mock · simulation"));
    }
    if (inOpen)
    {
        parts.append(QStringLiteral("IN: %1").arg(
            endpointNameFor(transport_->openedInputId(), astro::midi::MIDIDirection::Input)));
    }
    if (outOpen)
    {
        parts.append(QStringLiteral("OUT: %1").arg(
            endpointNameFor(transport_->openedOutputId(), astro::midi::MIDIDirection::Output)));
    }
    return parts.join(QStringLiteral("  |  "));
}

QVariantList ConsoleAppController::midiLog() const
{
    QVariantList result;
    result.reserve(static_cast<qsizetype>(midiLog_.size()));
    for (const auto& entry : midiLog_)
    {
        result.append(entry);
    }
    return result;
}

void ConsoleAppController::selectDevice(const QString& deviceId)
{
    const QString normalized = normalizeDeviceId(deviceId);
    if (normalized.isEmpty() || normalized == activeDeviceId_)
    {
        return;
    }

    if (captureActive_)
    {
        toggleCapture();
    }
    if (mode_ == QStringLiteral("hardware"))
    {
        disconnectHardware();
    }
    saveDeviceWorkspaceSnapshot();
    activeDeviceId_ = normalized;
    loadDeviceWorkspace(activeDeviceId_);

    if (mode_ == QStringLiteral("hardware"))
    {
        syncSafetyToSimulators();
        (void)autoConnectHardware();
    }

    rebuildDeviceState(activeDeviceId_);
    selectDefaultControlForActiveDevice();
    emit activeDeviceChanged();
    emit deviceStateChanged();
    emit connectionChanged();
}

void ConsoleAppController::setMode(const QString& mode)
{
    const QString normalized =
        (mode.trimmed().toLower() == QStringLiteral("hardware"))
            ? QStringLiteral("hardware")
            : QStringLiteral("mock");

    if (normalized == mode_)
    {
        return;
    }

    if (captureActive_)
    {
        toggleCapture();
    }
    if (mode_ == QStringLiteral("hardware"))
    {
        disconnectHardware();
    }
    mode_ = normalized;
    for (const auto& row : availableDevices_)
    {
        const auto id = row.toMap().value(QStringLiteral("id")).toString();
        mockDevices_->setPower(id, false);
        resetSimulator(id, false);
    }
    emit mockPowerStatesChanged();
    syncSafetyToSimulators();
    if (mode_ == QStringLiteral("hardware"))
    {
        (void)autoConnectHardware();
    }
    rebuildAllDeviceStates();
    rebuildSelectedControlInfo();
    rebuildParameterList();
    emit modeChanged();
    emit activeDeviceChanged();
    emit selectedControlChanged();
    emit connectionChanged();
}

QVariantMap ConsoleAppController::mockPowerStates() const
{
    return mockDevices_->states();
}

void ConsoleAppController::setMockPower(const QString& deviceId, bool enabled)
{
    const QString id = normalizeDeviceId(deviceId);
    if (mode_ != QStringLiteral("mock") || id.isEmpty())
    {
        return;
    }
    const bool changingPower = mockDevices_->powered(id) != enabled;
    if (!mockDevices_->setPower(id, enabled))
    {
        return;
    }
    if (changingPower)
    {
        if (!enabled && captureActive_ && id == activeDeviceId_)
        {
            toggleCapture();
        }
        resetSimulator(id, enabled);
        syncSafetyToSimulators();
        rebuildDeviceState(id);
    }
    emit mockPowerStatesChanged();
    if (id == activeDeviceId_)
    {
        rebuildParameterList();
        emit activeDeviceChanged();
        emit connectionChanged();
    }
}

void ConsoleAppController::publishMockInput(const QByteArray& bytes, const QString& summary)
{
    if (mode_ != QStringLiteral("mock") || !connected() || bytes.isEmpty())
    {
        return;
    }
    if (!mockDevices_->send(activeDeviceId_, bytes))
    {
        emit mockPowerStatesChanged();
    }
    appendMidiLog(QStringLiteral("in"), bytes, summary);
}

void ConsoleAppController::setAllowMockConnections(bool enabled)
{
    if (allowMockConnections_ == enabled)
    {
        return;
    }
    allowMockConnections_ = enabled;
    if (!enabled && connectedToMock_)
    {
        disconnectHardware();
    }
    refreshMidiEndpoints();
    emit allowMockConnectionsChanged();
}

void ConsoleAppController::setActiveTab(const QString& tab)
{
    static const QStringList kValidTabs = {
        QStringLiteral("values"),
        QStringLiteral("lights"),
        QStringLiteral("midi"),
        QStringLiteral("parameters"),
        QStringLiteral("organize"),
        QStringLiteral("agents"),
        QStringLiteral("capture")
    };
    const QString normalized = tab.trimmed().toLower();
    if (!kValidTabs.contains(normalized) || normalized == activeTab_)
    {
        return;
    }
    activeTab_ = normalized;
    if (activeTab_ == QStringLiteral("parameters") && parameterListDirty_)
    {
        parameterListDirty_ = false;
        rebuildParameterList();
    }
    emit activeTabChanged();
}

void ConsoleAppController::selectControl(
    const QString& controlId,
    const QString& label,
    double value,
    const QString& meta)
{
    selectedControlId_ = controlId;
    selectedControlLabel_ = label;
    selectedControlValue_ = std::isfinite(value) ? value : 0.0;
    selectedControlMeta_ = meta;
    rebuildSelectedControlInfo();
    emit selectedControlChanged();
}

void ConsoleAppController::selectDefaultControlForActiveDevice()
{
    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        selectedControlId_ = QStringLiteral("fader.0");
        selectedControlLabel_ = QStringLiteral("电动推子 (14-bit)");
        selectedControlValue_ = faderPort_.state().faderPosition01;
        selectedControlMeta_ = QStringLiteral("FaderPort v2 · 100mm Motorized Fader (14-bit Pitch Bend)");
    }
    else if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
        selectedControlId_ = QStringLiteral("fader.0");
        selectedControlLabel_ = QStringLiteral("电动推子 (14-bit)");
        selectedControlValue_ = xTouchOne_.state().faderPosition01;
        selectedControlMeta_ = QStringLiteral("X-Touch One · 100mm Motorized Fader (MCU Pitch Bend)");
    }
    else if (activeDeviceId_ == QStringLiteral("xtouch-compact"))
    {
        selectedControlId_ = QStringLiteral("fader.0");
        selectedControlLabel_ = QStringLiteral("推子 1 (7-bit)");
        selectedControlValue_ = static_cast<double>(xTouchCompact_.state().faderValues[0]) / 127.0;
        selectedControlMeta_ = QStringLiteral("X-Touch Compact · Motorized Fader #1");
    }
    else if (activeDeviceId_ == QStringLiteral("command8"))
    {
        selectedControlId_ = QStringLiteral("fader.0");
        selectedControlLabel_ = QStringLiteral("推子 1 (10-bit)");
        selectedControlValue_ = command8_.state().faderPositions01[0];
        selectedControlMeta_ = QStringLiteral("Command|8 · 100mm Motorized Fader #1 (10-bit CC)");
    }
    else if (activeDeviceId_ == QStringLiteral("mirabox-m18"))
    {
        selectedControlId_ = QStringLiteral("lcd.1");
        selectedControlLabel_ = QStringLiteral("屏幕键 K1");
        selectedControlValue_ = mirabox_.state().pressed[0] ? 1.0 : 0.0;
        selectedControlMeta_ = QStringLiteral("Mirabox M18 · 64×64 LCD Key #1");
    }
    else
    {
        selectedControlId_ = QStringLiteral("topEncoder.0");
        selectedControlLabel_ = QStringLiteral("顶部旋钮 G1·E1");
        selectedControlValue_ = static_cast<double>(bcr2000_.state().visibleTopEncoderValue(1)) / 127.0;
        selectedControlMeta_ = QStringLiteral("BCR2000 · Top Push Encoder (Group 1)");
    }
    rebuildSelectedControlInfo();
    emit selectedControlChanged();
}

void ConsoleAppController::rebuildSelectedControlInfo()
{
    if (selectedControlId_.isEmpty())
    {
        selectDefaultControlForActiveDevice();
        return;
    }

    const QString modeTag = physicalSession()
        ? QStringLiteral("Hardware")
        : QStringLiteral("Mock");

    QString badge = QStringLiteral("CTRL");
    QString title = selectedControlLabel_.isEmpty() ? selectedControlId_ : selectedControlLabel_;
    QString protocolTag;
    QString kind = QStringLiteral("button");
    int faderIndex = -1;
    int encoderIndex = -1;
    double value01 = selectedControlValue_;
    int rawObserved = static_cast<int>(std::lround(std::clamp(value01, 0.0, 1.0) * 127.0));
    int rawMax = 127;
    double target01 = value01;
    int rawTarget = rawObserved;
    bool touched = false;
    bool touchKnown = (mode_ == QStringLiteral("mock"));
    bool pressed = false;
    bool ledOn = false;
    bool hasLed = false;
    bool hasRgb = false;
    QString rgbHex;
    QString txAddress = QStringLiteral("--");
    QString rxAddress = QStringLiteral("--");

    const QString cid = selectedControlId_;

    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        const auto& st = faderPort_.state();
        protocolTag = QStringLiteral("Native ch1 · %1").arg(modeTag);

        if (cid == QStringLiteral("fader.0") || cid == QStringLiteral("fader"))
        {
            badge = QStringLiteral("F");
            title = QStringLiteral("电动推子 (14-bit)");
            kind = QStringLiteral("fader");
            faderIndex = 0;
            value01 = st.faderPosition01;
            target01 = st.faderTarget01;
            rawMax = astro::devices::faderport::kFaderMax14Bit;
            rawObserved = static_cast<int>(std::lround(std::clamp(value01, 0.0, 1.0) * rawMax));
            rawTarget = static_cast<int>(std::lround(std::clamp(target01, 0.0, 1.0) * rawMax));
            touched = st.faderTouched;
            touchKnown = true;
            txAddress = QStringLiteral("Pitch Bend ch1 (0xE0) · 触摸 Note 0x68");
            rxAddress = QStringLiteral("Pitch Bend ch1 (0xE0, 仅本地)");
        }
        else if (cid == QStringLiteral("encoder.0") || cid == QStringLiteral("encoder"))
        {
            badge = QStringLiteral("ENC");
            title = QStringLiteral("声像 / 参数旋钮");
            kind = QStringLiteral("encoder");
            encoderIndex = 0;
            value01 = faderPortEncoder01_;
            target01 = value01;
            rawMax = 127;
            rawObserved = static_cast<int>(std::lround(std::clamp(value01, 0.0, 1.0) * 127.0));
            rawTarget = rawObserved;
            txAddress = QStringLiteral("CC ch1 0x10 / 0x3C · 按压 Note 0x20");
            rxAddress = QStringLiteral("无硬件灯环反馈");
        }
        else if (const auto btn = resolveFaderPortButton(cid))
        {
            const auto info = astro::devices::faderport::buttonInfo(*btn);
            badge = QStringLiteral("BTN");
            title = info ? QStringLiteral("按键 %1").arg(info->label) : cid;
            kind = QStringLiteral("button");
            pressed = st.buttonStates.value(*btn, false);
            ledOn = st.buttonLedStates.value(*btn, astro::devices::faderport::FaderPortLedState::Off)
                != astro::devices::faderport::FaderPortLedState::Off;
            hasLed = info ? info->hasLed : true;
            hasRgb = info ? info->hasRgbLed : false;
            if (hasRgb)
            {
                rgbHex = formatRgbHex(st.buttonRgbColors.value(*btn, {}), ledOn);
            }
            value01 = pressed ? 1.0 : 0.0;
            target01 = ledOn ? 1.0 : 0.0;
            rawObserved = pressed ? 127 : 0;
            rawTarget = ledOn ? 127 : 0;
            const int note = static_cast<int>(*btn);
            txAddress = QStringLiteral("Note ch1 0x%1 (%2)")
                            .arg(note, 2, 16, QLatin1Char('0'))
                            .arg(note)
                            .toUpper();
            if (info && info->hasLed)
            {
                rxAddress = info->hasRgbLed
                    ? QStringLiteral("Note 0x%1 (00/01/7F) · RGB 0x91–0x93").arg(note, 2, 16, QLatin1Char('0')).toUpper()
                    : QStringLiteral("Note ch1 0x%1 (00/01/7F)").arg(note, 2, 16, QLatin1Char('0')).toUpper();
            }
            else
            {
                rxAddress = QStringLiteral("无 LED 反馈");
            }
        }
    }
    else if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
        const auto& st = xTouchOne_.state();
        const auto pm = xTouchOne_.protocolMode();
        const bool isMidiMode = (pm == astro::devices::xtouch_one::XTouchOneProtocolMode::Midi
                                 || pm == astro::devices::xtouch_one::XTouchOneProtocolMode::MidiRel);
        const bool isCcMode = (pm == astro::devices::xtouch_one::XTouchOneProtocolMode::CChg
                               || pm == astro::devices::xtouch_one::XTouchOneProtocolMode::CChgRel);
        const bool isNativeMidi = isMidiMode || isCcMode;
        const QString protoLabel =
            (pm == astro::devices::xtouch_one::XTouchOneProtocolMode::Auto)
                ? QStringLiteral("MCU/MIDI")
                : astro::devices::xtouch_one::protocolModeToString(pm);
        protocolTag = QStringLiteral("%1 ch1 · %2").arg(protoLabel, modeTag);

        if (cid == QStringLiteral("fader.0") || cid == QStringLiteral("fader"))
        {
            badge = QStringLiteral("F");
            title = isNativeMidi ? QStringLiteral("电动推子 (7-bit)")
                                 : QStringLiteral("电动推子 (14-bit)");
            kind = QStringLiteral("fader");
            faderIndex = 0;
            value01 = st.faderPosition01;
            target01 = st.faderTarget01;
            rawMax = isNativeMidi ? 127 : astro::devices::xtouch_one::kFaderMax14Bit;
            rawObserved = static_cast<int>(std::lround(std::clamp(value01, 0.0, 1.0) * rawMax));
            rawTarget = static_cast<int>(std::lround(std::clamp(target01, 0.0, 1.0) * rawMax));
            touched = st.faderTouched;
            touchKnown = true;
            txAddress = isNativeMidi
                ? QStringLiteral("CC 70 (0–127) · 触摸 %1 110")
                      .arg(isCcMode ? QStringLiteral("CC") : QStringLiteral("Note"))
                : QStringLiteral("Pitch Bend ch1 (0xE0) · 触摸 Note 0x68");
            rxAddress = isNativeMidi
                ? QStringLiteral("CC 70 (0–127, 仅本地)")
                : QStringLiteral("Pitch Bend ch1 (0xE0, 仅本地)");
        }
        else if (cid == QStringLiteral("encoder.0") || cid == QStringLiteral("encoder"))
        {
            badge = QStringLiteral("ENC");
            title = QStringLiteral("V-Pot 通道旋钮");
            kind = QStringLiteral("encoder");
            encoderIndex = 0;
            rawMax = astro::devices::xtouch_one::kMaxEncoderRingPos;
            rawObserved = st.encoderRingPos;
            value01 = static_cast<double>(rawObserved) / static_cast<double>(rawMax);
            target01 = value01;
            rawTarget = rawObserved;
            txAddress = isNativeMidi
                ? QStringLiteral("CC 80 (%1) · 按压 %2 0")
                      .arg((pm == astro::devices::xtouch_one::XTouchOneProtocolMode::MidiRel
                            || pm == astro::devices::xtouch_one::XTouchOneProtocolMode::CChgRel)
                               ? QStringLiteral("相对 1/65")
                               : QStringLiteral("绝对 0–127"),
                           isCcMode ? QStringLiteral("CC") : QStringLiteral("Note"))
                : QStringLiteral("CC ch1 0x10 (CC 16) · 按压 Note 0x20");
            rxAddress = isNativeMidi
                ? QStringLiteral("CC 80 (11 段 LED 灯环)")
                : QStringLiteral("CC ch1 0x30 (CC 48, 11 段 LED 灯环)");
        }
        else if (cid == QStringLiteral("jog.0") || cid == QStringLiteral("jog"))
        {
            badge = QStringLiteral("JOG");
            title = QStringLiteral("Jog / 穿梭滚轮");
            kind = QStringLiteral("jog");
            value01 = xTouchOneJogAngle_ / 360.0;
            target01 = value01;
            rawMax = 360;
            rawObserved = static_cast<int>(std::lround(xTouchOneJogAngle_));
            rawTarget = rawObserved;
            txAddress = isNativeMidi
                ? QStringLiteral("CC 88 (相对增量 1 / 65)")
                : QStringLiteral("CC ch1 0x3C (CC 60 相对增量)");
            rxAddress = QStringLiteral("无硬件反馈");
        }
        else if (const auto btn = resolveXTouchOneButton(cid))
        {
            const auto info = astro::devices::xtouch_one::buttonInfo(*btn);
            badge = QStringLiteral("BTN");
            title = info ? QStringLiteral("按键 %1").arg(info->label) : cid;
            kind = QStringLiteral("button");
            pressed = st.buttonStates.value(*btn, false);
            ledOn = st.buttonLeds.value(*btn, astro::devices::xtouch_one::XTouchOneLedState::Off)
                != astro::devices::xtouch_one::XTouchOneLedState::Off;
            hasLed = info ? info->hasLed : true;
            value01 = pressed ? 1.0 : 0.0;
            target01 = ledOn ? 1.0 : 0.0;
            rawObserved = pressed ? 127 : 0;
            rawTarget = ledOn ? 127 : 0;
            if (isNativeMidi)
            {
                const auto midiAddr = astro::devices::xtouch_one::midiAddressForButton(*btn);
                const int addrVal = midiAddr.has_value() ? static_cast<int>(*midiAddr) : static_cast<int>(*btn);
                const QString kindWord = isCcMode ? QStringLiteral("CC") : QStringLiteral("Note");
                txAddress = QStringLiteral("%1 ch1 #%2").arg(kindWord).arg(addrVal);
                rxAddress = hasLed
                    ? QStringLiteral("%1 ch1 #%2 (0=灭 / 64=闪 / 127=亮)").arg(kindWord).arg(addrVal)
                    : QStringLiteral("无 LED 反馈");
            }
            else
            {
                const int note = static_cast<int>(*btn);
                txAddress = QStringLiteral("MCU Note ch1 0x%1 (%2)")
                                .arg(note, 2, 16, QLatin1Char('0'))
                                .arg(note)
                                .toUpper();
                rxAddress = hasLed
                    ? QStringLiteral("MCU Note ch1 0x%1 (00/01/7F)").arg(note, 2, 16, QLatin1Char('0')).toUpper()
                    : QStringLiteral("无 LED 反馈");
            }
        }
    }
    else if (activeDeviceId_ == QStringLiteral("xtouch-compact"))
    {
        const auto& st = xTouchCompact_.state();
        const QString rawLayerStr = astro::devices::xtouch_compact::layerToString(
            st.observedLayer != astro::devices::xtouch_compact::Layer::Unknown ? st.observedLayer : st.desiredLayer);
        const bool isLayerB = (rawLayerStr.compare(QStringLiteral("B"), Qt::CaseInsensitive) == 0
                               || rawLayerStr.compare(QStringLiteral("LayerB"), Qt::CaseInsensitive) == 0);
        const QString layerStr = isLayerB ? QStringLiteral("Layer B") : QStringLiteral("Layer A");
        protocolTag = QStringLiteral("Standard %1 · %2").arg(layerStr, modeTag);

        if (cid.startsWith(QStringLiteral("fader.")))
        {
            bool ok = false;
            const int idx = cid.mid(6).toInt(&ok);
            if (ok && idx >= 0 && idx < astro::devices::xtouch_compact::kFaderCount)
            {
                badge = QStringLiteral("F");
                title = (idx < 8)
                    ? QStringLiteral("推子 %1 (7-bit)").arg(idx + 1)
                    : QStringLiteral("主推子 MAIN (7-bit)");
                kind = QStringLiteral("fader");
                faderIndex = idx;
                rawMax = 127;
                rawObserved = st.faderValues[static_cast<std::size_t>(idx)];
                rawTarget = st.faderTargets[static_cast<std::size_t>(idx)];
                value01 = static_cast<double>(rawObserved) / 127.0;
                target01 = static_cast<double>(rawTarget) / 127.0;
                touched = st.faderTouched[static_cast<std::size_t>(idx)];
                touchKnown = true;
                const int txCc = (isLayerB ? astro::devices::xtouch_compact::kLayerBFaderCCBase
                                           : astro::devices::xtouch_compact::kLayerAFaderCCBase) + idx;
                const int touchCc = (isLayerB ? astro::devices::xtouch_compact::kLayerBFaderTouchCCBase
                                              : astro::devices::xtouch_compact::kLayerAFaderTouchCCBase) + idx;
                const int rxCc = astro::devices::xtouch_compact::kRxMotorFaderCCBase + idx;
                txAddress = QStringLiteral("CC %1 · 触摸 CC %2").arg(txCc).arg(touchCc);
                rxAddress = QStringLiteral("全局 RX CC %1 (仅本地)").arg(rxCc);
            }
        }
        else if (cid.startsWith(QStringLiteral("encoder.")))
        {
            bool ok = false;
            const int idx = cid.mid(8).toInt(&ok);
            if (ok && idx >= 0 && idx < astro::devices::xtouch_compact::kEncoderCount)
            {
                badge = QStringLiteral("ENC");
                title = QStringLiteral("旋钮 ENC %1").arg(idx + 1);
                kind = QStringLiteral("encoder");
                encoderIndex = idx;
                rawMax = 127;
                rawObserved = st.encoderValues[static_cast<std::size_t>(idx)];
                value01 = static_cast<double>(rawObserved) / 127.0;
                target01 = value01;
                rawTarget = rawObserved;
                const int txCc = (isLayerB ? astro::devices::xtouch_compact::kLayerBEncoderCCBase
                                           : astro::devices::xtouch_compact::kLayerAEncoderCCBase) + idx;
                const int rxStyle = astro::devices::xtouch_compact::kRxEncoderRingStyleCCBase + idx;
                const int rxVal = astro::devices::xtouch_compact::kRxEncoderRingValueCCBase + idx;
                txAddress = QStringLiteral("CC %1 (0–127)").arg(txCc);
                rxAddress = QStringLiteral("灯环样式 CC %1 · 数值 CC %2").arg(rxStyle).arg(rxVal);
            }
        }
        else if (const auto idx = resolveIndexedButton(cid, astro::devices::xtouch_compact::kButtonCount))
        {
            badge = QStringLiteral("BTN");
            title = QStringLiteral("按键 %1 (#%2)").arg(xTouchCompactButtonLabel(*idx)).arg(*idx + 1);
            kind = QStringLiteral("button");
            pressed = st.buttonPressed[static_cast<std::size_t>(*idx)];
            ledOn = (st.buttonLeds[static_cast<std::size_t>(*idx)] != astro::devices::xtouch_compact::ButtonLight::Off);
            hasLed = true;
            value01 = pressed ? 1.0 : 0.0;
            target01 = ledOn ? 1.0 : 0.0;
            rawObserved = pressed ? 127 : 0;
            rawTarget = ledOn ? 127 : 0;
            const int txNote = (isLayerB ? astro::devices::xtouch_compact::kLayerBButtonNoteBase
                                         : astro::devices::xtouch_compact::kLayerAButtonNoteBase) + *idx;
            const int rxNote = astro::devices::xtouch_compact::kRxButtonLedNoteBase + *idx;
            txAddress = QStringLiteral("Note %1 (Layer %2)").arg(txNote).arg(layerStr);
            rxAddress = QStringLiteral("全局 Note On %1 (0=灭 / 1=亮 / 2=闪)").arg(rxNote);
        }
    }
    else if (activeDeviceId_ == QStringLiteral("bcr2000"))
    {
        const auto& st = bcr2000_.state();
        const auto& hmap = bcr2000_.hardwareMap();
        protocolTag = QStringLiteral("BCR %1 · G%2 · %3")
                          .arg(physicalSession() ? QStringLiteral("P1") : QStringLiteral("CC ch1"))
                          .arg(st.activeGroup + 1)
                          .arg(modeTag);

        auto formatBcrAddr = [](const astro::devices::bcr2000::BCR2000HardwareMapEntry& e) {
            return QStringLiteral("ch%1 %2 %3")
                .arg(static_cast<int>(e.channel) + 1)
                .arg(e.isNote ? QStringLiteral("Note") : QStringLiteral("CC"))
                .arg(static_cast<int>(e.number));
        };

        if (cid.startsWith(QStringLiteral("topEncoder.")))
        {
            bool ok = false;
            const int idx = cid.mid(11).toInt(&ok);
            if (ok && idx >= 0 && idx < astro::devices::bcr2000::kTopEncoderPerGroupCount)
            {
                badge = QStringLiteral("ENC");
                title = QStringLiteral("顶部旋钮 G%1·E%2").arg(st.activeGroup + 1).arg(idx + 1);
                kind = QStringLiteral("encoder");
                encoderIndex = idx;
                rawMax = 127;
                rawObserved = st.visibleTopEncoderValue(idx + 1);
                value01 = static_cast<double>(rawObserved) / 127.0;
                target01 = value01;
                rawTarget = rawObserved;
                const auto encEntry = hmap.findByControl(
                    astro::devices::bcr2000::Section::PushEncoder, st.activeGroup + 1, idx + 1);
                const auto pushEntry = hmap.findByControl(
                    astro::devices::bcr2000::Section::PushEncoderButton, st.activeGroup + 1, idx + 1);
                if (encEntry.has_value())
                {
                    txAddress = pushEntry.has_value()
                        ? QStringLiteral("%1 (0–127) · 按压 %2")
                              .arg(formatBcrAddr(*encEntry), formatBcrAddr(*pushEntry))
                        : QStringLiteral("%1 (0–127)").arg(formatBcrAddr(*encEntry));
                    rxAddress = QStringLiteral("%1 (15 段 LED 灯环反馈)").arg(formatBcrAddr(*encEntry));
                }
                else
                {
                    const int cc = astro::devices::bcr2000::kTopEncoderCCBase
                        + st.activeGroup * astro::devices::bcr2000::kTopEncoderPerGroupCount + idx;
                    txAddress = QStringLiteral("CC %1 (0–127)").arg(cc);
                    rxAddress = QStringLiteral("CC %1 (15 段 LED 灯环反馈)").arg(cc);
                }
            }
        }
        else if (cid.startsWith(QStringLiteral("lowerEncoder.")))
        {
            bool ok = false;
            const int idx = cid.mid(13).toInt(&ok);
            if (ok && idx >= 0 && idx < astro::devices::bcr2000::kLowerEncoderCount)
            {
                badge = QStringLiteral("ENC");
                title = QStringLiteral("下排旋钮 R%1·E%2").arg(idx / 8 + 1).arg(idx % 8 + 1);
                kind = QStringLiteral("encoder");
                encoderIndex = astro::devices::bcr2000::kTopEncoderPerGroupCount + idx;
                rawMax = 127;
                rawObserved = st.lowerEncoderValues[static_cast<std::size_t>(idx)];
                value01 = static_cast<double>(rawObserved) / 127.0;
                target01 = value01;
                rawTarget = rawObserved;
                const auto encEntry = hmap.findByControl(
                    astro::devices::bcr2000::Section::Encoder, (idx / 8) + 1, (idx % 8) + 1);
                if (encEntry.has_value())
                {
                    txAddress = QStringLiteral("%1 (0–127)").arg(formatBcrAddr(*encEntry));
                    rxAddress = QStringLiteral("%1 (15 段 LED 灯环反馈)").arg(formatBcrAddr(*encEntry));
                }
                else
                {
                    const int cc = astro::devices::bcr2000::kLowerEncoderCCBase + idx;
                    txAddress = QStringLiteral("CC %1 (0–127)").arg(cc);
                    rxAddress = QStringLiteral("CC %1 (15 段 LED 灯环反馈)").arg(cc);
                }
            }
        }
        else if (const auto idx = resolveIndexedButton(cid, astro::devices::bcr2000::kButtonCount))
        {
            badge = QStringLiteral("BTN");
            const QString lbl = (*idx < 16)
                ? QStringLiteral("B%1").arg(*idx + 1)
                : QStringLiteral("U%1").arg(*idx - 15);
            title = QStringLiteral("按键 %1").arg(lbl);
            kind = QStringLiteral("button");
            pressed = st.buttonStates[static_cast<std::size_t>(*idx)];
            ledOn = astro::devices::bcr2000::isButtonLedLit(st.buttonLeds[static_cast<std::size_t>(*idx)]);
            hasLed = true;
            value01 = pressed ? 1.0 : 0.0;
            target01 = ledOn ? 1.0 : 0.0;
            rawObserved = pressed ? 127 : 0;
            rawTarget = ledOn ? 127 : 0;
            const auto btnEntry = (*idx < 16)
                ? hmap.findByControl(astro::devices::bcr2000::Section::Button, (*idx / 8) + 1, (*idx % 8) + 1)
                : hmap.findByControl(astro::devices::bcr2000::Section::UserButton, 1, (*idx - 16) + 1);
            if (btnEntry.has_value())
            {
                txAddress = QStringLiteral("%1 (0 / 127)").arg(formatBcrAddr(*btnEntry));
                rxAddress = QStringLiteral("%1 (>=64 点亮 / <64 熄灭)").arg(formatBcrAddr(*btnEntry));
            }
            else
            {
                const int cc = (*idx < 16)
                    ? (astro::devices::bcr2000::kTopButtonCCBase + *idx)
                    : (astro::devices::bcr2000::kFunctionButtonCCBase + (*idx - 16));
                txAddress = QStringLiteral("CC %1 (0 / 127)").arg(cc);
                rxAddress = QStringLiteral("CC %1 (>=64 点亮 / <64 熄灭)").arg(cc);
            }
        }
    }
    else if (activeDeviceId_ == QStringLiteral("command8"))
    {
        using namespace astro::devices::command8;
        const auto& st = command8_.state();
        protocolTag = QStringLiteral("Native Port 1 · %1").arg(modeTag);

        if (cid.startsWith(QStringLiteral("fader.")))
        {
            bool ok = false;
            const int idx = cid.mid(6).toInt(&ok);
            if (ok && idx >= 0 && idx < kStripCount)
            {
                badge = QStringLiteral("F%1").arg(idx + 1);
                title = QStringLiteral("推子 CH %1 (10-bit)").arg(idx + 1);
                kind = QStringLiteral("fader");
                faderIndex = idx;
                rawMax = kFaderMax10Bit;
                value01 = st.faderPositions01[static_cast<std::size_t>(idx)];
                target01 = st.faderTargets01[static_cast<std::size_t>(idx)];
                rawObserved = static_cast<int>(std::lround(std::clamp(value01, 0.0, 1.0) * rawMax));
                rawTarget = static_cast<int>(std::lround(std::clamp(target01, 0.0, 1.0) * rawMax));
                touched = st.faderTouched[static_cast<std::size_t>(idx)];
                touchKnown = true;
                txAddress = QStringLiteral("CC ch1 0x%1+8k (10-bit) · 触摸 Note 0x05 (0x4%2/0x0%2)")
                                .arg(idx, 2, 16, QLatin1Char('0'))
                                .arg(idx)
                                .toUpper();
                rxAddress = QStringLiteral("CC ch1 0x%1+8k (10-bit, 仅本地)")
                                .arg(idx, 2, 16, QLatin1Char('0'))
                                .toUpper();
            }
        }
        else if (cid.startsWith(QStringLiteral("encoder.")))
        {
            bool ok = false;
            const int idx = cid.mid(8).toInt(&ok);
            if (ok && idx >= 0 && idx < kStripCount)
            {
                badge = QStringLiteral("E%1").arg(idx + 1);
                title = QStringLiteral("通道旋钮 CH %1").arg(idx + 1);
                kind = QStringLiteral("encoder");
                encoderIndex = idx;
                rawMax = 127;
                value01 = st.encoderValues01[static_cast<std::size_t>(idx)];
                target01 = value01;
                rawObserved = static_cast<int>(std::lround(std::clamp(value01, 0.0, 1.0) * 127.0));
                rawTarget = rawObserved;
                txAddress = QStringLiteral("CC ch1 0x%1 (相对 0x41=+1 / 0x3F=-1)")
                                .arg(static_cast<int>(kCcEncoderBase) + idx, 2, 16, QLatin1Char('0'))
                                .toUpper();
                rxAddress = QStringLiteral("SysEx F0 13 01 00 aa ll F7 (11 段 LED 灯环)");
            }
        }
        else if (const auto info = buttonInfoById(cid))
        {
            badge = QStringLiteral("BTN");
            title = QStringLiteral("按键 %1").arg(info->label);
            kind = QStringLiteral("button");
            pressed = st.buttonStates.value(info->id, false);
            ledOn = st.buttonLedStates.value(info->id, false);
            hasLed = info->hasLed;
            value01 = pressed ? 1.0 : 0.0;
            target01 = ledOn ? 1.0 : 0.0;
            rawObserved = pressed ? 127 : 0;
            rawTarget = ledOn ? 127 : 0;
            txAddress = QStringLiteral("Note 0x%1 vel 0x%2/0x%3")
                            .arg(info->note, 2, 16, QLatin1Char('0'))
                            .arg(static_cast<int>(kVelocityActiveBit | info->subId), 2, 16, QLatin1Char('0'))
                            .arg(info->subId, 2, 16, QLatin1Char('0'))
                            .toUpper();
            rxAddress = info->hasLed ? txAddress : QStringLiteral("无 LED 反馈");
        }
    }

    if (activeDeviceId_ == QStringLiteral("mirabox-m18"))
    {
        using namespace astro::devices::mirabox_m18;
        protocolTag = QStringLiteral("USB HID 0xFFA0 · %1").arg(modeTag);
        if (cid == QStringLiteral("display.brightness"))
        {
            const int pct = mirabox_.state().brightness;
            badge = QStringLiteral("LCD");
            title = QStringLiteral("全局屏幕亮度");
            kind = QStringLiteral("button");
            value01 = static_cast<double>(pct) / 100.0;
            target01 = value01;
            rawObserved = pct;
            rawTarget = pct;
            rawMax = 100;
            txAddress = QStringLiteral("仅输出（无硬件回传）");
            rxAddress = QStringLiteral("OUT CRT LIG (0..100%)");
        }
        else if (const auto info = keyInfoById(cid))
        {
            const auto& st = mirabox_.state();
            badge = info->hasDisplay ? QStringLiteral("LCD") : QStringLiteral("BTN");
            title = info->hasDisplay
                ? QStringLiteral("屏幕键 %1").arg(info->label)
                : QStringLiteral("底部按键 %1").arg(info->label);
            kind = QStringLiteral("button");
            pressed = st.pressed[static_cast<std::size_t>(info->index)];
            touchKnown = true;
            value01 = pressed ? 1.0 : 0.0;
            target01 = value01;
            rawObserved = pressed ? 1 : 0;
            rawTarget = rawObserved;
            rawMax = 1;
            txAddress = QStringLiteral("IN ACK · byte9 = 0x%1 · byte10 = 1/0")
                            .arg(info->inputCode, 2, 16, QLatin1Char('0'))
                            .toUpper();
            if (const auto slot = imageSlotForKey(info->index))
            {
                rxAddress = QStringLiteral("OUT CRT BAT slot %1 (%2×%2 JPEG) + STP")
                                .arg(*slot)
                                .arg(kKeyImageSize);
                // Key faces are edited in the panel's face editor, not via LED/RGB toggles.
            }
            else
            {
                rxAddress = QStringLiteral("无显示反馈");
            }
        }
    }

    selectedControlValue_ = value01;
    selectedControlInfo_ = QVariantMap{
        {QStringLiteral("id"), cid},
        {QStringLiteral("badge"), badge},
        {QStringLiteral("title"), title},
        {QStringLiteral("protocolTag"), protocolTag},
        {QStringLiteral("kind"), kind},
        {QStringLiteral("faderIndex"), faderIndex},
        {QStringLiteral("encoderIndex"), encoderIndex},
        {QStringLiteral("value01"), value01},
        {QStringLiteral("rawObserved"), rawObserved},
        {QStringLiteral("rawMax"), rawMax},
        {QStringLiteral("target01"), target01},
        {QStringLiteral("rawTarget"), rawTarget},
        {QStringLiteral("touched"), touched},
        {QStringLiteral("touchKnown"), touchKnown},
        {QStringLiteral("pressed"), pressed},
        {QStringLiteral("ledOn"), ledOn},
        {QStringLiteral("hasLed"), hasLed},
        {QStringLiteral("hasRgb"), hasRgb},
        {QStringLiteral("rgbHex"), rgbHex},
        {QStringLiteral("txAddress"), txAddress},
        {QStringLiteral("rxAddress"), rxAddress}
    };
}

void ConsoleAppController::pressButton(const QString& buttonId, bool pressed)
{
    if (mode_ == QStringLiteral("mock") && !connected())
    {
        return;
    }
    // Hardware mode strictly forbids fabricating simulated input events ("模拟不冒充实体").
    // Clicking a button on screen still selects it in the Inspector via FaderPortPanel/emitSelect.
    if (mode_ == QStringLiteral("hardware"))
    {
        return;
    }

    const qint64 ts = nowMs();

    if (activeDeviceId_ == QStringLiteral("mirabox-m18"))
    {
        const auto info = astro::devices::mirabox_m18::keyInfoById(buttonId);
        if (!info.has_value())
        {
            return;
        }
        const QByteArray tx = mirabox_.pressKey(info->index, pressed, ts);
        updateWorkspaceValue(info->id, pressed ? 1.0 : 0.0);
        appendMidiLog(
            QStringLiteral("in"),
            tx.left(11),
            QStringLiteral("M18 %1 %2 (HID ACK 512 B)")
                .arg(info->label, pressed ? QStringLiteral("DOWN") : QStringLiteral("UP")));
        selectControl(
            info->id,
            info->label,
            pressed ? 1.0 : 0.0,
            QStringLiteral("Mirabox M18 · HID code 0x%1").arg(info->inputCode, 2, 16, QLatin1Char('0')).toUpper());
        rebuildMiraboxState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        const auto btn = resolveFaderPortButton(buttonId);
        if (!btn.has_value())
        {
            return;
        }
        const QByteArray tx = faderPort_.pressButton(*btn, pressed, ts);
        const auto info = astro::devices::faderport::buttonInfo(*btn);
        const QString label = info ? info->label : buttonId;
        const QString cid = astro::devices::faderport::buttonControlId(*btn);
        updateWorkspaceValue(cid, pressed ? 1.0 : 0.0);
        publishMockInput(tx,
            QStringLiteral("FP2 Button %1 %2").arg(label, pressed ? QStringLiteral("DOWN") : QStringLiteral("UP")));
        selectControl(
            cid,
            label,
            pressed ? 1.0 : 0.0,
            QStringLiteral("FaderPort v2 · Note 0x%1%2")
                .arg(static_cast<int>(*btn), 2, 16, QLatin1Char('0'))
                .arg(info && info->hasRgbLed ? QStringLiteral(" · RGB LED") : QString()));
        rebuildFaderPortState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
        const auto btn = resolveXTouchOneButton(buttonId);
        if (!btn.has_value())
        {
            return;
        }
        const QByteArray tx = xTouchOne_.pressButton(*btn, pressed, ts);
        const auto info = astro::devices::xtouch_one::buttonInfo(*btn);
        const QString label = info ? info->label : buttonId;
        const QString cid = astro::devices::xtouch_one::buttonControlId(*btn);
        updateWorkspaceValue(cid, pressed ? 1.0 : 0.0);
        publishMockInput(tx,
            QStringLiteral("XTO Button %1 %2").arg(label, pressed ? QStringLiteral("DOWN") : QStringLiteral("UP")));
        selectControl(
            cid,
            label,
            pressed ? 1.0 : 0.0,
            QStringLiteral("X-Touch One · MCU Note 0x%1").arg(static_cast<int>(*btn), 2, 16, QLatin1Char('0')));
        rebuildXTouchOneState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("xtouch-compact"))
    {
        const auto idx = resolveIndexedButton(buttonId, astro::devices::xtouch_compact::kButtonCount);
        if (!idx.has_value())
        {
            return;
        }
        const int oneBased = *idx + 1;
        const QByteArray tx = xTouchCompact_.simulateButtonPress(oneBased, pressed);
        const QString label = xTouchCompactButtonLabel(*idx);
        const QString cid = QStringLiteral("button.%1").arg(*idx);
        updateWorkspaceValue(cid, pressed ? 1.0 : 0.0);
        publishMockInput(tx,
            QStringLiteral("XTC Button %1 (#%2) %3")
                .arg(label)
                .arg(oneBased)
                .arg(pressed ? QStringLiteral("DOWN") : QStringLiteral("UP")));
        selectControl(
            cid,
            label,
            pressed ? 1.0 : 0.0,
            QStringLiteral("X-Touch Compact · Button %1 · Layer %2")
                .arg(oneBased)
                .arg(astro::devices::xtouch_compact::layerToString(xTouchCompact_.state().observedLayer)));
        rebuildXTouchCompactState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("bcr2000"))
    {
        const auto idx = resolveIndexedButton(buttonId, astro::devices::bcr2000::kButtonCount);
        if (!idx.has_value())
        {
            return;
        }
        const int oneBased = *idx + 1;
        const QByteArray tx = bcr2000_.simulateButtonPress(oneBased, pressed);
        const QString label = (*idx < 16)
            ? QStringLiteral("B%1").arg(oneBased)
            : QStringLiteral("U%1").arg(*idx - 15);
        const QString cid = QStringLiteral("button.%1").arg(*idx);
        updateWorkspaceValue(cid, pressed ? 1.0 : 0.0);
        publishMockInput(tx,
            QStringLiteral("BCR Button %1 %2").arg(label, pressed ? QStringLiteral("DOWN") : QStringLiteral("UP")));
        selectControl(
            cid,
            label,
            pressed ? 1.0 : 0.0,
            QStringLiteral("BCR2000 · %1").arg(*idx < 16 ? QStringLiteral("Top Button") : QStringLiteral("User Button")));
        rebuildBcr2000State();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("command8"))
    {
        const auto info = astro::devices::command8::buttonInfoById(buttonId);
        if (!info.has_value())
        {
            return;
        }
        const QByteArray tx = command8_.pressButton(info->id, pressed, ts);
        updateWorkspaceValue(info->id, pressed ? 1.0 : 0.0);
        publishMockInput(tx,
            QStringLiteral("C8 Button %1 %2").arg(info->label, pressed ? QStringLiteral("DOWN") : QStringLiteral("UP")));
        selectControl(
            info->id,
            info->label,
            pressed ? 1.0 : 0.0,
            QStringLiteral("Command|8 · Note 0x%1 col %2")
                .arg(info->note, 2, 16, QLatin1Char('0'))
                .arg(info->subId)
                .toUpper());
        rebuildCommand8State();
    }
}

void ConsoleAppController::toggleButtonLed(const QString& buttonId)
{
    if (mode_ == QStringLiteral("mock") && !connected())
    {
        return;
    }
    if (!canSendOutput())
    {
        appendMidiLog(
            QStringLiteral("out"),
            {},
            QStringLiteral("Blocked LED toggle for '%1' (output unavailable)").arg(buttonId));
        return;
    }

    const qint64 ts = nowMs();

    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        const auto btn = resolveFaderPortButton(buttonId);
        if (!btn.has_value())
        {
            return;
        }
        const auto currentLed = faderPort_.state().buttonLedStates.value(
            *btn, astro::devices::faderport::FaderPortLedState::Off);
        const bool nextOn = (currentLed == astro::devices::faderport::FaderPortLedState::Off);
        const auto info = astro::devices::faderport::buttonInfo(*btn);
        const QString label = info ? info->label : buttonId;

        if (nextOn && info && info->hasRgbLed)
        {
            const auto rgb = faderPort_.state().buttonRgbColors.value(
                *btn, astro::devices::faderport::FaderPortRgbColor{28, 95, 127});
            const auto rgbCmd = astro::devices::faderport::FaderPortFeedbackCommand::makeButtonRgb(
                *btn, rgb.r, rgb.g, rgb.b);
            const auto rgbRes = faderPort_.applyFeedback(rgbCmd, /*isRemote=*/false, ts);
            for (const QByteArray& msg : rgbRes.messages)
            {
                (void)sendHardwareBytesIfAllowed(
                    msg,
                    QStringLiteral("FP2 RGB %1 (%2,%3,%4)").arg(label).arg(rgb.r).arg(rgb.g).arg(rgb.b));
            }
        }

        const auto cmd = astro::devices::faderport::FaderPortFeedbackCommand::makeButtonLed(*btn, nextOn);
        const auto res = faderPort_.applyFeedback(cmd, /*isRemote=*/false, ts);

        for (const QByteArray& msg : res.messages)
        {
            (void)sendHardwareBytesIfAllowed(
                msg,
                QStringLiteral("FP2 LED %1 -> %2").arg(label, nextOn ? QStringLiteral("ON") : QStringLiteral("OFF")));
        }
        rebuildFaderPortState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
        const auto btn = resolveXTouchOneButton(buttonId);
        if (!btn.has_value())
        {
            return;
        }
        const auto currentLed = xTouchOne_.state().buttonLeds.value(
            *btn, astro::devices::xtouch_one::XTouchOneLedState::Off);
        const bool nextOn = (currentLed == astro::devices::xtouch_one::XTouchOneLedState::Off);
        const auto cmd = astro::devices::xtouch_one::XTouchOneFeedbackCommand::makeButtonLed(*btn, nextOn);
        const auto res = xTouchOne_.applyFeedback(cmd, /*isRemote=*/false, ts);
        const auto info = astro::devices::xtouch_one::buttonInfo(*btn);
        const QString label = info ? info->label : buttonId;

        const auto protoMode = xTouchOne_.protocolMode();
        const bool useMidi = (protoMode == astro::devices::xtouch_one::XTouchOneProtocolMode::Midi
                              || protoMode == astro::devices::xtouch_one::XTouchOneProtocolMode::MidiRel);
        const bool useCc = (protoMode == astro::devices::xtouch_one::XTouchOneProtocolMode::CChg
                            || protoMode == astro::devices::xtouch_one::XTouchOneProtocolMode::CChgRel);
        if (useMidi || useCc)
        {
            const QByteArray wire = astro::devices::xtouch_one::encodeLedMidi(
                *btn,
                nextOn ? astro::devices::xtouch_one::XTouchOneLedState::On
                       : astro::devices::xtouch_one::XTouchOneLedState::Off,
                useCc);
            if (!wire.isEmpty())
            {
                (void)sendHardwareBytesIfAllowed(
                    wire,
                    QStringLiteral("XTO LED %1 -> %2").arg(label, nextOn ? QStringLiteral("ON") : QStringLiteral("OFF")));
            }
        }
        else
        {
            for (const QByteArray& msg : res.messages)
            {
                (void)sendHardwareBytesIfAllowed(
                    msg,
                    QStringLiteral("XTO LED %1 -> %2").arg(label, nextOn ? QStringLiteral("ON") : QStringLiteral("OFF")));
            }
        }
        rebuildXTouchOneState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("xtouch-compact"))
    {
        const auto idx = resolveIndexedButton(buttonId, astro::devices::xtouch_compact::kButtonCount);
        if (!idx.has_value())
        {
            return;
        }
        const auto cur = xTouchCompact_.state().buttonLeds[static_cast<std::size_t>(*idx)];
        const auto next = (cur == astro::devices::xtouch_compact::ButtonLight::Off)
            ? astro::devices::xtouch_compact::ButtonLight::On
            : astro::devices::xtouch_compact::ButtonLight::Off;
        const QByteArray msg = xTouchCompact_.setButtonLed(*idx + 1, next, /*isRemote=*/false);
        if (!msg.isEmpty())
        {
            (void)sendHardwareBytesIfAllowed(
                msg,
                QStringLiteral("XTC LED %1 -> %2")
                    .arg(xTouchCompactButtonLabel(*idx),
                         next == astro::devices::xtouch_compact::ButtonLight::On
                             ? QStringLiteral("ON")
                             : QStringLiteral("OFF")));
        }
        rebuildXTouchCompactState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("bcr2000"))
    {
        const auto idx = resolveIndexedButton(buttonId, astro::devices::bcr2000::kButtonCount);
        if (!idx.has_value())
        {
            return;
        }
        const uint8_t cur = bcr2000_.state().buttonLeds[static_cast<std::size_t>(*idx)];
        const bool nextLit = !astro::devices::bcr2000::isButtonLedLit(cur);
        const uint8_t nextVal = nextLit ? 127U : 0U;
        (void)bcr2000_.enqueueButtonLedFeedback(
            *idx + 1,
            nextVal,
            physicalSession()
                ? astro::kit::DeviceSource::Hardware
                : astro::kit::DeviceSource::Simulation);
        const QVector<QByteArray> msgs = bcr2000_.flushFeedback(ts);
        for (const QByteArray& msg : msgs)
        {
            (void)sendHardwareBytesIfAllowed(
                msg,
                QStringLiteral("BCR LED #%1 -> %2")
                    .arg(*idx + 1)
                    .arg(nextLit ? QStringLiteral("ON") : QStringLiteral("OFF")));
        }
        rebuildBcr2000State();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("command8"))
    {
        const auto info = astro::devices::command8::buttonInfoById(buttonId);
        if (!info.has_value() || !info->hasLed)
        {
            return;
        }
        const bool nextOn = !command8_.state().buttonLedStates.value(info->id, false);
        const auto cmd = astro::devices::command8::Command8FeedbackCommand::makeButtonLed(info->id, nextOn);
        const auto res = command8_.applyFeedback(cmd, /*isRemote=*/false, ts);
        for (const QByteArray& msg : res.messages)
        {
            (void)sendHardwareBytesIfAllowed(
                msg,
                QStringLiteral("C8 LED %1 -> %2").arg(info->label, nextOn ? QStringLiteral("ON") : QStringLiteral("OFF")));
        }
        rebuildCommand8State();
    }

    if (activeDeviceId_ == QStringLiteral("mirabox-m18"))
    {
        using namespace astro::devices::mirabox_m18;
        const auto info = keyInfoById(buttonId);
        if (!info.has_value() || !info->hasDisplay)
        {
            return;
        }
        const bool nextOn = mirabox_.toggleKey(info->index);
        const auto& face = mirabox_.state().faces[static_cast<std::size_t>(info->index)];
        const QByteArray& jpeg = miraboxKeyImage(info->index).jpeg;
        if (!jpeg.isEmpty())
        {
            QString err;
            if (ensureMiraboxHardwareInitialized(&err))
            {
                (void)writeMiraboxReports(
                    mirabox_.setKeyFace(info->index, face, jpeg),
                    QStringLiteral("M18 %1 -> %2").arg(info->label, nextOn ? QStringLiteral("ON") : QStringLiteral("OFF")),
                    &err);
            }
        }
        rebuildMiraboxState();
    }
}

void ConsoleAppController::setFaderPortButtonRgb(const QString& buttonId, int r, int g, int b)
{
    if (mode_ == QStringLiteral("mock") && !connected())
    {
        return;
    }
    if (activeDeviceId_ != QStringLiteral("faderport"))
    {
        return;
    }
    if (!canSendOutput())
    {
        appendMidiLog(
            QStringLiteral("out"),
            {},
            QStringLiteral("Blocked RGB update for '%1' (output unavailable)").arg(buttonId));
        return;
    }

    const auto btn = resolveFaderPortButton(buttonId);
    if (!btn.has_value())
    {
        return;
    }
    const auto info = astro::devices::faderport::buttonInfo(*btn);
    if (!info.has_value() || !info->hasRgbLed)
    {
        return;
    }

    const qint64 ts = nowMs();
    const auto cr = static_cast<uint8_t>(std::clamp(r, 0, 127));
    const auto cg = static_cast<uint8_t>(std::clamp(g, 0, 127));
    const auto cb = static_cast<uint8_t>(std::clamp(b, 0, 127));

    const auto rgbCmd = astro::devices::faderport::FaderPortFeedbackCommand::makeButtonRgb(*btn, cr, cg, cb);
    const auto rgbRes = faderPort_.applyFeedback(rgbCmd, /*isRemote=*/false, ts);
    for (const QByteArray& msg : rgbRes.messages)
    {
        (void)sendHardwareBytesIfAllowed(
            msg,
            QStringLiteral("FP2 RGB %1 (%2,%3,%4)").arg(info->label).arg(cr).arg(cg).arg(cb));
    }

    // Ensure the RGB button backlight is turned ON so the color change is immediately visible on hardware.
    if (faderPort_.state().buttonLedStates.value(*btn, astro::devices::faderport::FaderPortLedState::Off)
        == astro::devices::faderport::FaderPortLedState::Off)
    {
        const auto ledCmd = astro::devices::faderport::FaderPortFeedbackCommand::makeButtonLed(*btn, true);
        const auto ledRes = faderPort_.applyFeedback(ledCmd, /*isRemote=*/false, ts);
        for (const QByteArray& msg : ledRes.messages)
        {
            (void)sendHardwareBytesIfAllowed(
                msg,
                QStringLiteral("FP2 LED %1 -> ON").arg(info->label));
        }
    }

    rebuildFaderPortState();
}

void ConsoleAppController::setFader(int index, double value01)
{
    if (mode_ == QStringLiteral("mock") && !connected())
    {
        return;
    }
    if (mode_ == QStringLiteral("hardware"))
    {
        return;
    }
    if (!std::isfinite(value01))
    {
        return;
    }
    const double clamped = std::clamp(value01, 0.0, 1.0);
    const qint64 ts = nowMs();

    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        const QByteArray tx = faderPort_.moveFader(clamped, ts);
        updateWorkspaceValue(QStringLiteral("fader.0"), clamped);
        publishMockInput(tx,
            QStringLiteral("FP2 Fader %1%").arg(qRound(clamped * 100.0)));
        selectControl(
            QStringLiteral("fader.0"),
            QStringLiteral("Main Fader"),
            clamped,
            QStringLiteral("FaderPort v2 · 100mm Motorized Fader (14-bit Pitch Bend)"));
        rebuildFaderPortState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
        const QByteArray tx = xTouchOne_.moveFader(clamped, ts);
        updateWorkspaceValue(QStringLiteral("fader.0"), clamped);
        publishMockInput(tx,
            QStringLiteral("XTO Fader %1%").arg(qRound(clamped * 100.0)));
        selectControl(
            QStringLiteral("fader.0"),
            QStringLiteral("Channel Fader"),
            clamped,
            QStringLiteral("X-Touch One · 100mm Motorized Fader (MCU Pitch Bend)"));
        rebuildXTouchOneState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("xtouch-compact"))
    {
        if (index < 0 || index >= astro::devices::xtouch_compact::kFaderCount)
        {
            return;
        }
        const auto val7 = static_cast<uint8_t>(std::clamp(static_cast<int>(std::lround(clamped * 127.0)), 0, 127));
        const QByteArray tx = xTouchCompact_.simulateFaderMove(index + 1, val7);
        const QString cid = QStringLiteral("fader.%1").arg(index);
        const QString label = (index < 8) ? QStringLiteral("CH %1").arg(index + 1) : QStringLiteral("MAIN");
        updateWorkspaceValue(cid, clamped);
        publishMockInput(tx,
            QStringLiteral("XTC Fader %1 -> %2").arg(label).arg(val7));
        selectControl(
            cid,
            label,
            clamped,
            QStringLiteral("X-Touch Compact · Motorized Fader #%1 · Layer %2")
                .arg(index + 1)
                .arg(astro::devices::xtouch_compact::layerToString(xTouchCompact_.state().observedLayer)));
        rebuildXTouchCompactState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("command8"))
    {
        if (index < 0 || index >= astro::devices::command8::kStripCount)
        {
            return;
        }
        const QByteArray tx = command8_.moveFader(index, clamped, ts);
        const QString cid = QStringLiteral("fader.%1").arg(index);
        const QString label = QStringLiteral("CH %1").arg(index + 1);
        updateWorkspaceValue(cid, clamped);
        updateWorkspaceValue(astro::devices::command8::faderControlId(index), clamped, false);
        publishMockInput(tx,
            QStringLiteral("C8 Fader %1 -> %2%")
                .arg(index + 1)
                .arg(qRound(clamped * 100.0)));
        selectControl(
            cid,
            label,
            clamped,
            QStringLiteral("Command|8 · 100mm Motorized Fader #%1 (10-bit CC)").arg(index + 1));
        rebuildCommand8State();
    }
}

void ConsoleAppController::setFaderTouch(int index, bool touched)
{
    if (mode_ == QStringLiteral("mock") && !connected())
    {
        return;
    }
    if (mode_ == QStringLiteral("hardware"))
    {
        return;
    }
    const qint64 ts = nowMs();

    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        const QByteArray tx = faderPort_.touchFader(touched, ts);
        publishMockInput(tx,
            QStringLiteral("FP2 Fader Touch %1").arg(touched ? QStringLiteral("ENGAGED") : QStringLiteral("RELEASED")));
        rebuildFaderPortState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
        const QByteArray tx = xTouchOne_.touchFader(touched, ts);
        publishMockInput(tx,
            QStringLiteral("XTO Fader Touch %1").arg(touched ? QStringLiteral("ENGAGED") : QStringLiteral("RELEASED")));
        rebuildXTouchOneState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("xtouch-compact"))
    {
        if (index < 0 || index >= astro::devices::xtouch_compact::kFaderCount)
        {
            return;
        }
        const QByteArray tx = xTouchCompact_.simulateFaderTouch(index + 1, touched);
        publishMockInput(tx,
            QStringLiteral("XTC Fader %1 Touch %2")
                .arg(index + 1)
                .arg(touched ? QStringLiteral("ENGAGED") : QStringLiteral("RELEASED")));
        rebuildXTouchCompactState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("command8"))
    {
        if (index < 0 || index >= astro::devices::command8::kStripCount)
        {
            return;
        }
        const QByteArray tx = command8_.touchFader(index, touched, ts);
        publishMockInput(tx,
            QStringLiteral("C8 Fader %1 Touch %2")
                .arg(index + 1)
                .arg(touched ? QStringLiteral("ENGAGED") : QStringLiteral("RELEASED")));
        rebuildCommand8State();
    }
}

void ConsoleAppController::recallMotor(int index, double target01)
{
    if (mode_ == QStringLiteral("mock") && !connected())
    {
        return;
    }
    if (!std::isfinite(target01))
    {
        return;
    }
    const double clamped = std::clamp(target01, 0.0, 1.0);

    if (!canSendOutput())
    {
        appendMidiLog(
            QStringLiteral("out"),
            {},
            QStringLiteral("Blocked motor recall fader %1 -> %2% (output unavailable)")
                .arg(index)
                .arg(qRound(clamped * 100.0)));
        return;
    }

    const qint64 ts = nowMs();

    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        const auto res = faderPort_.requestLocalRecall(clamped, ts);
        if (res.allowed())
        {
            (void)sendHardwareBytesIfAllowed(
                res.midiBytes,
                QStringLiteral("FP2 Motor Recall -> %1%").arg(qRound(clamped * 100.0)));
        }
        else
        {
            appendMidiLog(
                QStringLiteral("out"),
                {},
                QStringLiteral("FP2 Motor Recall gated: %1").arg(res.reason));
        }
        rebuildFaderPortState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
        const auto res = xTouchOne_.requestLocalRecall(clamped, ts);
        if (res.allowed())
        {
            const auto protoMode = xTouchOne_.protocolMode();
            const bool isMidiMode = (protoMode == astro::devices::xtouch_one::XTouchOneProtocolMode::Midi
                                     || protoMode == astro::devices::xtouch_one::XTouchOneProtocolMode::MidiRel
                                     || protoMode == astro::devices::xtouch_one::XTouchOneProtocolMode::CChg
                                     || protoMode == astro::devices::xtouch_one::XTouchOneProtocolMode::CChgRel);
            const QByteArray wire = isMidiMode
                ? astro::devices::xtouch_one::encodeMotorFaderMidi(clamped)
                : res.midiBytes;
            (void)sendHardwareBytesIfAllowed(
                wire,
                QStringLiteral("XTO Motor Recall -> %1%").arg(qRound(clamped * 100.0)));
        }
        else
        {
            appendMidiLog(
                QStringLiteral("out"),
                {},
                QStringLiteral("XTO Motor Recall gated: %1").arg(res.reason));
        }
        rebuildXTouchOneState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("xtouch-compact"))
    {
        if (index < 0 || index >= astro::devices::xtouch_compact::kFaderCount)
        {
            return;
        }
        const auto val7 = static_cast<uint8_t>(std::clamp(static_cast<int>(std::lround(clamped * 127.0)), 0, 127));
        const auto dec = xTouchCompact_.requestMotorFader(index + 1, val7, ts, /*isRemote=*/false);
        if (dec.allowed)
        {
            (void)sendHardwareBytesIfAllowed(
                dec.midiBytes,
                QStringLiteral("XTC Fader %1 Motor Recall -> %2").arg(index + 1).arg(val7));
        }
        else
        {
            appendMidiLog(
                QStringLiteral("out"),
                {},
                QStringLiteral("XTC Fader %1 Motor Recall gated: %2").arg(index + 1).arg(dec.reason));
        }
        rebuildXTouchCompactState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("command8"))
    {
        if (index < 0 || index >= astro::devices::command8::kStripCount)
        {
            return;
        }
        const auto res = command8_.requestLocalRecall(index, clamped, ts);
        if (res.allowed())
        {
            (void)sendHardwareBytesIfAllowed(
                res.midiBytes,
                QStringLiteral("C8 Fader %1 Motor Recall -> %2%")
                    .arg(index + 1)
                    .arg(qRound(clamped * 100.0)));
        }
        else
        {
            appendMidiLog(
                QStringLiteral("out"),
                {},
                QStringLiteral("C8 Fader %1 Motor Recall gated: %2").arg(index + 1).arg(res.reason));
        }
        rebuildCommand8State();
    }
}

void ConsoleAppController::nudgeEncoder(int index, double delta)
{
    if (mode_ == QStringLiteral("mock") && !connected())
    {
        return;
    }
    if (mode_ == QStringLiteral("hardware"))
    {
        return;
    }
    if (!std::isfinite(delta) || delta == 0.0)
    {
        return;
    }
    const qint64 ts = nowMs();

    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        const int steps = (delta > 0.0) ? std::max(1, static_cast<int>(std::lround(delta * 10.0)))
                                        : std::min(-1, static_cast<int>(std::lround(delta * 10.0)));
        const QByteArray tx = faderPort_.turnEncoder(steps, ts);
        faderPortEncoder01_ = std::clamp(faderPortEncoder01_ + delta * 0.1, 0.0, 1.0);
        updateWorkspaceValue(QStringLiteral("encoder.0"), faderPortEncoder01_);
        publishMockInput(tx,
            QStringLiteral("FP2 Encoder delta %1%2").arg(steps > 0 ? QStringLiteral("+") : QString()).arg(steps));
        selectControl(
            QStringLiteral("encoder.0"),
            QStringLiteral("Pan / Param Encoder"),
            faderPortEncoder01_,
            QStringLiteral("FaderPort v2 · Relative Encoder (CC 16)"));
        rebuildFaderPortState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
        const int steps = (delta > 0.0) ? std::max(1, static_cast<int>(std::lround(delta * 10.0)))
                                        : std::min(-1, static_cast<int>(std::lround(delta * 10.0)));
        const QByteArray tx = xTouchOne_.turnEncoder(steps, ts);
        const double norm = static_cast<double>(xTouchOne_.state().encoderRingPos)
            / static_cast<double>(astro::devices::xtouch_one::kMaxEncoderRingPos);
        updateWorkspaceValue(QStringLiteral("encoder.0"), norm);
        publishMockInput(tx,
            QStringLiteral("XTO V-Pot delta %1%2").arg(steps > 0 ? QStringLiteral("+") : QString()).arg(steps));
        selectControl(
            QStringLiteral("encoder.0"),
            QStringLiteral("V-Pot Encoder"),
            norm,
            QStringLiteral("X-Touch One · 11-Segment Ring (CC 16 / CC 48)"));
        rebuildXTouchOneState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("xtouch-compact"))
    {
        if (index < 0 || index >= astro::devices::xtouch_compact::kEncoderCount)
        {
            return;
        }
        const double cur01 =
            static_cast<double>(xTouchCompact_.state().encoderValues[static_cast<std::size_t>(index)]) / 127.0;
        const double next01 = std::clamp(cur01 + delta, 0.0, 1.0);
        const auto val7 = static_cast<uint8_t>(std::clamp(static_cast<int>(std::lround(next01 * 127.0)), 0, 127));
        const QByteArray tx = xTouchCompact_.simulateEncoderTurn(index + 1, val7);
        const QString cid = QStringLiteral("encoder.%1").arg(index);
        const QString label = QStringLiteral("ENC %1").arg(index + 1);
        updateWorkspaceValue(cid, next01);
        publishMockInput(tx,
            QStringLiteral("XTC %1 -> %2").arg(label).arg(val7));
        selectControl(
            cid,
            label,
            next01,
            QStringLiteral("X-Touch Compact · 13-Segment Encoder #%1").arg(index + 1));
        rebuildXTouchCompactState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("bcr2000"))
    {
        if (index >= 0 && index < astro::devices::bcr2000::kTopEncoderPerGroupCount)
        {
            const uint8_t curVal = bcr2000_.state().visibleTopEncoderValue(index + 1);
            const double next01 = std::clamp(static_cast<double>(curVal) / 127.0 + delta, 0.0, 1.0);
            const auto val7 = static_cast<uint8_t>(std::clamp(static_cast<int>(std::lround(next01 * 127.0)), 0, 127));
            const QByteArray tx = bcr2000_.simulateTopEncoderTurn(index + 1, val7);
            const QString cid = QStringLiteral("topEncoder.%1").arg(index);
            const QString label = QStringLiteral("G%1·E%2").arg(bcr2000_.state().activeGroup + 1).arg(index + 1);
            updateWorkspaceValue(cid, next01);
            publishMockInput(tx,
                QStringLiteral("BCR Top %1 -> %2").arg(label).arg(val7));
            selectControl(
                cid,
                label,
                next01,
                QStringLiteral("BCR2000 · Top Push Encoder (Group %1)").arg(bcr2000_.state().activeGroup + 1));
            rebuildBcr2000State();
            return;
        }

        const int lowerZeroBased = index - astro::devices::bcr2000::kTopEncoderPerGroupCount;
        if (lowerZeroBased >= 0 && lowerZeroBased < astro::devices::bcr2000::kLowerEncoderCount)
        {
            const uint8_t curVal = bcr2000_.state().lowerEncoderValues[static_cast<std::size_t>(lowerZeroBased)];
            const double next01 = std::clamp(static_cast<double>(curVal) / 127.0 + delta, 0.0, 1.0);
            const auto val7 = static_cast<uint8_t>(std::clamp(static_cast<int>(std::lround(next01 * 127.0)), 0, 127));
            const QByteArray tx = bcr2000_.simulateLowerEncoderTurn(lowerZeroBased + 1, val7);
            const QString cid = QStringLiteral("lowerEncoder.%1").arg(lowerZeroBased);
            const QString label = QStringLiteral("R%1·E%2").arg(lowerZeroBased / 8 + 1).arg(lowerZeroBased % 8 + 1);
            updateWorkspaceValue(cid, next01);
            publishMockInput(tx,
                QStringLiteral("BCR Lower %1 -> %2").arg(label).arg(val7));
            selectControl(
                cid,
                label,
                next01,
                QStringLiteral("BCR2000 · Lower Matrix Encoder #%1").arg(lowerZeroBased + 1));
            rebuildBcr2000State();
        }
        return;
    }

    if (activeDeviceId_ == QStringLiteral("command8"))
    {
        if (index < 0 || index >= astro::devices::command8::kStripCount)
        {
            return;
        }
        const int steps = (delta > 0.0) ? std::max(1, static_cast<int>(std::lround(delta * 10.0)))
                                        : std::min(-1, static_cast<int>(std::lround(delta * 10.0)));
        const QByteArray tx = command8_.turnEncoder(index, steps, ts);
        const double nextVal = command8_.state().encoderValues01[static_cast<std::size_t>(index)];
        const QString cid = QStringLiteral("encoder.%1").arg(index);
        const QString label = QStringLiteral("CH %1 PAN").arg(index + 1);
        updateWorkspaceValue(cid, nextVal);
        updateWorkspaceValue(astro::devices::command8::encoderControlId(index), nextVal, false);
        publishMockInput(tx,
            QStringLiteral("C8 Encoder %1 delta %2%3")
                .arg(index + 1)
                .arg(steps > 0 ? QStringLiteral("+") : QString())
                .arg(steps));
        selectControl(
            cid,
            label,
            nextVal,
            QStringLiteral("Command|8 · Endless Encoder #%1 (11-LED Ring)").arg(index + 1));
        rebuildCommand8State();
    }
}

void ConsoleAppController::pushEncoder(int index, bool pressed)
{
    if (mode_ == QStringLiteral("mock") && !connected())
    {
        return;
    }
    if (mode_ == QStringLiteral("hardware"))
    {
        return;
    }
    const qint64 ts = nowMs();

    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        pressButton(
            astro::devices::faderport::buttonControlId(astro::devices::faderport::FaderPortButton::EncoderPush),
            pressed);
        return;
    }

    if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
        pressButton(
            astro::devices::xtouch_one::buttonControlId(astro::devices::xtouch_one::XTouchOneButton::EncoderPush),
            pressed);
        return;
    }

    if (activeDeviceId_ == QStringLiteral("xtouch-compact"))
    {
        if (index < 0 || index >= astro::devices::xtouch_compact::kEncoderCount)
        {
            return;
        }
        const QByteArray tx = xTouchCompact_.simulateEncoderPush(index + 1, pressed);
        publishMockInput(tx,
            QStringLiteral("XTC ENC %1 Push %2").arg(index + 1).arg(pressed ? QStringLiteral("DOWN") : QStringLiteral("UP")));
        selectControl(
            QStringLiteral("encoderPush.%1").arg(index),
            QStringLiteral("ENC %1 Push").arg(index + 1),
            pressed ? 1.0 : 0.0,
            QStringLiteral("X-Touch Compact · Push Encoder Switch"));
        rebuildXTouchCompactState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("bcr2000"))
    {
        if (index < 0 || index >= astro::devices::bcr2000::kTopEncoderPerGroupCount)
        {
            return;
        }
        const QByteArray tx = bcr2000_.simulateTopEncoderPush(index + 1, pressed);
        publishMockInput(tx,
            QStringLiteral("BCR G%1·E%2 Push %3")
                .arg(bcr2000_.state().activeGroup + 1)
                .arg(index + 1)
                .arg(pressed ? QStringLiteral("DOWN") : QStringLiteral("UP")));
        selectControl(
            QStringLiteral("topEncoderPush.%1").arg(index),
            QStringLiteral("G%1·E%2 Push").arg(bcr2000_.state().activeGroup + 1).arg(index + 1),
            pressed ? 1.0 : 0.0,
            QStringLiteral("BCR2000 · Top Push Encoder Switch"));
        rebuildBcr2000State();
        (void)ts;
    }
}

void ConsoleAppController::nudgeJog(double delta)
{
    if (mode_ == QStringLiteral("mock") && !connected())
    {
        return;
    }
    if (mode_ == QStringLiteral("hardware"))
    {
        return;
    }
    if (!std::isfinite(delta) || delta == 0.0)
    {
        return;
    }
    if (activeDeviceId_ != QStringLiteral("xtouch-one"))
    {
        return;
    }

    const int steps = (delta > 0.0) ? std::max(1, static_cast<int>(std::lround(delta)))
                                    : std::min(-1, static_cast<int>(std::lround(delta)));
    const QByteArray tx = xTouchOne_.turnJog(steps, nowMs());
    xTouchOneJogAngle_ = std::fmod(xTouchOneJogAngle_ + static_cast<double>(steps) * 15.0, 360.0);
    if (xTouchOneJogAngle_ < 0.0)
    {
        xTouchOneJogAngle_ += 360.0;
    }
    publishMockInput(tx,
        QStringLiteral("XTO Jog Wheel %1%2").arg(steps > 0 ? QStringLiteral("+") : QString()).arg(steps));
    selectControl(
        QStringLiteral("jog.0"),
        QStringLiteral("Jog Wheel"),
        xTouchOneJogAngle_ / 360.0,
        QStringLiteral("X-Touch One · Jog / Shuttle Wheel (CC 60)"));
    rebuildXTouchOneState();
}

void ConsoleAppController::setActiveLayer(const QString& layer)
{
    if (mode_ == QStringLiteral("mock") && !connected())
    {
        return;
    }
    if (activeDeviceId_ != QStringLiteral("xtouch-compact"))
    {
        return;
    }
    using astro::devices::xtouch_compact::Layer;
    const QString key = layer.trimmed().toUpper();
    Layer target = Layer::LayerA;
    if (key == QStringLiteral("B") || key == QStringLiteral("LAYERB"))
    {
        target = Layer::LayerB;
    }
    else if (key == QStringLiteral("A") || key == QStringLiteral("LAYERA"))
    {
        target = Layer::LayerA;
    }
    else
    {
        return;
    }

    xTouchCompact_.setDesiredLayer(target);
    if (mode_ == QStringLiteral("mock"))
    {
        xTouchCompact_.setPhysicalLayer(target);
        // Simulate a quiet observation update in mock mode if no fader is touched
        if (!xTouchCompact_.motorGate().anyFaderTouched())
        {
            const auto dec = xTouchCompact_.requestLayerChange(target, /*isRemote=*/false);
            if (dec.allowed)
            {
                appendMidiLog(
                    QStringLiteral("out"),
                    dec.midiBytes,
                    QStringLiteral("XTC Layer -> %1").arg(key));
            }
        }
    }
    else if (canSendOutput())
    {
        const auto dec = xTouchCompact_.requestLayerChange(target, /*isRemote=*/false);
        if (dec.allowed)
        {
            // Program Change is treated as motor-equivalent (moves hardware faders across layers!)
            (void)sendHardwareBytesIfAllowed(
                dec.midiBytes,
                QStringLiteral("XTC Layer Assert -> %1").arg(key));
        }
        else
        {
            appendMidiLog(
                QStringLiteral("out"),
                {},
                QStringLiteral("XTC Layer Change blocked: %1").arg(dec.reason));
        }
    }
    rebuildXTouchCompactState();
}

void ConsoleAppController::setEncoderGroup(int group)
{
    if (mode_ == QStringLiteral("mock") && !connected())
    {
        return;
    }
    if (group < 0 || group >= astro::devices::bcr2000::kEncoderGroupCount)
    {
        return;
    }
    if (bcr2000_.setActiveGroup(group))
    {
        bcr2000_.setSevenSegText(QStringLiteral("G-%1").arg(group + 1, 2, 10, QLatin1Char('0')));
        rebuildBcr2000State();
    }
}

void ConsoleAppController::refreshMidiEndpoints()
{
    cachedEndpoints_.clear();
    midiInputEndpoints_.clear();
    midiOutputEndpoints_.clear();

    if (transport_)
    {
        for (const auto& ep : transport_->listEndpoints())
        {
            if (!midi::MIDIConnectionPolicy::visible(ep, allowMockConnections_))
            {
                continue;
            }
            if (!ep.isMock)
            {
                cachedEndpoints_.push_back(ep); // Only these are automatic connection candidates.
            }
            QVariantMap row{
                {QStringLiteral("id"), ep.id},
                {QStringLiteral("name"), ep.name},
                {QStringLiteral("manufacturer"), ep.manufacturer},
                {QStringLiteral("isMock"), ep.isMock},
                {QStringLiteral("instance"), ep.mockInstance},
                {QStringLiteral("pid"), ep.mockPid},
                {QStringLiteral("mockDeviceId"), ep.mockDeviceId},
                {QStringLiteral("isHardware"), ep.isHardware}
            };
            if (ep.direction == astro::midi::MIDIDirection::Input)
            {
                midiInputEndpoints_.append(row);
            }
            else
            {
                midiOutputEndpoints_.append(row);
            }
        }
    }

    emit midiEndpointsChanged();
}

bool ConsoleAppController::connectHardware(const QString& inputId, const QString& outputId)
{
    if (mode_ != QStringLiteral("hardware"))
    {
        return false;
    }
    if (activeDeviceId_ == QStringLiteral("mirabox-m18"))
    {
        return inputId.isEmpty() && outputId.isEmpty() && connectMiraboxHid();
    }
    return connectMidiPair(inputId.trimmed(), outputId.trimmed(), true);
}

void ConsoleAppController::installReceiveCallback()
{
    receiver_ = std::make_shared<ReceiveQueue>();
    transport_->setReceiveCallback([this, queue = receiver_](const midi::MIDIMessage& message) {
        std::lock_guard lock(queue->mutex);
        if (queue->closed)
        {
            return;
        }
        if (queue->pending.empty())
        {
            QMetaObject::invokeMethod(this, [this, queue]() {
                if (queue == receiver_)
                {
                    drainHardwareMidiQueue();
                }
            }, Qt::QueuedConnection);
        }
        queue->pending.push_back(message);
    });
}

void ConsoleAppController::clearMidiSession()
{
    midiConnectionTimer_.stop();
    if (receiver_)
    {
        auto queue = std::move(receiver_);
        std::lock_guard lock(queue->mutex);
        queue->closed = true;
        queue->pending.clear();
    }
    if (transport_)
    {
        transport_->setReceiveCallback(nullptr);
        transport_->closeAll();
    }
    connectedToMock_ = false;
    selectedInputEndpointId_.clear();
    selectedOutputEndpointId_.clear();
}

bool ConsoleAppController::connectMidiPair(const QString& inputId, const QString& outputId, bool manual)
{
    if (!transport_ || connecting_ || mode_ != QStringLiteral("hardware") || isMiraboxHardwareActive())
    {
        return false;
    }
    QScopedValueRollback guard(connecting_, true);
    const auto device = activeDeviceId_;
    // Validate both ends using fresh metadata before disturbing an existing valid session.
    const auto endpoints = transport_->listEndpoints();
    bool mock = false;
    QString error;
    if (!midi::MIDIConnectionPolicy::validate(endpoints, inputId, outputId,
                                               manual && allowMockConnections_, &mock, &error))
    {
        lastConnectionNote_ = error;
        emit connectionChanged();
        return false;
    }
    for (const auto& ep : endpoints)
    {
        if (mock && ep.direction == midi::MIDIDirection::Input && ep.id == inputId
            && ep.mockDeviceId != activeDeviceId_)
        {
            lastConnectionNote_ = QStringLiteral("请选择当前设备对应的 Mock 端口");
            emit connectionChanged();
            return false;
        }
    }

    disconnectHardware();
    if (mode_ != QStringLiteral("hardware") || activeDeviceId_ != device || (mock && !allowMockConnections_))
    {
        return false;
    }
    installReceiveCallback();
    const bool inputOpen = !inputId.isEmpty() && transport_->openInput(inputId, &error);
    const bool outputOpen = !outputId.isEmpty() && transport_->openOutput(outputId, &error);
    if ((!inputOpen && !outputOpen) || (mock && (!inputOpen || !outputOpen)))
    {
        clearMidiSession();
        lastConnectionNote_ = error;
        emit connectionChanged();
        return false;
    }

    selectedInputEndpointId_ = inputOpen ? inputId : QString();
    selectedOutputEndpointId_ = outputOpen ? outputId : QString();
    connectedToMock_ = mock;
    midiConnectionTimer_.start();
    resetSimulator(activeDeviceId_, true);
    syncSafetyToSimulators();
    const auto session = receiver_;
    updateCommand8HeartbeatTimer();
    if (receiver_ != session)
    {
        return false;
    }
    rebuildDeviceState(activeDeviceId_);
    rebuildParameterList();
    emit activeDeviceChanged();
    emit connectionChanged();
    return true;
}

void ConsoleAppController::checkMidiConnection()
{
    if (!receiver_ || !transport_)
    {
        return;
    }
    bool mock = false;
    if ((!selectedInputEndpointId_.isEmpty() && (!transport_->isInputOpen()
            || transport_->openedInputId() != selectedInputEndpointId_))
        || (!selectedOutputEndpointId_.isEmpty() && !canSendOutput())
        || !midi::MIDIConnectionPolicy::validate(transport_->listEndpoints(),
            selectedInputEndpointId_, selectedOutputEndpointId_, allowMockConnections_, &mock)
        || mock != connectedToMock_)
    {
        disconnectHardware();
        refreshMidiEndpoints();
    }
}

bool ConsoleAppController::autoConnectHardware()
{
    if (mode_ != QStringLiteral("hardware"))
    {
        return false;
    }
    refreshMidiEndpoints();

    if (activeDeviceId_ == QStringLiteral("mirabox-m18"))
    {
        return connectMiraboxHid();
    }

    astro::midi::DeviceMatchRule rule;
    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        rule = astro::devices::faderport::matchRule();
    }
    else if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
        rule = astro::devices::xtouch_one::matchRule();
    }
    else if (activeDeviceId_ == QStringLiteral("xtouch-compact"))
    {
        rule = astro::devices::xtouch_compact::matchRule();
    }
    else if (activeDeviceId_ == QStringLiteral("bcr2000"))
    {
        rule = astro::devices::bcr2000::matchRule();
    }
    else if (activeDeviceId_ == QStringLiteral("command8"))
    {
        rule = astro::devices::command8::matchRule();
    }

    auto inRule = rule;
    inRule.requiredDirection = astro::midi::MIDIDirection::Input;
    const auto matchedIn = astro::midi::DeviceMatcher::match(cachedEndpoints_, inRule);

    auto outRule = rule;
    outRule.requiredDirection = astro::midi::MIDIDirection::Output;
    const auto matchedOut = astro::midi::DeviceMatcher::match(cachedEndpoints_, outRule);

    if (matchedIn.empty() && matchedOut.empty())
    {
        lastConnectionNote_ =
            QStringLiteral("No matching %1 hardware endpoints detected").arg(activeDeviceTitle());
        emit connectionChanged();
        return false;
    }

    const QString inId = matchedIn.empty() ? QString() : matchedIn.front().id;
    const QString outId = matchedOut.empty() ? QString() : matchedOut.front().id;
    return connectMidiPair(inId, outId, false);
}

void ConsoleAppController::disconnectHardware()
{
    if (mode_ != QStringLiteral("hardware"))
    {
        return;
    }
    if (captureActive_)
    {
        toggleCapture();
    }
    hardwareUiFlushTimer_.stop();
    bcrPulseTimer_.stop();
    command8HeartbeatTimer_.stop();
    miraboxKeepAliveTimer_.stop();
    miraboxReconnectTimer_.stop();
    closeMiraboxHid();
    pendingBcrPulses_.clear();
    clearMidiSession();
    dirtyDeviceState_ = false;
    dirtyActiveDevice_ = false;
    dirtyParameters_ = false;
    dirtyMidiLog_ = false;
    dirtyCapture_ = false;
    lastConnectionNote_.clear();
    resetSimulator(activeDeviceId_, false);
    syncSafetyToSimulators();
    rebuildDeviceState(activeDeviceId_);
    rebuildParameterList();
    emit activeDeviceChanged();
    emit connectionChanged();
}

void ConsoleAppController::clearMidiLog()
{
    dirtyMidiLog_ = false;
    if (midiLog_.empty())
    {
        return;
    }
    midiLog_.clear();
    emit midiLogChanged();
}

void ConsoleAppController::triggerAgentState(int slotIndex, const QString& state)
{
    if (mode_ == QStringLiteral("mock") && !connected())
    {
        return;
    }
    if (!agentPlugin_.has_value())
    {
        return;
    }
    const auto targetState = parseAgentStateText(state);
    if (!targetState.has_value())
    {
        return;
    }
    const int slotId = slotIndex + 1;
    const auto currentSlot = agentPlugin_->slot(slotId);
    if (!currentSlot.has_value() || currentSlot->state == *targetState)
    {
        return;
    }

    const double tSec = static_cast<double>(nowMs()) / 1000.0;
    auto res = agentPlugin_->transitionSlot(
        slotId, *targetState, tSec, astro::plugins::InputOrigin::Interface);

    // If the state machine requires an intermediate transition (e.g. Idle -> Running -> Completed),
    // traverse deterministically so every operator test button works smoothly.
    if (res.isError())
    {
        if (currentSlot->state == astro::plugins::AgentRunState::Offline)
        {
            (void)agentPlugin_->transitionSlot(
                slotId, astro::plugins::AgentRunState::Idle, tSec, astro::plugins::InputOrigin::Interface);
        }
        else if (currentSlot->state == astro::plugins::AgentRunState::Completed
                 || currentSlot->state == astro::plugins::AgentRunState::Failed)
        {
            (void)agentPlugin_->transitionSlot(
                slotId, astro::plugins::AgentRunState::Idle, tSec, astro::plugins::InputOrigin::Interface);
        }

        if (*targetState != astro::plugins::AgentRunState::Idle
            && *targetState != astro::plugins::AgentRunState::Offline)
        {
            (void)agentPlugin_->transitionSlot(
                slotId, astro::plugins::AgentRunState::Running, tSec, astro::plugins::InputOrigin::Interface);
        }

        (void)agentPlugin_->transitionSlot(
            slotId, *targetState, tSec, astro::plugins::InputOrigin::Interface);
    }

    rebuildAgentSlots();
}

void ConsoleAppController::saveCurrentScene(const QString& name)
{
    const QString trimmed = name.trimmed().isEmpty()
        ? QStringLiteral("Scene %1").arg(nextSceneCounter_)
        : name.trimmed().left(64);
    const QString sceneId = QStringLiteral("scene.%1").arg(nextSceneCounter_++);
    if (workspace_.saveScene(sceneId, trimmed))
    {
        saveDeviceWorkspaceSnapshot();
        rebuildWorkspaceLists();
    }
}

void ConsoleAppController::recallScene(const QString& sceneId)
{
    if (mode_ == QStringLiteral("mock") && !connected())
    {
        return;
    }
    if (!workspace_.recallScene(sceneId))
    {
        return;
    }
    saveDeviceWorkspaceSnapshot();
    rebuildParameterList();
    rebuildWorkspaceLists();
}

void ConsoleAppController::toggleCapture()
{
    if (captureActive_)
    {
        captureWriter_.flush();
        captureWriter_.close();
        captureActive_ = false;
        emit captureChanged();
        return;
    }

    if (mode_ == QStringLiteral("mock") && !connected())
    {
        return;
    }
    QString baseDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (baseDir.isEmpty())
    {
        baseDir = QDir::tempPath() + QStringLiteral("/AstroController");
    }
    QDir captureDir(baseDir + QStringLiteral("/captures"));
    (void)captureDir.mkpath(QStringLiteral("."));

    const QString stamp = QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMdd-HHmmss"));
    const QString filePath = captureDir.filePath(
        QStringLiteral("%1-%2-%3.jsonl").arg(activeDeviceId_, stamp, QUuid::createUuid().toString(QUuid::Id128)));

    astro::capture::CaptureHeader header;
    header.device = activeDeviceId_;
    header.sessionId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    header.startedAtIso = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
    header.mode = connectedToMock_ ? QStringLiteral("simulation") : mode_;
    if (!selectedInputEndpointId_.isEmpty())
    {
        header.endpointNames.append(selectedInputEndpointId_);
    }
    if (!selectedOutputEndpointId_.isEmpty())
    {
        header.endpointNames.append(selectedOutputEndpointId_);
    }

    QString err;
    if (captureWriter_.open(filePath, header, &err))
    {
        captureActive_ = true;
        capturePath_ = filePath;
        captureRecordCount_ = 0;
        emit captureChanged();
    }
    else
    {
        appendMidiLog(
            QStringLiteral("out"),
            {},
            QStringLiteral("Failed to start capture: %1").arg(err));
    }
}

void ConsoleAppController::resetSimulator(const QString& id, bool online)
{
    if (id == QStringLiteral("faderport"))
    {
        faderPort_.reset();
        faderPort_.setConnected(online);
        faderPortEncoder01_ = 0.5;
        if (physicalSession())
        {
            faderPort_.motorGate().clearObservedPosition();
        }
    }
    else if (id == QStringLiteral("xtouch-one"))
    {
        xTouchOne_.reset();
        xTouchOne_.setConnected(online);
        xTouchOneJogAngle_ = 0.0;
        if (physicalSession())
        {
            xTouchOne_.motorGate().clearObservedPosition();
        }
    }
    else if (id == QStringLiteral("xtouch-compact"))
    {
        // A hardware session may have learned a different transmit channel.
        xTouchCompact_ = astro::devices::xtouch_compact::XTouchCompactSimulator{};
        xTouchCompact_.reset();
    }
    else if (id == QStringLiteral("bcr2000"))
    {
        bcrPulseTimer_.stop();
        pendingBcrPulses_.clear();
        bcr2000_.reset();
        bcr2000_.setHardwareMap(physicalSession()
            ? loadBcrHardwareMap() : astro::devices::bcr2000::BCR2000HardwareMap::mockDefault());
        bcr2000_.setSevenSegText(QStringLiteral("P-01"));
    }
    else if (id == QStringLiteral("command8"))
    {
        command8_.reset();
        command8_.setConnected(online);
        if (physicalSession())
        {
            for (int i = 0; i < astro::devices::command8::kStripCount; ++i)
            {
                command8_.motorGate().clearObservedPosition(i);
            }
        }
    }
    else if (id == QStringLiteral("mirabox-m18"))
    {
        const auto drafts = mirabox_.state().faces;
        mirabox_.reset();
        for (int i = 0; i < astro::devices::mirabox_m18::kLcdKeyCount; ++i)
        {
            mirabox_.setKeyFaceDraft(i, drafts[static_cast<std::size_t>(i)]);
        }
        mirabox_.setConnected(online);
        miraboxLastActionText_.clear();
        miraboxLastActionTone_.clear();
        miraboxLastWrittenKey_ = -1;
    }

    halfLedsNextParity_.remove(id);
}

void ConsoleAppController::resetDeviceState()
{
    if (activeDeviceId_ == QStringLiteral("mirabox-m18"))
    {
        mirabox_.reset(); // Explicit user reset discards face drafts.
    }
    resetSimulator(activeDeviceId_, connected());
    syncSafetyToSimulators();
    updateCommand8HeartbeatTimer();
    updateMiraboxOutputSession();

    rebuildDeviceState(activeDeviceId_);
}

void ConsoleAppController::allLedsOff()
{
    if (mode_ == QStringLiteral("mock") && !connected())
    {
        return;
    }
    if (!canSendOutput())
    {
        appendMidiLog(
            QStringLiteral("out"),
            {},
            QStringLiteral("Blocked allLedsOff (output unavailable)"));
        return;
    }

    const qint64 ts = nowMs();
    const bool forceHardwareClear = (mode_ == QStringLiteral("hardware"));
    halfLedsNextParity_.remove(activeDeviceId_);

    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        for (const auto& info : astro::devices::faderport::buttonCatalog())
        {
            if (!info.hasLed)
            {
                continue;
            }
            const auto cur = faderPort_.state().buttonLedStates.value(
                info.button, astro::devices::faderport::FaderPortLedState::Off);
            if (forceHardwareClear || cur != astro::devices::faderport::FaderPortLedState::Off)
            {
                const auto cmd = astro::devices::faderport::FaderPortFeedbackCommand::makeButtonLed(info.button, false);
                const auto res = faderPort_.applyFeedback(cmd, /*isRemote=*/false, ts);
                for (const QByteArray& msg : res.messages)
                {
                    (void)sendHardwareBytesIfAllowed(msg, QStringLiteral("FP2 LED %1 -> OFF").arg(info.label));
                }
            }
        }
        rebuildFaderPortState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
        const auto protoMode = xTouchOne_.protocolMode();
        const bool useMidi = (protoMode == astro::devices::xtouch_one::XTouchOneProtocolMode::Midi
                              || protoMode == astro::devices::xtouch_one::XTouchOneProtocolMode::MidiRel);
        const bool useCc = (protoMode == astro::devices::xtouch_one::XTouchOneProtocolMode::CChg
                            || protoMode == astro::devices::xtouch_one::XTouchOneProtocolMode::CChgRel);
        for (const auto& info : astro::devices::xtouch_one::buttonCatalog())
        {
            if (!info.hasLed)
            {
                continue;
            }
            const auto cur = xTouchOne_.state().buttonLeds.value(
                info.button, astro::devices::xtouch_one::XTouchOneLedState::Off);
            if (forceHardwareClear || cur != astro::devices::xtouch_one::XTouchOneLedState::Off)
            {
                const auto cmd = astro::devices::xtouch_one::XTouchOneFeedbackCommand::makeButtonLed(info.button, false);
                const auto res = xTouchOne_.applyFeedback(cmd, /*isRemote=*/false, ts);
                if (useMidi || useCc)
                {
                    const QByteArray wire = astro::devices::xtouch_one::encodeLedMidi(
                        info.button, astro::devices::xtouch_one::XTouchOneLedState::Off, useCc);
                    if (!wire.isEmpty())
                    {
                        (void)sendHardwareBytesIfAllowed(
                            wire, QStringLiteral("XTO LED %1 -> OFF").arg(info.label));
                    }
                }
                else
                {
                    for (const QByteArray& msg : res.messages)
                    {
                        (void)sendHardwareBytesIfAllowed(
                            msg, QStringLiteral("XTO LED %1 -> OFF").arg(info.label));
                    }
                }
            }
        }
        rebuildXTouchOneState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("xtouch-compact"))
    {
        for (int i = 0; i < astro::devices::xtouch_compact::kButtonCount; ++i)
        {
            if (forceHardwareClear
                || xTouchCompact_.state().buttonLeds[static_cast<std::size_t>(i)]
                    != astro::devices::xtouch_compact::ButtonLight::Off)
            {
                const QByteArray msg = xTouchCompact_.setButtonLed(
                    i + 1, astro::devices::xtouch_compact::ButtonLight::Off, /*isRemote=*/false);
                if (!msg.isEmpty())
                {
                    (void)sendHardwareBytesIfAllowed(
                        msg, QStringLiteral("XTC LED %1 -> OFF").arg(xTouchCompactButtonLabel(i)));
                }
            }
        }
        rebuildXTouchCompactState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("bcr2000"))
    {
        const auto src = physicalSession()
            ? astro::kit::DeviceSource::Hardware
            : astro::kit::DeviceSource::Simulation;
        bool any = false;
        for (int i = 0; i < astro::devices::bcr2000::kButtonCount; ++i)
        {
            if (forceHardwareClear
                || astro::devices::bcr2000::isButtonLedLit(
                    bcr2000_.state().buttonLeds[static_cast<std::size_t>(i)]))
            {
                (void)bcr2000_.enqueueButtonLedFeedback(i + 1, 0U, src);
                any = true;
            }
        }
        if (any)
        {
            const QVector<QByteArray> msgs = bcr2000_.flushFeedback(ts);
            for (const QByteArray& msg : msgs)
            {
                (void)sendHardwareBytesIfAllowed(msg, QStringLiteral("BCR All LEDs -> OFF"));
            }
        }
        rebuildBcr2000State();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("command8"))
    {
        for (const auto& info : astro::devices::command8::buttonCatalog())
        {
            if (!info.hasLed)
            {
                continue;
            }
            if (forceHardwareClear || command8_.state().buttonLedStates.value(info.id, false))
            {
                const auto cmd = astro::devices::command8::Command8FeedbackCommand::makeButtonLed(info.id, false);
                const auto res = command8_.applyFeedback(cmd, /*isRemote=*/false, ts);
                for (const QByteArray& msg : res.messages)
                {
                    (void)sendHardwareBytesIfAllowed(msg, QStringLiteral("C8 LED %1 -> OFF").arg(info.label));
                }
            }
        }
        rebuildCommand8State();
    }

    if (activeDeviceId_ == QStringLiteral("mirabox-m18"))
    {
        (void)writeMiraboxReports(
            mirabox_.setAllLeds(astro::devices::mirabox_m18::MiraboxRgb{0, 0, 0}),
            QStringLiteral("M18 LED ring -> OFF"));
        rebuildMiraboxState();
    }
}

void ConsoleAppController::lightHalfLeds()
{
    if (mode_ == QStringLiteral("mock") && !connected())
    {
        return;
    }
    if (!canSendOutput())
    {
        appendMidiLog(
            QStringLiteral("out"),
            {},
            QStringLiteral("Blocked lightHalfLeds (output unavailable)"));
        return;
    }

    const qint64 ts = nowMs();
    const int targetParity = halfLedsNextParity_.value(activeDeviceId_, 0);
    halfLedsNextParity_[activeDeviceId_] = 1 - targetParity;

    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        int ledIdx = 0;
        for (const auto& info : astro::devices::faderport::buttonCatalog())
        {
            if (!info.hasLed)
            {
                continue;
            }
            const bool turnOn = ((ledIdx++ % 2) == targetParity);
            if (turnOn && info.hasRgbLed)
            {
                const auto rgb = faderPort_.state().buttonRgbColors.value(
                    info.button, astro::devices::faderport::FaderPortRgbColor{28, 95, 127});
                const auto rgbCmd = astro::devices::faderport::FaderPortFeedbackCommand::makeButtonRgb(
                    info.button, rgb.r, rgb.g, rgb.b);
                const auto rgbRes = faderPort_.applyFeedback(rgbCmd, /*isRemote=*/false, ts);
                for (const QByteArray& msg : rgbRes.messages)
                {
                    (void)sendHardwareBytesIfAllowed(
                        msg,
                        QStringLiteral("FP2 RGB %1 (%2,%3,%4)").arg(info.label).arg(rgb.r).arg(rgb.g).arg(rgb.b));
                }
            }
            const auto cmd = astro::devices::faderport::FaderPortFeedbackCommand::makeButtonLed(info.button, turnOn);
            const auto res = faderPort_.applyFeedback(cmd, /*isRemote=*/false, ts);
            for (const QByteArray& msg : res.messages)
            {
                (void)sendHardwareBytesIfAllowed(
                    msg,
                    QStringLiteral("FP2 LED %1 -> %2").arg(info.label, turnOn ? QStringLiteral("ON") : QStringLiteral("OFF")));
            }
        }
        rebuildFaderPortState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
        const auto protoMode = xTouchOne_.protocolMode();
        const bool useMidi = (protoMode == astro::devices::xtouch_one::XTouchOneProtocolMode::Midi
                              || protoMode == astro::devices::xtouch_one::XTouchOneProtocolMode::MidiRel);
        const bool useCc = (protoMode == astro::devices::xtouch_one::XTouchOneProtocolMode::CChg
                            || protoMode == astro::devices::xtouch_one::XTouchOneProtocolMode::CChgRel);
        int ledIdx = 0;
        for (const auto& info : astro::devices::xtouch_one::buttonCatalog())
        {
            if (!info.hasLed)
            {
                continue;
            }
            const bool turnOn = ((ledIdx++ % 2) == targetParity);
            const auto state = turnOn ? astro::devices::xtouch_one::XTouchOneLedState::On
                                      : astro::devices::xtouch_one::XTouchOneLedState::Off;
            const auto cmd = astro::devices::xtouch_one::XTouchOneFeedbackCommand::makeButtonLed(info.button, turnOn);
            const auto res = xTouchOne_.applyFeedback(cmd, /*isRemote=*/false, ts);
            if (useMidi || useCc)
            {
                const QByteArray wire = astro::devices::xtouch_one::encodeLedMidi(info.button, state, useCc);
                if (!wire.isEmpty())
                {
                    (void)sendHardwareBytesIfAllowed(
                        wire,
                        QStringLiteral("XTO LED %1 -> %2").arg(info.label, turnOn ? QStringLiteral("ON") : QStringLiteral("OFF")));
                }
            }
            else
            {
                for (const QByteArray& msg : res.messages)
                {
                    (void)sendHardwareBytesIfAllowed(
                        msg,
                        QStringLiteral("XTO LED %1 -> %2").arg(info.label, turnOn ? QStringLiteral("ON") : QStringLiteral("OFF")));
                }
            }
        }
        rebuildXTouchOneState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("xtouch-compact"))
    {
        for (int i = 0; i < astro::devices::xtouch_compact::kButtonCount; ++i)
        {
            const bool turnOn = ((i % 2) == targetParity);
            const auto light = turnOn ? astro::devices::xtouch_compact::ButtonLight::On
                                      : astro::devices::xtouch_compact::ButtonLight::Off;
            const QByteArray msg = xTouchCompact_.setButtonLed(i + 1, light, /*isRemote=*/false);
            if (!msg.isEmpty())
            {
                (void)sendHardwareBytesIfAllowed(
                    msg,
                    QStringLiteral("XTC LED %1 -> %2")
                        .arg(xTouchCompactButtonLabel(i), turnOn ? QStringLiteral("ON") : QStringLiteral("OFF")));
            }
        }
        rebuildXTouchCompactState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("bcr2000"))
    {
        const auto src = physicalSession()
            ? astro::kit::DeviceSource::Hardware
            : astro::kit::DeviceSource::Simulation;
        for (int i = 0; i < astro::devices::bcr2000::kButtonCount; ++i)
        {
            const uint8_t val = ((i % 2) == targetParity) ? 127U : 0U;
            (void)bcr2000_.enqueueButtonLedFeedback(i + 1, val, src);
        }
        const QVector<QByteArray> msgs = bcr2000_.flushFeedback(ts);
        for (const QByteArray& msg : msgs)
        {
            (void)sendHardwareBytesIfAllowed(msg, QStringLiteral("BCR Half LEDs Test"));
        }
        rebuildBcr2000State();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("command8"))
    {
        int ledIdx = 0;
        for (const auto& info : astro::devices::command8::buttonCatalog())
        {
            if (!info.hasLed)
            {
                continue;
            }
            const bool turnOn = ((ledIdx++ % 2) == targetParity);
            const auto cmd = astro::devices::command8::Command8FeedbackCommand::makeButtonLed(info.id, turnOn);
            const auto res = command8_.applyFeedback(cmd, /*isRemote=*/false, ts);
            for (const QByteArray& msg : res.messages)
            {
                (void)sendHardwareBytesIfAllowed(
                    msg,
                    QStringLiteral("C8 LED %1 -> %2").arg(info.label, turnOn ? QStringLiteral("ON") : QStringLiteral("OFF")));
            }
        }
        rebuildCommand8State();
    }

    if (activeDeviceId_ == QStringLiteral("mirabox-m18"))
    {
        using astro::devices::mirabox_m18::MiraboxRgb;
        std::array<MiraboxRgb, astro::devices::mirabox_m18::kLedCount> colors{};
        for (int i = 0; i < astro::devices::mirabox_m18::kLedCount; ++i)
        {
            colors[static_cast<std::size_t>(i)] =
                ((i % 2) == targetParity) ? MiraboxRgb{0x3B, 0x82, 0xF6} : MiraboxRgb{0, 0, 0};
        }
        (void)writeMiraboxReports(mirabox_.setLedColors(colors), QStringLiteral("M18 LED ring half test"));
        rebuildMiraboxState();
    }
}

void ConsoleAppController::zeroEncoder(int index)
{
    if (mode_ == QStringLiteral("mock") && !connected())
    {
        return;
    }
    if (mode_ == QStringLiteral("hardware"))
    {
        return;
    }
    const qint64 ts = nowMs();

    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        setParameterValue(QStringLiteral("encoder.0"), 0.0);
        return;
    }

    if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
        const int cur = xTouchOne_.state().encoderRingPos;
        if (cur > 0)
        {
            publishMockInput(xTouchOne_.turnEncoder(-cur, ts), QStringLiteral("XTO Encoder -> 0"));
        }
        updateWorkspaceValue(QStringLiteral("encoder.0"), 0.0);
        rebuildXTouchOneState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("xtouch-compact"))
    {
        if (index < 0 || index >= astro::devices::xtouch_compact::kEncoderCount)
        {
            return;
        }
        const QByteArray tx = xTouchCompact_.simulateEncoderTurn(index + 1, 0U);
        updateWorkspaceValue(QStringLiteral("encoder.%1").arg(index), 0.0);
        publishMockInput(tx, QStringLiteral("XTC ENC %1 -> 0").arg(index + 1));
        rebuildXTouchCompactState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("bcr2000"))
    {
        if (index >= 0 && index < astro::devices::bcr2000::kTopEncoderPerGroupCount)
        {
            const QByteArray tx = bcr2000_.simulateTopEncoderTurn(index + 1, 0U);
            updateWorkspaceValue(QStringLiteral("topEncoder.%1").arg(index), 0.0);
            publishMockInput(tx, QStringLiteral("BCR Top E%1 -> 0").arg(index + 1));
            rebuildBcr2000State();
            return;
        }
        const int lowerZeroBased = index - astro::devices::bcr2000::kTopEncoderPerGroupCount;
        if (lowerZeroBased >= 0 && lowerZeroBased < astro::devices::bcr2000::kLowerEncoderCount)
        {
            const QByteArray tx = bcr2000_.simulateLowerEncoderTurn(lowerZeroBased + 1, 0U);
            updateWorkspaceValue(QStringLiteral("lowerEncoder.%1").arg(lowerZeroBased), 0.0);
            publishMockInput(tx, QStringLiteral("BCR Lower #%1 -> 0").arg(lowerZeroBased + 1));
            rebuildBcr2000State();
        }
        return;
    }

    if (activeDeviceId_ == QStringLiteral("command8"))
    {
        if (index < 0 || index >= astro::devices::command8::kStripCount)
        {
            return;
        }
        const double cur = command8_.state().encoderValues01[static_cast<std::size_t>(index)];
        const int steps = static_cast<int>(std::lround((0.5 - cur) / 0.04));
        if (steps != 0)
        {
            const QByteArray tx = command8_.turnEncoder(index, steps, ts);
            publishMockInput(tx, QStringLiteral("C8 Encoder %1 -> Center").arg(index + 1));
        }
        updateWorkspaceValue(QStringLiteral("encoder.%1").arg(index), 0.5);
        rebuildCommand8State();
    }
}

void ConsoleAppController::setParameterValue(const QString& controlId, double value01)
{
    if (mode_ == QStringLiteral("mock") && !connected())
    {
        return;
    }
    if (mode_ == QStringLiteral("hardware"))
    {
        return;
    }
    if (!std::isfinite(value01))
    {
        return;
    }
    const double clamped = std::clamp(value01, 0.0, 1.0);
    const QString cid = controlId.trimmed();

    if (cid == QStringLiteral("fader") || cid == QStringLiteral("fader.0"))
    {
        setFader(0, clamped);
        return;
    }
    if (cid.startsWith(QStringLiteral("fader.")))
    {
        bool ok = false;
        const int idx = cid.mid(6).toInt(&ok);
        if (ok)
        {
            setFader(idx, clamped);
            return;
        }
    }

    if (activeDeviceId_ == QStringLiteral("faderport")
        && (cid == QStringLiteral("encoder") || cid == QStringLiteral("encoder.0")))
    {
        const int delta = qRound((clamped - faderPortEncoder01_) * 100.0);
        if (delta != 0)
        {
            publishMockInput(faderPort_.turnEncoder(delta, nowMs()), cid);
        }
        faderPortEncoder01_ = clamped;
        updateWorkspaceValue(cid, clamped);
        updateWorkspaceValue(QStringLiteral("encoder.0"), clamped);
        rebuildFaderPortState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("xtouch-one")
        && (cid == QStringLiteral("encoder") || cid == QStringLiteral("encoder.0")))
    {
        const int targetPos = static_cast<int>(
            std::lround(clamped * static_cast<double>(astro::devices::xtouch_one::kMaxEncoderRingPos)));
        const int delta = targetPos - xTouchOne_.state().encoderRingPos;
        if (delta != 0)
        {
            publishMockInput(xTouchOne_.turnEncoder(delta, nowMs()), cid);
        }
        updateWorkspaceValue(cid, clamped);
        updateWorkspaceValue(QStringLiteral("encoder.0"), clamped);
        rebuildXTouchOneState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("xtouch-compact") && cid.startsWith(QStringLiteral("encoder.")))
    {
        bool ok = false;
        const int idx = cid.mid(8).toInt(&ok);
        if (ok && idx >= 0 && idx < astro::devices::xtouch_compact::kEncoderCount)
        {
            const auto val7 = static_cast<uint8_t>(std::clamp(static_cast<int>(std::lround(clamped * 127.0)), 0, 127));
            publishMockInput(xTouchCompact_.simulateEncoderTurn(idx + 1, val7), cid);
            updateWorkspaceValue(cid, clamped);
            rebuildXTouchCompactState();
            return;
        }
    }

    if (activeDeviceId_ == QStringLiteral("bcr2000"))
    {
        const auto val7 = static_cast<uint8_t>(std::clamp(static_cast<int>(std::lround(clamped * 127.0)), 0, 127));
        if (cid.startsWith(QStringLiteral("topEncoder.")))
        {
            bool ok = false;
            const int idx = cid.mid(11).toInt(&ok);
            if (ok && idx >= 0 && idx < astro::devices::bcr2000::kTopEncoderPerGroupCount)
            {
                publishMockInput(bcr2000_.simulateTopEncoderTurn(idx + 1, val7), cid);
                updateWorkspaceValue(cid, clamped);
                rebuildBcr2000State();
                return;
            }
        }
        else if (cid.startsWith(QStringLiteral("lowerEncoder.")))
        {
            bool ok = false;
            const int idx = cid.mid(13).toInt(&ok);
            if (ok && idx >= 0 && idx < astro::devices::bcr2000::kLowerEncoderCount)
            {
                publishMockInput(bcr2000_.simulateLowerEncoderTurn(idx + 1, val7), cid);
                updateWorkspaceValue(cid, clamped);
                rebuildBcr2000State();
                return;
            }
        }
    }

    if (activeDeviceId_ == QStringLiteral("command8") && cid.startsWith(QStringLiteral("encoder.")))
    {
        bool ok = false;
        const int idx = cid.mid(8).toInt(&ok);
        if (ok && idx >= 0 && idx < astro::devices::command8::kStripCount)
        {
            const double cur = command8_.state().encoderValues01[static_cast<std::size_t>(idx)];
            const int steps = static_cast<int>(std::lround((clamped - cur) / 0.04));
            if (steps != 0)
            {
                publishMockInput(command8_.turnEncoder(idx, steps, nowMs()), cid);
            }
            updateWorkspaceValue(cid, clamped);
            rebuildCommand8State();
            return;
        }
    }

    updateWorkspaceValue(cid, clamped);
}

void ConsoleAppController::sendCommand8Heartbeat()
{
    if (activeDeviceId_ != QStringLiteral("command8") || !canSendOutput())
    {
        return;
    }
    const qint64 ts = nowMs();
    const auto res = command8_.applyFeedback(
        astro::devices::command8::Command8FeedbackCommand::makeHeartbeat(),
        /*isRemote=*/false,
        ts);
    for (const QByteArray& msg : res.messages)
    {
        (void)sendHardwareBytesIfAllowed(msg, QStringLiteral("C8 Heartbeat (90 00 7F)"));
    }
    rebuildCommand8State();
}

void ConsoleAppController::setCommand8LcdCell(int row, int stripIndex, const QString& text)
{
    if (activeDeviceId_ != QStringLiteral("command8") || !canSendOutput())
    {
        return;
    }
    const qint64 ts = nowMs();
    const auto res = command8_.applyFeedback(
        astro::devices::command8::Command8FeedbackCommand::makeLcdCell(row, stripIndex, text),
        /*isRemote=*/false,
        ts);
    for (const QByteArray& msg : res.messages)
    {
        (void)sendHardwareBytesIfAllowed(
            msg,
            QStringLiteral("C8 LCD %1.%2 -> '%3'")
                .arg(row == 0 ? QStringLiteral("top") : QStringLiteral("bot"))
                .arg(stripIndex + 1)
                .arg(astro::devices::command8::formatLcdCellText(text).trimmed()));
    }
    rebuildCommand8State();
}

void ConsoleAppController::updateCommand8HeartbeatTimer()
{
    const bool shouldRun = (activeDeviceId_ == QStringLiteral("command8"))
        && (mode_ == QStringLiteral("hardware"))
        && canSendOutput();
    if (shouldRun)
    {
        if (!command8HeartbeatTimer_.isActive())
        {
            command8HeartbeatTimer_.start();
            sendCommand8Heartbeat();
        }
    }
    else
    {
        command8HeartbeatTimer_.stop();
    }
}

void ConsoleAppController::syncSafetyToSimulators()
{
    // Background Mock devices remain independent of the selected tab's power.
    const bool effListen = mode_ == QStringLiteral("hardware") && !canSendOutput();
    const bool allowLocalMotor = !effListen;

    faderPort_.setListenOnly(effListen);
    faderPort_.setMotorRecallEnabled(allowLocalMotor);

    xTouchOne_.setListenOnly(effListen);
    xTouchOne_.setMotorRecallEnabled(allowLocalMotor);

    xTouchCompact_.setListenOnly(effListen);
    xTouchCompact_.setMotorRecallEnabled(allowLocalMotor);

    bcr2000_.setListenOnly(effListen);
    bcr2000_.feedbackController().setHardwareOutputMode(
        effListen
            ? astro::devices::bcr2000::HardwareOutputMode::Observe
            : astro::devices::bcr2000::HardwareOutputMode::Write);
    bcr2000_.feedbackController().setDisplayPermission(!effListen);

    command8_.setListenOnly(effListen);
    command8_.setMotorRecallEnabled(allowLocalMotor);

    mirabox_.setListenOnly(effListen);
}

void ConsoleAppController::loadDeviceWorkspace(const QString& deviceId)
{
    astro::workspace::ConsoleWorkspaceProfile profile;
    if (deviceId == QStringLiteral("faderport"))
    {
        profile = astro::devices::faderport::makeFaderPortWorkspaceProfile();
    }
    else if (deviceId == QStringLiteral("xtouch-one"))
    {
        profile = astro::devices::xtouch_one::makeXTouchOneWorkspaceProfile();
    }
    else if (deviceId == QStringLiteral("xtouch-compact"))
    {
        profile = astro::devices::xtouch_compact::makeXTouchCompactWorkspaceProfile();
    }
    else if (deviceId == QStringLiteral("command8"))
    {
        profile = astro::devices::command8::makeCommand8WorkspaceProfile();
    }
    else if (deviceId == QStringLiteral("mirabox-m18"))
    {
        profile = astro::devices::mirabox_m18::makeMiraboxM18WorkspaceProfile();
    }
    else
    {
        profile = astro::devices::bcr2000::makeBCR2000WorkspaceProfile();
    }

    workspace_.setProfile(profile, /*resetToDefaults=*/true);

    if (savedConfigurations_.contains(deviceId))
    {
        (void)workspace_.setConfiguration(savedConfigurations_.value(deviceId));
    }
    if (savedValues_.contains(deviceId))
    {
        const auto& vals = savedValues_.value(deviceId);
        for (auto it = vals.constBegin(); it != vals.constEnd(); ++it)
        {
            (void)workspace_.setValue(it.key(), it.value());
        }
    }

    rebuildParameterList();
    rebuildWorkspaceLists();
}

void ConsoleAppController::saveDeviceWorkspaceSnapshot()
{
    savedConfigurations_.insert(activeDeviceId_, workspace_.configuration());
    savedValues_.insert(activeDeviceId_, workspace_.currentValues());
}

void ConsoleAppController::updateWorkspaceValue(const QString& key, double value01, bool rebuildParams)
{
    if (!std::isfinite(value01))
    {
        return;
    }
    (void)workspace_.setValue(key, value01);
    if (rebuildParams)
    {
        if (activeTab_ == QStringLiteral("parameters"))
        {
            parameterListDirty_ = false;
            rebuildParameterList();
        }
        else
        {
            parameterListDirty_ = true;
        }
    }
}

void ConsoleAppController::rebuildAllDeviceStates()
{
    rebuildFaderPortState();
    rebuildXTouchOneState();
    rebuildXTouchCompactState();
    rebuildBcr2000State();
    rebuildCommand8State();
    rebuildMiraboxState();
}

void ConsoleAppController::rebuildDeviceState(const QString& deviceId)
{
    if (deviceId == QStringLiteral("faderport"))
    {
        rebuildFaderPortState();
    }
    else if (deviceId == QStringLiteral("xtouch-one"))
    {
        rebuildXTouchOneState();
    }
    else if (deviceId == QStringLiteral("xtouch-compact"))
    {
        rebuildXTouchCompactState();
    }
    else if (deviceId == QStringLiteral("bcr2000"))
    {
        rebuildBcr2000State();
    }
    else if (deviceId == QStringLiteral("command8"))
    {
        rebuildCommand8State();
    }
    else if (deviceId == QStringLiteral("mirabox-m18"))
    {
        rebuildMiraboxState();
    }
}

void ConsoleAppController::rebuildFaderPortState()
{
    const auto& st = faderPort_.state();
    QVariantList buttons;
    const auto& catalog = astro::devices::faderport::buttonCatalog();
    buttons.reserve(static_cast<qsizetype>(catalog.size()));
    for (const auto& info : catalog)
    {
        const bool pressed = st.buttonStates.value(info.button, false);
        const auto ledState = st.buttonLedStates.value(
            info.button, astro::devices::faderport::FaderPortLedState::Off);
        const bool ledOn = (ledState != astro::devices::faderport::FaderPortLedState::Off);
        const auto rgb = st.buttonRgbColors.value(info.button, {});
        buttons.append(QVariantMap{
            {QStringLiteral("id"), info.id},
            {QStringLiteral("label"), info.label},
            {QStringLiteral("pressed"), pressed},
            {QStringLiteral("ledOn"), ledOn},
            {QStringLiteral("rgbHex"), formatRgbHex(rgb, ledOn)},
            {QStringLiteral("hasRgb"), info.hasRgbLed}
        });
    }

    faderPortState_ = QVariantMap{
        {QStringLiteral("faderPosition"), st.faderPosition01},
        {QStringLiteral("faderTarget"), st.faderTarget01},
        {QStringLiteral("faderTouched"), st.faderTouched},
        {QStringLiteral("encoderValue"), faderPortEncoder01_},
        {QStringLiteral("buttons"), buttons}
    };
    emit faderPortStateChanged();
    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        if (!selectedControlId_.isEmpty())
        {
            rebuildSelectedControlInfo();
            emit selectedControlChanged();
        }
        emit deviceStateChanged();
    }
}

void ConsoleAppController::rebuildXTouchOneState()
{
    const auto& st = xTouchOne_.state();
    QString sevenSeg;
    sevenSeg.reserve(astro::devices::xtouch_one::kSevenSegDigitCount);
    for (char ch : st.sevenSegText)
    {
        sevenSeg.append(QLatin1Char(ch));
    }
    if (physicalSession() && sevenSeg.trimmed().isEmpty())
    {
        sevenSeg = QStringLiteral("001 01 00 00");
    }

    QString topLine = st.lcdTopLine;
    if (physicalSession() && topLine.trimmed().isEmpty())
    {
        topLine = QStringLiteral("CH 01  ");
    }
    QString bottomLine = st.lcdBottomLine;
    if (physicalSession() && bottomLine.trimmed().isEmpty())
    {
        bottomLine = QStringLiteral("MCU RDY");
    }

    QVariantList buttons;
    const auto& catalog = astro::devices::xtouch_one::buttonCatalog();
    buttons.reserve(static_cast<qsizetype>(catalog.size()));
    for (const auto& info : catalog)
    {
        const bool pressed = st.buttonStates.value(info.button, false);
        const auto ledState = st.buttonLeds.value(
            info.button, astro::devices::xtouch_one::XTouchOneLedState::Off);
        const bool ledOn = (ledState != astro::devices::xtouch_one::XTouchOneLedState::Off);
        buttons.append(QVariantMap{
            {QStringLiteral("id"), info.id},
            {QStringLiteral("label"), info.label},
            {QStringLiteral("pressed"), pressed},
            {QStringLiteral("ledOn"), ledOn}
        });
    }

    xTouchOneState_ = QVariantMap{
        {QStringLiteral("faderPosition"), st.faderPosition01},
        {QStringLiteral("faderTarget"), st.faderTarget01},
        {QStringLiteral("faderTouched"), st.faderTouched},
        {QStringLiteral("encoderRing"), st.encoderRingPos},
        {QStringLiteral("jogAngle"), xTouchOneJogAngle_},
        {QStringLiteral("sevenSegText"), sevenSeg},
        {QStringLiteral("lcdTopLine"), topLine},
        {QStringLiteral("lcdBottomLine"), bottomLine},
        {QStringLiteral("lcdColorHex"), xTouchOneLcdColorHex(st.lcdColorIndex)},
        {QStringLiteral("meterLevel"), st.meterLevel},
        {QStringLiteral("buttons"), buttons}
    };
    emit xTouchOneStateChanged();
    if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
        if (!selectedControlId_.isEmpty())
        {
            rebuildSelectedControlInfo();
            emit selectedControlChanged();
        }
        emit deviceStateChanged();
    }
}

void ConsoleAppController::rebuildXTouchCompactState()
{
    const auto& st = xTouchCompact_.state();

    QString activeLayerStr = QStringLiteral("Unknown");
    const auto displayLayer = (st.observedLayer != astro::devices::xtouch_compact::Layer::Unknown)
        ? st.observedLayer
        : (mode_ == QStringLiteral("mock") ? st.desiredLayer : st.observedLayer);
    if (displayLayer == astro::devices::xtouch_compact::Layer::LayerA)
    {
        activeLayerStr = QStringLiteral("A");
    }
    else if (displayLayer == astro::devices::xtouch_compact::Layer::LayerB)
    {
        activeLayerStr = QStringLiteral("B");
    }

    QVariantList faders;
    faders.reserve(astro::devices::xtouch_compact::kFaderCount);
    for (int i = 0; i < astro::devices::xtouch_compact::kFaderCount; ++i)
    {
        const auto idx = static_cast<std::size_t>(i);
        faders.append(QVariantMap{
            {QStringLiteral("index"), i},
            {QStringLiteral("label"), i < 8 ? QStringLiteral("CH %1").arg(i + 1) : QStringLiteral("MAIN")},
            {QStringLiteral("position"), static_cast<double>(st.faderValues[idx]) / 127.0},
            {QStringLiteral("target"), static_cast<double>(st.faderTargets[idx]) / 127.0},
            {QStringLiteral("touched"), st.faderTouched[idx]}
        });
    }

    QVariantList encoders;
    encoders.reserve(astro::devices::xtouch_compact::kEncoderCount);
    for (int i = 0; i < astro::devices::xtouch_compact::kEncoderCount; ++i)
    {
        const auto idx = static_cast<std::size_t>(i);
        encoders.append(QVariantMap{
            {QStringLiteral("index"), i},
            {QStringLiteral("label"), QStringLiteral("E%1").arg(i + 1)},
            {QStringLiteral("value"), static_cast<double>(st.encoderValues[idx]) / 127.0},
            {QStringLiteral("ringValue"), mode_ == QStringLiteral("mock")
                ? static_cast<int>(st.encoderRings[idx].encodedValue().value_or(0)) : -1},
            {QStringLiteral("ringStyle"), xTouchCompactRingStyleName(st.encoderRingStyles[idx])}
        });
    }

    QVariantList buttons;
    buttons.reserve(astro::devices::xtouch_compact::kButtonCount);
    for (int i = 0; i < astro::devices::xtouch_compact::kButtonCount; ++i)
    {
        const auto idx = static_cast<std::size_t>(i);
        const bool ledOn = (st.buttonLeds[idx] != astro::devices::xtouch_compact::ButtonLight::Off);
        buttons.append(QVariantMap{
            {QStringLiteral("index"), i},
            {QStringLiteral("id"), QStringLiteral("button.%1").arg(i)},
            {QStringLiteral("label"), xTouchCompactButtonLabel(i)},
            {QStringLiteral("pressed"), st.buttonPressed[idx]},
            {QStringLiteral("ledOn"), ledOn}
        });
    }

    xTouchCompactState_ = QVariantMap{
        {QStringLiteral("activeLayer"), activeLayerStr},
        {QStringLiteral("layerMismatch"), st.layerMismatch},
        {QStringLiteral("faders"), faders},
        {QStringLiteral("encoders"), encoders},
        {QStringLiteral("buttons"), buttons}
    };
    emit xTouchCompactStateChanged();
    if (activeDeviceId_ == QStringLiteral("xtouch-compact"))
    {
        if (!selectedControlId_.isEmpty())
        {
            rebuildSelectedControlInfo();
            emit selectedControlChanged();
        }
        emit deviceStateChanged();
    }
}

void ConsoleAppController::rebuildBcr2000State()
{
    const auto& st = bcr2000_.state();

    QVariantList topEncoders;
    topEncoders.reserve(astro::devices::bcr2000::kTopEncoderPerGroupCount);
    for (int i = 0; i < astro::devices::bcr2000::kTopEncoderPerGroupCount; ++i)
    {
        const int logicalZero = st.activeGroup * astro::devices::bcr2000::kTopEncoderPerGroupCount + i;
        const uint8_t val = st.topEncoderValues[static_cast<std::size_t>(logicalZero)];
        const auto ringMode = st.encoderRingModes[static_cast<std::size_t>(logicalZero)];
        topEncoders.append(QVariantMap{
            {QStringLiteral("index"), i},
            {QStringLiteral("label"), QStringLiteral("G%1·E%2").arg(st.activeGroup + 1).arg(i + 1)},
            {QStringLiteral("value"), static_cast<double>(val) / 127.0},
            {QStringLiteral("pushed"), st.topPushStates[static_cast<std::size_t>(i)]},
            {QStringLiteral("ringMode"), astro::devices::bcr2000::ledRingModeToString(ringMode)}
        });
    }

    QVariantList lowerEncoders;
    lowerEncoders.reserve(astro::devices::bcr2000::kLowerEncoderCount);
    for (int i = 0; i < astro::devices::bcr2000::kLowerEncoderCount; ++i)
    {
        const uint8_t val = st.lowerEncoderValues[static_cast<std::size_t>(i)];
        const int logicalRingIdx = astro::devices::bcr2000::kTopEncoderLogicalCount + i;
        const auto ringMode = st.encoderRingModes[static_cast<std::size_t>(logicalRingIdx)];
        lowerEncoders.append(QVariantMap{
            {QStringLiteral("index"), astro::devices::bcr2000::kTopEncoderPerGroupCount + i},
            {QStringLiteral("label"), QStringLiteral("R%1·E%2").arg(i / 8 + 1).arg(i % 8 + 1)},
            {QStringLiteral("value"), static_cast<double>(val) / 127.0},
            {QStringLiteral("ringMode"), astro::devices::bcr2000::ledRingModeToString(ringMode)}
        });
    }

    QVariantList buttons;
    buttons.reserve(astro::devices::bcr2000::kButtonCount);
    for (int i = 0; i < astro::devices::bcr2000::kButtonCount; ++i)
    {
        const auto idx = static_cast<std::size_t>(i);
        const bool ledOn = astro::devices::bcr2000::isButtonLedLit(st.buttonLeds[idx]);
        buttons.append(QVariantMap{
            {QStringLiteral("index"), i},
            {QStringLiteral("id"), QStringLiteral("button.%1").arg(i)},
            {QStringLiteral("label"), i < 16 ? QStringLiteral("B%1").arg(i + 1) : QStringLiteral("U%1").arg(i - 15)},
            {QStringLiteral("pressed"), st.buttonStates[idx]},
            {QStringLiteral("ledOn"), ledOn}
        });
    }

    QString display = st.sevenSegText.left(4);
    while (display.size() < 4)
    {
        display.append(QLatin1Char(' '));
    }

    bcr2000State_ = QVariantMap{
        {QStringLiteral("activeGroup"), st.activeGroup},
        {QStringLiteral("displayText"), display},
        {QStringLiteral("presetName"), st.presetName.isEmpty() ? QStringLiteral("Default Preset") : st.presetName},
        {QStringLiteral("topEncoders"), topEncoders},
        {QStringLiteral("lowerEncoders"), lowerEncoders},
        {QStringLiteral("buttons"), buttons}
    };
    emit bcr2000StateChanged();
    if (activeDeviceId_ == QStringLiteral("bcr2000"))
    {
        if (!selectedControlId_.isEmpty())
        {
            rebuildSelectedControlInfo();
            emit selectedControlChanged();
        }
        emit deviceStateChanged();
    }
}

void ConsoleAppController::rebuildCommand8State()
{
    using namespace astro::devices::command8;
    const auto& st = command8_.state();

    QVariantList strips;
    strips.reserve(kStripCount);
    for (int s = 0; s < kStripCount; ++s)
    {
        const auto idx = static_cast<std::size_t>(s);
        const QString selId = stripSelectControlId(s);
        const QString soloId = stripSoloControlId(s);
        const QString muteId = stripMuteControlId(s);
        strips.append(QVariantMap{
            {QStringLiteral("index"), s},
            {QStringLiteral("label"), QStringLiteral("CH %1").arg(s + 1)},
            {QStringLiteral("faderPosition"), st.faderPositions01[idx]},
            {QStringLiteral("faderTarget"), st.faderTargets01[idx]},
            {QStringLiteral("faderTouched"), st.faderTouched[idx]},
            {QStringLiteral("encoderValue"), st.encoderValues01[idx]},
            {QStringLiteral("ringMask"), static_cast<int>(st.encoderRingMasks[idx])},
            {QStringLiteral("meterLevel"), static_cast<int>(st.meterLevels[idx])},
            {QStringLiteral("lcdTop"), st.lcdTopCells[idx]},
            {QStringLiteral("lcdBottom"), st.lcdBottomCells[idx]},
            {QStringLiteral("selectId"), selId},
            {QStringLiteral("soloId"), soloId},
            {QStringLiteral("muteId"), muteId},
            {QStringLiteral("selectPressed"), st.buttonStates.value(selId, false)},
            {QStringLiteral("selectLedOn"), st.buttonLedStates.value(selId, false)},
            {QStringLiteral("selectGreenLedOn"), st.stripSelectGreenLeds[idx]},
            {QStringLiteral("soloPressed"), st.buttonStates.value(soloId, false)},
            {QStringLiteral("soloLedOn"), st.buttonLedStates.value(soloId, false)},
            {QStringLiteral("mutePressed"), st.buttonStates.value(muteId, false)},
            {QStringLiteral("muteLedOn"), st.buttonLedStates.value(muteId, false)},
            {QStringLiteral("recArmLedOn"), st.stripRecArmLeds[idx]},
        });
    }

    QVariantList buttons;
    const auto& catalog = buttonCatalog();
    buttons.reserve(static_cast<qsizetype>(catalog.size()));
    for (const auto& info : catalog)
    {
        buttons.append(QVariantMap{
            {QStringLiteral("id"), info.id},
            {QStringLiteral("label"), info.label},
            {QStringLiteral("stripIndex"), info.stripIndex},
            {QStringLiteral("pressed"), st.buttonStates.value(info.id, false)},
            {QStringLiteral("hasLed"), info.hasLed},
            {QStringLiteral("ledOn"), st.buttonLedStates.value(info.id, false)},
            {QStringLiteral("accentHex"), info.accentHex},
        });
    }

    command8State_ = QVariantMap{
        {QStringLiteral("online"), st.online},
        {QStringLiteral("connected"), st.connected},
        {QStringLiteral("strips"), strips},
        {QStringLiteral("buttons"), buttons},
    };
    emit command8StateChanged();
    if (activeDeviceId_ == QStringLiteral("command8"))
    {
        if (!selectedControlId_.isEmpty())
        {
            rebuildSelectedControlInfo();
            emit selectedControlChanged();
        }
        emit deviceStateChanged();
    }
}

void ConsoleAppController::rebuildParameterList()
{
    QVariantList params;
    const bool isHw = physicalSession();

    astro::plugins::ControlProfile profile;
    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        profile = astro::devices::faderport::makeFaderPortControlProfile(isHw);
    }
    else if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
        profile = astro::devices::xtouch_one::makeXTouchOneControlProfile(isHw);
    }
    else if (activeDeviceId_ == QStringLiteral("xtouch-compact"))
    {
        profile = astro::devices::xtouch_compact::makeXTouchCompactControlProfile();
    }
    else if (activeDeviceId_ == QStringLiteral("command8"))
    {
        profile = astro::devices::command8::makeCommand8ControlProfile(isHw);
    }
    else if (activeDeviceId_ == QStringLiteral("mirabox-m18"))
    {
        profile = astro::devices::mirabox_m18::makeMiraboxM18ControlProfile(isHw);
    }
    else
    {
        profile = astro::devices::bcr2000::makeBCR2000ControlProfile(canSendOutput());
    }

    const auto& liveValues = workspace_.currentValues();
    params.reserve(profile.controls.size());
    for (const auto& ctrl : profile.controls)
    {
        double val = liveValues.value(ctrl.id, 0.0);
        if (ctrl.id == QStringLiteral("fader") || ctrl.id == QStringLiteral("fader.0"))
        {
            if (activeDeviceId_ == QStringLiteral("faderport"))
            {
                val = faderPort_.state().faderPosition01;
            }
            else if (activeDeviceId_ == QStringLiteral("xtouch-one"))
            {
                val = xTouchOne_.state().faderPosition01;
            }
        }
        else if (ctrl.id == QStringLiteral("encoder") || ctrl.id == QStringLiteral("encoder.0"))
        {
            if (activeDeviceId_ == QStringLiteral("faderport"))
            {
                val = faderPortEncoder01_;
            }
            else if (activeDeviceId_ == QStringLiteral("xtouch-one"))
            {
                val = static_cast<double>(xTouchOne_.state().encoderRingPos)
                    / static_cast<double>(astro::devices::xtouch_one::kMaxEncoderRingPos);
            }
        }
        const QString kindStr = astro::plugins::toQString(ctrl.inputKind);
        const bool isContinuous = (ctrl.inputKind != astro::plugins::ControlInputKind::Button);
        const bool writable = (mode_ == QStringLiteral("mock"))
            ? connected() && isContinuous
            : (isHw && ctrl.acceptsInput.value_or(false) && canSendOutput());
        const QString label = ctrl.mapping.has_value() && !ctrl.mapping->id.isEmpty()
            ? ctrl.mapping->id
            : ctrl.id;
        params.append(QVariantMap{
            {QStringLiteral("id"), ctrl.id},
            {QStringLiteral("label"), label},
            {QStringLiteral("value"), val},
            {QStringLiteral("kind"), kindStr},
            {QStringLiteral("writable"), writable}
        });
    }

    parameterListDirty_ = false;
    parameterList_ = std::move(params);
    emit parameterListChanged();
}

void ConsoleAppController::rebuildWorkspaceLists()
{
    QVariantList bindings;
    for (const auto& b : workspace_.bindings())
    {
        bindings.append(QVariantMap{
            {QStringLiteral("controlId"), b.controlId},
            {QStringLiteral("parameterId"), b.parameterId},
            {QStringLiteral("label"), b.label}
        });
    }
    workspaceBindings_ = std::move(bindings);

    QVariantList scenes;
    for (const auto& s : workspace_.scenes())
    {
        scenes.append(QVariantMap{
            {QStringLiteral("id"), s.id},
            {QStringLiteral("name"), s.name}
        });
    }
    workspaceScenes_ = std::move(scenes);

    emit workspaceChanged();
}

void ConsoleAppController::rebuildAgentSlots()
{
    QVariantList slotsOut;
    if (agentPlugin_.has_value())
    {
        const auto& slotsVec = agentPlugin_->agentSlots();
        slotsOut.reserve(slotsVec.size());
        for (const auto& slot : slotsVec)
        {
            const uint8_t ledVal = astro::devices::bcr2000::agentIndicatorValue(slot.state);
            slotsOut.append(QVariantMap{
                {QStringLiteral("index"), slot.id - 1},
                {QStringLiteral("state"), astro::plugins::toQString(slot.state)},
                {QStringLiteral("label"), QStringLiteral("Agent %1").arg(slot.id)},
                {QStringLiteral("ledValue"), static_cast<int>(ledVal)}
            });
        }
    }
    agentSlots_ = std::move(slotsOut);
    emit agentSlotsChanged();
}

void ConsoleAppController::appendMidiLog(
    const QString& direction,
    const QByteArray& bytes,
    const QString& summary,
    bool emitSignals,
    const QString& sourceId)
{
    const bool simulation = !physicalSession();
    const QString label = simulation ? QStringLiteral("[simulation] %1").arg(summary) : summary;
    const qint64 ts = nowMs();
    const QString hex = bytes.isEmpty()
        ? QStringLiteral("--")
        : astro::capture::CaptureRecord::bytesToHex(bytes);

    QVariantMap entry{
        {QStringLiteral("seq"), ++midiLogSeq_},
        {QStringLiteral("time"), QTime::currentTime().toString(QStringLiteral("HH:mm:ss.zzz"))},
        {QStringLiteral("direction"), direction},
        {QStringLiteral("hex"), hex},
        {QStringLiteral("summary"), label},
        {QStringLiteral("source"), simulation ? QStringLiteral("simulation") : QStringLiteral("hardware")},
        {QStringLiteral("deviceId"), sourceId.isEmpty() ? activeDeviceId_ : sourceId}
    };

    midiLog_.push_back(std::move(entry));
    while (midiLog_.size() > kMaxMidiLogEntries)
    {
        midiLog_.pop_front();
    }
    if (emitSignals)
    {
        emit midiLogChanged();
    }
    else
    {
        dirtyMidiLog_ = true;
    }

    if (captureActive_ && !bytes.isEmpty() && (sourceId.isEmpty() || sourceId == activeDeviceId_))
    {
        if (captureWriter_.appendMessage(direction, bytes, ts, label))
        {
            captureRecordCount_ = static_cast<int>(captureWriter_.recordCount());
            if (emitSignals)
            {
                emit captureChanged();
            }
            else
            {
                dirtyCapture_ = true;
            }
        }
    }
}

bool ConsoleAppController::sendHardwareBytesIfAllowed(
    const QByteArray& bytes,
    const QString& summary)
{
    if (bytes.isEmpty())
    {
        return false;
    }

    // Recheck the live transport before every write.
    if (!canSendOutput())
    {
        appendMidiLog(
            QStringLiteral("out"),
            {},
            QStringLiteral("Suppressed (no output): %1").arg(summary));
        return false;
    }

    if (mode_ == QStringLiteral("hardware"))
    {
        if (isMiraboxHardwareActive() || !transport_)
        {
            return false;
        }
        QString err;
        const bool ok = transport_->send(bytes, &err);
        appendMidiLog(
            QStringLiteral("out"),
            bytes,
            ok ? summary : QStringLiteral("%1 [send error: %2]").arg(summary, err));
        return ok;
    }

    // Mock mode: log simulated output without touching physical MIDI transport
    appendMidiLog(QStringLiteral("out"), bytes, summary);
    return true;
}

void ConsoleAppController::drainHardwareMidiQueue()
{
    std::vector<astro::midi::MIDIMessage> batch;
    {
        std::lock_guard lock(receiver_->mutex);
        batch.swap(receiver_->pending);
    }
    if (batch.empty())
    {
        return;
    }

    const auto session = receiver_;
    for (const auto& msg : batch)
    {
        if (receiver_ != session || msg.endpointId != selectedInputEndpointId_)
        {
            continue;
        }
        handleHardwareMidiMessage(msg, /*deferUiFlush=*/true);
    }
    scheduleHardwareUiFlush();
}

void ConsoleAppController::scheduleHardwareUiFlush()
{
    if (!dirtyDeviceState_ && !dirtyActiveDevice_ && !dirtyParameters_ && !dirtyMidiLog_ && !dirtyCapture_)
    {
        return;
    }

    const qint64 now = nowMs();
    if (now - lastHardwareUiFlushMs_ >= 16)
    {
        hardwareUiFlushTimer_.stop();
        flushHardwareUiUpdates();
    }
    else if (!hardwareUiFlushTimer_.isActive())
    {
        const int remaining = static_cast<int>(std::clamp<qint64>(16 - (now - lastHardwareUiFlushMs_), 1, 16));
        hardwareUiFlushTimer_.start(remaining);
    }
}

void ConsoleAppController::flushHardwareUiUpdates()
{
    lastHardwareUiFlushMs_ = nowMs();

    const bool flushDevice = dirtyDeviceState_;
    const bool flushActive = dirtyActiveDevice_;
    const bool flushParams = dirtyParameters_;
    const bool flushMidi = dirtyMidiLog_;
    const bool flushCapture = dirtyCapture_;

    dirtyDeviceState_ = false;
    dirtyActiveDevice_ = false;
    dirtyParameters_ = false;
    dirtyMidiLog_ = false;
    dirtyCapture_ = false;

    if (flushActive)
    {
        emit activeDeviceChanged();
    }
    if (flushDevice)
    {
        rebuildDeviceState(activeDeviceId_);
    }
    if (flushParams)
    {
        if (activeTab_ == QStringLiteral("parameters"))
        {
            parameterListDirty_ = false;
            rebuildParameterList();
        }
        else
        {
            parameterListDirty_ = true;
        }
    }
    if (flushMidi)
    {
        emit midiLogChanged();
    }
    if (flushCapture)
    {
        emit captureChanged();
    }
}

void ConsoleAppController::scheduleBcrPulseRelease(
    astro::devices::bcr2000::Section section,
    int groupOrRow,
    int index)
{
    static constexpr qint64 kPulseVisualHoldMs = 180;
    const qint64 now = nowMs();
    const qint64 releaseAt = now + kPulseVisualHoldMs;

    bool updated = false;
    for (auto& item : pendingBcrPulses_)
    {
        if (item.section == section && item.groupOrRow == groupOrRow && item.index == index)
        {
            item.releaseAtMs = releaseAt;
            updated = true;
            break;
        }
    }
    if (!updated)
    {
        pendingBcrPulses_.append(PendingBcrPulse{section, groupOrRow, index, releaseAt});
    }

    qint64 earliest = releaseAt;
    for (const auto& item : pendingBcrPulses_)
    {
        earliest = std::min(earliest, item.releaseAtMs);
    }
    const int delay = static_cast<int>(std::clamp<qint64>(earliest - now, 10, kPulseVisualHoldMs));
    bcrPulseTimer_.start(delay);
}

void ConsoleAppController::releaseExpiredBcrPulses()
{
    if (pendingBcrPulses_.isEmpty())
    {
        return;
    }

    const qint64 now = nowMs();
    bool anyCleared = false;
    qint64 nextDue = std::numeric_limits<qint64>::max();

    QVector<PendingBcrPulse> remaining;
    remaining.reserve(pendingBcrPulses_.size());
    for (const auto& item : pendingBcrPulses_)
    {
        if (item.releaseAtMs <= now)
        {
            if (bcr2000_.clearPulsePress(item.section, item.groupOrRow, item.index))
            {
                anyCleared = true;
            }
            if (item.section == astro::devices::bcr2000::Section::Button && item.groupOrRow >= 1 && item.index >= 1)
            {
                const int flat = (item.groupOrRow - 1) * astro::devices::bcr2000::kTopButtonPerRowCount
                    + (item.index - 1);
                updateWorkspaceValue(QStringLiteral("button.%1").arg(flat), 0.0, false);
                updateWorkspaceValue(
                    QStringLiteral("button.%1.%2").arg(item.groupOrRow).arg(item.index), 0.0, false);
            }
            else if (item.section == astro::devices::bcr2000::Section::PushEncoderButton
                     && item.groupOrRow >= 1 && item.index >= 1)
            {
                updateWorkspaceValue(
                    QStringLiteral("pushEncoderButton.%1.%2").arg(item.groupOrRow).arg(item.index),
                    0.0,
                    false);
            }
        }
        else
        {
            nextDue = std::min(nextDue, item.releaseAtMs);
            remaining.append(item);
        }
    }

    pendingBcrPulses_ = std::move(remaining);
    if (!pendingBcrPulses_.isEmpty() && nextDue < std::numeric_limits<qint64>::max())
    {
        const int delay = static_cast<int>(std::clamp<qint64>(nextDue - now, 10, 180));
        bcrPulseTimer_.start(delay);
    }

    if (anyCleared)
    {
        rebuildBcr2000State();
        if (activeTab_ == QStringLiteral("parameters"))
        {
            parameterListDirty_ = false;
            rebuildParameterList();
        }
        else
        {
            parameterListDirty_ = true;
        }
    }
}

void ConsoleAppController::handleHardwareMidiMessage(
    const astro::midi::MIDIMessage& message,
    bool deferUiFlush)
{
    if (mode_ != QStringLiteral("hardware") || message.data.isEmpty())
    {
        return;
    }

    const qint64 ts = message.timestampMs > 0 ? message.timestampMs : nowMs();
    QString summary = QStringLiteral("HW MIDI (%1 bytes)").arg(message.data.size());
    bool stateChanged = false;
    bool activeInfoChanged = false;
    bool workspaceChanged = false;

    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        if (const auto ev = faderPort_.applyIncomingMIDI(message.data, ts))
        {
            if (ev->kind == astro::devices::faderport::FaderPortDecodedEvent::Kind::EncoderTurn)
            {
                faderPortEncoder01_ = std::clamp(
                    faderPortEncoder01_ + static_cast<double>(ev->relativeDelta) * 0.02, 0.0, 1.0);
                updateWorkspaceValue(ev->controlId, faderPortEncoder01_, false);
                updateWorkspaceValue(QStringLiteral("encoder.0"), faderPortEncoder01_, false);
                workspaceChanged = true;
            }
            else if (ev->kind == astro::devices::faderport::FaderPortDecodedEvent::Kind::FaderMove)
            {
                updateWorkspaceValue(ev->controlId, ev->normalizedValue, false);
                updateWorkspaceValue(QStringLiteral("fader.0"), ev->normalizedValue, false);
                workspaceChanged = true;
            }
            else if (ev->kind == astro::devices::faderport::FaderPortDecodedEvent::Kind::Button
                     || ev->kind == astro::devices::faderport::FaderPortDecodedEvent::Kind::FootSwitch
                     || ev->kind == astro::devices::faderport::FaderPortDecodedEvent::Kind::FaderTouch)
            {
                updateWorkspaceValue(ev->controlId, ev->pressed ? 1.0 : 0.0, false);
                workspaceChanged = true;
            }
            summary = QStringLiteral("FP2 HW %1").arg(ev->controlId);
            stateChanged = true;
        }
    }
    else if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
        const auto prevProtoMode = xTouchOne_.protocolMode();
        if (const auto ev = xTouchOne_.applyIncomingMIDI(message.data, ts))
        {
            if (ev->kind == astro::devices::xtouch_one::XTouchOneDecodedEvent::Kind::JogTurn)
            {
                xTouchOneJogAngle_ = std::fmod(
                    xTouchOneJogAngle_ + static_cast<double>(ev->relativeDelta) * 15.0, 360.0);
                if (xTouchOneJogAngle_ < 0.0)
                {
                    xTouchOneJogAngle_ += 360.0;
                }
                updateWorkspaceValue(ev->controlId, xTouchOneJogAngle_ / 360.0, false);
                workspaceChanged = true;
            }
            else if (ev->kind == astro::devices::xtouch_one::XTouchOneDecodedEvent::Kind::EncoderTurn)
            {
                const double encNorm = static_cast<double>(xTouchOne_.state().encoderRingPos)
                    / static_cast<double>(astro::devices::xtouch_one::kMaxEncoderRingPos);
                updateWorkspaceValue(ev->controlId, encNorm, false);
                updateWorkspaceValue(QStringLiteral("encoder.0"), encNorm, false);
                workspaceChanged = true;
            }
            else if (ev->kind == astro::devices::xtouch_one::XTouchOneDecodedEvent::Kind::FaderMove)
            {
                updateWorkspaceValue(ev->controlId, ev->normalizedValue, false);
                updateWorkspaceValue(QStringLiteral("fader.0"), ev->normalizedValue, false);
                workspaceChanged = true;
            }
            else if (ev->kind == astro::devices::xtouch_one::XTouchOneDecodedEvent::Kind::Button
                     || ev->kind == astro::devices::xtouch_one::XTouchOneDecodedEvent::Kind::FootSwitch
                     || ev->kind == astro::devices::xtouch_one::XTouchOneDecodedEvent::Kind::FaderTouch)
            {
                updateWorkspaceValue(ev->controlId, ev->pressed ? 1.0 : 0.0, false);
                workspaceChanged = true;
            }
            summary = QStringLiteral("XTO HW %1").arg(ev->controlId);
            if (xTouchOne_.protocolMode() != prevProtoMode)
            {
                activeInfoChanged = true;
            }
            stateChanged = true;
        }
    }
    else if (activeDeviceId_ == QStringLiteral("xtouch-compact"))
    {
        const uint8_t prevTxCh = xTouchCompact_.transmitChannel();
        if (const auto ev = connectedToMock_ ? xTouchCompact_.ingestMIDI(message.data)
                                             : xTouchCompact_.ingestHardwareMIDI(message.data))
        {
            const double val01 = static_cast<double>(ev->value) / 127.0;
            summary = QStringLiteral("XTC HW %1").arg(ev->controlId());
            updateWorkspaceValue(ev->controlId(), val01, false);
            if (ev->kind == astro::devices::xtouch_compact::ControlKind::Fader && ev->index >= 1)
            {
                updateWorkspaceValue(QStringLiteral("fader.%1").arg(ev->index - 1), val01, false);
            }
            else if (ev->kind == astro::devices::xtouch_compact::ControlKind::Encoder && ev->index >= 1)
            {
                updateWorkspaceValue(QStringLiteral("encoder.%1").arg(ev->index - 1), val01, false);
            }
            else if (ev->kind == astro::devices::xtouch_compact::ControlKind::Button && ev->index >= 1)
            {
                updateWorkspaceValue(
                    QStringLiteral("button.%1").arg(ev->index - 1),
                    ev->isPressed.value_or(ev->value > 0U) ? 1.0 : 0.0,
                    false);
            }
            if (xTouchCompact_.transmitChannel() != prevTxCh)
            {
                activeInfoChanged = true;
            }
            workspaceChanged = true;
            stateChanged = true;
        }
    }
    else if (activeDeviceId_ == QStringLiteral("bcr2000"))
    {
        if (const auto ev = bcr2000_.ingestMIDI(message.data, ts))
        {
            const double val01 = static_cast<double>(ev->value) / 127.0;
            summary = QStringLiteral("BCR HW %1").arg(ev->controlId());
            updateWorkspaceValue(ev->controlId(), val01, false);
            using astro::devices::bcr2000::Section;
            if (ev->section == Section::PushEncoder && ev->index >= 1)
            {
                updateWorkspaceValue(QStringLiteral("topEncoder.%1").arg(ev->index - 1), val01, false);
            }
            else if (ev->section == Section::Encoder && ev->groupOrRow >= 1 && ev->index >= 1)
            {
                const int flat = (ev->groupOrRow - 1) * astro::devices::bcr2000::kLowerEncoderPerRowCount
                    + (ev->index - 1);
                updateWorkspaceValue(QStringLiteral("lowerEncoder.%1").arg(flat), val01, false);
            }
            else if (ev->section == Section::Button && ev->groupOrRow >= 1 && ev->index >= 1)
            {
                const int flat = (ev->groupOrRow - 1) * astro::devices::bcr2000::kTopButtonPerRowCount
                    + (ev->index - 1);
                updateWorkspaceValue(
                    QStringLiteral("button.%1").arg(flat),
                    ev->isPressed.value_or(ev->value >= astro::devices::bcr2000::kButtonLedThreshold)
                        ? 1.0
                        : 0.0,
                    false);
            }
            else if (ev->section == Section::UserButton && ev->index >= 1)
            {
                updateWorkspaceValue(
                    QStringLiteral("button.%1").arg(astro::devices::bcr2000::kTopButtonCount + (ev->index - 1)),
                    ev->isPressed.value_or(ev->value >= astro::devices::bcr2000::kButtonLedThreshold)
                        ? 1.0
                        : 0.0,
                    false);
            }
            if (ev->isPulse)
            {
                scheduleBcrPulseRelease(ev->section, ev->groupOrRow, ev->index);
            }
            workspaceChanged = true;
            stateChanged = true;
        }
    }
    else if (activeDeviceId_ == QStringLiteral("command8"))
    {
        const bool wasOnline = command8_.state().online;
        if (const auto ev = command8_.applyIncomingMIDI(message.data, ts))
        {
            using astro::devices::command8::Command8DecodedEvent;
            if (ev->kind == Command8DecodedEvent::Kind::Heartbeat)
            {
                summary = QStringLiteral("C8 HW Heartbeat (Online)");
                if (!wasOnline)
                {
                    activeInfoChanged = true;
                }
            }
            else if (ev->kind == Command8DecodedEvent::Kind::FaderMove && ev->stripIndex >= 0)
            {
                updateWorkspaceValue(ev->controlId, ev->normalizedValue, false);
                updateWorkspaceValue(QStringLiteral("fader.%1").arg(ev->stripIndex), ev->normalizedValue, false);
                summary = QStringLiteral("C8 HW %1 (%2)").arg(ev->controlId).arg(ev->raw10Bit);
                workspaceChanged = true;
            }
            else if (ev->kind == Command8DecodedEvent::Kind::EncoderTurn && ev->stripIndex >= 0)
            {
                const double norm = command8_.state().encoderValues01[static_cast<std::size_t>(ev->stripIndex)];
                updateWorkspaceValue(ev->controlId, norm, false);
                updateWorkspaceValue(QStringLiteral("encoder.%1").arg(ev->stripIndex), norm, false);
                summary = QStringLiteral("C8 HW %1 (%2%3)")
                              .arg(ev->controlId, ev->relativeDelta > 0 ? QStringLiteral("+") : QString())
                              .arg(ev->relativeDelta);
                workspaceChanged = true;
            }
            else if (ev->kind == Command8DecodedEvent::Kind::Button
                     || ev->kind == Command8DecodedEvent::Kind::FootSwitch
                     || ev->kind == Command8DecodedEvent::Kind::FaderTouch)
            {
                updateWorkspaceValue(ev->controlId, ev->pressed ? 1.0 : 0.0, false);
                summary = QStringLiteral("C8 HW %1 %2")
                              .arg(ev->controlId, ev->pressed ? QStringLiteral("DOWN") : QStringLiteral("UP"));
                workspaceChanged = true;
            }
            stateChanged = true;
        }
    }

    if (connectedToMock_)
    {
        summary.replace(QStringLiteral("HW"), QStringLiteral("Mock"));
    }
    appendMidiLog(QStringLiteral("in"), message.data, summary, /*emitSignals=*/!deferUiFlush);

    if (deferUiFlush)
    {
        dirtyDeviceState_ = dirtyDeviceState_ || stateChanged;
        dirtyActiveDevice_ = dirtyActiveDevice_ || activeInfoChanged;
        dirtyParameters_ = dirtyParameters_ || workspaceChanged;
    }
    else
    {
        if (activeInfoChanged)
        {
            emit activeDeviceChanged();
        }
        if (stateChanged)
        {
            rebuildDeviceState(activeDeviceId_);
        }
        if (workspaceChanged)
        {
            if (activeTab_ == QStringLiteral("parameters"))
            {
                parameterListDirty_ = false;
                rebuildParameterList();
            }
            else
            {
                parameterListDirty_ = true;
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Mirabox M18 Stream Dock (USB HID keypad)
// ---------------------------------------------------------------------------

void ConsoleAppController::setMiraboxHidTransport(
    std::unique_ptr<astro::devices::mirabox_m18::IMiraboxHidTransport> transport)
{
    closeMiraboxHid();
    miraboxHid_ = std::move(transport);
    if (isMiraboxHardwareActive())
    {
        syncSafetyToSimulators();
        rebuildMiraboxState();
        emit connectionChanged();
    }
}

bool ConsoleAppController::isMiraboxHardwareActive() const
{
    return mode_ == QStringLiteral("hardware") && activeDeviceId_ == QStringLiteral("mirabox-m18");
}

bool ConsoleAppController::connectMiraboxHid()
{
    using namespace astro::devices::mirabox_m18;

    if (!isMiraboxHardwareActive() || connecting_)
    {
        return false;
    }
    QScopedValueRollback guard(connecting_, true);
    closeMiraboxHid();
    const auto session = miraboxSession_;
    if (!miraboxHid_)
    {
        miraboxHid_ = createPlatformMiraboxHidTransport();
    }

    QString error;
    bool ok = false;
    if (!miraboxHid_->isSupported())
    {
        (void)miraboxHid_->open(QString(), &error);
    }
    else
    {
        const auto found = miraboxHid_->enumerate();
        if (found.empty())
        {
            error = QStringLiteral("No Mirabox M18 HID interface detected");
        }
        else
        {
            QPointer<ConsoleAppController> self(this);
            miraboxHid_->setReportCallback([self, session](const QByteArray& report) {
                QMetaObject::invokeMethod(
                    self.data(),
                    [self, session, report]() {
                        if (self && self->miraboxSession_ == session && self->canSendOutput())
                        {
                            self->handleMiraboxReport(report);
                        }
                    },
                    Qt::QueuedConnection);
            });
            miraboxHid_->setRemovalCallback([self, session]() {
                QMetaObject::invokeMethod(
                    self.data(),
                    [self, session]() {
                        if (self && self->miraboxSession_ == session)
                        {
                            self->handleMiraboxRemoval();
                        }
                    },
                    Qt::QueuedConnection);
            });
            ok = miraboxHid_->open(found.front().id, &error);
            if (ok)
            {
                miraboxHidInfo_ = found.front();
            }
        }
    }

    if (ok && !canSendOutput())
    {
        error = QStringLiteral("Mirabox HID identity changed");
        ok = false;
    }
    if (ok)
    {
        miraboxHidNote_.clear();
        mirabox_.setConnected(true);
        syncSafetyToSimulators();
        miraboxReconnectTimer_.stop();
        appendMidiLog(QStringLiteral("note"), {},
                      QStringLiteral("M18 HID opened: %1 %2:%3 SN %4")
                          .arg(miraboxHidInfo_.modelName.isEmpty() ? miraboxHidInfo_.product
                                                                   : miraboxHidInfo_.modelName)
                          .arg(miraboxHidInfo_.vendorId, 4, 16, QLatin1Char('0'))
                          .arg(miraboxHidInfo_.productId, 4, 16, QLatin1Char('0'))
                          .arg(miraboxHidInfo_.serialNumber));
        if (session == miraboxSession_)
        {
            updateMiraboxOutputSession();
        }
    }
    else
    {
        miraboxHidNote_ = QStringLiteral("Mirabox HID open failed: %1").arg(error);
        closeMiraboxHid();
        syncSafetyToSimulators();
        appendMidiLog(QStringLiteral("note"), {}, miraboxHidNote_);
        updateMiraboxReconnectTimer();
    }

    rebuildMiraboxState();
    emit activeDeviceChanged();
    emit connectionChanged();
    return ok && session == miraboxSession_ && canSendOutput();
}

void ConsoleAppController::closeMiraboxHid()
{
    ++miraboxSession_;
    miraboxKeepAliveTimer_.stop();
    miraboxReconnectTimer_.stop();
    if (isMiraboxHardwareActive())
    {
        mirabox_.setConnected(false);
    }
    if (miraboxHid_)
    {
        miraboxHid_->setReportCallback(nullptr);
        miraboxHid_->setRemovalCallback(nullptr);
        miraboxHid_->close();
    }
    miraboxHidInfo_ = {};
}

void ConsoleAppController::handleMiraboxReport(const QByteArray& report)
{
    using namespace astro::devices::mirabox_m18;
    if (!isMiraboxHardwareActive())
    {
        return;
    }
    const auto ev = mirabox_.applyInputReport(report, nowMs(), /*fromHardware=*/true);
    if (!ev.has_value())
    {
        appendMidiLog(QStringLiteral("in"), report.left(16),
                      QStringLiteral("M18 HID report (%1 B, no key event)").arg(report.size()));
        return;
    }
    const auto info = keyInfoByIndex(ev->keyIndex);
    const QString label = info ? info->label : ev->controlId;
    updateWorkspaceValue(ev->controlId, ev->pressed ? 1.0 : 0.0);
    appendMidiLog(QStringLiteral("in"), report.left(11),
                  QStringLiteral("M18 HW %1 %2 (code 0x%3)")
                      .arg(label, ev->pressed ? QStringLiteral("DOWN") : QStringLiteral("UP"))
                      .arg(ev->rawCode, 2, 16, QLatin1Char('0')));

    // Immediate visual confirmation on the physical LCD keycap when pressed in write mode.
    if (ev->pressed && ev->keyIndex >= 0 && ev->keyIndex < kLcdKeyCount && canSendOutput())
    {
        const auto idx = static_cast<std::size_t>(ev->keyIndex);
        const auto& face = mirabox_.state().faces[idx];
        const bool active = mirabox_.state().toggled[idx];
        const QByteArray& jpeg = miraboxKeyImage(ev->keyIndex).jpeg;
        if (!jpeg.isEmpty())
        {
            QString err;
            if (ensureMiraboxHardwareInitialized(&err))
            {
                (void)writeMiraboxReports(
                    mirabox_.setKeyFace(ev->keyIndex, face, jpeg),
                    QStringLiteral("M18 %1 -> %2")
                        .arg(label, active ? QStringLiteral("ON") : QStringLiteral("OFF")),
                    &err);
            }
        }
    }

    rebuildMiraboxState();
}

void ConsoleAppController::handleMiraboxRemoval()
{
    if (activeDeviceId_ != QStringLiteral("mirabox-m18"))
    {
        return;
    }
    closeMiraboxHid();
    syncSafetyToSimulators();
    miraboxHidNote_ = QStringLiteral("Mirabox M18 disconnected (waiting for USB re-attach...)");
    if (mode_ == QStringLiteral("hardware"))
    {
        mirabox_.setConnected(false);
        setMiraboxActionFeedback(QStringLiteral("设备已断开，正在自动等待重连…"), QStringLiteral("warn"));
    }
    appendMidiLog(QStringLiteral("note"), {}, miraboxHidNote_);
    updateMiraboxReconnectTimer();
    rebuildMiraboxState();
    emit activeDeviceChanged();
    emit connectionChanged();
}

void ConsoleAppController::updateMiraboxReconnectTimer()
{
    const bool shouldPoll = isMiraboxHardwareActive() && (!miraboxHid_ || !miraboxHid_->isOpen());
    if (shouldPoll)
    {
        if (!miraboxReconnectTimer_.isActive())
        {
            miraboxReconnectTimer_.start();
        }
    }
    else
    {
        miraboxReconnectTimer_.stop();
    }
}

void ConsoleAppController::pollMiraboxReconnect()
{
    if (!isMiraboxHardwareActive() || (miraboxHid_ && miraboxHid_->isOpen()))
    {
        miraboxReconnectTimer_.stop();
        return;
    }
    if (!miraboxHid_)
    {
        miraboxHid_ = astro::devices::mirabox_m18::createPlatformMiraboxHidTransport();
    }
    if (!miraboxHid_->isSupported() || miraboxHid_->enumerate().empty())
    {
        return;
    }
    (void)connectMiraboxHid();
}

void ConsoleAppController::updateMiraboxOutputSession()
{
    if (!isMiraboxHardwareActive() || !canSendOutput())
    {
        miraboxKeepAliveTimer_.stop();
        return;
    }
    if (miraboxKeepAliveTimer_.isActive() && mirabox_.state().initialized)
    {
        return;
    }
    QString initErr;
    if (ensureMiraboxHardwareInitialized(&initErr))
    {
        pushMiraboxFaces();
    }
    else if (!initErr.isEmpty())
    {
        setMiraboxActionFeedback(QStringLiteral("硬件初始化失败：%1").arg(initErr), QStringLiteral("error"));
        rebuildMiraboxState();
    }
}

bool ConsoleAppController::ensureMiraboxHardwareInitialized(QString* errorOut)
{
    if (!isMiraboxHardwareActive())
    {
        return mode_ == QStringLiteral("mock") && activeDeviceId_ == QStringLiteral("mirabox-m18")
            && canSendOutput();
    }
    if (!canSendOutput())
    {
        if (errorOut)
        {
            *errorOut = QStringLiteral("Mirabox HID 未连接");
        }
        return false;
    }
    if (mirabox_.state().initialized)
    {
        if (!miraboxKeepAliveTimer_.isActive())
        {
            miraboxKeepAliveTimer_.start();
        }
        return true;
    }
    const auto session = miraboxSession_;
    if (writeMiraboxReports(mirabox_.initialize(nowMs()),
                            QStringLiteral("M18 init (DIS/LIG/CLE/STP/SETLB)"), errorOut)
        && session == miraboxSession_ && canSendOutput())
    {
        miraboxKeepAliveTimer_.start();
        return true;
    }
    // initialize() prepares simulator state before transport writes. A partial
    // initialization must never permit face updates on the next operation.
    if (session == miraboxSession_)
    {
        mirabox_.setConnected(false);
        mirabox_.setConnected(canSendOutput());
    }
    return false;
}

void ConsoleAppController::setMiraboxActionFeedback(
    const QString& text,
    const QString& tone,
    int writtenKey,
    bool isRepaint)
{
    miraboxLastActionText_ = text;
    miraboxLastActionTone_ = tone;
    ++miraboxActionSeq_;
    miraboxLastWrittenKey_ = writtenKey;
    if (isRepaint)
    {
        ++miraboxRepaintSeq_;
    }
}

const ConsoleAppController::MiraboxKeyImageCache& ConsoleAppController::miraboxKeyImage(int keyIndex)
{
    using namespace astro::devices::mirabox_m18;
    const auto idx = static_cast<std::size_t>(std::clamp(keyIndex, 0, kLcdKeyCount - 1));
    auto& entry = miraboxImageCache_[idx];
    const auto& st = mirabox_.state();
    const auto& face = st.faces[idx];
    const bool toggled = st.toggled[idx];
    if (!entry.valid || !(entry.face == face) || entry.toggled != toggled)
    {
        entry.face = face;
        entry.toggled = toggled;
        entry.jpeg = renderMiraboxKeyJpeg(face, toggled);
        entry.dataUrl = entry.jpeg.isEmpty()
            ? QString()
            : QStringLiteral("data:image/jpeg;base64,%1").arg(QString::fromLatin1(entry.jpeg.toBase64()));
        entry.valid = true;
    }
    return entry;
}

bool ConsoleAppController::writeMiraboxReports(
    const astro::devices::mirabox_m18::MiraboxOutputResult& result,
    const QString& summary,
    QString* errorOut)
{
    using namespace astro::devices::mirabox_m18;
    if (!result.accepted)
    {
        if (errorOut != nullptr)
        {
            *errorOut = result.reason;
        }
        appendMidiLog(QStringLiteral("out"), {},
                      QStringLiteral("Suppressed (%1): %2").arg(result.reason, summary));
        return false;
    }
    if (result.reports.empty())
    {
        return true;
    }
    const QString detail = QStringLiteral("%1 · %2 report(s) · %3")
                               .arg(summary)
                               .arg(result.reports.size())
                               .arg(describeOutputReport(result.reports.front()));

    if (activeDeviceId_ != QStringLiteral("mirabox-m18") || !canSendOutput())
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("HID output unavailable");
        }
        appendMidiLog(QStringLiteral("out"), {}, QStringLiteral("Suppressed (no output): %1").arg(summary));
        return false;
    }

    if (mode_ == QStringLiteral("hardware"))
    {
        if (!miraboxHid_ || !miraboxHid_->isOpen())
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("Mirabox HID 未连接");
            }
            appendMidiLog(QStringLiteral("out"), result.reports.front().left(16),
                          QStringLiteral("%1 [HID not open]").arg(detail));
            return false;
        }
        const auto session = miraboxSession_;
        for (const QByteArray& report : result.reports)
        {
            if (miraboxSession_ != session || !canSendOutput())
            {
                return false;
            }
            QString err;
            if (!miraboxHid_->writeReport(report, &err))
            {
                if (errorOut != nullptr)
                {
                    *errorOut = err;
                }
                appendMidiLog(QStringLiteral("out"), report.left(16),
                              QStringLiteral("%1 [write error: %2]").arg(detail, err));
                if (!miraboxHid_->isOpen())
                {
                    closeMiraboxHid();
                    syncSafetyToSimulators();
                    updateMiraboxReconnectTimer();
                    emit connectionChanged();
                }
                return false;
            }
        }
        appendMidiLog(QStringLiteral("out"), result.reports.front().left(16), detail);
        return session == miraboxSession_ && canSendOutput();
    }

    // Mock mode: log simulated output, touch no hardware.
    appendMidiLog(QStringLiteral("out"), result.reports.front().left(16), detail);
    return true;
}

void ConsoleAppController::setMiraboxKeyFace(int keyIndex, const QString& text, const QString& backgroundHex)
{
    if (activeDeviceId_ != QStringLiteral("mirabox-m18") || (mode_ == QStringLiteral("mock") && !connected()))
    {
        return;
    }
    using namespace astro::devices::mirabox_m18;
    if (keyIndex < 0 || keyIndex >= kLcdKeyCount)
    {
        return;
    }
    MiraboxKeyFace face = mirabox_.state().faces[static_cast<std::size_t>(keyIndex)];
    face.text = text.left(24);
    if (parseHexColor(backgroundHex).has_value())
    {
        face.backgroundHex = backgroundHex.trimmed().toUpper();
    }

    // Offline drafts are pushed when this keypad next connects.
    if (!canSendOutput())
    {
        mirabox_.setKeyFaceDraft(keyIndex, face);
        appendMidiLog(QStringLiteral("note"), {},
                      QStringLiteral("M18 K%1 draft saved (no HID output): \"%2\"")
                          .arg(keyIndex + 1)
                          .arg(face.text));
        setMiraboxActionFeedback(
            QStringLiteral("已更新 K%1 面板草稿（尚未连接硬件）").arg(keyIndex + 1),
            QStringLiteral("warn"),
            keyIndex);
        rebuildMiraboxState();
        return;
    }

    QString err;
    const bool ready = ensureMiraboxHardwareInitialized(&err);
    const bool active = mirabox_.state().toggled[static_cast<std::size_t>(keyIndex)];
    const QByteArray jpeg = renderMiraboxKeyJpeg(face, active);
    if (jpeg.isEmpty())
    {
        mirabox_.setKeyFaceDraft(keyIndex, face);
        setMiraboxActionFeedback(QStringLiteral("K%1 JPEG 渲染失败").arg(keyIndex + 1), QStringLiteral("error"));
        rebuildMiraboxState();
        return;
    }

    const bool ok = ready
        && writeMiraboxReports(
            mirabox_.setKeyFace(keyIndex, face, jpeg),
            QStringLiteral("M18 K%1 face \"%2\"").arg(keyIndex + 1).arg(face.text),
            &err);
    if (ok)
    {
        if (mode_ == QStringLiteral("hardware"))
        {
            setMiraboxActionFeedback(
                QStringLiteral("已写入 K%1 到硬件").arg(keyIndex + 1),
                QStringLiteral("ok"),
                keyIndex);
        }
        else
        {
            miraboxLastActionText_.clear();
            miraboxLastActionTone_.clear();
            miraboxLastWrittenKey_ = -1;
        }
    }
    else
    {
        mirabox_.setKeyFaceDraft(keyIndex, face);
        setMiraboxActionFeedback(
            QStringLiteral("写入 K%1 失败：%2").arg(keyIndex + 1).arg(err.isEmpty() ? QStringLiteral("未知错误") : err),
            QStringLiteral("error"),
            keyIndex);
    }
    rebuildMiraboxState();
}

void ConsoleAppController::setMiraboxBrightness(int percent)
{
    if (activeDeviceId_ != QStringLiteral("mirabox-m18") || (mode_ == QStringLiteral("mock") && !connected()))
    {
        return;
    }
    const int clamped = std::clamp(percent, 0, 100);
    if (!canSendOutput())
    {
        appendMidiLog(QStringLiteral("out"), {},
                      QStringLiteral("Suppressed (no output): M18 brightness %1%").arg(clamped));
        setMiraboxActionFeedback(QStringLiteral("请先连接 Mirabox 再调亮度"), QStringLiteral("warn"));
        rebuildMiraboxState();
        return;
    }
    QString err;
    const bool ok = ensureMiraboxHardwareInitialized(&err)
        && writeMiraboxReports(
            mirabox_.setBrightness(clamped),
            QStringLiteral("M18 brightness %1%").arg(clamped),
            &err);
    setMiraboxActionFeedback(
        ok ? QStringLiteral("亮度已设为 %1%").arg(clamped)
           : QStringLiteral("亮度设置失败：%1").arg(err),
        ok ? QStringLiteral("ok") : QStringLiteral("error"));
    rebuildMiraboxState();
}

void ConsoleAppController::setMiraboxLedColor(const QString& hex)
{
    if (activeDeviceId_ != QStringLiteral("mirabox-m18") || (mode_ == QStringLiteral("mock") && !connected()))
    {
        return;
    }
    const auto rgb = astro::devices::mirabox_m18::parseHexColor(hex);
    if (!rgb.has_value())
    {
        return;
    }
    const QString formatted = astro::devices::mirabox_m18::toHexColor(*rgb);
    if (!canSendOutput())
    {
        appendMidiLog(QStringLiteral("out"), {},
                      QStringLiteral("Suppressed (no output): M18 LED ring %1").arg(formatted));
        setMiraboxActionFeedback(QStringLiteral("请先连接 Mirabox 再更改灯环"), QStringLiteral("warn"));
        rebuildMiraboxState();
        return;
    }
    QString err;
    const bool ok = ensureMiraboxHardwareInitialized(&err)
        && writeMiraboxReports(
            mirabox_.setAllLeds(*rgb),
            QStringLiteral("M18 LED ring %1").arg(formatted),
            &err);
    setMiraboxActionFeedback(
        ok ? QStringLiteral("灯环已设为 %1").arg(formatted)
           : QStringLiteral("灯环设置失败：%1").arg(err),
        ok ? QStringLiteral("ok") : QStringLiteral("error"));
    rebuildMiraboxState();
}

void ConsoleAppController::pushMiraboxFaces()
{
    if (activeDeviceId_ != QStringLiteral("mirabox-m18") || (mode_ == QStringLiteral("mock") && !connected()))
    {
        return;
    }
    using namespace astro::devices::mirabox_m18;
    if (!canSendOutput())
    {
        appendMidiLog(QStringLiteral("out"), {},
                      QStringLiteral("Suppressed (no output): M18 repaint all keys"));
        setMiraboxActionFeedback(
            QStringLiteral("请先连接 Mirabox 再重绘按键"),
            QStringLiteral("warn"));
        rebuildMiraboxState();
        return;
    }

    QString err;
    if (!ensureMiraboxHardwareInitialized(&err))
    {
        setMiraboxActionFeedback(QStringLiteral("全部重绘失败：%1").arg(err), QStringLiteral("error"));
        rebuildMiraboxState();
        return;
    }

    std::array<QByteArray, kLcdKeyCount> jpegs;
    for (int i = 0; i < kLcdKeyCount; ++i)
    {
        const auto idx = static_cast<std::size_t>(i);
        jpegs[idx] = miraboxKeyImage(i).jpeg;
        if (jpegs[static_cast<std::size_t>(i)].isEmpty())
        {
            setMiraboxActionFeedback(
                QStringLiteral("全部重绘失败：K%1 JPEG 渲染为空").arg(i + 1),
                QStringLiteral("error"));
            rebuildMiraboxState();
            return;
        }
    }

    bool ok = writeMiraboxReports(mirabox_.pushAllFaces(jpegs), QStringLiteral("M18 repaint all keys"), &err);
    if (ok && mode_ == QStringLiteral("hardware"))
    {
        ok = writeMiraboxReports(
            mirabox_.setBrightness(mirabox_.state().brightness),
            QStringLiteral("M18 sync brightness"),
            &err);
        ok = ok && writeMiraboxReports(
            mirabox_.setLedColors(mirabox_.state().leds),
            QStringLiteral("M18 sync LED ring"),
            &err);
    }

    if (ok)
    {
        setMiraboxActionFeedback(
            mode_ == QStringLiteral("hardware")
                ? QStringLiteral("已向硬件重绘全部 15 个按键与灯环")
                : QStringLiteral("已模拟重绘全部 15 个屏幕键"),
            QStringLiteral("ok"),
            -1,
            /*isRepaint=*/true);
    }
    else
    {
        setMiraboxActionFeedback(QStringLiteral("全部重绘失败：%1").arg(err), QStringLiteral("error"));
    }
    rebuildMiraboxState();
}

void ConsoleAppController::sendMiraboxKeepAlive()
{
    if (!isMiraboxHardwareActive() || !canSendOutput() || !mirabox_.state().initialized)
    {
        miraboxKeepAliveTimer_.stop();
        return;
    }
    (void)writeMiraboxReports(mirabox_.keepAlive(nowMs()), QStringLiteral("M18 keep-alive"));
}

void ConsoleAppController::rebuildMiraboxState()
{
    using namespace astro::devices::mirabox_m18;
    const auto& st = mirabox_.state();

    QVariantList keys;
    keys.reserve(kKeyCount);
    for (const auto& info : keyCatalog())
    {
        const auto idx = static_cast<std::size_t>(info.index);
        QVariantMap row{
            {QStringLiteral("index"), info.index},
            {QStringLiteral("id"), info.id},
            {QStringLiteral("label"), info.label},
            {QStringLiteral("hasDisplay"), info.hasDisplay},
            {QStringLiteral("row"), info.row},
            {QStringLiteral("column"), info.column},
            {QStringLiteral("pressed"), st.pressed[idx]},
            {QStringLiteral("inputCode"), static_cast<int>(info.inputCode)},
        };
        if (info.hasDisplay)
        {
            const auto& face = st.faces[idx];
            const bool toggled = st.toggled[idx];
            row.insert(QStringLiteral("text"), face.text);
            row.insert(QStringLiteral("displayText"), faceDisplayText(face, toggled));
            row.insert(QStringLiteral("toggled"), toggled);
            row.insert(QStringLiteral("backgroundHex"), face.backgroundHex);
            row.insert(QStringLiteral("textHex"), face.textHex);
            // A headless QCoreApplication has no font database for rendering key images.
            if (qobject_cast<QGuiApplication*>(QCoreApplication::instance()))
            {
                row.insert(QStringLiteral("imageDataUrl"), miraboxKeyImage(info.index).dataUrl);
            }
        }
        keys.append(row);
    }

    QVariantList leds;
    leds.reserve(kLedCount);
    for (const auto& led : st.leds)
    {
        leds.append(toHexColor(led));
    }

    const bool hidOpen = miraboxHid_ && miraboxHid_->isOpen();
    miraboxState_ = QVariantMap{
        {QStringLiteral("keys"), keys},
        {QStringLiteral("leds"), leds},
        {QStringLiteral("brightness"), st.brightness},
        {QStringLiteral("connected"), st.connected},
        {QStringLiteral("hidOpen"), hidOpen},
        {QStringLiteral("writeActive"), isMiraboxHardwareActive() && hidOpen && canSendOutput()},
        {QStringLiteral("model"), miraboxHidInfo_.modelName},
        {QStringLiteral("serial"), miraboxHidInfo_.serialNumber},
        {QStringLiteral("inputReportCount"), static_cast<qlonglong>(st.inputReportCount)},
        {QStringLiteral("columns"), kLcdColumns},
        {QStringLiteral("rows"), kLcdRows},
        {QStringLiteral("lastActionText"), miraboxLastActionText_},
        {QStringLiteral("lastActionTone"), miraboxLastActionTone_},
        {QStringLiteral("actionSeq"), miraboxActionSeq_},
        {QStringLiteral("repaintSeq"), miraboxRepaintSeq_},
        {QStringLiteral("lastWrittenKey"), miraboxLastWrittenKey_},
    };
    emit miraboxStateChanged();
    if (activeDeviceId_ == QStringLiteral("mirabox-m18"))
    {
        if (!selectedControlId_.isEmpty())
        {
            rebuildSelectedControlInfo();
            emit selectedControlChanged();
        }
        emit deviceStateChanged();
    }
}

std::optional<astro::devices::faderport::FaderPortButton> ConsoleAppController::resolveFaderPortButton(
    const QString& buttonId) const
{
    if (auto exact = astro::devices::faderport::buttonFromId(buttonId))
    {
        return exact;
    }
    const QString trimmed = buttonId.trimmed();
    bool okNum = false;
    const int num = trimmed.toInt(&okNum);
    if (okNum && num >= 0 && num <= 127)
    {
        if (auto byNote = astro::devices::faderport::buttonFromNote(static_cast<uint8_t>(num)))
        {
            return byNote;
        }
    }
    for (const auto& info : astro::devices::faderport::buttonCatalog())
    {
        if (info.label.compare(trimmed, Qt::CaseInsensitive) == 0
            || info.id.compare(trimmed, Qt::CaseInsensitive) == 0)
        {
            return info.button;
        }
    }
    return std::nullopt;
}

std::optional<astro::devices::xtouch_one::XTouchOneButton> ConsoleAppController::resolveXTouchOneButton(
    const QString& buttonId) const
{
    if (auto exact = astro::devices::xtouch_one::buttonFromId(buttonId))
    {
        return exact;
    }
    const QString trimmed = buttonId.trimmed();
    bool okNum = false;
    const int num = trimmed.toInt(&okNum);
    if (okNum && num >= 0 && num <= 127)
    {
        if (auto byNote = astro::devices::xtouch_one::buttonFromNote(static_cast<uint8_t>(num)))
        {
            return byNote;
        }
    }
    for (const auto& info : astro::devices::xtouch_one::buttonCatalog())
    {
        if (info.label.compare(trimmed, Qt::CaseInsensitive) == 0
            || info.id.compare(trimmed, Qt::CaseInsensitive) == 0)
        {
            return info.button;
        }
    }
    return std::nullopt;
}

std::optional<int> ConsoleAppController::resolveIndexedButton(
    const QString& buttonId,
    int maxCount) const
{
    QString token = buttonId.trimmed();
    if (token.startsWith(QStringLiteral("button."), Qt::CaseInsensitive))
    {
        token = token.mid(7);
    }
    else if (token.startsWith(QStringLiteral("btn."), Qt::CaseInsensitive))
    {
        token = token.mid(4);
    }
    bool ok = false;
    const int idx = token.toInt(&ok);
    if (ok)
    {
        if (idx >= 0 && idx < maxCount)
        {
            return idx;
        }
        if (idx == maxCount && maxCount > 0)
        {
            return maxCount - 1;
        }
    }
    return std::nullopt;
}

} // namespace astro::ui
