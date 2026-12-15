import QtQuick
import QtQuick.Layouts
import GeoControls 1.0

// Unified single-row studio top bar consolidating mode/safety switches,
// concise live status, scalable device selector, and hardware actions.
Rectangle {
    id: root

    implicitHeight: 52
    color: Theme.windowColor

    signal connectionsRequested()

    readonly property bool isMock: appController.mode !== "hardware"
    readonly property bool isHwListen: !isMock && appController.listenOnly
    readonly property bool isHwSend: !isMock && !appController.listenOnly

    readonly property color barAccent: isMock
        ? "#3FD5B8"
        : (isHwListen ? "#F59E0B" : "#22C55E")

    readonly property string statusTooltip: isMock
        ? "模拟模式，不向真实硬件发送 MIDI"
        : (isHwListen
           ? "硬件只监听，不向设备发送 MIDI"
           : "硬件允许发送，输出反馈与本机推子控制")

    function deviceIndexFor(deviceId) {
        var list = appController.availableDevices || []
        for (var i = 0; i < list.length; ++i) {
            if (list[i] && list[i].id === deviceId) {
                return i
            }
        }
        return 0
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
                        ? "#3FD5B8"
                        : (appController.connected ? "#22C55E" : "#F59E0B")
                }

                // Hardware connection state badge (Hardware mode only)
                Text {
                    visible: !root.isMock
                    Layout.alignment: Qt.AlignVCenter
                    text: appController.connected ? "已连接" : "未连接"
                    color: appController.connected ? "#4ADE80" : "#FBBF24"
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                }

                Text {
                    visible: !root.isMock && statusSummaryArea.showProtocolText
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
                    text: appController.activeDeviceSubtitle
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
                    ? root.statusTooltip
                    : (root.statusTooltip + "\n" + appController.connectionSummary)
            }
        }

        // 4. Scalable Device Surface Selector ComboBox (driven by appController.availableDevices)
        RowLayout {
            Layout.alignment: Qt.AlignVCenter
            spacing: 8

            Text {
                Layout.alignment: Qt.AlignVCenter
                text: "设备"
                color: Theme.placeholderTextColor
                font.pixelSize: 12
                font.weight: Font.Medium
            }

            CustomComboBox {
                id: deviceCombo
                objectName: "deviceSelectorCombo"
                Layout.alignment: Qt.AlignVCenter
                Layout.preferredWidth: 188
                Layout.minimumWidth: 156
                defaultHeight: 32
                defaultRadius: 6
                font.pixelSize: 13
                font.weight: Font.Medium
                model: appController.availableDevices
                textRole: "name"
                currentIndex: root.deviceIndexFor(appController.activeDeviceId)
                readOnlyBackgroundColor: Theme.buttonColor
                editableBackgroundColor: Theme.popupSurfaceColor
                highlightColor: "#3FD5B8"
                highlightedTextColor: Theme.highlightedTextColor
                tooltipText: "切换控制台设备"

                onActivated: function (idx) {
                    var list = appController.availableDevices || []
                    if (idx >= 0 && idx < list.length && list[idx] && list[idx].id) {
                        appController.selectDevice(String(list[idx].id))
                    }
                }

                Connections {
                    target: deviceCombo.popup
                    function onClosed() {
                        deviceCombo.isExpanded = false
                    }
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

        // 5. Hardware MIDI Connections Action
        CustomButton {
            id: midiConnBtn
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

    Connections {
        target: appController
        function onActiveDeviceChanged() {
            var targetIdx = root.deviceIndexFor(appController.activeDeviceId)
            if (deviceCombo.currentIndex !== targetIdx) {
                deviceCombo.currentIndex = targetIdx
            }
        }
        function onModeChanged() {
            var mIdx = root.isMock ? 0 : 1
            if (modeSeg.currentIndex !== mIdx) {
                modeSeg.currentIndex = mIdx
            }
        }
        function onSafetyStateChanged() {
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
