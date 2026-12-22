#include "AstroController/Devices/MiraboxM18/MiraboxM18Protocol.h"

#include <algorithm>

namespace astro::devices::mirabox_m18
{

namespace
{

constexpr char kCommandPrefix[] = {'C', 'R', 'T', '\0', '\0'};
constexpr int kCommandPrefixSize = 5;

QByteArray makeCommand(std::initializer_list<uint8_t> body)
{
    QByteArray out(kOutputReportSize, '\0');
    int pos = 0;
    for (char c : kCommandPrefix)
    {
        out[pos++] = c;
    }
    for (uint8_t b : body)
    {
        out[pos++] = static_cast<char>(b);
    }
    return out;
}

std::vector<KeyInfo> buildCatalog()
{
    std::vector<KeyInfo> keys;
    keys.reserve(kKeyCount);
    for (int i = 0; i < kLcdKeyCount; ++i)
    {
        KeyInfo info;
        info.index = i;
        info.id = QStringLiteral("lcd.%1").arg(i + 1);
        info.label = QStringLiteral("K%1").arg(i + 1);
        info.hasDisplay = true;
        info.inputCode = static_cast<uint8_t>(i + 1);
        info.row = i / kLcdColumns;
        info.column = i % kLcdColumns;
        keys.push_back(info);
    }
    const uint8_t bottomCodes[kBottomButtonCount] = {kBottomLeftCode, kBottomMiddleCode,
                                                     kBottomRightCode};
    for (int b = 0; b < kBottomButtonCount; ++b)
    {
        KeyInfo info;
        info.index = kLcdKeyCount + b;
        info.id = QStringLiteral("button.%1").arg(b + 1);
        info.label = QStringLiteral("B%1").arg(b + 1);
        info.hasDisplay = false;
        info.inputCode = bottomCodes[b];
        info.row = kLcdRows;
        info.column = b;
        keys.push_back(info);
    }
    return keys;
}

} // namespace

const std::array<HidModel, 3>& supportedModels()
{
    static const std::array<HidModel, 3> kModels = {{
        {kMiraboxVendorId, kMiraboxM18EnProductId, "Mirabox M18 EN"},
        {kMiraboxVendorId, kMiraboxM18ProductId, "Mirabox M18"},
        {kVsdInsideVendorId, kVsdInsideM18ProductId, "VSD Inside M18"},
    }};
    return kModels;
}

std::optional<HidModel> modelFor(uint16_t vendorId, uint16_t productId)
{
    for (const auto& model : supportedModels())
    {
        if (model.vendorId == vendorId && model.productId == productId)
        {
            return model;
        }
    }
    return std::nullopt;
}

const std::vector<KeyInfo>& keyCatalog()
{
    static const std::vector<KeyInfo> kCatalog = buildCatalog();
    return kCatalog;
}

std::optional<KeyInfo> keyInfoById(const QString& id)
{
    const QString key = id.trimmed().toLower();
    for (const auto& info : keyCatalog())
    {
        if (info.id == key)
        {
            return info;
        }
    }
    return std::nullopt;
}

std::optional<KeyInfo> keyInfoByIndex(int index)
{
    if (index < 0 || index >= kKeyCount)
    {
        return std::nullopt;
    }
    return keyCatalog()[static_cast<std::size_t>(index)];
}

std::optional<KeyInfo> keyInfoByInputCode(uint8_t code)
{
    for (const auto& info : keyCatalog())
    {
        if (info.inputCode == code)
        {
            return info;
        }
    }
    return std::nullopt;
}

std::optional<uint8_t> imageSlotForKey(int index)
{
    if (index < 0 || index >= kLcdKeyCount)
    {
        return std::nullopt;
    }
    const int row = index / kLcdColumns;
    const int column = index % kLcdColumns;
    const int flipped = (kLcdRows - 1 - row) * kLcdColumns + column;
    return static_cast<uint8_t>(flipped + 1);
}

std::optional<MiraboxRgb> parseHexColor(const QString& hex)
{
    QString text = hex.trimmed();
    if (text.startsWith(QLatin1Char('#')))
    {
        text = text.mid(1);
    }
    if (text.size() != 6)
    {
        return std::nullopt;
    }
    bool ok = false;
    const uint value = text.toUInt(&ok, 16);
    if (!ok)
    {
        return std::nullopt;
    }
    return MiraboxRgb{static_cast<uint8_t>((value >> 16) & 0xFF),
                      static_cast<uint8_t>((value >> 8) & 0xFF),
                      static_cast<uint8_t>(value & 0xFF)};
}

QString toHexColor(const MiraboxRgb& rgb)
{
    return QStringLiteral("#%1%2%3")
        .arg(rgb.r, 2, 16, QLatin1Char('0'))
        .arg(rgb.g, 2, 16, QLatin1Char('0'))
        .arg(rgb.b, 2, 16, QLatin1Char('0'))
        .toUpper();
}

std::optional<MiraboxInputEvent> decodeInputReport(const QByteArray& report)
{
    if (report.size() < 11 || !report.startsWith("ACK"))
    {
        return std::nullopt;
    }
    const auto code = static_cast<uint8_t>(report.at(9));
    const auto state = static_cast<uint8_t>(report.at(10));
    if (code == 0)
    {
        return std::nullopt;
    }
    const auto info = keyInfoByInputCode(code);
    if (!info.has_value())
    {
        return std::nullopt;
    }
    MiraboxInputEvent ev;
    ev.keyIndex = info->index;
    ev.controlId = info->id;
    ev.pressed = (state != 0);
    ev.rawCode = code;
    ev.rawState = state;
    return ev;
}

QByteArray encodeInputReport(int keyIndex, bool pressed)
{
    const auto info = keyInfoByIndex(keyIndex);
    if (!info.has_value())
    {
        return {};
    }
    QByteArray out(kInputReportSize, '\0');
    out[0] = 'A';
    out[1] = 'C';
    out[2] = 'K';
    out[5] = 'O';
    out[6] = 'K';
    out[9] = static_cast<char>(info->inputCode);
    out[10] = static_cast<char>(pressed ? 0x01 : 0x00);
    return out;
}

QByteArray encodeWake()
{
    return makeCommand({'D', 'I', 'S'});
}

QByteArray encodeBrightness(int percent)
{
    const auto value = static_cast<uint8_t>(std::clamp(percent, 0, 100));
    return makeCommand({'L', 'I', 'G', 0x00, 0x00, value});
}

QByteArray encodeClearKey(int keyIndex)
{
    const auto slot = imageSlotForKey(keyIndex);
    if (!slot.has_value())
    {
        return {};
    }
    return makeCommand({'C', 'L', 'E', 0x00, 0x00, 0x00, *slot});
}

QByteArray encodeClearAll()
{
    return makeCommand({'C', 'L', 'E', 0x00, 0x00, 0x00, 0xFF});
}

QByteArray encodeCommit()
{
    return makeCommand({'S', 'T', 'P'});
}

QByteArray encodeKeepAlive()
{
    return makeCommand({'C', 'O', 'N', 'N', 'E', 'C', 'T'});
}

QByteArray encodeSleep()
{
    return makeCommand({'H', 'A', 'N'});
}

QByteArray encodeLedColors(const std::array<MiraboxRgb, kLedCount>& colors)
{
    QByteArray out = makeCommand({'S', 'E', 'T', 'L', 'B'});
    int pos = kCommandPrefixSize + 5;
    for (const auto& c : colors)
    {
        out[pos++] = static_cast<char>(c.r);
        out[pos++] = static_cast<char>(c.g);
        out[pos++] = static_cast<char>(c.b);
    }
    return out;
}

std::vector<QByteArray> encodeKeyImage(int keyIndex, const QByteArray& jpeg)
{
    const auto slot = imageSlotForKey(keyIndex);
    if (!slot.has_value() || jpeg.isEmpty() || jpeg.size() > kMaxKeyImageBytes)
    {
        return {};
    }
    std::vector<QByteArray> reports;
    const auto size = static_cast<uint16_t>(jpeg.size());
    reports.push_back(makeCommand({'B', 'A', 'T', 0x00, 0x00, static_cast<uint8_t>(size >> 8),
                                   static_cast<uint8_t>(size & 0xFF), *slot}));
    for (qsizetype offset = 0; offset < jpeg.size(); offset += kOutputReportSize)
    {
        QByteArray chunk = jpeg.mid(offset, kOutputReportSize);
        chunk.resize(kOutputReportSize, '\0');
        reports.push_back(std::move(chunk));
    }
    return reports;
}

QString describeOutputReport(const QByteArray& report)
{
    if (report.size() < kCommandPrefixSize + 3 ||
        !report.startsWith(QByteArray(kCommandPrefix, kCommandPrefixSize)))
    {
        return QStringLiteral("IMG DATA %1 B").arg(report.size());
    }
    const QByteArray verb = report.mid(kCommandPrefixSize, 3);
    if (verb == "LIG")
    {
        return QStringLiteral("CRT LIG %1%").arg(static_cast<uint8_t>(report.at(10)));
    }
    if (verb == "BAT")
    {
        const int len =
            (static_cast<uint8_t>(report.at(10)) << 8) | static_cast<uint8_t>(report.at(11));
        return QStringLiteral("CRT BAT slot %1 · %2 B")
            .arg(static_cast<uint8_t>(report.at(12)))
            .arg(len);
    }
    if (verb == "CLE")
    {
        const auto slot = static_cast<uint8_t>(report.at(11));
        return slot == 0xFF ? QStringLiteral("CRT CLE all")
                            : QStringLiteral("CRT CLE slot %1").arg(slot);
    }
    if (verb == "CON")
    {
        return QStringLiteral("CRT CONNECT (keep-alive)");
    }
    if (verb == "SET")
    {
        return QStringLiteral("CRT SETLB (%1 LEDs)").arg(kLedCount);
    }
    return QStringLiteral("CRT %1").arg(QString::fromLatin1(verb));
}

} // namespace astro::devices::mirabox_m18
