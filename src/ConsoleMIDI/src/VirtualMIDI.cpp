#include "AstroController/ConsoleMIDI/UniversalPackets.h"
#include "VirtualMIDIPrivate.h"

#include <QCoreApplication>
#include <QRegularExpression>
#include <QUuid>
#include <algorithm>

namespace astro::midi
{

QString MIDIConnectionPolicy::instanceId()
{
    static const QString uuid = QUuid::createUuid().toString(QUuid::Id128);
    return uuid;
}

bool MIDIConnectionPolicy::visible(const MIDIEndpointInfo& ep, bool allowMockConnections)
{
    if (ep.isOffline)
        return false;
    if (!ep.isMock)
        return true;
    return allowMockConnections && ep.isVirtual && !ep.isHardware && !ep.mockInstance.isEmpty() &&
           ep.mockInstance != instanceId() && !ep.mockDeviceId.isEmpty() && ep.mockPid > 0 &&
           ep.mockPid != QCoreApplication::applicationPid();
}

bool MIDIConnectionPolicy::validate(const std::vector<MIDIEndpointInfo>& endpoints,
                                    const QString& inputId, const QString& outputId,
                                    bool allowMockConnections, bool* isMock, QString* errorOut)
{
    if (isMock)
        *isMock = false;
    auto resolve = [&](const QString& id, MIDIDirection direction) -> const MIDIEndpointInfo*
    {
        const MIDIEndpointInfo* match = nullptr;
        for (const auto& ep : endpoints)
        {
            if (ep.direction == direction && ep.id == id && !id.isEmpty())
            {
                if (match || !visible(ep, allowMockConnections))
                    return nullptr;
                match = &ep;
            }
        }
        return match;
    };
    const auto* input = resolve(inputId, MIDIDirection::Input);
    const auto* output = resolve(outputId, MIDIDirection::Output);
    if ((!input && !output) || (!inputId.isEmpty() && !input) || (!outputId.isEmpty() && !output))
        return detail::failMidi(errorOut,
                                QStringLiteral("MIDI endpoint unavailable or not allowed"));

    if ((input && input->isMock) || (output && output->isMock))
    {
        if (!input || !output || !input->isMock || !output->isMock ||
            input->mockInstance != output->mockInstance || input->mockPid != output->mockPid ||
            input->mockDeviceId != output->mockDeviceId)
            return detail::failMidi(errorOut,
                                    QStringLiteral("Select both ports of one Mock device"));
        if (isMock)
            *isMock = true;
    }
    return true;
}

namespace detail
{

// Some control surfaces encode a single action as multiple explicit CCs.
std::vector<uint32_t> publicationWords(const QByteArray& bytes)
{
    std::vector<uint32_t> words;
    for (qsizetype pos = 0; pos < bytes.size();)
    {
        const auto status = static_cast<quint8>(bytes[pos]);
        const auto length = status == 0xf0 ? bytes.indexOf('\xF7', pos) - pos + 1
                                           : (status >= 0xc0 && status <= 0xdf ? 2 : 3);
        if (length <= 0 || length > bytes.size() - pos)
            return {};
        const auto message = UniversalPackets::encodeMessage(bytes.mid(pos, length));
        if (!message)
            return {};
        words.insert(words.end(), message->begin(), message->end());
        pos += length;
    }
    return words;
}

QString publicationTag(const QString& deviceId)
{
    static const QRegularExpression valid(QStringLiteral("^[a-z0-9-]{1,20}\\z"));
    if (!valid.match(deviceId).hasMatch())
        return {};
    const auto uuidBytes = QByteArray::fromHex(MIDIConnectionPolicy::instanceId().toLatin1());
    const auto uuid =
        uuidBytes.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals);
    return QStringLiteral("astro.m1.%1.%2.%3")
        .arg(QString::fromLatin1(uuid), QString::number(QCoreApplication::applicationPid(), 16),
             deviceId);
}

void classifyPublication(MIDIEndpointInfo& ep, const QString& tag)
{
    if (!tag.startsWith(QStringLiteral("astro.m1.")))
        return;
    ep.isMock = true;
    ep.isVirtual = true;
    ep.isHardware = false;
    ep.id += QLatin1Char('|') + tag; // Do not silently reopen a recycled platform address.
    static const QRegularExpression valid(QStringLiteral(
        "^astro\\.m1\\.([A-Za-z0-9_-]{22})\\.([a-f0-9]{1,8})\\.([a-z0-9-]{1,20})\\z"));
    const auto parsed = valid.match(tag);
    if (!parsed.hasMatch())
        return;
    const auto uuid =
        QByteArray::fromBase64(parsed.captured(1).toLatin1(), QByteArray::Base64UrlEncoding);
    ep.mockInstance = QString::fromLatin1(uuid.toHex());
    ep.mockPid = parsed.captured(2).toLongLong(nullptr, 16);
    ep.mockDeviceId = parsed.captured(3);
}

} // namespace detail

int virtualMIDIOpenTimeoutMs()
{
#if defined(ASTRO_HAVE_WINDOWS_MIDI_SERVICES)
    // Optional cold-start diagnostic. Windows can spend two 10-second waits
    // registering a software device. Keep the normal UI budget unchanged.
    const int requested = qEnvironmentVariableIntValue("ASTRO_MIDI_OPEN_TIMEOUT_MS");
    if (requested >= 5000)
        return std::min(requested, 30000);
#endif
    return 5000;
}

std::unique_ptr<IVirtualMIDIDevice> createVirtualMIDIDevice()
{
#if defined(ASTRO_HAVE_COREMIDI) || (defined(ASTRO_HAVE_ALSA) && ASTRO_HAVE_ALSA) ||               \
    defined(ASTRO_HAVE_WINDOWS_MIDI_SERVICES)
    return detail::createNativeVirtualDevice();
#else
    class Unavailable final : public IVirtualMIDIDevice
    {
    public:
        bool open(const QString&, const QString&, ReceiveCallback, QString* error) override
        {
#ifdef Q_OS_WIN
            return detail::failMidi(
                error, QStringLiteral("Requires a Windows MIDI Services SDK build and runtime"));
#else
            return detail::failMidi(
                error, QStringLiteral("ALSA Sequencer support is not enabled in this build"));
#endif
        }
        bool send(const QByteArray&, QString* error) override
        {
            return detail::failMidi(error, QStringLiteral("Virtual MIDI is unavailable"));
        }
        void close() override {}
    };
    return std::make_unique<Unavailable>();
#endif
}

} // namespace astro::midi
