#if os(macOS)
import Darwin
import FaderPortAdapter
import FaderPortCapture
import FaderPortPanel
import SwiftUI
import UniformTypeIdentifiers

@MainActor
final class LiveCaptureWriter {
    let location: URL
    private let handle: FileHandle
    private let start: Double
    private var cursor: Int
    private var lastConnectedGeneration: UInt64?
    private var byteCount = 0
    private(set) var events = 0

    init(at location: URL, model: AppModel) throws {
        self.location = location
        let fd = Darwin.open(location.path, O_WRONLY | O_CREAT | O_EXCL, 0o600)
        guard fd >= 0 else { throw POSIXError(POSIXErrorCode(rawValue: errno) ?? .EIO) }
        handle = FileHandle(fileDescriptor: fd, closeOnDealloc: true)
        start = model.now
        cursor = model.console.log.last?.id ?? 0
        let header = FaderPortCaptureHeader(
            mode: model.mode, channel: model.channel, source: model.console.session.source.rawValue,
            inputID: model.console.session.route?.inputID,
            inputName: model.sources.first { $0.uniqueID == model.sourceID }?.name)
        try write(header)
        if model.isConnected {
            let generation = model.console.session.generation
            try append(.connected, at: start, generation: generation)
            lastConnectedGeneration = generation
        }
    }

    func collect(_ entries: [FaderPortConsole.Entry]) throws {
        if let first = entries.first, first.id > cursor + 1 {
            throw FaderPortCaptureError.invalidRecord(line: events + 2)
        }
        for entry in entries where entry.id > cursor {
            defer { cursor = entry.id }
            if let connected = entry.connection {
                let generation = connected ? entry.generation : lastConnectedGeneration ?? entry.generation
                try append(connected ? .connected : .disconnected, at: entry.at, generation: generation)
                lastConnectedGeneration = connected ? generation : nil
            } else if entry.kind == .input {
                try append(.input(entry.bytes), at: entry.at, generation: entry.generation)
            } else if entry.kind == .output, entry.result == .accepted {
                try append(.output(entry.bytes), at: entry.at, generation: entry.generation)
            }
        }
    }

    func close() throws { try handle.close() }

    private func append(_ content: FaderPortCaptureRecord.Content, at time: Double, generation: UInt64) throws {
        try write(
            FaderPortCaptureRecord(seq: events + 1, at: max(0, time - start), generation: generation, content: content))
        events += 1
    }

    private func write<T: Encodable>(_ value: T) throws {
        let data = Data((try FaderPortCapture.line(value) + "\n").utf8)
        guard byteCount + data.count <= FaderPortCapture.maximumBytes else { throw FaderPortCaptureError.tooLarge }
        try handle.write(contentsOf: data)
        byteCount += data.count
    }
}

struct CaptureWorkspace: View {
    let model: AppModel
    @State private var open = false
    @State private var inspection: FaderPortCaptureInspection?
    @State private var replay: FaderPortCaptureReplay?
    @State private var name: String?
    @State private var error: String?
    @State private var testTarget = "led"
    @State private var testAddress: UInt8 = FaderPortButton.play.rawValue
    @State private var testRGBAddress: UInt8 = FaderPortButton.link.rawValue
    @State private var testState = FaderPortButtonLED.on
    @State private var testRGBChannel = FaderPortRGBChannel.red
    @State private var testValue = 127.0
    @State private var confirmSend = false

    var body: some View {
        OverflowScrollView {
            VStack(alignment: .leading, spacing: 14) {
                HStack {
                    if model.recording {
                        Button("结束录制") { model.stopCapture() }.accessibilityIdentifier("capture.stop")
                        Text("\(model.captureEvents) 条").monospacedDigit().foregroundStyle(.secondary)
                    } else {
                        Button("开始录制…") { chooseCaptureFile() }.accessibilityIdentifier("capture.start")
                    }
                    Spacer()
                    Button("打开录制…") { open = true }.accessibilityIdentifier("capture.open")
                }
                if let url = model.captureLocation {
                    HStack {
                        Text(url.lastPathComponent).foregroundStyle(.secondary).lineLimit(1)
                        Button("审查") { load(url) }.disabled(model.recording)
                    }
                }
                if let inspection {
                    SectionTitle(name ?? "录制审查", icon: "doc.text")
                    Text(inspection.text).font(.system(.caption2, design: .monospaced)).textSelection(.enabled)
                    if case .native(let capture, _) = inspection {
                        Button("回放输入至隔离模拟器") {
                            do {
                                replay = try FaderPortCaptureReplay(capture)
                                error = nil
                            } catch { self.error = error.localizedDescription }
                        }.accessibilityIdentifier("capture.replay")
                    }
                    if let replay {
                        let position = replay.reportedPosition.map { String($0) } ?? "—"
                        Text("回放 \(replay.replayedMessages) 条 · 推子 \(position) · 编码器 \(replay.console.encoderTicks)")
                            .font(.caption).foregroundStyle(.secondary)
                    }
                }
                if let error = error ?? model.captureError { Text(error).foregroundStyle(.red).font(.caption) }
                Divider()
                workbench
            }
        }
        .fileImporter(isPresented: $open, allowedContentTypes: [.text, .json, .data]) { result in
            do {
                let url = try result.get()
                let scoped = url.startAccessingSecurityScopedResource()
                defer { if scoped { url.stopAccessingSecurityScopedResource() } }
                load(url)
            } catch { self.error = error.localizedDescription }
        }
        .confirmationDialog("发送这条显示报文？", isPresented: $confirmSend) {
            Button("发送显示") { model.show(testDisplay) }
            Button("取消", role: .cancel) {}
        }
    }

    private var workbench: some View {
        VStack(alignment: .leading, spacing: 9) {
            SectionTitle("显示测试", icon: "lightbulb")
            Picker("目标", selection: $testTarget) {
                Text("按键灯").tag("led")
                if model.mode.supportsRGB { Text("RGB 通道").tag("rgb") }
            }
            if testTarget == "led" {
                Picker("按键", selection: $testAddress) {
                    ForEach(FaderPortPanelLayout.backlitKeys) {
                        Text(String(format: "0x%02X · %@", $0.address, $0.label)).tag($0.address)
                    }
                }
                Picker("状态", selection: $testState) {
                    Text("熄灭").tag(FaderPortButtonLED.off)
                    Text("闪烁").tag(FaderPortButtonLED.flash)
                    Text("点亮").tag(FaderPortButtonLED.on)
                }
            } else {
                Picker("RGB 按键", selection: $testRGBAddress) {
                    ForEach(FaderPortPanelLayout.backlitKeys.filter { $0.button.supportsRGB }) {
                        Text(String(format: "0x%02X · %@", $0.address, $0.label)).tag($0.address)
                    }
                }
                Picker("通道", selection: $testRGBChannel) {
                    Text("红 (0x91)").tag(FaderPortRGBChannel.red)
                    Text("绿 (0x92)").tag(FaderPortRGBChannel.green)
                    Text("蓝 (0x93)").tag(FaderPortRGBChannel.blue)
                }
                Slider(value: $testValue, in: 0...127, step: 1)
            }
            let bytes = (try? model.console.session.profile.encodeDisplay(testDisplay)) ?? []
            HStack {
                Text(bytes.map { String(format: "%02X", $0) }.joined(separator: " "))
                    .font(.system(.caption2, design: .monospaced)).textSelection(.enabled)
                Spacer()
                Button("发送…") { confirmSend = true }.disabled(!model.canWriteDisplay || bytes.isEmpty)
            }
        }.insetStyle()
    }

    private var testDisplay: FaderPortDisplay {
        if testTarget == "rgb", let button = FaderPortButton(rawValue: testRGBAddress), button.supportsRGB {
            return .buttonRGB(button, testRGBChannel, UInt8(testValue))
        }
        return .buttonLED(FaderPortButton(rawValue: testAddress) ?? .play, testState)
    }

    private func chooseCaptureFile() {
        let panel = NSSavePanel()
        panel.nameFieldStringValue = "FaderPort.jsonl"
        if panel.runModal() == .OK, let url = panel.url { model.startCapture(at: url) }
    }

    private func load(_ url: URL) {
        do {
            let file = try FileHandle(forReadingFrom: url)
            defer { try? file.close() }
            let bytes = try file.read(upToCount: FaderPortCapture.maximumBytes + 1) ?? Data()
            guard bytes.count <= FaderPortCapture.maximumBytes else { throw FaderPortCaptureError.tooLarge }
            inspection = try FaderPortCaptureInspection(jsonLines: String(decoding: bytes, as: UTF8.self))
            name = url.lastPathComponent
            replay = nil
            error = nil
        } catch { self.error = error.localizedDescription }
    }
}
#endif
