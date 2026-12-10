#if os(macOS)
    import ConsoleAppKit
    import SwiftUI
    import XTouchOneAdapter

    /// X-Touch One mode & channel settings card hosted inside ConsoleConnectionSettingsView.
    struct XTouchOneModeSettingsView: View {
        let model: AppModel

        var body: some View {
            VStack(alignment: .leading, spacing: 8) {
                SectionTitle("设备模式", icon: "dial.medium")
                Picker("模式", selection: Binding(get: { model.mode }, set: { model.configure(mode: $0) })) {
                    ForEach(XTouchOneMIDIMode.allCases, id: \.self) { Text($0.rawValue).tag($0) }
                }
                .pickerStyle(.segmented).labelsHidden().accessibilityIdentifier("settings.mode")
                Picker("通道", selection: Binding(get: { model.channel }, set: { model.configure(channel: $0) })) {
                    ForEach(UInt8(1) ... 16, id: \.self) { Text("\($0)").tag($0) }
                }
                .accessibilityIdentifier("settings.channel")
                Text("这里只记录你在设备面板上选的模式和通道，应用不会切换设备的模式。")
                    .font(.caption2).foregroundStyle(.secondary)
            }
            .panelStyle()
        }
    }
#endif
