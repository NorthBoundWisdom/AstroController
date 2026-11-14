import FaderPortAdapter
import Testing

struct FramingAndCoverageTests {
    @Test func framerHandlesRunningStatusRealtimeAndSysEx() {
        var framer = FaderPortMIDIFramer()
        let out = framer.feed([0x90, 0x5E, 0x7F, 0xF8, 0x5E, 0x00, 0xF0, 0x00, 0x01, 0x06, 0xF7])
        #expect(out == [[0x90, 0x5E, 0x7F], [0x90, 0x5E, 0x00], [0xF0, 0x00, 0x01, 0x06, 0xF7]])
        #expect(framer.discardedByteCount == 0 && framer.pendingByteCount == 0)

        var bad = FaderPortMIDIFramer()
        #expect(bad.feed([0x12, 0x34]).isEmpty)
        #expect(bad.discardedByteCount == 2)
    }

    @Test func coverageRequiresAllFiftyEightDocumentedInputs() throws {
        let profile = try FaderPortMIDIProfile(mode: .native, channel: 1)
        var coverage = FaderPortInputCoverage(profile: profile)
        #expect(coverage.required.count == 58)

        for button in FaderPortButton.allCases {
            coverage.record([0x90, button.rawValue, 0x7F])
            coverage.record([0x90, button.rawValue, 0x00])
        }
        coverage.record([0x90, 0x66, 0x7F])
        coverage.record([0x90, 0x66, 0x00])
        coverage.record([0x90, 0x68, 0x7F])
        coverage.record([0x90, 0x68, 0x00])
        coverage.record(FaderPortMIDIProfile.encodePitchBend(0))
        coverage.record(FaderPortMIDIProfile.encodePitchBend(16383))
        coverage.record([0xB0, 0x10, 0x01])
        coverage.record([0xB0, 0x10, 0x41])

        #expect(coverage.missing.isEmpty)
        #expect(coverage.unrecognizedCount == 0)
    }
}
