#include "AstroController/ConsoleMIDI/MIDITransport.h"

#include <QDateTime>

#include <algorithm>

namespace astro::midi
{

LoopbackVirtualTransport::LoopbackVirtualTransport(bool registerDefaultPair)
{
    if (registerDefaultPair)
    {
        MIDIEndpointInfo input;
        input.id = QStringLiteral("loopback-in");
        input.name = QStringLiteral("AstroController Virtual Input");
        input.manufacturer = QStringLiteral("AstroController");
        input.model = QStringLiteral("Virtual Loopback");
        input.direction = MIDIDirection::Input;
        input.isVirtual = true;
        input.isHardware = false;
        input.isOffline = false;

        MIDIEndpointInfo output;
        output.id = QStringLiteral("loopback-out");
        output.name = QStringLiteral("AstroController Virtual Output");
        output.manufacturer = QStringLiteral("AstroController");
        output.model = QStringLiteral("Virtual Loopback");
        output.direction = MIDIDirection::Output;
        output.isVirtual = true;
        output.isHardware = false;
        output.isOffline = false;

        endpoints_.push_back(std::move(input));
        endpoints_.push_back(std::move(output));
    }
}

LoopbackVirtualTransport::~LoopbackVirtualTransport()
{
    closeAll();
}

std::vector<MIDIEndpointInfo> LoopbackVirtualTransport::listEndpoints() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return endpoints_;
}

bool LoopbackVirtualTransport::openInput(const QString& endpointId, QString* errorOut)
{
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = std::find_if(
        endpoints_.begin(),
        endpoints_.end(),
        [&endpointId](const MIDIEndpointInfo& ep)
        {
            return ep.direction == MIDIDirection::Input && ep.id == endpointId && !ep.isOffline;
        });

    if (it == endpoints_.end())
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Virtual input endpoint not found or offline: %1").arg(endpointId);
        }
        return false;
    }

    openedInputId_ = endpointId;
    return true;
}

bool LoopbackVirtualTransport::openOutput(const QString& endpointId, QString* errorOut)
{
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = std::find_if(
        endpoints_.begin(),
        endpoints_.end(),
        [&endpointId](const MIDIEndpointInfo& ep)
        {
            return ep.direction == MIDIDirection::Output && ep.id == endpointId && !ep.isOffline;
        });

    if (it == endpoints_.end())
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Virtual output endpoint not found or offline: %1").arg(endpointId);
        }
        return false;
    }

    openedOutputId_ = endpointId;
    return true;
}

void LoopbackVirtualTransport::closeAll()
{
    std::lock_guard<std::mutex> lock(mutex_);
    openedInputId_.clear();
    openedOutputId_.clear();
}

bool LoopbackVirtualTransport::send(const QByteArray& bytes, QString* errorOut)
{
    if (bytes.isEmpty())
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Cannot send empty MIDI payload");
        }
        return false;
    }

    ReceiveCallback callbackCopy;
    MIDIMessage loopedMessage;
    bool deliverLoopback = false;

    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (openedOutputId_.isEmpty())
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("No output endpoint is open");
            }
            return false;
        }

        const qint64 now = currentTimestampMs();
        MIDIMessage sent;
        sent.data = bytes;
        sent.timestampMs = now;
        sent.endpointId = openedOutputId_;
        sent.isHardwareOrigin = false;
        sentMessages_.push_back(sent);

        if (loopbackEnabled_ && !openedInputId_.isEmpty() && receiveCallback_)
        {
            loopedMessage.data = bytes;
            loopedMessage.timestampMs = now;
            loopedMessage.endpointId = openedInputId_;
            loopedMessage.isHardwareOrigin = false;
            callbackCopy = receiveCallback_;
            deliverLoopback = true;
        }
    }

    if (deliverLoopback && callbackCopy)
    {
        callbackCopy(loopedMessage);
    }

    return true;
}

void LoopbackVirtualTransport::setReceiveCallback(ReceiveCallback callback)
{
    std::lock_guard<std::mutex> lock(mutex_);
    receiveCallback_ = std::move(callback);
}

bool LoopbackVirtualTransport::isInputOpen() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return !openedInputId_.isEmpty();
}

bool LoopbackVirtualTransport::isOutputOpen() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return !openedOutputId_.isEmpty();
}

QString LoopbackVirtualTransport::openedInputId() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return openedInputId_;
}

QString LoopbackVirtualTransport::openedOutputId() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return openedOutputId_;
}

void LoopbackVirtualTransport::registerEndpoint(MIDIEndpointInfo endpoint)
{
    // Virtual loopback endpoints must never impersonate hardware.
    endpoint.isVirtual = true;
    endpoint.isHardware = false;

    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = std::find_if(
        endpoints_.begin(),
        endpoints_.end(),
        [&endpoint](const MIDIEndpointInfo& existing)
        {
            return existing.id == endpoint.id && existing.direction == endpoint.direction;
        });

    if (it != endpoints_.end())
    {
        *it = std::move(endpoint);
    }
    else
    {
        endpoints_.push_back(std::move(endpoint));
    }
}

void LoopbackVirtualTransport::removeEndpoint(const QString& endpointId, MIDIDirection direction)
{
    std::lock_guard<std::mutex> lock(mutex_);
    endpoints_.erase(
        std::remove_if(
            endpoints_.begin(),
            endpoints_.end(),
            [&endpointId, direction](const MIDIEndpointInfo& ep)
            {
                return ep.id == endpointId && ep.direction == direction;
            }),
        endpoints_.end());

    if (direction == MIDIDirection::Input && openedInputId_ == endpointId)
    {
        openedInputId_.clear();
    }
    if (direction == MIDIDirection::Output && openedOutputId_ == endpointId)
    {
        openedOutputId_.clear();
    }
}

void LoopbackVirtualTransport::clearEndpoints()
{
    std::lock_guard<std::mutex> lock(mutex_);
    endpoints_.clear();
    openedInputId_.clear();
    openedOutputId_.clear();
}

void LoopbackVirtualTransport::setLoopbackEnabled(bool enabled)
{
    std::lock_guard<std::mutex> lock(mutex_);
    loopbackEnabled_ = enabled;
}

bool LoopbackVirtualTransport::isLoopbackEnabled() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return loopbackEnabled_;
}

bool LoopbackVirtualTransport::injectInput(const QByteArray& bytes, qint64 timestampMs)
{
    if (bytes.isEmpty())
    {
        return false;
    }

    ReceiveCallback callbackCopy;
    MIDIMessage msg;

    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (openedInputId_.isEmpty())
        {
            return false;
        }
        msg.data = bytes;
        msg.timestampMs = (timestampMs >= 0) ? timestampMs : currentTimestampMs();
        msg.endpointId = openedInputId_;
        msg.isHardwareOrigin = false;
        callbackCopy = receiveCallback_;
    }

    if (callbackCopy)
    {
        callbackCopy(msg);
    }

    return true;
}

std::vector<MIDIMessage> LoopbackVirtualTransport::sentMessages() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return sentMessages_;
}

void LoopbackVirtualTransport::clearSentMessages()
{
    std::lock_guard<std::mutex> lock(mutex_);
    sentMessages_.clear();
}

qint64 LoopbackVirtualTransport::currentTimestampMs()
{
    return QDateTime::currentMSecsSinceEpoch();
}

std::unique_ptr<IMIDITransport> createPlatformMIDITransport()
{
#if defined(ASTRO_HAVE_COREMIDI) && ASTRO_HAVE_COREMIDI
    return detail::createCoreMIDITransport();
#elif defined(ASTRO_HAVE_ALSA) && ASTRO_HAVE_ALSA
    return detail::createAlsaMIDITransport();
#elif defined(ASTRO_HAVE_WINMM) && ASTRO_HAVE_WINMM
    return detail::createWinMMTransport();
#else
    return createLoopbackTransport();
#endif
}

std::unique_ptr<IMIDITransport> createLoopbackTransport(bool registerDefaultPair)
{
    return std::make_unique<LoopbackVirtualTransport>(registerDefaultPair);
}

} // namespace astro::midi
