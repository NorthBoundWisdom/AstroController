#if canImport(CoreMIDI)
import CoreMIDI
import FaderPortCoreMIDI
import Foundation
import Testing

private final class Collector: @unchecked Sendable {
    private let lock = NSLock()
    private var stored: [[UInt8]] = []
    func add(_ message: [UInt8]) { lock.withLock { stored.append(message) } }
    func wait(for count: Int) async throws -> [[UInt8]] {
        for _ in 0..<200 {
            let current = lock.withLock { stored }
            if current.count >= count { return current }
            try await Task.sleep(for: .milliseconds(10))
        }
        return lock.withLock { stored }
    }
}

private func uniqueID(_ endpoint: MIDIEndpointRef) -> Int32 {
    var id: Int32 = 0
    MIDIObjectGetIntegerProperty(endpoint, kMIDIPropertyUniqueID, &id)
    return id
}

/// Uses only virtual endpoints this test creates. It never opens an endpoint it did not create.
/// Off by default because hosted runners do not guarantee a MIDI server.
@Test(.enabled(if: ProcessInfo.processInfo.environment["FADERPORT_COREMIDI_TESTS"] == "1"))
func ownedVirtualEndpointsCarryMessagesBothWays() async throws {
    let tag = "faderport-test-\(ProcessInfo.processInfo.processIdentifier)"
    var client = MIDIClientRef()
    #expect(MIDIClientCreateWithBlock(tag as CFString, &client, nil) == noErr)
    defer { MIDIClientDispose(client) }

    let arrived = Collector()
    var destination = MIDIEndpointRef()
    #expect(
        MIDIDestinationCreateWithProtocol(client, "\(tag)-out" as CFString, ._1_0, &destination) { list, _ in
            var reader = FaderPortUniversalPackets.Reader()
            for packet in list.unsafeSequence() {
                let words = withUnsafeBytes(of: packet.pointee.words) {
                    Array($0.bindMemory(to: UInt32.self).prefix(Int(packet.pointee.wordCount)))
                }
                for message in reader.messages(from: words) { arrived.add(message) }
            }
        } == noErr)
    var source = MIDIEndpointRef()
    #expect(MIDISourceCreateWithProtocol(client, "\(tag)-in" as CFString, ._1_0, &source) == noErr)

    let listed = FaderPortMIDIEndpoint.all(.destination).first { $0.uniqueID == uniqueID(destination) }
    #expect(listed?.name == "\(tag)-out" && listed?.isVirtual == true && listed?.direction == .destination)

    let output = try FaderPortMIDIOutput(destinationUniqueID: uniqueID(destination), clientName: "\(tag)-writer")
    try output.write([0x90, 0x5E, 0x7F])
    try output.write([0x91, 0x05, 0x7F])
    #expect(try await arrived.wait(for: 2) == [[0x90, 0x5E, 0x7F], [0x91, 0x05, 0x7F]])
    #expect(throws: FaderPortCoreMIDIError.notEncodable) { try output.write([0xF8]) }

    let received = Collector()
    let input = try FaderPortMIDIInput(sourceUniqueID: uniqueID(source), clientName: "\(tag)-reader") {
        received.add($0)
    }
    for message: [UInt8] in [[0xE0, 0x00, 0x40], [0x90, 0x68, 0x7F]] {
        let words = try #require(FaderPortUniversalPackets.words(for: message))
        var list = MIDIEventList()
        let packet = MIDIEventListInit(&list, ._1_0)
        _ = MIDIEventListAdd(&list, MemoryLayout<MIDIEventList>.size, packet, 0, words.count, words)
        #expect(MIDIReceivedEventList(source, &list) == noErr)
    }
    #expect(try await received.wait(for: 2) == [[0xE0, 0x00, 0x40], [0x90, 0x68, 0x7F]])
    withExtendedLifetime(input) {}
}
#endif
