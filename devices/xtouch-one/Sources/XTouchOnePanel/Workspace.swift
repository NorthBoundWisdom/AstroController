import ConsoleWorkspace
import Foundation
import SurfacePluginContracts

public typealias XTouchOneWorkspaceError = ConsoleWorkspaceError
public typealias XTouchOneParameterAction = ConsoleParameterAction
public typealias XTouchOneBinding = ConsoleBinding
public typealias XTouchOneControlLabel = ConsoleControlLabel
public typealias XTouchOneControlColor = ConsoleControlColor
public typealias XTouchOneConfiguration = ConsoleConfiguration
public typealias XTouchOneWorkspace = ConsoleWorkspace

public enum XTouchOneWorkspaceProfile {
    public static let profile = ConsoleWorkspaceProfile(
        deviceName: "X-TOUCH ONE",
        valueControls: ["fader", "encoder.turn", "jog"],
        triggerControls: (0 ... 34).map { "button.\($0)" } + ["foot-switch"],
        faderMaximum: 127,
        standardParameters: zip(["level", "encoder", "jog"] as [ParameterID], ["推子", "编码器", "拨轮"]).map { id, name in
            try! ParameterDefinition(
                id: id, nameKey: name, group: "主控", minimum: 0, maximum: 127, defaultValue: 0, step: 1
            )
        },
        standardBindings: [
            "fader": .parameter("level"),
            "encoder.turn": .parameter("encoder"),
            "jog": .parameter("jog")
        ]
    )
}

extension ConsoleConfiguration {
    public static var deviceName: String { XTouchOneWorkspaceProfile.profile.deviceName }
    public static var standard: Self { XTouchOneWorkspaceProfile.profile.standardConfiguration }
    public func validate() throws { try validate(against: XTouchOneWorkspaceProfile.profile) }
    public static func decode(_ data: Data) throws -> Self {
        try decode(data, profile: XTouchOneWorkspaceProfile.profile)
    }
}

extension ConsoleWorkspace {
    public init(
        configuration: ConsoleConfiguration = XTouchOneWorkspaceProfile.profile.standardConfiguration,
        savedValues: [ParameterID: Double] = [:]
    ) throws {
        try self.init(
            profile: XTouchOneWorkspaceProfile.profile, configuration: configuration, savedValues: savedValues
        )
    }
}
