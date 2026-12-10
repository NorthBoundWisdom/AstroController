import SurfaceBindingContext
import SurfaceDeviceContracts
import SurfaceFeedbackPlanning

/// Who asked for a display change. Each origin needs its own grant.
public enum FaderPortOrigin: Hashable, Sendable {
    case local
    case remote(client: String)
}

public typealias FaderPortDisplayPlan = FeedbackPlan<[UInt8], FaderPortOrigin, ContextScope, UInt64, FaderPortRoute>

/// A display or mechanism message issued by the session. Issuing is not permission: call `preflight` right before the write.
public struct FaderPortSend: Equatable, Sendable {
    public let plan: FaderPortDisplayPlan
    public var bytes: [UInt8] { plan.payload }
    public var targetID: String { plan.targetID }
}

public enum FaderPortRefusal: Equatable, Sendable {
    case notConnected, observeOnly, notGranted
}

public enum FaderPortRepaintOutcome: Equatable, Sendable {
    case queued
    /// The same bytes already have an accepted receipt in this generation.
    case alreadyAccepted
    case refused(FaderPortRefusal)
}

public enum FaderPortWriteOutcome: Equatable, Sendable {
    case send(FaderPortSend)
    case refused(FaderPortRefusal)
}

public enum FaderPortRecallRefusal: Equatable, Sendable {
    case notConnected, observeOnly, mechanismDisabled, invalidPosition
    /// No touch report has arrived in this generation, so a hand may be on the fader.
    case contactUnknown
    case touched, rateLimited, recallPending
}

public enum FaderPortRecallSuppression: String, Equatable, Sendable {
    case duplicateTarget, withinDeadband, withinHysteresis
}

public enum FaderPortRecallOutcome: Equatable, Sendable {
    case send(FaderPortSend)
    case suppressed(FaderPortRecallSuppression)
    case refused(FaderPortRecallRefusal)
}

public struct FaderPortReceipt: Equatable, Sendable {
    public let fact: FeedbackReceiptFact<FaderPortDisplayPlan>
    /// True when an accepted send still belonged to the current generation and was the latest for its target.
    public let creditedToCurrentScope: Bool
    /// Sent evidence only. It says nothing about what the device shows.
    public let evidence: TransmissionEvidence?
}

struct NativeGateFacts: Equatable, Sendable {
    let generation: UInt64
    let route: FaderPortRoute?
    let outputPolicy: FaderPortOutputPolicy
    let granted: Bool
    let faderContact: DeviceValue?
}

extension FaderPortSession {
    public mutating func grantDisplay(to origin: FaderPortOrigin) { grants.insert(origin) }

    /// Cancels this origin's queued repaints and forgets what was accepted for those targets.
    public mutating func withdrawDisplay(from origin: FaderPortOrigin) {
        grants.remove(origin)
        let targets = queue.orderedEntries.filter { $0.item.origin == origin }.map(\.key)
        for target in targets { queue.cancel(target) }
        requests.withdraw(targets)
    }

    public var queuedDisplayTargets: [String] { queue.orderedKeys }

    /// Coalescing repaint: the latest value per target waits in first-request order for `drainDisplay`.
    public mutating func requestDisplay(
        _ display: FaderPortDisplay,
        origin: FaderPortOrigin
    ) throws -> FaderPortRepaintOutcome {
        let bytes = try profile.encodeDisplay(display)
        if let refusal = refusal(for: origin) { return .refused(refusal) }
        let target = display.targetID
        guard requests.request(bytes, for: target) != nil else {
            queue.cancel(target)
            return .alreadyAccepted
        }
        queue.enqueue(try makePlan(bytes, target: target, origin: origin, delivery: .coalescible), for: target)
        return .queued
    }

    /// Removes what the rate allows from the queue. Each returned send still needs `preflight` and `complete`.
    public mutating func drainDisplay(at instant: Double) throws -> [FaderPortSend] {
        try queue.drain(at: instant).map { issue($0.item) }
    }

    /// One send per call, never coalesced or suppressed. It replaces a queued repaint of the same target.
    public mutating func writeDisplay(
        _ display: FaderPortDisplay,
        origin: FaderPortOrigin
    ) throws -> FaderPortWriteOutcome {
        let bytes = try profile.encodeDisplay(display)
        if let refusal = refusal(for: origin) { return .refused(refusal) }
        let plan = try makePlan(bytes, target: display.targetID, origin: origin, delivery: .direct)
        queue.cancel(plan.targetID)
        return .send(issue(plan))
    }

    /// The operator may confirm the initial release when opening a local motor-enabled connection.
    /// The confirmation carries no device observation and expires with the route.
    public mutating func confirmInitialFaderRelease(generation expected: UInt64) -> Bool {
        guard isConnected, generation == expected, outputPolicy == .write, mechanismPolicy == .localRecall else {
            return false
        }
        initialReleaseConfirmed = observations[.faderContact] == nil
        return true
    }

    public var faderRecallReady: Bool {
        guard isConnected, outputPolicy == .write, mechanismPolicy == .localRecall else { return false }
        return observations[.faderContact]?.value == .flag(false) || initialReleaseConfirmed
    }

    /// Moves the motor fader on an explicit local operator action. No remote path reaches this call.
    /// Supply the same monotonic time base as completion, or omit it to use elapsed clock time.
    public mutating func recallFader(to position: UInt16, at instant: Double? = nil) throws -> FaderPortRecallOutcome {
        guard isConnected else { return .refused(.notConnected) }
        guard outputPolicy == .write else { return .refused(.observeOnly) }
        guard mechanismPolicy == .localRecall else { return .refused(.mechanismDisabled) }
        guard position <= FaderPortMIDIProfile.faderMaximum else { return .refused(.invalidPosition) }
        guard faderRecallReady else {
            return .refused(observations[.faderContact]?.value == .flag(true) ? .touched : .contactUnknown)
        }
        if let instant, !instant.isFinite { throw FaderPortMIDIError.invalidRecallTime }
        let target = Int(position)
        if let reason = faderProtection.suppression(for: target, observed: observedFaderPosition) {
            return .suppressed(reason)
        }
        if let refusal = faderProtection.refusal(at: instant, rateHz: faderRateHz) { return .refused(refusal) }
        let bytes = FaderPortMIDIProfile.encodePitchBend(position)
        let plan = try makePlan(
            bytes,
            target: Element.fader,
            origin: .local,
            delivery: .direct,
            classification: .mechanism
        )
        faderProtection.issue(reference: plan.reference, target: target, observed: observedFaderPosition)
        return .send(issue(plan))
    }

    private var observedFaderPosition: Int? {
        guard case .number(let value) = observations[.faderPosition]?.value else { return nil }
        return Int(value)
    }

    /// The final gate, evaluated against the session as it is now. Only an issued, uncompleted send can pass.
    public func preflight(_ send: FaderPortSend) -> FeedbackPreflight {
        let plan = send.plan
        guard inFlight[plan.reference] == plan else { return .rejected(.planMismatch) }
        let facts = gateFacts(for: plan.origin)
        let proof = FeedbackProof(
            plan: plan, nativeSnapshot: facts, authorization: authorization(for: plan),
            safety: safety(of: plan)
        )
        return FeedbackPreflight.evaluate(plan: plan, proof: proof, currentScope: scope, currentNativeSnapshot: facts)
    }

    /// Records what the transport actually did with an issued send. A refused preflight completes as not attempted.
    public mutating func complete(
        _ send: FaderPortSend, result: FeedbackAttemptResult,
        at instant: Double
    ) throws -> FaderPortReceipt {
        let plan = send.plan
        guard inFlight[plan.reference] == plan else { throw FaderPortMIDIError.unknownSend }
        let fact = FeedbackReceiptFact(plan: plan, result: result)
        let evidence = try result.transmissionOutcome.map {
            try TransmissionEvidence(
                effectID: String(plan.reference), targetID: plan.targetID, context: plan.scope.context,
                endpoint: plan.endpointEvidence, source: plan.source, at: instant, outcome: $0
            )
        }
        let current = FeedbackReceiptEligibility.matchesCurrentScope(fact, currentScope: scope)
        if current, case .rejected = result { try queue.noteFailure(at: instant) }
        inFlight.removeValue(forKey: plan.reference)
        if plan.classification == .mechanism {
            // The motor may have moved. Only a new device report says where the fader is.
            let active = current && faderProtection.isActive(plan.reference)
            if current {
                let target = Int(FaderPortMIDIProfile.decodePitchBend(plan.payload[1], plan.payload[2]))
                faderProtection.complete(reference: plan.reference, target: target, result: result, at: instant)
                if active, result.hasTransportAttempt { observations[.faderPosition] = nil }
            }
            return FaderPortReceipt(
                fact: fact, creditedToCurrentScope: active && result.successfulSend,
                evidence: evidence
            )
        }

        let latest = latestIssued[plan.targetID] == plan.reference
        let credited = current && latest && result.successfulSend
        if credited {
            requests.recordAccepted(plan.payload, for: plan.targetID)
            if queue.item(for: plan.targetID)?.payload == plan.payload { queue.cancel(plan.targetID) }
        } else if current, latest {
            if plan.classification == .display { requests.invalidate([plan.targetID]) }
        }
        return FaderPortReceipt(fact: fact, creditedToCurrentScope: credited, evidence: evidence)
    }

    private func refusal(for origin: FaderPortOrigin) -> FaderPortRefusal? {
        guard isConnected else { return .notConnected }
        guard outputPolicy == .write else { return .observeOnly }
        let authorization: PlanAuthorization =
            grants.contains(origin)
                ? .granted(directions: [.display]) : .denied(reason: "display-not-granted")
        let check = FeedbackAuthorizationCheck.evaluate(requirements: [.display], authorization: authorization)
        return check == .sufficient ? nil : .notGranted
    }

    /// Display needs the origin's grant. Mechanism is local only and needs the session's explicit policy.
    private func authorization(for plan: FaderPortDisplayPlan) -> PlanAuthorization {
        switch plan.classification {
        case .display:
            grants.contains(plan.origin) ? .granted(directions: [.display]) : .denied(reason: "display-not-granted")
        case .mechanism:
            plan.origin == .local && mechanismPolicy == .localRecall
                ? .granted(directions: [.mechanism]) : .denied(reason: "mechanism-not-allowed")
        case .management, .query:
            .denied(reason: "unsupported-effect")
        }
    }

    private func gateFacts(for origin: FaderPortOrigin) -> NativeGateFacts {
        NativeGateFacts(
            generation: generation, route: route, outputPolicy: outputPolicy,
            granted: grants.contains(origin), faderContact: observations[.faderContact]?.value
        )
    }

    private func safety(of plan: FaderPortDisplayPlan) -> NativeSafetyResult {
        guard let route else { return .rejected(reason: "disconnected") }
        guard outputPolicy == .write else { return .rejected(reason: "observe-only") }
        guard plan.capturedEvidence == route else { return .rejected(reason: "endpoint-changed") }
        switch plan.classification {
        case .display:
            guard profile.isDisplayPayload(plan.payload) else { return .rejected(reason: "not-a-display-message") }
        case .mechanism:
            guard plan.payload.count == 3, plan.payload[0] == (0xE0 | (profile.channel - 1)),
                  plan.payload[1] < 0x80, plan.payload[2] < 0x80
            else {
                return .rejected(reason: "not-a-fader-target")
            }
            guard faderRecallReady else {
                return .rejected(reason: "fader-not-released")
            }
            guard faderProtection.isActive(plan.reference)
            else { return .rejected(reason: "recall-cancelled-by-touch") }
            let target = Int(FaderPortMIDIProfile.decodePitchBend(plan.payload[1], plan.payload[2]))
            if let reason = faderProtection.suppression(for: target, observed: observedFaderPosition) {
                return .rejected(reason: reason.rawValue)
            }
        case .management, .query:
            return .rejected(reason: "unsupported-effect")
        }
        return .passed
    }

    private mutating func makePlan(
        _ bytes: [UInt8], target: String, origin: FaderPortOrigin,
        delivery: FeedbackDeliveryMode,
        classification: EffectClassification = .display
    ) throws -> FaderPortDisplayPlan {
        guard let route, let endpoint = scope.endpoint else { throw FaderPortMIDIError.invalidRoute }
        nextReference &+= 1
        return try FeedbackPlan(
            reference: nextReference, payload: bytes, origin: origin, scope: scope, source: source,
            endpointEvidence: endpoint, capturedEvidence: route, targetID: target,
            affectedElements: [target], classification: classification, sideEffects: [],
            deliveryMode: delivery
        )
    }

    private mutating func issue(_ plan: FaderPortDisplayPlan) -> FaderPortSend {
        inFlight[plan.reference] = plan
        latestIssued[plan.targetID] = plan.reference
        // What the target shows is uncertain until this send has its own receipt.
        if plan.classification == .display { requests.invalidate([plan.targetID]) }
        return FaderPortSend(plan: plan)
    }
}
