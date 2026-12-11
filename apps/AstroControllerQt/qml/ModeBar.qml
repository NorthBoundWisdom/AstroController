import QtQuick
import QtQuick.Layouts
import GeoControls 1.0

// Always-visible top mode strip restoring the original ConsoleModeBar layout:
// Left: Mock/Hardware switch + Hardware Listen/Send switch + live status & explanation.
// Right: 4-device SegmentedControl switcher.
Rectangle {
    id: root

    implicitHeight: 48
    color: Theme.windowColor

    readonly property bool isMock: appController.mode !== "hardware"
    readonly property bool isHwListen: !isMock && appController.listenOnly
    readonly property bool isHwSend: !isMock && !appController.listenOnly

    readonly property color barAccent: isMock
        ? "#3FD5B8"
        : (isHwListen ? "#F59E0B" : "#22C55E")

    readonly property string statusExplanation: isMock
        ? "模拟设备。没有任何字节到达真实控制台。"
        : (isHwListen
           ? "只监听。显示请求全部被拒绝，不向设备发送。"
           : "允许发送。仅输出授权灯效与本地显式召回。")

    readonly property var deviceIds: ["faderport", "xtouch-one", "xtouch-compact", "bcr2000"]
    readonly property var deviceNames: ["FaderPort v2", "X-Touch One", "X-Touch Compact", "BCR2000"]

    function deviceIndexFor(deviceId) {
        var idx = deviceIds.indexOf(deviceId)
        return idx >= 0 ? idx : 0
    }

    // Subtle mode-colored tint across the top strip
    Rectangle {
        anchors.fill: parent
        color: Qt.rgba(root.barAccent.r, root.barAccent.g, root.barAccent.b, 0.11)
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 18
        anchors.rightMargin: 18
        spacing: 12

        // Segmented switch 1: Mock 设备 | Hardware
        Rectangle {
            Layout.alignment: Qt.AlignVCenter
            implicitHeight: 34
            implicitWidth: modeSwitchRow.implicitWidth + 6
            radius: 8
            color: Qt.rgba(0, 0, 0, 0.34)
            border.color: Qt.rgba(1, 1, 1, 0.08)
            border.width: 1

            RowLayout {
                id: modeSwitchRow
                anchors.fill: parent
                anchors.margins: 3
                spacing: 3

                Rectangle {
                    id: mockBtn
                    implicitHeight: 28
                    implicitWidth: mockTxt.implicitWidth + 20
                    radius: 6
                    color: root.isMock ? "#3FD5B8" : (mockMa.containsMouse ? Qt.rgba(1, 1, 1, 0.08) : "transparent")

                    Text {
                        id: mockTxt
                        anchors.centerIn: parent
                        text: "Mock 设备"
                        font.pixelSize: 13
                        font.weight: root.isMock ? Font.Bold : Font.Medium
                        color: root.isMock ? "#12100E" : "#D3D2CE"
                    }

                    MouseArea {
                        id: mockMa
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: appController.setMode("mock")
                    }
                }

                Rectangle {
                    id: hwBtn
                    implicitHeight: 28
                    implicitWidth: hwTxt.implicitWidth + 20
                    radius: 6
                    color: !root.isMock ? root.barAccent : (hwMa.containsMouse ? Qt.rgba(1, 1, 1, 0.08) : "transparent")

                    Text {
                        id: hwTxt
                        anchors.centerIn: parent
                        text: "Hardware"
                        font.pixelSize: 13
                        font.weight: !root.isMock ? Font.Bold : Font.Medium
                        color: !root.isMock ? "#12100E" : "#D3D2CE"
                    }

                    MouseArea {
                        id: hwMa
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (root.isMock) {
                                appController.setMode("hardware")
                            }
                        }
                    }
                }
            }
        }

        // Segmented switch 2 (Hardware mode only): 只监听 | 允许发送
        Rectangle {
            visible: !root.isMock
            Layout.alignment: Qt.AlignVCenter
            implicitHeight: 34
            implicitWidth: safetyRow.implicitWidth + 6
            radius: 8
            color: Qt.rgba(0, 0, 0, 0.34)
            border.color: Qt.rgba(1, 1, 1, 0.08)
            border.width: 1

            RowLayout {
                id: safetyRow
                anchors.fill: parent
                anchors.margins: 3
                spacing: 3

                Rectangle {
                    implicitHeight: 28
                    implicitWidth: listenTxt.implicitWidth + 18
                    radius: 6
                    color: root.isHwListen ? "#F59E0B" : (listenMa.containsMouse ? Qt.rgba(1, 1, 1, 0.08) : "transparent")

                    Text {
                        id: listenTxt
                        anchors.centerIn: parent
                        text: "只监听"
                        font.pixelSize: 13
                        font.weight: root.isHwListen ? Font.Bold : Font.Medium
                        color: root.isHwListen ? "#12100E" : "#D3D2CE"
                    }

                    MouseArea {
                        id: listenMa
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: appController.setListenOnly(true)
                    }
                }

                Rectangle {
                    implicitHeight: 28
                    implicitWidth: sendTxt.implicitWidth + 18
                    radius: 6
                    color: root.isHwSend ? "#22C55E" : (sendMa.containsMouse ? Qt.rgba(1, 1, 1, 0.08) : "transparent")

                    Text {
                        id: sendTxt
                        anchors.centerIn: parent
                        text: "允许发送"
                        font.pixelSize: 13
                        font.weight: root.isHwSend ? Font.Bold : Font.Medium
                        color: root.isHwSend ? "#12100E" : "#D3D2CE"
                    }

                    MouseArea {
                        id: sendMa
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: appController.setListenOnly(false)
                    }
                }
            }
        }

        // Hardware live connection indicator dot + text
        RowLayout {
            visible: !root.isMock
            Layout.alignment: Qt.AlignVCenter
            spacing: 6

            Rectangle {
                width: 8
                height: 8
                radius: 4
                color: appController.connected ? "#22C55E" : "#F59E0B"
            }

            Text {
                text: appController.connected ? "已连接" : "未连接"
                color: appController.connected ? "#4ADE80" : "#FBBF24"
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }
        }

        // Readable status explanation
        Text {
            Layout.fillWidth: true
            Layout.minimumWidth: 80
            Layout.alignment: Qt.AlignVCenter
            text: root.statusExplanation
            color: "#CCCBC7"
            font.pixelSize: 13
            elide: Text.ElideRight
        }

        // Right: 4-device switcher using GeoControls SegmentedControl
        SegmentedControl {
            id: deviceSeg
            Layout.alignment: Qt.AlignVCenter
            Layout.preferredWidth: 448
            Layout.minimumWidth: 360
            implicitHeight: 34
            radius: 7
            color: "#141210"
            border.color: Theme.midColor
            model: root.deviceNames
            currentIndex: root.deviceIndexFor(appController.activeDeviceId)

            onActivated: function (idx) {
                if (idx >= 0 && idx < root.deviceIds.length) {
                    appController.selectDevice(root.deviceIds[idx])
                }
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
    }

    // Crisp 2px mode-colored bottom accent line
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 2
        color: Qt.rgba(root.barAccent.r, root.barAccent.g, root.barAccent.b, 0.65)
    }
}
