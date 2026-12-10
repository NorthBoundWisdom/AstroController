#if os(macOS)
    import ConsoleAppKit
    import FaderPortAdapter
    import SwiftUI

    /// FaderPort-specific mode settings card hosted inside ConsoleConnectionSettingsView.
    struct FaderPortModeSettingsView: View {
        let model: AppModel

        var body: some View {
            VStack(alignment: .leading, spacing: 8) {
                SectionTitle("设备模式", icon: "dial.medium")
                Picker("模式", selection: Binding(get: { model.mode }, set: { model.configure(mode: $0) })) {
                    ForEach(FaderPortMIDIMode.allCases, id: \.self) { Text($0.rawValue).tag($0) }
                }
                .pickerStyle(.segmented).labelsHidden().accessibilityIdentifier("settings.mode")
                Text("Native（Studio One 原生）与 MCU 均固定使用通道 1；Native 模式下通道 2–4 用于 8 个 RGB 按键的颜色。应用不会切换设备的开机模式。")
                    .font(.caption2).foregroundStyle(.secondary)
            }
            .panelStyle()
        }
    }
#endif
