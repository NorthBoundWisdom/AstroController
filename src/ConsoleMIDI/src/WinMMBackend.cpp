#include "AstroController/ConsoleMIDI/MIDITransport.h"

#include <QDateTime>

#include <windows.h>
#include <mmsystem.h>

#include <atomic>
#include <cstring>
#include <mutex>
#include <vector>

namespace astro::midi
{

namespace
{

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

        const UINT inCount = midiInGetNumDevs();
        for (UINT i = 0; i < inCount; ++i)
        {
            MIDIINCAPSW caps{};
            if (midiInGetDevCapsW(i, &caps, sizeof(caps)) == MMSYSERR_NOERROR)
            {
                MIDIEndpointInfo ep;
                ep.id = QStringLiteral("winmm-in-%1").arg(i);
                ep.name = QString::fromWCharArray(caps.szPname);
                ep.model = ep.name;
                ep.direction = MIDIDirection::Input;
                ep.isVirtual = false;
                ep.isHardware = true;
                ep.isOffline = false;
                result.push_back(std::move(ep));
            }
        }

        const UINT outCount = midiOutGetNumDevs();
        for (UINT i = 0; i < outCount; ++i)
        {
            MIDIOUTCAPSW caps{};
            if (midiOutGetDevCapsW(i, &caps, sizeof(caps)) == MMSYSERR_NOERROR)
            {
                MIDIEndpointInfo ep;
                ep.id = QStringLiteral("winmm-out-%1").arg(i);
                ep.name = QString::fromWCharArray(caps.szPname);
                ep.model = ep.name;
                ep.direction = MIDIDirection::Output;
                ep.isVirtual = false;
                ep.isHardware = true;
                ep.isOffline = false;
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
            || deviceId >= midiInGetNumDevs())
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("WinMM input endpoint not found: %1").arg(endpointId);
            }
            return false;
        }

        HMIDIIN handle = nullptr;
        const MMRESULT openRes = midiInOpen(
            &handle,
            deviceId,
            reinterpret_cast<DWORD_PTR>(&WinMMBackend::midiInProc),
            reinterpret_cast<DWORD_PTR>(this),
            CALLBACK_FUNCTION);

        if (openRes != MMSYSERR_NOERROR)
        {
            if (errorOut != nullptr)
            {
                *errorOut = QStringLiteral("midiInOpen failed (MMRESULT %1)").arg(openRes);
            }
            return false;
        }

        inputActive_.store(true, std::memory_order_release);
        inputHandle_ = handle;
        openedInputId_ = endpointId;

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
            || deviceId >= midiOutGetNumDevs())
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
        midiOutUnprepareHeader(outputHandle_, &header, sizeof(header));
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
        return inputHandle_ != nullptr && !openedInputId_.isEmpty();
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
    static bool parseDeviceIndex(const QString& id, const QString& prefix, UINT* out)
    {
        if (!id.startsWith(prefix))
        {
            return false;
        }
        bool ok = false;
        const UINT index = id.mid(prefix.size()).toUInt(&ok);
        if (!ok)
        {
            return false;
        }
        *out = index;
        return true;
    }

    static void CALLBACK midiInProc(
        HMIDIIN,
        UINT wMsg,
        DWORD_PTR dwInstance,
        DWORD_PTR dwParam1,
        DWORD_PTR)
    {
        auto* self = reinterpret_cast<WinMMBackend*>(dwInstance);
        if (self == nullptr || !self->inputActive_.load(std::memory_order_acquire))
        {
            return;
        }
        if (wMsg != MIM_DATA)
        {
            return;
        }

        const auto status = static_cast<uint8_t>(dwParam1 & 0xFFU);
        const auto data1 = static_cast<uint8_t>((dwParam1 >> 8) & 0xFFU);
        const auto data2 = static_cast<uint8_t>((dwParam1 >> 16) & 0xFFU);

        QByteArray bytes;
        bytes.append(static_cast<char>(status));
        if (status >= 0x80U && status <= 0xEFU)
        {
            bytes.append(static_cast<char>(data1));
            if (status < 0xC0U || status > 0xDFU)
            {
                bytes.append(static_cast<char>(data2));
            }
        }

        ReceiveCallback cbCopy;
        QString epId;
        {
            std::lock_guard<std::mutex> cbLock(self->callbackMutex_);
            cbCopy = self->receiveCallback_;
            epId = self->openedInputId_;
        }

        if (cbCopy)
        {
            MIDIMessage msg;
            msg.data = std::move(bytes);
            msg.timestampMs = QDateTime::currentMSecsSinceEpoch();
            msg.endpointId = epId;
            msg.isHardwareOrigin = true;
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
            midiInClose(inputHandle_);
            inputHandle_ = nullptr;
        }
        openedInputId_.clear();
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
    HMIDIIN inputHandle_ = nullptr;
    HMIDIOUT outputHandle_ = nullptr;
    QString openedInputId_;
    QString openedOutputId_;
    ReceiveCallback receiveCallback_;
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
