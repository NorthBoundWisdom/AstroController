import ConsoleCapture
import FaderPortAdapter

extension FaderPortInputCoverage: ConsoleCaptureCoverage {}

public enum FaderPortCaptureSpec: ConsoleCaptureDeviceSpec {
    public static let format = "faderport-capture"

    public static func makeProfile(mode: String, channel: UInt8) throws -> FaderPortMIDIProfile {
        guard let parsed = FaderPortMIDIMode(rawValue: mode) else {
            throw ConsoleCaptureError.invalidHeader("mode")
        }
        do { return try FaderPortMIDIProfile(mode: parsed, channel: channel) } catch {
            throw ConsoleCaptureError.invalidHeader("channel")
        }
    }

    public static func makeCoverage(profile: FaderPortMIDIProfile) -> FaderPortInputCoverage {
        FaderPortInputCoverage(profile: profile)
    }

    /// Pitch Bend messages (0xE0) on any channel found in the output direction.
    public static func isMotorOutput(_ message: [UInt8]) -> Bool {
        message.count == 3 && message[0] & 0xF0 == 0xE0
    }
}

public typealias FaderPortCaptureError = ConsoleCaptureError
public typealias FaderPortCaptureHeader = ConsoleCaptureHeader<FaderPortCaptureSpec>
public typealias FaderPortCaptureRecord = ConsoleCaptureRecord
public typealias FaderPortCapture = ConsoleCapture<FaderPortCaptureSpec>
public typealias FaderPortCaptureReview = ConsoleCaptureReview<FaderPortCaptureSpec>
public typealias FaderPortCaptureInspection = ConsoleCaptureInspection<FaderPortCaptureSpec>

extension ConsoleCaptureHeader where Spec == FaderPortCaptureSpec {
    public init(
        mode: FaderPortMIDIMode, channel: UInt8 = 1, source: String, inputID: String? = nil,
        inputName: String? = nil, firmware: String? = nil, note: String? = nil
    ) {
        self.init(
            mode: mode.rawValue, channel: channel, source: source, inputID: inputID,
            inputName: inputName, firmware: firmware, note: note
        )
    }
}
