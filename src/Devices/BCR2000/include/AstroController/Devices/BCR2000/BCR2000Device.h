#pragma once

#include "AstroController/ConsoleWorkspace/WorkspaceModels.h"
#include "AstroController/Devices/BCR2000/BCR2000Protocol.h"
#include "AstroController/Devices/BCR2000/BCR2000Safety.h"
#include "AstroController/SurfacePlugins/SurfaceControlSession.h"

#include <QByteArray>
#include <QString>
#include <QVector>
#include <QtTypes>

#include <array>
#include <cstdint>
#include <optional>

namespace astro::devices::bcr2000
{

struct BCR2000State
{
    int activeGroup = 0; // 0..3 (selects which 8 of the 32 logical top encoders are visible)
    std::array<uint8_t, kTopEncoderLogicalCount> topEncoderValues{}; // 4 groups x 8
    std::array<bool, kTopEncoderPerGroupCount> topPushStates{};      // 8 visible top pushes
    std::array<uint8_t, kLowerEncoderCount> lowerEncoderValues{};    // 3 rows x 8
    std::array<bool, kButtonCount> buttonStates{};                   // 16 top + 4 function
    std::array<uint8_t, kButtonCount> buttonLeds{};                  // 0..127 (>= 64 lit)
    std::array<LedRingMode, kTotalLogicalEncoderCount> encoderRingModes{};
    QString sevenSegText = QStringLiteral("P-01");
    QString presetName;
    bool listenOnly = true;

    BCR2000State();

    uint8_t visibleTopEncoderValue(int encoderIndex) const noexcept; // encoderIndex 1..8

    bool operator==(const BCR2000State& other) const = default;
};

/// Deterministic in-process BCR2000 simulator with coalescing feedback and echo suppression.
/// NEVER opens or sends bytes to any physical MIDI endpoint.
class BCR2000Simulator
{
public:
    explicit BCR2000Simulator(
        uint8_t channel = 0,
        const FeedbackPolicy& feedbackPolicy = {});

    const BCR2000State& state() const noexcept;
    const BCR2000FeedbackController& feedbackController() const noexcept;
    BCR2000FeedbackController& feedbackController() noexcept;
    const BCR2000HardwareMap& hardwareMap() const noexcept;

    uint8_t channel() const noexcept;
    int sentCount() const noexcept;
    int receivedCount() const noexcept;

    void setListenOnly(bool listenOnly) noexcept;
    void setHardwareMap(BCR2000HardwareMap map);

    /// Switches active encoder group (0..3). Local to device; emits no MIDI.
    bool setActiveGroup(int group) noexcept;

    void setPresetName(const QString& name);
    void setSevenSegText(const QString& text);

    /// Applies parsed BCL preset metadata (name and ring modes) to simulator state.
    bool applyBCLPreset(const BCLPreset& preset);

    // Simulated operator physical inputs (returns encoded TX MIDI bytes and updates state).
    QByteArray simulateTopEncoderTurn(int encoderIndex, uint8_t value);
    QByteArray simulateTopEncoderPush(int encoderIndex, bool pressed);
    QByteArray simulateLowerEncoderTurn(int encoderIndex, uint8_t value);
    QByteArray simulateButtonPress(int buttonIndex, bool pressed);

    /// Ingests an incoming TX MIDI message, suppressing echoes recorded after accepted sends.
    std::optional<DecodedInput> ingestMIDI(const QByteArray& midiBytes, qint64 receivedAtMs = 0);

    /// Releases the transient visual press state for a pulse/increment button after its flash window.
    bool clearPulsePress(Section section, int groupOrRow, int index) noexcept;

    // Safe feedback enqueueing and flushing.
    BCR2000FeedbackController::EnqueueResult enqueueEncoderFeedback(
        int logicalEncoderIndex,
        uint8_t value,
        astro::kit::DeviceSource source = astro::kit::DeviceSource::Simulation);

    BCR2000FeedbackController::EnqueueResult enqueueButtonLedFeedback(
        int buttonIndex,
        uint8_t value,
        astro::kit::DeviceSource source = astro::kit::DeviceSource::Simulation);

    /// Drains rate-limited feedback at nowMs, applies to simulated device if not listenOnly,
    /// and records echo evidence AFTER simulated transport acceptance (Decision D33).
    QVector<QByteArray> flushFeedback(qint64 nowMs);

    /// Applies an RX feedback MIDI message to the simulated BCR2000 without echoing.
    bool applyRxMIDI(const QByteArray& midiBytes);

    void reset();

private:
    uint8_t channel_ = 0;
    int sentCount_ = 0;
    int receivedCount_ = 0;
    BCR2000HardwareMap hardwareMap_;
    BCR2000State state_;
    BCR2000FeedbackController feedbackController_;
};

/// Builds the SurfacePlugins 1.4 ControlProfile for Behringer BCR2000.
astro::plugins::ControlProfile makeBCR2000ControlProfile(bool displayEnabled = false);

/// Builds the default ConsoleWorkspaceProfile for Behringer BCR2000.
astro::workspace::ConsoleWorkspaceProfile makeBCR2000WorkspaceProfile();

} // namespace astro::devices::bcr2000
