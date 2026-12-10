import Foundation
import SurfaceDeviceContracts
import SurfacePluginContracts

public enum ConsoleWorkspaceError: Error, Equatable, LocalizedError, Sendable {
    case incompatibleConfiguration, invalidName, duplicateParameter, unknownParameter, invalidBinding, invalidProgram
    case invalidScene, missingEntry, fileTooLarge

    public var errorDescription: String? {
        switch self {
        case .incompatibleConfiguration: "配置文件格式或设备不兼容。"
        case .invalidName: "名称不能为空、过长或包含非法字符。"
        case .duplicateParameter: "参数标识重复。"
        case .unknownParameter: "引用了不存在的参数。"
        case .invalidBinding: "控件分配目标无效。"
        case .invalidProgram: "宏步骤无效。"
        case .invalidScene: "场景数据无效。"
        case .missingEntry: "找不到目标条目。"
        case .fileTooLarge: "配置文件过大。"
        }
    }
}

public enum ConsoleParameterAction: Equatable, Codable, Sendable {
    case set(ParameterID, Double)
    case step(ParameterID, Double)
    case toggle(ParameterID)
    case cycle(ParameterID, [Double])
    case resetGroup(String)

    public var parameterID: ParameterID? {
        switch self {
        case .set(let id, _), .step(let id, _), .toggle(let id), .cycle(let id, _): id
        case .resetGroup: nil
        }
    }
}

public enum ConsoleBinding: Equatable, Codable, Sendable {
    case parameter(ParameterID)
    case action(ConsoleParameterAction)
    case program(String)
    case agent(Int)
}

public struct ConsoleControlLabel: Equatable, Codable, Sendable {
    public var name: String
    public var color: ConsoleControlColor?
    public init(name: String, color: ConsoleControlColor? = nil) {
        self.name = name
        self.color = color
    }
}

public enum ConsoleControlColor: String, CaseIterable, Codable, Sendable {
    case red, orange, yellow, green, cyan, blue, purple, gray
}

/// Device-specific static workspace descriptor (device name, control IDs, fader scale, defaults).
public struct ConsoleWorkspaceProfile: Equatable, Sendable {
    public let deviceName: String
    public let valueControls: [String]
    public let triggerControls: [String]
    public let faderMaximum: Double
    public let standardParameters: [ParameterDefinition]
    public let standardBindings: [String: ConsoleBinding]

    public var controls: [String] { valueControls + triggerControls }

    public init(
        deviceName: String,
        valueControls: [String],
        triggerControls: [String],
        faderMaximum: Double,
        standardParameters: [ParameterDefinition],
        standardBindings: [String: ConsoleBinding]
    ) {
        self.deviceName = deviceName
        self.valueControls = valueControls
        self.triggerControls = triggerControls
        self.faderMaximum = faderMaximum
        self.standardParameters = standardParameters
        self.standardBindings = standardBindings
    }

    public var standardConfiguration: ConsoleConfiguration {
        ConsoleConfiguration(
            device: deviceName,
            parameters: standardParameters,
            bindings: standardBindings
        )
    }
}

public struct ConsoleConfiguration: Equatable, Codable, Sendable {
    public static let maximumBytes = 4 * 1024 * 1024
    public var version: Int = 1
    public var device: String
    public var parameters: [ParameterDefinition]
    public var bindings: [String: ConsoleBinding]
    public var labels: [String: ConsoleControlLabel]
    public var programs: [String: [ConsoleParameterAction]]
    public var scenes: [String: [ParameterID: Double]]

    public init(
        device: String,
        parameters: [ParameterDefinition] = [],
        bindings: [String: ConsoleBinding] = [:],
        labels: [String: ConsoleControlLabel] = [:],
        programs: [String: [ConsoleParameterAction]] = [:],
        scenes: [String: [ParameterID: Double]] = [:]
    ) {
        self.device = device
        self.parameters = parameters
        self.bindings = bindings
        self.labels = labels
        self.programs = programs
        self.scenes = scenes
    }

    public static func decode(_ data: Data, profile: ConsoleWorkspaceProfile) throws -> Self {
        guard data.count <= maximumBytes else { throw ConsoleWorkspaceError.fileTooLarge }
        let configuration = try JSONDecoder().decode(Self.self, from: data)
        try configuration.validate(against: profile)
        return configuration
    }

    public func validate(against profile: ConsoleWorkspaceProfile) throws {
        guard version == 1, device == profile.deviceName else {
            throw ConsoleWorkspaceError.incompatibleConfiguration
        }
        let ids = Set(parameters.map(\.id))
        guard ids.count == parameters.count else { throw ConsoleWorkspaceError.duplicateParameter }
        for (name, actions) in programs {
            guard Self.valid(name), (1 ... 64).contains(actions.count),
                  actions.allSatisfy({ valid($0, parameters: ids) })
            else {
                throw ConsoleWorkspaceError.invalidProgram
            }
        }
        for (control, binding) in bindings {
            switch binding {
            case .parameter(let id):
                guard profile.valueControls.contains(control), ids.contains(id) else {
                    throw ConsoleWorkspaceError.invalidBinding
                }
            case .action(let action):
                guard profile.triggerControls.contains(control), valid(action, parameters: ids) else {
                    throw ConsoleWorkspaceError.invalidBinding
                }
            case .program(let name):
                guard profile.triggerControls.contains(control), programs[name] != nil else {
                    throw ConsoleWorkspaceError.invalidBinding
                }
            case .agent(let slot):
                guard profile.triggerControls.contains(control), (1 ... 8).contains(slot) else {
                    throw ConsoleWorkspaceError.invalidBinding
                }
            }
        }
        guard labels.allSatisfy({ profile.controls.contains($0.key) && Self.valid($0.value.name) }) else {
            throw ConsoleWorkspaceError.invalidBinding
        }
        for (name, values) in scenes {
            guard Self.valid(name), values.allSatisfy({ ids.contains($0.key) && $0.value.isFinite }) else {
                throw ConsoleWorkspaceError.invalidScene
            }
        }
    }

    private func valid(_ action: ConsoleParameterAction, parameters ids: Set<ParameterID>) -> Bool {
        if let id = action.parameterID, !ids.contains(id) { return false }
        switch action {
        case .set(_, let value), .step(_, let value): return value.isFinite
        case .toggle: return true
        case .cycle(_, let values): return (2 ... 64).contains(values.count) && values.allSatisfy(\.isFinite)
        case .resetGroup(let group): return !group.isEmpty && parameters.contains { $0.group == group }
        }
    }

    public static func valid(_ name: String) -> Bool {
        let trimmed = name.trimmingCharacters(in: .whitespacesAndNewlines)
        return trimmed == name && (1 ... 64).contains(name.count)
            && !name.unicodeScalars.contains { CharacterSet.controlCharacters.contains($0) }
    }
}

/// Entirely host-side values. A binding, scene, or program never expresses an actuator command.
public struct ConsoleWorkspace: Sendable {
    public let profile: ConsoleWorkspaceProfile
    public private(set) var configuration: ConsoleConfiguration
    public private(set) var values: [ParameterID: Double]
    private var undoStack: [[ParameterID: Double]] = []
    private var redoStack: [[ParameterID: Double]] = []
    private var previousControl: String?

    public init(
        profile: ConsoleWorkspaceProfile,
        configuration: ConsoleConfiguration? = nil,
        savedValues: [ParameterID: Double] = [:]
    ) throws {
        let resolved = configuration ?? profile.standardConfiguration
        try resolved.validate(against: profile)
        self.profile = profile
        self.configuration = resolved
        guard Set(savedValues.keys).isSubset(of: Set(resolved.parameters.map(\.id))) else {
            throw ConsoleWorkspaceError.unknownParameter
        }
        values = try Self.canonicalValues(resolved, preferred: savedValues)
    }

    public var canUndo: Bool { !undoStack.isEmpty }
    public var canRedo: Bool { !redoStack.isEmpty }

    public func definition(_ id: ParameterID) -> ParameterDefinition? {
        configuration.parameters.first { $0.id == id }
    }

    public mutating func apply(_ configuration: ConsoleConfiguration, preserveValues: Bool) throws {
        try configuration.validate(against: profile)
        let next = try Self.canonicalValues(configuration, preferred: preserveValues ? values : [:])
        self.configuration = configuration
        values = next
        undoStack = []
        redoStack = []
        previousControl = nil
    }

    public mutating func set(_ id: ParameterID, to raw: Double) throws {
        try inputValue(id, value: raw, element: nil)
    }

    /// Apply all steps on a candidate state. Even very large or nonfinite inputs cannot commit a partial macro.
    public mutating func run(_ actions: [ConsoleParameterAction]) throws {
        guard (1 ... 64).contains(actions.count) else { throw ConsoleWorkspaceError.invalidProgram }
        var next = values
        for action in actions { try apply(action, to: &next) }
        commit(next)
    }

    public mutating func runProgram(named name: String) throws {
        guard let actions = configuration.programs[name] else { throw ConsoleWorkspaceError.missingEntry }
        try run(actions)
    }

    public mutating func saveScene(named name: String) throws {
        guard ConsoleConfiguration.valid(name) else { throw ConsoleWorkspaceError.invalidName }
        configuration.scenes[name] = values
    }

    public mutating func recallScene(named name: String) throws {
        guard let scene = configuration.scenes[name] else { throw ConsoleWorkspaceError.missingEntry }
        commit(try Self.canonicalValues(configuration, preferred: values.merging(scene) { _, scene in scene }))
    }

    public mutating func removeScene(named name: String) { configuration.scenes.removeValue(forKey: name) }

    public mutating func endInputGroup() { previousControl = nil }

    public mutating func undo() {
        guard let previous = undoStack.popLast() else { return }
        redoStack.append(values)
        values = previous
        previousControl = nil
    }

    public mutating func redo() {
        guard let next = redoStack.popLast() else { return }
        undoStack.append(values)
        values = next
        previousControl = nil
    }

    /// Accept a decoded input event. The caller filters button repeats and untrusted fader movement.
    /// Agent actions are returned to the existing plugin host.
    public mutating func receive(_ event: DeviceInputEvent) throws -> Int? {
        guard let binding = configuration.bindings[event.elementID] else { return nil }
        switch (binding, event.kind, event.value) {
        case (.parameter(let id), .absolute, .number(let raw)):
            guard let definition = definition(id) else { throw ConsoleWorkspaceError.unknownParameter }
            let fullScale = profile.faderMaximum
            let scaled =
                raw >= fullScale
                    ? definition.maximum
                    : definition.minimum + (definition.maximum - definition.minimum) * (raw / fullScale)
            try inputValue(id, value: scaled, element: event.elementID)
        case (.parameter(let id), .relative, .number(let delta)):
            guard let definition = definition(id), let current = values[id] else {
                throw ConsoleWorkspaceError.unknownParameter
            }
            let step = definition.step ?? (definition.maximum - definition.minimum) / 127
            let target =
                definition.kind == .toggle
                    ? (delta > 0 ? definition.maximum : definition.minimum)
                    : (current + step * delta)
            try inputValue(id, value: target, element: event.elementID)
        case (.action(let action), .press, _): try run([action])
        case (.program(let name), .press, _): try runProgram(named: name)
        case (.agent(let slot), .press, _): return slot
        default: break
        }
        return nil
    }

    private mutating func inputValue(_ id: ParameterID, value: Double, element: String?) throws {
        guard let definition = definition(id) else { throw ConsoleWorkspaceError.unknownParameter }
        var next = values
        next[id] = try definition.clamp(value)
        commit(next, coalescing: element)
    }

    private func apply(_ action: ConsoleParameterAction, to next: inout [ParameterID: Double]) throws {
        if case .resetGroup(let group) = action {
            let members = configuration.parameters.filter { $0.group == group }
            guard !members.isEmpty else { throw ConsoleWorkspaceError.invalidProgram }
            for definition in members { next[definition.id] = try definition.clamp(definition.defaultValue) }
            return
        }
        guard let id = action.parameterID, let definition = definition(id), let current = next[id] else {
            throw ConsoleWorkspaceError.unknownParameter
        }
        let value: Double
        switch action {
        case .set(_, let target): value = target
        case .step(_, let delta): value = current + delta
        case .toggle: value = current >= definition.midpoint ? definition.minimum : definition.maximum
        case .cycle(_, let options):
            guard (2 ... 64).contains(options.count) else { throw ConsoleWorkspaceError.invalidProgram }
            let canonical = try options.map(definition.clamp)
            value = canonical.firstIndex(of: current).map { canonical[($0 + 1) % canonical.count] } ?? canonical[0]
        case .resetGroup: return
        }
        next[id] = try definition.clamp(value)
    }

    private mutating func commit(_ next: [ParameterID: Double], coalescing element: String? = nil) {
        guard next != values else { return }
        if element == nil || element != previousControl {
            undoStack.append(values)
            if undoStack.count > 64 { undoStack.removeFirst() }
        }
        redoStack = []
        previousControl = element
        values = next
    }

    private static func canonicalValues(_ configuration: ConsoleConfiguration, preferred: [ParameterID: Double])
        throws
        -> [ParameterID: Double]
    {
        var result: [ParameterID: Double] = [:]
        for definition in configuration.parameters {
            result[definition.id] = try definition.clamp(preferred[definition.id] ?? definition.defaultValue)
        }
        return result
    }
}
