#pragma once

#include <QByteArray>
#include <QString>

#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>

namespace astro::midi
{

enum class MIDIDirection
{
    Input,
    Output
};

struct MIDIEndpointInfo
{
    QString id;
    QString deviceId;
    QString name;
    QString manufacturer;
    QString model;
    MIDIDirection direction = MIDIDirection::Input;
    bool isVirtual = false;
    bool isHardware = false;
    bool isOffline = false;

    // Nonzero only when the native backend can bind this endpoint to USB.
    int usbVendorId = 0;
    int usbProductId = 0;
    int portIndex = 0;           // one-based
    QString physicalDeviceId{};  // USB identity for opt-in physical input consumers
    QString transportInstance{}; // OS-local attachment identity, never a display name

    // Published by an AstroController Mock. An incomplete identity must never
    // fall back to ordinary hardware or third-party virtual routing.
    bool isMock = false;
    QString mockInstance{};
    QString mockDeviceId{};
    qint64 mockPid = 0;

    bool operator==(const MIDIEndpointInfo& other) const = default;
};

struct MIDIMessage
{
    QByteArray data;
    qint64 timestampMs = 0;
    QString endpointId;
    bool isHardwareOrigin = false;
    // Set at the platform receive boundary, before any application queue.
    std::chrono::steady_clock::time_point receivedAt{};

    bool operator==(const MIDIMessage& other) const = default;
};

/// Abstract MIDI transport interface implemented by platform backends and virtual loopback.
class IMIDITransport
{
public:
    using ReceiveCallback = std::function<void(const MIDIMessage&)>;

    virtual ~IMIDITransport() = default;

    /// Read-only discovery of available MIDI input and output endpoints.
    virtual std::vector<MIDIEndpointInfo> listEndpoints() const = 0;

    /// Explicitly opens an input endpoint by ID.
    virtual bool openInput(const QString& endpointId, QString* errorOut = nullptr) = 0;

    /// Explicitly opens an output endpoint by ID.
    virtual bool openOutput(const QString& endpointId, QString* errorOut = nullptr) = 0;

    /// Closes all currently opened input and output endpoints.
    virtual void closeAll() = 0;

    /// Sends raw MIDI bytes to the currently opened output endpoint.
    /// Fails safely if no output endpoint has been explicitly opened.
    virtual bool send(const QByteArray& bytes, QString* errorOut = nullptr) = 0;

    /// Registers a receive callback invoked when input messages arrive.
    virtual void setReceiveCallback(ReceiveCallback callback) = 0;

    virtual bool isInputOpen() const = 0;
    virtual bool isOutputOpen() const = 0;
    virtual QString openedInputId() const = 0;
    virtual QString openedOutputId() const = 0;
};

/// Thread-safe in-process virtual loopback MIDI transport for deterministic tests and mock mode.
/// All endpoints managed by this transport are strictly marked isVirtual = true, isHardware = false.
class LoopbackVirtualTransport final : public IMIDITransport
{
public:
    explicit LoopbackVirtualTransport(bool registerDefaultPair = true);
    ~LoopbackVirtualTransport() override;

    std::vector<MIDIEndpointInfo> listEndpoints() const override;
    bool openInput(const QString& endpointId, QString* errorOut = nullptr) override;
    bool openOutput(const QString& endpointId, QString* errorOut = nullptr) override;
    void closeAll() override;
    bool send(const QByteArray& bytes, QString* errorOut = nullptr) override;
    void setReceiveCallback(ReceiveCallback callback) override;

    bool isInputOpen() const override;
    bool isOutputOpen() const override;
    QString openedInputId() const override;
    QString openedOutputId() const override;

    /// Registers or updates a virtual endpoint (forces isVirtual = true, isHardware = false).
    void registerEndpoint(MIDIEndpointInfo endpoint);

    /// Removes a virtual endpoint by ID and direction.
    void removeEndpoint(const QString& endpointId, MIDIDirection direction);

    /// Removes all virtual endpoints and closes any open ports.
    void clearEndpoints();

    /// Controls whether send() loops sent messages back to the open input receive callback.
    void setLoopbackEnabled(bool enabled);
    bool isLoopbackEnabled() const;

    /// Deterministically injects an incoming MIDI message on the open virtual input.
    bool injectInput(const QByteArray& bytes, qint64 timestampMs = -1);

    /// Returns all messages sent via send() in chronological order.
    std::vector<MIDIMessage> sentMessages() const;
    void clearSentMessages();

private:
    static qint64 currentTimestampMs();

    mutable std::mutex mutex_;
    std::vector<MIDIEndpointInfo> endpoints_;
    QString openedInputId_;
    QString openedOutputId_;
    bool loopbackEnabled_ = true;
    ReceiveCallback receiveCallback_;
    std::vector<MIDIMessage> sentMessages_;
};

/// Creates the platform-native MIDI transport (CoreMIDI on macOS, ALSA on Linux, WinMM on Windows),
/// or falls back to LoopbackVirtualTransport when no native backend is compiled in.
/// Creating a transport never opens any endpoint or sends any MIDI bytes.
std::unique_ptr<IMIDITransport> createPlatformMIDITransport();

/// Creates a fresh in-process virtual loopback transport.
std::unique_ptr<IMIDITransport> createLoopbackTransport(bool registerDefaultPair = true);

namespace detail
{
#if defined(ASTRO_HAVE_COREMIDI) && ASTRO_HAVE_COREMIDI
std::unique_ptr<IMIDITransport> createCoreMIDITransport();
#endif
#if defined(ASTRO_HAVE_ALSA) && ASTRO_HAVE_ALSA
std::unique_ptr<IMIDITransport> createAlsaMIDITransport();
#endif
#if defined(ASTRO_HAVE_WINMM) && ASTRO_HAVE_WINMM
std::unique_ptr<IMIDITransport> createWinMMTransport();
#endif
} // namespace detail

} // namespace astro::midi
