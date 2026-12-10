import QtQuick
import QtQuick.Layouts

Item {
    id: root

    property var controller: null

    readonly property real naturalWidth: 500
    readonly property real naturalHeight: 684
    implicitWidth: naturalWidth
    implicitHeight: naturalHeight

    readonly property real panelScale: (width > 0 && height > 0)
        ? Math.max(0.45, Math.min(1.25, Math.min((width - 12) / naturalWidth, (height - 12) / naturalHeight)))
        : 1.0

    readonly property var fpState: (controller && controller.faderPortState) ? controller.faderPortState : null
    readonly property real faderPosition: (fpState && fpState.faderPosition !== undefined) ? Number(fpState.faderPosition) : 0.5
    readonly property real faderTarget: (fpState && fpState.faderTarget !== undefined) ? Number(fpState.faderTarget) : faderPosition
    readonly property bool faderTouched: Boolean(fpState && fpState.faderTouched)
    readonly property real encoderValue: (fpState && fpState.encoderValue !== undefined) ? Number(fpState.encoderValue) : 0.5
    readonly property var buttonList: (fpState && fpState.buttons) ? fpState.buttons : []
    readonly property bool listenOnly: Boolean(controller && controller.listenOnly)
    readonly property bool motorRecallEnabled: Boolean(controller && controller.motorRecallEnabled)
    readonly property string selectedControlId: (controller && controller.selectedControlId) ? String(controller.selectedControlId) : ""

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

    Item {
        id: chassisContainer
        width: root.naturalWidth
        height: root.naturalHeight
        anchors.centerIn: parent
        scale: root.panelScale

        // Outer brushed dark slate enclosure
        Rectangle {
            id: chassis
            anchors.fill: parent
            radius: 20
            border.width: 2
            border.color: "#363B45"

            gradient: Gradient {
                GradientStop { position: 0.00; color: "#23262E" }
                GradientStop { position: 0.08; color: "#1A1D24" }
                GradientStop { position: 0.92; color: "#12151A" }
                GradientStop { position: 1.00; color: "#0D0F13" }
            }

            // Inner metallic bezel sheen
            Rectangle {
                anchors.fill: parent
                anchors.margins: 2
                radius: 18
                color: "transparent"
                border.width: 1
                border.color: "#2C313B"
            }

            // Hex chassis perimeter screws
            Repeater {
                model: [
                    { sx: 22, sy: 24 }, { sx: 478, sy: 24 },
                    { sx: 22, sy: 340 }, { sx: 478, sy: 340 },
                    { sx: 22, sy: 654 }, { sx: 478, sy: 654 }
                ]
                delegate: Rectangle {
                    required property var modelData
                    x: modelData.sx - 6
                    y: modelData.sy - 6
                    width: 12
                    height: 12
                    radius: 6
                    color: "#252932"
                    border.width: 1
                    border.color: "#3C424E"

                    Rectangle {
                        anchors.centerIn: parent
                        width: 5
                        height: 5
                        radius: 2.5
                        color: "#0C0E12"
                    }
                }
            }

            // Top Branding & Safety Bar
            Item {
                id: topBrandBar
                x: 42
                y: 22
                width: 416
                height: 62

                Column {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 2

                    Text {
                        text: "PreSonus"
                        font.pixelSize: 20
                        font.bold: true
                        font.italic: true
                        color: "#E8EDF5"
                    }
                    Text {
                        text: "FADERPORT v2  ·  Production Controller"
                        font.pixelSize: 10
                        font.bold: true
                        font.letterSpacing: 0.9
                        color: "#8E98A8"
                    }
                }

                // Mode & Safety Badges
                Row {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 6

                    Rectangle {
                        objectName: "faderPortListenOnlyBadge"
                        visible: root.listenOnly
                        width: 82
                        height: 20
                        radius: 4
                        color: "#3A260A"
                        border.width: 1
                        border.color: "#F59E0B"
                        Text {
                            anchors.centerIn: parent
                            text: "LISTEN ONLY"
                            font.pixelSize: 9
                            font.bold: true
                            font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
                            color: "#FBBF24"
                        }
                    }

                    Rectangle {
                        objectName: "faderPortMotorBadge"
                        width: 78
                        height: 20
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

            // Left Channel Strip: Metallic gray PreSonus fader plate + 100mm Motorized Fader
            Rectangle {
                id: faderPlate
                x: 40
                y: 102
                width: 92
                height: 520
                radius: 7
                border.width: 1
                border.color: "#727B86"

                gradient: Gradient {
                    GradientStop { position: 0.0; color: "#58606A" }
                    GradientStop { position: 1.0; color: "#434A53" }
                }

                // Top & bottom fader mounting screws
                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 8
                    width: 9
                    height: 9
                    radius: 4.5
                    color: "#22262E"
                    border.width: 1
                    border.color: "#7B8490"
                }
                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: parent.height - 17
                    width: 9
                    height: 9
                    radius: 4.5
                    color: "#22262E"
                    border.width: 1
                    border.color: "#7B8490"
                }

                MotorFaderControl {
                    id: mainFader
                    objectName: "faderPortFader"
                    anchors.fill: parent
                    anchors.topMargin: 20
                    anchors.bottomMargin: 20
                    anchors.leftMargin: 3
                    anchors.rightMargin: 3
                    showPlate: false
                    label: "CH 1"
                    position: root.faderPosition
                    targetPosition: root.faderTarget
                    touched: root.faderTouched
                    selected: root.selectedControlId === "fader.0" || root.selectedControlId === "fader"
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
            }

            // Right Control Matrix
            // Row 1: Channel buttons (Solo / Mute / Arm / SHIFT)
            Row {
                x: 158
                y: 102
                spacing: 12

                LedButtonControl {
                    objectName: "faderPortSoloButton"
                    width: 66; height: 46
                    label: root.buttonLabelFor("button.8", "Solo", ["solo"])
                    secondaryLabel: "Solo Clear"
                    rgbColor: root.buttonColor("button.8", "#FBBF24", ["solo"])
                    ledOn: root.buttonLedOn("button.8", ["solo"])
                    pressed: root.buttonPressed("button.8", ["solo"])
                    selected: root.selectedControlId === root.buttonIdFor("button.8", ["solo"])
                    onPressStateChanged: function(down) { root.emitButton("button.8", "Solo", ["solo"], down) }
                }
                LedButtonControl {
                    objectName: "faderPortMuteButton"
                    width: 66; height: 46
                    label: root.buttonLabelFor("button.16", "Mute", ["mute"])
                    secondaryLabel: "Mute Clear"
                    rgbColor: root.buttonColor("button.16", "#EF4444", ["mute"])
                    ledOn: root.buttonLedOn("button.16", ["mute"])
                    pressed: root.buttonPressed("button.16", ["mute"])
                    selected: root.selectedControlId === root.buttonIdFor("button.16", ["mute"])
                    onPressStateChanged: function(down) { root.emitButton("button.16", "Mute", ["mute"], down) }
                }
                LedButtonControl {
                    objectName: "faderPortArmButton"
                    width: 66; height: 46
                    label: root.buttonLabelFor("button.0", "Arm", ["arm"])
                    secondaryLabel: "Arm All"
                    rgbColor: root.buttonColor("button.0", "#EF4444", ["arm"])
                    ledOn: root.buttonLedOn("button.0", ["arm"])
                    pressed: root.buttonPressed("button.0", ["arm"])
                    selected: root.selectedControlId === root.buttonIdFor("button.0", ["arm"])
                    onPressStateChanged: function(down) { root.emitButton("button.0", "Arm", ["arm"], down) }
                }
                LedButtonControl {
                    objectName: "faderPortShiftButton"
                    width: 66; height: 46
                    label: root.buttonLabelFor("button.70", "SHIFT", ["shift"])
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
                x: 158
                y: 162
                spacing: 12

                LedButtonControl {
                    objectName: "faderPortBypassButton"
                    width: 66; height: 46
                    label: root.buttonLabelFor("button.3", "Bypass", ["bypass"])
                    secondaryLabel: "Bypass All"
                    rgbColor: root.buttonColor("button.3", "#38BDF8", ["bypass"])
                    ledOn: root.buttonLedOn("button.3", ["bypass"])
                    pressed: root.buttonPressed("button.3", ["bypass"])
                    selected: root.selectedControlId === root.buttonIdFor("button.3", ["bypass"])
                    onPressStateChanged: function(down) { root.emitButton("button.3", "Bypass", ["bypass"], down) }
                }
                LedButtonControl {
                    objectName: "faderPortTouchButton"
                    width: 66; height: 46
                    label: root.buttonLabelFor("button.77", "Touch", ["touch"])
                    secondaryLabel: "Latch"
                    rgbColor: root.buttonColor("button.77", "#F59E0B", ["touch"])
                    ledOn: root.buttonLedOn("button.77", ["touch"])
                    pressed: root.buttonPressed("button.77", ["touch"])
                    selected: root.selectedControlId === root.buttonIdFor("button.77", ["touch"])
                    onPressStateChanged: function(down) { root.emitButton("button.77", "Touch", ["touch"], down) }
                }
                LedButtonControl {
                    objectName: "faderPortWriteButton"
                    width: 66; height: 46
                    label: root.buttonLabelFor("button.75", "Write", ["write"])
                    secondaryLabel: "Trim"
                    rgbColor: root.buttonColor("button.75", "#EF4444", ["write"])
                    ledOn: root.buttonLedOn("button.75", ["write"])
                    pressed: root.buttonPressed("button.75", ["write"])
                    selected: root.selectedControlId === root.buttonIdFor("button.75", ["write"])
                    onPressStateChanged: function(down) { root.emitButton("button.75", "Write", ["write"], down) }
                }
                LedButtonControl {
                    objectName: "faderPortReadButton"
                    width: 66; height: 46
                    label: root.buttonLabelFor("button.74", "Read", ["read"])
                    secondaryLabel: "Off"
                    rgbColor: root.buttonColor("button.74", "#34D399", ["read"])
                    ledOn: root.buttonLedOn("button.74", ["read"])
                    pressed: root.buttonPressed("button.74", ["read"])
                    selected: root.selectedControlId === root.buttonIdFor("button.74", ["read"])
                    onPressStateChanged: function(down) { root.emitButton("button.74", "Read", ["read"], down) }
                }
            }

            // Middle Two-Tone Session Navigator Framed Block
            Rectangle {
                id: sessionNavBox
                x: 150
                y: 222
                width: 316
                height: 228
                radius: 8
                color: "#1B1F27"
                border.width: 1.2
                border.color: "#434B59"

                // Lower cool slate tone matching real PreSonus faceplate
                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    anchors.margins: 1
                    height: 122
                    radius: 7
                    color: "#4B535E"
                }

                // Upper Navigator Row: < Prev | Large Blue Push Encoder | Next >
                LedButtonControl {
                    objectName: "faderPortPrevButton"
                    x: 24
                    y: 24
                    width: 64
                    height: 46
                    label: "◀ " + root.buttonLabelFor("button.46", "Prev", ["prev"])
                    secondaryLabel: "Undo"
                    rgbColor: root.buttonColor("button.46", "#38BDF8", ["prev"])
                    ledOn: root.buttonLedOn("button.46", ["prev"])
                    pressed: root.buttonPressed("button.46", ["prev"])
                    selected: root.selectedControlId === root.buttonIdFor("button.46", ["prev"])
                    onPressStateChanged: function(down) { root.emitButton("button.46", "Prev", ["prev"], down) }
                }

                RotaryEncoderKnob {
                    id: navEncoder
                    objectName: "faderPortEncoder"
                    x: 117
                    y: 12
                    width: 82
                    height: 82
                    value: root.encoderValue
                    blueCap: true
                    showRing: false
                    pushable: true
                    pushed: root.buttonPressed("button.32", ["push", "encoderpush", "encoder"])
                    selected: root.selectedControlId === "encoder.0" || root.selectedControlId === "encoder"
                    onInteracted: root.emitSelect("encoder.0", "Pan/Param Encoder", root.encoderValue, "Push Detented Encoder")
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

                LedButtonControl {
                    objectName: "faderPortNextButton"
                    x: 228
                    y: 24
                    width: 64
                    height: 46
                    label: root.buttonLabelFor("button.47", "Next", ["next"]) + " ▶"
                    secondaryLabel: "Redo"
                    rgbColor: root.buttonColor("button.47", "#38BDF8", ["next"])
                    ledOn: root.buttonLedOn("button.47", ["next"])
                    pressed: root.buttonPressed("button.47", ["next"])
                    selected: root.selectedControlId === root.buttonIdFor("button.47", ["next"])
                    onPressStateChanged: function(down) { root.emitButton("button.47", "Next", ["next"], down) }
                }

                // Lower Navigator Row 1 (RGB capable): Link / Pan / Channel / Scroll
                Row {
                    x: 8
                    y: 114
                    spacing: 12

                    LedButtonControl {
                        width: 66; height: 46
                        label: root.buttonLabelFor("button.5", "Link", ["link"])
                        secondaryLabel: "Lock"
                        rgbColor: root.buttonColor("button.5", "#38BDF8", ["link"])
                        ledOn: root.buttonLedOn("button.5", ["link"])
                        pressed: root.buttonPressed("button.5", ["link"])
                        selected: root.selectedControlId === root.buttonIdFor("button.5", ["link"])
                        onPressStateChanged: function(down) { root.emitButton("button.5", "Link", ["link"], down) }
                    }
                    LedButtonControl {
                        width: 66; height: 46
                        label: root.buttonLabelFor("button.42", "Pan", ["pan"])
                        secondaryLabel: "Flip"
                        rgbColor: root.buttonColor("button.42", "#F59E0B", ["pan"])
                        ledOn: root.buttonLedOn("button.42", ["pan"])
                        pressed: root.buttonPressed("button.42", ["pan"])
                        selected: root.selectedControlId === root.buttonIdFor("button.42", ["pan"])
                        onPressStateChanged: function(down) { root.emitButton("button.42", "Pan", ["pan"], down) }
                    }
                    LedButtonControl {
                        width: 66; height: 46
                        label: root.buttonLabelFor("button.54", "Channel", ["channel"])
                        secondaryLabel: "Lock"
                        rgbColor: root.buttonColor("button.54", "#34D399", ["channel"])
                        ledOn: root.buttonLedOn("button.54", ["channel"])
                        pressed: root.buttonPressed("button.54", ["channel"])
                        selected: root.selectedControlId === root.buttonIdFor("button.54", ["channel"])
                        onPressStateChanged: function(down) { root.emitButton("button.54", "Channel", ["channel"], down) }
                    }
                    LedButtonControl {
                        width: 66; height: 46
                        label: root.buttonLabelFor("button.56", "Scroll", ["scroll"])
                        secondaryLabel: "Zoom"
                        rgbColor: root.buttonColor("button.56", "#A78BFA", ["scroll"])
                        ledOn: root.buttonLedOn("button.56", ["scroll"])
                        pressed: root.buttonPressed("button.56", ["scroll"])
                        selected: root.selectedControlId === root.buttonIdFor("button.56", ["scroll"])
                        onPressStateChanged: function(down) { root.emitButton("button.56", "Scroll", ["scroll"], down) }
                    }
                }

                // Lower Navigator Row 2: Master / Click / Section / Marker
                Row {
                    x: 8
                    y: 170
                    spacing: 12

                    LedButtonControl {
                        width: 66; height: 46
                        label: root.buttonLabelFor("button.58", "Master", ["master"])
                        secondaryLabel: "F1"
                        rgbColor: root.buttonColor("button.58", "#FBBF24", ["master"])
                        ledOn: root.buttonLedOn("button.58", ["master"])
                        pressed: root.buttonPressed("button.58", ["master"])
                        selected: root.selectedControlId === root.buttonIdFor("button.58", ["master"])
                        onPressStateChanged: function(down) { root.emitButton("button.58", "Master", ["master"], down) }
                    }
                    LedButtonControl {
                        width: 66; height: 46
                        label: root.buttonLabelFor("button.59", "Click", ["click"])
                        secondaryLabel: "F2"
                        rgbColor: root.buttonColor("button.59", "#34D399", ["click"])
                        ledOn: root.buttonLedOn("button.59", ["click"])
                        pressed: root.buttonPressed("button.59", ["click"])
                        selected: root.selectedControlId === root.buttonIdFor("button.59", ["click"])
                        onPressStateChanged: function(down) { root.emitButton("button.59", "Click", ["click"], down) }
                    }
                    LedButtonControl {
                        width: 66; height: 46
                        label: root.buttonLabelFor("button.60", "Section", ["section"])
                        secondaryLabel: "F3"
                        rgbColor: root.buttonColor("button.60", "#38BDF8", ["section"])
                        ledOn: root.buttonLedOn("button.60", ["section"])
                        pressed: root.buttonPressed("button.60", ["section"])
                        selected: root.selectedControlId === root.buttonIdFor("button.60", ["section"])
                        onPressStateChanged: function(down) { root.emitButton("button.60", "Section", ["section"], down) }
                    }
                    LedButtonControl {
                        width: 66; height: 46
                        label: root.buttonLabelFor("button.61", "Marker", ["marker"])
                        secondaryLabel: "F4"
                        rgbColor: root.buttonColor("button.61", "#38BDF8", ["marker"])
                        ledOn: root.buttonLedOn("button.61", ["marker"])
                        pressed: root.buttonPressed("button.61", ["marker"])
                        selected: root.selectedControlId === root.buttonIdFor("button.61", ["marker"])
                        onPressStateChanged: function(down) { root.emitButton("button.61", "Marker", ["marker"], down) }
                    }
                }
            }

            // Bottom Circular Transport Cluster (Loop, Rew, Fwd / Stop, large Play, Rec)
            Item {
                id: transportCluster
                x: 154
                y: 468
                width: 308
                height: 174

                // Top Transport Row: Loop / Rew / Fwd
                LedButtonControl {
                    objectName: "faderPortLoopButton"
                    x: 42; y: 6; width: 54; height: 54
                    circular: true
                    symbolText: "↻"
                    label: "Loop"
                    rgbColor: root.buttonColor("button.86", "#38BDF8", ["loop"])
                    ledOn: root.buttonLedOn("button.86", ["loop"])
                    pressed: root.buttonPressed("button.86", ["loop"])
                    selected: root.selectedControlId === root.buttonIdFor("button.86", ["loop"])
                    onPressStateChanged: function(down) { root.emitButton("button.86", "Loop", ["loop"], down) }
                }

                LedButtonControl {
                    objectName: "faderPortRewButton"
                    x: 126; y: 6; width: 54; height: 54
                    circular: true
                    symbolText: "◄◄"
                    label: "Rew"
                    rgbColor: root.buttonColor("button.91", "#34D399", ["rew", "rewind"])
                    ledOn: root.buttonLedOn("button.91", ["rew", "rewind"])
                    pressed: root.buttonPressed("button.91", ["rew", "rewind"])
                    selected: root.selectedControlId === root.buttonIdFor("button.91", ["rew", "rewind"])
                    onPressStateChanged: function(down) { root.emitButton("button.91", "Rew", ["rew", "rewind"], down) }
                }

                LedButtonControl {
                    objectName: "faderPortFwdButton"
                    x: 210; y: 6; width: 54; height: 54
                    circular: true
                    symbolText: "►►"
                    label: "Fwd"
                    rgbColor: root.buttonColor("button.92", "#34D399", ["fwd", "fastforward", "fastfwd"])
                    ledOn: root.buttonLedOn("button.92", ["fwd", "fastforward", "fastfwd"])
                    pressed: root.buttonPressed("button.92", ["fwd", "fastforward", "fastfwd"])
                    selected: root.selectedControlId === root.buttonIdFor("button.92", ["fwd", "fastforward", "fastfwd"])
                    onPressStateChanged: function(down) { root.emitButton("button.92", "Fwd", ["fwd", "fastforward", "fastfwd"], down) }
                }

                // RTZ silkscreen indicator below Rew & Fwd
                Text {
                    x: 154
                    y: 66
                    width: 82
                    horizontalAlignment: Text.AlignHCenter
                    text: "└─ RTZ ─┘"
                    font.pixelSize: 9
                    font.bold: true
                    font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
                    color: "#8E97A6"
                }

                // Bottom Transport Row: Stop / Large Play / Rec
                LedButtonControl {
                    objectName: "faderPortStopButton"
                    x: 14; y: 84; width: 56; height: 56
                    circular: true
                    symbolText: "■"
                    label: "Stop"
                    rgbColor: root.buttonColor("button.93", "#FBBF24", ["stop"])
                    ledOn: root.buttonLedOn("button.93", ["stop"])
                    pressed: root.buttonPressed("button.93", ["stop"])
                    selected: root.selectedControlId === root.buttonIdFor("button.93", ["stop"])
                    onPressStateChanged: function(down) { root.emitButton("button.93", "Stop", ["stop"], down) }
                }

                LedButtonControl {
                    objectName: "faderPortPlayButton"
                    x: 116; y: 88; width: 76; height: 76
                    circular: true
                    symbolText: "▶"
                    label: "Play"
                    rgbColor: root.buttonColor("button.94", "#34D399", ["play"])
                    ledOn: root.buttonLedOn("button.94", ["play"])
                    pressed: root.buttonPressed("button.94", ["play"])
                    selected: root.selectedControlId === root.buttonIdFor("button.94", ["play"])
                    onPressStateChanged: function(down) { root.emitButton("button.94", "Play", ["play"], down) }
                }

                LedButtonControl {
                    objectName: "faderPortRecButton"
                    x: 238; y: 84; width: 56; height: 56
                    circular: true
                    symbolText: "●"
                    label: "Rec"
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
