import QtQuick

Item {
    id: root

    property var controller: null

    // Authentic Digidesign / Avid Command|8 faceplate proportions (real unit ~1.25:1)
    readonly property real naturalWidth: 880
    readonly property real naturalHeight: 700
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

    // Authentic Digidesign Command|8 color palette (blue-slate wings, brushed silver fader bay, amber LCD)
    readonly property color wingTop: "#545F6E"
    readonly property color wingMid: "#4A5463"
    readonly property color wingLow: "#3E4754"
    readonly property color hoodColor: "#46515F"
    readonly property color silverTop: "#D9DCE0"
    readonly property color silverMid: "#C9CDD2"
    readonly property color silverLow: "#BCC1C7"
    readonly property color lcdBg: "#12100B"
    readonly property color lcdAmber: "#FFBE4F"
    readonly property color wingLabel: "#D3DBE4"
    readonly property color wingSubLabel: "#AEB8C4"
    readonly property color silverInk: "#2B313A"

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
            accentHex: fallbackAccent || "#5CE65C"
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

    // Authentic miniature black Phillips faceplate screw
    component FaceScrew: Rectangle {
        width: 7
        height: 7
        radius: 3.5
        color: "#1B1F24"
        border.width: 0.6
        border.color: "#68707A"

        Rectangle { anchors.centerIn: parent; width: 4; height: 1; color: "#080A0C" }
        Rectangle { anchors.centerIn: parent; width: 1; height: 4; color: "#080A0C" }
    }

    // Authentic Command|8 round dark charcoal tactile button with bottom embedded LED window
    component C8RoundButton: Item {
        id: rbtn

        property string buttonId: ""
        property string caption: ""
        property string labelPosition: "top" // "top" | "left" | "none"
        property bool pressed: false
        property bool ledOn: false
        property color ledColor: "#5CFF6B"
        property bool selected: false
        property real diameter: 24
        property bool onSilver: false
        property int labelFontSize: 7

        implicitWidth: diameter
        implicitHeight: diameter

        property bool _localDown: false
        readonly property bool isDown: pressed || _localDown

        // Optional printed silkscreen label above or left of the button
        Text {
            visible: rbtn.caption.length > 0 && rbtn.labelPosition === "top"
            anchors.bottom: capWrap.top
            anchors.bottomMargin: 2
            anchors.horizontalCenter: capWrap.horizontalCenter
            width: Math.max(rbtn.diameter + 22, 44)
            horizontalAlignment: Text.AlignHCenter
            text: rbtn.caption
            color: rbtn.isDown
                ? (rbtn.onSilver ? "#0284C7" : "#7DD3FC")
                : (rbtn.onSilver ? root.silverInk : root.wingLabel)
            font.pixelSize: rbtn.labelFontSize
            font.weight: rbtn.isDown ? Font.Bold : Font.DemiBold
            wrapMode: Text.WordWrap
            lineHeight: 0.95
        }

        Text {
            visible: rbtn.caption.length > 0 && rbtn.labelPosition === "left"
            anchors.right: capWrap.left
            anchors.rightMargin: 4
            anchors.verticalCenter: capWrap.verticalCenter
            width: 48
            horizontalAlignment: Text.AlignRight
            text: rbtn.caption
            color: rbtn.isDown ? "#7DD3FC" : root.wingLabel
            font.pixelSize: 7
            font.weight: rbtn.isDown ? Font.Bold : Font.DemiBold
            wrapMode: Text.WordWrap
            lineHeight: 0.95
        }

        Item {
            id: capWrap
            anchors.centerIn: parent
            width: rbtn.diameter
            height: rbtn.diameter
            scale: rbtn.isDown ? 0.90 : 1.0
            anchors.verticalCenterOffset: rbtn.isDown ? 1.2 : 0.0

            Behavior on scale {
                NumberAnimation { duration: 40; easing.type: Easing.OutQuad }
            }

            // Vivid cyan press halo when physically or locally pressed
            Rectangle {
                visible: rbtn.isDown
                anchors.fill: parent
                anchors.margins: -4.5
                radius: width / 2
                color: "#38BDF8"
                opacity: 0.55
            }

            // Recessed bezel cutout
            Rectangle {
                anchors.fill: parent
                anchors.margins: -1.5
                radius: width / 2
                color: "#1B2027"
                border.width: rbtn.isDown ? 2.0 : (rbtn.selected ? 1.6 : 0.8)
                border.color: rbtn.isDown ? "#7DD3FC" : (rbtn.selected ? "#4A90FF" : (rbtn.onSilver ? "#8A929C" : "#2D343E"))
            }

            // Soft LED glow halo when lit
            Rectangle {
                visible: rbtn.ledOn
                anchors.fill: parent
                anchors.margins: -2.6
                radius: width / 2
                color: rbtn.ledColor
                opacity: 0.36
            }

            // Domed charcoal-slate circular cap (illuminates vivid cyan-blue when pressed)
            Rectangle {
                anchors.fill: parent
                radius: width / 2
                border.width: rbtn.isDown ? 1.6 : 0.9
                border.color: rbtn.isDown ? "#BAE6FD" : (rbtn.ledOn ? rbtn.ledColor : "#5E6875")

                gradient: Gradient {
                    GradientStop { position: 0.0; color: rbtn.isDown ? "#38BDF8" : "#4E5764" }
                    GradientStop { position: 0.55; color: rbtn.isDown ? "#0284C7" : "#343B45" }
                    GradientStop { position: 1.0; color: rbtn.isDown ? "#0369A1" : "#21262D" }
                }

                // Bottom-edge embedded LED slit (signature Command|8 round button look)
                Rectangle {
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 2.5
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: parent.width * 0.44
                    height: 3.2
                    radius: 1.6
                    color: rbtn.ledOn ? rbtn.ledColor : (rbtn.isDown ? "#E0F2FE" : "#191E24")
                    border.width: 0.4
                    border.color: (rbtn.ledOn || rbtn.isDown) ? "#E8FFE8" : "#2C323B"
                }
            }
        }

        MouseArea {
            anchors.fill: capWrap
            anchors.margins: -2
            cursorShape: Qt.PointingHandCursor
            onPressed: function(mouse) {
                mouse.accepted = true
                rbtn._localDown = true
                root.emitButtonPress(rbtn.buttonId, rbtn.caption.length > 0 ? rbtn.caption : rbtn.buttonId, true)
            }
            onReleased: {
                if (rbtn._localDown) {
                    rbtn._localDown = false
                    root.emitButtonPress(rbtn.buttonId, rbtn.caption.length > 0 ? rbtn.caption : rbtn.buttonId, false)
                }
            }
            onCanceled: {
                if (rbtn._localDown) {
                    rbtn._localDown = false
                    root.emitButtonPress(rbtn.buttonId, rbtn.caption.length > 0 ? rbtn.caption : rbtn.buttonId, false)
                }
            }
        }
    }

    // Authentic Command|8 square dark Solo / Mute button on the silver strip
    component C8SquareButton: Item {
        id: sbtn

        property string buttonId: ""
        property string caption: ""
        property bool pressed: false
        property bool ledOn: false
        property color ledColor: "#FBBF24"
        property bool selected: false

        implicitWidth: 23
        implicitHeight: 22

        property bool _localDown: false
        readonly property bool isDown: pressed || _localDown

        Text {
            anchors.bottom: box.top
            anchors.bottomMargin: 1.5
            anchors.horizontalCenter: box.horizontalCenter
            text: sbtn.caption
            color: sbtn.isDown ? "#0284C7" : root.silverInk
            font.pixelSize: 7
            font.weight: sbtn.isDown ? Font.Bold : Font.DemiBold
        }

        Item {
            id: box
            anchors.centerIn: parent
            width: parent.width
            height: parent.height
            scale: sbtn.isDown ? 0.90 : 1.0
            anchors.verticalCenterOffset: sbtn.isDown ? 1.2 : 0.0

            Behavior on scale {
                NumberAnimation { duration: 40; easing.type: Easing.OutQuad }
            }

            // Vivid press halo
            Rectangle {
                visible: sbtn.isDown
                anchors.fill: parent
                anchors.margins: -4.0
                radius: 6
                color: "#38BDF8"
                opacity: 0.55
            }

            Rectangle {
                anchors.fill: parent
                anchors.margins: -1.3
                radius: 3.5
                color: "#1B2027"
                border.width: sbtn.isDown ? 1.8 : (sbtn.selected ? 1.6 : 0.8)
                border.color: sbtn.isDown ? "#7DD3FC" : (sbtn.selected ? "#4A90FF" : "#8A929C")
            }

            Rectangle {
                visible: sbtn.ledOn
                anchors.fill: parent
                anchors.margins: -2.4
                radius: 4.5
                color: sbtn.ledColor
                opacity: 0.36
            }

            Rectangle {
                anchors.fill: parent
                radius: 2.5
                border.width: sbtn.isDown ? 1.4 : 0.8
                border.color: sbtn.isDown ? "#BAE6FD" : (sbtn.ledOn ? sbtn.ledColor : "#565F6B")

                gradient: Gradient {
                    GradientStop { position: 0.0; color: sbtn.isDown ? "#38BDF8" : "#444C58" }
                    GradientStop { position: 0.55; color: sbtn.isDown ? "#0284C7" : "#2D333C" }
                    GradientStop { position: 1.0; color: sbtn.isDown ? "#0369A1" : "#1E232A" }
                }

                // Bottom LED slit matching the real red Mute / amber Solo window
                Rectangle {
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 2.2
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: parent.width * 0.56
                    height: 3.2
                    radius: 1.5
                    color: sbtn.ledOn ? sbtn.ledColor : (sbtn.isDown ? "#E0F2FE" : "#161A20")
                }
            }
        }

        MouseArea {
            anchors.fill: box
            anchors.margins: -2
            cursorShape: Qt.PointingHandCursor
            onPressed: function(mouse) {
                mouse.accepted = true
                sbtn._localDown = true
                root.emitButtonPress(sbtn.buttonId, sbtn.caption, true)
            }
            onReleased: {
                if (sbtn._localDown) {
                    sbtn._localDown = false
                    root.emitButtonPress(sbtn.buttonId, sbtn.caption, false)
                }
            }
            onCanceled: {
                if (sbtn._localDown) {
                    sbtn._localDown = false
                    root.emitButtonPress(sbtn.buttonId, sbtn.caption, false)
                }
            }
        }
    }

    // Authentic Command|8 wide pill-shaped transport button (RTZ, REW, FWD, STOP, PLAY, REC)
    component C8TransportButton: Item {
        id: tbtn

        property string buttonId: ""
        property string caption: ""
        property string glyph: ""
        property bool pressed: false
        property bool ledOn: false
        property color glyphColor: "#E5EAF0"
        property color ledColor: "#5CFF6B"
        property bool selected: false
        property bool isPlayDot: false
        property bool isRecDot: false

        implicitWidth: 38
        implicitHeight: 22

        property bool _localDown: false
        readonly property bool isDown: pressed || _localDown

        Text {
            anchors.bottom: pill.top
            anchors.bottomMargin: 2
            anchors.horizontalCenter: pill.horizontalCenter
            text: tbtn.caption
            color: tbtn.isDown ? "#7DD3FC" : root.wingLabel
            font.pixelSize: 7
            font.weight: tbtn.isDown ? Font.Bold : Font.DemiBold
        }

        Item {
            id: pill
            anchors.fill: parent
            scale: tbtn.isDown ? 0.91 : 1.0
            anchors.verticalCenterOffset: tbtn.isDown ? 1.2 : 0.0

            Behavior on scale {
                NumberAnimation { duration: 40; easing.type: Easing.OutQuad }
            }

            // Vivid press halo
            Rectangle {
                visible: tbtn.isDown
                anchors.fill: parent
                anchors.margins: -4.0
                radius: height / 2 + 4
                color: "#38BDF8"
                opacity: 0.55
            }

            Rectangle {
                anchors.fill: parent
                anchors.margins: -1.4
                radius: height / 2 + 1
                color: "#1B2027"
                border.width: tbtn.isDown ? 2.0 : (tbtn.selected ? 1.6 : 0.8)
                border.color: tbtn.isDown ? "#7DD3FC" : (tbtn.selected ? "#4A90FF" : "#2D343E")
            }

            Rectangle {
                visible: tbtn.ledOn
                anchors.fill: parent
                anchors.margins: -2.6
                radius: height / 2 + 2
                color: tbtn.ledColor
                opacity: 0.40
            }

            Rectangle {
                anchors.fill: parent
                radius: height / 2
                border.width: tbtn.isDown ? 1.6 : 0.9
                border.color: tbtn.isDown ? "#BAE6FD" : (tbtn.ledOn ? tbtn.ledColor : "#6B7685")

                gradient: Gradient {
                    GradientStop { position: 0.0; color: tbtn.isDown ? "#38BDF8" : "#687382" }
                    GradientStop { position: 0.5; color: tbtn.isDown ? "#0284C7" : "#4B5563" }
                    GradientStop { position: 1.0; color: tbtn.isDown ? "#0369A1" : "#343B46" }
                }

                // Play green dot / Rec red dot (or crisp white transport icon)
                Rectangle {
                    visible: tbtn.isPlayDot || tbtn.isRecDot
                    anchors.centerIn: parent
                    width: 10
                    height: 10
                    radius: 5
                    color: tbtn.isRecDot
                        ? (tbtn.ledOn ? "#FF4444" : "#C93232")
                        : (tbtn.ledOn ? "#4CFF78" : "#2AA34A")
                    border.width: 0.6
                    border.color: "#1F252D"
                }

                Text {
                    visible: !tbtn.isPlayDot && !tbtn.isRecDot
                    anchors.centerIn: parent
                    text: tbtn.glyph
                    color: tbtn.ledOn ? "#FFFFFF" : tbtn.glyphColor
                    font.pixelSize: 9
                    font.bold: true
                }
            }
        }

        MouseArea {
            anchors.fill: pill
            cursorShape: Qt.PointingHandCursor
            onPressed: function(mouse) {
                mouse.accepted = true
                tbtn._localDown = true
                root.emitButtonPress(tbtn.buttonId, tbtn.caption, true)
            }
            onReleased: {
                if (tbtn._localDown) {
                    tbtn._localDown = false
                    root.emitButtonPress(tbtn.buttonId, tbtn.caption, false)
                }
            }
            onCanceled: {
                if (tbtn._localDown) {
                    tbtn._localDown = false
                    root.emitButtonPress(tbtn.buttonId, tbtn.caption, false)
                }
            }
        }
    }

    // Authentic Command|8 Endless Rotary Encoder with 11-LED lime-green collar
    component C8EncoderKnob: Item {
        id: enc

        implicitWidth: 46
        implicitHeight: 46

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

            // 11-segment lime-green LED ring around encoder on brushed silver deck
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
                        visible: seg.lit
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: 0.5
                        width: 5.5
                        height: 5.5
                        radius: 2.75
                        color: "#7CFF5B"
                        opacity: 0.40
                    }

                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: 1.5
                        width: 3.4
                        height: 3.4
                        radius: 1.7
                        color: seg.lit ? "#88FF66" : "#8E949B"
                        border.width: 0.4
                        border.color: seg.lit ? "#EAFFDF" : "#666C74"
                    }
                }
            }

            // Dark blue-grey ribbed endless encoder cap
            Rectangle {
                anchors.centerIn: parent
                width: dialArea.width * 0.64
                height: width
                radius: width / 2
                border.width: enc.selected ? 1.6 : 1.0
                border.color: enc.selected ? "#4A90FF" : "#2D343E"

                gradient: Gradient {
                    GradientStop { position: 0.0; color: "#687483" }
                    GradientStop { position: 0.45; color: "#47515E" }
                    GradientStop { position: 1.0; color: "#272E37" }
                }

                // Inner subtle brushed top dish
                Rectangle {
                    anchors.centerIn: parent
                    width: parent.width * 0.72
                    height: width
                    radius: width / 2
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: "#7B8797" }
                        GradientStop { position: 1.0; color: "#4C5664" }
                    }
                    border.width: 0.6
                    border.color: "#8E99A8"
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

    // Authentic Command|8 100mm Motorized Fader on brushed silver faceplate with sculpted silver saddle cap
    component C8MotorFader: Item {
        id: fader

        implicitWidth: 54
        implicitHeight: 292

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

        readonly property var dbScale: [
            { label: "+6",  frac: 0.02, unity: false },
            { label: "+3",  frac: 0.13, unity: false },
            { label: "0",   frac: 0.24, unity: true  },
            { label: "-5",  frac: 0.35, unity: false },
            { label: "-10", frac: 0.46, unity: false },
            { label: "-15", frac: 0.56, unity: false },
            { label: "-20", frac: 0.65, unity: false },
            { label: "-30", frac: 0.74, unity: false },
            { label: "-40", frac: 0.82, unity: false },
            { label: "-50", frac: 0.88, unity: false },
            { label: "-60", frac: 0.94, unity: false },
            { label: "∞",   frac: 0.99, unity: false }
        ]

        // Selection / touch highlight outline on silver strip
        Rectangle {
            anchors.fill: parent
            radius: 3
            color: "transparent"
            border.width: fader.isTouched ? 1.6 : (fader.selected ? 1.4 : 0)
            border.color: fader.isTouched ? "#F59E0B" : "#2563EB"
        }

        // Top faceplate screw (replaced by TOUCH badge when touched)
        FaceScrew {
            visible: !touchBadge.visible
            anchors.top: parent.top
            anchors.topMargin: 5
            anchors.horizontalCenter: parent.horizontalCenter
        }

        Rectangle {
            id: touchBadge
            objectName: "faderTouchBadge"
            visible: fader.isTouched
            anchors.top: parent.top
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.topMargin: 2
            width: 44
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

        // Bottom faceplate screw
        FaceScrew {
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 5
            anchors.horizontalCenter: parent.horizontalCenter
        }

        Item {
            id: trackZone
            anchors.fill: parent
            anchors.topMargin: 16
            anchors.bottomMargin: 16

            readonly property real capWidth: 22
            readonly property real capHeight: 38
            readonly property real topMargin: capHeight / 2 + 2
            readonly property real travel: Math.max(40, height - capHeight - 4)
            readonly property real slotX: Math.round(width * 0.56)

            function yForNorm(v) {
                return topMargin + travel * (1.0 - Math.max(0.0, Math.min(1.0, v)))
            }

            function normForY(my) {
                if (travel <= 0) return 0.0
                return Math.max(0.0, Math.min(1.0, 1.0 - ((my - topMargin) / travel)))
            }

            // Printed dark dB scale on silver faceplate matching real Command|8 silkscreen
            Repeater {
                model: fader.dbScale
                delegate: Item {
                    required property var modelData
                    y: Math.round(trackZone.topMargin + trackZone.travel * modelData.frac) - 5
                    width: trackZone.width
                    height: 10

                    Text {
                        x: 1
                        width: Math.max(14, trackZone.slotX - 13)
                        anchors.verticalCenter: parent.verticalCenter
                        horizontalAlignment: Text.AlignRight
                        text: modelData.label
                        font.pixelSize: modelData.unity ? 7 : 6
                        font.bold: modelData.unity
                        color: "#333A44"
                    }

                    Rectangle {
                        x: trackZone.slotX - 11
                        anchors.verticalCenter: parent.verticalCenter
                        width: modelData.unity ? 8 : 6
                        height: modelData.unity ? 1.6 : 0.9
                        color: modelData.unity ? "#1C2128" : "#565E68"
                    }

                    Rectangle {
                        x: trackZone.slotX + 4
                        anchors.verticalCenter: parent.verticalCenter
                        width: modelData.unity ? 9 : 6
                        height: modelData.unity ? 1.6 : 0.9
                        color: modelData.unity ? "#1C2128" : "#565E68"
                    }
                }
            }

            // Deep black felt-lined 100mm fader slot
            Rectangle {
                x: trackZone.slotX - 2.2
                y: trackZone.topMargin - 6
                width: 4.4
                height: trackZone.travel + 12
                radius: 2
                color: "#0C0E11"
                border.width: 0.7
                border.color: "#7E8690"
            }

            // Software target recall indicator bar
            Rectangle {
                visible: fader.targetDiffers
                x: trackZone.slotX - (trackZone.capWidth + 6) / 2
                y: trackZone.yForNorm(fader.clampedTarget) - 1.5
                width: trackZone.capWidth + 6
                height: 3
                radius: 1.5
                color: "#0EA5E9"
            }

            // Iconic Digidesign contoured metallic-silver sculpted saddle fader cap
            Item {
                x: trackZone.slotX - trackZone.capWidth / 2
                y: trackZone.yForNorm(fader.clampedPos) - trackZone.capHeight / 2
                width: trackZone.capWidth
                height: trackZone.capHeight

                // Drop shadow on silver deck
                Rectangle {
                    x: 1.5
                    y: 3
                    width: parent.width
                    height: parent.height
                    radius: 8
                    color: "#000000"
                    opacity: 0.28
                }

                // Sculpted satin-silver saddle cap body
                Rectangle {
                    anchors.fill: parent
                    radius: 7
                    border.width: fader.isTouched ? 1.4 : 0.9
                    border.color: fader.isTouched ? "#F59E0B" : "#6A727D"

                    gradient: Gradient {
                        GradientStop { position: 0.00; color: "#E8ECF1" }
                        GradientStop { position: 0.24; color: "#BAC2CC" }
                        GradientStop { position: 0.50; color: "#9099A6" }
                        GradientStop { position: 0.76; color: "#C5CCD6" }
                        GradientStop { position: 1.00; color: "#EEF1F5" }
                    }

                    // Ergonomic concave center finger dish
                    Rectangle {
                        anchors.centerIn: parent
                        width: parent.width - 5
                        height: 14
                        radius: 4
                        color: "#B4BCC7"
                        border.width: 0.5
                        border.color: "#7D8591"

                        Rectangle {
                            anchors.centerIn: parent
                            width: parent.width - 3
                            height: 1.6
                            color: "#2B313A"
                        }
                    }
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
    }

    // Decorative analog-only pot (Control Room Level / Headphones Level) matching real hardware
    component AnalogKnob: Item {
        property string caption: ""
        implicitWidth: 34
        implicitHeight: 34

        Text {
            anchors.bottom: knobBody.top
            anchors.bottomMargin: 2
            anchors.horizontalCenter: knobBody.horizontalCenter
            text: parent.caption
            color: root.wingSubLabel
            font.pixelSize: 7
        }

        Rectangle {
            id: knobBody
            anchors.centerIn: parent
            width: 28
            height: 28
            radius: 14
            border.width: 1
            border.color: "#22272F"
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#586371" }
                GradientStop { position: 1.0; color: "#262C35" }
            }

            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 3
                width: 2
                height: 8
                radius: 1
                color: "#DCE3EC"
            }
        }
    }

    // =========================================================================
    // Scaled Outer Chassis Container (880 x 700 — Authentic Digidesign Command|8)
    // =========================================================================
    Item {
        id: chassisContainer
        width: root.naturalWidth
        height: root.naturalHeight
        anchors.centerIn: parent
        scale: root.panelScale

        // Outer metallic blue-slate Command|8 enclosure
        Rectangle {
            anchors.fill: parent
            radius: 12
            border.width: 1.5
            border.color: "#2C333D"
            gradient: Gradient {
                GradientStop { position: 0.0; color: root.wingTop }
                GradientStop { position: 0.55; color: root.wingMid }
                GradientStop { position: 1.0; color: root.wingLow }
            }
        }

        // ---------------------------------------------------------------------
        // 1. TOP HOOD: Digidesign Badge + Wide 2x56 Amber LCD + Online Pill
        // ---------------------------------------------------------------------
        Rectangle {
            id: topHood
            x: 6
            y: 6
            width: root.naturalWidth - 12
            height: 76
            radius: 8
            color: root.hoodColor
            border.width: 1
            border.color: "#333B46"

            // Iconic Digidesign oval blue 'd' badge on left
            Rectangle {
                x: 26
                y: 22
                width: 30
                height: 36
                radius: 15
                color: "#2E75B6"
                border.width: 1.5
                border.color: "#7BAEDB"

                Text {
                    anchors.centerIn: parent
                    text: "d"
                    color: "#FFFFFF"
                    font.pixelSize: 22
                    font.bold: true
                    font.italic: true
                }
            }

            // Wide 2-Row x 8-Cell Amber-Gold LCD Scribble Strip (aligned over the 8 strips)
            Rectangle {
                id: lcdFrame
                x: 118
                y: 8
                width: 468
                height: 60
                radius: 5
                color: "#090806"
                border.width: 1.6
                border.color: "#2B323C"

                Rectangle {
                    anchors.fill: parent
                    anchors.margins: 3
                    radius: 3
                    color: root.lcdBg
                    border.width: 0.8
                    border.color: "#3A2C14"

                    Row {
                        anchors.fill: parent
                        anchors.margins: 3
                        spacing: 2

                        Repeater {
                            model: 8
                            delegate: Rectangle {
                                required property int index
                                objectName: "command8LcdCell_" + index
                                readonly property var s: root.stripAt(index)
                                width: Math.floor((lcdFrame.width - 12 - 14) / 8)
                                height: parent.height
                                color: Qt.rgba(1, 0.75, 0.3, 0.03)

                                Text {
                                    anchors.top: parent.top
                                    anchors.topMargin: 5
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    horizontalAlignment: Text.AlignHCenter
                                    text: String(s.lcdTop || ("CH " + (index + 1)))
                                    color: root.lcdAmber
                                    font.family: root.monoFontFamily
                                    font.pixelSize: 10
                                    font.bold: true
                                    elide: Text.ElideRight
                                }

                                Text {
                                    anchors.bottom: parent.bottom
                                    anchors.bottomMargin: 5
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    horizontalAlignment: Text.AlignHCenter
                                    text: String(s.lcdBottom || "PAN 0")
                                    color: "#E8A63C"
                                    font.family: root.monoFontFamily
                                    font.pixelSize: 9
                                    elide: Text.ElideRight
                                }
                            }
                        }
                    }
                }
            }

            // Online / Offline Heartbeat Status Pill (`90 00 7F`) on right hood
            Rectangle {
                id: onlineBadge
                objectName: "command8OnlineBadge"
                anchors.right: parent.right
                anchors.rightMargin: 16
                anchors.verticalCenter: parent.verticalCenter
                height: 24
                width: badgeRow.implicitWidth + 18
                radius: 12
                color: root.isOnline ? "#133522" : "#2D2514"
                border.width: 1
                border.color: root.isOnline ? "#22C55E" : "#F59E0B"

                Row {
                    id: badgeRow
                    anchors.centerIn: parent
                    spacing: 6

                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        width: 7
                        height: 7
                        radius: 3.5
                        color: root.isOnline ? "#4ADE80" : "#FBBF24"
                    }

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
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

        // ---------------------------------------------------------------------
        // 2. LEFT WING: Console View (A-E), Display Mode, Pan/Send/Insert, Default, Mon/Ø, Modifiers
        // ---------------------------------------------------------------------
        Rectangle {
            id: leftWing
            x: 12
            y: 90
            width: 100
            height: 598
            radius: 4
            color: "#434D5B"
            border.width: 1
            border.color: "#5D6877"

            // Console View A..E (left column)
            Text {
                x: 4
                y: 8
                width: 46
                horizontalAlignment: Text.AlignHCenter
                text: "Console\nView"
                color: root.wingLabel
                font.pixelSize: 7
                font.weight: Font.DemiBold
                lineHeight: 0.95
            }

            Repeater {
                model: [
                    { id: "view.a", lbl: "A", y: 34 },
                    { id: "view.b", lbl: "B", y: 74 },
                    { id: "view.c", lbl: "C", y: 114 },
                    { id: "view.d", lbl: "D", y: 154 },
                    { id: "view.e", lbl: "E", y: 194 }
                ]
                delegate: Item {
                    required property var modelData
                    readonly property var st: root.buttonById(modelData.id, modelData.lbl, "#5CFF6B")
                    x: 18
                    y: modelData.y
                    width: 24
                    height: 24

                    Text {
                        anchors.right: parent.left
                        anchors.rightMargin: 4
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData.lbl
                        color: root.wingLabel
                        font.pixelSize: 8
                        font.bold: true
                    }

                    C8RoundButton {
                        anchors.fill: parent
                        buttonId: modelData.id
                        caption: ""
                        labelPosition: "none"
                        pressed: Boolean(st.pressed)
                        ledOn: Boolean(st.ledOn)
                        ledColor: "#5CFF6B"
                        selected: root.selectedControlId === modelData.id
                    }
                }
            }

            // Right column of Left Wing: Display Mode, Pan, Send, Insert
            C8RoundButton {
                readonly property var st: root.buttonById("ui.display_mode", "Display Mode", "#5CFF6B")
                x: 62
                y: 34
                buttonId: "ui.display_mode"
                caption: "Display\nMode"
                pressed: Boolean(st.pressed)
                ledOn: Boolean(st.ledOn)
                ledColor: "#5CFF6B"
                selected: root.selectedControlId === "ui.display_mode"
            }

            Repeater {
                model: [
                    { id: "mode.pan",    lbl: "Pan",    y: 114 },
                    { id: "mode.send",   lbl: "Send",   y: 154 },
                    { id: "mode.insert", lbl: "Insert", y: 194 }
                ]
                delegate: C8RoundButton {
                    required property var modelData
                    readonly property var st: root.buttonById(modelData.id, modelData.lbl, "#5CFF6B")
                    x: 62
                    y: modelData.y
                    buttonId: modelData.id
                    caption: modelData.lbl
                    pressed: Boolean(st.pressed)
                    ledOn: Boolean(st.ledOn)
                    ledColor: "#5CFF6B"
                    selected: root.selectedControlId === modelData.id
                }
            }

            // Divider line
            Rectangle { x: 8; y: 232; width: 84; height: 1; color: "#5E6978" }

            // Default & Mon/Ø
            C8RoundButton {
                readonly property var st: root.buttonById("mod.default", "Default", "#FBBF24")
                x: 18
                y: 254
                buttonId: "mod.default"
                caption: "Default"
                pressed: Boolean(st.pressed)
                ledOn: Boolean(st.ledOn)
                ledColor: "#FBBF24"
                selected: root.selectedControlId === "mod.default"
            }

            C8RoundButton {
                readonly property var st: root.buttonById("mod.mon", "Mon/Ø", "#FBBF24")
                x: 62
                y: 254
                buttonId: "mod.mon"
                caption: "Mon/Ø"
                pressed: Boolean(st.pressed)
                ledOn: Boolean(st.ledOn)
                ledColor: "#FBBF24"
                selected: root.selectedControlId === "mod.mon"
            }

            // Divider line before Modifiers
            Rectangle { x: 8; y: 294; width: 84; height: 1; color: "#5E6978" }

            // Modifiers 2x2: Shift/Add, Opt/Alt, Ctl/Clutch, Cmd
            C8RoundButton {
                readonly property var st: root.buttonById("mod.shift", "Shift/Add", "#F59E0B")
                x: 18
                y: 318
                buttonId: "mod.shift"
                caption: "Shift/Add"
                pressed: Boolean(st.pressed)
                ledOn: Boolean(st.ledOn)
                ledColor: "#F59E0B"
                selected: root.selectedControlId === "mod.shift"
            }

            C8RoundButton {
                readonly property var st: root.buttonById("mod.opt", "Opt/Alt", "#F59E0B")
                x: 62
                y: 318
                buttonId: "mod.opt"
                caption: "Opt/Alt"
                pressed: Boolean(st.pressed)
                ledOn: Boolean(st.ledOn)
                ledColor: "#F59E0B"
                selected: root.selectedControlId === "mod.opt"
            }

            C8RoundButton {
                readonly property var st: root.buttonById("mod.ctl", "Ctl/Clutch", "#F59E0B")
                x: 18
                y: 362
                buttonId: "mod.ctl"
                caption: "Ctl/Clutch"
                pressed: Boolean(st.pressed)
                ledOn: Boolean(st.ledOn)
                ledColor: "#F59E0B"
                selected: root.selectedControlId === "mod.ctl"
            }

            C8RoundButton {
                readonly property var st: root.buttonById("mod.cmd", "Cmd", "#F59E0B")
                x: 62
                y: 362
                buttonId: "mod.cmd"
                caption: "Cmd"
                pressed: Boolean(st.pressed)
                ledOn: Boolean(st.ledOn)
                ledColor: "#F59E0B"
                selected: root.selectedControlId === "mod.cmd"
            }

            Text {
                x: 0
                y: 394
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: "Modifiers"
                color: root.wingSubLabel
                font.pixelSize: 8
                font.weight: Font.DemiBold
            }
        }

        // ---------------------------------------------------------------------
        // 3. CENTER BRUSHED SILVER 8-CHANNEL BAY (EQ..ESC Top Bar + 8 Strips)
        // ---------------------------------------------------------------------
        Rectangle {
            id: centerBay
            x: 118
            y: 90
            width: 468
            height: 598
            radius: 3
            border.width: 1
            border.color: "#8D949E"

            gradient: Gradient {
                GradientStop { position: 0.0; color: root.silverTop }
                GradientStop { position: 0.5; color: root.silverMid }
                GradientStop { position: 1.0; color: root.silverLow }
            }

            // Top dark-slate plugin/page/bypass/ESC header strip across all 8 channels (Bank 11!)
            Rectangle {
                id: topFunctionBand
                x: 1
                y: 1
                width: parent.width - 2
                height: 46
                color: "#5C6673"
                border.width: 0.8
                border.color: "#3F4752"

                Row {
                    x: 2
                    y: 0
                    width: parent.width - 4
                    height: parent.height

                    Repeater {
                        model: [
                            { id: "plugin.eq",           lbl: "EQ" },
                            { id: "plugin.dyn",          lbl: "Dynamics" },
                            { id: "plugin.insert",       lbl: "Insert" },
                            { id: "plugin.pan_send_pre", lbl: "Pan/Send\nPRE" },
                            { id: "page.prev",           lbl: "◀ Page" },
                            { id: "page.next",           lbl: "Page ▶" },
                            { id: "plugin.bypass",       lbl: "Master\nBypass" },
                            { id: "ui.esc",              lbl: "ESC" }
                        ]
                        delegate: Item {
                            required property var modelData
                            readonly property var st: root.buttonById(modelData.id, modelData.lbl, "#5CFF6B")
                            width: 58
                            height: 46

                            C8RoundButton {
                                anchors.horizontalCenter: parent.horizontalCenter
                                y: 18
                                diameter: 22
                                labelFontSize: 6
                                buttonId: modelData.id
                                caption: modelData.lbl
                                pressed: Boolean(st.pressed)
                                ledOn: Boolean(st.ledOn)
                                ledColor: modelData.id === "plugin.bypass" ? "#F59E0B" : "#5CFF6B"
                                selected: root.selectedControlId === modelData.id
                            }
                        }
                    }
                }
            }

            // 8 Vertical Channel Strips on the brushed silver faceplate (8 x 58 = 464px)
            Row {
                x: 2
                y: 48
                width: 464
                height: 548

                Repeater {
                    model: 8
                    delegate: Item {
                        id: stripCol
                        required property int index
                        readonly property var s: root.stripAt(index)
                        width: 58
                        height: 550

                        // Subtle vertical channel hairline divider
                        Rectangle {
                            visible: stripCol.index > 0
                            x: 0
                            y: 0
                            width: 1
                            height: parent.height
                            color: "#AEB4BC"
                        }

                        // Vertical 6-Segment LED Meter (bottom -> top: 4 green, 1 yellow, 1 red) + dB ticks
                        Item {
                            x: 16
                            y: 6
                            width: 30
                            height: 56

                            Repeater {
                                model: [
                                    { idx: 5, lbl: "0",   col: "#EF4444" },
                                    { idx: 4, lbl: "-6",  col: "#FACC15" },
                                    { idx: 3, lbl: "-12", col: "#4ADE80" },
                                    { idx: 2, lbl: "-18", col: "#4ADE80" },
                                    { idx: 1, lbl: "-30", col: "#4ADE80" },
                                    { idx: 0, lbl: "-42", col: "#4ADE80" }
                                ]
                                delegate: Item {
                                    required property var modelData
                                    required property int index
                                    readonly property bool lit: Number(stripCol.s.meterLevel || 0) > modelData.idx
                                    y: index * 9
                                    width: 30
                                    height: 8

                                    Text {
                                        x: 0
                                        width: 16
                                        anchors.verticalCenter: parent.verticalCenter
                                        horizontalAlignment: Text.AlignRight
                                        text: modelData.lbl
                                        color: "#4F5762"
                                        font.pixelSize: 6
                                    }

                                    Rectangle {
                                        x: 19
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: 8
                                        height: 5
                                        radius: 1.2
                                        color: lit ? modelData.col : "#7D848D"
                                        border.width: 0.4
                                        border.color: lit ? "#FFFFFF" : "#5B626B"
                                    }
                                }
                            }
                        }

                        // Endless Rotary Encoder with 11-LED lime-green ring
                        C8EncoderKnob {
                            objectName: "command8Encoder_" + stripCol.index
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: 66
                            width: 46
                            height: 46
                            stripIndex: stripCol.index
                            value: Number(stripCol.s.encoderValue || 0.5)
                            ringMask: Number(stripCol.s.ringMask || 32)
                            selected: root.selectedControlId === ("encoder." + stripCol.index)
                        }

                        // Output-only Strip Status LEDs: Green Select (left) & Red Rec-Arm (right)
                        Rectangle {
                            x: 10
                            y: 118
                            width: 6
                            height: 6
                            radius: 3
                            color: stripCol.s.selectGreenLedOn ? "#22C55E" : "#8A968E"
                            border.width: 0.5
                            border.color: "#4D565F"
                        }

                        Rectangle {
                            x: 42
                            y: 118
                            width: 6
                            height: 6
                            radius: 3
                            color: stripCol.s.recArmLedOn ? "#EF4444" : "#968588"
                            border.width: 0.5
                            border.color: "#4D565F"
                        }

                        // Round SELECT button
                        C8RoundButton {
                            objectName: "command8Select_" + stripCol.index
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: 132
                            diameter: 23
                            onSilver: true
                            buttonId: String(stripCol.s.selectId)
                            caption: "Select"
                            pressed: Boolean(stripCol.s.selectPressed)
                            ledOn: Boolean(stripCol.s.selectLedOn)
                            ledColor: "#22C55E"
                            selected: root.selectedControlId === String(stripCol.s.selectId)
                        }

                        // Square SOLO button
                        C8SquareButton {
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: 170
                            buttonId: String(stripCol.s.soloId)
                            caption: "Solo"
                            pressed: Boolean(stripCol.s.soloPressed)
                            ledOn: Boolean(stripCol.s.soloLedOn)
                            ledColor: "#FBBF24"
                            selected: root.selectedControlId === String(stripCol.s.soloId)
                        }

                        // Square MUTE button
                        C8SquareButton {
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: 207
                            buttonId: String(stripCol.s.muteId)
                            caption: "Mute"
                            pressed: Boolean(stripCol.s.mutePressed)
                            ledOn: Boolean(stripCol.s.muteLedOn)
                            ledColor: "#EF4444"
                            selected: root.selectedControlId === String(stripCol.s.muteId)
                        }

                        // Subtle horizontal hairline above fader bay + channel screw accents
                        Rectangle {
                            x: 4
                            y: 237
                            width: 50
                            height: 1
                            color: "#A4ABB4"
                        }

                        // 100mm Motorized Touch Fader
                        C8MotorFader {
                            objectName: "command8Fader_" + stripCol.index
                            x: 2
                            y: 242
                            width: 54
                            height: 304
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

        // ---------------------------------------------------------------------
        // 4. RIGHT WING: Branding, Analog Monitor, Utility/Rec/StandAlone, Nav Wheel, F1-F5, Windows, Transport
        // ---------------------------------------------------------------------
        Rectangle {
            id: rightWing
            x: 592
            y: 90
            width: 276
            height: 598
            radius: 4
            color: "#434D5B"
            border.width: 1
            border.color: "#5D6877"

            // --- Zone 1: Iconic COMMAND|8 + digidesign | Focusrite branding ---
            Rectangle {
                x: 1
                y: 1
                width: parent.width - 2
                height: 76
                color: "#55606F"

                // Subtle curved silver arc line above COMMAND|8
                Rectangle {
                    x: 18
                    y: 12
                    width: parent.width - 36
                    height: 1
                    color: "#8E9AA8"
                    opacity: 0.65
                }

                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 20
                    spacing: 12

                    Text {
                        text: "C O M M A N D"
                        color: "#E4EAF1"
                        font.pixelSize: 14
                        font.bold: true
                        font.letterSpacing: 1.5
                    }

                    Text {
                        text: "8"
                        color: "#F97316"
                        font.pixelSize: 18
                        font.bold: true
                        y: -2
                    }
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 52
                    text: "digidesign  |  Focusrite"
                    color: "#C4CDD8"
                    font.pixelSize: 9
                    font.letterSpacing: 0.6
                }
            }

            Rectangle { x: 1; y: 77; width: parent.width - 2; height: 1.5; color: "#2D343E" }

            // --- Zone 2: Analog Control Room / Headphones (Disabled — Pure Analog, No MIDI) ---
            Rectangle {
                id: analogMonitorZone
                objectName: "command8AnalogSection"
                x: 6
                y: 82
                width: parent.width - 12
                height: 78
                radius: 4
                color: "#363E49"
                border.width: 1
                border.color: "#4B5563"
                clip: true

                // Subtle diagonal hatch indicating hardware-only / software-disabled zone
                Canvas {
                    anchors.fill: parent
                    opacity: 0.14
                    onPaint: {
                        var ctx = getContext("2d")
                        ctx.clearRect(0, 0, width, height)
                        ctx.strokeStyle = "#94A3B8"
                        ctx.lineWidth = 1
                        var step = 10
                        for (var x = -height; x < width + height; x += step) {
                            ctx.beginPath()
                            ctx.moveTo(x, height)
                            ctx.lineTo(x + height, 0)
                            ctx.stroke()
                        }
                    }
                }

                // Dimmed non-interactive analog hardware controls (authentic silkscreen only)
                Item {
                    anchors.fill: parent
                    enabled: false
                    opacity: 0.34

                    Text {
                        x: 6
                        y: 63
                        text: "Control Room"
                        color: "#94A3B8"
                        font.pixelSize: 7
                    }

                    // External Source button
                    Rectangle {
                        x: 14
                        y: 24
                        width: 22
                        height: 22
                        radius: 11
                        color: "#2E3540"
                        border.width: 0.8
                        border.color: "#525D6B"
                    }
                    Text {
                        x: 4
                        y: 6
                        width: 42
                        horizontalAlignment: Text.AlignHCenter
                        text: "External\nSource"
                        color: "#94A3B8"
                        font.pixelSize: 6
                        lineHeight: 0.95
                    }

                    AnalogKnob {
                        x: 54
                        y: 20
                        caption: "Level"
                    }

                    // Mono / Mute buttons
                    Column {
                        x: 104
                        y: 7
                        spacing: 4

                        Text { text: "Mono"; color: "#94A3B8"; font.pixelSize: 6; anchors.horizontalCenter: parent.horizontalCenter }
                        Rectangle { width: 17; height: 17; radius: 8.5; color: "#2E3540"; border.width: 0.8; border.color: "#525D6B"; anchors.horizontalCenter: parent.horizontalCenter }
                        Text { text: "Mute"; color: "#94A3B8"; font.pixelSize: 6; anchors.horizontalCenter: parent.horizontalCenter }
                        Rectangle { width: 17; height: 17; radius: 8.5; color: "#2E3540"; border.width: 0.8; border.color: "#525D6B"; anchors.horizontalCenter: parent.horizontalCenter }
                    }

                    AnalogKnob {
                        x: 170
                        y: 20
                        caption: "Level"
                    }

                    // 1/4" Headphones jack
                    Text {
                        x: 212
                        y: 7
                        width: 46
                        horizontalAlignment: Text.AlignHCenter
                        text: "Headphones"
                        color: "#94A3B8"
                        font.pixelSize: 6
                    }
                    Rectangle {
                        x: 224
                        y: 24
                        width: 22
                        height: 22
                        radius: 11
                        color: "#5E6875"
                        border.width: 1.5
                        border.color: "#22272F"
                        Rectangle {
                            anchors.centerIn: parent
                            width: 11
                            height: 11
                            radius: 5.5
                            color: "#0C0E11"
                        }
                    }
                }

                // Non-interactive cursor cue so users know this zone is disabled
                MouseArea {
                    anchors.fill: parent
                    acceptedButtons: Qt.NoButton
                    cursorShape: Qt.ForbiddenCursor
                }
            }

            Rectangle { x: 1; y: 164; width: parent.width - 2; height: 1.5; color: "#2D343E" }

            // --- Zone 3: Mid-Right Bank 12 (Rec, Pan/Meter + L/R LEDs, Enter, Undo, Stand-Alone) ---
            Item {
                x: 8
                y: 170
                width: parent.width - 16
                height: 102

                // L / R Pan-Meter status LEDs (notes 5/6 col 12)
                Row {
                    x: 68
                    y: 2
                    spacing: 12

                    Rectangle {
                        readonly property var st: root.buttonById("ui.pan_meter_l", "MTR L", "#5CFF6B")
                        width: 6; height: 6; radius: 3
                        color: st.ledOn ? "#5CFF6B" : "#28332B"
                        border.width: 0.5; border.color: "#6B7685"
                    }
                    Rectangle {
                        readonly property var st: root.buttonById("ui.pan_meter_r", "MTR R", "#5CFF6B")
                        width: 6; height: 6; radius: 3
                        color: st.ledOn ? "#5CFF6B" : "#28332B"
                        border.width: 0.5; border.color: "#6B7685"
                    }
                }

                C8RoundButton {
                    readonly property var st: root.buttonById("strip.rec_mode", "Rec", "#EF4444")
                    x: 20
                    y: 22
                    buttonId: "strip.rec_mode"
                    caption: "Rec"
                    pressed: Boolean(st.pressed)
                    ledOn: Boolean(st.ledOn)
                    ledColor: "#EF4444"
                    selected: root.selectedControlId === "strip.rec_mode"
                }

                C8RoundButton {
                    readonly property var st: root.buttonById("ui.pan_meter", "Pan/Meter", "#5CFF6B")
                    x: 68
                    y: 22
                    buttonId: "ui.pan_meter"
                    caption: "Pan/Meter"
                    pressed: Boolean(st.pressed)
                    ledOn: Boolean(st.ledOn)
                    ledColor: "#5CFF6B"
                    selected: root.selectedControlId === "ui.pan_meter"
                }

                C8RoundButton {
                    readonly property var st: root.buttonById("ui.enter", "Enter", "#5CFF6B")
                    x: 20
                    y: 66
                    buttonId: "ui.enter"
                    caption: "Enter"
                    pressed: Boolean(st.pressed)
                    ledOn: Boolean(st.ledOn)
                    ledColor: "#5CFF6B"
                    selected: root.selectedControlId === "ui.enter"
                }

                C8RoundButton {
                    readonly property var st: root.buttonById("edit.undo", "Undo", "#F59E0B")
                    x: 68
                    y: 66
                    buttonId: "edit.undo"
                    caption: "Undo"
                    pressed: Boolean(st.pressed)
                    ledOn: Boolean(st.ledOn)
                    ledColor: "#F59E0B"
                    selected: root.selectedControlId === "edit.undo"
                }

                C8RoundButton {
                    readonly property var st: root.buttonById("mode.standalone", "Stand Alone", "#38BDF8")
                    x: 162
                    y: 66
                    buttonId: "mode.standalone"
                    caption: "Stand\nAlone"
                    pressed: Boolean(st.pressed)
                    ledOn: Boolean(st.ledOn)
                    ledColor: "#38BDF8"
                    selected: root.selectedControlId === "mode.standalone"
                }

                // USB & MIDI activity indicator LEDs on far right (reflect live online state)
                Column {
                    x: 214
                    y: 24
                    spacing: 12

                    Row {
                        spacing: 5
                        Text { text: "USB"; color: root.wingSubLabel; font.pixelSize: 7 }
                        Rectangle {
                            anchors.verticalCenter: parent.verticalCenter
                            width: 6; height: 6; radius: 3
                            color: root.isOnline ? "#4ADE80" : "#253029"
                        }
                    }

                    Column {
                        spacing: 3
                        Text { text: "MIDI"; color: root.wingSubLabel; font.pixelSize: 7 }
                        Row {
                            spacing: 8
                            Rectangle { width: 5; height: 5; radius: 2.5; color: root.isOnline ? "#4ADE80" : "#253029" }
                            Rectangle { width: 5; height: 5; radius: 2.5; color: "#253029" }
                            Rectangle { width: 5; height: 5; radius: 2.5; color: "#253029" }
                        }
                    }
                }
            }

            Rectangle { x: 1; y: 274; width: parent.width - 2; height: 1.5; color: "#2D343E" }

            // --- Zone 4: Flip / Master Faders, Bank/Nudge/Zoom + Arrow Wheel, F1-F5, Windows/Loop, Transport ---
            Item {
                x: 8
                y: 280
                width: parent.width - 16
                height: 312

                // Left column: Flip & Master Faders
                C8RoundButton {
                    readonly property var st: root.buttonById("fader.flip", "Flip", "#F59E0B")
                    x: 10
                    y: 74
                    buttonId: "fader.flip"
                    caption: "Flip"
                    pressed: Boolean(st.pressed)
                    ledOn: Boolean(st.ledOn)
                    ledColor: "#F59E0B"
                    selected: root.selectedControlId === "fader.flip"
                }

                C8RoundButton {
                    readonly property var st: root.buttonById("fader.master_mode", "Master Faders", "#38BDF8")
                    x: 10
                    y: 132
                    buttonId: "fader.master_mode"
                    caption: "Master\nFaders"
                    pressed: Boolean(st.pressed)
                    ledOn: Boolean(st.ledOn)
                    ledColor: "#38BDF8"
                    selected: root.selectedControlId === "fader.master_mode"
                }

                // Top arc above Arrow Wheel: Bank, Nudge, Zoom
                C8RoundButton {
                    readonly property var st: root.buttonById("nav.bank", "Bank", "#5CFF6B")
                    x: 68
                    y: 26
                    diameter: 22
                    buttonId: "nav.bank"
                    caption: "Bank"
                    pressed: Boolean(st.pressed)
                    ledOn: Boolean(st.ledOn)
                    ledColor: "#5CFF6B"
                    selected: root.selectedControlId === "nav.bank"
                }

                C8RoundButton {
                    readonly property var st: root.buttonById("nav.nudge", "Nudge", "#5CFF6B")
                    x: 108
                    y: 16
                    diameter: 22
                    buttonId: "nav.nudge"
                    caption: "Nudge"
                    pressed: Boolean(st.pressed)
                    ledOn: Boolean(st.ledOn)
                    ledColor: "#5CFF6B"
                    selected: root.selectedControlId === "nav.nudge"
                }

                C8RoundButton {
                    readonly property var st: root.buttonById("nav.zoom", "Zoom", "#5CFF6B")
                    x: 148
                    y: 26
                    diameter: 22
                    buttonId: "nav.zoom"
                    caption: "Zoom"
                    pressed: Boolean(st.pressed)
                    ledOn: Boolean(st.ledOn)
                    ledColor: "#5CFF6B"
                    selected: root.selectedControlId === "nav.zoom"
                }

                // Iconic Circular 4-Piece Contoured Navigation Pad (▲ / ▼ / L ◀ / ▶ R — no center hub)
                Item {
                    id: navWheel
                    x: 65
                    y: 54
                    width: 108
                    height: 108

                    property string activeLocalId: ""
                    readonly property var stUp: root.buttonById("nav.up", "▲", "#38BDF8")
                    readonly property var stDown: root.buttonById("nav.down", "▼", "#38BDF8")
                    readonly property var stLeft: root.buttonById("nav.left", "L ◀", "#38BDF8")
                    readonly property var stRight: root.buttonById("nav.right", "▶ R", "#38BDF8")

                    readonly property bool upDown: Boolean(stUp.pressed) || activeLocalId === "nav.up"
                    readonly property bool downDown: Boolean(stDown.pressed) || activeLocalId === "nav.down"
                    readonly property bool leftDown: Boolean(stLeft.pressed) || activeLocalId === "nav.left"
                    readonly property bool rightDown: Boolean(stRight.pressed) || activeLocalId === "nav.right"

                    readonly property bool upLed: Boolean(stUp.ledOn)
                    readonly property bool downLed: Boolean(stDown.ledOn)
                    readonly property bool leftLed: Boolean(stLeft.ledOn)
                    readonly property bool rightLed: Boolean(stRight.ledOn)

                    readonly property string selId: root.selectedControlId

                    onUpDownChanged: navCanvas.requestPaint()
                    onDownDownChanged: navCanvas.requestPaint()
                    onLeftDownChanged: navCanvas.requestPaint()
                    onRightDownChanged: navCanvas.requestPaint()
                    onUpLedChanged: navCanvas.requestPaint()
                    onDownLedChanged: navCanvas.requestPaint()
                    onLeftLedChanged: navCanvas.requestPaint()
                    onRightLedChanged: navCanvas.requestPaint()
                    onSelIdChanged: navCanvas.requestPaint()

                    function hitTestNav(mx, my) {
                        var cx = width / 2
                        var cy = height / 2
                        var dx = mx - cx
                        var dy = my - cy
                        var dist = Math.sqrt(dx * dx + dy * dy)
                        if (dist > 47.5) return ""
                        if (dy <= -18.5 && Math.abs(dx) <= 25.5) return "nav.up"
                        if (dy >= 18.5 && Math.abs(dx) <= 25.5) return "nav.down"
                        if (dx < -1.0) return "nav.left"
                        if (dx > 1.0) return "nav.right"
                        return ""
                    }

                    function labelForNav(navId) {
                        if (navId === "nav.up") return "▲"
                        if (navId === "nav.down") return "▼"
                        if (navId === "nav.left") return "L ◀"
                        if (navId === "nav.right") return "▶ R"
                        return ""
                    }

                    Canvas {
                        id: navCanvas
                        anchors.fill: parent
                        antialiasing: true

                        Component.onCompleted: requestPaint()

                        function traceUpDome(ctx, cx, cy) {
                            ctx.beginPath()
                            ctx.moveTo(cx - 19, cy - 20)
                            ctx.lineTo(cx + 19, cy - 20)
                            ctx.quadraticCurveTo(cx + 26.5, cy - 20, cx + 24, cy - 27)
                            ctx.bezierCurveTo(cx + 19.5, cy - 38.5, cx + 10, cy - 44.5, cx, cy - 44.5)
                            ctx.bezierCurveTo(cx - 10, cy - 44.5, cx - 19.5, cy - 38.5, cx - 24, cy - 27)
                            ctx.quadraticCurveTo(cx - 26.5, cy - 20, cx - 19, cy - 20)
                            ctx.closePath()
                        }

                        function traceDownDome(ctx, cx, cy) {
                            ctx.beginPath()
                            ctx.moveTo(cx - 19, cy + 20)
                            ctx.lineTo(cx + 19, cy + 20)
                            ctx.quadraticCurveTo(cx + 26.5, cy + 20, cx + 24, cy + 27)
                            ctx.bezierCurveTo(cx + 19.5, cy + 38.5, cx + 10, cy + 44.5, cx, cy + 44.5)
                            ctx.bezierCurveTo(cx - 10, cy + 44.5, cx - 19.5, cy + 38.5, cx - 24, cy + 27)
                            ctx.quadraticCurveTo(cx - 26.5, cy + 20, cx - 19, cy + 20)
                            ctx.closePath()
                        }

                        function traceLeftWing(ctx, cx, cy) {
                            var r = 45.5
                            var topAngle = Math.PI + 0.56
                            var botAngle = Math.PI - 0.56
                            var tipX = cx + r * Math.cos(topAngle)
                            var tipTopY = cy + r * Math.sin(topAngle)
                            var tipBotY = cy + r * Math.sin(botAngle)

                            ctx.beginPath()
                            ctx.moveTo(cx - 2.4, cy - 13)
                            ctx.quadraticCurveTo(cx - 2.4, cy - 16.5, cx - 6, cy - 16.5)
                            ctx.lineTo(cx - 18.5, cy - 16.5)
                            ctx.bezierCurveTo(cx - 27, cy - 16.5, cx - 32.5, cy - 22, cx - 36.5, cy - 25.2)
                            ctx.quadraticCurveTo(cx - 39.2, cy - 26.8, tipX, tipTopY)
                            ctx.arc(cx, cy, r, topAngle, botAngle, true)
                            ctx.quadraticCurveTo(cx - 39.2, cy + 26.8, cx - 36.5, cy + 25.2)
                            ctx.bezierCurveTo(cx - 32.5, cy + 22, cx - 27, cy + 16.5, cx - 18.5, cy + 16.5)
                            ctx.lineTo(cx - 6, cy + 16.5)
                            ctx.quadraticCurveTo(cx - 2.4, cy + 16.5, cx - 2.4, cy + 13)
                            ctx.closePath()
                        }

                        function traceRightWing(ctx, cx, cy) {
                            var r = 45.5
                            var topAngle = -0.56
                            var botAngle = 0.56
                            var tipX = cx + r * Math.cos(topAngle)
                            var tipTopY = cy + r * Math.sin(topAngle)

                            ctx.beginPath()
                            ctx.moveTo(cx + 2.4, cy - 13)
                            ctx.quadraticCurveTo(cx + 2.4, cy - 16.5, cx + 6, cy - 16.5)
                            ctx.lineTo(cx + 18.5, cy - 16.5)
                            ctx.bezierCurveTo(cx + 27, cy - 16.5, cx + 32.5, cy - 22, cx + 36.5, cy - 25.2)
                            ctx.quadraticCurveTo(cx + 39.2, cy - 26.8, tipX, tipTopY)
                            ctx.arc(cx, cy, r, topAngle, botAngle, false)
                            ctx.quadraticCurveTo(cx + 39.2, cy + 26.8, cx + 36.5, cy + 25.2)
                            ctx.bezierCurveTo(cx + 32.5, cy + 22, cx + 27, cy + 16.5, cx + 18.5, cy + 16.5)
                            ctx.lineTo(cx + 6, cy + 16.5)
                            ctx.quadraticCurveTo(cx + 2.4, cy + 16.5, cx + 2.4, cy + 13)
                            ctx.closePath()
                        }

                        function paintPiece(ctx, traceFn, cx, cy, isDown, isLed, isSelected, yTop, yBot) {
                            ctx.save()

                            // Recessed dark channel groove behind piece
                            traceFn(ctx, cx, cy)
                            ctx.strokeStyle = isDown ? "rgba(56, 189, 248, 0.72)" : "#161B21"
                            ctx.lineWidth = isDown ? 5.0 : 3.4
                            ctx.lineJoin = "round"
                            ctx.stroke()

                            if (isDown) {
                                ctx.translate(0, 0.7)
                            }

                            traceFn(ctx, cx, cy)
                            var grad = ctx.createLinearGradient(cx, yTop, cx, yBot)
                            if (isDown) {
                                grad.addColorStop(0.0, "#7DD3FC")
                                grad.addColorStop(0.35, "#38BDF8")
                                grad.addColorStop(1.0, "#0284C7")
                            } else if (isLed) {
                                grad.addColorStop(0.0, "#60A5FA")
                                grad.addColorStop(1.0, "#1D4ED8")
                            } else {
                                grad.addColorStop(0.0, "#6B7889")
                                grad.addColorStop(0.55, "#515D6E")
                                grad.addColorStop(1.0, "#3E4754")
                            }
                            ctx.fillStyle = grad
                            ctx.fill()

                            // Crisp specular bevel edge or bright active outline
                            ctx.lineWidth = isDown ? 1.7 : (isSelected ? 1.5 : 1.0)
                            ctx.strokeStyle = isDown ? "#E0F2FE" : (isSelected ? "#60A5FA" : "#7F8C9D")
                            ctx.stroke()

                            ctx.restore()
                        }

                        onPaint: {
                            var ctx = getContext("2d")
                            var cx = width / 2
                            var cy = height / 2
                            ctx.clearRect(0, 0, width, height)

                            // Outer circular bezel dish
                            var bezelGrad = ctx.createLinearGradient(10, 6, width - 10, height - 6)
                            bezelGrad.addColorStop(0.0, "#4B5564")
                            bezelGrad.addColorStop(0.5, "#38414D")
                            bezelGrad.addColorStop(1.0, "#242A33")
                            ctx.beginPath()
                            ctx.arc(cx, cy, 52.5, 0, Math.PI * 2)
                            ctx.fillStyle = bezelGrad
                            ctx.fill()
                            ctx.lineWidth = 1.5
                            ctx.strokeStyle = "#191E25"
                            ctx.stroke()

                            // Subtle recessed dark socket behind the 4 pieces
                            ctx.beginPath()
                            ctx.arc(cx, cy, 46.8, 0, Math.PI * 2)
                            ctx.fillStyle = "#1D232B"
                            ctx.fill()

                            // 1. Top Dome (▲)
                            paintPiece(ctx, traceUpDome, cx, cy,
                                       navWheel.upDown, navWheel.upLed, navWheel.selId === "nav.up",
                                       cy - 45, cy - 19)

                            // 2. Bottom Dome (▼)
                            paintPiece(ctx, traceDownDome, cx, cy,
                                       navWheel.downDown, navWheel.downLed, navWheel.selId === "nav.down",
                                       cy + 19, cy + 45)

                            // 3. Left Bowtie Wing (L ◀)
                            paintPiece(ctx, traceLeftWing, cx, cy,
                                       navWheel.leftDown, navWheel.leftLed, navWheel.selId === "nav.left",
                                       cy - 24, cy + 24)

                            // 4. Right Bowtie Wing (▶ R)
                            paintPiece(ctx, traceRightWing, cx, cy,
                                       navWheel.rightDown, navWheel.rightLed, navWheel.selId === "nav.right",
                                       cy - 24, cy + 24)

                            // --- Vector Arrows & L/R Labels matching real hardware silkscreen ---
                            // Up triangle ▲
                            var upOff = navWheel.upDown ? 0.7 : 0
                            ctx.fillStyle = navWheel.upDown ? "#FFFFFF" : "#ECEFF4"
                            ctx.beginPath()
                            ctx.moveTo(cx, cy - 36.5 + upOff)
                            ctx.lineTo(cx - 6.8, cy - 27.5 + upOff)
                            ctx.lineTo(cx + 6.8, cy - 27.5 + upOff)
                            ctx.closePath()
                            ctx.fill()

                            // Down triangle ▼
                            var dnOff = navWheel.downDown ? 0.7 : 0
                            ctx.fillStyle = navWheel.downDown ? "#FFFFFF" : "#ECEFF4"
                            ctx.beginPath()
                            ctx.moveTo(cx, cy + 36.5 + dnOff)
                            ctx.lineTo(cx - 6.8, cy + 27.5 + dnOff)
                            ctx.lineTo(cx + 6.8, cy + 27.5 + dnOff)
                            ctx.closePath()
                            ctx.fill()

                            // Left wing: "L" + left triangle ◀
                            var lfOff = navWheel.leftDown ? 0.7 : 0
                            ctx.fillStyle = navWheel.leftDown ? "#FFFFFF" : "#ECEFF4"
                            ctx.beginPath()
                            ctx.moveTo(cx - 26.5, cy + lfOff)
                            ctx.lineTo(cx - 17.5, cy - 5.8 + lfOff)
                            ctx.lineTo(cx - 17.5, cy + 5.8 + lfOff)
                            ctx.closePath()
                            ctx.fill()

                            ctx.font = "bold 9px sans-serif"
                            ctx.textAlign = "right"
                            ctx.textBaseline = "middle"
                            ctx.fillText("L", cx - 28.5, cy + 0.5 + lfOff)

                            // Right wing: right triangle ▶ + "R"
                            var rtOff = navWheel.rightDown ? 0.7 : 0
                            ctx.fillStyle = navWheel.rightDown ? "#FFFFFF" : "#ECEFF4"
                            ctx.beginPath()
                            ctx.moveTo(cx + 26.5, cy + rtOff)
                            ctx.lineTo(cx + 17.5, cy - 5.8 + rtOff)
                            ctx.lineTo(cx + 17.5, cy + 5.8 + rtOff)
                            ctx.closePath()
                            ctx.fill()

                            ctx.font = "bold 9px sans-serif"
                            ctx.textAlign = "left"
                            ctx.textBaseline = "middle"
                            ctx.fillText("R", cx + 28.5, cy + 0.5 + rtOff)
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: navWheel.hitTestNav(mouseX, mouseY) !== "" ? Qt.PointingHandCursor : Qt.ArrowCursor

                        onPressed: function(mouse) {
                            var targetId = navWheel.hitTestNav(mouse.x, mouse.y)
                            if (targetId === "") {
                                mouse.accepted = false
                                return
                            }
                            mouse.accepted = true
                            navWheel.activeLocalId = targetId
                            root.emitButtonPress(targetId, navWheel.labelForNav(targetId), true)
                        }
                        onReleased: {
                            if (navWheel.activeLocalId !== "") {
                                var prevId = navWheel.activeLocalId
                                navWheel.activeLocalId = ""
                                root.emitButtonPress(prevId, navWheel.labelForNav(prevId), false)
                            }
                        }
                        onCanceled: {
                            if (navWheel.activeLocalId !== "") {
                                var prevId = navWheel.activeLocalId
                                navWheel.activeLocalId = ""
                                root.emitButtonPress(prevId, navWheel.labelForNav(prevId), false)
                            }
                        }
                    }
                }

                // Far-Right Vertical Column: F1 Utility .. F5 Focus
                Repeater {
                    model: [
                        { id: "func.f1", lbl: "F1. Utility",          y: 12 },
                        { id: "func.f2", lbl: "F2. MIDI\nEdit",       y: 44 },
                        { id: "func.f3", lbl: "F3. PRE/\nMIDI Recall", y: 78 },
                        { id: "func.f4", lbl: "F4. Fader\nMute",      y: 112 },
                        { id: "func.f5", lbl: "F5. Focus",            y: 146 }
                    ]
                    delegate: C8RoundButton {
                        required property var modelData
                        readonly property var st: root.buttonById(modelData.id, modelData.lbl, "#60A5FA")
                        x: 230
                        y: modelData.y
                        diameter: 22
                        buttonId: modelData.id
                        caption: modelData.lbl
                        labelPosition: "left"
                        pressed: Boolean(st.pressed)
                        ledOn: Boolean(st.ledOn)
                        ledColor: "#60A5FA"
                        selected: root.selectedControlId === modelData.id
                    }
                }

                // Windows / Loop / Quick Punch / Mem Loc row (7 round buttons)
                Text {
                    x: 8
                    y: 180
                    width: 100
                    horizontalAlignment: Text.AlignHCenter
                    text: "── Windows ──"
                    color: root.wingSubLabel
                    font.pixelSize: 7
                }

                Row {
                    x: 4
                    y: 210
                    spacing: 14

                    Repeater {
                        model: [
                            { id: "win.plugin",             lbl: "Plug-In",     col: "#5CFF6B" },
                            { id: "win.mix",                lbl: "Mix",         col: "#5CFF6B" },
                            { id: "win.edit",               lbl: "Edit",        col: "#5CFF6B" },
                            { id: "transport.loop_play",    lbl: "Loop\nPlay",  col: "#5CFF6B" },
                            { id: "transport.loop_rec",     lbl: "Loop\nRec",   col: "#EF4444" },
                            { id: "transport.quick_punch",  lbl: "Quick\nPunch", col: "#EF4444" },
                            { id: "nav.mem_loc",            lbl: "Mem\nLoc",    col: "#A78BFA" }
                        ]
                        delegate: C8RoundButton {
                            required property var modelData
                            readonly property var st: root.buttonById(modelData.id, modelData.lbl, modelData.col)
                            diameter: 23
                            buttonId: modelData.id
                            caption: modelData.lbl
                            pressed: Boolean(st.pressed)
                            ledOn: Boolean(st.ledOn)
                            ledColor: modelData.col
                            selected: root.selectedControlId === modelData.id
                        }
                    }
                }

                // Bottom Transport Bar (6 wide pill buttons: RTZ, REW, FWD, STOP, PLAY, REC)
                Row {
                    x: 2
                    y: 274
                    spacing: 5

                    Repeater {
                        model: [
                            { id: "transport.rtz",  lbl: "RTZ",  glyph: "|◀◀", col: "#E2E8F0", objName: "command8RtzButton",  play: false, rec: false },
                            { id: "transport.rew",  lbl: "REW",  glyph: "◀◀",  col: "#E2E8F0", objName: "command8RewButton",  play: false, rec: false },
                            { id: "transport.fwd",  lbl: "FWD",  glyph: "▶▶",  col: "#E2E8F0", objName: "command8FwdButton",  play: false, rec: false },
                            { id: "transport.stop", lbl: "STOP", glyph: "■",   col: "#F59E0B", objName: "command8StopButton", play: false, rec: false },
                            { id: "transport.play", lbl: "PLAY", glyph: "",    col: "#22C55E", objName: "command8PlayButton", play: true,  rec: false },
                            { id: "transport.rec",  lbl: "REC",  glyph: "",    col: "#EF4444", objName: "command8RecButton",  play: false, rec: true  }
                        ]
                        delegate: C8TransportButton {
                            required property var modelData
                            objectName: modelData.objName
                            readonly property var st: root.buttonById(modelData.id, modelData.lbl, modelData.col)
                            width: 39
                            height: 23
                            buttonId: modelData.id
                            caption: modelData.lbl
                            glyph: modelData.glyph
                            isPlayDot: modelData.play
                            isRecDot: modelData.rec
                            pressed: Boolean(st.pressed)
                            ledOn: Boolean(st.ledOn)
                            ledColor: modelData.col
                            selected: root.selectedControlId === modelData.id
                        }
                    }
                }
            }
        }
    }
}
