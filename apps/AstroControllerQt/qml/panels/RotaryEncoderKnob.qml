import QtQuick

Item {
    id: root

    property real value: 0.5
    property int segmentCount: 13
    property int ringValue: -1
    property string ringMode: "fan"
    property color ledColor: "#FF9F1C"
    property bool blueCap: false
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

    implicitWidth: compact ? 56 : 70
    implicitHeight: (compact ? 56 : 70) + (label.length > 0 ? 14 : 0) + (valueText.length > 0 ? 11 : 0)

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
        height - (label.length > 0 ? 14 : 0) - (valueText.length > 0 ? 11 : 0)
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
            color: "#111318"
            border.width: root.selected ? 2 : 1
            border.color: root.selected ? "#38BDF8" : "#232832"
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
                    y: Math.max(1, dialArea.height * 0.025)
                    width: Math.max(5, dialArea.width * 0.11)
                    height: Math.max(7, dialArea.height * 0.14)
                    radius: width / 2
                    color: root.ledColor
                    opacity: 0.36
                }

                // LED segment pill
                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: Math.max(2, dialArea.height * 0.045)
                    width: Math.max(2.6, dialArea.width * 0.055)
                    height: Math.max(4.5, dialArea.height * 0.105)
                    radius: width / 2
                    color: segPivot.lit ? root.ledColor : "#252A33"
                    border.width: segPivot.lit ? 0.5 : 0
                    border.color: "#FFFFFF"
                }
            }
        }

        // Knob shadow well
        Rectangle {
            anchors.centerIn: parent
            width: dialArea.width * (root.showRing ? 0.64 : 0.88)
            height: width
            radius: width / 2
            color: "#07080B"
        }

        // Machined knurled rotary cap
        Item {
            id: capItem
            anchors.centerIn: parent
            width: dialArea.width * (root.showRing ? 0.56 : 0.80)
            height: width
            scale: root.isPushed ? 0.92 : 1.0

            Behavior on scale {
                NumberAnimation { duration: 55; easing.type: Easing.OutQuad }
            }

            // Outer knurled rim
            Rectangle {
                anchors.fill: parent
                radius: width / 2
                border.width: 1.2
                border.color: root.isPushed
                    ? "#38BDF8"
                    : (root.blueCap ? "#64C8FF" : "#3E4552")

                gradient: Gradient {
                    GradientStop { position: 0.0; color: root.blueCap ? "#4CB6FF" : "#404652" }
                    GradientStop { position: 0.5; color: root.blueCap ? "#1C74CC" : "#22262E" }
                    GradientStop { position: 1.0; color: root.blueCap ? "#0D3B73" : "#12151B" }
                }
            }

            // Inner beveled cap top
            Rectangle {
                anchors.centerIn: parent
                width: parent.width * 0.78
                height: width
                radius: width / 2
                border.width: 0.8
                border.color: root.blueCap ? "#7AD0FF" : "#4F5766"

                gradient: Gradient {
                    GradientStop { position: 0.0; color: root.blueCap ? "#3FA7F5" : "#333842" }
                    GradientStop { position: 1.0; color: root.blueCap ? "#145AA8" : "#181B21" }
                }
            }

            // Pointer indicator rotating from -135 deg to +135 deg
            Item {
                anchors.fill: parent
                rotation: -135.0 + root.clampedValue * 270.0

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: Math.max(3, parent.height * 0.10)
                    width: Math.max(2.2, parent.width * 0.075)
                    height: Math.max(6, parent.height * 0.24)
                    radius: width / 2
                    color: root.blueCap ? "#F0F8FF" : (root.isPushed ? "#38BDF8" : "#D4DCE6")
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

    // Label underneath dial
    Text {
        id: labelItem
        visible: root.label.length > 0
        anchors.top: dialArea.bottom
        anchors.topMargin: 2
        anchors.left: parent.left
        anchors.right: parent.right
        horizontalAlignment: Text.AlignHCenter
        text: root.label
        elide: Text.ElideRight
        font.pixelSize: root.compact ? 8 : 9
        font.bold: true
        font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
        color: root.selected ? "#38BDF8" : "#BAC2CE"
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
        elide: Text.ElideRight
        font.pixelSize: 8
        font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
        color: "#7E8999"
    }
}
