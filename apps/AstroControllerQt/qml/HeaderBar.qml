import QtQuick
import QtQuick.Controls as QQC
import QtQuick.Layouts
import GeoControls 1.0

Rectangle {
    id: root
    implicitHeight: 54
    color: "#151A22"

    readonly property bool compactHeader: width < 1120

    signal connectionsRequested()

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: root.compactHeader ? 8 : 14
        anchors.rightMargin: root.compactHeader ? 8 : 14
        spacing: root.compactHeader ? 6 : 12

        // Brand emblem
        RowLayout {
            spacing: root.compactHeader ? 6 : 8
            Layout.alignment: Qt.AlignVCenter

            Rectangle {
                width: 10
                height: 10
                radius: 5
                color: appController.connected ? "#22C55E" : "#F59E0B"
                border.color: appController.connected ? "#86EFAC" : "#FDE68A"
                border.width: 1
            }

            Text {
                text: "AstroController"
                color: "#F1F5F9"
                font.pixelSize: root.compactHeader ? 13 : 14
                font.weight: Font.Bold
            }

            Rectangle {
                visible: !root.compactHeader
                implicitWidth: versionLabel.implicitWidth + 10
                implicitHeight: 18
                radius: 4
                color: "#1E293B"
                border.color: "#334155"
                border.width: 1

                Text {
                    id: versionLabel
                    anchors.centerIn: parent
                    text: "QT6"
                    color: "#38BDF8"
                    font.family: Theme.monoFont.family
                    font.pixelSize: 10
                    font.weight: Font.Bold
                }
            }
        }

        // Divider
        Rectangle {
            visible: !root.compactHeader
            width: 1
            height: 24
            color: "#2D3644"
        }

        // 4-device segmented switcher
        Rectangle {
            id: deviceSwitcher
            Layout.alignment: Qt.AlignVCenter
            implicitHeight: 32
            implicitWidth: deviceRow.implicitWidth + 6
            radius: 7
            color: "#0E1217"
            border.color: "#2D3644"
            border.width: 1

            RowLayout {
                id: deviceRow
                anchors.fill: parent
                anchors.margins: 3
                spacing: 3

                Repeater {
                    model: appController.availableDevices

                    delegate: Rectangle {
                        id: devTab
                        required property var modelData
                        readonly property bool active: appController.activeDeviceId === modelData.id

                        implicitHeight: 26
                        implicitWidth: devLabel.implicitWidth + (root.compactHeader ? 10 : 18)
                        radius: 5
                        color: active ? "#0284C7" : (devMouse.containsMouse ? "#1E2633" : "transparent")
                        border.color: active ? "#38BDF8" : "transparent"
                        border.width: active ? 1 : 0

                        Text {
                            id: devLabel
                            anchors.centerIn: parent
                            text: devTab.modelData.name
                            color: devTab.active ? "#FFFFFF" : "#CBD5E1"
                            font.pixelSize: root.compactHeader ? 11 : 12
                            font.weight: devTab.active ? Font.DemiBold : Font.Normal
                        }

                        MouseArea {
                            id: devMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: appController.selectDevice(devTab.modelData.id)
                        }
                    }
                }
            }
        }

        Item {
            Layout.fillWidth: true
        }

        // Mock / Hardware mode segmented toggle
        Rectangle {
            Layout.alignment: Qt.AlignVCenter
            implicitHeight: 30
            implicitWidth: modeRow.implicitWidth + 6
            radius: 6
            color: "#0E1217"
            border.color: "#2D3644"
            border.width: 1

            RowLayout {
                id: modeRow
                anchors.fill: parent
                anchors.margins: 3
                spacing: 3

                Rectangle {
                    id: mockPill
                    readonly property bool isMock: appController.mode === "mock"
                    implicitHeight: 24
                    implicitWidth: mockLbl.implicitWidth + 14
                    radius: 4
                    color: isMock ? "#1E3A5F" : (mockMa.containsMouse ? "#1C232E" : "transparent")
                    border.color: isMock ? "#38BDF8" : "transparent"
                    border.width: isMock ? 1 : 0

                    Text {
                        id: mockLbl
                        anchors.centerIn: parent
                        text: "Mock"
                        color: mockPill.isMock ? "#E0F2FE" : "#94A3B8"
                        font.pixelSize: 11
                        font.weight: Font.DemiBold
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
                    id: hwPill
                    readonly property bool isHw: appController.mode === "hardware"
                    implicitHeight: 24
                    implicitWidth: hwLbl.implicitWidth + 14
                    radius: 4
                    color: isHw ? "#451A03" : (hwMa.containsMouse ? "#1C232E" : "transparent")
                    border.color: isHw ? "#F59E0B" : "transparent"
                    border.width: isHw ? 1 : 0

                    Text {
                        id: hwLbl
                        anchors.centerIn: parent
                        text: "Hardware"
                        color: hwPill.isHw ? "#FEF3C7" : "#94A3B8"
                        font.pixelSize: 11
                        font.weight: Font.DemiBold
                    }

                    MouseArea {
                        id: hwMa
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: appController.setMode("hardware")
                    }
                }
            }
        }

        // Listen-Only safety toggle badge
        Rectangle {
            Layout.alignment: Qt.AlignVCenter
            implicitHeight: 30
            implicitWidth: listenRow.implicitWidth + 16
            radius: 6
            color: appController.listenOnly ? "#0B291A" : "#271F14"
            border.color: appController.listenOnly ? "#22C55E" : "#F59E0B"
            border.width: 1

            RowLayout {
                id: listenRow
                anchors.centerIn: parent
                spacing: 6

                Rectangle {
                    width: 7
                    height: 7
                    radius: 3.5
                    color: appController.listenOnly ? "#22C55E" : "#F59E0B"
                }

                Text {
                    text: appController.listenOnly ? "Listen-Only" : "Write Open"
                    color: appController.listenOnly ? "#86EFAC" : "#FDE68A"
                    font.pixelSize: 11
                    font.weight: Font.DemiBold
                }
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: appController.setListenOnly(!appController.listenOnly)
            }
        }

        // Motor Recall safety toggle pill (gated by listenOnly)
        Rectangle {
            Layout.alignment: Qt.AlignVCenter
            implicitHeight: 30
            implicitWidth: motorRow.implicitWidth + 16
            radius: 6
            opacity: appController.listenOnly ? 0.5 : 1.0
            color: appController.motorRecallEnabled ? "#451A03" : "#181D24"
            border.color: appController.motorRecallEnabled ? "#F59E0B" : "#2D3644"
            border.width: 1

            RowLayout {
                id: motorRow
                anchors.centerIn: parent
                spacing: 6

                Rectangle {
                    width: 7
                    height: 7
                    radius: 3.5
                    color: appController.motorRecallEnabled ? "#F59E0B" : "#64748B"
                }

                Text {
                    text: appController.motorRecallEnabled ? "Motor Armed" : "Motor Gated"
                    color: appController.motorRecallEnabled ? "#FDE68A" : "#94A3B8"
                    font.pixelSize: 11
                    font.weight: Font.DemiBold
                }
            }

            MouseArea {
                anchors.fill: parent
                enabled: !appController.listenOnly
                cursorShape: enabled ? Qt.PointingHandCursor : Qt.ForbiddenCursor
                onClicked: appController.setMotorRecallEnabled(!appController.motorRecallEnabled)
            }
        }

        // Connections dialog button
        CustomButton {
            Layout.alignment: Qt.AlignVCenter
            text: "Connections..."
            defaultHeight: 30
            defaultRadius: 6
            onClicked: root.connectionsRequested()
        }
    }

    // Bottom 1px border
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 1
        color: "#2D3644"
    }
}
