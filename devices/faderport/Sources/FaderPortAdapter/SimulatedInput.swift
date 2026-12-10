import SurfaceDeviceContracts

extension FaderPortMIDIProfile {
    /// Decodes one complete MIDI 1.0 channel message from an offline fixture.
    /// The generation and time come from the simulation caller.
    public func decodeSimulatedInput(
        _ message: [UInt8], generation: UInt64, at: Double,
        mappingRevision: String? = nil
    ) throws -> DeviceInputEvent? {
        guard let input = decodeInput(message) else { return nil }
        let context = try DeviceContext(
            id: contextID,
            generation: String(generation), mappingRevision: mappingRevision
        )
        let endpoint = try EndpointProvenance(
            endpointID: nil, deviceID: nil,
            connectionGeneration: generation, transportOrigin: .unknown
        )
        return try DeviceInputEvent(
            elementID: input.id, kind: input.kind, value: input.value,
            context: context, endpoint: endpoint, source: .simulation, at: at
        )
    }

    /// Device facts only. Callers attach context, endpoint, source and time.
    func decodeInput(_ message: [UInt8]) -> (id: String, kind: InputKind, value: DeviceValue)? {
        guard message.count == 3, message[0] & 0x0F == channelNibble,
              message[1] < 0x80, message[2] < 0x80
        else { return nil }
        let status = message[0] & 0xF0
        let data1 = message[1]
        let data2 = message[2]

        if status == 0xE0 {
            let value = Self.decodePitchBend(data1, data2)
            return (Element.fader, .absolute, .number(Double(value)))
        }
        if status == 0x90 || status == 0x80 {
            let pressed: Bool? = status == 0x80 ? false : Self.switchState(data2)
            guard let pressed else { return nil }
            if data1 == Address.touch {
                return (Element.fader, pressed ? .contactBegan : .contactEnded, .flag(pressed))
            }
            if data1 == Address.footSwitch {
                return (Element.footSwitch, pressed ? .press : .release, .flag(pressed))
            }
            if let button = FaderPortButton(rawValue: data1) {
                return (button.elementID, pressed ? .press : .release, .flag(pressed))
            }
            return nil
        }
        if status == 0xB0, data1 == Address.encoderPrimary || data1 == Address.encoderAlternate {
            guard let delta = Self.turnDelta(data2) else { return nil }
            return (Element.encoder, .relative, .number(delta))
        }
        return nil
    }

    private static func switchState(_ data: UInt8) -> Bool? {
        switch data {
        case 0: false
        case 127: true
        default: nil
        }
    }

    /// PreSonus Native / MCU relative encoder encoding:
    /// bit 6 (0x40) is direction; lower 6 bits (1...63) give step count.
    private static func turnDelta(_ data: UInt8) -> Double? {
        let magnitude = Int(data & 0x3F)
        guard magnitude > 0 else { return nil }
        return (data & 0x40) == 0 ? Double(magnitude) : Double(-magnitude)
    }
}
