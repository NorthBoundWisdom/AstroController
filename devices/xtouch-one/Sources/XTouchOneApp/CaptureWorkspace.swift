#if os(macOS)
    import ConsoleAppKit
    import SwiftUI
    import XTouchOneAdapter
    import XTouchOneCapture
    import XTouchOnePanel

    /// X-Touch One display test workbench hosted inside ConsoleCaptureWorkspace.
    struct XTouchOneDisplayTestView: View {
        let model: AppModel
        @State private var testTarget = "led"
        @State private var testAddress: UInt8 = 23
        @State private var testState = XTouchOneButtonLED.on
        @State private var testValue = 64.0
        @State private var confirmSend = false

        var body: some View {
            VStack(alignment: .leading, spacing: 9) {
                SectionTitle("显示测试", icon: "lightbulb")
                Picker("目标", selection: $testTarget) {
                    Text("按键灯").tag("led")
                    Text("灯环").tag("ring")
                    Text("电平表").tag("meter")
                    Text("LCD").tag("lcd")
                    Text("数码管").tag("segments")
                }
                if testTarget == "led" {
                    Picker("按键", selection: $testAddress) {
                        ForEach(XTouchOnePanelLayout.keys) { Text("\($0.address) · \($0.label)").tag($0.address) }
                    }
                    Picker("状态", selection: $testState) {
                        Text("熄灭").tag(XTouchOneButtonLED.off)
                        Text("闪烁").tag(XTouchOneButtonLED.flash)
                        Text("点亮").tag(XTouchOneButtonLED.on)
                    }
                } else if testTarget == "meter" || testTarget == "ring" {
                    Slider(value: $testValue, in: 0 ... 127, step: 1)
                }
                let bytes = (try? model.console.session.profile.encodeDisplay(testDisplay)) ?? []
                HStack {
                    Text(bytes.map { String(format: "%02X", $0) }.joined(separator: " "))
                        .font(.system(.caption2, design: .monospaced)).textSelection(.enabled)
                    Spacer()
                    Button("发送…") { confirmSend = true }.disabled(!model.canWriteDisplay)
                }
            }
            .insetStyle()
            .confirmationDialog("发送这条显示报文？", isPresented: $confirmSend) {
                Button("发送显示") { model.show(testDisplay) }
                Button("取消", role: .cancel) {}
            }
        }

        private var testDisplay: XTouchOneDisplay {
            switch testTarget {
            case "ring": return .encoderRing(UInt8(testValue))
            case "meter": return .meter(UInt8(testValue))
            case "lcd": return .lcd(
                    upper: "TOP1234",
                    lower: "BOT5678",
                    color: .cyan,
                    invertUpper: true,
                    invertLower: false
                )
            case "segments":
                return .segmentDisplay(
                    segments: [0x3F, 6, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 7, 0x7F, 0x6F, 0x3F, 6],
                    dotsLow: 1, dotsHigh: 16
                )
            default: return .buttonLED(XTouchOneButton(rawValue: testAddress)!, testState)
            }
        }
    }

    struct CaptureWorkspace: View {
        let model: AppModel

        var body: some View {
            ConsoleCaptureWorkspace<AppModel, XTouchOneCaptureSpec, XTouchOneDisplayTestView>(
                model: model,
                defaultFilenamePrefix: "X-Touch-One",
                replaySummary: { capture in
                    let replay = try XTouchOneCaptureReplay(capture)
                    let position = replay.reportedPosition.map { String($0) } ?? "—"
                    return "回放 \(replay.replayedMessages) 条 · 推子 \(position) · 拨轮 \(replay.console.jogTicks)"
                }
            ) {
                XTouchOneDisplayTestView(model: model)
            }
        }
    }
#endif
