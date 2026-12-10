#if os(macOS)
    import AgentPlugin
    import ConsoleAppKit
    import ConsoleCapture
    import ConsoleCoreMIDI
    import ConsoleWorkspace
    import FaderPortAdapter
    import FaderPortCapture
    import FaderPortPanel
    import Foundation
    import Observation
    import SurfaceFeedbackPlanning
    import SurfacePluginContracts

    /// What the inspector shows. Keys are identified by their MIDI note address.
    enum PanelSelection: Hashable {
        case key(UInt8), fader, encoder
    }

    /// Owns the console value and the CoreMIDI objects on the main actor.
    @MainActor
    @Observable
    final class AppModel: ConsoleAppHost {
        var deviceBannerTitle: String { "PRESONUS FADERPORT CONSOLE" }
        var deviceStatusName: String { "FADERPORT" }
        var autoConnectDeviceLabel: String { "PreSonus FP2" }
        var exportDefaultFilename: String { "FaderPort" }
        var modeSendHelp: String { "允许应用向设备发送按键灯与 RGB 颜色。电机召回另有单独的开关。" }
        var modeSendExplanation: String { "发送已开启。面板上的灯和颜色是已发送的内容，不是设备的实际显示。" }
        var demoLinksHelp: String { "按下背光按键时切换自己的灯，RGB 按键在 Native 模式下自动点亮预设颜色。全部走正常的显示路径。" }
        var monitorLogLimit: Int { FaderPortConsole.logLimit }
        var linkKind: ConsoleLinkKind { link == .mock ? .mock : .hardware }
        var sessionGeneration: UInt64 { console.session.generation }
        var agents: AgentPlugin? { console.agents }
        var captureRecording: Bool { recording }
        var captureEventsCount: Int { captureEvents }
        var monitorEntries: [ConsoleLogEntry] {
            console.log.map { entry in
                ConsoleLogEntry(
                    id: entry.id,
                    kind: entry.kind == .input ? .input : entry.kind == .output ? .output : .lifecycle,
                    bytes: entry.bytes, text: entry.text, time: entry.at, generation: entry.generation
                )
            }
        }

        private(set) var console: FaderPortConsole
        private(set) var link = FaderPortConsole.Link.mock
        private(set) var mode = FaderPortMIDIMode.native
        private(set) var channel: UInt8 = 1
        private(set) var allowWrite = false
        private(set) var allowRecall = false
        private(set) var autoConnect = false
        private(set) var autoConnectPaused = false
        private(set) var sources: [ConsoleMIDIEndpoint] = []
        private(set) var destinations: [ConsoleMIDIEndpoint] = []
        var lastError: String?
        private(set) var configurationLibrary: [String: FaderPortConfiguration] = [:]
        private(set) var storageError: String?
        private(set) var captureLocation: URL?
        private(set) var captureError: String?
        private(set) var captureEvents = 0
        private(set) var recording = false
        @ObservationIgnored private var captureWriter: ConsoleLiveCaptureWriter<FaderPortCaptureSpec>?
        var sourceID: Int32? { didSet { if sourceID != oldValue { savePending = true } } }
        var destinationID: Int32? { didSet { if destinationID != oldValue { savePending = true } } }
        var selection: PanelSelection? = .fader
        var tab = ConsoleWorkspaceTab.values
        var highlightedGroup: String?
        var blink = false
        var showAddresses = true
        var recallTarget: Double {
            get { Double(console.faderTarget) }
            set {
                if newValue.isFinite {
                    console.setFaderTarget(
                        UInt16(min(max(newValue.rounded(), 0), Double(FaderPortMIDIProfile.faderMaximum)))
                    )
                }
            }
        }

        @ObservationIgnored private var input: ConsoleMIDIInput?
        @ObservationIgnored private var output: ConsoleMIDIOutput?
        @ObservationIgnored private var connectionID: UUID?
        @ObservationIgnored private var setupObserver: ConsoleMIDISetupObserver?
        @ObservationIgnored private var lastAutomaticProbe = -Double.infinity
        @ObservationIgnored private let midiAccess: Bool

        @ObservationIgnored private let workspaceStore: ConsoleWorkspaceStore?
        @ObservationIgnored private var diskWritable = true
        @ObservationIgnored private var savePending = false
        @ObservationIgnored private var lastSaveAt = 0.0

        init(persistent: Bool = false, midiAccess: Bool = true) {
            let store = persistent ? ConsoleWorkspaceStore.standard(directoryName: "FaderPortConsole") : nil
            workspaceStore = store
            self.midiAccess = midiAccess
            var restored: FaderPortWorkspace?
            var savedMIDI: ConsoleMIDISelection?
            var profile = try! FaderPortMIDIProfile(mode: .native, channel: 1)
            do {
                if let saved = try store?.load(profile: FaderPortWorkspaceProfile.profile, validateMIDI: { midi in
                    guard let parsed = FaderPortMIDIMode(rawValue: midi.mode),
                          midi.sourceID != 0, midi.destinationID != 0
                    else { throw ConsoleWorkspaceError.incompatibleConfiguration }
                    _ = try FaderPortMIDIProfile(mode: parsed, channel: midi.channel)
                }) {
                    restored = try FaderPortWorkspace(configuration: saved.configuration, savedValues: saved.values)
                    configurationLibrary = saved.library
                    savedMIDI = saved.midi
                    if let midi = saved.midi, let parsed = FaderPortMIDIMode(rawValue: midi.mode) {
                        profile = try FaderPortMIDIProfile(mode: parsed, channel: midi.channel)
                    }
                }
            } catch {
                diskWritable = false
                storageError = "保留原工作区文件。\(error.localizedDescription)"
            }
            console = try! FaderPortConsole(
                link: .mock, profile: profile,
                displayRate: .unlimited, outputPolicy: .write, mechanismPolicy: .localRecall,
                workspace: restored
            )
            mode = profile.mode
            channel = profile.channel
            sourceID = savedMIDI?.sourceID
            destinationID = savedMIDI?.destinationID
            autoConnect = savedMIDI?.autoConnect ?? false
            savePending = false
        }

        var now: Double { ProcessInfo.processInfo.systemUptime }
        var isConnected: Bool { console.session.isConnected }
        var canWriteDisplay: Bool { link == .mock || (allowWrite && isConnected && output != nil) }
        var canSendFaderPosition: Bool {
            canWriteDisplay && (link == .mock || allowRecall) && console.faderTouched == false
        }

        var demoLinks: Bool {
            get { console.demoLinks }
            set { console.demoLinks = newValue }
        }

        var consoleMode: ConsoleMode { link == .mock ? .mock : allowWrite ? .hardwareSend : .hardwareListen }

        func setMode(_ mode: ConsoleMode) {
            guard mode != consoleMode else { return }
            switch mode {
            case .mock:
                autoConnectPaused = true
                configure(link: .mock)
            case .hardwareListen:
                autoConnectPaused = false
                configure(link: .hardware, allowWrite: false, allowRecall: false)
                attemptAutomaticConnection(force: true)
            case .hardwareSend: configure(link: .hardware, allowWrite: true)
            }
        }

        var profileSummary: String { "MIDI 模式 \(mode.rawValue) · 通道 \(channel)" }

        private func attempt(_ body: () throws -> Void) {
            defer { collectCapture() }
            do {
                try body()
                lastError = nil
            } catch { lastError = "\(error)" }
        }

        // MARK: Configuration. Every change builds a new session, so nothing carries over.

        func configure(
            link: FaderPortConsole.Link? = nil, mode: FaderPortMIDIMode? = nil,
            allowWrite: Bool? = nil, allowRecall: Bool? = nil
        ) {
            let reconnect = isConnected && (link ?? self.link) == .hardware && self.link == .hardware
            if mode != nil { savePending = true }
            closeConnection()
            if recording { stopCapture() }
            self.link = link ?? self.link
            self.mode = mode ?? self.mode
            self.allowWrite = allowWrite ?? self.allowWrite
            self.allowRecall = (allowRecall ?? self.allowRecall) && self.allowWrite
            let demo = console.demoLinks
            let workspace = console.workspace
            let faderTarget = console.faderTarget
            attempt {
                let profile = try FaderPortMIDIProfile(mode: self.mode, channel: self.channel)
                let mock = self.link == .mock
                console = try FaderPortConsole(
                    link: self.link, profile: profile,
                    displayRate: mock ? .unlimited : FaderPortConsole.hardwareDisplayRate,
                    outputPolicy: mock || self.allowWrite ? .write : .observe,
                    mechanismPolicy: mock || self.allowRecall ? .localRecall : .disabled, demoLinks: demo,
                    workspace: workspace, faderTarget: faderTarget
                )
            }
            if self.link == .hardware { refreshEndpoints() }
            if reconnect { connect() }
        }

        func refreshEndpoints() {
            guard midiAccess else { return }
            if setupObserver == nil {
                setupObserver = try? ConsoleMIDISetupObserver(clientName: "FaderPortApp Catalogue") { [weak self] in
                    DispatchQueue.main.async { [weak self] in self?.catalogueChanged() }
                }
            }
            sources = ConsoleMIDIEndpoint.all(.source)
            destinations = ConsoleMIDIEndpoint.all(.destination)
        }

        private func catalogueChanged() {
            guard link == .hardware || (autoConnect && !autoConnectPaused) else { return }
            setupChanged()
            attemptAutomaticConnection()
        }

        func setAutoConnect(_ enabled: Bool) {
            autoConnect = enabled
            autoConnectPaused = false
            savePending = true
            if enabled { attemptAutomaticConnection(force: true) }
        }

        func resumeAutomaticConnection() {
            autoConnectPaused = false
            attemptAutomaticConnection(force: true)
        }

        private func attemptAutomaticConnection(force: Bool = false) {
            guard midiAccess, autoConnect, !autoConnectPaused, !isConnected || link == .mock,
                  consoleMode != .hardwareSend, force || now - lastAutomaticProbe >= 1
            else { return }
            lastAutomaticProbe = now
            refreshEndpoints()
            let candidates = sources.filter { $0.matches(MIDIDeviceMatcher(
                manufacturer: "PreSonus",
                models: ["PreSonus FP2", "FaderPort"]
            )) && !$0.isOffline }.map(\.uniqueID)
            guard let selected = MIDIAutoConnection.selectInput(preferred: sourceID, online: candidates) else {
                return
            }
            if link == .mock { configure(link: .hardware, allowWrite: false, allowRecall: false) }
            sourceID = selected
            if destinationID == nil,
               let sourceDeviceID = sources.first(where: { $0.uniqueID == selected })?.deviceID,
               let matchingDestination = destinations.first(where: {
                   $0.matches(MIDIDeviceMatcher(manufacturer: "PreSonus", models: ["PreSonus FP2", "FaderPort"])) && !$0
                       .isOffline && $0.deviceID == sourceDeviceID
               })
            {
                destinationID = matchingDestination.uniqueID
            }
            openInput()
        }

        /// Opens an input port and, with write permission, the selected output port. Opening sends nothing.
        func connect() {
            autoConnectPaused = false
            openInput()
        }

        private func openInput() {
            guard midiAccess else { return }
            guard link == .hardware, !isConnected else { return }
            guard let source = sources.first(where: { $0.uniqueID == sourceID && !$0.isOffline }) else {
                disconnectHardware()
                lastError = "所选 MIDI 输入端点当前离线。"
                return
            }
            let destination = destinations.first { $0.uniqueID == destinationID }
            let id = UUID()
            attempt {
                let route = try FaderPortRoute(
                    inputID: String(source.uniqueID),
                    outputID: destination.map { String($0.uniqueID) } ?? "not-selected",
                    transportOrigin: source.isVirtual ? .localVirtual : .physicalUSB
                )
                input = try ConsoleMIDIInput(
                    sourceUniqueID: source.uniqueID, clientName: "FaderPortApp",
                    receive: { [weak self] message in
                        DispatchQueue.main.async { [weak self] in
                            guard let self, self.connectionID == id else { return }
                            self.received(message)
                        }
                    },
                    setupChanged: { [weak self] in
                        DispatchQueue.main.async { [weak self] in
                            guard let self, self.connectionID == id else { return }
                            self.setupChanged()
                        }
                    }
                )
                if allowWrite, let destination {
                    output = try ConsoleMIDIOutput(
                        destinationUniqueID: destination.uniqueID,
                        clientName: "FaderPortApp"
                    )
                }
                try console.attach(route, at: now)
                connectionID = id
            }
            if lastError != nil {
                let error = lastError
                disconnectHardware()
                lastError = error
            }
        }

        func disconnect() {
            autoConnectPaused = true
            disconnectHardware()
        }

        private func disconnectHardware() {
            closeConnection()
            if allowWrite || allowRecall { configure(allowWrite: false, allowRecall: false) }
        }

        private func closeConnection() {
            connectionID = nil
            input = nil
            output = nil
            if link == .hardware, isConnected { attempt { try console.detach(at: now) } }
        }

        private func setupChanged() {
            refreshEndpoints()
            if link == .hardware, isConnected, input?.isCurrent != true || output?.isCurrent == false {
                disconnectHardware()
            }
        }

        private func received(_ message: [UInt8]) {
            guard isConnected else { return }
            let previous = console.workspace.values
            attempt { try console.receive(message, at: now) }
            noteInputValues(previous)
            flush()
        }

        // MARK: Panel and inspector actions

        func act(_ action: FaderPortPanelAction) {
            let previous = console.workspace.values
            attempt { try console.operate(action, at: now) }
            noteInputValues(previous)
            flush()
        }

        func show(_ display: FaderPortDisplay) {
            attempt { try console.request(display, at: now) }
            flush()
        }

        func showRGB(_ button: FaderPortButton, _ rgb: FaderPortRGB) {
            attempt { try console.requestRGB(button, rgb, at: now) }
            flush()
        }

        func resetEncoderTicks() {
            console.resetEncoderTicks()
        }

        func sendFaderPosition() {
            guard canSendFaderPosition else { return }
            let target = console.faderTarget
            attempt { try console.recallFader(to: target, at: now, write: transport) }
        }

        /// Drains again later when the rate held something back.
        func flush() {
            attempt { try console.pump(at: now, write: transport) }
        }

        private var transport: (([UInt8]) -> FeedbackAttemptResult)? {
            guard let input, let output else { return nil }
            return { bytes in
                guard input.isCurrent else { return .notAttempted(reason: "input endpoint is no longer online") }
                do {
                    try output.write(bytes)
                    return .accepted
                } catch { return .rejected(reason: "\(error)") }
            }
        }

        func tick() {
            blink.toggle()
            attemptAutomaticConnection()
            if console.agents != nil { attempt { try console.advanceAgents(at: now) } }
            if !console.session.queuedDisplayTargets.isEmpty { flush() }
            if savePending, now - lastSaveAt >= 1 { saveWorkspace() }
        }

        func selectFader() { selection = .fader }
        func setAllowRecall(_ enabled: Bool) { configure(allowRecall: enabled) }

        func controlDisplayName(_ id: String) -> String {
            if id == "fader" { return "推子" }
            if id == "encoder.turn" { return "编码器" }
            if id == "foot-switch" { return "脚踏" }
            if let address = UInt8(id.dropFirst(7)), let key = FaderPortPanelLayout.key(at: address) {
                return String(format: "0x%02X · %@", address, key.label)
            }
            return id
        }

        func startCapture(at url: URL) throws {
            guard !recording else { return }
            let header = FaderPortCaptureHeader(
                mode: mode, channel: channel, source: console.session.source.rawValue,
                inputID: console.session.route?.inputID,
                inputName: sources.first { $0.uniqueID == sourceID }?.name
            )
            let writer = try ConsoleLiveCaptureWriter<FaderPortCaptureSpec>(
                url: url, header: header, startTime: now,
                initialCursor: console.log.last?.id ?? 0,
                initialGeneration: console.session.generation,
                isConnected: isConnected
            )
            captureWriter = writer
            captureLocation = url
            captureEvents = writer.events
            captureError = nil
            recording = true
        }

        private func collectCapture() {
            guard let captureWriter else { return }
            do {
                try captureWriter.collect(monitorEntries)
                captureEvents = captureWriter.events
            } catch {
                captureError = String(describing: error)
                stopCapture()
            }
        }

        func stopCapture() {
            guard let writer = captureWriter else { return }
            captureWriter = nil
            recording = false
            do { try writer.close() } catch { captureError = String(describing: error) }
        }

        var workspace: FaderPortWorkspace { console.workspace }

        func panelOpacity(for control: String) -> Double {
            guard let highlightedGroup else { return 1 }
            guard case .parameter(let id) = workspace.configuration.bindings[control],
                  workspace.definition(id)?.group == highlightedGroup
            else { return 0.3 }
            return 1
        }

        func controlLabel(_ id: String) -> FaderPortControlLabel? { workspace.configuration.labels[id] }

        func editWorkspace(feedback: Bool = false, _ edit: (inout FaderPortWorkspace) throws -> Void) {
            attempt {
                var next = workspace
                try edit(&next)
                console.workspace = next
                savePending = true
            }
            if !console.session.queuedDisplayTargets.isEmpty { flush() }
        }

        private func noteInputValues(_ previous: [ParameterID: Double]) {
            if previous != workspace.values { savePending = true }
        }

        func applyConfiguration(_ configuration: FaderPortConfiguration, preserveValues: Bool) {
            editWorkspace { try $0.apply(configuration, preserveValues: preserveValues) }
        }

        func saveConfiguration(named name: String) {
            guard !name.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty else { return }
            configurationLibrary[name] = workspace.configuration
            savePending = true
        }

        func removeConfiguration(named name: String) {
            configurationLibrary.removeValue(forKey: name)
            savePending = true
        }

        func saveWorkspace() {
            guard savePending, diskWritable, let workspaceStore else { return }
            lastSaveAt = now
            do {
                try workspaceStore.save(
                    SavedConsoleWorkspace(
                        configuration: workspace.configuration, values: workspace.values,
                        library: configurationLibrary,
                        midi: ConsoleMIDISelection(
                            mode: mode.rawValue, channel: channel,
                            sourceID: sourceID, destinationID: destinationID,
                            autoConnect: autoConnect
                        )
                    )
                )
                savePending = false
                storageError = nil
            } catch {
                storageError = error.localizedDescription
            }
        }

        func toggleAgents(_ enabled: Bool) {
            attempt {
                if enabled { try console.startAgents(at: now) } else { try console.stopAgents(at: now) }
            }
            if !console.session.queuedDisplayTargets.isEmpty { flush() }
        }

        func runAgent(_ index: Int) {
            attempt { try console.invokeAgent(index, at: now) }
            if !console.session.queuedDisplayTargets.isEmpty { flush() }
        }

        func interruptAgent(_ index: Int) {
            attempt { try console.interruptAgent(index, at: now) }
            if !console.session.queuedDisplayTargets.isEmpty { flush() }
        }

        /// A fixed scene for screenshots.
        func loadSampleScene() {
            demoLinks = false
            for button in [FaderPortButton.solo, .arm, .read, .link, .pan, .master, .loop, .play] {
                if button.supportsRGB {
                    showRGB(button, FaderPortConsole.defaultRGB(for: button))
                }
                show(.buttonLED(button, .on))
            }
            act(.fader(11200))
        }
    }
#endif
