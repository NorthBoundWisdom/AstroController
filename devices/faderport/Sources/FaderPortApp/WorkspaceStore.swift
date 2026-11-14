#if os(macOS)
import FaderPortAdapter
import FaderPortPanel
import Foundation
import SurfacePluginContracts

struct SavedWorkspace: Codable {
    var version = 1
    var configuration: FaderPortConfiguration
    var values: [ParameterID: Double]
    var library: [String: FaderPortConfiguration]
    var midi: MIDISelection?
}

struct MIDISelection: Codable {
    let mode: String
    let channel: UInt8
    let sourceID: Int32?
    let destinationID: Int32?
    var autoConnect: Bool?

    func profile() throws -> FaderPortMIDIProfile {
        guard let mode = FaderPortMIDIMode(rawValue: mode), sourceID != 0, destinationID != 0 else {
            throw FaderPortWorkspaceError.incompatibleConfiguration
        }
        return try FaderPortMIDIProfile(mode: mode, channel: channel)
    }
}

struct WorkspaceStore {
    let url: URL

    static var standard: Self {
        let support = URL.applicationSupportDirectory
        return Self(url: support.appending(path: "FaderPortConsole/workspace.json"))
    }

    func load() throws -> SavedWorkspace? {
        guard FileManager.default.fileExists(atPath: url.path) else { return nil }
        let data = try Self.read(url)
        let document = try JSONDecoder().decode(SavedWorkspace.self, from: data)
        guard document.version == 1 else { throw FaderPortWorkspaceError.incompatibleConfiguration }
        _ = try FaderPortWorkspace(configuration: document.configuration, savedValues: document.values)
        _ = try document.midi?.profile()
        for configuration in document.library.values { try configuration.validate() }
        return document
    }

    func save(_ workspace: SavedWorkspace) throws {
        let encoder = JSONEncoder()
        encoder.outputFormatting = [.sortedKeys, .prettyPrinted]
        let bytes = try encoder.encode(workspace)
        guard bytes.count <= FaderPortConfiguration.maximumBytes else { throw FaderPortWorkspaceError.fileTooLarge }
        try FileManager.default.createDirectory(at: url.deletingLastPathComponent(), withIntermediateDirectories: true)
        try bytes.write(to: url, options: [.atomic])
    }

    static func read(_ url: URL) throws -> Data {
        let file = try FileHandle(forReadingFrom: url)
        defer { try? file.close() }
        let data = try file.read(upToCount: FaderPortConfiguration.maximumBytes + 1) ?? Data()
        guard data.count <= FaderPortConfiguration.maximumBytes else { throw FaderPortWorkspaceError.fileTooLarge }
        return data
    }
}
#endif
