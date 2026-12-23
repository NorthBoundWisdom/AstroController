import QtQuick
import QtQuick.Layouts
import GeoControls 1.0

// Unified single-row studio top bar consolidating the session mode,
// live status and hardware actions.
Rectangle {
    id: root

    implicitHeight: 52
    color: Theme.windowColor

    signal connectionsRequested()

    readonly property bool isMock: appController.mode !== "hardware"
    readonly property color barAccent: isMock ? "#3FD5B8"
        : appController.canSendOutput ? "#22C55E" : "#F59E0B"
    readonly property string statusTooltip: isMock
        ? "模拟模式，不向真实硬件发送 MIDI"
        : appController.canSendOutput
          ? "输出已连接，设备可自动初始化并发送心跳"
          : "未连接输出，无法发送反馈"

    readonly property var powerInfo: appController.mockPowerStates[appController.activeDeviceId] || ({})
    readonly property string mockStatus: !powerInfo.powered ? "已关机"
        : powerInfo.error ? "虚拟 MIDI 不可用"
        : appController.activeDeviceId === "mirabox-m18" ? "HID 模拟"
        : powerInfo.online ? "MIDI 在线" : "本地模拟"

    // Subtle mode-colored wash across the unified header bar
    Rectangle {
        anchors.fill: parent
        color: Qt.rgba(root.barAccent.r, root.barAccent.g, root.barAccent.b, 0.08)
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        spacing: 10

        // 1. Session Mode Switch: Mock | Hardware
        SegmentedControl {
            id: modeSeg
            Layout.alignment: Qt.AlignVCenter
            Layout.preferredWidth: 136
            implicitHeight: 32
            radius: 7
            color: Qt.rgba(0, 0, 0, 0.36)
            border.color: Qt.rgba(1, 1, 1, 0.10)
            indicatorColor: root.barAccent
            separatorColor: Qt.rgba(1, 1, 1, 0.16)
            model: ["Mock", "Hardware"]
            // SegmentedControl writes currentIndex on click. Keep following controller resets.
            Binding on currentIndex { value: root.isMock ? 0 : 1 }

            onActivated: function (idx) {
                appController.setMode(idx === 0 ? "mock" : "hardware")
            }
        }

        // Subtle vertical separator
        Rectangle {
            Layout.alignment: Qt.AlignVCenter
            width: 1
            height: 20
            color: Qt.rgba(1, 1, 1, 0.11)
        }

        // Concise Live Status & Protocol Info (single non-redundant summary, full detail on hover)
        Item {
            id: statusSummaryArea
            Layout.fillWidth: true
            Layout.minimumWidth: 56
            Layout.alignment: Qt.AlignVCenter
            implicitHeight: 32
            readonly property bool showProtocolText: width >= 156

            RowLayout {
                anchors.fill: parent
                spacing: 6

                // Live status indicator dot
                Rectangle {
                    Layout.alignment: Qt.AlignVCenter
                    width: 7
                    height: 7
                    radius: 3.5
                    color: root.isMock
                        ? (!root.powerInfo.powered ? Theme.placeholderTextColor : root.powerInfo.error ? "#F59E0B" : "#3FD5B8")
                        : root.barAccent
                }

                // Current device status
                Text {
                    Layout.alignment: Qt.AlignVCenter
                    objectName: "connectionStatus"
                    text: root.isMock ? root.mockStatus
                        : appController.connectedToMock ? "已连接 · Mock 联调"
                        : appController.canSendOutput ? "输出已连接"
                        : appController.connected ? "仅输入已连接" : "未连接"
                    color: root.isMock ? (root.powerInfo.error ? "#FBBF24" : Theme.textColor)
                        : appController.canSendOutput ? "#4ADE80" : "#FBBF24"
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                }

                Text {
                    visible: statusSummaryArea.showProtocolText
                    Layout.alignment: Qt.AlignVCenter
                    text: "·"
                    color: Theme.disabledTextColor
                    font.pixelSize: 12
                }

                // Active protocol summary
                Text {
                    visible: statusSummaryArea.showProtocolText
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignVCenter
                    text: root.isMock && root.powerInfo.error ? root.powerInfo.error
                        : appController.activeDeviceSubtitle
                    color: "#B8B4AC"
                    font.family: Theme.monoFont.family
                    font.pixelSize: 12
                    font.weight: Font.Normal
                    elide: Text.ElideRight
                }
            }

            HoverHandler {
                id: statusHover
            }

            CustomToolTip {
                visible: statusHover.hovered
                delay: ToolTipConfig.shortDelay
                text: root.isMock
                    ? (root.powerInfo.error || root.statusTooltip)
                    : (root.statusTooltip + "\n" + appController.connectionSummary)
            }
        }

        Text {
            visible: root.isMock && !!root.powerInfo.powered && !!root.powerInfo.portName && !!root.powerInfo.online
            text: "DAW  ·  " + (root.powerInfo.portName || "")
            color: root.barAccent
            font.pixelSize: 13
            Layout.maximumWidth: 320
            elide: Text.ElideMiddle
        }

        CustomButton {
            visible: root.isMock && !!root.powerInfo.powered && !!root.powerInfo.error
            text: "重试 MIDI"
            onClicked: appController.setMockPower(appController.activeDeviceId, true)
        }

        // Hardware MIDI Connections Action
        CustomButton {
            id: midiConnBtn
            visible: !root.isMock
            Layout.alignment: Qt.AlignVCenter
            Layout.preferredWidth: 96
            Layout.minimumWidth: 96
            defaultHeight: 32
            defaultRadius: 6
            leftPadding: 10
            rightPadding: 10
            font.pixelSize: 12
            font.weight: Font.Medium
            text: "MIDI 连接..."
            tooltipText: "扫描、匹配并连接硬件 MIDI 输入/输出端点"
            onClicked: root.connectionsRequested()
        }
    }

    // Crisp 1.5px mode-colored bottom accent rule
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 2
        color: Qt.rgba(root.barAccent.r, root.barAccent.g, root.barAccent.b, 0.55)
    }
}
