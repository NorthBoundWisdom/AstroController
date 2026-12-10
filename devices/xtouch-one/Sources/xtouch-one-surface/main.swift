import ConsoleCoreMIDI
import ConsoleSurfaceHost
import ConsoleWorkspace
import Foundation
import SurfaceControlContracts
import SurfaceFeedbackPlanning
import XTouchOneAdapter
import XTouchOnePanel
import XTouchOneSurface

extension XTouchOneSurfaceSimulation: ConsoleSurfaceSimulationBackend {}

extension XTouchOneHardwareSurface: ConsoleHardwareSurfaceBackend {
    public mutating func transition(
        epoch: String, inputID: String, outputID: String, deviceID: String, at time: Double
    ) throws {
        let route = try XTouchOneRoute(
            inputID: inputID, outputID: outputID, deviceID: deviceID, transportOrigin: .physicalUSB
        )
        try transition(epoch: epoch, route: route, at: time)
    }

    public mutating func disconnect(epoch: String, at time: Double) throws {
        try transition(epoch: epoch, route: nil, at: time)
    }

    public func sendBytes(_ send: XTouchOneSend) -> [UInt8] { send.bytes }

    public mutating func issueDisplay(_ update: ControlFeedback, allowed: Bool,
                                      at time: Double) throws -> XTouchOneSend
    {
        try issueDisplay(update, allowed: allowed, at: time, writerID: nil)
    }

    public mutating func completeDisplay(
        _ send: XTouchOneSend, for update: ControlFeedback, result: FeedbackAttemptResult, at time: Double
    ) throws -> ControlEvent {
        try completeDisplay(send, for: update, result: result, at: time, writerID: nil)
    }
}

private enum XTouchOneSurfaceCLISpec: ConsoleSurfaceCLISpec {
    static let programName = "xtouch-one-surface"
    static let deviceDisplayName = "X-Touch One"
    static let usage =
        "usage: xtouch-one-surface [--mode Midi|MidiRel|CChg|CChgRel] [--channel 1-16] [--configuration <json>] [--write [--admin]] [--agent-sim] [--robot-sim] [--chassis-sim] [--output-sim] [--hardware-input <id> [--hardware-output <id> --write]]"
    static let defaultMode = XTouchOneMIDIMode.midi.rawValue
    static let deviceMatcher = MIDIDeviceMatcher(manufacturer: "Behringer", models: ["X-Touch One"])
    static var defaultConfiguration: ConsoleConfiguration { .standard }

    static func makeProfile(mode: String, channel: UInt8) throws -> XTouchOneMIDIProfile {
        guard let selected = XTouchOneMIDIMode(rawValue: mode) else {
            throw ControlContractError("invalid_argument")
        }
        return try XTouchOneMIDIProfile(mode: selected, channel: channel)
    }

    static func decodeConfiguration(_ data: Data) throws -> ConsoleConfiguration {
        try XTouchOneConfiguration.decode(data)
    }

    static func makeSimulation(
        instanceID: String, epoch: String, profile: XTouchOneMIDIProfile, configuration: ConsoleConfiguration
    ) throws -> XTouchOneSurfaceSimulation {
        try XTouchOneSurfaceSimulation(
            instanceID: instanceID, epoch: epoch, profile: profile, configuration: configuration
        )
    }

    static func makeHardware(
        instanceID: String, epoch: String, profile: XTouchOneMIDIProfile, outputPolicyWrite: Bool,
        hardwareWriterID: String, remoteWriterID: String
    ) throws -> XTouchOneHardwareSurface {
        try XTouchOneHardwareSurface(
            instanceID: instanceID, epoch: epoch, profile: profile,
            displayRate: XTouchOneConsole.hardwareDisplayRate,
            outputPolicy: outputPolicyWrite ? .write : .observe,
            hardwareWriterID: hardwareWriterID, remoteWriterID: remoteWriterID
        )
    }
}

exit(ConsoleSurfaceCLI.run(XTouchOneSurfaceCLISpec.self))
