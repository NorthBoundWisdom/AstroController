#if os(macOS)
    import ConsoleWorkspace
    import SwiftUI

    /// Unified dark console palette shared by all AstroController desktop apps.
    public enum ConsoleTheme {
        public static let background = Color(red: 0.055, green: 0.06, blue: 0.072)
        public static let surface = Color.white.opacity(0.045)
        public static let stroke = Color.white.opacity(0.08)
        public static let ring = Color(red: 1.0, green: 0.62, blue: 0.16)
        public static let value = Color(red: 0.25, green: 0.82, blue: 0.78)
        public static let touch = Color(red: 0.98, green: 0.82, blue: 0.3)
        public static let observed = Color(red: 0.62, green: 0.72, blue: 1.0)
        public static let selection = Color(red: 0.42, green: 0.62, blue: 1.0)
        public static let accentBlue = Color(red: 0.16, green: 0.56, blue: 0.96)
    }

    public enum BarMetrics {
        public static let height: CGFloat = 28
        public static let radius: CGFloat = 7
        public static let segmentInset: CGFloat = 3
    }

    /// Flat button for the mode strip and header. A tint marks the one action that matters now.
    public struct BarButtonStyle: ButtonStyle {
        public var tint: Color?
        @Environment(\.isEnabled) private var isEnabled

        public init(tint: Color? = nil) { self.tint = tint }

        public func makeBody(configuration: Configuration) -> some View {
            configuration.label
                .font(.callout)
                .lineLimit(1)
                .padding(.horizontal, 10)
                .frame(height: BarMetrics.height)
                .foregroundStyle(tint == nil ? Color.primary.opacity(0.9) : Color.black)
                .background(tint ?? Color.white.opacity(0.1), in: RoundedRectangle(cornerRadius: BarMetrics.radius))
                .opacity(!isEnabled ? 0.4 : configuration.isPressed ? 0.7 : 1)
                .contentShape(Rectangle())
        }
    }

    public struct PanelStyle: ViewModifier {
        public var padding: CGFloat

        public init(padding: CGFloat = 14) { self.padding = padding }

        public func body(content: Content) -> some View {
            content
                .padding(padding)
                .frame(maxWidth: .infinity, alignment: .leading)
                .background(ConsoleTheme.surface, in: RoundedRectangle(cornerRadius: 12))
                .overlay { RoundedRectangle(cornerRadius: 12).stroke(ConsoleTheme.stroke) }
        }
    }

    extension View {
        public func panelStyle(padding: CGFloat = 14) -> some View { modifier(PanelStyle(padding: padding)) }

        /// A darker block inside a panel, for one group of related rows.
        public func insetStyle(padding: CGFloat = 10) -> some View {
            self.padding(padding)
                .frame(maxWidth: .infinity, alignment: .leading)
                .background(Color.black.opacity(0.18), in: RoundedRectangle(cornerRadius: 8))
        }
    }

    /// A vertical scroll view that shows when substantial content lies outside the viewport:
    /// tiny 1-line overflows never trigger a blocking chip; when more content is hidden below,
    /// a subtle bottom-trailing pill scrolls smoothly to the end without obscuring text.
    public struct OverflowScrollView<Content: View>: View {
        public var onContentHeight: (CGFloat) -> Void
        @ViewBuilder public var content: Content
        @State private var frame = CGRect.zero
        @State private var viewport: CGFloat = 0

        private static var bottomID: String { "overflow.bottom" }

        public init(onContentHeight: @escaping (CGFloat) -> Void = { _ in }, @ViewBuilder content: () -> Content) {
            self.onContentHeight = onContentHeight
            self.content = content()
        }

        public var body: some View {
            let hiddenAbove = -frame.minY > 8
            let overflowBelow = frame.maxY - viewport
            let fadeBelow = overflowBelow > 16
            let showMoreChip = overflowBelow > 36
            ScrollViewReader { proxy in
                ScrollView {
                    VStack(spacing: 0) {
                        content
                        Color.clear.frame(height: 0).id(Self.bottomID)
                    }
                    .onGeometryChange(for: CGRect.self, of: overflowContentFrame) { value in
                        frame = value
                        onContentHeight(value.height)
                    }
                }
                .coordinateSpace(.named(overflowSpace))
                .onGeometryChange(for: CGFloat.self, of: overflowViewportHeight) { viewport = $0 }
                .mask {
                    VStack(spacing: 0) {
                        LinearGradient(
                            colors: [.black.opacity(hiddenAbove ? 0 : 1), .black], startPoint: .top, endPoint: .bottom
                        ).frame(height: 10)
                        Color.black
                        LinearGradient(
                            colors: [.black, .black.opacity(fadeBelow ? 0.3 : 1)], startPoint: .top, endPoint: .bottom
                        ).frame(height: 16)
                    }
                }
                .overlay(alignment: .bottomTrailing) {
                    if showMoreChip {
                        Button {
                            withAnimation(.snappy) { proxy.scrollTo(Self.bottomID, anchor: .bottom) }
                        } label: {
                            Label("更多", systemImage: "chevron.down")
                                .font(.caption2.bold())
                                .padding(.horizontal, 8).padding(.vertical, 3)
                                .foregroundStyle(ConsoleTheme.value)
                                .background(.ultraThinMaterial, in: Capsule())
                                .overlay { Capsule().strokeBorder(ConsoleTheme.value.opacity(0.45), lineWidth: 0.8) }
                                .shadow(color: .black.opacity(0.35), radius: 3, y: 1)
                        }
                        .buttonStyle(.plain)
                        .padding(.trailing, 6)
                        .padding(.bottom, 4)
                        .help("下面还有内容，点击滚动到底部")
                        .transition(.opacity)
                        .accessibilityIdentifier("overflow.more")
                    }
                }
                .animation(.easeOut(duration: 0.15), value: showMoreChip)
            }
        }
    }

    private let overflowSpace = "overflow.scroll"
    private func overflowContentFrame(_ geometry: GeometryProxy) -> CGRect { geometry.frame(in: .named(overflowSpace)) }
    private func overflowViewportHeight(_ geometry: GeometryProxy) -> CGFloat { geometry.size.height }

    public struct SectionTitle: View {
        public let title: String
        public let icon: String

        public init(_ title: String, icon: String) {
            self.title = title
            self.icon = icon
        }

        public var body: some View {
            Label(title, systemImage: icon).font(.caption.bold()).foregroundStyle(.secondary).tracking(0.8)
        }
    }

    public struct Readout: View {
        public let title: String
        public let value: String
        public var color: Color

        public init(title: String, value: String, color: Color = ConsoleTheme.value) {
            self.title = title
            self.value = value
            self.color = color
        }

        public var body: some View {
            VStack(alignment: .leading, spacing: 2) {
                Text(title).font(.caption2).foregroundStyle(.secondary)
                Text(value).font(.system(.title3, design: .monospaced).bold()).foregroundStyle(color)
            }
        }
    }

    public struct ValueRow<Content: View>: View {
        public let badge: String
        public let title: String
        public let selected: Bool
        public let onSelect: () -> Void
        @ViewBuilder public var content: Content

        public init(
            badge: String, title: String, selected: Bool, onSelect: @escaping () -> Void,
            @ViewBuilder content: () -> Content
        ) {
            self.badge = badge
            self.title = title
            self.selected = selected
            self.onSelect = onSelect
            self.content = content()
        }

        public var body: some View {
            HStack(spacing: 10) {
                Text(badge).font(.system(size: 10, weight: .bold, design: .monospaced))
                    .padding(.horizontal, 6).padding(.vertical, 2)
                    .background(
                        selected ? ConsoleTheme.selection.opacity(0.35) : Color.white.opacity(0.08),
                        in: RoundedRectangle(cornerRadius: 4)
                    )
                Text(title).font(.callout).frame(width: 78, alignment: .leading)
                content
            }
            .frame(minHeight: 24)
            .contentShape(Rectangle())
            .onTapGesture(perform: onSelect)
        }
    }

    public struct ValueText: View {
        public let text: String
        public var color: Color

        public init(text: String, color: Color = ConsoleTheme.value) {
            self.text = text
            self.color = color
        }

        public var body: some View {
            Text(text).font(.system(.callout, design: .monospaced).weight(.medium)).foregroundStyle(color)
                .frame(width: 56, alignment: .trailing)
        }
    }

    extension ConsoleControlColor {
        public var title: String {
            switch self {
            case .red: "红"
            case .orange: "橙"
            case .yellow: "黄"
            case .green: "绿"
            case .cyan: "青"
            case .blue: "蓝"
            case .purple: "紫"
            case .gray: "灰"
            }
        }

        public var color: Color {
            switch self {
            case .red: Color(red: 0.95, green: 0.34, blue: 0.32)
            case .orange: Color(red: 1.0, green: 0.58, blue: 0.22)
            case .yellow: Color(red: 0.98, green: 0.82, blue: 0.28)
            case .green: Color(red: 0.34, green: 0.84, blue: 0.48)
            case .cyan: ConsoleTheme.value
            case .blue: ConsoleTheme.selection
            case .purple: Color(red: 0.72, green: 0.54, blue: 0.98)
            case .gray: Color(white: 0.62)
            }
        }
    }
#endif
