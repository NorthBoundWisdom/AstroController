import QtQuick

Item {
    id: root

    property string label: ""
    property string secondaryLabel: ""
    property bool reserveSecondarySpace: false
    property string symbolText: ""
    property color symbolColor: "transparent"
    property bool ledOn: false
    property color rgbColor: "#4AC4FF"
    property bool pressed: false
    property bool selected: false
    property bool compact: false
    property bool circular: false
    property bool darkCap: false
    property bool shiftStyle: false
    property bool ledBar: false
    property bool interactive: true
    property real cornerRadius: 5

    signal pressStateChanged(bool isPressed)
    signal clicked()

    readonly property bool isDown: pressed || _localPressed
    property bool _localPressed: false
    readonly property bool hasSecondarySlot: !circular && (secondaryLabel.length > 0 || reserveSecondarySpace)

    implicitWidth: circular ? 52 : (compact ? 48 : 62)
    implicitHeight: circular ? 52 : (hasSecondarySlot ? 48 : (compact ? 26 : 34))

    function _capHeight() {
        if (circular) {
            return Math.min(width, height)
        }
        return hasSecondarySlot ? Math.max(20, height - 17) : height
    }

    Item {
        id: capContainer
        width: root.circular ? Math.min(root.width, root.height) : root.width
        height: root._capHeight()
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        scale: root.isDown ? 0.94 : 1.0

        Behavior on scale {
            NumberAnimation { duration: 55; easing.type: Easing.OutQuad }
        }

        // Soft outer LED halo (pure QtQuick, software + GPU safe)
        Rectangle {
            visible: root.ledOn
            anchors.fill: parent
            anchors.margins: -3.5
            radius: root.circular ? (width / 2) : (root.cornerRadius + 3.5)
            color: root.rgbColor
            opacity: root.darkCap && !root.ledBar ? 0.24 : 0.34
        }

        // Recessed dark keycap housing bezel with bright-blue selection ring
        Rectangle {
            id: bezel
            anchors.fill: parent
            radius: root.circular ? (width / 2) : root.cornerRadius
            color: "#090B0E"
            border.width: root.selected ? 2 : 1
            border.color: root.selected ? "#4A90FF" : "#252A33"
        }

        // Main keycap surface
        Rectangle {
            id: capFace
            anchors.fill: parent
            anchors.margins: root.circular ? 2.5 : 2
            radius: root.circular ? (width / 2) : Math.max(2, root.cornerRadius - 1.5)
            border.width: 1
            border.color: root.ledOn
                ? Qt.lighter(root.rgbColor, 1.22)
                : (root.shiftStyle ? "#B08B64" : (root.darkCap ? "#404754" : "#D6DCE5"))

            gradient: Gradient {
                GradientStop {
                    position: 0.0
                    color: root.shiftStyle
                        ? (root.ledOn ? root.rgbColor : "#947456")
                        : (root.darkCap
                            ? (root.ledOn && !root.ledBar ? Qt.tint("#2C323D", Qt.rgba(root.rgbColor.r, root.rgbColor.g, root.rgbColor.b, 0.42)) : "#2F3540")
                            : (root.ledOn ? Qt.lighter(root.rgbColor, 1.15) : "#C5CCD7"))
                }
                GradientStop {
                    position: 1.0
                    color: root.shiftStyle
                        ? (root.ledOn ? Qt.darker(root.rgbColor, 1.22) : "#6E553E")
                        : (root.darkCap
                            ? (root.ledOn && !root.ledBar ? Qt.tint("#1B1F27", Qt.rgba(root.rgbColor.r, root.rgbColor.g, root.rgbColor.b, 0.30)) : "#1E222A")
                            : (root.ledOn ? Qt.darker(root.rgbColor, 1.14) : "#A0A8B5"))
                }
            }

            // Inner recessed center for SHIFT-style key
            Rectangle {
                visible: root.shiftStyle
                anchors.fill: parent
                anchors.margins: 3.5
                radius: Math.max(2, parent.radius - 2)
                color: "#181B21"
            }

            // Subtle specular top bevel
            Rectangle {
                visible: !root.circular && !root.shiftStyle
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.leftMargin: 3
                anchors.rightMargin: 3
                anchors.topMargin: 1
                height: 1
                color: "#FFFFFF"
                opacity: root.ledOn ? 0.42 : (root.darkCap ? 0.16 : 0.40)
            }

            // Pressed darkening overlay
            Rectangle {
                visible: root.isDown
                anchors.fill: parent
                radius: parent.radius
                color: "#000000"
                opacity: 0.22
            }

            // Optional matte hardware LED bar along top edge (BCR2000 / XTouchCompact style)
            Rectangle {
                visible: root.ledBar
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: parent.top
                anchors.topMargin: root.compact ? 2 : 3
                width: Math.max(14, parent.width * 0.56)
                height: root.compact ? 2.5 : 3.5
                radius: height / 2
                color: root.ledOn ? root.rgbColor : "#12151A"
                border.width: 0.6
                border.color: root.ledOn ? Qt.lighter(root.rgbColor, 1.35) : "#3A414E"

                Rectangle {
                    visible: root.ledOn
                    anchors.fill: parent
                    anchors.margins: -2
                    radius: height / 2
                    color: root.rgbColor
                    opacity: 0.48
                }
            }

            // Center label or symbol
            Text {
                anchors.centerIn: parent
                anchors.verticalCenterOffset: root.ledBar ? (root.compact ? 3 : 2.5) : 0
                width: parent.width - 8
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                text: root.symbolText.length > 0 ? root.symbolText : root.label
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: root.symbolText.length > 0 ? 10 : 8
                font.pixelSize: root.symbolText.length > 0
                    ? (root.circular ? Math.max(15, Math.round(capContainer.height * 0.36)) : (root.compact ? 12 : 14))
                    : (root.compact ? 11 : 13)
                font.weight: Font.DemiBold
                font.bold: true
                color: {
                    if (root.shiftStyle) {
                        return root.ledOn ? "#FFF0CC" : "#F0CFA6"
                    }
                    if (root.symbolText.length > 0 && root.symbolColor.a > 0.01) {
                        return root.ledOn ? "#FFFFFF" : root.symbolColor
                    }
                    if (root.darkCap) {
                        if (root.symbolText.length > 0 && root.ledOn) {
                            return root.rgbColor
                        }
                        return "#F4F6FA"
                    }
                    return "#101318"
                }
            }
        }
    }

    // Crisp PreSonus-style secondary shift legend pill underneath keycap
    Rectangle {
        visible: !root.circular && root.secondaryLabel.length > 0
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        width: Math.max(28, root.width - 1)
        height: 14
        radius: 2.5
        color: "#D8DEE9"

        Text {
            anchors.fill: parent
            anchors.leftMargin: 2
            anchors.rightMargin: 2
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: root.secondaryLabel
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 8
            font.pixelSize: 10
            font.bold: true
            color: "#101318"
        }
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        enabled: root.interactive
        cursorShape: root.interactive ? Qt.PointingHandCursor : Qt.ArrowCursor

        onPressed: function(mouse) {
            mouse.accepted = true
            root._localPressed = true
            root.pressStateChanged(true)
        }
        onReleased: function(mouse) {
            var wasDown = root._localPressed
            root._localPressed = false
            if (wasDown) {
                root.pressStateChanged(false)
                if (containsMouse) {
                    root.clicked()
                }
            }
        }
        onCanceled: {
            if (root._localPressed) {
                root._localPressed = false
                root.pressStateChanged(false)
            }
        }
    }
}
