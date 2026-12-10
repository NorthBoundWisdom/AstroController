import ConsoleCoreMIDI
import ConsoleWorkspace
import Foundation
import SurfaceControlContracts

public protocol ConsoleSurfaceCLISpec {
    associatedtype Profile
    associatedtype Simulation: ConsoleSurfaceSimulationBackend
    associatedtype Hardware: ConsoleHardwareSurfaceBackend

    static var programName: String { get }
    static var serverVersion: String { get }
    static var deviceDisplayName: String { get }
    static var usage: String { get }
    static var defaultMode: String { get }
    static var defaultChannel: UInt8 { get }
    static var deviceMatcher: MIDIDeviceMatcher { get }

    static func makeProfile(mode: String, channel: UInt8) throws -> Profile
    static var defaultConfiguration: ConsoleConfiguration { get }
    static func decodeConfiguration(_ data: Data) throws -> ConsoleConfiguration
    static func makeSimulation(
        instanceID: String, epoch: String, profile: Profile, configuration: ConsoleConfiguration
    ) throws -> Simulation
    static func makeHardware(
        instanceID: String, epoch: String, profile: Profile, outputPolicyWrite: Bool,
        hardwareWriterID: String, remoteWriterID: String
    ) throws -> Hardware
}

public extension ConsoleSurfaceCLISpec {
    static var serverVersion: String { "0.1.0" }
    static var defaultChannel: UInt8 { 1 }
}

public struct ConsoleSurfaceParsedArgs: Equatable, Sendable {
    public let showHelp: Bool
    public let mode: String
    public let channel: UInt8
    public let configurationPath: String?
    public let writes: Bool
    public let admin: Bool
    public let inputID: Int32?
    public let outputID: Int32?
    public let modules: [ConsoleSimulationModule]

    public static func parse(
        _ rawArguments: [String],
        defaultMode: String,
        defaultChannel: UInt8
    ) throws -> Self {
        var arguments = rawArguments
        if arguments == ["--help"] {
            return Self(
                showHelp: true, mode: defaultMode, channel: defaultChannel, configurationPath: nil,
                writes: false, admin: false, inputID: nil, outputID: nil, modules: []
            )
        }
        var mode = defaultMode
        var channel = defaultChannel
        var configurationPath: String?
        var writes = false
        var admin = false
        var inputID: Int32?
        var outputID: Int32?
        var seen: Set<String> = []
        var modules: [ConsoleSimulationModule] = []
        while !arguments.isEmpty {
            let flag = arguments.removeFirst()
            guard seen.insert(flag).inserted else { throw ControlContractError("invalid_argument") }
            if let module = ConsoleSimulationModule(rawValue: flag) {
                modules.append(module)
                continue
            }
            switch flag {
            case "--write": writes = true
            case "--admin": admin = true
            case "--mode", "--channel", "--configuration", "--hardware-input", "--hardware-output":
                guard !arguments.isEmpty else { throw ControlContractError("invalid_argument") }
                let value = arguments.removeFirst()
                switch flag {
                case "--mode":
                    mode = value
                case "--channel":
                    guard let selected = UInt8(value) else { throw ControlContractError("invalid_argument") }
                    channel = selected
                case "--hardware-input", "--hardware-output":
                    guard let id = Int32(value), id != 0 else { throw ControlContractError("invalid_argument") }
                    if flag == "--hardware-input" { inputID = id } else { outputID = id }
                default:
                    configurationPath = value
                }
            default:
                throw ControlContractError("invalid_argument")
            }
        }
        guard writes || !admin, outputID == nil || inputID != nil else {
            throw ControlContractError("invalid_argument")
        }
        if inputID != nil {
            guard !admin, modules.isEmpty, configurationPath == nil, writes == (outputID != nil) else {
                throw ControlContractError("invalid_argument")
            }
            #if !canImport(CoreMIDI)
                throw ControlContractError("hardware_requires_macos")
            #endif
        }
        return Self(
            showHelp: false, mode: mode, channel: channel, configurationPath: configurationPath,
            writes: writes, admin: admin, inputID: inputID, outputID: outputID, modules: modules
        )
    }
}

public enum ConsoleSurfaceCLI {
    @MainActor
    public static func run<Spec: ConsoleSurfaceCLISpec>(
        _: Spec.Type,
        arguments: [String] = Array(CommandLine.arguments.dropFirst())
    ) -> Int32 {
        do {
            try execute(Spec.self, arguments: arguments)
            return 0
        } catch {
            FileHandle.standardError.write(Data(("\(Spec.programName): \(error)\n" + Spec.usage + "\n").utf8))
            return 2
        }
    }

    @MainActor
    private static func execute<Spec: ConsoleSurfaceCLISpec>(
        _: Spec.Type,
        arguments: [String]
    ) throws {
        let parsed = try ConsoleSurfaceParsedArgs.parse(
            arguments, defaultMode: Spec.defaultMode, defaultChannel: Spec.defaultChannel
        )
        if parsed.showHelp {
            FileHandle.standardError.write(Data((Spec.usage + "\n").utf8))
            return
        }
        let configuration: ConsoleConfiguration
        if let path = parsed.configurationPath {
            let file = try FileHandle(forReadingFrom: URL(fileURLWithPath: path))
            defer { try? file.close() }
            configuration = try Spec.decodeConfiguration(
                file.read(upToCount: ConsoleConfiguration.maximumBytes + 1) ?? Data()
            )
        } else {
            configuration = Spec.defaultConfiguration
        }
        let profile = try Spec.makeProfile(mode: parsed.mode, channel: parsed.channel)
        let simulation = try Spec.makeSimulation(
            instanceID: UUID().uuidString.lowercased(),
            epoch: UUID().uuidString.lowercased(),
            profile: profile,
            configuration: configuration
        )
        var server = ConsoleMCPStdioServer<Spec.Simulation, Spec.Hardware>(
            simulation: simulation,
            serverName: Spec.programName,
            serverVersion: Spec.serverVersion,
            deviceDisplayName: Spec.deviceDisplayName,
            writes: parsed.writes,
            admin: parsed.admin,
            modules: try ConsoleSimulationModules(parsed.modules)
        )
        let encoder = JSONEncoder()
        encoder.outputFormatting = [.sortedKeys]
        func handle(_ line: String) throws {
            guard let response = server.handle(line) else { return }
            var bytes = try encoder.encode(response)
            bytes.append(10)
            try FileHandle.standardOutput.write(contentsOf: bytes)
        }
        #if canImport(CoreMIDI)
            if let inputID = parsed.inputID {
                let hardwareSurface = try Spec.makeHardware(
                    instanceID: UUID().uuidString,
                    epoch: UUID().uuidString,
                    profile: profile,
                    outputPolicyWrite: parsed.outputID != nil,
                    hardwareWriterID: "hardware.input",
                    remoteWriterID: "hardware.stdio"
                )
                let hardware = try ConsoleHardwareSurfaceRuntime(
                    surface: hardwareSurface,
                    matcher: Spec.deviceMatcher,
                    clientName: Spec.programName,
                    inputID: inputID,
                    outputID: parsed.outputID
                )
                defer { hardware.stop() }
                server.hardware = hardware
                try runConsoleHardwareRequests(handle: handle, failure: { hardware.failure })
                return
            }
        #endif
        while let line = readLine() { try handle(line) }
    }
}
