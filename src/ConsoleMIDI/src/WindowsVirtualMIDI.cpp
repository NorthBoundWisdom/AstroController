// clang-format off
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <combaseapi.h>
#include <roapi.h>
// Include C++/WinRT before Qt's slots/signals macros.
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Devices.Midi2.h>
#include <winrt/Windows.Devices.Midi2.Enumeration.h>
#include <winrt/Windows.Devices.Midi2.Transports.Virtual.h>
// clang-format on

#include "AstroController/ConsoleMIDI/UniversalPackets.h"
#include "VirtualMIDIPrivate.h"

#include <QDebug>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <future>
#include <thread>

namespace astro::midi::detail
{
namespace
{

using namespace winrt::Windows::Devices::Midi2;
using namespace winrt::Windows::Devices::Midi2::Enumeration;
using namespace winrt::Windows::Devices::Midi2::Transports::Virtual;

// Per-device workers come and go as devices power-cycle. Keep the process
// MTA alive between workers so cached WinRT activation factories remain valid.
// This does not keep any MIDI session, endpoint or receive callback open.
class ProcessMta
{
public:
    ProcessMta() { winrt::check_hresult(CoIncrementMTAUsage(&cookie_)); }
    ~ProcessMta() { CoDecrementMTAUsage(cookie_); }
    ProcessMta(const ProcessMta&) = delete;
    ProcessMta& operator=(const ProcessMta&) = delete;

private:
    CO_MTA_USAGE_COOKIE cookie_{};
};

// All service objects are created and released on an MTA worker.
class Apartment
{
public:
    Apartment()
    {
        static const ProcessMta lifetime;
        const auto result = RoInitialize(RO_INIT_MULTITHREADED);
        initialized_ = SUCCEEDED(result);
        if (!initialized_ && result != RPC_E_CHANGED_MODE)
            winrt::check_hresult(result);
    }
    ~Apartment()
    {
        if (initialized_)
            RoUninitialize();
    }

private:
    bool initialized_ = false;
};

struct Receiver
{
    std::mutex mutex;
    UniversalPackets::Reader reader;
    IVirtualMIDIDevice::ReceiveCallback receive;
};

struct Operation
{
    const std::chrono::steady_clock::time_point started = std::chrono::steady_clock::now();
    std::atomic<bool> cancelled{false};
    std::atomic<const char*> stage{"starting worker"};

    bool begin(const char* name)
    {
        stage = name;
        if (qEnvironmentVariableIsSet("ASTRO_MIDI_TRACE"))
            qInfo() << "Mock MIDI:" << name << "at"
                    << std::chrono::duration_cast<std::chrono::milliseconds>(
                           std::chrono::steady_clock::now() - started).count() << "ms";
        return !cancelled;
    }
};

class Session
{
public:
    ~Session()
    {
        close();
    }

    bool open(const QString& deviceId, const QString& portName,
              const std::shared_ptr<Receiver>& ctx, Operation& operation, QString* error)
    {
        close();
        const QString identity = publicationTag(deviceId);
        if (identity.isEmpty() || portName.isEmpty())
            return failMidi(error, QStringLiteral("Invalid Windows MIDI publication identity"));
        try
        {
            apartment_ = std::make_unique<Apartment>();
            if (!operation.begin("checking service"))
                return false;
            if (!MidiApi::EnsureServiceAvailable())
                return failed(error, QStringLiteral("Windows MIDI Services unavailable"));
            if (!operation.begin("checking virtual transport"))
                return false;
            if (!MidiVirtualDeviceManager::IsTransportAvailable())
                return failed(error,
                              QStringLiteral(
                                  "Enable Windows MIDI Services and its Virtual Device transport"));

            // Stable product IDs avoid accumulating abandoned Windows device
            // entries. Only simultaneous publishers of this model use later slots.
            QString productId;
            for (int index = 0; index < 100; ++index)
            {
                productId = QStringLiteral("AstroMock%1%2")
                                .arg(deviceId)
                                .arg(index, 2, 10, QLatin1Char('0'));
                const auto key = (QStringLiteral("Local\\") + productId).toStdWString();
                reservation_ = CreateMutexW(nullptr, FALSE, key.c_str());
                if (!reservation_ || GetLastError() != ERROR_ALREADY_EXISTS)
                    break;
                CloseHandle(reservation_);
                reservation_ = nullptr;
            }
            if (!reservation_)
                return failed(error, QStringLiteral("Windows MIDI device ID unavailable"));

            if (!operation.begin("configuring endpoint"))
                return false;
            MidiDeclaredEndpointInfo info;
            info.Name(winrt::hstring(portName.toStdWString()));
            info.ProductInstanceId(winrt::hstring(productId.toStdWString()));
            info.HasStaticFunctionBlocks(true);
            info.SupportsMidi10Protocol(true);
            info.SupportsMidi20Protocol(false);
            info.SpecificationVersionMajor(1);
            info.SpecificationVersionMinor(1);
            MidiVirtualDeviceCreationConfig config(
                info.Name(), winrt::hstring(identity.toStdWString()), L"AstroController", info);
            config.CreateOnlyUmpEndpoints(false);
            MidiFunctionBlock block;
            block.Number(0);
            block.IsActive(true);
            block.Name(L"");
            block.FirstGroup(MidiGroup(static_cast<uint8_t>(0)));
            block.GroupCount(1);
            block.Direction(MidiFunctionBlockDirection::Bidirectional);
            config.FunctionBlocks().Append(block);

            if (!operation.begin("creating session"))
                return false;
            session_ = MidiSession::Create(L"AstroController Mock");
            if (!session_)
                return failed(error, QStringLiteral("Windows MIDI Services session unavailable"));
            if (!operation.begin("creating device"))
                return false;
            device_ = MidiVirtualDeviceManager::CreateVirtualDevice(config);
            if (!device_)
                return failed(error, QStringLiteral("Windows MIDI virtual device creation failed"));
            if (!operation.begin("creating connection"))
                return false;
            connection_ = session_.CreateEndpointConnection(device_.DeviceEndpointDeviceId());
            if (!operation.begin("registering protocol"))
                return false;
            if (!connection_ || connection_.AddMessageProcessingPlugin(device_) !=
                                    MidiMessageProcessingPluginAddResult::Succeeded)
                return failed(error, QStringLiteral("Windows MIDI virtual endpoint setup failed"));

            receiver_ = ctx;
            token_ = connection_.MessageReceived(
                [ctx](auto const&, const MidiMessageReceivedEventArgs& args)
                {
                    uint32_t words[4]{};
                    const auto count = args.FillWords(words[0], words[1], words[2], words[3]);
                    std::lock_guard lock(ctx->mutex);
                    if (!ctx->receive)
                        return;
                    for (const auto& bytes : ctx->reader.feed(words, count))
                        ctx->receive(bytes);
                });
            if (!operation.begin("opening endpoint"))
                return false;
            if (!connection_.Open())
                return failed(error, QStringLiteral("Cannot open virtual MIDI device"));
            if (qEnvironmentVariableIsSet("ASTRO_MIDI_TRACE"))
                qInfo() << "Mock MIDI: opened";
            return true;
        }
        catch (const winrt::hresult_error& ex)
        {
            return failed(error, QStringLiteral("Windows MIDI Services runtime: %1")
                                     .arg(QString::fromWCharArray(ex.message().c_str())));
        }
    }

    bool send(const QByteArray& bytes, QString* error)
    {
        auto words = publicationWords(bytes);
        if (!connection_ || words.empty())
            return failMidi(error,
                            QStringLiteral("Invalid or unavailable Windows MIDI publication"));
        try
        {
            const auto result = connection_.SendMultipleMessagesWordArray(
                0, 0, static_cast<uint32_t>(words.size()), words);
            return MidiEndpointConnection::SendMessageSucceeded(result) ||
                   failMidi(error, QStringLiteral("Windows MIDI send failed"));
        }
        catch (const winrt::hresult_error& ex)
        {
            return failMidi(error, QString::fromWCharArray(ex.message().c_str()));
        }
    }

    void close()
    {
        if (receiver_)
        {
            std::lock_guard lock(receiver_->mutex);
            receiver_->receive = {};
        }
        try
        {
            if (connection_ && token_)
                connection_.MessageReceived(token_);
            if (session_)
                session_.Close();
        }
        catch (const winrt::hresult_error&)
        {
            // The service may have gone away. Release all local objects anyway.
        }
        token_ = {};
        receiver_.reset();
        connection_ = nullptr;
        device_ = nullptr;
        session_ = nullptr;
        apartment_.reset();
        if (reservation_)
            CloseHandle(reservation_);
        reservation_ = nullptr;
    }

private:
    bool failed(QString* error, const QString& reason)
    {
        close();
        return failMidi(error, reason);
    }

    HANDLE reservation_ = nullptr;
    std::unique_ptr<Apartment> apartment_;
    MidiSession session_{nullptr};
    MidiVirtualDevice device_{nullptr};
    MidiEndpointConnection connection_{nullptr};
    std::shared_ptr<Receiver> receiver_;
    winrt::event_token token_{};
};

// One synchronous request at a time from the owner. The SDK can block inside
// a service RPC. In that case only the worker retains its COM objects, and
// the reservation prevents another stalled worker for the same device.
class ServiceWorker
{
    using Task = std::packaged_task<QString(Session&, Operation&)>;
    struct State
    {
        Operation operation;
        std::mutex mutex;
        std::condition_variable cv;
        Task pending;
        std::promise<void> stopped;
    };

public:
    explicit ServiceWorker(const QString& key)
    {
        const auto name = QStringLiteral("Local\\AstroControllerWorker%1-%2")
                              .arg(GetCurrentProcessId())
                              .arg(key)
                              .toStdWString();
        const auto handle = CreateMutexW(nullptr, FALSE, name.c_str());
        if (!handle || GetLastError() == ERROR_ALREADY_EXISTS)
        {
            if (handle)
                CloseHandle(handle);
            return;
        }
        thread_ = std::thread(
            [state = state_, handle]
            {
                {
                    Session session;
                    for (;;)
                    {
                        std::unique_lock lock(state->mutex);
                        state->cv.wait(
                            lock,
                            [&] { return state->operation.cancelled || state->pending.valid(); });
                        if (state->operation.cancelled)
                            break;
                        auto job = std::move(state->pending);
                        lock.unlock();
                        job(session, state->operation);
                    }
                }
                CloseHandle(handle);
                state->stopped.set_value();
            });
    }

    ~ServiceWorker()
    {
        if (!thread_.joinable())
            return;
        cancel();
        if (state_->stopped.get_future().wait_for(std::chrono::milliseconds(500)) ==
            std::future_status::ready)
            thread_.join();
        else
            thread_.detach();
    }

    template <typename Fn> QString run(Fn fn, int timeoutMs)
    {
        if (!thread_.joinable() || state_->operation.cancelled)
            return QStringLiteral("Windows MIDI Services operation still pending");
        Task request(std::move(fn));
        auto result = request.get_future();
        const auto started = std::chrono::steady_clock::now();
        {
            std::lock_guard lock(state_->mutex);
            state_->pending = std::move(request);
        }
        state_->cv.notify_one();
        if (result.wait_for(std::chrono::milliseconds(timeoutMs)) != std::future_status::ready)
        {
            cancel();
            const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - started);
            return QStringLiteral("Windows MIDI Services timed out while %1 (%2 ms)")
                .arg(QString::fromLatin1(state_->operation.stage.load()))
                .arg(elapsed.count());
        }
        try
        {
            return result.get();
        }
        catch (...)
        {
            return QStringLiteral("Windows MIDI Services operation failed");
        }
    }

private:
    void cancel()
    {
        {
            std::lock_guard lock(state_->mutex);
            state_->operation.cancelled = true;
        }
        state_->cv.notify_one();
    }
    std::shared_ptr<State> state_ = std::make_shared<State>();
    std::thread thread_;
};

class WindowsVirtualMIDI final : public IVirtualMIDIDevice
{
public:
    ~WindowsVirtualMIDI() override
    {
        close();
    }

    bool open(const QString& id, const QString& name, ReceiveCallback receive,
              QString* error) override
    {
        close();
        worker_ = std::make_unique<ServiceWorker>(id);
        receiver_ = std::make_shared<Receiver>();
        const auto failure = worker_->run(
            [id, name, ctx = receiver_](Session& session, Operation& op)
            {
                QString reason;
                return session.open(id, name, ctx, op, &reason)
                           ? QString()
                           : (reason.isEmpty() ? QStringLiteral("MIDI publication cancelled")
                                               : reason);
            },
            virtualMIDIOpenTimeoutMs());
        if (!failure.isEmpty())
        {
            close();
            return failMidi(error, failure);
        }
        // No callbacks into the application until startup actually completed.
        std::lock_guard lock(receiver_->mutex);
        receiver_->receive = std::move(receive);
        return true;
    }

    bool send(const QByteArray& bytes, QString* error) override
    {
        if (!worker_)
            return failMidi(error, QStringLiteral("MIDI publication closed"));
        const auto failure = worker_->run(
            [bytes](Session& session, Operation& op)
            {
                QString reason;
                if (!op.begin("sending"))
                    return QStringLiteral("MIDI send cancelled");
                return session.send(bytes, &reason)
                           ? QString()
                           : (reason.isEmpty() ? QStringLiteral("MIDI send failed") : reason);
            },
            1000);
        return failure.isEmpty() || failMidi(error, failure);
    }

    void close() override
    {
        if (receiver_)
        {
            std::lock_guard lock(receiver_->mutex);
            receiver_->receive = {};
        }
        receiver_.reset();
        worker_.reset();
    }

private:
    std::unique_ptr<ServiceWorker> worker_;
    std::shared_ptr<Receiver> receiver_;
};

} // namespace

std::unique_ptr<IVirtualMIDIDevice> createNativeVirtualDevice()
{
    return std::make_unique<WindowsVirtualMIDI>();
}

// For non-USB endpoints WinMM exposes the parent UMP interface through
// DRV_QUERYDEVICEINTERFACE. The virtual transport preserves Description but
// may discard the manufacturer supplied at publication (SDK preview 15).
static QString resolvePublication(const QString& path)
{
    const bool trace = qEnvironmentVariableIsSet("ASTRO_MIDI_TRACE");
    try
    {
        Apartment apartment;
        if (trace)
            qInfo() << "Mock MIDI: resolving UMP metadata";
        const auto endpoint = MidiEndpointDeviceInformation::CreateFromEndpointDeviceId(
            winrt::hstring(path.toStdWString()));
        if (endpoint)
        {
            const auto transport = endpoint.GetTransportSuppliedInfo();
            if (transport && transport.TransportId() == MidiVirtualDeviceManager::TransportId())
            {
                auto tag = QString::fromWCharArray(transport.Description().c_str());
                if (tag.startsWith(QStringLiteral("astro.m1.")))
                {
                    if (trace)
                        qInfo() << "Mock MIDI: resolved publication";
                    return tag;
                }
            }
        }
    }
    catch (const winrt::hresult_error& ex)
    {
        if (trace)
            qInfo() << "Mock MIDI: metadata HRESULT" << ex.code().value;
    }
    return {};
}

QString windowsPublication(const QString& path)
{
    ServiceWorker worker(QStringLiteral("metadata"));
    const auto tag =
        worker.run([path](Session&, Operation&) { return resolvePublication(path); }, 1000);
    return tag.startsWith(QStringLiteral("astro.m1.")) ? tag : QString();
}

} // namespace astro::midi::detail
