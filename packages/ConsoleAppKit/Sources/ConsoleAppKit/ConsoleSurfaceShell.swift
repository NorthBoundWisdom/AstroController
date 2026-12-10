#if os(macOS)
    import AppKit
    import Combine
    import SwiftUI

    /// Responsive two-pane layout: hardware panel on the left (or top when tall/narrow) + side panel.
    public struct ConsoleSurfaceArea<Panel: View, Side: View>: View {
        public let naturalSize: CGSize
        @ViewBuilder public var panel: () -> Panel
        @ViewBuilder public var side: () -> Side

        private static var padding: CGFloat { 18 }
        private static var gap: CGFloat { 16 }
        private static var minSideWidth: CGFloat { 400 }
        private static var maxSideWidth: CGFloat { 760 }
        private static var minSideHeight: CGFloat { 460 }
        private static var scaleRange: ClosedRange<CGFloat> { 0.5 ... 1.5 }

        public struct Plan: Equatable {
            public var stacked: Bool
            public var scale: CGFloat
            public var side: CGSize
        }

        public init(
            naturalSize: CGSize,
            @ViewBuilder panel: @escaping () -> Panel,
            @ViewBuilder side: @escaping () -> Side
        ) {
            self.naturalSize = naturalSize
            self.panel = panel
            self.side = side
        }

        public static func plan(natural: CGSize, in size: CGSize) -> Plan {
            let width = max(size.width - padding * 2, 0), height = max(size.height - padding * 2, 0)
            let beside = min(height / natural.height, (width - gap - minSideWidth) / natural.width)
            let below = min(width / natural.width, (height - gap - minSideHeight) / natural.height)
            let stacked = min(below, scaleRange.upperBound) > min(beside, scaleRange.upperBound) * 1.1
            let scale = min(max(stacked ? below : beside, scaleRange.lowerBound), scaleRange.upperBound)
            let side =
                stacked
                    ? CGSize(
                        width: min(width, max(natural.width * scale, maxSideWidth)),
                        height: max(height - gap - natural.height * scale, minSideHeight)
                    )
                    : CGSize(
                        width: min(max(width - gap - natural.width * scale, minSideWidth), maxSideWidth),
                        height: height
                    )
            return Plan(stacked: stacked, scale: scale, side: side)
        }

        public var body: some View {
            GeometryReader { proxy in
                let plan = Self.plan(natural: naturalSize, in: proxy.size)
                let layout =
                    plan.stacked
                        ? AnyLayout(VStackLayout(spacing: Self.gap))
                        : AnyLayout(HStackLayout(alignment: .top, spacing: Self.gap))
                layout {
                    panel()
                        .scaleEffect(plan.scale, anchor: .topLeading)
                        .frame(
                            width: naturalSize.width * plan.scale, height: naturalSize.height * plan.scale,
                            alignment: .topLeading
                        )
                    side()
                        .frame(width: plan.side.width, height: plan.side.height)
                }
                .padding(Self.padding)
                .frame(width: proxy.size.width, height: proxy.size.height, alignment: .top)
                .clipped()
                .animation(.snappy(duration: 0.2), value: plan.stacked)
            }
        }
    }

    /// Draggable top/bottom split side panel hosting the device inspector and shared workspace tabs.
    public struct ConsoleSidePanel<Inspector: View, Tabs: View>: View {
        @ViewBuilder public var inspector: (@escaping (CGFloat) -> Void) -> Inspector
        @ViewBuilder public var tabs: () -> Tabs
        @AppStorage("sidePanel.inspectorFraction") private var fraction = 0.54
        @State private var dragStart: Double?
        @State private var hovering = false
        @State private var inspectorHeight: CGFloat = .infinity

        private static var handleHeight: CGFloat { 17 }
        private static var minPane: CGFloat { 120 }

        public init(
            @ViewBuilder inspector: @escaping (@escaping (CGFloat) -> Void) -> Inspector,
            @ViewBuilder tabs: @escaping () -> Tabs
        ) {
            self.inspector = inspector
            self.tabs = tabs
        }

        public var body: some View {
            GeometryReader { proxy in
                let available = max(proxy.size.height - Self.handleHeight, 1)
                let minPane = min(Self.minPane, available / 2)
                let split = min(max(available * fraction, minPane), available - minPane)
                let top = min(split, max(inspectorHeight, 1))
                VStack(spacing: 0) {
                    inspector({ inspectorHeight = $0 }).frame(height: top).clipped()
                    handle(top: top, available: available, minPane: minPane)
                    tabs().padding(.top, 4).frame(height: available - top).clipped()
                }
            }
            .panelStyle()
        }

        private func handle(top: CGFloat, available: CGFloat, minPane: CGFloat) -> some View {
            let active = hovering || dragStart != nil
            return ZStack {
                Rectangle().fill(ConsoleTheme.stroke).frame(height: 1)
                Capsule().fill(active ? ConsoleTheme.selection : Color(white: 0.4)).frame(width: 40, height: 4)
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

    public struct ConsoleWorkspaceTabsView<Host: ConsoleAppHost, Values: View, Lights: View, Capture: View>: View {
        public let model: Host
        @ViewBuilder public var values: () -> Values
        @ViewBuilder public var lights: () -> Lights
        @ViewBuilder public var capture: () -> Capture

        public init(
            model: Host,
            @ViewBuilder values: @escaping () -> Values,
            @ViewBuilder lights: @escaping () -> Lights,
            @ViewBuilder capture: @escaping () -> Capture
        ) {
            self.model = model
            self.values = values
            self.lights = lights
            self.capture = capture
        }

        public var body: some View {
            VStack(alignment: .leading, spacing: 12) {
                ViewThatFits(in: .horizontal) {
                    tabPicker.pickerStyle(.segmented)
                    tabPicker.pickerStyle(.menu)
                }
                .labelsHidden().accessibilityIdentifier("workspace.selection")
                switch model.tab {
                case .values: values()
                case .lights: lights()
                case .monitor: ConsoleMIDIMonitorView(model: model)
                case .parameters: ConsoleParametersWorkspace(model: model)
                case .organize: ConsoleOrganizeWorkspace(model: model)
                case .agents: ConsoleAgentsWorkspace(model: model)
                case .capture: capture()
                }
            }
        }

        private var tabPicker: some View {
            Picker("工作区", selection: Binding(get: { model.tab }, set: { model.tab = $0 })) {
                ForEach(ConsoleWorkspaceTab.allCases) { Label($0.title, systemImage: $0.systemImage).tag($0) }
            }
        }
    }

    public struct ConsoleMIDIMonitorView<Host: ConsoleAppHost>: View {
        public let model: Host

        public init(model: Host) { self.model = model }

        public var body: some View {
            let entries = model.monitorEntries
            VStack(alignment: .leading, spacing: 6) {
                Text("最近 \(model.monitorLogLimit) 条：IN 是设备发来的报文，OUT 是会话发出的显示或召回及传输结果。")
                    .font(.caption).foregroundStyle(.secondary)
                ScrollViewReader { proxy in
                    ScrollView {
                        LazyVStack(alignment: .leading, spacing: 2) {
                            ForEach(entries) { entry in
                                HStack(alignment: .firstTextBaseline, spacing: 8) {
                                    Text(entry.kind == .input ? "IN" : entry.kind == .output ? "OUT" : "··")
                                        .foregroundStyle(
                                            entry.kind == .input
                                                ? ConsoleTheme.observed
                                                : entry.kind == .output ? ConsoleTheme.ring : .secondary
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

    public struct ConsoleRootContentView<
        Host: ConsoleAppHost, Panel: View, ModeSettings: View, Inspector: View, Values: View, Lights: View,
        Capture: View
    >: View {
        public let model: Host
        public let naturalPanelSize: CGSize
        @ViewBuilder public var panel: () -> Panel
        @ViewBuilder public var modeSettings: () -> ModeSettings
        @ViewBuilder public var inspector: (@escaping (CGFloat) -> Void) -> Inspector
        @ViewBuilder public var values: () -> Values
        @ViewBuilder public var lights: () -> Lights
        @ViewBuilder public var capture: () -> Capture
        private let clock = Timer.publish(every: 0.35, on: .main, in: .common).autoconnect()

        public init(
            model: Host,
            naturalPanelSize: CGSize,
            @ViewBuilder panel: @escaping () -> Panel,
            @ViewBuilder modeSettings: @escaping () -> ModeSettings,
            @ViewBuilder inspector: @escaping (@escaping (CGFloat) -> Void) -> Inspector,
            @ViewBuilder values: @escaping () -> Values,
            @ViewBuilder lights: @escaping () -> Lights,
            @ViewBuilder capture: @escaping () -> Capture
        ) {
            self.model = model
            self.naturalPanelSize = naturalPanelSize
            self.panel = panel
            self.modeSettings = modeSettings
            self.inspector = inspector
            self.values = values
            self.lights = lights
            self.capture = capture
        }

        public var body: some View {
            VStack(spacing: 0) {
                ConsoleModeBar(model: model)
                ConsoleHeaderBar(model: model, modeSettings: modeSettings)
                Divider()
                ConsoleSurfaceArea(naturalSize: naturalPanelSize, panel: panel) {
                    ConsoleSidePanel(inspector: inspector) {
                        ConsoleWorkspaceTabsView(model: model, values: values, lights: lights, capture: capture)
                    }
                }
            }
            .background(ConsoleTheme.background)
            .preferredColorScheme(.dark)
            .onReceive(clock) { _ in model.tick() }
            .onReceive(NotificationCenter.default.publisher(for: NSApplication.willTerminateNotification)) { _ in
                model.saveWorkspace()
            }
        }
    }

    public enum ConsoleSnapshotError: LocalizedError {
        case missingOutput
        case invalidSize
        case invalidTouch

        public var errorDescription: String? {
            switch self {
            case .missingOutput: "--snapshot requires a PNG output path."
            case .invalidSize:
                "--size requires two positive integers (WIDTHxHEIGHT), up to 8192 per side and 16777216 total points."
            case .invalidTouch: "--fader-touch requires touched, released, or unknown."
            }
        }
    }

    /// Shared off-screen snapshot and startup-smoke driver used by all ConsoleAppKit desktop apps.
    public enum ConsoleSnapshotRunner {
        public static func snapshotSize(arguments: [String]) throws -> NSSize {
            guard let flag = arguments.firstIndex(of: "--size") else { return NSSize(width: 1440, height: 900) }
            guard flag + 1 < arguments.count else { throw ConsoleSnapshotError.invalidSize }
            let parts = arguments[flag + 1].split(separator: "x", omittingEmptySubsequences: false)
            guard parts.count == 2, let width = Int(parts[0]), let height = Int(parts[1]),
                  (1 ... 8192).contains(width), (1 ... 8192).contains(height), width * height <= 16_777_216
            else {
                throw ConsoleSnapshotError.invalidSize
            }
            return NSSize(width: width, height: height)
        }

        @MainActor
        public static func writeSnapshot<Content: View>(arguments: [String], view: Content) throws {
            guard let flag = arguments.firstIndex(of: "--snapshot"), flag + 1 < arguments.count,
                  !arguments[flag + 1].hasPrefix("--")
            else {
                throw ConsoleSnapshotError.missingOutput
            }
            let path = arguments[flag + 1]
            let size = try snapshotSize(arguments: arguments)
            NSApplication.shared.setActivationPolicy(.prohibited)
            let host = NSHostingView(rootView: view.frame(width: size.width, height: size.height))
            let window = NSWindow(
                contentRect: NSRect(origin: NSPoint(x: -20000, y: -20000), size: size), styleMask: [.borderless],
                backing: .buffered, defer: false
            )
            window.appearance = NSAppearance(named: .darkAqua)
            window.contentView = host
            window.orderBack(nil)
            host.layoutSubtreeIfNeeded()
            RunLoop.main.run(until: Date().addingTimeInterval(0.6))
            guard let bitmap = host.bitmapImageRepForCachingDisplay(in: host.bounds) else {
                throw CocoaError(.fileWriteUnknown)
            }
            host.cacheDisplay(in: host.bounds, to: bitmap)
            guard let png = bitmap.representation(using: .png, properties: [:]) else {
                throw CocoaError(.fileWriteUnknown)
            }
            try png.write(to: URL(fileURLWithPath: path))
        }
    }
#endif
