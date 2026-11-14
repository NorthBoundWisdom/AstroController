#if os(macOS)
    import Testing
    @testable import XTouchCompactApp
    import XTouchCompactCore

    @Test @MainActor func physicalFadersHaveIndependentRateAndDirectionHistory() {
        var time = 1.0
        let midi = FakeMIDIService()
        let model = ConsoleModel(startsMIDI: false, midi: midi, isolated: true, eventMonotonicClock: { time })
        midi.connect(); model.setConsoleMode(.hardwareSend)
        midi.onMessages?([.controlChange(channel: 0, number: 1, value: 50)])
        model.faderChanged(1, value: 51)
        model.faderChanged(1, value: 52)
        time = 1.099
        model.faderChanged(1, value: 80)
        model.faderChanged(2, value: 80)
        #expect(midi.sent == [.controlChange(channel: 0, number: 1, value: 52),
                              .controlChange(channel: 0, number: 2, value: 80)])
        time = 1.1
        model.faderChanged(1, value: 80) // The earlier skipped proposal is retryable.
        time = 2
        model.faderChanged(1, value: 80)
        model.faderChanged(1, value: 81)
        model.faderChanged(1, value: 78)
        #expect(midi.sent.count == 3)
        model.faderChanged(1, value: 77)
        #expect(midi.sent.suffix(2) == [.controlChange(channel: 0, number: 1, value: 80),
                                        .controlChange(channel: 0, number: 1, value: 77)])
    }

    @Test @MainActor func aFailedMotorAttemptIsPacedAndCanBeRetried() {
        var time = 1.0
        let midi = FakeMIDIService()
        let model = ConsoleModel(startsMIDI: false, midi: midi, isolated: true, eventMonotonicClock: { time })
        midi.connect(); model.setConsoleMode(.hardwareSend)
        midi.fails = true
        model.faderChanged(1, value: 75)
        midi.fails = false
        let attempts = midi.sendAttempts
        time = 1.05
        model.faderChanged(1, value: 75)
        #expect(midi.sendAttempts == attempts && midi.sent.isEmpty)
        time = 1.1
        model.faderChanged(1, value: 75)
        #expect(midi.sent == [.controlChange(channel: 0, number: 1, value: 75)])
    }

    @Test @MainActor func touchDuringSendExpiresThePriorPositionWithoutRestoringTheOldTarget() {
        var time = 1.0
        let midi = FakeMIDIService()
        let model = ConsoleModel(startsMIDI: false, midi: midi, isolated: true, eventMonotonicClock: { time })
        midi.connect(); model.setConsoleMode(.hardwareSend)
        midi.onMessages?([.controlChange(channel: 0, number: 1, value: 20)])
        midi.afterPinnedSend = { [weak midi] in
            midi?.afterPinnedSend = nil
            midi?.onMessages?([.controlChange(channel: 0, number: 101, value: 127)])
        }
        model.faderChanged(1, value: 80)
        #expect(model.liveHardwareValues?.faders[1] == nil)
        midi.onMessages?([.controlChange(channel: 0, number: 101, value: 0)])
        time = 2
        model.faderChanged(1, value: 20)
        #expect(midi.sent == [.controlChange(channel: 0, number: 1, value: 80),
                              .controlChange(channel: 0, number: 1, value: 20)])
    }

    @Test @MainActor func aSlowSendThatSwitchesToListeningStillExpiresThePhysicalReading() {
        var time = 1.0
        let midi = FakeMIDIService()
        let model = ConsoleModel(startsMIDI: false, midi: midi, isolated: true, eventMonotonicClock: { time })
        midi.connect(); model.setConsoleMode(.hardwareSend)
        midi.onMessages?([.controlChange(channel: 0, number: 1, value: 20)])
        midi.afterPinnedSend = {
            midi.afterPinnedSend = nil
            time = 2
            model.setConsoleMode(.hardwareListen)
        }
        model.faderChanged(1, value: 80)
        #expect(model.liveHardwareValues?.faders[1] == nil)
        model.setConsoleMode(.hardwareSend)
        model.faderChanged(1, value: 20)
        #expect(midi.sent.count == 1)
        time = 2.1
        model.faderChanged(1, value: 20)
        #expect(midi.sent.last == .controlChange(channel: 0, number: 1, value: 20))
    }

    @Test @MainActor func touchAndReleaseInsideRecallCancelTheOlderBatchTarget() {
        let midi = FakeMIDIService()
        let model = ConsoleModel(startsMIDI: false, midi: midi, isolated: true)
        midi.connect(); model.setConsoleMode(.hardwareSend)
        midi.afterPinnedSend = { [weak midi] in
            midi?.afterPinnedSend = nil
            midi?.onMessages?([.controlChange(channel: 0, number: 102, value: 127),
                               .controlChange(channel: 0, number: 102, value: 0)])
        }
        model.recallMotors()
        #expect(midi.sent.count == 8 && !midi.sent.contains(.controlChange(channel: 0, number: 2, value: 0)))
        model.recallMotors()
        #expect(midi.sent.last == .controlChange(channel: 0, number: 2, value: 0))
    }
#endif
