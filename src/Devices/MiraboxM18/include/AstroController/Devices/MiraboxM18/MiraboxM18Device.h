#pragma once

#include "AstroController/ConsoleWorkspace/WorkspaceModels.h"
#include "AstroController/ControlSurfaceKit/DeviceContracts.h"
#include "AstroController/Devices/MiraboxM18/MiraboxM18Protocol.h"
#include "AstroController/SurfacePlugins/SurfaceControlSession.h"

#include <QByteArray>
#include <QString>
#include <QtTypes>

#include <array>
#include <optional>
#include <vector>

namespace astro::devices::mirabox_m18
{

struct MiraboxKeyFace
{
    QString text;
    QString backgroundHex = QStringLiteral("#1E293B");
    QString textHex = QStringLiteral("#F8FAFC");

    bool operator==(const MiraboxKeyFace& other) const = default;
};

struct MiraboxM18State
{
    std::array<bool, kKeyCount> pressed{};
    std::array<bool, kLcdKeyCount> toggled{};
    std::array<MiraboxKeyFace, kLcdKeyCount> faces;
    std::array<MiraboxRgb, kLedCount> leds{};
    int brightness = kDefaultBrightness;
    bool connected = false;
    bool listenOnly = true;
    /// True once the wake/brightness init sequence has been sent in write mode.
    bool initialized = false;
    qint64 lastKeepAliveMs = -1;
    quint64 inputReportCount = 0;

    bool operator==(const MiraboxM18State& other) const = default;
};

/// Outcome of an output request. `reports` are the exact HID output reports to write
/// (empty when rejected or when nothing changed).
struct MiraboxOutputResult
{
    bool accepted = false;
    QString reason;
    std::vector<QByteArray> reports;

    static MiraboxOutputResult ok(std::vector<QByteArray> reports)
    {
        return {true, {}, std::move(reports)};
    }
    static MiraboxOutputResult rejected(QString why)
    {
        return {false, std::move(why), {}};
    }
};

/// Deterministic Mirabox M18 model shared by simulation and hardware sessions.
///
/// Safety: the keypad has no motors. Every output (display images, brightness, LED ring,
/// wake and keep-alive) is refused while listen-only is active, so a hardware session in
/// the default listen-only state never writes a single HID report.
class MiraboxM18Simulator
{
public:
    MiraboxM18Simulator();

    const MiraboxM18State& state() const noexcept
    {
        return state_;
    }

    void setConnected(bool connected) noexcept;
    void setListenOnly(bool listenOnly) noexcept;
    void reset();

    /// Simulated operator key press: updates state, records a Simulation input event
    /// and returns the input report the firmware would send.
    QByteArray pressKey(int keyIndex, bool pressed, qint64 nowMs = 0);

    /// Applies a raw HID input report from the physical keypad (DeviceSource::Hardware).
    std::optional<MiraboxInputEvent> applyInputReport(const QByteArray& report, qint64 nowMs = 0,
                                                      bool fromHardware = true);

    /// Init sequence (DIS + LIG + CLE all + STP) — only in write mode.
    MiraboxOutputResult initialize(qint64 nowMs = 0);
    MiraboxOutputResult keepAlive(qint64 nowMs);
    MiraboxOutputResult setBrightness(int percent);
    MiraboxOutputResult setLedColors(const std::array<MiraboxRgb, kLedCount>& colors);
    MiraboxOutputResult setAllLeds(const MiraboxRgb& color);
    /// `jpeg` is the rendered 64x64 key image (rendering lives in the UI layer).
    MiraboxOutputResult setKeyFace(int keyIndex, const MiraboxKeyFace& face,
                                   const QByteArray& jpeg);
    /// Updates only the local face draft (zero HID output; safe in listen-only mode).
    void setKeyFaceDraft(int keyIndex, const MiraboxKeyFace& face);
    /// Flips the visual toggle state of a display key and returns the new state.
    bool toggleKey(int keyIndex);
    MiraboxOutputResult clearKey(int keyIndex);
    /// Re-sends the given rendered images for all display keys followed by one commit.
    MiraboxOutputResult pushAllFaces(const std::array<QByteArray, kLcdKeyCount>& jpegs);

    const std::vector<astro::kit::DeviceInputEvent>& recentInputEvents() const noexcept
    {
        return recentInputEvents_;
    }
    void clearRecentInputEvents();

private:
    bool outputBlocked(QString& why) const;
    void recordInputEvent(const QString& controlId, bool pressed, qint64 nowMs, bool fromHardware);

    MiraboxM18State state_;
    quint64 nextSequence_ = 1;
    std::vector<astro::kit::DeviceInputEvent> recentInputEvents_;
};

MiraboxKeyFace defaultKeyFace(int keyIndex);

/// Resolves the text shown for OFF (`active == false`) or ON (`active == true`).
/// Labels containing `/` (e.g. "静音/已静音") display the first part when OFF and the second when ON.
QString faceDisplayText(const MiraboxKeyFace& face, bool active);

/// SurfacePlugins ControlProfile: simulation 1.3 or hardware 1.4 (acceptsInput = false).
astro::plugins::ControlProfile makeMiraboxM18ControlProfile(bool hardwareOrigin = false);

astro::workspace::ConsoleWorkspaceProfile makeMiraboxM18WorkspaceProfile();

} // namespace astro::devices::mirabox_m18
