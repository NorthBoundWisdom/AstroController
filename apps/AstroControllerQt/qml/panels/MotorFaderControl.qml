import QtQuick

Item {
    id: root

    property real position: 0.5
    property real targetPosition: 0.5
    property bool touched: false
    property bool selected: false
    property string label: ""
    property bool compact: false
    property bool showDbScale: true
    property bool showReadout: true
    property color plateColor: "#161920"
    property color plateBorderColor: "#292E38"
    property bool showPlate: true

    signal touchStateChanged(bool isTouched)
    signal valueDragged(real value01)
    signal interacted()

    property bool _dragging: false
    readonly property bool isTouched: touched || _dragging
    readonly property real clampedPos: Math.max(0.0, Math.min(1.0, isFinite(position) ? position : 0.0))
    readonly property real clampedTarget: Math.max(0.0, Math.min(1.0, isFinite(targetPosition) ? targetPosition : clampedPos))
    readonly property bool targetDiffers: Math.abs(clampedTarget - clampedPos) > 0.015

    implicitWidth: compact ? 54 : 84
    implicitHeight: compact ? 226 : 380

    readonly property var dbMarks: [
        { label: "+10", frac: 0.00, unity: false },
        { label: "+5",  frac: 0.12, unity: false },
        { label: "0",   frac: 0.25, unity: true  },
        { label: "-5",  frac: 0.38, unity: false },
        { label: "-10", frac: 0.50, unity: false },
        { label: "-20", frac: 0.64, unity: false },
        { label: "-30", frac: 0.76, unity: false },
        { label: "-40", frac: 0.85, unity: false },
        { label: "-60", frac: 0.93, unity: false },
        { label: "∞",   frac: 1.00, unity: false }
    ]

    function formatDb(v) {
        if (v <= 0.004) {
            return "-∞ dB"
        }
        // Piecewise perceptual fader taper matching Unity at ~0.75
        var db = v >= 0.75
            ? ((v - 0.75) / 0.25) * 10.0
            : -60.0 * Math.pow(1.0 - (v / 0.75), 1.65)
        var sign = db > 0.05 ? "+" : ""
        return sign + db.toFixed(1) + " dB"
    }

    // Channel plate background
    Rectangle {
        visible: root.showPlate
        anchors.fill: parent
        radius: 6
        color: root.plateColor
        border.width: root.selected ? 1.8 : 1
        border.color: root.selected ? "#38BDF8" : root.plateBorderColor
    }

    // Top channel label & capacitive TOUCH badge
    Item {
        id: headerBar
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.topMargin: 4
        height: root.compact ? 18 : 22

        Text {
            visible: root.label.length > 0 && !touchBadge.visible
            anchors.centerIn: parent
            width: parent.width - 4
            horizontalAlignment: Text.AlignHCenter
            text: root.label
            elide: Text.ElideRight
            font.pixelSize: root.compact ? 8 : 10
            font.bold: true
            font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
            color: root.selected ? "#38BDF8" : "#CBD3DE"
        }

        Rectangle {
            id: touchBadge
            objectName: "faderTouchBadge"
            visible: root.isTouched
            anchors.centerIn: parent
            width: Math.min(parent.width - 4, root.compact ? 42 : 58)
            height: root.compact ? 14 : 16
            radius: 3
            color: "#332208"
            border.width: 1
            border.color: "#F59E0B"

            Text {
                anchors.centerIn: parent
                text: "TOUCH"
                font.pixelSize: root.compact ? 7 : 8
                font.bold: true
                font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
                color: "#FBBF24"
            }
        }
    }

    // Main fader travel track area
    Item {
        id: trackZone
        anchors.top: headerBar.bottom
        anchors.bottom: readoutBar.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.topMargin: 2
        anchors.bottomMargin: 2

        readonly property real capHeight: root.compact ? 30 : 48
        readonly property real capWidth: root.compact ? 26 : 36
        readonly property real topMargin: capHeight / 2 + 4
        readonly property real travel: Math.max(20, height - capHeight - 8)
        readonly property real slotCenterX: root.showDbScale && !root.compact ? (width * 0.44) : (width * 0.5)

        function yForNormalized(norm) {
            var c = Math.max(0.0, Math.min(1.0, norm))
            return topMargin + travel * (1.0 - c)
        }

        function normalizedForY(mouseY) {
            if (travel <= 0) {
                return 0.0
            }
            var frac = 1.0 - ((mouseY - topMargin) / travel)
            return Math.max(0.0, Math.min(1.0, frac))
        }

        // dB scale tick marks & labels
        Repeater {
            model: root.showDbScale ? root.dbMarks : []
            delegate: Item {
                required property var modelData
                readonly property real tickY: trackZone.topMargin + trackZone.travel * modelData.frac
                y: tickY - 5
                width: trackZone.width
                height: 10

                // Left tick
                Rectangle {
                    x: trackZone.slotCenterX - (root.compact ? 16 : 22)
                    anchors.verticalCenter: parent.verticalCenter
                    width: modelData.unity ? (root.compact ? 9 : 13) : (root.compact ? 6 : 9)
                    height: modelData.unity ? 3 : 1
                    color: modelData.unity ? "#E8EEF5" : "#8A94A3"
                }

                // Right tick
                Rectangle {
                    x: trackZone.slotCenterX + (root.compact ? 7 : 9)
                    anchors.verticalCenter: parent.verticalCenter
                    width: modelData.unity ? (root.compact ? 7 : 10) : (root.compact ? 5 : 7)
                    height: modelData.unity ? 3 : 1
                    color: modelData.unity ? "#E8EEF5" : "#8A94A3"
                }

                // Numeric dB label (full mode)
                Text {
                    visible: !root.compact
                    x: trackZone.slotCenterX + 20
                    anchors.verticalCenter: parent.verticalCenter
                    text: modelData.label
                    font.pixelSize: 8
                    font.bold: modelData.unity
                    font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
                    color: modelData.unity ? "#F1F5F9" : "#9BA5B4"
                }
            }
        }

        // Recessed mechanical fader slot
        Rectangle {
            x: trackZone.slotCenterX - width / 2
            y: trackZone.topMargin - 6
            width: root.compact ? 5 : 7
            height: trackZone.travel + 12
            radius: width / 2
            color: "#060709"
            border.width: 0.8
            border.color: "#2F3540"
        }

        // Subtle glowing level fill in slot up to current position
        Rectangle {
            x: trackZone.slotCenterX - width / 2
            y: trackZone.yForNormalized(root.clampedPos)
            width: root.compact ? 2.5 : 3.5
            height: Math.max(0, (trackZone.topMargin + trackZone.travel) - y)
            radius: width / 2
            color: root.isTouched ? "#F59E0B" : "#38BDF8"
            opacity: 0.55
        }

        // Glowing target-position marker (shown when target differs from physical position)
        Item {
            id: targetMarker
            objectName: "faderTargetMarker"
            visible: root.targetDiffers
            x: trackZone.slotCenterX - (trackZone.capWidth + 6) / 2
            y: trackZone.yForNormalized(root.clampedTarget) - height / 2
            width: trackZone.capWidth + 6
            height: 8

            Rectangle {
                anchors.fill: parent
                radius: 3
                color: "#38BDF8"
                opacity: 0.25
            }

            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.right: parent.right
                height: 2
                radius: 1
                color: "#38BDF8"
            }
        }

        // Contoured metallic motorized fader cap
        Item {
            id: faderCap
            x: trackZone.slotCenterX - width / 2
            y: trackZone.yForNormalized(root.clampedPos) - height / 2
            width: trackZone.capWidth
            height: trackZone.capHeight

            // Capacitive touch glow halo
            Rectangle {
                visible: root.isTouched
                anchors.fill: parent
                anchors.margins: -3.5
                radius: 6
                color: "#F59E0B"
                opacity: 0.34
            }

            // Cap drop shadow
            Rectangle {
                x: 1
                y: 3
                width: parent.width
                height: parent.height
                radius: 4
                color: "#000000"
                opacity: 0.58
            }

            // Sculpted metallic gradient body
            Rectangle {
                anchors.fill: parent
                radius: 3.5
                border.width: root.isTouched ? 2 : 1
                border.color: root.isTouched ? "#FBBF24" : "#303640"

                gradient: Gradient {
                    GradientStop { position: 0.00; color: "#D9DFE8" }
                    GradientStop { position: 0.16; color: "#8C95A3" }
                    GradientStop { position: 0.38; color: "#EFF3F8" }
                    GradientStop { position: 0.50; color: "#5C6470" }
                    GradientStop { position: 0.64; color: "#E6ECF4" }
                    GradientStop { position: 0.86; color: "#7B8492" }
                    GradientStop { position: 1.00; color: "#C5CDD9" }
                }

                // Tactile center position indicator line
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.leftMargin: 2
                    anchors.rightMargin: 2
                    height: 2
                    color: root.isTouched ? "#F59E0B" : "#111419"
                }
            }
        }

        MouseArea {
            id: dragArea
            anchors.fill: parent
            cursorShape: Qt.SizeVerCursor

            onPressed: function(mouse) {
                mouse.accepted = true
                root._dragging = true
                root.interacted()
                root.touchStateChanged(true)
                root.valueDragged(trackZone.normalizedForY(mouse.y))
            }

            onPositionChanged: function(mouse) {
                if (pressed) {
                    root.valueDragged(trackZone.normalizedForY(mouse.y))
                }
            }

            onReleased: {
                if (root._dragging) {
                    root._dragging = false
                    root.touchStateChanged(false)
                }
            }

            onCanceled: {
                if (root._dragging) {
                    root._dragging = false
                    root.touchStateChanged(false)
                }
            }

            onWheel: function(wheel) {
                wheel.accepted = true
                root.interacted()
                var step = wheel.angleDelta.y > 0 ? 0.03 : -0.03
                var nextVal = Math.max(0.0, Math.min(1.0, root.clampedPos + step))
                root.valueDragged(nextVal)
            }
        }
    }

    // Bottom numeric readout (% or dB)
    Item {
        id: readoutBar
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottomMargin: 3
        height: root.showReadout ? (root.compact ? 15 : 20) : 2

        Text {
            visible: root.showReadout
            anchors.centerIn: parent
            width: parent.width - 4
            horizontalAlignment: Text.AlignHCenter
            text: root.compact
                ? (Math.round(root.clampedPos * 100) + "%")
                : (root.formatDb(root.clampedPos) + " · " + Math.round(root.clampedPos * 100) + "%")
            elide: Text.ElideRight
            font.pixelSize: root.compact ? 8 : 9
            font.bold: true
            font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
            color: root.isTouched ? "#FBBF24" : "#9BA6B6"
        }
    }
}
