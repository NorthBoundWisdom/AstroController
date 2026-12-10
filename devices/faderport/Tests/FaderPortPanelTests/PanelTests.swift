import FaderPortAdapter
import FaderPortCapture
import FaderPortPanel
import SurfaceFeedbackPlanning
import Testing

struct PanelTests {
    @Test func layoutCoversAllTwentyFiveButtons() {
        #expect(FaderPortPanelLayout.keys.count == 25)
        #expect(FaderPortPanelLayout.backlitKeys.count == 24)
        #expect(Set(FaderPortPanelLayout.keys.map(\.address)) == Set(FaderPortButton.allAddresses))
        #expect(FaderPortPanelLayout.keys.filter { $0.button.supportsRGB }.count == 8)
    }

    @Test func mockConsoleHandlesDemoLinksRecallAndCaptureReplay() throws {
        let profile = try FaderPortMIDIProfile(mode: .native, channel: 1)
        var console = try FaderPortConsole(
            link: .mock, profile: profile, displayRate: .unlimited,
            outputPolicy: .write, mechanismPolicy: .localRecall, demoLinks: true
        )

        try console.operate(.button(FaderPortButton.link.rawValue, pressed: true), at: 1)
        try console.pump(at: 1)
        #expect(console.shown.buttonLEDs[FaderPortButton.link.rawValue] == .on)
        #expect(console.shown.buttonRGB[FaderPortButton.link.rawValue] == .cyan)
        try console.operate(.button(FaderPortButton.link.rawValue, pressed: false), at: 1.5)

        try console.operate(.touch(true), at: 2)
        try console.operate(.fader(4096), at: 2.1)
        try console.operate(.touch(false), at: 2.2)
        #expect(console.faderPosition == 4096)

        let outcome = try console.recallFader(to: 12000, at: 3)
        guard case .send = outcome else {
            Issue.record("expected mock recall send")
            return
        }
        #expect(console.faderPosition == 12000)

        let capture = FaderPortCapture(
            header: .init(mode: .native, channel: 1, source: "simulation"),
            records: [
                .init(seq: 1, at: 0, generation: 1, content: .connected),
                .init(seq: 2, at: 0.1, generation: 1, content: .input(FaderPortMIDIProfile.encodePitchBend(9876))),
                .init(seq: 3, at: 0.2, generation: 1, content: .input([0xB0, 0x10, 0x01]))
            ]
        )
        let replay = try FaderPortCaptureReplay(capture)
        #expect(replay.replayedMessages == 2)
        #expect(replay.reportedPosition == 9876)
        #expect(replay.console.encoderTicks == 1)
    }
}
