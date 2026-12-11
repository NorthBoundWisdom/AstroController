import QtQuick

Item {
    id: root

    property var controller: null

    readonly property real naturalWidth: 500
    readonly property real naturalHeight: 650
    implicitWidth: naturalWidth
    implicitHeight: naturalHeight

    readonly property real panelScale: (width > 0 && height > 0)
        ? Math.max(0.42, Math.min(1.25, Math.min(width / naturalWidth, height / naturalHeight)))
        : 1.0

    readonly property var xtState: (controller && controller.xTouchOneState) ? controller.xTouchOneState : null
    readonly property real faderPosition: (xtState && xtState.faderPosition !== undefined) ? Number(xtState.faderPosition) : 0.5
    readonly property real faderTarget: (xtState && xtState.faderTarget !== undefined) ? Number(xtState.faderTarget) : faderPosition
    readonly property bool faderTouched: Boolean(xtState && xtState.faderTouched)
    readonly property int encoderRing: (xtState && xtState.encoderRing !== undefined) ? Math.max(0, Math.min(11, Math.round(Number(xtState.encoderRing)))) : 6
    readonly property real jogAngle: (xtState && xtState.jogAngle !== undefined) ? Number(xtState.jogAngle) : 0.0
    readonly property string sevenSegText: (xtState && xtState.sevenSegText !== undefined) ? String(xtState.sevenSegText) : "010000000000"
    readonly property string lcdTopLine: (xtState && xtState.lcdTopLine !== undefined) ? String(xtState.lcdTopLine) : "CH 01  "
    readonly property string lcdBottomLine: (xtState && xtState.lcdBottomLine !== undefined) ? String(xtState.lcdBottomLine) : "MCU RDY"
    readonly property color lcdColor: {
        if (!xtState || !xtState.lcdColorHex || String(xtState.lcdColorHex).length < 4) {
            return "#2573B8"
        }
        var hex = String(xtState.lcdColorHex).toUpperCase()
        if (hex === "#E2E8F0") {
            return "#2573B8"
        }
        return hex
    }
    readonly property int meterLevel: (xtState && xtState.meterLevel !== undefined) ? Math.max(0, Math.min(8, Math.round(Number(xtState.meterLevel)))) : 0
    readonly property var buttonList: (xtState && xtState.buttons) ? xtState.buttons : []
    readonly property string selectedControlId: (controller && controller.selectedControlId) ? String(controller.selectedControlId) : ""
    readonly property bool faderSelected: selectedControlId === "fader.0" || selectedControlId === "fader"
    readonly property bool anySoloLit: buttonLedOn("button.8", ["solo"]) || buttonLedOn("button.90", ["global solo", "gsolo", "g.solo"])

    readonly property bool lcdUseLightText: (lcdColor.r * 0.299 + lcdColor.g * 0.587 + lcdColor.b * 0.114) < 0.56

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

    function emitButton(defaultId, fallbackLabel, aliases, isPressed) {
        var resolvedId = buttonIdFor(defaultId, aliases)
        if (controller) {
            if (typeof controller.selectControl === "function") {
                controller.selectControl(resolvedId, buttonLabelFor(defaultId, fallbackLabel, aliases), isPressed ? 1.0 : 0.0, "X-Touch One MC Button")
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

    // Authentic Behringer X-Touch One translucent silicone rubber pad with silkscreen label printed BELOW
    component SiliconePad: Item {
        id: padRoot

        property string label: ""
        property bool showLabel: true
        property color ledColor: "#FFB02E"
        property bool ledOn: false
        property bool pressed: false
        property bool selected: false
        property real padWidth: 30
        property real padHeight: 24
        property real topLeftRad: 5
        property real topRightRad: 5
        property real bottomLeftRad: 5
        property real bottomRightRad: 5

        signal pressStateChanged(bool down)

        property bool _localPressed: false
        readonly property bool isDown: pressed || _localPressed

        width: 46
        height: showLabel ? 44 : (padHeight + 6)

        // Recessed dark housing well
        Rectangle {
            id: padWell
            anchors.horizontalCenter: parent.horizontalCenter
            y: 1
            width: padRoot.padWidth + 6
            height: padRoot.padHeight + 6
            topLeftRadius: padRoot.topLeftRad + 1.5
            topRightRadius: padRoot.topRightRad + 1.5
            bottomLeftRadius: padRoot.bottomLeftRad + 1.5
            bottomRightRadius: padRoot.bottomRightRad + 1.5
            color: "#0A0908"
            border.width: padRoot.selected ? 1.5 : 1
            border.color: padRoot.selected ? "#4A90FF" : "#272522"

            // Soft backlit glow spilling onto recessed well when lit
            Rectangle {
                visible: padRoot.ledOn
                anchors.fill: parent
                anchors.margins: -2.5
                topLeftRadius: parent.topLeftRadius + 2
                topRightRadius: parent.topRightRadius + 2
                bottomLeftRadius: parent.bottomLeftRadius + 2
                bottomRightRadius: parent.bottomRightRadius + 2
                color: padRoot.ledColor
                opacity: 0.34
            }

            // Translucent frosted silicone rubber cap
            Item {
                id: capVisual
                anchors.centerIn: parent
                width: padRoot.padWidth
                height: padRoot.padHeight
                scale: padRoot.isDown ? 0.93 : 1.0

                Behavior on scale {
                    NumberAnimation { duration: 45; easing.type: Easing.OutQuad }
                }

                // Unlit frosted milky gray-white silicone body
                Rectangle {
                    anchors.fill: parent
                    topLeftRadius: padRoot.topLeftRad
                    topRightRadius: padRoot.topRightRad
                    bottomLeftRadius: padRoot.bottomLeftRad
                    bottomRightRadius: padRoot.bottomRightRad
                    border.width: 0.8
                    border.color: padRoot.ledOn ? Qt.lighter(padRoot.ledColor, 1.35) : "#D0CFCB"
                    color: padRoot.ledOn ? padRoot.ledColor : "#B4B3AE"

                    gradient: padRoot.ledOn ? null : unlitSiliconeGrad

                    Gradient {
                        id: unlitSiliconeGrad
                        GradientStop { position: 0.00; color: "#CFCED0" }
                        GradientStop { position: 0.45; color: "#B2B1AC" }
                        GradientStop { position: 1.00; color: "#8E8D88" }
                    }
                }

                // Internal backlit hot-spot glow when LED is active
                Rectangle {
                    visible: padRoot.ledOn
                    anchors.fill: parent
                    anchors.margins: 2.5
                    topLeftRadius: Math.max(2, padRoot.topLeftRad - 2)
                    topRightRadius: Math.max(2, padRoot.topRightRad - 2)
                    bottomLeftRadius: Math.max(2, padRoot.bottomLeftRad - 2)
                    bottomRightRadius: Math.max(2, padRoot.bottomRightRad - 2)
                    gradient: Gradient {
                        GradientStop { position: 0.00; color: "#EEFFFFFF" }
                        GradientStop { position: 0.55; color: "#99FFFFFF" }
                        GradientStop { position: 1.00; color: "#22FFFFFF" }
                    }
                }

                // Subtle soft rubber pillow dome top sheen (unlit)
                Rectangle {
                    visible: !padRoot.ledOn
                    anchors.top: parent.top
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.topMargin: 1.5
                    anchors.leftMargin: 3
                    anchors.rightMargin: 3
                    height: Math.max(4, parent.height * 0.34)
                    radius: 3
                    color: "#FFFFFF"
                    opacity: 0.24
                }

                // Tactile press shadow overlay
                Rectangle {
                    visible: padRoot.isDown
                    anchors.fill: parent
                    topLeftRadius: padRoot.topLeftRad
                    topRightRadius: padRoot.topRightRad
                    bottomLeftRadius: padRoot.bottomLeftRad
                    bottomRightRadius: padRoot.bottomRightRad
                    color: "#000000"
                    opacity: 0.22
                }
            }
        }

        // Crisp uppercase silkscreen label printed BELOW the pad on the matte-black faceplate
        Text {
            visible: padRoot.showLabel && padRoot.label.length > 0
            anchors.top: padWell.bottom
            anchors.topMargin: 3
            anchors.left: parent.left
            anchors.right: parent.right
            horizontalAlignment: Text.AlignHCenter
            text: padRoot.label
            font.pixelSize: 8
            font.bold: true
            font.letterSpacing: 0.3
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 6
            color: padRoot.selected ? "#60A5FA" : "#CECDC9"
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onPressed: function(mouse) {
                mouse.accepted = true
                padRoot._localPressed = true
                padRoot.pressStateChanged(true)
            }
            onReleased: {
                if (padRoot._localPressed) {
                    padRoot._localPressed = false
                    padRoot.pressStateChanged(false)
                }
            }
            onCanceled: {
                if (padRoot._localPressed) {
                    padRoot._localPressed = false
                    padRoot.pressStateChanged(false)
                }
            }
        }
    }

    // Authentic wide dark-charcoal hard-plastic transport key (<<, >>, STOP, PLAY, REC)
    component TransportPlasticKey: Item {
        id: keyRoot

        property string symbol: ""
        property color ledColor: "#F6F5F1"
        property color unlitSymbolColor: "#757470"
        property bool ledOn: false
        property bool pressed: false
        property bool selected: false

        signal pressStateChanged(bool down)

        property bool _localPressed: false
        readonly property bool isDown: pressed || _localPressed

        width: 60
        height: 40

        // Deep recessed well
        Rectangle {
            anchors.fill: parent
            radius: 6.5
            color: "#090807"
            border.width: keyRoot.selected ? 1.5 : 1
            border.color: keyRoot.selected ? "#4A90FF" : "#282623"

            // Sculpted matte dark-charcoal hard-plastic keycap
            Rectangle {
                anchors.fill: parent
                anchors.margins: 3
                radius: 4.5
                scale: keyRoot.isDown ? 0.96 : 1.0
                border.width: 0.9
                border.color: keyRoot.ledOn ? Qt.rgba(keyRoot.ledColor.r, keyRoot.ledColor.g, keyRoot.ledColor.b, 0.55) : "#383633"

                Behavior on scale {
                    NumberAnimation { duration: 45; easing.type: Easing.OutQuad }
                }

                gradient: Gradient {
                    GradientStop { position: 0.00; color: keyRoot.isDown ? "#1C1B19" : "#292826" }
                    GradientStop { position: 0.52; color: keyRoot.isDown ? "#161513" : "#1F1E1C" }
                    GradientStop { position: 1.00; color: keyRoot.isDown ? "#12110F" : "#171614" }
                }

                // Top specular plastic bevel line
                Rectangle {
                    anchors.top: parent.top
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.topMargin: 1
                    anchors.leftMargin: 4
                    anchors.rightMargin: 4
                    height: 1
                    color: "#FFFFFF"
                    opacity: 0.09
                }

                // Tiny glowing status LED strip above icon
                Rectangle {
                    anchors.top: parent.top
                    anchors.topMargin: 4
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 14
                    height: 2.6
                    radius: 1.3
                    color: keyRoot.ledOn ? keyRoot.ledColor : "#12110F"
                    border.width: keyRoot.ledOn ? 0 : 0.5
                    border.color: "#2E2C29"

                    Rectangle {
                        visible: keyRoot.ledOn
                        anchors.fill: parent
                        anchors.margins: -2
                        radius: 3
                        color: keyRoot.ledColor
                        opacity: 0.42
                    }
                }

                // Subtle icon halo when active
                Rectangle {
                    visible: keyRoot.ledOn
                    anchors.centerIn: parent
                    anchors.verticalCenterOffset: 3
                    width: 24
                    height: 16
                    radius: 8
                    color: keyRoot.ledColor
                    opacity: 0.22
                }

                // Embossed/illuminated transport symbol
                Text {
                    anchors.centerIn: parent
                    anchors.verticalCenterOffset: 3
                    text: keyRoot.symbol
                    font.pixelSize: 13
                    font.bold: true
                    color: keyRoot.ledOn ? keyRoot.ledColor : keyRoot.unlitSymbolColor
                }
            }
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onPressed: function(mouse) {
                mouse.accepted = true
                keyRoot._localPressed = true
                keyRoot.pressStateChanged(true)
            }
            onReleased: {
                if (keyRoot._localPressed) {
                    keyRoot._localPressed = false
                    keyRoot.pressStateChanged(false)
                }
            }
            onCanceled: {
                if (keyRoot._localPressed) {
                    keyRoot._localPressed = false
                    keyRoot.pressStateChanged(false)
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

        // Metallic Brushed-Silver Tapered Cheek Rails + Matte-Black Angled Chassis + Silkscreen Graphics
        Canvas {
            id: chassisArtwork
            anchors.fill: parent
            antialiasing: true

            onPaint: {
                var ctx = getContext("2d")
                ctx.clearRect(0, 0, width, height)

                // 1. Left & Right Brushed-Silver Tapered Cheek Rails
                function drawCheekRail(isRight) {
                    ctx.save()
                    var xOuterTop = isRight ? 498 : 2
                    var xOuterBot = isRight ? 500 : 0
                    var xInnerTop = isRight ? 487 : 13
                    var xInnerBot = isRight ? 485 : 15

                    ctx.beginPath()
                    if (!isRight) {
                        ctx.moveTo(xOuterTop + 4, 5)
                        ctx.lineTo(xInnerTop, 5)
                        ctx.lineTo(xInnerBot, 645)
                        ctx.lineTo(xOuterBot + 7, 645)
                        ctx.quadraticCurveTo(xOuterBot, 645, xOuterBot, 636)
                        ctx.lineTo(xOuterTop, 13)
                        ctx.quadraticCurveTo(xOuterTop, 5, xOuterTop + 4, 5)
                    } else {
                        ctx.moveTo(xInnerTop, 5)
                        ctx.lineTo(xOuterTop - 4, 5)
                        ctx.quadraticCurveTo(xOuterTop, 5, xOuterTop, 13)
                        ctx.lineTo(xOuterBot, 636)
                        ctx.quadraticCurveTo(xOuterBot, 645, xOuterBot - 7, 645)
                        ctx.lineTo(xInnerBot, 645)
                        ctx.lineTo(xInnerTop, 5)
                    }
                    ctx.closePath()

                    var metalGrad = ctx.createLinearGradient(0, 5, 0, 645)
                    metalGrad.addColorStop(0.00, "#A9A8A4")
                    metalGrad.addColorStop(0.06, "#CECDC9")
                    metalGrad.addColorStop(0.28, "#8F8E8A")
                    metalGrad.addColorStop(0.58, "#B4B3AF")
                    metalGrad.addColorStop(0.86, "#7A7975")
                    metalGrad.addColorStop(1.00, "#5B5A56")
                    ctx.fillStyle = metalGrad
                    ctx.fill()

                    // Machined edge specular highlight
                    ctx.strokeStyle = isRight ? "rgba(255,255,255,0.28)" : "rgba(255,255,255,0.34)"
                    ctx.lineWidth = 1.0
                    ctx.stroke()

                    // Subtle vertical brushed sheen stripe
                    var stripeX = isRight ? 492 : 6
                    ctx.fillStyle = "rgba(255,255,255,0.22)"
                    ctx.fillRect(stripeX, 14, 2, 622)
                    ctx.restore()
                }
                drawCheekRail(false)
                drawCheekRail(true)

                // 2. Matte-Black Angled Faceplate Body (tucked seamlessly between silver cheek rails)
                function roundedFaceplatePath(x, y, w, h, rt, rb) {
                    ctx.beginPath()
                    ctx.moveTo(x + rt, y)
                    ctx.lineTo(x + w - rt, y)
                    ctx.quadraticCurveTo(x + w, y, x + w, y + rt)
                    ctx.lineTo(x + w, y + h - rb)
                    ctx.quadraticCurveTo(x + w, y + h, x + w - rb, y + h)
                    ctx.lineTo(x + rb, y + h)
                    ctx.quadraticCurveTo(x, y + h, x, y + h - rb)
                    ctx.lineTo(x, y + rt)
                    ctx.quadraticCurveTo(x, y, x + rt, y)
                    ctx.closePath()
                }

                roundedFaceplatePath(11, 2, 478, 646, 11, 24)
                var bodyGrad = ctx.createLinearGradient(0, 2, 0, 648)
                bodyGrad.addColorStop(0.00, "#2C2A28")
                bodyGrad.addColorStop(0.025, "#383633")
                bodyGrad.addColorStop(0.06, "#1C1B19")
                bodyGrad.addColorStop(0.55, "#181715")
                bodyGrad.addColorStop(0.94, "#131210")
                bodyGrad.addColorStop(1.00, "#0C0B0A")
                ctx.fillStyle = bodyGrad
                ctx.fill()

                ctx.strokeStyle = "#42403C"
                ctx.lineWidth = 1.4
                ctx.stroke()

                // Subtle inner anodized chassis seam shadow against cheek rails
                ctx.strokeStyle = "rgba(0,0,0,0.65)"
                ctx.lineWidth = 1.2
                ctx.beginPath()
                ctx.moveTo(12, 12)
                ctx.lineTo(12, 636)
                ctx.moveTo(488, 12)
                ctx.lineTo(488, 636)
                ctx.stroke()

                // 3. Recessed Deck Wells (matching SwiftUI PanelFace.swift L-shaped fader bay & deck zones)
                function fillRoundedRect(x, y, w, h, r, fillCol, strokeCol) {
                    ctx.beginPath()
                    ctx.moveTo(x + r, y)
                    ctx.lineTo(x + w - r, y)
                    ctx.quadraticCurveTo(x + w, y, x + w, y + r)
                    ctx.lineTo(x + w, y + h - r)
                    ctx.quadraticCurveTo(x + w, y + h, x + w - r, y + h)
                    ctx.lineTo(x + r, y + h)
                    ctx.quadraticCurveTo(x, y + h, x, y + h - r)
                    ctx.lineTo(x, y + r)
                    ctx.quadraticCurveTo(x, y, x + r, y)
                    ctx.closePath()
                    if (fillCol) {
                        ctx.fillStyle = fillCol
                        ctx.fill()
                    }
                    if (strokeCol) {
                        ctx.strokeStyle = strokeCol
                        ctx.lineWidth = 1.0
                        ctx.stroke()
                    }
                }

                // Top-left V-Pot & Scribble Strip well
                fillRoundedRect(20, 38, 102, 154, 6, "#131210", "#262421")
                // Behringer logo nook
                fillRoundedRect(126, 128, 56, 64, 6, "#131210", "#22201D")
                // Row 1 well (BPM/TIME + MASTER + CHANNEL)
                fillRoundedRect(184, 128, 294, 64, 6, "#131210", "#24221F")
                // Row 2 well (FUNCTION)
                fillRoundedRect(184, 198, 294, 64, 6, "#131210", "#24221F")
                // Row 3 + Transport well
                fillRoundedRect(134, 268, 344, 118, 6, "#131210", "#24221F")

                // L-shaped Fader + X-TOUCH ONE logo header well
                ctx.beginPath()
                ctx.moveTo(26, 198)
                ctx.lineTo(174, 198)
                ctx.quadraticCurveTo(180, 198, 180, 204)
                ctx.lineTo(180, 252)
                ctx.quadraticCurveTo(180, 258, 174, 258)
                ctx.lineTo(133, 258)
                ctx.quadraticCurveTo(127, 258, 127, 264)
                ctx.lineTo(127, 626)
                ctx.quadraticCurveTo(127, 632, 121, 632)
                ctx.lineTo(26, 632)
                ctx.quadraticCurveTo(20, 632, 20, 626)
                ctx.lineTo(20, 204)
                ctx.quadraticCurveTo(20, 198, 26, 198)
                ctx.closePath()
                ctx.fillStyle = "#131210"
                ctx.fill()
                ctx.strokeStyle = "#262421"
                ctx.lineWidth = 1.0
                ctx.stroke()

                // 4. Perimeter & Deck Torx Screws (matching authentic hardware positions)
                var screws = [
                    [25, 24], [475, 24],
                    [25, 212], [65, 254],
                    [277, 195], [435, 195],
                    [144, 391], [372, 391],
                    [65, 624], [144, 624], [272, 624], [472, 624]
                ]
                for (var s = 0; s < screws.length; ++s) {
                    var sx = screws[s][0]
                    var sy = screws[s][1]
                    ctx.beginPath()
                    ctx.arc(sx, sy, 4.8, 0, Math.PI * 2)
                    ctx.fillStyle = "#1E1D1B"
                    ctx.fill()
                    ctx.strokeStyle = "#0B0A09"
                    ctx.lineWidth = 0.9
                    ctx.stroke()

                    // Subtle metallic rim highlight on top half of screw head
                    ctx.beginPath()
                    ctx.arc(sx, sy, 4.0, Math.PI * 1.1, Math.PI * 1.9)
                    ctx.strokeStyle = "rgba(255,255,255,0.16)"
                    ctx.lineWidth = 0.7
                    ctx.stroke()

                    // 6-point Torx / star recess
                    ctx.strokeStyle = "#090807"
                    ctx.lineWidth = 1.0
                    for (var arm = 0; arm < 3; ++arm) {
                        var ang = arm * Math.PI / 3.0
                        ctx.beginPath()
                        ctx.moveTo(sx - Math.cos(ang) * 2.4, sy - Math.sin(ang) * 2.4)
                        ctx.lineTo(sx + Math.cos(ang) * 2.4, sy + Math.sin(ang) * 2.4)
                        ctx.stroke()
                    }
                }

                // 5. Stylized Behringer Triangle Ear Emblem (in nook beside Scribble Strip LCD)
                ctx.save()
                ctx.translate(154, 152)
                ctx.beginPath()
                ctx.moveTo(-14, 11)
                ctx.lineTo(-2, -10)
                ctx.quadraticCurveTo(0, -13, 2, -10)
                ctx.lineTo(14, 11)
                ctx.quadraticCurveTo(16, 14, 12, 14)
                ctx.lineTo(-12, 14)
                ctx.quadraticCurveTo(-16, 14, -14, 11)
                ctx.closePath()
                ctx.strokeStyle = "rgba(204,203,199,0.78)"
                ctx.lineWidth = 1.2
                ctx.lineJoin = "round"
                ctx.stroke()

                // Stylized inner ear curve inside triangle
                ctx.beginPath()
                ctx.moveTo(-6, 10)
                ctx.lineTo(0, -2)
                ctx.quadraticCurveTo(9, 2, 1, 7)
                ctx.quadraticCurveTo(-2, 9, -6, 10)
                ctx.strokeStyle = "rgba(204,203,199,0.75)"
                ctx.lineWidth = 1.0
                ctx.stroke()
                ctx.restore()
            }
        }

        // Top Header Silkscreen: wide-spaced UNIVERSAL CONTROL SURFACE above 7-segment display
        Text {
            x: 134
            y: 16
            width: 344
            horizontalAlignment: Text.AlignHCenter
            text: "UNIVERSAL CONTROL SURFACE"
            font.pixelSize: 12
            font.bold: true
            font.letterSpacing: 2.3
            color: "#B9B8B4"
        }

        // Behringer wordmark directly underneath the triangle badge
        Text {
            x: 126
            y: 170
            width: 56
            horizontalAlignment: Text.AlignHCenter
            text: "behringer"
            font.pixelSize: 10
            font.bold: true
            font.letterSpacing: 0.2
            color: "#C2C1BD"
        }

        // Iconic Stylized X TOUCH ONE Silkscreen Logo spanning left fader header
        Item {
            x: 24
            y: 204
            width: 154
            height: 46

            Row {
                anchors.left: parent.left
                anchors.leftMargin: 4
                anchors.verticalCenter: parent.verticalCenter
                spacing: 4

                Text {
                    text: "X"
                    font.pixelSize: 34
                    font.bold: true
                    font.italic: true
                    font.family: Qt.platform.os === "osx" ? "Georgia" : "serif"
                    color: "#DCDCD8"
                    anchors.verticalCenter: parent.verticalCenter
                }

                Column {
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.verticalCenterOffset: 2
                    spacing: 1

                    Text {
                        text: "TOUCH ONE"
                        font.pixelSize: 13
                        font.bold: true
                        font.letterSpacing: 1.5
                        color: "#CDCCC8"
                    }

                    Rectangle {
                        width: 102
                        height: 1
                        color: "#575652"
                    }
                }
            }
        }

        // Top-Left: V-Pot Push Encoder with 13-segment Amber LED Ring
        RotaryEncoderKnob {
            id: vPotEncoder
            objectName: "xTouchOneEncoder"
            x: 33
            y: 44
            width: 76
            height: 76
            segmentCount: 13
            ringValue: root.encoderRing === 0 ? 0 : Math.min(12, Math.max(0, Math.round((root.encoderRing / 11.0) * 12)))
            value: root.encoderRing / 11.0
            ringMode: "fan"
            ledColor: "#FFA62B"
            pushable: true
            pushed: root.buttonPressed("button.32", ["encoder push", "encoderpush"])
            selected: root.selectedControlId === "encoder.0" || root.selectedControlId === "encoder"
            onInteracted: root.emitSelect("encoder.0", "V-Pot Encoder", root.encoderRing / 11.0, "13-LED Ring Push Encoder")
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

        // Top-Left Below V-Pot: 2-line Glowing Cyan-Blue / RGB Scribble Strip LCD
        Rectangle {
            id: scribbleLcdBezel
            x: 26
            y: 128
            width: 90
            height: 56
            radius: 5
            color: "#090807"
            border.width: root.selectedControlId === "lcd" ? 1.8 : 1.0
            border.color: root.selectedControlId === "lcd" ? "#4A90FF" : "#2D2B28"

            Rectangle {
                id: scribbleLcd
                objectName: "xTouchOneLcd"
                anchors.fill: parent
                anchors.margins: 3
                radius: 3
                color: root.lcdColor

                // Subtle backlit LCD glow vignette & glass sheen
                Rectangle {
                    anchors.fill: parent
                    radius: 3
                    gradient: Gradient {
                        GradientStop { position: 0.00; color: "#30000000" }
                        GradientStop { position: 0.25; color: "#00000000" }
                        GradientStop { position: 0.78; color: "#0DFFFFFF" }
                        GradientStop { position: 1.00; color: "#22FFFFFF" }
                    }
                }

                Column {
                    anchors.fill: parent
                    anchors.margins: 4
                    spacing: 2

                    Text {
                        width: parent.width
                        height: 19
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        text: root.lcdTopLine.substring(0, 7)
                        font.pixelSize: 13
                        font.bold: true
                        font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
                        color: root.lcdUseLightText ? "#F3FAFF" : "#11161C"
                    }

                    Rectangle {
                        width: parent.width
                        height: 1
                        color: root.lcdUseLightText ? "#38FFFFFF" : "#2E000000"
                    }

                    Text {
                        width: parent.width
                        height: 19
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        text: root.lcdBottomLine.substring(0, 7)
                        font.pixelSize: 13
                        font.bold: true
                        font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
                        color: root.lcdUseLightText ? "#E8F6FF" : "#151A20"
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.emitSelect("lcd", "Scribble Strip LCD", 0.0, root.lcdTopLine + " / " + root.lcdBottomLine)
                }
            }
        }

        // Top-Right: Wide Dark Recessed 12-Digit Amber 7-Segment Timecode & Assignment Display
        Rectangle {
            id: segmentHousing
            x: 132
            y: 38
            width: 346
            height: 84
            radius: 6
            color: "#0C0A08"
            border.width: root.selectedControlId === "segments" ? 1.8 : 1.1
            border.color: root.selectedControlId === "segments" ? "#4A90FF" : "#302E2B"

            // Subtle smoked-glass upper reflection
            Rectangle {
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.margins: 2
                height: 14
                radius: 4
                gradient: Gradient {
                    GradientStop { position: 0.0; color: "#14FFFFFF" }
                    GradientStop { position: 1.0; color: "#00FFFFFF" }
                }
            }

            // Top silkscreen row: SOLO indicator + HOURS / MINUTES / SECONDS / FRAMES
            Item {
                x: 6
                y: 4
                width: parent.width - 12
                height: 13

                // SOLO indicator dead-center in assignment/counter split gap
                Item {
                    x: 49
                    y: 0
                    width: 28
                    height: 13

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.top: parent.top
                        text: "SOLO"
                        font.pixelSize: 7
                        font.bold: true
                        color: root.anySoloLit ? "#FFA62B" : "#9E9D99"
                    }

                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.bottom: parent.bottom
                        width: 7
                        height: 2.2
                        radius: 1.1
                        color: root.anySoloLit ? "#EF4444" : "#2A2622"
                    }
                }

                // Aligned directly above the 3 + 2 + 2 + 3 counter digits
                Row {
                    x: 70
                    y: 1
                    spacing: 4
                    Text { width: 74; horizontalAlignment: Text.AlignHCenter; text: "HOURS";   font.pixelSize: 7; font.bold: true; color: "#A9A8A4" }
                    Text { width: 48; horizontalAlignment: Text.AlignHCenter; text: "MINUTES"; font.pixelSize: 7; font.bold: true; color: "#A9A8A4" }
                    Text { width: 48; horizontalAlignment: Text.AlignHCenter; text: "SECONDS"; font.pixelSize: 7; font.bold: true; color: "#A9A8A4" }
                    Text { width: 74; horizontalAlignment: Text.AlignHCenter; text: "FRAMES";  font.pixelSize: 7; font.bold: true; color: "#A9A8A4" }
                }
            }

            // 12-Digit Amber 7-Segment Display
            SevenSegmentDisplay {
                id: timecodeDisplay
                objectName: "xTouchOneSevenSeg"
                x: 6
                y: 18
                width: parent.width - 12
                height: 44
                digitCount: 12
                text: root.sevenSegText
                segmentColor: "#FFA62B"
                bezelColor: "#0C0906"
                glassColor: "#1A0F03"
                showAssignmentSplit: true
                selected: root.selectedControlId === "segments"

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.emitSelect("segments", "Timecode Display", 0.0, root.sevenSegText)
                }
            }

            // Crisp White/Light-Gray Pill Strips underneath: ASSIGNMENT | BARS | BEATS | SUB DIVISION | TICKS
            Item {
                x: 6
                y: 65
                width: parent.width - 12
                height: 13

                Rectangle {
                    x: 8
                    y: 0
                    width: 48
                    height: 13
                    radius: 2
                    color: "#D4D3CF"

                    Text {
                        anchors.centerIn: parent
                        width: parent.width - 4
                        horizontalAlignment: Text.AlignHCenter
                        text: "ASSIGNMENT"
                        font.pixelSize: 7
                        font.bold: true
                        fontSizeMode: Text.HorizontalFit
                        minimumPixelSize: 6
                        color: "#141311"
                    }
                }

                Row {
                    x: 70
                    y: 0
                    spacing: 4

                    Rectangle {
                        width: 74; height: 13; radius: 2; color: "#D4D3CF"
                        Text { anchors.centerIn: parent; text: "BARS"; font.pixelSize: 7; font.bold: true; color: "#141311" }
                    }
                    Rectangle {
                        width: 48; height: 13; radius: 2; color: "#D4D3CF"
                        Text { anchors.centerIn: parent; text: "BEATS"; font.pixelSize: 7; font.bold: true; color: "#141311" }
                    }
                    Rectangle {
                        width: 48; height: 13; radius: 2; color: "#D4D3CF"
                        Text {
                            anchors.centerIn: parent
                            width: parent.width - 3
                            horizontalAlignment: Text.AlignHCenter
                            text: "SUB DIVISION"
                            font.pixelSize: 7
                            font.bold: true
                            fontSizeMode: Text.HorizontalFit
                            minimumPixelSize: 5
                            color: "#141311"
                        }
                    }
                    Rectangle {
                        width: 74; height: 13; radius: 2; color: "#D4D3CF"
                        Text { anchors.centerIn: parent; text: "TICKS"; font.pixelSize: 7; font.bold: true; color: "#141311" }
                    }
                }
            }
        }

        // =========================================================================
        // ROW 1: BPM/TIME, MASTER, and [CHANNEL: SELECT, MUTE, SOLO, REC]
        // =========================================================================
        // Crisp hairline CHANNEL group border wrapping SELECT..REC
        Rectangle {
            x: 281
            y: 132
            width: 194
            height: 58
            radius: 5
            color: "transparent"
            border.width: 1
            border.color: "#7C7B77"
        }
        Rectangle {
            x: 348
            y: 127
            width: 60
            height: 10
            color: "#131210"
            Text {
                anchors.centerIn: parent
                text: "CHANNEL"
                font.pixelSize: 9
                font.bold: true
                font.letterSpacing: 0.7
                color: "#D0CFCB"
            }
        }

        Row {
            x: 187
            y: 141
            spacing: 2

            Repeater {
                model: [
                    { id: "button.53", name: "BPM",    label: "BPM/TIME", aliases: ["bpm/time", "bpm"], color: "#FFB02E" },
                    { id: "button.50", name: "MASTER", label: "MASTER",   aliases: ["master"],          color: "#FFB02E" },
                    { id: "button.24", name: "SELECT", label: "SELECT",   aliases: ["select"],          color: "#34D399" },
                    { id: "button.16", name: "MUTE",   label: "MUTE",     aliases: ["mute"],            color: "#EF4444" },
                    { id: "button.8",  name: "SOLO",   label: "SOLO",     aliases: ["solo"],            color: "#FFB02E" },
                    { id: "button.0",  name: "REC",    label: "REC",      aliases: ["rec"],             color: "#EF4444" }
                ]
                delegate: SiliconePad {
                    required property var modelData
                    objectName: "xTouchOne_" + modelData.name
                    label: modelData.label
                    ledColor: modelData.color
                    ledOn: root.buttonLedOn(modelData.id, modelData.aliases)
                    pressed: root.buttonPressed(modelData.id, modelData.aliases)
                    selected: root.selectedControlId === root.buttonIdFor(modelData.id, modelData.aliases)
                    onPressStateChanged: function(down) { root.emitButton(modelData.id, modelData.label, modelData.aliases, down) }
                }
            }
        }

        // =========================================================================
        // ROW 2: [FUNCTION: F1, F2, F3, F4, F5, F6]
        // =========================================================================
        Rectangle {
            x: 185
            y: 202
            width: 290
            height: 58
            radius: 5
            color: "transparent"
            border.width: 1
            border.color: "#7C7B77"
        }
        Rectangle {
            x: 298
            y: 197
            width: 64
            height: 10
            color: "#131210"
            Text {
                anchors.centerIn: parent
                text: "FUNCTION"
                font.pixelSize: 9
                font.bold: true
                font.letterSpacing: 0.7
                color: "#D0CFCB"
            }
        }

        Row {
            x: 187
            y: 211
            spacing: 2

            Repeater {
                model: [
                    { id: "button.54", label: "F1", aliases: ["f1"] },
                    { id: "button.55", label: "F2", aliases: ["f2"] },
                    { id: "button.56", label: "F3", aliases: ["f3"] },
                    { id: "button.57", label: "F4", aliases: ["f4"] },
                    { id: "button.58", label: "F5", aliases: ["f5"] },
                    { id: "button.59", label: "F6", aliases: ["f6"] }
                ]
                delegate: SiliconePad {
                    required property var modelData
                    objectName: "xTouchOne_" + modelData.label
                    label: modelData.label
                    ledColor: "#FFB02E"
                    ledOn: root.buttonLedOn(modelData.id, modelData.aliases)
                    pressed: root.buttonPressed(modelData.id, modelData.aliases)
                    selected: root.selectedControlId === root.buttonIdFor(modelData.id, modelData.aliases)
                    onPressStateChanged: function(down) { root.emitButton(modelData.id, modelData.label, modelData.aliases, down) }
                }
            }
        }

        // =========================================================================
        // ROW 3 + TRANSPORT KEYS: MARKER, NUDGE + [TRANSPORT: CYCLE..SOLO + 5 Keys]
        // =========================================================================
        // Crisp hairline TRANSPORT group frame
        Rectangle {
            x: 137
            y: 273
            width: 338
            height: 110
            radius: 5
            color: "transparent"
            border.width: 1
            border.color: "#7C7B77"
        }
        Rectangle {
            x: 270
            y: 268
            width: 72
            height: 10
            color: "#131210"
            Text {
                anchors.centerIn: parent
                text: "TRANSPORT"
                font.pixelSize: 9
                font.bold: true
                font.letterSpacing: 0.7
                color: "#D0CFCB"
            }
        }
        // Subtle vertical divider separating MARKER/NUDGE from CYCLE..SOLO
        Rectangle {
            x: 234
            y: 282
            width: 1
            height: 44
            color: "#4B4A46"
        }

        // 7 Utility / Transport-Mode Silicone Rubber Pads
        Row {
            x: 139
            y: 282
            spacing: 2

            Repeater {
                model: [
                    { id: "button.84", label: "MARKER",  aliases: ["marker"],               color: "#FFB02E" },
                    { id: "button.85", label: "NUDGE",   aliases: ["nudge"],                color: "#FFB02E" },
                    { id: "button.86", label: "CYCLE",   aliases: ["cycle"],                color: "#FFB02E" },
                    { id: "button.87", label: "DROP",    aliases: ["drop"],                 color: "#EF4444" },
                    { id: "button.88", label: "REPLACE", aliases: ["replace"],              color: "#FFB02E" },
                    { id: "button.89", label: "CLICK",   aliases: ["click"],                color: "#FFB02E" },
                    { id: "button.90", label: "SOLO",    aliases: ["global solo", "gsolo"], color: "#FFB02E" }
                ]
                delegate: SiliconePad {
                    required property var modelData
                    label: modelData.label
                    ledColor: modelData.color
                    ledOn: root.buttonLedOn(modelData.id, modelData.aliases)
                    pressed: root.buttonPressed(modelData.id, modelData.aliases)
                    selected: root.selectedControlId === root.buttonIdFor(modelData.id, modelData.aliases)
                    onPressStateChanged: function(down) { root.emitButton(modelData.id, modelData.label, modelData.aliases, down) }
                }
            }
        }

        // 5 Wide Dark Hard-Plastic Transport Keys (<<, >>, STOP, PLAY, REC)
        Row {
            x: 141
            y: 336
            spacing: 7.5

            Repeater {
                model: [
                    { id: "button.91", label: "REW",    sym: "◀◀", aliases: ["rew", "rewind"],          color: "#F6F5F1", unlit: "#73726E" },
                    { id: "button.92", label: "FWD",    sym: "▶▶", aliases: ["fwd", "fastforward", "ff"], color: "#F6F5F1", unlit: "#73726E" },
                    { id: "button.93", label: "STOP",   sym: "■",  aliases: ["stop"],                   color: "#FFB02E", unlit: "#73726E" },
                    { id: "button.94", label: "PLAY",   sym: "▶",  aliases: ["play"],                   color: "#34D399", unlit: "#73726E" },
                    { id: "button.95", label: "RECORD", sym: "●",  aliases: ["record", "rec"],          color: "#EF4444", unlit: "#8E4343" }
                ]
                delegate: TransportPlasticKey {
                    required property var modelData
                    objectName: "xTouchOne_" + modelData.label
                    symbol: modelData.sym
                    ledColor: modelData.color
                    unlitSymbolColor: modelData.unlit
                    ledOn: root.buttonLedOn(modelData.id, modelData.aliases)
                    pressed: root.buttonPressed(modelData.id, modelData.aliases)
                    selected: root.selectedControlId === root.buttonIdFor(modelData.id, modelData.aliases)
                    onPressStateChanged: function(down) { root.emitButton(modelData.id, modelData.label, modelData.aliases, down) }
                }
            }
        }

        // =========================================================================
        // LEFT CHANNEL STRIP: 100mm Motorized Fader + 8-Segment Vertical LED Meter
        // =========================================================================
        Item {
            id: faderStripArea
            x: 20
            y: 258
            width: 107
            height: 374

            // Selection outline for fader bay
            Rectangle {
                visible: root.faderSelected
                anchors.fill: parent
                radius: 6
                color: "transparent"
                border.width: 1.6
                border.color: "#4A90FF"
            }

            // Authentic 100mm Motorized Fader with Dual-Sided Ladder Scale & Concave Metallic Cap
            Item {
                id: xtoFader
                objectName: "xTouchOneFader"
                x: 2
                y: 4
                width: 76
                height: 366

                property bool _dragging: false
                readonly property bool isTouched: root.faderTouched || _dragging
                readonly property real clampedPos: Math.max(0.0, Math.min(1.0, isFinite(root.faderPosition) ? root.faderPosition : 0.0))
                readonly property real clampedTarget: Math.max(0.0, Math.min(1.0, isFinite(root.faderTarget) ? root.faderTarget : clampedPos))
                readonly property bool targetDiffers: Math.abs(clampedTarget - clampedPos) > 0.015

                readonly property real capWidth: 34
                readonly property real capHeight: 54
                readonly property real topTravelY: 46
                readonly property real travelHeight: 282
                readonly property real slotCenterX: 48

                function yForNormalized(norm) {
                    var c = Math.max(0.0, Math.min(1.0, norm))
                    return topTravelY + travelHeight * (1.0 - c)
                }

                function normalizedForY(mouseY) {
                    var frac = 1.0 - ((mouseY - topTravelY) / travelHeight)
                    return Math.max(0.0, Math.min(1.0, frac))
                }

                // Capacitive TOUCH Safety Badge (preserving exact objectName for tst_panels.qml)
                Rectangle {
                    id: touchBadge
                    objectName: "faderTouchBadge"
                    visible: xtoFader.isTouched
                    x: xtoFader.slotCenterX - width / 2
                    y: 1
                    width: 48
                    height: 15
                    radius: 3
                    color: "#3B2608"
                    border.width: 1.1
                    border.color: "#F59E0B"

                    Text {
                        anchors.centerIn: parent
                        text: "TOUCH"
                        font.pixelSize: 9
                        font.bold: true
                        color: "#FCD34D"
                    }
                }

                // Authentic Dual-Sided Horizontal Ladder dB Scale + Unity Brackets
                Canvas {
                    id: faderScaleCanvas
                    anchors.fill: parent
                    antialiasing: true

                    onPaint: {
                        var ctx = getContext("2d")
                        ctx.clearRect(0, 0, width, height)

                        var mid = xtoFader.slotCenterX
                        var topY = xtoFader.topTravelY
                        var travel = xtoFader.travelHeight
                        var marks = [
                            { txt: "10",  f: 0.0000, u: false },
                            { txt: "5",   f: 0.1250, u: false },
                            { txt: "0",   f: 0.2500, u: true  },
                            { txt: "-5",  f: 0.3750, u: false },
                            { txt: "-10", f: 0.5000, u: false },
                            { txt: "-20", f: 0.6250, u: false },
                            { txt: "-30", f: 0.7500, u: false },
                            { txt: "-40", f: 0.8125, u: false },
                            { txt: "-50", f: 0.8750, u: false },
                            { txt: "-60", f: 0.9375, u: false },
                            { txt: "-∞",  f: 1.0000, u: false }
                        ]

                        // Subtle unity-gain rounded bracket outlines above & below 0 dB (matching real X-Touch One)
                        var unityY = topY + travel * 0.25
                        ctx.strokeStyle = "rgba(182,181,177,0.42)"
                        ctx.lineWidth = 0.85
                        var offsets = [-28, 4]
                        for (var b = 0; b < offsets.length; ++b) {
                            var bx = mid - 19
                            var by = unityY + offsets[b]
                            var bw = 38
                            var bh = 24
                            var br = 3
                            ctx.beginPath()
                            ctx.moveTo(bx + br, by)
                            ctx.lineTo(bx + bw - br, by)
                            ctx.quadraticCurveTo(bx + bw, by, bx + bw, by + br)
                            ctx.lineTo(bx + bw, by + bh - br)
                            ctx.quadraticCurveTo(bx + bw, by + bh, bx + bw - br, by + bh)
                            ctx.lineTo(bx + br, by + bh)
                            ctx.quadraticCurveTo(bx, by + bh, bx, by + bh - br)
                            ctx.lineTo(bx, by + br)
                            ctx.quadraticCurveTo(bx, by, bx + br, by)
                            ctx.closePath()
                            ctx.stroke()
                        }

                        ctx.textAlign = "right"
                        ctx.textBaseline = "middle"

                        for (var i = 0; i < marks.length; ++i) {
                            var y = topY + travel * marks[i].f
                            var isUnity = marks[i].u

                            // Major ticks on BOTH left and right sides of the vertical fader slot
                            ctx.fillStyle = isUnity ? "#F0EFEA" : "#ABA9A5"
                            var tickH = isUnity ? 1.8 : 1.0
                            ctx.fillRect(mid - 20, y - tickH / 2, 13, tickH)
                            ctx.fillRect(mid + 7,  y - tickH / 2, 13, tickH)

                            // Crisp left-aligned dB numeral
                            var fontFace = Qt.platform.os === "osx" ? "\"Helvetica Neue\"" : "sans-serif"
                            ctx.font = (isUnity ? "bold 8px " : "600 7.5px ") + fontFace
                            ctx.fillStyle = isUnity ? "#F4F3EF" : "#B8B7B3"
                            ctx.fillText(marks[i].txt, mid - 22, y + 0.5)

                            // 4 fine minor ladder ticks between every pair of major marks on BOTH sides
                            if (i + 1 < marks.length) {
                                var nextY = topY + travel * marks[i + 1].f
                                ctx.fillStyle = "#6F6E6A"
                                for (var step = 1; step < 5; ++step) {
                                    var my = y + (nextY - y) * (step / 5.0)
                                    ctx.fillRect(mid - 19, my - 0.35, 9.5, 0.7)
                                    ctx.fillRect(mid + 9.5, my - 0.35, 9.5, 0.7)
                                }
                            }
                        }
                    }
                }

                // Recessed Dark Dust-Felt Fader Slot
                Rectangle {
                    x: xtoFader.slotCenterX - 3
                    y: xtoFader.topTravelY - 12
                    width: 6
                    height: xtoFader.travelHeight + 24
                    radius: 3
                    color: "#060504"
                    border.width: 0.8
                    border.color: "#32302D"
                }

                // Subtle Target Position Recall Ghost Outline (only visible when target differs)
                Rectangle {
                    id: faderTargetGhost
                    objectName: "faderTargetMarker"
                    visible: xtoFader.targetDiffers
                    x: xtoFader.slotCenterX - xtoFader.capWidth / 2
                    y: xtoFader.yForNormalized(xtoFader.clampedTarget) - xtoFader.capHeight / 2
                    width: xtoFader.capWidth
                    height: xtoFader.capHeight
                    radius: 4
                    color: "#142DD4BF"
                    border.width: 1.3
                    border.color: "#2DD4BF"

                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.margins: 3
                        height: 1.5
                        color: "#2DD4BF"
                    }
                }

                // Sculpted Concave Metallic Silver Behringer Fader Cap
                Item {
                    id: faderCap
                    x: xtoFader.slotCenterX - width / 2
                    y: xtoFader.yForNormalized(xtoFader.clampedPos) - height / 2
                    width: xtoFader.capWidth
                    height: xtoFader.capHeight

                    // Capacitive Amber Touch Halo
                    Rectangle {
                        visible: xtoFader.isTouched
                        anchors.fill: parent
                        anchors.margins: -4.5
                        radius: 7
                        color: "#F59E0B"
                        opacity: 0.42
                    }

                    // Drop Shadow
                    Rectangle {
                        x: 1.5
                        y: 3.5
                        width: parent.width
                        height: parent.height
                        radius: 4
                        color: "#000000"
                        opacity: 0.68
                    }

                    // Brushed Silver Concave Saddle Body
                    Rectangle {
                        anchors.fill: parent
                        radius: 3.5
                        border.width: xtoFader.isTouched ? 2.0 : 1.0
                        border.color: xtoFader.isTouched ? "#FBBF24" : "#2E2C29"

                        gradient: Gradient {
                            GradientStop { position: 0.00; color: "#F1F0EC" }
                            GradientStop { position: 0.14; color: "#A7A6A2" }
                            GradientStop { position: 0.34; color: "#E5E4E0" }
                            GradientStop { position: 0.50; color: "#686662" }
                            GradientStop { position: 0.66; color: "#F2F1ED" }
                            GradientStop { position: 0.86; color: "#8B8A86" }
                            GradientStop { position: 1.00; color: "#D4D3CF" }
                        }

                        // Subtle lateral metallic flange shading
                        Rectangle {
                            anchors.top: parent.top
                            anchors.bottom: parent.bottom
                            anchors.left: parent.left
                            anchors.margins: 1
                            width: 3
                            radius: 2
                            color: "#FFFFFF"
                            opacity: 0.25
                        }

                        // Crisp black center reference hairline
                        Rectangle {
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.leftMargin: 1.5
                            anchors.rightMargin: 1.5
                            height: 2.0
                            color: xtoFader.isTouched ? "#F59E0B" : "#12110F"
                        }
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.SizeVerCursor

                    onPressed: function(mouse) {
                        mouse.accepted = true
                        xtoFader._dragging = true
                        root.emitSelect("fader.0", "Motor Fader", root.faderPosition, "100mm Motorized Fader")
                        if (root.controller && typeof root.controller.setFaderTouch === "function") {
                            root.controller.setFaderTouch(0, true)
                        }
                        if (root.controller && typeof root.controller.setFader === "function") {
                            root.controller.setFader(0, xtoFader.normalizedForY(mouse.y))
                        }
                    }

                    onPositionChanged: function(mouse) {
                        if (pressed && root.controller && typeof root.controller.setFader === "function") {
                            root.controller.setFader(0, xtoFader.normalizedForY(mouse.y))
                        }
                    }

                    onReleased: {
                        if (xtoFader._dragging) {
                            xtoFader._dragging = false
                            if (root.controller && typeof root.controller.setFaderTouch === "function") {
                                root.controller.setFaderTouch(0, false)
                            }
                        }
                    }

                    onCanceled: {
                        if (xtoFader._dragging) {
                            xtoFader._dragging = false
                            if (root.controller && typeof root.controller.setFaderTouch === "function") {
                                root.controller.setFaderTouch(0, false)
                            }
                        }
                    }

                    onWheel: function(wheel) {
                        wheel.accepted = true
                        root.emitSelect("fader.0", "Motor Fader", root.faderPosition, "100mm Motorized Fader")
                        var step = wheel.angleDelta.y > 0 ? 0.03 : -0.03
                        var nextVal = Math.max(0.0, Math.min(1.0, xtoFader.clampedPos + step))
                        if (root.controller && typeof root.controller.setFader === "function") {
                            root.controller.setFader(0, nextVal)
                        }
                    }
                }
            }

            // 8-Segment Vertical LED Peak Meter directly beside upper fader slot
            Item {
                id: peakMeter
                objectName: "xTouchOneMeter"
                x: 78
                y: 34
                width: 26
                height: 162

                Text {
                    anchors.top: parent.top
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "CLIP"
                    font.pixelSize: 8
                    font.bold: true
                    color: root.meterLevel >= 8 ? "#EF4444" : "#AEADA9"
                }

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 14
                    width: 13
                    height: 132
                    radius: 6.5
                    color: "#0A0908"
                    border.width: root.selectedControlId === "meter" ? 1.4 : 0.9
                    border.color: root.selectedControlId === "meter" ? "#4A90FF" : "#2F2D2A"

                    Column {
                        anchors.centerIn: parent
                        spacing: 5.5

                        Repeater {
                            model: 8
                            delegate: Item {
                                required property int index
                                readonly property int segLevel: 8 - index
                                readonly property bool lit: root.meterLevel >= segLevel
                                readonly property color segColor: segLevel === 8 ? "#EF4444" : (segLevel >= 6 ? "#FFA62B" : "#34D399")
                                width: 6.5
                                height: 10

                                Rectangle {
                                    visible: lit
                                    anchors.fill: parent
                                    anchors.margins: -2.2
                                    radius: 4
                                    color: segColor
                                    opacity: 0.45
                                }

                                Rectangle {
                                    anchors.fill: parent
                                    radius: 3
                                    color: lit ? segColor : Qt.rgba(segColor.r, segColor.g, segColor.b, 0.17)
                                }
                            }
                        }
                    }
                }

                Text {
                    anchors.bottom: parent.bottom
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "SIG"
                    font.pixelSize: 8
                    font.bold: true
                    color: root.meterLevel >= 1 ? "#34D399" : "#AEADA9"
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.emitSelect("meter", "Channel Meter", root.meterLevel / 8.0, "8-Segment LED Peak Meter")
                }
            }
        }

        // =========================================================================
        // LOWER-LEFT DECK: FADER BANK / CHANNEL D-Shaped Pads + CURSOR CROSS
        // =========================================================================
        // FADER BANK & CHANNEL Recessed Group Frame
        Rectangle {
            id: bankChannelFrame
            x: 134
            y: 396
            width: 138
            height: 94
            radius: 6
            color: "#131210"
            border.width: 1
            border.color: "#575652"

            Text {
                x: 0
                y: 4
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: "FADER BANK"
                font.pixelSize: 8
                font.bold: true
                font.letterSpacing: 0.6
                color: "#CBCAC6"
            }

            // FADER BANK D-Shaped Pair with outer white directional triangles
            Item {
                x: 6
                y: 16
                width: 126
                height: 30

                Text {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    text: "◀"
                    font.pixelSize: 8
                    color: "#D4D3CF"
                }

                SiliconePad {
                    x: 13
                    y: 0
                    width: 42
                    showLabel: false
                    padWidth: 36
                    padHeight: 24
                    topLeftRad: 12
                    bottomLeftRad: 12
                    topRightRad: 4.5
                    bottomRightRad: 4.5
                    ledColor: "#F6F5F1"
                    ledOn: root.buttonLedOn("button.46", ["bank <", "bankleft"])
                    pressed: root.buttonPressed("button.46", ["bank <", "bankleft"])
                    selected: root.selectedControlId === root.buttonIdFor("button.46", ["bank <", "bankleft"])
                    onPressStateChanged: function(down) { root.emitButton("button.46", "BANK <", ["bank <", "bankleft"], down) }
                }

                SiliconePad {
                    x: 71
                    y: 0
                    width: 42
                    showLabel: false
                    padWidth: 36
                    padHeight: 24
                    topLeftRad: 4.5
                    bottomLeftRad: 4.5
                    topRightRad: 12
                    bottomRightRad: 12
                    ledColor: "#F6F5F1"
                    ledOn: root.buttonLedOn("button.47", ["bank >", "bankright"])
                    pressed: root.buttonPressed("button.47", ["bank >", "bankright"])
                    selected: root.selectedControlId === root.buttonIdFor("button.47", ["bank >", "bankright"])
                    onPressStateChanged: function(down) { root.emitButton("button.47", "BANK >", ["bank >", "bankright"], down) }
                }

                Text {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    text: "▶"
                    font.pixelSize: 8
                    color: "#D4D3CF"
                }
            }

            Text {
                x: 0
                y: 49
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: "CHANNEL"
                font.pixelSize: 8
                font.bold: true
                font.letterSpacing: 0.6
                color: "#CBCAC6"
            }

            // CHANNEL D-Shaped Pair with outer white directional triangles
            Item {
                x: 6
                y: 60
                width: 126
                height: 30

                Text {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    text: "◀"
                    font.pixelSize: 8
                    color: "#D4D3CF"
                }

                SiliconePad {
                    x: 13
                    y: 0
                    width: 42
                    showLabel: false
                    padWidth: 36
                    padHeight: 24
                    topLeftRad: 12
                    bottomLeftRad: 12
                    topRightRad: 4.5
                    bottomRightRad: 4.5
                    ledColor: "#F6F5F1"
                    ledOn: root.buttonLedOn("button.48", ["ch <", "channelleft"])
                    pressed: root.buttonPressed("button.48", ["ch <", "channelleft"])
                    selected: root.selectedControlId === root.buttonIdFor("button.48", ["ch <", "channelleft"])
                    onPressStateChanged: function(down) { root.emitButton("button.48", "CH <", ["ch <", "channelleft"], down) }
                }

                SiliconePad {
                    x: 71
                    y: 0
                    width: 42
                    showLabel: false
                    padWidth: 36
                    padHeight: 24
                    topLeftRad: 4.5
                    bottomLeftRad: 4.5
                    topRightRad: 12
                    bottomRightRad: 12
                    ledColor: "#F6F5F1"
                    ledOn: root.buttonLedOn("button.49", ["ch >", "channelright"])
                    pressed: root.buttonPressed("button.49", ["ch >", "channelright"])
                    selected: root.selectedControlId === root.buttonIdFor("button.49", ["ch >", "channelright"])
                    onPressStateChanged: function(down) { root.emitButton("button.49", "CH >", ["ch >", "channelright"], down) }
                }

                Text {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    text: "▶"
                    font.pixelSize: 8
                    color: "#D4D3CF"
                }
            }
        }

        // Directional Cursor Cross (UP / LEFT / ZOOM / RIGHT / DOWN) with Connecting Ring & Magnifying Glass
        Item {
            id: cursorCross
            x: 134
            y: 496
            width: 138
            height: 136

            // Thin white circular graphic ring + magnifying glass '+' icon
            Canvas {
                anchors.fill: parent
                antialiasing: true

                onPaint: {
                    var ctx = getContext("2d")
                    ctx.clearRect(0, 0, width, height)

                    // Circular connecting ring
                    ctx.beginPath()
                    ctx.arc(69, 68, 41, 0, Math.PI * 2)
                    ctx.strokeStyle = "rgba(205,204,200,0.68)"
                    ctx.lineWidth = 1.25
                    ctx.stroke()

                    // Small crisp magnifying-glass '+' icon in upper-right quadrant
                    var mx = 104
                    var my = 31
                    ctx.beginPath()
                    ctx.arc(mx, my, 5.2, 0, Math.PI * 2)
                    ctx.strokeStyle = "#C6C5C1"
                    ctx.lineWidth = 1.2
                    ctx.stroke()

                    // Handle
                    ctx.beginPath()
                    ctx.moveTo(mx + 3.6, my + 3.6)
                    ctx.lineTo(mx + 7.2, my + 7.2)
                    ctx.lineCap = "round"
                    ctx.stroke()

                    // Plus '+' inside lens
                    ctx.beginPath()
                    ctx.moveTo(mx - 2.3, my)
                    ctx.lineTo(mx + 2.3, my)
                    ctx.moveTo(mx, my - 2.3)
                    ctx.lineTo(mx, my + 2.3)
                    ctx.lineWidth = 1.0
                    ctx.stroke()
                }
            }

            // Outer white directional triangles printed on faceplate
            Text { anchors.horizontalCenter: parent.horizontalCenter; y: 2;   text: "▲"; font.pixelSize: 8; color: "#D4D3CF" }
            Text { anchors.horizontalCenter: parent.horizontalCenter; y: 124; text: "▼"; font.pixelSize: 8; color: "#D4D3CF" }
            Text { x: 4;   anchors.verticalCenter: parent.verticalCenter;     text: "◀"; font.pixelSize: 8; color: "#D4D3CF" }
            Text { x: 125; anchors.verticalCenter: parent.verticalCenter;     text: "▶"; font.pixelSize: 8; color: "#D4D3CF" }

            // UP D-shaped pad (top rounded)
            SiliconePad {
                x: 52
                y: 13
                width: 34
                showLabel: false
                padWidth: 28
                padHeight: 28
                topLeftRad: 12
                topRightRad: 12
                bottomLeftRad: 4.5
                bottomRightRad: 4.5
                ledColor: "#38BDF8"
                ledOn: root.buttonLedOn("button.96", ["up"])
                pressed: root.buttonPressed("button.96", ["up"])
                selected: root.selectedControlId === root.buttonIdFor("button.96", ["up"])
                onPressStateChanged: function(down) { root.emitButton("button.96", "UP", ["up"], down) }
            }

            // LEFT D-shaped pad (left rounded)
            SiliconePad {
                x: 15
                y: 51
                width: 34
                showLabel: false
                padWidth: 28
                padHeight: 28
                topLeftRad: 12
                bottomLeftRad: 12
                topRightRad: 4.5
                bottomRightRad: 4.5
                ledColor: "#38BDF8"
                ledOn: root.buttonLedOn("button.98", ["left"])
                pressed: root.buttonPressed("button.98", ["left"])
                selected: root.selectedControlId === root.buttonIdFor("button.98", ["left"])
                onPressStateChanged: function(down) { root.emitButton("button.98", "LEFT", ["left"], down) }
            }

            // Center ZOOM square silicone pad
            SiliconePad {
                x: 52
                y: 51
                width: 34
                showLabel: false
                padWidth: 28
                padHeight: 28
                topLeftRad: 5
                topRightRad: 5
                bottomLeftRad: 5
                bottomRightRad: 5
                ledColor: "#38BDF8"
                ledOn: root.buttonLedOn("button.100", ["zoom"])
                pressed: root.buttonPressed("button.100", ["zoom"])
                selected: root.selectedControlId === root.buttonIdFor("button.100", ["zoom"])
                onPressStateChanged: function(down) { root.emitButton("button.100", "ZOOM", ["zoom"], down) }
            }

            // RIGHT D-shaped pad (right rounded)
            SiliconePad {
                x: 89
                y: 51
                width: 34
                showLabel: false
                padWidth: 28
                padHeight: 28
                topLeftRad: 4.5
                bottomLeftRad: 4.5
                topRightRad: 12
                bottomRightRad: 12
                ledColor: "#38BDF8"
                ledOn: root.buttonLedOn("button.99", ["right"])
                pressed: root.buttonPressed("button.99", ["right"])
                selected: root.selectedControlId === root.buttonIdFor("button.99", ["right"])
                onPressStateChanged: function(down) { root.emitButton("button.99", "RIGHT", ["right"], down) }
            }

            // DOWN D-shaped pad (bottom rounded)
            SiliconePad {
                x: 52
                y: 89
                width: 34
                showLabel: false
                padWidth: 28
                padHeight: 28
                topLeftRad: 4.5
                topRightRad: 4.5
                bottomLeftRad: 12
                bottomRightRad: 12
                ledColor: "#38BDF8"
                ledOn: root.buttonLedOn("button.97", ["down"])
                pressed: root.buttonPressed("button.97", ["down"])
                selected: root.selectedControlId === root.buttonIdFor("button.97", ["down"])
                onPressStateChanged: function(down) { root.emitButton("button.97", "DOWN", ["down"], down) }
            }
        }

        // =========================================================================
        // LOWER-RIGHT DECK: SCRUB Silicone Pad + Large Optical Jog / Shuttle Wheel
        // =========================================================================
        SiliconePad {
            objectName: "xTouchOneScrubButton"
            x: 429
            y: 394
            width: 46
            label: "SCRUB"
            ledColor: "#EF4444"
            ledOn: root.buttonLedOn("button.101", ["scrub"])
            pressed: root.buttonPressed("button.101", ["scrub"])
            selected: root.selectedControlId === root.buttonIdFor("button.101", ["scrub"])
            onPressStateChanged: function(down) { root.emitButton("button.101", "SCRUB", ["scrub"], down) }
        }

        // Large Optical Jog / Shuttle Wheel with Bright Machined-Silver Bezel & Rotating Concave Dimple
        Item {
            id: jogWheel
            objectName: "xTouchOneJogWheel"
            x: 282
            y: 436
            width: 192
            height: 192

            // Machined-silver outer ring bezel + deep matte-black dish platter painted cleanly
            Canvas {
                anchors.fill: parent
                antialiasing: true

                onPaint: {
                    var ctx = getContext("2d")
                    ctx.clearRect(0, 0, width, height)
                    var cx = width / 2.0
                    var cy = height / 2.0

                    // Deep recessed outer well
                    ctx.beginPath()
                    ctx.arc(cx, cy, 94.5, 0, Math.PI * 2)
                    ctx.fillStyle = "#0B0A09"
                    ctx.fill()

                    // Dark chamfer lip inside well
                    ctx.beginPath()
                    ctx.arc(cx, cy, 90.5, 0, Math.PI * 2)
                    ctx.strokeStyle = "#262522"
                    ctx.lineWidth = 3.0
                    ctx.stroke()

                    // Thick bright machined-silver outer bezel ring (anisotropic specular slices)
                    var ringR = 86.0
                    ctx.save()
                    ctx.beginPath()
                    ctx.arc(cx, cy, ringR, 0, Math.PI * 2)
                    ctx.clip()

                    var baseSilver = ctx.createLinearGradient(cx - ringR, cy - ringR, cx + ringR, cy + ringR)
                    baseSilver.addColorStop(0.00, "#E4E3DF")
                    baseSilver.addColorStop(0.22, "#8C8B87")
                    baseSilver.addColorStop(0.45, "#F6F5F1")
                    baseSilver.addColorStop(0.68, "#6E6D69")
                    baseSilver.addColorStop(0.88, "#DCDCD8")
                    baseSilver.addColorStop(1.00, "#9E9D99")
                    ctx.fillStyle = baseSilver
                    ctx.fillRect(0, 0, width, height)

                    // Secondary perpendicular machined sheen for authentic turned-aluminum glint
                    var crossSilver = ctx.createLinearGradient(cx + ringR, cy - ringR, cx - ringR, cy + ringR)
                    crossSilver.addColorStop(0.00, "rgba(255,255,255,0.45)")
                    crossSilver.addColorStop(0.30, "rgba(0,0,0,0.22)")
                    crossSilver.addColorStop(0.55, "rgba(255,255,255,0.38)")
                    crossSilver.addColorStop(0.80, "rgba(0,0,0,0.28)")
                    crossSilver.addColorStop(1.00, "rgba(255,255,255,0.32)")
                    ctx.fillStyle = crossSilver
                    ctx.fillRect(0, 0, width, height)
                    ctx.restore()

                    // Bright illuminated white/silver inner collar ring
                    ctx.beginPath()
                    ctx.arc(cx, cy, 78.5, 0, Math.PI * 2)
                    ctx.strokeStyle = "#F0EFEA"
                    ctx.lineWidth = 2.6
                    ctx.stroke()

                    // Deep matte-black concave dish platter
                    ctx.beginPath()
                    ctx.arc(cx, cy, 74.5, 0, Math.PI * 2)
                    var dishGrad = ctx.createRadialGradient(cx, cy - 10, 6, cx, cy, 75)
                    dishGrad.addColorStop(0.00, "#242320")
                    dishGrad.addColorStop(0.62, "#191816")
                    dishGrad.addColorStop(1.00, "#100F0D")
                    ctx.fillStyle = dishGrad
                    ctx.fill()

                    ctx.strokeStyle = "#4F4E4A"
                    ctx.lineWidth = 0.9
                    ctx.stroke()

                    // Subtle concentric micro-lathe track groove
                    ctx.beginPath()
                    ctx.arc(cx, cy, 67.0, 0, Math.PI * 2)
                    ctx.strokeStyle = "rgba(255,255,255,0.06)"
                    ctx.lineWidth = 0.8
                    ctx.stroke()
                }
            }

            // Selection ring overlay
            Rectangle {
                anchors.fill: parent
                radius: width / 2
                color: "transparent"
                border.width: root.selectedControlId === "jog" ? 2.0 : 1.0
                border.color: root.selectedControlId === "jog" ? "#4A90FF" : "#2D2B28"
            }

            // Smoothly rotating off-center concave finger dimple
            Item {
                id: jogRotor
                anchors.fill: parent
                rotation: root.jogAngle

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 34
                    width: 44
                    height: 44
                    radius: 22
                    border.width: 1.0
                    border.color: "#090807"

                    gradient: Gradient {
                        GradientStop { position: 0.00; color: "#0D0C0A" }
                        GradientStop { position: 0.42; color: "#1A1917" }
                        GradientStop { position: 0.82; color: "#2D2C29" }
                        GradientStop { position: 1.00; color: "#3E3D39" }
                    }

                    // Soft bottom inner rim catchlight inside concave dimple
                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: 2
                        radius: width / 2
                        color: "transparent"
                        border.width: 0.8
                        border.color: "#22FFFFFF"
                    }
                }
            }

            MouseArea {
                id: jogMouseArea
                anchors.fill: parent
                cursorShape: Qt.OpenHandCursor

                property real lastAngle: 0
                property bool hasLastAngle: false
                property real lastX: 0

                onPressed: function(mouse) {
                    mouse.accepted = true
                    cursorShape = Qt.ClosedHandCursor
                    root.emitSelect("jog", "Jog Wheel", root.jogAngle, "Optical Scrub / Shuttle Wheel")
                    var cx = width / 2.0
                    var cy = height / 2.0
                    lastAngle = Math.atan2(mouse.y - cy, mouse.x - cx) * 180.0 / Math.PI
                    hasLastAngle = true
                    lastX = mouse.x
                }

                onPositionChanged: function(mouse) {
                    if (!pressed) {
                        return
                    }
                    var cx = width / 2.0
                    var cy = height / 2.0
                    var dx = mouse.x - cx
                    var dy = mouse.y - cy
                    var dist = Math.sqrt(dx * dx + dy * dy)
                    if (dist > 10 && hasLastAngle) {
                        var angle = Math.atan2(dy, dx) * 180.0 / Math.PI
                        var deltaDeg = angle - lastAngle
                        if (deltaDeg > 180.0) {
                            deltaDeg -= 360.0
                        } else if (deltaDeg < -180.0) {
                            deltaDeg += 360.0
                        }
                        if (Math.abs(deltaDeg) >= 2.0) {
                            lastAngle = angle
                            if (root.controller && typeof root.controller.nudgeJog === "function") {
                                root.controller.nudgeJog(deltaDeg / 12.0)
                            }
                        }
                    } else {
                        var stepX = mouse.x - lastX
                        if (Math.abs(stepX) >= 4.0) {
                            lastX = mouse.x
                            if (root.controller && typeof root.controller.nudgeJog === "function") {
                                root.controller.nudgeJog(stepX / 16.0)
                            }
                        }
                    }
                }

                onReleased: {
                    cursorShape = Qt.OpenHandCursor
                    hasLastAngle = false
                }

                onCanceled: {
                    cursorShape = Qt.OpenHandCursor
                    hasLastAngle = false
                }

                onWheel: function(wheel) {
                    wheel.accepted = true
                    root.emitSelect("jog", "Jog Wheel", root.jogAngle, "Optical Scrub / Shuttle Wheel")
                    var steps = wheel.angleDelta.y !== 0 ? wheel.angleDelta.y : wheel.angleDelta.x
                    if (steps !== 0 && root.controller && typeof root.controller.nudgeJog === "function") {
                        root.controller.nudgeJog(steps > 0 ? 1.0 : -1.0)
                    }
                }
            }
        }
    }
}
