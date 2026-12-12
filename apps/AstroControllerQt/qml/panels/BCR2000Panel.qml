import QtQuick

Item {
    id: root

    property var controller: null

    // Faithful Behringer BCR2000 tabletop proportions (real hardware: 330 x 300 mm)
    readonly property real naturalWidth: 810
    readonly property real naturalHeight: 600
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

    // Authentic Behringer BCR2000 powder-coated steel-blue chassis & enamel scribble strip palette
    readonly property color faceplateTop: "#36455B"
    readonly property color faceplateMid: "#2D3B4F"
    readonly property color faceplateLow: "#243042"
    readonly property color recessedZone: "#232F40"
    readonly property color silkscreenPrimary: "#ECF1F8"
    readonly property color silkscreenMuted: "#B7C6DA"
    readonly property color silkscreenRule: "#A3B4C9"
    readonly property color scribbleTop: "#F3F5F9"
    readonly property color scribbleMid: "#EEF1F6"
    readonly property color scribbleBottom: "#E1E6EE"
    readonly property color scribbleInk: "#151D29"
    readonly property color scribbleInkMuted: "#475569"
    readonly property color bcrLedRed: "#FF3B22"
    readonly property color bcrLedUnlit: "#421B1F"
    readonly property color bcrButtonLedUnlit: "#652528"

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

    // Authentic Behringer BCR2000 Endless Rotary Encoder:
    // Jet-black recessed LED collar + 15 red-orange LED segments + fluted matte-black skirt + satin gunmetal concave cap
    component BcrEncoderKnob: Item {
        id: knob

        property real value: 0.5
        property int segmentCount: 15
        property string ringMode: "fan"
        property color ledColor: root.bcrLedRed
        property color unlitLedColor: root.bcrLedUnlit
        property bool pushable: false
        property bool pushed: false
        property bool selected: false

        signal deltaMoved(real delta)
        signal pushStateChanged(bool down)
        signal interacted()

        property bool _localPushed: false
        readonly property bool isPushed: pushed || _localPushed
        readonly property real clampedValue: Math.max(0.0, Math.min(1.0, isFinite(value) ? value : 0.0))
        readonly property real dialSize: Math.max(30, Math.min(width, height))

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
            anchors.centerIn: parent

            // Outer recessed shadow chamfer on steel-blue faceplate
            Rectangle {
                anchors.fill: parent
                radius: width / 2
                color: "#0A0D12"
                border.width: knob.selected ? 1.8 : 1.0
                border.color: knob.selected ? "#FF5D4D" : "#4A5B73"
            }

            // Deep jet-black LED collar housing
            Rectangle {
                anchors.fill: parent
                anchors.margins: 1.5
                radius: width / 2
                color: "#080A0E"
            }

            // 15-Segment Red-Orange LED Collar (-135 deg to +135 deg)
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

                    // Warm crimson-orange bloom halo when lit
                    Rectangle {
                        visible: ledSeg.lit
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: Math.max(0.5, dialArea.height * 0.016)
                        width: Math.max(5.8, dialArea.width * 0.125)
                        height: Math.max(7.5, dialArea.height * 0.155)
                        radius: width / 2
                        color: knob.ledColor
                        opacity: 0.48
                    }

                    // Crisp radial LED pill lens
                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: Math.max(1.8, dialArea.height * 0.044)
                        width: Math.max(2.6, dialArea.width * 0.058)
                        height: Math.max(4.6, dialArea.height * 0.110)
                        radius: width / 2
                        color: ledSeg.lit ? knob.ledColor : knob.unlitLedColor
                        border.width: ledSeg.lit ? 0.5 : 0.35
                        border.color: ledSeg.lit ? "#FFC0B0" : "#160E11"
                    }
                }
            }

            // Deep drop-shadow well beneath rotary skirt
            Rectangle {
                anchors.centerIn: parent
                width: dialArea.width * 0.65
                height: width
                radius: width / 2
                color: "#05070A"
            }

            // Authentic Behringer BCR2000 Endless Rotary Cap (fluted black skirt + satin gunmetal concave top)
            Item {
                id: capBody
                anchors.centerIn: parent
                width: dialArea.width * 0.57
                height: width
                scale: knob.isPushed ? 0.91 : 1.0
                anchors.verticalCenterOffset: knob.isPushed ? 1.3 : 0.0

                Behavior on scale {
                    NumberAnimation { duration: 55; easing.type: Easing.OutQuad }
                }

                // Matte black rubberized fluted outer skirt
                Rectangle {
                    anchors.fill: parent
                    radius: width / 2
                    border.width: 1.0
                    border.color: knob.isPushed ? "#FF6B5C" : "#38404C"

                    gradient: Gradient {
                        GradientStop { position: 0.00; color: "#2F3540" }
                        GradientStop { position: 0.42; color: "#1A1E25" }
                        GradientStop { position: 1.00; color: "#0D0F13" }
                    }
                }

                // 16 Tactile radial rubber grip flutes that rotate subtly with encoder motion
                Item {
                    anchors.fill: parent
                    rotation: knob.clampedValue * 270.0

                    Repeater {
                        model: 16
                        delegate: Item {
                            required property int index
                            anchors.fill: parent
                            rotation: index * 22.5

                            Rectangle {
                                anchors.horizontalCenter: parent.horizontalCenter
                                y: 1.0
                                width: Math.max(1.2, capBody.width * 0.046)
                                height: Math.max(2.6, capBody.height * 0.11)
                                radius: width / 2
                                color: (index % 2 === 0) ? "#525B6B" : "#080A0D"
                                opacity: 0.74
                            }
                        }
                    }
                }

                // Signature BCR2000 beveled bright gunmetal rim ring around the top cap
                Rectangle {
                    anchors.centerIn: parent
                    width: parent.width * 0.77
                    height: width
                    radius: width / 2
                    border.width: 1.15
                    border.color: knob.isPushed ? "#FF6252" : "#6A7689"

                    gradient: Gradient {
                        GradientStop { position: 0.00; color: "#586375" }
                        GradientStop { position: 0.36; color: "#323945" }
                        GradientStop { position: 1.00; color: "#1B2028" }
                    }
                }

                // Inner satin concave dished top face
                Rectangle {
                    anchors.centerIn: parent
                    width: parent.width * 0.62
                    height: width
                    radius: width / 2
                    border.width: 0.6
                    border.color: "#151920"

                    gradient: Gradient {
                        GradientStop { position: 0.00; color: "#20262F" }
                        GradientStop { position: 0.52; color: "#313946" }
                        GradientStop { position: 1.00; color: "#4D5768" }
                    }
                }

                // Subtle specular rim catchlight on upper lip
                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: parent.height * 0.14
                    width: parent.width * 0.38
                    height: 1.4
                    radius: 0.7
                    color: "#C4D1E3"
                    opacity: 0.42
                }

                // Subtle crimson center glow when a top push-encoder is actively pressed
                Rectangle {
                    visible: knob.pushable && knob.isPushed
                    anchors.centerIn: parent
                    width: parent.width * 0.44
                    height: width
                    radius: width / 2
                    color: knob.ledColor
                    opacity: 0.38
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
    }

    // Authentic Behringer BCR2000 Sculpted Dark Charcoal Hardware Button with Integrated Red LED Lens Window
    component BcrHardwareButton: Item {
        id: btn

        property string label: ""
        property bool ledOn: false
        property bool pressed: false
        property bool selected: false
        property color ledColor: root.bcrLedRed
        property color unlitLedColor: root.bcrButtonLedUnlit
        property bool showLedBar: true
        property bool compactLed: false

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
                NumberAnimation { duration: 50; easing.type: Easing.OutQuad }
            }

            // Warm red-orange outer bloom when illuminated or pressed
            Rectangle {
                visible: (btn.ledOn || btn.isDown) && btn.showLedBar
                anchors.fill: parent
                anchors.margins: -2.2
                radius: 5.5
                color: btn.ledColor
                opacity: btn.isDown ? 0.34 : 0.24
            }

            // Deep recessed bezel well on steel-blue faceplate
            Rectangle {
                anchors.fill: parent
                radius: 4.0
                color: "#090C11"
                border.width: btn.selected ? 1.5 : 0.9
                border.color: btn.selected ? "#FF5D4D" : "#4A5B74"
            }

            // Dark charcoal rubberized molded BCR2000 keycap
            Rectangle {
                id: keycap
                anchors.fill: parent
                anchors.margins: 1.6
                radius: 2.8
                border.width: btn.isDown ? 1.1 : 0.85
                border.color: btn.isDown ? "#FF6B5C" : (btn.ledOn ? "#92352C" : "#515A69")

                gradient: Gradient {
                    GradientStop { position: 0.00; color: btn.isDown ? "#22262E" : "#3B4250" }
                    GradientStop { position: 0.50; color: btn.isDown ? "#191C22" : "#262B35" }
                    GradientStop { position: 1.00; color: btn.isDown ? "#12151A" : "#1A1F27" }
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
                    color: "#DCE6F4"
                    opacity: btn.isDown ? 0.08 : 0.22
                }

                // Tactile concave finger dish depression on center of cap
                Rectangle {
                    anchors.centerIn: parent
                    width: parent.width - 6
                    height: parent.height - 5
                    radius: 2
                    color: "#000000"
                    opacity: 0.16
                }

                // Subtle crimson light spill across cap surface when LED is lit
                Rectangle {
                    visible: (btn.ledOn || btn.isDown) && btn.showLedBar
                    anchors.fill: parent
                    anchors.margins: 1
                    radius: 2
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: Qt.rgba(btn.ledColor.r, btn.ledColor.g, btn.ledColor.b, btn.isDown ? 0.32 : 0.22) }
                        GradientStop { position: 1.0; color: "transparent" }
                    }
                }

                // Integrated Behringer Rectangular Red LED Lens Window
                Rectangle {
                    visible: btn.showLedBar
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.verticalCenterOffset: btn.label.length > 0 ? -4.5 : -1.0
                    width: Math.max(16, parent.width * (btn.compactLed ? 0.48 : 0.52))
                    height: btn.compactLed ? 3.8 : 4.4
                    radius: 1.8
                    color: (btn.ledOn || btn.isDown) ? btn.ledColor : btn.unlitLedColor
                    border.width: 0.6
                    border.color: (btn.ledOn || btn.isDown) ? "#FFB8A8" : "#2D1114"

                    // Subtle translucent acrylic lens sheen when unlit (clearly off, visibly ruby-red)
                    Rectangle {
                        visible: !(btn.ledOn || btn.isDown)
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.leftMargin: 1.5
                        anchors.rightMargin: 1.5
                        anchors.topMargin: 0.7
                        height: 1.1
                        radius: 0.5
                        color: "#9E4548"
                        opacity: 0.45
                    }

                    // Vivid LED glow halo
                    Rectangle {
                        visible: btn.ledOn || btn.isDown
                        anchors.fill: parent
                        anchors.margins: -2.6
                        radius: height / 2
                        color: btn.ledColor
                        opacity: 0.50
                    }

                    // Hot filament highlight
                    Rectangle {
                        visible: btn.ledOn || btn.isDown
                        anchors.centerIn: parent
                        width: parent.width * 0.74
                        height: Math.max(1.3, parent.height * 0.40)
                        radius: height / 2
                        color: "#FFDDD4"
                        opacity: 0.90
                    }
                }

                // Optional cap legend (used for PRESET arrow keys)
                Text {
                    visible: btn.label.length > 0
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.leftMargin: 3
                    anchors.rightMargin: 3
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.verticalCenterOffset: btn.showLedBar ? 4.5 : 0
                    horizontalAlignment: Text.AlignHCenter
                    text: btn.label
                    fontSizeMode: Text.HorizontalFit
                    minimumPixelSize: 8
                    font.pixelSize: 10
                    font.bold: true
                    color: (btn.ledOn || btn.isDown) ? "#FFF5F0" : "#DCE5F0"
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

    // Authentic Behringer BCR2000 White Enamel Scribble Strip Bar
    component BcrScribbleStrip: Rectangle {
        id: strip
        radius: 2.0
        border.width: 0.9
        border.color: "#141C27"

        gradient: Gradient {
            GradientStop { position: 0.00; color: root.scribbleTop }
            GradientStop { position: 0.18; color: root.scribbleMid }
            GradientStop { position: 1.00; color: root.scribbleBottom }
        }

        // Subtle inner top recess shadow for crisp enamel depth
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 1
            height: 1.4
            color: "#A4B0C0"
            opacity: 0.36
        }
    }

    Item {
        id: chassisContainer
        width: root.naturalWidth
        height: root.naturalHeight
        anchors.centerIn: parent
        transformOrigin: Item.Center
        scale: root.panelScale

        // Outer Behringer BCR2000 Hardware Chassis
        Rectangle {
            id: chassis
            anchors.fill: parent
            radius: 13
            color: "#1B222C"
            border.width: 1.4
            border.color: "#4C5A6E"
            clip: true

            // Left Molded Charcoal-Slate End Cheek
            Rectangle {
                x: 0
                y: 0
                width: 15
                height: parent.height
                radius: 12
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0.00; color: "#3C4554" }
                    GradientStop { position: 0.36; color: "#2A313D" }
                    GradientStop { position: 0.84; color: "#1D222B" }
                    GradientStop { position: 1.00; color: "#0D1117" }
                }
            }

            // Right Molded Charcoal-Slate End Cheek
            Rectangle {
                x: parent.width - 15
                y: 0
                width: 15
                height: parent.height
                radius: 12
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0.00; color: "#0D1117" }
                    GradientStop { position: 0.16; color: "#1D222B" }
                    GradientStop { position: 0.64; color: "#2A313D" }
                    GradientStop { position: 1.00; color: "#3C4554" }
                }
            }

            // Center Powder-Coated Behringer Steel-Blue Metallic Faceplate Body
            Item {
                id: metalBody
                x: 15
                y: 1
                width: root.naturalWidth - 30
                height: root.naturalHeight - 2

                // 1. TOP SLOPED METALLIC HOOD LIP (real BCR2000 angled upper casing)
                Rectangle {
                    x: 0
                    y: 0
                    width: parent.width
                    height: 20
                    gradient: Gradient {
                        GradientStop { position: 0.00; color: "#687B96" }
                        GradientStop { position: 0.28; color: "#51637D" }
                        GradientStop { position: 0.78; color: "#3B4B62" }
                        GradientStop { position: 1.00; color: "#253143" }
                    }

                    // Specular catchlight along top metallic chamfer
                    Rectangle {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.topMargin: 1.5
                        height: 1.5
                        color: "#B4C6DF"
                        opacity: 0.48
                    }

                    // Crease shadow separating top hood from upper deck
                    Rectangle {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        height: 2
                        color: "#111721"
                    }
                }

                // 2. UPPER TILTED DECK SURFACE (continuous Behringer cool steel-blue faceplate)
                Rectangle {
                    id: upperDeckSurface
                    x: 0
                    y: 20
                    width: parent.width
                    height: 214
                    gradient: Gradient {
                        GradientStop { position: 0.00; color: root.faceplateTop }
                        GradientStop { position: 0.18; color: root.faceplateMid }
                        GradientStop { position: 0.84; color: "#283548" }
                        GradientStop { position: 1.00; color: root.faceplateLow }
                    }

                    // LEFT 8-COLUMN UPPER MATRIX (x: 9, width: 594)
                    Item {
                        id: upperLeftDeck
                        x: 9
                        y: 6
                        width: 594
                        height: 202

                        // ROW 1: 8 TOP PUSH-ENCODERS (Active Group 1..4) directly on steel-blue faceplate
                        Row {
                            x: 3
                            y: 3
                            spacing: 4

                            Repeater {
                                model: 8
                                delegate: Column {
                                    required property int index
                                    readonly property var encItem: root.topEncoderAt(index)
                                    readonly property string baseLabel: encItem.label
                                        ? String(encItem.label)
                                        : ("G" + (root.activeGroup + 1) + "\u00B7E" + (index + 1))
                                    readonly property real encValue: Number(encItem.value !== undefined ? encItem.value : 0.5)
                                    readonly property int midiVal: Math.round(Math.max(0, Math.min(1, encValue)) * 127)
                                    readonly property bool isPushed: Boolean(encItem.pushed)
                                    readonly property bool isSelected: root.selectedControlId === ("encoder." + encItem.index)
                                        || root.selectedControlId === ("topEncoder." + index)
                                    width: 70
                                    spacing: 2

                                    BcrEncoderKnob {
                                        objectName: "bcrTopEncoder_" + index
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        width: 62
                                        height: 62
                                        segmentCount: 15
                                        value: encValue
                                        ringMode: encItem.ringMode ? String(encItem.ringMode) : "fan"
                                        ledColor: root.bcrLedRed
                                        pushable: true
                                        pushed: isPushed
                                        selected: isSelected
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

                                    // Sleek dark silkscreen legend & push-click strip (matches dark band under real top encoders)
                                    Rectangle {
                                        id: topPushStrip
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        width: 66
                                        height: 15
                                        radius: 2.5
                                        color: (isPushed || topPushMouse.pressed)
                                            ? "#4E1B1A"
                                            : (isSelected ? "#1D2838" : "#1C2636")
                                        border.width: (isPushed || topPushMouse.pressed) ? 0.9 : 0.6
                                        border.color: (isPushed || topPushMouse.pressed)
                                            ? "#FF4E3B"
                                            : (isSelected ? "#A8B8CE" : "#3F4F66")

                                        Row {
                                            anchors.centerIn: parent
                                            spacing: 3

                                            Rectangle {
                                                anchors.verticalCenter: parent.verticalCenter
                                                width: 4
                                                height: 4
                                                radius: 2
                                                color: (isPushed || topPushMouse.pressed) ? "#FF3B22" : "#4A2729"
                                            }

                                            Text {
                                                anchors.verticalCenter: parent.verticalCenter
                                                text: baseLabel
                                                font.pixelSize: 9
                                                font.bold: true
                                                color: (isPushed || topPushMouse.pressed) ? "#FFD2CA" : (isSelected ? "#FFFFFF" : "#E0E7F1")
                                            }

                                            Text {
                                                anchors.verticalCenter: parent.verticalCenter
                                                text: String(midiVal)
                                                font.pixelSize: 8
                                                font.family: root.monoFamily
                                                color: (isPushed || topPushMouse.pressed) ? "#FFB4A8" : "#9DB0C8"
                                            }
                                        }

                                        MouseArea {
                                            id: topPushMouse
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

                        // Authentic Behringer white silkscreen frame enclosing the 2x8 button bank & scribble strips
                        Rectangle {
                            x: 0
                            y: 86
                            width: parent.width
                            height: 114
                            radius: 4
                            color: "#222E3F"
                            border.width: 1.0
                            border.color: root.silkscreenRule

                            Column {
                                x: 3
                                y: 6
                                spacing: 7

                                Repeater {
                                    model: 2
                                    delegate: Column {
                                        id: btnBankRow
                                        required property int index
                                        spacing: 3

                                        // 8 Dark Molded Hardware Buttons with Red LED Windows
                                        Row {
                                            spacing: 4
                                            Repeater {
                                                model: 8
                                                delegate: Item {
                                                    required property int index
                                                    readonly property int btnPos: btnBankRow.index * 8 + index
                                                    readonly property var btnItem: root.buttonAt(btnPos, "B" + (btnPos + 1))
                                                    width: 70
                                                    height: 25

                                                    BcrHardwareButton {
                                                        objectName: "bcrButton_" + btnPos
                                                        anchors.centerIn: parent
                                                        width: 58
                                                        height: 24
                                                        showLedBar: true
                                                        ledColor: root.bcrLedRed
                                                        ledOn: Boolean(btnItem.ledOn)
                                                        pressed: Boolean(btnItem.pressed)
                                                        selected: root.selectedControlId === root.buttonIdForPos(btnPos, btnItem)
                                                        onPressStateChanged: function(down) {
                                                            var bid = root.buttonIdForPos(btnPos, btnItem)
                                                            var lbl = btnItem.label ? String(btnItem.label) : ("B" + (btnPos + 1))
                                                            root.emitSelect(bid, lbl, down ? 1.0 : 0.0, "BCR2000 Button")
                                                            if (root.controller && typeof root.controller.pressButton === "function") {
                                                                root.controller.pressButton(bid, down)
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }

                                        // Iconic Continuous White Scribble Strip directly beneath button row
                                        BcrScribbleStrip {
                                            width: 588
                                            height: 19

                                            Row {
                                                anchors.fill: parent
                                                spacing: 4

                                                Repeater {
                                                    model: 8
                                                    delegate: Item {
                                                        required property int index
                                                        readonly property int btnPos: btnBankRow.index * 8 + index
                                                        readonly property var btnItem: root.buttonAt(btnPos, "B" + (btnPos + 1))
                                                        readonly property string btnLabel: btnItem.label ? String(btnItem.label) : ("B" + (btnPos + 1))
                                                        readonly property bool isSel: root.selectedControlId === root.buttonIdForPos(btnPos, btnItem)
                                                        readonly property bool isLit: Boolean(btnItem.ledOn) || Boolean(btnItem.pressed)
                                                        width: 70
                                                        height: parent.height

                                                        // Subtle divider tick between scribble strip slots
                                                        Rectangle {
                                                            visible: index > 0
                                                            x: -2.5
                                                            y: 3.5
                                                            width: 1
                                                            height: parent.height - 7
                                                            color: "#CFD7E2"
                                                            opacity: 0.72
                                                        }

                                                        // Subtle active/selection underline accent on strip
                                                        Rectangle {
                                                            visible: isSel || isLit
                                                            anchors.left: parent.left
                                                            anchors.right: parent.right
                                                            anchors.bottom: parent.bottom
                                                            anchors.leftMargin: 6
                                                            anchors.rightMargin: 6
                                                            anchors.bottomMargin: 1.2
                                                            height: 2
                                                            radius: 1
                                                            color: isSel ? "#D92D20" : "#E05246"
                                                            opacity: isSel ? 0.95 : 0.65
                                                        }

                                                        Text {
                                                            anchors.centerIn: parent
                                                            width: parent.width - 6
                                                            horizontalAlignment: Text.AlignHCenter
                                                            elide: Text.ElideRight
                                                            text: btnLabel
                                                            font.pixelSize: 10
                                                            font.bold: true
                                                            font.letterSpacing: 0.3
                                                            color: isSel ? "#C62319" : root.scribbleInk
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

                    // RIGHT UPPER UTILITY BLOCK: 4-Digit Red LED Display, Encoder Groups (with White Strips), USB/MIDI Status LEDs
                    Item {
                        id: upperRightDeck
                        x: 615
                        y: 6
                        width: 156
                        height: 202

                        // 1. 4-Digit Red 7-Segment LED Display in Deep Recessed Smoked Bezel with Crisp White Silkscreen Frame
                        Rectangle {
                            objectName: "bcr2000Display"
                            x: 0
                            y: 0
                            width: parent.width
                            height: 44
                            radius: 5
                            color: "#090C11"
                            border.width: 1.2
                            border.color: root.silkscreenMuted

                            SevenSegmentDisplay {
                                id: bcrDisplay
                                objectName: "bcrSevenSegDisplay"
                                anchors.fill: parent
                                anchors.margins: 3
                                digitCount: 4
                                text: root.displayText
                                segmentColor: root.bcrLedRed
                                bezelColor: "#080A0F"
                                glassColor: "#140506"
                                selected: root.selectedControlId === "display"

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: root.emitSelect("display", "4-Digit LED Display", 0.0, root.displayText)
                                }
                            }

                            // Subtle smoked-acrylic lens reflection
                            Rectangle {
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.top: parent.top
                                anchors.margins: 4
                                height: 10
                                radius: 2
                                gradient: Gradient {
                                    GradientStop { position: 0.0; color: "#1CFFFFFF" }
                                    GradientStop { position: 1.0; color: "#00FFFFFF" }
                                }
                            }
                        }

                        // 2. ENCODER GROUPS (1..4) in Crisp White-Outlined Silkscreen Box with White Scribble Strips
                        Rectangle {
                            x: 0
                            y: 54
                            width: parent.width
                            height: 101
                            radius: 4
                            color: root.recessedZone
                            border.width: 1.0
                            border.color: root.silkscreenRule

                            // Section title cleanly embedded along top silkscreen border
                            Rectangle {
                                anchors.horizontalCenter: parent.horizontalCenter
                                y: -5
                                width: encGroupTitle.implicitWidth + 10
                                height: 10
                                color: root.faceplateMid

                                Text {
                                    id: encGroupTitle
                                    anchors.centerIn: parent
                                    text: "ENCODER GROUPS"
                                    font.pixelSize: 8
                                    font.bold: true
                                    font.letterSpacing: 0.7
                                    color: root.silkscreenPrimary
                                }
                            }

                            Column {
                                anchors.fill: parent
                                anchors.leftMargin: 7
                                anchors.rightMargin: 7
                                anchors.topMargin: 9
                                anchors.bottomMargin: 5
                                spacing: 4

                                Repeater {
                                    model: 2
                                    delegate: Column {
                                        id: grpPairRow
                                        required property int index
                                        spacing: 2.5

                                        Row {
                                            spacing: 8
                                            Repeater {
                                                model: 2
                                                delegate: BcrHardwareButton {
                                                    required property int index
                                                    readonly property int groupIdx: grpPairRow.index * 2 + index
                                                    objectName: "bcrGroupButton_" + groupIdx
                                                    width: 67
                                                    height: 22
                                                    compactLed: true
                                                    showLedBar: true
                                                    ledColor: root.bcrLedRed
                                                    ledOn: root.activeGroup === groupIdx
                                                    pressed: false
                                                    selected: root.selectedControlId === ("group." + groupIdx)
                                                    onClicked: root.emitGroup(groupIdx)
                                                }
                                            }
                                        }

                                        // White scribble strip beneath each Encoder Group pair
                                        BcrScribbleStrip {
                                            width: 142
                                            height: 15

                                            Row {
                                                anchors.fill: parent
                                                Repeater {
                                                    model: 2
                                                    delegate: Item {
                                                        required property int index
                                                        readonly property int groupIdx: grpPairRow.index * 2 + index
                                                        readonly property bool isActive: root.activeGroup === groupIdx
                                                        width: 71
                                                        height: parent.height

                                                        Rectangle {
                                                            visible: index === 1
                                                            x: 0
                                                            y: 3
                                                            width: 1
                                                            height: parent.height - 6
                                                            color: "#CFD7E2"
                                                            opacity: 0.72
                                                        }

                                                        Rectangle {
                                                            visible: isActive
                                                            anchors.left: parent.left
                                                            anchors.right: parent.right
                                                            anchors.bottom: parent.bottom
                                                            anchors.leftMargin: 10
                                                            anchors.rightMargin: 10
                                                            anchors.bottomMargin: 1
                                                            height: 2
                                                            radius: 1
                                                            color: "#D92D20"
                                                        }

                                                        Text {
                                                            anchors.centerIn: parent
                                                            text: "GROUP " + (groupIdx + 1)
                                                            font.pixelSize: 9
                                                            font.bold: true
                                                            font.letterSpacing: 0.4
                                                            color: isActive ? "#C62319" : root.scribbleInk
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        // 3. Real BCR2000 Status LEDs Box: M, A, B, SW1, SW2, MODE
                        Rectangle {
                            x: 0
                            y: 164
                            width: parent.width
                            height: 36
                            radius: 4
                            color: "#1F2A3A"
                            border.width: 1.0
                            border.color: root.silkscreenRule

                            Row {
                                anchors.centerIn: parent
                                spacing: 0

                                Repeater {
                                    model: [
                                        { label: "M",    w: 18, lit: false },
                                        { label: "A",    w: 18, lit: false },
                                        { label: "B",    w: 18, lit: false },
                                        { label: "SW1",  w: 28, lit: false },
                                        { label: "SW2",  w: 28, lit: false },
                                        { label: "MODE", w: 34, lit: true  }
                                    ]
                                    delegate: Item {
                                        required property var modelData
                                        width: modelData.w
                                        height: 24

                                        Column {
                                            anchors.centerIn: parent
                                            spacing: 3

                                            Item {
                                                anchors.horizontalCenter: parent.horizontalCenter
                                                width: 8
                                                height: 8

                                                Rectangle {
                                                    visible: modelData.lit
                                                    anchors.centerIn: parent
                                                    width: 10
                                                    height: 10
                                                    radius: 5
                                                    color: root.bcrLedRed
                                                    opacity: 0.38
                                                }

                                                Rectangle {
                                                    anchors.centerIn: parent
                                                    width: 5.5
                                                    height: 5.5
                                                    radius: 2.75
                                                    color: modelData.lit ? root.bcrLedRed : root.bcrButtonLedUnlit
                                                    border.width: 0.55
                                                    border.color: modelData.lit ? "#FFB5A6" : "#2D1114"
                                                }
                                            }

                                            Text {
                                                anchors.horizontalCenter: parent.horizontalCenter
                                                text: modelData.label
                                                font.pixelSize: 7
                                                font.bold: true
                                                font.letterSpacing: 0.2
                                                color: root.silkscreenPrimary
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                // 3. ICONIC HORIZONTAL STEPPED DECK SEAM / METALLIC RIDGE (separating angled upper deck & lower deck)
                Item {
                    x: 0
                    y: 234
                    width: parent.width
                    height: 14

                    // Deep recessed shadow groove at base of upper tilted deck
                    Rectangle {
                        x: 0
                        y: 0
                        width: parent.width
                        height: 3
                        color: "#0E141D"
                    }

                    // Sculpted raised cool steel-blue metallic bevel ridge
                    Rectangle {
                        x: 0
                        y: 3
                        width: parent.width
                        height: 5
                        gradient: Gradient {
                            GradientStop { position: 0.00; color: "#7488A4" }
                            GradientStop { position: 0.45; color: "#556984" }
                            GradientStop { position: 1.00; color: "#3A495F" }
                        }
                    }

                    // Soft transition shadow onto lower deck
                    Rectangle {
                        x: 0
                        y: 8
                        width: parent.width
                        height: 6
                        gradient: Gradient {
                            GradientStop { position: 0.00; color: "#1B2433" }
                            GradientStop { position: 1.00; color: "#313F54" }
                        }
                    }
                }

                // 4. LOWER DECK SURFACE (continuous Behringer cool steel-blue faceplate)
                Rectangle {
                    id: lowerDeckSurface
                    x: 0
                    y: 248
                    width: parent.width
                    height: 334
                    gradient: Gradient {
                        GradientStop { position: 0.00; color: "#313F54" }
                        GradientStop { position: 0.50; color: "#2A374B" }
                        GradientStop { position: 1.00; color: "#222E3F" }
                    }

                    // LEFT 3 x 8 LOWER ROTARY ENCODERS WITH CONTINUOUS WHITE SCRIBBLE STRIPS
                    // Encoders sit directly on the brushed steel-blue faceplate (matching real hardware!)
                    Item {
                        id: lowerLeftDeck
                        x: 9
                        y: 10
                        width: 594
                        height: 314

                        Column {
                            x: 3
                            y: 9
                            spacing: 12

                            Repeater {
                                model: 3
                                delegate: Column {
                                    id: lowerBankRow
                                    required property int index
                                    spacing: 5

                                    // 8 Endless Rotary Encoders with 15-Segment Red LED Collars
                                    Row {
                                        spacing: 4
                                        Repeater {
                                            model: 8
                                            delegate: Item {
                                                required property int index
                                                readonly property int lowerPos: lowerBankRow.index * 8 + index
                                                readonly property var encItem: root.lowerEncoderAt(lowerPos)
                                                readonly property string baseLabel: encItem.label
                                                    ? String(encItem.label)
                                                    : ("R" + (lowerBankRow.index + 1) + "\u00B7E" + (index + 1))
                                                readonly property real encValue: Number(encItem.value !== undefined ? encItem.value : 0.5)
                                                width: 70
                                                height: 64

                                                BcrEncoderKnob {
                                                    objectName: "bcrLowerEncoder_" + lowerPos
                                                    anchors.centerIn: parent
                                                    width: 64
                                                    height: 64
                                                    segmentCount: 15
                                                    value: encValue
                                                    ringMode: encItem.ringMode ? String(encItem.ringMode) : "fan"
                                                    ledColor: root.bcrLedRed
                                                    pushable: false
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

                                    // Iconic Continuous White Scribble Strip directly beneath each encoder row
                                    BcrScribbleStrip {
                                        width: 588
                                        height: 22

                                        Row {
                                            anchors.fill: parent
                                            spacing: 4

                                            Repeater {
                                                model: 8
                                                delegate: Item {
                                                    required property int index
                                                    readonly property int lowerPos: lowerBankRow.index * 8 + index
                                                    readonly property var encItem: root.lowerEncoderAt(lowerPos)
                                                    readonly property string baseLabel: encItem.label
                                                        ? String(encItem.label)
                                                        : ("R" + (lowerBankRow.index + 1) + "\u00B7E" + (index + 1))
                                                    readonly property real encValue: Number(encItem.value !== undefined ? encItem.value : 0.5)
                                                    readonly property int midiVal: Math.round(Math.max(0, Math.min(1, encValue)) * 127)
                                                    readonly property bool isSel: root.selectedControlId === ("encoder." + encItem.index)
                                                        || root.selectedControlId === ("lowerEncoder." + lowerPos)
                                                    width: 70
                                                    height: parent.height

                                                    Rectangle {
                                                        visible: index > 0
                                                        x: -2.5
                                                        y: 3.5
                                                        width: 1
                                                        height: parent.height - 7
                                                        color: "#CFD7E2"
                                                        opacity: 0.72
                                                    }

                                                    Rectangle {
                                                        visible: isSel
                                                        anchors.left: parent.left
                                                        anchors.right: parent.right
                                                        anchors.bottom: parent.bottom
                                                        anchors.leftMargin: 5
                                                        anchors.rightMargin: 5
                                                        anchors.bottomMargin: 1.2
                                                        height: 2
                                                        radius: 1
                                                        color: "#D92D20"
                                                    }

                                                    Row {
                                                        anchors.centerIn: parent
                                                        spacing: 3.5

                                                        Text {
                                                            anchors.verticalCenter: parent.verticalCenter
                                                            text: baseLabel
                                                            font.pixelSize: 10
                                                            font.bold: true
                                                            font.letterSpacing: 0.2
                                                            color: isSel ? "#C62319" : root.scribbleInk
                                                        }

                                                        Text {
                                                            anchors.verticalCenter: parent.verticalCenter
                                                            text: String(midiVal)
                                                            font.pixelSize: 9
                                                            font.family: root.monoFamily
                                                            color: isSel ? "#B42318" : root.scribbleInkMuted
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

                    // RIGHT LOWER UTILITY BLOCK: Authentic B-CONTROL ROTARY Silkscreen Branding, EDIT (2x2), PRESET, USER (2x2)
                    Item {
                        id: lowerRightDeck
                        x: 615
                        y: 6
                        width: 156
                        height: 320

                        // 1. Authentic Pure White Silkscreen Branding Block (located at top of lower-right on real BCR2000)
                        Item {
                            x: 0
                            y: 3
                            width: parent.width
                            height: 36

                            Column {
                                anchors.fill: parent
                                spacing: 2

                                Text {
                                    text: "B-CONTROL"
                                    font.pixelSize: 13
                                    font.bold: true
                                    font.letterSpacing: 1.2
                                    color: "#F5F8FC"
                                }

                                Row {
                                    width: parent.width
                                    spacing: 6

                                    Text {
                                        text: "ROTARY"
                                        font.pixelSize: 10
                                        font.bold: true
                                        font.letterSpacing: 1.9
                                        color: "#C4D2E4"
                                    }

                                    Text {
                                        text: "BCR2000"
                                        font.pixelSize: 11
                                        font.bold: true
                                        font.letterSpacing: 1.1
                                        color: "#FFFFFF"
                                    }
                                }
                            }
                        }

                        // 2. EDIT Block (STORE / LEARN / EDIT / EXIT — Hardware-Local Keys with crisp white silkscreen below caps)
                        Rectangle {
                            x: 0
                            y: 48
                            width: parent.width
                            height: 92
                            radius: 4
                            color: root.recessedZone
                            border.width: 1.0
                            border.color: root.silkscreenRule

                            Rectangle {
                                anchors.horizontalCenter: parent.horizontalCenter
                                y: -5
                                width: editBoxTitle.implicitWidth + 10
                                height: 10
                                color: "#2D3B4F"

                                Text {
                                    id: editBoxTitle
                                    anchors.centerIn: parent
                                    text: "EDIT"
                                    font.pixelSize: 8
                                    font.bold: true
                                    font.letterSpacing: 1.0
                                    color: root.silkscreenPrimary
                                }
                            }

                            Grid {
                                anchors.centerIn: parent
                                anchors.verticalCenterOffset: 2
                                columns: 2
                                columnSpacing: 12
                                rowSpacing: 5

                                Repeater {
                                    model: [
                                        { keyName: "Store", caption: "STORE" },
                                        { keyName: "Learn", caption: "LEARN" },
                                        { keyName: "Edit",  caption: "EDIT"  },
                                        { keyName: "Exit",  caption: "EXIT"  }
                                    ]
                                    delegate: Column {
                                        required property var modelData
                                        objectName: "bcrLocalButton_" + modelData.keyName
                                        width: 60
                                        spacing: 2

                                        // Sculpted dark hardware keycap matching real BCR2000 EDIT keys (marked device-local)
                                        Rectangle {
                                            anchors.horizontalCenter: parent.horizontalCenter
                                            width: 56
                                            height: 21
                                            radius: 4
                                            color: "#090C11"
                                            border.width: 0.9
                                            border.color: "#46566E"

                                            Rectangle {
                                                anchors.fill: parent
                                                anchors.margins: 1.6
                                                radius: 2.6
                                                border.width: 0.8
                                                border.color: "#4E5766"
                                                gradient: Gradient {
                                                    GradientStop { position: 0.0; color: "#363D4A" }
                                                    GradientStop { position: 0.5; color: "#242932" }
                                                    GradientStop { position: 1.0; color: "#191D25" }
                                                }

                                                // Subtle top specular highlight
                                                Rectangle {
                                                    anchors.left: parent.left
                                                    anchors.right: parent.right
                                                    anchors.top: parent.top
                                                    anchors.leftMargin: 3
                                                    anchors.rightMargin: 3
                                                    anchors.topMargin: 1
                                                    height: 1
                                                    color: "#DCE6F4"
                                                    opacity: 0.16
                                                }

                                                // Subtle device-local indicator mark
                                                Text {
                                                    anchors.right: parent.right
                                                    anchors.top: parent.top
                                                    anchors.rightMargin: 3
                                                    anchors.topMargin: 0.5
                                                    text: "\u2298"
                                                    font.pixelSize: 7
                                                    color: "#7E8DA3"
                                                }
                                            }
                                        }

                                        Text {
                                            anchors.horizontalCenter: parent.horizontalCenter
                                            text: modelData.caption
                                            font.pixelSize: 8
                                            font.bold: true
                                            font.letterSpacing: 0.6
                                            color: "#D3DFEE"
                                        }
                                    }
                                }
                            }
                        }

                        // 3. PRESET Block (◄ / ► buttons with crisp white silkscreen legend below)
                        Rectangle {
                            x: 0
                            y: 150
                            width: parent.width
                            height: 46
                            radius: 4
                            color: root.recessedZone
                            border.width: 1.0
                            border.color: root.silkscreenRule

                            Column {
                                anchors.centerIn: parent
                                spacing: 3

                                Row {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    spacing: 12

                                    BcrHardwareButton {
                                        objectName: "bcrPresetPrevButton"
                                        width: 56
                                        height: 21
                                        showLedBar: false
                                        label: "\u25C4"
                                        ledOn: false
                                        selected: root.selectedControlId === "preset.prev"
                                        onClicked: root.emitSelect("preset.prev", "Preset Previous", -1.0, "BCR2000 Preset (Local)")
                                    }

                                    BcrHardwareButton {
                                        objectName: "bcrPresetNextButton"
                                        width: 56
                                        height: 21
                                        showLedBar: false
                                        label: "\u25BA"
                                        ledOn: false
                                        selected: root.selectedControlId === "preset.next"
                                        onClicked: root.emitSelect("preset.next", "Preset Next", 1.0, "BCR2000 Preset (Local)")
                                    }
                                }

                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "PRESET"
                                    font.pixelSize: 8
                                    font.bold: true
                                    font.letterSpacing: 1.2
                                    color: root.silkscreenPrimary
                                }
                            }
                        }

                        // 4. USER Custom Buttons (U1..U4) in White-Outlined Box with Dual White Scribble Strips
                        Rectangle {
                            x: 0
                            y: 208
                            width: parent.width
                            height: 94
                            radius: 4
                            color: root.recessedZone
                            border.width: 1.0
                            border.color: root.silkscreenRule

                            Rectangle {
                                anchors.horizontalCenter: parent.horizontalCenter
                                y: -5
                                width: userBoxTitle.implicitWidth + 10
                                height: 10
                                color: "#263346"

                                Text {
                                    id: userBoxTitle
                                    anchors.centerIn: parent
                                    text: "USER"
                                    font.pixelSize: 8
                                    font.bold: true
                                    font.letterSpacing: 1.0
                                    color: root.silkscreenPrimary
                                }
                            }

                            Column {
                                anchors.fill: parent
                                anchors.leftMargin: 7
                                anchors.rightMargin: 7
                                anchors.topMargin: 8
                                anchors.bottomMargin: 4
                                spacing: 4

                                Repeater {
                                    model: [
                                        [
                                            { pos: 16, keyName: "U1", caption: "U1" },
                                            { pos: 17, keyName: "U2", caption: "U2" }
                                        ],
                                        [
                                            { pos: 18, keyName: "U3", caption: "U3" },
                                            { pos: 19, keyName: "U4", caption: "U4" }
                                        ]
                                    ]
                                    delegate: Column {
                                        id: userPairRow
                                        required property var modelData
                                        spacing: 2.5

                                        Row {
                                            spacing: 8
                                            Repeater {
                                                model: userPairRow.modelData
                                                delegate: BcrHardwareButton {
                                                    required property var modelData
                                                    readonly property var btnItem: root.buttonAt(modelData.pos, modelData.caption)
                                                    objectName: "bcrUserButton_" + modelData.keyName
                                                    width: 67
                                                    height: 20
                                                    compactLed: true
                                                    showLedBar: true
                                                    ledColor: root.bcrLedRed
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

                                        // White scribble strip beneath each User button pair
                                        BcrScribbleStrip {
                                            width: 142
                                            height: 15

                                            Row {
                                                anchors.fill: parent
                                                Repeater {
                                                    model: userPairRow.modelData
                                                    delegate: Item {
                                                        required property int index
                                                        required property var modelData
                                                        readonly property var btnItem: root.buttonAt(modelData.pos, modelData.caption)
                                                        readonly property bool isSel: root.selectedControlId === root.buttonIdForPos(modelData.pos, btnItem)
                                                        readonly property bool isLit: Boolean(btnItem.ledOn) || Boolean(btnItem.pressed)
                                                        width: 71
                                                        height: parent.height

                                                        Rectangle {
                                                            visible: index === 1
                                                            x: 0
                                                            y: 3
                                                            width: 1
                                                            height: parent.height - 6
                                                            color: "#CFD7E2"
                                                            opacity: 0.72
                                                        }

                                                        Rectangle {
                                                            visible: isSel || isLit
                                                            anchors.left: parent.left
                                                            anchors.right: parent.right
                                                            anchors.bottom: parent.bottom
                                                            anchors.leftMargin: 10
                                                            anchors.rightMargin: 10
                                                            anchors.bottomMargin: 1
                                                            height: 2
                                                            radius: 1
                                                            color: isSel ? "#D92D20" : "#E05246"
                                                        }

                                                        Text {
                                                            anchors.centerIn: parent
                                                            text: modelData.caption
                                                            font.pixelSize: 9
                                                            font.bold: true
                                                            font.letterSpacing: 0.4
                                                            color: isSel ? "#C62319" : root.scribbleInk
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        // 5. Authentic bottom-right silkscreen footer
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: 308
                            text: "USB MIDI CONTROLLER"
                            font.pixelSize: 8
                            font.bold: true
                            font.letterSpacing: 1.1
                            color: root.silkscreenMuted
                        }
                    }
                }

                // 5. BOTTOM SLOPED METALLIC CHIN LIP
                Rectangle {
                    x: 0
                    y: 582
                    width: parent.width
                    height: 16
                    gradient: Gradient {
                        GradientStop { position: 0.00; color: "#4D5F79" }
                        GradientStop { position: 0.25; color: "#36465C" }
                        GradientStop { position: 0.80; color: "#253041" }
                        GradientStop { position: 1.00; color: "#151C27" }
                    }

                    // Crisp top highlight along bottom chin edge
                    Rectangle {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        height: 1.2
                        color: "#8CA2BE"
                        opacity: 0.48
                    }
                }
            }
        }
    }
}
