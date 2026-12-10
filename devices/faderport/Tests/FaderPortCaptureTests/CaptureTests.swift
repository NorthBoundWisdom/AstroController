import FaderPortAdapter
import FaderPortCapture
import FaderPortSimulator
import Testing

struct CaptureTests {
    @Test func roundTripsCompleteCaptureAndDetectsMotorOutputs() throws {
        let header = FaderPortCaptureHeader(
            mode: .native,
            channel: 1,
            source: "simulation",
            inputID: "1",
            inputName: "sim"
        )
        let device = FaderPortSimulatedDevice(mode: .native, channel: 1)
        var records: [FaderPortCaptureRecord] = [
            .init(seq: 1, at: 0, generation: 1, content: .connected)
        ]
        var seq = 1
        func add(_ bytes: [UInt8]) {
            seq += 1
            records.append(.init(seq: seq, at: Double(seq) * 0.01, generation: 1, content: .input(bytes)))
        }
        for button in FaderPortButton.allCases {
            add(device.setButton(button.rawValue, pressed: true))
            add(device.setButton(button.rawValue, pressed: false))
        }
        add(device.setFootSwitch(pressed: true))
        add(device.setFootSwitch(pressed: false))
        add(device.setFaderTouched(true))
        add(device.moveFader(to: 0))
        add(device.moveFader(to: 16383))
        add(device.setFaderTouched(false))
        add(device.turnEncoder(clockwise: true))
        add(device.turnEncoder(clockwise: false))
        seq += 1
        records.append(.init(seq: seq, at: Double(seq) * 0.01, generation: 1, content: .output([0xE0, 0x00, 0x40])))

        let capture = FaderPortCapture(header: header, records: records)
        let parsed = try FaderPortCapture(jsonLines: try capture.jsonLines())
        #expect(parsed == capture)
        let review = try FaderPortCaptureReview(parsed)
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
        let inspection = try FaderPortCaptureInspection(jsonLines: foreign)
        if case .compatibleSummary(let device, let inputs, let outputs) = inspection {
            #expect(device == "X-TOUCH COMPACT" && inputs == 1 && outputs == 1)
        } else {
            Issue.record("expected compatibleSummary")
        }
    }
}
