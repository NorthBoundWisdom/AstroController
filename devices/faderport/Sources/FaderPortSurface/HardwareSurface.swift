import FaderPortAdapter
import SurfaceControlContracts
import SurfaceDeviceContracts
import SurfaceFeedbackPlanning
import SurfacePluginContracts

extension FaderPortMIDIProfile {
    /// The hardware-source control profile of one selected mode. Every control refuses remote input.
    /// The fader declares no feedback, so a remote request can address backlit button LEDs only.
    public var hardwareControlProfile: ControlProfile {
        let faderSpan = ControlValueRange(minimum: 0, maximum: Double(Self.faderMaximum), step: 1)
        let detent = ControlValueRange(minimum: -63, maximum: 63, step: 1)
        func button(_ id: String, _ feedback: [ControlFeedbackKind] = []) -> ControlDescriptor {
            .init(id: id, inputKind: .button, encoding: .boolean, feedbackKinds: feedback, acceptsInput: false)
        }
        var controls = FaderPortButton.allCases.map {
            button($0.elementID, $0.hasLED ? [.indicator] : [])
        }
        controls += [
            button("foot-switch"),
            button("fader.touch"),
            .init(id: "fader", inputKind: .absolute, encoding: .scalar, range: faderSpan, acceptsInput: false),
            .init(id: "encoder.turn", inputKind: .relative, encoding: .signedDelta, range: detent, acceptsInput: false)
        ]
        return .init(
            id: "faderport.v2.hardware", version: "1.4", controls: controls,
            capabilities: [
                "hardware", "controls.stable_ids", "controls.input_declared", "input.absolute", "input.relative",
                "input.button", "feedback.indicator", "feedback.unsequenced",
                "input.independent_sequence", "events.writer_id", "x.faderport.\(mode.rawValue).ch\(channel)"
            ]
        )
    }
}

/// Joins one device session to one hardware-source control session.
/// Input comes only from device messages. Lifecycle and input produce no output, and this type has no
/// way to request the fader motor, a mode change or raw MIDI.
public struct FaderPortHardwareSurface: Sendable {
    public private(set) var controls: SurfaceControlSession
    public private(set) var device: FaderPortSession
    public private(set) var unrecognizedCount = 0
    public let hardwareWriterID: String
    public let remoteWriterID: String

    public init(
        instanceID: String, epoch: String, profile: FaderPortMIDIProfile, displayRate: FeedbackQueueRate,
        outputPolicy: FaderPortOutputPolicy = .observe, hardwareWriterID: String, remoteWriterID: String,
        eventCapacity: Int = 1024
    ) throws {
        guard hardwareWriterID != remoteWriterID else { throw ControlContractError("invalid_argument") }
        controls = try SurfaceControlSession(
            instanceID: instanceID, epoch: epoch, profile: profile.hardwareControlProfile,
            eventCapacity: eventCapacity
        )
        try controls.validateWriterID(hardwareWriterID)
        try controls.validateWriterID(remoteWriterID)
        device = try FaderPortSession(
            source: .hardware, profile: profile, displayRate: displayRate,
            outputPolicy: outputPolicy
        )
        self.hardwareWriterID = hardwareWriterID
        self.remoteWriterID = remoteWriterID
    }

    /// Connect to `route`, or disconnect with nil. Every call starts a new device generation and needs a fresh epoch.
    public mutating func transition(epoch: String, route: FaderPortRoute?, at time: Double) throws {
        var next = self
        if next.device.isConnected { try next.device.detach() }
        if let route { try next.device.attach(route) }
        try next.controls.transitionHardware(
            epoch: epoch, linkState: route == nil ? .disconnected : .connected, at: time
        )
        self = next
    }

    /// Records the mode the operator set on the device. The control profile follows the mode.
    public mutating func selectProfile(_ profile: FaderPortMIDIProfile, epoch: String, at time: Double) throws {
        var next = self
        try next.controls.transitionHardware(
            epoch: epoch, linkState: device.isConnected ? .connected : .disconnected,
            profile: profile.hardwareControlProfile, at: time
        )
        try next.device.selectProfile(profile)
        self = next
    }

    /// One framed device message becomes at most one hardware input event.
    @discardableResult
    public mutating func receive(_ message: [UInt8], at time: Double) throws -> ControlEvent? {
        var next = self
        let event: DeviceInputEvent
        switch try next.device.receive(message, at: time) {
        case .event(let decoded): event = decoded
        case .ignored(.unrecognized):
            unrecognizedCount += 1
            return nil
        case .ignored(.disconnected): return nil
        }
        let id: String, encoding: ControlEncoding, value: JSONValue
        switch (event.kind, event.value) {
        case (.press, .flag(let flag)), (.release, .flag(let flag)):
            (id, encoding, value) = (event.elementID, .boolean, .bool(flag))
        case (.contactBegan, .flag(let flag)), (.contactEnded, .flag(let flag)):
            (id, encoding, value) = ("fader.touch", .boolean, .bool(flag))
        case (.absolute, .number(let number)):
            (id, encoding, value) = (event.elementID, .scalar, .number(Int(number)))
        case (.relative, .number(let number)):
            (id, encoding, value) = (event.elementID, .signedDelta, .number(Int(number)))
        default: throw ControlContractError("invalid_value")
        }
        let input = ControlHardwareInput(
            expected: controls.expected, controlID: id, encoding: encoding.rawValue, value: value
        )
        let recorded = try next.controls.recordHardwareInput(
            input, disposition: .accepted, at: time, writerID: hardwareWriterID
        )
        self = next
        return recorded
    }

    /// Validates one remote display request and issues its send. Nothing is recorded yet:
    /// the caller runs `preflight`, writes, then calls `completeDisplay` with the real outcome.
    public mutating func issueDisplay(
        _ update: ControlFeedback, allowed: Bool, at time: Double,
        writerID: String? = nil
    ) throws -> FaderPortSend {
        let writer = writerID ?? remoteWriterID
        try controls.validateFeedback(update, at: time, writerID: writer)
        let origin = FaderPortOrigin.remote(client: writer)
        guard allowed else {
            device.withdrawDisplay(from: origin)
            throw ControlContractError("permission_denied")
        }
        guard update.kind == ControlFeedbackKind.indicator.rawValue else {
            throw ControlContractError("unsupported_feedback")
        }
        let states: [String: FaderPortButtonLED] = ["off": .off, "on": .on, "blink": .flash]
        guard
            let button = update.control_id.split(separator: ".").last.flatMap({ UInt8($0) }).flatMap(
                FaderPortButton.init
            ),
            button.elementID == update.control_id, button.hasLED,
            let state = update.value.stringValue.flatMap({ states[$0] })
        else {
            throw ControlContractError("unsupported_feedback")
        }
        let display = FaderPortDisplay.buttonLED(button, state)
        var next = device
        next.grantDisplay(to: origin)
        switch try next.writeDisplay(display, origin: origin) {
        case .send(let send):
            device = next
            return send
        case .refused(.notConnected): throw ControlContractError("invalid_transition")
        case .refused: throw ControlContractError("permission_denied")
        }
    }

    public func preflight(_ send: FaderPortSend) -> FeedbackPreflight { device.preflight(send) }

    /// Commits the feedback event only when the transport accepted the send in the generation that issued it.
    /// Any other outcome records nothing and throws `invalid_transition`.
    @discardableResult
    public mutating func completeDisplay(
        _ send: FaderPortSend, for update: ControlFeedback, result: FeedbackAttemptResult,
        at time: Double, writerID: String? = nil
    ) throws -> ControlEvent {
        var next = self
        guard try next.device.complete(send, result: result, at: time).creditedToCurrentScope else {
            device = next.device
            throw ControlContractError("invalid_transition")
        }
        let event = try next.controls.recordFeedback(
            update, origin: .remote, at: time, writerID: writerID ?? remoteWriterID
        )
        self = next
        return event
    }
}
