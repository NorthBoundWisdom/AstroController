#pragma once

#include "AstroController/ConsoleMIDI/MIDITransport.h"
#include "AstroController/ConsoleSurfaceHost/DeviceAdapterInterface.h"

#include <QString>
#include <QStringList>

#include <memory>

namespace astro::cli
{

/// Returns canonical supported device IDs:
/// {"faderport", "xtouch-one", "xtouch-compact", "bcr2000", "command8"}.
QStringList supportedDeviceIds();

/// Normalizes a device identifier (case-insensitive, supports common aliases).
/// Returns an empty QString if unrecognized.
QString normalizeDeviceId(const QString& deviceId);

/// Factory creating a concrete ISurfaceDeviceAdapter for any of the 5 supported consoles.
/// Returns nullptr if deviceId is unrecognized.
std::unique_ptr<astro::host::ISurfaceDeviceAdapter> createDeviceAdapter(
    const QString& deviceId,
    bool hardwareOrigin = false);

/// Builds a deterministic virtual loopback endpoint descriptor matching the given device's
/// DeviceMatchRule (strictly marked isVirtual = true, isHardware = false).
astro::midi::MIDIEndpointInfo makeLoopbackEndpoint(
    const QString& deviceId,
    astro::midi::MIDIDirection direction);

} // namespace astro::cli
