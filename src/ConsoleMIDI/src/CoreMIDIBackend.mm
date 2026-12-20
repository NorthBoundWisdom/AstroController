#include "AstroController/ConsoleMIDI/MIDITransport.h"
#include "AstroController/ConsoleMIDI/UniversalPackets.h"

#include <CoreFoundation/CoreFoundation.h>
#include <CoreMIDI/CoreMIDI.h>
#include <mach/mach_time.h>

#include <QRegularExpression>

#include <QDateTime>

#include <atomic>
#include <cstring>
#include <memory>
#include <mutex>
#include <vector>

namespace astro::midi
{

namespace
{

QString cfStringToQString(CFStringRef cfStr)
{
    if (cfStr == nullptr)
    {
        return {};
    }
    const CFIndex length = CFStringGetLength(cfStr);
    const CFIndex maxSize = CFStringGetMaximumSizeForEncoding(length, kCFStringEncodingUTF8) + 1;
    std::vector<char> buffer(static_cast<std::size_t>(maxSize), '\0');
    if (CFStringGetCString(cfStr, buffer.data(), maxSize, kCFStringEncodingUTF8))
    {
        return QString::fromUtf8(buffer.data());
    }
    return {};
}

QString getStringProperty(MIDIObjectRef object, CFStringRef property)
{
    CFStringRef value = nullptr;
    if (MIDIObjectGetStringProperty(object, property, &value) != noErr || value == nullptr)
    {
        return {};
    }
    QString result = cfStringToQString(value);
    CFRelease(value);
    return result;
}

bool isObjectOffline(MIDIObjectRef object)
{
    SInt32 offline = 0;
    return MIDIObjectGetIntegerProperty(object, kMIDIPropertyOffline, &offline) == noErr
        && offline != 0;
}

bool isEndpointOffline(MIDIEndpointRef endpoint, MIDIEntityRef entity)
{
    if (isObjectOffline(endpoint))
    {
        return true;
    }
    if (entity == 0)
    {
        return false;
    }
    if (isObjectOffline(entity))
    {
        return true;
    }
    MIDIDeviceRef device = 0;
    if (MIDIEntityGetDevice(entity, &device) == noErr && device != 0)
    {
        return isObjectOffline(device);
    }
    return false;
}

std::optional<MIDIEndpointInfo> describeEndpoint(MIDIEndpointRef endpoint, MIDIDirection direction)
{
    if (endpoint == 0)
    {
        return std::nullopt;
    }

    MIDIUniqueID uniqueId = 0;
    if (MIDIObjectGetIntegerProperty(endpoint, kMIDIPropertyUniqueID, &uniqueId) != noErr)
    {
        return std::nullopt;
    }

    MIDIEntityRef entity = 0;
    const bool hasEntity = (MIDIEndpointGetEntity(endpoint, &entity) == noErr && entity != 0);

    MIDIEndpointInfo info;
    info.id = QString::number(uniqueId);
    if (hasEntity)
    {
        MIDIDeviceRef device = 0;
        MIDIUniqueID deviceUniqueId = 0;
        if (MIDIEntityGetDevice(entity, &device) == noErr && device != 0
            && MIDIObjectGetIntegerProperty(device, kMIDIPropertyUniqueID, &deviceUniqueId) == noErr)
        {
            info.deviceId = QString::number(deviceUniqueId);
            SInt32 usb = 0;
            if (direction == MIDIDirection::Input &&
                getStringProperty(device, kMIDIPropertyDriverOwner) ==
                    QStringLiteral("com.apple.AppleMIDIUSBDriver") &&
                MIDIObjectGetIntegerProperty(device, CFSTR("USBVendorProduct"), &usb) == noErr)
            {
                static const QRegularExpression port(QStringLiteral("^Port ([1-9][0-9]*)$"));
                info.usbVendorId = static_cast<quint32>(usb) >> 16;
                info.usbProductId = usb & 0xffff;
                info.portIndex =
                    port.match(getStringProperty(endpoint, kMIDIPropertyName)).captured(1).toInt();
                if (deviceUniqueId != 0)
                    info.physicalDeviceId = info.deviceId;
                info.transportInstance =
                    QStringLiteral("%1/%2/%3").arg(device).arg(entity).arg(endpoint);
            }
        }
        else if (MIDIObjectGetIntegerProperty(entity, kMIDIPropertyUniqueID, &deviceUniqueId) == noErr)
        {
            info.deviceId = QString::number(deviceUniqueId);
        }
    }
    info.direction = direction;
    info.name = getStringProperty(endpoint, kMIDIPropertyDisplayName);
    if (info.name.isEmpty())
    {
        info.name = getStringProperty(endpoint, kMIDIPropertyName);
    }
    info.manufacturer = getStringProperty(endpoint, kMIDIPropertyManufacturer);
    info.model = getStringProperty(endpoint, kMIDIPropertyModel);
    info.isVirtual = !hasEntity;
    info.isHardware = hasEntity;
    info.isOffline = isEndpointOffline(endpoint, hasEntity ? entity : 0);
    return info;
}

MIDIEndpointRef findOnlineEndpoint(const QString& endpointId, MIDIDirection direction, bool* isHardwareOut)
{
    bool ok = false;
    const MIDIUniqueID targetId = endpointId.toInt(&ok);
    if (!ok)
    {
        return 0;
    }

    const ItemCount count = (direction == MIDIDirection::Input)
        ? MIDIGetNumberOfSources()
        : MIDIGetNumberOfDestinations();

    for (ItemCount i = 0; i < count; ++i)
    {
        const MIDIEndpointRef endpoint = (direction == MIDIDirection::Input)
            ? MIDIGetSource(i)
            : MIDIGetDestination(i);
        if (endpoint == 0)
        {
            continue;
        }
        MIDIUniqueID uniqueId = 0;
        if (MIDIObjectGetIntegerProperty(endpoint, kMIDIPropertyUniqueID, &uniqueId) != noErr
            || uniqueId != targetId)
        {
            continue;
        }
        MIDIEntityRef entity = 0;
        const bool hasEntity = (MIDIEndpointGetEntity(endpoint, &entity) == noErr && entity != 0);
        if (isEndpointOffline(endpoint, hasEntity ? entity : 0))
        {
            continue;
        }
        if (isHardwareOut != nullptr)
        {
            *isHardwareOut = hasEntity;
        }
        return endpoint;
    }

    return 0;
}

struct InputCallbackContext
{
    std::atomic<bool> active{true};
    QString endpointId;
    bool isHardware = false;
    UniversalPackets::Reader reader; // Confined to CoreMIDI receive callback thread
    std::mutex callbackMutex;
    std::shared_ptr<const IMIDITransport::ReceiveCallback> callback;
};

class CoreMIDIBackend final : public IMIDITransport
{
public:
    CoreMIDIBackend()
    {
        // Create a read-only client handle; never open any endpoints or send bytes here.
        const OSStatus status = MIDIClientCreateWithBlock(
            CFSTR("AstroControllerCoreMIDI"),
            &client_,
            ^(const MIDINotification*) {
                // Intentionally non-blocking no-op notification block.
            });
        if (status != noErr)
        {
            client_ = 0;
        }
    }

    ~CoreMIDIBackend() override
    {
        closeAll();
        if (client_ != 0)
        {
            MIDIClientDispose(client_);
            client_ = 0;
        }
    }

    std::vector<MIDIEndpointInfo> listEndpoints() const override
    {
        std::vector<MIDIEndpointInfo> result;

        const ItemCount sourceCount = MIDIGetNumberOfSources();
        for (ItemCount i = 0; i < sourceCount; ++i)
        {
            if (auto info = describeEndpoint(MIDIGetSource(i), MIDIDirection::Input);
                info.has_value())
            {
                result.push_back(std::move(*info));
            }
        }

        const ItemCount destCount = MIDIGetNumberOfDestinations();
        for (ItemCount i = 0; i < destCount; ++i)
        {
            if (auto info = describeEndpoint(MIDIGetDestination(i), MIDIDirection::Output);
                info.has_value())
            {
                result.push_back(std::move(*info));
            }
        }

        return result;
    }

    bool openInput(const QString& endpointId, QString* errorOut = nullptr) override
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        if (client_ == 0)
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("CoreMIDI client is not initialized");
            }
            return false;
        }

        closeInputLocked();

        bool isHardware = false;
        const MIDIEndpointRef source =
            findOnlineEndpoint(endpointId, MIDIDirection::Input, &isHardware);
        if (source == 0)
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("CoreMIDI input endpoint not found or offline: %1")
                                .arg(endpointId);
            }
            return false;
        }

        auto ctx = std::make_shared<InputCallbackContext>();
        ctx->endpointId = endpointId;
        ctx->isHardware = isHardware;
        ctx->callback = sharedCallback_;

        MIDIPortRef port = 0;
        const OSStatus createStatus = MIDIInputPortCreateWithProtocol(
            client_,
            CFSTR("AstroControllerInput"),
            kMIDIProtocol_1_0,
            &port,
            ^(const MIDIEventList* evtlist, void*) {
                if (evtlist == nullptr || !ctx->active.load(std::memory_order_acquire))
                {
                    return;
                }

                const auto arrival = std::chrono::steady_clock::now();
                const auto ticks = mach_absolute_time();
                static const auto timebase = []
                {
                    mach_timebase_info_data_t tb{};
                    mach_timebase_info(&tb);
                    return tb;
                }();
                std::shared_ptr<const ReceiveCallback> cb;
                {
                    std::lock_guard<std::mutex> cbLock(ctx->callbackMutex);
                    cb = ctx->callback;
                }

                const MIDIEventPacket* packet = &evtlist->packet[0];
                for (UInt32 i = 0; i < evtlist->numPackets; ++i)
                {
                    const auto decoded = ctx->reader.feed(
                        packet->words,
                        static_cast<std::size_t>(packet->wordCount));
                    if (cb && *cb && !decoded.empty())
                    {
                        const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
                        for (const QByteArray& bytes : decoded)
                        {
                            MIDIMessage msg;
                            msg.data = bytes;
                            msg.timestampMs = nowMs;
                            msg.receivedAt = arrival;
                            if (packet->timeStamp > 0 && packet->timeStamp < ticks &&
                                timebase.denom)
                            {
                                const auto delay = static_cast<double>(ticks - packet->timeStamp) *
                                                   timebase.numer / timebase.denom;
                                msg.receivedAt -=
                                    std::chrono::nanoseconds(static_cast<qint64>(delay));
                            }
                            msg.endpointId = ctx->endpointId;
                            msg.isHardwareOrigin = ctx->isHardware;
                            (*cb)(msg);
                        }
                    }
                    packet = MIDIEventPacketNext(packet);
                }
            });

        if (createStatus != noErr)
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("MIDIInputPortCreateWithProtocol failed (OSStatus %1)")
                                .arg(static_cast<int>(createStatus));
            }
            return false;
        }

        const OSStatus connectStatus = MIDIPortConnectSource(port, source, nullptr);
        if (connectStatus != noErr)
        {
            MIDIPortDispose(port);
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("MIDIPortConnectSource failed (OSStatus %1)")
                                .arg(static_cast<int>(connectStatus));
            }
            return false;
        }

        inputPort_ = port;
        inputEndpoint_ = source;
        openedInputId_ = endpointId;
        inputContext_ = std::move(ctx);
        return true;
    }

    bool openOutput(const QString& endpointId, QString* errorOut = nullptr) override
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        if (client_ == 0)
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("CoreMIDI client is not initialized");
            }
            return false;
        }

        closeOutputLocked();

        const MIDIEndpointRef dest = findOnlineEndpoint(endpointId, MIDIDirection::Output, nullptr);
        if (dest == 0)
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("CoreMIDI output endpoint not found or offline: %1")
                                .arg(endpointId);
            }
            return false;
        }

        MIDIPortRef port = 0;
        const OSStatus status = MIDIOutputPortCreate(client_, CFSTR("AstroControllerOutput"), &port);
        if (status != noErr)
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("MIDIOutputPortCreate failed (OSStatus %1)")
                                .arg(static_cast<int>(status));
            }
            return false;
        }

        outputPort_ = port;
        outputEndpoint_ = dest;
        openedOutputId_ = endpointId;
        return true;
    }

    void closeAll() override
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        closeInputLocked();
        closeOutputLocked();
    }

    bool send(const QByteArray& bytes, QString* errorOut = nullptr) override
    {
        if (bytes.isEmpty())
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("Cannot send empty MIDI payload");
            }
            return false;
        }

        std::lock_guard<std::mutex> lock(stateMutex_);
        // Default-safe gate: refuse any send unless an output endpoint was explicitly opened.
        if (outputPort_ == 0 || outputEndpoint_ == 0 || openedOutputId_.isEmpty())
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("No CoreMIDI output endpoint is explicitly open");
            }
            return false;
        }

        // Reject offline or replaced destinations.
        const MIDIEndpointRef currentDest =
            findOnlineEndpoint(openedOutputId_, MIDIDirection::Output, nullptr);
        if (currentDest == 0 || currentDest != outputEndpoint_)
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("CoreMIDI output endpoint is offline or changed: %1")
                                .arg(openedOutputId_);
            }
            return false;
        }

        const std::size_t packetListSize = sizeof(MIDIPacketList) + static_cast<std::size_t>(bytes.size()) + 64U;
        std::vector<Byte> buffer(packetListSize, 0);
        auto* packetList = reinterpret_cast<MIDIPacketList*>(buffer.data());
        MIDIPacket* packet = MIDIPacketListInit(packetList);
        packet = MIDIPacketListAdd(
            packetList,
            buffer.size(),
            packet,
            0,
            static_cast<ByteCount>(bytes.size()),
            reinterpret_cast<const Byte*>(bytes.constData()));

        if (packet == nullptr)
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("Failed to build CoreMIDI packet list");
            }
            return false;
        }

        const OSStatus status = MIDISend(outputPort_, outputEndpoint_, packetList);
        if (status != noErr)
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("MIDISend failed (OSStatus %1)")
                                .arg(static_cast<int>(status));
            }
            return false;
        }

        return true;
    }

    void setReceiveCallback(ReceiveCallback callback) override
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        if (callback)
        {
            sharedCallback_ = std::make_shared<const ReceiveCallback>(std::move(callback));
        }
        else
        {
            sharedCallback_.reset();
        }

        if (inputContext_)
        {
            std::lock_guard<std::mutex> cbLock(inputContext_->callbackMutex);
            inputContext_->callback = sharedCallback_;
        }
    }

    bool isInputOpen() const override
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        return inputPort_ != 0 && inputEndpoint_ != 0 &&
               findOnlineEndpoint(openedInputId_, MIDIDirection::Input, nullptr) == inputEndpoint_;
    }

    bool isOutputOpen() const override
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        return outputPort_ != 0 && !openedOutputId_.isEmpty();
    }

    QString openedInputId() const override
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        return openedInputId_;
    }

    QString openedOutputId() const override
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        return openedOutputId_;
    }

private:
    void closeInputLocked()
    {
        if (inputContext_)
        {
            inputContext_->active.store(false, std::memory_order_release);
        }
        if (inputPort_ != 0 && inputEndpoint_ != 0)
        {
            MIDIPortDisconnectSource(inputPort_, inputEndpoint_);
        }
        if (inputPort_ != 0)
        {
            MIDIPortDispose(inputPort_);
            inputPort_ = 0;
        }
        inputEndpoint_ = 0;
        openedInputId_.clear();
        inputContext_.reset();
    }

    void closeOutputLocked()
    {
        if (outputPort_ != 0)
        {
            MIDIPortDispose(outputPort_);
            outputPort_ = 0;
        }
        outputEndpoint_ = 0;
        openedOutputId_.clear();
    }

    mutable std::mutex stateMutex_;
    MIDIClientRef client_ = 0;
    MIDIPortRef inputPort_ = 0;
    MIDIPortRef outputPort_ = 0;
    MIDIEndpointRef inputEndpoint_ = 0;
    MIDIEndpointRef outputEndpoint_ = 0;
    QString openedInputId_;
    QString openedOutputId_;
    std::shared_ptr<const ReceiveCallback> sharedCallback_;
    std::shared_ptr<InputCallbackContext> inputContext_;
};

} // namespace

namespace detail
{

std::unique_ptr<IMIDITransport> createCoreMIDITransport()
{
    return std::make_unique<CoreMIDIBackend>();
}

} // namespace detail

} // namespace astro::midi
