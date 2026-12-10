import ConsoleCapture
import Testing

private struct TestCoverage: ConsoleCaptureCoverage {
    var required: [String] = ["btn.press", "btn.release"]
    var seen: Set<String> = []
    var missing: [String] { required.filter { !seen.contains($0) } }
    var otherChannels: Set<UInt8> = []
    var unrecognized: [[UInt8]] = []
    var unrecognizedCount = 0

    mutating func beginGeneration() {}
    mutating func record(_ message: [UInt8]) {
        if message == [0x90, 1, 127] {
            seen.insert("btn.press")
        } else if message == [0x90, 1, 0] {
            seen.insert("btn.release")
        } else {
            unrecognizedCount += 1
            unrecognized.append(message)
        }
    }
}

private enum TestSpec: ConsoleCaptureDeviceSpec {
    struct Profile: Equatable, Sendable { let channel: UInt8 }
    static let format = "test-capture"
    static func makeProfile(mode: String, channel: UInt8) throws -> Profile {
        guard mode == "std" else { throw ConsoleCaptureError.invalidHeader("mode") }
        guard (1...16).contains(channel) else { throw ConsoleCaptureError.invalidHeader("channel") }
        return Profile(channel: channel)
    }
    static func makeCoverage(profile: Profile) -> TestCoverage { TestCoverage() }
    static func isMotorOutput(_ message: [UInt8]) -> Bool { message.count == 3 && message[0] & 0xF0 == 0xE0 }
}

struct ConsoleCaptureTests {
    @Test func roundTripsJSONLReviewsCoverageAndFlagsMotorOutputs() throws {
        let header = ConsoleCaptureHeader<TestSpec>(mode: "std", channel: 1, source: "simulation")
        let capture = ConsoleCapture<TestSpec>(
            header: header,
            records: [
                .init(seq: 1, at: 0.0, generation: 1, content: .connected),
                .init(seq: 2, at: 0.1, generation: 1, content: .input([0x90, 1, 127])),
                .init(seq: 3, at: 0.2, generation: 1, content: .input([0x90, 1, 0])),
                .init(seq: 4, at: 0.3, generation: 1, content: .output([0xE0, 0x00, 0x40])),
            ]
        )
        let reparsed = try ConsoleCapture<TestSpec>(jsonLines: try capture.jsonLines())
        #expect(reparsed == capture)
        let review = try ConsoleCaptureReview<TestSpec>(reparsed)
        #expect(review.isComplete)
        #expect(review.motorTargetsSent == 1)
        #expect(review.text().contains("result: complete"))
    }

    @Test func inspectionHandlesForeignCaptureFormat() throws {
        let foreign = """
            {"kind":"capture-start","session":{"deviceModel":"X-TOUCH COMPACT"}}
            {"direction":"IN"}
            {"direction":"OUT"}
            """
        let inspection = try ConsoleCaptureInspection<TestSpec>(jsonLines: foreign)
        if case .compatibleSummary(let device, let inputs, let outputs) = inspection {
            #expect(device == "X-TOUCH COMPACT" && inputs == 1 && outputs == 1)
        } else {
            Issue.record("expected compatibleSummary")
        }
    }

    @Test func framerHandlesRunningStatusRealtimeAndSysEx() {
        var framer = ConsoleMIDIFramer()
        #expect(framer.feed([0x90, 1, 127, 0xF8, 1, 0]) == [[0x90, 1, 127], [0x90, 1, 0]])
        #expect(framer.feed([0xF0, 1, 2, 0xF7]) == [[0xF0, 1, 2, 0xF7]])
        #expect(framer.discardedByteCount == 0 && framer.pendingByteCount == 0)
    }
}
