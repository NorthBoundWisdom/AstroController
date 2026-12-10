import FaderPortAdapter
import SurfaceDeviceContracts
import Testing

struct MIDIInputTests {
    @Test func profileRejectsNonChannelOneAndDeclaresCapabilities() throws {
        #expect(throws: FaderPortMIDIError.invalidChannel) {
            try FaderPortMIDIProfile(mode: .native, channel: 0)
        }
        #expect(throws: FaderPortMIDIError.invalidChannel) {
            try FaderPortMIDIProfile(mode: .native, channel: 2)
        }
        let native = try FaderPortMIDIProfile(mode: .native, channel: 1)
        let mcu = try FaderPortMIDIProfile(mode: .mcu, channel: 1)
        #expect(native.contextID == "faderport.Native.ch1")
        #expect(mcu.contextID == "faderport.MCU.ch1")

        let caps = try FaderPortMIDIProfile.capabilities()
        #expect(caps.profileID == "faderport-v2")
        #expect(caps.modes.map(\.id) == ["Native", "MCU"])
        let nativeMode = try #require(caps.modes.first { $0.id == "Native" })
        // 25 buttons + fader + foot-switch + encoder.turn = 28 elements
        #expect(nativeMode.elements.count == 28)
        let linkElement = try #require(nativeMode.elements.first { $0.elementID == "button.5" })
        #expect(linkElement.displays.map(\.kind) == ["button-led", "button-rgb"])
        let pushElement = try #require(nativeMode.elements.first { $0.elementID == "button.32" })
        #expect(pushElement.displays.isEmpty && pushElement.effects.isEmpty)
        let faderElement = try #require(nativeMode.elements.first { $0.elementID == "fader" })
        #expect(faderElement.displays.isEmpty && faderElement.effects.map(\.classification) == [.mechanism])
    }

    @Test func decodesButtonsTouchFootswitchFaderAndEncoder() throws {
        let profile = try FaderPortMIDIProfile(mode: .native, channel: 1)
        for button in FaderPortButton.allCases {
            let press = try #require(try profile.decodeSimulatedInput(
                [0x90, button.rawValue, 0x7F],
                generation: 1,
                at: 1
            ))
            #expect(press.elementID == button.elementID && press.kind == .press && press.value == .flag(true))
            let release = try #require(try profile.decodeSimulatedInput(
                [0x90, button.rawValue, 0x00],
                generation: 1,
                at: 2
            ))
            #expect(release.elementID == button.elementID && release.kind == .release && release.value == .flag(false))
            let noteOff = try #require(try profile.decodeSimulatedInput(
                [0x80, button.rawValue, 0x40],
                generation: 1,
                at: 3
            ))
            #expect(noteOff.elementID == button.elementID && noteOff.kind == .release && noteOff.value == .flag(false))
        }

        let touchOn = try #require(try profile.decodeSimulatedInput([0x90, 0x68, 0x7F], generation: 1, at: 4))
        #expect(touchOn.elementID == "fader" && touchOn.kind == .contactBegan && touchOn.value == .flag(true))
        let touchOff = try #require(try profile.decodeSimulatedInput([0x90, 0x68, 0x00], generation: 1, at: 5))
        #expect(touchOff.elementID == "fader" && touchOff.kind == .contactEnded && touchOff.value == .flag(false))

        let footOn = try #require(try profile.decodeSimulatedInput([0x90, 0x66, 0x7F], generation: 1, at: 6))
        #expect(footOn.elementID == "foot-switch" && footOn.kind == .press && footOn.value == .flag(true))

        for pos: UInt16 in [0, 127, 8192, 16383] {
            let bytes = FaderPortMIDIProfile.encodePitchBend(pos)
            let event = try #require(try profile.decodeSimulatedInput(bytes, generation: 1, at: 7))
            #expect(event.elementID == "fader" && event.kind == .absolute && event.value == .number(Double(pos)))
        }

        // Primary CC 0x10 and alternate CC 0x3C
        for cc: UInt8 in [0x10, 0x3C] {
            let cw = try #require(try profile.decodeSimulatedInput([0xB0, cc, 0x01], generation: 1, at: 8))
            #expect(cw.elementID == "encoder.turn" && cw.kind == .relative && cw.value == .number(1))
            let cwFast = try #require(try profile.decodeSimulatedInput([0xB0, cc, 0x03], generation: 1, at: 8))
            #expect(cwFast.value == .number(3))
            let ccw = try #require(try profile.decodeSimulatedInput([0xB0, cc, 0x41], generation: 1, at: 9))
            #expect(ccw.elementID == "encoder.turn" && ccw.kind == .relative && ccw.value == .number(-1))
            let ccwFast = try #require(try profile.decodeSimulatedInput([0xB0, cc, 0x44], generation: 1, at: 9))
            #expect(ccwFast.value == .number(-4))
            #expect(try profile.decodeSimulatedInput([0xB0, cc, 0x00], generation: 1, at: 10) == nil)
            #expect(try profile.decodeSimulatedInput([0xB0, cc, 0x40], generation: 1, at: 10) == nil)
        }

        // Wrong channel or unknown note
        #expect(try profile.decodeSimulatedInput([0x91, 0x5E, 0x7F], generation: 1, at: 11) == nil)
        #expect(try profile.decodeSimulatedInput([0x90, 0x70, 0x7F], generation: 1, at: 11) == nil)
    }
}
