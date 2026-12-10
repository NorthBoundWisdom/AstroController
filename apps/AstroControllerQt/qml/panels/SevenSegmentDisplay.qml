import QtQuick

Item {
    id: root

    property string text: "----"
    property int digitCount: 4
    property color segmentColor: "#FF4A38"
    property color bezelColor: "#0B0D11"
    property color glassColor: "#140B08"
    property bool showAssignmentSplit: false
    property bool selected: false

    readonly property string displayedText: {
        var raw = (text === undefined || text === null) ? "" : String(text)
        var count = Math.max(1, digitCount)
        if (raw.length >= count) {
            return raw.substring(0, count)
        }
        var padded = raw
        while (padded.length < count) {
            padded += " "
        }
        return padded
    }

    implicitWidth: Math.max(80, digitCount * 22 + 16)
    implicitHeight: 40

    // Standard 7-segment bitmask: bit 0=a, 1=b, 2=c, 3=d, 4=e, 5=f, 6=g
    function glyphMask(ch) {
        switch (ch) {
        case "0": return 0x3F
        case "1": return 0x06
        case "2": return 0x5B
        case "3": return 0x4F
        case "4": return 0x66
        case "5": return 0x6D
        case "6": return 0x7D
        case "7": return 0x07
        case "8": return 0x7F
        case "9": return 0x6F
        case "-": return 0x40
        case "_": return 0x08
        case "A": case "a": return 0x77
        case "B": case "b": return 0x7C
        case "C": return 0x39
        case "c": return 0x58
        case "D": case "d": return 0x5E
        case "E": case "e": return 0x79
        case "F": case "f": return 0x71
        case "G": case "g": return 0x3D
        case "H": return 0x76
        case "h": return 0x74
        case "I": case "i": return 0x06
        case "J": case "j": return 0x1E
        case "L": case "l": return 0x38
        case "N": case "n": return 0x54
        case "O": return 0x3F
        case "o": return 0x5C
        case "P": case "p": return 0x73
        case "R": case "r": return 0x50
        case "S": case "s": return 0x6D
        case "T": case "t": return 0x78
        case "U": return 0x3E
        case "u": return 0x1C
        case "Y": case "y": return 0x6E
        case " ": default: return 0x00
        }
    }

    // Recessed dark bezel
    Rectangle {
        anchors.fill: parent
        radius: 5
        color: root.bezelColor
        border.width: root.selected ? 1.8 : 1
        border.color: root.selected ? "#38BDF8" : "#252A33"

        // Tinted LED display lens
        Rectangle {
            anchors.fill: parent
            anchors.margins: 3
            radius: 3
            color: root.glassColor
            border.width: 0.8
            border.color: "#050608"

            Row {
                id: digitRow
                anchors.centerIn: parent
                spacing: root.digitCount > 6 ? 4 : 5

                Repeater {
                    model: Math.max(1, root.digitCount)
                    delegate: Item {
                        required property int index
                        readonly property string ch: root.displayedText.charAt(index)
                        readonly property int mask: root.glyphMask(ch)
                        readonly property bool isSplitGap: root.showAssignmentSplit && index === 2

                        width: Math.max(
                            11,
                            Math.min(
                                22,
                                (root.width - 14 - Math.max(0, root.digitCount - 1) * digitRow.spacing - (root.showAssignmentSplit ? 10 : 0))
                                / Math.max(1, root.digitCount)
                            )
                        ) + (isSplitGap ? 10 : 0)
                        height: Math.max(18, root.height - 12)

                        Item {
                            id: segBox
                            x: isSplitGap ? 10 : 0
                            width: parent.width - (isSplitGap ? 10 : 0)
                            height: parent.height

                            readonly property real t: Math.max(2.0, Math.min(3.4, width * 0.18))
                            readonly property real halfH: height / 2.0
                            readonly property color offColor: Qt.rgba(root.segmentColor.r, root.segmentColor.g, root.segmentColor.b, 0.08)

                            // Segment a (top)
                            Rectangle {
                                x: segBox.t
                                y: 0
                                width: Math.max(2, segBox.width - 2 * segBox.t)
                                height: segBox.t
                                radius: segBox.t / 2
                                color: (mask & 0x01) ? root.segmentColor : segBox.offColor
                            }
                            // Segment b (top-right)
                            Rectangle {
                                x: segBox.width - segBox.t
                                y: segBox.t * 0.7
                                width: segBox.t
                                height: Math.max(2, segBox.halfH - segBox.t * 1.1)
                                radius: segBox.t / 2
                                color: (mask & 0x02) ? root.segmentColor : segBox.offColor
                            }
                            // Segment c (bottom-right)
                            Rectangle {
                                x: segBox.width - segBox.t
                                y: segBox.halfH + segBox.t * 0.4
                                width: segBox.t
                                height: Math.max(2, segBox.halfH - segBox.t * 1.1)
                                radius: segBox.t / 2
                                color: (mask & 0x04) ? root.segmentColor : segBox.offColor
                            }
                            // Segment d (bottom)
                            Rectangle {
                                x: segBox.t
                                y: segBox.height - segBox.t
                                width: Math.max(2, segBox.width - 2 * segBox.t)
                                height: segBox.t
                                radius: segBox.t / 2
                                color: (mask & 0x08) ? root.segmentColor : segBox.offColor
                            }
                            // Segment e (bottom-left)
                            Rectangle {
                                x: 0
                                y: segBox.halfH + segBox.t * 0.4
                                width: segBox.t
                                height: Math.max(2, segBox.halfH - segBox.t * 1.1)
                                radius: segBox.t / 2
                                color: (mask & 0x10) ? root.segmentColor : segBox.offColor
                            }
                            // Segment f (top-left)
                            Rectangle {
                                x: 0
                                y: segBox.t * 0.7
                                width: segBox.t
                                height: Math.max(2, segBox.halfH - segBox.t * 1.1)
                                radius: segBox.t / 2
                                color: (mask & 0x20) ? root.segmentColor : segBox.offColor
                            }
                            // Segment g (middle)
                            Rectangle {
                                x: segBox.t
                                y: segBox.halfH - segBox.t / 2
                                width: Math.max(2, segBox.width - 2 * segBox.t)
                                height: segBox.t
                                radius: segBox.t / 2
                                color: (mask & 0x40) ? root.segmentColor : segBox.offColor
                            }
                        }
                    }
                }
            }
        }
    }
}
