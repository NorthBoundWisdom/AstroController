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
    property bool metallicPlate: false
    property color plateColor: "#161A22"
    property color plateBorderColor: "#2C3340"
    property bool showPlate: true

    signal touchStateChanged(bool isTouched)
    signal valueDragged(real value01)
    signal interacted()

    property bool _dragging: false
    readonly property bool isTouched: touched || _dragging
    readonly property real clampedPos: Math.max(0.0, Math.min(1.0, isFinite(position) ? position : 0.0))
    readonly property real clampedTarget: Math.max(0.0, Math.min(1.0, isFinite(targetPosition) ? targetPosition : clampedPos))
    readonly property bool targetDiffers: Math.abs(clampedTarget - clampedPos) > 0.015

    implicitWidth: compact ? 60 : 90
    implicitHeight: compact ? 180 : 380

    readonly property var dbMarks: [
        { label: "+10", frac: 0.00, unity: false },
        { label: "+5",  frac: 0.11, unity: false },
        { label: "0",   frac: 0.23, unity: true  },
        { label: "-5",  frac: 0.35, unity: false },
        { label: "-10", frac: 0.47, unity: false },
        { label: "-20", frac: 0.60, unity: false },
        { label: "-30", frac: 0.71, unity: false },
        { label: "-40", frac: 0.80, unity: false },
        { label: "-50", frac: 0.88, unity: false },
        { label: "-60", frac: 0.94, unity: false },
        { label: "∞",   frac: 1.00, unity: false }
    ]

    function formatDb(v) {
        if (v <= 0.004) {
            return "-∞ dB"
        }
        // Piecewise perceptual fader taper matching Unity at ~0.77
        var db = v >= 0.77
            ? ((v - 0.77) / 0.23) * 10.0
            : -60.0 * Math.pow(1.0 - (v / 0.77), 1.65)
        var sign = db > 0.05 ? "+" : ""
        return sign + db.toFixed(1) + " dB"
    }

    // Channel plate background (authentic silver-blue metallic recessed bay or matte strip)
    Rectangle {
        visible: root.showPlate
        anchors.fill: parent
        radius: 7
        color: root.plateColor
        border.width: root.selected ? 2 : 1
        border.color: root.selected ? "#4A90FF" : (root.metallicPlate ? "#7B8797" : root.plateBorderColor)

        gradient: root.metallicPlate ? metallicGrad : null

        Gradient {
            id: metallicGrad
            GradientStop { position: 0.00; color: "#687484" }
            GradientStop { position: 0.50; color: "#55606F" }
            GradientStop { position: 1.00; color: "#444D5A" }
        }
    }

    // Top channel label & capacitive TOUCH badge
    Item {
        id: headerBar
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.topMargin: 3
        height: root.compact ? 18 : 22

        Text {
            visible: root.label.length > 0 && !touchBadge.visible
            anchors.centerIn: parent
            width: parent.width - 4
            horizontalAlignment: Text.AlignHCenter
            text: root.label
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 8
            font.pixelSize: root.compact ? 10 : 11
            font.bold: true
            color: root.metallicPlate ? "#F8FAFC" : (root.selected ? "#4A90FF" : "#D5DCE6")
        }

        Rectangle {
            id: touchBadge
            objectName: "faderTouchBadge"
            visible: root.isTouched
            anchors.centerIn: parent
            width: Math.min(parent.width - 4, root.compact ? 48 : 62)
            height: root.compact ? 16 : 18
            radius: 3.5
            color: "#3B2608"
            border.width: 1.2
            border.color: "#F59E0B"

            Text {
                anchors.centerIn: parent
                text: "TOUCH"
                font.pixelSize: root.compact ? 9 : 10
                font.bold: true
                color: "#FCD34D"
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

        readonly property real capHeight: root.compact ? 28 : 50
        readonly property real capWidth: root.compact ? 28 : 36
        readonly property real topMargin: capHeight / 2 + 4
        readonly property real travel: Math.max(20, height - capHeight - 8)
        readonly property real slotCenterX: root.showDbScale && !root.compact ? (width * 0.38) : (width * 0.50)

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

        // "dB" scale header on full fader strips
        Text {
            visible: root.showDbScale && !root.compact
            x: trackZone.slotCenterX + 21
            y: Math.max(0, trackZone.topMargin - 20)
            text: "dB"
            font.pixelSize: 10
            font.bold: true
            color: root.metallicPlate ? "#F2F5FA" : "#C5CEDB"
        }

        // dB scale tick marks & crisp 10px labels
        Repeater {
            model: root.showDbScale ? root.dbMarks : []
            delegate: Item {
                required property var modelData
                readonly property real tickY: trackZone.topMargin + trackZone.travel * modelData.frac
                y: tickY - 6
                width: trackZone.width
                height: 12

                // Left tick
                Rectangle {
                    x: trackZone.slotCenterX - (root.compact ? 17 : 23)
                    anchors.verticalCenter: parent.verticalCenter
                    width: modelData.unity ? (root.compact ? 10 : 14) : (root.compact ? 6 : 10)
                    height: modelData.unity ? 3.5 : 1.2
                    color: modelData.unity ? "#FFFFFF" : (root.metallicPlate ? "#E2E8F0" : "#939EAE")
                }

                // Right tick
                Rectangle {
                    x: trackZone.slotCenterX + (root.compact ? 7 : 8)
                    anchors.verticalCenter: parent.verticalCenter
                    width: modelData.unity ? (root.compact ? 8 : 9) : (root.compact ? 5 : 6)
                    height: modelData.unity ? 3.5 : 1.2
                    color: modelData.unity ? "#FFFFFF" : (root.metallicPlate ? "#E2E8F0" : "#939EAE")
                }

                // Numeric dB label (full mode, crisp 10px)
                Text {
                    visible: !root.compact
                    x: trackZone.slotCenterX + 21
                    width: Math.max(20, trackZone.width - x - 2)
                    anchors.verticalCenter: parent.verticalCenter
                    text: modelData.label
                    fontSizeMode: Text.HorizontalFit
                    minimumPixelSize: 8
                    font.pixelSize: 10
                    font.bold: modelData.unity
                    color: modelData.unity ? "#FFFFFF" : (root.metallicPlate ? "#EDF2F7" : "#BAC4D4")
                }
            }
        }

        // Recessed mechanical fader slot
        Rectangle {
            x: trackZone.slotCenterX - width / 2
            y: trackZone.topMargin - 6
            width: root.compact ? 6 : 7
            height: trackZone.travel + 12
            radius: width / 2
            color: "#050608"
            border.width: 0.9
            border.color: root.metallicPlate ? "#2C3440" : "#303642"
        }

        // Subtle glowing level fill in slot up to current position
        Rectangle {
            x: trackZone.slotCenterX - width / 2
            y: trackZone.yForNormalized(root.clampedPos)
            width: root.compact ? 2.5 : 3.5
            height: Math.max(0, (trackZone.topMargin + trackZone.travel) - y)
            radius: width / 2
            color: root.isTouched ? "#F59E0B" : "#2DD4BF"
            opacity: 0.65
        }

        // Glowing teal target-position marker (shown when target differs from physical position)
        Item {
            id: targetMarker
            objectName: "faderTargetMarker"
            visible: root.targetDiffers
            x: trackZone.slotCenterX - width / 2
            y: trackZone.yForNormalized(root.clampedTarget) - height / 2
            width: root.compact ? (trackZone.capWidth + 6) : (trackZone.capWidth - 2)
            height: 8

            Rectangle {
                anchors.fill: parent
                radius: 4
                color: "#2DD4BF"
                opacity: 0.30
            }

            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.right: parent.right
                height: 2.4
                radius: 1.2
                color: "#2DD4BF"
            }
        }

        // Sculpted machined silver motorized fader cap
        Item {
            id: faderCap
            x: trackZone.slotCenterX - width / 2
            y: trackZone.yForNormalized(root.clampedPos) - height / 2
            width: trackZone.capWidth
            height: trackZone.capHeight

            // Capacitive amber TOUCH glow halo
            Rectangle {
                visible: root.isTouched
                anchors.fill: parent
                anchors.margins: -4.5
                radius: 7
                color: "#F59E0B"
                opacity: 0.40
            }

            // Cap drop shadow
            Rectangle {
                x: 1.5
                y: 3.5
                width: parent.width
                height: parent.height
                radius: 4
                color: "#000000"
                opacity: 0.65
            }

            // Sculpted machined aluminum gradient body
            Rectangle {
                anchors.fill: parent
                radius: 3.5
                border.width: root.isTouched ? 2.2 : 1.1
                border.color: root.isTouched ? "#FBBF24" : "#2B313C"

                gradient: Gradient {
                    GradientStop { position: 0.00; color: "#E4EAF2" }
                    GradientStop { position: 0.16; color: "#9BA5B4" }
                    GradientStop { position: 0.38; color: "#F8FAFC" }
                    GradientStop { position: 0.50; color: "#58606D" }
                    GradientStop { position: 0.64; color: "#EEF3F9" }
                    GradientStop { position: 0.86; color: "#858F9E" }
                    GradientStop { position: 1.00; color: "#CFD7E3" }
                }

                // Tactile center dark notch line
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.leftMargin: 2
                    anchors.rightMargin: 2
                    height: 2.2
                    color: root.isTouched ? "#F59E0B" : "#101318"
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
        height: root.showReadout ? (root.compact ? 16 : 20) : 2

        Text {
            visible: root.showReadout
            anchors.centerIn: parent
            width: parent.width - 4
            horizontalAlignment: Text.AlignHCenter
            text: root.compact
                ? (Math.round(root.clampedPos * 100) + "%")
                : (root.formatDb(root.clampedPos))
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 8
            font.pixelSize: 10
            font.bold: true
            font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
            color: root.isTouched ? "#FCD34D" : (root.metallicPlate ? "#EEF2F7" : "#AEB8C8")
        }
    }
}
