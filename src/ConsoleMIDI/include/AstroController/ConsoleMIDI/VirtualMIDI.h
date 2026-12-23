#pragma once

#include "AstroController/ConsoleMIDI/MIDITransport.h"

namespace astro::midi
{

/// One system-visible MIDI source/destination pair. Control operations are
/// serialized on the owner thread. Receive runs off-thread and must only
/// queue work. close() retires callbacks before returning.
class IVirtualMIDIDevice
{
public:
    using ReceiveCallback = std::function<void(const QByteArray&)>;
    virtual ~IVirtualMIDIDevice() = default;
    virtual bool open(const QString& deviceId, const QString& portName, ReceiveCallback receive,
                      QString* errorOut = nullptr) = 0;
    virtual bool send(const QByteArray& bytes, QString* errorOut = nullptr) = 0;
    virtual void close() = 0;
};

std::unique_ptr<IVirtualMIDIDevice> createVirtualMIDIDevice();

/// Startup budget for native publication diagnostics. Only the Windows
/// service worker enforces the timeout inside open().
int virtualMIDIOpenTimeoutMs();

class MIDIConnectionPolicy
{
public:
    static QString instanceId();
    static bool visible(const MIDIEndpointInfo& ep, bool allowMockConnections);
    static bool validate(const std::vector<MIDIEndpointInfo>& endpoints, const QString& inputId,
                         const QString& outputId, bool allowMockConnections, bool* isMock,
                         QString* errorOut = nullptr);
};

} // namespace astro::midi
