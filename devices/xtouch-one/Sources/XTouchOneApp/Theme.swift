#if os(macOS)
    import ConsoleAppKit
    import SwiftUI
    import XTouchOneAdapter
    import XTouchOnePanel

    /// X-Touch One LED/LCD color mapping on top of shared ConsoleTheme.
    enum Theme {
        static let background = ConsoleTheme.background
        static let surface = ConsoleTheme.surface
        static let stroke = ConsoleTheme.stroke
        static let ring = ConsoleTheme.ring
        static let value = ConsoleTheme.value
        static let touch = ConsoleTheme.touch
        static let observed = ConsoleTheme.observed
        static let selection = ConsoleTheme.selection

        static func led(_ light: XTouchOnePanelLight) -> Color {
            switch light {
            case .amber: Color(red: 1.0, green: 0.78, blue: 0.25)
            case .green: Color(red: 0.36, green: 0.9, blue: 0.42)
            case .red: Color(red: 1.0, green: 0.27, blue: 0.2)
            case .blue: Color(red: 0.3, green: 0.8, blue: 1.0)
            case .white: Color(white: 0.95)
            }
        }

        static func lcd(_ color: XTouchOneLCDColor) -> Color {
            switch color {
            case .black: Color(white: 0.12)
            case .red: Color(red: 0.94, green: 0.33, blue: 0.31)
            case .green: Color(red: 0.36, green: 0.8, blue: 0.42)
            case .yellow: Color(red: 0.95, green: 0.83, blue: 0.27)
            case .blue: Color(red: 0.36, green: 0.58, blue: 0.98)
            case .magenta: Color(red: 0.85, green: 0.4, blue: 0.9)
            case .cyan: Color(red: 0.24, green: 0.78, blue: 0.76)
            case .white: Color(white: 0.92)
            }
        }
    }
#endif
