import Foundation
import SurfacePluginContracts

public struct ConsoleMIDISelection: Codable, Equatable, Sendable {
    public let mode: String
    public let channel: UInt8
    public let sourceID: Int32?
    public let destinationID: Int32?
    public var autoConnect: Bool?

    public init(mode: String, channel: UInt8, sourceID: Int32?, destinationID: Int32?, autoConnect: Bool? = nil) {
        self.mode = mode
        self.channel = channel
        self.sourceID = sourceID
        self.destinationID = destinationID
        self.autoConnect = autoConnect
    }
}

public struct SavedConsoleWorkspace: Codable, Equatable, Sendable {
    public var version: Int = 1
    public var configuration: ConsoleConfiguration
    public var values: [ParameterID: Double]
    public var library: [String: ConsoleConfiguration]
    public var midi: ConsoleMIDISelection?

    public init(
        version: Int = 1,
        configuration: ConsoleConfiguration,
        values: [ParameterID: Double],
        library: [String: ConsoleConfiguration],
        midi: ConsoleMIDISelection?
    ) {
        self.version = version
        self.configuration = configuration
        self.values = values
        self.library = library
        self.midi = midi
    }
}

public struct ConsoleWorkspaceStore: Sendable {
    public let url: URL

    public init(url: URL) { self.url = url }

    public static func standard(directoryName: String) -> Self {
        #if os(macOS)
            let support = URL.applicationSupportDirectory
            return Self(url: support.appendingPathComponent(directoryName, isDirectory: true)
                .appendingPathComponent("workspace.json"))
        #else
            let home = FileManager.default.homeDirectoryForCurrentUser
            return Self(
                url: home
                    .appendingPathComponent(".config", isDirectory: true)
                    .appendingPathComponent(directoryName, isDirectory: true)
                    .appendingPathComponent("workspace.json")
            )
        #endif
    }

    public func load(
        profile: ConsoleWorkspaceProfile,
        validateMIDI: (ConsoleMIDISelection) throws -> Void
    ) throws -> SavedConsoleWorkspace? {
        guard FileManager.default.fileExists(atPath: url.path) else { return nil }
        let data = try Self.read(url)
        let document = try JSONDecoder().decode(SavedConsoleWorkspace.self, from: data)
        guard document.version == 1 else { throw ConsoleWorkspaceError.incompatibleConfiguration }
        _ = try ConsoleWorkspace(profile: profile, configuration: document.configuration, savedValues: document.values)
        if let midi = document.midi { try validateMIDI(midi) }
        for configuration in document.library.values { try configuration.validate(against: profile) }
        return document
    }

    public func save(_ workspace: SavedConsoleWorkspace) throws {
        let encoder = JSONEncoder()
        encoder.outputFormatting = [.sortedKeys, .prettyPrinted]
        let bytes = try encoder.encode(workspace)
        guard bytes.count <= ConsoleConfiguration.maximumBytes else { throw ConsoleWorkspaceError.fileTooLarge }
        try FileManager.default.createDirectory(at: url.deletingLastPathComponent(), withIntermediateDirectories: true)
        try bytes.write(to: url, options: [.atomic])
    }

    public static func read(_ url: URL) throws -> Data {
        let file = try FileHandle(forReadingFrom: url)
        defer { try? file.close() }
        let data = try file.read(upToCount: ConsoleConfiguration.maximumBytes + 1) ?? Data()
        guard data.count <= ConsoleConfiguration.maximumBytes else { throw ConsoleWorkspaceError.fileTooLarge }
        return data
    }
}
