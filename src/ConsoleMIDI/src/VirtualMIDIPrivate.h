#pragma once

#include "AstroController/ConsoleMIDI/VirtualMIDI.h"

namespace astro::midi::detail
{

inline bool failMidi(QString* error, const QString& reason)
{
    if (error)
        *error = reason;
    return false;
}

// Device IDs and an instance UUID travel in platform metadata, separately
// from the port's user-facing name. Compact enough for ALSA (63 bytes).
std::vector<uint32_t> publicationWords(const QByteArray& bytes);
QString publicationTag(const QString& deviceId);
void classifyPublication(MIDIEndpointInfo& endpoint, const QString& tag);
std::unique_ptr<IVirtualMIDIDevice> createNativeVirtualDevice();

} // namespace astro::midi::detail
