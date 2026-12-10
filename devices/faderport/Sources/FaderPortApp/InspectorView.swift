#if os(macOS)
    import ConsoleAppKit
    import FaderPortAdapter
    import FaderPortPanel
    import SwiftUI

    /// The upper half of the side panel: what the selected control is, its state, and its MIDI addresses.
    /// Compact vertical rhythm ensures standard controls fit completely without triggering scroll overflow.
    struct ControlInspectorView: View {
        @Bindable var model: AppModel
        var onContentHeight: (CGFloat) -> Void = { _ in }

        var body: some View {
            OverflowScrollView(onContentHeight: onContentHeight) {
                VStack(alignment: .leading, spacing: 8) {
                    if let selection = model.selection {
                        identity(selection)
                        state(selection)
                        addresses(selection)
                    } else {
                        Text("在左侧面板选择一个控件").foregroundStyle(.secondary)
                            .frame(maxWidth: .infinity, minHeight: 120).insetStyle(padding: 8)
                    }
                }
            }
        }

        private func names(_ selection: PanelSelection) -> (short: String, long: String) {
            switch selection {
            case .key(let address):
                (
                    String(format: "0x%02X", address),
                    model.controlLabel("button.\(address)")?.name ?? FaderPortPanelLayout.key(at: address)?.label ?? ""
                )
            case .fader: ("F", model.controlLabel("fader")?.name ?? "电动推子 (14-bit)")
            case .encoder: ("ENC", model.controlLabel("encoder.turn")?.name ?? "蓝色推压旋钮")
            }
        }

        private func identity(_ selection: PanelSelection) -> some View {
            let name = names(selection)
            return HStack(alignment: .firstTextBaseline, spacing: 8) {
                Text(name.short).font(.system(size: 22, weight: .black, design: .rounded))
                Text(name.long).font(.callout.weight(.medium)).foregroundStyle(.secondary)
                Spacer(minLength: 8)
                Text("\(model.mode.rawValue) ch\(model.channel) · \(model.link == .mock ? "Mock" : "实体")")
                    .font(.caption2.monospaced())
                    .foregroundStyle(.secondary)
            }
            .insetStyle(padding: 8)
            .accessibilityIdentifier("inspector.identity")
        }

        @ViewBuilder
        private func state(_ selection: PanelSelection) -> some View {
            switch selection {
            case .key(let address): keyState(address)
            case .fader: faderState
            case .encoder:
                VStack(alignment: .leading, spacing: 8) {
                    SectionTitle("旋转编码器", icon: "dial.medium")
                    HStack(spacing: 20) {
                        Readout(title: "输入累计", value: "\(model.console.encoderTicks)", color: Theme.observed)
                            .accessibilityIdentifier("inspector.encoderCount")
                        Readout(
                            title: "按压 (0x20)",
                            value: model.console.pressed.contains(FaderPortButton.encoderPush.elementID) ? "按下" : "松开",
                            color: model.console.pressed.contains(FaderPortButton.encoderPush.elementID)
                                ? Theme.touch : Theme.observed
                        )
                        Spacer()
                        Button("清零") { model.resetEncoderTicks() }.accessibilityIdentifier("inspector.resetEncoder")
                    }
                }
                .insetStyle(padding: 8)
            }
        }

        private func keyState(_ address: UInt8) -> some View {
            let key = FaderPortPanelLayout.key(at: address)
            let light = model.console.shown.buttonLEDs[address] ?? .off
            let down = key.map { model.console.pressed.contains($0.button.elementID) } ?? false
            let currentRGB = model.console.shown
                .buttonRGB[address] ?? (key.map { FaderPortConsole.defaultRGB(for: $0.button) } ?? .white)
            return VStack(alignment: .leading, spacing: 8) {
                SectionTitle("按键", icon: "button.programmable")
                HStack(spacing: 20) {
                    Readout(title: "输入", value: down ? "按下" : "松开", color: down ? Theme.touch : Theme.observed)
                    if key?.button.hasLED == true {
                        Readout(
                            title: "灯（已发送）", value: light == .on ? "点亮" : light == .flash ? "闪烁" : "熄灭",
                            color: light == .off ? .secondary : Theme.value
                        )
                    } else {
                        Readout(title: "背光", value: "无 LED", color: .secondary)
                    }
                    Spacer(minLength: 0)
                    if let key, key.button.hasLED {
                        Picker(
                            "软件写入",
                            selection: Binding(get: { light }, set: { model.show(.buttonLED(key.button, $0)) })
                        ) {
                            Text("熄灭").tag(FaderPortButtonLED.off)
                            Text("点亮").tag(FaderPortButtonLED.on)
                            Text("闪烁").tag(FaderPortButtonLED.flash)
                        }
                        .pickerStyle(.segmented).labelsHidden().frame(width: 168)
                        .accessibilityIdentifier("inspector.light")
                    }
                }
                if let key, key.button.hasLED, model.mode.supportsRGB && key.button.supportsRGB {
                    Divider()
                    HStack(spacing: 8) {
                        Text("RGB 颜色").font(.caption).foregroundStyle(.secondary)
                        ForEach(Self.rgbPresets, id: \.0) { label, rgb in
                            Circle()
                                .fill(Color(
                                    red: Double(rgb.red) / 127,
                                    green: Double(rgb.green) / 127,
                                    blue: Double(rgb.blue) / 127
                                ))
                                .frame(width: 16, height: 16)
                                .overlay {
                                    Circle().stroke(
                                        currentRGB == rgb ? Color.white : Color.white.opacity(0.25),
                                        lineWidth: currentRGB == rgb ? 2 : 1
                                    )
                                }
                                .help(label)
                                .onTapGesture {
                                    model.showRGB(key.button, rgb)
                                    if light == .off { model.show(.buttonLED(key.button, .on)) }
                                }
                        }
                        Spacer()
                    }
                    rgbSlider("R", value: currentRGB.red, color: .red) {
                        model.show(.buttonRGB(key.button, .red, $0))
                    }
                    rgbSlider("G", value: currentRGB.green, color: .green) {
                        model.show(.buttonRGB(key.button, .green, $0))
                    }
                    rgbSlider("B", value: currentRGB.blue, color: .blue) {
                        model.show(.buttonRGB(key.button, .blue, $0))
                    }
                }
            }
            .insetStyle(padding: 8)
        }

        private func rgbSlider(_ label: String, value: UInt8, color: Color,
                               onChange: @escaping (UInt8) -> Void) -> some View
        {
            HStack(spacing: 8) {
                Text(label).font(.caption.monospaced().bold()).foregroundStyle(color).frame(width: 14)
                Slider(value: Binding(get: { Double(value) }, set: { onChange(UInt8($0.rounded())) }), in: 0 ... 127)
                    .tint(color)
                Text("\(value)").font(.caption.monospaced()).foregroundStyle(.secondary).frame(
                    width: 28,
                    alignment: .trailing
                )
            }
        }

        private var faderState: some View {
            let position = model.console.faderPosition
            let touched = model.console.faderTouched
            let maxVal = Double(FaderPortMIDIProfile.faderMaximum)
            let pct = Int((model.recallTarget / maxVal * 100).rounded())
            return VStack(alignment: .leading, spacing: 8) {
                HStack {
                    SectionTitle("电动推子", icon: "slider.vertical.3")
                    Spacer()
                    if touched != false {
                        Label(
                            touched == true ? "触摸中：松手后再发送" : "触摸未知：先摸一下推子",
                            systemImage: "hand.raised.fill"
                        )
                        .font(.caption2).foregroundStyle(Theme.touch)
                        .lineLimit(1)
                    }
                }
                HStack(spacing: 20) {
                    Readout(title: "目标 (\(pct)%)", value: "\(Int(model.recallTarget))")
                    Readout(title: "观察", value: position.map { String($0) } ?? "—", color: Theme.observed)
                    Readout(
                        title: "触摸", value: touched.map { $0 ? "是" : "否" } ?? "未知",
                        color: touched == true ? Theme.touch : .secondary
                    )
                }
                HStack(spacing: 8) {
                    Text("召回目标").font(.caption).foregroundStyle(.secondary)
                    Slider(
                        value: Binding(get: { model.recallTarget }, set: { model.recallTarget = $0.rounded() }),
                        in: 0 ... maxVal
                    ).accessibilityIdentifier("inspector.recallTarget")
                    Button("发送位置") { model.sendFaderPosition() }
                        .disabled(!model.canSendFaderPosition)
                        .help("推子保护会跳过重复目标和 128 步（~0.8 mm）内的变化。反向移动至少需要 257 步，两次发送至少间隔 100 毫秒。")
                        .accessibilityIdentifier("inspector.sendFaderPosition")
                }
            }
            .insetStyle(padding: 8)
        }

        private func addresses(_ selection: PanelSelection) -> some View {
            let pair: (input: String?, feedback: String?) =
                switch selection {
                case .key(let address):
                    if let button = FaderPortButton(rawValue: address) {
                        (
                            String(format: "Note ch1 0x%02X (%d)", address, address),
                            button.hasLED
                                ? (model.mode.supportsRGB && button.supportsRGB
                                    ? String(format: "Note 0x%02X · RGB 0x91–0x93", address)
                                    : String(format: "Note ch1 0x%02X (00/01/7F)", address))
                                : nil
                        )
                    } else {
                        (nil, nil)
                    }
                case .fader: ("Pitch Bend ch1 (0xE0) · 触摸 0x68", "Pitch Bend ch1 (0xE0，仅本地召回)")
                case .encoder: ("CC ch1 0x10 / 0x3C · 按压 0x20", nil)
                }
            return VStack(alignment: .leading, spacing: 5) {
                SectionTitle("MIDI 地址", icon: "arrow.left.arrow.right")
                if let input = pair.input {
                    LabeledContent("输入 (TX)") { Text(input).font(.caption.monospaced()) }.font(.caption)
                }
                if let feedback = pair.feedback {
                    LabeledContent("反馈 (RX)") { Text(feedback).font(.caption.monospaced()) }.font(.caption)
                }
            }
            .insetStyle(padding: 8)
            .help("地址来自 PreSonus FaderPort v2 官方 Native / MCU 协议附录，实机采样确认后更新。")
        }

        private static let rgbPresets: [(String, FaderPortRGB)] = [
            ("红", .red), ("琥珀", .amber), ("绿", .green), ("青", .cyan),
            ("蓝", .blue), ("紫红", .magenta), ("白", .white)
        ]
    }
#endif
