#pragma once

#include <QByteArray>
#include <QString>

#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

namespace astro::devices::mirabox_m18
{

struct MiraboxHidDeviceInfo
{
    QString id; // platform-stable identifier (macOS: IORegistry entry ID)
    uint16_t vendorId = 0;
    uint16_t productId = 0;
    QString manufacturer;
    QString product;
    QString serialNumber;
    QString modelName;
};

/// Minimal HID transport for the M18 vendor interface (usage page 0xFFA0).
///
/// Callbacks may fire on a background thread; consumers must marshal to their own thread.
class IMiraboxHidTransport
{
public:
    using ReportCallback = std::function<void(const QByteArray& report)>;
    using RemovalCallback = std::function<void()>;

    virtual ~IMiraboxHidTransport() = default;

    virtual bool isSupported() const = 0;
    virtual std::vector<MiraboxHidDeviceInfo> enumerate() = 0;
    virtual bool open(const QString& deviceId, QString* errorOut = nullptr) = 0;
    virtual void close() = 0;
    virtual bool isOpen() const = 0;
    virtual QString openedId() const = 0;
    /// Writes one output report (exactly kOutputReportSize bytes, no report ID prefix).
    virtual bool writeReport(const QByteArray& report, QString* errorOut = nullptr) = 0;

    virtual void setReportCallback(ReportCallback callback) = 0;
    virtual void setRemovalCallback(RemovalCallback callback) = 0;
};

/// macOS: IOKit IOHIDDevice. Other platforms: an unsupported stub that reports a clear error.
std::unique_ptr<IMiraboxHidTransport> createPlatformMiraboxHidTransport();

} // namespace astro::devices::mirabox_m18
