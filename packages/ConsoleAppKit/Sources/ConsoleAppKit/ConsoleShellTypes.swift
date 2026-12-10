#if os(macOS)
    import AgentPlugin
    import ConsoleCoreMIDI
    import ConsoleWorkspace
    import Foundation
    import Observation

    public enum ConsoleMode: Equatable, Sendable {
        case mock
        case hardwareListen
        case hardwareSend
    }

    public enum ConsoleLinkKind: Equatable, Sendable {
        case mock
        case hardware
    }

    public enum ConsoleWorkspaceTab: String, CaseIterable, Identifiable, Sendable {
        case values, lights, monitor, parameters, organize, agents, capture
        public var id: Self { self }

        public var title: String {
            switch self {
            case .values: "数值"
            case .lights: "按键灯"
            case .monitor: "MIDI 监视"
            case .parameters: "参数"
            case .organize: "组织"
            case .agents: "Agent"
            case .capture: "录制"
            }
        }

        public var systemImage: String {
            switch self {
            case .values: "slider.horizontal.3"
            case .lights: "lightbulb"
            case .monitor: "waveform"
            case .parameters: "slider.horizontal.2.square"
            case .organize: "rectangle.3.group"
            case .agents: "person.crop.circle"
            case .capture: "record.circle"
            }
        }
    }

    public struct ConsoleLogEntry: Identifiable, Equatable, Sendable {
        public enum Kind: Equatable, Sendable { case input, output, lifecycle }
        public let id: Int
        public let kind: Kind
        public let bytes: [UInt8]
        public let text: String
        public let time: Double
        public let generation: UInt64

        public init(id: Int, kind: Kind, bytes: [UInt8], text: String, time: Double, generation: UInt64) {
            self.id = id
            self.kind = kind
            self.bytes = bytes
            self.text = text
            self.time = time
            self.generation = generation
        }
    }

    /// Device presentation contract implemented by each hardware AppModel so ConsoleAppKit
    /// can drive the shared ModeBar, HeaderBar, SoftwareWorkspaces, ReferenceArmView,
    /// MIDI Monitor, and CaptureWorkspace without duplicating SwiftUI code.
    @MainActor
    public protocol ConsoleAppHost: AnyObject, Observable {
        var deviceBannerTitle: String { get }
        var deviceStatusName: String { get }
        var autoConnectDeviceLabel: String { get }
        var exportDefaultFilename: String { get }
        var modeSendHelp: String { get }
        var modeSendExplanation: String { get }
        var demoLinksHelp: String { get }
        var monitorLogLimit: Int { get }

        var consoleMode: ConsoleMode { get }
        var linkKind: ConsoleLinkKind { get }
        var isConnected: Bool { get }
        var sessionGeneration: UInt64 { get }
        var profileSummary: String { get }
        var lastError: String? { get set }
        var storageError: String? { get }
        var demoLinks: Bool { get set }
        var showAddresses: Bool { get set }
        var tab: ConsoleWorkspaceTab { get set }
        var highlightedGroup: String? { get set }

        var autoConnect: Bool { get }
        var autoConnectPaused: Bool { get }
        var allowRecall: Bool { get }
        var sourceID: Int32? { get set }
        var destinationID: Int32? { get set }
        var sources: [ConsoleMIDIEndpoint] { get }
        var destinations: [ConsoleMIDIEndpoint] { get }

        var workspace: ConsoleWorkspace { get }
        var configurationLibrary: [String: ConsoleConfiguration] { get }
        var agents: AgentPlugin? { get }
        var monitorEntries: [ConsoleLogEntry] { get }
        var captureRecording: Bool { get }
        var captureEventsCount: Int { get }

        func setMode(_ mode: ConsoleMode)
        func selectFader()
        func setAutoConnect(_ enabled: Bool)
        func resumeAutomaticConnection()
        func connect()
        func disconnect()
        func refreshEndpoints()
        func setAllowRecall(_ enabled: Bool)
        func tick()
        func saveWorkspace()

        func editWorkspace(feedback: Bool, _ body: (inout ConsoleWorkspace) throws -> Void)
        func applyConfiguration(_ configuration: ConsoleConfiguration, preserveValues: Bool)
        func saveConfiguration(named name: String)
        func removeConfiguration(named name: String)
        func controlDisplayName(_ id: String) -> String

        func toggleAgents(_ enabled: Bool)
        func runAgent(_ slot: Int)
        func interruptAgent(_ slot: Int)

        func startCapture(at url: URL) throws
        func stopCapture()
    }
#endif
