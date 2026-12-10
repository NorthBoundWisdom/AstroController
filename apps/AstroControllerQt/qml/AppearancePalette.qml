import QtQuick

// Implements GeoControls' public Theme.helper contract for AstroController's
// dark pro-audio hardware console aesthetic.
Item {
    visible: false
    readonly property bool dark: true
    readonly property int appearance: 1

    Component.onCompleted: {
        Qt.styleHints.colorScheme = Qt.Dark
    }

    // Core dark pro-audio surfaces
    readonly property color windowColor: "#111419"
    readonly property color windowTextColor: "#E8EDF5"
    readonly property color baseColor: "#181D24"
    readonly property color alternateBaseColor: "#202731"
    readonly property color textColor: "#E8EDF5"
    readonly property color placeholderTextColor: "#8B96A8"
    readonly property color disabledTextColor: "#5A6577"

    // Depth & borders
    readonly property color lightColor: "#2D3644"
    readonly property color midlightColor: "#262F3C"
    readonly property color midColor: "#2D3644"
    readonly property color darkColor: "#0B0E12"
    readonly property color shadowColor: "#A6000000"

    // Console accents
    readonly property color accentColor: "#38BDF8"
    readonly property color linkColor: "#38BDF8"
    readonly property color highlightColor: "#0284C7"
    readonly property color highlightedTextColor: "#FFFFFF"

    // Interactive button surfaces
    readonly property color buttonColor: "#202731"
    readonly property color buttonTextColor: "#E8EDF5"
    readonly property color buttonHoveredColor: "#2A3342"
    readonly property color buttonPressedColor: "#334155"
    readonly property color buttonDisabledColor: "#161B22"

    // Semantic chrome surfaces
    readonly property color dividerColor: "#2D3644"
    readonly property color railSurfaceColor: "#141820"
    readonly property color inputSurfaceColor: "#0F1318"
    readonly property color pageSurfaceColor: "#111419"
    readonly property color contentSurfaceColor: "#181D24"
    readonly property color popupSurfaceColor: "#1B212B"
    readonly property color toolbarSurfaceColor: "#151A22"
    readonly property color viewerToolbarColor: "#151A22"

    readonly property color actionButtonColor: "#202731"
    readonly property color actionButtonHoveredColor: "#2A3342"
    readonly property color actionButtonPressedColor: "#334155"
    readonly property color actionButtonBorderColor: "#2D3644"

    // Status indicators
    readonly property color infoColor: "#38BDF8"
    readonly property color successColor: "#22C55E"
    readonly property color warningColor: "#F59E0B"
    readonly property color errorColor: "#EF4444"

    readonly property color selectedBorderColor: "#38BDF8"
    readonly property color selectedSecondaryBorderColor: "#64748B"
    readonly property color splitHandleColor: "#2D3644"

    readonly property font appFont: Qt.application.font
    readonly property font monoFont: Qt.font({ family: "monospace", pixelSize: 12 })
}
