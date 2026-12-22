import QtQuick
import GeoControls 1.0

CustomSlider {
    // GeoControls dims a disabled gradient to 45% opacity on the dark panel.
    trackGradient: enabled ? null : disabledTrack
    showTrackProgress: true

    Gradient {
        id: disabledTrack
        GradientStop { position: 0; color: Qt.alpha(Theme.textColor, 0.22) }
    }
}
