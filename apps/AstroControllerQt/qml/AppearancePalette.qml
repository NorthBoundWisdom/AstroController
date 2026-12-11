import QtQuick

// Warm studio charcoal dark palette aligned with the original AstroController
// ConsoleTheme and implementing GeoControls' public Theme.helper contract.
Item {
    visible: false
    readonly property bool dark: true
    readonly property int appearance: 1

    Component.onCompleted: {
        Qt.styleHints.colorScheme = Qt.Dark
    }

    // Core warm matte studio charcoal surfaces (zero cool blue cast)
    readonly property color windowColor: "#141312"
    readonly property color windowTextColor: "#F3F1EC"
    readonly property color baseColor: "#1D1C1A"
    readonly property color alternateBaseColor: "#242320"
    readonly property color textColor: "#F3F1EC"
    readonly property color placeholderTextColor: "#9C988F"
    readonly property color disabledTextColor: "#6B6760"

    // Depth & borders
    readonly property color lightColor: "#2E2C29"
    readonly property color midlightColor: "#282623"
    readonly property color midColor: "#3E3B36"
    readonly property color darkColor: "#0F0E0D"
    readonly property color shadowColor: "#B0000000"

    // Console accents (teal-mint value readout + warm studio contrast)
    readonly property color accentColor: "#3FD5B8"
    readonly property color linkColor: "#3FD5B8"
    readonly property color highlightColor: "#3FD5B8"
    readonly property color highlightedTextColor: "#12110F"

    // Interactive button surfaces
    readonly property color buttonColor: "#272522"
    readonly property color buttonTextColor: "#ECEAE4"
    readonly property color buttonHoveredColor: "#32302B"
    readonly property color buttonPressedColor: "#1F1E1B"
    readonly property color buttonDisabledColor: "#1A1917"

    // Semantic chrome surfaces
    readonly property color dividerColor: "#312F2B"
    readonly property color railSurfaceColor: "#181715"
    readonly property color inputSurfaceColor: "#151412"
    readonly property color pageSurfaceColor: "#141312"
    readonly property color contentSurfaceColor: "#1D1C1A"
    readonly property color popupSurfaceColor: "#1D1C1A"
    readonly property color toolbarSurfaceColor: "#181715"
    readonly property color viewerToolbarColor: "#181715"

    readonly property color actionButtonColor: "#272522"
    readonly property color actionButtonHoveredColor: "#32302B"
    readonly property color actionButtonPressedColor: "#1F1E1B"
    readonly property color actionButtonBorderColor: "#3E3B36"

    // Status indicators
    readonly property color infoColor: "#4A84F0"
    readonly property color successColor: "#22C55E"
    readonly property color warningColor: "#F5A623"
    readonly property color errorColor: "#EF4444"

    readonly property color selectedBorderColor: "#3FD5B8"
    readonly property color selectedSecondaryBorderColor: "#6B6760"
    readonly property color splitHandleColor: "#312F2B"

    readonly property font appFont: Qt.font({ family: Qt.application.font.family, pixelSize: 14 })
    readonly property font monoFont: Qt.font({ family: "Menlo", pixelSize: 13 })
}
