import ConsoleCoreMIDI
import ConsoleSurfaceHost
import ConsoleWorkspace
import FaderPortAdapter
import FaderPortPanel
import FaderPortSurface
import Foundation
import SurfaceControlContracts
import SurfaceFeedbackPlanning

extension FaderPortSurfaceSimulation: ConsoleSurfaceSimulationBackend {}

extension FaderPortHardwareSurface: ConsoleHardwareSurfaceBackend {
    public mutating func transition(
        epoch: String, inputID: String, outputID: String, deviceID: String, at time: Double
    ) throws {
        let route = try FaderPortRoute(
            inputID: inputID, outputID: outputID, deviceID: deviceID, transportOrigin: .physicalUSB
        )
        try transition(epoch: epoch, route: route, at: time)
    }

    public mutating func disconnect(epoch: String, at time: Double) throws {
        try transition(epoch: epoch, route: nil, at: time)
    }

    public func sendBytes(_ send: FaderPortSend) -> [UInt8] { send.bytes }

    public mutating func issueDisplay(_ update: ControlFeedback, allowed: Bool,
                                      at time: Double) throws -> FaderPortSend
    {
        try issueDisplay(update, allowed: allowed, at: time, writerID: nil)
    }

    public mutating func completeDisplay(
        _ send: FaderPortSend, for update: ControlFeedback, result: FeedbackAttemptResult, at time: Double
    ) throws -> ControlEvent {
        try completeDisplay(send, for: update, result: result, at: time, writerID: nil)
    }
}

private enum FaderPortSurfaceCLISpec: ConsoleSurfaceCLISpec {
    static let programName = "faderport-surface"
    static let deviceDisplayName = "PreSonus FaderPort"
    static let usage =
        "usage: faderport-surface [--mode Native|MCU] [--channel 1] [--configuration <json>] [--write [--admin]] [--agent-sim] [--robot-sim] [--chassis-sim] [--output-sim] [--hardware-input <id> [--hardware-output <id> --write]]"
    static let defaultMode = FaderPortMIDIMode.native.rawValue
    static let deviceMatcher = MIDIDeviceMatcher(manufacturer: "PreSonus", models: ["PreSonus FP2", "FaderPort"])
    static var defaultConfiguration: ConsoleConfiguration { .standard }

    static func makeProfile(mode: String, channel: UInt8) throws -> FaderPortMIDIProfile {
        guard let selected = FaderPortMIDIMode(rawValue: mode) else {
            throw ControlContractError("invalid_argument")
        }
        return try FaderPortMIDIProfile(mode: selected, channel: channel)
    }

    static func decodeConfiguration(_ data: Data) throws -> ConsoleConfiguration {
        try FaderPortConfiguration.decode(data)
    }

    static func makeSimulation(
        instanceID: String, epoch: String, profile: FaderPortMIDIProfile, configuration: ConsoleConfiguration
    ) throws -> FaderPortSurfaceSimulation {
        try FaderPortSurfaceSimulation(
            instanceID: instanceID, epoch: epoch, profile: profile, configuration: configuration
        )
    }

    static func makeHardware(
        instanceID: String, epoch: String, profile: FaderPortMIDIProfile, outputPolicyWrite: Bool,
        hardwareWriterID: String, remoteWriterID: String
    ) throws -> FaderPortHardwareSurface {
        try FaderPortHardwareSurface(
            instanceID: instanceID, epoch: epoch, profile: profile,
            displayRate: FaderPortConsole.hardwareDisplayRate,
            outputPolicy: outputPolicyWrite ? .write : .observe,
            hardwareWriterID: hardwareWriterID, remoteWriterID: remoteWriterID
        )
    }
}

exit(ConsoleSurfaceCLI.run(FaderPortSurfaceCLISpec.self))
