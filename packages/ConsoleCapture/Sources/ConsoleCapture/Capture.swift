import Foundation

public enum ConsoleCaptureError: Error, Equatable, Sendable {
    case empty
    case tooLarge
    case invalidHeader(String)
    /// One-based line number in the file.
    case invalidRecord(line: Int)
}

/// Device-specific coverage collector for offline capture review.
public protocol ConsoleCaptureCoverage: Equatable, Sendable {
    var required: [String] { get }
    var missing: [String] { get }
    var otherChannels: Set<UInt8> { get }
    var unrecognized: [[UInt8]] { get }
    var unrecognizedCount: Int { get }
    mutating func beginGeneration()
    mutating func record(_ message: [UInt8])
}

/// Minimal device knowledge required to parse, validate, and review a JSONL capture.
public protocol ConsoleCaptureDeviceSpec: Sendable {
    associatedtype Profile: Equatable & Sendable
    associatedtype Coverage: ConsoleCaptureCoverage

    static var format: String { get }
    static func makeProfile(mode: String, channel: UInt8) throws -> Profile
    static func makeCoverage(profile: Profile) -> Coverage
    static func isMotorOutput(_ message: [UInt8]) -> Bool
}

public enum ConsoleCaptureJSONL {
    public static func line<Value: Encodable>(_ value: Value) throws -> String {
        let encoder = JSONEncoder()
        encoder.outputFormatting = [.sortedKeys, .withoutEscapingSlashes]
        return String(decoding: try encoder.encode(value), as: UTF8.self)
    }
}

/// The first line of a capture file. Mode and channel are what the operator selected on the device.
public struct ConsoleCaptureHeader<Spec: ConsoleCaptureDeviceSpec>: Codable, Equatable, Sendable {
    public static var format: String { Spec.format }
    public static var version: Int { 1 }

    public var format: String
    public var version: Int
    public var mode: String
    public var channel: UInt8
    public var source: String
    public var inputID: String?
    public var inputName: String?
    public var firmware: String?
    public var note: String?

    public init(
        mode: String, channel: UInt8, source: String, inputID: String? = nil,
        inputName: String? = nil, firmware: String? = nil, note: String? = nil
    ) {
        self.format = Spec.format
        self.version = Self.version
        self.mode = mode
        self.channel = channel
        self.source = source
        self.inputID = inputID
        self.inputName = inputName
        self.firmware = firmware
        self.note = note
    }

    public func profile() throws -> Spec.Profile {
        guard format == Spec.format, version == Self.version else {
            throw ConsoleCaptureError.invalidHeader("unsupported format or version")
        }
        guard source == "hardware" || source == "simulation" else {
            throw ConsoleCaptureError.invalidHeader("source")
        }
        return try Spec.makeProfile(mode: mode, channel: channel)
    }
}

/// One later line: either raw bytes in one direction or a connection event.
public struct ConsoleCaptureRecord: Codable, Equatable, Sendable {
    public enum Content: Equatable, Sendable {
        case input([UInt8])
        case output([UInt8])
        case connected
        case disconnected
    }

    public let seq: Int
    public let at: Double
    public let generation: UInt64
    public let content: Content

    public init(seq: Int, at: Double, generation: UInt64, content: Content) {
        self.seq = seq
        self.at = at
        self.generation = generation
        self.content = content
    }

    enum CodingKeys: String, CodingKey { case seq, at, generation, direction, bytes, event }

    public init(from decoder: any Decoder) throws {
        let c = try decoder.container(keyedBy: CodingKeys.self)
        seq = try c.decode(Int.self, forKey: .seq)
        at = try c.decode(Double.self, forKey: .at)
        generation = try c.decode(UInt64.self, forKey: .generation)
        let event = try c.decodeIfPresent(String.self, forKey: .event)
        let direction = try c.decodeIfPresent(String.self, forKey: .direction)
        let hex = try c.decodeIfPresent(String.self, forKey: .bytes)
        func invalid(_ key: CodingKeys) -> DecodingError {
            .dataCorruptedError(forKey: key, in: c, debugDescription: "invalid \(key.rawValue)")
        }
        guard at.isFinite else { throw invalid(.at) }
        switch (event, direction, hex) {
        case ("connected", nil, nil): content = .connected
        case ("disconnected", nil, nil): content = .disconnected
        case (nil, let direction?, let hex?):
            let parts = hex.split(separator: " ")
            let bytes = parts.compactMap { $0.count == 2 ? UInt8($0, radix: 16) : nil }
            guard !bytes.isEmpty, bytes.count == parts.count else { throw invalid(.bytes) }
            switch direction {
            case "in": content = .input(bytes)
            case "out": content = .output(bytes)
            default: throw invalid(.direction)
            }
        default: throw invalid(.event)
        }
    }

    public func encode(to encoder: any Encoder) throws {
        var c = encoder.container(keyedBy: CodingKeys.self)
        try c.encode(seq, forKey: .seq)
        try c.encode(at, forKey: .at)
        try c.encode(generation, forKey: .generation)
        func hex(_ bytes: [UInt8]) -> String {
            bytes.map { ($0 < 16 ? "0" : "") + String($0, radix: 16, uppercase: true) }.joined(separator: " ")
        }
        switch content {
        case .input(let bytes):
            try c.encode("in", forKey: .direction)
            try c.encode(hex(bytes), forKey: .bytes)
        case .output(let bytes):
            try c.encode("out", forKey: .direction)
            try c.encode(hex(bytes), forKey: .bytes)
        case .connected: try c.encode("connected", forKey: .event)
        case .disconnected: try c.encode("disconnected", forKey: .event)
        }
    }
}

/// A capture as JSON Lines: one header line, then one record per line. Reading and writing touch no files.
public struct ConsoleCapture<Spec: ConsoleCaptureDeviceSpec>: Equatable, Sendable {
    public static var maximumBytes: Int { 64 * 1024 * 1024 }

    public let header: ConsoleCaptureHeader<Spec>
    public let records: [ConsoleCaptureRecord]

    public init(header: ConsoleCaptureHeader<Spec>, records: [ConsoleCaptureRecord]) {
        self.header = header
        self.records = records
    }

    public init(jsonLines text: String) throws {
        guard text.utf8.count <= Self.maximumBytes else { throw ConsoleCaptureError.tooLarge }
        let lines = text.split(separator: "\n", omittingEmptySubsequences: false)
            .enumerated().filter { !$0.element.allSatisfy(\.isWhitespace) }
        guard let first = lines.first else { throw ConsoleCaptureError.empty }
        let decoder = JSONDecoder()
        do { header = try decoder.decode(ConsoleCaptureHeader<Spec>.self, from: Data(first.element.utf8)) } catch {
            throw ConsoleCaptureError.invalidHeader("not a capture header")
        }
        _ = try header.profile()
        records = try lines.dropFirst().map { index, line in
            do { return try decoder.decode(ConsoleCaptureRecord.self, from: Data(line.utf8)) } catch {
                throw ConsoleCaptureError.invalidRecord(line: index + 1)
            }
        }
    }

    public static func line<Value: Encodable>(_ value: Value) throws -> String {
        try ConsoleCaptureJSONL.line(value)
    }

    public func jsonLines() throws -> String {
        try ([Self.line(header)] + records.map(Self.line)).joined(separator: "\n") + "\n"
    }
}
