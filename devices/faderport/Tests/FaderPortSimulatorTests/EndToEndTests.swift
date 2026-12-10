import FaderPortAdapter
import FaderPortSimulator
import SurfaceDeviceContracts
import SurfaceFeedbackPlanning
import Testing

struct EndToEndTests {
    @Test func simulatorAndAdapterAgreeAcrossAllInputsAndDisplays() throws {
        for mode in FaderPortMIDIMode.allCases {
            let profile = try FaderPortMIDIProfile(mode: mode, channel: 1)
            let route = try FaderPortRoute(inputID: "in", outputID: "out", transportOrigin: .localVirtual)
            var session = try FaderPortSession(
                source: .simulation, profile: profile, displayRate: .unlimited,
                outputPolicy: .write, mechanismPolicy: .localRecall
            )
            try session.attach(route)
            session.grantDisplay(to: .local)
            var device = FaderPortSimulatedDevice(mode: mode, channel: 1)

            // Every button input
            for button in FaderPortButton.allCases {
                let p = try session.receive(device.setButton(button.rawValue, pressed: true), at: 1)
                let r = try session.receive(device.setButton(button.rawValue, pressed: false), at: 2)
                guard case .event(let pe) = p, case .event(let re) = r else {
                    Issue.record("expected events for \(button)")
                    return
                }
                #expect(pe.elementID == button.elementID && pe.kind == .press)
                #expect(re.elementID == button.elementID && re.kind == .release)
            }

            // Every backlit button LED
            for button in FaderPortButton.allCases where button.hasLED {
                for state in [FaderPortButtonLED.on, .flash, .off] {
                    _ = try session.requestDisplay(.buttonLED(button, state), origin: .local)
                    for send in try session.drainDisplay(at: 3) {
                        #expect(session.preflight(send) == .permitted)
                        device.receive(send.bytes)
                        _ = try session.complete(send, result: .accepted, at: 3)
                    }
                    #expect(device.buttonLEDs[button.rawValue] == state)
                }
            }

            // RGB channels in Native mode
            if mode.supportsRGB {
                for button in FaderPortButton.allCases where button.supportsRGB {
                    for (channel, value) in [(FaderPortRGBChannel.red, UInt8(100)), (.green, 50), (.blue, 25)] {
                        _ = try session.requestDisplay(.buttonRGB(button, channel, value), origin: .local)
                    }
                    for send in try session.drainDisplay(at: 4) {
                        #expect(session.preflight(send) == .permitted)
                        device.receive(send.bytes)
                        _ = try session.complete(send, result: .accepted, at: 4)
                    }
                    #expect(device.buttonRGB[button.rawValue] == FaderPortRGB(red: 100, green: 50, blue: 25))
                }
            }

            // No display traffic ever touches the motor
            #expect(device.faderTargets.isEmpty)
            #expect(device.ignored.isEmpty)

            // Guarded local motor recall
            _ = try session.receive(device.setFaderTouched(true), at: 5)
            _ = try session.receive(device.moveFader(to: 12000), at: 6)
            _ = try session.receive(device.setFaderTouched(false), at: 7)
            guard case .send(let recall) = try session.recallFader(to: 8192, at: 8) else {
                Issue.record("expected motor recall send")
                return
            }
            #expect(session.preflight(recall) == .permitted)
            device.receive(recall.bytes)
            _ = try session.complete(recall, result: .accepted, at: 8)
            #expect(device.faderTargets == [8192])
        }
    }
}
