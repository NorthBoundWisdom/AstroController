#include "AstroController/ConsoleCapture/CaptureSession.h"
#include "AstroController/ConsoleMIDI/DeviceMatcher.h"
#include "AstroController/ConsoleMIDI/VirtualMIDI.h"
#include "AstroController/ConsoleWorkspace/WorkspaceModels.h"
#include "AstroController/ControlSurfaceKit/FeedbackPlanning.h"
#include "AstroController/Devices/BCR2000/BCR2000Device.h"
#include "AstroController/Devices/Command8/Command8Device.h"
#include "AstroController/Devices/Command8/Command8NativeSession.h"
#include "AstroController/Devices/FaderPort/FaderPortDevice.h"
#include "AstroController/Devices/FaderPort/FaderPortNativeSession.h"
#include "AstroController/Devices/MiraboxM18/MiraboxM18Device.h"
#include "AstroController/Devices/MiraboxM18/MiraboxM18HidTransport.h"
#include "AstroController/Devices/XTouchCompact/XTouchCompactDevice.h"
#include "AstroController/Devices/XTouchOne/XTouchOneDevice.h"
#include "AstroController/Devices/XTouchOne/XTouchOneNativeSession.h"
#include "AstroController/SurfacePlugins/BusinessPlugins.h"
#include "AstroController/SurfacePlugins/SurfaceControlSession.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QTest>
#include <QUuid>

#include <cmath>
#include <cstdint>
#include <limits>

namespace
{

QByteArray bytes3(uint8_t b0, uint8_t b1, uint8_t b2)
{
    QByteArray out(3, '\0');
    out[0] = static_cast<char>(b0);
    out[1] = static_cast<char>(b1);
    out[2] = static_cast<char>(b2);
    return out;
}

QByteArray bytes2(uint8_t b0, uint8_t b1)
{
    QByteArray out(2, '\0');
    out[0] = static_cast<char>(b0);
    out[1] = static_cast<char>(b1);
    return out;
}

} // namespace

class TestDevices final : public QObject
{
    Q_OBJECT

private slots:
    void testMockDawFeedback();

    // --- PreSonus FaderPort v2 ---
    void testFaderPortProtocolDecodeEncode();
    void testFaderPortMotorGateSafetyAndRemoteRefusal();
    void testFaderPortProfilesValid();
    void testFaderPortNativeSession();

    // --- Behringer X-Touch One ---
    void testXTouchOneProtocolDecodeEncode();
    void testXTouchOneMotorGateSafetyAndRemoteRefusal();
    void testXTouchOneProfilesValid();
    void testXTouchOneNativeSession();

    // --- Behringer X-Touch Compact ---
    void testXTouchCompactFactoryLayerMapAndUnknownLayer();
    void testXTouchCompactD32TouchReleaseAndLayerMismatch();
    void testXTouchCompactD35RemoteForbiddenAndD5AgentLeds();
    void testXTouchCompactProfilesValid();

    // --- Behringer BCR2000 ---
    void testBCR2000ProtocolEncodersButtonsSevenSeg();
    void testBCR2000D5AgentLedValues();
    void testBCR2000BCLPresetAndAlignmentPreview();
    void testBCR2000CoalescingD33EchoWindowAndD35DualGate();
    void testBCR2000ProfilesValid();

    // --- Avid / Digidesign Command|8 ---
    void testCommand8ProtocolDecodeEncode();
    void testCommand8MotorGateSafetyAndRemoteRefusal();
    void testCommand8ProfilesValid();
    void testCommand8NativeSession();
    void testCommand8InputIdentity();
    void testNativeSessionsMockMidiAttachment();

    // --- Mirabox M18 Stream Dock (USB HID) ---
    void testMiraboxM18CatalogAndInputDecode();
    void testMiraboxM18OutputEncoding();
    void testMiraboxM18ListenOnlyBlocksAllOutput();
    void testMiraboxM18ProfilesValid();
};

void TestDevices::testFaderPortProtocolDecodeEncode()
{
    using namespace astro::devices::faderport;

    const auto& catalog = buttonCatalog();
    QVERIFY(catalog.size() >= 24);

    // Every catalog button encodes and decodes cleanly (press & release)
    for (const auto& info : catalog)
    {
        const QByteArray pressMsg = encodeButtonInput(info.button, true);
        QCOMPARE(pressMsg.size(), 3);
        const auto decodedPress = decodeMIDI(pressMsg);
        QVERIFY(decodedPress.has_value());
        QCOMPARE(decodedPress->kind, FaderPortDecodedEvent::Kind::Button);
        QCOMPARE(decodedPress->button, info.button);
        QCOMPARE(decodedPress->controlId, info.id);
        QVERIFY(decodedPress->pressed);

        const QByteArray releaseMsg = encodeButtonInput(info.button, false);
        const auto decodedRelease = decodeMIDI(releaseMsg);
        QVERIFY(decodedRelease.has_value());
        QCOMPARE(decodedRelease->kind, FaderPortDecodedEvent::Kind::Button);
        QVERIFY(!decodedRelease->pressed);

        if (info.hasLed)
        {
            const QByteArray ledOn = encodeLed(info.button, true);
            QCOMPARE(ledOn, bytes3(kStatusNoteOn, info.note, kLedOn));
            const QByteArray ledFlash = encodeLed(info.button, FaderPortLedState::Flash);
            QCOMPARE(ledFlash, bytes3(kStatusNoteOn, info.note, kLedFlash));
            const QByteArray ledOff = encodeLed(info.button, false);
            QCOMPARE(ledOff, bytes3(kStatusNoteOn, info.note, kLedOff));
        }
        else
        {
            QVERIFY(encodeLed(info.button, true).isEmpty());
        }
    }

    // RGB LED encoding: Bypass is RGB (3 messages on ch 1..3), Solo is non-RGB (empty)
    const auto rgbMsgs = encodeRgbLed(FaderPortButton::Bypass, 127, 64, 10);
    QCOMPARE(rgbMsgs.size(), std::size_t{3});
    QCOMPARE(rgbMsgs[0], bytes3(kStatusRedLed, static_cast<uint8_t>(FaderPortButton::Bypass), 127));
    QCOMPARE(rgbMsgs[1], bytes3(kStatusGreenLed, static_cast<uint8_t>(FaderPortButton::Bypass), 64));
    QCOMPARE(rgbMsgs[2], bytes3(kStatusBlueLed, static_cast<uint8_t>(FaderPortButton::Bypass), 10));
    QVERIFY(encodeRgbLed(FaderPortButton::Solo, 100, 100, 100).empty());

    // Encoder relative CW (+3) and CCW (-4)
    const QByteArray encCw = encodeEncoderDelta(3);
    const auto decCw = decodeMIDI(encCw);
    QVERIFY(decCw.has_value());
    QCOMPARE(decCw->kind, FaderPortDecodedEvent::Kind::EncoderTurn);
    QCOMPARE(decCw->relativeDelta, 3);

    const QByteArray encCcw = encodeEncoderDelta(-4);
    const auto decCcw = decodeMIDI(encCcw);
    QVERIFY(decCcw.has_value());
    QCOMPARE(decCcw->kind, FaderPortDecodedEvent::Kind::EncoderTurn);
    QCOMPARE(decCcw->relativeDelta, -4);

    // Alternate encoder CC (0x3C) used by FaderPort v2 in MCU/certain firmware paths
    const auto decAltEnc = decodeMIDI(bytes3(kStatusControlChange, kCcEncoderAlternate, 0x42));
    QVERIFY(decAltEnc.has_value());
    QCOMPARE(decAltEnc->kind, FaderPortDecodedEvent::Kind::EncoderTurn);
    QCOMPARE(decAltEnc->relativeDelta, -2);

    // 14-bit Pitch Bend fader encode/decode
    const QByteArray faderMid = encodeMotorFaderRaw(8192);
    QVERIFY(isMotorMessage(faderMid));
    QVERIFY(astro::capture::isMotorOutputMessage(faderMid));
    const auto decFader = decodeMIDI(faderMid);
    QVERIFY(decFader.has_value());
    QCOMPARE(decFader->kind, FaderPortDecodedEvent::Kind::FaderMove);
    QCOMPARE(decFader->raw14Bit, uint16_t{8192});
    QVERIFY(std::abs(decFader->normalizedValue - (8192.0 / 16383.0)) < 1e-6);
    QVERIFY(encodeMotorFader(std::numeric_limits<double>::quiet_NaN()).isEmpty());

    // Fader touch & foot switch
    const auto decTouch = decodeMIDI(encodeFaderTouch(true));
    QVERIFY(decTouch.has_value());
    QCOMPARE(decTouch->kind, FaderPortDecodedEvent::Kind::FaderTouch);
    QVERIFY(decTouch->pressed);

    const auto decFoot = decodeMIDI(bytes3(kStatusNoteOn, kNoteFootSwitch, 0x7F));
    QVERIFY(decFoot.has_value());
    QCOMPARE(decFoot->kind, FaderPortDecodedEvent::Kind::FootSwitch);
    QVERIFY(decFoot->pressed);
}

void TestDevices::testFaderPortMotorGateSafetyAndRemoteRefusal()
{
    using namespace astro::devices::faderport;

    FaderPortMotorGate gate;
    // Default-off: recall MUST be disabled by default
    QVERIFY(!gate.isRecallEnabled());
    {
        const auto res = gate.requestLocalRecall(0.5, 1000);
        QCOMPARE(res.decision, MotorGateDecision::BlockedDisabled);
        QVERIFY(!res.allowed());
    }

    gate.setRecallEnabled(true);

    // Touch blocks motor unconditionally
    gate.setTouched(true);
    {
        const auto res = gate.requestLocalRecall(0.5, 1100);
        QCOMPARE(res.decision, MotorGateDecision::BlockedTouched);
        QVERIFY(!res.allowed());
    }
    gate.setTouched(false);

    // First local recall accepted
    gate.updateObservedPosition(0.1);
    {
        const auto res = gate.requestLocalRecall(0.5, 1200);
        QCOMPARE(res.decision, MotorGateDecision::Allowed);
        QVERIFY(res.allowed());
        QVERIFY(isMotorMessage(res.midiBytes));
    }

    // Rate limit suppresses within minIntervalMs (100 ms default)
    {
        const auto res = gate.requestLocalRecall(0.8, 1250);
        QCOMPARE(res.decision, MotorGateDecision::SuppressedRateLimit);
        QVERIFY(!res.allowed());
    }

    // Deadband suppresses tiny movement (<= 128/16383 ~= 0.0078)
    {
        const auto res = gate.requestLocalRecall(0.502, 1400);
        QCOMPARE(res.decision, MotorGateDecision::SuppressedDeadband);
        QVERIFY(!res.allowed());
    }

    // Reversal hysteresis suppresses small opposite-direction move (between deadband and 256/16383 ~= 0.0156)
    {
        const auto res = gate.requestLocalRecall(0.5 - 0.010, 1600);
        QCOMPARE(res.decision, MotorGateDecision::SuppressedHysteresis);
        QVERIFY(!res.allowed());
    }

    // Large reversal beyond hysteresis and rate limit is allowed
    {
        const auto res = gate.requestLocalRecall(0.2, 1800);
        QCOMPARE(res.decision, MotorGateDecision::Allowed);
        QVERIFY(res.allowed());
    }

    // Clearing observed position + motion state (fresh hardware attach) permits recalling to 0.0
    {
        gate.updateObservedPosition(0.0);
        gate.resetMotionState();
        const auto blockedByStaleZero = gate.requestLocalRecall(0.0, 1900);
        QCOMPARE(blockedByStaleZero.decision, MotorGateDecision::SuppressedDeadband);

        gate.clearObservedPosition();
        gate.resetMotionState();
        const auto allowedFreshHw = gate.requestLocalRecall(0.0, 1950);
        QCOMPARE(allowedFreshHw.decision, MotorGateDecision::Allowed);
        QVERIFY(allowedFreshHw.allowed());
    }

    // Remote motor refusal (D35): even when recallEnabled == true, remote motor is ALWAYS forbidden
    {
        const auto motorRes =
            gate.encodeSafeFeedback(FaderPortFeedbackCommand::makeMotorFader(0.75), true, 2000);
        QCOMPARE(motorRes.decision, MotorGateDecision::BlockedRemoteForbidden);
        QVERIFY(!motorRes.allowed());
        QVERIFY(motorRes.messages.empty());

        const auto rawRes = gate.encodeSafeFeedback(
            FaderPortFeedbackCommand::makeRawMidi(encodeMotorFader(0.75)),
            true,
            2200);
        QCOMPARE(rawRes.decision, MotorGateDecision::BlockedRemoteForbidden);
        QVERIFY(!rawRes.allowed());
    }

    // Remote display-only LED feedback is allowed and never motor
    {
        const auto ledRes = gate.encodeSafeFeedback(
            FaderPortFeedbackCommand::makeButtonLed(FaderPortButton::Play, true),
            true,
            2400);
        QCOMPARE(ledRes.decision, MotorGateDecision::Allowed);
        QVERIFY(ledRes.allowed());
        QCOMPARE(ledRes.messages.size(), std::size_t{1});
        QVERIFY(!isMotorMessage(ledRes.messages.front()));
    }
}

void TestDevices::testFaderPortProfilesValid()
{
    using namespace astro::devices::faderport;

    const auto simProfile = makeFaderPortControlProfile(false);
    QVERIFY(simProfile.validate().isOk());
    QVERIFY(simProfile.capabilities.contains(QStringLiteral("simulation")));

    const auto hwProfile = makeFaderPortControlProfile(true);
    QVERIFY(hwProfile.validate().isOk());
    QVERIFY(hwProfile.capabilities.contains(QStringLiteral("hardware")));
    for (const auto& ctrl : hwProfile.controls)
    {
        QVERIFY(ctrl.acceptsInput.has_value());
        QVERIFY(!*ctrl.acceptsInput);
        QVERIFY(!ctrl.hold.has_value());
    }

    const auto wsProfile = makeFaderPortWorkspaceProfile();
    QVERIFY(wsProfile.isValid());
    QCOMPARE(wsProfile.deviceId, QStringLiteral("faderport-v2"));
}

void TestDevices::testXTouchOneProtocolDecodeEncode()
{
    using namespace astro::devices::xtouch_one;

    // Exactly 35 MC buttons
    const auto& catalog = buttonCatalog();
    QCOMPARE(catalog.size(), std::size_t{35});

    for (const auto& info : catalog)
    {
        const QByteArray press = encodeButtonInput(info.button, true);
        const auto dec = decodeMIDI(press);
        QVERIFY(dec.has_value());
        QCOMPARE(dec->kind, XTouchOneDecodedEvent::Kind::Button);
        QCOMPARE(dec->button, info.button);
        QVERIFY(dec->pressed);

        if (info.hasLed)
        {
            const QByteArray led = encodeLed(info.button, XTouchOneLedState::On);
            QCOMPARE(led, bytes3(kStatusNoteOn, info.note, kLedOn));
        }
        else
        {
            QVERIFY(encodeLed(info.button, XTouchOneLedState::On).isEmpty());
        }
    }

    // Encoder turn + 11-segment LED ring (CC 48)
    const auto decEnc = decodeMIDI(encodeEncoderDelta(-2));
    QVERIFY(decEnc.has_value());
    QCOMPARE(decEnc->kind, XTouchOneDecodedEvent::Kind::EncoderTurn);
    QCOMPARE(decEnc->relativeDelta, -2);

    const QByteArray ring = encodeEncoderRing(6, XTouchOneRingMode::BoostCut, true);
    QCOMPARE(ring.size(), 3);
    QCOMPARE(static_cast<uint8_t>(ring[0]), kStatusControlChange);
    QCOMPARE(static_cast<uint8_t>(ring[1]), kCcEncoderRing);

    // Jog wheel (CC 60)
    const auto decJog = decodeMIDI(encodeJogDelta(5));
    QVERIFY(decJog.has_value());
    QCOMPARE(decJog->kind, XTouchOneDecodedEvent::Kind::JogTurn);
    QCOMPARE(decJog->relativeDelta, 5);

    // 12-digit 7-segment display (CC 75..64)
    const auto sevenSegMsgs = encodeSevenSeg(QStringLiteral("001020304050"));
    QCOMPARE(sevenSegMsgs.size(), std::size_t{kSevenSegDigitCount});
    QCOMPARE(static_cast<uint8_t>(sevenSegMsgs.front()[1]), kCcSevenSegLast);
    QCOMPARE(static_cast<uint8_t>(sevenSegMsgs.back()[1]), kCcSevenSegFirst);

    // 2-line RGB LCD scribble strip SysEx
    const auto lcdMsgs = encodeScribbleStrip(
        QStringLiteral("TRACK 1"),
        QStringLiteral("-6.0 dB"),
        static_cast<uint8_t>(XTouchOneLcdColor::Cyan));
    QCOMPARE(lcdMsgs.size(), std::size_t{3});
    for (const QByteArray& sysex : lcdMsgs)
    {
        QVERIFY(sysex.size() >= 8);
        QCOMPARE(static_cast<uint8_t>(sysex.front()), uint8_t{0xF0});
        QCOMPARE(static_cast<uint8_t>(sysex.back()), uint8_t{0xF7});
        QCOMPARE(static_cast<uint8_t>(sysex[1]), uint8_t{0x00});
        QCOMPARE(static_cast<uint8_t>(sysex[2]), uint8_t{0x00});
        QCOMPARE(static_cast<uint8_t>(sysex[3]), uint8_t{0x66});
        QCOMPARE(static_cast<uint8_t>(sysex[4]), uint8_t{0x14});
    }
    QCOMPARE(static_cast<uint8_t>(lcdMsgs[0][5]), uint8_t{0x12});
    QCOMPARE(static_cast<uint8_t>(lcdMsgs[0][6]), kLcdTopOffset);
    QCOMPARE(static_cast<uint8_t>(lcdMsgs[1][5]), uint8_t{0x12});
    QCOMPARE(static_cast<uint8_t>(lcdMsgs[1][6]), kLcdBottomOffset);
    QCOMPARE(static_cast<uint8_t>(lcdMsgs[2][5]), uint8_t{0x72});

    // 8-segment LED meter (Channel Pressure 0xD0)
    const QByteArray meterMsg = encodeMeter(6, false);
    QCOMPARE(meterMsg.size(), 2);
    QCOMPARE(static_cast<uint8_t>(meterMsg[0]), kStatusChannelPressure);

    // Fader & fader touch
    const QByteArray faderBytes = encodeMotorFader(0.75);
    QVERIFY(isMotorMessage(faderBytes));
    const auto decFader = decodeMIDI(faderBytes);
    QVERIFY(decFader.has_value());
    QCOMPARE(decFader->kind, XTouchOneDecodedEvent::Kind::FaderMove);
    QVERIFY(std::abs(decFader->normalizedValue - 0.75) < 1e-3);

    const auto decTouch = decodeMIDI(encodeFaderTouch(true));
    QVERIFY(decTouch.has_value());
    QCOMPARE(decTouch->kind, XTouchOneDecodedEvent::Kind::FaderTouch);
    QVERIFY(decTouch->pressed);

    // Behringer native MIDI mode: CC 70 fader, Note 110 touch, CC 80 encoder, CC 88 jog, Note 0..34 buttons
    const QByteArray midiFader = encodeMotorFaderMidi(0.5);
    QVERIFY(isMotorMessage(midiFader, XTouchOneProtocolMode::Midi));
    QVERIFY(!isMotorMessage(midiFader, XTouchOneProtocolMode::Mcu)); // CC 70 is a 7-seg digit in MCU mode
    QCOMPARE(static_cast<uint8_t>(midiFader[0]), kStatusControlChange);
    QCOMPARE(static_cast<uint8_t>(midiFader[1]), kCcMidiFader);

    XTouchOneSimulator midiSim;
    const auto evMidiTouch = midiSim.applyIncomingMIDI(bytes3(kStatusNoteOn, kNoteMidiFaderTouch, 127), 100);
    QVERIFY(evMidiTouch.has_value());
    QCOMPARE(evMidiTouch->kind, XTouchOneDecodedEvent::Kind::FaderTouch);
    QVERIFY(midiSim.state().faderTouched);
    QCOMPARE(midiSim.protocolMode(), XTouchOneProtocolMode::Midi);

    const auto evMidiFader = midiSim.applyIncomingMIDI(bytes3(kStatusControlChange, kCcMidiFader, 100), 120);
    QVERIFY(evMidiFader.has_value());
    QCOMPARE(evMidiFader->kind, XTouchOneDecodedEvent::Kind::FaderMove);
    QVERIFY(std::abs(midiSim.state().faderPosition01 - (100.0 / 127.0)) < 1e-6);

    const auto evMidiEnc = midiSim.applyIncomingMIDI(bytes3(kStatusControlChange, kCcMidiEncoder, 127), 140);
    QVERIFY(evMidiEnc.has_value());
    QCOMPARE(evMidiEnc->kind, XTouchOneDecodedEvent::Kind::EncoderTurn);
    QCOMPARE(midiSim.state().encoderRingPos, static_cast<int>(kMaxEncoderRingPos));

    const auto evMidiJog = midiSim.applyIncomingMIDI(bytes3(kStatusControlChange, kCcMidiJog, 65), 160);
    QVERIFY(evMidiJog.has_value());
    QCOMPARE(evMidiJog->kind, XTouchOneDecodedEvent::Kind::JogTurn);
    QCOMPARE(evMidiJog->relativeDelta, 1);

    // Once latched to MIDI mode, Note 23 maps to Play (not MCU note 0x5E) and Note 32 maps to Zoom
    const auto evMidiPlay = midiSim.applyIncomingMIDI(bytes3(kStatusNoteOn, 23, 127), 180);
    QVERIFY(evMidiPlay.has_value());
    QCOMPARE(evMidiPlay->button, std::optional<XTouchOneButton>(XTouchOneButton::Play));
    QVERIFY(midiSim.state().buttonStates.value(XTouchOneButton::Play, false));

    const auto evMidiZoom = midiSim.applyIncomingMIDI(bytes3(kStatusNoteOn, 32, 127), 200);
    QVERIFY(evMidiZoom.has_value());
    QCOMPARE(evMidiZoom->button, std::optional<XTouchOneButton>(XTouchOneButton::Zoom));

    // Foot switch in MIDI mode (CC 64)
    const auto evMidiFoot = midiSim.applyIncomingMIDI(bytes3(kStatusControlChange, kCcMidiFootSwitch, 127), 210);
    QVERIFY(evMidiFoot.has_value());
    QCOMPARE(evMidiFoot->kind, XTouchOneDecodedEvent::Kind::FootSwitch);
    QVERIFY(evMidiFoot->pressed);

    // MidiRel auto-upgrade on consecutive CC 80 relative packets (65 = +1, 1 = -1)
    XTouchOneSimulator relSim;
    QVERIFY(relSim.applyIncomingMIDI(bytes3(kStatusControlChange, kCcMidiEncoder, 65), 100).has_value());
    QCOMPARE(relSim.protocolMode(), XTouchOneProtocolMode::Midi);
    const int ringBeforeRel = relSim.state().encoderRingPos;
    const auto evRelUp = relSim.applyIncomingMIDI(bytes3(kStatusControlChange, kCcMidiEncoder, 65), 120);
    QVERIFY(evRelUp.has_value());
    QCOMPARE(relSim.protocolMode(), XTouchOneProtocolMode::MidiRel);
    QCOMPARE(evRelUp->relativeDelta, 1);
    QCOMPARE(relSim.state().encoderRingPos, std::min(ringBeforeRel + 1, static_cast<int>(kMaxEncoderRingPos)));
    const auto evRelDown = relSim.applyIncomingMIDI(bytes3(kStatusControlChange, kCcMidiEncoder, 1), 140);
    QVERIFY(evRelDown.has_value());
    QCOMPARE(evRelDown->relativeDelta, -1);

    // MIDI-mode encoder ring & meter feedback encoding
    QCOMPARE(encodeEncoderRingMidi(kMaxEncoderRingPos), bytes3(kStatusControlChange, kCcMidiEncoder, 127));
    QCOMPARE(encodeMeterMidi(kMaxMeterLevel, false), bytes3(kStatusControlChange, kCcMidiMeter, 127));
}

void TestDevices::testXTouchOneMotorGateSafetyAndRemoteRefusal()
{
    using namespace astro::devices::xtouch_one;

    XTouchOneMotorGate gate;
    QVERIFY(!gate.isRecallEnabled());
    QCOMPARE(gate.requestLocalRecall(0.5, 1000).decision, MotorGateDecision::BlockedDisabled);

    gate.setRecallEnabled(true);
    gate.setTouched(true);
    QCOMPARE(gate.requestLocalRecall(0.5, 1100).decision, MotorGateDecision::BlockedTouched);

    gate.setTouched(false);
    gate.updateObservedPosition(0.0);
    QCOMPARE(gate.requestLocalRecall(0.5, 1200).decision, MotorGateDecision::Allowed);
    QCOMPARE(gate.requestLocalRecall(0.9, 1250).decision, MotorGateDecision::SuppressedRateLimit);
    QCOMPARE(gate.requestLocalRecall(0.502, 1400).decision, MotorGateDecision::SuppressedDeadband);
    QCOMPARE(
        gate.requestLocalRecall(0.5 - 0.010, 1600).decision,
        MotorGateDecision::SuppressedHysteresis);

    // Remote motor & raw Pitch Bend / Program Change unconditionally refused (D35)
    {
        const auto resMotor =
            gate.encodeSafeFeedback(XTouchOneFeedbackCommand::makeMotorFader(0.4), true, 2000);
        QCOMPARE(resMotor.decision, MotorGateDecision::BlockedRemoteForbidden);
        QVERIFY(resMotor.messages.empty());

        const auto resRawPb = gate.encodeSafeFeedback(
            XTouchOneFeedbackCommand::makeRawMidi(encodeMotorFader(0.4)),
            true,
            2200);
        QCOMPARE(resRawPb.decision, MotorGateDecision::BlockedRemoteForbidden);
        QVERIFY(resRawPb.messages.empty());

        const auto resRawPc = gate.encodeSafeFeedback(
            XTouchOneFeedbackCommand::makeRawMidi(bytes2(0xC0, 0x01)),
            true,
            2400);
        QCOMPARE(resRawPc.decision, MotorGateDecision::BlockedRemoteForbidden);
        QVERIFY(resRawPc.messages.empty());
    }

    // Remote safe display feedback allowed (LED, ring, 7-seg, LCD, meter)
    {
        QVERIFY(gate.encodeSafeFeedback(
                        XTouchOneFeedbackCommand::makeButtonLed(XTouchOneButton::Play, true),
                        true,
                        2500)
                    .allowed());
        QVERIFY(gate.encodeSafeFeedback(XTouchOneFeedbackCommand::makeEncoderRing(5), true, 2600)
                    .allowed());
        QVERIFY(gate.encodeSafeFeedback(
                        XTouchOneFeedbackCommand::makeSevenSeg(QStringLiteral("123456789012")),
                        true,
                        2700)
                    .allowed());
        QVERIFY(gate.encodeSafeFeedback(
                        XTouchOneFeedbackCommand::makeScribbleStrip(
                            QStringLiteral("CH 01"),
                            QStringLiteral("READY")),
                        true,
                        2800)
                    .allowed());
        QVERIFY(gate.encodeSafeFeedback(XTouchOneFeedbackCommand::makeMeter(4), true, 2900)
                    .allowed());
    }
}

void TestDevices::testXTouchOneProfilesValid()
{
    using namespace astro::devices::xtouch_one;

    const auto simProfile = makeXTouchOneControlProfile(false);
    QVERIFY(simProfile.validate().isOk());
    QVERIFY(simProfile.capabilities.contains(QStringLiteral("simulation")));

    const auto hwProfile = makeXTouchOneControlProfile(true);
    QVERIFY(hwProfile.validate().isOk());
    QVERIFY(hwProfile.capabilities.contains(QStringLiteral("hardware")));
    for (const auto& ctrl : hwProfile.controls)
    {
        QVERIFY(ctrl.acceptsInput.has_value());
        QVERIFY(!*ctrl.acceptsInput);
    }

    const auto wsProfile = makeXTouchOneWorkspaceProfile();
    QVERIFY(wsProfile.isValid());
    QCOMPARE(wsProfile.deviceId, QStringLiteral("xtouch-one"));
}

void TestDevices::testXTouchCompactFactoryLayerMapAndUnknownLayer()
{
    using namespace astro::devices::xtouch_compact;

    // Layer A vs Layer B disjoint TX addresses
    const auto faderA1 = decodeMIDI(bytes3(0xB0, kLayerAFaderCCBase, 100), 0);
    QVERIFY(faderA1.has_value());
    QCOMPARE(faderA1->kind, ControlKind::Fader);
    QCOMPARE(faderA1->index, 1);
    QCOMPARE(faderA1->layer, Layer::LayerA);
    QCOMPARE(faderA1->controlId(), QStringLiteral("a.fader.1"));

    const auto faderB9 = decodeMIDI(bytes3(0xB0, kLayerBFaderCCBase + 8, 50), 0);
    QVERIFY(faderB9.has_value());
    QCOMPARE(faderB9->kind, ControlKind::Fader);
    QCOMPARE(faderB9->index, 9);
    QCOMPARE(faderB9->layer, Layer::LayerB);
    QCOMPARE(faderB9->controlId(), QStringLiteral("b.fader.9"));

    const auto touchB2 = decodeMIDI(bytes3(0xB0, kLayerBFaderTouchCCBase + 1, 127), 0);
    QVERIFY(touchB2.has_value());
    QCOMPARE(touchB2->kind, ControlKind::FaderTouch);
    QCOMPARE(touchB2->index, 2);
    QCOMPARE(touchB2->layer, Layer::LayerB);
    QCOMPARE(touchB2->isPressed, std::optional<bool>(true));

    const auto encA16 = decodeMIDI(bytes3(0xB0, kLayerAEncoderCCBase + 15, 64), 0);
    QVERIFY(encA16.has_value());
    QCOMPARE(encA16->kind, ControlKind::Encoder);
    QCOMPARE(encA16->index, 16);
    QCOMPARE(encA16->layer, Layer::LayerA);

    const auto pushB1 = decodeMIDI(bytes3(0x90, kLayerBEncoderPushNoteBase, 127), 0);
    QVERIFY(pushB1.has_value());
    QCOMPARE(pushB1->kind, ControlKind::EncoderPush);
    QCOMPARE(pushB1->index, 1);
    QCOMPARE(pushB1->layer, Layer::LayerB);

    const auto btnA39 = decodeMIDI(bytes3(0x90, kLayerAButtonNoteBase + 38, 127), 0);
    QVERIFY(btnA39.has_value());
    QCOMPARE(btnA39->kind, ControlKind::Button);
    QCOMPARE(btnA39->index, 39);
    QCOMPARE(btnA39->layer, Layer::LayerA);

    const auto btnB39 = decodeMIDI(bytes3(0x90, kLayerBButtonNoteBase + 38, 0), 0);
    QVERIFY(btnB39.has_value());
    QCOMPARE(btnB39->kind, ControlKind::Button);
    QCOMPARE(btnB39->index, 39);
    QCOMPARE(btnB39->layer, Layer::LayerB);
    QCOMPARE(btnB39->isPressed, std::optional<bool>(false));

    // Unknown layer stays Unknown until confirmed by observation!
    MotorGateConfig strictCfg;
    strictCfg.recallEnabled = true;
    strictCfg.requireObservedLayer = true;
    XTouchCompactMotorGate gate(strictCfg);
    QCOMPARE(gate.observedLayer(), Layer::Unknown);

    gate.setDesiredLayer(Layer::LayerA);
    QCOMPARE(gate.observedLayer(), Layer::Unknown);
    const auto unknownDecision = gate.evaluateMotorCommand(1, 80, 1000, false);
    QCOMPARE(unknownDecision.kind, MotorDecisionKind::DeniedUnknownLayer);
    QVERIFY(!unknownDecision.allowed);

    // Once LayerA input is observed, observedLayer becomes LayerA and motor is allowed
    gate.observeInput(*faderA1);
    QCOMPARE(gate.observedLayer(), Layer::LayerA);
    const auto allowedDecision = gate.evaluateMotorCommand(1, 80, 1200, false);
    QCOMPARE(allowedDecision.kind, MotorDecisionKind::Allowed);
    QVERIFY(allowedDecision.allowed);

    // Hardware-tolerant ingress: non-Ch1 Standard Mode auto-locks transmitChannel_
    XTouchCompactSimulator hwSim;
    const auto ch3Fader = hwSim.ingestHardwareMIDI(bytes3(0xB2, kLayerAFaderCCBase, 96));
    QVERIFY(ch3Fader.has_value());
    QCOMPARE(hwSim.transmitChannel(), uint8_t{2});
    QCOMPARE(hwSim.state().faderValues[0], uint8_t{96});
    QCOMPARE(hwSim.state().observedLayer, Layer::LayerA);

    // Hardware-tolerant ingress: MC-mode read-only Pitch Bend & Touch observation keeps Layer::Unknown
    XTouchCompactSimulator mcSim;
    const auto mcFader = mcSim.ingestHardwareMIDI(bytes3(0xE0, 0x00, 0x40)); // ~50% on fader 1
    QVERIFY(mcFader.has_value());
    QCOMPARE(mcFader->kind, ControlKind::Fader);
    QCOMPARE(mcFader->index, 1);
    QCOMPARE(mcSim.state().observedLayer, Layer::Unknown);
    QVERIFY(mcSim.state().faderValues[0] >= 63 && mcSim.state().faderValues[0] <= 64);

    const auto mcTouch = mcSim.ingestHardwareMIDI(bytes3(0x90, 0x68, 127));
    QVERIFY(mcTouch.has_value());
    QCOMPARE(mcTouch->kind, ControlKind::FaderTouch);
    QVERIFY(mcSim.state().faderTouched[0]);
    QCOMPARE(mcSim.state().observedLayer, Layer::Unknown);
}

void TestDevices::testXTouchCompactD32TouchReleaseAndLayerMismatch()
{
    using namespace astro::devices::xtouch_compact;

    MotorGateConfig cfg;
    cfg.recallEnabled = true;
    XTouchCompactMotorGate gate(cfg);
    gate.setDesiredLayer(Layer::LayerA);

    // Observe Layer B touch press -> causes layerMismatch == true
    gate.setTouchState(1, true, Layer::LayerB);
    QCOMPARE(gate.observedLayer(), Layer::LayerB);
    QVERIFY(gate.layerMismatch());
    QVERIFY(gate.isTouched(1));

    // Decision D32: touch gate MUST deny layer assertion while any fader is touched!
    const auto touchedSwitch = gate.requestLayerAssertion(Layer::LayerA, false);
    QCOMPARE(touchedSwitch.kind, MotorDecisionKind::DeniedTouched);
    QVERIFY(!touchedSwitch.allowed);

    // Decision D32: releasing touch (even if tagged LayerA!) MUST NOT clear layerMismatch!
    gate.setTouchState(1, false, Layer::LayerA);
    QVERIFY(!gate.isTouched(1));
    QVERIFY(gate.layerMismatch());

    // A button release on LayerA also MUST NOT clear layerMismatch (D32)!
    DecodedInput btnReleaseA;
    btnReleaseA.kind = ControlKind::Button;
    btnReleaseA.index = 1;
    btnReleaseA.layer = Layer::LayerA;
    btnReleaseA.value = 0;
    btnReleaseA.isPressed = false;
    gate.observeInput(btnReleaseA);
    QVERIFY(gate.layerMismatch());

    // Motor command while layerMismatch == true is denied
    const auto mismatchMotor = gate.evaluateMotorCommand(1, 64, 2000, false);
    QCOMPARE(mismatchMotor.kind, MotorDecisionKind::DeniedLayerMismatch);
    QVERIFY(!mismatchMotor.allowed);

    // Confirmed active LayerA input (press or fader move) clears mismatch
    DecodedInput btnPressA = btnReleaseA;
    btnPressA.value = 127;
    btnPressA.isPressed = true;
    gate.observeInput(btnPressA);
    QVERIFY(!gate.layerMismatch());
    QCOMPARE(gate.observedLayer(), Layer::LayerA);
}

void TestDevices::testXTouchCompactD35RemoteForbiddenAndD5AgentLeds()
{
    using namespace astro::devices::xtouch_compact;

    // Decision D35: remote path forbids motor CCs (CC 1..9) and Program Change (0xC0)
    for (int fader = 1; fader <= kFaderCount; ++fader)
    {
        const QByteArray motorBytes = encodeMotorFader(fader, 64, 0);
        QVERIFY(isForbiddenRemoteMessage(motorBytes));
    }
    QVERIFY(isForbiddenRemoteMessage(encodeLayerChange(Layer::LayerA, 0)));
    QVERIFY(isForbiddenRemoteMessage(encodeLayerChange(Layer::LayerB, 0)));
    QVERIFY(isForbiddenRemoteMessage(bytes3(0xE0, 0x00, 0x40))); // Pitch Bend
    QVERIFY(isForbiddenRemoteMessage(bytes3(0xB0, kRxModeSwitchCC, 0))); // Mode switch

    // Safe remote feedback: button LED & encoder ring are allowed
    const QByteArray btnLed = encodeButtonLed(1, ButtonLight::On, 0, ButtonLightProtocol::Manual);
    QVERIFY(!isForbiddenRemoteMessage(btnLed));
    const QByteArray ring = encodeEncoderRing(1, RingDisplay::position(7), 0);
    QVERIFY(!isForbiddenRemoteMessage(ring));

    // Gate enforces D35 on evaluateMotorCommand & requestLayerAssertion
    MotorGateConfig cfg;
    cfg.recallEnabled = true;
    XTouchCompactMotorGate gate(cfg);
    QCOMPARE(gate.evaluateMotorCommand(1, 64, 1000, true).kind, MotorDecisionKind::DeniedRemote);
    QCOMPARE(gate.requestLayerAssertion(Layer::LayerB, true).kind, MotorDecisionKind::DeniedRemote);
    QVERIFY(!gate.validateOutboundMessage(encodeMotorFader(1, 64, 0), true));
    QVERIFY(!gate.validateOutboundMessage(encodeLayerChange(Layer::LayerB, 0), true));
    QVERIFY(gate.validateOutboundMessage(btnLed, true));

    // Decision D5: X-Touch Compact Agent LED mapping
    using astro::plugins::AgentRunState;
    using astro::plugins::IndicatorSemantic;
    QCOMPARE(agentIndicatorLight(AgentRunState::Running), ButtonLight::On);
    QCOMPARE(agentIndicatorLight(AgentRunState::WaitingApproval), ButtonLight::Blink);
    QCOMPARE(agentIndicatorLight(AgentRunState::Idle), ButtonLight::Off);
    QCOMPARE(agentIndicatorLight(AgentRunState::Paused), ButtonLight::Off);
    QCOMPARE(agentIndicatorLight(AgentRunState::Completed), ButtonLight::Off);
    QCOMPARE(agentIndicatorLight(AgentRunState::Failed), ButtonLight::Off);
    QCOMPARE(agentIndicatorLight(AgentRunState::Offline), ButtonLight::Off);

    QCOMPARE(agentIndicatorLight(IndicatorSemantic::Active), ButtonLight::On);
    QCOMPARE(agentIndicatorLight(IndicatorSemantic::Attention), ButtonLight::Blink);
    QCOMPARE(agentIndicatorLight(IndicatorSemantic::Idle), ButtonLight::Off);
    QCOMPARE(agentIndicatorLight(IndicatorSemantic::Queued), ButtonLight::Off);
    QCOMPARE(agentIndicatorLight(IndicatorSemantic::Done), ButtonLight::Off);
    QCOMPARE(agentIndicatorLight(IndicatorSemantic::Fault), ButtonLight::Off);
    QCOMPARE(agentIndicatorLight(IndicatorSemantic::Stopped), ButtonLight::Off);
}

void TestDevices::testXTouchCompactProfilesValid()
{
    using namespace astro::devices::xtouch_compact;

    const auto profile = makeXTouchCompactControlProfile();
    QVERIFY(profile.validate().isOk());
    QVERIFY(profile.capabilities.contains(QStringLiteral("hardware")));
    for (const auto& ctrl : profile.controls)
    {
        QVERIFY(ctrl.acceptsInput.has_value());
        QVERIFY(!*ctrl.acceptsInput);
    }

    const auto wsProfile = makeXTouchCompactWorkspaceProfile();
    QVERIFY(wsProfile.isValid());
    QCOMPARE(wsProfile.deviceId, QStringLiteral("xtouch-compact"));
}

void TestDevices::testBCR2000ProtocolEncodersButtonsSevenSeg()
{
    using namespace astro::devices::bcr2000;

    // 4 groups x 8 top push encoders = 32 logical top encoders (CC 1..32)
    for (int g = 1; g <= kEncoderGroupCount; ++g)
    {
        for (int idx = 1; idx <= kTopEncoderPerGroupCount; ++idx)
        {
            const int logical = (g - 1) * kTopEncoderPerGroupCount + idx;
            const QByteArray msg = encodeEncoderValue(logical, 77, 0);
            QCOMPARE(msg.size(), 3);
            const auto dec = decodeMIDI(msg, 0);
            QVERIFY(dec.has_value());
            QCOMPARE(dec->section, Section::PushEncoder);
            QCOMPARE(dec->groupOrRow, g);
            QCOMPARE(dec->index, idx);
            QCOMPARE(dec->value, uint8_t{77});
            QCOMPARE(dec->controlId(), QStringLiteral("pushEncoder.%1.%2").arg(g).arg(idx));
        }
    }

    // 24 lower encoders = 3 rows x 8 (CC 81..104)
    for (int r = 1; r <= kLowerEncoderRowCount; ++r)
    {
        for (int idx = 1; idx <= kLowerEncoderPerRowCount; ++idx)
        {
            const int logical = kTopEncoderLogicalCount + (r - 1) * kLowerEncoderPerRowCount + idx;
            const QByteArray msg = encodeEncoderValue(logical, 99, 0);
            const auto dec = decodeMIDI(msg, 0);
            QVERIFY(dec.has_value());
            QCOMPARE(dec->section, Section::Encoder);
            QCOMPARE(dec->groupOrRow, r);
            QCOMPARE(dec->index, idx);
            QCOMPARE(dec->value, uint8_t{99});
            QCOMPARE(dec->controlId(), QStringLiteral("encoder.%1.%2").arg(r).arg(idx));
        }
    }

    // 20 buttons (16 top CC 65..80 + 4 function CC 105..108)
    for (int b = 1; b <= kButtonCount; ++b)
    {
        const QByteArray msg = encodeButtonLed(b, true, 0);
        const auto dec = decodeMIDI(msg, 0);
        QVERIFY(dec.has_value());
        QCOMPARE(dec->value, uint8_t{127});
        QVERIFY(isButtonLedLit(dec->value));
        if (b <= kTopButtonCount)
        {
            QCOMPARE(dec->section, Section::Button);
        }
        else
        {
            QCOMPARE(dec->section, Section::UserButton);
        }
    }

    // 4-digit 7-segment masks & Behringer BCR2000 SysEx display encoding
    const auto masks = sevenSegmentMasks(QStringLiteral("P-01"));
    QCOMPARE(masks.size(), std::size_t{kSevenSegmentDigits});
    QVERIFY(masks[0] != 0);

    const QByteArray sysex = encodeDisplayText(QStringLiteral("P-01"), 0);
    QVERIFY(sysex.size() >= 10);
    QCOMPARE(static_cast<uint8_t>(sysex.front()), uint8_t{0xF0});
    QCOMPARE(static_cast<uint8_t>(sysex[1]), kSysExManufacturer0);
    QCOMPARE(static_cast<uint8_t>(sysex[2]), kSysExManufacturer1);
    QCOMPARE(static_cast<uint8_t>(sysex[3]), kSysExManufacturer2);
    QCOMPARE(static_cast<uint8_t>(sysex[5]), kSysExModelBCR2000);
    QCOMPARE(static_cast<uint8_t>(sysex.back()), uint8_t{0xF7});

    // Real BCR2000 Factory Preset 1 hardware map (multi-channel CC & non-contiguous addresses)
    const BCR2000HardwareMap p1Map = BCR2000HardwareMap::factoryP1Default();
    QCOMPARE(p1Map.entries.size(), qsizetype{108});

    BCR2000Simulator hwSim;
    hwSim.setHardwareMap(p1Map);
    // Top Push Encoder G1·E1 is Ch 0 CC 8 in Factory P1
    const auto p1Top1 = hwSim.ingestMIDI(bytes3(0xB0, 8, 90), 100);
    QVERIFY(p1Top1.has_value());
    QCOMPARE(p1Top1->section, Section::PushEncoder);
    QCOMPARE(p1Top1->groupOrRow, 1);
    QCOMPARE(p1Top1->index, 1);
    QCOMPARE(hwSim.state().visibleTopEncoderValue(1), uint8_t{90});

    // Top Push Button G1·E1 is Ch 15 CC 0 in Factory P1
    const auto p1Push1 = hwSim.ingestMIDI(bytes3(0xBF, 0, 127), 120);
    QVERIFY(p1Push1.has_value());
    QCOMPARE(p1Push1->section, Section::PushEncoderButton);
    QVERIFY(hwSim.state().topPushStates[0]);

    // Lower Encoder R3·E8 is Ch 0 CC 90 in Factory P1
    const auto p1LowerLast = hwSim.ingestMIDI(bytes3(0xB0, 90, 111), 140);
    QVERIFY(p1LowerLast.has_value());
    QCOMPARE(p1LowerLast->section, Section::Encoder);
    QCOMPARE(p1LowerLast->groupOrRow, 3);
    QCOMPARE(p1LowerLast->index, 8);
    QCOMPARE(hwSim.state().lowerEncoderValues[23], uint8_t{111});

    // User Button 1 is Ch 15 CC 48 in Factory P1
    const auto p1User1 = hwSim.ingestMIDI(bytes3(0xBF, 48, 127), 160);
    QVERIFY(p1User1.has_value());
    QCOMPARE(p1User1->section, Section::UserButton);
    QCOMPARE(p1User1->index, 1);
    QVERIFY(hwSim.state().buttonStates[kTopButtonCount]);

    // B1..B16 in Factory P1 are increment/pulse buttons (CC values 1, 2, ... < 64 with no release)
    const auto p1B1 = hwSim.ingestMIDI(bytes3(0xB0, 67, 1), 170);
    QVERIFY(p1B1.has_value());
    QCOMPARE(p1B1->section, Section::Button);
    QCOMPARE(p1B1->groupOrRow, 1);
    QCOMPARE(p1B1->index, 1);
    QCOMPARE(p1B1->isPressed, std::optional<bool>(true));
    QVERIFY(p1B1->isPulse);
    QVERIFY(hwSim.state().buttonStates[0]);
    QVERIFY(hwSim.clearPulsePress(Section::Button, 1, 1));
    QVERIFY(!hwSim.state().buttonStates[0]);

    const auto p1B9 = hwSim.ingestMIDI(bytes3(0xB0, 104, 0), 180);
    QVERIFY(p1B9.has_value());
    QCOMPARE(p1B9->section, Section::Button);
    QCOMPARE(p1B9->groupOrRow, 2);
    QCOMPARE(p1B9->index, 1);
    QCOMPARE(p1B9->isPressed, std::optional<bool>(true));
    QVERIFY(p1B9->isPulse);
    QVERIFY(hwSim.state().buttonStates[8]);
    QVERIFY(hwSim.clearPulsePress(Section::Button, 2, 1));
    QVERIFY(!hwSim.state().buttonStates[8]);

    // JSON hardware map preserves pressMode="pulse"
    const QByteArray pulseJson = QByteArrayLiteral(
        R"({"version":7,"entries":[{"control":{"index":2,"row":1,"section":"button"},"midi":{"channel":0,"kind":"controlChange","number":68},"pressMode":"pulse"}]})");
    const auto parsedPulseMap = BCR2000HardwareMap::fromHardwareMapJson(pulseJson);
    QVERIFY(parsedPulseMap.has_value());
    const auto decPulseJson = decodeMIDI(bytes3(0xB0, 68, 2), *parsedPulseMap);
    QVERIFY(decPulseJson.has_value());
    QCOMPARE(decPulseJson->isPressed, std::optional<bool>(true));
    QVERIFY(decPulseJson->isPulse);

    // BCL Preset -> HardwareMap (including Note button on ch 2 and increment pulse button)
    const QString bclNotePreset = QStringLiteral(
        "$rev R1\n"
        "$preset\n"
        "  .name 'NOTE TEST'\n"
        "$encoder 1\n"
        "  .easypar CC 2 20 0 127 absolute\n"
        "$button 33\n"
        "  .easypar NOTE 2 60 127 toggleon\n"
        "$button 34\n"
        "  .easypar CC 1 68 127 0 increment 1\n"
        "$end\n");
    const BCLPreset parsedNote = parseBCLPreset(bclNotePreset);
    QVERIFY(parsedNote.valid);
    const auto noteMap = BCR2000HardwareMap::fromBCLPreset(parsedNote);
    QVERIFY(noteMap.has_value());
    const auto decNoteBtn = decodeMIDI(bytes3(0x91, 60, 127), *noteMap);
    QVERIFY(decNoteBtn.has_value());
    QCOMPARE(decNoteBtn->section, Section::Button);
    QVERIFY(decNoteBtn->isNote);
    QCOMPARE(decNoteBtn->isPressed, std::optional<bool>(true));
    QVERIFY(!decNoteBtn->isPulse);

    const auto decBclPulse = decodeMIDI(bytes3(0xB0, 68, 3), *noteMap);
    QVERIFY(decBclPulse.has_value());
    QCOMPARE(decBclPulse->section, Section::Button);
    QCOMPARE(decBclPulse->isPressed, std::optional<bool>(true));
    QVERIFY(decBclPulse->isPulse);
}

void TestDevices::testBCR2000D5AgentLedValues()
{
    using namespace astro::devices::bcr2000;
    using astro::plugins::AgentRunState;
    using astro::plugins::IndicatorSemantic;

    // Decision D5 exact 7-state values: 0 / 40 / 127 / 96 / 72 / 20 / 8
    QCOMPARE(agentIndicatorValue(AgentRunState::Idle), uint8_t{0});
    QCOMPARE(agentIndicatorValue(AgentRunState::Paused), uint8_t{40});
    QCOMPARE(agentIndicatorValue(AgentRunState::Running), uint8_t{127});
    QCOMPARE(agentIndicatorValue(AgentRunState::WaitingApproval), uint8_t{96});
    QCOMPARE(agentIndicatorValue(AgentRunState::Completed), uint8_t{72});
    QCOMPARE(agentIndicatorValue(AgentRunState::Offline), uint8_t{20});
    QCOMPARE(agentIndicatorValue(AgentRunState::Failed), uint8_t{8});

    QCOMPARE(agentIndicatorValue(IndicatorSemantic::Idle), uint8_t{0});
    QCOMPARE(agentIndicatorValue(IndicatorSemantic::Queued), uint8_t{40});
    QCOMPARE(agentIndicatorValue(IndicatorSemantic::Active), uint8_t{127});
    QCOMPARE(agentIndicatorValue(IndicatorSemantic::Attention), uint8_t{96});
    QCOMPARE(agentIndicatorValue(IndicatorSemantic::Done), uint8_t{72});
    QCOMPARE(agentIndicatorValue(IndicatorSemantic::Stopped), uint8_t{20});
    QCOMPARE(agentIndicatorValue(IndicatorSemantic::Fault), uint8_t{8});
}

void TestDevices::testBCR2000BCLPresetAndAlignmentPreview()
{
    using namespace astro::devices::bcr2000;

    const QString validBcl = QStringLiteral(
        "$rev R1\n"
        "$preset\n"
        "  .name 'ASTRO DEFAULT'\n"
        "  .egroups 4\n"
        "$encoder 1\n"
        "  .easypar CC 1 1 0 127 absolute\n"
        "  .mode 1dot\n"
        "$encoder 33\n"
        "  .easypar CC 1 81 0 127 absolute\n"
        "  .mode fan\n"
        "$button 1\n"
        "  .easypar CC 1 65 0 127 toggleon\n"
        "$end\n");

    const BCLPreset preset = parseBCLPreset(validBcl);
    QVERIFY2(preset.valid, qPrintable(preset.errors.join(QStringLiteral("; "))));
    QCOMPARE(preset.name, QStringLiteral("ASTRO DEFAULT"));
    QCOMPARE(preset.encoderGroups, 4);
    QCOMPARE(preset.encoderCount(), 2);
    QCOMPARE(preset.buttonCount(), 1);
    QVERIFY(!preset.hasDuplicateAddresses());

    const QString preview = preset.alignmentPreview();
    QVERIFY(!preview.isEmpty());
    QVERIFY(preview.contains(QStringLiteral("ASTRO DEFAULT")));

    // Invalid empty BCL must fail cleanly without throwing
    const BCLPreset emptyPreset = parseBCLPreset(QString());
    QVERIFY(!emptyPreset.valid);
    QVERIFY(!emptyPreset.errors.isEmpty());
}

void TestDevices::testBCR2000CoalescingD33EchoWindowAndD35DualGate()
{
    using namespace astro::devices::bcr2000;

    // Decision D35: dual-gated hardware display feedback (requires Write AND displayPermission)
    FeedbackPolicy policy;
    QCOMPARE(policy.hardwareOutput, HardwareOutputMode::Observe);
    QVERIFY(!policy.displayPermission);
    QVERIFY(!policy.canWriteHardwareDisplay());

    BCR2000FeedbackController ctrl(policy);
    QVERIFY(!ctrl.isHardwareDisplayAllowed());
    QCOMPARE(
        ctrl.enqueueFeedback(QStringLiteral("encoder.1.1"), 0, 81, 50, false),
        BCR2000FeedbackController::EnqueueResult::DeniedObserveOnly);

    // Observe + displayPermission=true is STILL denied
    ctrl.setDisplayPermission(true);
    QVERIFY(!ctrl.isHardwareDisplayAllowed());
    QCOMPARE(
        ctrl.enqueueFeedback(QStringLiteral("encoder.1.1"), 0, 81, 50, false),
        BCR2000FeedbackController::EnqueueResult::DeniedObserveOnly);

    // Write + displayPermission=false is STILL denied
    ctrl.setHardwareOutputMode(HardwareOutputMode::Write);
    ctrl.setDisplayPermission(false);
    QVERIFY(!ctrl.isHardwareDisplayAllowed());
    QCOMPARE(
        ctrl.enqueueFeedback(QStringLiteral("encoder.1.1"), 0, 81, 50, false),
        BCR2000FeedbackController::EnqueueResult::DeniedNoDisplayPermission);

    // ONLY Write && displayPermission allows queuing hardware display feedback
    ctrl.setDisplayPermission(true);
    QVERIFY(ctrl.isHardwareDisplayAllowed());

    // Coalescing: multiple updates to the same control collapse to latest value
    QCOMPARE(
        ctrl.enqueueFeedback(QStringLiteral("encoder.1.1"), 0, 81, 10, false),
        BCR2000FeedbackController::EnqueueResult::Queued);
    QCOMPARE(
        ctrl.enqueueFeedback(QStringLiteral("encoder.1.1"), 0, 81, 64, false),
        BCR2000FeedbackController::EnqueueResult::Queued);
    QCOMPARE(
        ctrl.enqueueFeedback(QStringLiteral("encoder.1.1"), 0, 81, 112, false),
        BCR2000FeedbackController::EnqueueResult::Queued);
    QCOMPARE(ctrl.pendingCount(), qsizetype{1});

    // Decision D33: enqueueing does NOT record echo evidence
    QVERIFY(!ctrl.isFeedbackEcho(0, 81, 112, 1000, false));

    // Draining does NOT record echo evidence either!
    const auto drained = ctrl.drain(1000);
    QCOMPARE(drained.size(), qsizetype{1});
    QCOMPARE(drained.first().value, uint8_t{112});
    QVERIFY(!ctrl.isFeedbackEcho(0, 81, 112, 1010, false));

    // Transport failure activates cooldown and STILL does NOT record echo evidence
    QVERIFY(ctrl.noteTransportFailure(1010));
    QVERIFY(!ctrl.isFeedbackEcho(0, 81, 112, 1020, false));

    // ONLY after transport accepts send (`recordAcceptedSend`) is echo recorded!
    ctrl.recordAcceptedSend(drained.first(), 1050);
    QVERIFY(ctrl.isFeedbackEcho(0, 81, 112, 1100, false));
    // Outside echoWindowMs (180 ms default), no longer treated as echo
    QVERIFY(!ctrl.isFeedbackEcho(0, 81, 112, 1300, false));
    // Buttons are NEVER suppressed as echoes (firmware 1.10)
    ctrl.recordAcceptedSend(0, 65, 127, 1050, true);
    QVERIFY(!ctrl.isFeedbackEcho(0, 65, 127, 1060, true));
}

void TestDevices::testBCR2000ProfilesValid()
{
    using namespace astro::devices::bcr2000;

    const auto profileNoDisplay = makeBCR2000ControlProfile(false);
    QVERIFY(profileNoDisplay.validate().isOk());
    QVERIFY(profileNoDisplay.capabilities.contains(QStringLiteral("hardware")));

    const auto profileDisplay = makeBCR2000ControlProfile(true);
    QVERIFY(profileDisplay.validate().isOk());
    QVERIFY(profileDisplay.capabilities.contains(QStringLiteral("feedback.value")));
    QVERIFY(profileDisplay.capabilities.contains(QStringLiteral("feedback.indicator")));

    const auto wsProfile = makeBCR2000WorkspaceProfile();
    QVERIFY(wsProfile.isValid());
    QCOMPARE(wsProfile.deviceId, QStringLiteral("bcr2000"));
}

void TestDevices::testXTouchOneNativeSession()
{
    using namespace astro::devices::xtouch_one;

    XTouchOneNativeSessionConfig simCfg;
    simCfg.isHardware = false;
    simCfg.mode = XTouchOneProtocolMode::MidiRel;
    simCfg.channel = 1;
    XTouchOneNativeSession sim(simCfg);

    bool quit = false;
    const auto status0 = sim.handleCommand(
        QJsonObject{{QStringLiteral("id"), QStringLiteral("1")}, {QStringLiteral("op"), QStringLiteral("status")}},
        0.0,
        {},
        quit);
    QVERIFY(!quit);
    QVERIFY(status0.value(QStringLiteral("ok")).toBool());
    const auto st0 = status0.value(QStringLiteral("result")).toObject();
    QCOMPARE(st0.value(QStringLiteral("source")).toString(), QStringLiteral("simulation"));
    QCOMPARE(st0.value(QStringLiteral("mode")).toString(), QStringLiteral("MidiRel"));
    QCOMPARE(st0.value(QStringLiteral("channel")).toInt(), 1);
    QCOMPARE(st0.value(QStringLiteral("generation")).toInt(), 1);
    QVERIFY(st0.value(QStringLiteral("connected")).toBool());
    QVERIFY(st0.value(QStringLiteral("displayWrite")).toBool());
    QVERIFY(st0.value(QStringLiteral("faderRecall")).toBool());
    QVERIFY(!st0.value(QStringLiteral("faderRecallReady")).toBool());
    QVERIFY(st0.value(QStringLiteral("faderTouched")).isNull());

    // LCD display sends 23-byte Behringer SysEx and deduplicates identical updates
    const auto lcd1 = sim.handleCommand(
        QJsonObject{
            {QStringLiteral("id"), QStringLiteral("2")},
            {QStringLiteral("op"), QStringLiteral("display")},
            {QStringLiteral("args"), QJsonArray{QStringLiteral("lcd"), QStringLiteral("MOCK"), QStringLiteral("LINK")}},
        },
        0.05,
        {},
        quit);
    QVERIFY(lcd1.value(QStringLiteral("ok")).toBool());
    QCOMPARE(
        lcd1.value(QStringLiteral("result")).toObject().value(QStringLiteral("state")).toString(),
        QStringLiteral("queued"));

    const auto lcdDup = sim.handleCommand(
        QJsonObject{
            {QStringLiteral("id"), QStringLiteral("3")},
            {QStringLiteral("op"), QStringLiteral("display")},
            {QStringLiteral("args"), QJsonArray{QStringLiteral("lcd"), QStringLiteral("MOCK"), QStringLiteral("LINK")}},
        },
        0.06,
        {},
        quit);
    QCOMPARE(
        lcdDup.value(QStringLiteral("result")).toObject().value(QStringLiteral("state")).toString(),
        QStringLiteral("alreadyAccepted"));

    // Confirm initial fader release -> enables recall without touch event
    const auto confirm = sim.handleCommand(
        QJsonObject{
            {QStringLiteral("id"), QStringLiteral("4")},
            {QStringLiteral("op"), QStringLiteral("confirm-fader-released")},
            {QStringLiteral("args"), QJsonArray{QStringLiteral("1")}},
        },
        0.1,
        {},
        quit);
    QVERIFY(confirm.value(QStringLiteral("ok")).toBool());

    const auto recallOk = sim.handleCommand(
        QJsonObject{
            {QStringLiteral("id"), QStringLiteral("5")},
            {QStringLiteral("op"), QStringLiteral("recall")},
            {QStringLiteral("args"), QJsonArray{QStringLiteral("64")}},
        },
        0.2,
        {},
        quit);
    QVERIFY(recallOk.value(QStringLiteral("ok")).toBool());
    QCOMPARE(
        recallOk.value(QStringLiteral("result")).toObject().value(QStringLiteral("state")).toString(),
        QStringLiteral("applied"));

    // Touching fader blocks recall and clears initial release confirmation
    const auto touchOn = sim.handleCommand(
        QJsonObject{
            {QStringLiteral("id"), QStringLiteral("6")},
            {QStringLiteral("op"), QStringLiteral("act")},
            {QStringLiteral("args"), QJsonArray{QStringLiteral("touch"), QStringLiteral("true")}},
        },
        0.35,
        {},
        quit);
    QVERIFY(touchOn.value(QStringLiteral("ok")).toBool());

    const auto recallBlocked = sim.handleCommand(
        QJsonObject{
            {QStringLiteral("id"), QStringLiteral("7")},
            {QStringLiteral("op"), QStringLiteral("recall")},
            {QStringLiteral("args"), QJsonArray{QStringLiteral("10")}},
        },
        0.5,
        {},
        quit);
    QCOMPARE(
        recallBlocked.value(QStringLiteral("result")).toObject().value(QStringLiteral("state")).toString(),
        QStringLiteral("suppressed"));

    // Hardware mode strictly rejects act and blocks CC 70 / Program Change as display payloads
    XTouchOneNativeSessionConfig hwCfg;
    hwCfg.isHardware = true;
    hwCfg.mode = XTouchOneProtocolMode::MidiRel;
    hwCfg.channel = 1;
    hwCfg.inputEndpointId = QStringLiteral("in-1");
    hwCfg.outputEndpointId = QStringLiteral("out-1");
    hwCfg.allowDisplayWrite = true;
    hwCfg.allowRecall = false;
    XTouchOneNativeSession hw(hwCfg);
    hw.attachHardware(0.0);

    QVERIFY(!hw.isDisplayPayload(bytes3(0xB0, 70, 64)));
    QVERIFY(!hw.isDisplayPayload(bytes2(0xC0, 1)));
    QVERIFY(hw.isDisplayPayload(bytes3(0x90, 7, 127)));

    const auto hwAct = hw.handleCommand(
        QJsonObject{
            {QStringLiteral("id"), QStringLiteral("1")},
            {QStringLiteral("op"), QStringLiteral("act")},
            {QStringLiteral("args"), QJsonArray{QStringLiteral("button"), QStringLiteral("7"), QStringLiteral("true")}},
        },
        0.1,
        {},
        quit);
    QVERIFY(!hwAct.value(QStringLiteral("ok")).toBool());
    QCOMPARE(
        hwAct.value(QStringLiteral("error")).toObject().value(QStringLiteral("code")).toString(),
        QStringLiteral("simulation_only"));
}

void TestDevices::testFaderPortNativeSession()
{
    using namespace astro::devices::faderport;

    FaderPortNativeSessionConfig simCfg;
    simCfg.isHardware = false;
    simCfg.mode = FaderPortProtocolMode::Native;
    simCfg.channel = 1;
    FaderPortNativeSession sim(simCfg);

    bool quit = false;
    const auto status0 = sim.handleCommand(
        QJsonObject{{QStringLiteral("id"), QStringLiteral("1")}, {QStringLiteral("op"), QStringLiteral("status")}},
        0.0,
        {},
        quit);
    QVERIFY(!quit);
    QVERIFY(status0.value(QStringLiteral("ok")).toBool());
    const auto st0 = status0.value(QStringLiteral("result")).toObject();
    QCOMPARE(st0.value(QStringLiteral("source")).toString(), QStringLiteral("simulation"));
    QCOMPARE(st0.value(QStringLiteral("mode")).toString(), QStringLiteral("Native"));
    QCOMPARE(st0.value(QStringLiteral("channel")).toInt(), 1);
    QCOMPARE(st0.value(QStringLiteral("faderMax")).toInt(), 16383);
    QVERIFY(st0.value(QStringLiteral("connected")).toBool());
    QVERIFY(st0.value(QStringLiteral("displayWrite")).toBool());
    QVERIFY(st0.value(QStringLiteral("faderRecall")).toBool());
    QVERIFY(!st0.value(QStringLiteral("faderRecallReady")).toBool());

    // RGB + state display coalesces cleanly on led.<note> and deduplicates identical updates
    const auto rgb1 = sim.handleCommand(
        QJsonObject{
            {QStringLiteral("id"), QStringLiteral("2")},
            {QStringLiteral("op"), QStringLiteral("display")},
            {QStringLiteral("args"),
             QJsonArray{QStringLiteral("rgb"), QStringLiteral("3"), QStringLiteral("0"), QStringLiteral("127"), QStringLiteral("64"), QStringLiteral("on")}},
        },
        0.05,
        {},
        quit);
    QVERIFY(rgb1.value(QStringLiteral("ok")).toBool());
    QCOMPARE(
        rgb1.value(QStringLiteral("result")).toObject().value(QStringLiteral("target")).toString(),
        QStringLiteral("led.3"));
    QCOMPARE(
        rgb1.value(QStringLiteral("result")).toObject().value(QStringLiteral("state")).toString(),
        QStringLiteral("queued"));

    const auto rgbDup = sim.handleCommand(
        QJsonObject{
            {QStringLiteral("id"), QStringLiteral("3")},
            {QStringLiteral("op"), QStringLiteral("display")},
            {QStringLiteral("args"),
             QJsonArray{QStringLiteral("rgb"), QStringLiteral("3"), QStringLiteral("0"), QStringLiteral("127"), QStringLiteral("64"), QStringLiteral("on")}},
        },
        0.06,
        {},
        quit);
    QCOMPARE(
        rgbDup.value(QStringLiteral("result")).toObject().value(QStringLiteral("state")).toString(),
        QStringLiteral("alreadyAccepted"));

    // Confirm release enables 14-bit recall; touching fader blocks recall
    const auto confirm = sim.handleCommand(
        QJsonObject{
            {QStringLiteral("id"), QStringLiteral("4")},
            {QStringLiteral("op"), QStringLiteral("confirm-fader-released")},
            {QStringLiteral("args"), QJsonArray{QStringLiteral("1")}},
        },
        0.1,
        {},
        quit);
    QVERIFY(confirm.value(QStringLiteral("ok")).toBool());

    const auto recallOk = sim.handleCommand(
        QJsonObject{
            {QStringLiteral("id"), QStringLiteral("5")},
            {QStringLiteral("op"), QStringLiteral("recall")},
            {QStringLiteral("args"), QJsonArray{QStringLiteral("8192")}},
        },
        0.2,
        {},
        quit);
    QVERIFY(recallOk.value(QStringLiteral("ok")).toBool());
    QCOMPARE(
        recallOk.value(QStringLiteral("result")).toObject().value(QStringLiteral("state")).toString(),
        QStringLiteral("applied"));

    const auto touchOn = sim.handleCommand(
        QJsonObject{
            {QStringLiteral("id"), QStringLiteral("6")},
            {QStringLiteral("op"), QStringLiteral("act")},
            {QStringLiteral("args"), QJsonArray{QStringLiteral("fader-touch"), QStringLiteral("true")}},
        },
        0.35,
        {},
        quit);
    QVERIFY(touchOn.value(QStringLiteral("ok")).toBool());

    const auto recallBlocked = sim.handleCommand(
        QJsonObject{
            {QStringLiteral("id"), QStringLiteral("7")},
            {QStringLiteral("op"), QStringLiteral("recall")},
            {QStringLiteral("args"), QJsonArray{QStringLiteral("1024")}},
        },
        0.5,
        {},
        quit);
    QCOMPARE(
        recallBlocked.value(QStringLiteral("result")).toObject().value(QStringLiteral("state")).toString(),
        QStringLiteral("suppressed"));

    // Hardware mode strictly rejects act and blocks motor Pitch Bend as display payload
    FaderPortNativeSessionConfig hwCfg;
    hwCfg.isHardware = true;
    hwCfg.mode = FaderPortProtocolMode::Native;
    hwCfg.channel = 1;
    hwCfg.inputEndpointId = QStringLiteral("in-fp");
    hwCfg.outputEndpointId = QStringLiteral("out-fp");
    hwCfg.allowDisplayWrite = true;
    hwCfg.allowRecall = false;
    FaderPortNativeSession hw(hwCfg);
    hw.attachHardware(0.0);

    QVERIFY(!hw.isDisplayPayload(bytes3(0xE0, 0x00, 0x40)));
    QVERIFY(!hw.isDisplayPayload(bytes3(0x90, 0x20, 0x7F))); // EncoderPush has no LED
    QVERIFY(hw.isDisplayPayload(bytes3(0x90, 0x5E, 0x7F)));  // Play LED on
    QVERIFY(hw.isDisplayPayload(bytes3(0x91, 0x03, 0x7F)));  // Bypass RGB red channel
    QVERIFY(!hw.isDisplayPayload(bytes3(0x91, 0x5E, 0x7F))); // Play is monochrome, not RGB

    const auto hwAct = hw.handleCommand(
        QJsonObject{
            {QStringLiteral("id"), QStringLiteral("1")},
            {QStringLiteral("op"), QStringLiteral("act")},
            {QStringLiteral("args"), QJsonArray{QStringLiteral("button"), QStringLiteral("94"), QStringLiteral("true")}},
        },
        0.1,
        {},
        quit);
    QVERIFY(!hwAct.value(QStringLiteral("ok")).toBool());
    QCOMPARE(
        hwAct.value(QStringLiteral("error")).toObject().value(QStringLiteral("code")).toString(),
        QStringLiteral("simulation_only"));
}

void TestDevices::testCommand8ProtocolDecodeEncode()
{
    using namespace astro::devices::command8;

    const auto& catalog = buttonCatalog();
    QCOMPARE(static_cast<int>(catalog.size()), 81);

    // Heartbeat (`90 00 7F`) round-trip and non-collision with Select buttons
    const QByteArray hb = encodeHeartbeat();
    QCOMPARE(hb, bytes3(0x90, 0x00, 0x7F));
    QVERIFY(isHeartbeatMessage(hb));
    QVERIFY(!isMotorMessage(hb));
    QVERIFY(isSafeDisplayMessage(hb));
    const auto decHb = decodeMIDI(hb);
    QVERIFY(decHb.has_value());
    QCOMPARE(decHb->kind, Command8DecodedEvent::Kind::Heartbeat);

    const QStringList unlitButtons{
        QStringLiteral("nav.left"), QStringLiteral("nav.right"), QStringLiteral("nav.up"),
        QStringLiteral("nav.down"), QStringLiteral("transport.rtz"), QStringLiteral("transport.rew"),
        QStringLiteral("transport.fwd"), QStringLiteral("transport.stop"), QStringLiteral("transport.play"),
        QStringLiteral("transport.rec"),
    };

    // Every physical button round-trips cleanly (press & release)
    for (const auto& info : catalog)
    {
        const bool hasLed = !unlitButtons.contains(info.id);
        QCOMPARE(info.hasLed, hasLed);
        QCOMPARE(encodeButtonLed(info.id, true).size(), hasLed ? 3 : 0);
        QCOMPARE(encodeButtonLed(info.id, false).size(), hasLed ? 3 : 0);

        const QByteArray pressMsg = encodeButtonInput(info.id, true);
        QCOMPARE(pressMsg.size(), 3);
        QVERIFY(!isHeartbeatMessage(pressMsg));
        const auto decPress = decodeMIDI(pressMsg);
        QVERIFY(decPress.has_value());
        QCOMPARE(decPress->kind, Command8DecodedEvent::Kind::Button);
        QCOMPARE(decPress->controlId, info.id);
        QVERIFY(decPress->pressed);

        const QByteArray relMsg = encodeButtonInput(info.id, false);
        const auto decRel = decodeMIDI(relMsg);
        QVERIFY(decRel.has_value());
        QCOMPARE(decRel->kind, Command8DecodedEvent::Kind::Button);
        QCOMPARE(decRel->controlId, info.id);
        QVERIFY(!decRel->pressed);
    }

    // Specific hardware-confirmed wire vector: transport REC = `90 0B 4E` / `90 0B 0E`
    QCOMPARE(encodeButtonInput(QStringLiteral("transport.rec"), true), bytes3(0x90, 0x0B, 0x4E));
    QCOMPARE(encodeButtonInput(QStringLiteral("transport.rec"), false), bytes3(0x90, 0x0B, 0x0E));

    // 8 motorized faders: 10-bit CC 0..63 round-trip across extremes & midpoints
    for (int strip = 0; strip < kStripCount; ++strip)
    {
        for (uint16_t raw : {uint16_t{0}, uint16_t{7}, uint16_t{512}, uint16_t{777}, kFaderMax10Bit})
        {
            const QByteArray msg = encodeMotorFaderRaw(strip, raw);
            QCOMPARE(msg.size(), 3);
            QVERIFY(isMotorMessage(msg));
            QVERIFY(!isSafeDisplayMessage(msg));
            const auto dec = decodeMIDI(msg);
            QVERIFY(dec.has_value());
            QCOMPARE(dec->kind, Command8DecodedEvent::Kind::FaderMove);
            QCOMPARE(dec->stripIndex, strip);
            QCOMPARE(dec->raw10Bit, raw);
        }

        // Touch (`90 05 40..47` / `90 05 00..07`)
        const QByteArray touchOn = encodeFaderTouch(strip, true);
        QCOMPARE(touchOn, bytes3(0x90, 0x05, static_cast<uint8_t>(0x40 | strip)));
        const auto decTouch = decodeMIDI(touchOn);
        QVERIFY(decTouch.has_value());
        QCOMPARE(decTouch->kind, Command8DecodedEvent::Kind::FaderTouch);
        QCOMPARE(decTouch->stripIndex, strip);
        QVERIFY(decTouch->pressed);

        // Relative encoders (`B0 40..47 41/3F`)
        const QByteArray cw = encodeEncoderDelta(strip, 1);
        QCOMPARE(cw, bytes3(0xB0, static_cast<uint8_t>(0x40 + strip), 0x41));
        const auto decCw = decodeMIDI(cw);
        QVERIFY(decCw.has_value());
        QCOMPARE(decCw->kind, Command8DecodedEvent::Kind::EncoderTurn);
        QCOMPARE(decCw->stripIndex, strip);
        QCOMPARE(decCw->relativeDelta, 1);

        const QByteArray ccw = encodeEncoderDelta(strip, -1);
        QCOMPARE(ccw, bytes3(0xB0, static_cast<uint8_t>(0x40 + strip), 0x3F));
        const auto decCcw = decodeMIDI(ccw);
        QVERIFY(decCcw.has_value());
        QCOMPARE(decCcw->relativeDelta, -1);
    }

    // 11-LED encoder ring SysEx (`F0 13 01 00 aa ll F7`): center LED = bit 5 (0x20)
    const QByteArray ringCenter = encodeEncoderRingMask(0, kEncoderRingCenterBit);
    QCOMPARE(ringCenter.size(), 7);
    QCOMPARE(static_cast<uint8_t>(ringCenter[0]), uint8_t{0xF0});
    QCOMPARE(static_cast<uint8_t>(ringCenter[1]), uint8_t{0x13});
    QCOMPARE(static_cast<uint8_t>(ringCenter[2]), uint8_t{0x01});
    QCOMPARE(static_cast<uint8_t>(ringCenter[3]), uint8_t{0x00});
    QCOMPARE(static_cast<uint8_t>(ringCenter[4]), uint8_t{0x00});
    QCOMPARE(static_cast<uint8_t>(ringCenter[5]), uint8_t{0x20});
    QCOMPARE(static_cast<uint8_t>(ringCenter[6]), uint8_t{0xF7});
    QVERIFY(isSafeDisplayMessage(ringCenter));

    // LCD 2x8x7 SysEx (`F0 13 01 40 cell 7F 00 c1..c7 F7`)
    const QByteArray lcdTop0 = encodeLcdCell(0, 0, QStringLiteral("AstroC8"));
    QCOMPARE(lcdTop0.size(), 15);
    QCOMPARE(static_cast<uint8_t>(lcdTop0[4]), uint8_t{0x00});
    QCOMPARE(lcdTop0.mid(7, 7), QByteArray("AstroC8"));
    QVERIFY(isSafeDisplayMessage(lcdTop0));

    const QByteArray lcdBot7 = encodeLcdCell(1, 7, QStringLiteral("MIX"));
    QCOMPARE(lcdBot7.size(), 15);
    QCOMPARE(static_cast<uint8_t>(lcdBot7[4]), uint8_t{0x17});
    QCOMPARE(lcdBot7.mid(7, 7), QByteArray("MIX    "));

    // Endpoint matching: matches Port 1, excludes rear DIN Port 2 / Port 3 and foreign devices
    const auto rule = matchRule();
    astro::midi::MIDIEndpointInfo port1;
    port1.id = QStringLiteral("c8-p1");
    port1.name = QStringLiteral("Command8 Port 1");
    port1.manufacturer = QStringLiteral("Digidesign Inc");
    port1.model = QStringLiteral("Command8");
    port1.isHardware = true;
    port1.isVirtual = false;
    QVERIFY(astro::midi::DeviceMatcher::matches(port1, rule));

    astro::midi::MIDIEndpointInfo port2 = port1;
    port2.name = QStringLiteral("Command8 Port 2");
    QVERIFY(!astro::midi::DeviceMatcher::matches(port2, rule));

    astro::midi::MIDIEndpointInfo port3 = port1;
    port3.name = QStringLiteral("Command8 Port 3");
    QVERIFY(!astro::midi::DeviceMatcher::matches(port3, rule));
}

void TestDevices::testCommand8MotorGateSafetyAndRemoteRefusal()
{
    using namespace astro::devices::command8;

    Command8Simulator sim;
    QVERIFY(sim.state().listenOnly);
    QVERIFY(!sim.state().motorRecallEnabled);

    // 1. Default recall disabled blocks motor output
    const auto blockedDisabled = sim.requestLocalRecall(0, 0.5, 100);
    QCOMPARE(blockedDisabled.decision, MotorGateDecision::BlockedDisabled);
    QVERIFY(!blockedDisabled.allowed());

    // 2. Enable recall, touch fader 0 -> blocked on fader 0, allowed on fader 1
    sim.setMotorRecallEnabled(true);
    (void)sim.touchFader(0, true, 200);
    const auto blockedTouched = sim.requestLocalRecall(0, 0.75, 250);
    QCOMPARE(blockedTouched.decision, MotorGateDecision::BlockedTouched);
    QVERIFY(!blockedTouched.allowed());

    const auto allowedOtherStrip = sim.requestLocalRecall(1, 0.75, 250);
    QCOMPARE(allowedOtherStrip.decision, MotorGateDecision::Allowed);
    QVERIFY(allowedOtherStrip.allowed());
    QVERIFY(isMotorMessage(allowedOtherStrip.midiBytes));

    // 3. Release touch -> local recall succeeds, rate limit blocks immediate duplicate
    (void)sim.touchFader(0, false, 300);
    const auto allowed0 = sim.requestLocalRecall(0, 0.75, 400);
    QVERIFY(allowed0.allowed());

    const auto rateLimited = sim.requestLocalRecall(0, 0.25, 420);
    QCOMPARE(rateLimited.decision, MotorGateDecision::SuppressedRateLimit);

    // 4. Deadband suppresses tiny move after rate limit expires
    const auto deadband = sim.requestLocalRecall(0, 0.752, 600);
    QCOMPARE(deadband.decision, MotorGateDecision::SuppressedDeadband);

    // 5. INV-03 / D35: remote motor commands & raw motor CC 0..63 are UNCONDITIONALLY refused
    const auto remoteMotor = sim.applyFeedback(
        Command8FeedbackCommand::makeMotorFader(0, 0.25),
        /*isRemote=*/true,
        1000);
    QCOMPARE(remoteMotor.decision, MotorGateDecision::BlockedRemoteForbidden);
    QVERIFY(!remoteMotor.allowed());

    const auto remoteRawMotor = sim.applyFeedback(
        Command8FeedbackCommand::makeRawMidi(encodeMotorFaderRaw(3, 512)),
        /*isRemote=*/true,
        1100);
    QCOMPARE(remoteRawMotor.decision, MotorGateDecision::BlockedRemoteForbidden);
    QVERIFY(!remoteRawMotor.allowed());

    // Remote safe display feedback (LED, LCD, Ring, Meter) IS allowed
    const auto remoteLcd = sim.applyFeedback(
        Command8FeedbackCommand::makeLcdCell(0, 2, QStringLiteral("VOX")),
        /*isRemote=*/true,
        1200);
    QVERIFY(remoteLcd.allowed());
    QCOMPARE(sim.state().lcdTopCells[2], QStringLiteral("VOX    "));
}

void TestDevices::testCommand8ProfilesValid()
{
    using namespace astro::devices::command8;

    const auto simProfile = makeCommand8ControlProfile(/*hardwareOrigin=*/false);
    QCOMPARE(simProfile.version, QStringLiteral("1.3"));
    QVERIFY(simProfile.capabilities.contains(QStringLiteral("simulation")));
    QVERIFY(simProfile.validate().isOk());

    const auto hwProfile = makeCommand8ControlProfile(/*hardwareOrigin=*/true);
    QCOMPARE(hwProfile.version, QStringLiteral("1.4"));
    QVERIFY(hwProfile.capabilities.contains(QStringLiteral("hardware")));
    QVERIFY(hwProfile.validate().isOk());
    for (const auto& ctrl : hwProfile.controls)
    {
        QCOMPARE(ctrl.acceptsInput.value_or(true), false);
    }

    const auto wsProfile = makeCommand8WorkspaceProfile();
    QVERIFY(wsProfile.isValid());
    QCOMPARE(wsProfile.deviceId, QStringLiteral("command8"));
    QVERIFY(wsProfile.defaultBindings.size() >= 19);
}

void TestDevices::testCommand8NativeSession()
{
    using namespace astro::devices::command8;

    Command8NativeSessionConfig simCfg;
    simCfg.isHardware = false;
    simCfg.allowDisplayWrite = true;
    simCfg.allowRecall = true;
    Command8NativeSession sim(simCfg);

    bool quit = false;
    const auto st = sim.handleCommand(
        QJsonObject{{QStringLiteral("id"), QStringLiteral("1")}, {QStringLiteral("op"), QStringLiteral("status")}},
        0.0,
        {},
        quit);
    QVERIFY(st.value(QStringLiteral("ok")).toBool());
    QCOMPARE(st.value(QStringLiteral("result")).toObject().value(QStringLiteral("device")).toString(),
             QStringLiteral("command8"));

    // Display LCD, ring, meter, LED
    const auto lcd = sim.handleCommand(
        QJsonObject{
            {QStringLiteral("id"), QStringLiteral("2")},
            {QStringLiteral("op"), QStringLiteral("display")},
            {QStringLiteral("args"), QJsonArray{QStringLiteral("lcd"), QStringLiteral("top"), QStringLiteral("1"), QStringLiteral("DRUMS")}},
        },
        0.1,
        {},
        quit);
    QVERIFY(lcd.value(QStringLiteral("ok")).toBool());

    // Simulate fader touch -> release -> recall
    const auto actTouch = sim.handleCommand(
        QJsonObject{
            {QStringLiteral("id"), QStringLiteral("3")},
            {QStringLiteral("op"), QStringLiteral("act")},
            {QStringLiteral("args"), QJsonArray{QStringLiteral("touch"), QStringLiteral("1"), QStringLiteral("on")}},
        },
        0.2,
        {},
        quit);
    QVERIFY(actTouch.value(QStringLiteral("ok")).toBool());

    const auto blockedRecall = sim.handleCommand(
        QJsonObject{
            {QStringLiteral("id"), QStringLiteral("4")},
            {QStringLiteral("op"), QStringLiteral("recall")},
            {QStringLiteral("args"), QJsonArray{QStringLiteral("1"), QStringLiteral("512")}},
        },
        0.3,
        {},
        quit);
    QVERIFY(!blockedRecall.value(QStringLiteral("ok")).toBool());

    const auto actRel = sim.handleCommand(
        QJsonObject{
            {QStringLiteral("id"), QStringLiteral("5")},
            {QStringLiteral("op"), QStringLiteral("act")},
            {QStringLiteral("args"), QJsonArray{QStringLiteral("touch"), QStringLiteral("1"), QStringLiteral("off")}},
        },
        0.35,
        {},
        quit);
    QVERIFY(actRel.value(QStringLiteral("ok")).toBool());

    const auto okRecall = sim.handleCommand(
        QJsonObject{
            {QStringLiteral("id"), QStringLiteral("6")},
            {QStringLiteral("op"), QStringLiteral("recall")},
            {QStringLiteral("args"), QJsonArray{QStringLiteral("1"), QStringLiteral("512")}},
        },
        0.5,
        {},
        quit);
    QVERIFY(okRecall.value(QStringLiteral("ok")).toBool());

    // Hardware mode strictly forbids `act` and blocks motor CC 0..63 as display payload
    Command8NativeSessionConfig hwCfg;
    hwCfg.isHardware = true;
    hwCfg.inputEndpointId = QStringLiteral("c8-in");
    hwCfg.outputEndpointId = QStringLiteral("c8-out");
    hwCfg.allowDisplayWrite = true;
    hwCfg.allowRecall = false;
    Command8NativeSession hw(hwCfg);
    hw.attachHardware(0.0);

    QVERIFY(!hw.isDisplayPayload(encodeMotorFaderRaw(0, 512)));
    QVERIFY(hw.isDisplayPayload(encodeHeartbeat()));
    QVERIFY(hw.isDisplayPayload(encodeLcdCell(0, 0, QStringLiteral("CH 1"))));
    QVERIFY(hw.isDisplayPayload(encodeEncoderRingMask(0, kEncoderRingCenterBit)));

    const auto hwAct = hw.handleCommand(
        QJsonObject{
            {QStringLiteral("id"), QStringLiteral("1")},
            {QStringLiteral("op"), QStringLiteral("act")},
            {QStringLiteral("args"), QJsonArray{QStringLiteral("button"), QStringLiteral("transport.play"), QStringLiteral("down")}},
        },
        0.1,
        {},
        quit);
    QVERIFY(!hwAct.value(QStringLiteral("ok")).toBool());
    QCOMPARE(
        hwAct.value(QStringLiteral("error")).toObject().value(QStringLiteral("code")).toString(),
        QStringLiteral("simulation_only"));
}

void TestDevices::testCommand8InputIdentity()
{
    using namespace astro::devices::command8;
    using namespace astro::midi;
    class Receiver final : public IMIDITransport
    {
    public:
        MIDIEndpointInfo ep;
        MIDIMessage frame;
        ReceiveCallback callback;
        bool attached = false;
        bool outputAttempted = false;
        bool overflow = false;
        bool swap = false;
        mutable int lists = 0;
        std::vector<MIDIEndpointInfo> listEndpoints() const override
        {
            auto current = ep;
            if (++lists > 2 && swap)
                current.transportInstance = QStringLiteral("replacement");
            return {current};
        }
        bool openInput(const QString& id, QString*) override
        {
            attached = id == ep.id;
            frame.receivedAt = std::chrono::steady_clock::now();
            for (int i = 0; i < (overflow ? 1025 : 1); ++i)
                callback(frame);
            return attached;
        }
        bool openOutput(const QString&, QString*) override
        {
            outputAttempted = true;
            return false;
        }
        bool send(const QByteArray&, QString*) override
        {
            outputAttempted = true;
            return false;
        }
        void closeAll() override
        {
            attached = false;
        }
        void setReceiveCallback(ReceiveCallback cb) override
        {
            callback = std::move(cb);
        }
        bool isInputOpen() const override
        {
            return attached;
        }
        bool isOutputOpen() const override
        {
            return false;
        }
        QString openedInputId() const override
        {
            return attached ? ep.id : QString{};
        }
        QString openedOutputId() const override
        {
            return {};
        }
    };

    for (int test = 0; test < 6; ++test)
    {
        Receiver receiver;
        auto& ep = receiver.ep;
        ep.id = QStringLiteral("port-1");
        ep.deviceId = QStringLiteral("reusable-display-id");
        ep.physicalDeviceId = QStringLiteral("usb-identity");
        ep.transportInstance = QStringLiteral("attachment");
        ep.name = QStringLiteral("Command8 Port 1");
        ep.isHardware = true;
        ep.usbVendorId = 0x0dba;
        ep.usbProductId = 0x8000;
        ep.portIndex = test == 1 ? 2 : 1;
        receiver.frame.data = encodeButtonInput(QStringLiteral("transport.stop"), true);
        receiver.frame.endpointId = test == 2 ? QStringLiteral("foreign") : ep.id;
        receiver.frame.isHardwareOrigin = test != 3;
        receiver.overflow = test == 4;
        receiver.swap = test == 5;
        Command8NativeSessionConfig cfg;
        cfg.isHardware = true;
        cfg.inputEndpointId = ep.id;
        auto file = []()
        {
            std::FILE* stream = nullptr;
#ifdef _MSC_VER
            if (tmpfile_s(&stream))
                return static_cast<std::FILE*>(nullptr);
#else
            stream = std::tmpfile();
#endif
            return stream;
        };
        const auto input = std::unique_ptr<std::FILE, decltype(&std::fclose)>(file(), &std::fclose);
        const auto output =
            std::unique_ptr<std::FILE, decltype(&std::fclose)>(file(), &std::fclose);
        QVERIFY(input && output);
        std::fputs("{\"op\":\"status\"}\n{\"op\":\"events\"}\n", input.get());
        std::rewind(input.get());
        QCOMPARE(Command8NativeSession::runInteractive(cfg, &receiver, input.get(), output.get()),
                 0);
        QVERIFY(!receiver.outputAttempted);
        QVERIFY(!receiver.attached);
        std::rewind(output.get());
        char line[8192];
        QVERIFY(std::fgets(line, sizeof line, output.get()));
        const auto status = QJsonDocument::fromJson(line).object().value("result").toObject();
        QVERIFY(std::fgets(line, sizeof line, output.get()));
        const auto events = QJsonDocument::fromJson(line).object().value("result").toObject();
        if (test >= 2)
        {
            QVERIFY(!status["connected"].toBool());
            QVERIFY(!status.contains("inputEndpoint"));
            QVERIFY(status["generation"].toInt() > 1);
            continue;
        }
        const auto identity = status["inputEndpoint"].toObject();
        QCOMPARE(identity["physicalPortVerified"].toBool(), test == 0);
        QCOMPARE(identity["deviceId"].toString(), ep.physicalDeviceId);
        const auto key = events["events"].toArray().last().toObject();
        QCOMPARE(key["endpointId"].toString(), ep.id);
        QVERIFY(key["isHardwareOrigin"].toBool());
        QCOMPARE(key["controlId"].toString(), QStringLiteral("transport.stop"));
        QVERIFY(key["pressed"].toBool());
        QVERIFY(key["receivedAtSec"].toDouble() <= events["serverTimeSec"].toDouble());
    }
}

void TestDevices::testMiraboxM18CatalogAndInputDecode()
{
    using namespace astro::devices::mirabox_m18;

    QCOMPARE(static_cast<int>(keyCatalog().size()), kKeyCount);
    QCOMPARE(keyCatalog().front().id, QStringLiteral("lcd.1"));
    QCOMPARE(keyCatalog().back().id, QStringLiteral("button.3"));
    QVERIFY(modelFor(0x6603, 0x1012).has_value());
    QVERIFY(!modelFor(0x6603, 0x9999).has_value());

    // Firmware report: "ACK\0\0OK\0\0" + code + state
    QByteArray report(kInputReportSize, '\0');
    report.replace(0, 3, "ACK");
    report[9] = static_cast<char>(0x07);
    report[10] = static_cast<char>(0x01);
    auto ev = decodeInputReport(report);
    QVERIFY(ev.has_value());
    QCOMPARE(ev->keyIndex, 6);
    QCOMPARE(ev->controlId, QStringLiteral("lcd.7"));
    QVERIFY(ev->pressed);

    report[9] = static_cast<char>(kBottomRightCode);
    report[10] = static_cast<char>(0x00);
    ev = decodeInputReport(report);
    QVERIFY(ev.has_value());
    QCOMPARE(ev->controlId, QStringLiteral("button.3"));
    QVERIFY(!ev->pressed);

    // Command acks (code 0), unknown codes and non-ACK reports are ignored.
    report[9] = 0;
    QVERIFY(!decodeInputReport(report).has_value());
    report[9] = static_cast<char>(0x40);
    QVERIFY(!decodeInputReport(report).has_value());
    QVERIFY(!decodeInputReport(QByteArray("NAK\0\0\0\0\0\0\x01\x01", 11)).has_value());

    // Simulated report round-trips and is recorded as Simulation input.
    MiraboxM18Simulator sim;
    sim.setConnected(true);
    const QByteArray tx = sim.pressKey(15, true, 42);
    QCOMPARE(tx.size(), kInputReportSize);
    QCOMPARE(decodeInputReport(tx)->controlId, QStringLiteral("button.1"));
    QVERIFY(sim.state().pressed[15]);
    QCOMPARE(sim.recentInputEvents().back().source, astro::kit::DeviceSource::Simulation);

    // Hardware report is recorded as Hardware / PhysicalUsb and toggles LCD key visual state on DOWN.
    QVERIFY(!sim.state().toggled[0]);
    report[9] = static_cast<char>(0x01);
    report[10] = static_cast<char>(0x01);
    QVERIFY(sim.applyInputReport(report, 50, /*fromHardware=*/true).has_value());
    QCOMPARE(sim.recentInputEvents().back().source, astro::kit::DeviceSource::Hardware);
    QCOMPARE(sim.recentInputEvents().back().provenance.transportOrigin,
             astro::kit::EndpointTransportOrigin::PhysicalUsb);
    QCOMPARE(sim.state().inputReportCount, quint64(1));
    QVERIFY(sim.state().toggled[0]);

    // Release preserves toggled state; next press flips it back OFF.
    report[10] = static_cast<char>(0x00);
    QVERIFY(sim.applyInputReport(report, 60, /*fromHardware=*/true).has_value());
    QVERIFY(sim.state().toggled[0]);
    report[10] = static_cast<char>(0x01);
    QVERIFY(sim.applyInputReport(report, 70, /*fromHardware=*/true).has_value());
    QVERIFY(!sim.state().toggled[0]);

    // Optional OFF/ON label pairs split cleanly on '/'.
    const MiraboxKeyFace pairFace{QStringLiteral("静音/已静音"), QStringLiteral("#1E293B"), QStringLiteral("#FFFFFF")};
    QCOMPARE(faceDisplayText(pairFace, false), QStringLiteral("静音"));
    QCOMPARE(faceDisplayText(pairFace, true), QStringLiteral("已静音"));
    const MiraboxKeyFace singleFace{QStringLiteral("K1"), QStringLiteral("#1E293B"), QStringLiteral("#FFFFFF")};
    QCOMPARE(faceDisplayText(singleFace, false), QStringLiteral("K1"));
    QCOMPARE(faceDisplayText(singleFace, true), QStringLiteral("K1"));
}

void TestDevices::testMiraboxM18OutputEncoding()
{
    using namespace astro::devices::mirabox_m18;

    const QByteArray lig = encodeBrightness(150);
    QCOMPARE(lig.size(), kOutputReportSize);
    QVERIFY(lig.startsWith(QByteArray("CRT\0\0LIG\0\0", 10)));
    QCOMPARE(static_cast<uint8_t>(lig.at(10)), uint8_t(100));

    QVERIFY(encodeKeepAlive().startsWith(QByteArray("CRT\0\0CONNECT", 12)));
    QVERIFY(encodeCommit().startsWith(QByteArray("CRT\0\0STP", 8)));
    QCOMPARE(static_cast<uint8_t>(encodeClearAll().at(11)), uint8_t(0xFF));

    // Image slots flip rows: top-left key 0 -> slot 11, bottom-right key 14 -> slot 5.
    QCOMPARE(*imageSlotForKey(0), uint8_t(11));
    QCOMPARE(*imageSlotForKey(14), uint8_t(5));
    QCOMPARE(*imageSlotForKey(7), uint8_t(8));
    QVERIFY(!imageSlotForKey(15).has_value());
    QCOMPARE(static_cast<uint8_t>(encodeClearKey(0).at(11)), uint8_t(11));

    const QByteArray jpeg(2500, '\x5A');
    const auto reports = encodeKeyImage(0, jpeg);
    QCOMPARE(static_cast<int>(reports.size()), 1 + 3); // header + ceil(2500/1024)
    QVERIFY(reports.front().startsWith(QByteArray("CRT\0\0BAT\0\0", 10)));
    QCOMPARE(static_cast<uint8_t>(reports.front().at(10)), uint8_t(2500 >> 8));
    QCOMPARE(static_cast<uint8_t>(reports.front().at(11)), uint8_t(2500 & 0xFF));
    QCOMPARE(static_cast<uint8_t>(reports.front().at(12)), uint8_t(11));
    for (const auto& r : reports)
    {
        QCOMPARE(r.size(), kOutputReportSize);
    }
    QCOMPARE(reports[3].at(2500 - 2048 - 1), '\x5A');
    QCOMPARE(reports[3].at(2500 - 2048), '\0');
    QVERIFY(encodeKeyImage(15, jpeg).empty());
    QVERIFY(encodeKeyImage(0, {}).empty());

    std::array<MiraboxRgb, kLedCount> leds{};
    leds[0] = {1, 2, 3};
    leds[23] = {7, 8, 9};
    const QByteArray setlb = encodeLedColors(leds);
    QVERIFY(setlb.startsWith(QByteArray("CRT\0\0SETLB", 10)));
    QCOMPARE(static_cast<uint8_t>(setlb.at(10)), uint8_t(1));
    QCOMPARE(static_cast<uint8_t>(setlb.at(12)), uint8_t(3));
    QCOMPARE(static_cast<uint8_t>(setlb.at(10 + 23 * 3 + 2)), uint8_t(9));

    QCOMPARE(parseHexColor(QStringLiteral("#3b82f6")).value(), (MiraboxRgb{0x3B, 0x82, 0xF6}));
    QCOMPARE(toHexColor({0x3B, 0x82, 0xF6}), QStringLiteral("#3B82F6"));
    QVERIFY(!parseHexColor(QStringLiteral("blue")).has_value());
}

void TestDevices::testMiraboxM18ListenOnlyBlocksAllOutput()
{
    using namespace astro::devices::mirabox_m18;

    MiraboxM18Simulator sim;
    sim.setConnected(true);
    QVERIFY(sim.state().listenOnly); // safe default

    const QByteArray jpeg(800, '\x11');
    std::array<QByteArray, kLcdKeyCount> jpegs;
    jpegs.fill(jpeg);
    const MiraboxKeyFace face{QStringLiteral("GO"), QStringLiteral("#15803D"), QStringLiteral("#FFFFFF")};

    const std::vector<MiraboxOutputResult> blocked = {
        sim.initialize(0),        sim.keepAlive(0),        sim.setBrightness(10),
        sim.setAllLeds({9, 9, 9}), sim.setKeyFace(0, face, jpeg), sim.clearKey(1),
        sim.pushAllFaces(jpegs),
    };
    for (const auto& res : blocked)
    {
        QVERIFY(!res.accepted);
        QVERIFY(res.reports.empty());
        QCOMPARE(res.reason, QStringLiteral("listen-only"));
    }
    QCOMPARE(sim.state().brightness, kDefaultBrightness);
    QVERIFY(sim.state().faces[0].text != QStringLiteral("GO"));

    // Local draft update works without emitting any HID output even while listen-only.
    sim.setKeyFaceDraft(0, face);
    QCOMPARE(sim.state().faces[0].text, QStringLiteral("GO"));
    QCOMPARE(sim.state().faces[0].backgroundHex, QStringLiteral("#15803D"));
    QVERIFY(!sim.pushAllFaces(jpegs).accepted);

    sim.setListenOnly(false);
    const auto init = sim.initialize(5);
    QVERIFY(init.accepted);
    QCOMPARE(static_cast<int>(init.reports.size()), 5);
    QVERIFY(init.reports.front().startsWith(QByteArray("CRT\0\0DIS", 8)));
    QVERIFY(sim.state().initialized);

    const auto faceRes = sim.setKeyFace(0, face, jpeg);
    QVERIFY(faceRes.accepted);
    QCOMPARE(static_cast<int>(faceRes.reports.size()), 3); // BAT + 1 chunk + STP
    QCOMPARE(sim.state().faces[0].text, QStringLiteral("GO"));
    QVERIFY(!sim.setKeyFace(15, face, jpeg).accepted); // bottom buttons have no display

    const auto all = sim.pushAllFaces(jpegs);
    QVERIFY(all.accepted);
    QCOMPARE(static_cast<int>(all.reports.size()), kLcdKeyCount * 2 + 1);

    sim.setConnected(false);
    QCOMPARE(sim.setBrightness(30).reason, QStringLiteral("not connected"));
    QVERIFY(!sim.state().initialized);

    // Non-macOS builds must report a clear unsupported error rather than silently succeed.
    auto transport = createPlatformMiraboxHidTransport();
    QVERIFY(transport != nullptr);
#if !defined(__APPLE__)
    QVERIFY(!transport->isSupported());
    QString err;
    QVERIFY(!transport->open(QString(), &err));
    QVERIFY(!err.isEmpty());
#endif
    QVERIFY(!transport->isOpen());
}

void TestDevices::testMiraboxM18ProfilesValid()
{
    using namespace astro::devices::mirabox_m18;

    const auto sim = makeMiraboxM18ControlProfile(false);
    QCOMPARE(sim.version, QStringLiteral("1.3"));
    QVERIFY(sim.capabilities.contains(QStringLiteral("simulation")));
    QVERIFY(sim.validate().isOk());

    const auto hw = makeMiraboxM18ControlProfile(true);
    QCOMPARE(hw.version, QStringLiteral("1.4"));
    QVERIFY(hw.validate().isOk());
    for (const auto& ctrl : hw.controls)
    {
        QCOMPARE(ctrl.acceptsInput.value_or(true), false);
    }

    const auto ws = makeMiraboxM18WorkspaceProfile();
    QVERIFY(ws.isValid());
    QCOMPARE(ws.deviceId, QStringLiteral("mirabox-m18"));
    QCOMPARE(static_cast<int>(ws.defaultBindings.size()), kKeyCount);
}

void TestDevices::testMockDawFeedback()
{
    {
        using namespace astro::devices::faderport;
        FaderPortSimulator sim;
        const auto button = FaderPortButton::Bypass;
        QVERIFY(sim.applyMockFeedback(encodeLed(button, FaderPortLedState::Flash)));
        QCOMPARE(sim.state().buttonLedStates.value(button), FaderPortLedState::Flash);
        for (const auto& message : encodeRgbLed(button, 5, 55, 105))
        {
            QVERIFY(sim.applyMockFeedback(message));
        }
        const FaderPortRgbColor expected{5, 55, 105};
        QVERIFY(sim.state().buttonRgbColors.value(button) == expected);
        QVERIFY(!sim.state().buttonStates.value(button));
        QVERIFY(sim.applyMockFeedback(encodeMotorFaderRaw(12345)));
        QCOMPARE(sim.state().faderPosition01, 12345.0 / kFaderMax14Bit);
        QVERIFY(sim.recentInputEvents().empty());
        sim.touchFader(true);
        const auto before = sim.state();
        QVERIFY(!sim.applyMockFeedback(encodeMotorFaderRaw(0)));
        QVERIFY(!sim.applyMockFeedback(bytes3(0x90, 3, 0xFF)));
        QVERIFY(!sim.applyMockFeedback(encodeFaderTouch(false)));
        QVERIFY(sim.state() == before);
    }
    {
        using namespace astro::devices::xtouch_one;
        XTouchOneSimulator sim;
        QVERIFY(sim.applyMockFeedback(encodeLed(XTouchOneButton::Play, true)));
        QCOMPARE(sim.state().buttonLeds.value(XTouchOneButton::Play), XTouchOneLedState::On);
        QVERIFY(sim.applyMockFeedback(encodeMotorFader(1.0)));
        QCOMPARE(sim.state().faderPosition01, 1.0);
        QVERIFY(sim.applyMockFeedback(encodeEncoderRing(7)));
        QCOMPARE(sim.state().encoderRingPos, 7);
        for (const auto& message : encodeScribbleStrip(QStringLiteral("TRACK"), QStringLiteral("VOCAL"), 4))
        {
            QVERIFY(sim.applyMockFeedback(message));
        }
        QCOMPARE(sim.state().lcdTopLine, QStringLiteral("TRACK  "));
        QCOMPARE(sim.state().lcdBottomLine, QStringLiteral("VOCAL  "));
        QCOMPARE(sim.state().lcdColorIndex, 4);
        QVERIFY(sim.applyMockFeedback(encodeSevenSegDigit(11, 'A')));
        QCOMPARE(sim.state().sevenSegText[11], 'A');
        for (uint8_t level = 0; level <= kMaxMeterLevel; ++level)
        {
            QVERIFY(sim.applyMockFeedback(encodeMeter(level)));
            QCOMPARE(sim.state().meterLevel, static_cast<int>(level));
        }
        QVERIFY(sim.recentInputEvents().empty());
        sim.touchFader(true);
        const auto before = sim.state();
        QVERIFY(!sim.applyMockFeedback(encodeMotorFader(0)));
        QVERIFY(!sim.applyMockFeedback(encodeScribbleColor(2).chopped(1)));
        QVERIFY(!sim.applyMockFeedback(bytes3(0xB0, kCcEncoderRing, 0x0F)));
        QVERIFY(sim.state() == before);
    }
    {
        using namespace astro::devices::xtouch_compact;
        XTouchCompactSimulator sim;
        QVERIFY(sim.applyRxMIDI(encodeMotorFader(9, 113)));
        QCOMPARE(sim.state().faderValues[8], 113);
        QVERIFY(sim.applyRxMIDI(encodeEncoderRingValue(16, 28)));
        QVERIFY(sim.state().encoderRings[15] == RingDisplay::allBlinking());
        QVERIFY(!sim.applyRxMIDI(encodeMotorFader(9, 5, 1)));
    }
    {
        using namespace astro::devices::bcr2000;
        BCR2000Simulator sim;
        QVERIFY(sim.applyRxMIDI(encodeDisplayText(QStringLiteral("P-12"), 0)));
        QCOMPARE(sim.state().sevenSegText, QStringLiteral("P-12"));
        QVERIFY(!sim.applyRxMIDI(encodeDisplayText(QStringLiteral("P-13"), 0).chopped(1)));
        QCOMPARE(sim.state().sevenSegText, QStringLiteral("P-12"));
    }
    {
        using namespace astro::devices::command8;
        Command8Simulator sim;
        QVERIFY(sim.applyMockFeedback(encodeHeartbeat(), 100));
        QCOMPARE(sim.state().lastHeartbeatMs, 100);
        for (int i = 0; i < kStripCount; ++i)
        {
            QVERIFY(sim.applyMockFeedback(encodeMotorFaderRaw(i, 789), 101));
            QCOMPARE(sim.state().faderPositions01[i], 789.0 / kFaderMax10Bit);
            QVERIFY(sim.applyMockFeedback(encodeEncoderRingMask(i, 0x555), 102));
            QCOMPARE(sim.state().encoderRingMasks[i], 0x555);
            QVERIFY(sim.applyMockFeedback(encodeStripRecArmLed(i, true), 103));
            QVERIFY(sim.state().stripRecArmLeds[i]);
            QVERIFY(sim.applyMockFeedback(encodeMeter(i, 5), 104));
            QCOMPARE(sim.state().meterLevels[i], 5);
            QVERIFY(sim.applyMockFeedback(encodeLcdCell(1, i, QStringLiteral("MIX")), 105));
            QCOMPARE(sim.state().lcdBottomCells[i], QStringLiteral("MIX    "));
        }
        QVERIFY(sim.recentInputEvents().empty());
        sim.touchFader(3, true);
        const auto before = sim.state();
        QVERIFY(!sim.applyMockFeedback(encodeMotorFaderRaw(3, 1), 106));
        QVERIFY(!sim.applyMockFeedback(encodeEncoderRingMask(1, 1).chopped(1), 107));
        QVERIFY(!sim.applyMockFeedback(bytes3(0x90, 0x7F, 9), 108));
        QVERIFY(sim.state() == before);
    }
}

void TestDevices::testNativeSessionsMockMidiAttachment()
{
    using namespace astro::midi;

    auto openTemp = []() -> std::unique_ptr<std::FILE, decltype(&std::fclose)>
    {
        std::FILE* stream = nullptr;
#ifdef _MSC_VER
        if (tmpfile_s(&stream))
            stream = nullptr;
#else
        stream = std::tmpfile();
#endif
        return {stream, &std::fclose};
    };

    auto makeMockEp = [](const QString& id, MIDIDirection dir, const QString& deviceId,
                         const QString& instance, qint64 pid)
    {
        MIDIEndpointInfo ep;
        ep.id = id;
        ep.name = QStringLiteral("Astro Mock %1").arg(deviceId);
        ep.direction = dir;
        ep.isVirtual = true;
        ep.isHardware = false;
        ep.isOffline = false;
        ep.isMock = true;
        ep.mockDeviceId = deviceId;
        ep.mockInstance = instance;
        ep.mockPid = pid;
        return ep;
    };

    // Custom transport that can host both mock and real-looking hardware endpoints and inject
    // an incoming frame upon openInput (mimicking a live AstroControllerQt virtual device).
    class TestMockTransport final : public IMIDITransport
    {
    public:
        std::vector<MIDIEndpointInfo> endpoints;
        QByteArray onOpenFrame;
        bool onOpenIsHardwareOrigin = false;
        QString onOpenEndpointOverride;
        QString openedIn;
        QString openedOut;
        ReceiveCallback cb;
        std::vector<QByteArray> sent;

        std::vector<MIDIEndpointInfo> listEndpoints() const override
        {
            return endpoints;
        }
        bool openInput(const QString& id, QString*) override
        {
            openedIn = id;
            if (!onOpenFrame.isEmpty() && cb)
            {
                MIDIMessage msg;
                msg.data = onOpenFrame;
                msg.endpointId = onOpenEndpointOverride.isEmpty() ? id : onOpenEndpointOverride;
                msg.isHardwareOrigin = onOpenIsHardwareOrigin;
                msg.receivedAt = std::chrono::steady_clock::now();
                cb(msg);
            }
            return true;
        }
        bool openOutput(const QString& id, QString*) override
        {
            openedOut = id;
            return true;
        }
        void closeAll() override
        {
            openedIn.clear();
            openedOut.clear();
        }
        bool send(const QByteArray& bytes, QString*) override
        {
            if (openedOut.isEmpty())
                return false;
            sent.push_back(bytes);
            return true;
        }
        void setReceiveCallback(ReceiveCallback callback) override
        {
            cb = std::move(callback);
        }
        bool isInputOpen() const override
        {
            return !openedIn.isEmpty();
        }
        bool isOutputOpen() const override
        {
            return !openedOut.isEmpty();
        }
        QString openedInputId() const override
        {
            return openedIn;
        }
        QString openedOutputId() const override
        {
            return openedOut;
        }
    };

    const QString mockInstance = QUuid::createUuid().toString(QUuid::Id128);
    const qint64 foreignPid = QCoreApplication::applicationPid() + 4242;

    // 1. FaderPort v2: bidirectional mock attachment + strict hardware/simulation isolation.
    {
        using namespace astro::devices::faderport;

        TestMockTransport transport;
        const QString inId = QStringLiteral("101|astro.m1.fp-mock");
        const QString outId = QStringLiteral("102|astro.m1.fp-mock");
        transport.endpoints.push_back(
            makeMockEp(inId, MIDIDirection::Input, QStringLiteral("faderport"), mockInstance, foreignPid));
        transport.endpoints.push_back(
            makeMockEp(outId, MIDIDirection::Output, QStringLiteral("faderport"), mockInstance, foreignPid));

        MIDIEndpointInfo realHwIn;
        realHwIn.id = QStringLiteral("hw-fp-in");
        realHwIn.deviceId = QStringLiteral("hw-fp-dev");
        realHwIn.name = QStringLiteral("PreSonus FP2");
        realHwIn.manufacturer = QStringLiteral("PreSonus");
        realHwIn.model = QStringLiteral("PreSonus FP2");
        realHwIn.direction = MIDIDirection::Input;
        realHwIn.isHardware = true;
        realHwIn.isVirtual = false;
        realHwIn.isMock = false;
        MIDIEndpointInfo realHwOut = realHwIn;
        realHwOut.id = QStringLiteral("hw-fp-out");
        realHwOut.direction = MIDIDirection::Output;
        transport.endpoints.push_back(realHwIn);
        transport.endpoints.push_back(realHwOut);

        // Wrong-device mock pair
        const QString wrongIn = QStringLiteral("201|astro.m1.xto-mock");
        const QString wrongOut = QStringLiteral("202|astro.m1.xto-mock");
        transport.endpoints.push_back(
            makeMockEp(wrongIn, MIDIDirection::Input, QStringLiteral("xtouch-one"), mockInstance, foreignPid));
        transport.endpoints.push_back(
            makeMockEp(wrongOut, MIDIDirection::Output, QStringLiteral("xtouch-one"), mockInstance, foreignPid));

        // 1a. Hardware mode MUST strictly reject mock endpoints.
        {
            FaderPortNativeSessionConfig hwCfg;
            hwCfg.isHardware = true;
            hwCfg.inputEndpointId = inId;
            hwCfg.outputEndpointId = outId;
            hwCfg.allowDisplayWrite = true;
            auto in = openTemp();
            auto out = openTemp();
            QString err;
            QCOMPARE(FaderPortNativeSession::runInteractive(hwCfg, &transport, in.get(), out.get(), &err), 1);
            QVERIFY(!err.isEmpty());
        }

        // 1b. Simulation mock attachment MUST strictly reject real hardware endpoints.
        {
            FaderPortNativeSessionConfig simHwCfg;
            simHwCfg.isHardware = false;
            simHwCfg.attachMockMidi = true;
            simHwCfg.inputEndpointId = realHwIn.id;
            simHwCfg.outputEndpointId = realHwOut.id;
            simHwCfg.allowDisplayWrite = true;
            auto in = openTemp();
            auto out = openTemp();
            QString err;
            QCOMPARE(FaderPortNativeSession::runInteractive(simHwCfg, &transport, in.get(), out.get(), &err), 1);
            QVERIFY(!err.isEmpty());
        }

        // 1c. Simulation mock attachment MUST reject mismatched mockDeviceId.
        {
            FaderPortNativeSessionConfig wrongCfg;
            wrongCfg.isHardware = false;
            wrongCfg.attachMockMidi = true;
            wrongCfg.inputEndpointId = wrongIn;
            wrongCfg.outputEndpointId = wrongOut;
            wrongCfg.allowDisplayWrite = true;
            auto in = openTemp();
            auto out = openTemp();
            QString err;
            QCOMPARE(FaderPortNativeSession::runInteractive(wrongCfg, &transport, in.get(), out.get(), &err), 1);
            QVERIFY(!err.isEmpty());
        }

        // 1d. Valid paired mock FaderPort: bidirectional MIDI, source=="simulation", displayWrite==true.
        transport.onOpenFrame = encodeButtonInput(FaderPortButton::Play, true);
        FaderPortNativeSessionConfig mockCfg;
        mockCfg.isHardware = false;
        mockCfg.attachMockMidi = true;
        mockCfg.inputEndpointId = inId;
        mockCfg.outputEndpointId = outId;
        mockCfg.allowDisplayWrite = true;
        mockCfg.allowRecall = true;

        auto in = openTemp();
        auto out = openTemp();
        QVERIFY(in && out);
        std::fputs(
            "{\"id\":\"1\",\"op\":\"status\"}\n"
            "{\"id\":\"2\",\"op\":\"display\",\"args\":[\"led\",\"94\",\"flash\"]}\n"
            "{\"id\":\"3\",\"op\":\"confirm-fader-released\",\"args\":[\"1\"]}\n"
            "{\"id\":\"4\",\"op\":\"recall\",\"args\":[\"8192\"]}\n"
            "{\"id\":\"5\",\"op\":\"events\",\"after\":0}\n"
            "{\"id\":\"6\",\"op\":\"quit\"}\n",
            in.get());
        std::rewind(in.get());

        QString err;
        QCOMPARE(FaderPortNativeSession::runInteractive(mockCfg, &transport, in.get(), out.get(), &err), 0);
        QVERIFY(err.isEmpty());
        QCOMPARE(transport.sent.size(), std::size_t{2});
        QCOMPARE(transport.sent[0], encodeLed(FaderPortButton::Play, FaderPortLedState::Flash));
        QCOMPARE(transport.sent[1], encodeMotorFaderRaw(8192));

        std::rewind(out.get());
        QList<QJsonObject> replies;
        char line[8192];
        while (std::fgets(line, sizeof line, out.get()) != nullptr)
        {
            replies.append(QJsonDocument::fromJson(QByteArray(line).trimmed()).object());
        }
        QCOMPARE(replies.size(), 6);
        const auto st = replies[0].value(QStringLiteral("result")).toObject();
        QCOMPARE(st.value(QStringLiteral("source")).toString(), QStringLiteral("simulation"));
        QVERIFY(st.value(QStringLiteral("connected")).toBool());
        QVERIFY(st.value(QStringLiteral("displayWrite")).toBool());
        QVERIFY(st.value(QStringLiteral("faderRecall")).toBool());
        QCOMPARE(st.value(QStringLiteral("inputID")).toString(), inId);
        QCOMPARE(st.value(QStringLiteral("outputID")).toString(), outId);
        QVERIFY(replies[1].value(QStringLiteral("ok")).toBool());
        QVERIFY(replies[2].value(QStringLiteral("ok")).toBool());
        QCOMPARE(replies[3].value(QStringLiteral("result")).toObject().value(QStringLiteral("state")).toString(),
                 QStringLiteral("applied"));
        const auto entries = replies[4].value(QStringLiteral("result")).toObject().value(QStringLiteral("entries")).toArray();
        bool sawPlayPress = false;
        for (const auto& entryVal : entries)
        {
            if (entryVal.toObject().value(QStringLiteral("detail")).toString() == QStringLiteral("button.94 press true"))
            {
                sawPlayPress = true;
            }
        }
        QVERIFY(sawPlayPress);
    }

    // 2. X-Touch One: bidirectional mock attachment + strict isolation.
    {
        using namespace astro::devices::xtouch_one;

        TestMockTransport transport;
        const QString inId = QStringLiteral("301|astro.m1.xto-mock");
        const QString outId = QStringLiteral("302|astro.m1.xto-mock");
        transport.endpoints.push_back(
            makeMockEp(inId, MIDIDirection::Input, QStringLiteral("xtouch-one"), mockInstance, foreignPid));
        transport.endpoints.push_back(
            makeMockEp(outId, MIDIDirection::Output, QStringLiteral("xtouch-one"), mockInstance, foreignPid));

        MIDIEndpointInfo realHwIn;
        realHwIn.id = QStringLiteral("hw-xto-in");
        realHwIn.name = QStringLiteral("X-Touch One");
        realHwIn.manufacturer = QStringLiteral("Behringer");
        realHwIn.direction = MIDIDirection::Input;
        realHwIn.isHardware = true;
        MIDIEndpointInfo realHwOut = realHwIn;
        realHwOut.id = QStringLiteral("hw-xto-out");
        realHwOut.direction = MIDIDirection::Output;
        transport.endpoints.push_back(realHwIn);
        transport.endpoints.push_back(realHwOut);

        // Hardware mode rejects mock endpoints
        {
            XTouchOneNativeSessionConfig hwCfg;
            hwCfg.isHardware = true;
            hwCfg.inputEndpointId = inId;
            hwCfg.outputEndpointId = outId;
            hwCfg.allowDisplayWrite = true;
            auto in = openTemp();
            auto out = openTemp();
            QString err;
            QCOMPARE(XTouchOneNativeSession::runInteractive(hwCfg, &transport, in.get(), out.get(), &err), 1);
        }

        // Simulation mock mode rejects hardware endpoints
        {
            XTouchOneNativeSessionConfig simHwCfg;
            simHwCfg.isHardware = false;
            simHwCfg.attachMockMidi = true;
            simHwCfg.inputEndpointId = realHwIn.id;
            simHwCfg.outputEndpointId = realHwOut.id;
            simHwCfg.allowDisplayWrite = true;
            auto in = openTemp();
            auto out = openTemp();
            QString err;
            QCOMPARE(XTouchOneNativeSession::runInteractive(simHwCfg, &transport, in.get(), out.get(), &err), 1);
        }

        // Valid paired mock X-Touch One
        transport.onOpenFrame = bytes3(0x90, 10, 127); // button.10 press
        XTouchOneNativeSessionConfig mockCfg;
        mockCfg.isHardware = false;
        mockCfg.attachMockMidi = true;
        mockCfg.mode = XTouchOneProtocolMode::MidiRel;
        mockCfg.channel = 1;
        mockCfg.inputEndpointId = inId;
        mockCfg.outputEndpointId = outId;
        mockCfg.allowDisplayWrite = true;
        mockCfg.allowRecall = false;

        auto in = openTemp();
        auto out = openTemp();
        std::fputs(
            "{\"id\":\"1\",\"op\":\"status\"}\n"
            "{\"id\":\"2\",\"op\":\"display\",\"args\":[\"led\",\"10\",\"on\"]}\n"
            "{\"id\":\"3\",\"op\":\"events\",\"after\":0}\n"
            "{\"id\":\"4\",\"op\":\"quit\"}\n",
            in.get());
        std::rewind(in.get());

        QString err;
        QCOMPARE(XTouchOneNativeSession::runInteractive(mockCfg, &transport, in.get(), out.get(), &err), 0);
        QVERIFY(err.isEmpty());
        QCOMPARE(transport.sent.size(), std::size_t{1});
        QCOMPARE(transport.sent[0], bytes3(0x90, 10, 127));

        std::rewind(out.get());
        char line[8192];
        QVERIFY(std::fgets(line, sizeof line, out.get()));
        const auto st = QJsonDocument::fromJson(QByteArray(line).trimmed()).object().value(QStringLiteral("result")).toObject();
        QCOMPARE(st.value(QStringLiteral("source")).toString(), QStringLiteral("simulation"));
        QVERIFY(st.value(QStringLiteral("connected")).toBool());
        QVERIFY(st.value(QStringLiteral("displayWrite")).toBool());
        QVERIFY(!st.value(QStringLiteral("faderRecall")).toBool());
        QVERIFY(std::fgets(line, sizeof line, out.get())); // display reply
        QVERIFY(std::fgets(line, sizeof line, out.get())); // events reply
        const auto entries = QJsonDocument::fromJson(QByteArray(line).trimmed())
                                 .object()
                                 .value(QStringLiteral("result"))
                                 .toObject()
                                 .value(QStringLiteral("entries"))
                                 .toArray();
        bool sawBtn = false;
        for (const auto& entryVal : entries)
        {
            if (entryVal.toObject().value(QStringLiteral("detail")).toString() == QStringLiteral("button.10 press true"))
            {
                sawBtn = true;
            }
        }
        QVERIFY(sawBtn);
    }

    // 3. Command|8: bidirectional mock attachment + strict provenance isolation.
    {
        using namespace astro::devices::command8;

        TestMockTransport transport;
        const QString inId = QStringLiteral("401|astro.m1.c8-mock");
        const QString outId = QStringLiteral("402|astro.m1.c8-mock");
        transport.endpoints.push_back(
            makeMockEp(inId, MIDIDirection::Input, QStringLiteral("command8"), mockInstance, foreignPid));
        transport.endpoints.push_back(
            makeMockEp(outId, MIDIDirection::Output, QStringLiteral("command8"), mockInstance, foreignPid));

        MIDIEndpointInfo realHwIn;
        realHwIn.id = QStringLiteral("hw-c8-in");
        realHwIn.name = QStringLiteral("Command8 Port 1");
        realHwIn.direction = MIDIDirection::Input;
        realHwIn.isHardware = true;
        MIDIEndpointInfo realHwOut = realHwIn;
        realHwOut.id = QStringLiteral("hw-c8-out");
        realHwOut.direction = MIDIDirection::Output;
        transport.endpoints.push_back(realHwIn);
        transport.endpoints.push_back(realHwOut);

        // 3a. Hardware mode rejects mock endpoints
        {
            Command8NativeSessionConfig hwCfg;
            hwCfg.isHardware = true;
            hwCfg.inputEndpointId = inId;
            hwCfg.outputEndpointId = outId;
            hwCfg.allowDisplayWrite = true;
            auto in = openTemp();
            auto out = openTemp();
            QString err;
            QCOMPARE(Command8NativeSession::runInteractive(hwCfg, &transport, in.get(), out.get(), &err), 1);
        }

        // 3b. Simulation mock mode rejects real hardware endpoints
        {
            Command8NativeSessionConfig simHwCfg;
            simHwCfg.isHardware = false;
            simHwCfg.attachMockMidi = true;
            simHwCfg.inputEndpointId = realHwIn.id;
            simHwCfg.outputEndpointId = realHwOut.id;
            simHwCfg.allowDisplayWrite = true;
            auto in = openTemp();
            auto out = openTemp();
            QString err;
            QCOMPARE(Command8NativeSession::runInteractive(simHwCfg, &transport, in.get(), out.get(), &err), 1);
        }

        // 3c. Valid paired mock Command|8 accepts non-hardware mock frames and writes LCD/heartbeat
        transport.onOpenFrame = encodeButtonInput(QStringLiteral("transport.play"), true);
        transport.onOpenIsHardwareOrigin = false;
        Command8NativeSessionConfig mockCfg;
        mockCfg.isHardware = false;
        mockCfg.attachMockMidi = true;
        mockCfg.inputEndpointId = inId;
        mockCfg.outputEndpointId = outId;
        mockCfg.allowDisplayWrite = true;
        mockCfg.allowRecall = false;

        auto in = openTemp();
        auto out = openTemp();
        std::fputs(
            "{\"id\":\"1\",\"op\":\"status\"}\n"
            "{\"id\":\"2\",\"op\":\"display\",\"args\":[\"lcd\",\"top\",\"1\",\"DRUMS\"]}\n"
            "{\"id\":\"3\",\"op\":\"events\",\"after\":0}\n"
            "{\"id\":\"4\",\"op\":\"quit\"}\n",
            in.get());
        std::rewind(in.get());

        QString err;
        QCOMPARE(Command8NativeSession::runInteractive(mockCfg, &transport, in.get(), out.get(), &err), 0);
        QVERIFY(err.isEmpty());
        // Heartbeat + LCD cell sent to mock output
        QVERIFY(transport.sent.size() >= std::size_t{2});
        QVERIFY(std::find(transport.sent.begin(), transport.sent.end(),
                          encodeLcdCell(0, 0, QStringLiteral("DRUMS"))) != transport.sent.end());

        std::rewind(out.get());
        char line[8192];
        QVERIFY(std::fgets(line, sizeof line, out.get()));
        const auto st = QJsonDocument::fromJson(QByteArray(line).trimmed()).object().value(QStringLiteral("result")).toObject();
        QCOMPARE(st.value(QStringLiteral("source")).toString(), QStringLiteral("simulation"));
        QVERIFY(st.value(QStringLiteral("connected")).toBool());
        QVERIFY(st.value(QStringLiteral("displayWrite")).toBool());
        QVERIFY(st.value(QStringLiteral("displayAvailable")).toBool());
        const auto epObj = st.value(QStringLiteral("inputEndpoint")).toObject();
        QVERIFY(epObj.value(QStringLiteral("isMock")).toBool());
        QVERIFY(!epObj.value(QStringLiteral("isHardware")).toBool());
        QVERIFY(!epObj.value(QStringLiteral("physicalPortVerified")).toBool());
        QCOMPARE(epObj.value(QStringLiteral("mockDeviceId")).toString(), QStringLiteral("command8"));

        QVERIFY(std::fgets(line, sizeof line, out.get())); // display reply
        QVERIFY(std::fgets(line, sizeof line, out.get())); // events reply
        const auto evArr = QJsonDocument::fromJson(QByteArray(line).trimmed())
                               .object()
                               .value(QStringLiteral("result"))
                               .toObject()
                               .value(QStringLiteral("events"))
                               .toArray();
        bool sawPlay = false;
        for (const auto& evVal : evArr)
        {
            const auto ev = evVal.toObject();
            if (ev.value(QStringLiteral("kind")).toString() == QLatin1String("input")
                && ev.value(QStringLiteral("controlId")).toString() == QLatin1String("transport.play"))
            {
                sawPlay = true;
                QVERIFY(ev.value(QStringLiteral("pressed")).toBool());
                QVERIFY(!ev.value(QStringLiteral("isHardwareOrigin")).toBool());
                QCOMPARE(ev.value(QStringLiteral("endpointId")).toString(), inId);
            }
        }
        QVERIFY(sawPlay);

        // 3d. Spoofed hardware-origin frame on mock channel must detach immediately.
        transport.sent.clear();
        transport.onOpenIsHardwareOrigin = true;
        auto inSpoof = openTemp();
        auto outSpoof = openTemp();
        std::fputs("{\"id\":\"1\",\"op\":\"status\"}\n{\"id\":\"2\",\"op\":\"quit\"}\n", inSpoof.get());
        std::rewind(inSpoof.get());
        QCOMPARE(Command8NativeSession::runInteractive(mockCfg, &transport, inSpoof.get(), outSpoof.get(), &err), 0);
        std::rewind(outSpoof.get());
        QVERIFY(std::fgets(line, sizeof line, outSpoof.get()));
        const auto spoofSt =
            QJsonDocument::fromJson(QByteArray(line).trimmed()).object().value(QStringLiteral("result")).toObject();
        QVERIFY(!spoofSt.value(QStringLiteral("connected")).toBool());
        QVERIFY(spoofSt.value(QStringLiteral("generation")).toInt() > 1);
    }
}

QTEST_MAIN(TestDevices)
#include "test_devices.moc"
