import QtQuick

Item {
    id: root

    property var controller: null
    property var draft: null

    // Mirabox M18 faceplate: 5x3 LCD key grid, 3 bottom buttons, 24-LED light ring
    readonly property real naturalWidth: 760
    readonly property real naturalHeight: 600
    implicitWidth: naturalWidth
    implicitHeight: naturalHeight

    readonly property real panelScale: (width > 0 && height > 0)
        ? Math.max(0.42, Math.min(1.25, Math.min(width / naturalWidth, height / naturalHeight)))
        : 1.0

    readonly property var mbState: (controller && controller.miraboxState) ? controller.miraboxState : null
    readonly property var keyList: (mbState && mbState.keys) ? mbState.keys : []
    readonly property var ledList: (mbState && mbState.leds) ? mbState.leds : []
    readonly property int brightness: (mbState && mbState.brightness !== undefined) ? Number(mbState.brightness) : 60
    readonly property bool isHardware: Boolean(controller && controller.mode === "hardware")
    readonly property bool hidOpen: Boolean(mbState && mbState.hidOpen)
    readonly property bool writeActive: Boolean(mbState && mbState.writeActive)
    readonly property bool listenOnly: Boolean(controller && controller.listenOnly)
    readonly property string selectedControlId: (controller && controller.selectedControlId) ? String(controller.selectedControlId) : ""
    readonly property int selectedLcdIndex: selectedControlId.indexOf("lcd.") === 0
        ? (parseInt(selectedControlId.substring(4)) - 1)
        : -1

    readonly property var swatches: ["#1D4ED8", "#0F766E", "#15803D", "#B45309", "#BE123C", "#7C3AED", "#334155", "#000000"]
    readonly property var ledSwatches: ["#780000", "#F97316", "#FACC15", "#22C55E", "#06B6D4", "#3B82F6", "#A855F7", "#000000"]

    function keyAt(idx) {
        if (keyList && idx >= 0 && idx < keyList.length && keyList[idx])
            return keyList[idx]
        var isLcd = idx < 15
        return {
            index: idx,
            id: isLcd ? ("lcd." + (idx + 1)) : ("button." + (idx - 14)),
            label: isLcd ? ("K" + (idx + 1)) : ("B" + (idx - 14)),
            hasDisplay: isLcd,
            pressed: false,
            text: isLcd ? ("K" + (idx + 1)) : "",
            backgroundHex: "#1E293B",
            textHex: "#F8FAFC",
            inputCode: isLcd ? idx + 1 : 0
        }
    }

    function ledAt(idx) {
        if (ledList && idx >= 0 && idx < ledList.length)
            return String(ledList[idx])
        return "#000000"
    }

    function isDark(hex) {
        var c = String(hex || "#000000").replace("#", "")
        if (c.length !== 6) return true
        var r = parseInt(c.substring(0, 2), 16), g = parseInt(c.substring(2, 4), 16), b = parseInt(c.substring(4, 6), 16)
        return (r + g + b) < 30
    }

    function emitSelect(controlId, label, val, meta) {
        if (controller && typeof controller.selectControl === "function")
            controller.selectControl(controlId, label, val, meta)
    }

    function emitPress(k, pressed) {
        emitSelect(k.id, k.label, pressed ? 1.0 : 0.0,
                   "Mirabox M18 · HID code 0x" + Number(k.inputCode || 0).toString(16).toUpperCase())
        if (controller && typeof controller.pressButton === "function")
            controller.pressButton(k.id, pressed)
    }

    Item {
        id: canvas
        width: root.naturalWidth
        height: root.naturalHeight
        anchors.centerIn: parent
        scale: root.panelScale

        // ---- Chassis ----
        Rectangle {
            id: chassis
            x: 20
            y: 14
            width: 720
            height: 430
            radius: 34
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#26292E" }
                GradientStop { position: 1.0; color: "#121417" }
            }
            border.width: 1
            border.color: "#3A3F46"

            // 24-LED light ring around the faceplate edge (clockwise from top-left)
            Repeater {
                model: 24
                delegate: Rectangle {
                    objectName: "miraboxLed_" + index
                    readonly property string colorHex: root.ledAt(index)
                    readonly property real t: index / 24.0
                    readonly property real m: 14
                    readonly property real w: chassis.width - 2 * m
                    readonly property real h: chassis.height - 2 * m
                    readonly property real perim: 2 * w + 2 * h
                    readonly property real dist: (t + 0.5 / 24.0) * perim
                    width: 12
                    height: 12
                    radius: 6
                    x: m - 6 + (dist < w ? dist : (dist < w + h ? w : (dist < 2 * w + h ? w - (dist - w - h) : 0)))
                    y: m - 6 + (dist < w ? 0 : (dist < w + h ? (dist - w) : (dist < 2 * w + h ? h : h - (dist - 2 * w - h))))
                    color: root.isDark(colorHex) ? "#1A1C20" : colorHex
                    opacity: root.isDark(colorHex) ? 0.6 : 0.95
                    border.width: 1
                    border.color: root.isDark(colorHex) ? "#2C3036" : Qt.lighter(colorHex, 1.4)

                    Rectangle {
                        anchors.centerIn: parent
                        width: 26
                        height: 26
                        radius: 13
                        color: parent.colorHex
                        opacity: root.isDark(parent.colorHex) ? 0.0 : 0.22
                        z: -1
                    }
                }
            }

            // Screen bezel with the 5x3 LCD key grid
            Rectangle {
                id: bezel
                x: 50
                y: 54
                width: chassis.width - 100
                height: 270
                radius: 14
                color: "#07080A"
                border.width: 1
                border.color: "#30343A"

                Grid {
                    id: keyGrid
                    anchors.centerIn: parent
                    columns: 5
                    rows: 3
                    spacing: 18

                    Repeater {
                        model: 15
                        delegate: Item {
                            id: keyCell
                            objectName: "miraboxKey_" + index
                            readonly property var keyData: root.keyAt(index)
                            readonly property bool isSelected: root.selectedControlId === keyData.id
                            readonly property bool isDown: Boolean(keyData.pressed) || keyMouse.pressed
                            width: 92
                            height: 72

                            Rectangle {
                                id: keyFace
                                anchors.fill: parent
                                anchors.margins: keyCell.isDown ? 3 : 0
                                radius: 10
                                color: String(keyCell.keyData.backgroundHex || "#1E293B")
                                opacity: Math.max(0.25, root.brightness / 100.0)
                                border.width: keyCell.isSelected ? 2 : 1
                                border.color: keyCell.isSelected ? "#38BDF8" : (keyCell.isDown ? "#FACC15" : "#3B4048")

                                Text {
                                    anchors.fill: parent
                                    anchors.margins: 6
                                    text: String(keyCell.keyData.text || "")
                                    color: String(keyCell.keyData.textHex || "#F8FAFC")
                                    font.pixelSize: 16
                                    font.bold: true
                                    wrapMode: Text.WordWrap
                                    fontSizeMode: Text.Fit
                                    minimumPixelSize: 8
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                            }

                            Text {
                                anchors.right: parent.right
                                anchors.bottom: parent.bottom
                                anchors.margins: 4
                                text: keyCell.keyData.label
                                color: "#94A3B8"
                                font.pixelSize: 8
                                opacity: 0.7
                            }

                            MouseArea {
                                id: keyMouse
                                anchors.fill: parent
                                onPressed: root.emitPress(keyCell.keyData, true)
                                onReleased: root.emitPress(keyCell.keyData, false)
                                onCanceled: root.emitPress(keyCell.keyData, false)
                            }
                        }
                    }
                }
            }

            // 3 bottom mechanical buttons
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                y: bezel.y + bezel.height + 26
                spacing: 64

                Repeater {
                    model: 3
                    delegate: Item {
                        id: btnCell
                        objectName: "miraboxButton_" + index
                        readonly property var keyData: root.keyAt(15 + index)
                        readonly property bool isSelected: root.selectedControlId === keyData.id
                        readonly property bool isDown: Boolean(keyData.pressed) || btnMouse.pressed
                        width: 96
                        height: 40

                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: btnCell.isDown ? 3 : 0
                            radius: 20
                            gradient: Gradient {
                                GradientStop { position: 0.0; color: btnCell.isDown ? "#1A1D21" : "#3A3F46" }
                                GradientStop { position: 1.0; color: btnCell.isDown ? "#2A2E34" : "#22262B" }
                            }
                            border.width: btnCell.isSelected ? 2 : 1
                            border.color: btnCell.isSelected ? "#38BDF8" : (btnCell.isDown ? "#FACC15" : "#4B5159")

                            Text {
                                anchors.centerIn: parent
                                text: btnCell.keyData.label
                                color: "#CBD5E1"
                                font.pixelSize: 12
                                font.bold: true
                            }
                        }

                        MouseArea {
                            id: btnMouse
                            anchors.fill: parent
                            onPressed: root.emitPress(btnCell.keyData, true)
                            onReleased: root.emitPress(btnCell.keyData, false)
                            onCanceled: root.emitPress(btnCell.keyData, false)
                        }
                    }
                }
            }

            Text {
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.leftMargin: 52
                anchors.topMargin: 30
                text: "MIRABOX · M18"
                color: "#6B7280"
                font.pixelSize: 11
                font.letterSpacing: 2
                font.bold: true
            }

            Rectangle {
                id: statusBadge
                objectName: "miraboxStatusBadge"
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.rightMargin: 50
                anchors.topMargin: 27
                height: 22
                width: statusText.implicitWidth + 20
                radius: 11
                color: !root.isHardware ? "#1E3A5F" : (root.writeActive ? "#14532D" : (root.hidOpen ? "#3F3A12" : "#4C1D1D"))
                border.width: 1
                border.color: Qt.lighter(color, 1.6)

                Text {
                    id: statusText
                    anchors.centerIn: parent
                    color: "#E5E7EB"
                    font.pixelSize: 10
                    font.bold: true
                    text: !root.isHardware ? "SIMULATION"
                        : (root.writeActive ? "HID · WRITE" : (root.hidOpen ? "HID · LISTEN-ONLY" : "HID · OFFLINE"))
                }
            }
        }

        // ---- Control strip: key face editor, brightness, LED ring ----
        Rectangle {
            x: 20
            y: chassis.y + chassis.height + 14
            width: 720
            height: 140
            radius: 12
            color: "#16181C"
            border.width: 1
            border.color: "#2C3036"

            Column {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 10

                // Row 1: key face editor
                Row {
                    spacing: 10
                    height: 28

                    Text {
                        width: 92
                        anchors.verticalCenter: parent.verticalCenter
                        text: root.selectedLcdIndex >= 0 ? ("按键 K" + (root.selectedLcdIndex + 1)) : "选择屏幕键"
                        color: "#CBD5E1"
                        font.pixelSize: 12
                        font.bold: true
                    }

                    Rectangle {
                        width: 150
                        height: 28
                        radius: 6
                        color: "#0B0C0E"
                        border.width: 1
                        border.color: labelInput.activeFocus ? "#38BDF8" : "#3B4048"
                        opacity: root.selectedLcdIndex >= 0 ? 1.0 : 0.4

                        TextInput {
                            id: labelInput
                            objectName: "miraboxLabelInput"
                            anchors.fill: parent
                            anchors.leftMargin: 8
                            anchors.rightMargin: 8
                            verticalAlignment: TextInput.AlignVCenter
                            color: "#F8FAFC"
                            font.pixelSize: 13
                            maximumLength: 24
                            enabled: root.selectedLcdIndex >= 0
                            text: root.selectedLcdIndex >= 0 ? String(root.keyAt(root.selectedLcdIndex).text || "") : ""
                            onAccepted: applyButton.apply(String(root.keyAt(root.selectedLcdIndex).backgroundHex || ""))
                        }
                    }

                    Repeater {
                        model: root.swatches
                        delegate: Rectangle {
                            objectName: "miraboxFaceSwatch_" + index
                            width: 24
                            height: 24
                            anchors.verticalCenter: parent.verticalCenter
                            radius: 5
                            color: modelData
                            border.width: (root.selectedLcdIndex >= 0
                                           && String(root.keyAt(root.selectedLcdIndex).backgroundHex).toUpperCase() === String(modelData).toUpperCase()) ? 2 : 1
                            border.color: border.width > 1 ? "#38BDF8" : "#4B5159"
                            opacity: root.selectedLcdIndex >= 0 ? 1.0 : 0.4

                            MouseArea {
                                anchors.fill: parent
                                enabled: root.selectedLcdIndex >= 0
                                onClicked: applyButton.apply(String(modelData))
                            }
                        }
                    }

                    Rectangle {
                        id: applyButton
                        objectName: "miraboxApplyFace"
                        width: 64
                        height: 28
                        radius: 6
                        color: applyMouse.pressed ? "#0E7490" : "#155E75"
                        opacity: root.selectedLcdIndex >= 0 ? 1.0 : 0.4

                        function apply(bgHex) {
                            if (root.selectedLcdIndex < 0 || !controller || typeof controller.setMiraboxKeyFace !== "function")
                                return
                            controller.setMiraboxKeyFace(root.selectedLcdIndex, labelInput.text, bgHex)
                        }

                        Text { anchors.centerIn: parent; text: "写入"; color: "#E0F2FE"; font.pixelSize: 12; font.bold: true }

                        MouseArea {
                            id: applyMouse
                            anchors.fill: parent
                            enabled: root.selectedLcdIndex >= 0
                            onClicked: applyButton.apply(String(root.keyAt(root.selectedLcdIndex).backgroundHex || ""))
                        }
                    }

                    Rectangle {
                        objectName: "miraboxRepaint"
                        width: 74
                        height: 28
                        radius: 6
                        color: repaintMouse.pressed ? "#3F3F46" : "#27272A"
                        border.width: 1
                        border.color: "#52525B"

                        Text { anchors.centerIn: parent; text: "全部重绘"; color: "#E4E4E7"; font.pixelSize: 12 }

                        MouseArea {
                            id: repaintMouse
                            anchors.fill: parent
                            onClicked: {
                                if (controller && typeof controller.pushMiraboxFaces === "function")
                                    controller.pushMiraboxFaces()
                            }
                        }
                    }
                }

                // Row 2: brightness
                Row {
                    spacing: 10
                    height: 24

                    Text {
                        width: 92
                        anchors.verticalCenter: parent.verticalCenter
                        text: "亮度 " + root.brightness + "%"
                        color: "#CBD5E1"
                        font.pixelSize: 12
                    }

                    Item {
                        id: brightnessTrack
                        objectName: "miraboxBrightness"
                        width: 420
                        height: 24

                        function commit(mx) {
                            var pct = Math.round(Math.max(0, Math.min(1, mx / width)) * 100)
                            if (controller && typeof controller.setMiraboxBrightness === "function")
                                controller.setMiraboxBrightness(pct)
                        }

                        Rectangle {
                            anchors.verticalCenter: parent.verticalCenter
                            width: parent.width
                            height: 6
                            radius: 3
                            color: "#27272A"

                            Rectangle {
                                width: parent.width * root.brightness / 100.0
                                height: parent.height
                                radius: 3
                                color: "#FACC15"
                            }
                        }

                        Rectangle {
                            x: brightnessTrack.width * root.brightness / 100.0 - width / 2
                            anchors.verticalCenter: parent.verticalCenter
                            width: 16
                            height: 16
                            radius: 8
                            color: "#F4F4F5"
                            border.width: 1
                            border.color: "#71717A"
                        }

                        MouseArea {
                            anchors.fill: parent
                            onReleased: function(mouse) { brightnessTrack.commit(mouse.x) }
                        }
                    }
                }

                // Row 3: LED ring colour
                Row {
                    spacing: 10
                    height: 24

                    Text {
                        width: 92
                        anchors.verticalCenter: parent.verticalCenter
                        text: "灯环颜色"
                        color: "#CBD5E1"
                        font.pixelSize: 12
                    }

                    Repeater {
                        model: root.ledSwatches
                        delegate: Rectangle {
                            objectName: "miraboxLedSwatch_" + index
                            width: 24
                            height: 24
                            radius: 12
                            color: modelData
                            border.width: 1
                            border.color: "#52525B"

                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    if (controller && typeof controller.setMiraboxLedColor === "function")
                                        controller.setMiraboxLedColor(String(modelData))
                                }
                            }
                        }
                    }

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        leftPadding: 12
                        text: root.isHardware && root.listenOnly ? "只听模式：输出被拦截" : ""
                        color: "#F59E0B"
                        font.pixelSize: 11
                    }
                }
            }
        }
    }
}
