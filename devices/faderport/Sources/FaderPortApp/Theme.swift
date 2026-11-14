#if os(macOS)
import FaderPortAdapter
import FaderPortPanel
import SwiftUI

/// The same palette and chrome as the XTouchOneDev, XTouchCompactDev and BCR2000Dev consoles.
enum Theme {
    static let background = Color(red: 0.055, green: 0.06, blue: 0.072)
    static let surface = Color.white.opacity(0.045)
    static let stroke = Color.white.opacity(0.08)
    static let ring = Color(red: 1.0, green: 0.62, blue: 0.16)
    static let value = Color(red: 0.25, green: 0.82, blue: 0.78)
    static let touch = Color(red: 0.98, green: 0.82, blue: 0.3)
    static let observed = Color(red: 0.62, green: 0.72, blue: 1.0)
    static let selection = Color(red: 0.42, green: 0.62, blue: 1.0)
    static let presonusBlue = Color(red: 0.16, green: 0.56, blue: 0.96)

    static func led(_ light: FaderPortPanelLight, rgb: FaderPortRGB? = nil) -> Color {
        if light == .rgb, let rgb {
            let r = Double(rgb.red) / 127.0
            let g = Double(rgb.green) / 127.0
            let b = Double(rgb.blue) / 127.0
            if r + g + b > 0 { return Color(red: r, green: g, blue: b) }
            return Color(white: 0.35)
        }
        switch light {
        case .amber: return Color(red: 1.0, green: 0.78, blue: 0.25)
        case .green: return Color(red: 0.32, green: 0.92, blue: 0.44)
        case .red: return Color(red: 1.0, green: 0.27, blue: 0.22)
        case .blue: return Color(red: 0.28, green: 0.76, blue: 1.0)
        case .white: return Color(white: 0.95)
        case .rgb: return Color(red: 0.30, green: 0.78, blue: 1.0)
        }
    }
}

enum BarMetrics {
    static let height: CGFloat = 28
    static let radius: CGFloat = 7
    static let segmentInset: CGFloat = 3
}

/// Flat button for the mode strip and header. A tint marks the one action that matters now.
struct BarButtonStyle: ButtonStyle {
    var tint: Color?
    @Environment(\.isEnabled) private var isEnabled

    func makeBody(configuration: Configuration) -> some View {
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

struct PanelStyle: ViewModifier {
    var padding: CGFloat = 14

    func body(content: Content) -> some View {
        content
            .padding(padding)
            .frame(maxWidth: .infinity, alignment: .leading)
            .background(Theme.surface, in: RoundedRectangle(cornerRadius: 12))
            .overlay { RoundedRectangle(cornerRadius: 12).stroke(Theme.stroke) }
    }
}

extension View {
    func panelStyle(padding: CGFloat = 14) -> some View { modifier(PanelStyle(padding: padding)) }
}

extension View {
    /// A darker block inside a panel, for one group of related rows.
    func insetStyle(padding: CGFloat = 10) -> some View {
        self.padding(padding)
            .frame(maxWidth: .infinity, alignment: .leading)
            .background(Color.black.opacity(0.18), in: RoundedRectangle(cornerRadius: 8))
    }
}

/// A vertical scroll view that shows when substantial content lies outside the viewport:
/// tiny 1-line overflows never trigger a blocking chip; when more content is hidden below,
/// a subtle bottom-trailing pill scrolls smoothly to the end without obscuring text.
struct OverflowScrollView<Content: View>: View {
    var onContentHeight: (CGFloat) -> Void = { _ in }
    @ViewBuilder var content: Content
    @State private var frame = CGRect.zero
    @State private var viewport: CGFloat = 0

    private static var bottomID: String { "overflow.bottom" }

    var body: some View {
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
                            .foregroundStyle(Theme.value)
                            .background(.ultraThinMaterial, in: Capsule())
                            .overlay { Capsule().strokeBorder(Theme.value.opacity(0.45), lineWidth: 0.8) }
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

struct SectionTitle: View {
    let title: String
    let icon: String

    init(_ title: String, icon: String) {
        self.title = title
        self.icon = icon
    }

    var body: some View {
        Label(title, systemImage: icon).font(.caption.bold()).foregroundStyle(.secondary).tracking(0.8)
    }
}

struct Readout: View {
    let title: String
    let value: String
    var color = Theme.value

    var body: some View {
        VStack(alignment: .leading, spacing: 2) {
            Text(title).font(.caption2).foregroundStyle(.secondary)
            Text(value).font(.system(.title3, design: .monospaced).bold()).foregroundStyle(color)
        }
    }
}
#endif
