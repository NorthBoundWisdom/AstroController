#if os(macOS)
    import ConsoleAppKit
    import FaderPortAdapter
    import FaderPortPanel
    import SwiftUI

    /// FaderPort-specific LED/RGB color mapping on top of shared ConsoleTheme.
    enum Theme {
        static let background = ConsoleTheme.background
        static let surface = ConsoleTheme.surface
        static let stroke = ConsoleTheme.stroke
        static let ring = ConsoleTheme.ring
        static let value = ConsoleTheme.value
        static let touch = ConsoleTheme.touch
        static let observed = ConsoleTheme.observed
        static let selection = ConsoleTheme.selection
        static let presonusBlue = ConsoleTheme.accentBlue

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
#endif
