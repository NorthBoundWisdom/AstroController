#include "AstroController/Devices/BCR2000/BCR2000Device.h"

namespace astro::devices::bcr2000
{

BCR2000State::BCR2000State()
{
    encoderRingModes.fill(LedRingMode::Single);
}

uint8_t BCR2000State::visibleTopEncoderValue(int encoderIndex) const noexcept
{
    if (encoderIndex < 1 || encoderIndex > kTopEncoderPerGroupCount)
    {
        return 0U;
    }
    const int logicalIdx = activeGroup * kTopEncoderPerGroupCount + (encoderIndex - 1);
    return topEncoderValues[static_cast<std::size_t>(logicalIdx)];
}

BCR2000Simulator::BCR2000Simulator(uint8_t channel, const FeedbackPolicy& feedbackPolicy)
    : channel_(channel < 16U ? channel : 0U)
    , hardwareMap_(BCR2000HardwareMap::mockDefault(channel < 16U ? channel : 0U))
    , feedbackController_(feedbackPolicy)
{
}

const BCR2000State& BCR2000Simulator::state() const noexcept
{
    return state_;
}

const BCR2000FeedbackController& BCR2000Simulator::feedbackController() const noexcept
{
    return feedbackController_;
}

BCR2000FeedbackController& BCR2000Simulator::feedbackController() noexcept
{
    return feedbackController_;
}

const BCR2000HardwareMap& BCR2000Simulator::hardwareMap() const noexcept
{
    return hardwareMap_;
}

void BCR2000Simulator::setHardwareMap(BCR2000HardwareMap map)
{
    hardwareMap_ = std::move(map);
    if (!hardwareMap_.name.isEmpty())
    {
        state_.presetName = hardwareMap_.name;
    }
    for (const auto& entry : hardwareMap_.entries)
    {
        if (!entry.ringMode.has_value())
        {
            continue;
        }
        if (entry.section == Section::PushEncoder && entry.groupOrRow >= 1
            && entry.groupOrRow <= kEncoderGroupCount && entry.index >= 1
            && entry.index <= kTopEncoderPerGroupCount)
        {
            const int logicalIdx =
                (entry.groupOrRow - 1) * kTopEncoderPerGroupCount + (entry.index - 1);
            state_.encoderRingModes[static_cast<std::size_t>(logicalIdx)] = *entry.ringMode;
        }
        else if (entry.section == Section::Encoder && entry.groupOrRow >= 1
                 && entry.groupOrRow <= kLowerEncoderRowCount && entry.index >= 1
                 && entry.index <= kLowerEncoderPerRowCount)
        {
            const int logicalIdx = kTopEncoderLogicalCount
                + (entry.groupOrRow - 1) * kLowerEncoderPerRowCount + (entry.index - 1);
            state_.encoderRingModes[static_cast<std::size_t>(logicalIdx)] = *entry.ringMode;
        }
    }
}

uint8_t BCR2000Simulator::channel() const noexcept
{
    return channel_;
}

int BCR2000Simulator::sentCount() const noexcept
{
    return sentCount_;
}

int BCR2000Simulator::receivedCount() const noexcept
{
    return receivedCount_;
}

void BCR2000Simulator::setListenOnly(bool listenOnly) noexcept
{
    state_.listenOnly = listenOnly;
}

bool BCR2000Simulator::setActiveGroup(int group) noexcept
{
    if (group < 0 || group >= kEncoderGroupCount)
    {
        return false;
    }
    state_.activeGroup = group;
    state_.topPushStates.fill(false);
    return true;
}

void BCR2000Simulator::setPresetName(const QString& name)
{
    state_.presetName = name.trimmed();
}

void BCR2000Simulator::setSevenSegText(const QString& text)
{
    state_.sevenSegText = text.left(kSevenSegmentDigits);
}

bool BCR2000Simulator::applyBCLPreset(const BCLPreset& preset)
{
    if (!preset.valid)
    {
        return false;
    }
    state_.presetName = preset.name;
    if (auto map = BCR2000HardwareMap::fromBCLPreset(preset); map.has_value())
    {
        setHardwareMap(std::move(*map));
    }
    for (const auto& elem : preset.elements)
    {
        if (elem.kind == BCLElement::Kind::Encoder && elem.number >= 1
            && elem.number <= kTotalLogicalEncoderCount && elem.ringMode.has_value())
        {
            state_.encoderRingModes[static_cast<std::size_t>(elem.number - 1)] = *elem.ringMode;
        }
    }
    return true;
}

QByteArray BCR2000Simulator::simulateTopEncoderTurn(int encoderIndex, uint8_t value)
{
    if (encoderIndex < 1 || encoderIndex > kTopEncoderPerGroupCount || value >= 128U)
    {
        return {};
    }

    const int logicalIndex = state_.activeGroup * kTopEncoderPerGroupCount + encoderIndex;
    const QByteArray tx = encodeEncoderValue(logicalIndex, value, channel_);
    if (!tx.isEmpty())
    {
        ++sentCount_;
        state_.topEncoderValues[static_cast<std::size_t>(logicalIndex - 1)] = value;
    }
    return tx;
}

QByteArray BCR2000Simulator::simulateTopEncoderPush(int encoderIndex, bool pressed)
{
    if (encoderIndex < 1 || encoderIndex > kTopEncoderPerGroupCount)
    {
        return {};
    }

    const int logicalOffset = state_.activeGroup * kTopEncoderPerGroupCount + (encoderIndex - 1);
    QByteArray tx(3, '\0');
    tx[0] = static_cast<char>(0xB0U | (channel_ & 0x0FU));
    tx[1] = static_cast<char>(kTopEncoderPushCCBase + static_cast<uint8_t>(logicalOffset));
    tx[2] = static_cast<char>(pressed ? 127U : 0U);

    ++sentCount_;
    state_.topPushStates[static_cast<std::size_t>(encoderIndex - 1)] = pressed;
    return tx;
}

QByteArray BCR2000Simulator::simulateLowerEncoderTurn(int encoderIndex, uint8_t value)
{
    if (encoderIndex < 1 || encoderIndex > kLowerEncoderCount || value >= 128U)
    {
        return {};
    }

    const int logicalIndex = kTopEncoderLogicalCount + encoderIndex;
    const QByteArray tx = encodeEncoderValue(logicalIndex, value, channel_);
    if (!tx.isEmpty())
    {
        ++sentCount_;
        state_.lowerEncoderValues[static_cast<std::size_t>(encoderIndex - 1)] = value;
    }
    return tx;
}

QByteArray BCR2000Simulator::simulateButtonPress(int buttonIndex, bool pressed)
{
    if (buttonIndex < 1 || buttonIndex > kButtonCount)
    {
        return {};
    }

    const QByteArray tx = encodeButtonLed(buttonIndex, pressed, channel_);
    if (!tx.isEmpty())
    {
        ++sentCount_;
        state_.buttonStates[static_cast<std::size_t>(buttonIndex - 1)] = pressed;
        state_.buttonLeds[static_cast<std::size_t>(buttonIndex - 1)] = pressed ? 127U : 0U;
    }
    return tx;
}

std::optional<DecodedInput> BCR2000Simulator::ingestMIDI(
    const QByteArray& midiBytes,
    qint64 receivedAtMs)
{
    const auto decoded = !hardwareMap_.isEmpty()
        ? decodeMIDI(midiBytes, hardwareMap_)
        : decodeMIDI(midiBytes, channel_);
    if (!decoded.has_value())
    {
        return std::nullopt;
    }

    const bool isButton = !decoded->isContinuous();
    if (feedbackController_.isFeedbackEcho(
            decoded->channel,
            decoded->controller,
            decoded->value,
            receivedAtMs,
            isButton))
    {
        return std::nullopt;
    }

    switch (decoded->section)
    {
    case Section::PushEncoder:
    {
        const int group = decoded->groupOrRow - 1;
        state_.activeGroup = group;
        const int logicalIdx = group * kTopEncoderPerGroupCount + (decoded->index - 1);
        state_.topEncoderValues[static_cast<std::size_t>(logicalIdx)] = decoded->value;
        break;
    }
    case Section::PushEncoderButton:
    {
        const int group = decoded->groupOrRow - 1;
        state_.activeGroup = group;
        state_.topPushStates[static_cast<std::size_t>(decoded->index - 1)] =
            decoded->isPressed.value_or(decoded->value >= kButtonLedThreshold);
        break;
    }
    case Section::Button:
    {
        const int btnIdx = (decoded->groupOrRow - 1) * kTopButtonPerRowCount + (decoded->index - 1);
        const bool pressed = decoded->isPressed.value_or(decoded->value >= kButtonLedThreshold);
        state_.buttonStates[static_cast<std::size_t>(btnIdx)] = pressed;
        state_.buttonLeds[static_cast<std::size_t>(btnIdx)] = decoded->value;
        break;
    }
    case Section::Encoder:
    {
        const int encIdx =
            (decoded->groupOrRow - 1) * kLowerEncoderPerRowCount + (decoded->index - 1);
        state_.lowerEncoderValues[static_cast<std::size_t>(encIdx)] = decoded->value;
        break;
    }
    case Section::UserButton:
    {
        const int btnIdx = kTopButtonCount + (decoded->index - 1);
        const bool pressed = decoded->isPressed.value_or(decoded->value >= kButtonLedThreshold);
        state_.buttonStates[static_cast<std::size_t>(btnIdx)] = pressed;
        state_.buttonLeds[static_cast<std::size_t>(btnIdx)] = decoded->value;
        break;
    }
    }

    return decoded;
}

bool BCR2000Simulator::clearPulsePress(Section section, int groupOrRow, int index) noexcept
{
    if (section == Section::Button)
    {
        if (groupOrRow < 1 || groupOrRow > kTopButtonRowCount || index < 1 || index > kTopButtonPerRowCount)
        {
            return false;
        }
        const int btnIdx = (groupOrRow - 1) * kTopButtonPerRowCount + (index - 1);
        if (!state_.buttonStates[static_cast<std::size_t>(btnIdx)])
        {
            return false;
        }
        state_.buttonStates[static_cast<std::size_t>(btnIdx)] = false;
        return true;
    }
    if (section == Section::UserButton)
    {
        if (index < 1 || index > kFunctionButtonCount)
        {
            return false;
        }
        const int btnIdx = kTopButtonCount + (index - 1);
        if (!state_.buttonStates[static_cast<std::size_t>(btnIdx)])
        {
            return false;
        }
        state_.buttonStates[static_cast<std::size_t>(btnIdx)] = false;
        return true;
    }
    if (section == Section::PushEncoderButton)
    {
        if (index < 1 || index > kTopEncoderPerGroupCount)
        {
            return false;
        }
        if (!state_.topPushStates[static_cast<std::size_t>(index - 1)])
        {
            return false;
        }
        state_.topPushStates[static_cast<std::size_t>(index - 1)] = false;
        return true;
    }
    return false;
}

BCR2000FeedbackController::EnqueueResult BCR2000Simulator::enqueueEncoderFeedback(
    int logicalEncoderIndex,
    uint8_t value,
    astro::kit::DeviceSource source)
{
    if (logicalEncoderIndex < 1 || logicalEncoderIndex > kTotalLogicalEncoderCount || value >= 128U)
    {
        return BCR2000FeedbackController::EnqueueResult::DeniedInvalid;
    }

    uint8_t targetChannel = channel_;
    uint8_t controller =
        (logicalEncoderIndex <= kTopEncoderLogicalCount)
            ? static_cast<uint8_t>(kTopEncoderCCBase + (logicalEncoderIndex - 1))
            : static_cast<uint8_t>(
                  kLowerEncoderCCBase + (logicalEncoderIndex - kTopEncoderLogicalCount - 1));

    const Section sec = (logicalEncoderIndex <= kTopEncoderLogicalCount)
        ? Section::PushEncoder
        : Section::Encoder;
    const int grpOrRow = (logicalEncoderIndex <= kTopEncoderLogicalCount)
        ? (((logicalEncoderIndex - 1) / kTopEncoderPerGroupCount) + 1)
        : (((logicalEncoderIndex - kTopEncoderLogicalCount - 1) / kLowerEncoderPerRowCount) + 1);
    const int idx = (logicalEncoderIndex <= kTopEncoderLogicalCount)
        ? (((logicalEncoderIndex - 1) % kTopEncoderPerGroupCount) + 1)
        : (((logicalEncoderIndex - kTopEncoderLogicalCount - 1) % kLowerEncoderPerRowCount) + 1);

    if (const auto mapped = hardwareMap_.findByControl(sec, grpOrRow, idx);
        mapped.has_value() && !mapped->isNote)
    {
        targetChannel = mapped->channel;
        controller = mapped->number;
    }

    const QString controlId =
        (logicalEncoderIndex <= kTopEncoderLogicalCount)
            ? QStringLiteral("pushEncoder.%1.%2").arg(grpOrRow).arg(idx)
            : QStringLiteral("encoder.%1.%2").arg(grpOrRow).arg(idx);

    return feedbackController_.enqueueFeedback(controlId, targetChannel, controller, value, false, source);
}

BCR2000FeedbackController::EnqueueResult BCR2000Simulator::enqueueButtonLedFeedback(
    int buttonIndex,
    uint8_t value,
    astro::kit::DeviceSource source)
{
    if (buttonIndex < 1 || buttonIndex > kButtonCount || value >= 128U)
    {
        return BCR2000FeedbackController::EnqueueResult::DeniedInvalid;
    }

    uint8_t targetChannel = channel_;
    uint8_t controller =
        (buttonIndex <= kTopButtonCount)
            ? static_cast<uint8_t>(kTopButtonCCBase + (buttonIndex - 1))
            : static_cast<uint8_t>(kFunctionButtonCCBase + (buttonIndex - kTopButtonCount - 1));

    const Section sec = (buttonIndex <= kTopButtonCount) ? Section::Button : Section::UserButton;
    const int row = (buttonIndex <= kTopButtonCount)
        ? (((buttonIndex - 1) / kTopButtonPerRowCount) + 1)
        : 1;
    const int idx = (buttonIndex <= kTopButtonCount)
        ? (((buttonIndex - 1) % kTopButtonPerRowCount) + 1)
        : (buttonIndex - kTopButtonCount);

    if (const auto mapped = hardwareMap_.findByControl(sec, row, idx);
        mapped.has_value() && !mapped->isNote)
    {
        targetChannel = mapped->channel;
        controller = mapped->number;
    }

    const QString controlId =
        (buttonIndex <= kTopButtonCount)
            ? QStringLiteral("button.%1.%2").arg(row).arg(idx)
            : QStringLiteral("userButton.1.%1").arg(idx);

    return feedbackController_.enqueueFeedback(controlId, targetChannel, controller, value, true, source);
}

QVector<QByteArray> BCR2000Simulator::flushFeedback(qint64 nowMs)
{
    if (state_.listenOnly)
    {
        return {};
    }

    const QVector<BCR2000FeedbackController::QueuedFeedback> items =
        feedbackController_.drain(nowMs);
    QVector<QByteArray> sent;
    sent.reserve(items.size());

    for (const auto& item : items)
    {
        if (applyRxMIDI(item.midiBytes))
        {
            // Decision D33: Record echo evidence ONLY AFTER simulated transport accepts send.
            feedbackController_.recordAcceptedSend(item, nowMs);
            sent.append(item.midiBytes);
        }
    }
    return sent;
}

bool BCR2000Simulator::applyRxMIDI(const QByteArray& midiBytes)
{
    if (midiBytes.size() == 10 + kSevenSegmentDigits && static_cast<uint8_t>(midiBytes[0]) == 0xF0U)
    {
        // Accept only the exact printable four-character display frame, never arbitrary BCL.
        const auto text = QString::fromLatin1(midiBytes.constData() + 9, kSevenSegmentDigits);
        if (encodeDisplayText(text, 0) != midiBytes)
        {
            return false;
        }
        ++receivedCount_;
        setSevenSegText(text);
        return true;
    }
    const auto decoded = !hardwareMap_.isEmpty()
        ? decodeMIDI(midiBytes, hardwareMap_)
        : decodeMIDI(midiBytes, channel_);
    if (!decoded.has_value())
    {
        return false;
    }

    ++receivedCount_;
    switch (decoded->section)
    {
    case Section::PushEncoder:
    {
        const int logicalIdx =
            (decoded->groupOrRow - 1) * kTopEncoderPerGroupCount + (decoded->index - 1);
        state_.topEncoderValues[static_cast<std::size_t>(logicalIdx)] = decoded->value;
        return true;
    }
    case Section::PushEncoderButton:
        return true;
    case Section::Button:
    {
        const int btnIdx = (decoded->groupOrRow - 1) * kTopButtonPerRowCount + (decoded->index - 1);
        state_.buttonLeds[static_cast<std::size_t>(btnIdx)] = decoded->value;
        return true;
    }
    case Section::Encoder:
    {
        const int encIdx =
            (decoded->groupOrRow - 1) * kLowerEncoderPerRowCount + (decoded->index - 1);
        state_.lowerEncoderValues[static_cast<std::size_t>(encIdx)] = decoded->value;
        return true;
    }
    case Section::UserButton:
    {
        const int btnIdx = kTopButtonCount + (decoded->index - 1);
        state_.buttonLeds[static_cast<std::size_t>(btnIdx)] = decoded->value;
        return true;
    }
    }
    return false;
}

void BCR2000Simulator::reset()
{
    state_ = BCR2000State{};
    sentCount_ = 0;
    receivedCount_ = 0;
    feedbackController_.clear();
}

astro::plugins::ControlProfile makeBCR2000ControlProfile(bool displayEnabled)
{
    astro::plugins::ControlProfile profile;
    profile.id = QStringLiteral("bcr2000.hardware");
    profile.version = QStringLiteral("1.4");

    auto appendControl = [&](const QString& id, bool continuous)
    {
        astro::plugins::ControlDescriptor desc;
        desc.id = id;
        desc.inputKind = continuous ? astro::plugins::ControlInputKind::Absolute
                                    : astro::plugins::ControlInputKind::Button;
        desc.encoding = continuous ? astro::plugins::ControlEncoding::Scalar
                                   : astro::plugins::ControlEncoding::Boolean;
        if (continuous)
        {
            desc.range = astro::plugins::ControlValueRange{0.0, 127.0, 1.0};
        }
        if (displayEnabled)
        {
            if (continuous)
            {
                desc.feedbackRange = astro::plugins::ControlValueRange{0.0, 127.0, 1.0};
                desc.feedbackKinds.append(astro::plugins::ControlFeedbackKind::Value);
            }
            else
            {
                desc.feedbackKinds.append(astro::plugins::ControlFeedbackKind::Indicator);
            }
        }
        // Decision D35: Hardware profile never accepts remote input injection.
        desc.acceptsInput = false;
        profile.controls.append(std::move(desc));
    };

    for (int group = 1; group <= kEncoderGroupCount; ++group)
    {
        for (int index = 1; index <= kTopEncoderPerGroupCount; ++index)
        {
            appendControl(QStringLiteral("pushEncoder.%1.%2").arg(group).arg(index), true);
        }
    }

    for (int group = 1; group <= kEncoderGroupCount; ++group)
    {
        for (int index = 1; index <= kTopEncoderPerGroupCount; ++index)
        {
            appendControl(QStringLiteral("pushEncoderButton.%1.%2").arg(group).arg(index), false);
        }
    }

    for (int row = 1; row <= kTopButtonRowCount; ++row)
    {
        for (int index = 1; index <= kTopButtonPerRowCount; ++index)
        {
            appendControl(QStringLiteral("button.%1.%2").arg(row).arg(index), false);
        }
    }

    for (int row = 1; row <= kLowerEncoderRowCount; ++row)
    {
        for (int index = 1; index <= kLowerEncoderPerRowCount; ++index)
        {
            appendControl(QStringLiteral("encoder.%1.%2").arg(row).arg(index), true);
        }
    }

    for (int index = 1; index <= kFunctionButtonCount; ++index)
    {
        appendControl(QStringLiteral("userButton.1.%1").arg(index), false);
    }

    profile.capabilities = {
        QStringLiteral("hardware"),
        QStringLiteral("controls.stable_ids"),
        QStringLiteral("controls.input_declared"),
        QStringLiteral("input.absolute"),
        QStringLiteral("input.button"),
        QStringLiteral("feedback.unsequenced"),
        QStringLiteral("input.independent_sequence"),
        QStringLiteral("events.writer_id"),
        QStringLiteral("x.bcr.indicator_blink_static")};

    if (displayEnabled)
    {
        profile.capabilities.append(QStringLiteral("feedback.value"));
        profile.capabilities.append(QStringLiteral("feedback.indicator"));
    }

    return profile;
}

astro::workspace::ConsoleWorkspaceProfile makeBCR2000WorkspaceProfile()
{
    astro::workspace::ConsoleWorkspaceProfile profile;
    profile.deviceId = QStringLiteral("bcr2000");
    profile.displayName = QStringLiteral("Behringer BCR2000");

    for (int index = 1; index <= kTopEncoderPerGroupCount; ++index)
    {
        astro::workspace::ControlBinding binding;
        binding.controlId = QStringLiteral("pushEncoder.1.%1").arg(index);
        binding.parameterId = QStringLiteral("top.encoder.%1").arg(index);
        binding.label = QStringLiteral("Top Encoder %1").arg(index);
        binding.minValue = 0.0;
        binding.maxValue = 1.0;
        binding.channel = 1;
        profile.defaultBindings.push_back(std::move(binding));
    }

    for (int row = 1; row <= kLowerEncoderRowCount; ++row)
    {
        for (int index = 1; index <= kLowerEncoderPerRowCount; ++index)
        {
            astro::workspace::ControlBinding binding;
            binding.controlId = QStringLiteral("encoder.%1.%2").arg(row).arg(index);
            binding.parameterId = QStringLiteral("encoder.%1.%2").arg(row).arg(index);
            binding.label = QStringLiteral("Encoder R%1-%2").arg(row).arg(index);
            binding.minValue = 0.0;
            binding.maxValue = 1.0;
            binding.channel = 1;
            profile.defaultBindings.push_back(std::move(binding));
        }
    }

    for (int index = 1; index <= kTopButtonPerRowCount; ++index)
    {
        astro::workspace::ControlBinding binding;
        binding.controlId = QStringLiteral("button.1.%1").arg(index);
        binding.parameterId = QStringLiteral("agent.slot.%1").arg(index);
        binding.label = QStringLiteral("Agent Slot %1").arg(index);
        binding.minValue = 0.0;
        binding.maxValue = 1.0;
        binding.channel = 1;
        profile.defaultBindings.push_back(std::move(binding));
    }

    return profile;
}

} // namespace astro::devices::bcr2000
