import QtQuick
import QtQuick.Layouts

Item {
    id: root

    property var controller: null

    readonly property real naturalWidth: 560
    readonly property real naturalHeight: 684
    implicitWidth: naturalWidth
    implicitHeight: naturalHeight

    readonly property real panelScale: (width > 0 && height > 0)
        ? Math.max(0.45, Math.min(1.25, Math.min((width - 12) / naturalWidth, (height - 12) / naturalHeight)))
        : 1.0

    readonly property var xtState: (controller && controller.xTouchOneState) ? controller.xTouchOneState : null
    readonly property real faderPosition: (xtState && xtState.faderPosition !== undefined) ? Number(xtState.faderPosition) : 0.5
    readonly property real faderTarget: (xtState && xtState.faderTarget !== undefined) ? Number(xtState.faderTarget) : faderPosition
    readonly property bool faderTouched: Boolean(xtState && xtState.faderTouched)
    readonly property int encoderRing: (xtState && xtState.encoderRing !== undefined) ? Math.max(0, Math.min(11, Math.round(Number(xtState.encoderRing)))) : 6
    readonly property real jogAngle: (xtState && xtState.jogAngle !== undefined) ? Number(xtState.jogAngle) : 0.0
    readonly property string sevenSegText: (xtState && xtState.sevenSegText !== undefined) ? String(xtState.sevenSegText) : "010000000000"
    readonly property string lcdTopLine: (xtState && xtState.lcdTopLine !== undefined) ? String(xtState.lcdTopLine) : "CH 01  "
    readonly property string lcdBottomLine: (xtState && xtState.lcdBottomLine !== undefined) ? String(xtState.lcdBottomLine) : "MAIN   "
    readonly property color lcdColor: (xtState && xtState.lcdColorHex && String(xtState.lcdColorHex).length >= 4) ? String(xtState.lcdColorHex) : "#38A3E8"
    readonly property int meterLevel: (xtState && xtState.meterLevel !== undefined) ? Math.max(0, Math.min(8, Math.round(Number(xtState.meterLevel)))) : 0
    readonly property var buttonList: (xtState && xtState.buttons) ? xtState.buttons : []
    readonly property bool listenOnly: Boolean(controller && controller.listenOnly)
    readonly property bool motorRecallEnabled: Boolean(controller && controller.motorRecallEnabled)
    readonly property string selectedControlId: (controller && controller.selectedControlId) ? String(controller.selectedControlId) : ""

    readonly property bool lcdUseLightText: (lcdColor.r * 0.299 + lcdColor.g * 0.587 + lcdColor.b * 0.114) < 0.45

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

    Item {
        id: chassisContainer
        width: root.naturalWidth
        height: root.naturalHeight
        anchors.centerIn: parent
        scale: root.panelScale

        // Behringer X-Touch One Gunmetal Chassis
        Rectangle {
            id: chassis
            anchors.fill: parent
            radius: 22
            border.width: 2
            border.color: "#4B525E"

            gradient: Gradient {
                GradientStop { position: 0.00; color: "#323740" }
                GradientStop { position: 0.06; color: "#262B33" }
                GradientStop { position: 0.94; color: "#20242B" }
                GradientStop { position: 1.00; color: "#15181D" }
            }

            // Recessed Chassis Wells
            Rectangle { x: 18; y: 54; width: 118; height: 162; radius: 7; color: "#171A20"; border.width: 1; border.color: "#101217" }
            Rectangle { x: 146; y: 54; width: 396; height: 92; radius: 7; color: "#171A20"; border.width: 1; border.color: "#101217" }
            Rectangle { x: 146; y: 154; width: 396; height: 62; radius: 7; color: "#171A20"; border.width: 1; border.color: "#101217" }
            Rectangle { x: 146; y: 224; width: 396; height: 62; radius: 7; color: "#171A20"; border.width: 1; border.color: "#101217" }
            Rectangle { x: 146; y: 294; width: 396; height: 112; radius: 7; color: "#171A20"; border.width: 1; border.color: "#101217" }
            Rectangle { x: 18; y: 224; width: 118; height: 434; radius: 7; color: "#171A20"; border.width: 1; border.color: "#101217" }

            // Header Branding & Safety Status
            Item {
                x: 20
                y: 14
                width: 520
                height: 32

                Row {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 8

                    Text {
                        text: "X-TOUCH ONE"
                        font.pixelSize: 16
                        font.bold: true
                        font.letterSpacing: 1.4
                        color: "#E5EAF2"
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: "UNIVERSAL CONTROL SURFACE"
                        font.pixelSize: 9
                        font.bold: true
                        font.letterSpacing: 1.2
                        color: "#8D96A6"
                    }
                }

                Row {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 6

                    Rectangle {
                        visible: root.listenOnly
                        width: 78
                        height: 19
                        radius: 4
                        color: "#3A260A"
                        border.width: 1
                        border.color: "#F59E0B"
                        Text {
                            anchors.centerIn: parent
                            text: "LISTEN ONLY"
                            font.pixelSize: 8
                            font.bold: true
                            font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
                            color: "#FBBF24"
                        }
                    }

                    Rectangle {
                        width: 76
                        height: 19
                        radius: 4
                        color: root.motorRecallEnabled ? "#0C2D3D" : "#1D2129"
                        border.width: 1
                        border.color: root.motorRecallEnabled ? "#38BDF8" : "#3A404D"
                        Text {
                            anchors.centerIn: parent
                            text: root.motorRecallEnabled ? "MOTOR ARMED" : "MOTOR SAFE"
                            font.pixelSize: 8
                            font.bold: true
                            font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
                            color: root.motorRecallEnabled ? "#38BDF8" : "#8F99A8"
                        }
                    }
                }
            }

            // Top-Left: V-Pot Push Encoder with 11-segment Amber LED Ring
            RotaryEncoderKnob {
                id: vPotEncoder
                objectName: "xTouchOneEncoder"
                x: 37
                y: 62
                width: 80
                height: 80
                segmentCount: 11
                ringValue: root.encoderRing
                value: root.encoderRing / 11.0
                ringMode: "fan"
                ledColor: "#FFA62B"
                pushable: true
                pushed: root.buttonPressed("button.32", ["encoder push", "encoderpush"])
                selected: root.selectedControlId === "encoder.0" || root.selectedControlId === "encoder"
                onInteracted: root.emitSelect("encoder.0", "V-Pot Encoder", root.encoderRing / 11.0, "11-LED Ring Push Encoder")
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

            // Top-Left Below Encoder: 2-line Colored RGB Scribble Strip LCD
            Rectangle {
                id: scribbleLcd
                objectName: "xTouchOneLcd"
                x: 28
                y: 152
                width: 98
                height: 54
                radius: 4
                color: root.lcdColor
                border.width: root.selectedControlId === "lcd" ? 2 : 1.2
                border.color: root.selectedControlId === "lcd" ? "#38BDF8" : "#0C0E12"

                // Subtle LCD glass highlight
                Rectangle {
                    anchors.fill: parent
                    radius: 3
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: "#28000000" }
                        GradientStop { position: 0.45; color: "#00000000" }
                        GradientStop { position: 1.0; color: "#18FFFFFF" }
                    }
                }

                Column {
                    anchors.fill: parent
                    anchors.margins: 4
                    spacing: 2

                    Text {
                        width: parent.width
                        height: 21
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        text: root.lcdTopLine.substring(0, 7)
                        font.pixelSize: 13
                        font.bold: true
                        font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
                        color: root.lcdUseLightText ? "#F2F6FA" : "#111419"
                    }

                    Rectangle {
                        width: parent.width
                        height: 1
                        color: root.lcdUseLightText ? "#44FFFFFF" : "#33000000"
                    }

                    Text {
                        width: parent.width
                        height: 21
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        text: root.lcdBottomLine.substring(0, 7)
                        font.pixelSize: 13
                        font.bold: true
                        font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
                        color: root.lcdUseLightText ? "#E6EEF7" : "#15191F"
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: root.emitSelect("lcd", "Scribble Strip LCD", 0.0, root.lcdTopLine + " / " + root.lcdBottomLine)
                }
            }

            // Top-Right: 12-Digit 7-Segment Timecode & Assignment Display
            Item {
                x: 154
                y: 60
                width: 380
                height: 80

                // Upper timecode field silkscreen
                Row {
                    x: 84
                    y: 0
                    spacing: 4
                    Text { width: 78; horizontalAlignment: Text.AlignHCenter; text: "HOURS"; font.pixelSize: 8; font.bold: true; color: "#8C95A4" }
                    Text { width: 58; horizontalAlignment: Text.AlignHCenter; text: "MINUTES"; font.pixelSize: 8; font.bold: true; color: "#8C95A4" }
                    Text { width: 62; horizontalAlignment: Text.AlignHCenter; text: "SECONDS"; font.pixelSize: 8; font.bold: true; color: "#8C95A4" }
                    Text { width: 82; horizontalAlignment: Text.AlignHCenter; text: "FRAMES"; font.pixelSize: 8; font.bold: true; color: "#8C95A4" }
                }

                SevenSegmentDisplay {
                    id: timecodeDisplay
                    objectName: "xTouchOneSevenSeg"
                    x: 0
                    y: 14
                    width: 380
                    height: 46
                    digitCount: 12
                    text: root.sevenSegText
                    segmentColor: "#FFA62B"
                    glassColor: "#1A1004"
                    showAssignmentSplit: true
                    selected: root.selectedControlId === "segments"

                    MouseArea {
                        anchors.fill: parent
                        onClicked: root.emitSelect("segments", "Timecode Display", 0.0, root.sevenSegText)
                    }
                }

                // Lower BARS / BEATS / SUB / TICKS silkscreen pills
                Row {
                    x: 6
                    y: 64
                    spacing: 6
                    Rectangle {
                        width: 64; height: 12; radius: 2; color: "#6D7480"
                        Text { anchors.centerIn: parent; text: "ASSIGNMENT"; font.pixelSize: 7; font.bold: true; color: "#12151B" }
                    }
                    Item { width: 8; height: 12 }
                    Rectangle {
                        width: 72; height: 12; radius: 2; color: "#6D7480"
                        Text { anchors.centerIn: parent; text: "BARS"; font.pixelSize: 7; font.bold: true; color: "#12151B" }
                    }
                    Rectangle {
                        width: 56; height: 12; radius: 2; color: "#6D7480"
                        Text { anchors.centerIn: parent; text: "BEATS"; font.pixelSize: 7; font.bold: true; color: "#12151B" }
                    }
                    Rectangle {
                        width: 66; height: 12; radius: 2; color: "#6D7480"
                        Text { anchors.centerIn: parent; text: "SUB DIV"; font.pixelSize: 7; font.bold: true; color: "#12151B" }
                    }
                    Rectangle {
                        width: 74; height: 12; radius: 2; color: "#6D7480"
                        Text { anchors.centerIn: parent; text: "TICKS"; font.pixelSize: 7; font.bold: true; color: "#12151B" }
                    }
                }
            }

            // Left Channel Strip: Motorized Fader + 8-segment Vertical LED Peak Meter
            Item {
                x: 20
                y: 230
                width: 114
                height: 422

                MotorFaderControl {
                    id: xtoFader
                    objectName: "xTouchOneFader"
                    x: 0
                    y: 4
                    width: 82
                    height: 412
                    showPlate: false
                    label: "CH 1"
                    position: root.faderPosition
                    targetPosition: root.faderTarget
                    touched: root.faderTouched
                    selected: root.selectedControlId === "fader.0" || root.selectedControlId === "fader"
                    onInteracted: root.emitSelect("fader.0", "Motor Fader", root.faderPosition, "100mm Motorized Fader")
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

                // 8-segment vertical LED peak meter
                Item {
                    id: peakMeter
                    objectName: "xTouchOneMeter"
                    x: 84
                    y: 52
                    width: 28
                    height: 168

                    Text {
                        anchors.top: parent.top
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "CLIP"
                        font.pixelSize: 7
                        font.bold: true
                        font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
                        color: root.meterLevel >= 8 ? "#EF4444" : "#8A94A3"
                    }

                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: 14
                        width: 14
                        height: 138
                        radius: 7
                        color: "#0C0E12"
                        border.width: 1
                        border.color: "#292E38"

                        Column {
                            anchors.centerIn: parent
                            spacing: 6

                            Repeater {
                                model: 8
                                delegate: Item {
                                    required property int index
                                    readonly property int segLevel: 8 - index
                                    readonly property bool lit: root.meterLevel >= segLevel
                                    readonly property color segColor: segLevel === 8 ? "#EF4444" : (segLevel >= 6 ? "#FFA62B" : "#34D399")
                                    width: 8
                                    height: 10

                                    Rectangle {
                                        visible: lit
                                        anchors.fill: parent
                                        anchors.margins: -2
                                        radius: 4
                                        color: segColor
                                        opacity: 0.40
                                    }

                                    Rectangle {
                                        anchors.fill: parent
                                        radius: 3
                                        color: lit ? segColor : Qt.rgba(segColor.r, segColor.g, segColor.b, 0.16)
                                    }
                                }
                            }
                        }
                    }

                    Text {
                        anchors.bottom: parent.bottom
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "SIG"
                        font.pixelSize: 7
                        font.bold: true
                        font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
                        color: root.meterLevel >= 1 ? "#34D399" : "#8A94A3"
                    }
                }
            }

            // Right Control Deck Row 1: CHANNEL (BPM/TIME, MASTER, SELECT, MUTE, SOLO, REC)
            Text { x: 156; y: 157; text: "CHANNEL"; font.pixelSize: 9; font.bold: true; font.letterSpacing: 0.8; color: "#8F99A8" }
            Row {
                x: 156
                y: 171
                spacing: 8

                Repeater {
                    model: [
                        { id: "button.53", label: "BPM", aliases: ["bpm/time", "bpm"], color: "#FFA62B" },
                        { id: "button.50", label: "MASTER", aliases: ["master"], color: "#FFA62B" },
                        { id: "button.24", label: "SELECT", aliases: ["select"], color: "#34D399" },
                        { id: "button.16", label: "MUTE", aliases: ["mute"], color: "#EF4444" },
                        { id: "button.8",  label: "SOLO", aliases: ["solo"], color: "#FFA62B" },
                        { id: "button.0",  label: "REC", aliases: ["rec"], color: "#EF4444" }
                    ]
                    delegate: LedButtonControl {
                        required property var modelData
                        objectName: "xTouchOne_" + modelData.label
                        width: 56; height: 36
                        compact: true
                        label: root.buttonLabelFor(modelData.id, modelData.label, modelData.aliases)
                        rgbColor: modelData.color
                        ledOn: root.buttonLedOn(modelData.id, modelData.aliases)
                        pressed: root.buttonPressed(modelData.id, modelData.aliases)
                        selected: root.selectedControlId === root.buttonIdFor(modelData.id, modelData.aliases)
                        onPressStateChanged: function(down) { root.emitButton(modelData.id, modelData.label, modelData.aliases, down) }
                    }
                }
            }

            // Right Control Deck Row 2: FUNCTION (F1..F6)
            Text { x: 156; y: 227; text: "FUNCTION"; font.pixelSize: 9; font.bold: true; font.letterSpacing: 0.8; color: "#8F99A8" }
            Row {
                x: 156
                y: 241
                spacing: 8

                Repeater {
                    model: [
                        { id: "button.54", label: "F1", aliases: ["f1"] },
                        { id: "button.55", label: "F2", aliases: ["f2"] },
                        { id: "button.56", label: "F3", aliases: ["f3"] },
                        { id: "button.57", label: "F4", aliases: ["f4"] },
                        { id: "button.58", label: "F5", aliases: ["f5"] },
                        { id: "button.59", label: "F6", aliases: ["f6"] }
                    ]
                    delegate: LedButtonControl {
                        required property var modelData
                        width: 56; height: 36
                        compact: true
                        label: root.buttonLabelFor(modelData.id, modelData.label, modelData.aliases)
                        rgbColor: "#FFA62B"
                        ledOn: root.buttonLedOn(modelData.id, modelData.aliases)
                        pressed: root.buttonPressed(modelData.id, modelData.aliases)
                        selected: root.selectedControlId === root.buttonIdFor(modelData.id, modelData.aliases)
                        onPressStateChanged: function(down) { root.emitButton(modelData.id, modelData.label, modelData.aliases, down) }
                    }
                }
            }

            // Right Control Deck Row 3: UTILITY / AUTOMATION / TRANSPORT MODES + TRANSPORT
            Text { x: 156; y: 297; text: "AUTOMATION · UTILITY · TRANSPORT"; font.pixelSize: 9; font.bold: true; font.letterSpacing: 0.8; color: "#8F99A8" }
            Row {
                x: 156
                y: 311
                spacing: 6

                Repeater {
                    model: [
                        { id: "button.84", label: "MARKER", aliases: ["marker"], color: "#FFA62B" },
                        { id: "button.85", label: "NUDGE", aliases: ["nudge"], color: "#FFA62B" },
                        { id: "button.86", label: "CYCLE", aliases: ["cycle"], color: "#38BDF8" },
                        { id: "button.87", label: "DROP", aliases: ["drop"], color: "#EF4444" },
                        { id: "button.88", label: "REPL", aliases: ["replace"], color: "#FFA62B" },
                        { id: "button.89", label: "CLICK", aliases: ["click"], color: "#34D399" },
                        { id: "button.90", label: "G.SOLO", aliases: ["global solo", "gsolo"], color: "#FFA62B" }
                    ]
                    delegate: LedButtonControl {
                        required property var modelData
                        width: 49; height: 32
                        compact: true
                        label: modelData.label
                        rgbColor: modelData.color
                        ledOn: root.buttonLedOn(modelData.id, modelData.aliases)
                        pressed: root.buttonPressed(modelData.id, modelData.aliases)
                        selected: root.selectedControlId === root.buttonIdFor(modelData.id, modelData.aliases)
                        onPressStateChanged: function(down) { root.emitButton(modelData.id, modelData.label, modelData.aliases, down) }
                    }
                }
            }

            // Transport 5 wide illuminated keys (REW, FWD, STOP, PLAY, RECORD)
            Row {
                x: 156
                y: 353
                spacing: 9

                Repeater {
                    model: [
                        { id: "button.91", label: "REW", sym: "◄◄", aliases: ["rew", "rewind"], color: "#F1F5F9" },
                        { id: "button.92", label: "FWD", sym: "►►", aliases: ["fwd", "fastforward", "ff"], color: "#F1F5F9" },
                        { id: "button.93", label: "STOP", sym: "■", aliases: ["stop"], color: "#FFA62B" },
                        { id: "button.94", label: "PLAY", sym: "▶", aliases: ["play"], color: "#34D399" },
                        { id: "button.95", label: "RECORD", sym: "●", aliases: ["record", "rec"], color: "#EF4444" }
                    ]
                    delegate: LedButtonControl {
                        required property var modelData
                        objectName: "xTouchOne_" + modelData.label
                        width: 68; height: 42
                        darkCap: true
                        symbolText: modelData.sym
                        label: modelData.label
                        rgbColor: modelData.color
                        ledOn: root.buttonLedOn(modelData.id, modelData.aliases)
                        pressed: root.buttonPressed(modelData.id, modelData.aliases)
                        selected: root.selectedControlId === root.buttonIdFor(modelData.id, modelData.aliases)
                        onPressStateChanged: function(down) { root.emitButton(modelData.id, modelData.label, modelData.aliases, down) }
                    }
                }
            }

            // Lower-Left: Fader Bank / Channel + Directional Cursor Cross
            Item {
                x: 152
                y: 416
                width: 152
                height: 242

                Text {
                    x: 0; y: 0; width: 144; horizontalAlignment: Text.AlignHCenter
                    text: "FADER BANK"
                    font.pixelSize: 8; font.bold: true; color: "#8C95A4"
                }
                Row {
                    x: 14; y: 14; spacing: 18
                    LedButtonControl {
                        width: 48; height: 28; compact: true; label: "◀ BNK"
                        rgbColor: "#F1F5F9"
                        ledOn: root.buttonLedOn("button.46", ["bank <", "bankleft"])
                        pressed: root.buttonPressed("button.46", ["bank <", "bankleft"])
                        onPressStateChanged: function(down) { root.emitButton("button.46", "BANK <", ["bank <", "bankleft"], down) }
                    }
                    LedButtonControl {
                        width: 48; height: 28; compact: true; label: "BNK ▶"
                        rgbColor: "#F1F5F9"
                        ledOn: root.buttonLedOn("button.47", ["bank >", "bankright"])
                        pressed: root.buttonPressed("button.47", ["bank >", "bankright"])
                        onPressStateChanged: function(down) { root.emitButton("button.47", "BANK >", ["bank >", "bankright"], down) }
                    }
                }

                Text {
                    x: 0; y: 48; width: 144; horizontalAlignment: Text.AlignHCenter
                    text: "CHANNEL"
                    font.pixelSize: 8; font.bold: true; color: "#8C95A4"
                }
                Row {
                    x: 14; y: 62; spacing: 18
                    LedButtonControl {
                        width: 48; height: 28; compact: true; label: "◀ CH"
                        rgbColor: "#F1F5F9"
                        ledOn: root.buttonLedOn("button.48", ["ch <", "channelleft"])
                        pressed: root.buttonPressed("button.48", ["ch <", "channelleft"])
                        onPressStateChanged: function(down) { root.emitButton("button.48", "CH <", ["ch <", "channelleft"], down) }
                    }
                    LedButtonControl {
                        width: 48; height: 28; compact: true; label: "CH ▶"
                        rgbColor: "#F1F5F9"
                        ledOn: root.buttonLedOn("button.49", ["ch >", "channelright"])
                        pressed: root.buttonPressed("button.49", ["ch >", "channelright"])
                        onPressStateChanged: function(down) { root.emitButton("button.49", "CH >", ["ch >", "channelright"], down) }
                    }
                }

                // Directional Cursor Cross (UP / LEFT / ZOOM / RIGHT / DOWN)
                Item {
                    x: 8
                    y: 108
                    width: 130
                    height: 130

                    Rectangle {
                        anchors.centerIn: parent
                        width: 96
                        height: 96
                        radius: 48
                        color: "transparent"
                        border.width: 1.2
                        border.color: "#525A68"
                    }

                    LedButtonControl {
                        x: 47; y: 4; width: 36; height: 36; compact: true; symbolText: "▲"; label: "UP"
                        rgbColor: "#38BDF8"
                        ledOn: root.buttonLedOn("button.96", ["up"])
                        pressed: root.buttonPressed("button.96", ["up"])
                        onPressStateChanged: function(down) { root.emitButton("button.96", "UP", ["up"], down) }
                    }
                    LedButtonControl {
                        x: 4; y: 47; width: 36; height: 36; compact: true; symbolText: "◀"; label: "LEFT"
                        rgbColor: "#38BDF8"
                        ledOn: root.buttonLedOn("button.98", ["left"])
                        pressed: root.buttonPressed("button.98", ["left"])
                        onPressStateChanged: function(down) { root.emitButton("button.98", "LEFT", ["left"], down) }
                    }
                    LedButtonControl {
                        x: 47; y: 47; width: 36; height: 36; compact: true; label: "ZOOM"
                        rgbColor: "#38BDF8"
                        ledOn: root.buttonLedOn("button.100", ["zoom"])
                        pressed: root.buttonPressed("button.100", ["zoom"])
                        onPressStateChanged: function(down) { root.emitButton("button.100", "ZOOM", ["zoom"], down) }
                    }
                    LedButtonControl {
                        x: 90; y: 47; width: 36; height: 36; compact: true; symbolText: "▶"; label: "RIGHT"
                        rgbColor: "#38BDF8"
                        ledOn: root.buttonLedOn("button.99", ["right"])
                        pressed: root.buttonPressed("button.99", ["right"])
                        onPressStateChanged: function(down) { root.emitButton("button.99", "RIGHT", ["right"], down) }
                    }
                    LedButtonControl {
                        x: 47; y: 90; width: 36; height: 36; compact: true; symbolText: "▼"; label: "DOWN"
                        rgbColor: "#38BDF8"
                        ledOn: root.buttonLedOn("button.97", ["down"])
                        pressed: root.buttonPressed("button.97", ["down"])
                        onPressStateChanged: function(down) { root.emitButton("button.97", "DOWN", ["down"], down) }
                    }
                }
            }

            // SCRUB key above Jog Wheel
            LedButtonControl {
                objectName: "xTouchOneScrubButton"
                x: 482
                y: 416
                width: 56
                height: 34
                compact: true
                label: "SCRUB"
                rgbColor: "#EF4444"
                ledOn: root.buttonLedOn("button.101", ["scrub"])
                pressed: root.buttonPressed("button.101", ["scrub"])
                selected: root.selectedControlId === root.buttonIdFor("button.101", ["scrub"])
                onPressStateChanged: function(down) { root.emitButton("button.101", "SCRUB", ["scrub"], down) }
            }

            // Large Interactive Jog Wheel with rotating finger dimple
            Item {
                id: jogWheel
                objectName: "xTouchOneJogWheel"
                x: 318
                y: 454
                width: 204
                height: 204

                // Deep recessed outer well
                Rectangle {
                    anchors.fill: parent
                    radius: width / 2
                    color: "#0E1014"
                    border.width: root.selectedControlId === "jog" ? 2 : 1.5
                    border.color: root.selectedControlId === "jog" ? "#38BDF8" : "#2D333E"
                }

                // Brushed aluminum rim
                Rectangle {
                    anchors.fill: parent
                    anchors.margins: 8
                    radius: width / 2
                    border.width: 2
                    border.color: "#A4AEBC"
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: "#77808E" }
                        GradientStop { position: 0.3; color: "#BCC4D0" }
                        GradientStop { position: 0.7; color: "#505763" }
                        GradientStop { position: 1.0; color: "#8C95A3" }
                    }
                }

                // Illuminated white halo ring
                Rectangle {
                    anchors.fill: parent
                    anchors.margins: 15
                    radius: width / 2
                    color: "transparent"
                    border.width: 3
                    border.color: "#E8F0FA"
                    opacity: 0.85
                }

                // Dark matte central platter
                Rectangle {
                    anchors.fill: parent
                    anchors.margins: 21
                    radius: width / 2
                    border.width: 1
                    border.color: "#5E6673"
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: "#2D323B" }
                        GradientStop { position: 0.5; color: "#1E2229" }
                        GradientStop { position: 1.0; color: "#13161B" }
                    }
                }

                // Rotating Finger Dimple & Index Tick
                Item {
                    id: jogRotor
                    anchors.fill: parent
                    rotation: root.jogAngle

                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: 36
                        width: 42
                        height: 42
                        radius: 21
                        border.width: 1
                        border.color: "#090B0E"
                        gradient: Gradient {
                            GradientStop { position: 0.0; color: "#14171D" }
                            GradientStop { position: 1.0; color: "#383F4B" }
                        }
                    }

                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: 23
                        width: 4
                        height: 8
                        radius: 2
                        color: "#38BDF8"
                    }
                }

                Text {
                    anchors.centerIn: parent
                    anchors.verticalCenterOffset: 24
                    text: "JOG / SHUTTLE"
                    font.pixelSize: 8
                    font.bold: true
                    font.letterSpacing: 1.0
                    color: "#6C7585"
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
}
