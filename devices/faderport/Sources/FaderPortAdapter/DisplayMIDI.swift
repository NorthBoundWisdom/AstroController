public enum FaderPortButtonLED: UInt8, Sendable {
    case off = 0x00
    case flash = 0x01
    case on = 0x7F
}

public enum FaderPortRGBChannel: String, CaseIterable, Hashable, Sendable {
    case red, green, blue

    public var statusByte: UInt8 {
        switch self {
        case .red: 0x91
        case .green: 0x92
        case .blue: 0x93
        }
    }
}

public struct FaderPortRGB: Equatable, Hashable, Sendable {
    public var red: UInt8
    public var green: UInt8
    public var blue: UInt8

    public init(red: UInt8, green: UInt8, blue: UInt8) {
        self.red = min(red, 127)
        self.green = min(green, 127)
        self.blue = min(blue, 127)
    }

    public static let white = Self(red: 127, green: 127, blue: 127)
    public static let red = Self(red: 127, green: 0, blue: 0)
    public static let green = Self(red: 0, green: 127, blue: 0)
    public static let blue = Self(red: 0, green: 72, blue: 127)
    public static let cyan = Self(red: 0, green: 127, blue: 127)
    public static let amber = Self(red: 127, green: 84, blue: 0)
    public static let magenta = Self(red: 127, green: 0, blue: 127)
}

public enum FaderPortDisplay: Equatable, Sendable {
    case buttonLED(FaderPortButton, FaderPortButtonLED)
    case buttonRGB(FaderPortButton, FaderPortRGBChannel, UInt8)
}

extension FaderPortDisplay {
    /// The stable display target, also used as the repaint queue key.
    public var targetID: String {
        switch self {
        case .buttonLED(let button, _): button.elementID
        case .buttonRGB(let button, let channel, _): "\(button.elementID).\(channel.rawValue)"
        }
    }
}

extension FaderPortMIDIProfile {
    /// The final wire check: true only for the display messages this adapter encodes.
    /// A fader Pitch Bend target (0xE0) is never a display payload in any mode.
    func isDisplayPayload(_ bytes: [UInt8]) -> Bool {
        guard bytes.count == 3, bytes[1] < 0x80, bytes[2] < 0x80 else { return false }
        let status = bytes[0]
        if status == (0x90 | channelNibble),
            let button = FaderPortButton(rawValue: bytes[1]),
            button.hasLED,
            FaderPortButtonLED(rawValue: bytes[2]) != nil
        {
            return true
        }
        if mode.supportsRGB, (0x91...0x93).contains(status),
            let button = FaderPortButton(rawValue: bytes[1]),
            button.supportsRGB
        {
            return true
        }
        return false
    }

    /// Builds one complete 3-byte display message in memory for offline inspection.
    public func encodeDisplay(_ display: FaderPortDisplay) throws -> [UInt8] {
        switch display {
        case .buttonLED(let button, let state):
            guard button.hasLED else { throw FaderPortMIDIError.unsupportedDisplay }
            return [0x90 | channelNibble, button.rawValue, state.rawValue]
        case .buttonRGB(let button, let colorChannel, let value):
            guard mode.supportsRGB, button.supportsRGB else { throw FaderPortMIDIError.unsupportedDisplay }
            guard value < 0x80 else { throw FaderPortMIDIError.invalidDataByte }
            return [colorChannel.statusByte, button.rawValue, value]
        }
    }
}
