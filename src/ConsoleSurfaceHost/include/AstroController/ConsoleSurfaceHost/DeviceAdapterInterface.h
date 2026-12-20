#pragma once

#include "AstroController/ConsoleMIDI/DeviceMatcher.h"
#include "AstroController/ConsoleWorkspace/WorkspaceModels.h"
#include "AstroController/ControlSurfaceKit/DeviceContracts.h"
#include "AstroController/SurfacePlugins/SurfaceControlSession.h"

#include <QByteArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>

#include <optional>

namespace astro::host
{

/// Device-agnostic description of a control surface exposed to ConsoleSurfaceHost.
struct DeviceDescriptor
{
    QString id;
    QString displayName;
    astro::midi::DeviceMatchRule matchRule;
    astro::plugins::ControlProfile controlProfile;
    astro::workspace::ConsoleWorkspaceProfile workspaceProfile;

    bool operator==(const DeviceDescriptor& other) const = default;
};

/// Abstract device adapter boundary implemented by concrete device libraries.
/// ConsoleSurfaceHost interacts with all hardware and simulated consoles exclusively
/// through this interface, maintaining zero dependencies on src/Devices/*.
class ISurfaceDeviceAdapter
{
public:
    virtual ~ISurfaceDeviceAdapter() = default;

    /// Returns static descriptor metadata (ID, display name, MIDI match rule, profiles).
    virtual DeviceDescriptor descriptor() const = 0;

    /// A name match alone must not imply verified physical input.
    virtual std::optional<bool> physicalInputVerified(const astro::midi::MIDIEndpointInfo&) const
    {
        return std::nullopt;
    }

    /// Returns a device-specific state snapshot suitable for diagnostics or UI/CLI inspection.
    virtual QJsonObject stateSnapshot() const = 0;

    /// Applies local simulated control input (simulation mode only).
    /// Returns true if accepted by the adapter, false if rejected or unknown control.
    virtual bool applyLocalSimulatedInput(const QString& controlId, const QJsonValue& value) = 0;

    /// Decodes incoming physical hardware MIDI bytes into a normalized DeviceInputEvent.
    /// Returns std::nullopt if the bytes are ignored, unrecognized, or incomplete.
    virtual std::optional<astro::kit::DeviceInputEvent> handleIncomingHardwareMIDI(
        const QByteArray& bytes,
        qint64 nowMs) = 0;

    /// Encodes remote-safe feedback (LED/display only) for a control.
    /// Safety contract (Decisions D32 / D35): MUST NEVER return motor movement bytes
    /// (motor fader CCs, Pitch Bend, or Program Change).
    virtual std::optional<QByteArray> encodeRemoteSafeFeedback(
        const QString& controlId,
        const QJsonValue& value,
        bool allowDisplay) const = 0;
};

} // namespace astro::host
