#if os(macOS)
    import ConsoleAppKit
    import SwiftUI
    import XTouchOneAdapter
    import XTouchOnePanel

    /// Sliders here are software writes through the display path. Inputs are read-only readouts.
    struct ValueListView: View {
        @Bindable var model: AppModel

        var body: some View {
            OverflowScrollView {
                VStack(alignment: .leading, spacing: 12) {
                    Text(
                        model.link == .mock
                            ? "模拟设备的显示值。滑块是软件写入：经会话排队、过门禁后送到模拟设备。"
                            : "滑块是软件写入。只监听时全部被拒绝；允许发送后经限速和最终门禁写到设备。"
                    )
                    .font(.caption).foregroundStyle(.secondary)
                    group("显示") {
                        ValueRow(
                            badge: "RING", title: "灯环", selected: model.selection == .encoder,
                            onSelect: { model.selection = .encoder }
                        ) {
                            slider(model.console.shown.encoderRing, id: "values.ring") { model.show(.encoderRing($0)) }
                            ValueText(text: model.console.shown.encoderRing.map { String($0) } ?? "—")
                        }
                        ValueRow(
                            badge: "MTR", title: "电平表", selected: model.selection == .meter,
                            onSelect: { model.selection = .meter }
                        ) {
                            slider(model.console.shown.meter, id: "values.meter") { model.show(.meter($0)) }
                            ValueText(text: model.console.shown.meter.map { String($0) } ?? "—")
                        }
                        ValueRow(
                            badge: "LCD", title: "液晶屏", selected: model.selection == .lcd,
                            onSelect: { model.selection = .lcd }
                        ) {
                            TextField("上行", text: $model.lcdUpper).accessibilityIdentifier("values.lcdUpper")
                            TextField("下行", text: $model.lcdLower).accessibilityIdentifier("values.lcdLower")
                            Button("写入") { model.showLCD() }.accessibilityIdentifier("values.writeLCD")
                        }
                        ValueRow(
                            badge: "7SEG", title: "数码管", selected: model.selection == .segments,
                            onSelect: { model.selection = .segments }
                        ) {
                            TextField("分配", text: $model.assignment).frame(width: 52).accessibilityIdentifier(
                                "values.assignment"
                            )
                            TextField("计数", text: $model.counter).accessibilityIdentifier("values.counter")
                            Button("写入") { model.showSegments() }.accessibilityIdentifier("values.writeSegments")
                        }
                    }
                    group("输入") {
                        ValueRow(
                            badge: "F", title: "推子", selected: model.selection == .fader,
                            onSelect: { model.selection = .fader }
                        ) {
                            ProgressView(value: Double(model.console.faderPosition ?? 0), total: 127)
                                .tint(Theme.observed)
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
                            Text(model.mode.rawValue.hasSuffix("Rel") ? "相对，每格 ±1" : "绝对 0–127").font(.caption)
                                .foregroundStyle(.secondary)
                            Spacer()
                            ValueText(text: "\(model.console.encoderTicks)", color: Theme.observed)
                        }
                        ValueRow(
                            badge: "JOG", title: "拨轮", selected: model.selection == .jog,
                            onSelect: { model.selection = .jog }
                        ) {
                            Text("相对，每格 ±1").font(.caption).foregroundStyle(.secondary)
                            Spacer()
                            ValueText(text: "\(model.console.jogTicks)", color: Theme.observed).accessibilityIdentifier(
                                "values.jogCount"
                            )
                            Button("清零") { model.resetJog() }
                                .help("清零拨轮累计。允许发送时，同时同步数码管。")
                                .accessibilityIdentifier("values.resetJog")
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

        private func slider(_ value: UInt8?, id: String, onChange: @escaping (UInt8) -> Void) -> some View {
            Slider(value: Binding(get: { Double(value ?? 0) }, set: { onChange(UInt8($0.rounded())) }), in: 0 ... 127)
                .accessibilityIdentifier(id)
        }
    }

    struct LightListView: View {
        let model: AppModel

        var body: some View {
            OverflowScrollView {
                VStack(alignment: .leading, spacing: 4) {
                    Text("每个按键的灯：熄灭、点亮、闪烁。地址与面板按键的对应来自官方贴纸模板，尚未在实机上确认。")
                        .font(.caption).foregroundStyle(.secondary).padding(.bottom, 4)
                    ForEach(XTouchOnePanelLayout.keys) { key in
                        let state = model.console.shown.buttonLEDs[key.address] ?? .off
                        ValueRow(
                            badge: "B\(key.address)", title: key.label, selected: model.selection == .key(key.address),
                            onSelect: { model.selection = .key(key.address) }
                        ) {
                            Spacer()
                            Picker(
                                "",
                                selection: Binding(get: { state }, set: { model.show(.buttonLED(key.button, $0)) })
                            ) {
                                Text("熄灭").tag(XTouchOneButtonLED.off)
                                Text("点亮").tag(XTouchOneButtonLED.on)
                                Text("闪烁").tag(XTouchOneButtonLED.flash)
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
