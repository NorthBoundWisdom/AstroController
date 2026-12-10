import FaderPortAdapter

/// A model of the documented PreSonus FaderPort v2 MIDI tables, written independently of the adapter's codec.
/// It stands in for the device in offline tests. It is not evidence of how the hardware behaves.
public struct FaderPortSimulatedDevice: Equatable, Sendable {
    public let mode: FaderPortMIDIMode
    public let channel: UInt8

    public private(set) var buttonLEDs: [UInt8: FaderPortButtonLED] = [:]
    public private(set) var buttonRGB: [UInt8: FaderPortRGB] = [:]
    /// Every 14-bit Pitch Bend target the device received. The documentation says the motor follows these.
    public private(set) var faderTargets: [UInt16] = []
    public private(set) var ignored: [[UInt8]] = []

    private static let rgbAddresses: Set<UInt8> = [0x03, 0x05, 0x2A, 0x36, 0x38, 0x4A, 0x4B, 0x4D]
    private static let ledAddresses: Set<UInt8> = [
        0x00, 0x03, 0x05, 0x08, 0x10, 0x2A, 0x2E, 0x2F, 0x36, 0x38, 0x3A, 0x3B,
        0x3C, 0x3D, 0x46, 0x4A, 0x4B, 0x4D, 0x56, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F
    ]
    private static let validButtonAddresses: Set<UInt8> = ledAddresses.union([0x20])

    public init(mode: FaderPortMIDIMode = .native, channel: UInt8 = 1) {
        precondition(channel == 1)
        self.mode = mode
        self.channel = channel
    }

    // MARK: Operator actions. Each returns the bytes the device transmits.

    public func setButton(_ address: UInt8, pressed: Bool) -> [UInt8] {
        precondition(Self.validButtonAddresses.contains(address))
        return [0x90, address, pressed ? 0x7F : 0x00]
    }

    public func setFootSwitch(pressed: Bool) -> [UInt8] { [0x90, 0x66, pressed ? 0x7F : 0x00] }
    public func setFaderTouched(_ touched: Bool) -> [UInt8] { [0x90, 0x68, touched ? 0x7F : 0x00] }

    public func moveFader(to position: UInt16) -> [UInt8] {
        let clamped = min(position, 16383)
        return [0xE0, UInt8(clamped & 0x7F), UInt8((clamped >> 7) & 0x7F)]
    }

    public func turnEncoder(clockwise: Bool, steps: UInt8 = 1) -> [UInt8] {
        let magnitude = min(max(steps, 1), 63)
        return [0xB0, 0x10, clockwise ? magnitude : (0x40 | magnitude)]
    }

    // MARK: Messages from the host.

    public mutating func receive(_ message: [UInt8]) {
        guard message.count == 3, message[1] < 0x80, message[2] < 0x80 else {
            ignored.append(message)
            return
        }
        let status = message[0], data1 = message[1], data2 = message[2]
        if status == 0x90, Self.ledAddresses.contains(data1) {
            if data2 == 0x00 {
                buttonLEDs[data1] = .off
            } else if data2 == 0x01 {
                buttonLEDs[data1] = .flash
            } else if data2 == 0x7F {
                buttonLEDs[data1] = .on
            } else {
                ignored.append(message)
            }
        } else if mode == .native, (0x91 ... 0x93).contains(status), Self.rgbAddresses.contains(data1) {
            var color = buttonRGB[data1] ?? .white
            switch status {
            case 0x91: color.red = data2
            case 0x92: color.green = data2
            case 0x93: color.blue = data2
            default: break
            }
            buttonRGB[data1] = color
        } else if status == 0xE0 {
            let value = UInt16(data1) | (UInt16(data2) << 7)
            faderTargets.append(value)
        } else {
            ignored.append(message)
        }
    }
}
