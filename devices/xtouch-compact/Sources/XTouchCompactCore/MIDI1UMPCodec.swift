import ConsoleCoreMIDI
import Foundation

/// MIDI 1.0 channel-voice messages as Universal MIDI Packets (message type 0x2).
/// Delegates UMP bit-packing and decoding to the shared `ConsoleCoreMIDI` package.
public enum MIDI1UMPCodec {
    public static func decode(_ word: UInt32) -> MIDIMessage? {
        guard let decoded = MIDIUniversalPackets.decodeChannelVoice(word) else { return nil }
        switch decoded.statusNibble {
        case 0x8: return .noteOff(channel: decoded.channel, number: decoded.data1, velocity: decoded.data2)
        case 0x9:
            return decoded.data2 == 0
                ? .noteOff(channel: decoded.channel, number: decoded.data1, velocity: 0)
                : .noteOn(channel: decoded.channel, number: decoded.data1, velocity: decoded.data2)
        case 0xB: return .controlChange(channel: decoded.channel, number: decoded.data1, value: decoded.data2)
        case 0xC: return .programChange(channel: decoded.channel, number: decoded.data1)
        case 0xE: return .pitchBend(channel: decoded.channel, value: UInt16(decoded.data1) | (UInt16(decoded.data2) << 7))
        default: return nil
        }
    }

    public static func encode(_ message: MIDIMessage, group: UInt8 = 0) -> UInt32 {
        let status: UInt8
        let channel: UInt8
        let data1: UInt8
        let data2: UInt8
        switch message {
        case let .noteOff(c, n, v): (status, channel, data1, data2) = (0x8, c, n, v)
        case let .noteOn(c, n, v): (status, channel, data1, data2) = (0x9, c, n, v)
        case let .controlChange(c, n, v): (status, channel, data1, data2) = (0xB, c, n, v)
        case let .programChange(c, n): (status, channel, data1, data2) = (0xC, c, n, 0)
        case let .pitchBend(c, v):
            (status, channel, data1, data2) = (0xE, c, UInt8(v & 0x7F), UInt8((v >> 7) & 0x7F))
        }
        return MIDIUniversalPackets.channelVoiceWord(
            statusNibble: status, channel: channel, data1: data1, data2: data2, group: group
        )
    }
}
