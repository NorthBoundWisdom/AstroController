import ConsoleWorkspace
import FaderPortAdapter
import Foundation
import SurfacePluginContracts

public typealias FaderPortWorkspaceError = ConsoleWorkspaceError
public typealias FaderPortParameterAction = ConsoleParameterAction
public typealias FaderPortBinding = ConsoleBinding
public typealias FaderPortControlLabel = ConsoleControlLabel
public typealias FaderPortControlColor = ConsoleControlColor
public typealias FaderPortConfiguration = ConsoleConfiguration
public typealias FaderPortWorkspace = ConsoleWorkspace

public enum FaderPortWorkspaceProfile {
    public static let profile = ConsoleWorkspaceProfile(
        deviceName: "PRESONUS FADERPORT",
        valueControls: ["fader", "encoder.turn"],
        triggerControls: FaderPortButton.allCases.map(\.elementID) + ["foot-switch"],
        faderMaximum: Double(FaderPortMIDIProfile.faderMaximum),
        standardParameters: [
            try! ParameterDefinition(
                id: "level", nameKey: "推子", group: "主控", minimum: 0,
                maximum: Double(FaderPortMIDIProfile.faderMaximum), defaultValue: 0, step: 1
            ),
            try! ParameterDefinition(
                id: "encoder", nameKey: "编码器", group: "主控", minimum: 0, maximum: 127, defaultValue: 0, step: 1
            )
        ],
        standardBindings: [
            "fader": .parameter("level"),
            "encoder.turn": .parameter("encoder")
        ]
    )
}

extension ConsoleConfiguration {
    public static var deviceName: String { FaderPortWorkspaceProfile.profile.deviceName }
    public static var standard: Self { FaderPortWorkspaceProfile.profile.standardConfiguration }
    public func validate() throws { try validate(against: FaderPortWorkspaceProfile.profile) }
    public static func decode(_ data: Data) throws -> Self {
        try decode(data, profile: FaderPortWorkspaceProfile.profile)
    }
}

extension ConsoleWorkspace {
    public init(
        configuration: ConsoleConfiguration = FaderPortWorkspaceProfile.profile.standardConfiguration,
        savedValues: [ParameterID: Double] = [:]
    ) throws {
        try self.init(
            profile: FaderPortWorkspaceProfile.profile, configuration: configuration, savedValues: savedValues
        )
    }
}
