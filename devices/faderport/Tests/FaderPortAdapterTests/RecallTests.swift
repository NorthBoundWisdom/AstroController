import FaderPortAdapter
import SurfaceDeviceContracts
import SurfaceFeedbackPlanning
import Testing

private let route = try! FaderPortRoute(inputID: "in", outputID: "out", transportOrigin: .localVirtual)

private func makeSession(
    output: FaderPortOutputPolicy = .write,
    mechanism: FaderPortMechanismPolicy = .localRecall, faderRateHz: Int = 10
) throws -> FaderPortSession {
    var session = try FaderPortSession(
        source: .simulation, profile: FaderPortMIDIProfile(mode: .native, channel: 1),
        displayRate: .unlimited, outputPolicy: output, mechanismPolicy: mechanism, faderRateHz: faderRateHz
    )
    try session.attach(route)
    return session
}

private func release(_ session: inout FaderPortSession) throws {
    _ = try session.receive([0x90, 0x68, 0x7F], at: 0)
    _ = try session.receive([0x90, 0x68, 0x00], at: 0)
}

struct RecallTests {
    @Test func recallIsRefusedUnlessEveryConditionHolds() throws {
        var defaults = try FaderPortSession(
            source: .simulation, profile: FaderPortMIDIProfile(mode: .native, channel: 1),
            displayRate: .unlimited
        )
        #expect(defaults.mechanismPolicy == .disabled && defaults.outputPolicy == .observe)
        #expect(try defaults.recallFader(to: 1000) == .refused(.notConnected))

        var observing = try makeSession(output: .observe)
        try release(&observing)
        #expect(try observing.recallFader(to: 1000) == .refused(.observeOnly))

        var disabled = try makeSession(mechanism: .disabled)
        try release(&disabled)
        #expect(try disabled.recallFader(to: 1000) == .refused(.mechanismDisabled))

        var session = try makeSession()
        #expect(try session.recallFader(to: 1000) == .refused(.contactUnknown))
        _ = try session.receive(FaderPortMIDIProfile.encodePitchBend(2000), at: 0)
        #expect(try session.recallFader(to: 1000) == .refused(.contactUnknown), "position is not contact evidence")
        _ = try session.receive([0x90, 0x68, 0x7F], at: 0)
        #expect(try session.recallFader(to: 1000) == .refused(.touched))
        _ = try session.receive([0x90, 0x68, 0x00], at: 0)
        #expect(try session.recallFader(to: 16384) == .refused(.invalidPosition))

        guard case .send(let send) = try session.recallFader(to: 8192) else {
            Issue.record("expected a send")
            return
        }
        #expect(send.bytes == [0xE0, 0x00, 0x40] && session.preflight(send) == .permitted)
        #expect(send.plan.requiredDirections == [.mechanism] && send.plan.affectedElements == ["fader"])
        #expect(send.plan.origin == .local && send.plan.deliveryMode == .direct)
    }

    @Test func initialLocalConfirmationIsScopedAndNeverOverridesTouch() throws {
        var session = try makeSession()
        let generation = session.generation
        #expect(!session.faderRecallReady)
        let confirmed = session.confirmInitialFaderRelease(generation: generation)
        #expect(confirmed)
        #expect(session.faderRecallReady)
        #expect(try session.observation(of: .faderContact, at: 0).state == .unknown)
        guard case .send(let first) = try session.recallFader(to: 0, at: 0) else {
            Issue.record("expected first recall to be permitted")
            return
        }
        #expect(session.preflight(first) == .permitted)
        _ = try session.receive([0x90, 0x68, 0x7F], at: 1)
        let confirmedWhileTouched = session.confirmInitialFaderRelease(generation: generation)
        #expect(confirmedWhileTouched)
        #expect(!session.faderRecallReady && session.preflight(first) != .permitted)
        _ = try session.receive([0x90, 0x68, 0x00], at: 2)
        #expect(session.faderRecallReady && session.preflight(first) != .permitted)
        try session.detach()
        try session.attach(route)
        let stale = session.confirmInitialFaderRelease(generation: generation)
        #expect(!stale)
        #expect(!session.faderRecallReady)
    }

    @Test func smallChangesAndReversalsDoNotWakeTheMotor() throws {
        var session = try makeSession()
        try release(&session)
        _ = try session.receive(FaderPortMIDIProfile.encodePitchBend(5000), at: 0)
        #expect(try session.recallFader(to: 5128, at: 0) == .suppressed(.withinDeadband))
        guard case .send(let up) = try session.recallFader(to: 5200, at: 0) else {
            Issue.record("200 units forward should move")
            return
        }
        _ = try session.complete(up, result: .accepted, at: 0)
        #expect(try session.recallFader(to: 5200, at: 1) == .suppressed(.duplicateTarget))
        _ = try session.receive(FaderPortMIDIProfile.encodePitchBend(5200), at: 2)
        #expect(try session.recallFader(to: 5300, at: 2) == .suppressed(.withinDeadband))
        #expect(try session.recallFader(to: 4950, at: 2) == .suppressed(.withinHysteresis))
        guard case .send(let down) = try session.recallFader(to: 4900, at: 2) else {
            Issue.record("300 units should reverse")
            return
        }
        _ = try session.complete(down, result: .accepted, at: 2)
        _ = try session.receive([0x90, 0x68, 0x7F], at: 4)
        _ = try session.receive(FaderPortMIDIProfile.encodePitchBend(12000), at: 5)
        _ = try session.receive([0x90, 0x68, 0x00], at: 6)
        guard case .send = try session.recallFader(to: 4900, at: 7) else {
            Issue.record("manual travel permits a fresh recall to the old target")
            return
        }
    }

    @Test func rateLimitAndPositionInvalidation() throws {
        var session = try makeSession(faderRateHz: 10)
        try release(&session)
        _ = try session.receive(FaderPortMIDIProfile.encodePitchBend(1000), at: 0)
        guard case .send(let send) = try session.recallFader(to: 8192, at: 0) else {
            Issue.record("expected first send")
            return
        }
        #expect(try session.recallFader(to: 9000, at: 0.5) == .refused(.recallPending))
        _ = try session.complete(send, result: .accepted, at: 1.0)
        #expect(try session.observation(of: .faderPosition, at: 1.01).state == .unknown)
        #expect(try session.recallFader(to: 4000, at: 1.05) == .refused(.rateLimited))
        guard case .send = try session.recallFader(to: 4000, at: 1.1) else {
            Issue.record("expected recall after 100ms")
            return
        }
    }
}
