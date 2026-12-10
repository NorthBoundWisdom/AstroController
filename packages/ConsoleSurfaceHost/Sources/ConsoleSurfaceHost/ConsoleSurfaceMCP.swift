import Foundation
import RemoteToolContracts
import SurfaceControlContracts
import SurfaceFeedbackPlanning
import SurfacePluginContracts

public protocol ConsoleSurfaceSimulationBackend {
    var controls: SurfaceControlSession { get }
    mutating func expireHolds(at time: Double) throws
    mutating func input(_ input: ControlInput, at time: Double) throws -> ControlEvent
    mutating func feedback(_ feedback: ControlFeedback, at time: Double) throws -> ControlEvent
    mutating func renew(_ request: ControlRenew, at time: Double) throws -> ControlRenewResult
    mutating func reset(expected: ControlExpected, sequence: String, newEpoch: String) throws
}

public protocol ConsoleHardwareSurfaceBackend {
    associatedtype DisplaySend
    var controls: SurfaceControlSession { get }
    mutating func transition(
        epoch: String, inputID: String, outputID: String, deviceID: String, at time: Double
    ) throws
    mutating func disconnect(epoch: String, at time: Double) throws
    @discardableResult
    mutating func receive(_ message: [UInt8], at time: Double) throws -> ControlEvent?
    mutating func issueDisplay(_ update: ControlFeedback, allowed: Bool, at time: Double) throws -> DisplaySend
    func sendBytes(_ send: DisplaySend) -> [UInt8]
    func preflight(_ send: DisplaySend) -> FeedbackPreflight
    @discardableResult
    mutating func completeDisplay(
        _ send: DisplaySend, for update: ControlFeedback, result: FeedbackAttemptResult, at time: Double
    ) throws -> ControlEvent
}

@MainActor
public struct ConsoleMCPStdioServer<
    Simulation: ConsoleSurfaceSimulationBackend,
    Hardware: ConsoleHardwareSurfaceBackend
> {
    public var simulation: Simulation
    public let serverName: String
    public let serverVersion: String
    public let deviceDisplayName: String
    public let writes: Bool
    public let admin: Bool
    public var modules: ConsoleSimulationModules
    #if canImport(CoreMIDI)
        public var hardware: ConsoleHardwareSurfaceRuntime<Hardware>?
    #endif
    private let start = ProcessInfo.processInfo.systemUptime
    private var initialized = false
    private var ready = false

    public init(
        simulation: Simulation,
        serverName: String,
        serverVersion: String = "0.1.0",
        deviceDisplayName: String,
        writes: Bool,
        admin: Bool,
        modules: ConsoleSimulationModules
    ) {
        self.simulation = simulation
        self.serverName = serverName
        self.serverVersion = serverVersion
        self.deviceDisplayName = deviceDisplayName
        self.writes = writes
        self.admin = admin
        self.modules = modules
    }

    private var isHardware: Bool {
        #if canImport(CoreMIDI)
            hardware != nil
        #else
            false
        #endif
    }

    private var descriptors: [RemoteToolDescriptor] {
        SurfaceControlTools.descriptors(source: isHardware ? .hardware : .simulation) + modules.tools
    }

    private var now: Double { ProcessInfo.processInfo.systemUptime - start }

    public mutating func handle(_ raw: String) -> JSONValue? {
        guard raw.utf8.count <= 64 * 1024,
              let request = try? JSONDecoder().decode(JSONValue.self, from: Data(raw.utf8))
        else {
            return failure(id: .null, code: -32700, message: "Parse error")
        }
        guard request.value(for: "jsonrpc") == .string("2.0"),
              let method = request.value(for: "method")?.stringValue
        else {
            return failure(id: .null, code: -32600, message: "Invalid request")
        }
        let id = request.value(for: "id")
        let params = request.value(for: "params") ?? .object([:])
        if id == nil {
            if method == "notifications/initialized", initialized { ready = true }
            return nil
        }
        guard let id, id.stringValue != nil || id.exactIntValue != nil else {
            return failure(id: .null, code: -32600, message: "Invalid request identifier")
        }
        guard params.objectValue != nil else { return failure(id: id, code: -32602, message: "Invalid parameters") }
        if method == "ping" { return success(id: id, result: .object([:])) }
        if method == "initialize", !initialized,
           params.value(for: "protocolVersion")?.stringValue != nil
        {
            initialized = true
            return success(
                id: id,
                result: .object([
                    "protocolVersion": .string("2025-11-25"),
                    "capabilities": .object(["tools": .object(["listChanged": .bool(false)])]),
                    "serverInfo": .object(["name": .string(serverName), "version": .string(serverVersion)]),
                    "instructions": .string(
                        isHardware
                            ? "Read the \(deviceDisplayName) input stream and write authorized display targets."
                            : "Drive an isolated \(deviceDisplayName) simulation through stdio."
                    )
                ])
            )
        }
        guard ready else { return failure(id: id, code: -32002, message: "Server not initialized") }
        switch method {
        case "tools/list":
            let tools: [JSONValue] = descriptors.map { descriptor in
                .object([
                    "name": .string(descriptor.name), "inputSchema": descriptor.inputSchema,
                    "outputSchema": descriptor.outputSchema,
                    "annotations": .object(["readOnlyHint": .bool(!descriptor.isMutation)])
                ])
            }
            return success(id: id, result: .object(["tools": .array(tools)]))
        case "tools/call":
            guard let name = params.value(for: "name")?.stringValue,
                  let descriptor = descriptors.first(where: { $0.name == name })
            else {
                return failure(id: id, code: -32602, message: "Unknown tool")
            }
            do {
                let args = params.value(for: "arguments") ?? .object([:])
                if descriptor.isMutation && !writes { throw ControlContractError("permission_denied") }
                let value: JSONValue
                if SurfaceControlTools.descriptors.contains(where: { $0.name == name }) {
                    value = try call(SurfaceControlTools.parse(name, arguments: args))
                } else {
                    value = try modules.call(name, arguments: args, at: now)
                }
                return success(id: id, result: try toolResult(value, error: false))
            } catch {
                let code = (error as? ControlContractError)?.code ?? RemoteFailure.from(error).code
                let value = JSONValue.object(["code": .string(code)])
                return success(
                    id: id, result: (try? toolResult(value, error: true)) ?? .object(["isError": .bool(true)])
                )
            }
        default: return failure(id: id, code: -32601, message: "Method not found")
        }
    }

    private mutating func call(_ request: ControlToolRequest) throws -> JSONValue {
        #if canImport(CoreMIDI)
            if let hardware { return try hardware.call(request) }
        #endif
        let time = now
        try simulation.expireHolds(at: time)
        switch request {
        case .discover: return try encode(simulation.controls.discovery())
        case .snapshot(let instanceID):
            guard instanceID == simulation.controls.expected.instance_id else {
                throw ControlContractError("instance_mismatch")
            }
            return try encode(simulation.controls.snapshot(at: time))
        case .events(let instanceID, let epoch, let sequence, let limit):
            return try encode(
                simulation.controls.events(
                    instanceID: instanceID, epoch: epoch, afterSequence: sequence, limit: limit, at: time
                )
            )
        case .input(let input): return try encode(simulation.input(input, at: time))
        case .feedback(let feedback): return try encode(simulation.feedback(feedback, at: time))
        case .renew(let renew): return try encode(simulation.renew(renew, at: time))
        case .reset(let expected, let sequence):
            guard admin else { throw ControlContractError("permission_denied") }
            try simulation.reset(expected: expected, sequence: sequence, newEpoch: UUID().uuidString.lowercased())
            return try encode(simulation.controls.discovery())
        }
    }

    private func encode<T: Encodable>(_ value: T) throws -> JSONValue {
        try JSONDecoder().decode(JSONValue.self, from: JSONEncoder().encode(value))
    }

    private func toolResult(_ value: JSONValue, error: Bool) throws -> JSONValue {
        let text = String(decoding: try JSONEncoder().encode(value), as: UTF8.self)
        var content: [String: JSONValue] = [
            "content": .array([.object(["type": .string("text"), "text": .string(text)])]),
            "isError": .bool(error)
        ]
        if !error { content["structuredContent"] = value }
        return .object(content)
    }

    private func success(id: JSONValue, result: JSONValue) -> JSONValue {
        .object(["jsonrpc": .string("2.0"), "id": id, "result": result])
    }

    private func failure(id: JSONValue, code: Int, message: String) -> JSONValue {
        .object([
            "jsonrpc": .string("2.0"), "id": id,
            "error": .object(["code": .number(code), "message": .string(message)])
        ])
    }
}
