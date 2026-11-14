import FaderPortAdapter
import Testing

struct DisplayTests {
    @Test func encodesMonochromeAndRGBDisplaysAndEnforcesGuards() throws {
        let native = try FaderPortMIDIProfile(mode: .native, channel: 1)
        let mcu = try FaderPortMIDIProfile(mode: .mcu, channel: 1)

        #expect(try native.encodeDisplay(.buttonLED(.play, .off)) == [0x90, 0x5E, 0x00])
        #expect(try native.encodeDisplay(.buttonLED(.play, .flash)) == [0x90, 0x5E, 0x01])
        #expect(try native.encodeDisplay(.buttonLED(.play, .on)) == [0x90, 0x5E, 0x7F])

        #expect(throws: FaderPortMIDIError.unsupportedDisplay) {
            try native.encodeDisplay(.buttonLED(.encoderPush, .on))
        }

        #expect(try native.encodeDisplay(.buttonRGB(.link, .red, 127)) == [0x91, 0x05, 127])
        #expect(try native.encodeDisplay(.buttonRGB(.link, .green, 64)) == [0x92, 0x05, 64])
        #expect(try native.encodeDisplay(.buttonRGB(.link, .blue, 0)) == [0x93, 0x05, 0])

        #expect(throws: FaderPortMIDIError.invalidDataByte) {
            try native.encodeDisplay(.buttonRGB(.link, .red, 128))
        }
        #expect(throws: FaderPortMIDIError.unsupportedDisplay) {
            try native.encodeDisplay(.buttonRGB(.play, .red, 127))
        }
        #expect(throws: FaderPortMIDIError.unsupportedDisplay) {
            try mcu.encodeDisplay(.buttonRGB(.link, .red, 127))
        }
    }
}
