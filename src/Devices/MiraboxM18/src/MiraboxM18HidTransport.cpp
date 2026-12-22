#include "AstroController/Devices/MiraboxM18/MiraboxM18HidTransport.h"

#include "AstroController/Devices/MiraboxM18/MiraboxM18Protocol.h"

#include <atomic>
#include <mutex>

#if defined(__APPLE__)
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOKitLib.h>
#include <IOKit/hid/IOHIDDevice.h>
#include <IOKit/hid/IOHIDKeys.h>
#include <IOKit/hid/IOHIDManager.h>

#include <future>
#include <thread>
#endif

namespace astro::devices::mirabox_m18
{

#if defined(__APPLE__)
namespace
{

int intProperty(IOHIDDeviceRef device, CFStringRef key)
{
    const auto ref = static_cast<CFTypeRef>(IOHIDDeviceGetProperty(device, key));
    int value = 0;
    if (ref != nullptr && CFGetTypeID(ref) == CFNumberGetTypeID())
    {
        CFNumberGetValue(static_cast<CFNumberRef>(ref), kCFNumberIntType, &value);
    }
    return value;
}

QString stringProperty(IOHIDDeviceRef device, CFStringRef key)
{
    const auto ref = static_cast<CFTypeRef>(IOHIDDeviceGetProperty(device, key));
    if (ref == nullptr || CFGetTypeID(ref) != CFStringGetTypeID())
    {
        return {};
    }
    char buffer[256] = {};
    if (!CFStringGetCString(static_cast<CFStringRef>(ref), buffer, sizeof(buffer),
                            kCFStringEncodingUTF8))
    {
        return {};
    }
    return QString::fromUtf8(buffer);
}

QString registryId(IOHIDDeviceRef device)
{
    uint64_t entryId = 0;
    const io_service_t service = IOHIDDeviceGetService(device);
    if (service != MACH_PORT_NULL &&
        IORegistryEntryGetRegistryEntryID(service, &entryId) == KERN_SUCCESS)
    {
        return QStringLiteral("iohid:%1").arg(entryId, 0, 16);
    }
    return {};
}

void setNumber(CFMutableDictionaryRef dict, CFStringRef key, int value)
{
    CFNumberRef number = CFNumberCreate(kCFAllocatorDefault, kCFNumberIntType, &value);
    CFDictionarySetValue(dict, key, number);
    CFRelease(number);
}

/// Returns a retained IOHIDManager configured to match every supported M18 vendor interface.
IOHIDManagerRef createMatchingManager()
{
    IOHIDManagerRef manager = IOHIDManagerCreate(kCFAllocatorDefault, kIOHIDOptionsTypeNone);
    if (manager == nullptr)
    {
        return nullptr;
    }
    CFMutableArrayRef matches =
        CFArrayCreateMutable(kCFAllocatorDefault, 0, &kCFTypeArrayCallBacks);
    for (const auto& model : supportedModels())
    {
        CFMutableDictionaryRef dict =
            CFDictionaryCreateMutable(kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks,
                                      &kCFTypeDictionaryValueCallBacks);
        setNumber(dict, CFSTR(kIOHIDVendorIDKey), model.vendorId);
        setNumber(dict, CFSTR(kIOHIDProductIDKey), model.productId);
        setNumber(dict, CFSTR(kIOHIDPrimaryUsagePageKey), kHidUsagePage);
        setNumber(dict, CFSTR(kIOHIDPrimaryUsageKey), kHidUsage);
        CFArrayAppendValue(matches, dict);
        CFRelease(dict);
    }
    IOHIDManagerSetDeviceMatchingMultiple(manager, matches);
    CFRelease(matches);
    return manager;
}

std::vector<IOHIDDeviceRef> copyMatchingDevices(IOHIDManagerRef manager)
{
    std::vector<IOHIDDeviceRef> out;
    CFSetRef set = IOHIDManagerCopyDevices(manager);
    if (set == nullptr)
    {
        return out;
    }
    const CFIndex count = CFSetGetCount(set);
    std::vector<const void*> values(static_cast<std::size_t>(count));
    CFSetGetValues(set, values.data());
    for (const void* value : values)
    {
        auto device = static_cast<IOHIDDeviceRef>(const_cast<void*>(value));
        CFRetain(device);
        out.push_back(device);
    }
    CFRelease(set);
    return out;
}

MiraboxHidDeviceInfo describe(IOHIDDeviceRef device)
{
    MiraboxHidDeviceInfo info;
    info.id = registryId(device);
    info.vendorId = static_cast<uint16_t>(intProperty(device, CFSTR(kIOHIDVendorIDKey)));
    info.productId = static_cast<uint16_t>(intProperty(device, CFSTR(kIOHIDProductIDKey)));
    info.manufacturer = stringProperty(device, CFSTR(kIOHIDManufacturerKey));
    info.product = stringProperty(device, CFSTR(kIOHIDProductKey));
    info.serialNumber = stringProperty(device, CFSTR(kIOHIDSerialNumberKey));
    if (const auto model = modelFor(info.vendorId, info.productId))
    {
        info.modelName = QString::fromLatin1(model->name);
    }
    return info;
}

class MacMiraboxHidTransport final : public IMiraboxHidTransport
{
public:
    ~MacMiraboxHidTransport() override
    {
        close();
    }

    bool isSupported() const override
    {
        return true;
    }

    std::vector<MiraboxHidDeviceInfo> enumerate() override
    {
        std::vector<MiraboxHidDeviceInfo> out;
        IOHIDManagerRef manager = createMatchingManager();
        if (manager == nullptr)
        {
            return out;
        }
        for (IOHIDDeviceRef device : copyMatchingDevices(manager))
        {
            out.push_back(describe(device));
            CFRelease(device);
        }
        CFRelease(manager);
        return out;
    }

    bool open(const QString& deviceId, QString* errorOut) override
    {
        close();

        IOHIDManagerRef manager = createMatchingManager();
        if (manager == nullptr)
        {
            setError(errorOut, QStringLiteral("IOHIDManagerCreate failed"));
            return false;
        }
        IOHIDDeviceRef chosen = nullptr;
        for (IOHIDDeviceRef device : copyMatchingDevices(manager))
        {
            if (chosen == nullptr && (deviceId.isEmpty() || registryId(device) == deviceId))
            {
                chosen = device; // keep the retain
            }
            else
            {
                CFRelease(device);
            }
        }

        if (chosen == nullptr)
        {
            CFRelease(manager);
            setError(errorOut, QStringLiteral("Mirabox M18 HID interface not found"));
            return false;
        }

        const IOReturn openResult = IOHIDDeviceOpen(chosen, kIOHIDOptionsTypeNone);
        if (openResult != kIOReturnSuccess)
        {
            CFRelease(chosen);
            CFRelease(manager);
            setError(errorOut,
                     openResult == kIOReturnExclusiveAccess
                         ? QStringLiteral(
                               "HID device is held exclusively by another app (quit StreamDock)")
                         : QStringLiteral("IOHIDDeviceOpen failed (0x%1)")
                               .arg(static_cast<uint32_t>(openResult), 8, 16, QLatin1Char('0')));
            return false;
        }

        {
            std::lock_guard<std::mutex> ioLock(ioMutex_);
            manager_ = manager;
            device_ = chosen;
            openedId_ = registryId(chosen);
            stop_.store(false);
            removed_.store(false);
            inputBuffer_.assign(static_cast<std::size_t>(kInputReportSize), 0);
        }

        std::promise<void> ready;
        auto readyFuture = ready.get_future();
        thread_ = std::thread(
            [this, &ready]()
            {
                CFRunLoopRef loop = CFRunLoopGetCurrent();
                IOHIDDeviceScheduleWithRunLoop(device_, loop, kCFRunLoopDefaultMode);
                IOHIDDeviceRegisterInputReportCallback(
                    device_, inputBuffer_.data(), static_cast<CFIndex>(inputBuffer_.size()),
                    &MacMiraboxHidTransport::onInputReport, this);
                IOHIDDeviceRegisterRemovalCallback(device_, &MacMiraboxHidTransport::onRemoval,
                                                   this);
                ready.set_value();
                while (!stop_.load())
                {
                    CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.2, false);
                }
                IOHIDDeviceRegisterInputReportCallback(device_, inputBuffer_.data(),
                                                       static_cast<CFIndex>(inputBuffer_.size()),
                                                       nullptr, nullptr);
                IOHIDDeviceRegisterRemovalCallback(device_, nullptr, nullptr);
                IOHIDDeviceUnscheduleFromRunLoop(device_, loop, kCFRunLoopDefaultMode);
            });
        readyFuture.wait();
        return true;
    }

    void close() override
    {
        if (thread_.joinable())
        {
            stop_.store(true);
            thread_.join();
        }
        std::lock_guard<std::mutex> ioLock(ioMutex_);
        if (device_ != nullptr)
        {
            IOHIDDeviceClose(device_, kIOHIDOptionsTypeNone);
            CFRelease(device_);
            device_ = nullptr;
        }
        if (manager_ != nullptr)
        {
            CFRelease(manager_);
            manager_ = nullptr;
        }
        openedId_.clear();
    }

    bool isOpen() const override
    {
        std::lock_guard<std::mutex> ioLock(ioMutex_);
        return device_ != nullptr && !removed_.load();
    }

    QString openedId() const override
    {
        std::lock_guard<std::mutex> ioLock(ioMutex_);
        return openedId_;
    }

    bool writeReport(const QByteArray& report, QString* errorOut) override
    {
        if (report.size() != kOutputReportSize)
        {
            setError(errorOut,
                     QStringLiteral("output report must be %1 bytes").arg(kOutputReportSize));
            return false;
        }
        std::lock_guard<std::mutex> ioLock(ioMutex_);
        if (device_ == nullptr || removed_.load())
        {
            setError(errorOut, QStringLiteral("HID device not open"));
            return false;
        }
        const IOReturn result = IOHIDDeviceSetReport(
            device_, kIOHIDReportTypeOutput, 0,
            reinterpret_cast<const uint8_t*>(report.constData()), report.size());
        if (result != kIOReturnSuccess)
        {
            if (result == kIOReturnNoDevice || result == kIOReturnNotOpen
                || result == kIOReturnNotAttached || result == kIOReturnAborted)
            {
                removed_.store(true);
            }
            setError(errorOut, QStringLiteral("IOHIDDeviceSetReport failed (0x%1)")
                                   .arg(static_cast<uint32_t>(result), 8, 16, QLatin1Char('0')));
            return false;
        }
        return true;
    }

    void setReportCallback(ReportCallback callback) override
    {
        std::lock_guard<std::mutex> lock(callbackMutex_);
        reportCallback_ = std::move(callback);
    }

    void setRemovalCallback(RemovalCallback callback) override
    {
        std::lock_guard<std::mutex> lock(callbackMutex_);
        removalCallback_ = std::move(callback);
    }

private:
    static void setError(QString* errorOut, const QString& text)
    {
        if (errorOut != nullptr)
        {
            *errorOut = text;
        }
    }

    static void onInputReport(void* context, IOReturn result, void* /*sender*/,
                              IOHIDReportType /*type*/, uint32_t /*reportId*/, uint8_t* report,
                              CFIndex length)
    {
        auto* self = static_cast<MacMiraboxHidTransport*>(context);
        if (self == nullptr || result != kIOReturnSuccess || report == nullptr || length <= 0)
        {
            return;
        }
        const QByteArray bytes(reinterpret_cast<const char*>(report),
                               static_cast<qsizetype>(length));
        ReportCallback callback;
        {
            std::lock_guard<std::mutex> lock(self->callbackMutex_);
            callback = self->reportCallback_;
        }
        if (callback)
        {
            callback(bytes);
        }
    }

    static void onRemoval(void* context, IOReturn /*result*/, void* /*sender*/)
    {
        auto* self = static_cast<MacMiraboxHidTransport*>(context);
        if (self == nullptr)
        {
            return;
        }
        self->removed_.store(true);
        RemovalCallback callback;
        {
            std::lock_guard<std::mutex> lock(self->callbackMutex_);
            callback = self->removalCallback_;
        }
        if (callback)
        {
            callback();
        }
    }

    mutable std::mutex ioMutex_;
    IOHIDManagerRef manager_ = nullptr;
    IOHIDDeviceRef device_ = nullptr;
    QString openedId_;
    std::thread thread_;
    std::atomic<bool> stop_{false};
    std::atomic<bool> removed_{false};
    std::vector<uint8_t> inputBuffer_;
    std::mutex callbackMutex_;
    ReportCallback reportCallback_;
    RemovalCallback removalCallback_;
};

} // namespace

std::unique_ptr<IMiraboxHidTransport> createPlatformMiraboxHidTransport()
{
    return std::make_unique<MacMiraboxHidTransport>();
}

#else

namespace
{

class UnsupportedMiraboxHidTransport final : public IMiraboxHidTransport
{
public:
    bool isSupported() const override
    {
        return false;
    }
    std::vector<MiraboxHidDeviceInfo> enumerate() override
    {
        return {};
    }
    bool open(const QString&, QString* errorOut) override
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("Mirabox HID backend is only implemented on macOS for now");
        }
        return false;
    }
    void close() override {}
    bool isOpen() const override
    {
        return false;
    }
    QString openedId() const override
    {
        return {};
    }
    bool writeReport(const QByteArray&, QString* errorOut) override
    {
        if (errorOut != nullptr)
        {
            *errorOut = QStringLiteral("HID backend unsupported on this platform");
        }
        return false;
    }
    void setReportCallback(ReportCallback) override {}
    void setRemovalCallback(RemovalCallback) override {}
};

} // namespace

std::unique_ptr<IMiraboxHidTransport> createPlatformMiraboxHidTransport()
{
    return std::make_unique<UnsupportedMiraboxHidTransport>();
}

#endif

} // namespace astro::devices::mirabox_m18
