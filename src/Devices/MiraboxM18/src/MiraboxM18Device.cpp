#include "AstroController/Devices/MiraboxM18/MiraboxM18Device.h"

#include <algorithm>

namespace astro::devices::mirabox_m18
{

namespace
{

constexpr std::array<const char*, kLcdKeyCount> kDefaultFaceColors = {
    "#1D4ED8", "#0F766E", "#7C3AED", "#B45309", "#BE123C", "#1E293B", "#1E293B", "#1E293B",
    "#1E293B", "#1E293B", "#334155", "#334155", "#334155", "#334155", "#334155",
};

} // namespace

MiraboxKeyFace defaultKeyFace(int keyIndex)
{
    MiraboxKeyFace face;
    if (keyIndex >= 0 && keyIndex < kLcdKeyCount)
    {
        face.text = QStringLiteral("K%1").arg(keyIndex + 1);
        face.backgroundHex =
            QString::fromLatin1(kDefaultFaceColors[static_cast<std::size_t>(keyIndex)]);
    }
    return face;
}

QString faceDisplayText(const MiraboxKeyFace& face, bool active)
{
    const QString trimmed = face.text.trimmed();
    const qsizetype slash = trimmed.indexOf(QLatin1Char('/'));
    if (slash > 0 && slash + 1 < trimmed.size())
    {
        const QString offPart = trimmed.left(slash).trimmed();
        const QString onPart = trimmed.mid(slash + 1).trimmed();
        if (!offPart.isEmpty() && !onPart.isEmpty())
        {
            return active ? onPart : offPart;
        }
    }
    return trimmed;
}

MiraboxM18Simulator::MiraboxM18Simulator()
{
    reset();
}

void MiraboxM18Simulator::setConnected(bool connected) noexcept
{
    state_.connected = connected;
    if (!connected)
    {
        state_.initialized = false;
        state_.pressed.fill(false);
    }
}

void MiraboxM18Simulator::setListenOnly(bool listenOnly) noexcept
{
    state_.listenOnly = listenOnly;
    if (listenOnly)
    {
        state_.initialized = false;
    }
}

void MiraboxM18Simulator::reset()
{
    const bool connected = state_.connected;
    state_ = MiraboxM18State{};
    state_.connected = connected;
    for (int i = 0; i < kLcdKeyCount; ++i)
    {
        state_.faces[static_cast<std::size_t>(i)] = defaultKeyFace(i);
    }
    state_.leds.fill(MiraboxRgb{0x06, 0xB6, 0xD4});
    recentInputEvents_.clear();
}

void MiraboxM18Simulator::clearRecentInputEvents()
{
    recentInputEvents_.clear();
}

void MiraboxM18Simulator::recordInputEvent(const QString& controlId, bool pressed, qint64 nowMs,
                                           bool fromHardware)
{
    astro::kit::DeviceInputEvent ev;
    ev.deviceId = QString::fromLatin1(kDeviceId);
    ev.controlId = controlId;
    ev.source =
        fromHardware ? astro::kit::DeviceSource::Hardware : astro::kit::DeviceSource::Simulation;
    ev.kind = astro::kit::InputKind::Button;
    ev.value = astro::kit::DeviceValue::fromBoolean(pressed);
    ev.timestampMs = nowMs;
    ev.sequence = nextSequence_++;
    ev.provenance.deviceId = ev.deviceId;
    ev.provenance.transportOrigin = fromHardware
                                        ? astro::kit::EndpointTransportOrigin::PhysicalUsb
                                        : astro::kit::EndpointTransportOrigin::LocalVirtual;
    recentInputEvents_.push_back(std::move(ev));
    if (recentInputEvents_.size() > 256)
    {
        recentInputEvents_.erase(recentInputEvents_.begin());
    }
}

QByteArray MiraboxM18Simulator::pressKey(int keyIndex, bool pressed, qint64 nowMs)
{
    const auto info = keyInfoByIndex(keyIndex);
    if (!info.has_value())
    {
        return {};
    }
    const bool wasPressed = state_.pressed[static_cast<std::size_t>(keyIndex)];
    state_.pressed[static_cast<std::size_t>(keyIndex)] = pressed;
    if (pressed && !wasPressed && keyIndex < kLcdKeyCount)
    {
        state_.toggled[static_cast<std::size_t>(keyIndex)] =
            !state_.toggled[static_cast<std::size_t>(keyIndex)];
    }
    recordInputEvent(info->id, pressed, nowMs, /*fromHardware=*/false);
    return encodeInputReport(keyIndex, pressed);
}

std::optional<MiraboxInputEvent>
MiraboxM18Simulator::applyInputReport(const QByteArray& report, qint64 nowMs, bool fromHardware)
{
    const auto ev = decodeInputReport(report);
    if (!ev.has_value())
    {
        return std::nullopt;
    }
    ++state_.inputReportCount;
    const bool wasPressed = state_.pressed[static_cast<std::size_t>(ev->keyIndex)];
    state_.pressed[static_cast<std::size_t>(ev->keyIndex)] = ev->pressed;
    if (ev->pressed && !wasPressed && ev->keyIndex >= 0 && ev->keyIndex < kLcdKeyCount)
    {
        state_.toggled[static_cast<std::size_t>(ev->keyIndex)] =
            !state_.toggled[static_cast<std::size_t>(ev->keyIndex)];
    }
    recordInputEvent(ev->controlId, ev->pressed, nowMs, fromHardware);
    return ev;
}

bool MiraboxM18Simulator::outputBlocked(QString& why) const
{
    if (state_.listenOnly)
    {
        why = QStringLiteral("listen-only");
        return true;
    }
    if (!state_.connected)
    {
        why = QStringLiteral("not connected");
        return true;
    }
    return false;
}

MiraboxOutputResult MiraboxM18Simulator::initialize(qint64 nowMs)
{
    QString why;
    if (outputBlocked(why))
    {
        return MiraboxOutputResult::rejected(why);
    }
    state_.initialized = true;
    state_.lastKeepAliveMs = nowMs;
    return MiraboxOutputResult::ok({encodeWake(), encodeBrightness(state_.brightness),
                                    encodeClearAll(), encodeCommit(),
                                    encodeLedColors(state_.leds)});
}

MiraboxOutputResult MiraboxM18Simulator::keepAlive(qint64 nowMs)
{
    QString why;
    if (outputBlocked(why))
    {
        return MiraboxOutputResult::rejected(why);
    }
    state_.lastKeepAliveMs = nowMs;
    return MiraboxOutputResult::ok({encodeKeepAlive()});
}

MiraboxOutputResult MiraboxM18Simulator::setBrightness(int percent)
{
    QString why;
    if (outputBlocked(why))
    {
        return MiraboxOutputResult::rejected(why);
    }
    state_.brightness = std::clamp(percent, 0, 100);
    return MiraboxOutputResult::ok({encodeBrightness(state_.brightness)});
}

MiraboxOutputResult
MiraboxM18Simulator::setLedColors(const std::array<MiraboxRgb, kLedCount>& colors)
{
    QString why;
    if (outputBlocked(why))
    {
        return MiraboxOutputResult::rejected(why);
    }
    state_.leds = colors;
    return MiraboxOutputResult::ok({encodeLedColors(colors)});
}

MiraboxOutputResult MiraboxM18Simulator::setAllLeds(const MiraboxRgb& color)
{
    std::array<MiraboxRgb, kLedCount> colors;
    colors.fill(color);
    return setLedColors(colors);
}

MiraboxOutputResult MiraboxM18Simulator::setKeyFace(int keyIndex, const MiraboxKeyFace& face,
                                                    const QByteArray& jpeg)
{
    if (keyIndex < 0 || keyIndex >= kLcdKeyCount)
    {
        return MiraboxOutputResult::rejected(QStringLiteral("key %1 has no display").arg(keyIndex));
    }
    QString why;
    if (outputBlocked(why))
    {
        return MiraboxOutputResult::rejected(why);
    }
    std::vector<QByteArray> reports = encodeKeyImage(keyIndex, jpeg);
    if (reports.empty())
    {
        return MiraboxOutputResult::rejected(
            QStringLiteral("invalid key image (%1 bytes)").arg(jpeg.size()));
    }
    reports.push_back(encodeCommit());
    state_.faces[static_cast<std::size_t>(keyIndex)] = face;
    return MiraboxOutputResult::ok(std::move(reports));
}

void MiraboxM18Simulator::setKeyFaceDraft(int keyIndex, const MiraboxKeyFace& face)
{
    if (keyIndex >= 0 && keyIndex < kLcdKeyCount)
    {
        state_.faces[static_cast<std::size_t>(keyIndex)] = face;
    }
}

bool MiraboxM18Simulator::toggleKey(int keyIndex)
{
    if (keyIndex < 0 || keyIndex >= kLcdKeyCount)
    {
        return false;
    }
    const auto idx = static_cast<std::size_t>(keyIndex);
    state_.toggled[idx] = !state_.toggled[idx];
    return state_.toggled[idx];
}

MiraboxOutputResult MiraboxM18Simulator::clearKey(int keyIndex)
{
    if (keyIndex < 0 || keyIndex >= kLcdKeyCount)
    {
        return MiraboxOutputResult::rejected(QStringLiteral("key %1 has no display").arg(keyIndex));
    }
    QString why;
    if (outputBlocked(why))
    {
        return MiraboxOutputResult::rejected(why);
    }
    MiraboxKeyFace blank;
    blank.backgroundHex = QStringLiteral("#000000");
    state_.faces[static_cast<std::size_t>(keyIndex)] = blank;
    return MiraboxOutputResult::ok({encodeClearKey(keyIndex), encodeCommit()});
}

MiraboxOutputResult
MiraboxM18Simulator::pushAllFaces(const std::array<QByteArray, kLcdKeyCount>& jpegs)
{
    QString why;
    if (outputBlocked(why))
    {
        return MiraboxOutputResult::rejected(why);
    }
    std::vector<QByteArray> reports;
    for (int i = 0; i < kLcdKeyCount; ++i)
    {
        auto chunk = encodeKeyImage(i, jpegs[static_cast<std::size_t>(i)]);
        reports.insert(reports.end(), chunk.begin(), chunk.end());
    }
    if (reports.empty())
    {
        return MiraboxOutputResult::rejected(QStringLiteral("no key images"));
    }
    reports.push_back(encodeCommit());
    return MiraboxOutputResult::ok(std::move(reports));
}

astro::plugins::ControlProfile makeMiraboxM18ControlProfile(bool hardwareOrigin)
{
    using namespace astro::plugins;

    ControlProfile profile;
    profile.id = hardwareOrigin ? QStringLiteral("mirabox-m18.hid.hardware")
                                : QStringLiteral("mirabox-m18.hid.simulation");
    profile.version = hardwareOrigin ? QStringLiteral("1.4") : QStringLiteral("1.3");
    const bool acceptsInput = !hardwareOrigin;

    for (const auto& info : keyCatalog())
    {
        ControlDescriptor key;
        key.id = info.id;
        key.inputKind = ControlInputKind::Button;
        key.encoding = ControlEncoding::Boolean;
        if (info.hasDisplay)
        {
            key.feedbackKinds = {ControlFeedbackKind::Indicator};
        }
        key.acceptsInput = acceptsInput;
        profile.controls.push_back(std::move(key));
    }

    ControlDescriptor brightness;
    brightness.id = QStringLiteral("display.brightness");
    brightness.inputKind = ControlInputKind::Absolute;
    brightness.encoding = ControlEncoding::Scalar;
    brightness.range = ControlValueRange{0.0, 100.0, 1.0};
    brightness.feedbackKinds = {ControlFeedbackKind::Value};
    brightness.acceptsInput = false;
    profile.controls.push_back(std::move(brightness));

    for (int i = 0; i < kLedCount; ++i)
    {
        ControlDescriptor led;
        led.id = QStringLiteral("led.%1").arg(i + 1);
        led.inputKind = ControlInputKind::Button;
        led.encoding = ControlEncoding::Boolean;
        led.feedbackKinds = {ControlFeedbackKind::Indicator};
        led.acceptsInput = false;
        profile.controls.push_back(std::move(led));
    }

    profile.capabilities = {
        hardwareOrigin ? QStringLiteral("hardware") : QStringLiteral("simulation"),
        QStringLiteral("controls.stable_ids"),
        QStringLiteral("controls.input_declared"),
        QStringLiteral("input.absolute"),
        QStringLiteral("input.button"),
        QStringLiteral("feedback.value"),
        QStringLiteral("feedback.indicator"),
        QStringLiteral("feedback.unsequenced"),
        QStringLiteral("input.independent_sequence"),
        QStringLiteral("events.writer_id"),
    };
    return profile;
}

astro::workspace::ConsoleWorkspaceProfile makeMiraboxM18WorkspaceProfile()
{
    using namespace astro::workspace;

    ConsoleWorkspaceProfile profile;
    profile.deviceId = QString::fromLatin1(kDeviceId);
    profile.displayName = QStringLiteral("Mirabox M18 Stream Dock");
    for (const auto& info : keyCatalog())
    {
        profile.defaultBindings.push_back({
            info.id,
            QStringLiteral("action.%1").arg(info.index + 1),
            QStringLiteral("Action %1").arg(info.label),
            0.0,
            1.0,
            false,
            1,
        });
    }
    return profile;
}

} // namespace astro::devices::mirabox_m18
