import Testing
import XTouchCompactCore

@Test func aTouchInvalidatesMotionHistoryButKeepsTheInFlightAttemptAndRateLimit() throws {
    var protection = CompactMotorProtection()
    let first = protection.begin(1, target: 80, observed: nil, at: 0, revision: protection.revision(1))
    let original = try #require(first)
    protection.invalidate(1)
    #expect(protection.begin(1, target: 40, observed: nil, at: 1, revision: protection.revision(1)) == nil)
    protection.finish(original, accepted: true, at: 0.5)
    let fresh = protection.begin(1, target: 80, observed: nil, at: 1, revision: protection.revision(1))
    let retry = try #require(fresh)
    protection.finish(retry, accepted: true, at: 1)
    protection.invalidateAll()
    #expect(protection.begin(1, target: 10, observed: nil, at: 1.099, revision: protection.revision(1)) == nil)
    #expect(protection.begin(1, target: 10, observed: nil, at: 1.1, revision: protection.revision(1)) != nil)
}
