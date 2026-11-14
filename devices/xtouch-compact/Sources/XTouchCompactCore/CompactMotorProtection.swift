/// Both software banks address the same nine physical motors.
package struct CompactMotorProtection: Sendable {
    package struct Attempt {
        package let index: Int
        package let revision: UInt64
        let target: Int
        let direction: Int
    }

    private struct Fader: Sendable {
        var revision: UInt64 = 0
        var inFlightRevision: UInt64?
        var lastAttempt: Double?
        var target: Int?
        var direction = 0
    }

    private var faders = Array(repeating: Fader(), count: 9)
    package init() {}

    package func revision(_ index: Int) -> UInt64 {
        faders[index - 1].revision
    }

    package mutating func invalidate(_ index: Int) {
        let i = index - 1
        faders[i].revision &+= 1
        faders[i].target = nil
        faders[i].direction = 0
    }

    package mutating func invalidateAll(newRoute: Bool = false) {
        for index in 1 ... 9 {
            invalidate(index)
            if newRoute {
                faders[index - 1].inFlightRevision = nil
                faders[index - 1].lastAttempt = nil
            }
        }
    }

    /// Reserve immediately before calling the transport. A failed attempt also consumes its time slot.
    package mutating func begin(_ index: Int, target: UInt8, observed: UInt8?, at time: Double,
                                revision: UInt64) -> Attempt?
    {
        let fader = faders[index - 1]
        guard time.isFinite, fader.inFlightRevision == nil, fader.revision == revision else { return nil }
        if let lastAttempt = fader.lastAttempt, time < lastAttempt + 0.1 {
            return nil
        }
        let goal = Int(target)

        // A fresh physical position report takes precedence over a stale command.
        let delta = goal - (observed.map(Int.init) ?? fader.target ?? goal)
        if observed != nil || fader.target != nil, abs(delta) <= 1 || (delta * fader.direction < 0 && abs(delta) <= 2) {
            return nil
        }
        faders[index - 1].inFlightRevision = revision
        faders[index - 1].lastAttempt = time
        return Attempt(index: index, revision: revision, target: goal, direction: delta.signum())
    }

    package mutating func finish(_ attempt: Attempt, accepted: Bool, at time: Double) {
        let i = attempt.index - 1
        guard faders[i].inFlightRevision == attempt.revision else { return }
        faders[i].inFlightRevision = nil
        if time.isFinite, let started = faders[i].lastAttempt {
            faders[i].lastAttempt = max(started, time)
        }
        guard faders[i].revision == attempt.revision else { return }
        faders[i].target = accepted ? attempt.target : nil
        faders[i].direction = accepted ? attempt.direction : 0
    }
}
