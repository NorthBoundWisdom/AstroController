import QtQuick

// Warm studio obsidian dark palette aligned with the original AstroController
// ConsoleTheme and implementing GeoControls' public Theme.helper contract.
Item {
    visible: false
    readonly property bool dark: true
    readonly property int appearance: 1

    Component.onCompleted: {
        Qt.styleHints.colorScheme = Qt.Dark
    }

    // Core warm studio obsidian surfaces
    readonly property color windowColor: "#141518"
    readonly property color windowTextColor: "#F2F4F8"
    readonly property color baseColor: "#1B1D22"
    readonly property color alternateBaseColor: "#22252C"
    readonly property color textColor: "#F2F4F8"
    readonly property color placeholderTextColor: "#8E96A4"
    readonly property color disabledTextColor: "#5E6573"

    // Depth & borders
    readonly property color lightColor: "#2A2E37"
    readonly property color midlightColor: "#262A33"
    readonly property color midColor: "#3A3F4B"
    readonly property color darkColor: "#111215"
    readonly property color shadowColor: "#B0000000"

    // Console accents (teal-mint studio highlight)
    readonly property color accentColor: "#3FD5B8"
    readonly property color linkColor: "#3FD5B8"
    readonly property color highlightColor: "#3FD5B8"
    readonly property color highlightedTextColor: "#0C1116"

    // Interactive button surfaces
    readonly property color buttonColor: "#252932"
    readonly property color buttonTextColor: "#EDF0F5"
    readonly property color buttonHoveredColor: "#2F3440"
    readonly property color buttonPressedColor: "#1E222A"
    readonly property color buttonDisabledColor: "#191B20"

    // Semantic chrome surfaces
    readonly property color dividerColor: "#2E323B"
    readonly property color railSurfaceColor: "#181A1F"
    readonly property color inputSurfaceColor: "#14161A"
    readonly property color pageSurfaceColor: "#141518"
    readonly property color contentSurfaceColor: "#1B1D22"
    readonly property color popupSurfaceColor: "#1B1D22"
    readonly property color toolbarSurfaceColor: "#181A1F"
    readonly property color viewerToolbarColor: "#181A1F"

    readonly property color actionButtonColor: "#252932"
    readonly property color actionButtonHoveredColor: "#2F3440"
    readonly property color actionButtonPressedColor: "#1E222A"
    readonly property color actionButtonBorderColor: "#3A3F4B"

    // Status indicators
    readonly property color infoColor: "#3B82F6"
    readonly property color successColor: "#22C55E"
    readonly property color warningColor: "#F59E0B"
    readonly property color errorColor: "#EF4444"

    readonly property color selectedBorderColor: "#3FD5B8"
    readonly property color selectedSecondaryBorderColor: "#5E6573"
    readonly property color splitHandleColor: "#2E323B"

    readonly property font appFont: Qt.font({ family: Qt.application.font.family, pixelSize: 14 })
    readonly property font monoFont: Qt.font({ family: "Menlo", pixelSize: 13 })
}
