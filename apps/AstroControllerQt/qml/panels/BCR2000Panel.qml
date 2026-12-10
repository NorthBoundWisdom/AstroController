import QtQuick
import QtQuick.Layouts

Item {
    id: root

    property var controller: null

    readonly property real naturalWidth: 872
    readonly property real naturalHeight: 660
    implicitWidth: naturalWidth
    implicitHeight: naturalHeight

    readonly property real panelScale: (width > 0 && height > 0)
        ? Math.max(0.42, Math.min(1.25, Math.min((width - 12) / naturalWidth, (height - 12) / naturalHeight)))
        : 1.0

    readonly property var bcrState: (controller && controller.bcr2000State) ? controller.bcr2000State : null
    readonly property int activeGroup: (bcrState && bcrState.activeGroup !== undefined) ? Math.max(0, Math.min(3, Math.round(Number(bcrState.activeGroup)))) : 0
    readonly property string displayText: (bcrState && bcrState.displayText !== undefined) ? String(bcrState.displayText) : "P 01"
    readonly property string presetName: (bcrState && bcrState.presetName !== undefined) ? String(bcrState.presetName) : "Default"
    readonly property var topEncoderList: (bcrState && bcrState.topEncoders) ? bcrState.topEncoders : []
    readonly property var lowerEncoderList: (bcrState && bcrState.lowerEncoders) ? bcrState.lowerEncoders : []
    readonly property var buttonList: (bcrState && bcrState.buttons) ? bcrState.buttons : []
    readonly property bool listenOnly: Boolean(controller && controller.listenOnly)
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
        scale: root.panelScale

        // Behringer BCR2000 Dark Charcoal Metal Chassis
        Rectangle {
            id: chassis
            anchors.fill: parent
            radius: 18
            border.width: 2
            border.color: "#3A3F4B"

            gradient: Gradient {
                GradientStop { position: 0.00; color: "#282B33" }
                GradientStop { position: 0.14; color: "#1E2128" }
                GradientStop { position: 0.88; color: "#15181E" }
                GradientStop { position: 1.00; color: "#101217" }
            }

            // Slanted top console contour highlight
            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 2
                height: 54
                radius: 16
                gradient: Gradient {
                    GradientStop { position: 0.0; color: "#1EFFFFFF" }
                    GradientStop { position: 1.0; color: "#00FFFFFF" }
                }
            }

            // Top Header Bar
            Item {
                x: 20
                y: 12
                width: root.naturalWidth - 40
                height: 36

                Row {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 12

                    Text {
                        text: "BCR2000"
                        font.pixelSize: 18
                        font.bold: true
                        font.letterSpacing: 2.0
                        color: "#EEF2F7"
                    }

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: "B-CONTROL ROTARY  ·  32 ENCODERS"
                        font.pixelSize: 10
                        font.bold: true
                        font.letterSpacing: 1.0
                        color: "#8E97A6"
                    }

                    Rectangle {
                        objectName: "bcrPresetBadge"
                        anchors.verticalCenter: parent.verticalCenter
                        width: Math.max(88, presetLabel.implicitWidth + 18)
                        height: 20
                        radius: 10
                        color: "#1B222D"
                        border.width: 1
                        border.color: "#313C4E"
                        Text {
                            id: presetLabel
                            anchors.centerIn: parent
                            text: "PRESET: " + root.presetName
                            font.pixelSize: 9
                            font.bold: true
                            font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
                            color: "#7DB8E8"
                        }
                    }
                }

                Row {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 8

                    Rectangle {
                        objectName: "bcrActiveGroupBadge"
                        width: 82
                        height: 21
                        radius: 4
                        color: "#2C1414"
                        border.width: 1
                        border.color: "#FF3B2F"
                        Text {
                            anchors.centerIn: parent
                            text: "GROUP " + (root.activeGroup + 1)
                            font.pixelSize: 9
                            font.bold: true
                            font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
                            color: "#FF6B61"
                        }
                    }

                    Rectangle {
                        visible: root.listenOnly
                        width: 78
                        height: 21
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
                }
            }

            // Main Body: Left 8-Column Rotary Matrix + Right Utility Column
            Row {
                x: 18
                y: 56
                spacing: 14

                // Left 8-Column Control Deck
                Column {
                    width: 696
                    spacing: 10

                    // Top Section: 8 Push-Capable Encoders (Active Group 1..4)
                    Rectangle {
                        width: 696
                        height: 120
                        radius: 8
                        color: "#15181F"
                        border.width: 1
                        border.color: "#2B303B"

                        Row {
                            anchors.fill: parent
                            anchors.margins: 8
                            spacing: 6

                            // Row label (P1..P4)
                            Item {
                                width: 26
                                height: parent.height
                                Text {
                                    anchors.centerIn: parent
                                    text: "P" + (root.activeGroup + 1)
                                    font.pixelSize: 11
                                    font.bold: true
                                    font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
                                    color: "#FF5A4E"
                                }
                            }

                            Repeater {
                                model: 8
                                delegate: Column {
                                    required property int index
                                    readonly property var encItem: root.topEncoderAt(index)
                                    width: 76
                                    spacing: 3

                                    RotaryEncoderKnob {
                                        objectName: "bcrTopEncoder_" + index
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        width: 74
                                        height: 86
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

                                    // Small push-state LED indicator pill under each top encoder
                                    Rectangle {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        width: 24
                                        height: 6
                                        radius: 3
                                        color: Boolean(encItem.pushed) ? "#FF3B2F" : "#222630"
                                        border.width: 0.7
                                        border.color: Boolean(encItem.pushed) ? "#FF8078" : "#353C4A"
                                    }
                                }
                            }
                        }
                    }

                    // Middle Section: 2 Rows x 8 Illuminated Assignable Buttons (16 buttons)
                    Rectangle {
                        width: 696
                        height: 92
                        radius: 8
                        color: "#15181F"
                        border.width: 1
                        border.color: "#2B303B"

                        Column {
                            anchors.fill: parent
                            anchors.margins: 8
                            spacing: 8

                            Repeater {
                                model: 2
                                delegate: Row {
                                    id: buttonRow
                                    required property int index
                                    spacing: 6

                                    Item {
                                        width: 26
                                        height: 34
                                        Text {
                                            anchors.centerIn: parent
                                            text: "B" + (buttonRow.index + 1)
                                            font.pixelSize: 10
                                            font.bold: true
                                            font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
                                            color: "#8D96A6"
                                        }
                                    }

                                    Repeater {
                                        model: 8
                                        delegate: LedButtonControl {
                                            required property int index
                                            readonly property int btnPos: buttonRow.index * 8 + index
                                            readonly property var btnItem: root.buttonAt(btnPos, "B" + (btnPos + 1))
                                            objectName: "bcrButton_" + btnPos
                                            width: 76
                                            height: 34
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
                        width: 696
                        height: 350
                        radius: 8
                        color: "#15181F"
                        border.width: 1
                        border.color: "#2B303B"

                        Column {
                            anchors.fill: parent
                            anchors.margins: 8
                            spacing: 10

                            Repeater {
                                model: 3
                                delegate: Row {
                                    id: lowerRow
                                    required property int index
                                    spacing: 6

                                    Item {
                                        width: 26
                                        height: 102
                                        Text {
                                            anchors.centerIn: parent
                                            text: "E" + (lowerRow.index + 1)
                                            font.pixelSize: 10
                                            font.bold: true
                                            font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
                                            color: "#8D96A6"
                                        }
                                    }

                                    Repeater {
                                        model: 8
                                        delegate: RotaryEncoderKnob {
                                            required property int index
                                            readonly property int lowerPos: lowerRow.index * 8 + index
                                            readonly property var encItem: root.lowerEncoderAt(lowerPos)
                                            objectName: "bcrLowerEncoder_" + lowerPos
                                            width: 76
                                            height: 102
                                            compact: true
                                            segmentCount: 15
                                            value: Number(encItem.value !== undefined ? encItem.value : 0.5)
                                            ringMode: encItem.ringMode ? String(encItem.ringMode) : "fan"
                                            ledColor: "#FF3B2F"
                                            pushable: false
                                            label: encItem.label ? String(encItem.label) : ("E" + (lowerRow.index + 1) + "." + (index + 1))
                                            valueText: Math.round(value * 127)
                                            selected: root.selectedControlId === ("encoder." + encItem.index) || root.selectedControlId === ("lowerEncoder." + lowerPos)
                                            onInteracted: root.emitSelect("encoder." + encItem.index, label, value, "BCR2000 Lower Encoder")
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
                    width: 126
                    height: 582
                    radius: 8
                    color: "#15181F"
                    border.width: 1
                    border.color: "#2B303B"

                    Column {
                        anchors.fill: parent
                        anchors.margins: 8
                        spacing: 12

                        // 4-Digit Red 7-Segment Display
                        Column {
                            width: parent.width
                            spacing: 4

                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: "DISPLAY"
                                font.pixelSize: 8
                                font.bold: true
                                font.letterSpacing: 0.8
                                color: "#8D96A6"
                            }

                            SevenSegmentDisplay {
                                id: bcrDisplay
                                objectName: "bcrSevenSegDisplay"
                                width: parent.width
                                height: 48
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
                                font.pixelSize: 9
                                font.bold: true
                                font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
                                color: "#A2ACB9"
                            }
                        }

                        // Status LEDs (USB / IN / A / B)
                        Row {
                            anchors.horizontalCenter: parent.horizontalCenter
                            spacing: 10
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
                                        width: 6; height: 6; radius: 3
                                        color: modelData.lit ? "#FF3B2F" : "#272C36"
                                    }
                                    Text {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: modelData.label
                                        font.pixelSize: 7
                                        font.bold: true
                                        color: "#7E8796"
                                    }
                                }
                            }
                        }

                        Rectangle { width: parent.width; height: 1; color: "#262C36" }

                        // 4-Group Selector (Group 1..Group 4)
                        Column {
                            width: parent.width
                            spacing: 6

                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: "ENCODER GROUP"
                                font.pixelSize: 8
                                font.bold: true
                                font.letterSpacing: 0.6
                                color: "#8D96A6"
                            }

                            Grid {
                                anchors.horizontalCenter: parent.horizontalCenter
                                columns: 2
                                columnSpacing: 8
                                rowSpacing: 8

                                Repeater {
                                    model: 4
                                    delegate: LedButtonControl {
                                        required property int index
                                        objectName: "bcrGroupButton_" + index
                                        width: 50
                                        height: 36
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

                        Rectangle { width: parent.width; height: 1; color: "#262C36" }

                        // 4 Function Buttons (Store / Learn / Edit / Exit -> buttons 16..19)
                        Column {
                            width: parent.width
                            spacing: 6

                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: "FUNCTION"
                                font.pixelSize: 8
                                font.bold: true
                                font.letterSpacing: 0.6
                                color: "#8D96A6"
                            }

                            Grid {
                                anchors.horizontalCenter: parent.horizontalCenter
                                columns: 2
                                columnSpacing: 8
                                rowSpacing: 8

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
                                        width: 50
                                        height: 36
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
                        Item { width: 1; height: 8 }
                        Rectangle {
                            width: parent.width
                            height: 46
                            radius: 5
                            color: "#11141A"
                            border.width: 1
                            border.color: "#252B36"
                            Column {
                                anchors.centerIn: parent
                                spacing: 2
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "4×8 PUSH + 24 ROTARY"
                                    font.pixelSize: 7
                                    font.bold: true
                                    font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
                                    color: "#7C8594"
                                }
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "15-SEG RED LED RINGS"
                                    font.pixelSize: 7
                                    font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
                                    color: "#C4453D"
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
