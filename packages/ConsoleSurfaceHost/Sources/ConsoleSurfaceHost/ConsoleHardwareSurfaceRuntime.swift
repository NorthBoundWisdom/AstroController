#if canImport(CoreMIDI)
    import ConsoleCoreMIDI
    import Darwin
    import Dispatch
    import Foundation
    import SurfaceControlContracts
    import SurfaceFeedbackPlanning
    import SurfacePluginContracts

    /// Local stdio projection of a hardware surface adapter. No command here can address a fader motor.
    @MainActor
    public final class ConsoleHardwareSurfaceRuntime<Hardware: ConsoleHardwareSurfaceBackend> {
        private var surface: Hardware
        private let matcher: MIDIDeviceMatcher
        private let outputID: Int32?
        private let outputDeviceID: Int32?
        private var monitor: ConsoleMIDISourceMonitor?
        private var output: ConsoleMIDIOutput?
        private var lastWriteAt: Double?
        private(set) var error: (any Error)?

        public init(
            surface: Hardware,
            matcher: MIDIDeviceMatcher,
            clientName: String,
            inputID: Int32,
            outputID: Int32?
        ) throws {
            self.surface = surface
            self.matcher = matcher
            self.outputID = outputID
            if let outputID {
                guard
                    let endpoint = ConsoleMIDIEndpoint.all(.destination).first(where: {
                        $0.uniqueID == outputID && !$0.isOffline && $0.matches(matcher)
                    }), let owner = endpoint.deviceID
                else { throw ControlContractError("invalid_argument") }
                outputDeviceID = owner
                output = try ConsoleMIDIOutput(destinationUniqueID: outputID, clientName: clientName)
            } else {
                outputDeviceID = nil
            }
            monitor = try ConsoleMIDISourceMonitor(sourceUniqueID: inputID,
                                                   clientName: clientName)
            { [weak self] event in
                self?.receive(event)
            }
        }

        private var now: Double { ProcessInfo.processInfo.systemUptime }

        private func receive(_ event: ConsoleMIDISourceMonitor.Event) {
            do {
                switch event {
                case .connected(let endpoint):
                    guard endpoint.matches(matcher), let owner = endpoint.deviceID,
                          outputDeviceID == nil || outputDeviceID == owner
                    else { throw ControlContractError("invalid_argument") }
                    try surface.transition(
                        epoch: UUID().uuidString,
                        inputID: String(endpoint.uniqueID),
                        outputID: outputID.map(String.init) ?? "not-opened",
                        deviceID: String(owner),
                        at: now
                    )
                case .disconnected:
                    output = nil
                    try surface.disconnect(epoch: UUID().uuidString, at: now)
                case .input(let message):
                    try surface.receive(message, at: now)
                }
            } catch { self.error = error }
        }

        public var failure: (any Error)? { error ?? monitor?.connectionError }

        public func stop() {
            monitor?.stop()
            output = nil
        }

        public func call(_ request: ControlToolRequest) throws -> JSONValue {
            if let failure { throw failure }
            let time = now
            if output?.isCurrent == false { output = nil }
            switch request {
            case .discover:
                return try encode(surface.controls.discovery())
            case .snapshot(let instanceID):
                guard instanceID == surface.controls.expected.instance_id else {
                    throw ControlContractError("instance_mismatch")
                }
                return try encode(surface.controls.snapshot(at: time))
            case .events(let instanceID, let epoch, let sequence, let limit):
                return try encode(
                    surface.controls.events(
                        instanceID: instanceID, epoch: epoch, afterSequence: sequence, limit: limit, at: time
                    )
                )
            case .input, .renew, .reset:
                throw ControlContractError("permission_denied")
            case .feedback(let update):
                guard let output, output.isCurrent, monitor?.isCurrent == true else {
                    throw ControlContractError("permission_denied")
                }
                // A direct request is one write. Unattended services pace writes independently of the display queue.
                guard lastWriteAt.map({ time - $0 >= 0.02 }) ?? true else { throw ControlContractError("rate_limited") }
                let send = try surface.issueDisplay(update, allowed: true, at: time)
                guard surface.preflight(send) == .permitted else {
                    return try encode(
                        surface.completeDisplay(
                            send, for: update, result: .notAttempted(reason: "not permitted"), at: time
                        )
                    )
                }
                lastWriteAt = time
                do {
                    try output.write(surface.sendBytes(send))
                } catch {
                    return try encode(
                        surface.completeDisplay(
                            send, for: update, result: .rejected(reason: "transport failed"), at: time
                        )
                    )
                }
                return try encode(surface.completeDisplay(send, for: update, result: .accepted, at: time))
            }
        }

        private func encode<T: Encodable>(_ value: T) throws -> JSONValue {
            try JSONDecoder().decode(JSONValue.self, from: JSONEncoder().encode(value))
        }
    }

    /// Drain stdin on the CoreMIDI actor without blocking delivery of physical input.
    @MainActor
    public func runConsoleHardwareRequests(
        handle: @escaping (String) throws -> Void,
        failure: () -> (any Error)?
    ) throws {
        let reader = DispatchSource.makeReadSource(fileDescriptor: STDIN_FILENO, queue: .main)
        var bytes = [UInt8](repeating: 0, count: 4096)
        var line: [UInt8] = []
        var oversized = false
        var done = false
        var inputError: (any Error)?
        reader.setEventHandler {
            MainActor.assumeIsolated {
                guard !done, inputError == nil else { return }
                let count = bytes.withUnsafeMutableBytes { Darwin.read(STDIN_FILENO, $0.baseAddress, $0.count) }
                if count < 0 {
                    if errno != EINTR { inputError = POSIXError(POSIXErrorCode(rawValue: errno) ?? .EIO) }
                    return
                }
                do {
                    if count == 0 {
                        if !line.isEmpty || oversized {
                            try handle(oversized ? "" : String(decoding: line, as: UTF8.self))
                        }
                        done = true
                    } else {
                        for byte in bytes.prefix(count) {
                            if byte == 10 {
                                try handle(oversized ? "" : String(decoding: line, as: UTF8.self))
                                line.removeAll(keepingCapacity: true)
                                oversized = false
                            } else if line.count < 64 * 1024 {
                                line.append(byte)
                            } else {
                                oversized = true
                            }
                        }
                    }
                } catch { inputError = error }
            }
        }
        reader.resume()
        defer { reader.cancel() }
        while !done, inputError == nil, failure() == nil {
            RunLoop.main.run(until: Date(timeIntervalSinceNow: 0.05))
        }
        if let error = inputError ?? failure() { throw error }
    }
#endif
