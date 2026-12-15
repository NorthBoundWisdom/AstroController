import QtQuick
import QtQuick.Layouts

Item {
    id: root

    property var controller: null

    // Authentic Digidesign / Avid Command|8 console proportions
    readonly property real naturalWidth: 940
    readonly property real naturalHeight: 610
    implicitWidth: naturalWidth
    implicitHeight: naturalHeight

    readonly property real panelScale: (width > 0 && height > 0)
        ? Math.max(0.42, Math.min(1.25, Math.min(width / naturalWidth, height / naturalHeight)))
        : 1.0

    readonly property var c8State: (controller && controller.command8State) ? controller.command8State : null
    readonly property bool isOnline: Boolean(c8State && c8State.online)
    readonly property var stripList: (c8State && c8State.strips) ? c8State.strips : []
    readonly property var buttonList: (c8State && c8State.buttons) ? c8State.buttons : []
    readonly property bool listenOnly: Boolean(controller && controller.listenOnly)
    readonly property string selectedControlId: (controller && controller.selectedControlId) ? String(controller.selectedControlId) : ""

    readonly property string monoFontFamily: Qt.platform.os === "osx"
        ? "Menlo"
        : (Qt.platform.os === "windows" ? "Consolas" : "monospace")

    // Authentic Digidesign / Avid Command|8 slate-charcoal & green-LCD palette
    readonly property color chassisTop: "#3A3E44"
    readonly property color chassisMid: "#2F3338"
    readonly property color chassisLow: "#24282D"
    readonly property color faderBayColor: "#202429"
    readonly property color lcdBgColor: "#142B1E"
    readonly property color lcdGlowText: "#7CFF9B"
    readonly property color lcdDimText: "#2A583B"
    readonly property color silkscreenLight: "#D0D5DC"
    readonly property color silkscreenMuted: "#8F98A3"

    function stripAt(idx) {
        if (stripList && idx >= 0 && idx < stripList.length && stripList[idx]) {
            return stripList[idx]
        }
        return {
            index: idx,
            label: "CH " + (idx + 1),
            faderPosition: 0.0,
            faderTarget: 0.0,
            faderTouched: false,
            encoderValue: 0.5,
            ringMask: 32,
            meterLevel: 0,
            lcdTop: "CH " + (idx + 1) + "   ",
            lcdBottom: "PAN 0  ",
            selectId: "strip." + (idx + 1) + ".select",
            soloId: "strip." + (idx + 1) + ".solo",
            muteId: "strip." + (idx + 1) + ".mute",
            selectPressed: false,
            selectLedOn: false,
            selectGreenLedOn: false,
            soloPressed: false,
            soloLedOn: false,
            mutePressed: false,
            muteLedOn: false,
            recArmLedOn: false
        }
    }

    function buttonById(btnId, fallbackLabel, fallbackAccent) {
        if (buttonList) {
            for (var i = 0; i < buttonList.length; ++i) {
                if (buttonList[i] && buttonList[i].id === btnId) {
                    return buttonList[i]
                }
            }
        }
        return {
            id: btnId,
            label: fallbackLabel || btnId,
            pressed: false,
            ledOn: false,
            accentHex: fallbackAccent || "#38BDF8"
        }
    }

    function emitSelect(controlId, label, val, meta) {
        if (controller && typeof controller.selectControl === "function") {
            controller.selectControl(controlId, label, val, meta)
        }
    }

    function emitButtonPress(btnId, label, pressed) {
        emitSelect(btnId, label, pressed ? 1.0 : 0.0, "Command|8 Native Button")
        if (controller && typeof controller.pressButton === "function") {
            controller.pressButton(btnId, pressed)
        }
    }

    component C8Button: Item {
        id: btn

        implicitWidth: 24
        implicitHeight: 24

        property string buttonId: ""
        property string label: ""
        property bool pressed: false
        property bool ledOn: false
        property color accentColor: "#38BDF8"
        property bool selected: false
        property int fontSize: 8
        property real cornerRadius: 3.5

        property bool _localDown: false
        readonly property bool isDown: pressed || _localDown

        Item {
            anchors.fill: parent
            scale: btn.isDown ? 0.94 : 1.0
            anchors.verticalCenterOffset: btn.isDown ? 0.8 : 0.0

            Behavior on scale {
                NumberAnimation { duration: 45; easing.type: Easing.OutQuad }
            }

            Rectangle {
                visible: btn.ledOn
                anchors.fill: parent
                anchors.margins: -2.2
                radius: btn.cornerRadius + 2
                color: btn.accentColor
                opacity: 0.30
            }

            Rectangle {
                anchors.fill: parent
                radius: btn.cornerRadius
                color: btn.ledOn ? Qt.rgba(btn.accentColor.r, btn.accentColor.g, btn.accentColor.b, 0.32) : "#343940"
                border.width: btn.selected ? 1.5 : 0.9
                border.color: btn.selected ? "#4A90FF" : (btn.ledOn ? btn.accentColor : "#525862")

                // Top status LED bar
                Rectangle {
                    anchors.top: parent.top
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.topMargin: 2.5
                    width: Math.min(parent.width - 8, 16)
                    height: 2.2
                    radius: 1.1
                    color: btn.ledOn ? btn.accentColor : "#1E2227"
                }

                Text {
                    anchors.centerIn: parent
                    anchors.verticalCenterOffset: 2
                    text: btn.label
                    color: btn.ledOn ? "#F8FAFC" : "#C4CBD4"
                    font.pixelSize: btn.fontSize
                    font.bold: true
                    elide: Text.ElideRight
                }
            }
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onPressed: function(mouse) {
                mouse.accepted = true
                btn._localDown = true
                root.emitButtonPress(btn.buttonId, btn.label, true)
            }
            onReleased: {
                if (btn._localDown) {
                    btn._localDown = false
                    root.emitButtonPress(btn.buttonId, btn.label, false)
                }
            }
            onCanceled: {
                if (btn._localDown) {
                    btn._localDown = false
                    root.emitButtonPress(btn.buttonId, btn.label, false)
                }
            }
        }
    }

    component C8EncoderKnob: Item {
        id: enc

        implicitWidth: 52
        implicitHeight: 52

        property int stripIndex: 0
        property real value: 0.5
        property int ringMask: 32
        property bool selected: false

        readonly property real clampedValue: Math.max(0.0, Math.min(1.0, isFinite(value) ? value : 0.5))
        readonly property real dialSize: Math.max(34, Math.min(width, height))

        Item {
            id: dialArea
            width: enc.dialSize
            height: enc.dialSize
            anchors.centerIn: parent

            Rectangle {
                anchors.fill: parent
                radius: width / 2
                color: "#171A1E"
                border.width: enc.selected ? 1.6 : 0.9
                border.color: enc.selected ? "#4A90FF" : "#2D323A"
            }

            // 11-segment Command|8 LED ring driven directly by 11-bit ringMask
            Repeater {
                model: 11
                delegate: Item {
                    id: seg
                    required property int index
                    readonly property bool lit: ((enc.ringMask >> index) & 1) !== 0
                    readonly property real angleDeg: -135.0 + (270.0 * index) / 10.0

                    width: dialArea.width
                    height: dialArea.height
                    rotation: angleDeg

                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: 2.2
                        width: 3.2
                        height: 5.5
                        radius: 1.2
                        color: seg.lit ? (index === 5 ? "#7CFF9B" : "#38BDF8") : "#282D34"
                    }
                }
            }

            // Matte slate endless encoder cap (Command|8 encoders have no push switch)
            Rectangle {
                anchors.centerIn: parent
                width: dialArea.width * 0.58
                height: width
                radius: width / 2
                border.width: 1
                border.color: "#555D69"

                gradient: Gradient {
                    GradientStop { position: 0.0; color: "#4A505A" }
                    GradientStop { position: 0.5; color: "#2D3239" }
                    GradientStop { position: 1.0; color: "#1A1D22" }
                }

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 4
                    width: 2
                    height: 6
                    radius: 1
                    color: "#B4BCC8"
                    opacity: 0.55
                    transformOrigin: Item.Bottom
                }
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.SizeVerCursor
                property real lastY: 0

                onPressed: function(mouse) {
                    mouse.accepted = true
                    lastY = mouse.y
                    root.emitSelect(
                        "encoder." + enc.stripIndex,
                        "CH " + (enc.stripIndex + 1) + " PAN",
                        enc.clampedValue,
                        "Command|8 Endless Encoder (11-LED Ring)")
                }
                onPositionChanged: function(mouse) {
                    if (!pressed) return
                    var dy = lastY - mouse.y
                    if (Math.abs(dy) >= 2) {
                        if (controller && typeof controller.nudgeEncoder === "function") {
                            controller.nudgeEncoder(enc.stripIndex, dy / 60.0)
                        }
                        lastY = mouse.y
                    }
                }
                onWheel: function(wheel) {
                    wheel.accepted = true
                    var steps = wheel.angleDelta.y !== 0 ? wheel.angleDelta.y : wheel.angleDelta.x
                    if (steps !== 0 && controller && typeof controller.nudgeEncoder === "function") {
                        controller.nudgeEncoder(enc.stripIndex, steps > 0 ? 0.1 : -0.1)
                    }
                }
            }
        }
    }

    component C8MotorFader: Item {
        id: fader

        implicitWidth: 56
        implicitHeight: 200

        property int stripIndex: 0
        property real position: 0.0
        property real targetPosition: 0.0
        property bool touched: false
        property bool selected: false

        property bool _dragging: false
        readonly property bool isTouched: touched || _dragging
        readonly property real clampedPos: Math.max(0.0, Math.min(1.0, isFinite(position) ? position : 0.0))
        readonly property real clampedTarget: Math.max(0.0, Math.min(1.0, isFinite(targetPosition) ? targetPosition : clampedPos))
        readonly property bool targetDiffers: Math.abs(clampedTarget - clampedPos) > 0.015

        Rectangle {
            anchors.fill: parent
            radius: 4
            color: root.faderBayColor
            border.width: fader.isTouched ? 1.5 : (fader.selected ? 1.4 : 0.8)
            border.color: fader.isTouched ? "#F59E0B" : (fader.selected ? "#4A90FF" : "#2D323A")
        }

        // Touch indicator badge
        Rectangle {
            id: touchBadge
            objectName: "faderTouchBadge"
            visible: fader.isTouched
            anchors.top: parent.top
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.topMargin: 3
            width: Math.min(parent.width - 8, 44)
            height: 13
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

        Item {
            id: trackZone
            anchors.fill: parent
            anchors.topMargin: 18
            anchors.bottomMargin: 18

            readonly property real capWidth: 26
            readonly property real capHeight: 34
            readonly property real topMargin: capHeight / 2 + 2
            readonly property real travel: Math.max(30, height - capHeight - 4)
            readonly property real slotX: width / 2

            function yForNorm(v) {
                return topMargin + travel * (1.0 - Math.max(0.0, Math.min(1.0, v)))
            }

            function normForY(my) {
                if (travel <= 0) return 0.0
                return Math.max(0.0, Math.min(1.0, 1.0 - ((my - topMargin) / travel)))
            }

            // dB scale tick marks
            Repeater {
                model: 11
                delegate: Item {
                    required property int index
                    y: Math.round(trackZone.topMargin + trackZone.travel * (index / 10.0))
                    width: trackZone.width
                    height: 1

                    Rectangle {
                        x: trackZone.slotX - 15
                        width: (index === 2) ? 10 : 7
                        height: (index === 2) ? 1.6 : 1
                        color: (index === 2) ? "#E2E8F0" : "#64748B"
                        opacity: (index === 2) ? 0.9 : 0.5
                    }
                    Rectangle {
                        x: trackZone.slotX + 5
                        width: (index === 2) ? 10 : 7
                        height: (index === 2) ? 1.6 : 1
                        color: (index === 2) ? "#E2E8F0" : "#64748B"
                        opacity: (index === 2) ? 0.9 : 0.5
                    }
                }
            }

            // Recessed felt slot
            Rectangle {
                x: trackZone.slotX - 2.2
                y: trackZone.topMargin - 5
                width: 4.4
                height: trackZone.travel + 10
                radius: 2
                color: "#090B0D"
                border.width: 0.7
                border.color: "#22262C"
            }

            // Software recall target marker
            Rectangle {
                visible: fader.targetDiffers
                x: trackZone.slotX - (trackZone.capWidth + 6) / 2
                y: trackZone.yForNorm(fader.clampedTarget) - 1.5
                width: trackZone.capWidth + 6
                height: 3
                radius: 1.5
                color: "#2DD4BF"
            }

            // Contoured Digidesign silver-grey motorized fader cap
            Rectangle {
                x: trackZone.slotX - trackZone.capWidth / 2
                y: trackZone.yForNorm(fader.clampedPos) - trackZone.capHeight / 2
                width: trackZone.capWidth
                height: trackZone.capHeight
                radius: 4
                border.width: 1
                border.color: fader.isTouched ? "#F59E0B" : "#7D8591"

                gradient: Gradient {
                    GradientStop { position: 0.00; color: "#C5CCD6" }
                    GradientStop { position: 0.45; color: "#8C94A0" }
                    GradientStop { position: 0.55; color: "#767E8A" }
                    GradientStop { position: 1.00; color: "#A4ACB8" }
                }

                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.leftMargin: 3
                    anchors.rightMargin: 3
                    height: 2
                    color: "#1B1F24"
                }
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.SizeVerCursor

                onPressed: function(mouse) {
                    mouse.accepted = true
                    fader._dragging = true
                    var norm = trackZone.normForY(mouse.y)
                    root.emitSelect(
                        "fader." + fader.stripIndex,
                        "CH " + (fader.stripIndex + 1),
                        norm,
                        "Command|8 100mm Motorized Fader (10-bit CC)")
                    if (controller && typeof controller.setFaderTouch === "function") {
                        controller.setFaderTouch(fader.stripIndex, true)
                    }
                    if (controller && typeof controller.setFader === "function") {
                        controller.setFader(fader.stripIndex, norm)
                    }
                }
                onPositionChanged: function(mouse) {
                    if (!pressed) return
                    var norm = trackZone.normForY(mouse.y)
                    if (controller && typeof controller.setFader === "function") {
                        controller.setFader(fader.stripIndex, norm)
                    }
                }
                onReleased: {
                    if (fader._dragging) {
                        fader._dragging = false
                        if (controller && typeof controller.setFaderTouch === "function") {
                            controller.setFaderTouch(fader.stripIndex, false)
                        }
                    }
                }
                onCanceled: {
                    if (fader._dragging) {
                        fader._dragging = false
                        if (controller && typeof controller.setFaderTouch === "function") {
                            controller.setFaderTouch(fader.stripIndex, false)
                        }
                    }
                }
            }
        }

        // Channel number footer
        Text {
            anchors.bottom: parent.bottom
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottomMargin: 3
            text: String(fader.stripIndex + 1)
            font.pixelSize: 10
            font.bold: true
            color: root.silkscreenLight
        }
    }

    // Scaled outer chassis container
    Item {
        id: chassisContainer
        width: root.naturalWidth
        height: root.naturalHeight
        anchors.centerIn: parent
        scale: root.panelScale

        // Metallic slate Digidesign Command|8 chassis
        Rectangle {
            anchors.fill: parent
            radius: 14
            border.width: 1.5
            border.color: "#4B515B"

            gradient: Gradient {
                GradientStop { position: 0.0; color: root.chassisTop }
                GradientStop { position: 0.5; color: root.chassisMid }
                GradientStop { position: 1.0; color: root.chassisLow }
            }
        }

        // Top Branding & Heartbeat Status Strip
        RowLayout {
            id: topBrandBar
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 14
            anchors.bottomMargin: 0
            height: 28
            spacing: 12

            Text {
                text: "DIGIDESIGN"
                color: "#9AA4B2"
                font.pixelSize: 11
                font.bold: true
                font.letterSpacing: 2.2
            }

            Text {
                text: "COMMAND|8"
                color: "#F1F5F9"
                font.pixelSize: 15
                font.bold: true
                font.letterSpacing: 1.5
            }

            Text {
                text: "8-CHANNEL MOTORIZED CONTROL SURFACE · NATIVE PORT 1"
                color: root.silkscreenMuted
                font.pixelSize: 10
                font.letterSpacing: 0.8
            }

            Item { Layout.fillWidth: true }

            // Online / Offline Heartbeat Status Pill (`90 00 7F`)
            Rectangle {
                id: onlineBadge
                objectName: "command8OnlineBadge"
                implicitHeight: 22
                implicitWidth: badgeRow.implicitWidth + 16
                radius: 11
                color: root.isOnline ? "#133522" : "#2D2514"
                border.width: 1
                border.color: root.isOnline ? "#22C55E" : "#F59E0B"

                RowLayout {
                    id: badgeRow
                    anchors.centerIn: parent
                    spacing: 6

                    Rectangle {
                        width: 7
                        height: 7
                        radius: 3.5
                        color: root.isOnline ? "#4ADE80" : "#FBBF24"
                    }

                    Text {
                        text: root.isOnline ? "ONLINE (90 00 7F)" : "OFFLINE"
                        color: root.isOnline ? "#86EFAC" : "#FDE68A"
                        font.family: root.monoFontFamily
                        font.pixelSize: 10
                        font.bold: true
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (controller && typeof controller.sendCommand8Heartbeat === "function") {
                            controller.sendCommand8Heartbeat()
                        }
                    }
                }
            }
        }

        // Main Split: Left 8-Strip Mixing Bay + Right Control/Transport Section
        RowLayout {
            anchors.top: topBrandBar.bottom
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 14
            anchors.topMargin: 10
            spacing: 14

            // === LEFT: 2x56 LCD Scribble Strip + 8 Channel Strips ===
            ColumnLayout {
                Layout.fillHeight: true
                Layout.fillWidth: false
                Layout.preferredWidth: 620
                Layout.minimumWidth: 620
                Layout.maximumWidth: 620
                spacing: 8

                // Authentic 2x56 Backlit Green LCD Scribble Strip
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 54
                    radius: 6
                    color: "#0C1811"
                    border.width: 1.5
                    border.color: "#434A54"

                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: 3
                        radius: 4
                        color: root.lcdBgColor
                        border.width: 1
                        border.color: "#1F4B30"

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 4
                            spacing: 4

                            Repeater {
                                model: 8
                                delegate: Rectangle {
                                    required property int index
                                    objectName: "command8LcdCell_" + index
                                    readonly property var s: root.stripAt(index)
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    radius: 2
                                    color: Qt.rgba(0, 0, 0, 0.18)

                                    ColumnLayout {
                                        anchors.fill: parent
                                        anchors.margins: 2
                                        spacing: 1

                                        Text {
                                            Layout.fillWidth: true
                                            horizontalAlignment: Text.AlignHCenter
                                            text: String(s.lcdTop || ("CH " + (index + 1)))
                                            color: root.lcdGlowText
                                            font.family: root.monoFontFamily
                                            font.pixelSize: 11
                                            font.bold: true
                                            elide: Text.ElideRight
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            horizontalAlignment: Text.AlignHCenter
                                            text: String(s.lcdBottom || "PAN 0")
                                            color: "#A7F3C0"
                                            font.family: root.monoFontFamily
                                            font.pixelSize: 10
                                            elide: Text.ElideRight
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                // 8 Channel Strips
                RowLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 6

                    Repeater {
                        model: 8
                        delegate: Rectangle {
                            id: stripCol
                            required property int index
                            readonly property var s: root.stripAt(index)

                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            radius: 6
                            color: "#262A30"
                            border.width: 1
                            border.color: "#383E47"

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 5
                                spacing: 5

                                // 6-Segment Horizontal Meter Bar
                                RowLayout {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 8
                                    spacing: 2

                                    Repeater {
                                        model: 6
                                        delegate: Rectangle {
                                            required property int index
                                            readonly property bool lit: Number(stripCol.s.meterLevel || 0) > index
                                            Layout.fillWidth: true
                                            Layout.fillHeight: true
                                            radius: 1.5
                                            color: lit
                                                ? (index >= 5 ? "#EF4444" : (index >= 3 ? "#FBBF24" : "#22C55E"))
                                                : "#181C20"
                                        }
                                    }
                                }

                                // 11-LED Ring Rotary Encoder
                                C8EncoderKnob {
                                    objectName: "command8Encoder_" + stripCol.index
                                    Layout.alignment: Qt.AlignHCenter
                                    Layout.preferredWidth: 52
                                    Layout.preferredHeight: 52
                                    stripIndex: stripCol.index
                                    value: Number(stripCol.s.encoderValue || 0.5)
                                    ringMask: Number(stripCol.s.ringMask || 32)
                                    selected: root.selectedControlId === ("encoder." + stripCol.index)
                                }

                                // Output-only Strip Status LEDs (Green Select + Red RecArm)
                                RowLayout {
                                    Layout.alignment: Qt.AlignHCenter
                                    spacing: 10

                                    Rectangle {
                                        width: 7
                                        height: 7
                                        radius: 3.5
                                        color: stripCol.s.selectGreenLedOn ? "#22C55E" : "#1B241E"
                                        border.width: 0.7
                                        border.color: "#3F4752"
                                    }
                                    Rectangle {
                                        width: 7
                                        height: 7
                                        radius: 3.5
                                        color: stripCol.s.recArmLedOn ? "#EF4444" : "#291A1C"
                                        border.width: 0.7
                                        border.color: "#3F4752"
                                    }
                                }

                                // SELECT button
                                C8Button {
                                    objectName: "command8Select_" + stripCol.index
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 24
                                    buttonId: String(stripCol.s.selectId)
                                    label: "SEL"
                                    pressed: Boolean(stripCol.s.selectPressed)
                                    ledOn: Boolean(stripCol.s.selectLedOn)
                                    accentColor: "#34D399"
                                    selected: root.selectedControlId === String(stripCol.s.selectId)
                                }

                                // SOLO & MUTE row
                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 4

                                    C8Button {
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: 24
                                        buttonId: String(stripCol.s.soloId)
                                        label: "S"
                                        pressed: Boolean(stripCol.s.soloPressed)
                                        ledOn: Boolean(stripCol.s.soloLedOn)
                                        accentColor: "#FBBF24"
                                        selected: root.selectedControlId === String(stripCol.s.soloId)
                                    }

                                    C8Button {
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: 24
                                        buttonId: String(stripCol.s.muteId)
                                        label: "M"
                                        pressed: Boolean(stripCol.s.mutePressed)
                                        ledOn: Boolean(stripCol.s.muteLedOn)
                                        accentColor: "#EF4444"
                                        selected: root.selectedControlId === String(stripCol.s.muteId)
                                    }
                                }

                                // 100mm Motorized Touch Fader
                                C8MotorFader {
                                    objectName: "command8Fader_" + stripCol.index
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    stripIndex: stripCol.index
                                    position: Number(stripCol.s.faderPosition || 0.0)
                                    targetPosition: Number(stripCol.s.faderTarget || 0.0)
                                    touched: Boolean(stripCol.s.faderTouched)
                                    selected: root.selectedControlId === ("fader." + stripCol.index)
                                }
                            }
                        }
                    }
                }
            }

            // === RIGHT: Master Mode, Utility, Function, Navigation & Transport Section ===
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredWidth: 278
                Layout.minimumWidth: 256
                Layout.fillHeight: true
                clip: true
                radius: 8
                color: "#25292F"
                border.width: 1
                border.color: "#3A4049"

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 6

                    // Section 1: Plug-In / Mode / Console Views
                    Text {
                        text: "MODE · PLUG-IN · VIEW"
                        color: root.silkscreenMuted
                        font.pixelSize: 9
                        font.bold: true
                        font.letterSpacing: 1.0
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 4
                        rowSpacing: 5
                        columnSpacing: 5

                        Repeater {
                            model: [
                                { id: "mode.pan", label: "PAN", accent: "#38BDF8" },
                                { id: "mode.send", label: "SEND", accent: "#38BDF8" },
                                { id: "mode.insert", label: "INSERT", accent: "#38BDF8" },
                                { id: "plugin.bypass", label: "BYPASS", accent: "#F59E0B" },
                                { id: "plugin.eq", label: "EQ", accent: "#38BDF8" },
                                { id: "plugin.dyn", label: "DYN", accent: "#38BDF8" },
                                { id: "page.prev", label: "PAGE <", accent: "#A78BFA" },
                                { id: "page.next", label: "PAGE >", accent: "#A78BFA" },
                                { id: "view.a", label: "VIEW A", accent: "#60A5FA" },
                                { id: "view.b", label: "VIEW B", accent: "#60A5FA" },
                                { id: "view.c", label: "VIEW C", accent: "#60A5FA" },
                                { id: "view.d", label: "VIEW D", accent: "#60A5FA" }
                            ]
                            delegate: C8Button {
                                required property var modelData
                                readonly property var st: root.buttonById(modelData.id, modelData.label, modelData.accent)
                                Layout.fillWidth: true
                                Layout.preferredHeight: 25
                                buttonId: modelData.id
                                label: modelData.label
                                pressed: Boolean(st.pressed)
                                ledOn: Boolean(st.ledOn)
                                accentColor: modelData.accent
                                selected: root.selectedControlId === modelData.id
                            }
                        }
                    }

                    // Section 2: Utility / Modifiers / Fader Modes
                    Text {
                        text: "UTILITY · MODIFIERS · FADER MODE"
                        color: root.silkscreenMuted
                        font.pixelSize: 9
                        font.bold: true
                        font.letterSpacing: 1.0
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 4
                        rowSpacing: 5
                        columnSpacing: 5

                        Repeater {
                            model: [
                                { id: "fader.flip", label: "FLIP", accent: "#F59E0B" },
                                { id: "fader.master_mode", label: "MASTER", accent: "#38BDF8" },
                                { id: "strip.rec_mode", label: "REC ARM", accent: "#EF4444" },
                                { id: "mode.standalone", label: "STD ALN", accent: "#38BDF8" },
                                { id: "mod.shift", label: "SHIFT", accent: "#F59E0B" },
                                { id: "mod.opt", label: "OPT", accent: "#F59E0B" },
                                { id: "mod.ctl", label: "CTL", accent: "#F59E0B" },
                                { id: "mod.cmd", label: "CMD", accent: "#F59E0B" },
                                { id: "ui.esc", label: "ESC", accent: "#94A3B8" },
                                { id: "ui.enter", label: "ENTER", accent: "#34D399" },
                                { id: "edit.undo", label: "UNDO", accent: "#F59E0B" },
                                { id: "ui.display_mode", label: "DISP", accent: "#34D399" }
                            ]
                            delegate: C8Button {
                                required property var modelData
                                readonly property var st: root.buttonById(modelData.id, modelData.label, modelData.accent)
                                Layout.fillWidth: true
                                Layout.preferredHeight: 25
                                buttonId: modelData.id
                                label: modelData.label
                                pressed: Boolean(st.pressed)
                                ledOn: Boolean(st.ledOn)
                                accentColor: modelData.accent
                                selected: root.selectedControlId === modelData.id
                            }
                        }
                    }

                    // Section 3: Function Keys & Navigation
                    Text {
                        text: "FUNCTION · BANK · NAVIGATION"
                        color: root.silkscreenMuted
                        font.pixelSize: 9
                        font.bold: true
                        font.letterSpacing: 1.0
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 5

                        Repeater {
                            model: [
                                { id: "func.f1", label: "F1" },
                                { id: "func.f2", label: "F2" },
                                { id: "func.f3", label: "F3" },
                                { id: "func.f4", label: "F4" },
                                { id: "func.f5", label: "F5" }
                            ]
                            delegate: C8Button {
                                required property var modelData
                                readonly property var st: root.buttonById(modelData.id, modelData.label, "#60A5FA")
                                Layout.fillWidth: true
                                Layout.preferredHeight: 24
                                buttonId: modelData.id
                                label: modelData.label
                                pressed: Boolean(st.pressed)
                                ledOn: Boolean(st.ledOn)
                                accentColor: "#60A5FA"
                                selected: root.selectedControlId === modelData.id
                            }
                        }
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 4
                        rowSpacing: 5
                        columnSpacing: 5

                        Repeater {
                            model: [
                                { id: "nav.bank", label: "BANK", accent: "#A78BFA" },
                                { id: "nav.nudge", label: "NUDGE", accent: "#A78BFA" },
                                { id: "nav.zoom", label: "ZOOM", accent: "#38BDF8" },
                                { id: "nav.mem_loc", label: "MEM", accent: "#A78BFA" },
                                { id: "nav.left", label: "◀", accent: "#CBD5E1" },
                                { id: "nav.up", label: "▲", accent: "#CBD5E1" },
                                { id: "nav.down", label: "▼", accent: "#CBD5E1" },
                                { id: "nav.right", label: "▶", accent: "#CBD5E1" }
                            ]
                            delegate: C8Button {
                                required property var modelData
                                readonly property var st: root.buttonById(modelData.id, modelData.label, modelData.accent)
                                Layout.fillWidth: true
                                Layout.preferredHeight: 24
                                buttonId: modelData.id
                                label: modelData.label
                                pressed: Boolean(st.pressed)
                                ledOn: Boolean(st.ledOn)
                                accentColor: modelData.accent
                                selected: root.selectedControlId === modelData.id
                            }
                        }
                    }

                    Item { Layout.fillHeight: true }

                    // Section 4: Window & Transport Bar
                    Text {
                        text: "TRANSPORT"
                        color: root.silkscreenMuted
                        font.pixelSize: 9
                        font.bold: true
                        font.letterSpacing: 1.0
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 5

                        Repeater {
                            model: [
                                { id: "win.mix", label: "MIX", accent: "#38BDF8" },
                                { id: "win.edit", label: "EDIT", accent: "#38BDF8" },
                                { id: "transport.loop_play", label: "LOOP", accent: "#34D399" },
                                { id: "transport.quick_punch", label: "PUNCH", accent: "#EF4444" }
                            ]
                            delegate: C8Button {
                                required property var modelData
                                readonly property var st: root.buttonById(modelData.id, modelData.label, modelData.accent)
                                Layout.fillWidth: true
                                Layout.preferredHeight: 24
                                buttonId: modelData.id
                                label: modelData.label
                                pressed: Boolean(st.pressed)
                                ledOn: Boolean(st.ledOn)
                                accentColor: modelData.accent
                                selected: root.selectedControlId === modelData.id
                            }
                        }
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 3
                        rowSpacing: 6
                        columnSpacing: 6

                        Repeater {
                            model: [
                                { id: "transport.rtz", label: "RTZ", accent: "#CBD5E1", objName: "command8RtzButton" },
                                { id: "transport.rew", label: "REW", accent: "#CBD5E1", objName: "command8RewButton" },
                                { id: "transport.fwd", label: "FWD", accent: "#CBD5E1", objName: "command8FwdButton" },
                                { id: "transport.stop", label: "STOP", accent: "#F59E0B", objName: "command8StopButton" },
                                { id: "transport.play", label: "PLAY", accent: "#22C55E", objName: "command8PlayButton" },
                                { id: "transport.rec", label: "REC", accent: "#EF4444", objName: "command8RecButton" }
                            ]
                            delegate: C8Button {
                                required property var modelData
                                objectName: modelData.objName
                                readonly property var st: root.buttonById(modelData.id, modelData.label, modelData.accent)
                                Layout.fillWidth: true
                                Layout.preferredHeight: 30
                                fontSize: 9
                                buttonId: modelData.id
                                label: modelData.label
                                pressed: Boolean(st.pressed)
                                ledOn: Boolean(st.ledOn)
                                accentColor: modelData.accent
                                selected: root.selectedControlId === modelData.id
                            }
                        }
                    }
                }
            }
        }
    }
}
