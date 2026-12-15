#include "AstroController/Devices/BCR2000/BCR2000Protocol.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

#include <algorithm>

namespace astro::devices::bcr2000
{

namespace
{

uint8_t sevenSegGlyph(QChar ch) noexcept
{
    switch (ch.unicode())
    {
    case '0':
        return 0x3FU;
    case '1':
        return 0x06U;
    case '2':
        return 0x5BU;
    case '3':
        return 0x4FU;
    case '4':
        return 0x66U;
    case '5':
        return 0x6DU;
    case '6':
        return 0x7DU;
    case '7':
        return 0x07U;
    case '8':
        return 0x7FU;
    case '9':
        return 0x6FU;
    case 'P':
    case 'p':
        return 0x73U;
    case '-':
        return 0x40U;
    case ' ':
        return 0x00U;
    case 'o':
    case 'O':
        return 0x5CU;
    case 'n':
    case 'N':
        return 0x54U;
    case 'F':
    case 'f':
        return 0x71U;
    default:
        return 0x40U; // Dash for unsupported cells (BCRSevenSegmentDisplay.swift)
    }
}

QString stripBclComment(const QString& line)
{
    bool inQuotes = false;
    for (qsizetype i = 0; i < line.size(); ++i)
    {
        const QChar ch = line.at(i);
        if (ch == QLatin1Char('\''))
        {
            inQuotes = !inQuotes;
        }
        else if (ch == QLatin1Char(';') && !inQuotes)
        {
            return line.left(i);
        }
    }
    return line;
}

std::optional<int> parseBclNumber(const QString& token)
{
    if (token.isEmpty())
    {
        return std::nullopt;
    }
    bool ok = false;
    int val = 0;
    if (token.startsWith(QLatin1Char('$')))
    {
        val = token.mid(1).toInt(&ok, 16);
    }
    else
    {
        val = token.toInt(&ok, 10);
    }
    if (!ok)
    {
        return std::nullopt;
    }
    return val;
}

std::optional<BCLEasyParBinding> parseEasyPar(
    const QStringList& words,
    int lineNumber,
    BCLElement::Kind kind)
{
    if (words.size() < 4 || words[0] != QLatin1String(".easypar"))
    {
        return std::nullopt;
    }

    const QString msgType = words[1];
    if (msgType != QLatin1String("CC") && msgType != QLatin1String("NRPN")
        && msgType != QLatin1String("NOTE"))
    {
        return std::nullopt;
    }

    const auto channel = parseBclNumber(words[2]);
    const auto number = parseBclNumber(words[3]);
    const int maxNumber = (msgType == QLatin1String("NRPN")) ? 16383 : 127;
    if (!channel.has_value() || *channel < 1 || *channel > 16 || !number.has_value()
        || *number < 0 || *number > maxNumber)
    {
        return std::nullopt;
    }

    if (msgType == QLatin1String("NOTE"))
    {
        if (kind != BCLElement::Kind::Button)
        {
            return std::nullopt;
        }
        const bool validLength =
            (words.size() == 6)
            || (words.size() == 7 && parseBclNumber(words[5]) == std::optional<int>{0});
        if (!validLength)
        {
            return std::nullopt;
        }
        const auto velocity = parseBclNumber(words[4]);
        const QString mode = words.last();
        if (!velocity.has_value() || *velocity < 0 || *velocity > 127
            || (mode != QLatin1String("toggleon") && mode != QLatin1String("toggleoff")))
        {
            return std::nullopt;
        }
        return BCLEasyParBinding{msgType, *channel, *number, 0, *velocity, mode, lineNumber};
    }

    if (words.size() < 7)
    {
        return std::nullopt;
    }

    const auto value1 = parseBclNumber(words[4]);
    const auto value2 = parseBclNumber(words[5]);
    const QString mode = words[6];
    if (!value1.has_value())
    {
        return std::nullopt;
    }

    if (kind == BCLElement::Kind::Encoder)
    {
        if (words.size() != 7 || !value2.has_value())
        {
            return std::nullopt;
        }
        const QString base = mode.endsWith(QLatin1String("/14")) ? mode.chopped(3) : mode;
        const bool validEncoderMode =
            base == QLatin1String("absolute") || base == QLatin1String("relative-1")
            || base == QLatin1String("relative-2") || base == QLatin1String("relative-3")
            || (mode == QLatin1String("inc/dec") && msgType == QLatin1String("NRPN"));
        if (!validEncoderMode)
        {
            return std::nullopt;
        }
        return BCLEasyParBinding{msgType, *channel, *number, *value1, *value2, mode, lineNumber};
    }

    if (!value2.has_value() && words[5] != QLatin1String("off"))
    {
        return std::nullopt;
    }

    if (mode == QLatin1String("toggleon") || mode == QLatin1String("toggleoff"))
    {
        if (words.size() != 7)
        {
            return std::nullopt;
        }
        return BCLEasyParBinding{msgType, *channel, *number, *value1, value2, mode, lineNumber};
    }

    if (mode == QLatin1String("increment"))
    {
        if (words.size() != 8)
        {
            return std::nullopt;
        }
        const auto step = parseBclNumber(words[7]);
        if (!step.has_value() || *step == 0 || *step < -127 || *step > 127)
        {
            return std::nullopt;
        }
        return BCLEasyParBinding{msgType, *channel, *number, *value1, value2, mode, lineNumber};
    }

    return std::nullopt;
}

} // namespace

QString ledRingModeToString(LedRingMode mode)
{
    switch (mode)
    {
    case LedRingMode::Single:
        return QStringLiteral("single");
    case LedRingMode::Pan:
        return QStringLiteral("pan");
    case LedRingMode::Fan:
        return QStringLiteral("fan");
    case LedRingMode::Spread:
        return QStringLiteral("spread");
    case LedRingMode::Trim:
        return QStringLiteral("trim");
    case LedRingMode::Off:
        return QStringLiteral("off");
    }
    return QStringLiteral("off");
}

std::optional<LedRingMode> ledRingModeFromString(QStringView text)
{
    const QString lowered = text.toString().trimmed().toLower();
    if (lowered == QLatin1String("single") || lowered == QLatin1String("1dot")
        || lowered == QLatin1String("1dot/off") || lowered == QLatin1String("12dot")
        || lowered == QLatin1String("12dot/off"))
    {
        return LedRingMode::Single;
    }
    if (lowered == QLatin1String("pan"))
    {
        return LedRingMode::Pan;
    }
    if (lowered == QLatin1String("fan") || lowered == QLatin1String("bar")
        || lowered == QLatin1String("bar/off"))
    {
        return LedRingMode::Fan;
    }
    if (lowered == QLatin1String("spread"))
    {
        return LedRingMode::Spread;
    }
    if (lowered == QLatin1String("trim") || lowered == QLatin1String("qual")
        || lowered == QLatin1String("cut") || lowered == QLatin1String("damp"))
    {
        return LedRingMode::Trim;
    }
    if (lowered == QLatin1String("off"))
    {
        return LedRingMode::Off;
    }
    return std::nullopt;
}

uint8_t agentIndicatorValue(astro::plugins::IndicatorSemantic semantic) noexcept
{
    switch (semantic)
    {
    case astro::plugins::IndicatorSemantic::Idle:
        return 0U;
    case astro::plugins::IndicatorSemantic::Queued:
        return 40U;
    case astro::plugins::IndicatorSemantic::Active:
        return 127U;
    case astro::plugins::IndicatorSemantic::Attention:
        return 96U;
    case astro::plugins::IndicatorSemantic::Done:
        return 72U;
    case astro::plugins::IndicatorSemantic::Stopped:
        return 20U;
    case astro::plugins::IndicatorSemantic::Fault:
        return 8U;
    }
    return 0U;
}

uint8_t agentIndicatorValue(astro::plugins::AgentRunState state) noexcept
{
    return agentIndicatorValue(astro::plugins::indicatorSemanticFor(state));
}

bool isButtonLedLit(uint8_t value) noexcept
{
    return value >= kButtonLedThreshold;
}

std::array<uint8_t, kSevenSegmentDigits> sevenSegmentMasks(const QString& text) noexcept
{
    std::array<uint8_t, kSevenSegmentDigits> masks{};
    const QString trimmed = text.right(kSevenSegmentDigits);
    const qsizetype pad = static_cast<qsizetype>(kSevenSegmentDigits) - trimmed.size();
    for (qsizetype i = 0; i < trimmed.size(); ++i)
    {
        masks[static_cast<std::size_t>(pad + i)] = sevenSegGlyph(trimmed.at(i));
    }
    return masks;
}

bool DecodedInput::isContinuous() const noexcept
{
    return section == Section::PushEncoder || section == Section::Encoder;
}

QString DecodedInput::controlId() const
{
    switch (section)
    {
    case Section::PushEncoder:
        return QStringLiteral("pushEncoder.%1.%2").arg(groupOrRow).arg(index);
    case Section::PushEncoderButton:
        return QStringLiteral("pushEncoderButton.%1.%2").arg(groupOrRow).arg(index);
    case Section::Button:
        return QStringLiteral("button.%1.%2").arg(groupOrRow).arg(index);
    case Section::Encoder:
        return QStringLiteral("encoder.%1.%2").arg(groupOrRow).arg(index);
    case Section::UserButton:
        return QStringLiteral("userButton.1.%1").arg(index);
    }
    return QString();
}

int BCLPreset::encoderCount() const noexcept
{
    int count = 0;
    for (const auto& elem : elements)
    {
        if (elem.kind == BCLElement::Kind::Encoder)
        {
            ++count;
        }
    }
    return count;
}

int BCLPreset::buttonCount() const noexcept
{
    int count = 0;
    for (const auto& elem : elements)
    {
        if (elem.kind == BCLElement::Kind::Button)
        {
            ++count;
        }
    }
    return count;
}

bool BCLPreset::hasDuplicateAddresses() const
{
    QSet<QString> seen;
    for (const auto& elem : elements)
    {
        if (!elem.easypar.has_value())
        {
            continue;
        }
        const QString addrKey = QStringLiteral("%1:%2:%3")
                                    .arg(elem.easypar->messageType)
                                    .arg(elem.easypar->channel)
                                    .arg(elem.easypar->number);
        if (seen.contains(addrKey))
        {
            return true;
        }
        seen.insert(addrKey);
    }
    return false;
}

QString BCLPreset::alignmentPreview() const
{
    QStringList lines;
    lines.append(QStringLiteral("Preset: %1 (rev %2, groups %3, valid=%4)")
                     .arg(name.isEmpty() ? QStringLiteral("<unnamed>") : name,
                          revision.isEmpty() ? QStringLiteral("?") : revision)
                     .arg(encoderGroups)
                     .arg(valid ? QStringLiteral("true") : QStringLiteral("false")));
    lines.append(QStringLiteral("Mapped elements: %1 encoders, %2 buttons")
                     .arg(encoderCount())
                     .arg(buttonCount()));

    for (const auto& elem : elements)
    {
        const QString kindLabel =
            (elem.kind == BCLElement::Kind::Encoder) ? QStringLiteral("ENC") : QStringLiteral("BTN");
        QString desc = QStringLiteral("  %1 %2").arg(kindLabel).arg(elem.number);
        if (elem.easypar.has_value())
        {
            desc += QStringLiteral(" -> %1 ch%2 #%3 (%4)")
                        .arg(elem.easypar->messageType)
                        .arg(elem.easypar->channel)
                        .arg(elem.easypar->number)
                        .arg(elem.easypar->mode);
        }
        else if (elem.hasCustomTx)
        {
            desc += QStringLiteral(" -> custom .tx");
        }
        if (elem.ringMode.has_value())
        {
            desc += QStringLiteral(" [ring=%1]").arg(ledRingModeToString(*elem.ringMode));
        }
        lines.append(desc);
    }

    if (hasDuplicateAddresses())
    {
        lines.append(QStringLiteral("Warning: duplicate MIDI addresses detected"));
    }
    for (const QString& warning : warnings)
    {
        lines.append(QStringLiteral("Warning: %1").arg(warning));
    }
    for (const QString& error : errors)
    {
        lines.append(QStringLiteral("Error: %1").arg(error));
    }

    return lines.join(QLatin1Char('\n'));
}

BCLPreset parseBCLPreset(const QString& text) noexcept
{
    BCLPreset result;
    if (text.trimmed().isEmpty())
    {
        result.errors.append(QStringLiteral("Empty BCL input"));
        return result;
    }

    QString normalized = text;
    if (!normalized.isEmpty() && normalized.at(0) == QChar(0xFEFF))
    {
        normalized.remove(0, 1);
    }
    normalized.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    normalized.replace(QLatin1Char('\r'), QLatin1Char('\n'));

    const QStringList rawLines = normalized.split(QLatin1Char('\n'));
    bool inBlock = false;
    bool hasPresetHeader = false;
    bool hasEnd = false;
    bool inPresetSettings = false;
    qsizetype currentElementIdx = -1;
    QSet<QString> seenSelectors;

    for (qsizetype i = 0; i < rawLines.size(); ++i)
    {
        const int lineNumber = static_cast<int>(i + 1);
        const QString statement = stripBclComment(rawLines[i]).trimmed();
        if (statement.isEmpty())
        {
            continue;
        }

        const QStringList words = statement.split(QLatin1Char(' '), Qt::SkipEmptyParts);
        if (words.isEmpty())
        {
            continue;
        }

        const QString& cmd = words[0];

        if (cmd == QLatin1String("$rev"))
        {
            if (inBlock || words.size() != 2 || words[1] != QLatin1String("R1"))
            {
                result.errors.append(
                    QStringLiteral("Line %1: invalid $rev directive").arg(lineNumber));
                return result;
            }
            inBlock = true;
            result.revision = words[1];
            continue;
        }

        if (!inBlock)
        {
            result.errors.append(
                QStringLiteral("Line %1: unexpected directive before $rev R1").arg(lineNumber));
            return result;
        }

        if (cmd == QLatin1String("$end"))
        {
            if (words.size() != 1)
            {
                result.errors.append(
                    QStringLiteral("Line %1: invalid $end directive").arg(lineNumber));
                return result;
            }
            inBlock = false;
            hasEnd = true;
            inPresetSettings = false;
            currentElementIdx = -1;
            continue;
        }

        if (cmd == QLatin1String("$preset"))
        {
            if (words.size() != 1)
            {
                result.errors.append(
                    QStringLiteral("Line %1: invalid $preset directive").arg(lineNumber));
                return result;
            }
            hasPresetHeader = true;
            inPresetSettings = true;
            currentElementIdx = -1;
            continue;
        }

        if (cmd == QLatin1String("$encoder") || cmd == QLatin1String("$button"))
        {
            if (!hasPresetHeader)
            {
                result.errors.append(
                    QStringLiteral("Line %1: element before $preset").arg(lineNumber));
                return result;
            }
            const bool isEncoder = (cmd == QLatin1String("$encoder"));
            const int limit = isEncoder ? kTotalLogicalEncoderCount : 64;
            const auto id = (words.size() == 2) ? parseBclNumber(words[1]) : std::nullopt;
            if (!id.has_value() || *id < 1 || *id > limit)
            {
                result.errors.append(
                    QStringLiteral("Line %1: invalid %2 selector").arg(lineNumber).arg(cmd));
                return result;
            }
            const QString selectorKey = QStringLiteral("%1 %2").arg(cmd).arg(*id);
            if (seenSelectors.contains(selectorKey))
            {
                result.errors.append(
                    QStringLiteral("Line %1: duplicate selector %2").arg(lineNumber).arg(selectorKey));
                return result;
            }
            seenSelectors.insert(selectorKey);

            BCLElement elem;
            elem.kind = isEncoder ? BCLElement::Kind::Encoder : BCLElement::Kind::Button;
            elem.number = *id;
            elem.line = lineNumber;
            result.elements.append(std::move(elem));
            currentElementIdx = result.elements.size() - 1;
            inPresetSettings = false;
            continue;
        }

        if (cmd.startsWith(QLatin1Char('$')))
        {
            result.warnings.append(
                QStringLiteral("Line %1: ignored directive %2").arg(lineNumber).arg(cmd));
            inPresetSettings = false;
            currentElementIdx = -1;
            continue;
        }

        if (inPresetSettings)
        {
            if (cmd == QLatin1String(".name"))
            {
                const qsizetype firstQuote = statement.indexOf(QLatin1Char('\''));
                const qsizetype lastQuote = statement.lastIndexOf(QLatin1Char('\''));
                if (firstQuote < 0 || lastQuote <= firstQuote)
                {
                    result.errors.append(
                        QStringLiteral("Line %1: malformed .name value").arg(lineNumber));
                    return result;
                }
                result.name =
                    statement.mid(firstQuote + 1, lastQuote - firstQuote - 1).trimmed();
            }
            else if (cmd == QLatin1String(".egroups") && words.size() == 2)
            {
                const auto groups = parseBclNumber(words[1]);
                if (!groups.has_value() || *groups < 1 || *groups > kEncoderGroupCount)
                {
                    result.errors.append(
                        QStringLiteral("Line %1: invalid .egroups count").arg(lineNumber));
                    return result;
                }
                result.encoderGroups = *groups;
            }
            continue;
        }

        if (currentElementIdx >= 0 && currentElementIdx < result.elements.size())
        {
            BCLElement& elem = result.elements[currentElementIdx];
            if (cmd == QLatin1String(".easypar"))
            {
                const auto parsed = parseEasyPar(words, lineNumber, elem.kind);
                if (parsed.has_value())
                {
                    elem.easypar = *parsed;
                }
                else
                {
                    elem.hasUnsupportedEasypar = true;
                    result.warnings.append(
                        QStringLiteral("Line %1: unsupported .easypar syntax").arg(lineNumber));
                }
            }
            else if (cmd == QLatin1String(".mode") && words.size() >= 2)
            {
                elem.rawMode = words[1];
                elem.ringMode = ledRingModeFromString(words[1]);
            }
            else if (cmd == QLatin1String(".default") && words.size() == 2)
            {
                elem.defaultValue = parseBclNumber(words[1]);
            }
            else if (cmd == QLatin1String(".tx"))
            {
                elem.hasCustomTx = true;
            }
        }
    }

    if (inBlock || !hasEnd)
    {
        result.errors.append(QStringLiteral("Incomplete BCL block: missing $end"));
        return result;
    }

    if (!hasPresetHeader)
    {
        result.errors.append(QStringLiteral("Missing $preset directive"));
        return result;
    }

    if (result.hasDuplicateAddresses())
    {
        result.warnings.append(QStringLiteral("Preset contains duplicate MIDI addresses"));
    }

    result.valid = result.errors.isEmpty();
    return result;
}

std::optional<DecodedInput> decodeMIDI(const QByteArray& midiBytes, uint8_t expectedChannel)
{
    if (expectedChannel >= 16U || midiBytes.size() != 3)
    {
        return std::nullopt;
    }

    const auto status = static_cast<uint8_t>(midiBytes[0]);
    const auto data1 = static_cast<uint8_t>(midiBytes[1]);
    const auto data2 = static_cast<uint8_t>(midiBytes[2]);

    if ((status & 0x80U) == 0U || data1 >= 128U || data2 >= 128U)
    {
        return std::nullopt;
    }

    const auto statusType = static_cast<uint8_t>(status & 0xF0U);
    const auto channel = static_cast<uint8_t>(status & 0x0FU);
    if (channel != expectedChannel || statusType != 0xB0U)
    {
        return std::nullopt;
    }

    if (data1 >= kTopEncoderCCBase
        && data1 <= static_cast<uint8_t>(kTopEncoderCCBase + kTopEncoderLogicalCount - 1))
    {
        const int offset = static_cast<int>(data1 - kTopEncoderCCBase);
        return DecodedInput{
            Section::PushEncoder,
            (offset / kTopEncoderPerGroupCount) + 1,
            (offset % kTopEncoderPerGroupCount) + 1,
            channel,
            data1,
            data2,
            false,
            std::nullopt};
    }

    if (data1 >= kTopEncoderPushCCBase
        && data1 <= static_cast<uint8_t>(kTopEncoderPushCCBase + kTopEncoderLogicalCount - 1))
    {
        const int offset = static_cast<int>(data1 - kTopEncoderPushCCBase);
        return DecodedInput{
            Section::PushEncoderButton,
            (offset / kTopEncoderPerGroupCount) + 1,
            (offset % kTopEncoderPerGroupCount) + 1,
            channel,
            data1,
            data2,
            false,
            data2 >= kButtonLedThreshold};
    }

    if (data1 >= kTopButtonCCBase
        && data1 <= static_cast<uint8_t>(kTopButtonCCBase + kTopButtonCount - 1))
    {
        const int offset = static_cast<int>(data1 - kTopButtonCCBase);
        return DecodedInput{
            Section::Button,
            (offset / kTopButtonPerRowCount) + 1,
            (offset % kTopButtonPerRowCount) + 1,
            channel,
            data1,
            data2,
            false,
            data2 >= kButtonLedThreshold};
    }

    if (data1 >= kLowerEncoderCCBase
        && data1 <= static_cast<uint8_t>(kLowerEncoderCCBase + kLowerEncoderCount - 1))
    {
        const int offset = static_cast<int>(data1 - kLowerEncoderCCBase);
        return DecodedInput{
            Section::Encoder,
            (offset / kLowerEncoderPerRowCount) + 1,
            (offset % kLowerEncoderPerRowCount) + 1,
            channel,
            data1,
            data2,
            false,
            std::nullopt};
    }

    if (data1 >= kFunctionButtonCCBase
        && data1 <= static_cast<uint8_t>(kFunctionButtonCCBase + kFunctionButtonCount - 1))
    {
        const int offset = static_cast<int>(data1 - kFunctionButtonCCBase);
        return DecodedInput{
            Section::UserButton,
            1,
            offset + 1,
            channel,
            data1,
            data2,
            false,
            data2 >= kButtonLedThreshold};
    }

    return std::nullopt;
}

BCR2000HardwareMap BCR2000HardwareMap::mockDefault(uint8_t channel)
{
    BCR2000HardwareMap map;
    map.version = 7;
    map.name = QStringLiteral("Mock Default");
    const uint8_t ch = channel < 16U ? channel : 0U;
    map.entries.reserve(
        kTopEncoderLogicalCount * 2 + kTopButtonCount + kLowerEncoderCount + kFunctionButtonCount);

    for (int g = 1; g <= kEncoderGroupCount; ++g)
    {
        for (int idx = 1; idx <= kTopEncoderPerGroupCount; ++idx)
        {
            const int offset = (g - 1) * kTopEncoderPerGroupCount + (idx - 1);
            map.entries.append(BCR2000HardwareMapEntry{
                Section::PushEncoder,
                g,
                idx,
                false,
                ch,
                static_cast<uint8_t>(kTopEncoderCCBase + offset),
                LedRingMode::Single});
        }
    }
    for (int g = 1; g <= kEncoderGroupCount; ++g)
    {
        for (int idx = 1; idx <= kTopEncoderPerGroupCount; ++idx)
        {
            const int offset = (g - 1) * kTopEncoderPerGroupCount + (idx - 1);
            map.entries.append(BCR2000HardwareMapEntry{
                Section::PushEncoderButton,
                g,
                idx,
                false,
                ch,
                static_cast<uint8_t>(kTopEncoderPushCCBase + offset),
                std::nullopt});
        }
    }
    for (int r = 1; r <= kTopButtonRowCount; ++r)
    {
        for (int idx = 1; idx <= kTopButtonPerRowCount; ++idx)
        {
            const int offset = (r - 1) * kTopButtonPerRowCount + (idx - 1);
            map.entries.append(BCR2000HardwareMapEntry{
                Section::Button,
                r,
                idx,
                false,
                ch,
                static_cast<uint8_t>(kTopButtonCCBase + offset),
                std::nullopt});
        }
    }
    for (int r = 1; r <= kLowerEncoderRowCount; ++r)
    {
        for (int idx = 1; idx <= kLowerEncoderPerRowCount; ++idx)
        {
            const int offset = (r - 1) * kLowerEncoderPerRowCount + (idx - 1);
            map.entries.append(BCR2000HardwareMapEntry{
                Section::Encoder,
                r,
                idx,
                false,
                ch,
                static_cast<uint8_t>(kLowerEncoderCCBase + offset),
                LedRingMode::Single});
        }
    }
    for (int idx = 1; idx <= kFunctionButtonCount; ++idx)
    {
        map.entries.append(BCR2000HardwareMapEntry{
            Section::UserButton,
            1,
            idx,
            false,
            ch,
            static_cast<uint8_t>(kFunctionButtonCCBase + (idx - 1)),
            std::nullopt});
    }
    return map;
}

BCR2000HardwareMap BCR2000HardwareMap::factoryP1Default()
{
    // Exact mirror of devices/bcr2000/presets/p1-golden/hardware-map.json (Behringer BCR2000 Factory Preset 1).
    BCR2000HardwareMap map;
    map.version = 7;
    map.name = QStringLiteral("Factory P1 (Reason Redrum 1)");
    map.entries.reserve(108);

    static constexpr uint8_t kPushEncCc[4][8] = {
        {8, 9, 10, 12, 13, 14, 15, 16},
        {19, 20, 21, 22, 23, 24, 25, 26},
        {29, 30, 31, 33, 34, 35, 36, 37},
        {41, 42, 43, 44, 45, 46, 47, 48},
    };
    for (int g = 0; g < 4; ++g)
    {
        for (int i = 0; i < 8; ++i)
        {
            map.entries.append(BCR2000HardwareMapEntry{
                Section::PushEncoder, g + 1, i + 1, false, 0U, kPushEncCc[g][i], LedRingMode::Single});
        }
    }

    for (int g = 0; g < 4; ++g)
    {
        for (int i = 0; i < 8; ++i)
        {
            const int flat = g * 8 + i;
            uint8_t ch = 15U;
            uint8_t cc = static_cast<uint8_t>(flat);
            ButtonPressMode pressMode = ButtonPressMode::Momentary;
            if (g == 1 && i == 5)
            {
                ch = 0U;
                cc = 65U;
                pressMode = ButtonPressMode::Pulse;
            }
            else if (g == 1 && i == 6)
            {
                ch = 0U;
                cc = 66U;
                pressMode = ButtonPressMode::Pulse;
            }
            map.entries.append(BCR2000HardwareMapEntry{
                Section::PushEncoderButton, g + 1, i + 1, false, ch, cc, std::nullopt, pressMode});
        }
    }

    static constexpr uint8_t kTopBtnCc[2][8] = {
        {67, 68, 69, 70, 71, 72, 73, 74},
        {104, 105, 107, 108, 109, 94, 95, 110},
    };
    for (int r = 0; r < 2; ++r)
    {
        for (int i = 0; i < 8; ++i)
        {
            map.entries.append(BCR2000HardwareMapEntry{
                Section::Button, r + 1, i + 1, false, 0U, kTopBtnCc[r][i], std::nullopt, ButtonPressMode::Pulse});
        }
    }

    static constexpr uint8_t kLowerEncCc[3][8] = {
        {77, 78, 79, 80, 81, 82, 83, 84},
        {51, 52, 53, 54, 55, 56, 57, 58},
        {61, 62, 87, 88, 89, 102, 103, 90},
    };
    for (int r = 0; r < 3; ++r)
    {
        for (int i = 0; i < 8; ++i)
        {
            map.entries.append(BCR2000HardwareMapEntry{
                Section::Encoder, r + 1, i + 1, false, 0U, kLowerEncCc[r][i], LedRingMode::Single});
        }
    }

    for (int i = 0; i < 4; ++i)
    {
        map.entries.append(BCR2000HardwareMapEntry{
            Section::UserButton, 1, i + 1, false, 15U, static_cast<uint8_t>(48 + i), std::nullopt});
    }

    return map;
}

std::optional<BCR2000HardwareMap> BCR2000HardwareMap::fromHardwareMapJson(const QByteArray& jsonBytes)
{
    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(jsonBytes, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject())
    {
        return std::nullopt;
    }

    const QJsonObject root = doc.object();
    const QJsonArray arr = root.value(QStringLiteral("entries")).toArray();
    if (arr.isEmpty())
    {
        return std::nullopt;
    }

    BCR2000HardwareMap map;
    map.version = root.value(QStringLiteral("version")).toInt(7);
    map.name = root.value(QStringLiteral("name")).toString();
    map.entries.reserve(arr.size());

    for (const QJsonValue& val : arr)
    {
        if (!val.isObject())
        {
            continue;
        }
        const QJsonObject obj = val.toObject();
        const QJsonObject ctrl = obj.value(QStringLiteral("control")).toObject();
        const QJsonObject midi = obj.value(QStringLiteral("midi")).toObject();

        const QString sectionStr = ctrl.value(QStringLiteral("section")).toString();
        Section section = Section::Button;
        if (sectionStr == QLatin1String("pushEncoder"))
        {
            section = Section::PushEncoder;
        }
        else if (sectionStr == QLatin1String("pushEncoderButton"))
        {
            section = Section::PushEncoderButton;
        }
        else if (sectionStr == QLatin1String("button"))
        {
            section = Section::Button;
        }
        else if (sectionStr == QLatin1String("encoder"))
        {
            section = Section::Encoder;
        }
        else if (sectionStr == QLatin1String("userButton"))
        {
            section = Section::UserButton;
        }
        else
        {
            continue;
        }

        const int row = ctrl.value(QStringLiteral("row")).toInt(0);
        const int idx = ctrl.value(QStringLiteral("index")).toInt(0);
        const QString kindStr = midi.value(QStringLiteral("kind")).toString();
        const bool isNote = (kindStr == QLatin1String("note"));
        if (!isNote && kindStr != QLatin1String("controlChange"))
        {
            continue;
        }
        const int ch = midi.value(QStringLiteral("channel")).toInt(-1);
        const int num = midi.value(QStringLiteral("number")).toInt(-1);
        if (row < 1 || idx < 1 || ch < 0 || ch > 15 || num < 0 || num > 127)
        {
            continue;
        }

        BCR2000HardwareMapEntry entry;
        entry.section = section;
        entry.groupOrRow = row;
        entry.index = idx;
        entry.isNote = isNote;
        entry.channel = static_cast<uint8_t>(ch);
        entry.number = static_cast<uint8_t>(num);
        if (obj.contains(QStringLiteral("ringMode")))
        {
            entry.ringMode = ledRingModeFromString(obj.value(QStringLiteral("ringMode")).toString());
        }
        if (obj.value(QStringLiteral("pressMode")).toString().compare(
                QLatin1String("pulse"), Qt::CaseInsensitive)
            == 0)
        {
            entry.pressMode = ButtonPressMode::Pulse;
        }
        map.entries.append(entry);
    }

    if (map.entries.isEmpty())
    {
        return std::nullopt;
    }
    return map;
}

std::optional<BCR2000HardwareMap> BCR2000HardwareMap::fromBCLPreset(const BCLPreset& preset)
{
    if (!preset.valid)
    {
        return std::nullopt;
    }

    BCR2000HardwareMap map;
    map.version = 7;
    map.name = preset.name;

    for (const auto& elem : preset.elements)
    {
        if (!elem.easypar.has_value())
        {
            continue;
        }
        const auto& ep = *elem.easypar;
        const bool isNote = (ep.messageType == QLatin1String("NOTE"));
        if (!isNote && ep.messageType != QLatin1String("CC"))
        {
            continue;
        }
        if (ep.channel < 1 || ep.channel > 16 || ep.number < 0 || ep.number > 127)
        {
            continue;
        }

        BCR2000HardwareMapEntry entry;
        entry.isNote = isNote;
        entry.channel = static_cast<uint8_t>(ep.channel - 1);
        entry.number = static_cast<uint8_t>(ep.number);
        entry.ringMode = elem.ringMode;

        if (elem.kind == BCLElement::Kind::Encoder)
        {
            if (elem.number >= 1 && elem.number <= kTopEncoderLogicalCount)
            {
                const int offset = elem.number - 1;
                entry.section = Section::PushEncoder;
                entry.groupOrRow = (offset / kTopEncoderPerGroupCount) + 1;
                entry.index = (offset % kTopEncoderPerGroupCount) + 1;
            }
            else if (elem.number > kTopEncoderLogicalCount
                     && elem.number <= kTotalLogicalEncoderCount)
            {
                const int offset = elem.number - kTopEncoderLogicalCount - 1;
                entry.section = Section::Encoder;
                entry.groupOrRow = (offset / kLowerEncoderPerRowCount) + 1;
                entry.index = (offset % kLowerEncoderPerRowCount) + 1;
            }
            else
            {
                continue;
            }
        }
        else
        {
            if (ep.mode == QLatin1String("increment"))
            {
                entry.pressMode = ButtonPressMode::Pulse;
            }
            if (elem.number >= 1 && elem.number <= kTopEncoderLogicalCount)
            {
                const int offset = elem.number - 1;
                entry.section = Section::PushEncoderButton;
                entry.groupOrRow = (offset / kTopEncoderPerGroupCount) + 1;
                entry.index = (offset % kTopEncoderPerGroupCount) + 1;
            }
            else if (elem.number >= 33 && elem.number <= 48)
            {
                const int offset = elem.number - 33;
                entry.section = Section::Button;
                entry.groupOrRow = (offset / kTopButtonPerRowCount) + 1;
                entry.index = (offset % kTopButtonPerRowCount) + 1;
            }
            else if (elem.number >= 49 && elem.number <= 52)
            {
                entry.section = Section::UserButton;
                entry.groupOrRow = 1;
                entry.index = elem.number - 48;
            }
            else
            {
                continue;
            }
        }
        map.entries.append(entry);
    }

    if (map.entries.isEmpty())
    {
        return std::nullopt;
    }
    return map;
}

std::optional<BCR2000HardwareMapEntry> BCR2000HardwareMap::findByMidi(
    bool isNote,
    uint8_t channel,
    uint8_t number) const noexcept
{
    for (const auto& entry : entries)
    {
        if (entry.isNote == isNote && entry.channel == channel && entry.number == number)
        {
            return entry;
        }
    }
    return std::nullopt;
}

std::optional<BCR2000HardwareMapEntry> BCR2000HardwareMap::findByControl(
    Section section,
    int groupOrRow,
    int index) const noexcept
{
    for (const auto& entry : entries)
    {
        if (entry.section == section && entry.groupOrRow == groupOrRow && entry.index == index)
        {
            return entry;
        }
    }
    return std::nullopt;
}

std::optional<DecodedInput> decodeMIDI(
    const QByteArray& midiBytes,
    const BCR2000HardwareMap& map)
{
    if (midiBytes.size() != 3 || map.isEmpty())
    {
        return std::nullopt;
    }

    const auto status = static_cast<uint8_t>(midiBytes[0]);
    const auto data1 = static_cast<uint8_t>(midiBytes[1]);
    const auto data2 = static_cast<uint8_t>(midiBytes[2]);

    if ((status & 0x80U) == 0U || data1 >= 128U || data2 >= 128U)
    {
        return std::nullopt;
    }

    const auto statusType = static_cast<uint8_t>(status & 0xF0U);
    const auto channel = static_cast<uint8_t>(status & 0x0FU);
    const bool isCc = (statusType == 0xB0U);
    const bool isNoteOn = (statusType == 0x90U);
    const bool isNoteOff = (statusType == 0x80U);
    if (!isCc && !isNoteOn && !isNoteOff)
    {
        return std::nullopt;
    }

    const bool isNote = (isNoteOn || isNoteOff);
    const auto entry = map.findByMidi(isNote, channel, data1);
    if (!entry.has_value())
    {
        return std::nullopt;
    }

    const bool continuous =
        (entry->section == Section::PushEncoder || entry->section == Section::Encoder);
    const bool isPulse = (!continuous && entry->pressMode == ButtonPressMode::Pulse);
    std::optional<bool> pressed;
    if (!continuous)
    {
        if (isPulse)
        {
            // Increment/pulse buttons emit one value step per press (often < 64) and no release message.
            pressed = true;
        }
        else
        {
            pressed = isNote ? (isNoteOn && data2 > 0U) : (data2 >= kButtonLedThreshold);
        }
    }

    return DecodedInput{
        entry->section,
        entry->groupOrRow,
        entry->index,
        channel,
        data1,
        isNoteOff ? static_cast<uint8_t>(0U) : data2,
        isNote,
        pressed,
        isPulse};
}

QByteArray encodeMappedControl(
    Section section,
    int groupOrRow,
    int index,
    uint8_t value,
    const BCR2000HardwareMap& map)
{
    if (value >= 128U)
    {
        return {};
    }
    const auto entry = map.findByControl(section, groupOrRow, index);
    if (!entry.has_value())
    {
        return {};
    }
    QByteArray out(3, '\0');
    out[0] = static_cast<char>((entry->isNote ? 0x90U : 0xB0U) | (entry->channel & 0x0FU));
    out[1] = static_cast<char>(entry->number & 0x7FU);
    out[2] = static_cast<char>(value & 0x7FU);
    return out;
}

QByteArray encodeEncoderValue(int logicalEncoderIndex, uint8_t value, uint8_t channel)
{
    if (logicalEncoderIndex < 1 || logicalEncoderIndex > kTotalLogicalEncoderCount || value >= 128U
        || channel >= 16U)
    {
        return {};
    }

    const uint8_t controller =
        (logicalEncoderIndex <= kTopEncoderLogicalCount)
            ? static_cast<uint8_t>(kTopEncoderCCBase + (logicalEncoderIndex - 1))
            : static_cast<uint8_t>(
                  kLowerEncoderCCBase + (logicalEncoderIndex - kTopEncoderLogicalCount - 1));

    QByteArray out(3, '\0');
    out[0] = static_cast<char>(0xB0U | (channel & 0x0FU));
    out[1] = static_cast<char>(controller);
    out[2] = static_cast<char>(value);
    return out;
}

QByteArray encodeButtonLed(int buttonIndex, uint8_t value, uint8_t channel)
{
    if (buttonIndex < 1 || buttonIndex > kButtonCount || value >= 128U || channel >= 16U)
    {
        return {};
    }

    const uint8_t controller =
        (buttonIndex <= kTopButtonCount)
            ? static_cast<uint8_t>(kTopButtonCCBase + (buttonIndex - 1))
            : static_cast<uint8_t>(kFunctionButtonCCBase + (buttonIndex - kTopButtonCount - 1));

    QByteArray out(3, '\0');
    out[0] = static_cast<char>(0xB0U | (channel & 0x0FU));
    out[1] = static_cast<char>(controller);
    out[2] = static_cast<char>(value);
    return out;
}

QByteArray encodeButtonLed(int buttonIndex, bool lit, uint8_t channel)
{
    return encodeButtonLed(buttonIndex, lit ? static_cast<uint8_t>(127U) : static_cast<uint8_t>(0U),
                           channel);
}

QByteArray encodeDisplayText(const QString& text, uint8_t deviceId)
{
    if (deviceId >= 16U)
    {
        return {};
    }

    QString sanitized;
    sanitized.reserve(kSevenSegmentDigits);
    for (const QChar ch : text)
    {
        if (sanitized.size() >= kSevenSegmentDigits)
        {
            break;
        }
        const ushort code = ch.unicode();
        if (code >= 0x20U && code <= 0x7EU)
        {
            sanitized.append(ch);
        }
        else
        {
            sanitized.append(QLatin1Char('-'));
        }
    }
    while (sanitized.size() < kSevenSegmentDigits)
    {
        sanitized.prepend(QLatin1Char(' '));
    }

    QByteArray frame;
    frame.reserve(10 + kSevenSegmentDigits);
    frame.append(static_cast<char>(0xF0U));
    frame.append(static_cast<char>(kSysExManufacturer0));
    frame.append(static_cast<char>(kSysExManufacturer1));
    frame.append(static_cast<char>(kSysExManufacturer2));
    frame.append(static_cast<char>(deviceId));
    frame.append(static_cast<char>(kSysExModelBCR2000));
    frame.append(static_cast<char>(kSysExCommandBCL));
    frame.append(static_cast<char>(0x00U));
    frame.append(static_cast<char>(0x00U));
    for (const QChar ch : sanitized)
    {
        frame.append(static_cast<char>(ch.toLatin1() & 0x7FU));
    }
    frame.append(static_cast<char>(0xF7U));
    return frame;
}

astro::midi::DeviceMatchRule matchRule()
{
    astro::midi::DeviceMatchRule rule;
    rule.nameSubstrings = {QStringLiteral("BCR2000")};
    rule.excludeSubstrings = {
        QStringLiteral("Port 2"),
        QStringLiteral("Port 3"),
        QStringLiteral("X-TOUCH"),
        QStringLiteral("FADERPORT"),
        QStringLiteral("COMMAND8")};
    rule.excludeVirtual = true;
    rule.requireHardware = true;
    rule.excludeOffline = true;
    return rule;
}

} // namespace astro::devices::bcr2000
