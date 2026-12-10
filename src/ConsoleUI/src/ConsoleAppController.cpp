#include "AstroController/ConsoleUI/ConsoleAppController.h"

#include "AstroController/ConsoleMIDI/DeviceMatcher.h"
#include "AstroController/Devices/BCR2000/BCR2000Protocol.h"
#include "AstroController/Devices/FaderPort/FaderPortProtocol.h"
#include "AstroController/Devices/XTouchCompact/XTouchCompactProtocol.h"
#include "AstroController/Devices/XTouchOne/XTouchOneProtocol.h"

#include <QDateTime>
#include <QDir>
#include <QMetaObject>
#include <QPointer>
#include <QStandardPaths>
#include <QUuid>

#include <algorithm>
#include <cmath>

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

} // namespace

ConsoleAppController::ConsoleAppController(
    std::unique_ptr<astro::midi::IMIDITransport> transport,
    QObject* parent)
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

    // Wire thread-safe background MIDI receive callback onto the Qt main thread
    if (transport_)
    {
        QPointer<ConsoleAppController> self(this);
        transport_->setReceiveCallback([self](const astro::midi::MIDIMessage& msg) {
            if (!self)
            {
                return;
            }
            QMetaObject::invokeMethod(
                self.data(),
                [self, msg]() {
                    if (self)
                    {
                        self->handleHardwareMidiMessage(msg);
                    }
                },
                Qt::QueuedConnection);
        });
    }

    // Strictly enforce safe defaults: mock mode, listenOnly = true, motorRecallEnabled = false
    faderPort_.setConnected(true);
    xTouchOne_.setConnected(true);
    syncSafetyToSimulators();

    loadDeviceWorkspace(activeDeviceId_);
    rebuildAllDeviceStates();
    rebuildAgentSlots();
    refreshMidiEndpoints();
}

ConsoleAppController::~ConsoleAppController()
{
    if (transport_)
    {
        transport_->setReceiveCallback(nullptr);
        transport_->closeAll();
    }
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
    return activeDeviceId_;
}

bool ConsoleAppController::connected() const
{
    if (mode_ == QStringLiteral("mock"))
    {
        return true;
    }
    return transport_ && (transport_->isInputOpen() || transport_->isOutputOpen());
}

QString ConsoleAppController::connectionSummary() const
{
    if (mode_ == QStringLiteral("mock"))
    {
        return QStringLiteral("Simulation Active (%1)").arg(activeDeviceTitle());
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
    if (inOpen)
    {
        parts.append(QStringLiteral("IN: %1").arg(
            endpointNameFor(transport_->openedInputId(), astro::midi::MIDIDirection::Input)));
    }
    if (outOpen)
    {
        parts.append(QStringLiteral("OUT: %1%2").arg(
            endpointNameFor(transport_->openedOutputId(), astro::midi::MIDIDirection::Output),
            listenOnly_ ? QStringLiteral(" [gated]") : QString()));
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

    saveDeviceWorkspaceSnapshot();
    activeDeviceId_ = normalized;
    loadDeviceWorkspace(activeDeviceId_);

    selectedControlId_.clear();
    selectedControlLabel_.clear();
    selectedControlValue_ = 0.0;
    selectedControlMeta_.clear();

    rebuildDeviceState(activeDeviceId_);
    emit selectedControlChanged();
    emit activeDeviceChanged();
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

    if (normalized == QStringLiteral("mock"))
    {
        disconnectHardware();
        faderPort_.setConnected(true);
        xTouchOne_.setConnected(true);
    }
    else
    {
        // Entering hardware mode ALWAYS resets to safe listen-only, motor-recall-disabled defaults
        mode_ = normalized;
        listenOnly_ = true;
        motorRecallEnabled_ = false;
        syncSafetyToSimulators();
        (void)autoConnectHardware();
        emit modeChanged();
        emit safetyStateChanged();
        emit connectionChanged();
        return;
    }

    mode_ = normalized;
    rebuildAllDeviceStates();
    emit modeChanged();
    emit safetyStateChanged();
    emit connectionChanged();
}

void ConsoleAppController::setListenOnly(bool enabled)
{
    if (listenOnly_ == enabled)
    {
        return;
    }
    listenOnly_ = enabled;
    if (listenOnly_ && motorRecallEnabled_)
    {
        motorRecallEnabled_ = false;
    }
    syncSafetyToSimulators();
    rebuildAllDeviceStates();
    emit safetyStateChanged();
    emit connectionChanged();
}

void ConsoleAppController::setMotorRecallEnabled(bool enabled)
{
    // Motor recall cannot be enabled while listen-only is active
    const bool effective = enabled && !listenOnly_;
    if (motorRecallEnabled_ == effective)
    {
        return;
    }
    motorRecallEnabled_ = effective;
    syncSafetyToSimulators();
    rebuildAllDeviceStates();
    emit safetyStateChanged();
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
    emit selectedControlChanged();
}

void ConsoleAppController::pressButton(const QString& buttonId, bool pressed)
{
    const qint64 ts = nowMs();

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
        appendMidiLog(
            QStringLiteral("in"),
            tx,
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
        appendMidiLog(
            QStringLiteral("in"),
            tx,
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
        appendMidiLog(
            QStringLiteral("in"),
            tx,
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
            : QStringLiteral("F%1").arg(*idx - 15);
        const QString cid = QStringLiteral("button.%1").arg(*idx);
        updateWorkspaceValue(cid, pressed ? 1.0 : 0.0);
        appendMidiLog(
            QStringLiteral("in"),
            tx,
            QStringLiteral("BCR Button %1 %2").arg(label, pressed ? QStringLiteral("DOWN") : QStringLiteral("UP")));
        selectControl(
            cid,
            label,
            pressed ? 1.0 : 0.0,
            QStringLiteral("BCR2000 · %1").arg(*idx < 16 ? QStringLiteral("Top Button") : QStringLiteral("Function Button")));
        rebuildBcr2000State();
    }
}

void ConsoleAppController::toggleButtonLed(const QString& buttonId)
{
    if (listenOnly_)
    {
        appendMidiLog(
            QStringLiteral("out"),
            {},
            QStringLiteral("Blocked LED toggle for '%1' (INV-01 listen-only active)").arg(buttonId));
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
        const auto cmd = astro::devices::faderport::FaderPortFeedbackCommand::makeButtonLed(*btn, nextOn);
        const auto res = faderPort_.applyFeedback(cmd, /*isRemote=*/false, ts);
        const auto info = astro::devices::faderport::buttonInfo(*btn);
        const QString label = info ? info->label : buttonId;

        for (const QByteArray& msg : res.messages)
        {
            (void)sendHardwareBytesIfAllowed(
                msg,
                /*isMotorCommand=*/false,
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

        for (const QByteArray& msg : res.messages)
        {
            (void)sendHardwareBytesIfAllowed(
                msg,
                /*isMotorCommand=*/false,
                QStringLiteral("XTO LED %1 -> %2").arg(label, nextOn ? QStringLiteral("ON") : QStringLiteral("OFF")));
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
                /*isMotorCommand=*/false,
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
            mode_ == QStringLiteral("hardware")
                ? astro::kit::DeviceSource::Hardware
                : astro::kit::DeviceSource::Simulation);
        const QVector<QByteArray> msgs = bcr2000_.flushFeedback(ts);
        for (const QByteArray& msg : msgs)
        {
            (void)sendHardwareBytesIfAllowed(
                msg,
                /*isMotorCommand=*/false,
                QStringLiteral("BCR LED #%1 -> %2")
                    .arg(*idx + 1)
                    .arg(nextLit ? QStringLiteral("ON") : QStringLiteral("OFF")));
        }
        rebuildBcr2000State();
    }
}

void ConsoleAppController::setFader(int index, double value01)
{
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
        appendMidiLog(
            QStringLiteral("in"),
            tx,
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
        appendMidiLog(
            QStringLiteral("in"),
            tx,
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
        appendMidiLog(
            QStringLiteral("in"),
            tx,
            QStringLiteral("XTC Fader %1 -> %2").arg(label).arg(val7));
        selectControl(
            cid,
            label,
            clamped,
            QStringLiteral("X-Touch Compact · Motorized Fader #%1 · Layer %2")
                .arg(index + 1)
                .arg(astro::devices::xtouch_compact::layerToString(xTouchCompact_.state().observedLayer)));
        rebuildXTouchCompactState();
    }
}

void ConsoleAppController::setFaderTouch(int index, bool touched)
{
    const qint64 ts = nowMs();

    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        const QByteArray tx = faderPort_.touchFader(touched, ts);
        appendMidiLog(
            QStringLiteral("in"),
            tx,
            QStringLiteral("FP2 Fader Touch %1").arg(touched ? QStringLiteral("ENGAGED") : QStringLiteral("RELEASED")));
        rebuildFaderPortState();
        return;
    }

    if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
        const QByteArray tx = xTouchOne_.touchFader(touched, ts);
        appendMidiLog(
            QStringLiteral("in"),
            tx,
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
        appendMidiLog(
            QStringLiteral("in"),
            tx,
            QStringLiteral("XTC Fader %1 Touch %2")
                .arg(index + 1)
                .arg(touched ? QStringLiteral("ENGAGED") : QStringLiteral("RELEASED")));
        rebuildXTouchCompactState();
    }
}

void ConsoleAppController::recallMotor(int index, double target01)
{
    if (!std::isfinite(target01))
    {
        return;
    }
    const double clamped = std::clamp(target01, 0.0, 1.0);

    if (listenOnly_ || !motorRecallEnabled_)
    {
        appendMidiLog(
            QStringLiteral("out"),
            {},
            QStringLiteral("Blocked motor recall fader %1 -> %2% (listenOnly=%3, motorRecall=%4)")
                .arg(index)
                .arg(qRound(clamped * 100.0))
                .arg(listenOnly_ ? QStringLiteral("true") : QStringLiteral("false"),
                     motorRecallEnabled_ ? QStringLiteral("true") : QStringLiteral("false")));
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
                /*isMotorCommand=*/true,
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
            (void)sendHardwareBytesIfAllowed(
                res.midiBytes,
                /*isMotorCommand=*/true,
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
                /*isMotorCommand=*/true,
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
    }
}

void ConsoleAppController::nudgeEncoder(int index, double delta)
{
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
        appendMidiLog(
            QStringLiteral("in"),
            tx,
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
        appendMidiLog(
            QStringLiteral("in"),
            tx,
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
        appendMidiLog(
            QStringLiteral("in"),
            tx,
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
            appendMidiLog(
                QStringLiteral("in"),
                tx,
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
            appendMidiLog(
                QStringLiteral("in"),
                tx,
                QStringLiteral("BCR Lower %1 -> %2").arg(label).arg(val7));
            selectControl(
                cid,
                label,
                next01,
                QStringLiteral("BCR2000 · Lower Matrix Encoder #%1").arg(lowerZeroBased + 1));
            rebuildBcr2000State();
        }
    }
}

void ConsoleAppController::pushEncoder(int index, bool pressed)
{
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
        appendMidiLog(
            QStringLiteral("in"),
            tx,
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
        appendMidiLog(
            QStringLiteral("in"),
            tx,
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
    appendMidiLog(
        QStringLiteral("in"),
        tx,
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
    else if (!listenOnly_)
    {
        const auto dec = xTouchCompact_.requestLayerChange(target, /*isRemote=*/false);
        if (dec.allowed)
        {
            // Program Change is treated as motor-equivalent (moves hardware faders across layers!)
            (void)sendHardwareBytesIfAllowed(
                dec.midiBytes,
                /*isMotorCommand=*/true,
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
        cachedEndpoints_ = transport_->listEndpoints();
        for (const auto& ep : cachedEndpoints_)
        {
            QVariantMap row{
                {QStringLiteral("id"), ep.id},
                {QStringLiteral("name"), ep.name},
                {QStringLiteral("manufacturer"), ep.manufacturer},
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
    if (!transport_)
    {
        lastConnectionNote_ = QStringLiteral("MIDI transport unavailable");
        emit connectionChanged();
        return false;
    }

    transport_->closeAll();
    selectedInputEndpointId_.clear();
    selectedOutputEndpointId_.clear();

    bool okAny = false;
    QString errorText;

    if (!inputId.trimmed().isEmpty())
    {
        if (transport_->openInput(inputId.trimmed(), &errorText))
        {
            selectedInputEndpointId_ = inputId.trimmed();
            okAny = true;
        }
        else
        {
            lastConnectionNote_ = QStringLiteral("Input open failed: %1").arg(errorText);
        }
    }

    if (!outputId.trimmed().isEmpty())
    {
        QString outErr;
        if (transport_->openOutput(outputId.trimmed(), &outErr))
        {
            selectedOutputEndpointId_ = outputId.trimmed();
            okAny = true;
        }
        else if (lastConnectionNote_.isEmpty())
        {
            lastConnectionNote_ = QStringLiteral("Output open failed: %1").arg(outErr);
        }
    }

    if (okAny)
    {
        lastConnectionNote_.clear();
        if (mode_ != QStringLiteral("hardware"))
        {
            mode_ = QStringLiteral("hardware");
            listenOnly_ = true;
            motorRecallEnabled_ = false;
            syncSafetyToSimulators();
            emit modeChanged();
            emit safetyStateChanged();
        }
        faderPort_.setConnected(true);
        xTouchOne_.setConnected(true);
    }
    else
    {
        faderPort_.setConnected(mode_ == QStringLiteral("mock"));
        xTouchOne_.setConnected(mode_ == QStringLiteral("mock"));
    }

    rebuildAllDeviceStates();
    emit connectionChanged();
    return okAny;
}

bool ConsoleAppController::autoConnectHardware()
{
    refreshMidiEndpoints();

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

    // Auto-connect ALWAYS enforces listen-only and disables motor recall!
    listenOnly_ = true;
    motorRecallEnabled_ = false;
    syncSafetyToSimulators();
    emit safetyStateChanged();

    const QString inId = matchedIn.empty() ? QString() : matchedIn.front().id;
    const QString outId = matchedOut.empty() ? QString() : matchedOut.front().id;
    return connectHardware(inId, outId);
}

void ConsoleAppController::disconnectHardware()
{
    if (transport_)
    {
        transport_->closeAll();
    }
    selectedInputEndpointId_.clear();
    selectedOutputEndpointId_.clear();
    lastConnectionNote_.clear();

    if (mode_ == QStringLiteral("hardware"))
    {
        faderPort_.setConnected(false);
        xTouchOne_.setConnected(false);
        rebuildAllDeviceStates();
    }
    emit connectionChanged();
}

void ConsoleAppController::clearMidiLog()
{
    if (midiLog_.empty())
    {
        return;
    }
    midiLog_.clear();
    emit midiLogChanged();
}

void ConsoleAppController::triggerAgentState(int slotIndex, const QString& state)
{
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

    QString baseDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (baseDir.isEmpty())
    {
        baseDir = QDir::tempPath() + QStringLiteral("/AstroController");
    }
    QDir captureDir(baseDir + QStringLiteral("/captures"));
    (void)captureDir.mkpath(QStringLiteral("."));

    const QString stamp = QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMdd-HHmmss"));
    const QString filePath = captureDir.filePath(
        QStringLiteral("%1-%2.jsonl").arg(activeDeviceId_, stamp));

    astro::capture::CaptureHeader header;
    header.device = activeDeviceId_;
    header.sessionId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    header.startedAtIso = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
    header.mode = mode_;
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

void ConsoleAppController::resetDeviceState()
{
    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        faderPort_.reset();
        faderPort_.setConnected(connected());
        faderPortEncoder01_ = 0.5;
    }
    else if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
        xTouchOne_.reset();
        xTouchOne_.setConnected(connected());
        xTouchOneJogAngle_ = 0.0;
    }
    else if (activeDeviceId_ == QStringLiteral("xtouch-compact"))
    {
        xTouchCompact_.reset();
    }
    else if (activeDeviceId_ == QStringLiteral("bcr2000"))
    {
        bcr2000_.reset();
        bcr2000_.setPresetName(QStringLiteral("AstroController Default"));
        bcr2000_.setSevenSegText(QStringLiteral("P-01"));
    }

    // Reset always restores safe defaults
    listenOnly_ = true;
    motorRecallEnabled_ = false;
    syncSafetyToSimulators();

    rebuildDeviceState(activeDeviceId_);
    emit safetyStateChanged();
}

void ConsoleAppController::syncSafetyToSimulators()
{
    faderPort_.setListenOnly(listenOnly_);
    faderPort_.setMotorRecallEnabled(motorRecallEnabled_);

    xTouchOne_.setListenOnly(listenOnly_);
    xTouchOne_.setMotorRecallEnabled(motorRecallEnabled_);

    xTouchCompact_.setListenOnly(listenOnly_);
    xTouchCompact_.setMotorRecallEnabled(motorRecallEnabled_);

    bcr2000_.setListenOnly(listenOnly_);
    bcr2000_.feedbackController().setHardwareOutputMode(
        listenOnly_
            ? astro::devices::bcr2000::HardwareOutputMode::Observe
            : astro::devices::bcr2000::HardwareOutputMode::Write);
    bcr2000_.feedbackController().setDisplayPermission(!listenOnly_);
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

void ConsoleAppController::updateWorkspaceValue(const QString& key, double value01)
{
    if (!std::isfinite(value01))
    {
        return;
    }
    (void)workspace_.setValue(key, value01);
    rebuildParameterList();
}

void ConsoleAppController::rebuildAllDeviceStates()
{
    rebuildFaderPortState();
    rebuildXTouchOneState();
    rebuildXTouchCompactState();
    rebuildBcr2000State();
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
    if (sevenSeg.trimmed().isEmpty())
    {
        sevenSeg = QStringLiteral("001 01 00 00");
    }

    QString topLine = st.lcdTopLine;
    if (topLine.trimmed().isEmpty())
    {
        topLine = QStringLiteral("CH 01  ");
    }
    QString bottomLine = st.lcdBottomLine;
    if (bottomLine.trimmed().isEmpty())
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
            {QStringLiteral("label"), i < 16 ? QStringLiteral("B%1").arg(i + 1) : QStringLiteral("F%1").arg(i - 15)},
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
}

void ConsoleAppController::rebuildParameterList()
{
    QVariantList params;
    const bool isHw = (mode_ == QStringLiteral("hardware"));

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
    else
    {
        profile = astro::devices::bcr2000::makeBCR2000ControlProfile(!listenOnly_);
    }

    const auto& liveValues = workspace_.currentValues();
    params.reserve(profile.controls.size());
    for (const auto& ctrl : profile.controls)
    {
        const double val = liveValues.value(ctrl.id, 0.0);
        const QString kindStr = astro::plugins::toQString(ctrl.inputKind);
        const bool writable = ctrl.acceptsInput.value_or(true) && !listenOnly_;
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
    const QString& summary)
{
    const qint64 ts = nowMs();
    const QString hex = bytes.isEmpty()
        ? QStringLiteral("--")
        : astro::capture::CaptureRecord::bytesToHex(bytes);

    QVariantMap entry{
        {QStringLiteral("seq"), ++midiLogSeq_},
        {QStringLiteral("time"), QTime::currentTime().toString(QStringLiteral("HH:mm:ss.zzz"))},
        {QStringLiteral("direction"), direction},
        {QStringLiteral("hex"), hex},
        {QStringLiteral("summary"), summary}
    };

    midiLog_.push_back(std::move(entry));
    while (midiLog_.size() > kMaxMidiLogEntries)
    {
        midiLog_.pop_front();
    }
    emit midiLogChanged();

    if (captureActive_ && !bytes.isEmpty())
    {
        if (captureWriter_.appendMessage(direction, bytes, ts, summary))
        {
            captureRecordCount_ = static_cast<int>(captureWriter_.recordCount());
            emit captureChanged();
        }
    }
}

bool ConsoleAppController::sendHardwareBytesIfAllowed(
    const QByteArray& bytes,
    bool isMotorCommand,
    const QString& summary)
{
    if (bytes.isEmpty())
    {
        return false;
    }

    // Double-check INV-01 & INV-02 at the final transport gate
    const bool classifiedMotor =
        isMotorCommand || astro::capture::isMotorOutputMessage(bytes);
    if (listenOnly_)
    {
        appendMidiLog(
            QStringLiteral("out"),
            {},
            QStringLiteral("Suppressed (listen-only): %1").arg(summary));
        return false;
    }
    if (classifiedMotor && !motorRecallEnabled_)
    {
        appendMidiLog(
            QStringLiteral("out"),
            {},
            QStringLiteral("Suppressed (motor recall disabled): %1").arg(summary));
        return false;
    }

    if (mode_ == QStringLiteral("hardware"))
    {
        if (!transport_ || !transport_->isOutputOpen())
        {
            appendMidiLog(
                QStringLiteral("out"),
                bytes,
                QStringLiteral("%1 [no output port open]").arg(summary));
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

void ConsoleAppController::handleHardwareMidiMessage(const astro::midi::MIDIMessage& message)
{
    if (mode_ != QStringLiteral("hardware") || message.data.isEmpty())
    {
        return;
    }

    const qint64 ts = message.timestampMs > 0 ? message.timestampMs : nowMs();
    QString summary = QStringLiteral("HW MIDI (%1 bytes)").arg(message.data.size());

    if (activeDeviceId_ == QStringLiteral("faderport"))
    {
        if (const auto ev = faderPort_.applyIncomingMIDI(message.data, ts))
        {
            if (ev->kind == astro::devices::faderport::FaderPortDecodedEvent::Kind::EncoderTurn)
            {
                faderPortEncoder01_ = std::clamp(
                    faderPortEncoder01_ + static_cast<double>(ev->relativeDelta) * 0.02, 0.0, 1.0);
            }
            summary = QStringLiteral("FP2 HW %1").arg(ev->controlId);
            updateWorkspaceValue(ev->controlId, ev->normalizedValue);
            rebuildFaderPortState();
        }
    }
    else if (activeDeviceId_ == QStringLiteral("xtouch-one"))
    {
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
            }
            summary = QStringLiteral("XTO HW %1").arg(ev->controlId);
            updateWorkspaceValue(ev->controlId, ev->normalizedValue);
            rebuildXTouchOneState();
        }
    }
    else if (activeDeviceId_ == QStringLiteral("xtouch-compact"))
    {
        if (const auto ev = xTouchCompact_.ingestMIDI(message.data))
        {
            summary = QStringLiteral("XTC HW %1").arg(ev->controlId());
            updateWorkspaceValue(ev->controlId(), static_cast<double>(ev->value) / 127.0);
            rebuildXTouchCompactState();
        }
    }
    else if (activeDeviceId_ == QStringLiteral("bcr2000"))
    {
        if (const auto ev = bcr2000_.ingestMIDI(message.data, ts))
        {
            summary = QStringLiteral("BCR HW %1").arg(ev->controlId());
            updateWorkspaceValue(ev->controlId(), static_cast<double>(ev->value) / 127.0);
            rebuildBcr2000State();
        }
    }

    appendMidiLog(QStringLiteral("in"), message.data, summary);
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
