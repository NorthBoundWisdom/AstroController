import ConsoleCoreMIDI
import ConsoleSurfaceHost
import Foundation
import SurfaceDeviceContracts
import SurfaceFeedbackPlanning
import XTouchOneAdapter
import XTouchOneCapture
import XTouchOnePanel

private struct XTouchOneRecorderSession: ConsoleMonitorRecorderSession {
    var session: XTouchOneSession
    var generation: UInt64 { session.generation }

    mutating func attach(inputID: String, isVirtual: Bool) throws {
        try session.attach(
            XTouchOneRoute(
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

private struct XTouchOneMonitorConsole: ConsoleMonitorConsoleBackend {
    var console: XTouchOneConsole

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
            XTouchOneRoute(inputID: inputID, outputID: outputID, deviceID: deviceID, transportOrigin: .physicalUSB),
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

    mutating func requestDisplay(_ display: XTouchOneDisplay, at time: Double) throws -> ConsoleDisplayQueueOutcome {
        switch try console.request(display, at: time) {
        case .queued: .queued
        case .alreadyAccepted: .alreadyAccepted
        case .refused: .refused
        }
    }

    mutating func operate(_ action: XTouchOnePanelAction, at time: Double) throws {
        try console.operate(action, at: time)
    }

    mutating func confirmInitialFaderRelease(generation: UInt64) -> Bool {
        console.confirmInitialFaderRelease(generation: generation)
    }

    mutating func recallFader(
        to target: UInt8, at time: Double, write: @escaping ([UInt8]) -> FeedbackAttemptResult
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

private enum XTouchOneMonitorSpec: ConsoleMonitorDeviceSpec {
    typealias CaptureSpec = XTouchOneCaptureSpec
    typealias RecorderSession = XTouchOneRecorderSession
    typealias Console = XTouchOneMonitorConsole

    static let programName = "xtouch-one-monitor"
    static let sessionClientName = "xtouch-one-session"
    static let deviceDisplayName = "X-Touch One"
    static let modeHelpText = "--mode (Midi|MidiRel|CChg|CChgRel) and --channel (1-16) must match the device mode"
    static let recallRangeHelpText = "recall requires a 0 to 127 target and, on hardware, a generation"
    static let deviceMatcher = MIDIDeviceMatcher(manufacturer: "Behringer", models: ["X-Touch One"])
    static let showExtraFlags: Set<String> = ["--invert-upper", "--invert-lower"]
    static let usage = """
    usage:
      xtouch-one-monitor list [--json]
      xtouch-one-monitor probe  --input <unique-id> [--seconds <n>]
      xtouch-one-monitor record --input <unique-id> --mode <Midi|MidiRel|CChg|CChgRel> [--channel 1-16]
                                --source <hardware|simulation> --out <capture.jsonl>
                                [--seconds <n>] [--firmware <text>] [--note <text>]
      xtouch-one-monitor show   --mode <Midi|MidiRel|CChg|CChgRel> [--channel 1-16] --source <hardware|simulation>
                                [--input <unique-id> --output <unique-id>] [--write]
                                [--invert-upper] [--invert-lower]
                                led <0-34> <off|flash|on> | ring <0-127> | meter <0-127>
                                | lcd <upper> <lower> [black|red|green|yellow|blue|magenta|cyan|white]
                                | segments <24-hex-digits> [<dots-low-hex> <dots-high-hex>]
      xtouch-one-monitor session --source simulation --mode <Midi|MidiRel|CChg|CChgRel> [--channel 1-16]
      xtouch-one-monitor session --source hardware   --mode <Midi|MidiRel|CChg|CChgRel> [--channel 1-16]
                                 --input <unique-id> [--output <unique-id> --write [--allow-recall]]

    list, probe and record never send. probe observes for 10 seconds by default.
    show requires both endpoints with --write and sends one display message.
    session accepts newline-delimited JSON on standard input and responds on standard output.
    """

    static func profileMode(_ profile: XTouchOneMIDIProfile) -> String { profile.mode.rawValue }
    static func profileChannel(_ profile: XTouchOneMIDIProfile) -> UInt8 { profile.channel }

    static func makeRecorderSession(source: DeviceSource, profile: XTouchOneMIDIProfile) throws -> RecorderSession {
        RecorderSession(session: try XTouchOneSession(source: source, profile: profile, displayRate: .unlimited))
    }

    static func makeConsole(
        mock: Bool, profile: XTouchOneMIDIProfile, writeOutput: Bool, allowRecall: Bool
    ) throws -> Console {
        Console(
            console: try XTouchOneConsole(
                link: mock ? .mock : .hardware, profile: profile,
                displayRate: mock ? .unlimited : XTouchOneConsole.hardwareDisplayRate,
                outputPolicy: writeOutput ? .write : .observe,
                mechanismPolicy: allowRecall ? .localRecall : .disabled, demoLinks: false
            )
        )
    }

    static func parseDisplay(_ words: [String], invertUpper: Bool, invertLower: Bool) throws -> XTouchOneDisplay {
        guard words.first == "lcd" || (!invertUpper && !invertLower) else {
            throw ConsoleControlError.invalidArguments("inversion flags require lcd")
        }
        func value(_ index: Int) throws -> UInt8 {
            guard index < words.count, let value = UInt8(words[index]), value < 128 else {
                throw ConsoleControlError.invalidArguments("invalid display arguments")
            }
            return value
        }
        switch words.first {
        case "led":
            let states: [String: XTouchOneButtonLED] = ["off": .off, "flash": .flash, "on": .on]
            guard words.count == 3, let button = XTouchOneButton(rawValue: try value(1)), let state = states[words[2]]
            else { throw ConsoleControlError.invalidArguments("invalid display arguments") }
            return .buttonLED(button, state)
        case "ring" where words.count == 2: return .encoderRing(try value(1))
        case "meter" where words.count == 2: return .meter(try value(1))
        case "lcd" where words.count == 3 || words.count == 4:
            let colors: [String: XTouchOneLCDColor] = [
                "black": .black, "red": .red, "green": .green, "yellow": .yellow,
                "blue": .blue, "magenta": .magenta, "cyan": .cyan, "white": .white
            ]
            guard let color = colors[words.count == 4 ? words[3] : "white"] else {
                throw ConsoleControlError.invalidArguments("invalid display arguments")
            }
            return .lcd(
                upper: words[1], lower: words[2], color: color, invertUpper: invertUpper, invertLower: invertLower
            )
        case "segments" where words.count == 2 || words.count == 4:
            let digits = Array(words[1].utf8)
            guard digits.count == 24 else {
                throw ConsoleControlError.invalidArguments("segments requires exactly 12 hexadecimal segment masks")
            }
            func mask(_ digits: ArraySlice<UInt8>, maximum: UInt8) throws -> UInt8 {
                guard digits.count == 2, digits.first != UInt8(ascii: "+"), digits.first != UInt8(ascii: "-"),
                      let value = UInt8(String(decoding: digits, as: UTF8.self), radix: 16), value <= maximum
                else { throw ConsoleControlError.invalidArguments("invalid display arguments") }
                return value
            }
            let segments = try stride(from: 0, to: digits.count, by: 2).map {
                try mask(digits[$0 ..< ($0 + 2)], maximum: 0x7F)
            }
            let dotsLow = words.count == 4 ? try mask(Array(words[2].utf8)[...], maximum: 0x7F) : 0
            let dotsHigh = words.count == 4 ? try mask(Array(words[3].utf8)[...], maximum: 0x1F) : 0
            return .segmentDisplay(segments: segments, dotsLow: dotsLow, dotsHigh: dotsHigh)
        default: throw ConsoleControlError.invalidArguments("invalid display arguments")
        }
    }

    static func displayTargetID(_ display: XTouchOneDisplay) -> String { display.targetID }
    static func encodeDisplay(_ display: XTouchOneDisplay, profile: XTouchOneMIDIProfile) throws -> [UInt8] {
        try profile.encodeDisplay(display)
    }

    static func parseAction(_ args: [String]) throws -> XTouchOnePanelAction {
        switch args.first {
        case "button" where args.count == 3:
            if let address = UInt8(args[1]), address <= 34, let pressed = Bool(args[2]) {
                return .button(address, pressed: pressed)
            }
        case "foot" where args.count == 2:
            if let pressed = Bool(args[1]) { return .footSwitch(pressed: pressed) }
        case "touch" where args.count == 2:
            if let touched = Bool(args[1]) { return .touch(touched) }
        case "fader" where args.count == 2:
            if let position = UInt8(args[1]), position < 128 { return .fader(position) }
        case "encoder", "jog":
            if args.count == 2, args[1] == "cw" || args[1] == "ccw" {
                return args[0] == "encoder" ? .encoder(clockwise: args[1] == "cw") : .jog(clockwise: args[1] == "cw")
            }
        default: break
        }
        throw ConsoleControlError.invalidArguments("invalid simulated action")
    }

    static func parseRecallTarget(_ raw: String) throws -> UInt8 {
        guard let position = UInt8(raw), position < 128 else {
            throw ConsoleControlError.invalidArguments(recallRangeHelpText)
        }
        return position
    }

    static func isDeviceMIDIError(_ error: any Error) -> Bool { error is XTouchOneMIDIError }

    #if canImport(CoreMIDI)
        static func sendSingleDisplay(
            source: DeviceSource, profile: XTouchOneMIDIProfile,
            inputID: Int32, outputID: Int32, outputIsVirtual: Bool, display: XTouchOneDisplay
        ) throws -> (resultText: String, accepted: Bool) {
            var session = try XTouchOneSession(
                source: source, profile: profile, displayRate: .unlimited, outputPolicy: .write
            )
            try session.attach(
                XTouchOneRoute(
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

ConsoleMonitorCLI.run(XTouchOneMonitorSpec.self)
