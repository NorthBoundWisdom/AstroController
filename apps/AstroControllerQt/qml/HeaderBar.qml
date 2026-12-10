import QtQuick
import QtQuick.Layouts
import GeoControls 1.0

// Sub-header directly below ModeBar restoring ConsoleHeaderBar:
// Left: bold 22px uppercase console title + 13px monospace protocol subtitle.
// Right: Motor Recall toggle, MIDI Connection dialog button, and live status pill.
Rectangle {
    id: root

    implicitHeight: 64
    color: Theme.windowColor

    signal connectionsRequested()

    readonly property bool isMock: appController.mode !== "hardware"
    readonly property bool motorUnlockable: isMock || !appController.listenOnly
    readonly property bool hasMotorDevice: appController.activeDeviceId !== "bcr2000"

    property string motorUnlockHint: ""

    Timer {
        id: hintResetTimer
        interval: 3500
        repeat: false
        onTriggered: root.motorUnlockHint = ""
    }

    function shortDeviceBadgeName() {
        if (appController.activeDeviceId === "faderport") return "PreSonus FP2"
        if (appController.activeDeviceId === "xtouch-one") return "X-Touch One"
        if (appController.activeDeviceId === "xtouch-compact") return "X-Touch Compact"
        return "BCR2000"
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 18
        anchors.rightMargin: 18
        spacing: 14

        // Left: Title & Subtitle
        ColumnLayout {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignVCenter
            spacing: 2

            Text {
                Layout.fillWidth: true
                text: appController.activeDeviceHeaderTitle
                color: Theme.textColor
                font.pixelSize: 22
                font.weight: Font.Bold
                font.letterSpacing: 0.6
                elide: Text.ElideRight
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Text {
                    text: appController.activeDeviceSubtitle
                    color: Theme.placeholderTextColor
                    font.family: Theme.monoFont.family
                    font.pixelSize: 13
                    elide: Text.ElideRight
                }

                Text {
                    visible: root.motorUnlockHint.length > 0
                    text: "· " + root.motorUnlockHint
                    color: Theme.warningColor
                    font.pixelSize: 12
                    font.weight: Font.Medium
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
            }
        }

        // Right: Action buttons & status pill
        RowLayout {
            Layout.alignment: Qt.AlignVCenter
            spacing: 10

            CustomButton {
                id: motorRecallBtn
                visible: root.hasMotorDevice
                defaultHeight: 34
                defaultRadius: 6
                leftPadding: 14
                rightPadding: 14
                font.pixelSize: 13
                font.weight: appController.motorRecallEnabled ? Font.Bold : Font.Medium
                text: appController.motorRecallEnabled ? "电机召回: 已开启" : "电机已锁定"
                buttonColor: appController.motorRecallEnabled
                    ? "#3B280D"
                    : (root.motorUnlockable ? Theme.buttonColor : Theme.buttonDisabledColor)
                hoveredColor: appController.motorRecallEnabled ? "#4F3612" : Theme.buttonHoveredColor
                pressedColor: appController.motorRecallEnabled ? "#2E1F0A" : Theme.buttonPressedColor
                buttonTextColor: appController.motorRecallEnabled
                    ? "#FCD34D"
                    : (root.motorUnlockable ? Theme.buttonTextColor : Theme.disabledTextColor)
                tooltipText: root.motorUnlockable
                    ? "控制是否允许本地显式电动推子位置召回（远程电机始终禁止）"
                    : "当前处于硬件「只监听」状态，请先在顶部切换至「允许发送」后再解锁电机召回"

                onClicked: {
                    if (!root.motorUnlockable) {
                        root.motorUnlockHint = "请先在顶部切换至「允许发送」再开启电机召回"
                        hintResetTimer.restart()
                        return
                    }
                    root.motorUnlockHint = ""
                    appController.setMotorRecallEnabled(!appController.motorRecallEnabled)
                }
            }

            CustomButton {
                id: midiConnBtn
                defaultHeight: 34
                defaultRadius: 6
                leftPadding: 14
                rightPadding: 14
                font.pixelSize: 13
                text: "MIDI 连接..."
                tooltipText: "扫描、匹配并连接硬件 MIDI 输入/输出端点"
                onClicked: root.connectionsRequested()
            }

            // Live status pill
            Rectangle {
                Layout.alignment: Qt.AlignVCenter
                implicitHeight: 34
                implicitWidth: statusPillRow.implicitWidth + 22
                radius: 7
                readonly property color pillColor: root.isMock
                    ? "#3FD5B8"
                    : (appController.connected ? "#22C55E" : "#F59E0B")

                color: Qt.rgba(pillColor.r, pillColor.g, pillColor.b, 0.13)
                border.color: Qt.rgba(pillColor.r, pillColor.g, pillColor.b, 0.45)
                border.width: 1

                RowLayout {
                    id: statusPillRow
                    anchors.centerIn: parent
                    spacing: 7

                    Rectangle {
                        width: 8
                        height: 8
                        radius: 4
                        color: root.isMock
                            ? "#3FD5B8"
                            : (appController.connected ? "#22C55E" : "#F59E0B")
                    }

                    Text {
                        text: root.isMock
                            ? "Mock 设备运行中"
                            : (appController.connected
                               ? (root.shortDeviceBadgeName() + " 已连接")
                               : "硬件未连接")
                        color: root.isMock
                            ? "#3FD5B8"
                            : (appController.connected ? "#4ADE80" : "#FBBF24")
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                    }
                }
            }
        }
    }

    // Crisp 1px bottom divider
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 1
        color: Theme.dividerColor
    }
}
