import FaderPortCoreMIDI
import Testing

struct UniversalPacketTests {
    @Test func roundTripsChannelPitchBendAndSysExMessages() throws {
        let messages: [[UInt8]] = [
            [0x90, 0x5E, 0x7F],
            [0x91, 0x05, 0x40],
            [0xB0, 0x10, 0x01],
            [0xE0, 0x00, 0x40],
            [0xF0, 0x00, 0x01, 0x06, 0x02, 0xF7],
        ]
        var reader = FaderPortUniversalPackets.Reader()
        for message in messages {
            let words = try #require(FaderPortUniversalPackets.words(for: message))
            #expect(reader.messages(from: words) == [message])
        }
        #expect(reader.droppedPacketCount == 0)
        #expect(FaderPortUniversalPackets.words(for: [0xF8]) == nil)
    }
}
