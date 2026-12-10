import FaderPortAdapter
import FaderPortSimulator
import FaderPortSurface
import SurfaceControlContracts
import SurfaceFeedbackPlanning
import SurfacePluginContracts
import Testing

struct HardwareSurfaceTests {
    @Test func hardwareSurfaceEnforcesReadOnlyInputAndDisplayOnlyFeedback() throws {
        let profile = try FaderPortMIDIProfile(mode: .native, channel: 1)
        var surface = try FaderPortHardwareSurface(
            instanceID: "inst-1", epoch: "ep-1", profile: profile,
            displayRate: .unlimited, outputPolicy: .write,
            hardwareWriterID: "hw", remoteWriterID: "remote"
        )

        let discovery = surface.controls.discovery()
        #expect(discovery.source == .hardware)
        #expect(discovery.profile.id == "faderport.v2.hardware")
        #expect(discovery.profile.version == "1.4")
        #expect(discovery.profile.controls.allSatisfy { $0.accepts_input == false })
        let faderDesc = try #require(discovery.profile.controls.first { $0.id == "fader" })
        #expect(faderDesc.feedback_kinds.isEmpty)

        let route = try FaderPortRoute(inputID: "in", outputID: "out", transportOrigin: .physicalUSB)
        try surface.transition(epoch: "ep-2", route: route, at: 1)

        let device = FaderPortSimulatedDevice(mode: .native, channel: 1)
        let received = try surface.receive(device.moveFader(to: 8192), at: 2)
        let faderEvent = try #require(received)
        #expect(faderEvent.control_id == "fader" && faderEvent.value == .number(8192))

        let playLED = ControlFeedback(
            expected: surface.controls.expected, controlID: "button.94", kind: "indicator", value: .string("on")
        )
        let send = try surface.issueDisplay(playLED, allowed: true, at: 3)
        #expect(send.bytes == [0x90, 0x5E, 0x7F] && surface.preflight(send) == .permitted)
        let fbEvent = try surface.completeDisplay(send, for: playLED, result: .accepted, at: 3)
        #expect(fbEvent.control_id == "button.94")

        // Fader motor feedback is impossible through the surface contract
        let faderFeedback = ControlFeedback(
            expected: surface.controls.expected, controlID: "fader", kind: "value", value: .number(8192)
        )
        #expect(throws: ControlContractError.self) {
            _ = try surface.issueDisplay(faderFeedback, allowed: true, at: 4)
        }
    }
}
