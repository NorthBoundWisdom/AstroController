import SurfaceDeviceContracts

/// Documented operating modes of the PreSonus FaderPort v2 (FP2).
/// Both modes communicate on MIDI channel 1; Native mode adds RGB color channels on MIDI channels 2–4.
public enum FaderPortMIDIMode: String, CaseIterable, Sendable {
    case native = "Native"
    case mcu = "MCU"

    public var supportsRGB: Bool { self == .native }
}

/// Every physical button switch on the PreSonus FaderPort v2, keyed by its documented Native/MCU Note ID.
public enum FaderPortButton: UInt8, CaseIterable, Hashable, Sendable {
    case arm = 0x00
    case bypass = 0x03
    case link = 0x05
    case solo = 0x08
    case mute = 0x10
    case encoderPush = 0x20
    case pan = 0x2A
    case prev = 0x2E
    case next = 0x2F
    case channel = 0x36
    case scroll = 0x38
    case master = 0x3A
    case click = 0x3B
    case section = 0x3C
    case marker = 0x3D
    case shift = 0x46
    case read = 0x4A
    case write = 0x4B
    case touch = 0x4D
    case loop = 0x56
    case rewind = 0x5B
    case fastForward = 0x5C
    case stop = 0x5D
    case play = 0x5E
    case record = 0x5F

    public var elementID: String { "button.\(rawValue)" }

    /// The encoder push switch has no backlight LED; the other 24 buttons are backlit.
    public var hasLED: Bool { self != .encoderPush }

    /// The eight RGB-illuminated buttons documented in Native mode.
    public var supportsRGB: Bool {
        switch self {
        case .bypass, .touch, .write, .read, .link, .pan, .channel, .scroll: true
        default: false
        }
    }

    public static var allAddresses: [UInt8] { allCases.map(\.rawValue) }
}

public enum FaderPortMIDIError: Error, Equatable, Sendable {
    case invalidChannel
    case invalidFaderRate
    case invalidRecallTime
    case invalidDataByte
    case unsupportedDisplay
    case invalidRoute
    case unknownSend
}

enum Address {
    static let encoderPrimary: UInt8 = 0x10
    static let encoderAlternate: UInt8 = 0x3C
    static let footSwitch: UInt8 = 0x66
    static let touch: UInt8 = 0x68
}

enum Element {
    static let fader = "fader"
    static let encoder = "encoder.turn"
    static let footSwitch = "foot-switch"
}

/// A selected FaderPort mode and MIDI channel (channel 1 for Native and MCU). Selection has no device I/O.
public struct FaderPortMIDIProfile: Equatable, Sendable {
    public static let faderMaximum: UInt16 = 16383

    public let mode: FaderPortMIDIMode
    public let channel: UInt8
    var channelNibble: UInt8 { channel - 1 }
    /// Mode and channel select the interpretation, so both belong to the context identity.
    public var contextID: String { "faderport.\(mode.rawValue).ch\(channel)" }

    public init(mode: FaderPortMIDIMode = .native, channel: UInt8 = 1) throws {
        // PreSonus Native mode reserves MIDI channels 2–4 (0x91–0x93) for RGB LED intensity,
        // so both Native and MCU operate on MIDI channel 1.
        guard channel == 1 else { throw FaderPortMIDIError.invalidChannel }
        self.mode = mode
        self.channel = channel
    }

    public static func encodePitchBend(_ position: UInt16) -> [UInt8] {
        let clamped = min(position, faderMaximum)
        return [0xE0, UInt8(clamped & 0x7F), UInt8((clamped >> 7) & 0x7F)]
    }

    public static func decodePitchBend(_ lsb: UInt8, _ msb: UInt8) -> UInt16 {
        UInt16(lsb & 0x7F) | (UInt16(msb & 0x7F) << 7)
    }

    /// The subset implemented by the offline adapter: inputs, display effects and the fader's motor target.
    public static func capabilities() throws -> DeviceCapabilities {
        let modes = try FaderPortMIDIMode.allCases.map { mode in
            let buttonInputs = [
                InputCapability(kind: .press, valueKind: .flag),
                InputCapability(kind: .release, valueKind: .flag)
            ]
            let buttons = try FaderPortButton.allCases.map { button -> ElementCapability in
                var displays: [DisplayCapability] = []
                var effects: [EffectCapability] = []
                if button.hasLED {
                    displays.append(try DisplayCapability(kind: "button-led", valueKind: .text))
                    effects.append(try EffectCapability(kind: "button-led", classification: .display, sideEffects: []))
                }
                if mode.supportsRGB && button.supportsRGB {
                    displays.append(try DisplayCapability(kind: "button-rgb", valueKind: .number))
                    effects.append(try EffectCapability(kind: "button-rgb", classification: .display, sideEffects: []))
                }
                return try ElementCapability(
                    elementID: button.elementID, inputs: buttonInputs, displays: displays, effects: effects
                )
            }
            let fader = try ElementCapability(
                elementID: Element.fader,
                inputs: [
                    InputCapability(kind: .absolute, valueKind: .number),
                    InputCapability(kind: .contactBegan, valueKind: .flag),
                    InputCapability(kind: .contactEnded, valueKind: .flag)
                ], displays: [],
                effects: [
                    EffectCapability(
                        kind: "motor-target", classification: .mechanism,
                        sideEffects: []
                    )
                ]
            )
            let foot = try ElementCapability(
                elementID: Element.footSwitch, inputs: buttonInputs,
                displays: [], effects: []
            )
            let encoder = try ElementCapability(
                elementID: Element.encoder,
                inputs: [InputCapability(kind: .relative, valueKind: .number)],
                displays: [], effects: []
            )
            return try ProtocolModeCapability(
                id: mode.rawValue, elements: buttons + [fader, foot, encoder]
            )
        }
        return try DeviceCapabilities(profileID: "faderport-v2", modes: modes)
    }
}
