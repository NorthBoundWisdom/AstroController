#if os(macOS)
    import AppKit
    import ConsoleAppKit
    import SwiftUI

    struct ContentView: View {
        @State var model: AppModel

        var body: some View {
            ConsoleRootContentView(
                model: model,
                naturalPanelSize: SurfacePanelView.naturalSize,
                panel: { SurfacePanelView(model: model) },
                modeSettings: { XTouchOneModeSettingsView(model: model) },
                inspector: { onHeight in ControlInspectorView(model: model, onContentHeight: onHeight) },
                values: { ValueListView(model: model) },
                lights: { LightListView(model: model) },
                capture: { CaptureWorkspace(model: model) }
            )
        }
    }

    struct XTouchOneApplication: App {
        @State private var model = AppModel(persistent: !CommandLine.arguments.contains("--isolated"))
        var body: some Scene {
            WindowGroup("X-Touch One Console") { ContentView(model: model).frame(minWidth: 900, minHeight: 680) }
                .defaultSize(width: 1240, height: 900)
        }
    }

    let arguments = CommandLine.arguments
    if arguments.contains("--startup-smoke") {
        let model = AppModel()
        precondition(model.consoleMode == .mock && model.isConnected && model.workspace.values.count == 3)
        print("X-Touch One startup OK")
        exit(0)
    }

    if arguments.contains("--snapshot") {
        do {
            let model = AppModel(midiAccess: false)
            if arguments.contains("--sample") { model.loadSampleScene() }
            if let flag = arguments.firstIndex(of: "--fader-touch") {
                guard flag + 1 < arguments.count else { throw ConsoleSnapshotError.invalidTouch }
                switch arguments[flag + 1] {
                case "touched": model.act(.touch(true))
                case "released": model.act(.touch(false))
                case "unknown": break
                default: throw ConsoleSnapshotError.invalidTouch
                }
            }
            if arguments.contains("--hardware") { model.setMode(.hardwareListen) }
            if let flag = arguments.firstIndex(of: "--tab"), flag + 1 < arguments.count,
               let tab = ConsoleWorkspaceTab(rawValue: arguments[flag + 1])
            {
                model.tab = tab
            }
            try ConsoleSnapshotRunner.writeSnapshot(arguments: arguments, view: ContentView(model: model))
        } catch {
            FileHandle.standardError.write(Data("snapshot failed: \(error.localizedDescription)\n".utf8))
            exit(1)
        }
        exit(0)
    }

    NSApplication.shared.setActivationPolicy(.regular)
    NSApplication.shared.activate(ignoringOtherApps: true)
    XTouchOneApplication.main()
#else
    import Foundation

    FileHandle.standardError.write(Data("XTouchOneApp needs SwiftUI and runs on macOS only.\n".utf8))
    exit(2)
#endif
