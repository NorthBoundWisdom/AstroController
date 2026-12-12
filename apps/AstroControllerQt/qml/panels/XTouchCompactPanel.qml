import QtQuick

Item {
    id: root

    property var controller: null

    // Authentic Behringer X-Touch Compact proportions (real hardware: 391 x 301 mm)
    readonly property real naturalWidth: 820
    readonly property real naturalHeight: 610
    implicitWidth: naturalWidth
    implicitHeight: naturalHeight

    readonly property real panelScale: (width > 0 && height > 0)
        ? Math.max(0.42, Math.min(1.25, Math.min(width / naturalWidth, height / naturalHeight)))
        : 1.0

    readonly property var xcState: (controller && controller.xTouchCompactState) ? controller.xTouchCompactState : null
    readonly property string activeLayer: (xcState && xcState.activeLayer !== undefined) ? String(xcState.activeLayer) : "A"
    readonly property bool layerMismatch: Boolean(xcState && xcState.layerMismatch)
    readonly property var faderList: (xcState && xcState.faders) ? xcState.faders : []
    readonly property var encoderList: (xcState && xcState.encoders) ? xcState.encoders : []
    readonly property var buttonList: (xcState && xcState.buttons) ? xcState.buttons : []
    readonly property bool listenOnly: Boolean(controller && controller.listenOnly)
    readonly property string selectedControlId: (controller && controller.selectedControlId) ? String(controller.selectedControlId) : ""

    readonly property bool isLayerA: activeLayer === "A" || activeLayer === "LayerA"
    readonly property bool isLayerB: activeLayer === "B" || activeLayer === "LayerB"

    readonly property string monoFontFamily: Qt.platform.os === "osx"
        ? "Menlo"
        : (Qt.platform.os === "windows" ? "Consolas" : "monospace")

    // Authentic Behringer X-Touch Compact graphite-charcoal & warm-amber hardware palette
    readonly property color chassisTop: "#37393C"
    readonly property color chassisMid: "#2F3134"
    readonly property color chassisLow: "#26282B"
    readonly property color faderBayColor: "#222427"
    readonly property color railGrooveColor: "#1F2124"
    readonly property color silkscreenLight: "#C7CACF"
    readonly property color silkscreenMuted: "#8F9399"
    readonly property color amberLed: "#FFAE38"
    readonly property color amberCore: "#FFF4CC"

    function faderAt(pos) {
        if (faderList && pos >= 0 && pos < faderList.length && faderList[pos]) {
            return faderList[pos]
        }
        return { index: pos, label: pos === 8 ? "MAIN" : ("CH " + (pos + 1)), position: 0.5, target: 0.5, touched: false }
    }

    function encoderAt(pos) {
        if (encoderList && pos >= 0 && pos < encoderList.length && encoderList[pos]) {
            return encoderList[pos]
        }
        return { index: pos, label: "E" + (pos + 1), value: 0.5, ringStyle: "fan" }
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

    function emitLayer(layerName) {
        emitSelect("layer." + layerName, "Layer " + layerName, layerName === "B" ? 1.0 : 0.0, "X-Touch Compact Active Layer")
        if (controller && typeof controller.setActiveLayer === "function") {
            controller.setActiveLayer(layerName)
        }
    }

    // Authentic miniature Phillips faceplate screw
    component FaceplateScrew: Rectangle {
        width: 7
        height: 7
        radius: 3.5
        color: "#222427"
        border.width: 0.7
        border.color: "#52555A"

        Rectangle {
            anchors.centerIn: parent
            width: 4
            height: 1
            color: "#111214"
        }
        Rectangle {
            anchors.centerIn: parent
            width: 1
            height: 4
            color: "#111214"
        }
    }

    // Authentic Behringer X-Touch Compact Frosted Translucent Light-Grey Silicone Rubber Pad
    // Unlit: frosted milky-grey rubber; Lit: warm creamy-amber SMD backlit glow
    component CompactSiliconePad: Item {
        id: pad

        property bool ledOn: false
        property color ledColor: root.amberLed
        property bool pressed: false
        property bool selected: false
        property real cornerRadius: 4.0

        signal pressStateChanged(bool isPressed)
        signal clicked()

        property bool _localPressed: false
        readonly property bool isDown: pressed || _localPressed

        Item {
            anchors.fill: parent
            scale: pad.isDown ? 0.94 : 1.0
            anchors.verticalCenterOffset: pad.isDown ? 0.9 : 0.0

            Behavior on scale {
                NumberAnimation { duration: 48; easing.type: Easing.OutQuad }
            }

            // Warm creamy-amber ambient halo when illuminated
            Rectangle {
                visible: pad.ledOn
                anchors.fill: parent
                anchors.margins: -3.2
                radius: pad.cornerRadius + 3.0
                color: pad.ledColor
                opacity: 0.34
            }

            // Recessed dark chassis cutout well
            Rectangle {
                anchors.fill: parent
                radius: pad.cornerRadius
                color: "#141517"
                border.width: pad.selected ? 1.8 : 0.9
                border.color: pad.selected ? "#4A90FF" : "#222427"
            }

            // Translucent frosted silicone rubber pad body
            Rectangle {
                anchors.fill: parent
                anchors.margins: 1.8
                radius: Math.max(2.0, pad.cornerRadius - 1.3)
                border.width: 0.9
                border.color: pad.ledOn ? "#FFE099" : "#6A6D73"

                gradient: Gradient {
                    GradientStop {
                        position: 0.00
                        color: pad.ledOn ? "#FFF0B8" : "#B2B5BA"
                    }
                    GradientStop {
                        position: 0.48
                        color: pad.ledOn ? "#FFC65C" : "#979BA1"
                    }
                    GradientStop {
                        position: 1.00
                        color: pad.ledOn ? "#E8962C" : "#7E8288"
                    }
                }

                // Bright central under-cap SMD diffuser hotspot when lit
                Rectangle {
                    visible: pad.ledOn
                    anchors.centerIn: parent
                    width: parent.width * 0.72
                    height: parent.height * 0.62
                    radius: Math.max(2, height * 0.38)
                    color: root.amberCore
                    opacity: 0.56
                }

                // Soft satin frosted silicone top highlight
                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.leftMargin: 2.5
                    anchors.rightMargin: 2.5
                    anchors.topMargin: 1.0
                    height: 1.2
                    radius: 0.6
                    color: "#FFFFFF"
                    opacity: pad.ledOn ? 0.62 : 0.38
                }

                // Subtle bottom bevel thickness shadow
                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    anchors.leftMargin: 2.0
                    anchors.rightMargin: 2.0
                    anchors.bottomMargin: 0.8
                    height: 1.5
                    radius: 0.7
                    color: "#1E2024"
                    opacity: pad.ledOn ? 0.14 : 0.28
                }

                // Pressed depression shading
                Rectangle {
                    visible: pad.isDown
                    anchors.fill: parent
                    radius: parent.radius
                    color: "#000000"
                    opacity: 0.18
                }
            }
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onPressed: function(mouse) {
                mouse.accepted = true
                pad._localPressed = true
                pad.pressStateChanged(true)
            }
            onReleased: function(mouse) {
                var wasDown = pad._localPressed
                pad._localPressed = false
                if (wasDown) {
                    pad.pressStateChanged(false)
                    if (containsMouse) {
                        pad.clicked()
                    }
                }
            }
            onCanceled: {
                if (pad._localPressed) {
                    pad._localPressed = false
                    pad.pressStateChanged(false)
                }
            }
        }
    }

    // Authentic Behringer X-Touch Compact Endless Push-Encoder with 13-Segment Warm-Amber LED Collar
    // (No potentiometer pointer line — smooth matte-black ribbed endless rotary cap matching real unit)
    component CompactEncoderKnob: Item {
        id: enc

        property real value: 0.5
        property int segmentCount: 13
        property string ringMode: "fan"
        property color ledColor: root.amberLed
        property bool pushable: true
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
                var span = Math.round(clampedValue * center)
                return Math.abs(idx - center) <= span
            }
            if (mode === "trim") {
                var dist = Math.abs(idx - center)
                var maxDist = Math.round(clampedValue * center)
                return dist === maxDist || idx === center
            }
            return idx <= target
        }

        Item {
            id: dialArea
            width: enc.dialSize
            height: enc.dialSize
            anchors.centerIn: parent

            // Dark matte circular LED collar housing set flush into graphite deck
            Rectangle {
                anchors.fill: parent
                radius: width / 2
                color: "#1B1C1E"
                border.width: enc.selected ? 1.8 : 0.9
                border.color: enc.selected ? "#4A90FF" : "#26282B"
            }

            // 13-Segment Warm Amber LED Collar (-135 deg to +135 deg)
            Repeater {
                model: enc.segmentCount
                delegate: Item {
                    id: seg
                    required property int index
                    readonly property bool lit: enc.isSegmentLit(index)
                    readonly property real angleDeg: enc.segmentCount > 1
                        ? (-135.0 + (270.0 * index) / (enc.segmentCount - 1))
                        : 0.0

                    width: dialArea.width
                    height: dialArea.height
                    rotation: angleDeg

                    // Warm amber bloom halo
                    Rectangle {
                        visible: seg.lit
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: Math.max(0.5, dialArea.height * 0.015)
                        width: Math.max(5.5, dialArea.width * 0.13)
                        height: Math.max(7.5, dialArea.height * 0.17)
                        radius: width / 2
                        color: enc.ledColor
                        opacity: 0.45
                    }

                    // Crisp radial rectangular amber LED lens
                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: Math.max(2.0, dialArea.height * 0.044)
                        width: Math.max(2.4, dialArea.width * 0.056)
                        height: Math.max(4.8, dialArea.height * 0.125)
                        radius: 1.1
                        color: seg.lit ? enc.ledColor : "#2E2B27"
                        border.width: seg.lit ? 0.45 : 0.3
                        border.color: seg.lit ? "#FFF0B8" : "#1C1A18"
                    }
                }
            }

            // Deep recess well around knob skirt
            Rectangle {
                anchors.centerIn: parent
                width: dialArea.width * 0.62
                height: width
                radius: width / 2
                color: "#0D0E10"
            }

            // Authentic Smooth/Ribbed Matte-Black X-Touch Endless Push-Encoder Cap
            Item {
                id: capBody
                anchors.centerIn: parent
                width: dialArea.width * 0.54
                height: width
                scale: enc.isPushed ? 0.91 : 1.0
                anchors.verticalCenterOffset: enc.isPushed ? 1.2 : 0.0

                Behavior on scale {
                    NumberAnimation { duration: 50; easing.type: Easing.OutQuad }
                }

                // Matte charcoal-black outer skirt
                Rectangle {
                    anchors.fill: parent
                    radius: width / 2
                    border.width: 1.0
                    border.color: enc.isPushed ? "#FFB84D" : "#3A3C40"

                    gradient: Gradient {
                        GradientStop { position: 0.00; color: "#323438" }
                        GradientStop { position: 0.45; color: "#1C1E21" }
                        GradientStop { position: 1.00; color: "#0E0F11" }
                    }
                }

                // Subtle rotating grip ribs around outer skirt
                Item {
                    anchors.fill: parent
                    rotation: enc.clampedValue * 270.0

                    Repeater {
                        model: 16
                        delegate: Item {
                            required property int index
                            anchors.fill: parent
                            rotation: index * 22.5

                            Rectangle {
                                anchors.horizontalCenter: parent.horizontalCenter
                                y: 1.0
                                width: Math.max(1.1, capBody.width * 0.045)
                                height: Math.max(2.4, capBody.height * 0.10)
                                radius: width / 2
                                color: (index % 2 === 0) ? "#4E5157" : "#0A0B0D"
                                opacity: 0.68
                            }
                        }
                    }
                }

                // Smooth domed satin dark-charcoal cap top
                Rectangle {
                    anchors.centerIn: parent
                    width: parent.width * 0.78
                    height: width
                    radius: width / 2
                    border.width: 0.9
                    border.color: enc.isPushed ? "#FFAE38" : "#55585E"

                    gradient: Gradient {
                        GradientStop { position: 0.00; color: "#4D5056" }
                        GradientStop { position: 0.42; color: "#2D2F33" }
                        GradientStop { position: 1.00; color: "#191B1E" }
                    }
                }

                // Overhead soft studio catchlight arc
                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: parent.height * 0.16
                    width: parent.width * 0.42
                    height: 1.5
                    radius: 0.75
                    color: "#D0D4DA"
                    opacity: 0.35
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
                    enc.interacted()
                    if (shiftPush && enc.pushable) {
                        enc._localPushed = true
                        enc.pushStateChanged(true)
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
                        if (enc._localPushed) {
                            enc._localPushed = false
                            enc.pushStateChanged(false)
                        }
                    }
                    if (dragged && Math.abs(stepDy) >= 1) {
                        enc.deltaMoved(stepDy / 80.0)
                        lastY = mouse.y
                    }
                }

                onReleased: function(mouse) {
                    if (shiftPush) {
                        if (enc._localPushed) {
                            enc._localPushed = false
                            enc.pushStateChanged(false)
                        }
                    } else if (!dragged && enc.pushable) {
                        enc.pushStateChanged(true)
                        enc.pushStateChanged(false)
                    }
                    shiftPush = false
                    dragged = false
                }

                onCanceled: {
                    if (enc._localPushed) {
                        enc._localPushed = false
                        enc.pushStateChanged(false)
                    }
                    shiftPush = false
                    dragged = false
                }

                onDoubleClicked: function(mouse) {
                    mouse.accepted = true
                    if (enc.pushable) {
                        enc.interacted()
                        enc.pushStateChanged(true)
                        enc.pushStateChanged(false)
                    }
                }

                onWheel: function(wheel) {
                    wheel.accepted = true
                    enc.interacted()
                    var steps = wheel.angleDelta.y !== 0 ? wheel.angleDelta.y : wheel.angleDelta.x
                    if (steps !== 0) {
                        enc.deltaMoved(steps > 0 ? 0.05 : -0.05)
                    }
                }
            }
        }
    }

    // Authentic Behringer X-Touch Compact 100mm Motorized Fader Bay
    // Brushed dark-graphite recessed channel strip + dual dB ladder + 0 dB unity frame + gleaming chrome saddle cap
    component CompactMotorFader: Item {
        id: fader

        property real position: 0.5
        property real targetPosition: 0.5
        property bool touched: false
        property bool selected: false
        property string stripNumber: "1"
        property string label: ""
        property bool isMain: false
        property color bayColor: root.faderBayColor

        signal touchStateChanged(bool isTouched)
        signal valueDragged(real value01)
        signal interacted()

        property bool _dragging: false
        readonly property bool isTouched: touched || _dragging
        readonly property real clampedPos: Math.max(0.0, Math.min(1.0, isFinite(position) ? position : 0.0))
        readonly property real clampedTarget: Math.max(0.0, Math.min(1.0, isFinite(targetPosition) ? targetPosition : clampedPos))
        readonly property bool targetDiffers: Math.abs(clampedTarget - clampedPos) > 0.015

        readonly property var dbScale: [
            { label: "10",  frac: 0.00, unity: false },
            { label: "5",   frac: 0.11, unity: false },
            { label: "0",   frac: 0.23, unity: true  },
            { label: "-5",  frac: 0.35, unity: false },
            { label: "-10", frac: 0.46, unity: false },
            { label: "-20", frac: 0.58, unity: false },
            { label: "-30", frac: 0.69, unity: false },
            { label: "-40", frac: 0.78, unity: false },
            { label: "-50", frac: 0.86, unity: false },
            { label: "-60", frac: 0.93, unity: false },
            { label: "-∞",  frac: 1.00, unity: false }
        ]

        // Recessed brushed dark-graphite channel plate (matches alternating subtle bay tones in real unit)
        Rectangle {
            anchors.fill: parent
            radius: 4
            color: fader.bayColor
            border.width: fader.isTouched ? 1.5 : (fader.selected ? 1.5 : 0.8)
            border.color: fader.isTouched ? "#F59E0B" : (fader.selected ? "#4A90FF" : "#222427")
        }

        // Top faceplate screw (or TOUCH badge when touched)
        Item {
            id: topScrewArea
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.topMargin: 3
            height: 15

            FaceplateScrew {
                visible: !touchBadge.visible
                anchors.centerIn: parent
            }

            Rectangle {
                id: touchBadge
                objectName: "faderTouchBadge"
                visible: fader.isTouched
                anchors.centerIn: parent
                width: Math.min(parent.width - 6, 46)
                height: 14
                radius: 3
                color: "#432506"
                border.width: 1
                border.color: "#F59E0B"

                Text {
                    anchors.centerIn: parent
                    text: "TOUCH"
                    font.pixelSize: 8
                    font.bold: true
                    color: "#FCD34D"
                }
            }
        }

        // Main 100mm Fader Travel Well
        Item {
            id: trackZone
            anchors.top: topScrewArea.bottom
            anchors.bottom: bottomFooter.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.topMargin: 4
            anchors.bottomMargin: 4

            readonly property real capWidth: 25
            readonly property real capHeight: 36
            readonly property real topMargin: capHeight / 2 + 4
            readonly property real travel: Math.max(30, height - capHeight - 8)
            readonly property real slotCenterX: Math.round(width * 0.56)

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

            // Iconic Behringer Unity 0 dB printed white frame outlines flanking the slot
            Rectangle {
                x: trackZone.slotCenterX - 15
                y: Math.round(trackZone.topMargin + trackZone.travel * 0.16)
                width: 11
                height: Math.round(trackZone.travel * 0.14)
                radius: 1.5
                color: "transparent"
                border.width: 0.8
                border.color: "#989CA3"
                opacity: 0.65
            }
            Rectangle {
                x: trackZone.slotCenterX + 4
                y: Math.round(trackZone.topMargin + trackZone.travel * 0.16)
                width: 11
                height: Math.round(trackZone.travel * 0.14)
                radius: 1.5
                color: "transparent"
                border.width: 0.8
                border.color: "#989CA3"
                opacity: 0.65
            }

            // Right-side fine silkscreen ladder ticks (29 steps matching real Behringer print)
            Repeater {
                model: 29
                delegate: Rectangle {
                    required property int index
                    x: trackZone.slotCenterX + 6
                    y: Math.round(trackZone.topMargin + trackZone.travel * (index / 28.0))
                    width: (index % 4 === 0) ? 9 : 6
                    height: 1
                    color: "#B4B8BF"
                    opacity: (index % 4 === 0) ? 0.55 : 0.30
                }
            }

            // Left-side labeled dB scale ticks (10..0..-∞)
            Repeater {
                model: fader.dbScale
                delegate: Item {
                    required property var modelData
                    readonly property real tickY: trackZone.topMargin + trackZone.travel * modelData.frac
                    y: Math.round(tickY) - 5
                    width: trackZone.width
                    height: 10

                    Text {
                        x: 1
                        width: Math.max(14, trackZone.slotCenterX - 17)
                        anchors.verticalCenter: parent.verticalCenter
                        horizontalAlignment: Text.AlignRight
                        text: modelData.label
                        font.pixelSize: modelData.unity ? 8 : 7
                        font.bold: modelData.unity
                        color: modelData.unity ? "#E8EBEF" : "#8E9299"
                    }

                    Rectangle {
                        x: trackZone.slotCenterX - 14
                        anchors.verticalCenter: parent.verticalCenter
                        width: modelData.unity ? 9 : 7
                        height: modelData.unity ? 1.8 : 1
                        color: modelData.unity ? "#E8EBEF" : "#9FA3AA"
                        opacity: modelData.unity ? 0.92 : 0.58
                    }

                    Rectangle {
                        visible: modelData.unity
                        x: trackZone.slotCenterX + 5
                        anchors.verticalCenter: parent.verticalCenter
                        width: 10
                        height: 1.8
                        color: "#E8EBEF"
                        opacity: 0.92
                    }
                }
            }

            // Deep black felt-lined mechanical fader slot
            Rectangle {
                x: trackZone.slotCenterX - width / 2
                y: trackZone.topMargin - 6
                width: 4.5
                height: trackZone.travel + 12
                radius: 2
                color: "#090A0B"
                border.width: 0.8
                border.color: "#1B1D20"
            }

            // Subtle amber travel trace inside slot when touched
            Rectangle {
                visible: fader.isTouched
                x: trackZone.slotCenterX - width / 2
                y: trackZone.yForNormalized(fader.clampedPos)
                width: 2
                height: Math.max(0, (trackZone.topMargin + trackZone.travel) - y)
                radius: 1
                color: "#F59E0B"
                opacity: 0.78
            }

            // Software target-position marker bar when target differs from observed cap
            Item {
                id: targetMarker
                objectName: "faderTargetMarker"
                visible: fader.targetDiffers
                x: trackZone.slotCenterX - width / 2
                y: trackZone.yForNormalized(fader.clampedTarget) - height / 2
                width: trackZone.capWidth + 6
                height: 6

                Rectangle {
                    anchors.fill: parent
                    radius: 3
                    color: "#2DD4BF"
                    opacity: 0.28
                }
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: parent.left
                    anchors.right: parent.right
                    height: 2
                    radius: 1
                    color: "#2DD4BF"
                }
            }

            // Gleaming Behringer Chrome / Machined-Silver Motorized Fader Cap with Ergonomic Saddle Dip
            Item {
                id: faderCap
                x: trackZone.slotCenterX - width / 2
                y: trackZone.yForNormalized(fader.clampedPos) - height / 2
                width: trackZone.capWidth
                height: trackZone.capHeight

                // Capacitive amber TOUCH glow halo
                Rectangle {
                    visible: fader.isTouched
                    anchors.fill: parent
                    anchors.margins: -4
                    radius: 6.5
                    color: "#F59E0B"
                    opacity: 0.42
                }

                // Cast shadow onto recessed channel plate
                Rectangle {
                    x: 1.5
                    y: 3.5
                    width: parent.width
                    height: parent.height
                    radius: 3.5
                    color: "#000000"
                    opacity: 0.62
                }

                // Sculpted chrome-silver metallic saddle cap
                Rectangle {
                    anchors.fill: parent
                    radius: 3.2
                    border.width: fader.isTouched ? 1.8 : 0.95
                    border.color: fader.isTouched ? "#FBBF24" : "#383B40"

                    gradient: Gradient {
                        GradientStop { position: 0.00; color: "#F2F4F7" }
                        GradientStop { position: 0.14; color: "#A2A6AC" }
                        GradientStop { position: 0.34; color: "#FFFFFF" }
                        GradientStop { position: 0.48; color: "#686C72" }
                        GradientStop { position: 0.56; color: "#C6CAD0" }
                        GradientStop { position: 0.72; color: "#F6F8FA" }
                        GradientStop { position: 0.88; color: "#989CA3" }
                        GradientStop { position: 1.00; color: "#D6D9DF" }
                    }

                    // Crisp dark center groove line across saddle waist
                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.leftMargin: 1.5
                        anchors.rightMargin: 1.5
                        height: 2
                        color: fader.isTouched ? "#F59E0B" : "#181A1D"
                    }
                }
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.SizeVerCursor

                onPressed: function(mouse) {
                    mouse.accepted = true
                    fader._dragging = true
                    fader.interacted()
                    fader.touchStateChanged(true)
                    fader.valueDragged(trackZone.normalizedForY(mouse.y))
                }
                onPositionChanged: function(mouse) {
                    if (pressed) {
                        fader.valueDragged(trackZone.normalizedForY(mouse.y))
                    }
                }
                onReleased: {
                    if (fader._dragging) {
                        fader._dragging = false
                        fader.touchStateChanged(false)
                    }
                }
                onCanceled: {
                    if (fader._dragging) {
                        fader._dragging = false
                        fader.touchStateChanged(false)
                    }
                }
                onWheel: function(wheel) {
                    wheel.accepted = true
                    fader.interacted()
                    var step = wheel.angleDelta.y > 0 ? 0.03 : -0.03
                    fader.valueDragged(Math.max(0.0, Math.min(1.0, fader.clampedPos + step)))
                }
            }
        }

        // Bottom footer: authentic rounded strip badge (1..8 / MAIN) + screw & live MIDI readout
        Item {
            id: bottomFooter
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottomMargin: 4
            height: 24

            // Tiny lower faceplate screw centered above badge
            FaceplateScrew {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 0
            }

            // Rounded channel number badge (bottom-left, matching real X-Touch Compact print)
            Rectangle {
                x: 4
                y: 10
                width: fader.isMain ? 30 : 14
                height: 12
                radius: 2.5
                color: fader.selected ? "#4A90FF" : "#55585E"

                Text {
                    anchors.centerIn: parent
                    text: fader.stripNumber
                    font.pixelSize: fader.isMain ? 7 : 8
                    font.bold: true
                    color: fader.selected ? "#FFFFFF" : "#1C1E21"
                }
            }

            // Subtle live MIDI value readout at bottom-right
            Text {
                anchors.right: parent.right
                anchors.rightMargin: 4
                y: 11
                text: String(Math.round(fader.clampedPos * 127))
                font.pixelSize: 8
                font.family: root.monoFontFamily
                color: fader.isTouched ? "#FCD34D" : "#878B92"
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

        // Outer Behringer X-Touch Compact Graphite-Grey Console Chassis
        Rectangle {
            id: chassis
            anchors.fill: parent
            radius: 13
            color: root.chassisMid
            border.width: 1.4
            border.color: "#4B4E53"
            clip: true

            gradient: Gradient {
                GradientStop { position: 0.00; color: root.chassisTop }
                GradientStop { position: 0.14; color: root.chassisMid }
                GradientStop { position: 0.85; color: "#2A2C2F" }
                GradientStop { position: 1.00; color: root.chassisLow }
            }

            // 1. SIGNATURE PERFORATED METALLIC VENTILATION GRILLE ALONG TOP BEVEL
            Rectangle {
                id: ventHood
                x: 0
                y: 0
                width: parent.width
                height: 26
                gradient: Gradient {
                    GradientStop { position: 0.00; color: "#888C92" }
                    GradientStop { position: 0.24; color: "#65696F" }
                    GradientStop { position: 0.68; color: "#43464A" }
                    GradientStop { position: 1.00; color: "#2C2E31" }
                }

                // Staggered dual-row circular vent perforations across top bevel
                Repeater {
                    model: 2
                    delegate: Row {
                        id: ventRow
                        required property int index
                        x: ventRow.index === 0 ? 14 : 20
                        y: ventRow.index === 0 ? 5 : 13
                        spacing: 7

                        Repeater {
                            model: 66
                            delegate: Rectangle {
                                width: 5
                                height: 5
                                radius: 2.5
                                color: "#151618"
                                border.width: 0.4
                                border.color: "#6C7076"
                            }
                        }
                    }
                }

                // Bottom seam crease separating vent hood from main control deck
                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    height: 1.5
                    color: "#202225"
                }
            }

            // 2. LEFT 8-CHANNEL UPPER ENCODER & 3x8 SILICONE PAD MATRIX (x: 12, y: 34, width: 556, height: 194)
            Rectangle {
                id: upperMatrixDeck
                x: 12
                y: 34
                width: 556
                height: 194
                radius: 5
                color: "#2C2E31"
                border.width: 1
                border.color: "#202225"

                // Subtle horizontal recessed groove rails behind the 3 silicone button rows (signature X-Touch sculpting)
                Repeater {
                    model: 3
                    delegate: Rectangle {
                        required property int index
                        x: 4
                        y: 74 + index * 39
                        width: parent.width - 8
                        height: 33
                        radius: 3
                        color: "#25272A"
                        border.width: 0.7
                        border.color: "#1D1F22"
                    }
                }

                // 8 Channel Columns inside Upper Matrix (Encoders 1..8 + Rows 1..3 Silicone Pads)
                Row {
                    x: 4
                    y: 4
                    spacing: 4

                    Repeater {
                        model: 8
                        delegate: Column {
                            id: upperCol
                            required property int index
                            readonly property var encItem: root.encoderAt(index)
                            readonly property var btnRow0: root.buttonAt(index, "R1·" + (index + 1))
                            readonly property var btnRow1: root.buttonAt(8 + index, "R2·" + (index + 1))
                            readonly property var btnRow2: root.buttonAt(16 + index, "R3·" + (index + 1))
                            width: 65
                            spacing: 0

                            // Channel Push-Encoder (1..8) with bottom-left silkscreen index 1..8
                            Item {
                                width: parent.width
                                height: 66

                                CompactEncoderKnob {
                                    objectName: "xtCompactEncoder_" + upperCol.index
                                    anchors.centerIn: parent
                                    width: 58
                                    height: 58
                                    segmentCount: 13
                                    value: Number(upperCol.encItem.value !== undefined ? upperCol.encItem.value : 0.5)
                                    ringMode: upperCol.encItem.ringStyle ? String(upperCol.encItem.ringStyle) : "fan"
                                    ledColor: root.amberLed
                                    pushable: true
                                    selected: root.selectedControlId === ("encoder." + upperCol.encItem.index)
                                    onInteracted: root.emitSelect(
                                        "encoder." + upperCol.encItem.index,
                                        upperCol.encItem.label ? String(upperCol.encItem.label) : ("E" + (upperCol.index + 1)),
                                        value,
                                        "Channel Encoder"
                                    )
                                    onDeltaMoved: function(delta) {
                                        if (root.controller && typeof root.controller.nudgeEncoder === "function") {
                                            root.controller.nudgeEncoder(upperCol.encItem.index, delta)
                                        }
                                    }
                                    onPushStateChanged: function(down) {
                                        if (root.controller && typeof root.controller.pushEncoder === "function") {
                                            root.controller.pushEncoder(upperCol.encItem.index, down)
                                        }
                                    }
                                }

                                // Authentic small silkscreen index number at bottom-left of encoder collar
                                Text {
                                    x: 2
                                    y: parent.height - 13
                                    text: String(upperCol.index + 1)
                                    font.pixelSize: 9
                                    font.bold: true
                                    color: root.selectedControlId === ("encoder." + upperCol.encItem.index) ? "#60A5FA" : root.silkscreenMuted
                                }
                            }

                            // 3 Rows of Translucent Frosted Light-Grey Silicone Pads (Buttons 0..23)
                            Item { width: 1; height: 7 }

                            Item {
                                width: parent.width
                                height: 39
                                CompactSiliconePad {
                                    objectName: "xtCompactBtn_" + upperCol.index
                                    anchors.centerIn: parent
                                    width: 44
                                    height: 27
                                    ledColor: root.amberLed
                                    ledOn: Boolean(upperCol.btnRow0.ledOn)
                                    pressed: Boolean(upperCol.btnRow0.pressed)
                                    selected: root.selectedControlId === root.buttonIdForPos(upperCol.index, upperCol.btnRow0)
                                    onPressStateChanged: function(down) {
                                        var bid = root.buttonIdForPos(upperCol.index, upperCol.btnRow0)
                                        var lbl = upperCol.btnRow0.label ? String(upperCol.btnRow0.label) : ("R1·" + (upperCol.index + 1))
                                        root.emitSelect(bid, lbl, down ? 1.0 : 0.0, "Strip Button Row 1")
                                        if (root.controller && typeof root.controller.pressButton === "function") {
                                            root.controller.pressButton(bid, down)
                                        }
                                    }
                                }
                            }

                            Item {
                                width: parent.width
                                height: 39
                                CompactSiliconePad {
                                    objectName: "xtCompactBtn_" + (8 + upperCol.index)
                                    anchors.centerIn: parent
                                    width: 44
                                    height: 27
                                    ledColor: root.amberLed
                                    ledOn: Boolean(upperCol.btnRow1.ledOn)
                                    pressed: Boolean(upperCol.btnRow1.pressed)
                                    selected: root.selectedControlId === root.buttonIdForPos(8 + upperCol.index, upperCol.btnRow1)
                                    onPressStateChanged: function(down) {
                                        var bid = root.buttonIdForPos(8 + upperCol.index, upperCol.btnRow1)
                                        var lbl = upperCol.btnRow1.label ? String(upperCol.btnRow1.label) : ("R2·" + (upperCol.index + 1))
                                        root.emitSelect(bid, lbl, down ? 1.0 : 0.0, "Strip Button Row 2")
                                        if (root.controller && typeof root.controller.pressButton === "function") {
                                            root.controller.pressButton(bid, down)
                                        }
                                    }
                                }
                            }

                            Item {
                                width: parent.width
                                height: 39
                                CompactSiliconePad {
                                    objectName: "xtCompactBtn_" + (16 + upperCol.index)
                                    anchors.centerIn: parent
                                    width: 44
                                    height: 27
                                    ledColor: root.amberLed
                                    ledOn: Boolean(upperCol.btnRow2.ledOn)
                                    pressed: Boolean(upperCol.btnRow2.pressed)
                                    selected: root.selectedControlId === root.buttonIdForPos(16 + upperCol.index, upperCol.btnRow2)
                                    onPressStateChanged: function(down) {
                                        var bid = root.buttonIdForPos(16 + upperCol.index, upperCol.btnRow2)
                                        var lbl = upperCol.btnRow2.label ? String(upperCol.btnRow2.label) : ("R3·" + (upperCol.index + 1))
                                        root.emitSelect(bid, lbl, down ? 1.0 : 0.0, "Strip Button Row 3")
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

            // 3. MIDDLE SILKSCREEN BRANDING RIBBON (Authentic X-TOUCH COMPACT placement above faders + Mismatch Warning)
            Item {
                x: 12
                y: 233
                width: 556
                height: 24

                // Stylized silver-white X-TOUCH COMPACT silkscreen centered above faders 4-5
                Row {
                    anchors.centerIn: parent
                    spacing: 4

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: "X"
                        font.pixelSize: 18
                        font.bold: true
                        font.italic: true
                        color: "#C4C8CE"
                    }

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.verticalCenterOffset: 1
                        text: "TOUCH COMPACT"
                        font.pixelSize: 11
                        font.bold: true
                        font.letterSpacing: 1.8
                        color: "#A7ACB3"
                    }
                }

                // Prominent Amber LAYER MISMATCH Warning Badge (preserved objectName for tst_panels.qml)
                Rectangle {
                    id: layerMismatchBadge
                    objectName: "layerMismatchBadge"
                    visible: root.layerMismatch
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    width: 138
                    height: 20
                    radius: 4
                    color: "#472506"
                    border.width: 1.3
                    border.color: "#F59E0B"

                    Row {
                        anchors.centerIn: parent
                        spacing: 5
                        Text {
                            text: "▲"
                            font.pixelSize: 9
                            font.bold: true
                            color: "#FBBF24"
                        }
                        Text {
                            text: "LAYER MISMATCH"
                            font.pixelSize: 9
                            font.bold: true
                            font.letterSpacing: 0.4
                            color: "#FEF3C7"
                        }
                    }
                }
            }

            // 4. LEFT 8 MOTORIZED 100mm FADERS (x: 12, y: 260, width: 556, height: 282)
            Row {
                x: 12
                y: 260
                spacing: 4

                Repeater {
                    model: 8
                    delegate: CompactMotorFader {
                        required property int index
                        readonly property var faderItem: root.faderAt(index)
                        objectName: "xtCompactFader_" + index
                        width: 66
                        height: 282
                        stripNumber: String(index + 1)
                        bayColor: (index % 2 === 0) ? "#222427" : "#2B2D30"
                        label: faderItem.label ? String(faderItem.label) : ("CH " + (index + 1))
                        position: Number(faderItem.position !== undefined ? faderItem.position : 0.5)
                        targetPosition: Number(faderItem.target !== undefined ? faderItem.target : 0.5)
                        touched: Boolean(faderItem.touched)
                        selected: root.selectedControlId === ("fader." + faderItem.index)
                        onInteracted: root.emitSelect("fader." + faderItem.index, label, position, "Motorized Fader")
                        onTouchStateChanged: function(isTouched) {
                            if (root.controller && typeof root.controller.setFaderTouch === "function") {
                                root.controller.setFaderTouch(faderItem.index, isTouched)
                            }
                        }
                        onValueDragged: function(value01) {
                            if (root.controller && typeof root.controller.setFader === "function") {
                                root.controller.setFader(faderItem.index, value01)
                            }
                        }
                    }
                }
            }

            // 5. BOTTOM ROW 4 SILICONE SELECT PADS (Buttons 24..31, x: 12, y: 550, width: 556, height: 44)
            Rectangle {
                x: 12
                y: 550
                width: 556
                height: 44
                radius: 4
                color: "#25272A"
                border.width: 0.8
                border.color: "#1D1F22"

                Row {
                    x: 2
                    y: 0
                    height: parent.height
                    spacing: 4

                    Repeater {
                        model: 8
                        delegate: Item {
                            required property int index
                            readonly property var btnSel: root.buttonAt(24 + index, "R4·" + (index + 1))
                            width: 66
                            height: parent.height

                            // Small silkscreen channel number to left of pad (matches real photo)
                            Text {
                                x: 2
                                anchors.verticalCenter: parent.verticalCenter
                                text: String(index + 1)
                                font.pixelSize: 9
                                font.bold: true
                                color: root.silkscreenMuted
                            }

                            CompactSiliconePad {
                                objectName: "xtCompactBtn_" + (24 + index)
                                anchors.centerIn: parent
                                anchors.horizontalCenterOffset: 4
                                width: 42
                                height: 27
                                ledColor: root.amberLed
                                ledOn: Boolean(btnSel.ledOn)
                                pressed: Boolean(btnSel.pressed)
                                selected: root.selectedControlId === root.buttonIdForPos(24 + index, btnSel)
                                onPressStateChanged: function(down) {
                                    var bid = root.buttonIdForPos(24 + index, btnSel)
                                    var lbl = btnSel.label ? String(btnSel.label) : ("R4·" + (index + 1))
                                    root.emitSelect(bid, lbl, down ? 1.0 : 0.0, "Select Button")
                                    if (root.controller && typeof root.controller.pressButton === "function") {
                                        root.controller.pressButton(bid, down)
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // 6. COLUMN 9: BRANDING + SIGNATURE SILVER STATUS CARD + MAIN FADER + MAIN PAD (x: 576, width: 72)
            Item {
                id: mainColumn
                x: 576
                y: 34
                width: 72
                height: 560

                readonly property var mainFaderItem: root.faderAt(8)
                readonly property var mainBtnItem: root.buttonAt(32, "MAIN")

                // Subtle silver-grey Behringer-style top mark above status card
                Column {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 7
                    spacing: 2

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "behringer"
                        font.pixelSize: 12
                        font.bold: true
                        font.letterSpacing: 0.4
                        color: "#A4A8AF"
                    }

                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: 44
                        height: 1.5
                        radius: 0.75
                        color: "#7C8088"
                    }
                }

                // Authentic Light Brushed-Silver Status Indicator Card (INTERFACE / MIDI / FOOT / MODE)
                Rectangle {
                    x: 0
                    y: 36
                    width: parent.width
                    height: 182
                    radius: 4
                    border.width: 0.9
                    border.color: "#4B4E53"

                    gradient: Gradient {
                        GradientStop { position: 0.00; color: "#65696F" }
                        GradientStop { position: 0.50; color: "#595D63" }
                        GradientStop { position: 1.00; color: "#4E5157" }
                    }

                    Column {
                        anchors.fill: parent
                        anchors.margins: 6
                        spacing: 8

                        // INTERFACE -> USB (Blue LED)
                        Column {
                            width: parent.width
                            spacing: 3

                            Text {
                                text: "INTERFACE"
                                font.pixelSize: 8
                                font.bold: true
                                font.letterSpacing: 0.5
                                color: "#DDE1E6"
                            }

                            Row {
                                spacing: 6
                                Rectangle {
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: 11
                                    height: 6
                                    radius: 1.5
                                    color: "#22252A"
                                    border.width: 0.5
                                    border.color: "#3A3E44"

                                    Rectangle {
                                        anchors.centerIn: parent
                                        width: 8
                                        height: 3.5
                                        radius: 1
                                        color: "#38BDF8"
                                    }
                                }
                                Text {
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: "USB"
                                    font.pixelSize: 8
                                    font.bold: true
                                    color: "#F0F2F5"
                                }
                            }
                        }

                        // MIDI -> IN (Red LED) / OUT (Green LED)
                        Column {
                            width: parent.width
                            spacing: 3

                            Text {
                                text: "MIDI"
                                font.pixelSize: 8
                                font.bold: true
                                font.letterSpacing: 0.5
                                color: "#DDE1E6"
                            }

                            Row {
                                spacing: 6
                                Rectangle {
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: 11
                                    height: 6
                                    radius: 1.5
                                    color: "#22252A"
                                    Rectangle {
                                        anchors.centerIn: parent
                                        width: 8
                                        height: 3.5
                                        radius: 1
                                        color: "#EF4444"
                                    }
                                }
                                Text {
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: "IN"
                                    font.pixelSize: 8
                                    font.bold: true
                                    color: "#F0F2F5"
                                }
                            }

                            Row {
                                spacing: 6
                                Rectangle {
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: 11
                                    height: 6
                                    radius: 1.5
                                    color: "#22252A"
                                    Rectangle {
                                        anchors.centerIn: parent
                                        width: 8
                                        height: 3.5
                                        radius: 1
                                        color: root.listenOnly ? "#2B4A35" : "#4ADE80"
                                    }
                                }
                                Text {
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: "OUT"
                                    font.pixelSize: 8
                                    font.bold: true
                                    color: "#F0F2F5"
                                }
                            }
                        }

                        // FOOT -> SW / EXP
                        Column {
                            width: parent.width
                            spacing: 3

                            Text {
                                text: "FOOT"
                                font.pixelSize: 8
                                font.bold: true
                                font.letterSpacing: 0.5
                                color: "#DDE1E6"
                            }

                            Row {
                                spacing: 6
                                Rectangle {
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: 11
                                    height: 6
                                    radius: 1.5
                                    color: "#22252A"
                                    Rectangle {
                                        anchors.centerIn: parent
                                        width: 8
                                        height: 3.5
                                        radius: 1
                                        color: "#3A3E44"
                                    }
                                }
                                Text {
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: "SW"
                                    font.pixelSize: 8
                                    font.bold: true
                                    color: "#D8DCE2"
                                }
                            }

                            Row {
                                spacing: 6
                                Rectangle {
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: 11
                                    height: 6
                                    radius: 1.5
                                    color: "#22252A"
                                    Rectangle {
                                        anchors.centerIn: parent
                                        width: 8
                                        height: 3.5
                                        radius: 1
                                        color: "#3A3E44"
                                    }
                                }
                                Text {
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: "EXP"
                                    font.pixelSize: 8
                                    font.bold: true
                                    color: "#D8DCE2"
                                }
                            }
                        }

                        // MODE -> MC (Amber LED)
                        Column {
                            width: parent.width
                            spacing: 3

                            Text {
                                text: "MODE"
                                font.pixelSize: 8
                                font.bold: true
                                font.letterSpacing: 0.5
                                color: "#DDE1E6"
                            }

                            Row {
                                spacing: 6
                                Rectangle {
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: 11
                                    height: 6
                                    radius: 1.5
                                    color: "#22252A"
                                    Rectangle {
                                        anchors.centerIn: parent
                                        width: 8
                                        height: 3.5
                                        radius: 1
                                        color: "#FF9F26"
                                    }
                                }
                                Text {
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: "MC"
                                    font.pixelSize: 8
                                    font.bold: true
                                    color: "#F0F2F5"
                                }
                            }
                        }
                    }
                }

                // MAIN 100mm Motorized Fader (aligned pixel-for-pixel with Faders 1..8 at y: 226 -> global y: 260)
                CompactMotorFader {
                    objectName: "xtCompactMainFader"
                    x: 0
                    y: 226
                    width: parent.width
                    height: 282
                    stripNumber: "MAIN"
                    isMain: true
                    label: mainColumn.mainFaderItem.label ? String(mainColumn.mainFaderItem.label) : "MAIN"
                    position: Number(mainColumn.mainFaderItem.position !== undefined ? mainColumn.mainFaderItem.position : 0.5)
                    targetPosition: Number(mainColumn.mainFaderItem.target !== undefined ? mainColumn.mainFaderItem.target : 0.5)
                    touched: Boolean(mainColumn.mainFaderItem.touched)
                    selected: root.selectedControlId === ("fader." + mainColumn.mainFaderItem.index)
                    onInteracted: root.emitSelect("fader." + mainColumn.mainFaderItem.index, label, position, "Main Motorized Fader")
                    onTouchStateChanged: function(isTouched) {
                        if (root.controller && typeof root.controller.setFaderTouch === "function") {
                            root.controller.setFaderTouch(mainColumn.mainFaderItem.index, isTouched)
                        }
                    }
                    onValueDragged: function(value01) {
                        if (root.controller && typeof root.controller.setFader === "function") {
                            root.controller.setFader(mainColumn.mainFaderItem.index, value01)
                        }
                    }
                }

                // MAIN Bottom Silicone Pad (aligned pixel-for-pixel with Row 4 at y: 516 -> global y: 550)
                Rectangle {
                    x: 0
                    y: 516
                    width: parent.width
                    height: 44
                    radius: 4
                    color: "#25272A"
                    border.width: 0.8
                    border.color: "#1D1F22"

                    CompactSiliconePad {
                        objectName: "xtCompactBtn_32"
                        anchors.centerIn: parent
                        width: 44
                        height: 27
                        ledColor: root.amberLed
                        ledOn: Boolean(mainColumn.mainBtnItem.ledOn)
                        pressed: Boolean(mainColumn.mainBtnItem.pressed)
                        selected: root.selectedControlId === root.buttonIdForPos(32, mainColumn.mainBtnItem)
                        onPressStateChanged: function(down) {
                            var bid = root.buttonIdForPos(32, mainColumn.mainBtnItem)
                            var lbl = mainColumn.mainBtnItem.label ? String(mainColumn.mainBtnItem.label) : "MAIN"
                            root.emitSelect(bid, lbl, down ? 1.0 : 0.0, "Master Button")
                            if (root.controller && typeof root.controller.pressButton === "function") {
                                root.controller.pressButton(bid, down)
                            }
                        }
                    }
                }
            }

            // 7. RIGHT DECK: AUX ENCODERS (9..16, 2x4) + TRANSPORT (2x3) + LAYER A/B AT BOTTOM (x: 658, width: 150)
            Item {
                id: rightDeck
                x: 658
                y: 34
                width: 150
                height: 560

                // 7a. 8 Auxiliary Push-Encoders (9..16 in 2x4 matrix)
                Rectangle {
                    x: 0
                    y: 0
                    width: parent.width
                    height: 294
                    radius: 5
                    color: "#2C2E31"
                    border.width: 1
                    border.color: "#202225"

                    // Subtle horizontal divider grooves between aux encoder rows
                    Repeater {
                        model: 3
                        delegate: Rectangle {
                            required property int index
                            x: 6
                            y: 73 + index * 72
                            width: parent.width - 12
                            height: 1.5
                            color: "#26282B"
                        }
                    }

                    Grid {
                        x: 6
                        y: 4
                        columns: 2
                        columnSpacing: 6
                        rowSpacing: 4

                        Repeater {
                            model: 8
                            delegate: Item {
                                id: auxCell
                                required property int index
                                readonly property int encPos: 8 + index
                                readonly property var encItem: root.encoderAt(encPos)
                                width: 66
                                height: 68

                                CompactEncoderKnob {
                                    objectName: "xtCompactEncoder_" + auxCell.encPos
                                    anchors.centerIn: parent
                                    width: 58
                                    height: 58
                                    segmentCount: 13
                                    value: Number(auxCell.encItem.value !== undefined ? auxCell.encItem.value : 0.5)
                                    ringMode: auxCell.encItem.ringStyle ? String(auxCell.encItem.ringStyle) : "fan"
                                    ledColor: root.amberLed
                                    pushable: true
                                    selected: root.selectedControlId === ("encoder." + auxCell.encItem.index)
                                    onInteracted: root.emitSelect(
                                        "encoder." + auxCell.encItem.index,
                                        auxCell.encItem.label ? String(auxCell.encItem.label) : ("E" + (auxCell.encPos + 1)),
                                        value,
                                        "Auxiliary Encoder"
                                    )
                                    onDeltaMoved: function(delta) {
                                        if (root.controller && typeof root.controller.nudgeEncoder === "function") {
                                            root.controller.nudgeEncoder(auxCell.encItem.index, delta)
                                        }
                                    }
                                    onPushStateChanged: function(down) {
                                        if (root.controller && typeof root.controller.pushEncoder === "function") {
                                            root.controller.pushEncoder(auxCell.encItem.index, down)
                                        }
                                    }
                                }

                                // Authentic small silkscreen index number 9..16 at bottom-left
                                Text {
                                    x: 1
                                    y: parent.height - 13
                                    text: String(auxCell.encPos + 1)
                                    font.pixelSize: 9
                                    font.bold: true
                                    color: root.selectedControlId === ("encoder." + auxCell.encItem.index) ? "#60A5FA" : root.silkscreenMuted
                                }
                            }
                        }
                    }
                }

                // 7b. Authentic "USB • MIDI • CONTROLLER" Silkscreen Divider above Transport
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 300
                    text: "USB · MIDI · CONTROLLER"
                    font.pixelSize: 8
                    font.bold: true
                    font.letterSpacing: 1.0
                    color: "#AEB2B9"
                }

                // 7c. Authentic 2x3 Transport Section (Silicone Pads with Crisp Silkscreen Symbols ABOVE each pad)
                // Exact real hardware order:
                //   Row 1: REW (33) | FF (34)
                //   Row 2: LOOP (37) | REC (38)
                //   Row 3: STOP (35) | PLAY (36)
                Rectangle {
                    x: 0
                    y: 316
                    width: parent.width
                    height: 192
                    radius: 5
                    color: "#27292C"
                    border.width: 0.9
                    border.color: "#1E2023"

                    // Horizontal recessed band grooves between the 3 transport rows
                    Repeater {
                        model: 2
                        delegate: Rectangle {
                            required property int index
                            x: 6
                            y: 64 + index * 62
                            width: parent.width - 12
                            height: 1.5
                            color: "#232528"
                        }
                    }

                    Grid {
                        anchors.centerIn: parent
                        columns: 2
                        columnSpacing: 18
                        rowSpacing: 10

                        Repeater {
                            model: [
                                { pos: 33, sym: "◀◀", key: "REW",  label: "REW",  px: 10, ls: 0.0 },
                                { pos: 34, sym: "▶▶", key: "FWD",  label: "FF",   px: 10, ls: 0.0 },
                                { pos: 37, sym: "LOOP", key: "LOOP", label: "LOOP", px: 9, ls: 0.8 },
                                { pos: 38, sym: "●",  key: "REC",  label: "REC",  px: 12, ls: 0.0 },
                                { pos: 35, sym: "■",  key: "STOP", label: "STOP", px: 13, ls: 0.0 },
                                { pos: 36, sym: "▶",  key: "PLAY", label: "PLAY", px: 13, ls: 0.0 }
                            ]
                            delegate: Column {
                                id: tCell
                                required property var modelData
                                readonly property var btnItem: root.buttonAt(modelData.pos, modelData.label)
                                readonly property string resolvedLabel: (btnItem && btnItem.label) ? String(btnItem.label) : modelData.label
                                width: 54
                                spacing: 4

                                // Silkscreen transport icon/legend printed on panel directly above pad
                                Item {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    width: parent.width
                                    height: 13

                                    Text {
                                        anchors.centerIn: parent
                                        text: tCell.modelData.sym
                                        font.pixelSize: tCell.modelData.px
                                        font.bold: true
                                        font.letterSpacing: tCell.modelData.ls
                                        color: "#AEB2B9"
                                    }
                                }

                                CompactSiliconePad {
                                    objectName: "xtCompactTransport_" + tCell.modelData.key
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    width: 46
                                    height: 28
                                    ledColor: root.amberLed
                                    ledOn: Boolean(tCell.btnItem.ledOn)
                                    pressed: Boolean(tCell.btnItem.pressed)
                                    selected: root.selectedControlId === root.buttonIdForPos(tCell.modelData.pos, tCell.btnItem)
                                    onPressStateChanged: function(down) {
                                        var bid = root.buttonIdForPos(tCell.modelData.pos, tCell.btnItem)
                                        root.emitSelect(bid, tCell.resolvedLabel, down ? 1.0 : 0.0, "Transport Button")
                                        if (root.controller && typeof root.controller.pressButton === "function") {
                                            root.controller.pressButton(bid, down)
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                // 7d. Authentic LAYER A / LAYER B Silicone Pads at Bottom Right (aligned with Row 4 & MAIN!)
                Rectangle {
                    x: 0
                    y: 516
                    width: parent.width
                    height: 44
                    radius: 4
                    color: "#25272A"
                    border.width: 0.8
                    border.color: "#1D1F22"

                    Column {
                        anchors.centerIn: parent
                        spacing: 4

                        Row {
                            anchors.horizontalCenter: parent.horizontalCenter
                            spacing: 24

                            CompactSiliconePad {
                                id: layerAButton
                                objectName: "layerAButton"
                                width: 46
                                height: 22
                                ledColor: root.amberLed
                                ledOn: root.isLayerA
                                pressed: false
                                selected: root.selectedControlId === "layer.A"
                                onClicked: root.emitLayer("A")
                            }

                            CompactSiliconePad {
                                id: layerBButton
                                objectName: "layerBButton"
                                width: 46
                                height: 22
                                ledColor: root.amberLed
                                ledOn: root.isLayerB
                                pressed: false
                                selected: root.selectedControlId === "layer.B"
                                onClicked: root.emitLayer("B")
                            }
                        }

                        // Authentic bottom silkscreen legend: ◀ A   LAYER   B ▶
                        Row {
                            anchors.horizontalCenter: parent.horizontalCenter
                            spacing: 14

                            Text {
                                text: "◀ A"
                                font.pixelSize: 8
                                font.bold: true
                                color: root.isLayerA ? "#FFD685" : "#AEB2B9"
                            }

                            Text {
                                text: "LAYER"
                                font.pixelSize: 8
                                font.bold: true
                                font.letterSpacing: 1.0
                                color: root.layerMismatch ? "#F59E0B" : "#C5C9CF"
                            }

                            Text {
                                text: "B ▶"
                                font.pixelSize: 8
                                font.bold: true
                                color: root.isLayerB ? "#FFD685" : "#AEB2B9"
                            }
                        }
                    }
                }
            }
        }
    }
}
