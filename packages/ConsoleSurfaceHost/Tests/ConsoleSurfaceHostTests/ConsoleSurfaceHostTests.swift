import ConsoleCapture
import ConsoleSurfaceHost
import Foundation
import SurfaceControlContracts
import SurfaceFeedbackPlanning
import SurfacePluginContracts
import Testing

private struct DummySimulation: ConsoleSurfaceSimulationBackend {
    var controls: SurfaceControlSession

    init(instanceID: String = "test.instance", epoch: String = "e1") throws {
        let profile = ControlProfile(
            id: "test.sim", version: "1.3",
            controls: [
                ControlDescriptor(
                    id: "button.1", inputKind: .button, encoding: .boolean,
                    feedbackKinds: [.indicator], acceptsInput: true
                )
            ],
            capabilities: [
                "simulation", "controls.stable_ids", "controls.input_declared", "input.button",
                "feedback.indicator", "feedback.unsequenced", "input.independent_sequence", "events.writer_id"
            ]
        )
        controls = try SurfaceControlSession(instanceID: instanceID, epoch: epoch, profile: profile)
        try controls.seedInputs(["button.1": .bool(false)], at: 0)
    }

    mutating func expireHolds(at time: Double) throws {}

    mutating func input(_ input: ControlInput, at time: Double) throws -> ControlEvent {
        _ = try controls.validateInput(input, at: time, writerID: "sim.test")
        return try controls.recordInput(
            input, disposition: .accepted, mappedValue: nil, reason: nil, origin: .remote, at: time,
            writerID: "sim.test"
        )
    }

    mutating func feedback(_ feedback: ControlFeedback, at time: Double) throws -> ControlEvent {
        try controls.validateFeedback(feedback, at: time, writerID: "sim.test")
        return try controls.recordFeedback(feedback, origin: .remote, at: time, writerID: "sim.test")
    }

    mutating func renew(_ request: ControlRenew, at time: Double) throws -> ControlRenewResult {
        try controls.renew(request, at: time)
    }

    mutating func reset(expected: ControlExpected, sequence: String, newEpoch: String) throws {
        try controls.validateExpected(expected)
        try controls.validateSequence(sequence)
        self = try Self(instanceID: expected.instance_id, epoch: newEpoch)
    }
}

private struct DummyHardware: ConsoleHardwareSurfaceBackend {
    typealias DisplaySend = [UInt8]
    var controls: SurfaceControlSession

    mutating func transition(
        epoch: String,
        inputID: String,
        outputID: String,
        deviceID: String,
        at time: Double
    ) throws {}
    mutating func disconnect(epoch: String, at time: Double) throws {}
    mutating func receive(_ message: [UInt8], at time: Double) throws -> ControlEvent? { nil }
    mutating func issueDisplay(_ update: ControlFeedback, allowed: Bool, at time: Double) throws -> [UInt8] { [] }
    func sendBytes(_ send: [UInt8]) -> [UInt8] { send }
    func preflight(_ send: [UInt8]) -> FeedbackPreflight { .permitted }
    mutating func completeDisplay(
        _ send: [UInt8], for update: ControlFeedback, result: FeedbackAttemptResult, at time: Double
    ) throws -> ControlEvent {
        throw ControlContractError("invalid_transition")
    }
}

private struct DummyCoverage: ConsoleCaptureCoverage {
    var required: [String] { ["button.1"] }
    var missing: [String] { ["button.1"] }
    var otherChannels: Set<UInt8> { [] }
    var unrecognized: [[UInt8]] { [] }
    var unrecognizedCount: Int { 0 }
    mutating func beginGeneration() {}
    mutating func record(_ message: [UInt8]) {}
}

private enum DummyCaptureSpec: ConsoleCaptureDeviceSpec {
    static let format = "dummy-capture"
    static func makeProfile(mode: String, channel: UInt8) throws -> String { mode }
    static func makeCoverage(profile: String) -> DummyCoverage { DummyCoverage() }
    static func isMotorOutput(_ message: [UInt8]) -> Bool { false }
}

private func encode(_ value: JSONValue) throws -> String {
    String(decoding: try JSONEncoder().encode(value), as: UTF8.self)
}

@Suite("ConsoleSurfaceHost")
struct ConsoleSurfaceHostTests {
    @Test @MainActor
    func mcpHandshakeAndReadOnlyGating() throws {
        var server = ConsoleMCPStdioServer<DummySimulation, DummyHardware>(
            simulation: try DummySimulation(),
            serverName: "dummy-surface",
            deviceDisplayName: "Dummy Console",
            writes: false,
            admin: false,
            modules: try ConsoleSimulationModules([.robot])
        )

        // Pre-init request rejected with -32002
        let pre = server.handle(try encode(.object([
            "jsonrpc": .string("2.0"), "id": .number(1), "method": .string("tools/list")
        ])))
        #expect(pre?.value(for: "error")?.value(for: "code")?.exactIntValue == -32002)

        // Malformed JSON -> -32700
        let bad = server.handle("{not json")
        #expect(bad?.value(for: "error")?.value(for: "code")?.exactIntValue == -32700)

        // Initialize + initialized notification
        let initResp = server.handle(try encode(.object([
            "jsonrpc": .string("2.0"), "id": .number(2), "method": .string("initialize"),
            "params": .object(["protocolVersion": .string("2025-11-25")])
        ])))
        #expect(initResp?.value(for: "result")?.value(for: "serverInfo")?
            .value(for: "name") == .string("dummy-surface"))
        #expect(server.handle(try encode(.object([
            "jsonrpc": .string("2.0"), "method": .string("notifications/initialized")
        ]))) == nil)

        // tools/list includes both surface tools and simulation module tools
        let listResp = server.handle(try encode(.object([
            "jsonrpc": .string("2.0"), "id": .number(3), "method": .string("tools/list")
        ])))
        let names = listResp?.value(for: "result")?.value(for: "tools")?.arrayValue?
            .compactMap { $0.value(for: "name")?.stringValue } ?? []
        #expect(names.contains("surface_control_discover"))
        #expect(names.contains("surface_control_input"))
        #expect(names.contains("surface_capabilities"))

        // Read-only allows discover
        let discover = server.handle(try encode(.object([
            "jsonrpc": .string("2.0"), "id": .number(4), "method": .string("tools/call"),
            "params": .object(["name": .string("surface_control_discover"), "arguments": .object([:])])
        ])))
        let expected = discover?.value(for: "result")?.value(for: "structuredContent")?.value(for: "expected")
        #expect(expected != nil)

        // Read-only denies surface_control_input
        let denied = server.handle(try encode(.object([
            "jsonrpc": .string("2.0"), "id": .number(5), "method": .string("tools/call"),
            "params": .object([
                "name": .string("surface_control_input"),
                "arguments": .object([
                    "expected": expected!,
                    "expected_input_sequence": .string("0"),
                    "control_id": .string("button.1"),
                    "encoding": .string("boolean"),
                    "value": .bool(true)
                ])
            ])
        ])))
        #expect(denied?.value(for: "result")?.value(for: "isError") == .bool(true))
    }

    @Test @MainActor
    func mcpWriteAndAdminGating() throws {
        var server = ConsoleMCPStdioServer<DummySimulation, DummyHardware>(
            simulation: try DummySimulation(),
            serverName: "dummy-surface",
            deviceDisplayName: "Dummy Console",
            writes: true,
            admin: false,
            modules: try ConsoleSimulationModules([])
        )
        _ = server.handle(try encode(.object([
            "jsonrpc": .string("2.0"), "id": .number(1), "method": .string("initialize"),
            "params": .object(["protocolVersion": .string("2025-11-25")])
        ])))
        _ = server.handle(try encode(.object([
            "jsonrpc": .string("2.0"), "method": .string("notifications/initialized")
        ])))
        let discover = server.handle(try encode(.object([
            "jsonrpc": .string("2.0"), "id": .number(2), "method": .string("tools/call"),
            "params": .object(["name": .string("surface_control_discover"), "arguments": .object([:])])
        ])))
        let expected = try #require(
            discover?.value(for: "result")?.value(for: "structuredContent")?.value(for: "expected")
        )

        // Write permitted for input
        let inputResp = server.handle(try encode(.object([
            "jsonrpc": .string("2.0"), "id": .number(3), "method": .string("tools/call"),
            "params": .object([
                "name": .string("surface_control_input"),
                "arguments": .object([
                    "expected": expected,
                    "expected_input_sequence": .string("0"),
                    "control_id": .string("button.1"),
                    "encoding": .string("boolean"),
                    "value": .bool(true)
                ])
            ])
        ])))
        #expect(inputResp?.value(for: "result")?.value(for: "isError") == .bool(false))

        // Reset denied without --admin
        let resetResp = server.handle(try encode(.object([
            "jsonrpc": .string("2.0"), "id": .number(4), "method": .string("tools/call"),
            "params": .object([
                "name": .string("surface_control_reset"),
                "arguments": .object(["expected": expected, "expected_sequence": .string("1")])
            ])
        ])))
        #expect(resetResp?.value(for: "result")?.value(for: "isError") == .bool(true))
    }

    @Test
    func cliArgumentInvariants() throws {
        let help = try ConsoleSurfaceParsedArgs.parse(["--help"], defaultMode: "Native", defaultChannel: 1)
        #expect(help.showHelp)

        #expect(throws: ControlContractError.self) {
            _ = try ConsoleSurfaceParsedArgs.parse(["--admin"], defaultMode: "Native", defaultChannel: 1)
        }
        #expect(throws: ControlContractError.self) {
            _ = try ConsoleSurfaceParsedArgs.parse(
                ["--hardware-output", "10", "--write"], defaultMode: "Native", defaultChannel: 1
            )
        }
        #expect(throws: ControlContractError.self) {
            _ = try ConsoleSurfaceParsedArgs.parse(
                ["--hardware-input", "10", "--write"], defaultMode: "Native", defaultChannel: 1
            )
        }
        #expect(throws: ControlContractError.self) {
            _ = try ConsoleSurfaceParsedArgs.parse(
                ["--hardware-input", "10", "--agent-sim"], defaultMode: "Native", defaultChannel: 1
            )
        }
    }

    @Test
    func reviewCLIEvaluation() {
        let usage = ConsoleReviewCLI.evaluate(DummyCaptureSpec.self, programName: "dummy-review", arguments: [])
        #expect(usage.exitCode == 2)
        #expect(usage.stderr.contains("usage: dummy-review"))

        let missing = ConsoleReviewCLI.evaluate(
            DummyCaptureSpec.self, programName: "dummy-review", arguments: ["/nonexistent/path.jsonl"]
        )
        #expect(missing.exitCode == 2)
        #expect(missing.stderr.contains("dummy-review:"))
    }
}
