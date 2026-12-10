import ConsoleCoreMIDI
import ConsoleSurfaceHost
import FaderPortAdapter
import FaderPortCapture
import FaderPortPanel
import Foundation
import SurfaceDeviceContracts
import SurfaceFeedbackPlanning

private struct FaderPortRecorderSession: ConsoleMonitorRecorderSession {
    var session: FaderPortSession
    var generation: UInt64 { session.generation }

    mutating func attach(inputID: String, isVirtual: Bool) throws {
        try session.attach(
            FaderPortRoute(
                inputID: inputID, outputID: "not-opened",
                transportOrigin: isVirtual ? .localVirtual : .physicalUSB
            )
        )
    }

    mutating func detach() throws { try session.detach() }

    mutating func receive(_ message: [UInt8], at time: Double) throws -> ConsoleRecordReceiveOutcome {
        switch try session.receive(message, at: time) {
        case .event(let event): .event(event)
        case .ignored(let reason): .ignored(String(describing: reason))
        }
    }
}

private struct FaderPortMonitorConsole: ConsoleMonitorConsoleBackend {
    var console: FaderPortConsole

    var sourceRawValue: String { console.session.source.rawValue }
    var modeRawValue: String { console.session.profile.mode.rawValue }
    var channel: UInt8 { console.session.profile.channel }
    var generation: UInt64 { console.session.generation }
    var isConnected: Bool { console.session.isConnected }
    var isMock: Bool { console.link == .mock }
    var queuedDisplayTargets: [String] { console.session.queuedDisplayTargets }
    var faderPositionInt: Int? { console.faderPosition.map(Int.init) }
    var faderRecallReady: Bool { console.session.faderRecallReady }
    var faderTouched: Bool? { console.faderTouched }
    var pressedSorted: [String] { console.pressed.sorted() }
    var monitorLogEntries: [ConsoleSessionLogEntry] {
        console.log.map {
            ConsoleSessionLogEntry(
                id: $0.id, at: $0.at, generation: $0.generation, kind: $0.kind.rawValue,
                bytes: $0.bytes, detail: $0.text, result: $0.result
            )
        }
    }

    mutating func attach(inputID: String, outputID: String, deviceID: String, at time: Double) throws {
        try console.attach(
            FaderPortRoute(inputID: inputID, outputID: outputID, deviceID: deviceID, transportOrigin: .physicalUSB),
            at: time
        )
    }

    mutating func detach(at time: Double) throws { try console.detach(at: time) }
    mutating func receive(_ bytes: [UInt8], at time: Double) throws { try console.receive(bytes, at: time) }
    mutating func withdrawDisplay() { console.withdrawDisplay() }
    mutating func note(_ text: String, at time: Double) { console.note(text, at: time) }
    mutating func pump(at time: Double, write: @escaping ([UInt8]) -> FeedbackAttemptResult) throws {
        try console.pump(at: time, write: write)
    }

    mutating func requestDisplay(_ display: FaderPortDisplay, at time: Double) throws -> ConsoleDisplayQueueOutcome {
        switch try console.request(display, at: time) {
        case .queued: .queued
        case .alreadyAccepted: .alreadyAccepted
        case .refused: .refused
        }
    }

    mutating func operate(_ action: FaderPortPanelAction, at time: Double) throws {
        try console.operate(action, at: time)
    }

    mutating func confirmInitialFaderRelease(generation: UInt64) -> Bool {
        console.confirmInitialFaderRelease(generation: generation)
    }

    mutating func recallFader(
        to target: UInt16, at time: Double, write: @escaping ([UInt8]) -> FeedbackAttemptResult
    ) throws -> ConsoleRecallOutcome {
        switch try console.recallFader(to: target, at: time, write: write) {
        case .send:
            if case .accepted? = console.log.last?.result { return .send(accepted: true) }
            return .send(accepted: false)
        case .suppressed(let reason): return .suppressed(reason: reason.rawValue)
        case .refused(let reason): return .refused(reason: String(describing: reason))
        }
    }
}

private enum FaderPortMonitorSpec: ConsoleMonitorDeviceSpec {
    typealias CaptureSpec = FaderPortCaptureSpec
    typealias RecorderSession = FaderPortRecorderSession
    typealias Console = FaderPortMonitorConsole

    static let programName = "faderport-monitor"
    static let sessionClientName = "faderport-session"
    static let deviceDisplayName = "PreSonus FaderPort"
    static let modeHelpText = "--mode (Native|MCU) and --channel (1) must match the device mode"
    static let recallRangeHelpText = "recall requires a 0 to 16383 target and, on hardware, a generation"
    static let deviceMatcher = MIDIDeviceMatcher(manufacturer: "PreSonus", models: ["PreSonus FP2", "FaderPort"])
    static let usage = """
    usage:
      faderport-monitor list [--json]
      faderport-monitor probe  --input <unique-id> [--seconds <n>]
      faderport-monitor record --input <unique-id> --mode <Native|MCU> [--channel 1]
                               --source <hardware|simulation> --out <capture.jsonl>
                               [--seconds <n>] [--firmware <text>] [--note <text>]
      faderport-monitor show   --mode <Native|MCU> [--channel 1] --source <hardware|simulation>
                               [--input <unique-id> --output <unique-id>] [--write]
                               led <note-dec> <off|flash|on> | rgb <note-dec> <red|green|blue> <0-127>
      faderport-monitor session --source simulation --mode <Native|MCU> [--channel 1]
      faderport-monitor session --source hardware   --mode <Native|MCU> [--channel 1]
                                --input <unique-id> [--output <unique-id> --write [--allow-recall]]

    list, probe and record never send. probe observes for 10 seconds by default.
    show requires both endpoints with --write and sends one display message.
    session accepts newline-delimited JSON on standard input and responds on standard output.
    """

    static func profileMode(_ profile: FaderPortMIDIProfile) -> String { profile.mode.rawValue }
    static func profileChannel(_ profile: FaderPortMIDIProfile) -> UInt8 { profile.channel }

    static func makeRecorderSession(source: DeviceSource, profile: FaderPortMIDIProfile) throws -> RecorderSession {
        RecorderSession(session: try FaderPortSession(source: source, profile: profile, displayRate: .unlimited))
    }

    static func makeConsole(
        mock: Bool, profile: FaderPortMIDIProfile, writeOutput: Bool, allowRecall: Bool
    ) throws -> Console {
        Console(
            console: try FaderPortConsole(
                link: mock ? .mock : .hardware, profile: profile,
                displayRate: mock ? .unlimited : FaderPortConsole.hardwareDisplayRate,
                outputPolicy: writeOutput ? .write : .observe,
                mechanismPolicy: allowRecall ? .localRecall : .disabled, demoLinks: false
            )
        )
    }

    static func parseDisplay(_ words: [String], invertUpper: Bool, invertLower: Bool) throws -> FaderPortDisplay {
        func byte(_ index: Int) throws -> UInt8 {
            guard index < words.count, let value = UInt8(words[index]), value < 128 else {
                throw ConsoleControlError.invalidArguments("invalid display arguments")
            }
            return value
        }
        switch words.first {
        case "led":
            let states: [String: FaderPortButtonLED] = ["off": .off, "flash": .flash, "on": .on]
            guard words.count == 3,
                  let button = FaderPortButton(rawValue: try byte(1)), button.hasLED,
                  let state = states[words[2]]
            else { throw ConsoleControlError.invalidArguments("invalid display arguments") }
            return .buttonLED(button, state)
        case "rgb":
            guard words.count == 4,
                  let button = FaderPortButton(rawValue: try byte(1)), button.supportsRGB,
                  let colorChannel = FaderPortRGBChannel(rawValue: words[2])
            else { throw ConsoleControlError.invalidArguments("invalid display arguments") }
            return .buttonRGB(button, colorChannel, try byte(3))
        default: throw ConsoleControlError.invalidArguments("invalid display arguments")
        }
    }

    static func displayTargetID(_ display: FaderPortDisplay) -> String { display.targetID }
    static func encodeDisplay(_ display: FaderPortDisplay, profile: FaderPortMIDIProfile) throws -> [UInt8] {
        try profile.encodeDisplay(display)
    }

    static func parseAction(_ args: [String]) throws -> FaderPortPanelAction {
        switch args.first {
        case "button" where args.count == 3:
            if let address = UInt8(args[1]), FaderPortButton(rawValue: address) != nil, let pressed = Bool(args[2]) {
                return .button(address, pressed: pressed)
            }
        case "foot" where args.count == 2:
            if let pressed = Bool(args[1]) { return .footSwitch(pressed: pressed) }
        case "touch" where args.count == 2:
            if let touched = Bool(args[1]) { return .touch(touched) }
        case "fader" where args.count == 2:
            if let position = UInt16(args[1]), position <= FaderPortMIDIProfile.faderMaximum {
                return .fader(position)
            }
        case "encoder":
            if args.count == 2, args[1] == "cw" || args[1] == "ccw" {
                return .encoder(clockwise: args[1] == "cw")
            }
        default: break
        }
        throw ConsoleControlError.invalidArguments("invalid simulated action")
    }

    static func parseRecallTarget(_ raw: String) throws -> UInt16 {
        guard let position = UInt16(raw), position <= FaderPortMIDIProfile.faderMaximum else {
            throw ConsoleControlError.invalidArguments(recallRangeHelpText)
        }
        return position
    }

    static func isDeviceMIDIError(_ error: any Error) -> Bool { error is FaderPortMIDIError }

    #if canImport(CoreMIDI)
        static func sendSingleDisplay(
            source: DeviceSource, profile: FaderPortMIDIProfile,
            inputID: Int32, outputID: Int32, outputIsVirtual: Bool, display: FaderPortDisplay
        ) throws -> (resultText: String, accepted: Bool) {
            var session = try FaderPortSession(
                source: source, profile: profile, displayRate: .unlimited, outputPolicy: .write
            )
            try session.attach(
                FaderPortRoute(
                    inputID: String(inputID), outputID: String(outputID),
                    transportOrigin: outputIsVirtual ? .localVirtual : .physicalUSB
                )
            )
            session.grantDisplay(to: .local)
            guard case .send(let send) = try session.writeDisplay(display, origin: .local) else {
                throw ConsoleControlError.displayUnavailable
            }
            guard session.preflight(send) == .permitted else {
                throw ConsoleControlError.invalidRequest("refused by the final gate: \(session.preflight(send))")
            }
            let result: FeedbackAttemptResult
            do {
                try ConsoleMIDIOutput(destinationUniqueID: outputID, clientName: programName).write(send.bytes)
                result = .accepted
            } catch {
                result = .rejected(reason: "\(error)")
            }
            let receipt = try session.complete(send, result: result, at: ProcessInfo.processInfo.systemUptime)
            return ("\(receipt.fact.result)", receipt.fact.successfulSend)
        }
    #endif
}

ConsoleMonitorCLI.run(FaderPortMonitorSpec.self)
