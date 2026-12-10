import FaderPortAdapter
import SurfaceDeviceContracts
import SurfaceFeedbackPlanning
import Testing

private let route = try! FaderPortRoute(inputID: "in", outputID: "out", transportOrigin: .localVirtual)

struct SessionTests {
    @Test func displayCoalescingSuppressionAndLifecycleInvalidation() throws {
        let profile = try FaderPortMIDIProfile(mode: .native, channel: 1)
        var session = try FaderPortSession(
            source: .simulation, profile: profile,
            displayRate: .bucket(perSecond: 2, burst: 2, failureCooldown: 1),
            outputPolicy: .write
        )
        #expect(try session.requestDisplay(.buttonLED(.play, .on), origin: .local) == .refused(.notConnected))
        try session.attach(route)
        #expect(try session.requestDisplay(.buttonLED(.play, .on), origin: .local) == .refused(.notGranted))

        session.grantDisplay(to: .local)
        #expect(try session.requestDisplay(.buttonLED(.play, .on), origin: .local) == .queued)
        #expect(try session.requestDisplay(.buttonLED(.play, .flash), origin: .local) == .queued)
        let sends = try session.drainDisplay(at: 0)
        #expect(sends.count == 1 && sends[0].bytes == [0x90, 0x5E, 0x01])
        #expect(session.preflight(sends[0]) == .permitted)
        let receipt = try session.complete(sends[0], result: .accepted, at: 0)
        #expect(receipt.creditedToCurrentScope)
        #expect(try session.requestDisplay(.buttonLED(.play, .flash), origin: .local) == .alreadyAccepted)

        // Detach invalidates queued work and resets generation
        #expect(try session.requestDisplay(.buttonLED(.stop, .on), origin: .local) == .queued)
        let detached = try session.detach()
        #expect(detached.startedNewGeneration && detached.discardedDisplayTargets == ["button.93"])
        #expect(try session.observation(of: .faderPosition, at: 1).state == .unknown)
    }

    @Test func withdrawAndFailureCooldown() throws {
        let profile = try FaderPortMIDIProfile(mode: .native, channel: 1)
        var session = try FaderPortSession(
            source: .simulation, profile: profile,
            displayRate: .bucket(perSecond: 2, burst: 2, failureCooldown: 1),
            outputPolicy: .write
        )
        try session.attach(route)
        let client = FaderPortOrigin.remote(client: "ui")
        session.grantDisplay(to: client)
        #expect(try session.requestDisplay(.buttonLED(.solo, .on), origin: client) == .queued)
        session.withdrawDisplay(from: client)
        #expect(session.queuedDisplayTargets.isEmpty)

        session.grantDisplay(to: .local)
        guard case .send(let direct) = try session.writeDisplay(.buttonLED(.mute, .on), origin: .local) else {
            Issue.record("expected direct send")
            return
        }
        _ = try session.complete(direct, result: .rejected(reason: "busy"), at: 5)
        #expect(try session.requestDisplay(.buttonLED(.mute, .on), origin: .local) == .queued)
        #expect(try session.drainDisplay(at: 5.5).isEmpty)
        #expect(try session.drainDisplay(at: 6.1).count == 1)
    }
}
