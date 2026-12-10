#if os(macOS)
    import ConsoleCapture
    import ConsoleWorkspace
    import Darwin
    import Foundation
    import SwiftUI
    import UniformTypeIdentifiers

    @MainActor
    public final class ConsoleLiveCaptureWriter<Spec: ConsoleCaptureDeviceSpec> {
        public let url: URL
        private let handle: FileHandle
        private let start: Double
        private var cursor: Int
        private var byteCount = 0
        public private(set) var events = 0

        public init(
            url: URL,
            header: ConsoleCaptureHeader<Spec>,
            startTime: Double,
            initialCursor: Int,
            initialGeneration: UInt64,
            isConnected: Bool
        ) throws {
            self.url = url
            let fd = Darwin.open(url.path, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0o600)
            guard fd >= 0 else { throw POSIXError(POSIXErrorCode(rawValue: errno) ?? .EIO) }
            handle = FileHandle(fileDescriptor: fd, closeOnDealloc: true)
            start = startTime
            cursor = initialCursor
            do {
                try write(header)
                if isConnected { try append(.connected, at: start, generation: initialGeneration) }
            } catch {
                try? handle.close()
                try? FileManager.default.removeItem(at: url)
                throw error
            }
        }

        public func collect(_ entries: [ConsoleLogEntry]) throws {
            if let first = entries.first, first.id > cursor + 1 {
                throw ConsoleCaptureError.invalidRecord(line: events + 2)
            }
            for entry in entries where entry.id > cursor {
                defer { cursor = entry.id }
                switch entry.kind {
                case .input: try append(.input(entry.bytes), at: entry.time, generation: entry.generation)
                case .output: try append(.output(entry.bytes), at: entry.time, generation: entry.generation)
                case .lifecycle:
                    if entry.text.hasPrefix("已连接") {
                        try append(.connected, at: entry.time, generation: entry.generation)
                    } else if entry.text.hasPrefix("已断开") {
                        try append(.disconnected, at: entry.time, generation: entry.generation)
                    }
                }
            }
        }

        public func close() throws { try handle.close() }

        private func append(_ content: ConsoleCaptureRecord.Content, at time: Double, generation: UInt64) throws {
            try write(
                ConsoleCaptureRecord(
                    seq: events + 1,
                    at: max(0, time - start),
                    generation: generation,
                    content: content
                )
            )
            events += 1
        }

        private func write<T: Encodable>(_ value: T) throws {
            let data = Data((try ConsoleCaptureJSONL.line(value) + "\n").utf8)
            guard byteCount + data.count <= ConsoleCapture<Spec>.maximumBytes
            else { throw ConsoleCaptureError.tooLarge }
            try handle.write(contentsOf: data)
            byteCount += data.count
        }
    }

    public struct ConsoleCaptureWorkspace<
        Host: ConsoleAppHost,
        Spec: ConsoleCaptureDeviceSpec,
        DisplayTest: View
    >: View {
        public let model: Host
        public let defaultFilenamePrefix: String
        public let replaySummary: (ConsoleCapture<Spec>) throws -> String
        @ViewBuilder public var displayTest: () -> DisplayTest

        @State private var open = false
        @State private var inspection: ConsoleCaptureInspection<Spec>?
        @State private var replayText: String?
        @State private var name: String?
        @State private var error: String?

        public init(
            model: Host,
            defaultFilenamePrefix: String,
            replaySummary: @escaping (ConsoleCapture<Spec>) throws -> String,
            @ViewBuilder displayTest: @escaping () -> DisplayTest
        ) {
            self.model = model
            self.defaultFilenamePrefix = defaultFilenamePrefix
            self.replaySummary = replaySummary
            self.displayTest = displayTest
        }

        public var body: some View {
            OverflowScrollView {
                VStack(alignment: .leading, spacing: 12) {
                    VStack(alignment: .leading, spacing: 8) {
                        SectionTitle("录制与复核", icon: "record.circle")
                        HStack {
                            if model.captureRecording {
                                Button("停止录制（\(model.captureEventsCount) 条）") { model.stopCapture() }
                                    .accessibilityIdentifier("capture.stop")
                            } else {
                                Button("开始录制…") { startRecording() }.accessibilityIdentifier("capture.start")
                            }
                            Button("打开录制…") { open = true }.accessibilityIdentifier("capture.open")
                            Spacer()
                        }
                        if let name { Text(name).font(.caption.monospaced()).foregroundStyle(.secondary) }
                        if let inspection {
                            Text(inspection.text).font(.system(size: 11, design: .monospaced))
                                .textSelection(.enabled).frame(maxWidth: .infinity, alignment: .leading)
                                .accessibilityIdentifier("capture.summary")
                            if case .native(let capture, _) = inspection {
                                Button("回放输入至隔离模拟器") {
                                    do {
                                        replayText = try replaySummary(capture)
                                        error = nil
                                    } catch { self.error = error.localizedDescription }
                                }.accessibilityIdentifier("capture.replay")
                            }
                            if let replayText {
                                Text(replayText).font(.caption).foregroundStyle(.secondary)
                            }
                        }
                        if let error { Text(error).font(.caption).foregroundStyle(.red) }
                    }.insetStyle()

                    displayTest()
                }
            }
            .fileImporter(isPresented: $open, allowedContentTypes: [.data]) { result in
                do {
                    let url = try result.get()
                    let scoped = url.startAccessingSecurityScopedResource()
                    defer { if scoped { url.stopAccessingSecurityScopedResource() } }
                    let file = try FileHandle(forReadingFrom: url)
                    defer { try? file.close() }
                    let data = try file.read(upToCount: ConsoleCapture<Spec>.maximumBytes + 1) ?? Data()
                    guard data.count <= ConsoleCapture<Spec>.maximumBytes else { throw ConsoleCaptureError.tooLarge }
                    inspection = try ConsoleCaptureInspection<Spec>(jsonLines: String(decoding: data, as: UTF8.self))
                    replayText = nil
                    name = url.lastPathComponent
                    error = nil
                } catch { self.error = error.localizedDescription }
            }
        }

        private func startRecording() {
            let panel = NSSavePanel()
            panel.nameFieldStringValue = "\(defaultFilenamePrefix)-\(Int(Date().timeIntervalSince1970)).jsonl"
            panel.canCreateDirectories = true
            guard panel.runModal() == .OK, let url = panel.url else { return }
            do {
                try model.startCapture(at: url)
                error = nil
            } catch { self.error = error.localizedDescription }
        }
    }
#endif
