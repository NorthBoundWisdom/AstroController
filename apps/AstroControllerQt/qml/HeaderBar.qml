import QtQuick
import QtQuick.Layouts
import GeoControls 1.0

// Unified single-row studio top bar consolidating mode/safety switches,
// concise live protocol & connection status, 4-device switcher, and hardware actions.
Rectangle {
    id: root

    implicitHeight: 52
    color: Theme.windowColor

    signal connectionsRequested()

    readonly property bool isMock: appController.mode !== "hardware"
    readonly property bool isHwListen: !isMock && appController.listenOnly
    readonly property bool isHwSend: !isMock && !appController.listenOnly
    readonly property bool motorUnlockable: isMock || !appController.listenOnly
    readonly property bool hasMotorDevice: appController.activeDeviceId !== "bcr2000"

    readonly property color barAccent: isMock
        ? "#3FD5B8"
        : (isHwListen ? "#F59E0B" : "#22C55E")

    readonly property string statusTooltip: isMock
        ? "模拟设备运行中，没有任何 MIDI 字节会到达真实控制台。"
        : (isHwListen
           ? "硬件只监听模式：显示与电机请求全部被拒绝，不向设备发送任何数据。"
           : "硬件允许发送模式：仅输出授权灯效与本地显式电机召回。")

    readonly property var deviceIds: ["faderport", "xtouch-one", "xtouch-compact", "bcr2000", "command8"]
    readonly property var deviceNames: ["FaderPort v2", "X-Touch One", "X-Touch Compact", "BCR2000", "Command|8"]

    property string motorUnlockHint: ""

    Timer {
        id: hintResetTimer
        interval: 3500
        repeat: false
        onTriggered: root.motorUnlockHint = ""
    }

    function deviceIndexFor(deviceId) {
        var idx = deviceIds.indexOf(deviceId)
        return idx >= 0 ? idx : 0
    }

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
            currentIndex: root.isMock ? 0 : 1

            onActivated: function (idx) {
                appController.setMode(idx === 0 ? "mock" : "hardware")
            }
        }

        // 2. Hardware Output Safety Gate (Hardware mode only): 只监听 | 允许发送
        SegmentedControl {
            id: safetySeg
            visible: !root.isMock
            Layout.alignment: Qt.AlignVCenter
            Layout.preferredWidth: 132
            implicitHeight: 32
            radius: 7
            color: Qt.rgba(0, 0, 0, 0.36)
            border.color: Qt.rgba(1, 1, 1, 0.10)
            indicatorColor: root.isHwListen ? "#F59E0B" : "#22C55E"
            separatorColor: Qt.rgba(1, 1, 1, 0.16)
            model: ["只监听", "允许发送"]
            currentIndex: root.isHwListen ? 0 : 1

            onActivated: function (idx) {
                appController.setListenOnly(idx === 0)
            }
        }

        // Subtle vertical separator
        Rectangle {
            Layout.alignment: Qt.AlignVCenter
            width: 1
            height: 20
            color: Qt.rgba(1, 1, 1, 0.11)
        }

        // 3. Concise Live Status & Protocol Info (single non-redundant summary, full detail on hover)
        Item {
            id: statusSummaryArea
            Layout.fillWidth: true
            Layout.minimumWidth: 56
            Layout.alignment: Qt.AlignVCenter
            implicitHeight: 32
            readonly property bool showProtocolText: root.motorUnlockHint.length > 0 || width >= 156

            RowLayout {
                anchors.fill: parent
                spacing: 6

                // Live status indicator dot
                Rectangle {
                    Layout.alignment: Qt.AlignVCenter
                    width: 7
                    height: 7
                    radius: 3.5
                    color: root.motorUnlockHint.length > 0
                        ? Theme.warningColor
                        : (root.isMock
                            ? "#3FD5B8"
                            : (appController.connected ? "#22C55E" : "#F59E0B"))
                }

                // Hardware connection state badge (Hardware mode only, when no transient hint)
                Text {
                    visible: !root.isMock && root.motorUnlockHint.length === 0
                    Layout.alignment: Qt.AlignVCenter
                    text: appController.connected ? "已连接" : "未连接"
                    color: appController.connected ? "#4ADE80" : "#FBBF24"
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                }

                Text {
                    visible: !root.isMock && root.motorUnlockHint.length === 0 && statusSummaryArea.showProtocolText
                    Layout.alignment: Qt.AlignVCenter
                    text: "·"
                    color: Theme.disabledTextColor
                    font.pixelSize: 12
                }

                // Active protocol summary (or transient motor unlock warning hint)
                Text {
                    visible: statusSummaryArea.showProtocolText
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignVCenter
                    text: root.motorUnlockHint.length > 0
                        ? root.motorUnlockHint
                        : appController.activeDeviceSubtitle
                    color: root.motorUnlockHint.length > 0
                        ? Theme.warningColor
                        : "#B8B4AC"
                    font.family: root.motorUnlockHint.length > 0
                        ? Theme.appFont.family
                        : Theme.monoFont.family
                    font.pixelSize: 12
                    font.weight: root.motorUnlockHint.length > 0 ? Font.Medium : Font.Normal
                    elide: Text.ElideRight
                }
            }

            HoverHandler {
                id: statusHover
            }

            CustomToolTip {
                visible: statusHover.hovered
                delay: ToolTipConfig.shortDelay
                text: root.statusTooltip + "\n" + appController.activeDeviceSubtitle
            }
        }

        // 4. Primary 5-Device Surface Switcher
        SegmentedControl {
            id: deviceSeg
            Layout.alignment: Qt.AlignVCenter
            Layout.preferredWidth: 530
            Layout.minimumWidth: 440
            Layout.maximumWidth: 550
            implicitHeight: 32
            radius: 7
            color: Qt.rgba(0, 0, 0, 0.36)
            border.color: Qt.rgba(1, 1, 1, 0.10)
            separatorColor: Qt.rgba(1, 1, 1, 0.16)
            model: root.deviceNames
            currentIndex: root.deviceIndexFor(appController.activeDeviceId)

            onActivated: function (idx) {
                if (idx >= 0 && idx < root.deviceIds.length) {
                    appController.selectDevice(root.deviceIds[idx])
                }
            }
        }

        // Subtle vertical separator before actions
        Rectangle {
            Layout.alignment: Qt.AlignVCenter
            width: 1
            height: 20
            color: Qt.rgba(1, 1, 1, 0.11)
        }

        // 5. Compact Hardware Actions: Motor Recall Gate (fixed width -> zero jump across devices) & MIDI Connections
        RowLayout {
            Layout.alignment: Qt.AlignVCenter
            spacing: 8

            CustomButton {
                id: motorRecallBtn
                Layout.preferredWidth: 118
                Layout.minimumWidth: 118
                Layout.maximumWidth: 118
                enabled: root.hasMotorDevice
                defaultHeight: 32
                defaultRadius: 6
                leftPadding: 10
                rightPadding: 10
                font.pixelSize: 12
                font.weight: (root.hasMotorDevice && appController.motorRecallEnabled) ? Font.Bold : Font.Medium
                text: !root.hasMotorDevice
                    ? "无电动推子"
                    : (appController.motorRecallEnabled ? "电机召回: 已开" : "电机已锁定")
                buttonColor: !root.hasMotorDevice
                    ? Theme.buttonDisabledColor
                    : (appController.motorRecallEnabled
                        ? "#3B280D"
                        : (root.motorUnlockable ? Theme.buttonColor : Theme.buttonDisabledColor))
                hoveredColor: (root.hasMotorDevice && appController.motorRecallEnabled) ? "#4F3612" : Theme.buttonHoveredColor
                pressedColor: (root.hasMotorDevice && appController.motorRecallEnabled) ? "#2E1F0A" : Theme.buttonPressedColor
                buttonTextColor: !root.hasMotorDevice
                    ? Theme.disabledTextColor
                    : (appController.motorRecallEnabled
                        ? "#FCD34D"
                        : (root.motorUnlockable ? Theme.buttonTextColor : Theme.disabledTextColor))
                tooltipText: !root.hasMotorDevice
                    ? "BCR2000 为纯旋钮控制器，无电动推子机构"
                    : (root.motorUnlockable
                        ? "控制是否允许本地显式电动推子位置召回（远程电机始终禁止）"
                        : "当前处于硬件「只监听」状态，请先切换至「允许发送」后再解锁电机召回")

                onClicked: {
                    if (!root.hasMotorDevice) {
                        return
                    }
                    if (!root.motorUnlockable) {
                        root.motorUnlockHint = "请先切换至「允许发送」再开启电机召回"
                        hintResetTimer.restart()
                        return
                    }
                    root.motorUnlockHint = ""
                    appController.setMotorRecallEnabled(!appController.motorRecallEnabled)
                }
            }

            CustomButton {
                id: midiConnBtn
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
    }

    Connections {
        target: appController
        function onActiveDeviceChanged() {
            var targetIdx = root.deviceIndexFor(appController.activeDeviceId)
            if (deviceSeg.currentIndex !== targetIdx) {
                deviceSeg.currentIndex = targetIdx
            }
        }
        function onModeChanged() {
            var mIdx = root.isMock ? 0 : 1
            if (modeSeg.currentIndex !== mIdx) {
                modeSeg.currentIndex = mIdx
            }
        }
        function onListenOnlyChanged() {
            var sIdx = root.isHwListen ? 0 : 1
            if (safetySeg.currentIndex !== sIdx) {
                safetySeg.currentIndex = sIdx
            }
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
