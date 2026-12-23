#include "AstroController/ConsoleMIDI/MIDITransport.h"

#include "VirtualMIDIPrivate.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <mutex>
#include <thread>
#include <vector>

#if defined(ASTRO_HAVE_ALSA) && ASTRO_HAVE_ALSA
#include <alsa/asoundlib.h>
#include <poll.h>
#include <sys/stat.h>
#endif

namespace astro::midi
{

namespace
{

#if defined(ASTRO_HAVE_ALSA) && ASTRO_HAVE_ALSA

bool parseAlsaPortId(const QString& id, int* clientOut, int* portOut)
{
    const QStringList parts = id.section(QLatin1Char('|'), 0, 0).split(QLatin1Char(':'));
    if (parts.size() != 2)
    {
        return false;
    }
    bool okClient = false;
    bool okPort = false;
    const int client = parts[0].toInt(&okClient);
    const int port = parts[1].toInt(&okPort);
    if (!okClient || !okPort || client < 0 || port < 0)
    {
        return false;
    }
    *clientOut = client;
    *portOut = port;
    return true;
}

// A sequencer client name is not evidence of a physical USB input. Walk
// from the kernel client's sound card to the actual USB device in sysfs.
void describeUSB(MIDIEndpointInfo& endpoint, int card, int port)
{
    if (card < 0)
        return;
    const QString node =
        QFileInfo(QStringLiteral("/sys/class/sound/card%1/device").arg(card)).canonicalFilePath();
    if (!node.startsWith(QStringLiteral("/sys/")))
        return;
    struct stat attachment{};
    if (::stat(QFile::encodeName(node).constData(), &attachment) != 0)
        return;
    QDir dir(node);
    do
    {
        QFile vendor(dir.filePath(QStringLiteral("idVendor")));
        QFile product(dir.filePath(QStringLiteral("idProduct")));
        if (!vendor.open(QIODevice::ReadOnly) || !product.open(QIODevice::ReadOnly))
            continue;
        endpoint.usbVendorId = vendor.readLine().trimmed().toInt(nullptr, 16);
        endpoint.usbProductId = product.readLine().trimmed().toInt(nullptr, 16);
        endpoint.portIndex = port + 1;
        endpoint.transportInstance =
            node + QLatin1Char(':') + QString::number(static_cast<qulonglong>(attachment.st_ino));
        endpoint.physicalDeviceId = endpoint.transportInstance;
        return;
    } while (dir.cdUp() && dir.path() != QStringLiteral("/sys"));
}

bool currentAddress(snd_seq_t* seq, const QString& expected, int client, int port)
{
    snd_seq_client_info_t* info = nullptr;
    snd_seq_client_info_alloca(&info);
    if (snd_seq_get_any_client_info(seq, client, info) < 0)
        return false;
    MIDIEndpointInfo ep;
    ep.id = QStringLiteral("%1:%2").arg(client).arg(port);
    if (snd_seq_client_info_get_type(info) != SND_SEQ_KERNEL_CLIENT)
        detail::classifyPublication(ep, QString::fromUtf8(snd_seq_client_info_get_name(info)));
    return ep.id == expected && MIDIConnectionPolicy::visible(ep, true);
}

bool sendEvents(snd_seq_t* seq, int source, const QByteArray& bytes, bool compound, QString* error)
{
    snd_midi_event_t* raw = nullptr;
    if (bytes.isEmpty() || snd_midi_event_new(bytes.size() + 16, &raw) < 0)
        return detail::failMidi(error, QStringLiteral("ALSA MIDI encoder unavailable"));
    // Variable-length events reference the encoder buffer until output_direct returns.
    const std::unique_ptr<snd_midi_event_t, decltype(&snd_midi_event_free)> encoder(
        raw, snd_midi_event_free);
    for (qsizetype pos = 0; pos < bytes.size();)
    {
        snd_seq_event_t ev;
        snd_seq_ev_clear(&ev);
        snd_seq_ev_set_source(&ev, static_cast<unsigned char>(source));
        snd_seq_ev_set_subs(&ev);
        snd_seq_ev_set_direct(&ev);
        const long count = snd_midi_event_encode(
            encoder.get(), reinterpret_cast<const unsigned char*>(bytes.constData() + pos),
            bytes.size() - pos, &ev);
        if (count <= 0 || ev.type == SND_SEQ_EVENT_NONE ||
            snd_seq_event_output_direct(seq, &ev) < 0)
            return detail::failMidi(error, QStringLiteral("ALSA MIDI event output failed"));
        // The existing physical path only emits one event per request.
        if (!compound)
            break;
        pos += count;
    }
    return true;
}

class AlsaVirtualMIDI final : public IVirtualMIDIDevice
{
public:
    ~AlsaVirtualMIDI() override
    {
        close();
    }

    bool open(const QString& deviceId, const QString& portName, ReceiveCallback receive,
              QString* error) override
    {
        close();
        const auto identity = detail::publicationTag(deviceId).toLatin1();
        if (identity.isEmpty() || portName.isEmpty())
            return detail::failMidi(error, QStringLiteral("Invalid ALSA publication identity"));
        const int result = snd_seq_open(&seq_, "default", SND_SEQ_OPEN_DUPLEX, SND_SEQ_NONBLOCK);
        if (result < 0)
        {
            seq_ = nullptr;
            return detail::failMidi(
                error,
                QStringLiteral("ALSA Sequencer: %1").arg(QString::fromUtf8(snd_strerror(result))));
        }
        if (snd_seq_set_client_name(seq_, identity.constData()) >= 0)
            port_ = snd_seq_create_simple_port(
                seq_, portName.toUtf8().constData(),
                SND_SEQ_PORT_CAP_READ | SND_SEQ_PORT_CAP_SUBS_READ | SND_SEQ_PORT_CAP_WRITE |
                    SND_SEQ_PORT_CAP_SUBS_WRITE,
                SND_SEQ_PORT_TYPE_MIDI_GENERIC | SND_SEQ_PORT_TYPE_APPLICATION);
        const int count = snd_seq_poll_descriptors_count(seq_, POLLIN);
        if (port_ < 0 || count <= 0 || snd_midi_event_new(1024, &decoder_) < 0)
        {
            close();
            return detail::failMidi(error, QStringLiteral("ALSA virtual port setup failed"));
        }
        snd_midi_event_no_status(decoder_, 1);
        std::vector<pollfd> descriptors(static_cast<size_t>(count));
        if (snd_seq_poll_descriptors(seq_, descriptors.data(), count, POLLIN) != count)
        {
            close();
            return detail::failMidi(error, QStringLiteral("ALSA MIDI polling unavailable"));
        }
        running_ = true;
        thread_ = std::thread(
            [this, fds = std::move(descriptors), cb = std::move(receive)]() mutable
            {
                while (running_)
                {
                    const auto ready = ::poll(fds.data(), fds.size(), 20);
                    if (ready == 0 || (ready < 0 && errno == EINTR))
                        continue;
                    if (ready < 0 ||
                        std::any_of(
                            fds.begin(), fds.end(), [](const pollfd& fd)
                            { return (fd.revents & (POLLERR | POLLHUP | POLLNVAL)) != 0; }))
                        break;
                    while (running_)
                    {
                        unsigned char bytes[1024];
                        long length = 0;
                        {
                            std::lock_guard lock(mutex_);
                            snd_seq_event_t* event = nullptr;
                            if (snd_seq_event_input(seq_, &event) < 0 || !event)
                                break;
                            if (event->dest.port == port_)
                                length =
                                    snd_midi_event_decode(decoder_, bytes, sizeof(bytes), event);
                            snd_seq_free_event(event);
                        }
                        if (length > 0 && cb)
                            cb(QByteArray(reinterpret_cast<const char*>(bytes), length));
                    }
                }
                running_ = false;
            });
        return true;
    }

    bool send(const QByteArray& bytes, QString* error) override
    {
        std::lock_guard lock(mutex_);
        if (!running_ || !seq_)
            return detail::failMidi(error, QStringLiteral("ALSA virtual port unavailable"));
        return sendEvents(seq_, port_, bytes, true, error);
    }

    void close() override
    {
        running_ = false;
        if (thread_.joinable())
            thread_.join();
        if (decoder_)
            snd_midi_event_free(decoder_);
        if (seq_)
            snd_seq_close(seq_);
        seq_ = nullptr;
        decoder_ = nullptr;
        port_ = -1;
    }

private:
    snd_seq_t* seq_ = nullptr;
    snd_midi_event_t* decoder_ = nullptr;
    int port_ = -1;
    std::mutex mutex_;
    std::atomic<bool> running_{false};
    std::thread thread_;
};

class AlsaMIDIBackend final : public IMIDITransport
{
public:
    AlsaMIDIBackend()
    {
        if (snd_seq_open(&seq_, "default", SND_SEQ_OPEN_DUPLEX, SND_SEQ_NONBLOCK) == 0)
        {
            snd_seq_set_client_name(seq_, "AstroController");
            selfClientId_ = snd_seq_client_id(seq_);
        }
        else
        {
            seq_ = nullptr;
        }
    }

    ~AlsaMIDIBackend() override
    {
        closeAll();
        if (seq_ != nullptr)
        {
            snd_seq_close(seq_);
            seq_ = nullptr;
        }
    }

    std::vector<MIDIEndpointInfo> listEndpoints() const override
    {
        std::vector<MIDIEndpointInfo> endpoints;
        std::lock_guard<std::mutex> lock(stateMutex_);
        if (seq_ == nullptr)
        {
            return endpoints;
        }

        snd_seq_client_info_t* cinfo = nullptr;
        snd_seq_port_info_t* pinfo = nullptr;
        snd_seq_client_info_alloca(&cinfo);
        snd_seq_port_info_alloca(&pinfo);

        snd_seq_client_info_set_client(cinfo, -1);
        while (snd_seq_query_next_client(seq_, cinfo) >= 0)
        {
            const int clientId = snd_seq_client_info_get_client(cinfo);
            if (clientId == SND_SEQ_CLIENT_SYSTEM || clientId == selfClientId_)
            {
                continue;
            }
            const bool isKernel = (snd_seq_client_info_get_type(cinfo) == SND_SEQ_KERNEL_CLIENT);
            const QString clientName = QString::fromUtf8(snd_seq_client_info_get_name(cinfo));

            snd_seq_port_info_set_client(pinfo, clientId);
            snd_seq_port_info_set_port(pinfo, -1);
            while (snd_seq_query_next_port(seq_, pinfo) >= 0)
            {
                const unsigned int caps = snd_seq_port_info_get_capability(pinfo);
                const unsigned int type = snd_seq_port_info_get_type(pinfo);
                if ((type & SND_SEQ_PORT_TYPE_MIDI_GENERIC) == 0)
                {
                    continue;
                }

                const int portId = snd_seq_port_info_get_port(pinfo);
                const QString portName = QString::fromUtf8(snd_seq_port_info_get_name(pinfo));
                const QString fullId = QStringLiteral("%1:%2").arg(clientId).arg(portId);

                if ((caps & (SND_SEQ_PORT_CAP_READ | SND_SEQ_PORT_CAP_SUBS_READ))
                    == (SND_SEQ_PORT_CAP_READ | SND_SEQ_PORT_CAP_SUBS_READ))
                {
                    MIDIEndpointInfo ep;
                    ep.id = fullId;
                    ep.deviceId = QString::number(clientId);
                    ep.name = portName;
                    ep.manufacturer = clientName;
                    ep.model = portName;
                    ep.direction = MIDIDirection::Input;
                    if (isKernel)
                        describeUSB(ep, snd_seq_client_info_get_card(cinfo), portId);
                    ep.isVirtual = !isKernel;
                    ep.isHardware = isKernel;
                    ep.isOffline = false;
                    if (!isKernel)
                        detail::classifyPublication(ep, clientName);
                    endpoints.push_back(std::move(ep));
                }

                if ((caps & (SND_SEQ_PORT_CAP_WRITE | SND_SEQ_PORT_CAP_SUBS_WRITE))
                    == (SND_SEQ_PORT_CAP_WRITE | SND_SEQ_PORT_CAP_SUBS_WRITE))
                {
                    MIDIEndpointInfo ep;
                    ep.id = fullId;
                    ep.deviceId = QString::number(clientId);
                    ep.name = portName;
                    ep.manufacturer = clientName;
                    ep.model = portName;
                    ep.direction = MIDIDirection::Output;
                    ep.isVirtual = !isKernel;
                    ep.isHardware = isKernel;
                    ep.isOffline = false;
                    if (!isKernel)
                        detail::classifyPublication(ep, clientName);
                    endpoints.push_back(std::move(ep));
                }
            }
        }

        return endpoints;
    }

    bool openInput(const QString& endpointId, QString* errorOut = nullptr) override
    {
        int remoteClient = -1;
        int remotePort = -1;
        if (!parseAlsaPortId(endpointId, &remoteClient, &remotePort))
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("Invalid ALSA endpoint ID: %1").arg(endpointId);
            }
            return false;
        }

        stopPollThread();

        std::lock_guard<std::mutex> lock(stateMutex_);
        if (seq_ == nullptr)
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("ALSA sequencer is not open");
            }
            return false;
        }

        closeInputPortLocked();

        const int localPort = snd_seq_create_simple_port(
            seq_,
            "AstroControllerInput",
            SND_SEQ_PORT_CAP_WRITE | SND_SEQ_PORT_CAP_SUBS_WRITE,
            SND_SEQ_PORT_TYPE_MIDI_GENERIC | SND_SEQ_PORT_TYPE_APPLICATION);
        if (localPort < 0)
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("Failed to create ALSA input port");
            }
            return false;
        }

        if (!currentAddress(seq_, endpointId, remoteClient, remotePort)
            || snd_seq_connect_from(seq_, localPort, remoteClient, remotePort) < 0
            || !currentAddress(seq_, endpointId, remoteClient, remotePort))
        {
            snd_seq_delete_simple_port(seq_, localPort);
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("Failed to connect ALSA input %1").arg(endpointId);
            }
            return false;
        }

        localInputPort_ = localPort;
        remoteInputClient_ = remoteClient;
        remoteInputPort_ = remotePort;
        openedInputId_ = endpointId;

        snd_seq_client_info_t* source = nullptr;
        snd_seq_client_info_alloca(&source);
        hardwareSource_ = snd_seq_get_any_client_info(seq_, remoteClient, source) >= 0 &&
                          snd_seq_client_info_get_type(source) == SND_SEQ_KERNEL_CLIENT;
        inputLost_.store(false);
        pollRunning_.store(true, std::memory_order_release);
        pollThread_ = std::thread([this, endpointId]() { pollLoop(endpointId); });
        return true;
    }

    bool openOutput(const QString& endpointId, QString* errorOut = nullptr) override
    {
        int remoteClient = -1;
        int remotePort = -1;
        if (!parseAlsaPortId(endpointId, &remoteClient, &remotePort))
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("Invalid ALSA endpoint ID: %1").arg(endpointId);
            }
            return false;
        }

        std::lock_guard<std::mutex> lock(stateMutex_);
        if (seq_ == nullptr)
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("ALSA sequencer is not open");
            }
            return false;
        }

        closeOutputPortLocked();

        const int localPort = snd_seq_create_simple_port(
            seq_,
            "AstroControllerOutput",
            SND_SEQ_PORT_CAP_READ | SND_SEQ_PORT_CAP_SUBS_READ,
            SND_SEQ_PORT_TYPE_MIDI_GENERIC | SND_SEQ_PORT_TYPE_APPLICATION);
        if (localPort < 0)
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("Failed to create ALSA output port");
            }
            return false;
        }

        if (!currentAddress(seq_, endpointId, remoteClient, remotePort)
            || snd_seq_connect_to(seq_, localPort, remoteClient, remotePort) < 0
            || !currentAddress(seq_, endpointId, remoteClient, remotePort))
        {
            snd_seq_delete_simple_port(seq_, localPort);
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("Failed to connect ALSA output %1").arg(endpointId);
            }
            return false;
        }

        localOutputPort_ = localPort;
        remoteOutputClient_ = remoteClient;
        remoteOutputPort_ = remotePort;
        openedOutputId_ = endpointId;
        return true;
    }

    void closeAll() override
    {
        stopPollThread();
        std::lock_guard<std::mutex> lock(stateMutex_);
        closeInputPortLocked();
        closeOutputPortLocked();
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
        if (seq_ == nullptr || localOutputPort_ < 0 || openedOutputId_.isEmpty())
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("No ALSA output endpoint is open");
            }
            return false;
        }

        if (!currentAddress(seq_, openedOutputId_, remoteOutputClient_, remoteOutputPort_))
            return detail::failMidi(errorOut, QStringLiteral("ALSA destination changed"));
        return sendEvents(seq_, localOutputPort_, bytes,
                          openedOutputId_.contains(QStringLiteral("|astro.m1.")), errorOut);
    }

    void setReceiveCallback(ReceiveCallback callback) override
    {
        std::lock_guard<std::mutex> lock(callbackMutex_);
        receiveCallback_ = std::move(callback);
    }

    bool isInputOpen() const override
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        return localInputPort_ >= 0 && !openedInputId_.isEmpty() && !inputLost_.load();
    }

    bool isOutputOpen() const override
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        return localOutputPort_ >= 0 && !openedOutputId_.isEmpty();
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
    void stopPollThread()
    {
        pollRunning_.store(false, std::memory_order_release);
        if (pollThread_.joinable())
        {
            pollThread_.join();
        }
    }

    void closeInputPortLocked()
    {
        if (seq_ != nullptr && localInputPort_ >= 0)
        {
            snd_seq_disconnect_from(seq_, localInputPort_, remoteInputClient_, remoteInputPort_);
            snd_seq_delete_simple_port(seq_, localInputPort_);
        }
        localInputPort_ = -1;
        remoteInputClient_ = -1;
        remoteInputPort_ = -1;
        openedInputId_.clear();
    }

    void closeOutputPortLocked()
    {
        if (seq_ != nullptr && localOutputPort_ >= 0)
        {
            snd_seq_disconnect_to(seq_, localOutputPort_, remoteOutputClient_, remoteOutputPort_);
            snd_seq_delete_simple_port(seq_, localOutputPort_);
        }
        localOutputPort_ = -1;
        remoteOutputClient_ = -1;
        remoteOutputPort_ = -1;
        openedOutputId_.clear();
    }

    void pollLoop(const QString& endpointId)
    {
        snd_midi_event_t* decoder = nullptr;
        if (snd_midi_event_new(512, &decoder) < 0)
        {
            inputLost_.store(true);
            return;
        }
        snd_midi_event_no_status(decoder, 1);

        const int npfd = snd_seq_poll_descriptors_count(seq_, POLLIN);
        std::vector<struct pollfd> pfds(static_cast<std::size_t>(std::max(0, npfd)));
        if (npfd > 0)
        {
            snd_seq_poll_descriptors(seq_, pfds.data(), static_cast<unsigned int>(npfd), POLLIN);
        }

        unsigned char buffer[512];
        while (pollRunning_.load(std::memory_order_acquire))
        {
            if (pfds.empty())
            {
                break;
            }
            const int ready = ::poll(pfds.data(), pfds.size(), 50);
            if (ready == 0 || (ready < 0 && errno == EINTR))
                continue;
            if (ready < 0 || std::any_of(
                                 pfds.begin(), pfds.end(), [](const pollfd& fd)
                                 { return (fd.revents & (POLLERR | POLLHUP | POLLNVAL)) != 0; }))
            {
                inputLost_.store(true);
                break;
            }

            snd_seq_event_t* ev = nullptr;
            while (pollRunning_.load(std::memory_order_acquire))
            {
                const int rc = snd_seq_event_input(seq_, &ev);
                const auto arrival = std::chrono::steady_clock::now();
                if (rc == -EAGAIN || rc == -EINTR)
                    break;
                if (rc < 0 || !ev)
                {
                    inputLost_.store(true);
                    break;
                }
                if (ev->type == SND_SEQ_EVENT_PORT_SUBSCRIBED)
                {
                    snd_seq_free_event(ev);
                    continue;
                }
                if (ev->source.client != remoteInputClient_ ||
                    ev->source.port != remoteInputPort_ || ev->dest.port != localInputPort_ ||
                    ev->type == SND_SEQ_EVENT_PORT_UNSUBSCRIBED)
                {
                    snd_seq_free_event(ev);
                    inputLost_.store(true);
                    break;
                }
                const long len = snd_midi_event_decode(decoder, buffer, sizeof(buffer), ev);
                snd_seq_free_event(ev);
                if (len <= 0)
                {
                    continue;
                }

                ReceiveCallback cbCopy;
                {
                    std::lock_guard<std::mutex> cbLock(callbackMutex_);
                    cbCopy = receiveCallback_;
                }
                if (cbCopy)
                {
                    MIDIMessage msg;
                    msg.data = QByteArray(reinterpret_cast<const char*>(buffer), static_cast<qsizetype>(len));
                    msg.timestampMs = QDateTime::currentMSecsSinceEpoch();
                    msg.endpointId = endpointId;
                    msg.isHardwareOrigin = hardwareSource_;
                    msg.receivedAt = arrival;
                    cbCopy(msg);
                }
            }
            if (inputLost_.load())
                break;
        }
        inputLost_.store(true);
        snd_midi_event_free(decoder);
    }

    mutable std::mutex stateMutex_;
    std::mutex callbackMutex_;
    snd_seq_t* seq_ = nullptr;
    bool hardwareSource_ = false;
    std::atomic<bool> inputLost_{false};
    int selfClientId_ = -1;
    int localInputPort_ = -1;
    int localOutputPort_ = -1;
    int remoteInputClient_ = -1;
    int remoteInputPort_ = -1;
    int remoteOutputClient_ = -1;
    int remoteOutputPort_ = -1;
    QString openedInputId_;
    QString openedOutputId_;
    ReceiveCallback receiveCallback_;
    std::atomic<bool> pollRunning_{false};
    std::thread pollThread_;
};

#else

class AlsaStubBackend final : public IMIDITransport
{
public:
    std::vector<MIDIEndpointInfo> listEndpoints() const override { return {}; }

    bool openInput(const QString&, QString* errorOut = nullptr) override
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("ALSA backend is not enabled in this build");
        }
        return false;
    }

    bool openOutput(const QString&, QString* errorOut = nullptr) override
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("ALSA backend is not enabled in this build");
        }
        return false;
    }

    void closeAll() override {}

    bool send(const QByteArray&, QString* errorOut = nullptr) override
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("ALSA backend is not enabled in this build");
        }
        return false;
    }

    void setReceiveCallback(ReceiveCallback) override {}
    bool isInputOpen() const override { return false; }
    bool isOutputOpen() const override { return false; }
    QString openedInputId() const override { return {}; }
    QString openedOutputId() const override { return {}; }
};

#endif

} // namespace

namespace detail
{

#if defined(ASTRO_HAVE_ALSA) && ASTRO_HAVE_ALSA
std::unique_ptr<IVirtualMIDIDevice> createNativeVirtualDevice()
{
    return std::make_unique<AlsaVirtualMIDI>();
}

std::unique_ptr<IMIDITransport> createAlsaMIDITransport()
{
    return std::make_unique<AlsaMIDIBackend>();
}
#endif

} // namespace detail

} // namespace astro::midi
