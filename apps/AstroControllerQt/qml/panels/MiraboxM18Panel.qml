import QtQuick

Item {
    id: root

    property var controller: null
    property var draft: null

    // Authentic Mirabox M18 proportions: rounded squircle deck + sleek studio control dock
    readonly property real naturalWidth: 760
    readonly property real naturalHeight: 644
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
    readonly property bool outputBlocked: !controller || !controller.canSendOutput
    readonly property bool canEditFace: !outputBlocked && selectedLcdIndex >= 0
    readonly property string selectedControlId: (controller && controller.selectedControlId) ? String(controller.selectedControlId) : ""
    readonly property int selectedLcdIndex: selectedControlId.indexOf("lcd.") === 0
        ? (parseInt(selectedControlId.substring(4)) - 1)
        : -1

    readonly property string lastActionText: (mbState && mbState.lastActionText) ? String(mbState.lastActionText) : ""
    readonly property string lastActionTone: (mbState && mbState.lastActionTone) ? String(mbState.lastActionTone) : ""
    readonly property int actionSeq: (mbState && mbState.actionSeq !== undefined) ? Number(mbState.actionSeq) : 0
    readonly property int repaintSeq: (mbState && mbState.repaintSeq !== undefined) ? Number(mbState.repaintSeq) : 0
    readonly property int lastWrittenKey: (mbState && mbState.lastWrittenKey !== undefined) ? Number(mbState.lastWrittenKey) : -1

    readonly property var swatches: ["#1D4ED8", "#0F766E", "#15803D", "#B45309", "#BE123C", "#7C3AED", "#334155", "#000000"]
    readonly property var ledSwatches: ["#06B6D4", "#3B82F6", "#A855F7", "#22C55E", "#FACC15", "#F97316", "#EF4444", "#000000"]

    // Primary accent color derived from the active LED ring (powers the front accent bars + ambient glow)
    readonly property string ringAccentHex: {
        for (var i = 0; i < ledList.length; ++i) {
            if (!isDark(ledList[i]))
                return String(ledList[i])
        }
        return "#000000"
    }
    readonly property bool ringLit: !isDark(ringAccentHex)

    // Brief visual flash state for key write / full repaint confirmation
    property real repaintFlash: 0.0
    property int flashKeyIndex: -1
    property real keyFlash: 0.0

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
        return "#06B6D4"
    }

    function isDark(hex) {
        var c = String(hex || "#000000").replace("#", "")
        if (c.length !== 6) return true
        var r = parseInt(c.substring(0, 2), 16)
        var g = parseInt(c.substring(2, 4), 16)
        var b = parseInt(c.substring(4, 6), 16)
        return (r + g + b) < 30
    }

    function syncLabelInput() {
        if (selectedLcdIndex >= 0) {
            labelInput.text = String(keyAt(selectedLcdIndex).text || "")
        } else {
            labelInput.text = ""
        }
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

    function applyKeyFace(bgHex) {
        if (!root.canEditFace || typeof controller.setMiraboxKeyFace !== "function")
            return
        controller.setMiraboxKeyFace(root.selectedLcdIndex, labelInput.text, bgHex)
    }

    function commitLabelText() {
        if (root.selectedLcdIndex < 0)
            return
        applyKeyFace(String(root.keyAt(root.selectedLcdIndex).backgroundHex || ""))
    }

    Timer {
        id: hardwareTextDebounce
        interval: 180
        repeat: false
        onTriggered: root.commitLabelText()
    }

    onOutputBlockedChanged: if (outputBlocked) hardwareTextDebounce.stop()
    onIsHardwareChanged: hardwareTextDebounce.stop()
    onSelectedLcdIndexChanged: {
        hardwareTextDebounce.stop()
        syncLabelInput()
    }
    onMbStateChanged: {
        if (!labelInput.activeFocus)
            syncLabelInput()
    }
    onRepaintSeqChanged: {
        if (repaintSeq > 0)
            repaintPulseAnim.restart()
    }
    onActionSeqChanged: {
        if (actionSeq > 0 && lastWrittenKey >= 0) {
            flashKeyIndex = lastWrittenKey
            keyFlashAnim.restart()
        }
    }
    Component.onCompleted: syncLabelInput()

    SequentialAnimation {
        id: repaintPulseAnim
        NumberAnimation { target: root; property: "repaintFlash"; from: 0.0; to: 0.72; duration: 90; easing.type: Easing.OutQuad }
        NumberAnimation { target: root; property: "repaintFlash"; from: 0.72; to: 0.0; duration: 280; easing.type: Easing.InOutQuad }
    }

    SequentialAnimation {
        id: keyFlashAnim
        NumberAnimation { target: root; property: "keyFlash"; from: 0.0; to: 0.85; duration: 75; easing.type: Easing.OutQuad }
        NumberAnimation { target: root; property: "keyFlash"; from: 0.85; to: 0.0; duration: 260; easing.type: Easing.InOutQuad }
    }

    Item {
        id: canvas
        width: root.naturalWidth
        height: root.naturalHeight
        anchors.centerIn: parent
        scale: root.panelScale

        // =====================================================================
        // 1. Authentic Mirabox M18 Rounded Squircle Chassis + Perimeter Light Ring
        // =====================================================================
        Item {
            id: deviceShell
            x: Math.round((root.naturalWidth - width) / 2)
            y: 12
            width: 636
            height: 468

            // Soft desk ambient glow cast by the side LED strip
            Rectangle {
                anchors.fill: outerBody
                anchors.margins: -10
                radius: outerBody.radius + 10
                color: "transparent"
                border.width: 12
                border.color: root.ringLit ? root.ringAccentHex : "transparent"
                opacity: root.ringLit ? 0.14 : 0.0
            }

            // Outer sculpted dark casing rim
            Rectangle {
                id: outerBody
                anchors.fill: parent
                radius: 46
                gradient: Gradient {
                    GradientStop { position: 0.0; color: "#191B20" }
                    GradientStop { position: 1.0; color: "#0D0E11" }
                }
                border.width: 1.5
                border.color: "#2F343D"
            }

            // Recessed channel for the 24-LED continuous perimeter light guide
            Rectangle {
                id: ledGroove
                anchors.fill: outerBody
                anchors.margins: 4
                radius: 42
                color: "#090A0C"
                border.width: 4
                border.color: root.ringLit ? Qt.rgba(Qt.color(root.ringAccentHex).r,
                                                     Qt.color(root.ringAccentHex).g,
                                                     Qt.color(root.ringAccentHex).b, 0.78) : "#16181D"

                // 24 individual LED segments arranged seamlessly around the perimeter rim
                Repeater {
                    model: 24
                    delegate: Rectangle {
                        id: ledSeg
                        objectName: "miraboxLed_" + index
                        readonly property string colorHex: root.ledAt(index)
                        readonly property bool lit: !root.isDark(colorHex)
                        // Perimeter distribution: 7 top (0..6), 5 right (7..11), 7 bottom (12..18), 5 left (19..23)
                        readonly property int side: index < 7 ? 0 : (index < 12 ? 1 : (index < 19 ? 2 : 3))
                        readonly property int slot: side === 0 ? index : (side === 1 ? index - 7 : (side === 2 ? index - 12 : index - 19))
                        readonly property real cornerInset: 44
                        readonly property real spanX: ledGroove.width - cornerInset * 2
                        readonly property real spanY: ledGroove.height - cornerInset * 2
                        readonly property real segLenX: spanX / 7.0
                        readonly property real segLenY: spanY / 5.0

                        width: (side === 0 || side === 2) ? (segLenX + 4) : 6
                        height: (side === 1 || side === 3) ? (segLenY + 4) : 6
                        radius: 3
                        x: side === 0 ? (cornerInset + slot * segLenX - 2)
                            : (side === 1 ? (ledGroove.width - 6)
                            : (side === 2 ? (ledGroove.width - cornerInset - (slot + 1) * segLenX - 2) : 0))
                        y: side === 0 ? 0
                            : (side === 1 ? (cornerInset + slot * segLenY - 2)
                            : (side === 2 ? (ledGroove.height - 6)
                            : (ledGroove.height - cornerInset - (slot + 1) * segLenY - 2)))

                        color: lit ? colorHex : "#181B20"
                        opacity: lit ? 0.96 : 0.45

                        // Soft neon halo per LED segment
                        Rectangle {
                            anchors.centerIn: parent
                            width: parent.width + 8
                            height: parent.height + 8
                            radius: 7
                            color: ledSeg.colorHex
                            opacity: ledSeg.lit ? 0.28 : 0.0
                            z: -1
                        }
                    }
                }
            }

            // Inner matte soft-touch charcoal top deck (matching the real M18 faceplate)
            Rectangle {
                id: topDeck
                anchors.fill: outerBody
                anchors.margins: 11
                radius: 37
                gradient: Gradient {
                    GradientStop { position: 0.0; color: "#2D3138" }
                    GradientStop { position: 0.48; color: "#22252B" }
                    GradientStop { position: 1.0; color: "#191B20" }
                }
                border.width: 1
                border.color: "#3F4550"

                // Subtle top specular highlight along the matte bevel
                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.leftMargin: 34
                    anchors.rightMargin: 34
                    anchors.topMargin: 1
                    height: 1
                    color: "#FFFFFF"
                    opacity: 0.14
                }

                // Centered Mirabox silkscreen emblem at top (matches real photo)
                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 16
                    spacing: 6
                    opacity: 0.72

                    Rectangle {
                        width: 13
                        height: 13
                        radius: 3
                        anchors.verticalCenter: parent.verticalCenter
                        color: "transparent"
                        border.width: 1.4
                        border.color: "#7C838F"
                        Text {
                            anchors.centerIn: parent
                            text: "M"
                            color: "#7C838F"
                            font.pixelSize: 8
                            font.bold: true
                        }
                    }

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: "Mirabox"
                        color: "#868D9A"
                        font.pixelSize: 12
                        font.letterSpacing: 1.2
                        font.weight: Font.DemiBold
                    }
                }

                // Compact live status badge (clickable to reconnect when HID is offline)
                Rectangle {
                    id: statusBadge
                    objectName: "miraboxStatusBadge"
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.rightMargin: 28
                    anchors.topMargin: 13
                    height: 20
                    width: statusRow.implicitWidth + 16
                    radius: 10
                    color: !root.isHardware ? "#192A3D"
                        : (!root.outputBlocked ? "#133A25" : (root.hidOpen ? "#3B3112" : "#441B1E"))
                    border.width: 1
                    border.color: !root.isHardware ? "#2E5B88"
                        : (!root.outputBlocked ? "#22C55E" : (root.hidOpen ? "#D97706" : "#EF4444"))

                    Row {
                        id: statusRow
                        anchors.centerIn: parent
                        spacing: 5

                        Rectangle {
                            width: 6
                            height: 6
                            radius: 3
                            anchors.verticalCenter: parent.verticalCenter
                            color: !root.isHardware ? "#38BDF8"
                                : (!root.outputBlocked ? "#4ADE80" : (root.hidOpen ? "#FBBF24" : "#F87171"))
                        }

                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            color: "#E5E7EB"
                            font.pixelSize: 9
                            font.bold: true
                            text: !root.isHardware ? "SIMULATION"
                                : (!root.outputBlocked ? "HID · 已连接" : (root.hidOpen ? "HID · 输出不可用" : "HID · 未连接 (点击重连)"))
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        enabled: root.isHardware && !root.hidOpen
                        cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                        onClicked: {
                            if (controller && typeof controller.autoConnectHardware === "function")
                                controller.autoConnectHardware()
                        }
                    }
                }

                // -------------------------------------------------------------
                // 5x3 Square Transparent-Cap LCD Key Grid (recessed directly in matte deck)
                // -------------------------------------------------------------
                Grid {
                    id: keyGrid
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 46
                    columns: 5
                    rows: 3
                    spacing: 14

                    Repeater {
                        model: 15
                        delegate: Item {
                            id: keyCell
                            objectName: "miraboxKey_" + index
                            readonly property var keyData: root.keyAt(index)
                            readonly property bool isSelected: root.selectedControlId === keyData.id
                            readonly property bool isDown: Boolean(keyData.pressed) || keyMouse.pressed
                            readonly property bool isToggled: Boolean(keyData.toggled)
                            readonly property string imageUrl: (keyData.imageDataUrl !== undefined) ? String(keyData.imageDataUrl) : ""
                            readonly property string shownText: (keyData.displayText !== undefined && String(keyData.displayText).length > 0)
                                ? String(keyData.displayText)
                                : String(keyData.text || "")
                            readonly property bool isFlashing: root.flashKeyIndex === index && root.keyFlash > 0.01
                            width: 84
                            height: 84

                            // Milled individual square socket on the matte deck (single crisp highlight ring)
                            Rectangle {
                                anchors.fill: parent
                                radius: 13
                                color: "#08090C"
                                border.width: (keyCell.isSelected || keyCell.isDown) ? 1.8 : 1
                                border.color: keyCell.isDown ? "#FACC15"
                                    : (keyCell.isSelected ? "#38BDF8" : "#2D323A")
                            }

                            // Raised clear-acrylic keycap shell (shifts slightly down on press)
                            Rectangle {
                                id: keyCap
                                x: keyCell.isDown ? 4 : 3
                                y: keyCell.isDown ? 5 : 3
                                width: parent.width - (keyCell.isDown ? 8 : 6)
                                height: parent.height - (keyCell.isDown ? 8 : 6)
                                radius: 10
                                color: "#0F1115"
                                border.width: 1
                                border.color: "#22262E"

                                // Inner 1:1 64x64 hardware LCD viewport
                                Rectangle {
                                    id: keyScreen
                                    anchors.fill: parent
                                    anchors.margins: 4
                                    radius: 6
                                    color: "#000000"
                                    clip: true

                                    // Exact 64x64 hardware pixel buffer rendered by MiraboxKeyRenderer
                                    Image {
                                        id: hwPixels
                                        anchors.fill: parent
                                        visible: keyCell.imageUrl.length > 0
                                        source: keyCell.imageUrl
                                        fillMode: Image.Stretch
                                        smooth: true
                                        mipmap: true
                                        cache: false
                                    }

                                    // Fallback preview when rendered without C++ image buffer (e.g. QML unit tests)
                                    Rectangle {
                                        anchors.fill: parent
                                        visible: keyCell.imageUrl.length === 0
                                        radius: 5
                                        color: keyCell.isToggled ? "#F1F5F9" : String(keyCell.keyData.backgroundHex || "#1E293B")
                                        border.width: keyCell.isToggled ? 2 : 0
                                        border.color: "#10B981"

                                        Text {
                                            anchors.fill: parent
                                            anchors.margins: 6
                                            text: keyCell.shownText
                                            color: keyCell.isToggled ? "#0F172A" : String(keyCell.keyData.textHex || "#F8FAFC")
                                            font.pixelSize: 16
                                            font.bold: true
                                            wrapMode: Text.WordWrap
                                            fontSizeMode: Text.Fit
                                            minimumPixelSize: 8
                                            horizontalAlignment: Text.AlignHCenter
                                            verticalAlignment: Text.AlignVCenter
                                        }
                                    }

                                    // Authentic LCD backlight dimming veil (keeps colors rich instead of muddy gray)
                                    Rectangle {
                                        anchors.fill: parent
                                        color: "#000000"
                                        opacity: Math.max(0.0, Math.min(0.72, (1.0 - root.brightness / 100.0) * 0.72))
                                    }

                                    // Write / full-repaint confirmation sheen
                                    Rectangle {
                                        anchors.fill: parent
                                        color: "#E0F2FE"
                                        opacity: Math.max(root.repaintFlash * 0.4,
                                                          keyCell.isFlashing ? root.keyFlash * 0.45 : 0.0)
                                    }
                                }

                                // Subtle clear-acrylic top glass reflection
                                Rectangle {
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.top: parent.top
                                    anchors.margins: 1
                                    height: parent.height * 0.34
                                    radius: 9
                                    gradient: Gradient {
                                        GradientStop { position: 0.0; color: "#1CFFFFFF" }
                                        GradientStop { position: 1.0; color: "#00FFFFFF" }
                                    }
                                }
                            }

                            MouseArea {
                                id: keyMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onPressed: root.emitPress(keyCell.keyData, true)
                                onReleased: root.emitPress(keyCell.keyData, false)
                                onCanceled: root.emitPress(keyCell.keyData, false)
                            }
                        }
                    }
                }

                // -------------------------------------------------------------
                // Bottom Front Row: Left Glow Bar · 3 Round Tactile Buttons · Right Glow Bar
                // (Faithfully mirrors the real Mirabox M18 front layout)
                // -------------------------------------------------------------
                Item {
                    id: bottomRow
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: keyGrid.y + keyGrid.height + 24
                    width: keyGrid.width
                    height: 54

                    // Left recessed glowing accent dash
                    Rectangle {
                        anchors.left: parent.left
                        anchors.leftMargin: 12
                        anchors.verticalCenter: parent.verticalCenter
                        width: 58
                        height: 6
                        radius: 3
                        color: root.ringLit ? root.ringAccentHex : "#14161A"
                        border.width: 1
                        border.color: root.ringLit ? Qt.lighter(root.ringAccentHex, 1.35) : "#2C3038"

                        Rectangle {
                            anchors.centerIn: parent
                            width: parent.width + 14
                            height: parent.height + 12
                            radius: 10
                            color: root.ringAccentHex
                            opacity: root.ringLit ? 0.26 : 0.0
                            z: -1
                        }
                    }

                    // 3 circular domed matte-black physical buttons
                    Row {
                        anchors.centerIn: parent
                        spacing: 38

                        Repeater {
                            model: 3
                            delegate: Item {
                                id: btnCell
                                objectName: "miraboxButton_" + index
                                readonly property var keyData: root.keyAt(15 + index)
                                readonly property bool isSelected: root.selectedControlId === keyData.id
                                readonly property bool isDown: Boolean(keyData.pressed) || btnMouse.pressed
                                width: 48
                                height: 48

                                // Circular milled well
                                Rectangle {
                                    anchors.fill: parent
                                    radius: 24
                                    color: "#0A0B0E"
                                    border.width: btnCell.isSelected ? 1.8 : 1
                                    border.color: btnCell.isSelected ? "#38BDF8"
                                        : (btnCell.isDown ? "#FACC15" : "#343942")
                                }

                                // Circular domed tactile button cap
                                Rectangle {
                                    x: btnCell.isDown ? 4 : 3
                                    y: btnCell.isDown ? 5 : 3
                                    width: parent.width - (btnCell.isDown ? 8 : 6)
                                    height: parent.height - (btnCell.isDown ? 8 : 6)
                                    radius: width / 2
                                    gradient: Gradient {
                                        GradientStop { position: 0.0; color: btnCell.isDown ? "#1B1E23" : "#3C414A" }
                                        GradientStop { position: 0.55; color: btnCell.isDown ? "#1F2228" : "#272B32" }
                                        GradientStop { position: 1.0; color: btnCell.isDown ? "#292D34" : "#181B20" }
                                    }
                                    border.width: 1
                                    border.color: btnCell.isDown ? "#4B525E" : "#4E5562"

                                    // Concave inner dimple ring
                                    Rectangle {
                                        anchors.centerIn: parent
                                        width: parent.width - 10
                                        height: parent.height - 10
                                        radius: width / 2
                                        color: "transparent"
                                        border.width: 1
                                        border.color: "#14FFFFFF"
                                    }

                                    Text {
                                        anchors.centerIn: parent
                                        text: btnCell.keyData.label
                                        color: btnCell.isDown ? "#F8FAFC" : "#94A3B8"
                                        font.pixelSize: 11
                                        font.bold: true
                                    }
                                }

                                MouseArea {
                                    id: btnMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onPressed: root.emitPress(btnCell.keyData, true)
                                    onReleased: root.emitPress(btnCell.keyData, false)
                                    onCanceled: root.emitPress(btnCell.keyData, false)
                                }
                            }
                        }
                    }

                    // Right recessed glowing accent dash
                    Rectangle {
                        anchors.right: parent.right
                        anchors.rightMargin: 12
                        anchors.verticalCenter: parent.verticalCenter
                        width: 58
                        height: 6
                        radius: 3
                        color: root.ringLit ? root.ringAccentHex : "#14161A"
                        border.width: 1
                        border.color: root.ringLit ? Qt.lighter(root.ringAccentHex, 1.35) : "#2C3038"

                        Rectangle {
                            anchors.centerIn: parent
                            width: parent.width + 14
                            height: parent.height + 12
                            radius: 10
                            color: root.ringAccentHex
                            opacity: root.ringLit ? 0.26 : 0.0
                            z: -1
                        }
                    }
                }
            }
        }

        // =====================================================================
        // 2. Per-Key Face Bar (selected LCD key text + background color, direct apply)
        // =====================================================================
        Rectangle {
            id: keyEditorCard
            x: 20
            y: deviceShell.y + deviceShell.height + 12
            width: 720
            height: 50
            radius: 10
            color: "#15171B"
            border.width: 1
            border.color: "#2C3038"

            Row {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.leftMargin: 14
                spacing: 10
                height: 30

                Text {
                    width: 82
                    anchors.verticalCenter: parent.verticalCenter
                    text: root.selectedLcdIndex >= 0 ? ("按键 K" + (root.selectedLcdIndex + 1)) : "选择屏幕键"
                    color: "#CBD5E1"
                    font.pixelSize: 12
                    font.bold: true
                }

                Rectangle {
                    width: 248
                    height: 30
                    radius: 6
                    color: "#0A0B0E"
                    border.width: 1
                    border.color: labelInput.activeFocus ? "#38BDF8" : "#3A3F48"
                    opacity: root.canEditFace ? 1.0 : 0.4

                    TextInput {
                        id: labelInput
                        objectName: "miraboxLabelInput"
                        anchors.fill: parent
                        anchors.leftMargin: 9
                        anchors.rightMargin: 9
                        verticalAlignment: TextInput.AlignVCenter
                        color: "#F8FAFC"
                        selectionColor: "#0284C7"
                        selectedTextColor: "#FFFFFF"
                        font.pixelSize: 13
                        maximumLength: 24
                        clip: true
                        enabled: root.canEditFace
                        onTextEdited: {
                            if (root.isHardware) {
                                hardwareTextDebounce.restart()
                            } else {
                                root.commitLabelText()
                            }
                        }
                        onAccepted: {
                            hardwareTextDebounce.stop()
                            root.commitLabelText()
                        }
                        onEditingFinished: {
                            if (hardwareTextDebounce.running) {
                                hardwareTextDebounce.stop()
                                root.commitLabelText()
                            }
                        }
                    }
                }

                Repeater {
                    model: root.swatches
                    delegate: Rectangle {
                        id: swatchItem
                        objectName: "miraboxFaceSwatch_" + index
                        readonly property bool isCurrent: root.selectedLcdIndex >= 0
                            && String(root.keyAt(root.selectedLcdIndex).backgroundHex).toUpperCase() === String(modelData).toUpperCase()
                        width: 24
                        height: 24
                        anchors.verticalCenter: parent.verticalCenter
                        radius: 5
                        color: modelData
                        scale: swatchMouse.containsMouse ? 1.1 : 1.0
                        border.width: isCurrent ? 2 : 1
                        border.color: isCurrent ? "#38BDF8" : "#4B5159"
                        opacity: root.canEditFace ? 1.0 : 0.35

                        MouseArea {
                            id: swatchMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            enabled: root.canEditFace
                            cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                            onClicked: {
                                hardwareTextDebounce.stop()
                                root.applyKeyFace(String(modelData))
                            }
                        }
                    }
                }
            }
        }

        // =====================================================================
        // 3. Global Device Bar (separate from per-key card: global brightness, LED ring, repaint)
        // =====================================================================
        Rectangle {
            id: globalControlCard
            x: 20
            y: keyEditorCard.y + keyEditorCard.height + 10
            width: 720
            height: 82
            radius: 10
            color: "#15171B"
            border.width: 1
            border.color: "#2C3038"

            Column {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 14
                anchors.topMargin: 11
                anchors.bottomMargin: 11
                spacing: 10

                // Row 1: Global Brightness Slider + (Hardware) Repaint All
                Row {
                    spacing: 10
                    height: 26

                    Text {
                        width: 82
                        anchors.verticalCenter: parent.verticalCenter
                        text: "全局亮度 " + brightnessTrack.displayPercent + "%"
                        color: "#CBD5E1"
                        font.pixelSize: 12
                    }

                    Item {
                        id: brightnessTrack
                        objectName: "miraboxBrightness"
                        enabled: !root.outputBlocked
                        opacity: enabled ? 1 : 0.48
                        width: root.isHardware ? 506 : 598
                        height: 26

                        property bool dragging: false
                        property int dragPercent: root.brightness
                        readonly property int displayPercent: dragging ? dragPercent : root.brightness

                        function percentForX(mx) {
                            return Math.round(Math.max(0, Math.min(1, mx / Math.max(1, width))) * 100)
                        }

                        function commit(mx) {
                            var pct = percentForX(mx)
                            dragging = false
                            if (controller && typeof controller.setMiraboxBrightness === "function")
                                controller.setMiraboxBrightness(pct)
                        }

                        Rectangle {
                            anchors.verticalCenter: parent.verticalCenter
                            width: parent.width
                            height: 6
                            radius: 3
                            color: "#272A32"

                            Rectangle {
                                width: parent.width * brightnessTrack.displayPercent / 100.0
                                height: parent.height
                                radius: 3
                                color: "#06B6D4"
                            }
                        }

                        Rectangle {
                            x: brightnessTrack.width * brightnessTrack.displayPercent / 100.0 - width / 2
                            anchors.verticalCenter: parent.verticalCenter
                            width: 16
                            height: 16
                            radius: 8
                            color: brightnessMouse.pressed ? "#CFFAFE" : "#F4F4F5"
                            border.width: 1.5
                            border.color: "#0891B2"
                        }

                        MouseArea {
                            id: brightnessMouse
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onPressed: function(mouse) {
                                brightnessTrack.dragging = true
                                brightnessTrack.dragPercent = brightnessTrack.percentForX(mouse.x)
                            }
                            onPositionChanged: function(mouse) {
                                if (pressed)
                                    brightnessTrack.dragPercent = brightnessTrack.percentForX(mouse.x)
                            }
                            onReleased: function(mouse) { brightnessTrack.commit(mouse.x) }
                            onCanceled: brightnessTrack.dragging = false
                        }
                    }

                    Rectangle {
                        id: repaintButton
                        objectName: "miraboxRepaint"
                        enabled: !root.outputBlocked
                        visible: root.isHardware
                        width: 82
                        height: 26
                        radius: 6
                        color: repaintMouse.pressed ? "#3F3F46"
                            : (repaintMouse.containsMouse ? "#32353D" : "#24272E")
                        border.width: 1
                        border.color: root.outputBlocked ? "#3F434C" : "#525866"
                        opacity: root.outputBlocked ? 0.48 : 1.0

                        Text {
                            anchors.centerIn: parent
                            text: "全部重绘"
                            color: "#E4E4E7"
                            font.pixelSize: 12
                            font.weight: Font.Medium
                        }

                        MouseArea {
                            id: repaintMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                if (controller && typeof controller.pushMiraboxFaces === "function")
                                    controller.pushMiraboxFaces()
                            }
                        }
                    }
                }

                // Row 2: Global LED Ring Swatches
                Row {
                    spacing: 10
                    height: 24

                    Text {
                        width: 82
                        anchors.verticalCenter: parent.verticalCenter
                        text: "全局灯环"
                        color: "#CBD5E1"
                        font.pixelSize: 12
                    }

                    Repeater {
                        model: root.ledSwatches
                        delegate: Rectangle {
                            objectName: "miraboxLedSwatch_" + index
                            enabled: !root.outputBlocked
                            opacity: enabled ? 1 : 0.48
                            readonly property bool isCurrent: root.ringAccentHex.toUpperCase() === String(modelData).toUpperCase()
                            width: 24
                            height: 24
                            anchors.verticalCenter: parent.verticalCenter
                            radius: 12
                            color: modelData
                            scale: ledMouse.containsMouse ? 1.12 : 1.0
                            border.width: isCurrent ? 2 : 1
                            border.color: isCurrent ? "#F8FAFC" : "#525866"

                            MouseArea {
                                id: ledMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    if (controller && typeof controller.setMiraboxLedColor === "function")
                                        controller.setMiraboxLedColor(String(modelData))
                                }
                            }
                        }
                    }

                    Text {
                        visible: root.outputBlocked
                        anchors.verticalCenter: parent.verticalCenter
                        leftPadding: 10
                        text: "请先连接 HID 设备"
                        color: "#F59E0B"
                        font.pixelSize: 11
                    }
                }
            }
        }
    }
}
