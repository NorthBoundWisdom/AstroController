import FaderPortAdapter
import Foundation
import SurfaceDeviceContracts
import SurfacePluginContracts

public enum FaderPortWorkspaceError: Error, Equatable, LocalizedError, Sendable {
    case incompatibleConfiguration, invalidName, duplicateParameter, unknownParameter, invalidBinding, invalidProgram
    case invalidScene, missingEntry, fileTooLarge

    public var errorDescription: String? {
        switch self {
        case .incompatibleConfiguration: "配置的版本或设备型号不匹配。"
        case .invalidName: "请输入名称。"
        case .duplicateParameter: "参数 ID 重复。"
        case .unknownParameter: "参数不存在。"
        case .invalidBinding: "此控件和分配方式无法配对。"
        case .invalidProgram: "宏或按键操作中有无效的步骤。"
        case .invalidScene: "场景包含无效的参数值。"
        case .missingEntry: "找不到所选条目。"
        case .fileTooLarge: "配置文件超过 4 MiB。"
        }
    }
}

public enum FaderPortParameterAction: Equatable, Codable, Sendable {
    case set(ParameterID, Double)
    case step(ParameterID, Double)
    case toggle(ParameterID)
    case cycle(ParameterID, [Double])
    case resetGroup(String)

    var parameterID: ParameterID? {
        switch self {
        case .set(let id, _), .step(let id, _), .toggle(let id), .cycle(let id, _): id
        case .resetGroup: nil
        }
    }
}

public enum FaderPortBinding: Equatable, Codable, Sendable {
    case parameter(ParameterID)
    case action(FaderPortParameterAction)
    case program(String)
    case agent(Int)
}

public struct FaderPortControlLabel: Equatable, Codable, Sendable {
    public var name: String
    public var color: FaderPortControlColor?
    public init(name: String, color: FaderPortControlColor? = nil) {
        self.name = name
        self.color = color
    }
}

public enum FaderPortControlColor: String, CaseIterable, Codable, Sendable {
    case red, orange, yellow, green, cyan, blue, purple, gray
}

public struct FaderPortConfiguration: Equatable, Codable, Sendable {
    public static let maximumBytes = 4 * 1024 * 1024
    public static let deviceName = "PRESONUS FADERPORT"
    public var version: Int = 1
    public var device: String = Self.deviceName
    public var parameters: [ParameterDefinition]
    public var bindings: [String: FaderPortBinding]
    public var labels: [String: FaderPortControlLabel]
    public var programs: [String: [FaderPortParameterAction]]
    public var scenes: [String: [ParameterID: Double]]

    public init(
        parameters: [ParameterDefinition] = [], bindings: [String: FaderPortBinding] = [:],
        labels: [String: FaderPortControlLabel] = [:], programs: [String: [FaderPortParameterAction]] = [:],
        scenes: [String: [ParameterID: Double]] = [:]
    ) {
        self.parameters = parameters
        self.bindings = bindings
        self.labels = labels
        self.programs = programs
        self.scenes = scenes
    }

    public static var standard: Self {
        let level = try! ParameterDefinition(
            id: "level", nameKey: "推子", group: "主控", minimum: 0,
            maximum: Double(FaderPortMIDIProfile.faderMaximum), defaultValue: 0, step: 1)
        let encoder = try! ParameterDefinition(
            id: "encoder", nameKey: "编码器", group: "主控", minimum: 0, maximum: 127, defaultValue: 0, step: 1)
        return Self(
            parameters: [level, encoder],
            bindings: [
                "fader": .parameter("level"),
                "encoder.turn": .parameter("encoder"),
            ])
    }

    public static let valueControls = ["fader", "encoder.turn"]
    public static var triggerControls: [String] { FaderPortButton.allCases.map(\.elementID) + ["foot-switch"] }
    public static var controls: [String] { valueControls + triggerControls }

    public static func decode(_ data: Data) throws -> Self {
        guard data.count <= maximumBytes else { throw FaderPortWorkspaceError.fileTooLarge }
        let configuration = try JSONDecoder().decode(Self.self, from: data)
        try configuration.validate()
        return configuration
    }

    public func validate() throws {
        guard version == 1, device == Self.deviceName else { throw FaderPortWorkspaceError.incompatibleConfiguration }
        let ids = Set(parameters.map(\.id))
        guard ids.count == parameters.count else { throw FaderPortWorkspaceError.duplicateParameter }
        for (name, actions) in programs {
            guard Self.valid(name), (1...64).contains(actions.count),
                actions.allSatisfy({ valid($0, parameters: ids) })
            else { throw FaderPortWorkspaceError.invalidProgram }
        }
        for (control, binding) in bindings {
            switch binding {
            case .parameter(let id):
                guard Self.valueControls.contains(control), ids.contains(id) else {
                    throw FaderPortWorkspaceError.invalidBinding
                }
            case .action(let action):
                guard Self.triggerControls.contains(control), valid(action, parameters: ids) else {
                    throw FaderPortWorkspaceError.invalidBinding
                }
            case .program(let name):
                guard Self.triggerControls.contains(control), programs[name] != nil else {
                    throw FaderPortWorkspaceError.invalidBinding
                }
            case .agent(let slot):
                guard Self.triggerControls.contains(control), (1...8).contains(slot) else {
                    throw FaderPortWorkspaceError.invalidBinding
                }
            }
        }
        guard labels.allSatisfy({ Self.controls.contains($0.key) && Self.valid($0.value.name) }) else {
            throw FaderPortWorkspaceError.invalidBinding
        }
        for (name, values) in scenes {
            guard Self.valid(name), values.allSatisfy({ ids.contains($0.key) && $0.value.isFinite }) else {
                throw FaderPortWorkspaceError.invalidScene
            }
        }
    }

    private func valid(_ action: FaderPortParameterAction, parameters ids: Set<ParameterID>) -> Bool {
        if let id = action.parameterID, !ids.contains(id) { return false }
        switch action {
        case .set(_, let value), .step(_, let value): return value.isFinite
        case .toggle: return true
        case .cycle(_, let values): return (2...64).contains(values.count) && values.allSatisfy(\.isFinite)
        case .resetGroup(let group): return parameters.contains { $0.group == group }
        }
    }

    static func valid(_ name: String) -> Bool { !name.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty }
}

/// Entirely host-side values. A binding, scene, or program never expresses an actuator command.
public struct FaderPortWorkspace: Sendable {
    public private(set) var configuration: FaderPortConfiguration
    public private(set) var values: [ParameterID: Double]
    private var undoStack: [[ParameterID: Double]] = []
    private var redoStack: [[ParameterID: Double]] = []
    private var previousControl: String?

    public init(configuration: FaderPortConfiguration = .standard, savedValues: [ParameterID: Double] = [:]) throws {
        try configuration.validate()
        self.configuration = configuration
        guard Set(savedValues.keys).isSubset(of: Set(configuration.parameters.map(\.id))) else {
            throw FaderPortWorkspaceError.unknownParameter
        }
        values = try Self.canonicalValues(configuration, preferred: savedValues)
    }

    public var canUndo: Bool { !undoStack.isEmpty }
    public var canRedo: Bool { !redoStack.isEmpty }
    public mutating func endInputGroup() { previousControl = nil }

    public func definition(_ id: ParameterID) -> ParameterDefinition? { configuration.parameters.first { $0.id == id } }

    public mutating func apply(_ configuration: FaderPortConfiguration, preserveValues: Bool) throws {
        try configuration.validate()
        let next = try Self.canonicalValues(configuration, preferred: preserveValues ? values : [:])
        self.configuration = configuration
        values = next
        undoStack = []
        redoStack = []
        previousControl = nil
    }

    public mutating func set(_ id: ParameterID, to value: Double) throws {
        try run([.set(id, value)])
    }

    /// Apply all steps on a candidate state. Even very large or nonfinite inputs cannot commit a partial macro.
    public mutating func run(_ actions: [FaderPortParameterAction]) throws {
        guard (1...64).contains(actions.count) else { throw FaderPortWorkspaceError.invalidProgram }
        var next = values
        for action in actions { try apply(action, to: &next) }
        commit(next)
    }

    public mutating func runProgram(named name: String) throws {
        guard let actions = configuration.programs[name] else { throw FaderPortWorkspaceError.missingEntry }
        try run(actions)
    }

    public mutating func saveScene(named name: String) throws {
        guard FaderPortConfiguration.valid(name) else { throw FaderPortWorkspaceError.invalidName }
        configuration.scenes[name] = values
    }

    public mutating func recallScene(named name: String) throws {
        guard let scene = configuration.scenes[name] else { throw FaderPortWorkspaceError.missingEntry }
        commit(try Self.canonicalValues(configuration, preferred: values.merging(scene) { _, scene in scene }))
    }

    public mutating func removeScene(named name: String) { configuration.scenes.removeValue(forKey: name) }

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

    /// Accept a decoded FaderPort input. The caller filters button repeats and untrusted fader movement.
    /// Agent actions are returned to the existing plugin host.
    public mutating func receive(_ event: DeviceInputEvent) throws -> Int? {
        guard let binding = configuration.bindings[event.elementID] else { return nil }
        switch (binding, event.kind, event.value) {
        case (.parameter(let id), .absolute, .number(let raw)):
            guard let definition = definition(id) else { throw FaderPortWorkspaceError.unknownParameter }
            let fullScale = Double(FaderPortMIDIProfile.faderMaximum)
            let scaled =
                raw >= fullScale
                ? definition.maximum
                : definition.minimum + (definition.maximum - definition.minimum) * (raw / fullScale)
            try inputValue(id, value: scaled, element: event.elementID)
        case (.parameter(let id), .relative, .number(let delta)):
            guard let definition = definition(id), let current = values[id] else {
                throw FaderPortWorkspaceError.unknownParameter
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

    private mutating func inputValue(_ id: ParameterID, value: Double, element: String) throws {
        var next = values
        try apply(.set(id, value), to: &next)
        commit(next, coalescing: element)
    }

    private func apply(_ action: FaderPortParameterAction, to next: inout [ParameterID: Double]) throws {
        if case .resetGroup(let group) = action {
            let members = configuration.parameters.filter { $0.group == group }
            guard !members.isEmpty else { throw FaderPortWorkspaceError.invalidProgram }
            for definition in members { next[definition.id] = try definition.clamp(definition.defaultValue) }
            return
        }
        guard let id = action.parameterID, let definition = definition(id), let current = next[id] else {
            throw FaderPortWorkspaceError.unknownParameter
        }
        let value: Double
        switch action {
        case .set(_, let target): value = target
        case .step(_, let delta): value = current + delta
        case .toggle: value = current >= definition.midpoint ? definition.minimum : definition.maximum
        case .cycle(_, let options):
            guard (2...64).contains(options.count) else { throw FaderPortWorkspaceError.invalidProgram }
            let canonical = try options.map(definition.clamp)
            value = canonical.firstIndex(of: current).map { canonical[($0 + 1) % canonical.count] } ?? canonical[0]
        case .resetGroup: return
        }
        next[id] = try definition.clamp(value)
    }

    private mutating func commit(_ next: [ParameterID: Double], coalescing element: String? = nil) {
        guard next != values else { return }
        if element == nil || previousControl != element {
            undoStack.append(values)
            if undoStack.count > 50 { undoStack.removeFirst() }
        }
        redoStack.removeAll()
        previousControl = element
        values = next
    }

    private static func canonicalValues(_ configuration: FaderPortConfiguration, preferred: [ParameterID: Double])
        throws
        -> [ParameterID: Double]
    {
        try Dictionary(
            uniqueKeysWithValues: configuration.parameters.map {
                ($0.id, try $0.clamp(preferred[$0.id] ?? $0.defaultValue))
            })
    }
}
