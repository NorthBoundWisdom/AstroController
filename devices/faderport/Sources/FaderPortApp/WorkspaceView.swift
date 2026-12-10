#if os(macOS)
    import ConsoleAppKit
    import FaderPortAdapter
    import FaderPortPanel
    import SwiftUI

    struct ValueListView: View {
        @Bindable var model: AppModel

        var body: some View {
            OverflowScrollView {
                VStack(alignment: .leading, spacing: 12) {
                    Text(
                        model.link == .mock
                            ? "模拟设备的实时输入与状态读数。推子使用 14-bit Pitch Bend（0–16383）。"
                            : "实体设备输入读数。所有观察仅来自设备实际报文。"
                    )
                    .font(.caption).foregroundStyle(.secondary)
                    group("输入") {
                        ValueRow(
                            badge: "F", title: "推子", selected: model.selection == .fader,
                            onSelect: { model.selection = .fader }
                        ) {
                            ProgressView(
                                value: Double(model.console.faderPosition ?? 0),
                                total: Double(FaderPortMIDIProfile.faderMaximum)
                            ).tint(Theme.observed)
                            Text("触摸中").font(.caption2.bold()).foregroundStyle(Theme.touch)
                                .opacity(model.console.faderTouched == true ? 1 : 0)
                                .accessibilityHidden(model.console.faderTouched != true)
                            ValueText(
                                text: model.console.faderPosition.map { String($0) } ?? "—",
                                color: Theme.observed
                            )
                        }
                        ValueRow(
                            badge: "ENC", title: "编码器", selected: model.selection == .encoder,
                            onSelect: { model.selection = .encoder }
                        ) {
                            Text("相对增量").font(.caption).foregroundStyle(.secondary)
                            Spacer()
                            ValueText(text: "\(model.console.encoderTicks)", color: Theme.observed)
                                .accessibilityIdentifier("values.encoderCount")
                            Button("清零") { model.resetEncoderTicks() }.accessibilityIdentifier("values.resetEncoder")
                        }
                        ValueRow(badge: "FOOT", title: "脚踏", selected: false, onSelect: {}) {
                            Spacer()
                            let down = model.console.pressed.contains("foot-switch")
                            ValueText(text: down ? "按下" : "松开", color: down ? Theme.touch : .secondary)
                        }
                    }
                    group("按键总览") {
                        let litCount = model.console.shown.buttonLEDs.values.filter { $0 != .off }.count
                        HStack {
                            Text("已点亮/闪烁按键灯").font(.callout)
                            Spacer()
                            ValueText(text: "\(litCount)/24")
                        }
                        HStack {
                            Text("当前按住的控件").font(.callout)
                            Spacer()
                            Text(model.console.pressed.isEmpty ? "无" : model.console.pressed.sorted()
                                .joined(separator: ", "))
                                .font(.caption.monospaced()).foregroundStyle(.secondary)
                        }
                    }
                }
            }
        }

        private func group(_ title: String, @ViewBuilder content: () -> some View) -> some View {
            VStack(alignment: .leading, spacing: 6) {
                Text(title).font(.callout.bold())
                content()
            }
            .insetStyle()
        }
    }

    struct LightListView: View {
        let model: AppModel

        var body: some View {
            OverflowScrollView {
                VStack(alignment: .leading, spacing: 4) {
                    Text("24 个背光按键的灯状态：熄灭、点亮、闪烁。带 RGB 标识的 8 个按键可在上方检查器设置颜色。")
                        .font(.caption).foregroundStyle(.secondary).padding(.bottom, 4)
                    ForEach(FaderPortPanelLayout.backlitKeys) { key in
                        let state = model.console.shown.buttonLEDs[key.address] ?? .off
                        ValueRow(
                            badge: String(format: "%02X", key.address),
                            title: key.label + (key.button.supportsRGB ? " · RGB" : ""),
                            selected: model.selection == .key(key.address),
                            onSelect: { model.selection = .key(key.address) }
                        ) {
                            Spacer()
                            Picker(
                                "",
                                selection: Binding(get: { state }, set: { model.show(.buttonLED(key.button, $0)) })
                            ) {
                                Text("熄灭").tag(FaderPortButtonLED.off)
                                Text("点亮").tag(FaderPortButtonLED.on)
                                Text("闪烁").tag(FaderPortButtonLED.flash)
                            }
                            .pickerStyle(.segmented).labelsHidden().frame(width: 170)
                            .accessibilityIdentifier("lights.\(key.address)")
                        }
                    }
                }
            }
        }
    }
#endif
