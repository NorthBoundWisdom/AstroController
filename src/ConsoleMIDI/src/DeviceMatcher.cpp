#include "AstroController/ConsoleMIDI/DeviceMatcher.h"

namespace astro::midi
{

namespace
{

bool containsAnyCaseInsensitive(const QString& haystack, const QStringList& needles)
{
    for (const QString& needle : needles)
    {
        if (!needle.isEmpty() && haystack.contains(needle, Qt::CaseInsensitive))
        {
            return true;
        }
    }
    return false;
}

} // namespace

bool DeviceMatcher::matches(const MIDIEndpointInfo& endpoint, const DeviceMatchRule& rule)
{
    // Mock pairs are explicitly selected for integration tests only.
    if (endpoint.isMock)
        return false;

    if (rule.requiredDirection.has_value() && endpoint.direction != *rule.requiredDirection)
    {
        return false;
    }

    if (rule.excludeOffline && endpoint.isOffline)
    {
        return false;
    }

    if (rule.excludeVirtual && endpoint.isVirtual)
    {
        return false;
    }

    if (rule.requireHardware && !endpoint.isHardware)
    {
        return false;
    }

    if (!rule.excludeSubstrings.isEmpty())
    {
        if (containsAnyCaseInsensitive(endpoint.name, rule.excludeSubstrings)
            || containsAnyCaseInsensitive(endpoint.model, rule.excludeSubstrings)
            || containsAnyCaseInsensitive(endpoint.manufacturer, rule.excludeSubstrings))
        {
            return false;
        }
    }

    if (!rule.manufacturerSubstrings.isEmpty())
    {
        if (!containsAnyCaseInsensitive(endpoint.manufacturer, rule.manufacturerSubstrings))
        {
            return false;
        }
    }

    if (!rule.nameSubstrings.isEmpty())
    {
        const bool nameMatched = containsAnyCaseInsensitive(endpoint.name, rule.nameSubstrings);
        const bool modelMatched = containsAnyCaseInsensitive(endpoint.model, rule.nameSubstrings);
        if (!nameMatched && !modelMatched)
        {
            return false;
        }
    }

    return true;
}

std::vector<MIDIEndpointInfo> DeviceMatcher::match(
    const std::vector<MIDIEndpointInfo>& endpoints,
    const DeviceMatchRule& rule)
{
    std::vector<MIDIEndpointInfo> matched;
    for (const auto& endpoint : endpoints)
    {
        if (matches(endpoint, rule))
        {
            matched.push_back(endpoint);
        }
    }
    return matched;
}

} // namespace astro::midi
