import ConsoleCoreMIDI
import Testing

struct AutoConnectionTests {
    @Test func selectsPreferredOrSingleOnlineDevice() {
        #expect(MIDIAutoConnection.selectInput(preferred: nil, online: []) == nil)
        #expect(MIDIAutoConnection.selectInput(preferred: nil, online: [42]) == 42)
        #expect(MIDIAutoConnection.selectInput(preferred: nil, online: [42, 43]) == nil)
        #expect(MIDIAutoConnection.selectInput(preferred: 43, online: [42, 43]) == 43)
        #expect(MIDIAutoConnection.selectInput(preferred: 99, online: [42, 43]) == nil)
    }

    @Test func deviceMatcherRespectsManufacturerModelAndPhysicality() {
        let faderPort = MIDIDeviceMatcher(manufacturer: "PreSonus", models: ["PreSonus FP2", "FaderPort"])
        #expect(faderPort.matches(manufacturer: "presonus", model: "PreSonus FP2", isVirtual: false))
        #expect(faderPort.matches(manufacturer: "PreSonus", model: "FaderPort", isVirtual: false))
        #expect(!faderPort.matches(manufacturer: "PreSonus", model: "FaderPort", isVirtual: true))
        #expect(!faderPort.matches(manufacturer: "Behringer", model: "FaderPort", isVirtual: false))

        let xtouchOne = MIDIDeviceMatcher(manufacturer: "Behringer", models: ["X-Touch One"])
        #expect(xtouchOne.matches(manufacturer: "BEHRINGER", model: "X-Touch One", isVirtual: false))
        #expect(!xtouchOne.matches(manufacturer: "Behringer", model: "X-Touch Compact", isVirtual: false))
        #expect(!xtouchOne.matches(manufacturer: "Behringer", model: "X-Touch One", isVirtual: true))
    }
}
