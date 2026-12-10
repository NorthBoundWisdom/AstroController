import ConsoleCapture
import ConsoleCoreMIDI
import Foundation
import SurfaceDeviceContracts
import SurfaceFeedbackPlanning

public enum ConsoleControlError: Error, CustomStringConvertible, Equatable, Sendable {
    case invalidArguments(String)
    case invalidRequest(String)
    case simulationOnly
    case displayUnavailable
    case recallRefused(String)

    public var code: String {
        switch self {
        case .invalidArguments: "invalidArguments"
        case .invalidRequest: "invalidRequest"
        case .simulationOnly: "simulationOnly"
        case .displayUnavailable: "displayUnavailable"
        case .recallRefused: "recallRefused"
        }
    }

    public var description: String {
        switch self {
        case .invalidArguments(let message), .invalidRequest(let message), .recallRefused(let message): message
        case .simulationOnly: "this operation is available only in a simulation session"
        case .displayUnavailable:
            "display writes require an active output binding; restart with --write after endpoint loss"
        }
    }
}

public enum ConsoleDisplayQueueOutcome: Sendable {
    case queued
    case alreadyAccepted
    case refused
}

public enum ConsoleRecallOutcome: Sendable {
    case send(accepted: Bool)
    case suppressed(reason: String)
    case refused(reason: String)
}

public struct ConsoleSessionLogEntry: Sendable {
    public let id: Int
    public let at: Double
    public let generation: UInt64
    public let kind: String
    public let bytes: [UInt8]
    public let detail: String
    public let result: FeedbackAttemptResult?

    public init(
        id: Int, at: Double, generation: UInt64, kind: String, bytes: [UInt8], detail: String,
        result: FeedbackAttemptResult?
    ) {
        self.id = id
        self.at = at
        self.generation = generation
        self.kind = kind
        self.bytes = bytes
        self.detail = detail
        self.result = result
    }
}

public enum ConsoleRecordReceiveOutcome: Sendable {
    case event(DeviceInputEvent)
    case ignored(String)
}

public protocol ConsoleMonitorRecorderSession {
    var generation: UInt64 { get }
    mutating func attach(inputID: String, isVirtual: Bool) throws
    mutating func detach() throws
    mutating func receive(_ message: [UInt8], at time: Double) throws -> ConsoleRecordReceiveOutcome
}

public protocol ConsoleMonitorConsoleBackend {
    associatedtype Display
    associatedtype PanelAction
    associatedtype RecallTarget

    var sourceRawValue: String { get }
    var modeRawValue: String { get }
    var channel: UInt8 { get }
    var generation: UInt64 { get }
    var isConnected: Bool { get }
    var isMock: Bool { get }
    var queuedDisplayTargets: [String] { get }
    var faderPositionInt: Int? { get }
    var faderRecallReady: Bool { get }
    var faderTouched: Bool? { get }
    var pressedSorted: [String] { get }
    var monitorLogEntries: [ConsoleSessionLogEntry] { get }

    mutating func attach(inputID: String, outputID: String, deviceID: String, at time: Double) throws
    mutating func detach(at time: Double) throws
    mutating func receive(_ bytes: [UInt8], at time: Double) throws
    mutating func withdrawDisplay()
    mutating func note(_ text: String, at time: Double)
    mutating func pump(at time: Double, write: @escaping ([UInt8]) -> FeedbackAttemptResult) throws
    mutating func requestDisplay(_ display: Display, at time: Double) throws -> ConsoleDisplayQueueOutcome
    mutating func operate(_ action: PanelAction, at time: Double) throws
    mutating func confirmInitialFaderRelease(generation: UInt64) -> Bool
    mutating func recallFader(
        to target: RecallTarget, at time: Double, write: @escaping ([UInt8]) -> FeedbackAttemptResult
    ) throws -> ConsoleRecallOutcome
}

public protocol ConsoleMonitorDeviceSpec {
    associatedtype CaptureSpec: ConsoleCaptureDeviceSpec
    associatedtype RecorderSession: ConsoleMonitorRecorderSession
    associatedtype Console: ConsoleMonitorConsoleBackend

    static var programName: String { get }
    static var sessionClientName: String { get }
    static var deviceDisplayName: String { get }
    static var modeHelpText: String { get }
    static var recallRangeHelpText: String { get }
    static var usage: String { get }
    static var deviceMatcher: MIDIDeviceMatcher { get }
    static var showExtraFlags: Set<String> { get }

    static func profileMode(_ profile: CaptureSpec.Profile) -> String
    static func profileChannel(_ profile: CaptureSpec.Profile) -> UInt8
    static func makeRecorderSession(source: DeviceSource, profile: CaptureSpec.Profile) throws -> RecorderSession
    static func makeConsole(
        mock: Bool, profile: CaptureSpec.Profile, writeOutput: Bool, allowRecall: Bool
    ) throws -> Console
    static func parseDisplay(
        _ words: [String], invertUpper: Bool, invertLower: Bool
    ) throws -> Console.Display
    static func displayTargetID(_ display: Console.Display) -> String
    static func encodeDisplay(_ display: Console.Display, profile: CaptureSpec.Profile) throws -> [UInt8]
    static func parseAction(_ args: [String]) throws -> Console.PanelAction
    static func parseRecallTarget(_ raw: String) throws -> Console.RecallTarget
    static func isDeviceMIDIError(_ error: any Error) -> Bool
    #if canImport(CoreMIDI)
        static func sendSingleDisplay(
            source: DeviceSource,
            profile: CaptureSpec.Profile,
            inputID: Int32,
            outputID: Int32,
            outputIsVirtual: Bool,
            display: Console.Display
        ) throws -> (resultText: String, accepted: Bool)
    #endif
}

public extension ConsoleMonitorDeviceSpec {
    static var showExtraFlags: Set<String> { [] }
}

#if canImport(CoreMIDI)
    import Darwin

    enum MonitorCLIHelpers {
        static func fail(_ message: String) -> Never {
            FileHandle.standardError.write(Data((message + "\n").utf8))
            exit(2)
        }

        static func parse(
            _ arguments: [String],
            options allowed: Set<String>,
            flags: Set<String> = [],
            usage: String
        ) -> (options: [String: String], flags: Set<String>, rest: [String]) {
            var options: [String: String] = [:]
            var seen: Set<String> = []
            var rest: [String] = []
            var index = 0
            while index < arguments.count {
                let word = arguments[index]
                if flags.contains(word) {
                    guard seen.insert(word).inserted else { fail("duplicate flag \(word)") }
                } else if word.hasPrefix("--") {
                    guard allowed.contains(word) else { fail("unknown option \(word)\n\(usage)") }
                    guard options[word] == nil else { fail("duplicate option \(word)") }
                    guard index + 1 < arguments.count, !arguments[index + 1].hasPrefix("--") else {
                        fail("missing value for \(word)\n\(usage)")
                    }
                    options[word] = arguments[index + 1]
                    index += 1
                } else {
                    rest.append(word)
                }
                index += 1
            }
            return (options, seen, rest)
        }

        static func selection<Spec: ConsoleMonitorDeviceSpec>(
            _ options: [String: String], _: Spec.Type
        ) -> (profile: Spec.CaptureSpec.Profile, source: DeviceSource) {
            guard let mode = options["--mode"],
                  let channel = UInt8(options["--channel"] ?? "1"),
                  let profile = try? Spec.CaptureSpec.makeProfile(mode: mode, channel: channel)
            else {
                fail("\(Spec.modeHelpText)\n\(Spec.usage)")
            }
            guard let source = options["--source"].flatMap(DeviceSource.init(rawValue:)) else {
                fail("--source must be stated as hardware or simulation\n\(Spec.usage)")
            }
            return (profile, source)
        }

        static func endpoint(
            _ options: [String: String],
            _ name: String,
            _ direction: ConsoleMIDIEndpoint.Direction,
            programName: String
        ) -> ConsoleMIDIEndpoint {
            let id = endpointID(options, name, programName: programName)
            guard let found = ConsoleMIDIEndpoint.all(direction).first(where: { $0.uniqueID == id && !$0.isOffline })
            else {
                fail("\(name) must be the unique id of an online \(direction.rawValue); see `\(programName) list`")
            }
            return found
        }

        static func endpointID(_ options: [String: String], _ name: String, programName: String) -> Int32 {
            guard let id = options[name].flatMap({ Int32($0) }), id != 0 else {
                fail("\(name) requires a nonzero signed 32-bit MIDI unique id; see `\(programName) list`")
            }
            return id
        }

        static func duration(_ options: [String: String]) -> Double? {
            guard let raw = options["--seconds"] else { return nil }
            guard let seconds = Double(raw), seconds.isFinite, seconds > 0 else {
                fail("--seconds requires a finite positive number")
            }
            return seconds
        }

        static func hex(_ bytes: [UInt8]) -> String {
            bytes.map { ($0 < 16 ? "0" : "") + String($0, radix: 16, uppercase: true) }.joined(separator: " ")
        }
    }

    private final class StopFlag: @unchecked Sendable {
        private let lock = NSLock()
        private var value = false
        var isSet: Bool { lock.withLock { value } }
        func set() { lock.withLock { value = true } }
    }

    @MainActor
    private final class MonitorRecorder<Spec: ConsoleMonitorDeviceSpec> {
        private let file: FileHandle
        private var session: Spec.RecorderSession
        private var seq = 0

        init(file: FileHandle, source: DeviceSource, profile: Spec.CaptureSpec.Profile) throws {
            self.file = file
            session = try Spec.makeRecorderSession(source: source, profile: profile)
        }

        private func append(_ content: ConsoleCaptureRecord.Content, at: Double) throws {
            seq += 1
            let record = ConsoleCaptureRecord(seq: seq, at: at, generation: session.generation, content: content)
            try file.write(contentsOf: Data((ConsoleCapture<Spec.CaptureSpec>.line(record) + "\n").utf8))
        }

        func receive(_ event: ConsoleMIDISourceMonitor.Event, at: Double) throws {
            switch event {
            case .connected(let endpoint):
                try session.attach(inputID: String(endpoint.uniqueID), isVirtual: endpoint.isVirtual)
                try append(.connected, at: at)
                print("connected: \(endpoint.name) [\(endpoint.uniqueID)], generation \(session.generation)")
            case .disconnected:
                try append(.disconnected, at: at)
                try session.detach()
                print("disconnected")
            case .input(let message):
                try append(.input(message), at: at)
                switch try session.receive(message, at: at) {
                case .event(let event):
                    print("\(MonitorCLIHelpers.hex(message))  \(event.elementID) \(event.kind.rawValue) \(event.value)")
                case .ignored(let reason):
                    print("\(MonitorCLIHelpers.hex(message))  \(reason)")
                }
            }
        }
    }

    public enum ConsoleMonitorCLI {
        @MainActor
        public static func run<Spec: ConsoleMonitorDeviceSpec>(
            _: Spec.Type,
            arguments: [String] = Array(CommandLine.arguments.dropFirst())
        ) -> Never {
            do {
                switch arguments.first {
                case "list" where arguments.count == 1:
                    list()
                case "list" where arguments == ["list", "--json"]:
                    try listJSON(Spec.self)
                case "probe":
                    try probe(Array(arguments.dropFirst()), Spec.self)
                case "record":
                    try record(Array(arguments.dropFirst()), Spec.self)
                case "show":
                    try show(Array(arguments.dropFirst()), Spec.self)
                case "session":
                    try runConsoleControlSession(Array(arguments.dropFirst()), Spec.self)
                default:
                    MonitorCLIHelpers.fail(Spec.usage)
                }
                exit(0)
            } catch {
                MonitorCLIHelpers.fail("\(Spec.programName): \(error)")
            }
        }

        private static func listJSON<Spec: ConsoleMonitorDeviceSpec>(_: Spec.Type) throws {
            let endpoints = [
                "sources": ConsoleMIDIEndpoint.all(.source),
                "destinations": ConsoleMIDIEndpoint.all(.destination)
            ]
            print(try ConsoleCapture<Spec.CaptureSpec>.line(endpoints))
        }

        private static func list() {
            for direction in [ConsoleMIDIEndpoint.Direction.source, .destination] {
                print("\(direction.rawValue)s:")
                for item in ConsoleMIDIEndpoint.all(direction) {
                    let details = [item.manufacturer, item.model]
                        .compactMap { $0 }.filter { !$0.isEmpty }.joined(separator: " ")
                    print(
                        "  \(item.uniqueID)  \(item.name)"
                            + (details.isEmpty ? "" : "  (\(details))")
                            + (item.isVirtual ? "  virtual" : "")
                            + (item.isOffline ? "  offline" : "")
                    )
                }
            }
        }

        @MainActor
        private static func runMonitor(
            inputID: Int32,
            clientName: String,
            seconds: Double?,
            receive: @escaping (Double, ConsoleMIDISourceMonitor.Event) throws -> Void
        ) throws -> Double {
            let start = ProcessInfo.processInfo.systemUptime
            let deadline = seconds.map { start + $0 } ?? .infinity
            signal(SIGINT, SIG_IGN)
            let interrupt = DispatchSource.makeSignalSource(signal: SIGINT, queue: .main)
            let stopped = StopFlag()
            interrupt.setEventHandler { stopped.set() }
            interrupt.resume()
            defer { interrupt.cancel() }

            var eventError: (any Error)?
            print("waiting for MIDI input [\(inputID)]; nothing is sent. Press Ctrl-C to finish.")
            let monitor = try ConsoleMIDISourceMonitor(sourceUniqueID: inputID, clientName: clientName) { event in
                let now = ProcessInfo.processInfo.systemUptime
                guard now < deadline, !stopped.isSet, eventError == nil else { return }
                do { try receive(now - start, event) } catch { eventError = error }
            }
            defer { monitor.stop() }
            while !stopped.isSet, eventError == nil, monitor.connectionError == nil {
                let remaining = deadline - ProcessInfo.processInfo.systemUptime
                guard remaining > 0 else { break }
                RunLoop.main.run(until: Date(timeIntervalSinceNow: min(remaining, 0.1)))
            }
            if let error = eventError ?? monitor.connectionError { throw error }
            return min(deadline, ProcessInfo.processInfo.systemUptime) - start
        }

        @MainActor
        private static func probe<Spec: ConsoleMonitorDeviceSpec>(_ arguments: [String], _: Spec.Type) throws {
            let (options, _, rest) = MonitorCLIHelpers.parse(
                arguments, options: ["--input", "--seconds"], usage: Spec.usage
            )
            guard rest.isEmpty else { MonitorCLIHelpers.fail(Spec.usage) }
            let inputID = MonitorCLIHelpers.endpointID(options, "--input", programName: Spec.programName)
            var connections = 0
            var inputCount = 0
            var connectedAt: Double?
            var listening = 0.0
            let elapsed = try runMonitor(
                inputID: inputID, clientName: Spec.programName, seconds: MonitorCLIHelpers.duration(options) ?? 10
            ) { at, event in
                let time = String(format: "%.3f s", at)
                switch event {
                case .connected(let endpoint):
                    connections += 1
                    connectedAt = at
                    print("\(time) connected: \(endpoint.name) [\(endpoint.uniqueID)]")
                case .disconnected:
                    if let connectedAt { listening += at - connectedAt }
                    connectedAt = nil
                    print("\(time) disconnected")
                case .input(let message):
                    inputCount += 1
                    print("\(time)  \(MonitorCLIHelpers.hex(message))")
                }
            }
            if let connectedAt { listening += elapsed - connectedAt }
            print(
                "observed: \(connections) connections, \(inputCount) input messages, \(String(format: "%.3f", listening)) s connected"
            )
        }

        @MainActor
        private static func record<Spec: ConsoleMonitorDeviceSpec>(_ arguments: [String], _: Spec.Type) throws {
            let (options, _, rest) = MonitorCLIHelpers.parse(
                arguments,
                options: ["--input", "--mode", "--channel", "--source", "--out", "--seconds", "--firmware", "--note"],
                usage: Spec.usage
            )
            guard rest.isEmpty, let path = options["--out"] else { MonitorCLIHelpers.fail(Spec.usage) }
            let (profile, source) = MonitorCLIHelpers.selection(options, Spec.self)
            let inputID = MonitorCLIHelpers.endpointID(options, "--input", programName: Spec.programName)
            let seconds = MonitorCLIHelpers.duration(options)
            let input = ConsoleMIDIEndpoint.all(.source).first { $0.uniqueID == inputID }
            let descriptor = open(path, O_WRONLY | O_CREAT | O_EXCL, 0o666)
            guard descriptor >= 0 else {
                if errno == EEXIST { MonitorCLIHelpers.fail("\(path) already exists; captures are never overwritten") }
                throw POSIXError(POSIXErrorCode(rawValue: errno) ?? .EIO)
            }
            let file = FileHandle(fileDescriptor: descriptor, closeOnDealloc: true)

            let header = ConsoleCaptureHeader<Spec.CaptureSpec>(
                mode: Spec.profileMode(profile), channel: Spec.profileChannel(profile),
                source: source.rawValue, inputID: String(inputID),
                inputName: input?.name, firmware: options["--firmware"], note: options["--note"]
            )
            try file.write(contentsOf: Data((ConsoleCapture<Spec.CaptureSpec>.line(header) + "\n").utf8))
            let recorder = try MonitorRecorder<Spec>(file: file, source: source, profile: profile)
            _ = try runMonitor(inputID: inputID, clientName: Spec.programName, seconds: seconds) { at, event in
                try recorder.receive(event, at: at)
            }
            try file.close()

            let text = String(decoding: try Data(contentsOf: URL(fileURLWithPath: path)), as: UTF8.self)
            let review = try ConsoleCaptureReview<Spec.CaptureSpec>(ConsoleCapture<Spec.CaptureSpec>(jsonLines: text))
            print("\n" + review.text(), terminator: "")
        }

        private static func show<Spec: ConsoleMonitorDeviceSpec>(_ arguments: [String], _: Spec.Type) throws {
            let (options, flags, rest) = MonitorCLIHelpers.parse(
                arguments,
                options: ["--input", "--output", "--mode", "--channel", "--source"],
                flags: Set(["--write"]).union(Spec.showExtraFlags),
                usage: Spec.usage
            )
            let (profile, source) = MonitorCLIHelpers.selection(options, Spec.self)
            let request = try Spec.parseDisplay(
                rest,
                invertUpper: flags.contains("--invert-upper"),
                invertLower: flags.contains("--invert-lower")
            )
            let inputID = options["--input"].map { _ in
                MonitorCLIHelpers.endpointID(options, "--input", programName: Spec.programName)
            }
            let outputID = options["--output"].map { _ in
                MonitorCLIHelpers.endpointID(options, "--output", programName: Spec.programName)
            }
            let bytes = try Spec.encodeDisplay(request, profile: profile)
            print("message: \(MonitorCLIHelpers.hex(bytes)) for \(Spec.displayTargetID(request))")
            guard flags.contains("--write") else {
                print("preview only: add --write and both endpoint IDs to send this one message")
                return
            }
            guard inputID != nil, outputID != nil else {
                MonitorCLIHelpers.fail("--write requires --input and --output")
            }
            let input = MonitorCLIHelpers.endpoint(options, "--input", .source, programName: Spec.programName)
            let output = MonitorCLIHelpers.endpoint(options, "--output", .destination, programName: Spec.programName)
            let (resultText, accepted) = try Spec.sendSingleDisplay(
                source: source, profile: profile, inputID: input.uniqueID, outputID: output.uniqueID,
                outputIsVirtual: output.isVirtual, display: request
            )
            print(
                "transport: \(resultText) to \(output.name) [\(output.uniqueID)]. This is sent evidence, not what the device shows."
            )
            if !accepted { exit(1) }
        }
    }
#else
    public enum ConsoleMonitorCLI {
        public static func run<Spec: ConsoleMonitorDeviceSpec>(
            _: Spec.Type,
            arguments: [String] = Array(CommandLine.arguments.dropFirst())
        ) -> Never {
            FileHandle.standardError.write(Data("\(Spec.programName) needs CoreMIDI and runs on macOS only.\n".utf8))
            exit(2)
        }
    }
#endif
