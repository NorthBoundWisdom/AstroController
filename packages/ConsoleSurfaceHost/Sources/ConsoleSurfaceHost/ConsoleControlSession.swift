#if canImport(CoreMIDI)
    import ConsoleCapture
    import ConsoleCoreMIDI
    import Darwin
    import Foundation
    import SurfaceDeviceContracts
    import SurfaceFeedbackPlanning

    private struct SessionCommand: Decodable {
        let id: String
        let op: String
        let args: [String]
        let after: Int
        let invertUpper: Bool
        let invertLower: Bool

        enum CodingKeys: String, CodingKey { case id, op, args, after, invertUpper, invertLower }

        init(from decoder: Decoder) throws {
            let fields = try decoder.container(keyedBy: CodingKeys.self)
            id = try fields.decode(String.self, forKey: .id)
            op = try fields.decode(String.self, forKey: .op)
            args = try fields.decodeIfPresent([String].self, forKey: .args) ?? []
            after = try fields.decodeIfPresent(Int.self, forKey: .after) ?? 0
            invertUpper = try fields.decodeIfPresent(Bool.self, forKey: .invertUpper) ?? false
            invertLower = try fields.decodeIfPresent(Bool.self, forKey: .invertLower) ?? false
        }
    }

    private struct SessionReply<Result: Encodable>: Encodable {
        let id: String?
        let ok: Bool
        var result: Result?
        var error: Failure?

        struct Failure: Encodable {
            let code: String
            let message: String
        }
    }

    private struct SessionStatus: Encodable {
        let source: String
        let mode: String
        let channel: UInt8
        let generation: UInt64
        let connected: Bool
        let inputID: Int32?
        let outputID: Int32?
        let displayWrite: Bool
        let pendingDisplayTargets: [String]
        let faderPosition: Int?
        let faderRecall: Bool
        let faderRecallReady: Bool
        let faderTouched: Bool?
        let pressed: [String]
        let cursor: Int
    }

    private struct SessionEventPage: Encodable {
        let cursor: Int
        let truncated: Bool
        let entries: [Entry]

        struct Entry: Encodable {
            let id: Int
            let at: Double
            let generation: UInt64
            let kind: String
            let bytes: [UInt8]
            let detail: String
            var outcome: String?
            var reason: String?

            init(_ entry: ConsoleSessionLogEntry) {
                id = entry.id
                at = entry.at
                generation = entry.generation
                kind = entry.kind
                bytes = entry.bytes
                detail = entry.detail
                switch entry.result {
                case .accepted: outcome = "accepted"
                case .rejected(let reason):
                    outcome = "rejected"
                    self.reason = reason
                case .notAttempted(let reason):
                    outcome = "notAttempted"
                    self.reason = reason
                case nil: break
                }
            }
        }
    }

    private struct CommandLineBuffer {
        private static let maximumBytes = 8192
        private var bytes = Data()
        private var overflowed = false
        var hasRemainder: Bool { !bytes.isEmpty || overflowed }

        mutating func append(_ byte: UInt8) {
            guard !overflowed else { return }
            guard bytes.count < Self.maximumBytes else {
                overflowed = true
                return
            }
            bytes.append(byte)
        }

        mutating func takeLine() -> Data? {
            defer {
                bytes = Data()
                overflowed = false
            }
            return overflowed ? nil : bytes
        }
    }

    @MainActor
    private final class ConsoleControlSession<Spec: ConsoleMonitorDeviceSpec> {
        private var console: Spec.Console
        private let inputID: Int32?
        private let outputID: Int32?
        private let outputDeviceID: Int32?
        private let allowRecall: Bool
        private var monitor: ConsoleMIDISourceMonitor?
        private var output: ConsoleMIDIOutput?
        private var eventError: (any Error)?
        private let start = ProcessInfo.processInfo.systemUptime
        private var stopped = false

        init(
            profile: Spec.CaptureSpec.Profile,
            source: DeviceSource,
            inputID: Int32?,
            outputID: Int32?,
            allowRecall: Bool
        ) throws {
            self.allowRecall = allowRecall
            self.inputID = inputID
            self.outputID = outputID
            if let outputID {
                guard
                    let endpoint = ConsoleMIDIEndpoint.all(.destination).first(where: {
                        $0.uniqueID == outputID && !$0.isOffline && $0.matches(Spec.deviceMatcher)
                    }), let deviceID = endpoint.deviceID
                else {
                    throw ConsoleControlError.invalidArguments(
                        "--output requires an online \(Spec.deviceDisplayName) destination"
                    )
                }
                outputDeviceID = deviceID
            } else {
                outputDeviceID = nil
            }
            let mock = source == .simulation
            console = try Spec.makeConsole(
                mock: mock, profile: profile, writeOutput: mock || outputID != nil, allowRecall: allowRecall
            )
            if let outputID {
                output = try ConsoleMIDIOutput(destinationUniqueID: outputID, clientName: Spec.sessionClientName)
            }
            if let inputID {
                monitor = try ConsoleMIDISourceMonitor(sourceUniqueID: inputID, clientName: Spec.sessionClientName) {
                    [weak self] in self?.receive($0)
                }
            }
        }

        private var now: Double { ProcessInfo.processInfo.systemUptime - start }
        private var displayAvailable: Bool {
            console.isMock || (output?.isCurrent == true && monitor?.isCurrent == true)
        }

        private func receive(_ event: ConsoleMIDISourceMonitor.Event) {
            do {
                switch event {
                case .connected(let endpoint):
                    guard endpoint.matches(Spec.deviceMatcher), let deviceID = endpoint.deviceID else {
                        throw ConsoleControlError.invalidArguments(
                            "hardware sessions require a \(Spec.deviceDisplayName) input source"
                        )
                    }
                    guard outputDeviceID == nil || outputDeviceID == deviceID else {
                        throw ConsoleControlError
                            .invalidArguments("input and output must belong to the same MIDI device")
                    }
                    try console.attach(
                        inputID: String(endpoint.uniqueID),
                        outputID: outputID.map(String.init) ?? "not-opened",
                        deviceID: String(deviceID),
                        at: now
                    )
                case .disconnected:
                    try console.detach(at: now)
                    withdrawHardwareOutput()
                case .input(let bytes):
                    try console.receive(bytes, at: now)
                }
            } catch { eventError = error }
        }

        private func withdrawHardwareOutput() {
            guard output != nil else { return }
            output = nil
            console.withdrawDisplay()
            console.note("display authorization withdrawn after endpoint loss", at: now)
        }

        private func pump() throws {
            if output?.isCurrent == false { withdrawHardwareOutput() }
            guard !console.queuedDisplayTargets.isEmpty else { return }
            try console.pump(at: now, write: transport)
        }

        private var transport: ([UInt8]) -> FeedbackAttemptResult {
            { [monitor, output] bytes in
                guard monitor?.isCurrent == true, let output, output.isCurrent else {
                    return .notAttempted(reason: "endpoint unavailable")
                }
                do {
                    try output.write(bytes)
                    return .accepted
                } catch {
                    return .rejected(reason: String(describing: error))
                }
            }
        }

        private func reply<T: Encodable>(_ result: T, to id: String) throws {
            try write(SessionReply(id: id, ok: true, result: result))
        }

        private func reject(_ error: ConsoleControlError, id: String? = nil) throws {
            try write(SessionReply<String>(
                id: id,
                ok: false,
                error: .init(code: error.code, message: error.description)
            ))
        }

        private func write<T: Encodable>(_ reply: SessionReply<T>) throws {
            try FileHandle.standardOutput.write(
                contentsOf: Data((ConsoleCapture<Spec.CaptureSpec>.line(reply) + "\n").utf8)
            )
        }

        private func handle(_ line: Data?) throws {
            guard let line else {
                try reject(.invalidRequest("request exceeds 8192 bytes"))
                return
            }
            let command: SessionCommand
            do { command = try JSONDecoder().decode(SessionCommand.self, from: line) } catch {
                try reject(.invalidRequest("expected a JSON request with string id and op"))
                return
            }
            do {
                try handle(command)
            } catch let error as ConsoleControlError {
                try reject(error, id: command.id)
            } catch {
                if Spec.isDeviceMIDIError(error) {
                    try reject(.invalidArguments(String(describing: error)), id: command.id)
                } else {
                    throw error
                }
            }
        }

        private func handle(_ command: SessionCommand) throws {
            try pump()
            let log = console.monitorLogEntries
            let cursor = log.last?.id ?? 0
            switch command.op {
            case "status":
                try reply(
                    SessionStatus(
                        source: console.sourceRawValue,
                        mode: console.modeRawValue,
                        channel: console.channel,
                        generation: console.generation,
                        connected: console.isConnected,
                        inputID: inputID,
                        outputID: outputID,
                        displayWrite: displayAvailable,
                        pendingDisplayTargets: console.queuedDisplayTargets,
                        faderPosition: console.faderPositionInt,
                        faderRecall: allowRecall && displayAvailable,
                        faderRecallReady: displayAvailable && console.faderRecallReady,
                        faderTouched: console.faderTouched,
                        pressed: console.pressedSorted,
                        cursor: cursor
                    ),
                    to: command.id
                )
            case "events":
                guard (0 ... cursor).contains(command.after) else {
                    throw ConsoleControlError.invalidArguments("invalid event cursor")
                }
                let entries = log.filter { $0.id > command.after }.map(SessionEventPage.Entry.init)
                try reply(
                    SessionEventPage(
                        cursor: cursor, truncated: (log.first?.id ?? 1) - 1 > command.after, entries: entries
                    ),
                    to: command.id
                )
            case "display":
                guard displayAvailable else { throw ConsoleControlError.displayUnavailable }
                let request = try Spec.parseDisplay(
                    command.args, invertUpper: command.invertUpper, invertLower: command.invertLower
                )
                let state: String
                switch try console.requestDisplay(request, at: now) {
                case .queued: state = "queued"
                case .alreadyAccepted: state = "alreadyAccepted"
                case .refused: throw ConsoleControlError.displayUnavailable
                }
                try pump()
                try reply(["state": state, "target": Spec.displayTargetID(request)], to: command.id)
            case "act":
                guard console.isMock else { throw ConsoleControlError.simulationOnly }
                try console.operate(try Spec.parseAction(command.args), at: now)
                try reply(["state": "applied"], to: command.id)
            case "confirm-fader-released":
                guard allowRecall, displayAvailable, command.args.count == 1,
                      let generation = UInt64(command.args[0]),
                      console.confirmInitialFaderRelease(generation: generation)
                else { throw ConsoleControlError.recallRefused("motor output unavailable or generation changed") }
                try reply(["state": "confirmed"], to: command.id)
            case "recall":
                guard allowRecall else { throw ConsoleControlError.simulationOnly }
                let expectedCount = console.isMock ? 1 : 2
                guard command.args.count == expectedCount else {
                    throw ConsoleControlError.invalidArguments(Spec.recallRangeHelpText)
                }
                let target = try Spec.parseRecallTarget(command.args[0])
                if !console.isMock {
                    guard displayAvailable, UInt64(command.args[1]) == console.generation else {
                        throw ConsoleControlError.recallRefused("endpoint or generation changed")
                    }
                }
                switch try console.recallFader(to: target, at: now, write: transport) {
                case .send(let accepted):
                    guard accepted else { throw ConsoleControlError.recallRefused("motor write was not accepted") }
                    try reply(["state": "applied"], to: command.id)
                case .suppressed(let reason):
                    try reply(["state": "suppressed", "reason": reason], to: command.id)
                case .refused(let reason):
                    throw ConsoleControlError.recallRefused(reason)
                }
            case "quit":
                try reply(["state": "closing"], to: command.id)
                stopped = true
            default:
                throw ConsoleControlError.invalidRequest("unknown operation: \(command.op)")
            }
        }

        func run() throws {
            let stdin = DispatchSource.makeReadSource(fileDescriptor: STDIN_FILENO, queue: .main)
            var stream = CommandLineBuffer()
            var buffer = [UInt8](repeating: 0, count: 4096)
            stdin.setEventHandler {
                MainActor.assumeIsolated {
                    guard !self.stopped, self.eventError == nil else { return }
                    let size = buffer.withUnsafeMutableBytes { Darwin.read(STDIN_FILENO, $0.baseAddress, $0.count) }
                    if size < 0 {
                        if errno != EINTR {
                            self.eventError = POSIXError(POSIXErrorCode(rawValue: errno) ?? .EIO)
                        }
                        return
                    }
                    do {
                        if size == 0 {
                            if stream.hasRemainder { try self.handle(stream.takeLine()) }
                            self.stopped = true
                        } else {
                            for byte in buffer.prefix(size) {
                                if byte == 10 { try self.handle(stream.takeLine()) } else { stream.append(byte) }
                                if self.stopped { break }
                            }
                        }
                    } catch { self.eventError = error }
                }
            }
            stdin.resume()
            defer {
                stdin.cancel()
                monitor?.stop()
            }
            while !stopped, eventError == nil, monitor?.connectionError == nil {
                try pump()
                RunLoop.main.run(until: Date(timeIntervalSinceNow: 0.02))
            }
            if let error = eventError ?? monitor?.connectionError { throw error }
        }
    }

    @MainActor
    func runConsoleControlSession<Spec: ConsoleMonitorDeviceSpec>(_ arguments: [String], _: Spec.Type) throws {
        let (options, flags, rest) = MonitorCLIHelpers.parse(
            arguments,
            options: ["--input", "--output", "--mode", "--channel", "--source"],
            flags: ["--write", "--allow-recall"],
            usage: Spec.usage
        )
        guard rest.isEmpty else { MonitorCLIHelpers.fail(Spec.usage) }
        let (profile, source) = MonitorCLIHelpers.selection(options, Spec.self)
        if source == .simulation {
            guard options["--input"] == nil, options["--output"] == nil, flags.isEmpty else {
                MonitorCLIHelpers.fail("a simulation session takes no MIDI endpoints or --write")
            }
            try ConsoleControlSession<Spec>(
                profile: profile, source: source, inputID: nil, outputID: nil, allowRecall: true
            ).run()
        } else {
            let inputID = MonitorCLIHelpers.endpointID(options, "--input", programName: Spec.programName)
            let outputID: Int32?
            if flags.contains("--write") {
                outputID = MonitorCLIHelpers.endpointID(options, "--output", programName: Spec.programName)
            } else {
                guard options["--output"] == nil else { MonitorCLIHelpers.fail("--output requires --write") }
                outputID = nil
            }
            let allowRecall = flags.contains("--allow-recall")
            guard !allowRecall || outputID != nil else {
                MonitorCLIHelpers.fail("--allow-recall requires --write and --output")
            }
            try ConsoleControlSession<Spec>(
                profile: profile, source: source, inputID: inputID, outputID: outputID, allowRecall: allowRecall
            ).run()
        }
    }
#endif
