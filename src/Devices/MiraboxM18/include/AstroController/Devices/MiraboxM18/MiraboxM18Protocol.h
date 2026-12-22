#pragma once

#include <QByteArray>
#include <QString>

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace astro::devices::mirabox_m18
{

/// Mirabox M18 / VSD Inside M18 "Stream Dock" visual keypad.
///
/// Transport is USB HID (vendor usage page 0xFFA0, usage 1), NOT MIDI:
/// - input reports are 512 bytes, prefixed "ACK", byte 9 = key code, byte 10 = 1 pressed / 0
/// released;
/// - output reports are 1024 bytes (no report ID) carrying "CRT\0\0" text commands and JPEG key
/// images.
///
/// Protocol reference: open-source `mirajazz` (protocol v3) and `opendeck-m18` implementations.
inline constexpr const char* kDeviceId = "mirabox-m18";

inline constexpr uint16_t kMiraboxVendorId = 0x6603;
inline constexpr uint16_t kMiraboxM18ProductId = 0x1009;
inline constexpr uint16_t kMiraboxM18EnProductId = 0x1012;
inline constexpr uint16_t kVsdInsideVendorId = 0x5548;
inline constexpr uint16_t kVsdInsideM18ProductId = 0x1000;

inline constexpr uint16_t kHidUsagePage = 0xFFA0;
inline constexpr uint16_t kHidUsage = 0x0001;

inline constexpr int kInputReportSize = 512;
inline constexpr int kOutputReportSize = 1024;

inline constexpr int kLcdColumns = 5;
inline constexpr int kLcdRows = 3;
inline constexpr int kLcdKeyCount = kLcdColumns * kLcdRows; // 15 display keys
inline constexpr int kBottomButtonCount = 3;                // 3 plain buttons under the screen
inline constexpr int kKeyCount = kLcdKeyCount + kBottomButtonCount;
inline constexpr int kLedCount = 24;     // RGB light ring
inline constexpr int kKeyImageSize = 64; // 64x64 JPEG per display key
inline constexpr int kMaxKeyImageBytes = 0xFFFF;
inline constexpr int kDefaultBrightness = 60;
/// The firmware resets itself after ~25 s without traffic once initialised.
inline constexpr int kKeepAliveIntervalMs = 10000;

inline constexpr uint8_t kBottomLeftCode = 0x25;
inline constexpr uint8_t kBottomMiddleCode = 0x30;
inline constexpr uint8_t kBottomRightCode = 0x31;

struct HidModel
{
    uint16_t vendorId = 0;
    uint16_t productId = 0;
    const char* name = "";
};

/// All VID/PID pairs that speak the M18 protocol.
const std::array<HidModel, 3>& supportedModels();
std::optional<HidModel> modelFor(uint16_t vendorId, uint16_t productId);

struct KeyInfo
{
    int index = 0; // 0..14 display keys (row-major, top-left first), 15..17 bottom buttons
    QString id;    // "lcd.1".."lcd.15", "button.1".."button.3"
    QString label; // "K1".."K15", "B1".."B3"
    bool hasDisplay = false;
    uint8_t inputCode = 0; // code reported in input byte 9
    int row = 0;
    int column = 0;
};

const std::vector<KeyInfo>& keyCatalog();
std::optional<KeyInfo> keyInfoById(const QString& id);
std::optional<KeyInfo> keyInfoByIndex(int index);
std::optional<KeyInfo> keyInfoByInputCode(uint8_t code);

/// 1-based image slot used by BAT/CLE for a display key. The panel is vertically flipped
/// relative to the input codes (opendeck-m18 `flip_row`).
std::optional<uint8_t> imageSlotForKey(int index);

struct MiraboxRgb
{
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;

    bool operator==(const MiraboxRgb& other) const = default;
};

std::optional<MiraboxRgb> parseHexColor(const QString& hex);
QString toHexColor(const MiraboxRgb& rgb);

struct MiraboxInputEvent
{
    int keyIndex = -1;
    QString controlId;
    bool pressed = false;
    uint8_t rawCode = 0;
    uint8_t rawState = 0;

    bool operator==(const MiraboxInputEvent& other) const = default;
};

/// Decodes one 512-byte input report. Returns nullopt for command acknowledgements,
/// reports without the "ACK" prefix, or unknown key codes.
std::optional<MiraboxInputEvent> decodeInputReport(const QByteArray& report);

/// Builds a simulated input report identical in layout to the firmware's.
QByteArray encodeInputReport(int keyIndex, bool pressed);

// ---- Output reports (each exactly kOutputReportSize bytes, no report ID prefix) ----
QByteArray encodeWake();                  // CRT..DIS
QByteArray encodeBrightness(int percent); // CRT..LIG (0..100)
QByteArray encodeClearKey(int keyIndex);  // CRT..CLE slot
QByteArray encodeClearAll();              // CRT..CLE 0xFF
QByteArray encodeCommit();                // CRT..STP (flushes images / clears)
QByteArray encodeKeepAlive();             // CRT..CONNECT
QByteArray encodeSleep();                 // CRT..HAN
QByteArray encodeLedColors(const std::array<MiraboxRgb, kLedCount>& colors); // CRT..SETLB

/// BAT header followed by the JPEG split into kOutputReportSize chunks (zero padded).
/// Returns empty when the key has no display or the image is empty / too large.
std::vector<QByteArray> encodeKeyImage(int keyIndex, const QByteArray& jpeg);

/// Human readable summary of an output report for logs ("CRT LIG 60", "IMG DATA").
QString describeOutputReport(const QByteArray& report);

} // namespace astro::devices::mirabox_m18
