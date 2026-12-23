#include "AstroController/ConsoleMIDI/MIDITransport.h"

#include "VirtualMIDIPrivate.h"
#include <QDateTime>
#include <QHash>
#include <QRegularExpression>

// clang-format off
// The Windows multimedia DDK declarations depend on the preceding SDK headers.
#include <windows.h>
#include <mmsystem.h>
#include <mmddk.h>
// clang-format on

#include <array>
#include <atomic>
#include <cstring>
#include <mutex>
#include <vector>

namespace astro::midi
{

#if defined(ASTRO_HAVE_WINDOWS_MIDI_SERVICES)
namespace detail
{
QString windowsPublication(const QString& path);
}
#endif

namespace
{

constexpr std::size_t kSysExBufferCount = 4;
constexpr std::size_t kSysExBufferSize = 1024;

QString deviceInterface(UINT index, MIDIDirection direction)
{
    // DRV_QUERYDEVICEINTERFACESIZE / DRV_QUERYDEVICEINTERFACE take the
    // enumeration index cast to a handle, not an open MIDI handle.
    const auto device = static_cast<UINT_PTR>(index);
    auto query = [=](UINT command, DWORD_PTR dest, DWORD_PTR size)
    {
        if (direction == MIDIDirection::Input)
            return midiInMessage(reinterpret_cast<HMIDIIN>(device), command, dest, size);
        return midiOutMessage(reinterpret_cast<HMIDIOUT>(device), command, dest, size);
    };
    DWORD size = 0;
    if (query(DRV_QUERYDEVICEINTERFACESIZE, reinterpret_cast<DWORD_PTR>(&size), 0) !=
            MMSYSERR_NOERROR ||
        size < sizeof(wchar_t) || size > 65536 || size % sizeof(wchar_t))
        return {};
    std::vector<wchar_t> path(size / sizeof(wchar_t) + 1);
    if (query(DRV_QUERYDEVICEINTERFACE, reinterpret_cast<DWORD_PTR>(path.data()), size) !=
        MMSYSERR_NOERROR)
        return {};
    return QString::fromWCharArray(path.data()).toLower();
}

void describeUSB(MIDIEndpointInfo& ep, const QString& path)
{
    static const QRegularExpression usb(
        QStringLiteral(R"((?:^|[\\#])usb[\\#]vid_([a-f0-9]{4})&pid_([a-f0-9]{4})(?:&|[\\#]))"));
    static const QRegularExpression port(QStringLiteral(R"((?:port|midi)\s*([1-9][0-9]*)\b)"),
                                         QRegularExpression::CaseInsensitiveOption);
    const auto ids = usb.match(path);
    if (!ids.hasMatch())
        return;
    ep.physicalDeviceId = path;
    ep.transportInstance = path;
    ep.usbVendorId = ids.captured(1).toInt(nullptr, 16);
    ep.usbProductId = ids.captured(2).toInt(nullptr, 16);
    ep.portIndex = port.match(ep.name).captured(1).toInt();
}

class WinMMBackend final : public IMIDITransport
{
public:
    WinMMBackend() = default;

    ~WinMMBackend() override
    {
        closeAll();
    }

    std::vector<MIDIEndpointInfo> listEndpoints() const override
    {
        std::vector<MIDIEndpointInfo> result;

        QHash<QString, QString> publications;
        auto identify = [&](MIDIEndpointInfo& ep, UINT index)
        {
            const auto path = deviceInterface(index, ep.direction);
            if (ep.direction == MIDIDirection::Input)
                describeUSB(ep, path);
            // No service, or metadata not ready yet. Reserved publication
            // names can only deny a connection, never authorize one.
            static const QRegularExpression reserved(QStringLiteral(R"((?:^|[ (:_-])Astro\s+)"),
                                                     QRegularExpression::CaseInsensitiveOption);
            if (!path.contains(QStringLiteral("astromock")) && !reserved.match(ep.name).hasMatch())
                return;
#if defined(ASTRO_HAVE_WINDOWS_MIDI_SERVICES)
            if (!path.isEmpty() && !publications.contains(path))
                publications.insert(path, detail::windowsPublication(path));
#endif
            auto tag = publications.value(path);
            if (tag.isEmpty())
                tag = QStringLiteral("astro.m1.");
            detail::classifyPublication(ep, tag);
        };

        const UINT inCount = midiInGetNumDevs();
        for (UINT i = 0; i < inCount; ++i)
        {
            MIDIINCAPSW caps{};
            if (midiInGetDevCapsW(i, &caps, sizeof(caps)) == MMSYSERR_NOERROR)
            {
                MIDIEndpointInfo ep;
                ep.id = QStringLiteral("winmm-in-%1").arg(i);
                ep.name = QString::fromWCharArray(caps.szPname);
                ep.deviceId = ep.name.trimmed().toLower();
                ep.model = ep.name;
                ep.direction = MIDIDirection::Input;
                ep.isVirtual = false;
                ep.isHardware = true;
                ep.isOffline = false;
                identify(ep, i);
                result.push_back(std::move(ep));
            }
        }

        const UINT outCount = midiOutGetNumDevs();
        for (UINT i = 0; i < outCount; ++i)
        {
            MIDIOUTCAPSW caps{};
            if (midiOutGetDevCapsW(i, &caps, sizeof(caps)) == MMSYSERR_NOERROR)
            {
                const bool isSoftwareSynth = (caps.wTechnology == MOD_SWSYNTH)
                    || (caps.wTechnology == MOD_SYNTH)
                    || (caps.wTechnology == MOD_FMSYNTH)
                    || (caps.wTechnology == MOD_MAPPER);
                MIDIEndpointInfo ep;
                ep.id = QStringLiteral("winmm-out-%1").arg(i);
                ep.name = QString::fromWCharArray(caps.szPname);
                ep.deviceId = ep.name.trimmed().toLower();
                ep.model = ep.name;
                ep.direction = MIDIDirection::Output;
                ep.isVirtual = isSoftwareSynth;
                ep.isHardware = !isSoftwareSynth;
                ep.isOffline = false;
                identify(ep, i);
                result.push_back(std::move(ep));
            }
        }

        return result;
    }

    bool openInput(const QString& endpointId, QString* errorOut = nullptr) override
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        closeInputLocked();

        UINT deviceId = 0;
        if (!parseDeviceIndex(endpointId, QStringLiteral("winmm-in-"), &deviceId)
            || deviceId >= midiInGetNumDevs() || !permitted(endpointId))
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("WinMM input endpoint not found: %1").arg(endpointId);
            }
            return false;
        }

        HMIDIIN handle = nullptr;
        const MMRESULT openRes =
            midiInOpen(&handle, deviceId, reinterpret_cast<DWORD_PTR>(&WinMMBackend::midiInProc),
                       reinterpret_cast<DWORD_PTR>(this), CALLBACK_FUNCTION | MIDI_IO_STATUS);

        if (openRes != MMSYSERR_NOERROR)
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("midiInOpen failed (MMRESULT %1)").arg(openRes);
            }
            return false;
        }

        UINT actualId = 0;
        if (midiInGetID(handle, &actualId) != MMSYSERR_NOERROR || actualId != deviceId ||
            !permitted(endpointId))
        {
            midiInClose(handle);
            return detail::failMidi(errorOut, QStringLiteral("WinMM input changed"));
        }
        {
            std::lock_guard<std::mutex> cbLock(callbackMutex_);
            callbackEndpointId_ = endpointId;
        }
        inputHandle_ = handle;
        openedInputId_ = endpointId;

        // Prepare and queue SysEx receive buffers so incoming SysEx frames are captured.
        for (std::size_t i = 0; i < kSysExBufferCount; ++i)
        {
            sysExBuffers_[i].assign(kSysExBufferSize, '\0');
            auto& hdr = sysExHeaders_[i];
            std::memset(&hdr, 0, sizeof(hdr));
            hdr.lpData = sysExBuffers_[i].data();
            hdr.dwBufferLength = static_cast<DWORD>(sysExBuffers_[i].size());
            if (midiInPrepareHeader(handle, &hdr, sizeof(hdr)) == MMSYSERR_NOERROR)
            {
                sysExPrepared_[i] = true;
                (void)midiInAddBuffer(handle, &hdr, sizeof(hdr));
            }
        }

        inputLost_.store(false);
        inputIndex_ = deviceId;
        inputInterface_ = deviceInterface(deviceId, MIDIDirection::Input);
        inputEpoch_ = std::chrono::steady_clock::now();
        inputActive_.store(true, std::memory_order_release);

        if (midiInStart(handle) != MMSYSERR_NOERROR)
        {
            closeInputLocked();
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("midiInStart failed");
            }
            return false;
        }

        return true;
    }

    bool openOutput(const QString& endpointId, QString* errorOut = nullptr) override
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        closeOutputLocked();

        UINT deviceId = 0;
        if (!parseDeviceIndex(endpointId, QStringLiteral("winmm-out-"), &deviceId)
            || deviceId >= midiOutGetNumDevs() || !permitted(endpointId))
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("WinMM output endpoint not found: %1").arg(endpointId);
            }
            return false;
        }

        HMIDIOUT handle = nullptr;
        const MMRESULT openRes = midiOutOpen(&handle, deviceId, 0, 0, CALLBACK_NULL);
        if (openRes != MMSYSERR_NOERROR)
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("midiOutOpen failed (MMRESULT %1)").arg(openRes);
            }
            return false;
        }

        UINT actualId = 0;
        if (midiOutGetID(handle, &actualId) != MMSYSERR_NOERROR || actualId != deviceId ||
            !permitted(endpointId))
        {
            midiOutClose(handle);
            return detail::failMidi(errorOut, QStringLiteral("WinMM output changed"));
        }
        outputHandle_ = handle;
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
        if (outputHandle_ == nullptr || openedOutputId_.isEmpty())
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("No WinMM output endpoint is explicitly open");
            }
            return false;
        }

        const auto first = static_cast<uint8_t>(bytes[0]);
        if (first != 0xF0U && bytes.size() <= 3)
        {
            DWORD packed = static_cast<DWORD>(static_cast<uint8_t>(bytes[0]));
            if (bytes.size() >= 2)
            {
                packed |= static_cast<DWORD>(static_cast<uint8_t>(bytes[1])) << 8;
            }
            if (bytes.size() >= 3)
            {
                packed |= static_cast<DWORD>(static_cast<uint8_t>(bytes[2])) << 16;
            }
            const MMRESULT res = midiOutShortMsg(outputHandle_, packed);
            if (res != MMSYSERR_NOERROR)
            {
                if (errorOut != nullptr)
                {
                    *errorOut = QStringLiteral("midiOutShortMsg failed (MMRESULT %1)").arg(res);
                }
                return false;
            }
            return true;
        }

        std::vector<char> sysexBuffer(bytes.begin(), bytes.end());
        MIDIHDR header{};
        header.lpData = sysexBuffer.data();
        header.dwBufferLength = static_cast<DWORD>(sysexBuffer.size());
        header.dwBytesRecorded = static_cast<DWORD>(sysexBuffer.size());

        MMRESULT res = midiOutPrepareHeader(outputHandle_, &header, sizeof(header));
        if (res != MMSYSERR_NOERROR)
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("midiOutPrepareHeader failed (MMRESULT %1)").arg(res);
            }
            return false;
        }

        res = midiOutLongMsg(outputHandle_, &header, sizeof(header));
        // Wait briefly for asynchronous USB MIDI drivers to mark MHDR_DONE before unpreparing.
        if (res == MMSYSERR_NOERROR)
        {
            for (int spin = 0; spin < 50 && (header.dwFlags & MHDR_DONE) == 0; ++spin)
            {
                Sleep(1);
            }
        }
        MMRESULT unprep = midiOutUnprepareHeader(outputHandle_, &header, sizeof(header));
        for (int spin = 0; spin < 20 && unprep == MIDIERR_STILLPLAYING; ++spin)
        {
            Sleep(1);
            unprep = midiOutUnprepareHeader(outputHandle_, &header, sizeof(header));
        }
        if (res != MMSYSERR_NOERROR)
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("midiOutLongMsg failed (MMRESULT %1)").arg(res);
            }
            return false;
        }

        return true;
    }

    void setReceiveCallback(ReceiveCallback callback) override
    {
        std::lock_guard<std::mutex> lock(callbackMutex_);
        receiveCallback_ = std::move(callback);
    }

    bool isInputOpen() const override
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        UINT index = 0;
        return inputHandle_ && !inputLost_.load() &&
               midiInGetID(inputHandle_, &index) == MMSYSERR_NOERROR && index == inputIndex_ &&
               deviceInterface(index, MIDIDirection::Input) == inputInterface_;
    }

    bool isOutputOpen() const override
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        return outputHandle_ != nullptr && !openedOutputId_.isEmpty();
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
    bool permitted(const QString& id) const
    {
        for (const auto& ep : listEndpoints())
        {
            if (ep.id == id)
                return MIDIConnectionPolicy::visible(ep, true);
        }
        return false;
    }

    static bool parseDeviceIndex(const QString& id, const QString& prefix, UINT* out)
    {
        if (!id.startsWith(prefix))
        {
            return false;
        }
        bool ok = false;
        const UINT index = id.section(QLatin1Char('|'), 0, 0).mid(prefix.size()).toUInt(&ok);
        if (!ok)
        {
            return false;
        }
        *out = index;
        return true;
    }

    static void CALLBACK midiInProc(HMIDIIN hMidiIn, UINT wMsg, DWORD_PTR dwInstance,
                                    DWORD_PTR dwParam1, DWORD_PTR timestampMs)
    {
        const auto arrival = std::chrono::steady_clock::now();
        auto* self = reinterpret_cast<WinMMBackend*>(dwInstance);
        if (self == nullptr || !self->inputActive_.load(std::memory_order_acquire))
        {
            return;
        }

        if (hMidiIn != self->inputHandle_ || wMsg == MIM_ERROR || wMsg == MIM_LONGERROR ||
            wMsg == MIM_CLOSE)
        {
            self->inputLost_.store(true);
            return;
        }
        QByteArray bytes;
        if (wMsg == MIM_DATA || wMsg == MIM_MOREDATA)
        {
            // This short message is valid. Deliver it to ordinary listeners,
            // but the backlog invalidates time-critical session continuity.
            if (wMsg == MIM_MOREDATA)
                self->inputLost_.store(true);
            const auto status = static_cast<uint8_t>(dwParam1 & 0xFFU);
            const auto data1 = static_cast<uint8_t>((dwParam1 >> 8) & 0xFFU);
            const auto data2 = static_cast<uint8_t>((dwParam1 >> 16) & 0xFFU);

            bytes.append(static_cast<char>(status));
            if (status >= 0x80U && status <= 0xEFU)
            {
                bytes.append(static_cast<char>(data1));
                if (status < 0xC0U || status > 0xDFU)
                {
                    bytes.append(static_cast<char>(data2));
                }
            }
            else if (status == 0xF1U || status == 0xF3U)
            {
                bytes.append(static_cast<char>(data1));
            }
            else if (status == 0xF2U)
            {
                bytes.append(static_cast<char>(data1));
                bytes.append(static_cast<char>(data2));
            }
        }
        else if (wMsg == MIM_LONGDATA)
        {
            auto* hdr = reinterpret_cast<LPMIDIHDR>(dwParam1);
            if (hdr == nullptr)
            {
                return;
            }
            if (hdr->dwBytesRecorded > 0 && hdr->lpData != nullptr)
            {
                bytes = QByteArray(hdr->lpData, static_cast<qsizetype>(hdr->dwBytesRecorded));
            }
            if (self->inputActive_.load(std::memory_order_acquire))
            {
                hdr->dwBytesRecorded = 0;
                (void)midiInAddBuffer(hMidiIn, hdr, sizeof(*hdr));
            }
            if (bytes.isEmpty())
            {
                return;
            }
        }
        else
        {
            return;
        }

        ReceiveCallback cbCopy;
        QString epId;
        {
            std::lock_guard<std::mutex> cbLock(self->callbackMutex_);
            cbCopy = self->receiveCallback_;
            epId = self->callbackEndpointId_;
        }

        if (cbCopy)
        {
            MIDIMessage msg;
            msg.data = std::move(bytes);
            msg.timestampMs = QDateTime::currentMSecsSinceEpoch();
            msg.endpointId = epId;
            msg.isHardwareOrigin = !epId.contains(QStringLiteral("|astro.m1."));
            const auto driverStamp = self->inputEpoch_ + std::chrono::milliseconds(timestampMs);
            msg.receivedAt = driverStamp < arrival ? driverStamp : arrival;
            cbCopy(msg);
        }
    }

    void closeInputLocked()
    {
        inputActive_.store(false, std::memory_order_release);
        if (inputHandle_ != nullptr)
        {
            midiInStop(inputHandle_);
            midiInReset(inputHandle_);
            for (std::size_t i = 0; i < kSysExBufferCount; ++i)
            {
                if (sysExPrepared_[i])
                {
                    (void)midiInUnprepareHeader(inputHandle_, &sysExHeaders_[i], sizeof(MIDIHDR));
                    sysExPrepared_[i] = false;
                }
            }
            midiInClose(inputHandle_);
            inputHandle_ = nullptr;
        }
        openedInputId_.clear();
        {
            std::lock_guard<std::mutex> cbLock(callbackMutex_);
            callbackEndpointId_.clear();
        }
    }

    void closeOutputLocked()
    {
        if (outputHandle_ != nullptr)
        {
            midiOutReset(outputHandle_);
            midiOutClose(outputHandle_);
            outputHandle_ = nullptr;
        }
        openedOutputId_.clear();
    }

    mutable std::mutex stateMutex_;
    std::mutex callbackMutex_;
    UINT inputIndex_ = 0;
    QString inputInterface_;
    std::chrono::steady_clock::time_point inputEpoch_{};
    std::atomic<bool> inputLost_{false};
    HMIDIIN inputHandle_ = nullptr;
    HMIDIOUT outputHandle_ = nullptr;
    QString openedInputId_;
    QString openedOutputId_;
    QString callbackEndpointId_;
    ReceiveCallback receiveCallback_;
    std::array<std::vector<char>, kSysExBufferCount> sysExBuffers_{};
    std::array<MIDIHDR, kSysExBufferCount> sysExHeaders_{};
    std::array<bool, kSysExBufferCount> sysExPrepared_{};
    std::atomic<bool> inputActive_{false};
};

} // namespace

namespace detail
{

std::unique_ptr<IMIDITransport> createWinMMTransport()
{
    return std::make_unique<WinMMBackend>();
}

} // namespace detail

} // namespace astro::midi
