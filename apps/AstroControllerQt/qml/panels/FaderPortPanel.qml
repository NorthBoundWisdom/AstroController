pragma ComponentBehavior: Bound
import QtQuick

Item {
    id: root

    property var controller: null

    readonly property real naturalWidth: 440
    readonly property real naturalHeight: 650
    implicitWidth: naturalWidth
    implicitHeight: naturalHeight

    readonly property real panelScale: (width > 0 && height > 0)
        ? Math.max(0.42, Math.min(1.25, Math.min(width / naturalWidth, height / naturalHeight)))
        : 1.0

    readonly property var fpState: (controller && controller.faderPortState) ? controller.faderPortState : null
    readonly property real faderPosition: (fpState && fpState.faderPosition !== undefined) ? Number(fpState.faderPosition) : 0.5
    readonly property real faderTarget: (fpState && fpState.faderTarget !== undefined) ? Number(fpState.faderTarget) : faderPosition
    readonly property bool faderTouched: Boolean(fpState && fpState.faderTouched)
    readonly property real encoderValue: (fpState && fpState.encoderValue !== undefined) ? Number(fpState.encoderValue) : 0.5
    readonly property var buttonList: (fpState && fpState.buttons) ? fpState.buttons : []
    readonly property string selectedControlId: (controller && controller.selectedControlId) ? String(controller.selectedControlId) : ""
    readonly property bool faderSelected: selectedControlId === "fader.0" || selectedControlId === "fader"
    readonly property string monoFont: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")

    function rgbaStr(c, alpha) {
        return "rgba(" + Math.round(c.r * 255) + "," + Math.round(c.g * 255) + "," + Math.round(c.b * 255) + "," + alpha + ")"
    }

    function mixColor(baseColor, tintColor, weight) {
        var b = Qt.color(baseColor)
        var t = Qt.color(tintColor)
        var w = Math.max(0.0, Math.min(1.0, weight))
        return Qt.rgba(
            b.r * (1.0 - w) + t.r * w,
            b.g * (1.0 - w) + t.g * w,
            b.b * (1.0 - w) + t.b * w,
            1.0
        )
    }

    function mixColorCss(baseColor, tintColor, weight) {
        var c = mixColor(baseColor, tintColor, weight)
        return "rgb(" + Math.round(c.r * 255) + "," + Math.round(c.g * 255) + "," + Math.round(c.b * 255) + ")"
    }

    function findButton(defaultId, aliases) {
        if (!buttonList || buttonList.length === 0) {
            return null
        }
        var targets = [String(defaultId).toLowerCase()]
        if (aliases) {
            for (var a = 0; a < aliases.length; ++a) {
                targets.push(String(aliases[a]).toLowerCase())
            }
        }
        for (var i = 0; i < buttonList.length; ++i) {
            var item = buttonList[i]
            if (!item) {
                continue
            }
            var itemId = item.id !== undefined ? String(item.id).toLowerCase() : ""
            var itemLabel = item.label !== undefined ? String(item.label).toLowerCase() : ""
            for (var t = 0; t < targets.length; ++t) {
                if (itemId === targets[t] || itemLabel === targets[t]) {
                    return item
                }
            }
        }
        return null
    }

    function buttonIdFor(defaultId, aliases) {
        var found = findButton(defaultId, aliases)
        return (found && found.id !== undefined) ? String(found.id) : defaultId
    }

    function buttonLabelFor(defaultId, fallbackLabel, aliases) {
        var found = findButton(defaultId, aliases)
        return (found && found.label !== undefined && String(found.label).length > 0) ? String(found.label) : fallbackLabel
    }

    function buttonPressed(defaultId, aliases) {
        var found = findButton(defaultId, aliases)
        return Boolean(found && found.pressed)
    }

    function buttonLedOn(defaultId, aliases) {
        var found = findButton(defaultId, aliases)
        return Boolean(found && found.ledOn)
    }

    function buttonColor(defaultId, fallbackHex, aliases) {
        var found = findButton(defaultId, aliases)
        if (found && found.hasRgb && found.rgbHex && String(found.rgbHex).length >= 4) {
            return String(found.rgbHex)
        }
        if (found && found.rgbHex && String(found.rgbHex).length >= 4) {
            return String(found.rgbHex)
        }
        return fallbackHex
    }

    function emitButton(defaultId, fallbackLabel, aliases, isPressed) {
        var resolvedId = buttonIdFor(defaultId, aliases)
        if (controller) {
            if (typeof controller.selectControl === "function") {
                controller.selectControl(resolvedId, buttonLabelFor(defaultId, fallbackLabel, aliases), isPressed ? 1.0 : 0.0, "FaderPort v2 Button")
            }
            if (typeof controller.pressButton === "function") {
                controller.pressButton(resolvedId, isPressed)
            }
        }
    }

    function emitSelect(controlId, label, val, meta) {
        if (controller && typeof controller.selectControl === "function") {
            controller.selectControl(controlId, label, val, meta)
        }
    }

    // Recessed Torx/hex machine screw
    component FpScrew: Item {
        id: screw
        width: 11
        height: 11
        property color rimColor: "#3D3B37"
        property color headColor: "#1E1D1B"

        Canvas {
            anchors.fill: parent
            onPaint: {
                if (width <= 0 || height <= 0) return
                var ctx = getContext("2d")
                if (!ctx) return
                ctx.clearRect(0, 0, width, height)

                var cx = width / 2
                var cy = height / 2
                var r = Math.min(cx, cy) - 0.6

                ctx.beginPath()
                ctx.arc(cx, cy, r, 0, Math.PI * 2)
                ctx.fillStyle = screw.headColor
                ctx.fill()
                ctx.lineWidth = 0.9
                ctx.strokeStyle = screw.rimColor
                ctx.stroke()

                // Recessed hex/Torx socket
                var hr = r * 0.48
                ctx.beginPath()
                for (var i = 0; i < 6; ++i) {
                    var ang = (Math.PI / 3) * i - Math.PI / 6
                    var px = cx + Math.cos(ang) * hr
                    var py = cy + Math.sin(ang) * hr
                    if (i === 0) ctx.moveTo(px, py)
                    else ctx.lineTo(px, py)
                }
                ctx.closePath()
                ctx.fillStyle = "#080706"
                ctx.fill()
            }
        }
    }

    // Authentic PreSonus rectangular rubber keycap with hex address and white shift pill
    component FpKeycap: Item {
        id: keyItem
        width: 60
        height: 50

        property string label: ""
        property string secondaryLabel: ""
        property string hexCode: ""
        property bool shiftStyle: false
        property real idleTintStrength: 0.24
        property bool ledOn: false
        property color rgbColor: "#38BDF8"
        property bool pressed: false
        property bool selected: false

        signal pressStateChanged(bool isPressed)

        property bool _localPressed: false
        readonly property bool isDown: pressed || _localPressed

        Item {
            id: capWrap
            width: keyItem.width
            height: 32
            anchors.top: parent.top
            anchors.horizontalCenter: parent.horizontalCenter
            scale: keyItem.isDown ? 0.95 : 1.0

            Behavior on scale {
                NumberAnimation { duration: 55; easing.type: Easing.OutQuad }
            }

            // Soft multi-layer outer LED illumination halo
            Rectangle {
                anchors.fill: parent
                anchors.margins: -7
                radius: 10
                color: keyItem.rgbColor
                opacity: keyItem.ledOn ? 0.28 : 0.0
                visible: opacity > 0.01

                Behavior on opacity {
                    NumberAnimation { duration: 95; easing.type: Easing.OutQuad }
                }
            }
            Rectangle {
                anchors.fill: parent
                anchors.margins: -3.2
                radius: 7
                color: keyItem.rgbColor
                opacity: keyItem.ledOn ? 0.50 : 0.0
                visible: opacity > 0.01

                Behavior on opacity {
                    NumberAnimation { duration: 95; easing.type: Easing.OutQuad }
                }
            }

            // Dark recessed key well + selection border
            Rectangle {
                anchors.fill: parent
                radius: 4.5
                color: "#0A0908"
                border.width: keyItem.selected ? 2 : 1
                border.color: keyItem.selected ? "#4A84F0" : "#252422"
            }

            // Tactile rubber keycap face (dim powered-on tint when idle, vivid LED glow when lit)
            Rectangle {
                anchors.fill: parent
                anchors.margins: 1.5
                radius: 3.5
                border.width: keyItem.ledOn ? 1.2 : 0.9
                border.color: keyItem.ledOn
                    ? Qt.lighter(keyItem.rgbColor, 1.55)
                    : (keyItem.shiftStyle
                        ? "#9E7E59"
                        : root.mixColor("#9A9790", keyItem.rgbColor, keyItem.idleTintStrength * 0.9))

                gradient: Gradient {
                    GradientStop {
                        position: 0.0
                        color: keyItem.ledOn
                            ? Qt.lighter(keyItem.rgbColor, 1.32)
                            : (keyItem.shiftStyle
                                ? "#7C6042"
                                : root.mixColor("#86837C", keyItem.rgbColor, keyItem.idleTintStrength))
                    }
                    GradientStop {
                        position: 1.0
                        color: keyItem.ledOn
                            ? keyItem.rgbColor
                            : (keyItem.shiftStyle
                                ? "#614930"
                                : root.mixColor("#686560", keyItem.rgbColor, keyItem.idleTintStrength * 0.85))
                    }
                }

                // Bright luminous center sheen when LED is actively ON
                Rectangle {
                    visible: keyItem.ledOn
                    anchors.fill: parent
                    anchors.margins: 1.5
                    radius: 2.5
                    color: "#FFFFFF"
                    opacity: 0.22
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
                    color: "#FFFFFF"
                    opacity: keyItem.ledOn ? 0.42 : (keyItem.shiftStyle ? 0.24 : 0.36)
                }

                // Pressed shade overlay
                Rectangle {
                    visible: keyItem.isDown
                    anchors.fill: parent
                    radius: parent.radius
                    color: "#000000"
                    opacity: 0.20
                }

                // Crisp dark bold primary label
                Text {
                    anchors.centerIn: parent
                    anchors.verticalCenterOffset: -3
                    width: parent.width - 8
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    text: keyItem.label
                    fontSizeMode: Text.HorizontalFit
                    minimumPixelSize: 8
                    font.pixelSize: 11
                    font.bold: true
                    color: "#141210"
                }

                // Subtle small hex MIDI note code in bottom-right corner
                Text {
                    visible: keyItem.hexCode.length > 0
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    anchors.rightMargin: 3
                    anchors.bottomMargin: 1.5
                    text: keyItem.hexCode
                    font.pixelSize: 7
                    font.bold: true
                    font.family: root.monoFont
                    color: "#1A1815"
                    opacity: keyItem.shiftStyle ? 0.65 : 0.54
                }
            }
        }

        // Subtle translucent secondary shift legend pill underneath
        Rectangle {
            visible: keyItem.secondaryLabel.length > 0
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            width: keyItem.width - 2
            height: 14
            radius: 2.5
            color: Qt.rgba(232 / 255, 229 / 255, 223 / 255, 0.18)
            border.width: 0.5
            border.color: Qt.rgba(232 / 255, 229 / 255, 223 / 255, 0.16)

            Text {
                anchors.fill: parent
                anchors.leftMargin: 2
                anchors.rightMargin: 2
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                text: keyItem.secondaryLabel
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 7
                font.pixelSize: 9
                font.weight: Font.Medium
                color: Qt.rgba(238 / 255, 236 / 255, 230 / 255, 0.72)
            }
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onPressed: function(mouse) {
                mouse.accepted = true
                keyItem._localPressed = true
                keyItem.pressStateChanged(true)
            }
            onReleased: function(mouse) {
                if (keyItem._localPressed) {
                    keyItem._localPressed = false
                    keyItem.pressStateChanged(false)
                }
            }
            onCanceled: {
                if (keyItem._localPressed) {
                    keyItem._localPressed = false
                    keyItem.pressStateChanged(false)
                }
            }
        }
    }

    // Authentic PreSonus pentagon/chevron Prev & Next arrow keycaps drawn with Canvas
    component FpArrowKey: Item {
        id: arrowItem
        width: 64
        height: 50

        property string label: ""
        property string secondaryLabel: ""
        property string hexCode: ""
        property bool pointingLeft: true
        property bool ledOn: false
        property color rgbColor: "#38BDF8"
        property bool pressed: false
        property bool selected: false

        signal pressStateChanged(bool isPressed)

        property bool _localPressed: false
        readonly property bool isDown: pressed || _localPressed

        onLedOnChanged: arrowCanvas.requestPaint()
        onRgbColorChanged: arrowCanvas.requestPaint()
        onSelectedChanged: arrowCanvas.requestPaint()
        onIsDownChanged: arrowCanvas.requestPaint()
        onPointingLeftChanged: arrowCanvas.requestPaint()

        Item {
            id: arrowCapWrap
            width: arrowItem.width
            height: 32
            anchors.top: parent.top
            anchors.horizontalCenter: parent.horizontalCenter
            scale: arrowItem.isDown ? 0.95 : 1.0

            Behavior on scale {
                NumberAnimation { duration: 55; easing.type: Easing.OutQuad }
            }

            Canvas {
                id: arrowCanvas
                x: -4
                y: -4
                width: parent.width + 8
                height: parent.height + 8

                function traceArrowPath(ctx, x, y, w, h, tip, r, left) {
                    ctx.beginPath()
                    if (left) {
                        ctx.moveTo(x, y + h / 2)
                        ctx.lineTo(x + tip, y)
                        ctx.lineTo(x + w - r, y)
                        ctx.quadraticCurveTo(x + w, y, x + w, y + r)
                        ctx.lineTo(x + w, y + h - r)
                        ctx.quadraticCurveTo(x + w, y + h, x + w - r, y + h)
                        ctx.lineTo(x + tip, y + h)
                        ctx.closePath()
                    } else {
                        ctx.moveTo(x + w, y + h / 2)
                        ctx.lineTo(x + w - tip, y)
                        ctx.lineTo(x + r, y)
                        ctx.quadraticCurveTo(x, y, x, y + r)
                        ctx.lineTo(x, y + h - r)
                        ctx.quadraticCurveTo(x, y + h, x + r, y + h)
                        ctx.lineTo(x + w - tip, y + h)
                        ctx.closePath()
                    }
                }

                onPaint: {
                    if (width <= 0 || height <= 0) return
                    var ctx = getContext("2d")
                    if (!ctx) return
                    ctx.clearRect(0, 0, width, height)

                    var pad = 4
                    var cw = width - pad * 2
                    var ch = height - pad * 2
                    var left = arrowItem.pointingLeft

                    // Soft outer LED halo
                    if (arrowItem.ledOn) {
                        traceArrowPath(ctx, pad - 3, pad - 3, cw + 6, ch + 6, 15.5, 5, left)
                        ctx.fillStyle = root.rgbaStr(arrowItem.rgbColor, 0.45)
                        ctx.fill()
                    }

                    // Recessed dark key housing bezel
                    traceArrowPath(ctx, pad, pad, cw, ch, 14, 4, left)
                    ctx.fillStyle = "#0A0908"
                    ctx.fill()

                    // Inner rubber keycap face (dim powered-on tint when idle, vivid LED glow when lit)
                    var inset = 1.6
                    traceArrowPath(ctx, pad + inset, pad + inset, cw - inset * 2, ch - inset * 2, 13, 3, left)
                    var grad = ctx.createLinearGradient(0, pad + inset, 0, pad + ch - inset)
                    if (arrowItem.ledOn) {
                        grad.addColorStop(0.0, String(Qt.lighter(arrowItem.rgbColor, 1.35)))
                        grad.addColorStop(1.0, String(arrowItem.rgbColor))
                    } else {
                        grad.addColorStop(0.0, root.mixColorCss("#86837C", arrowItem.rgbColor, 0.20))
                        grad.addColorStop(1.0, root.mixColorCss("#686560", arrowItem.rgbColor, 0.16))
                    }
                    ctx.fillStyle = grad
                    ctx.fill()

                    // Specular border on cap face
                    ctx.lineWidth = arrowItem.ledOn ? 1.2 : 0.85
                    ctx.strokeStyle = arrowItem.ledOn
                        ? String(Qt.lighter(arrowItem.rgbColor, 1.55))
                        : root.mixColorCss("#9A9790", arrowItem.rgbColor, 0.22)
                    ctx.stroke()

                    // Pressed shade
                    if (arrowItem.isDown) {
                        traceArrowPath(ctx, pad + inset, pad + inset, cw - inset * 2, ch - inset * 2, 13, 3, left)
                        ctx.fillStyle = "rgba(0,0,0,0.20)"
                        ctx.fill()
                    }

                    // Selection or bezel stroke
                    traceArrowPath(ctx, pad, pad, cw, ch, 14, 4, left)
                    ctx.lineWidth = arrowItem.selected ? 2.0 : 1.0
                    ctx.strokeStyle = arrowItem.selected ? "#4A84F0" : "#262523"
                    ctx.stroke()
                }
            }

            Text {
                anchors.centerIn: parent
                anchors.horizontalCenterOffset: arrowItem.pointingLeft ? 4 : -4
                anchors.verticalCenterOffset: -3
                text: arrowItem.label
                font.pixelSize: 11
                font.bold: true
                color: "#141210"
            }

            Text {
                visible: arrowItem.hexCode.length > 0
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.rightMargin: arrowItem.pointingLeft ? 4 : 13
                anchors.bottomMargin: 2
                text: arrowItem.hexCode
                font.pixelSize: 7
                font.bold: true
                font.family: root.monoFont
                color: "#1A1815"
                opacity: 0.54
            }
        }

        // Subtle translucent secondary legend pill (Undo / Redo)
        Rectangle {
            visible: arrowItem.secondaryLabel.length > 0
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.horizontalCenterOffset: arrowItem.pointingLeft ? 4 : -4
            anchors.bottom: parent.bottom
            width: 46
            height: 14
            radius: 2.5
            color: Qt.rgba(232 / 255, 229 / 255, 223 / 255, 0.18)
            border.width: 0.5
            border.color: Qt.rgba(232 / 255, 229 / 255, 223 / 255, 0.16)

            Text {
                anchors.fill: parent
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                text: arrowItem.secondaryLabel
                font.pixelSize: 9
                font.weight: Font.Medium
                color: Qt.rgba(238 / 255, 236 / 255, 230 / 255, 0.72)
            }
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onPressed: function(mouse) {
                mouse.accepted = true
                arrowItem._localPressed = true
                arrowItem.pressStateChanged(true)
            }
            onReleased: function(mouse) {
                if (arrowItem._localPressed) {
                    arrowItem._localPressed = false
                    arrowItem.pressStateChanged(false)
                }
            }
            onCanceled: {
                if (arrowItem._localPressed) {
                    arrowItem._localPressed = false
                    arrowItem.pressStateChanged(false)
                }
            }
        }
    }

    // Authentic PreSonus smooth anodized blue push rotary encoder (NO outer LED ring)
    component FpBlueEncoder: Item {
        id: encItem
        width: 78
        height: 78

        property real value: 0.5
        property bool pushed: false
        property bool selected: false
        property string hexCode: "20"

        signal deltaMoved(real delta)
        signal pushStateChanged(bool down)
        signal interacted()

        property bool _localPushed: false
        readonly property bool isPushed: pushed || _localPushed
        readonly property real clampedValue: Math.max(0.0, Math.min(1.0, isFinite(value) ? value : 0.5))

        onIsPushedChanged: domeCanvas.requestPaint()
        onSelectedChanged: domeCanvas.requestPaint()

        // Deep circular recessed shadow well
        Rectangle {
            anchors.fill: parent
            radius: width / 2
            color: "#090807"
            border.width: encItem.selected ? 2 : 1
            border.color: encItem.selected ? "#4A84F0" : "#2D2C29"
        }

        // Smooth anodized blue dome cap
        Item {
            id: knobBody
            anchors.centerIn: parent
            width: parent.width - 7
            height: parent.height - 7
            scale: encItem.isPushed ? 0.93 : 1.0

            Behavior on scale {
                NumberAnimation { duration: 55; easing.type: Easing.OutQuad }
            }

            Canvas {
                id: domeCanvas
                anchors.fill: parent
                onPaint: {
                    if (width <= 0 || height <= 0) return
                    var ctx = getContext("2d")
                    if (!ctx) return
                    ctx.clearRect(0, 0, width, height)

                    var cx = width / 2
                    var cy = height / 2
                    var r = Math.min(cx, cy) - 1

                    // Smooth radial anodized blue dome (#2B7CF6 -> #0D3B82)
                    var grad = ctx.createRadialGradient(
                        cx - r * 0.28, cy - r * 0.34, r * 0.06,
                        cx, cy, r * 1.08
                    )
                    grad.addColorStop(0.00, "#55A6FF")
                    grad.addColorStop(0.28, "#2B7CF6")
                    grad.addColorStop(0.68, "#1657BD")
                    grad.addColorStop(1.00, "#0D3B82")

                    ctx.beginPath()
                    ctx.arc(cx, cy, r, 0, Math.PI * 2)
                    ctx.fillStyle = grad
                    ctx.fill()

                    // Crisp anodized rim highlight
                    ctx.lineWidth = 1.1
                    ctx.strokeStyle = encItem.isPushed ? "rgba(170,220,255,0.85)" : "rgba(130,196,255,0.52)"
                    ctx.stroke()

                    // Subtle inner machined face ring
                    ctx.beginPath()
                    ctx.arc(cx, cy, r * 0.80, 0, Math.PI * 2)
                    ctx.lineWidth = 0.8
                    ctx.strokeStyle = "rgba(255,255,255,0.16)"
                    ctx.stroke()
                }
            }

            // Crisp white top indicator line rotating smoothly with value
            Item {
                anchors.fill: parent
                rotation: -135.0 + encItem.clampedValue * 270.0

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 6
                    width: 2.6
                    height: 10
                    radius: 1.3
                    color: "#FFFFFF"
                    opacity: 0.92
                }
            }

            // Subtle center hex address (20)
            Text {
                anchors.centerIn: parent
                text: encItem.hexCode
                font.pixelSize: 10
                font.bold: true
                font.family: root.monoFont
                color: "#FFFFFF"
                opacity: 0.82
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
                encItem.interacted()
                if (shiftPush) {
                    encItem._localPushed = true
                    encItem.pushStateChanged(true)
                }
            }

            onPositionChanged: function(mouse) {
                if (!pressed) return
                var totalDy = startY - mouse.y
                var stepDy = lastY - mouse.y
                if (!dragged && Math.abs(totalDy) >= 3) {
                    dragged = true
                    if (encItem._localPushed) {
                        encItem._localPushed = false
                        encItem.pushStateChanged(false)
                    }
                }
                if (dragged && Math.abs(stepDy) >= 1) {
                    encItem.deltaMoved(stepDy / 80.0)
                    lastY = mouse.y
                }
            }

            onReleased: function(mouse) {
                if (shiftPush) {
                    if (encItem._localPushed) {
                        encItem._localPushed = false
                        encItem.pushStateChanged(false)
                    }
                } else if (!dragged) {
                    encItem.pushStateChanged(true)
                    encItem.pushStateChanged(false)
                }
                shiftPush = false
                dragged = false
            }

            onCanceled: {
                if (encItem._localPushed) {
                    encItem._localPushed = false
                    encItem.pushStateChanged(false)
                }
                shiftPush = false
                dragged = false
            }

            onDoubleClicked: function(mouse) {
                mouse.accepted = true
                encItem.interacted()
                encItem.pushStateChanged(true)
                encItem.pushStateChanged(false)
            }

            onWheel: function(wheel) {
                wheel.accepted = true
                encItem.interacted()
                var steps = wheel.angleDelta.y !== 0 ? wheel.angleDelta.y : wheel.angleDelta.x
                if (steps !== 0) {
                    encItem.deltaMoved(steps > 0 ? 0.05 : -0.05)
                }
            }
        }
    }

    // Authentic PreSonus circular rubber transport button with vector silkscreen icon & hex code
    component FpTransportCircle: Item {
        id: circItem
        width: 52
        height: 52

        property string iconType: "playpause" // loop, rew, fwd, stop, playpause, rec
        property string hexCode: ""
        property real idleTintStrength: 0.22
        property bool ledOn: false
        property color rgbColor: "#34D399"
        property bool pressed: false
        property bool selected: false

        signal pressStateChanged(bool isPressed)

        property bool _localPressed: false
        readonly property bool isDown: pressed || _localPressed

        onLedOnChanged: iconCanvas.requestPaint()
        onRgbColorChanged: iconCanvas.requestPaint()
        onIconTypeChanged: iconCanvas.requestPaint()

        Item {
            anchors.fill: parent
            scale: circItem.isDown ? 0.94 : 1.0

            Behavior on scale {
                NumberAnimation { duration: 55; easing.type: Easing.OutQuad }
            }

            // Soft multi-layer outer LED halo
            Rectangle {
                anchors.fill: parent
                anchors.margins: -7.5
                radius: width / 2
                color: circItem.rgbColor
                opacity: circItem.ledOn ? 0.28 : 0.0
                visible: opacity > 0.01

                Behavior on opacity {
                    NumberAnimation { duration: 95; easing.type: Easing.OutQuad }
                }
            }
            Rectangle {
                anchors.fill: parent
                anchors.margins: -3.5
                radius: width / 2
                color: circItem.rgbColor
                opacity: circItem.ledOn ? 0.50 : 0.0
                visible: opacity > 0.01

                Behavior on opacity {
                    NumberAnimation { duration: 95; easing.type: Easing.OutQuad }
                }
            }

            // Dark circular recessed bezel
            Rectangle {
                anchors.fill: parent
                radius: width / 2
                color: "#090807"
                border.width: circItem.selected ? 2 : 1
                border.color: circItem.selected ? "#4A84F0" : "#282725"
            }

            // Warm satin circular rubber cap with dim powered-on tint when idle, vivid LED glow when lit
            Rectangle {
                id: circFace
                anchors.fill: parent
                anchors.margins: 2.5
                radius: width / 2
                border.width: circItem.ledOn ? 1.2 : 0.9
                border.color: circItem.ledOn
                    ? Qt.lighter(circItem.rgbColor, 1.55)
                    : root.mixColor("#9A9790", circItem.rgbColor, circItem.idleTintStrength * 0.9)

                gradient: Gradient {
                    GradientStop {
                        position: 0.0
                        color: circItem.ledOn
                            ? Qt.lighter(circItem.rgbColor, 1.32)
                            : root.mixColor("#86837C", circItem.rgbColor, circItem.idleTintStrength)
                    }
                    GradientStop {
                        position: 1.0
                        color: circItem.ledOn
                            ? circItem.rgbColor
                            : root.mixColor("#686560", circItem.rgbColor, circItem.idleTintStrength * 0.85)
                    }
                }

                // Bright luminous center sheen when LED is actively ON
                Rectangle {
                    visible: circItem.ledOn
                    anchors.fill: parent
                    anchors.margins: 2
                    radius: width / 2
                    color: "#FFFFFF"
                    opacity: 0.20
                }

                // Pressed overlay
                Rectangle {
                    visible: circItem.isDown
                    anchors.fill: parent
                    radius: width / 2
                    color: "#000000"
                    opacity: 0.20
                }

                // Crisp vector transport icon
                Canvas {
                    id: iconCanvas
                    anchors.fill: parent
                    onPaint: {
                        if (width <= 0 || height <= 0) return
                        var ctx = getContext("2d")
                        if (!ctx) return
                        ctx.clearRect(0, 0, width, height)

                        var cx = width / 2
                        var cy = height / 2 - (width > 60 ? 2.5 : 2.0)
                        var isLarge = width > 60
                        var kind = circItem.iconType
                        var fg = (kind === "rec")
                            ? (circItem.ledOn ? "#FFF5F5" : "#9E141C")
                            : "#151412"

                        ctx.fillStyle = fg
                        ctx.strokeStyle = fg
                        ctx.lineJoin = "round"
                        ctx.lineCap = "round"

                        if (kind === "stop") {
                            var s = 12.5
                            ctx.fillRect(cx - s / 2, cy - s / 2, s, s)
                        } else if (kind === "rec") {
                            ctx.beginPath()
                            ctx.arc(cx, cy, 7.5, 0, Math.PI * 2)
                            ctx.fill()
                        } else if (kind === "rew") {
                            var rw = 7.5
                            var rh = 11.5
                            // Left triangle
                            ctx.beginPath()
                            ctx.moveTo(cx - rw - 0.5, cy)
                            ctx.lineTo(cx - 0.5, cy - rh / 2)
                            ctx.lineTo(cx - 0.5, cy + rh / 2)
                            ctx.closePath()
                            ctx.fill()
                            // Right triangle
                            ctx.beginPath()
                            ctx.moveTo(cx + 0.5, cy)
                            ctx.lineTo(cx + rw + 0.5, cy - rh / 2)
                            ctx.lineTo(cx + rw + 0.5, cy + rh / 2)
                            ctx.closePath()
                            ctx.fill()
                        } else if (kind === "fwd") {
                            var fw = 7.5
                            var fh = 11.5
                            // Left triangle
                            ctx.beginPath()
                            ctx.moveTo(cx - fw - 0.5, cy - fh / 2)
                            ctx.lineTo(cx - 0.5, cy)
                            ctx.lineTo(cx - fw - 0.5, cy + fh / 2)
                            ctx.closePath()
                            ctx.fill()
                            // Right triangle
                            ctx.beginPath()
                            ctx.moveTo(cx + 0.5, cy - fh / 2)
                            ctx.lineTo(cx + fw + 0.5, cy)
                            ctx.lineTo(cx + 0.5, cy + fh / 2)
                            ctx.closePath()
                            ctx.fill()
                        } else if (kind === "playpause") {
                            var ph = isLarge ? 19.0 : 13.0
                            var pw = isLarge ? 14.0 : 9.5
                            var barW = isLarge ? 3.8 : 2.6
                            var gap = isLarge ? 3.2 : 2.2
                            var totalW = pw + gap + barW * 2 + gap
                            var leftX = cx - totalW / 2 + 1.0

                            // Play triangle
                            ctx.beginPath()
                            ctx.moveTo(leftX, cy - ph / 2)
                            ctx.lineTo(leftX + pw, cy)
                            ctx.lineTo(leftX, cy + ph / 2)
                            ctx.closePath()
                            ctx.fill()

                            // Pause bars (II)
                            var b1x = leftX + pw + gap
                            ctx.fillRect(b1x, cy - ph / 2 + 0.5, barW, ph - 1.0)
                            ctx.fillRect(b1x + barW + gap, cy - ph / 2 + 0.5, barW, ph - 1.0)
                        } else if (kind === "loop") {
                            // Classic rounded cycle arrows (⇄)
                            var lw = 15.5
                            var lh = 9.5
                            var lr = 3.2
                            ctx.lineWidth = 1.9

                            // Top path going right
                            ctx.beginPath()
                            ctx.moveTo(cx - lw / 2, cy - 0.5)
                            ctx.lineTo(cx - lw / 2, cy - lh / 2 + lr)
                            ctx.quadraticCurveTo(cx - lw / 2, cy - lh / 2, cx - lw / 2 + lr, cy - lh / 2)
                            ctx.lineTo(cx + lw / 2 - 2.5, cy - lh / 2)
                            ctx.stroke()

                            // Top right arrowhead
                            ctx.beginPath()
                            ctx.moveTo(cx + lw / 2 + 1.2, cy - lh / 2)
                            ctx.lineTo(cx + lw / 2 - 3.6, cy - lh / 2 - 3.2)
                            ctx.lineTo(cx + lw / 2 - 3.6, cy - lh / 2 + 3.2)
                            ctx.closePath()
                            ctx.fill()

                            // Bottom path going left
                            ctx.beginPath()
                            ctx.moveTo(cx + lw / 2, cy + 0.5)
                            ctx.lineTo(cx + lw / 2, cy + lh / 2 - lr)
                            ctx.quadraticCurveTo(cx + lw / 2, cy + lh / 2, cx + lw / 2 - lr, cy + lh / 2)
                            ctx.lineTo(cx - lw / 2 + 2.5, cy + lh / 2)
                            ctx.stroke()

                            // Bottom left arrowhead
                            ctx.beginPath()
                            ctx.moveTo(cx - lw / 2 - 1.2, cy + lh / 2)
                            ctx.lineTo(cx - lw / 2 + 3.6, cy + lh / 2 - 3.2)
                            ctx.lineTo(cx - lw / 2 + 3.6, cy + lh / 2 + 3.2)
                            ctx.closePath()
                            ctx.fill()
                        }
                    }
                }

                // Subtle bottom hex note code (56, 5B, 5C, 5D, 5E, 5F)
                Text {
                    visible: circItem.hexCode.length > 0
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: circFace.width > 60 ? 6 : 3.5
                    text: circItem.hexCode
                    font.pixelSize: 7
                    font.bold: true
                    font.family: root.monoFont
                    color: "#1A1815"
                    opacity: 0.55
                }
            }
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onPressed: function(mouse) {
                mouse.accepted = true
                circItem._localPressed = true
                circItem.pressStateChanged(true)
            }
            onReleased: function(mouse) {
                if (circItem._localPressed) {
                    circItem._localPressed = false
                    circItem.pressStateChanged(false)
                }
            }
            onCanceled: {
                if (circItem._localPressed) {
                    circItem._localPressed = false
                    circItem.pressStateChanged(false)
                }
            }
        }
    }

    // Authentic PreSonus 100mm motorized fader plate with fine nonlinear dB ladder scale
    component FpMotorFader: Item {
        id: faderItem
        width: 84
        height: 496

        property real position: 0.5
        property real targetPosition: 0.5
        property bool touched: false
        property bool selected: false

        signal touchStateChanged(bool isTouched)
        signal valueDragged(real value01)
        signal interacted()

        property bool _dragging: false
        readonly property bool isTouched: touched || _dragging
        readonly property real clampedPos: Math.max(0.0, Math.min(1.0, isFinite(position) ? position : 0.0))
        readonly property real clampedTarget: Math.max(0.0, Math.min(1.0, isFinite(targetPosition) ? targetPosition : clampedPos))
        readonly property bool targetDiffers: Math.abs(clampedTarget - clampedPos) > 0.015

        readonly property real slotCenterX: width / 2 - 8
        readonly property real capWidth: 34
        readonly property real capHeight: 62
        readonly property real topMarkY: 66
        readonly property real bottomMarkY: height - 62
        readonly property real travel: Math.max(60, bottomMarkY - topMarkY)

        readonly property var dbMarks: [
            { label: "10", frac: 0.000, rightTick: true,  unity: false },
            { label: "5",  frac: 0.125, rightTick: true,  unity: false },
            { label: "U",  frac: 0.265, rightTick: true,  unity: true  },
            { label: "5",  frac: 0.415, rightTick: true,  unity: false },
            { label: "10", frac: 0.555, rightTick: true,  unity: false },
            { label: "20", frac: 0.695, rightTick: true,  unity: false },
            { label: "30", frac: 0.815, rightTick: true,  unity: false },
            { label: "40", frac: 0.895, rightTick: true,  unity: false },
            { label: "50", frac: 0.935, rightTick: false, unity: false },
            { label: "60", frac: 0.968, rightTick: false, unity: false },
            { label: "∞",  frac: 1.000, rightTick: false, unity: false }
        ]

        function yForNormalized(norm) {
            var c = Math.max(0.0, Math.min(1.0, norm))
            return topMarkY + travel * (1.0 - c)
        }

        function normalizedForY(mouseY) {
            if (travel <= 0) return 0.0
            var frac = 1.0 - ((mouseY - topMarkY) / travel)
            return Math.max(0.0, Math.min(1.0, frac))
        }

        // Subtle outer blue selection glow
        Rectangle {
            visible: faderItem.selected
            anchors.fill: parent
            anchors.margins: -3
            radius: 9
            color: "#4A84F0"
            opacity: 0.24
        }

        // Clean recessed warm gunmetal-gray plate (#504F4C -> #43423F, NO CH 1 header)
        Rectangle {
            anchors.fill: parent
            radius: 6
            border.width: faderItem.selected ? 2 : 1
            border.color: faderItem.selected ? "#4A84F0" : "#676662"

            gradient: Gradient {
                GradientStop { position: 0.00; color: "#504F4C" }
                GradientStop { position: 0.52; color: "#4A4946" }
                GradientStop { position: 1.00; color: "#43423F" }
            }
        }

        // Top & bottom recessed dark mounting screws aligned on slot axis
        FpScrew {
            x: faderItem.slotCenterX - width / 2
            y: 11
            width: 9.5
            height: 9.5
            rimColor: "#6B6A66"
            headColor: "#21201E"
        }
        FpScrew {
            x: faderItem.slotCenterX - width / 2
            y: faderItem.height - 20.5
            width: 9.5
            height: 9.5
            rimColor: "#6B6A66"
            headColor: "#21201E"
        }

        // Fine horizontal ladder dB tick scale (Canvas for crisp 0.7px minor & bold white U ticks)
        Canvas {
            id: scaleCanvas
            anchors.fill: parent
            onPaint: {
                if (width <= 0 || height <= 0) return
                var ctx = getContext("2d")
                if (!ctx) return
                ctx.clearRect(0, 0, width, height)

                var mid = faderItem.slotCenterX
                var topY = faderItem.topMarkY
                var tr = faderItem.travel
                var marks = faderItem.dbMarks

                for (var i = 0; i < marks.length; ++i) {
                    var m = marks[i]
                    var y = topY + tr * m.frac
                    if (m.unity) {
                        // Bold white Unity (U) bars
                        ctx.fillStyle = "#FFFFFF"
                        ctx.fillRect(mid - 20, y - 2.5, 13, 5.0)
                        ctx.fillRect(mid + 7, y - 2.5, 7, 5.0)
                    } else {
                        // Major ticks left & right
                        ctx.fillStyle = "#E2E1DD"
                        ctx.fillRect(mid - 18, y - 0.6, 11, 1.2)
                        if (m.rightTick) {
                            ctx.fillRect(mid + 7, y - 0.6, 7, 1.2)
                        }
                    }

                    // Fine minor horizontal ladder ticks between major marks
                    if (i + 1 < marks.length) {
                        var nextY = topY + tr * marks[i + 1].frac
                        var gap = nextY - y
                        var substeps = gap > 26 ? 5 : (gap > 14 ? 3 : 2)
                        for (var s = 1; s < substeps; ++s) {
                            var my = y + gap * (s / substeps)
                            ctx.fillStyle = "#C7C6C2"
                            ctx.fillRect(mid - 15, my - 0.35, 8, 0.7)
                            if (m.rightTick) {
                                ctx.fillStyle = "#B8B7B3"
                                ctx.fillRect(mid + 7, my - 0.35, 4.5, 0.7)
                            }
                        }
                    }
                }
            }
        }

        // Crisp "dB" scale header above 10
        Text {
            x: faderItem.slotCenterX + 20
            y: faderItem.topMarkY - 22
            text: "dB"
            font.pixelSize: 9
            font.bold: true
            color: "#F0EFEA"
        }

        // Crisp right-side dB labels (10, 5, U, 5, 10, 20, 30, 40, 50, 60, ∞)
        Repeater {
            model: faderItem.dbMarks
            delegate: Text {
                required property var modelData
                x: faderItem.slotCenterX + 20
                y: faderItem.topMarkY + faderItem.travel * modelData.frac - height / 2
                text: modelData.label
                font.pixelSize: modelData.unity ? 9 : 8
                font.bold: modelData.unity
                font.weight: modelData.unity ? Font.Bold : Font.DemiBold
                color: modelData.unity ? "#FFFFFF" : "#ECEBE7"
            }
        }

        // Recessed mechanical fader travel slot
        Rectangle {
            x: faderItem.slotCenterX - width / 2
            y: faderItem.topMarkY - 26
            width: 7
            height: faderItem.travel + 52
            radius: 3.5
            color: "#0A0908"
            border.width: 0.9
            border.color: "#2E2D2A"
        }

        // Glowing target-position marker (visible when targetPosition differs from actual position)
        Item {
            id: targetMarker
            objectName: "faderTargetMarker"
            visible: faderItem.targetDiffers
            x: faderItem.slotCenterX - width / 2
            y: faderItem.yForNormalized(faderItem.clampedTarget) - height / 2
            width: faderItem.capWidth
            height: 8

            Rectangle {
                anchors.fill: parent
                radius: 4
                color: "#2DD4BF"
                opacity: 0.34
            }

            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.right: parent.right
                height: 2.2
                radius: 1.1
                color: "#2DD4BF"
            }
        }

        // Sculpted machined silver concave fader cap with center groove + capacitive touch halo
        Item {
            id: faderCap
            x: faderItem.slotCenterX - width / 2
            y: faderItem.yForNormalized(faderItem.clampedPos) - height / 2
            width: faderItem.capWidth
            height: faderItem.capHeight

            // Capacitive touch amber halo
            Rectangle {
                visible: faderItem.isTouched
                anchors.fill: parent
                anchors.margins: -4.5
                radius: 7
                color: "#F59E0B"
                opacity: 0.42
            }

            // Cap drop shadow
            Rectangle {
                x: 1.5
                y: 4
                width: parent.width
                height: parent.height
                radius: 3.5
                color: "#000000"
                opacity: 0.62
            }

            // Machined silver concave aluminum body
            Rectangle {
                anchors.fill: parent
                radius: 3.5
                border.width: faderItem.isTouched ? 2.2 : 1.1
                border.color: faderItem.isTouched ? "#FBBF24" : "#2D2C29"

                gradient: Gradient {
                    GradientStop { position: 0.00; color: "#E0DFDB" }
                    GradientStop { position: 0.15; color: "#9C9B97" }
                    GradientStop { position: 0.37; color: "#F6F5F1" }
                    GradientStop { position: 0.50; color: "#686763" }
                    GradientStop { position: 0.63; color: "#EEEDE9" }
                    GradientStop { position: 0.85; color: "#8C8B87" }
                    GradientStop { position: 1.00; color: "#CECDC9" }
                }

                // Tactile center groove
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.leftMargin: 2
                    anchors.rightMargin: 2
                    height: 2.0
                    color: faderItem.isTouched ? "#F59E0B" : "#141312"
                }
            }
        }

        // Capacitive TOUCH safety badge (hidden unless touched, keeping plate top clean)
        Rectangle {
            id: touchBadge
            objectName: "faderTouchBadge"
            visible: faderItem.isTouched
            anchors.horizontalCenter: parent.horizontalCenter
            y: 6
            width: 56
            height: 17
            radius: 3.5
            color: "#3B2608"
            border.width: 1.2
            border.color: "#F59E0B"

            Text {
                anchors.centerIn: parent
                text: "TOUCH"
                font.pixelSize: 10
                font.bold: true
                color: "#FCD34D"
            }
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.SizeVerCursor

            onPressed: function(mouse) {
                mouse.accepted = true
                faderItem._dragging = true
                faderItem.interacted()
                faderItem.touchStateChanged(true)
                faderItem.valueDragged(faderItem.normalizedForY(mouse.y))
            }

            onPositionChanged: function(mouse) {
                if (pressed) {
                    faderItem.valueDragged(faderItem.normalizedForY(mouse.y))
                }
            }

            onReleased: {
                if (faderItem._dragging) {
                    faderItem._dragging = false
                    faderItem.touchStateChanged(false)
                }
            }

            onCanceled: {
                if (faderItem._dragging) {
                    faderItem._dragging = false
                    faderItem.touchStateChanged(false)
                }
            }

            onWheel: function(wheel) {
                wheel.accepted = true
                faderItem.interacted()
                var step = wheel.angleDelta.y > 0 ? 0.03 : -0.03
                var nextVal = Math.max(0.0, Math.min(1.0, faderItem.clampedPos + step))
                faderItem.valueDragged(nextVal)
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

        // Warm matte-black sculpted PreSonus FaderPort v2 aluminum chassis
        Rectangle {
            id: chassis
            anchors.fill: parent
            radius: 18
            border.width: 2
            border.color: "#34322F"

            gradient: Gradient {
                GradientStop { position: 0.00; color: "#141312" }
                GradientStop { position: 0.08; color: "#121110" }
                GradientStop { position: 0.90; color: "#0F0E0D" }
                GradientStop { position: 1.00; color: "#0E0D0C" }
            }

            // Inner sculpted bezel hairline
            Rectangle {
                anchors.fill: parent
                anchors.margins: 2
                radius: 16
                color: "transparent"
                border.width: 1
                border.color: "#22211F"
            }

            // 6 dark recessed Torx/hex perimeter chassis screws
            Repeater {
                model: [
                    { sx: 20, sy: 24 }, { sx: 420, sy: 24 },
                    { sx: 20, sy: 316 }, { sx: 420, sy: 316 },
                    { sx: 20, sy: 616 }, { sx: 420, sy: 616 }
                ]
                delegate: FpScrew {
                    required property var modelData
                    x: modelData.sx - width / 2
                    y: modelData.sy - height / 2
                }
            }

            // Authentic PreSonus Top Silkscreen
            Item {
                id: topSilkscreen
                x: 34
                y: 20
                width: 374
                height: 54

                Text {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    text: "PreSonus"
                    font.pixelSize: 21
                    font.bold: true
                    font.italic: true
                    color: "#F3F2EE"
                }

                Column {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 1.5

                    Text {
                        anchors.right: parent.right
                        text: "FADERPORT"
                        font.pixelSize: 18
                        font.bold: true
                        font.letterSpacing: 1.8
                        color: "#F3F2EE"
                    }
                    Text {
                        anchors.right: parent.right
                        text: "Production Controller"
                        font.pixelSize: 11
                        font.weight: Font.Medium
                        color: "#A8A7A3"
                    }
                }
            }

            // Left Metallic Gunmetal-Gray Fader Plate + 100mm Motorized Fader
            FpMotorFader {
                id: mainFader
                objectName: "faderPortFader"
                x: 32
                y: 92
                width: 84
                height: 496
                position: root.faderPosition
                targetPosition: root.faderTarget
                touched: root.faderTouched
                selected: root.faderSelected
                onInteracted: root.emitSelect("fader.0", "Motor Fader", root.faderPosition, "14-bit Motorized Fader")
                onTouchStateChanged: function(isTouched) {
                    if (root.controller && typeof root.controller.setFaderTouch === "function") {
                        root.controller.setFaderTouch(0, isTouched)
                    }
                }
                onValueDragged: function(value01) {
                    if (root.controller && typeof root.controller.setFader === "function") {
                        root.controller.setFader(0, value01)
                    }
                }
            }

            // Row 1: Channel buttons (Solo / Mute / Arm / SHIFT)
            Row {
                x: 138
                y: 92
                spacing: 8

                FpKeycap {
                    objectName: "faderPortSoloButton"
                    label: root.buttonLabelFor("button.8", "Solo", ["solo"])
                    secondaryLabel: "Solo Clear"
                    hexCode: "08"
                    rgbColor: root.buttonColor("button.8", "#FBBF24", ["solo"])
                    ledOn: root.buttonLedOn("button.8", ["solo"])
                    pressed: root.buttonPressed("button.8", ["solo"])
                    selected: root.selectedControlId === root.buttonIdFor("button.8", ["solo"])
                    onPressStateChanged: function(down) { root.emitButton("button.8", "Solo", ["solo"], down) }
                }
                FpKeycap {
                    objectName: "faderPortMuteButton"
                    label: root.buttonLabelFor("button.16", "Mute", ["mute"])
                    secondaryLabel: "Mute Clear"
                    hexCode: "10"
                    rgbColor: root.buttonColor("button.16", "#EF4444", ["mute"])
                    ledOn: root.buttonLedOn("button.16", ["mute"])
                    pressed: root.buttonPressed("button.16", ["mute"])
                    selected: root.selectedControlId === root.buttonIdFor("button.16", ["mute"])
                    onPressStateChanged: function(down) { root.emitButton("button.16", "Mute", ["mute"], down) }
                }
                FpKeycap {
                    objectName: "faderPortArmButton"
                    label: root.buttonLabelFor("button.0", "Arm", ["arm"])
                    secondaryLabel: "Arm All"
                    hexCode: "00"
                    rgbColor: root.buttonColor("button.0", "#EF4444", ["arm"])
                    ledOn: root.buttonLedOn("button.0", ["arm"])
                    pressed: root.buttonPressed("button.0", ["arm"])
                    selected: root.selectedControlId === root.buttonIdFor("button.0", ["arm"])
                    onPressStateChanged: function(down) { root.emitButton("button.0", "Arm", ["arm"], down) }
                }
                FpKeycap {
                    objectName: "faderPortShiftButton"
                    label: root.buttonLabelFor("button.70", "SHIFT", ["shift"])
                    hexCode: "46"
                    shiftStyle: true
                    rgbColor: root.buttonColor("button.70", "#F59E0B", ["shift"])
                    ledOn: root.buttonLedOn("button.70", ["shift"])
                    pressed: root.buttonPressed("button.70", ["shift"])
                    selected: root.selectedControlId === root.buttonIdFor("button.70", ["shift"])
                    onPressStateChanged: function(down) { root.emitButton("button.70", "SHIFT", ["shift"], down) }
                }
            }

            // Row 2: Automation RGB buttons (Bypass / Touch / Write / Read)
            Row {
                x: 138
                y: 150
                spacing: 8

                FpKeycap {
                    objectName: "faderPortBypassButton"
                    label: root.buttonLabelFor("button.3", "Bypass", ["bypass"])
                    secondaryLabel: "Bypass All"
                    hexCode: "03"
                    rgbColor: root.buttonColor("button.3", "#38BDF8", ["bypass"])
                    ledOn: root.buttonLedOn("button.3", ["bypass"])
                    pressed: root.buttonPressed("button.3", ["bypass"])
                    selected: root.selectedControlId === root.buttonIdFor("button.3", ["bypass"])
                    onPressStateChanged: function(down) { root.emitButton("button.3", "Bypass", ["bypass"], down) }
                }
                FpKeycap {
                    objectName: "faderPortTouchButton"
                    label: root.buttonLabelFor("button.77", "Touch", ["touch"])
                    secondaryLabel: "Latch"
                    hexCode: "4D"
                    rgbColor: root.buttonColor("button.77", "#F59E0B", ["touch"])
                    ledOn: root.buttonLedOn("button.77", ["touch"])
                    pressed: root.buttonPressed("button.77", ["touch"])
                    selected: root.selectedControlId === root.buttonIdFor("button.77", ["touch"])
                    onPressStateChanged: function(down) { root.emitButton("button.77", "Touch", ["touch"], down) }
                }
                FpKeycap {
                    objectName: "faderPortWriteButton"
                    label: root.buttonLabelFor("button.75", "Write", ["write"])
                    secondaryLabel: "Trim"
                    hexCode: "4B"
                    rgbColor: root.buttonColor("button.75", "#EF4444", ["write"])
                    ledOn: root.buttonLedOn("button.75", ["write"])
                    pressed: root.buttonPressed("button.75", ["write"])
                    selected: root.selectedControlId === root.buttonIdFor("button.75", ["write"])
                    onPressStateChanged: function(down) { root.emitButton("button.75", "Write", ["write"], down) }
                }
                FpKeycap {
                    objectName: "faderPortReadButton"
                    label: root.buttonLabelFor("button.74", "Read", ["read"])
                    secondaryLabel: "Off"
                    hexCode: "4A"
                    rgbColor: root.buttonColor("button.74", "#34D399", ["read"])
                    ledOn: root.buttonLedOn("button.74", ["read"])
                    pressed: root.buttonPressed("button.74", ["read"])
                    selected: root.selectedControlId === root.buttonIdFor("button.74", ["read"])
                    onPressStateChanged: function(down) { root.emitButton("button.74", "Read", ["read"], down) }
                }
            }

            // Middle Two-Tone Session Navigator Block (dark upper chamber #1E1D1B + warm medium-gray lower chamber #5B5956)
            Item {
                id: sessionNavBox
                x: 130
                y: 210
                width: 280
                height: 218

                Canvas {
                    anchors.fill: parent
                    onPaint: {
                        if (width <= 0 || height <= 0) return
                        var ctx = getContext("2d")
                        if (!ctx) return
                        ctx.clearRect(0, 0, width, height)

                        var w = width
                        var h = height
                        var r = 7
                        var splitY = 88
                        var cx = w / 2

                        function roundedRectPath(px, py, pw, ph, rad) {
                            ctx.beginPath()
                            ctx.moveTo(px + rad, py)
                            ctx.lineTo(px + pw - rad, py)
                            ctx.quadraticCurveTo(px + pw, py, px + pw, py + rad)
                            ctx.lineTo(px + pw, py + ph - rad)
                            ctx.quadraticCurveTo(px + pw, py + ph, px + pw - rad, py + ph)
                            ctx.lineTo(px + rad, py + ph)
                            ctx.quadraticCurveTo(px, py + ph, px, py + ph - rad)
                            ctx.lineTo(px, py + rad)
                            ctx.quadraticCurveTo(px, py, px + rad, py)
                            ctx.closePath()
                        }

                        // Dark upper chamber (#1E1D1B)
                        roundedRectPath(0.6, 0.6, w - 1.2, h - 1.2, r)
                        ctx.fillStyle = "#1E1D1B"
                        ctx.fill()

                        // Warm medium-gray lower chamber (#5B5956) with subtle concave scoop under the blue knob
                        ctx.beginPath()
                        ctx.moveTo(0.6, splitY)
                        ctx.lineTo(cx - 42, splitY)
                        ctx.quadraticCurveTo(cx, splitY + 18, cx + 42, splitY)
                        ctx.lineTo(w - 0.6, splitY)
                        ctx.lineTo(w - 0.6, h - r - 0.6)
                        ctx.quadraticCurveTo(w - 0.6, h - 0.6, w - r - 0.6, h - 0.6)
                        ctx.lineTo(r + 0.6, h - 0.6)
                        ctx.quadraticCurveTo(0.6, h - 0.6, 0.6, h - r - 0.6)
                        ctx.closePath()
                        ctx.fillStyle = "#5B5956"
                        ctx.fill()

                        // Outer metallic hairline border
                        roundedRectPath(0.6, 0.6, w - 1.2, h - 1.2, r)
                        ctx.lineWidth = 1.2
                        ctx.strokeStyle = "rgba(255,255,255,0.22)"
                        ctx.stroke()
                    }
                }

                // Upper Chamber: Left-pointing Prev chevron | Smooth Anodized Blue Encoder | Right-pointing Next chevron
                FpArrowKey {
                    objectName: "faderPortPrevButton"
                    x: 20
                    y: 22
                    pointingLeft: true
                    label: root.buttonLabelFor("button.46", "Prev", ["prev"])
                    secondaryLabel: "Undo"
                    hexCode: "2E"
                    rgbColor: root.buttonColor("button.46", "#38BDF8", ["prev"])
                    ledOn: root.buttonLedOn("button.46", ["prev"])
                    pressed: root.buttonPressed("button.46", ["prev"])
                    selected: root.selectedControlId === root.buttonIdFor("button.46", ["prev"])
                    onPressStateChanged: function(down) { root.emitButton("button.46", "Prev", ["prev"], down) }
                }

                FpBlueEncoder {
                    id: navEncoder
                    objectName: "faderPortEncoder"
                    x: (parent.width - width) / 2
                    y: 10
                    width: 78
                    height: 78
                    value: root.encoderValue
                    hexCode: "20"
                    pushed: root.buttonPressed("button.32", ["push", "encoderpush", "encoder"])
                    selected: root.selectedControlId === "encoder.0" || root.selectedControlId === "encoder"
                    onInteracted: root.emitSelect("encoder.0", "Session Navigator Encoder", root.encoderValue, "Push Detented Encoder")
                    onDeltaMoved: function(delta) {
                        if (root.controller && typeof root.controller.nudgeEncoder === "function") {
                            root.controller.nudgeEncoder(0, delta)
                        }
                    }
                    onPushStateChanged: function(down) {
                        if (root.controller && typeof root.controller.pushEncoder === "function") {
                            root.controller.pushEncoder(0, down)
                        }
                    }
                }

                FpArrowKey {
                    objectName: "faderPortNextButton"
                    x: parent.width - width - 20
                    y: 22
                    pointingLeft: false
                    label: root.buttonLabelFor("button.47", "Next", ["next"])
                    secondaryLabel: "Redo"
                    hexCode: "2F"
                    rgbColor: root.buttonColor("button.47", "#38BDF8", ["next"])
                    ledOn: root.buttonLedOn("button.47", ["next"])
                    pressed: root.buttonPressed("button.47", ["next"])
                    selected: root.selectedControlId === root.buttonIdFor("button.47", ["next"])
                    onPressStateChanged: function(down) { root.emitButton("button.47", "Next", ["next"], down) }
                }

                // Lower Warm-Gray Chamber Row 1: Link / Pan / Channel / Scroll
                Row {
                    x: 8
                    y: 104
                    spacing: 8

                    FpKeycap {
                        objectName: "faderPortLinkButton"
                        label: root.buttonLabelFor("button.5", "Link", ["link"])
                        secondaryLabel: "Lock"
                        hexCode: "05"
                        rgbColor: root.buttonColor("button.5", "#38BDF8", ["link"])
                        ledOn: root.buttonLedOn("button.5", ["link"])
                        pressed: root.buttonPressed("button.5", ["link"])
                        selected: root.selectedControlId === root.buttonIdFor("button.5", ["link"])
                        onPressStateChanged: function(down) { root.emitButton("button.5", "Link", ["link"], down) }
                    }
                    FpKeycap {
                        objectName: "faderPortPanButton"
                        label: root.buttonLabelFor("button.42", "Pan", ["pan"])
                        secondaryLabel: "Flip"
                        hexCode: "2A"
                        rgbColor: root.buttonColor("button.42", "#F59E0B", ["pan"])
                        ledOn: root.buttonLedOn("button.42", ["pan"])
                        pressed: root.buttonPressed("button.42", ["pan"])
                        selected: root.selectedControlId === root.buttonIdFor("button.42", ["pan"])
                        onPressStateChanged: function(down) { root.emitButton("button.42", "Pan", ["pan"], down) }
                    }
                    FpKeycap {
                        objectName: "faderPortChannelButton"
                        label: root.buttonLabelFor("button.54", "Channel", ["channel"])
                        secondaryLabel: "Lock"
                        hexCode: "36"
                        rgbColor: root.buttonColor("button.54", "#34D399", ["channel"])
                        ledOn: root.buttonLedOn("button.54", ["channel"])
                        pressed: root.buttonPressed("button.54", ["channel"])
                        selected: root.selectedControlId === root.buttonIdFor("button.54", ["channel"])
                        onPressStateChanged: function(down) { root.emitButton("button.54", "Channel", ["channel"], down) }
                    }
                    FpKeycap {
                        objectName: "faderPortScrollButton"
                        label: root.buttonLabelFor("button.56", "Scroll", ["scroll"])
                        secondaryLabel: "Zoom"
                        hexCode: "38"
                        rgbColor: root.buttonColor("button.56", "#A78BFA", ["scroll"])
                        ledOn: root.buttonLedOn("button.56", ["scroll"])
                        pressed: root.buttonPressed("button.56", ["scroll"])
                        selected: root.selectedControlId === root.buttonIdFor("button.56", ["scroll"])
                        onPressStateChanged: function(down) { root.emitButton("button.56", "Scroll", ["scroll"], down) }
                    }
                }

                // Lower Warm-Gray Chamber Row 2: Master / Click / Section / Marker
                Row {
                    x: 8
                    y: 160
                    spacing: 8

                    FpKeycap {
                        objectName: "faderPortMasterButton"
                        label: root.buttonLabelFor("button.58", "Master", ["master"])
                        secondaryLabel: "F1"
                        hexCode: "3A"
                        rgbColor: root.buttonColor("button.58", "#FBBF24", ["master"])
                        ledOn: root.buttonLedOn("button.58", ["master"])
                        pressed: root.buttonPressed("button.58", ["master"])
                        selected: root.selectedControlId === root.buttonIdFor("button.58", ["master"])
                        onPressStateChanged: function(down) { root.emitButton("button.58", "Master", ["master"], down) }
                    }
                    FpKeycap {
                        objectName: "faderPortClickButton"
                        label: root.buttonLabelFor("button.59", "Click", ["click"])
                        secondaryLabel: "F2"
                        hexCode: "3B"
                        rgbColor: root.buttonColor("button.59", "#34D399", ["click"])
                        ledOn: root.buttonLedOn("button.59", ["click"])
                        pressed: root.buttonPressed("button.59", ["click"])
                        selected: root.selectedControlId === root.buttonIdFor("button.59", ["click"])
                        onPressStateChanged: function(down) { root.emitButton("button.59", "Click", ["click"], down) }
                    }
                    FpKeycap {
                        objectName: "faderPortSectionButton"
                        label: root.buttonLabelFor("button.60", "Section", ["section"])
                        secondaryLabel: "F3"
                        hexCode: "3C"
                        rgbColor: root.buttonColor("button.60", "#38BDF8", ["section"])
                        ledOn: root.buttonLedOn("button.60", ["section"])
                        pressed: root.buttonPressed("button.60", ["section"])
                        selected: root.selectedControlId === root.buttonIdFor("button.60", ["section"])
                        onPressStateChanged: function(down) { root.emitButton("button.60", "Section", ["section"], down) }
                    }
                    FpKeycap {
                        objectName: "faderPortMarkerButton"
                        label: root.buttonLabelFor("button.61", "Marker", ["marker"])
                        secondaryLabel: "F4"
                        hexCode: "3D"
                        rgbColor: root.buttonColor("button.61", "#38BDF8", ["marker"])
                        ledOn: root.buttonLedOn("button.61", ["marker"])
                        pressed: root.buttonPressed("button.61", ["marker"])
                        selected: root.selectedControlId === root.buttonIdFor("button.61", ["marker"])
                        onPressStateChanged: function(down) { root.emitButton("button.61", "Marker", ["marker"], down) }
                    }
                }
            }

            // Bottom Circular Transport Cluster
            Item {
                id: transportCluster
                x: 130
                y: 440
                width: 280
                height: 176

                // Upper Transport Row: Loop (56) / Rew (5B) / FastFwd (5C)
                FpTransportCircle {
                    objectName: "faderPortLoopButton"
                    x: 42; y: 6; width: 52; height: 52
                    iconType: "loop"
                    hexCode: "56"
                    rgbColor: root.buttonColor("button.86", "#38BDF8", ["loop"])
                    ledOn: root.buttonLedOn("button.86", ["loop"])
                    pressed: root.buttonPressed("button.86", ["loop"])
                    selected: root.selectedControlId === root.buttonIdFor("button.86", ["loop"])
                    onPressStateChanged: function(down) { root.emitButton("button.86", "Loop", ["loop"], down) }
                }

                FpTransportCircle {
                    objectName: "faderPortRewButton"
                    x: 114; y: 6; width: 52; height: 52
                    iconType: "rew"
                    hexCode: "5B"
                    rgbColor: root.buttonColor("button.91", "#34D399", ["rew", "rewind"])
                    ledOn: root.buttonLedOn("button.91", ["rew", "rewind"])
                    pressed: root.buttonPressed("button.91", ["rew", "rewind"])
                    selected: root.selectedControlId === root.buttonIdFor("button.91", ["rew", "rewind"])
                    onPressStateChanged: function(down) { root.emitButton("button.91", "Rew", ["rew", "rewind"], down) }
                }

                FpTransportCircle {
                    objectName: "faderPortFwdButton"
                    x: 186; y: 6; width: 52; height: 52
                    iconType: "fwd"
                    hexCode: "5C"
                    rgbColor: root.buttonColor("button.92", "#34D399", ["fwd", "fastforward", "fastfwd"])
                    ledOn: root.buttonLedOn("button.92", ["fwd", "fastforward", "fastfwd"])
                    pressed: root.buttonPressed("button.92", ["fwd", "fastforward", "fastfwd"])
                    selected: root.selectedControlId === root.buttonIdFor("button.92", ["fwd", "fastforward", "fastfwd"])
                    onPressStateChanged: function(down) { root.emitButton("button.92", "Fwd", ["fwd", "fastforward", "fastfwd"], down) }
                }

                // Crisp └─ RTZ ─┘ silkscreen bracket underneath Rew & FastFwd
                Item {
                    x: 140
                    y: 61
                    width: 72
                    height: 15

                    Rectangle { x: 0; y: 0; width: 1.3; height: 8.5; color: "#AEADA9" }
                    Rectangle { x: 0; y: 7.2; width: 19; height: 1.3; color: "#AEADA9" }
                    Text {
                        anchors.centerIn: parent
                        text: "RTZ"
                        font.pixelSize: 10
                        font.bold: true
                        color: "#D0CFCA"
                    }
                    Rectangle { x: 53; y: 7.2; width: 19; height: 1.3; color: "#AEADA9" }
                    Rectangle { x: 70.7; y: 0; width: 1.3; height: 8.5; color: "#AEADA9" }
                }

                // Lower Transport Row: Stop (5D) / Large Play/Pause (5E) / Record (5F)
                FpTransportCircle {
                    objectName: "faderPortStopButton"
                    x: 16; y: 80; width: 52; height: 52
                    iconType: "stop"
                    hexCode: "5D"
                    rgbColor: root.buttonColor("button.93", "#FBBF24", ["stop"])
                    ledOn: root.buttonLedOn("button.93", ["stop"])
                    pressed: root.buttonPressed("button.93", ["stop"])
                    selected: root.selectedControlId === root.buttonIdFor("button.93", ["stop"])
                    onPressStateChanged: function(down) { root.emitButton("button.93", "Stop", ["stop"], down) }
                }

                FpTransportCircle {
                    objectName: "faderPortPlayButton"
                    x: 103; y: 92; width: 74; height: 74
                    iconType: "playpause"
                    hexCode: "5E"
                    rgbColor: root.buttonColor("button.94", "#34D399", ["play"])
                    ledOn: root.buttonLedOn("button.94", ["play"])
                    pressed: root.buttonPressed("button.94", ["play"])
                    selected: root.selectedControlId === root.buttonIdFor("button.94", ["play"])
                    onPressStateChanged: function(down) { root.emitButton("button.94", "Play", ["play"], down) }
                }

                FpTransportCircle {
                    objectName: "faderPortRecButton"
                    x: 212; y: 80; width: 52; height: 52
                    iconType: "rec"
                    hexCode: "5F"
                    rgbColor: root.buttonColor("button.95", "#EF4444", ["rec", "record"])
                    ledOn: root.buttonLedOn("button.95", ["rec", "record"])
                    pressed: root.buttonPressed("button.95", ["rec", "record"])
                    selected: root.selectedControlId === root.buttonIdFor("button.95", ["rec", "record"])
                    onPressStateChanged: function(down) { root.emitButton("button.95", "Rec", ["rec", "record"], down) }
                }
            }
        }
    }
}
