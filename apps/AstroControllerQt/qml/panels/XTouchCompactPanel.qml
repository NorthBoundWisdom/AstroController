import QtQuick

Item {
    id: root

    property var controller: null

    readonly property real naturalWidth: 940
    readonly property real naturalHeight: 456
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

    // Authentic Behringer X-Touch Compact backlit translucent silicone rubber pad
    component SiliconePadButton: Item {
        id: pad

        property string label: ""
        property bool ledOn: false
        property color ledColor: "#FFA62B"
        property bool pressed: false
        property bool selected: false
        property real cornerRadius: 4.5
        property int fontSize: 10

        signal pressStateChanged(bool isPressed)
        signal clicked()

        property bool _localPressed: false
        readonly property bool isDown: pressed || _localPressed

        Item {
            anchors.fill: parent
            scale: pad.isDown ? 0.94 : 1.0

            Behavior on scale {
                NumberAnimation { duration: 50; easing.type: Easing.OutQuad }
            }

            // Soft backlit ambient bleed around silicone well when lit
            Rectangle {
                visible: pad.ledOn
                anchors.fill: parent
                anchors.margins: -3
                radius: pad.cornerRadius + 3
                color: pad.ledColor
                opacity: 0.30
            }

            // Deep matte-black recessed housing bezel
            Rectangle {
                anchors.fill: parent
                radius: pad.cornerRadius
                color: "#090807"
                border.width: pad.selected ? 1.8 : 1
                border.color: pad.selected ? "#4A90FF" : "#2D2A27"
            }

            // Translucent frosted silicone rubber pad body
            Rectangle {
                anchors.fill: parent
                anchors.margins: 2
                radius: Math.max(2, pad.cornerRadius - 1.5)
                border.width: 1
                border.color: pad.ledOn
                    ? Qt.lighter(pad.ledColor, 1.32)
                    : "#46433E"

                gradient: Gradient {
                    GradientStop {
                        position: 0.00
                        color: pad.ledOn
                            ? Qt.lighter(pad.ledColor, 1.24)
                            : "#36332F"
                    }
                    GradientStop {
                        position: 0.45
                        color: pad.ledOn
                            ? pad.ledColor
                            : "#282522"
                    }
                    GradientStop {
                        position: 1.00
                        color: pad.ledOn
                            ? Qt.darker(pad.ledColor, 1.28)
                            : "#1C1A18"
                    }
                }

                // Internal diffuser hot-spot (mimics under-cap SMD LED glow through silicone)
                Rectangle {
                    visible: pad.ledOn
                    anchors.centerIn: parent
                    width: parent.width * 0.72
                    height: parent.height * 0.58
                    radius: height / 2
                    color: "#FFFDF7"
                    opacity: 0.28
                }

                // Soft matte rubber top edge sheen
                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.leftMargin: 3
                    anchors.rightMargin: 3
                    anchors.topMargin: 1
                    height: 1
                    color: "#FFFFFF"
                    opacity: pad.ledOn ? 0.50 : 0.14
                }

                // Subtle unlit LED window hint when off
                Rectangle {
                    visible: !pad.ledOn
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.top: parent.top
                    anchors.topMargin: 2.5
                    width: Math.max(12, parent.width * 0.42)
                    height: 2
                    radius: 1
                    color: "#151311"
                    opacity: 0.85
                }

                // Pressed depression shading
                Rectangle {
                    visible: pad.isDown
                    anchors.fill: parent
                    radius: parent.radius
                    color: "#000000"
                    opacity: 0.20
                }

                Text {
                    anchors.centerIn: parent
                    anchors.verticalCenterOffset: pad.ledOn ? 0 : 1
                    width: parent.width - 6
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    text: pad.label
                    fontSizeMode: Text.HorizontalFit
                    minimumPixelSize: 8
                    font.pixelSize: pad.fontSize
                    font.bold: true
                    color: pad.ledOn ? "#18120B" : "#C8C4BC"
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

    // Authentic Behringer wide dark hard-plastic transport key with backlit top LED slit
    component TransportHardKey: Item {
        id: tkey

        property string symbolText: ""
        property string label: ""
        property color ledColor: "#FFA62B"
        property bool isRecordKey: false
        property bool ledOn: false
        property bool pressed: false
        property bool selected: false

        signal pressStateChanged(bool isPressed)
        signal clicked()

        property bool _localPressed: false
        readonly property bool isDown: pressed || _localPressed

        Item {
            anchors.fill: parent
            scale: tkey.isDown ? 0.94 : 1.0

            Behavior on scale {
                NumberAnimation { duration: 50; easing.type: Easing.OutQuad }
            }

            // Soft LED glow around keycap when lit
            Rectangle {
                visible: tkey.ledOn
                anchors.fill: parent
                anchors.margins: -2.5
                radius: 6.5
                color: tkey.ledColor
                opacity: 0.26
            }

            // Recessed hard-plastic key socket
            Rectangle {
                anchors.fill: parent
                radius: 4.5
                color: "#080706"
                border.width: tkey.selected ? 1.8 : 1
                border.color: tkey.selected ? "#4A90FF" : "#2D2A26"
            }

            // Chamfered dark matte ABS keycap body
            Rectangle {
                anchors.fill: parent
                anchors.margins: 2
                radius: 3.2
                border.width: 1
                border.color: tkey.ledOn ? Qt.lighter(tkey.ledColor, 1.15) : "#47443F"

                gradient: Gradient {
                    GradientStop {
                        position: 0.00
                        color: tkey.ledOn
                            ? Qt.tint("#34312C", Qt.rgba(tkey.ledColor.r, tkey.ledColor.g, tkey.ledColor.b, 0.26))
                            : "#322F2B"
                    }
                    GradientStop {
                        position: 0.55
                        color: tkey.ledOn
                            ? Qt.tint("#22201D", Qt.rgba(tkey.ledColor.r, tkey.ledColor.g, tkey.ledColor.b, 0.18))
                            : "#211F1C"
                    }
                    GradientStop {
                        position: 1.00
                        color: "#151311"
                    }
                }

                // Top specular chamfer
                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.leftMargin: 3
                    anchors.rightMargin: 3
                    anchors.topMargin: 1
                    height: 1
                    color: "#FFFFFF"
                    opacity: tkey.ledOn ? 0.32 : 0.15
                }

                // Backlit top LED slit
                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.top: parent.top
                    anchors.topMargin: 3
                    width: parent.width * 0.56
                    height: 2.5
                    radius: 1.25
                    color: tkey.ledOn ? tkey.ledColor : "#131110"
                    border.width: 0.5
                    border.color: tkey.ledOn ? Qt.lighter(tkey.ledColor, 1.35) : "#3C3935"

                    Rectangle {
                        visible: tkey.ledOn
                        anchors.fill: parent
                        anchors.margins: -2
                        radius: 2.5
                        color: tkey.ledColor
                        opacity: 0.45
                    }
                }

                // Transport glyph
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.verticalCenterOffset: 2.5
                    text: tkey.symbolText
                    font.pixelSize: tkey.isRecordKey ? 13 : 11
                    font.bold: true
                    color: tkey.isRecordKey
                        ? (tkey.ledOn ? "#FF6B6B" : "#DC2626")
                        : (tkey.ledOn ? tkey.ledColor : "#E4E0D8")
                }

                Rectangle {
                    visible: tkey.isDown
                    anchors.fill: parent
                    radius: parent.radius
                    color: "#000000"
                    opacity: 0.24
                }
            }
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onPressed: function(mouse) {
                mouse.accepted = true
                tkey._localPressed = true
                tkey.pressStateChanged(true)
            }
            onReleased: function(mouse) {
                var wasDown = tkey._localPressed
                tkey._localPressed = false
                if (wasDown) {
                    tkey.pressStateChanged(false)
                    if (containsMouse) {
                        tkey.clicked()
                    }
                }
            }
            onCanceled: {
                if (tkey._localPressed) {
                    tkey._localPressed = false
                    tkey.pressStateChanged(false)
                }
            }
        }
    }

    // Authentic Behringer 100mm motorized fader with horizontal dB ladder ticks & sculpted silver cap
    component CompactMotorFader: Item {
        id: fader

        property real position: 0.5
        property real targetPosition: 0.5
        property bool touched: false
        property bool selected: false
        property string stripNumber: "1"
        property string label: ""

        signal touchStateChanged(bool isTouched)
        signal valueDragged(real value01)
        signal interacted()

        property bool _dragging: false
        readonly property bool isTouched: touched || _dragging
        readonly property real clampedPos: Math.max(0.0, Math.min(1.0, isFinite(position) ? position : 0.0))
        readonly property real clampedTarget: Math.max(0.0, Math.min(1.0, isFinite(targetPosition) ? targetPosition : clampedPos))
        readonly property bool targetDiffers: Math.abs(clampedTarget - clampedPos) > 0.015

        // Authentic Behringer X-Touch Compact printed dB scale (from SwiftUI PanelLayout.faderScale)
        readonly property var dbScale: [
            { label: "10",  frac: 0.00, unity: false },
            { label: "5",   frac: 0.11, unity: false },
            { label: "0",   frac: 0.23, unity: true  },
            { label: "-5",  frac: 0.35, unity: false },
            { label: "-10", frac: 0.46, unity: false },
            { label: "-20", frac: 0.60, unity: false },
            { label: "-30", frac: 0.73, unity: false },
            { label: "-40", frac: 0.80, unity: false },
            { label: "-60", frac: 0.91, unity: false },
            { label: "-∞",  frac: 1.00, unity: false }
        ]

        // Recessed fader bay background
        Rectangle {
            anchors.fill: parent
            radius: 5
            color: "#11100E"
            border.width: fader.isTouched ? 1.5 : (fader.selected ? 1.5 : 1)
            border.color: fader.isTouched ? "#F59E0B" : (fader.selected ? "#4A90FF" : "#252320")
        }

        // Top silkscreen strip number or capacitive TOUCH badge
        Item {
            id: faderHeader
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.topMargin: 2
            height: 16

            Text {
                visible: !touchBadge.visible
                anchors.centerIn: parent
                text: fader.stripNumber
                font.pixelSize: 10
                font.bold: true
                font.letterSpacing: 0.6
                color: fader.selected ? "#60A5FA" : "#C8C4BC"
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

        // Fader travel well with printed dB scale + fine horizontal ladder ticks
        Item {
            id: trackZone
            anchors.top: faderHeader.bottom
            anchors.bottom: readoutFooter.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.topMargin: 2
            anchors.bottomMargin: 2

            readonly property real capWidth: 24
            readonly property real capHeight: 30
            readonly property real topMargin: capHeight / 2 + 3
            readonly property real travel: Math.max(24, height - capHeight - 6)
            readonly property real slotCenterX: Math.round(width * 0.59)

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

            // Right-side fine horizontal ladder ticks (25 steps, authentic Behringer console print)
            Repeater {
                model: 25
                delegate: Rectangle {
                    required property int index
                    x: trackZone.slotCenterX + 8
                    y: Math.round(trackZone.topMargin + trackZone.travel * (index / 24.0))
                    width: (index % 4 === 0) ? 9 : 6
                    height: 1
                    color: "#E8E4DC"
                    opacity: (index % 4 === 0) ? 0.28 : 0.14
                }
            }

            // Left-side labeled dB ladder ticks (10, 5, 0, -5, -10, -20, -30, -40, -60, -∞)
            Repeater {
                model: fader.dbScale
                delegate: Item {
                    required property var modelData
                    readonly property real tickY: trackZone.topMargin + trackZone.travel * modelData.frac
                    y: Math.round(tickY) - 5
                    width: trackZone.width
                    height: 10

                    Text {
                        x: 2
                        width: Math.max(14, trackZone.slotCenterX - 18)
                        anchors.verticalCenter: parent.verticalCenter
                        horizontalAlignment: Text.AlignRight
                        text: modelData.label
                        font.pixelSize: modelData.unity ? 8 : 7
                        font.bold: modelData.unity
                        color: modelData.unity ? "#F6F3EC" : "#969188"
                    }

                    // Left tick line
                    Rectangle {
                        x: trackZone.slotCenterX - 14
                        anchors.verticalCenter: parent.verticalCenter
                        width: modelData.unity ? 9 : 6
                        height: modelData.unity ? 2 : 1
                        color: modelData.unity ? "#F6F3EC" : "#9E9A92"
                        opacity: modelData.unity ? 0.95 : 0.55
                    }

                    // Unity 0 dB highlight bar on right side as well
                    Rectangle {
                        visible: modelData.unity
                        x: trackZone.slotCenterX + 6
                        anchors.verticalCenter: parent.verticalCenter
                        width: 11
                        height: 2
                        color: "#F6F3EC"
                        opacity: 0.90
                    }
                }
            }

            // Deep mechanical dust-felt fader slot
            Rectangle {
                x: trackZone.slotCenterX - width / 2
                y: trackZone.topMargin - 5
                width: 4.5
                height: trackZone.travel + 10
                radius: 2
                color: "#050403"
                border.width: 0.8
                border.color: "#2E2B27"
            }

            // Subtle amber/teal travel trace inside slot
            Rectangle {
                x: trackZone.slotCenterX - width / 2
                y: trackZone.yForNormalized(fader.clampedPos)
                width: 2
                height: Math.max(0, (trackZone.topMargin + trackZone.travel) - y)
                radius: 1
                color: fader.isTouched ? "#F59E0B" : "#FFA62B"
                opacity: fader.isTouched ? 0.85 : 0.35
            }

            // Target-position marker bar when software target differs from observed cap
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

            // Sculpted Behringer machined-silver motorized fader cap with finger dip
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

                // Cap cast drop shadow
                Rectangle {
                    x: 1.5
                    y: 3
                    width: parent.width
                    height: parent.height
                    radius: 3.5
                    color: "#000000"
                    opacity: 0.68
                }

                // Contoured brushed-silver metallic cap body (concave finger dip lighting)
                Rectangle {
                    anchors.fill: parent
                    radius: 3.2
                    border.width: fader.isTouched ? 1.8 : 1
                    border.color: fader.isTouched ? "#FBBF24" : "#2D2B27"

                    gradient: Gradient {
                        GradientStop { position: 0.00; color: "#EBEAE4" }
                        GradientStop { position: 0.16; color: "#A29F99" }
                        GradientStop { position: 0.38; color: "#F7F6F1" }
                        GradientStop { position: 0.50; color: "#5E5B56" }
                        GradientStop { position: 0.62; color: "#EEECE6" }
                        GradientStop { position: 0.85; color: "#88857F" }
                        GradientStop { position: 1.00; color: "#CFCBC3" }
                    }

                    // Crisp dark tactile pointer groove across cap center
                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.leftMargin: 1.5
                        anchors.rightMargin: 1.5
                        height: 2
                        color: fader.isTouched ? "#F59E0B" : "#141210"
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

        // Bottom crisp MIDI 0..127 numeric readout
        Item {
            id: readoutFooter
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottomMargin: 2
            height: 14

            Text {
                anchors.centerIn: parent
                text: Math.round(fader.clampedPos * 127)
                font.pixelSize: 9
                font.bold: true
                font.family: root.monoFontFamily
                color: fader.isTouched ? "#FCD34D" : "#A6A198"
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

        // Behringer X-Touch Compact Matte-Black Console Enclosure with Brushed-Silver Side Cheeks
        Rectangle {
            id: chassis
            anchors.fill: parent
            radius: 14
            border.width: 1.5
            border.color: "#3F3C38"
            clip: true

            gradient: Gradient {
                GradientStop { position: 0.00; color: "#1B1A18" }
                GradientStop { position: 0.10; color: "#161514" }
                GradientStop { position: 0.88; color: "#121110" }
                GradientStop { position: 1.00; color: "#0F0E0D" }
            }

            // Subtle warm studio top-edge specular contour
            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                anchors.topMargin: 1.5
                height: 36
                gradient: Gradient {
                    GradientStop { position: 0.0; color: "#14FFFFFF" }
                    GradientStop { position: 1.0; color: "#00FFFFFF" }
                }
            }

            // Left Brushed Metallic Silver Side Cheek Trim (authentic X-Touch Compact signature)
            Rectangle {
                id: leftCheek
                x: 0
                y: 0
                width: 16
                height: parent.height
                radius: 14
                gradient: Gradient {
                    GradientStop { position: 0.00; color: "#807D77" }
                    GradientStop { position: 0.18; color: "#615E59" }
                    GradientStop { position: 0.50; color: "#4D4A46" }
                    GradientStop { position: 0.82; color: "#5E5B56" }
                    GradientStop { position: 1.00; color: "#3A3834" }
                }
                // Square inner right edge of cheek
                Rectangle {
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    width: 8
                    gradient: Gradient {
                        GradientStop { position: 0.00; color: "#76736D" }
                        GradientStop { position: 0.25; color: "#5A5752" }
                        GradientStop { position: 0.75; color: "#484541" }
                        GradientStop { position: 1.00; color: "#363430" }
                    }
                }
                // Brushed highlight line & recessed panel seam
                Rectangle { x: 2; y: 12; width: 1.5; height: parent.height - 24; color: "#B5B1A9"; opacity: 0.35 }
                Rectangle { anchors.right: parent.right; y: 0; width: 1.5; height: parent.height; color: "#090807" }
            }

            // Right Brushed Metallic Silver Side Cheek Trim
            Rectangle {
                id: rightCheek
                x: parent.width - 16
                y: 0
                width: 16
                height: parent.height
                radius: 14
                gradient: Gradient {
                    GradientStop { position: 0.00; color: "#807D77" }
                    GradientStop { position: 0.18; color: "#615E59" }
                    GradientStop { position: 0.50; color: "#4D4A46" }
                    GradientStop { position: 0.82; color: "#5E5B56" }
                    GradientStop { position: 1.00; color: "#3A3834" }
                }
                Rectangle {
                    anchors.left: parent.left
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    width: 8
                    gradient: Gradient {
                        GradientStop { position: 0.00; color: "#76736D" }
                        GradientStop { position: 0.25; color: "#5A5752" }
                        GradientStop { position: 0.75; color: "#484541" }
                        GradientStop { position: 1.00; color: "#363430" }
                    }
                }
                Rectangle { anchors.left: parent.left; y: 0; width: 1.5; height: parent.height; color: "#090807" }
                Rectangle { anchors.right: parent.right; anchors.rightMargin: 2; y: 12; width: 1.5; height: parent.height - 24; color: "#B5B1A9"; opacity: 0.30 }
            }

            // Recessed Dark Hex Cheek Mounting Screws (4 corners on metallic side cheeks)
            Repeater {
                model: [
                    { sx: 8, sy: 18 }, { sx: 932, sy: 18 },
                    { sx: 8, sy: 438 }, { sx: 932, sy: 438 }
                ]
                delegate: Rectangle {
                    required property var modelData
                    x: modelData.sx - 4
                    y: modelData.sy - 4
                    width: 8
                    height: 8
                    radius: 4
                    color: "#2B2926"
                    border.width: 0.9
                    border.color: "#8E8A82"

                    Rectangle {
                        anchors.centerIn: parent
                        width: 3.2
                        height: 3.2
                        radius: 1.6
                        color: "#0C0B09"
                    }
                }
            }

            // Top Behringer Silkscreen Header: Branding, Subtitle, Layer Mismatch Warning & Active Layer Readout
            Item {
                id: headerBar
                x: 26
                y: 8
                width: root.naturalWidth - 52
                height: 32

                Row {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 12

                    // Authentic Behringer model silkscreen
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: "X-TOUCH COMPACT"
                        font.pixelSize: 17
                        font.bold: true
                        font.letterSpacing: 1.9
                        color: "#F3F0EA"
                    }

                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        width: 1
                        height: 14
                        color: "#3F3C37"
                    }

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: "UNIVERSAL USB/MIDI CONTROLLER"
                        font.pixelSize: 10
                        font.bold: true
                        font.letterSpacing: 1.2
                        color: "#9D988F"
                    }

                    // Prominent Amber LAYER MISMATCH Warning Badge (preserved objectName for tst_panels.qml)
                    Rectangle {
                        id: layerMismatchBadge
                        objectName: "layerMismatchBadge"
                        visible: root.layerMismatch
                        anchors.verticalCenter: parent.verticalCenter
                        width: 148
                        height: 22
                        radius: 4
                        color: "#472506"
                        border.width: 1.4
                        border.color: "#F59E0B"

                        Row {
                            anchors.centerIn: parent
                            spacing: 5
                            Text {
                                text: "▲"
                                font.pixelSize: 10
                                font.bold: true
                                color: "#FBBF24"
                            }
                            Text {
                                text: "LAYER MISMATCH"
                                font.pixelSize: 10
                                font.bold: true
                                font.letterSpacing: 0.5
                                color: "#FEF3C7"
                            }
                        }
                    }
                }

                // Right Header: Active Layer Toggle Pill (mirrors right-deck Layer A/B hardware buttons)
                Row {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 10

                    Text {
                        visible: !root.layerMismatch
                        anchors.verticalCenter: parent.verticalCenter
                        text: "9 MOTOR FADERS · 16 ENCODERS"
                        font.pixelSize: 9
                        font.bold: true
                        font.letterSpacing: 0.8
                        color: "#7C7870"
                    }

                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        width: 86
                        height: 22
                        radius: 4
                        color: "#1F1D1A"
                        border.width: 1
                        border.color: root.layerMismatch ? "#F59E0B" : "#403C36"

                        Row {
                            anchors.centerIn: parent
                            spacing: 5

                            Rectangle {
                                anchors.verticalCenter: parent.verticalCenter
                                width: 6
                                height: 6
                                radius: 3
                                color: root.layerMismatch ? "#F59E0B" : "#FFA62B"
                            }

                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                text: "LAYER " + root.activeLayer
                                font.pixelSize: 10
                                font.bold: true
                                font.letterSpacing: 0.8
                                color: "#F3EFE8"
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.emitLayer(root.isLayerA ? "B" : "A")
                        }
                    }
                }
            }

            // Recessed horizontal chassis groove below header
            Rectangle {
                x: 22
                y: 44
                width: root.naturalWidth - 44
                height: 1
                color: "#090807"
            }
            Rectangle {
                x: 22
                y: 45
                width: root.naturalWidth - 44
                height: 1
                color: "#2B2925"
            }

            // Main Console Deck: 8 Channel Strips + 1 Main Strip + Right Aux/Layer/Transport Deck
            Row {
                x: 26
                y: 52
                spacing: 10

                // ZONE 1: 8 Channel Strips (Top Encoders 1..8, 3 Silicone Button Rows, 100mm Faders 1..8, Row 4 Select)
                Row {
                    spacing: 4

                    Repeater {
                        model: 8
                        delegate: Rectangle {
                            id: channelStrip
                            required property int index
                            readonly property var encItem: root.encoderAt(index)
                            readonly property var faderItem: root.faderAt(index)
                            readonly property var btnRow0: root.buttonAt(index, "REC")
                            readonly property var btnRow1: root.buttonAt(8 + index, "SOLO")
                            readonly property var btnRow2: root.buttonAt(16 + index, "MUTE")
                            readonly property var btnSel: root.buttonAt(24 + index, "SEL")
                            readonly property bool faderSelected: root.selectedControlId === ("fader." + faderItem.index)

                            width: 71
                            height: 392
                            radius: 5
                            color: "#151412"
                            border.width: faderSelected ? 1.4 : 1
                            border.color: faderSelected ? "#4A90FF" : "#24221F"

                            Column {
                                anchors.fill: parent
                                anchors.topMargin: 5
                                anchors.bottomMargin: 5
                                anchors.leftMargin: 3
                                anchors.rightMargin: 3
                                spacing: 5

                                // Channel Push-Encoder (1..8) with 13-segment Behringer amber LED ring
                                Item {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    width: 63
                                    height: 62

                                    RotaryEncoderKnob {
                                        objectName: "xtCompactEncoder_" + channelStrip.index
                                        anchors.fill: parent
                                        compact: true
                                        segmentCount: 13
                                        value: Number(channelStrip.encItem.value !== undefined ? channelStrip.encItem.value : 0.5)
                                        ringMode: channelStrip.encItem.ringStyle ? String(channelStrip.encItem.ringStyle) : "fan"
                                        ledColor: "#FFA62B"
                                        label: channelStrip.encItem.label ? String(channelStrip.encItem.label) : ("E" + (channelStrip.index + 1))
                                        pushable: true
                                        selected: root.selectedControlId === ("encoder." + channelStrip.encItem.index)
                                        onInteracted: root.emitSelect("encoder." + channelStrip.encItem.index, label, value, "Channel Encoder")
                                        onDeltaMoved: function(delta) {
                                            if (root.controller && typeof root.controller.nudgeEncoder === "function") {
                                                root.controller.nudgeEncoder(channelStrip.encItem.index, delta)
                                            }
                                        }
                                        onPushStateChanged: function(down) {
                                            if (root.controller && typeof root.controller.pushEncoder === "function") {
                                                root.controller.pushEncoder(channelStrip.encItem.index, down)
                                            }
                                        }
                                    }

                                    // Subtle push-switch indicator dot on upper-right corner of encoder cell
                                    Rectangle {
                                        anchors.top: parent.top
                                        anchors.right: parent.right
                                        anchors.topMargin: 1
                                        anchors.rightMargin: 2
                                        width: 4
                                        height: 4
                                        radius: 2
                                        color: "#FFA62B"
                                        opacity: 0.45
                                    }
                                }

                                // 3 Rows of Translucent Backlit Silicone Rubber Buttons (Rows 1..3)
                                Column {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    spacing: 4

                                    SiliconePadButton {
                                        objectName: "xtCompactBtn_" + channelStrip.index
                                        width: 58
                                        height: 22
                                        label: channelStrip.btnRow0.label ? String(channelStrip.btnRow0.label) : "REC"
                                        ledColor: "#EF4444"
                                        ledOn: Boolean(channelStrip.btnRow0.ledOn)
                                        pressed: Boolean(channelStrip.btnRow0.pressed)
                                        selected: root.selectedControlId === root.buttonIdForPos(channelStrip.index, channelStrip.btnRow0)
                                        onPressStateChanged: function(down) {
                                            var bid = root.buttonIdForPos(channelStrip.index, channelStrip.btnRow0)
                                            root.emitSelect(bid, label, down ? 1.0 : 0.0, "Strip Button Row 1")
                                            if (root.controller && typeof root.controller.pressButton === "function") {
                                                root.controller.pressButton(bid, down)
                                            }
                                        }
                                    }

                                    SiliconePadButton {
                                        objectName: "xtCompactBtn_" + (8 + channelStrip.index)
                                        width: 58
                                        height: 22
                                        label: channelStrip.btnRow1.label ? String(channelStrip.btnRow1.label) : "SOLO"
                                        ledColor: "#FFA62B"
                                        ledOn: Boolean(channelStrip.btnRow1.ledOn)
                                        pressed: Boolean(channelStrip.btnRow1.pressed)
                                        selected: root.selectedControlId === root.buttonIdForPos(8 + channelStrip.index, channelStrip.btnRow1)
                                        onPressStateChanged: function(down) {
                                            var bid = root.buttonIdForPos(8 + channelStrip.index, channelStrip.btnRow1)
                                            root.emitSelect(bid, label, down ? 1.0 : 0.0, "Strip Button Row 2")
                                            if (root.controller && typeof root.controller.pressButton === "function") {
                                                root.controller.pressButton(bid, down)
                                            }
                                        }
                                    }

                                    SiliconePadButton {
                                        objectName: "xtCompactBtn_" + (16 + channelStrip.index)
                                        width: 58
                                        height: 22
                                        label: channelStrip.btnRow2.label ? String(channelStrip.btnRow2.label) : "MUTE"
                                        ledColor: "#34D399"
                                        ledOn: Boolean(channelStrip.btnRow2.ledOn)
                                        pressed: Boolean(channelStrip.btnRow2.pressed)
                                        selected: root.selectedControlId === root.buttonIdForPos(16 + channelStrip.index, channelStrip.btnRow2)
                                        onPressStateChanged: function(down) {
                                            var bid = root.buttonIdForPos(16 + channelStrip.index, channelStrip.btnRow2)
                                            root.emitSelect(bid, label, down ? 1.0 : 0.0, "Strip Button Row 3")
                                            if (root.controller && typeof root.controller.pressButton === "function") {
                                                root.controller.pressButton(bid, down)
                                            }
                                        }
                                    }
                                }

                                // 100mm Motorized Channel Fader (1..8) with full Behringer dB ladder
                                CompactMotorFader {
                                    objectName: "xtCompactFader_" + channelStrip.index
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    width: 65
                                    height: 206
                                    stripNumber: String(channelStrip.index + 1)
                                    label: channelStrip.faderItem.label ? String(channelStrip.faderItem.label) : ("CH " + (channelStrip.index + 1))
                                    position: Number(channelStrip.faderItem.position !== undefined ? channelStrip.faderItem.position : 0.5)
                                    targetPosition: Number(channelStrip.faderItem.target !== undefined ? channelStrip.faderItem.target : 0.5)
                                    touched: Boolean(channelStrip.faderItem.touched)
                                    selected: channelStrip.faderSelected
                                    onInteracted: root.emitSelect("fader." + channelStrip.faderItem.index, label, position, "Motorized Fader")
                                    onTouchStateChanged: function(isTouched) {
                                        if (root.controller && typeof root.controller.setFaderTouch === "function") {
                                            root.controller.setFaderTouch(channelStrip.faderItem.index, isTouched)
                                        }
                                    }
                                    onValueDragged: function(value01) {
                                        if (root.controller && typeof root.controller.setFader === "function") {
                                            root.controller.setFader(channelStrip.faderItem.index, value01)
                                        }
                                    }
                                }

                                // Row 4 Silicone Select / Mute Button below Fader (buttons 25..32)
                                SiliconePadButton {
                                    objectName: "xtCompactBtn_" + (24 + channelStrip.index)
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    width: 58
                                    height: 24
                                    label: channelStrip.btnSel.label ? String(channelStrip.btnSel.label) : ("SEL " + (channelStrip.index + 1))
                                    ledColor: "#34D399"
                                    ledOn: Boolean(channelStrip.btnSel.ledOn)
                                    pressed: Boolean(channelStrip.btnSel.pressed)
                                    selected: root.selectedControlId === root.buttonIdForPos(24 + channelStrip.index, channelStrip.btnSel)
                                    onPressStateChanged: function(down) {
                                        var bid = root.buttonIdForPos(24 + channelStrip.index, channelStrip.btnSel)
                                        root.emitSelect(bid, label, down ? 1.0 : 0.0, "Select Button")
                                        if (root.controller && typeof root.controller.pressButton === "function") {
                                            root.controller.pressButton(bid, down)
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                // ZONE 2: MAIN / Master Strip (Dark Recessed Status Bay + 100mm Main Fader 9 + Main Button 33)
                Rectangle {
                    id: masterStrip
                    readonly property var mainFaderItem: root.faderAt(8)
                    readonly property var mainBtnItem: root.buttonAt(32, "MAIN")
                    readonly property bool mainFaderSelected: root.selectedControlId === ("fader." + mainFaderItem.index)

                    width: 76
                    height: 392
                    radius: 5
                    color: "#191715"
                    border.width: mainFaderSelected ? 1.4 : 1
                    border.color: mainFaderSelected ? "#4A90FF" : "#35322E"

                    Column {
                        anchors.fill: parent
                        anchors.topMargin: 5
                        anchors.bottomMargin: 5
                        anchors.leftMargin: 4
                        anchors.rightMargin: 4
                        spacing: 5

                        // Authentic Recessed Dark Status Indicator Bay (USB, MIDI IN/OUT, LAYER A/B)
                        Rectangle {
                            anchors.horizontalCenter: parent.horizontalCenter
                            width: 68
                            height: 141
                            radius: 5
                            color: "#0D0C0B"
                            border.width: 1
                            border.color: "#2C2925"

                            Column {
                                anchors.centerIn: parent
                                spacing: 11

                                // INTERFACE / USB
                                Column {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    spacing: 3
                                    Text {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: "INTERFACE"
                                        font.pixelSize: 8
                                        font.bold: true
                                        font.letterSpacing: 0.7
                                        color: "#7E7A72"
                                    }
                                    Item {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        width: 12
                                        height: 10
                                        Rectangle {
                                            anchors.centerIn: parent
                                            width: 11
                                            height: 11
                                            radius: 5.5
                                            color: "#38BDF8"
                                            opacity: 0.30
                                        }
                                        Rectangle {
                                            anchors.centerIn: parent
                                            width: 6
                                            height: 6
                                            radius: 3
                                            color: "#38BDF8"
                                            border.width: 0.5
                                            border.color: "#BAE6FD"
                                        }
                                    }
                                    Text {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: "USB"
                                        font.pixelSize: 8
                                        font.bold: true
                                        color: "#B8DDF5"
                                    }
                                }

                                // MIDI IN / OUT LEDs
                                Column {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    spacing: 3
                                    Text {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: "MIDI"
                                        font.pixelSize: 8
                                        font.bold: true
                                        font.letterSpacing: 0.8
                                        color: "#7E7A72"
                                    }
                                    Row {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        spacing: 12
                                        Column {
                                            spacing: 2.5
                                            Item {
                                                anchors.horizontalCenter: parent.horizontalCenter
                                                width: 10; height: 9
                                                Rectangle { anchors.centerIn: parent; width: 10; height: 10; radius: 5; color: "#FFA62B"; opacity: 0.30 }
                                                Rectangle { anchors.centerIn: parent; width: 5.5; height: 5.5; radius: 2.75; color: "#FFA62B" }
                                            }
                                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "IN"; font.pixelSize: 8; font.bold: true; color: "#C8C3BA" }
                                        }
                                        Column {
                                            spacing: 2.5
                                            Item {
                                                anchors.horizontalCenter: parent.horizontalCenter
                                                width: 10; height: 9
                                                Rectangle { visible: !root.listenOnly; anchors.centerIn: parent; width: 10; height: 10; radius: 5; color: "#FFA62B"; opacity: 0.30 }
                                                Rectangle { anchors.centerIn: parent; width: 5.5; height: 5.5; radius: 2.75; color: root.listenOnly ? "#312E2A" : "#FFA62B" }
                                            }
                                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "OUT"; font.pixelSize: 8; font.bold: true; color: root.listenOnly ? "#6D6962" : "#C8C3BA" }
                                        }
                                    }
                                }

                                // LAYER A / LAYER B Status LEDs
                                Column {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    spacing: 3
                                    Text {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: "LAYER"
                                        font.pixelSize: 8
                                        font.bold: true
                                        font.letterSpacing: 0.8
                                        color: root.layerMismatch ? "#F59E0B" : "#7E7A72"
                                    }
                                    Row {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        spacing: 14
                                        Column {
                                            spacing: 2.5
                                            Item {
                                                anchors.horizontalCenter: parent.horizontalCenter
                                                width: 10; height: 9
                                                Rectangle { visible: root.isLayerA; anchors.centerIn: parent; width: 10; height: 10; radius: 5; color: root.layerMismatch ? "#F59E0B" : "#34D399"; opacity: 0.36 }
                                                Rectangle { anchors.centerIn: parent; width: 5.5; height: 5.5; radius: 2.75; color: root.isLayerA ? (root.layerMismatch ? "#F59E0B" : "#34D399") : "#312E2A" }
                                            }
                                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "A"; font.pixelSize: 8; font.bold: true; color: root.isLayerA ? "#F3EFE8" : "#6D6962" }
                                        }
                                        Column {
                                            spacing: 2.5
                                            Item {
                                                anchors.horizontalCenter: parent.horizontalCenter
                                                width: 10; height: 9
                                                Rectangle { visible: root.isLayerB; anchors.centerIn: parent; width: 10; height: 10; radius: 5; color: root.layerMismatch ? "#F59E0B" : "#34D399"; opacity: 0.36 }
                                                Rectangle { anchors.centerIn: parent; width: 5.5; height: 5.5; radius: 2.75; color: root.isLayerB ? (root.layerMismatch ? "#F59E0B" : "#34D399") : "#312E2A" }
                                            }
                                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "B"; font.pixelSize: 8; font.bold: true; color: root.isLayerB ? "#F3EFE8" : "#6D6962" }
                                        }
                                    }
                                }
                            }
                        }

                        // MAIN 100mm Motorized Fader (9th fader)
                        CompactMotorFader {
                            objectName: "xtCompactMainFader"
                            anchors.horizontalCenter: parent.horizontalCenter
                            width: 68
                            height: 206
                            stripNumber: "MAIN"
                            label: masterStrip.mainFaderItem.label ? String(masterStrip.mainFaderItem.label) : "MAIN"
                            position: Number(masterStrip.mainFaderItem.position !== undefined ? masterStrip.mainFaderItem.position : 0.5)
                            targetPosition: Number(masterStrip.mainFaderItem.target !== undefined ? masterStrip.mainFaderItem.target : 0.5)
                            touched: Boolean(masterStrip.mainFaderItem.touched)
                            selected: masterStrip.mainFaderSelected
                            onInteracted: root.emitSelect("fader." + masterStrip.mainFaderItem.index, label, position, "Main Motorized Fader")
                            onTouchStateChanged: function(isTouched) {
                                if (root.controller && typeof root.controller.setFaderTouch === "function") {
                                    root.controller.setFaderTouch(masterStrip.mainFaderItem.index, isTouched)
                                }
                            }
                            onValueDragged: function(value01) {
                                if (root.controller && typeof root.controller.setFader === "function") {
                                    root.controller.setFader(masterStrip.mainFaderItem.index, value01)
                                }
                            }
                        }

                        // MAIN Bottom Silicone Rubber Button (33rd button)
                        SiliconePadButton {
                            objectName: "xtCompactBtn_32"
                            anchors.horizontalCenter: parent.horizontalCenter
                            width: 60
                            height: 24
                            label: masterStrip.mainBtnItem.label ? String(masterStrip.mainBtnItem.label) : "MAIN"
                            ledColor: "#FFA62B"
                            ledOn: Boolean(masterStrip.mainBtnItem.ledOn)
                            pressed: Boolean(masterStrip.mainBtnItem.pressed)
                            selected: root.selectedControlId === root.buttonIdForPos(32, masterStrip.mainBtnItem)
                            onPressStateChanged: function(down) {
                                var bid = root.buttonIdForPos(32, masterStrip.mainBtnItem)
                                root.emitSelect(bid, label, down ? 1.0 : 0.0, "Master Button")
                                if (root.controller && typeof root.controller.pressButton === "function") {
                                    root.controller.pressButton(bid, down)
                                }
                            }
                        }
                    }
                }

                // ZONE 3: Right Deck — 8 Auxiliary Encoders (2x4) + Hardware Layer A/B + 6 Transport Keys (3x2)
                Rectangle {
                    id: sideBlock
                    width: 196
                    height: 392
                    radius: 5
                    color: "#151412"
                    border.width: 1
                    border.color: "#282622"

                    // Top Aux Encoders Section (9..16 in 2x4 matrix)
                    Text {
                        x: 8
                        y: 6
                        width: parent.width - 16
                        horizontalAlignment: Text.AlignHCenter
                        text: "AUX ENCODERS (9–16)"
                        font.pixelSize: 9
                        font.bold: true
                        font.letterSpacing: 1.0
                        color: "#9A958D"
                    }

                    Grid {
                        x: 9
                        y: 20
                        columns: 2
                        columnSpacing: 10
                        rowSpacing: 3

                        Repeater {
                            model: 8
                            delegate: Item {
                                id: auxEncCell
                                required property int index
                                readonly property int encPos: 8 + index
                                readonly property var encItem: root.encoderAt(encPos)
                                width: 84
                                height: 53

                                // Subtle Behringer index silkscreen beside dial
                                Text {
                                    x: 2
                                    y: 3
                                    text: String(auxEncCell.encPos + 1)
                                    font.pixelSize: 9
                                    font.bold: true
                                    font.family: root.monoFontFamily
                                    color: root.selectedControlId === ("encoder." + auxEncCell.encItem.index) ? "#60A5FA" : "#8B867E"
                                }

                                RotaryEncoderKnob {
                                    objectName: "xtCompactEncoder_" + auxEncCell.encPos
                                    anchors.centerIn: parent
                                    anchors.horizontalCenterOffset: 4
                                    width: 50
                                    height: 50
                                    compact: true
                                    segmentCount: 13
                                    value: Number(auxEncCell.encItem.value !== undefined ? auxEncCell.encItem.value : 0.5)
                                    ringMode: auxEncCell.encItem.ringStyle ? String(auxEncCell.encItem.ringStyle) : "fan"
                                    ledColor: "#FFA62B"
                                    label: ""
                                    pushable: true
                                    selected: root.selectedControlId === ("encoder." + auxEncCell.encItem.index)
                                    onInteracted: root.emitSelect("encoder." + auxEncCell.encItem.index, auxEncCell.encItem.label ? String(auxEncCell.encItem.label) : ("E" + (auxEncCell.encPos + 1)), value, "Auxiliary Encoder")
                                    onDeltaMoved: function(delta) {
                                        if (root.controller && typeof root.controller.nudgeEncoder === "function") {
                                            root.controller.nudgeEncoder(auxEncCell.encItem.index, delta)
                                        }
                                    }
                                    onPushStateChanged: function(down) {
                                        if (root.controller && typeof root.controller.pushEncoder === "function") {
                                            root.controller.pushEncoder(auxEncCell.encItem.index, down)
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // Recessed Groove Divider above Layer Section
                    Rectangle { x: 10; y: 246; width: parent.width - 20; height: 1; color: "#0A0908" }
                    Rectangle { x: 10; y: 247; width: parent.width - 20; height: 1; color: "#2A2824" }

                    // Hardware LAYER A / LAYER B Illuminated Silicone Buttons
                    Text {
                        x: 8
                        y: 251
                        width: parent.width - 16
                        horizontalAlignment: Text.AlignHCenter
                        text: "LAYER"
                        font.pixelSize: 9
                        font.bold: true
                        font.letterSpacing: 1.3
                        color: root.layerMismatch ? "#F59E0B" : "#9A958D"
                    }

                    Row {
                        x: 9
                        y: 265
                        spacing: 10

                        SiliconePadButton {
                            id: layerAButton
                            objectName: "layerAButton"
                            width: 84
                            height: 28
                            cornerRadius: 5
                            fontSize: 11
                            label: "LAYER A"
                            ledColor: "#FFA62B"
                            ledOn: root.isLayerA
                            pressed: false
                            selected: root.selectedControlId === "layer.A"
                            onClicked: root.emitLayer("A")
                        }

                        SiliconePadButton {
                            id: layerBButton
                            objectName: "layerBButton"
                            width: 84
                            height: 28
                            cornerRadius: 5
                            fontSize: 11
                            label: "LAYER B"
                            ledColor: "#FFA62B"
                            ledOn: root.isLayerB
                            pressed: false
                            selected: root.selectedControlId === "layer.B"
                            onClicked: root.emitLayer("B")
                        }
                    }

                    // Recessed Groove Divider above Transport Section
                    Rectangle { x: 10; y: 299; width: parent.width - 20; height: 1; color: "#0A0908" }
                    Rectangle { x: 10; y: 300; width: parent.width - 20; height: 1; color: "#2A2824" }

                    // 6 Wide Dark Hard-Plastic Transport Keys (3 columns x 2 rows)
                    Text {
                        x: 8
                        y: 304
                        width: parent.width - 16
                        horizontalAlignment: Text.AlignHCenter
                        text: "TRANSPORT"
                        font.pixelSize: 9
                        font.bold: true
                        font.letterSpacing: 1.2
                        color: "#9A958D"
                    }

                    Grid {
                        x: 9
                        y: 318
                        columns: 3
                        columnSpacing: 5
                        rowSpacing: 6

                        Repeater {
                            model: [
                                { pos: 33, sym: "◀◀", key: "REW",  label: "REW",  color: "#F2EFE9", isRec: false },
                                { pos: 34, sym: "▶▶", key: "FWD",  label: "FF",   color: "#F2EFE9", isRec: false },
                                { pos: 35, sym: "■",  key: "STOP", label: "STOP", color: "#FFA62B", isRec: false },
                                { pos: 36, sym: "▶",  key: "PLAY", label: "PLAY", color: "#34D399", isRec: false },
                                { pos: 37, sym: "↻",  key: "LOOP", label: "LOOP", color: "#F59E0B", isRec: false },
                                { pos: 38, sym: "●",  key: "REC",  label: "REC",  color: "#EF4444", isRec: true  }
                            ]
                            delegate: TransportHardKey {
                                required property var modelData
                                readonly property var btnItem: root.buttonAt(modelData.pos, modelData.label)
                                readonly property string resolvedLabel: (btnItem && btnItem.label) ? String(btnItem.label) : modelData.label
                                readonly property string resolvedSymbol: {
                                    var upper = resolvedLabel.toUpperCase()
                                    if (upper === "REW") return "◀◀"
                                    if (upper === "FF" || upper === "FWD") return "▶▶"
                                    if (upper === "STOP") return "■"
                                    if (upper === "PLAY") return "▶"
                                    if (upper === "LOOP") return "↻"
                                    if (upper === "REC" || upper === "RECORD") return "●"
                                    return modelData.sym
                                }
                                readonly property bool resolvedIsRec: {
                                    var upper = resolvedLabel.toUpperCase()
                                    return modelData.isRec || upper === "REC" || upper === "RECORD"
                                }
                                readonly property color resolvedColor: {
                                    var upper = resolvedLabel.toUpperCase()
                                    if (upper === "REC" || upper === "RECORD") return "#EF4444"
                                    if (upper === "PLAY") return "#34D399"
                                    if (upper === "STOP") return "#FFA62B"
                                    if (upper === "LOOP") return "#F59E0B"
                                    return modelData.color
                                }
                                objectName: "xtCompactTransport_" + modelData.key
                                width: 56
                                height: 31
                                symbolText: resolvedSymbol
                                label: resolvedLabel
                                ledColor: resolvedColor
                                isRecordKey: resolvedIsRec
                                ledOn: Boolean(btnItem.ledOn)
                                pressed: Boolean(btnItem.pressed)
                                selected: root.selectedControlId === root.buttonIdForPos(modelData.pos, btnItem)
                                onPressStateChanged: function(down) {
                                    var bid = root.buttonIdForPos(modelData.pos, btnItem)
                                    root.emitSelect(bid, resolvedLabel, down ? 1.0 : 0.0, "Transport Button")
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
