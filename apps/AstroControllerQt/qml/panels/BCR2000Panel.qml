import QtQuick
import QtQuick.Layouts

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
    readonly property int activeGroup: (bcrState && bcrState.activeGroup !== undefined) ? Math.max(0, Math.min(3, Math.round(Number(bcrState.activeGroup)))) : 0
    readonly property string displayText: (bcrState && bcrState.displayText !== undefined) ? String(bcrState.displayText) : "P 01"
    readonly property string presetName: (bcrState && bcrState.presetName !== undefined) ? String(bcrState.presetName) : "Default"
    readonly property var topEncoderList: (bcrState && bcrState.topEncoders) ? bcrState.topEncoders : []
    readonly property var lowerEncoderList: (bcrState && bcrState.lowerEncoders) ? bcrState.lowerEncoders : []
    readonly property var buttonList: (bcrState && bcrState.buttons) ? bcrState.buttons : []
    readonly property string selectedControlId: (controller && controller.selectedControlId) ? String(controller.selectedControlId) : ""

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

    Item {
        id: chassisContainer
        width: root.naturalWidth
        height: root.naturalHeight
        anchors.centerIn: parent
        transformOrigin: Item.Center
        scale: root.panelScale

        // Refined Matte-Black Behringer BCR2000 Metal Chassis
        Rectangle {
            id: chassis
            anchors.fill: parent
            radius: 16
            border.width: 2
            border.color: "#3A404D"

            gradient: Gradient {
                GradientStop { position: 0.00; color: "#23272F" }
                GradientStop { position: 0.14; color: "#191C23" }
                GradientStop { position: 0.88; color: "#13161B" }
                GradientStop { position: 1.00; color: "#0D0F14" }
            }

            // Corner Hex Chassis Screws
            Repeater {
                model: [
                    { sx: 11, sy: 11 }, { sx: 909, sy: 11 },
                    { sx: 11, sy: 439 }, { sx: 909, sy: 439 }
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
                    border.color: "#3E4554"

                    Rectangle {
                        anchors.centerIn: parent
                        width: 3.5
                        height: 3.5
                        radius: 1.75
                        color: "#090B0E"
                    }
                }
            }

            // Subtle top slanted contour sheen
            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 2
                height: 44
                radius: 14
                gradient: Gradient {
                    GradientStop { position: 0.0; color: "#1AFFFFFF" }
                    GradientStop { position: 1.0; color: "#00FFFFFF" }
                }
            }

            // Clean Hardware Top Header (Branding, Preset & Active Group 1..4 — no redundant LISTEN ONLY badge)
            Item {
                x: 22
                y: 8
                width: root.naturalWidth - 44
                height: 34

                Row {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 12

                    Text {
                        text: "BCR2000"
                        font.pixelSize: 18
                        font.bold: true
                        font.letterSpacing: 2.0
                        color: "#F0F4FA"
                    }

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: "B-CONTROL ROTARY  ·  32 ENCODERS"
                        font.pixelSize: 10
                        font.bold: true
                        font.letterSpacing: 1.0
                        color: "#9AA4B5"
                    }

                    Rectangle {
                        objectName: "bcrPresetBadge"
                        anchors.verticalCenter: parent.verticalCenter
                        width: Math.max(100, presetLabel.implicitWidth + 18)
                        height: 22
                        radius: 11
                        color: "#19222E"
                        border.width: 1
                        border.color: "#324258"
                        Text {
                            id: presetLabel
                            anchors.centerIn: parent
                            text: "PRESET: " + root.presetName
                            font.pixelSize: 10
                            font.bold: true
                            color: "#8AC4F2"
                        }
                    }
                }

                // Active Encoder Group 1..4 hardware indicator
                Rectangle {
                    objectName: "bcrActiveGroupBadge"
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    width: 88
                    height: 22
                    radius: 4.5
                    color: "#2E1313"
                    border.width: 1.2
                    border.color: "#FF3B2F"
                    Text {
                        anchors.centerIn: parent
                        text: "GROUP " + (root.activeGroup + 1)
                        font.pixelSize: 10
                        font.bold: true
                        color: "#FF7B72"
                    }
                }
            }

            // Main Body: Left 8-Column Rotary Matrix + Right Utility Column
            Row {
                x: 16
                y: 48
                spacing: 12

                // Left 8-Column Control Deck
                Column {
                    width: 732
                    spacing: 6

                    // Top Section: 8 Push-Capable Encoders (Active Group 1..4)
                    Rectangle {
                        width: 732
                        height: 88
                        radius: 7
                        color: "#13161C"
                        border.width: 1
                        border.color: "#292F3B"

                        Row {
                            anchors.fill: parent
                            anchors.margins: 5
                            spacing: 5

                            // Row label (P1..P4)
                            Item {
                                width: 24
                                height: parent.height
                                Text {
                                    anchors.centerIn: parent
                                    text: "P" + (root.activeGroup + 1)
                                    font.pixelSize: 11
                                    font.bold: true
                                    color: "#FF5F52"
                                }
                            }

                            Repeater {
                                model: 8
                                delegate: Column {
                                    required property int index
                                    readonly property var encItem: root.topEncoderAt(index)
                                    width: 82
                                    spacing: 3

                                    RotaryEncoderKnob {
                                        objectName: "bcrTopEncoder_" + index
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        width: 80
                                        height: 68
                                        compact: true
                                        segmentCount: 15
                                        value: Number(encItem.value !== undefined ? encItem.value : 0.5)
                                        ringMode: encItem.ringMode ? String(encItem.ringMode) : "fan"
                                        ledColor: "#FF3B2F"
                                        pushable: true
                                        pushed: Boolean(encItem.pushed)
                                        label: encItem.label ? String(encItem.label) : ("P" + (root.activeGroup + 1) + "." + (index + 1))
                                        selected: root.selectedControlId === ("encoder." + encItem.index) || root.selectedControlId === ("topEncoder." + index)
                                        onInteracted: root.emitSelect("encoder." + encItem.index, label, value, "BCR2000 Push Encoder")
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

                                    // Push-state LED indicator pill under each top encoder
                                    Rectangle {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        width: 26
                                        height: 6
                                        radius: 3
                                        color: Boolean(encItem.pushed) ? "#FF3B2F" : "#222731"
                                        border.width: 0.7
                                        border.color: Boolean(encItem.pushed) ? "#FF8078" : "#373F4E"
                                    }
                                }
                            }
                        }
                    }

                    // Middle Section: 2 Rows x 8 Illuminated Assignable Buttons (16 buttons)
                    Rectangle {
                        width: 732
                        height: 66
                        radius: 7
                        color: "#13161C"
                        border.width: 1
                        border.color: "#292F3B"

                        Column {
                            anchors.fill: parent
                            anchors.margins: 5
                            spacing: 6

                            Repeater {
                                model: 2
                                delegate: Row {
                                    id: buttonRow
                                    required property int index
                                    spacing: 5

                                    Item {
                                        width: 24
                                        height: 25
                                        Text {
                                            anchors.centerIn: parent
                                            text: "B" + (buttonRow.index + 1)
                                            font.pixelSize: 10
                                            font.bold: true
                                            color: "#9AA4B5"
                                        }
                                    }

                                    Repeater {
                                        model: 8
                                        delegate: LedButtonControl {
                                            required property int index
                                            readonly property int btnPos: buttonRow.index * 8 + index
                                            readonly property var btnItem: root.buttonAt(btnPos, "B" + (btnPos + 1))
                                            objectName: "bcrButton_" + btnPos
                                            width: 82
                                            height: 25
                                            compact: true
                                            darkCap: true
                                            ledBar: true
                                            label: btnItem.label ? String(btnItem.label) : ("B" + (btnPos + 1))
                                            rgbColor: "#FF3B2F"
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

                    // Bottom Section: 3 Rows x 8 Lower Rotary Encoders (24 lower encoders -> 32 visible total)
                    Rectangle {
                        width: 732
                        height: 222
                        radius: 7
                        color: "#13161C"
                        border.width: 1
                        border.color: "#292F3B"

                        Column {
                            anchors.fill: parent
                            anchors.margins: 5
                            spacing: 4

                            Repeater {
                                model: 3
                                delegate: Row {
                                    id: lowerRow
                                    required property int index
                                    spacing: 5

                                    Item {
                                        width: 24
                                        height: 68
                                        Text {
                                            anchors.centerIn: parent
                                            text: "E" + (lowerRow.index + 1)
                                            font.pixelSize: 10
                                            font.bold: true
                                            color: "#9AA4B5"
                                        }
                                    }

                                    Repeater {
                                        model: 8
                                        delegate: RotaryEncoderKnob {
                                            required property int index
                                            readonly property int lowerPos: lowerRow.index * 8 + index
                                            readonly property var encItem: root.lowerEncoderAt(lowerPos)
                                            readonly property string baseLabel: encItem.label ? String(encItem.label) : ("E" + (lowerRow.index + 1) + "." + (index + 1))
                                            objectName: "bcrLowerEncoder_" + lowerPos
                                            width: 82
                                            height: 68
                                            compact: true
                                            segmentCount: 15
                                            value: Number(encItem.value !== undefined ? encItem.value : 0.5)
                                            ringMode: encItem.ringMode ? String(encItem.ringMode) : "fan"
                                            ledColor: "#FF3B2F"
                                            pushable: false
                                            label: baseLabel + " · " + Math.round(value * 127)
                                            selected: root.selectedControlId === ("encoder." + encItem.index) || root.selectedControlId === ("lowerEncoder." + lowerPos)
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

                // Right Utility Column: 4-Digit 7-Seg Display, Status LEDs, 4-Group Selector, Function Buttons
                Rectangle {
                    width: 144
                    height: 388
                    radius: 7
                    color: "#13161C"
                    border.width: 1
                    border.color: "#292F3B"

                    Column {
                        anchors.fill: parent
                        anchors.margins: 8
                        spacing: 7

                        // 4-Digit Red 7-Segment Display
                        Column {
                            width: parent.width
                            spacing: 3

                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: "DISPLAY"
                                font.pixelSize: 10
                                font.bold: true
                                font.letterSpacing: 0.8
                                color: "#A2ACBC"
                            }

                            SevenSegmentDisplay {
                                id: bcrDisplay
                                objectName: "bcrSevenSegDisplay"
                                width: parent.width
                                height: 42
                                digitCount: 4
                                text: root.displayText
                                segmentColor: "#FF3B2F"
                                glassColor: "#1B0706"
                                selected: root.selectedControlId === "display"

                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: root.emitSelect("display", "4-Digit LED Display", 0.0, root.displayText)
                                }
                            }

                            Text {
                                width: parent.width
                                horizontalAlignment: Text.AlignHCenter
                                elide: Text.ElideRight
                                text: root.presetName
                                font.pixelSize: 10
                                font.bold: true
                                color: "#B8C2D1"
                            }
                        }

                        // Hardware Status LEDs (USB / IN / A / B)
                        Row {
                            anchors.horizontalCenter: parent.horizontalCenter
                            spacing: 11
                            Repeater {
                                model: [
                                    { label: "USB", lit: true },
                                    { label: "IN",  lit: true },
                                    { label: "A",   lit: false },
                                    { label: "B",   lit: false }
                                ]
                                delegate: Column {
                                    required property var modelData
                                    spacing: 2
                                    Rectangle {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        width: 6.5; height: 6.5; radius: 3.25
                                        color: modelData.lit ? "#FF3B2F" : "#272C36"
                                    }
                                    Text {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: modelData.label
                                        font.pixelSize: 10
                                        font.bold: true
                                        color: "#9AA4B5"
                                    }
                                }
                            }
                        }

                        Rectangle { width: parent.width; height: 1; color: "#282F3B" }

                        // 4-Group Selector (Group 1..Group 4)
                        Column {
                            width: parent.width
                            spacing: 5

                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: "ENCODER GROUP"
                                font.pixelSize: 10
                                font.bold: true
                                font.letterSpacing: 0.6
                                color: "#A2ACBC"
                            }

                            Grid {
                                anchors.horizontalCenter: parent.horizontalCenter
                                columns: 2
                                columnSpacing: 6
                                rowSpacing: 6

                                Repeater {
                                    model: 4
                                    delegate: LedButtonControl {
                                        required property int index
                                        objectName: "bcrGroupButton_" + index
                                        width: 60
                                        height: 32
                                        compact: true
                                        darkCap: true
                                        ledBar: true
                                        label: "G" + (index + 1)
                                        rgbColor: "#FF3B2F"
                                        ledOn: root.activeGroup === index
                                        pressed: false
                                        selected: root.activeGroup === index
                                        onClicked: root.emitGroup(index)
                                    }
                                }
                            }
                        }

                        Rectangle { width: parent.width; height: 1; color: "#282F3B" }

                        // 4 Function Buttons (Store / Learn / Edit / Exit -> buttons 16..19)
                        Column {
                            width: parent.width
                            spacing: 5

                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: "FUNCTION"
                                font.pixelSize: 10
                                font.bold: true
                                font.letterSpacing: 0.6
                                color: "#A2ACBC"
                            }

                            Grid {
                                anchors.horizontalCenter: parent.horizontalCenter
                                columns: 2
                                columnSpacing: 6
                                rowSpacing: 6

                                Repeater {
                                    model: [
                                        { pos: 16, label: "Store" },
                                        { pos: 17, label: "Learn" },
                                        { pos: 18, label: "Edit" },
                                        { pos: 19, label: "Exit" }
                                    ]
                                    delegate: LedButtonControl {
                                        required property var modelData
                                        readonly property var btnItem: root.buttonAt(modelData.pos, modelData.label)
                                        objectName: "bcrFuncButton_" + modelData.label
                                        width: 60
                                        height: 32
                                        compact: true
                                        darkCap: true
                                        ledBar: true
                                        label: btnItem.label ? String(btnItem.label) : modelData.label
                                        rgbColor: "#FFA62B"
                                        ledOn: Boolean(btnItem.ledOn)
                                        pressed: Boolean(btnItem.pressed)
                                        selected: root.selectedControlId === root.buttonIdForPos(modelData.pos, btnItem)
                                        onPressStateChanged: function(down) {
                                            var bid = root.buttonIdForPos(modelData.pos, btnItem)
                                            root.emitSelect(bid, label, down ? 1.0 : 0.0, "BCR2000 Function Button")
                                            if (root.controller && typeof root.controller.pressButton === "function") {
                                                root.controller.pressButton(bid, down)
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        // Compact hardware legend footer
                        Rectangle {
                            width: parent.width
                            height: 36
                            radius: 5
                            color: "#0F1218"
                            border.width: 1
                            border.color: "#252C38"
                            Column {
                                anchors.centerIn: parent
                                spacing: 1
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "4×8 PUSH + 24 ROT"
                                    font.pixelSize: 10
                                    font.bold: true
                                    color: "#9AA4B5"
                                }
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "15-SEG RED LED"
                                    font.pixelSize: 10
                                    font.bold: true
                                    color: "#E05A50"
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
