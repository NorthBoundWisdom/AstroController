#if !os(macOS)
    /// ConsoleAppKit provides SwiftUI desktop shell components on macOS.
    /// On non-macOS platforms, use `ConsoleWorkspace` for cross-platform workspace logic.
    public enum ConsoleAppKitPlatform {
        public static let isSupported = false
    }
#endif
