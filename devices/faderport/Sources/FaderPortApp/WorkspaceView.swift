#if os(macOS)
import AppKit
import FaderPortAdapter
import FaderPortPanel
import SwiftUI

/// The lower half of the side panel: host-side values, key lights and the MIDI monitor.
struct WorkspaceTabsView: View {
    @Bindable var model: AppModel

    var body: some View {
        VStack(alignment: .leading, spacing: 12) {
            ViewThatFits(in: .horizontal) {
                tabPicker.pickerStyle(.segmented)
                tabPicker.pickerStyle(.menu)
            }
            .labelsHidden().accessibilityIdentifier("workspace.selection")
            switch model.tab {
            case .values: ValueListView(model: model)
            case .lights: LightListView(model: model)
            case .monitor: MIDIMonitorView(model: model)
            case .parameters: ParametersWorkspace(model: model)
            case .organize: OrganizeWorkspace(model: model)
            case .agents: AgentsWorkspace(model: model)
            case .capture: CaptureWorkspace(model: model)
            }
        }
    }

    private var tabPicker: some View {
        Picker("工作区", selection: $model.tab) {
            ForEach(WorkspaceTab.allCases) { Label($0.title, systemImage: $0.systemImage).tag($0) }
        }
    }
}

struct SidePanelView: View {
    let model: AppModel
    @AppStorage("sidePanel.inspectorFraction") private var fraction = SidePanelView.defaultFraction
    @State private var dragStart: Double?
    @State private var hovering = false
    @State private var inspectorHeight: CGFloat = .infinity

    private static let defaultFraction = 0.54
    private static let handleHeight: CGFloat = 17
    private static let minPane: CGFloat = 120

    var body: some View {
        GeometryReader { proxy in
            let available = max(proxy.size.height - Self.handleHeight, 1)
            let minPane = min(Self.minPane, available / 2)
            let split = min(max(available * fraction, minPane), available - minPane)
            let top = min(split, max(inspectorHeight, 1))
            VStack(spacing: 0) {
                ControlInspectorView(model: model, onContentHeight: { inspectorHeight = $0 }).frame(height: top)
                    .clipped()
                handle(top: top, available: available, minPane: minPane)
                WorkspaceTabsView(model: model).padding(.top, 4).frame(height: available - top).clipped()
            }
        }
        .panelStyle()
    }

    private func handle(top: CGFloat, available: CGFloat, minPane: CGFloat) -> some View {
        let active = hovering || dragStart != nil
        return ZStack {
            Rectangle().fill(Theme.stroke).frame(height: 1)
            Capsule().fill(active ? Theme.selection : Color(white: 0.4)).frame(width: 40, height: 4)
                .padding(.horizontal, 6).background(Color(red: 0.1, green: 0.105, blue: 0.118))
        }
        .frame(maxWidth: .infinity).frame(height: Self.handleHeight)
        .contentShape(Rectangle())
        .onHover(perform: setDividerHover)
        .onDisappear { setDividerHover(false) }
        .gesture(
            DragGesture(minimumDistance: 1, coordinateSpace: .global)
                .onChanged { drag in
                    let start = dragStart ?? top
                    dragStart = start
                    fraction = min(max(start + drag.translation.height, minPane), available - minPane) / available
                }
                .onEnded { _ in dragStart = nil }
        )
        .onTapGesture(count: 2) {
            fraction = min(max(inspectorHeight, minPane), available - minPane) / available
        }
        .help("拖动调整上下两部分的高度，双击让上半部分正好容纳内容")
        .accessibilityIdentifier("sidePanel.divider")
    }

    private func setDividerHover(_ inside: Bool) {
        guard hovering != inside else { return }
        hovering = inside
        if inside { NSCursor.resizeUpDown.push() } else { NSCursor.pop() }
    }
}

private struct ValueRow<Content: View>: View {
    let badge: String
    let title: String
    let selected: Bool
    let onSelect: () -> Void
    @ViewBuilder var content: Content

    var body: some View {
        HStack(spacing: 10) {
            Text(badge).font(.system(size: 10, weight: .bold, design: .monospaced))
                .padding(.horizontal, 6).padding(.vertical, 2)
                .background(
                    selected ? Theme.selection.opacity(0.35) : Color.white.opacity(0.08),
                    in: RoundedRectangle(cornerRadius: 4))
            Text(title).font(.callout).frame(width: 78, alignment: .leading)
            content
        }
        .frame(minHeight: 24)
        .contentShape(Rectangle())
        .onTapGesture(perform: onSelect)
    }
}

private struct ValueText: View {
    let text: String
    var color = Theme.value
    var body: some View {
        Text(text).font(.system(.callout, design: .monospaced).weight(.medium)).foregroundStyle(color)
            .frame(width: 56, alignment: .trailing)
    }
}

private struct ValueListView: View {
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
                        ValueText(text: model.console.faderPosition.map { String($0) } ?? "—", color: Theme.observed)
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
                        Text(model.console.pressed.isEmpty ? "无" : model.console.pressed.sorted().joined(separator: ", "))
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
        .padding(10)
        .frame(maxWidth: .infinity, alignment: .leading)
        .background(Color.black.opacity(0.18), in: RoundedRectangle(cornerRadius: 8))
    }
}

private struct LightListView: View {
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
                        Picker("", selection: Binding(get: { state }, set: { model.show(.buttonLED(key.button, $0)) }))
                        {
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

private struct MIDIMonitorView: View {
    let model: AppModel

    var body: some View {
        let entries = model.console.log
        VStack(alignment: .leading, spacing: 6) {
            Text("最近 \(FaderPortConsole.logLimit) 条：IN 是设备发来的报文，OUT 是会话发出的显示或召回及传输结果。")
                .font(.caption).foregroundStyle(.secondary)
            ScrollViewReader { proxy in
                ScrollView {
                    LazyVStack(alignment: .leading, spacing: 2) {
                        ForEach(entries) { entry in
                            HStack(alignment: .firstTextBaseline, spacing: 8) {
                                Text(entry.kind == .input ? "IN" : entry.kind == .output ? "OUT" : "··")
                                    .foregroundStyle(
                                        entry.kind == .input
                                            ? Theme.observed : entry.kind == .output ? Theme.ring : .secondary
                                    )
                                    .frame(width: 26, alignment: .leading)
                                Text(
                                    entry.bytes.prefix(6).map { String(format: "%02X", $0) }.joined(separator: " ")
                                        + (entry.bytes.count > 6 ? " …" : "")
                                )
                                .frame(width: 128, alignment: .leading)
                                Text(entry.text).lineLimit(1)
                            }
                            .font(.system(size: 11, design: .monospaced))
                            .id(entry.id)
                        }
                    }
                    .frame(maxWidth: .infinity, alignment: .leading)
                }
                .onChange(of: entries.last?.id) { _, last in
                    if let last { proxy.scrollTo(last, anchor: .bottom) }
                }
            }
            .padding(8)
            .background(Color.black.opacity(0.25), in: RoundedRectangle(cornerRadius: 8))
        }
        .accessibilityIdentifier("monitor")
    }
}
#endif
