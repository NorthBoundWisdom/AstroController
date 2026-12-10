import ConsoleCapture
import XTouchOneAdapter

extension XTouchOneInputCoverage: ConsoleCaptureCoverage {}

public enum XTouchOneCaptureSpec: ConsoleCaptureDeviceSpec {
    public static let format = "xtouch-one-capture"

    public static func makeProfile(mode: String, channel: UInt8) throws -> XTouchOneMIDIProfile {
        guard let parsed = XTouchOneMIDIMode(rawValue: mode) else {
            throw ConsoleCaptureError.invalidHeader("mode")
        }
        do { return try XTouchOneMIDIProfile(mode: parsed, channel: channel) } catch {
            throw ConsoleCaptureError.invalidHeader("channel")
        }
    }

    public static func makeCoverage(profile: XTouchOneMIDIProfile) -> XTouchOneInputCoverage {
        XTouchOneInputCoverage(profile: profile)
    }

    /// CC 70 messages on any channel found in the output direction.
    public static func isMotorOutput(_ message: [UInt8]) -> Bool {
        message.count == 3 && message[0] & 0xF0 == 0xB0 && message[1] == 70
    }
}

public typealias XTouchOneCaptureError = ConsoleCaptureError
public typealias XTouchOneCaptureHeader = ConsoleCaptureHeader<XTouchOneCaptureSpec>
public typealias XTouchOneCaptureRecord = ConsoleCaptureRecord
public typealias XTouchOneCapture = ConsoleCapture<XTouchOneCaptureSpec>
public typealias XTouchOneCaptureReview = ConsoleCaptureReview<XTouchOneCaptureSpec>
public typealias XTouchOneCaptureInspection = ConsoleCaptureInspection<XTouchOneCaptureSpec>

extension ConsoleCaptureHeader where Spec == XTouchOneCaptureSpec {
    public init(
        mode: XTouchOneMIDIMode, channel: UInt8, source: String, inputID: String? = nil,
        inputName: String? = nil, firmware: String? = nil, note: String? = nil
    ) {
        self.init(
            mode: mode.rawValue, channel: channel, source: source, inputID: inputID,
            inputName: inputName, firmware: firmware, note: note
        )
    }
}
