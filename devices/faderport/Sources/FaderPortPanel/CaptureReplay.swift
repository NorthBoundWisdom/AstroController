import FaderPortAdapter
import FaderPortCapture
import SurfaceFeedbackPlanning

/// Imports only the input stream into an isolated, deterministic console.
public struct FaderPortCaptureReplay: Sendable {
    public private(set) var console: FaderPortConsole
    public private(set) var replayedMessages = 0
    public var reportedPosition: UInt16? {
        guard case .number(let value)? = (try? console.session.observation(of: .faderPosition, at: 0))?.value else {
            return nil
        }
        return UInt16(min(max(value, 0), Double(FaderPortMIDIProfile.faderMaximum)))
    }

    public init(_ capture: FaderPortCapture, workspace: FaderPortWorkspace? = nil) throws {
        let profile = try capture.header.profile()
        console = try FaderPortConsole(
            link: .mock, profile: profile, displayRate: .unlimited, outputPolicy: .observe,
            mechanismPolicy: .disabled, demoLinks: false, workspace: workspace
        )
        let review = try FaderPortCaptureReview(capture)
        guard review.problems.isEmpty else {
            throw FaderPortCaptureError.invalidHeader("cannot replay a damaged timeline")
        }
        var framer = FaderPortMIDIFramer()
        var generation: UInt64?
        for record in capture.records {
            if generation != record.generation {
                framer.reset()
                try console.detach(at: record.at)
                try console.attach(FaderPortConsole.mockRoute, at: record.at)
                generation = record.generation
            }
            switch record.content {
            case .input(let bytes) where console.session.isConnected:
                for message in framer.feed(bytes) {
                    try console.receive(message, at: record.at)
                    replayedMessages += 1
                }
            case .input, .output: break
            case .disconnected:
                framer.reset()
                try console.detach(at: record.at)
            case .connected:
                try console.attach(FaderPortConsole.mockRoute, at: record.at)
            }
        }
    }
}
