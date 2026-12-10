import QtQuick
import QtQuick.Layouts

Item {
    id: root

    property var controller: null

    readonly property real naturalWidth: 940
    readonly property real naturalHeight: 420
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
        return { index: pos, label: "ENC " + (pos + 1), value: 0.5, ringStyle: "fan" }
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

    Item {
        id: chassisContainer
        width: root.naturalWidth
        height: root.naturalHeight
        anchors.centerIn: parent
        transformOrigin: Item.Center
        scale: root.panelScale

        // Refined Matte-Black Behringer X-Touch Compact Mixing Console Chassis
        Rectangle {
            id: chassis
            anchors.fill: parent
            radius: 16
            border.width: 2
            border.color: "#383F4B"

            gradient: Gradient {
                GradientStop { position: 0.00; color: "#20242C" }
                GradientStop { position: 0.12; color: "#171A21" }
                GradientStop { position: 1.00; color: "#0E1015" }
            }

            // Corner Hex Chassis Screws
            Repeater {
                model: [
                    { sx: 11, sy: 11 }, { sx: 929, sy: 11 },
                    { sx: 11, sy: 409 }, { sx: 929, sy: 409 }
                ]
                delegate: Rectangle {
                    required property var modelData
                    x: modelData.sx - 4.5
                    y: modelData.sy - 4.5
                    width: 9
                    height: 9
                    radius: 4.5
                    color: "#242932"
                    border.width: 1
                    border.color: "#3D4553"

                    Rectangle {
                        anchors.centerIn: parent
                        width: 3.5
                        height: 3.5
                        radius: 1.75
                        color: "#090B0E"
                    }
                }
            }

            // Clean Hardware Header: Branding, Layer A/B Selector, and Genuine LAYER MISMATCH Warning
            Item {
                id: headerBar
                x: 20
                y: 7
                width: root.naturalWidth - 40
                height: 32

                Row {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 10

                    Text {
                        text: "X-TOUCH COMPACT"
                        font.pixelSize: 17
                        font.bold: true
                        font.letterSpacing: 1.7
                        color: "#F0F4FA"
                    }

                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        width: 152
                        height: 20
                        radius: 10
                        color: "#19222E"
                        border.width: 1
                        border.color: "#314258"
                        Text {
                            anchors.centerIn: parent
                            text: "9-FADER MIDI CONSOLE"
                            font.pixelSize: 10
                            font.bold: true
                            color: "#8CC4F2"
                        }
                    }

                    // Prominent Amber LAYER MISMATCH Warning Badge
                    Rectangle {
                        id: layerMismatchBadge
                        objectName: "layerMismatchBadge"
                        visible: root.layerMismatch
                        anchors.verticalCenter: parent.verticalCenter
                        width: 150
                        height: 24
                        radius: 5
                        color: "#452406"
                        border.width: 1.5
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
                                color: "#FDE68A"
                            }
                        }
                    }
                }

                // Right Header Controls: Authentic Hardware LAYER A / LAYER B Switcher
                Row {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 8

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: "ACTIVE LAYER"
                        font.pixelSize: 10
                        font.bold: true
                        font.letterSpacing: 0.9
                        color: "#9AA4B5"
                    }

                    LedButtonControl {
                        id: layerAButton
                        objectName: "layerAButton"
                        width: 68
                        height: 26
                        compact: true
                        darkCap: true
                        label: "LAYER A"
                        rgbColor: "#F59E0B"
                        ledOn: root.isLayerA
                        pressed: false
                        selected: root.selectedControlId === "layer.A"
                        onClicked: root.emitLayer("A")
                    }

                    LedButtonControl {
                        id: layerBButton
                        objectName: "layerBButton"
                        width: 68
                        height: 26
                        compact: true
                        darkCap: true
                        label: "LAYER B"
                        rgbColor: "#F59E0B"
                        ledOn: root.isLayerB
                        pressed: false
                        selected: root.selectedControlId === "layer.B"
                        onClicked: root.emitLayer("B")
                    }
                }
            }

            // Subtle header divider
            Rectangle {
                x: 20
                y: 42
                width: root.naturalWidth - 40
                height: 1
                color: "#2C323E"
            }

            // Main Console Deck: 8 Channel Strips + 1 Main Strip + Right Side Block
            Row {
                x: 16
                y: 48
                spacing: 8

                // Left Zone: 8 Channel Strips (Encoders 1..8, 3 strip buttons, Faders 1..8, Select button)
                Row {
                    spacing: 5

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

                            width: 74
                            height: 358
                            radius: 6
                            color: "#13161C"
                            border.width: faderSelected ? 1.5 : 1
                            border.color: faderSelected ? "#4A90FF" : "#262C36"

                            Column {
                                anchors.fill: parent
                                anchors.margins: 4
                                spacing: 4

                                // Channel Encoder (1..8)
                                RotaryEncoderKnob {
                                    objectName: "xtCompactEncoder_" + channelStrip.index
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    width: 64
                                    height: 60
                                    compact: true
                                    segmentCount: 13
                                    value: Number(channelStrip.encItem.value !== undefined ? channelStrip.encItem.value : 0.5)
                                    ringMode: channelStrip.encItem.ringStyle ? String(channelStrip.encItem.ringStyle) : "fan"
                                    ledColor: "#FFA62B"
                                    label: channelStrip.encItem.label ? String(channelStrip.encItem.label) : ("ENC " + (channelStrip.index + 1))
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

                                // 3 Channel Strip Buttons (Rec / Solo / Mute)
                                Column {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    spacing: 3

                                    LedButtonControl {
                                        objectName: "xtCompactBtn_" + channelStrip.index
                                        width: 62; height: 22
                                        compact: true; darkCap: true; ledBar: true
                                        label: channelStrip.btnRow0.label ? String(channelStrip.btnRow0.label) : "REC"
                                        rgbColor: "#EF4444"
                                        ledOn: Boolean(channelStrip.btnRow0.ledOn)
                                        pressed: Boolean(channelStrip.btnRow0.pressed)
                                        selected: root.selectedControlId === root.buttonIdForPos(channelStrip.index, channelStrip.btnRow0)
                                        onPressStateChanged: function(down) {
                                            var bid = root.buttonIdForPos(channelStrip.index, channelStrip.btnRow0)
                                            root.emitSelect(bid, label, down ? 1.0 : 0.0, "Strip Button")
                                            if (root.controller && typeof root.controller.pressButton === "function") {
                                                root.controller.pressButton(bid, down)
                                            }
                                        }
                                    }

                                    LedButtonControl {
                                        width: 62; height: 22
                                        compact: true; darkCap: true; ledBar: true
                                        label: channelStrip.btnRow1.label ? String(channelStrip.btnRow1.label) : "SOLO"
                                        rgbColor: "#FBBF24"
                                        ledOn: Boolean(channelStrip.btnRow1.ledOn)
                                        pressed: Boolean(channelStrip.btnRow1.pressed)
                                        selected: root.selectedControlId === root.buttonIdForPos(8 + channelStrip.index, channelStrip.btnRow1)
                                        onPressStateChanged: function(down) {
                                            var bid = root.buttonIdForPos(8 + channelStrip.index, channelStrip.btnRow1)
                                            root.emitSelect(bid, label, down ? 1.0 : 0.0, "Strip Button")
                                            if (root.controller && typeof root.controller.pressButton === "function") {
                                                root.controller.pressButton(bid, down)
                                            }
                                        }
                                    }

                                    LedButtonControl {
                                        width: 62; height: 22
                                        compact: true; darkCap: true; ledBar: true
                                        label: channelStrip.btnRow2.label ? String(channelStrip.btnRow2.label) : "MUTE"
                                        rgbColor: "#EF4444"
                                        ledOn: Boolean(channelStrip.btnRow2.ledOn)
                                        pressed: Boolean(channelStrip.btnRow2.pressed)
                                        selected: root.selectedControlId === root.buttonIdForPos(16 + channelStrip.index, channelStrip.btnRow2)
                                        onPressStateChanged: function(down) {
                                            var bid = root.buttonIdForPos(16 + channelStrip.index, channelStrip.btnRow2)
                                            root.emitSelect(bid, label, down ? 1.0 : 0.0, "Strip Button")
                                            if (root.controller && typeof root.controller.pressButton === "function") {
                                                root.controller.pressButton(bid, down)
                                            }
                                        }
                                    }
                                }

                                // Motorized Channel Fader (1..8)
                                MotorFaderControl {
                                    objectName: "xtCompactFader_" + channelStrip.index
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    width: 66
                                    height: 182
                                    compact: true
                                    showPlate: false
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

                                // Select Button below Fader (25..32)
                                LedButtonControl {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    width: 62; height: 22
                                    compact: true; darkCap: true; ledBar: true
                                    label: channelStrip.btnSel.label ? String(channelStrip.btnSel.label) : ("SEL " + (channelStrip.index + 1))
                                    rgbColor: "#34D399"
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

                // Middle Zone: Main / Master Strip (Status LEDs + Fader 9 + Master Button 33)
                Rectangle {
                    id: masterStrip
                    readonly property var mainFaderItem: root.faderAt(8)
                    readonly property var mainBtnItem: root.buttonAt(32, "MAIN")
                    readonly property bool mainFaderSelected: root.selectedControlId === ("fader." + mainFaderItem.index)

                    width: 76
                    height: 358
                    radius: 6
                    color: "#161A22"
                    border.width: mainFaderSelected ? 1.5 : 1
                    border.color: mainFaderSelected ? "#4A90FF" : "#323A48"

                    Column {
                        anchors.fill: parent
                        anchors.margins: 4
                        spacing: 4

                        // Hardware Status Indicators aligned with Channel Encoders + Strip Buttons
                        Rectangle {
                            anchors.horizontalCenter: parent.horizontalCenter
                            width: 66
                            height: 136
                            radius: 5
                            color: "#0F1218"
                            border.width: 1
                            border.color: "#252C38"

                            Column {
                                anchors.centerIn: parent
                                spacing: 10

                                // USB LED
                                Column {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    spacing: 3
                                    Text { anchors.horizontalCenter: parent.horizontalCenter; text: "USB"; font.pixelSize: 10; font.bold: true; color: "#9BA5B6" }
                                    Rectangle { anchors.horizontalCenter: parent.horizontalCenter; width: 7; height: 7; radius: 3.5; color: "#38BDF8" }
                                }
                                // MIDI IN / OUT LEDs
                                Column {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    spacing: 3
                                    Text { anchors.horizontalCenter: parent.horizontalCenter; text: "MIDI"; font.pixelSize: 10; font.bold: true; color: "#9BA5B6" }
                                    Row {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        spacing: 10
                                        Column {
                                            spacing: 2
                                            Rectangle { anchors.horizontalCenter: parent.horizontalCenter; width: 6; height: 6; radius: 3; color: "#FFA62B" }
                                            Text { text: "IN"; font.pixelSize: 10; font.bold: true; color: "#A2ACBC" }
                                        }
                                        Column {
                                            spacing: 2
                                            Rectangle { anchors.horizontalCenter: parent.horizontalCenter; width: 6; height: 6; radius: 3; color: root.listenOnly ? "#2B303A" : "#FFA62B" }
                                            Text { text: "OUT"; font.pixelSize: 10; font.bold: true; color: "#A2ACBC" }
                                        }
                                    }
                                }
                                // LAYER indicator
                                Column {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    spacing: 1
                                    Text { anchors.horizontalCenter: parent.horizontalCenter; text: "LAYER"; font.pixelSize: 10; font.bold: true; color: "#9BA5B6" }
                                    Text {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: root.activeLayer
                                        font.pixelSize: 12
                                        font.bold: true
                                        color: root.layerMismatch ? "#F59E0B" : "#34D399"
                                    }
                                }
                            }
                        }

                        // Main Motorized Fader (9th fader)
                        MotorFaderControl {
                            objectName: "xtCompactMainFader"
                            anchors.horizontalCenter: parent.horizontalCenter
                            width: 68
                            height: 182
                            compact: true
                            showPlate: false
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

                        // Master Button (33rd button)
                        LedButtonControl {
                            anchors.horizontalCenter: parent.horizontalCenter
                            width: 62; height: 22
                            compact: true; darkCap: true; ledBar: true
                            label: masterStrip.mainBtnItem.label ? String(masterStrip.mainBtnItem.label) : "MAIN"
                            rgbColor: "#FFA62B"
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

                // Right Zone: 8 Side Encoders (2x4 Matrix) + 6 Transport Buttons (3x2)
                Rectangle {
                    id: sideBlock
                    width: 189
                    height: 358
                    radius: 6
                    color: "#13161C"
                    border.width: 1
                    border.color: "#262C36"

                    Column {
                        anchors.fill: parent
                        anchors.margins: 6
                        spacing: 4

                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: "AUX ENCODERS (9–16)"
                            font.pixelSize: 10
                            font.bold: true
                            font.letterSpacing: 0.7
                            color: "#A2ACBC"
                        }

                        // 2 columns x 4 rows of side encoders (encoders 9..16)
                        Grid {
                            anchors.horizontalCenter: parent.horizontalCenter
                            columns: 2
                            columnSpacing: 8
                            rowSpacing: 3

                            Repeater {
                                model: 8
                                delegate: RotaryEncoderKnob {
                                    required property int index
                                    readonly property int encPos: 8 + index
                                    readonly property var encItem: root.encoderAt(encPos)
                                    objectName: "xtCompactEncoder_" + encPos
                                    width: 80
                                    height: 54
                                    compact: true
                                    segmentCount: 13
                                    value: Number(encItem.value !== undefined ? encItem.value : 0.5)
                                    ringMode: encItem.ringStyle ? String(encItem.ringStyle) : "fan"
                                    ledColor: "#FFA62B"
                                    label: encItem.label ? String(encItem.label) : ("ENC " + (encPos + 1))
                                    pushable: true
                                    selected: root.selectedControlId === ("encoder." + encItem.index)
                                    onInteracted: root.emitSelect("encoder." + encItem.index, label, value, "Side Encoder")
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
                            }
                        }

                        Rectangle {
                            width: parent.width
                            height: 1
                            color: "#282F3B"
                        }

                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: "TRANSPORT"
                            font.pixelSize: 10
                            font.bold: true
                            font.letterSpacing: 0.8
                            color: "#A2ACBC"
                        }

                        // 6 Transport Buttons (buttons 34..39 -> 0-based 33..38)
                        Grid {
                            anchors.horizontalCenter: parent.horizontalCenter
                            columns: 3
                            columnSpacing: 5
                            rowSpacing: 5

                            Repeater {
                                model: [
                                    { pos: 33, sym: "◄◄", label: "REW",  color: "#F1F5F9" },
                                    { pos: 34, sym: "►►", label: "FWD",  color: "#F1F5F9" },
                                    { pos: 35, sym: "↻",  label: "LOOP", color: "#38BDF8" },
                                    { pos: 36, sym: "●",  label: "REC",  color: "#EF4444" },
                                    { pos: 37, sym: "■",  label: "STOP", color: "#FFA62B" },
                                    { pos: 38, sym: "▶",  label: "PLAY", color: "#34D399" }
                                ]
                                delegate: LedButtonControl {
                                    required property var modelData
                                    readonly property var btnItem: root.buttonAt(modelData.pos, modelData.label)
                                    readonly property string resolvedLabel: (btnItem && btnItem.label) ? String(btnItem.label) : modelData.label
                                    readonly property string resolvedSymbol: {
                                        var upper = resolvedLabel.toUpperCase()
                                        if (upper === "REW") return "◄◄"
                                        if (upper === "FF" || upper === "FWD") return "►►"
                                        if (upper === "LOOP") return "↻"
                                        if (upper === "REC" || upper === "RECORD") return "●"
                                        if (upper === "STOP") return "■"
                                        if (upper === "PLAY") return "▶"
                                        return modelData.sym
                                    }
                                    readonly property color resolvedColor: {
                                        var upper = resolvedLabel.toUpperCase()
                                        if (upper === "REC" || upper === "RECORD") return "#EF4444"
                                        if (upper === "PLAY") return "#34D399"
                                        if (upper === "STOP") return "#FFA62B"
                                        if (upper === "LOOP") return "#38BDF8"
                                        return modelData.color
                                    }
                                    objectName: "xtCompactTransport_" + modelData.label
                                    width: 54
                                    height: 34
                                    compact: true
                                    darkCap: true
                                    ledBar: true
                                    symbolText: resolvedSymbol
                                    label: resolvedLabel
                                    rgbColor: resolvedColor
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
}
