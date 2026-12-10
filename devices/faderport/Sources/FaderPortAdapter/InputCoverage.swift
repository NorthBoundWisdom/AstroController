import SurfaceDeviceContracts

/// Tallies which documented inputs a capture actually contained, for the arrival sampling pass.
/// It reviews recorded messages only and concludes nothing about hardware qualification.
public struct FaderPortInputCoverage: Equatable, Sendable {
    public static let unrecognizedLimit = 64

    public let profile: FaderPortMIDIProfile
    public private(set) var seen: Set<String> = []
    /// One-based channels of channel messages that arrived outside the selected channel.
    public private(set) var otherChannels: Set<UInt8> = []
    /// The first distinct messages the selected mode does not document.
    public private(set) var unrecognized: [[UInt8]] = []
    public private(set) var unrecognizedCount = 0

    public init(profile: FaderPortMIDIProfile) { self.profile = profile }

    /// Every item a complete sampling pass shows, in a stable order (58 items total).
    public var required: [String] {
        let edges = ["press", "release"]
        return FaderPortButton.allCases.flatMap { button in edges.map { "\(button.elementID):\($0)" } }
            + edges.map { "\(Element.footSwitch):\($0)" }
            + ["contactBegan", "contactEnded", "min", "max"].map { "\(Element.fader):\($0)" }
            + ["+1", "-1"].map { "\(Element.encoder):\($0)" }
    }

    public var missing: [String] { required.filter { !seen.contains($0) } }

    public mutating func beginGeneration() {}

    public mutating func record(_ message: [UInt8]) {
        guard let input = profile.decodeInput(message) else {
            unrecognizedCount += 1
            if (2 ... 3).contains(message.count), let status = message.first,
               (0x80 ... 0xEF).contains(status), status & 0x0F != profile.channel - 1
            {
                otherChannels.insert((status & 0x0F) + 1)
            }
            if unrecognized.count < Self.unrecognizedLimit, !unrecognized.contains(message) {
                unrecognized.append(message)
            }
            return
        }
        guard case .number(let number) = input.value else {
            seen.insert("\(input.id):\(input.kind.rawValue)")
            return
        }
        if input.kind == .relative {
            seen.insert("\(input.id):\(number > 0 ? "+1" : "-1")")
        } else if input.id == Element.fader {
            // FaderPort v2 uses 10-bit ADC steps across 0...16383 (step 16); top value may be 16368..16383.
            if number <= 16 { seen.insert("\(input.id):min") }
            if number >= Double(FaderPortMIDIProfile.faderMaximum - 16) { seen.insert("\(input.id):max") }
        }
    }
}
