import FaderPortAdapter
import FaderPortSurface
import SurfaceControlContracts
import SurfacePluginContracts
import Testing

struct SurfaceSimulationTests {
    @Test func simulationSurfaceSupportsInputsFeedbackHoldsAndReset() throws {
        let profile = try FaderPortMIDIProfile(mode: .native, channel: 1)
        var sim = try FaderPortSurfaceSimulation(instanceID: "sim-1", epoch: "ep-1", profile: profile)
        #expect(sim.controls.discovery().source == .simulation)
        #expect(sim.controls.discovery().profile.version == "1.3")

        let input = ControlInput(
            expected: sim.controls.expected, expectedInputSequence: "0",
            controlID: "fader", encoding: "scalar", value: .number(10000)
        )
        let event = try sim.input(input, at: 1)
        #expect(event.mapped_value?.finiteNumber == 10000)
        #expect(sim.console.faderPosition == 10000)

        let led = ControlFeedback(
            expected: sim.controls.expected, controlID: "button.94", kind: "indicator", value: .string("on")
        )
        _ = try sim.feedback(led, at: 2)
        #expect(sim.console.shown.buttonLEDs[0x5E] == .on)

        let touch = ControlInput(
            expected: sim.controls.expected, expectedInputSequence: "1",
            controlID: "fader.touch", encoding: "boolean", value: .bool(true), holdSeconds: 5
        )
        _ = try sim.input(touch, at: 3)
        #expect(sim.console.faderTouched == true)
        try sim.expireHolds(at: 9)
        #expect(sim.console.faderTouched == false)

        let expected = sim.controls.expected
        try sim.reset(expected: expected, sequence: "4", newEpoch: "ep-2")
        #expect(sim.controls.expected.epoch == "ep-2")
    }
}
