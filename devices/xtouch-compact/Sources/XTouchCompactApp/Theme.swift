#if os(macOS)
    import ConsoleAppKit
    import SwiftUI
    import XTouchCompactCore

    enum Theme {
        static let background = ConsoleTheme.background
        static let surface = ConsoleTheme.surface
        static let stroke = ConsoleTheme.stroke
        static let chassisTop = Color(red: 0.15, green: 0.155, blue: 0.17)
        static let chassisBottom = Color(red: 0.085, green: 0.09, blue: 0.105)
        static let slot = Color.black.opacity(0.55)
        /// Encoder ring LEDs.
        static let ring = ConsoleTheme.ring
        /// Button LEDs.
        static let led = Color(red: 1.0, green: 0.27, blue: 0.2)
        static let ledOff = Color.white.opacity(0.09)
        static let value = ConsoleTheme.value
        static let touch = ConsoleTheme.touch
        static let observed = ConsoleTheme.observed
        static let selection = ConsoleTheme.selection

        /// Parameter color tags; saturated enough to read as a thin strip on the dark chassis.
        static func tag(_ color: ParameterColor) -> Color {
            switch color {
            case .red: Color(red: 0.94, green: 0.33, blue: 0.31)
            case .orange: Color(red: 0.98, green: 0.58, blue: 0.22)
            case .yellow: Color(red: 0.95, green: 0.83, blue: 0.27)
            case .green: Color(red: 0.36, green: 0.8, blue: 0.42)
            case .teal: Color(red: 0.24, green: 0.78, blue: 0.76)
            case .blue: Color(red: 0.36, green: 0.58, blue: 0.98)
            case .purple: Color(red: 0.66, green: 0.47, blue: 0.95)
            case .pink: Color(red: 0.95, green: 0.45, blue: 0.7)
            }
        }
    }

    typealias BarMetrics = ConsoleAppKit.BarMetrics
    typealias BarButtonStyle = ConsoleAppKit.BarButtonStyle
    typealias PanelStyle = ConsoleAppKit.PanelStyle
    typealias SectionTitle = ConsoleAppKit.SectionTitle

    /// The virtual panel scales as a whole: every dimension is `base * scale`.
    struct PanelMetrics: Equatable {
        static let naturalSize = CGSize(width: 794, height: 590)
        static let scaleRange: ClosedRange<CGFloat> = 1 ... 1.6

        var scale: CGFloat = 1

        func callAsFunction(_ base: CGFloat) -> CGFloat {
            base * scale
        }
    }

    private struct PanelMetricsKey: EnvironmentKey {
        static let defaultValue = PanelMetrics()
    }

    extension EnvironmentValues {
        var panelMetrics: PanelMetrics {
            get { self[PanelMetricsKey.self] }
            set { self[PanelMetricsKey.self] = newValue }
        }
    }
#endif
