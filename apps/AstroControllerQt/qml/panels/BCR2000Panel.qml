import QtQuick

Item {
    id: root

    property var controller: null

    readonly property real naturalWidth: 920
    readonly property real naturalHeight: 450
    implicitWidth: naturalWidth
    implicitHeight: naturalHeight

    readonly property real panelScale: (width > 0 && height > 0)
        ? Math.max(0.42, Math.min(1.25, Math.min(width / naturalWidth, height / naturalHeight)))
        : 1.0

    readonly property var bcrState: (controller && controller.bcr2000State) ? controller.bcr2000State : null
    readonly property int activeGroup: (bcrState && bcrState.activeGroup !== undefined)
        ? Math.max(0, Math.min(3, Math.round(Number(bcrState.activeGroup))))
        : 0
    readonly property string displayText: (bcrState && bcrState.displayText !== undefined)
        ? String(bcrState.displayText)
        : "P 01"
    readonly property string presetName: (bcrState && bcrState.presetName !== undefined)
        ? String(bcrState.presetName)
        : "Default"
    readonly property var topEncoderList: (bcrState && bcrState.topEncoders) ? bcrState.topEncoders : []
    readonly property var lowerEncoderList: (bcrState && bcrState.lowerEncoders) ? bcrState.lowerEncoders : []
    readonly property var buttonList: (bcrState && bcrState.buttons) ? bcrState.buttons : []
    readonly property string selectedControlId: (controller && controller.selectedControlId)
        ? String(controller.selectedControlId)
        : ""
    readonly property string monoFamily: Qt.platform.os === "osx"
        ? "Menlo"
        : (Qt.platform.os === "windows" ? "Consolas" : "monospace")

    function topEncoderAt(pos) {
        if (topEncoderList && pos >= 0 && pos < topEncoderList.length && topEncoderList[pos]) {
            return topEncoderList[pos]
        }
        return { index: pos, label: "P" + (activeGroup + 1) + "." + (pos + 1), value: 0.5, pushed: false, ringMode: "fan" }
    }

    function lowerEncoderAt(pos) {
        if (lowerEncoderList && pos >= 0 && pos < lowerEncoderList.length && lowerEncoderList[pos]) {
            return lowerEncoderList[pos]
        }
        var row = Math.floor(pos / 8) + 1
        var col = (pos % 8) + 1
        return { index: 8 + pos, label: "E" + row + "." + col, value: 0.5, ringMode: "fan" }
    }

    function buttonAt(pos, fallbackLabel) {
        if (buttonList && pos >= 0 && pos < buttonList.length && buttonList[pos]) {
            return buttonList[pos]
        }
        return { index: pos, label: fallbackLabel || ("B" + (pos + 1)), pressed: false, ledOn: false }
    }

    function buttonIdForPos(pos, item) {
        if (item && item.id !== undefined) {
            return String(item.id)
        }
        var idx = (item && item.index !== undefined) ? item.index : pos
        return "button." + idx
    }

    function emitSelect(controlId, label, val, meta) {
        if (controller && typeof controller.selectControl === "function") {
            controller.selectControl(controlId, label, val, meta)
        }
    }

    function emitGroup(groupIdx) {
        emitSelect("group." + groupIdx, "Encoder Group " + (groupIdx + 1), groupIdx, "BCR2000 Encoder Group")
        if (controller && typeof controller.setEncoderGroup === "function") {
            controller.setEncoderGroup(groupIdx)
        }
    }

    // Authentic Behringer BCR2000 Fluted Matte-Black Rotary Encoder with 15-Segment Red LED Collar
    component BcrEncoderKnob: Item {
        id: knob

        property real value: 0.5
        property int segmentCount: 15
        property string ringMode: "fan"
        property color ledColor: "#FF3B2F"
        property color unlitLedColor: "#2C1615"
        property bool pushable: false
        property bool pushed: false
        property bool selected: false
        property string label: ""
        property string valueText: ""

        signal deltaMoved(real delta)
        signal pushStateChanged(bool down)
        signal interacted()

        property bool _localPushed: false
        readonly property bool isPushed: pushed || _localPushed
        readonly property real clampedValue: Math.max(0.0, Math.min(1.0, isFinite(value) ? value : 0.0))
        readonly property real footerHeight: (label.length > 0 || valueText.length > 0) ? 14 : 0
        readonly property real dialSize: Math.max(28, Math.min(width - 4, height - footerHeight))

        function isSegmentLit(idx) {
            if (segmentCount <= 0) {
                return false
            }
            var mode = (ringMode || "fan").toLowerCase()
            if (mode === "off") {
                return false
            }
            var target = Math.round(clampedValue * (segmentCount - 1))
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
                const span = Math.round(clampedValue * center)
                return Math.abs(idx - center) <= span
            }
            if (mode === "trim") {
                const dist = Math.abs(idx - center)
                const maxDist = Math.round(clampedValue * center)
                return dist === maxDist || idx === center
            }
            return idx <= target
        }

        Item {
            id: dialArea
            width: knob.dialSize
            height: knob.dialSize
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top

            // Recessed dark circular LED collar bed
            Rectangle {
                anchors.fill: parent
                radius: width / 2
                color: "#0F0E0D"
                border.width: knob.selected ? 1.5 : 1
                border.color: knob.selected ? "#E85D4A" : "#292623"
            }

            // 15-Segment Red LED Collar (-135 deg to +135 deg)
            Repeater {
                model: knob.segmentCount
                delegate: Item {
                    id: ledSeg
                    required property int index
                    readonly property bool lit: knob.isSegmentLit(index)
                    readonly property real angleDeg: knob.segmentCount > 1
                        ? (-135.0 + (270.0 * index) / (knob.segmentCount - 1))
                        : 0.0

                    width: dialArea.width
                    height: dialArea.height
                    rotation: angleDeg

                    // Warm crimson bloom halo when lit
                    Rectangle {
                        visible: ledSeg.lit
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: Math.max(0.5, dialArea.height * 0.015)
                        width: Math.max(5.5, dialArea.width * 0.115)
                        height: Math.max(7.0, dialArea.height * 0.145)
                        radius: width / 2
                        color: knob.ledColor
                        opacity: 0.42
                    }

                    // Crisp radial LED lens pill (crimson when lit, dark maroon when unlit)
                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: Math.max(1.8, dialArea.height * 0.042)
                        width: Math.max(2.4, dialArea.width * 0.054)
                        height: Math.max(4.4, dialArea.height * 0.104)
                        radius: width / 2
                        color: ledSeg.lit ? knob.ledColor : knob.unlitLedColor
                        border.width: ledSeg.lit ? 0.45 : 0.4
                        border.color: ledSeg.lit ? "#FFABA3" : "#1D0E0D"
                    }
                }
            }

            // Deep dark shadow recess beneath fluted knob skirt
            Rectangle {
                anchors.centerIn: parent
                width: dialArea.width * 0.65
                height: width
                radius: width / 2
                color: "#070605"
            }

            // Authentic BCR2000 Matte-Black Fluted / Knurled Knob
            Item {
                id: capBody
                anchors.centerIn: parent
                width: dialArea.width * 0.58
                height: width
                scale: knob.isPushed ? 0.92 : 1.0
                anchors.verticalCenterOffset: knob.isPushed ? 1.2 : 0.0

                Behavior on scale {
                    NumberAnimation { duration: 60; easing.type: Easing.OutQuad }
                }

                // Matte-black outer fluted body
                Rectangle {
                    anchors.fill: parent
                    radius: width / 2
                    border.width: 1.1
                    border.color: knob.isPushed ? "#FF6B60" : "#383531"

                    gradient: Gradient {
                        GradientStop { position: 0.00; color: "#2A2826" }
                        GradientStop { position: 0.45; color: "#1C1B19" }
                        GradientStop { position: 1.00; color: "#11100F" }
                    }
                }

                // 16 Tactile BCR2000 radial flutes around perimeter
                Repeater {
                    model: 16
                    delegate: Item {
                        required property int index
                        anchors.fill: parent
                        rotation: index * 22.5

                        Rectangle {
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: 1.2
                            width: Math.max(1.1, capBody.width * 0.042)
                            height: Math.max(2.6, capBody.height * 0.095)
                            radius: width / 2
                            color: (index % 2 === 0) ? "#47443F" : "#0B0A09"
                            opacity: 0.65
                        }
                    }
                }

                // Beveled matte-black inner cap face
                Rectangle {
                    anchors.centerIn: parent
                    width: parent.width * 0.76
                    height: width
                    radius: width / 2
                    border.width: 0.85
                    border.color: knob.isPushed ? "#FF574D" : "#3E3B37"

                    gradient: Gradient {
                        GradientStop { position: 0.00; color: "#252422" }
                        GradientStop { position: 0.55; color: "#191816" }
                        GradientStop { position: 1.00; color: "#131211" }
                    }
                }

                // Subtle center press glow ring for push encoders
                Rectangle {
                    visible: knob.pushable && knob.isPushed
                    anchors.centerIn: parent
                    width: parent.width * 0.42
                    height: width
                    radius: width / 2
                    color: "#FF3B2F"
                    opacity: 0.35
                }

                // Rotating position pointer notch (-135 deg to +135 deg)
                Item {
                    anchors.fill: parent
                    rotation: -135.0 + knob.clampedValue * 270.0

                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: Math.max(2.4, parent.height * 0.095)
                        width: Math.max(2.1, parent.width * 0.072)
                        height: Math.max(5.5, parent.height * 0.24)
                        radius: width / 2
                        color: knob.isPushed ? "#FF6B60" : "#EAE6DC"
                    }
                }
            }

            MouseArea {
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
                    knob.interacted()
                    if (shiftPush && knob.pushable) {
                        knob._localPushed = true
                        knob.pushStateChanged(true)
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
                        if (knob._localPushed) {
                            knob._localPushed = false
                            knob.pushStateChanged(false)
                        }
                    }
                    if (dragged && Math.abs(stepDy) >= 1) {
                        knob.deltaMoved(stepDy / 80.0)
                        lastY = mouse.y
                    }
                }

                onReleased: function(mouse) {
                    if (shiftPush) {
                        if (knob._localPushed) {
                            knob._localPushed = false
                            knob.pushStateChanged(false)
                        }
                    } else if (!dragged && knob.pushable) {
                        knob.pushStateChanged(true)
                        knob.pushStateChanged(false)
                    }
                    shiftPush = false
                    dragged = false
                }

                onCanceled: {
                    if (knob._localPushed) {
                        knob._localPushed = false
                        knob.pushStateChanged(false)
                    }
                    shiftPush = false
                    dragged = false
                }

                onDoubleClicked: function(mouse) {
                    mouse.accepted = true
                    if (knob.pushable) {
                        knob.interacted()
                        knob.pushStateChanged(true)
                        knob.pushStateChanged(false)
                    }
                }

                onWheel: function(wheel) {
                    wheel.accepted = true
                    knob.interacted()
                    var steps = wheel.angleDelta.y !== 0 ? wheel.angleDelta.y : wheel.angleDelta.x
                    if (steps !== 0) {
                        knob.deltaMoved(steps > 0 ? 0.05 : -0.05)
                    }
                }
            }
        }

        // Crisp minimal silkscreen label & numeric value readout
        Row {
            visible: knob.label.length > 0 || knob.valueText.length > 0
            anchors.top: dialArea.bottom
            anchors.topMargin: 1
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 4

            Text {
                visible: knob.label.length > 0
                text: knob.label
                font.pixelSize: 10
                font.bold: true
                font.letterSpacing: 0.3
                color: knob.selected ? "#FF6E63" : "#C9C4BA"
            }

            Text {
                visible: knob.valueText.length > 0
                text: knob.valueText
                font.pixelSize: 9
                font.family: root.monoFamily
                color: knob.selected ? "#F2ECE1" : "#8F8A80"
            }
        }
    }

    // Authentic Behringer BCR2000 Dark Matte Hardware Button with Integrated Red LED Window
    component BcrHardwareButton: Item {
        id: btn

        property string label: ""
        property bool ledOn: false
        property bool pressed: false
        property bool selected: false
        property color ledColor: "#FF3B2F"
        property color unlitLedColor: "#2C1514"
        property bool compactBar: false
        property bool showLedBar: true

        signal pressStateChanged(bool down)
        signal clicked()

        property bool _localDown: false
        readonly property bool isDown: pressed || _localDown

        Item {
            id: capWrap
            anchors.fill: parent
            scale: btn.isDown ? 0.95 : 1.0
            anchors.verticalCenterOffset: btn.isDown ? 1.0 : 0.0

            Behavior on scale {
                NumberAnimation { duration: 55; easing.type: Easing.OutQuad }
            }

            // Soft warm crimson LED bloom around illuminated or actively pressed keycap
            Rectangle {
                visible: (btn.ledOn || btn.isDown) && btn.showLedBar
                anchors.fill: parent
                anchors.margins: -2.5
                radius: 6.5
                color: btn.ledColor
                opacity: btn.isDown ? 0.34 : 0.22
            }

            // Recessed dark bezel well
            Rectangle {
                anchors.fill: parent
                radius: 4.5
                color: "#0A0908"
                border.width: btn.selected ? 1.5 : 1
                border.color: btn.selected ? "#E85D4A" : "#2D2A26"
            }

            // Matte dark-gray sculpted BCR2000 keycap
            Rectangle {
                id: keycap
                anchors.fill: parent
                anchors.margins: 1.8
                radius: 3.2
                border.width: btn.isDown ? 1.2 : 0.9
                border.color: btn.isDown ? "#FF6B60" : (btn.ledOn ? "#8A332D" : "#44413C")

                gradient: Gradient {
                    GradientStop {
                        position: 0.00
                        color: btn.isDown ? "#242220" : "#353330"
                    }
                    GradientStop {
                        position: 0.55
                        color: btn.isDown ? "#1C1A18" : "#262421"
                    }
                    GradientStop {
                        position: 1.00
                        color: btn.isDown ? "#151412" : "#1D1B19"
                    }
                }

                // Subtle top chamfer specular catchlight
                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.leftMargin: 3
                    anchors.rightMargin: 3
                    anchors.topMargin: 1
                    height: 1
                    color: "#FFFFFF"
                    opacity: btn.isDown ? 0.06 : 0.14
                }

                // Subtle warm red reflection spill across top half of keycap when LED is lit or pressed
                Rectangle {
                    visible: (btn.ledOn || btn.isDown) && btn.showLedBar
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 1
                    height: parent.height * 0.55
                    radius: 2
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: Qt.rgba(btn.ledColor.r, btn.ledColor.g, btn.ledColor.b, btn.isDown ? 0.32 : 0.22) }
                        GradientStop { position: 1.0; color: "transparent" }
                    }
                }

                // Integrated Behringer BCR2000 Red LED Window / Bar
                Rectangle {
                    id: ledWindow
                    visible: btn.showLedBar
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.top: parent.top
                    anchors.topMargin: btn.compactBar ? 3.2 : 4.2
                    width: Math.max(16, parent.width * (btn.compactBar ? 0.44 : 0.48))
                    height: btn.compactBar ? 3.2 : 3.8
                    radius: height / 2
                    color: (btn.ledOn || btn.isDown) ? btn.ledColor : btn.unlitLedColor
                    border.width: 0.5
                    border.color: (btn.ledOn || btn.isDown) ? "#FFA59D" : "#170C0B"

                    // Vivid inner bloom halo when lit or pressed
                    Rectangle {
                        visible: btn.ledOn || btn.isDown
                        anchors.fill: parent
                        anchors.margins: -2.5
                        radius: height / 2
                        color: btn.ledColor
                        opacity: 0.50
                    }

                    // Hot filament highlight
                    Rectangle {
                        visible: btn.ledOn || btn.isDown
                        anchors.centerIn: parent
                        width: parent.width * 0.72
                        height: Math.max(1.2, parent.height * 0.42)
                        radius: height / 2
                        color: "#FFD2CD"
                        opacity: 0.85
                    }
                }

                // Silkscreen keycap legend
                Text {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.leftMargin: 3
                    anchors.rightMargin: 3
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.verticalCenterOffset: btn.showLedBar ? (btn.compactBar ? 3.5 : 4.5) : 0
                    horizontalAlignment: Text.AlignHCenter
                    text: btn.label
                    fontSizeMode: Text.HorizontalFit
                    minimumPixelSize: 8
                    font.pixelSize: 10
                    font.bold: true
                    font.letterSpacing: 0.4
                    color: (btn.ledOn || btn.isDown) ? "#FFF6F2" : "#C5C0B6"
                }
            }
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor

            onPressed: function(mouse) {
                mouse.accepted = true
                btn._localDown = true
                btn.pressStateChanged(true)
            }
            onReleased: function(mouse) {
                var wasDown = btn._localDown
                btn._localDown = false
                if (wasDown) {
                    btn.pressStateChanged(false)
                    if (containsMouse) {
                        btn.clicked()
                    }
                }
            }
            onCanceled: {
                if (btn._localDown) {
                    btn._localDown = false
                    btn.pressStateChanged(false)
                }
            }
        }
    }

    Item {
        id: chassisContainer
        width: root.naturalWidth
        height: root.naturalHeight
        anchors.centerIn: parent
        transformOrigin: Item.Center
        scale: root.panelScale

        // Authentic Behringer BCR2000 Matte Dark-Charcoal Sculpted Metal Chassis
        Rectangle {
            id: chassis
            anchors.fill: parent
            radius: 14
            border.width: 1.6
            border.color: "#45423D"

            gradient: Gradient {
                GradientStop { position: 0.00; color: "#211F1D" }
                GradientStop { position: 0.09; color: "#1A1917" }
                GradientStop { position: 0.86; color: "#151412" }
                GradientStop { position: 1.00; color: "#121110" }
            }

            // Left Sculpted Aluminum / Gunmetal Side Cheek Trim
            Rectangle {
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.margins: 2
                width: 9
                radius: 11
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0.00; color: "#524F49" }
                    GradientStop { position: 0.45; color: "#393632" }
                    GradientStop { position: 0.88; color: "#252320" }
                    GradientStop { position: 1.00; color: "#0B0A09" }
                }
            }

            // Right Sculpted Aluminum / Gunmetal Side Cheek Trim
            Rectangle {
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.margins: 2
                width: 9
                radius: 11
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0.00; color: "#0B0A09" }
                    GradientStop { position: 0.12; color: "#252320" }
                    GradientStop { position: 0.55; color: "#393632" }
                    GradientStop { position: 1.00; color: "#524F49" }
                }
            }

            // Subtle upper slanted metal faceplate catchlight
            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                anchors.topMargin: 2
                height: 36
                radius: 8
                gradient: Gradient {
                    GradientStop { position: 0.0; color: "#15FFFFFF" }
                    GradientStop { position: 1.0; color: "#00FFFFFF" }
                }
            }

            // Corner Recessed Hex Chassis Screws
            Repeater {
                model: [
                    { sx: 18, sy: 10 }, { sx: 902, sy: 10 },
                    { sx: 18, sy: 440 }, { sx: 902, sy: 440 }
                ]
                delegate: Rectangle {
                    required property var modelData
                    x: modelData.sx - 4
                    y: modelData.sy - 4
                    width: 8
                    height: 8
                    radius: 4
                    color: "#282623"
                    border.width: 0.9
                    border.color: "#47443F"

                    Rectangle {
                        anchors.centerIn: parent
                        width: 3
                        height: 3
                        radius: 1.5
                        color: "#0C0B0A"
                    }
                }
            }

            // Top Silkscreen Header: B-CONTROL ROTARY / BCR2000 Branding & Preset / Active Group Indicators
            Item {
                x: 24
                y: 8
                width: root.naturalWidth - 48
                height: 30

                Row {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 10

                    // Signature Behringer crimson accent bar
                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        width: 3.5
                        height: 17
                        radius: 1.5
                        color: "#E03A2F"
                    }

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: "B-CONTROL ROTARY"
                        font.pixelSize: 12
                        font.bold: true
                        font.letterSpacing: 1.6
                        color: "#C4BFB5"
                    }

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: "BCR2000"
                        font.pixelSize: 17
                        font.bold: true
                        font.letterSpacing: 2.2
                        color: "#F3EFE7"
                    }

                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        width: 1
                        height: 14
                        color: "#3A3733"
                    }

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: "32 ENCODERS  ·  15-SEG LED COLLARS"
                        font.pixelSize: 9
                        font.bold: true
                        font.letterSpacing: 1.0
                        color: "#8A857C"
                    }

                    // Warm gunmetal preset badge (zero cool blue cast)
                    Rectangle {
                        objectName: "bcrPresetBadge"
                        anchors.verticalCenter: parent.verticalCenter
                        width: Math.max(108, presetRow.implicitWidth + 18)
                        height: 21
                        radius: 4
                        color: "#141312"
                        border.width: 1
                        border.color: "#3D3A35"

                        Row {
                            id: presetRow
                            anchors.centerIn: parent
                            spacing: 5
                            Text {
                                text: "PRESET"
                                font.pixelSize: 9
                                font.bold: true
                                font.letterSpacing: 0.8
                                color: "#8F8A80"
                            }
                            Text {
                                text: root.presetName
                                font.pixelSize: 10
                                font.bold: true
                                font.family: root.monoFamily
                                color: "#ECE7DD"
                            }
                        }
                    }
                }

                // Active Encoder Group 1..4 Hardware Indicator
                Rectangle {
                    objectName: "bcrActiveGroupBadge"
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    width: 92
                    height: 21
                    radius: 4
                    color: "#251211"
                    border.width: 1.1
                    border.color: "#D9362B"

                    Row {
                        anchors.centerIn: parent
                        spacing: 6
                        Rectangle {
                            anchors.verticalCenter: parent.verticalCenter
                            width: 6
                            height: 6
                            radius: 3
                            color: "#FF3B2F"
                        }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: "GROUP " + (root.activeGroup + 1)
                            font.pixelSize: 10
                            font.bold: true
                            font.letterSpacing: 0.7
                            color: "#FF7B72"
                        }
                    }
                }
            }

            // Subtle silkscreen rule under top header
            Rectangle {
                x: 20
                y: 40
                width: root.naturalWidth - 40
                height: 1
                color: "#2C2A26"
            }

            // Main Control Faceplate: Left 8-Column Matrix + Right Utility Column
            Row {
                x: 18
                y: 46
                spacing: 12

                // Left 8-Column Control Deck (Total width: 722px, height: 392px)
                Column {
                    width: 722
                    spacing: 5

                    // TOP SECTION: 8 Push-Encoders (Active Group P1..P4) with 15-Segment Red LED Collars
                    Rectangle {
                        width: 722
                        height: 98
                        radius: 6
                        color: "#141312"
                        border.width: 1
                        border.color: "#2F2C28"

                        // Subtle crimson top rule signifying the 4-group push encoder bank
                        Rectangle {
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            anchors.topMargin: 1
                            height: 1.5
                            color: "#7A231E"
                        }

                        // Subtle vertical column alignment hairlines between the 8 columns
                        Repeater {
                            model: 7
                            delegate: Rectangle {
                                required property int index
                                x: 5 + 24 + 4 + (index + 1) * 82 + index * 4 + 1.5
                                y: 8
                                width: 1
                                height: parent.height - 16
                                color: "#211F1D"
                            }
                        }

                        Row {
                            anchors.fill: parent
                            anchors.leftMargin: 5
                            anchors.rightMargin: 5
                            anchors.topMargin: 5
                            anchors.bottomMargin: 4
                            spacing: 4

                            // Row silkscreen label (P1..P4 + PUSH)
                            Item {
                                width: 24
                                height: parent.height

                                Column {
                                    anchors.centerIn: parent
                                    spacing: 3

                                    Text {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: "P" + (root.activeGroup + 1)
                                        font.pixelSize: 12
                                        font.bold: true
                                        font.family: root.monoFamily
                                        color: "#FF574D"
                                    }

                                    Text {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: "PUSH"
                                        font.pixelSize: 7
                                        font.bold: true
                                        font.letterSpacing: 0.4
                                        color: "#7C776E"
                                    }
                                }
                            }

                            Repeater {
                                model: 8
                                delegate: Column {
                                    required property int index
                                    readonly property var encItem: root.topEncoderAt(index)
                                    readonly property string baseLabel: encItem.label
                                        ? String(encItem.label)
                                        : ("P" + (root.activeGroup + 1) + "." + (index + 1))
                                    readonly property real encValue: Number(encItem.value !== undefined ? encItem.value : 0.5)
                                    readonly property bool isPushed: Boolean(encItem.pushed)
                                    width: 82
                                    spacing: 2

                                    BcrEncoderKnob {
                                        objectName: "bcrTopEncoder_" + index
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        width: 80
                                        height: 70
                                        segmentCount: 15
                                        value: encValue
                                        ringMode: encItem.ringMode ? String(encItem.ringMode) : "fan"
                                        ledColor: "#FF3B2F"
                                        pushable: true
                                        pushed: isPushed
                                        label: baseLabel
                                        valueText: String(Math.round(Math.max(0, Math.min(1, encValue)) * 127))
                                        selected: root.selectedControlId === ("encoder." + encItem.index)
                                            || root.selectedControlId === ("topEncoder." + index)
                                        onInteracted: root.emitSelect("encoder." + encItem.index, baseLabel, value, "BCR2000 Push Encoder")
                                        onDeltaMoved: function(delta) {
                                            if (root.controller && typeof root.controller.nudgeEncoder === "function") {
                                                root.controller.nudgeEncoder(encItem.index, delta)
                                            }
                                        }
                                        onPushStateChanged: function(down) {
                                            if (root.controller && typeof root.controller.pushEncoder === "function") {
                                                root.controller.pushEncoder(encItem.index, down)
                                            }
                                        }
                                    }

                                    // Interactive Push-Click Pill & LED Feedback (mirrors SwiftUI PushButtonCell)
                                    Rectangle {
                                        id: pushPill
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        width: 56
                                        height: 14
                                        radius: 7
                                        color: (isPushed || pushPillMouse.pressed) ? "#3A1614" : "#1C1A18"
                                        border.width: 0.9
                                        border.color: (isPushed || pushPillMouse.pressed) ? "#FF4A3D" : "#34312D"

                                        Row {
                                            anchors.centerIn: parent
                                            spacing: 4
                                            Rectangle {
                                                anchors.verticalCenter: parent.verticalCenter
                                                width: 4.5
                                                height: 4.5
                                                radius: 2.25
                                                color: (isPushed || pushPillMouse.pressed) ? "#FF3B2F" : "#3A1D1B"
                                            }
                                            Text {
                                                anchors.verticalCenter: parent.verticalCenter
                                                text: (index + 1) + "·PUSH"
                                                font.pixelSize: 8
                                                font.bold: true
                                                font.letterSpacing: 0.3
                                                color: (isPushed || pushPillMouse.pressed) ? "#FF9C95" : "#8F8A80"
                                            }
                                        }

                                        MouseArea {
                                            id: pushPillMouse
                                            anchors.fill: parent
                                            cursorShape: Qt.PointingHandCursor
                                            onPressed: function(mouse) {
                                                mouse.accepted = true
                                                root.emitSelect("encoder." + encItem.index, baseLabel, encValue, "BCR2000 Push Encoder")
                                                if (root.controller && typeof root.controller.pushEncoder === "function") {
                                                    root.controller.pushEncoder(encItem.index, true)
                                                }
                                            }
                                            onReleased: function(mouse) {
                                                if (root.controller && typeof root.controller.pushEncoder === "function") {
                                                    root.controller.pushEncoder(encItem.index, false)
                                                }
                                            }
                                            onCanceled: {
                                                if (root.controller && typeof root.controller.pushEncoder === "function") {
                                                    root.controller.pushEncoder(encItem.index, false)
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // MIDDLE SECTION: 2 Rows x 8 Authentic BCR2000 Wide Rectangular Buttons with Red LED Windows
                    Rectangle {
                        width: 722
                        height: 68
                        radius: 6
                        color: "#141312"
                        border.width: 1
                        border.color: "#2F2C28"

                        Column {
                            anchors.fill: parent
                            anchors.leftMargin: 5
                            anchors.rightMargin: 5
                            anchors.topMargin: 5
                            anchors.bottomMargin: 5
                            spacing: 6

                            Repeater {
                                model: 2
                                delegate: Row {
                                    id: buttonRow
                                    required property int index
                                    spacing: 4

                                    Item {
                                        width: 24
                                        height: 26
                                        Text {
                                            anchors.centerIn: parent
                                            text: "B" + (buttonRow.index + 1)
                                            font.pixelSize: 10
                                            font.bold: true
                                            font.family: root.monoFamily
                                            color: "#9A958B"
                                        }
                                    }

                                    Repeater {
                                        model: 8
                                        delegate: Item {
                                            required property int index
                                            readonly property int btnPos: buttonRow.index * 8 + index
                                            readonly property var btnItem: root.buttonAt(btnPos, "B" + (btnPos + 1))
                                            width: 82
                                            height: 26

                                            BcrHardwareButton {
                                                objectName: "bcrButton_" + btnPos
                                                anchors.centerIn: parent
                                                width: 78
                                                height: 26
                                                compactBar: true
                                                label: btnItem.label ? String(btnItem.label) : ("B" + (btnPos + 1))
                                                ledColor: "#FF3B2F"
                                                ledOn: Boolean(btnItem.ledOn)
                                                pressed: Boolean(btnItem.pressed)
                                                selected: root.selectedControlId === root.buttonIdForPos(btnPos, btnItem)
                                                onPressStateChanged: function(down) {
                                                    var bid = root.buttonIdForPos(btnPos, btnItem)
                                                    root.emitSelect(bid, label, down ? 1.0 : 0.0, "BCR2000 Button")
                                                    if (root.controller && typeof root.controller.pressButton === "function") {
                                                        root.controller.pressButton(bid, down)
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // BOTTOM SECTION: 3 Rows x 8 Lower Rotary Encoders (24 Knobs, Aligned with Columns 1..8)
                    Rectangle {
                        width: 722
                        height: 216
                        radius: 6
                        color: "#141312"
                        border.width: 1
                        border.color: "#2F2C28"

                        // Subtle vertical column alignment hairlines matching top encoders & buttons
                        Repeater {
                            model: 7
                            delegate: Rectangle {
                                required property int index
                                x: 5 + 24 + 4 + (index + 1) * 82 + index * 4 + 1.5
                                y: 8
                                width: 1
                                height: parent.height - 16
                                color: "#1F1D1B"
                            }
                        }

                        Column {
                            anchors.fill: parent
                            anchors.leftMargin: 5
                            anchors.rightMargin: 5
                            anchors.topMargin: 5
                            anchors.bottomMargin: 5
                            spacing: 2

                            Repeater {
                                model: 3
                                delegate: Row {
                                    id: lowerRow
                                    required property int index
                                    spacing: 4

                                    Item {
                                        width: 24
                                        height: 67
                                        Text {
                                            anchors.centerIn: parent
                                            text: "E" + (lowerRow.index + 1)
                                            font.pixelSize: 10
                                            font.bold: true
                                            font.family: root.monoFamily
                                            color: "#9A958B"
                                        }
                                    }

                                    Repeater {
                                        model: 8
                                        delegate: BcrEncoderKnob {
                                            required property int index
                                            readonly property int lowerPos: lowerRow.index * 8 + index
                                            readonly property var encItem: root.lowerEncoderAt(lowerPos)
                                            readonly property string baseLabel: encItem.label
                                                ? String(encItem.label)
                                                : ("E" + (lowerRow.index + 1) + "." + (index + 1))
                                            readonly property real encValue: Number(encItem.value !== undefined ? encItem.value : 0.5)
                                            objectName: "bcrLowerEncoder_" + lowerPos
                                            width: 82
                                            height: 67
                                            segmentCount: 15
                                            value: encValue
                                            ringMode: encItem.ringMode ? String(encItem.ringMode) : "fan"
                                            ledColor: "#FF3B2F"
                                            pushable: false
                                            label: baseLabel
                                            valueText: String(Math.round(Math.max(0, Math.min(1, encValue)) * 127))
                                            selected: root.selectedControlId === ("encoder." + encItem.index)
                                                || root.selectedControlId === ("lowerEncoder." + lowerPos)
                                            onInteracted: root.emitSelect("encoder." + encItem.index, baseLabel, value, "BCR2000 Lower Encoder")
                                            onDeltaMoved: function(delta) {
                                                if (root.controller && typeof root.controller.nudgeEncoder === "function") {
                                                    root.controller.nudgeEncoder(encItem.index, delta)
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                // RIGHT CONTROL COLUMN (Matching Real BCR2000 Layout: Display, Status LEDs, Encoder Groups, Local Keys, Preset, User 1..4)
                Rectangle {
                    width: 150
                    height: 392
                    radius: 6
                    color: "#141312"
                    border.width: 1
                    border.color: "#2F2C28"

                    Column {
                        anchors.fill: parent
                        anchors.margins: 8
                        spacing: 5

                        // 1. 4-Digit Red 7-Segment LED Display in Glossy Black Recessed Bezel
                        Column {
                            width: parent.width
                            spacing: 2

                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: "DISPLAY"
                                font.pixelSize: 8
                                font.bold: true
                                font.letterSpacing: 1.3
                                color: "#A8A39A"
                            }

                            Rectangle {
                                objectName: "bcr2000Display"
                                width: parent.width
                                height: 40
                                radius: 5
                                color: "#090807"
                                border.width: 1
                                border.color: "#36332F"

                                SevenSegmentDisplay {
                                    id: bcrDisplay
                                    objectName: "bcrSevenSegDisplay"
                                    anchors.fill: parent
                                    anchors.margins: 2
                                    digitCount: 4
                                    text: root.displayText
                                    segmentColor: "#FF3B2F"
                                    bezelColor: "#0B0A09"
                                    glassColor: "#140404"
                                    selected: root.selectedControlId === "display"

                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: root.emitSelect("display", "4-Digit LED Display", 0.0, root.displayText)
                                    }
                                }

                                // Subtle glossy acrylic reflection across top of display bezel
                                Rectangle {
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.top: parent.top
                                    anchors.margins: 3
                                    height: 10
                                    radius: 3
                                    gradient: Gradient {
                                        GradientStop { position: 0.0; color: "#1AFFFFFF" }
                                        GradientStop { position: 1.0; color: "#00FFFFFF" }
                                    }
                                }
                            }

                            Text {
                                width: parent.width
                                horizontalAlignment: Text.AlignHCenter
                                elide: Text.ElideRight
                                text: root.presetName
                                font.pixelSize: 8
                                font.family: root.monoFamily
                                color: "#B8B3A9"
                            }
                        }

                        // 2. USB MODE / MIDI IN / OUT A / OUT B Status LEDs
                        Row {
                            anchors.horizontalCenter: parent.horizontalCenter
                            spacing: 9
                            Repeater {
                                model: [
                                    { label: "USB",   lit: true  },
                                    { label: "IN",    lit: true  },
                                    { label: "OUT A", lit: false },
                                    { label: "OUT B", lit: false }
                                ]
                                delegate: Column {
                                    required property var modelData
                                    spacing: 2

                                    Item {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        width: 7
                                        height: 7

                                        Rectangle {
                                            visible: modelData.lit
                                            anchors.centerIn: parent
                                            width: 9
                                            height: 9
                                            radius: 4.5
                                            color: "#FF3B2F"
                                            opacity: 0.35
                                        }

                                        Rectangle {
                                            anchors.centerIn: parent
                                            width: 5
                                            height: 5
                                            radius: 2.5
                                            color: modelData.lit ? "#FF3B2F" : "#2C1615"
                                            border.width: 0.5
                                            border.color: modelData.lit ? "#FFA098" : "#180C0B"
                                        }
                                    }

                                    Text {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: modelData.label
                                        font.pixelSize: 8
                                        font.bold: true
                                        font.letterSpacing: 0.3
                                        color: "#9A958B"
                                    }
                                }
                            }
                        }

                        Rectangle { width: parent.width; height: 1; color: "#2D2A26" }

                        // 3. ENCODER GROUPS (1..4) 2x2 Dark Square Buttons with Red LED Windows
                        Column {
                            width: parent.width
                            spacing: 3

                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: "ENCODER GROUPS"
                                font.pixelSize: 8
                                font.bold: true
                                font.letterSpacing: 0.9
                                color: "#B2ADA4"
                            }

                            Grid {
                                anchors.horizontalCenter: parent.horizontalCenter
                                columns: 2
                                columnSpacing: 6
                                rowSpacing: 4

                                Repeater {
                                    model: 4
                                    delegate: BcrHardwareButton {
                                        required property int index
                                        objectName: "bcrGroupButton_" + index
                                        width: 63
                                        height: 24
                                        compactBar: true
                                        label: String(index + 1)
                                        ledColor: "#FF3B2F"
                                        ledOn: root.activeGroup === index
                                        pressed: false
                                        selected: root.selectedControlId === ("group." + index)
                                        onClicked: root.emitGroup(index)
                                    }
                                }
                            }
                        }

                        Rectangle { width: parent.width; height: 1; color: "#2D2A26" }

                        // 4. Device-Local Programming Keys (STORE / LEARN / EDIT / EXIT — hardware-only, no MIDI I/O)
                        Column {
                            width: parent.width
                            spacing: 3

                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: "EDIT / 设备本地键"
                                font.pixelSize: 8
                                font.bold: true
                                font.letterSpacing: 0.7
                                color: "#7E7A72"
                            }

                            Grid {
                                anchors.horizontalCenter: parent.horizontalCenter
                                columns: 2
                                columnSpacing: 6
                                rowSpacing: 4

                                Repeater {
                                    model: [
                                        { keyName: "Store", caption: "STORE" },
                                        { keyName: "Learn", caption: "LEARN" },
                                        { keyName: "Edit",  caption: "EDIT"  },
                                        { keyName: "Exit",  caption: "EXIT"  }
                                    ]
                                    delegate: Rectangle {
                                        required property var modelData
                                        objectName: "bcrLocalButton_" + modelData.keyName
                                        width: 63
                                        height: 22
                                        radius: 4
                                        color: "#151412"
                                        border.width: 0.9
                                        border.color: "#2B2926"
                                        opacity: 0.62

                                        Text {
                                            anchors.centerIn: parent
                                            text: modelData.caption
                                            font.pixelSize: 9
                                            font.bold: true
                                            font.letterSpacing: 0.3
                                            color: "#8E8A82"
                                        }

                                        Text {
                                            anchors.right: parent.right
                                            anchors.top: parent.top
                                            anchors.rightMargin: 3
                                            anchors.topMargin: 1
                                            text: "\u2298"
                                            font.pixelSize: 7
                                            color: "#6B6760"
                                        }
                                    }
                                }
                            }
                        }

                        Rectangle { width: parent.width; height: 1; color: "#2D2A26" }

                        // 5. PRESET Navigation Keys (◄ / ► — device-local preset switch above USER buttons)
                        Column {
                            width: parent.width
                            spacing: 3

                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: "PRESET"
                                font.pixelSize: 8
                                font.bold: true
                                font.letterSpacing: 1.2
                                color: "#8F8A80"
                            }

                            Row {
                                anchors.horizontalCenter: parent.horizontalCenter
                                spacing: 6

                                BcrHardwareButton {
                                    objectName: "bcrPresetPrevButton"
                                    width: 63
                                    height: 22
                                    compactBar: true
                                    showLedBar: false
                                    label: "\u25C4"
                                    ledOn: false
                                    selected: root.selectedControlId === "preset.prev"
                                    onClicked: root.emitSelect("preset.prev", "Preset Previous", -1.0, "BCR2000 Preset (Local)")
                                }

                                BcrHardwareButton {
                                    objectName: "bcrPresetNextButton"
                                    width: 63
                                    height: 22
                                    compactBar: true
                                    showLedBar: false
                                    label: "\u25BA"
                                    ledOn: false
                                    selected: root.selectedControlId === "preset.next"
                                    onClicked: root.emitSelect("preset.next", "Preset Next", 1.0, "BCR2000 Preset (Local)")
                                }
                            }
                        }

                        Rectangle { width: parent.width; height: 1; color: "#2D2A26" }

                        // 6. USER Custom Buttons (U1..U4 -> buttons 16..19 / userButton.1.1..4, MIDI Ch 16 CC 48..51)
                        Column {
                            width: parent.width
                            spacing: 3

                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: "USER"
                                font.pixelSize: 8
                                font.bold: true
                                font.letterSpacing: 1.2
                                color: "#B2ADA4"
                            }

                            Grid {
                                anchors.horizontalCenter: parent.horizontalCenter
                                columns: 2
                                columnSpacing: 6
                                rowSpacing: 4

                                Repeater {
                                    model: [
                                        { pos: 16, keyName: "U1", caption: "U1" },
                                        { pos: 17, keyName: "U2", caption: "U2" },
                                        { pos: 18, keyName: "U3", caption: "U3" },
                                        { pos: 19, keyName: "U4", caption: "U4" }
                                    ]
                                    delegate: BcrHardwareButton {
                                        required property var modelData
                                        readonly property var btnItem: root.buttonAt(modelData.pos, modelData.caption)
                                        objectName: "bcrUserButton_" + modelData.keyName
                                        width: 63
                                        height: 28
                                        compactBar: true
                                        label: modelData.caption
                                        ledColor: "#FF3B2F"
                                        ledOn: Boolean(btnItem.ledOn)
                                        pressed: Boolean(btnItem.pressed)
                                        selected: root.selectedControlId === root.buttonIdForPos(modelData.pos, btnItem)
                                        onPressStateChanged: function(down) {
                                            var bid = root.buttonIdForPos(modelData.pos, btnItem)
                                            root.emitSelect(bid, modelData.caption, down ? 1.0 : 0.0, "BCR2000 User Button")
                                            if (root.controller && typeof root.controller.pressButton === "function") {
                                                root.controller.pressButton(bid, down)
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
