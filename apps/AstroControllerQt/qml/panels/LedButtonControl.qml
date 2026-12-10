import QtQuick

Item {
    id: root

    property string label: ""
    property string secondaryLabel: ""
    property string symbolText: ""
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

    implicitWidth: circular ? 52 : (compact ? 46 : 60)
    implicitHeight: circular ? 52 : (secondaryLabel.length > 0 ? 44 : (compact ? 24 : 32))

    function _capHeight() {
        if (circular) {
            return Math.min(width, height)
        }
        return secondaryLabel.length > 0 ? Math.max(18, height - 14) : height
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
            anchors.margins: -3
            radius: root.circular ? (width / 2) : (root.cornerRadius + 3)
            color: root.rgbColor
            opacity: root.darkCap && !root.ledBar ? 0.22 : 0.30
        }

        // Recessed dark keycap housing bezel
        Rectangle {
            id: bezel
            anchors.fill: parent
            radius: root.circular ? (width / 2) : root.cornerRadius
            color: "#0C0E12"
            border.width: root.selected ? 2 : 1
            border.color: root.selected ? "#38BDF8" : "#242830"
        }

        // Main keycap surface
        Rectangle {
            id: capFace
            anchors.fill: parent
            anchors.margins: root.circular ? 2.5 : 2
            radius: root.circular ? (width / 2) : Math.max(2, root.cornerRadius - 1.5)
            border.width: 1
            border.color: root.ledOn
                ? Qt.lighter(root.rgbColor, 1.15)
                : (root.shiftStyle ? "#A37E5B" : (root.darkCap ? "#343942" : "#6F7682"))

            gradient: Gradient {
                GradientStop {
                    position: 0.0
                    color: root.shiftStyle
                        ? (root.ledOn ? root.rgbColor : "#7C624B")
                        : (root.darkCap
                            ? (root.ledOn && !root.ledBar ? Qt.tint("#262B34", Qt.rgba(root.rgbColor.r, root.rgbColor.g, root.rgbColor.b, 0.38)) : "#2A2F38")
                            : (root.ledOn ? Qt.lighter(root.rgbColor, 1.18) : "#767E8A"))
                }
                GradientStop {
                    position: 1.0
                    color: root.shiftStyle
                        ? (root.ledOn ? Qt.darker(root.rgbColor, 1.25) : "#5A4636")
                        : (root.darkCap
                            ? (root.ledOn && !root.ledBar ? Qt.tint("#1A1E25", Qt.rgba(root.rgbColor.r, root.rgbColor.g, root.rgbColor.b, 0.28)) : "#1B1F26")
                            : (root.ledOn ? Qt.darker(root.rgbColor, 1.15) : "#565D68"))
                }
            }

            // Inner recessed center for SHIFT-style key
            Rectangle {
                visible: root.shiftStyle
                anchors.fill: parent
                anchors.margins: 3
                radius: Math.max(2, parent.radius - 2)
                color: "#1B1E24"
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
                opacity: root.ledOn ? 0.35 : 0.16
            }

            // Pressed darkening overlay
            Rectangle {
                visible: root.isDown
                anchors.fill: parent
                radius: parent.radius
                color: "#000000"
                opacity: 0.20
            }

            // Optional matte hardware LED bar along top edge (BCR2000 / XTouchCompact style)
            Rectangle {
                visible: root.ledBar
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: parent.top
                anchors.topMargin: root.compact ? 2.5 : 3.5
                width: Math.max(12, parent.width * 0.56)
                height: root.compact ? 3 : 3.5
                radius: height / 2
                color: root.ledOn ? root.rgbColor : "#12151A"
                border.width: 0.6
                border.color: root.ledOn ? Qt.lighter(root.rgbColor, 1.35) : "#333944"

                Rectangle {
                    visible: root.ledOn
                    anchors.fill: parent
                    anchors.margins: -2
                    radius: height / 2
                    color: root.rgbColor
                    opacity: 0.45
                }
            }

            // Center label or symbol
            Text {
                anchors.centerIn: parent
                anchors.verticalCenterOffset: root.ledBar ? 2.5 : 0
                width: parent.width - 4
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                text: root.symbolText.length > 0 ? root.symbolText : root.label
                elide: Text.ElideRight
                font.pixelSize: root.symbolText.length > 0
                    ? (root.circular ? Math.max(12, Math.round(capContainer.height * 0.34)) : (root.compact ? 10 : 12))
                    : (root.compact ? 8 : 10)
                font.bold: true
                font.family: Qt.platform.os === "osx" ? "Menlo" : (Qt.platform.os === "windows" ? "Consolas" : "monospace")
                color: {
                    if (root.shiftStyle) {
                        return root.ledOn ? "#FFE4B5" : "#E6C7A3"
                    }
                    if (root.darkCap) {
                        if (root.symbolText.length > 0 && root.ledOn) {
                            return root.rgbColor
                        }
                        return root.ledOn ? "#F4F7FA" : "#AEB6C2"
                    }
                    return "#121418"
                }
            }
        }
    }

    // Optional PreSonus-style secondary shift legend pill underneath keycap
    Rectangle {
        visible: !root.circular && root.secondaryLabel.length > 0
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        width: Math.max(24, root.width - 2)
        height: 11
        radius: 2
        color: "#C9CFD8"

        Text {
            anchors.fill: parent
            anchors.leftMargin: 2
            anchors.rightMargin: 2
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: root.secondaryLabel
            elide: Text.ElideRight
            font.pixelSize: 8
            font.bold: true
            color: "#14171C"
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
