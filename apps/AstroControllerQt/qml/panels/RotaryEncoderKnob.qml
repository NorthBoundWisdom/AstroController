import QtQuick

Item {
    id: root

    property real value: 0.5
    property int segmentCount: 13
    property int ringValue: -1
    property string ringMode: "fan"
    property color ledColor: "#FF9F1C"
    property bool blueCap: false
    property string centerReadout: ""
    property bool pushed: false
    property bool selected: false
    property string label: ""
    property string valueText: ""
    property bool showRing: true
    property bool pushable: true
    property bool compact: false

    signal deltaMoved(real delta)
    signal pushStateChanged(bool down)
    signal interacted()

    property bool _localPushed: false
    readonly property bool isPushed: pushed || _localPushed
    readonly property real clampedValue: Math.max(0.0, Math.min(1.0, isFinite(value) ? value : 0.0))

    implicitWidth: compact ? 60 : 76
    implicitHeight: (compact ? 60 : 76) + (label.length > 0 ? 15 : 0) + (valueText.length > 0 ? 13 : 0)

    function _activeIndex() {
        var count = Math.max(1, segmentCount)
        if (ringValue >= 0) {
            return Math.min(count - 1, Math.max(0, ringValue))
        }
        return Math.round(clampedValue * (count - 1))
    }

    function isSegmentLit(idx) {
        if (!showRing || segmentCount <= 0) {
            return false
        }
        var mode = (ringMode || "fan").toLowerCase()
        if (mode === "off") {
            return false
        }
        if (ringValue === 0) {
            return false
        }
        var target = _activeIndex()
        var center = Math.floor((segmentCount - 1) / 2)

        if (mode === "single" || mode === "dot" || mode === "singledot") {
            return idx === target
        }
        if (mode === "pan" || mode === "boostcut" || mode === "bipolar") {
            if (target >= center) {
                return idx >= center && idx <= target
            }
            return idx <= center && idx >= target
        }
        if (mode === "spread") {
            var span = Math.round(clampedValue * center)
            return Math.abs(idx - center) <= span
        }
        if (mode === "trim") {
            var dist = Math.abs(idx - center)
            var maxDist = Math.round(clampedValue * center)
            return dist === maxDist || idx === center
        }
        // Default: "fan" / "wrap"
        return idx <= target
    }

    readonly property real dialSize: Math.min(
        width,
        height - (label.length > 0 ? 15 : 0) - (valueText.length > 0 ? 13 : 0)
    )

    Item {
        id: dialArea
        width: Math.max(28, root.dialSize)
        height: width
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top

        // Recessed circular encoder well
        Rectangle {
            anchors.fill: parent
            radius: width / 2
            color: "#12100E"
            border.width: root.selected ? 2 : 1
            border.color: root.selected ? "#4A90FF" : "#2D2B29"
        }

        // Glowing perimeter LED ring (11..15 segments across -135..+135 deg)
        Repeater {
            model: root.showRing ? Math.max(0, root.segmentCount) : 0
            delegate: Item {
                id: segPivot
                required property int index
                readonly property bool lit: root.isSegmentLit(index)
                readonly property real angleDeg: root.segmentCount > 1
                    ? (-135.0 + (270.0 * index) / (root.segmentCount - 1))
                    : 0.0

                width: dialArea.width
                height: dialArea.height
                rotation: angleDeg

                // Outer glow halo when lit
                Rectangle {
                    visible: segPivot.lit
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: Math.max(1, dialArea.height * 0.022)
                    width: Math.max(5.5, dialArea.width * 0.115)
                    height: Math.max(7.5, dialArea.height * 0.145)
                    radius: width / 2
                    color: root.ledColor
                    opacity: 0.40
                }

                // LED segment pill
                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: Math.max(2, dialArea.height * 0.042)
                    width: Math.max(2.6, dialArea.width * 0.056)
                    height: Math.max(4.6, dialArea.height * 0.105)
                    radius: width / 2
                    color: segPivot.lit ? root.ledColor : "#2E2C2A"
                    border.width: segPivot.lit ? 0.5 : 0
                    border.color: "#FFFFFF"
                }
            }
        }

        // Deep knob shadow well
        Rectangle {
            anchors.centerIn: parent
            width: dialArea.width * (root.showRing ? 0.65 : 0.90)
            height: width
            radius: width / 2
            color: "#090705"
        }

        // Machined knurled rotary cap
        Item {
            id: capItem
            anchors.centerIn: parent
            width: dialArea.width * (root.showRing ? 0.58 : 0.84)
            height: width
            scale: root.isPushed ? 0.93 : 1.0

            Behavior on scale {
                NumberAnimation { duration: 55; easing.type: Easing.OutQuad }
            }

            // Outer knurled machined rim
            Rectangle {
                anchors.fill: parent
                radius: width / 2
                border.width: 1.3
                border.color: root.isPushed
                    ? "#60A5FA"
                    : (root.blueCap ? "#7AD4FF" : "#55534F")

                gradient: Gradient {
                    GradientStop { position: 0.00; color: root.blueCap ? "#60CCFF" : "#565450" }
                    GradientStop { position: 0.45; color: root.blueCap ? "#1D80E3" : "#2E2C2A" }
                    GradientStop { position: 1.00; color: root.blueCap ? "#0C4285" : "#191715" }
                }
            }

            // Machined perimeter knurling notches
            Repeater {
                model: 12
                delegate: Item {
                    required property int index
                    anchors.fill: parent
                    rotation: index * 30

                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: 1.5
                        width: Math.max(1.2, capItem.width * 0.035)
                        height: Math.max(3, capItem.height * 0.085)
                        radius: width / 2
                        color: root.blueCap ? "#A6E1FF" : "#75736F"
                        opacity: 0.45
                    }
                }
            }

            // Inner beveled cap top
            Rectangle {
                anchors.centerIn: parent
                width: parent.width * 0.78
                height: width
                radius: width / 2
                border.width: 0.9
                border.color: root.blueCap ? "#8AD8FF" : "#64625E"

                gradient: Gradient {
                    GradientStop { position: 0.0; color: root.blueCap ? "#4CB8FF" : "#43413D" }
                    GradientStop { position: 0.6; color: root.blueCap ? "#186EC7" : "#2A2826" }
                    GradientStop { position: 1.0; color: root.blueCap ? "#104F99" : "#1E1C1A" }
                }
            }

            // Optional crisp center readout (e.g. FaderPort Session Navigator blue encoder)
            Text {
                visible: root.centerReadout.length > 0
                anchors.centerIn: parent
                width: parent.width * 0.66
                horizontalAlignment: Text.AlignHCenter
                text: root.centerReadout
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 8
                font.pixelSize: 11
                font.bold: true
                font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
                color: "#FBFAF6"
            }

            // Pointer indicator rotating from -135 deg to +135 deg
            Item {
                anchors.fill: parent
                rotation: -135.0 + root.clampedValue * 270.0

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: Math.max(3, parent.height * 0.09)
                    width: Math.max(2.4, parent.width * 0.075)
                    height: Math.max(6, parent.height * 0.22)
                    radius: width / 2
                    color: root.blueCap ? "#FFFFFF" : (root.isPushed ? "#4A90FF" : "#EDECE8")
                }
            }
        }

        MouseArea {
            id: mouseArea
            anchors.fill: parent
            cursorShape: Qt.SizeVerCursor

            property real startY: 0
            property real lastY: 0
            property bool dragged: false
            property bool shiftPush: false

            onPressed: function(mouse) {
                mouse.accepted = true
                startY = mouse.y
                lastY = mouse.y
                dragged = false
                shiftPush = (mouse.modifiers & Qt.ShiftModifier) !== 0
                root.interacted()
                if (shiftPush && root.pushable) {
                    root._localPushed = true
                    root.pushStateChanged(true)
                }
            }

            onPositionChanged: function(mouse) {
                if (!pressed) {
                    return
                }
                var totalDy = startY - mouse.y
                var stepDy = lastY - mouse.y
                if (!dragged && Math.abs(totalDy) >= 3) {
                    dragged = true
                    if (root._localPushed) {
                        root._localPushed = false
                        root.pushStateChanged(false)
                    }
                }
                if (dragged && Math.abs(stepDy) >= 1) {
                    // Upward drag = positive delta, normalized cleanly
                    var delta = stepDy / 80.0
                    root.deltaMoved(delta)
                    lastY = mouse.y
                }
            }

            onReleased: function(mouse) {
                if (shiftPush) {
                    if (root._localPushed) {
                        root._localPushed = false
                        root.pushStateChanged(false)
                    }
                } else if (!dragged && root.pushable) {
                    root.pushStateChanged(true)
                    root.pushStateChanged(false)
                }
                shiftPush = false
                dragged = false
            }

            onCanceled: {
                if (root._localPushed) {
                    root._localPushed = false
                    root.pushStateChanged(false)
                }
                shiftPush = false
                dragged = false
            }

            onDoubleClicked: function(mouse) {
                mouse.accepted = true
                if (root.pushable) {
                    root.interacted()
                    root.pushStateChanged(true)
                    root.pushStateChanged(false)
                }
            }

            onWheel: function(wheel) {
                wheel.accepted = true
                root.interacted()
                var steps = wheel.angleDelta.y !== 0 ? wheel.angleDelta.y : wheel.angleDelta.x
                if (steps !== 0) {
                    root.deltaMoved(steps > 0 ? 0.05 : -0.05)
                }
            }
        }
    }

    // Readable 11px label underneath dial
    Text {
        id: labelItem
        visible: root.label.length > 0
        anchors.top: dialArea.bottom
        anchors.topMargin: 2
        anchors.left: parent.left
        anchors.right: parent.right
        horizontalAlignment: Text.AlignHCenter
        text: root.label
        fontSizeMode: Text.HorizontalFit
        minimumPixelSize: 8
        font.pixelSize: root.compact ? 10 : 11
        font.bold: true
        color: root.selected ? "#4A90FF" : "#DDDCD8"
    }

    // Optional value readout
    Text {
        visible: root.valueText.length > 0
        anchors.top: root.label.length > 0 ? labelItem.bottom : dialArea.bottom
        anchors.topMargin: 1
        anchors.left: parent.left
        anchors.right: parent.right
        horizontalAlignment: Text.AlignHCenter
        text: root.valueText
        fontSizeMode: Text.HorizontalFit
        minimumPixelSize: 8
        font.pixelSize: 10
        font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
        color: "#A6A5A1"
    }
}
