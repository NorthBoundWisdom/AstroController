#include "AstroController/ConsoleMIDI/UniversalPackets.h"
#include "VirtualMIDIPrivate.h"

#include "CoreClient.h"

namespace astro::midi::detail
{
namespace
{

struct PublicationReceiver
{
    std::mutex mutex;
    UniversalPackets::Reader reader;
    IVirtualMIDIDevice::ReceiveCallback receive;
};

class CoreVirtualMIDI final : public IVirtualMIDIDevice
{
public:
    ~CoreVirtualMIDI() override { close(); }

    bool open(const QString& deviceId, const QString& portName,
              ReceiveCallback receive, QString* error) override
    {
        close();
        const auto tag = publicationTag(deviceId);
        if (tag.isEmpty() || portName.isEmpty())
            return failMidi(error, QStringLiteral("Invalid CoreMIDI publication identity"));
        auto ctx = std::make_shared<PublicationReceiver>();
        ctx->receive = std::move(receive);
        receiver_ = ctx;
        // Start with the identity as temporary name so concurrent enumeration
        // cannot see an unmarked endpoint while setting its properties.
        CFStringRef identity = tag.toCFString();
        CFStringRef name = portName.toCFString();
        const char* stage = "client";
        MIDIClientRef client = 0;
        OSStatus status = coreClient(client);
        if (status == noErr)
        {
            stage = "source";
            status = MIDISourceCreateWithProtocol(client, identity, kMIDIProtocol_1_0, &source_);
        }
        if (status == noErr)
        {
            stage = "destination";
            status = MIDIDestinationCreateWithProtocol(
                client, identity, kMIDIProtocol_1_0, &destination_, ^(const MIDIEventList* list, void*) {
                    std::lock_guard lock(ctx->mutex);
                    if (!ctx->receive || !list)
                        return;
                    const auto* packet = &list->packet[0];
                    for (UInt32 i = 0; i < list->numPackets; ++i)
                    {
                        for (const auto& bytes : ctx->reader.feed(packet->words, packet->wordCount))
                            ctx->receive(bytes);
                        packet = MIDIEventPacketNext(packet);
                    }
                });
        }

        for (const auto endpoint : {source_, destination_})
        {
            if (status == noErr)
            {
                stage = "identity";
                status = MIDIObjectSetStringProperty(endpoint, kMIDIPropertyModel, identity);
            }
            if (status == noErr)
            {
                stage = "name";
                status = MIDIObjectSetStringProperty(endpoint, kMIDIPropertyName, name);
            }
            if (status == noErr)
                (void)MIDIObjectSetStringProperty(endpoint, kMIDIPropertyDisplayName, name);
        }
        CFRelease(identity);
        CFRelease(name);
        if (status != noErr)
        {
            close();
            return failMidi(error, QStringLiteral("CoreMIDI publication failed (%1, %2)").arg(status).arg(QString::fromLatin1(stage)));
        }
        return true;
    }

    bool send(const QByteArray& bytes, QString* error) override
    {
        const auto words = publicationWords(bytes);
        if (!source_ || words.empty() || words.size() > 64)
            return failMidi(error, QStringLiteral("Invalid or unavailable CoreMIDI publication"));
        MIDIEventList events{};
        auto* packet = MIDIEventListInit(&events, kMIDIProtocol_1_0);
        if (!MIDIEventListAdd(&events, sizeof(events), packet, 0, words.size(), words.data()))
            return failMidi(error, QStringLiteral("CoreMIDI packet too large"));
        const auto status = MIDIReceivedEventList(source_, &events);
        return status == noErr || failMidi(error, QStringLiteral("CoreMIDI send failed (%1)").arg(status));
    }

    void close() override
    {
        if (receiver_)
        {
            std::lock_guard lock(receiver_->mutex);
            receiver_->receive = {};
        }
        if (destination_)
            MIDIEndpointDispose(destination_);
        if (source_)
            MIDIEndpointDispose(source_);
        destination_ = source_ = 0;
        receiver_.reset();
    }

private:
    std::shared_ptr<PublicationReceiver> receiver_;
    MIDIEndpointRef source_ = 0;
    MIDIEndpointRef destination_ = 0;
};

} // namespace

std::unique_ptr<IVirtualMIDIDevice> createNativeVirtualDevice()
{
    return std::make_unique<CoreVirtualMIDI>();
}

} // namespace astro::midi::detail
