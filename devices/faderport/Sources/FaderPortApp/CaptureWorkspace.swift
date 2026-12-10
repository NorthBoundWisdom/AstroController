#if os(macOS)
    import ConsoleAppKit
    import FaderPortAdapter
    import FaderPortCapture
    import FaderPortPanel
    import SwiftUI

    /// FaderPort-specific display test workbench hosted inside ConsoleCaptureWorkspace.
    struct FaderPortDisplayTestView: View {
        let model: AppModel
        @State private var testTarget = "led"
        @State private var testAddress: UInt8 = FaderPortButton.play.rawValue
        @State private var testRGBAddress: UInt8 = FaderPortButton.link.rawValue
        @State private var testState = FaderPortButtonLED.on
        @State private var testRGBChannel = FaderPortRGBChannel.red
        @State private var testValue = 127.0
        @State private var confirmSend = false

        var body: some View {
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
                    Slider(value: $testValue, in: 0 ... 127, step: 1)
                }
                let bytes = (try? model.console.session.profile.encodeDisplay(testDisplay)) ?? []
                HStack {
                    Text(bytes.map { String(format: "%02X", $0) }.joined(separator: " "))
                        .font(.system(.caption2, design: .monospaced)).textSelection(.enabled)
                    Spacer()
                    Button("发送…") { confirmSend = true }.disabled(!model.canWriteDisplay || bytes.isEmpty)
                }
            }
            .insetStyle()
            .confirmationDialog("发送这条显示报文？", isPresented: $confirmSend) {
                Button("发送显示") { model.show(testDisplay) }
                Button("取消", role: .cancel) {}
            }
        }

        private var testDisplay: FaderPortDisplay {
            if testTarget == "rgb", let button = FaderPortButton(rawValue: testRGBAddress), button.supportsRGB {
                return .buttonRGB(button, testRGBChannel, UInt8(testValue))
            }
            return .buttonLED(FaderPortButton(rawValue: testAddress) ?? .play, testState)
        }
    }

    struct CaptureWorkspace: View {
        let model: AppModel

        var body: some View {
            ConsoleCaptureWorkspace<AppModel, FaderPortCaptureSpec, FaderPortDisplayTestView>(
                model: model,
                defaultFilenamePrefix: "FaderPort",
                replaySummary: { capture in
                    let replay = try FaderPortCaptureReplay(capture)
                    let position = replay.reportedPosition.map { String($0) } ?? "—"
                    return "回放 \(replay.replayedMessages) 条 · 推子 \(position) · 编码器 \(replay.console.encoderTicks)"
                }
            ) {
                FaderPortDisplayTestView(model: model)
            }
        }
    }
#endif
