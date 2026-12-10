#pragma once

#include "AstroController/ConsoleMIDI/MIDITransport.h"

#include <QStringList>

#include <optional>
#include <vector>

namespace astro::midi
{

struct DeviceMatchRule
{
    QStringList nameSubstrings;
    QStringList manufacturerSubstrings;
    QStringList excludeSubstrings;
    bool excludeVirtual = true;
    bool requireHardware = true;
    bool excludeOffline = true;
    std::optional<MIDIDirection> requiredDirection;

    bool operator==(const DeviceMatchRule& other) const = default;
};

/// Case-insensitive structured endpoint matching with virtual and foreign-device exclusion.
class DeviceMatcher
{
public:
    static bool matches(const MIDIEndpointInfo& endpoint, const DeviceMatchRule& rule);

    static std::vector<MIDIEndpointInfo> match(
        const std::vector<MIDIEndpointInfo>& endpoints,
        const DeviceMatchRule& rule);
};

} // namespace astro::midi
