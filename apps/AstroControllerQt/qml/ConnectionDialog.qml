import QtQuick
import QtQuick.Layouts
import GeoControls 1.0

// Hardware MIDI endpoint discovery & connection modal built with GeoControls DialogShell.
DialogShell {
    id: root

    width: 580
    height: 460
    titleText: "MIDI 硬件连接 — " + appController.activeDeviceTitle
    showHeader: true
    showCloseButton: true
    showFooter: true
    showFooterSeparator: true
    bodyFillHeight: true

    property string pickedInputId: appController.selectedInputEndpointId
    property string pickedOutputId: appController.selectedOutputEndpointId

    onOpened: {
        appController.refreshMidiEndpoints()
        pickedInputId = appController.selectedInputEndpointId
        pickedOutputId = appController.selectedOutputEndpointId
    }

    bodyItem: ColumnLayout {
        spacing: 12

        // Safety & connection summary card
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: bannerCol.implicitHeight + 20
            radius: 8
            color: "#15171C"
            border.color: Theme.dividerColor
            border.width: 1

            ColumnLayout {
                id: bannerCol
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 10
                spacing: 4

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Text {
                        text: appController.activeDeviceTitle
                        color: Theme.textColor
                        font.pixelSize: 14
                        font.weight: Font.Bold
                    }

                    Item { Layout.fillWidth: true }

                    Text {
                        text: appController.connectionSummary
                        color: "#3FD5B8"
                        font.family: Theme.monoFont.family
                        font.pixelSize: 12
                        elide: Text.ElideRight
                    }
                }

                Text {
                    Layout.fillWidth: true
                    text: "安全守卫：硬件连接始终以「只监听」且锁定电机召回的状态启动，扫描与连接过程不发送任何 MIDI 字节。"
                    color: Theme.placeholderTextColor
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }
        }

        // Two-column Input / Output endpoint selector
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12

            // MIDI Inputs column
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 6

                Text {
                    text: "MIDI 输入端点 (" + appController.midiInputEndpoints.length + ")"
                    color: Theme.textColor
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 8
                    color: "#14161A"
                    border.color: Theme.dividerColor
                    border.width: 1
                    clip: true

                    CustomScrollView {
                        id: inScroll
                        anchors.fill: parent
                        anchors.margins: 6
                        contentWidth: availableWidth

                        ColumnLayout {
                            width: inScroll.availableWidth
                            spacing: 6

                            Repeater {
                                model: appController.midiInputEndpoints

                                delegate: Rectangle {
                                    id: inCard
                                    required property var modelData
                                    readonly property bool selected: root.pickedInputId === modelData.id

                                    Layout.fillWidth: true
                                    implicitHeight: 48
                                    radius: 6
                                    color: selected
                                        ? Qt.rgba(63 / 255, 213 / 255, 184 / 255, 0.16)
                                        : (inMa.containsMouse ? "#22252C" : "#1B1D22")
                                    border.color: selected ? "#3FD5B8" : "#2A2E37"
                                    border.width: 1

                                    ColumnLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 10
                                        anchors.rightMargin: 10
                                        anchors.topMargin: 6
                                        anchors.bottomMargin: 6
                                        spacing: 2

                                        RowLayout {
                                            Layout.fillWidth: true
                                            spacing: 6

                                            Text {
                                                Layout.fillWidth: true
                                                text: String(inCard.modelData.name || "")
                                                color: Theme.textColor
                                                font.pixelSize: 14
                                                font.weight: inCard.selected ? Font.Bold : Font.Medium
                                                elide: Text.ElideRight
                                            }

                                            Text {
                                                text: inCard.modelData.isHardware ? "HW" : "VIRT"
                                                color: inCard.modelData.isHardware ? "#22C55E" : Theme.placeholderTextColor
                                                font.family: Theme.monoFont.family
                                                font.pixelSize: 11
                                                font.weight: Font.Bold
                                            }
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            text: String(inCard.modelData.manufacturer || inCard.modelData.id || "")
                                            color: Theme.placeholderTextColor
                                            font.pixelSize: 12
                                            elide: Text.ElideRight
                                        }
                                    }

                                    MouseArea {
                                        id: inMa
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: root.pickedInputId = String(inCard.modelData.id)
                                    }
                                }
                            }
                        }
                    }

                    Text {
                        anchors.centerIn: parent
                        visible: appController.midiInputEndpoints.length === 0
                        text: "未检测到 MIDI 输入端点"
                        color: Theme.placeholderTextColor
                        font.pixelSize: 13
                    }
                }
            }

            // MIDI Outputs column
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 6

                Text {
                    text: "MIDI 输出端点 (" + appController.midiOutputEndpoints.length + ")"
                    color: Theme.textColor
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 8
                    color: "#14161A"
                    border.color: Theme.dividerColor
                    border.width: 1
                    clip: true

                    CustomScrollView {
                        id: outScroll
                        anchors.fill: parent
                        anchors.margins: 6
                        contentWidth: availableWidth

                        ColumnLayout {
                            width: outScroll.availableWidth
                            spacing: 6

                            Repeater {
                                model: appController.midiOutputEndpoints

                                delegate: Rectangle {
                                    id: outCard
                                    required property var modelData
                                    readonly property bool selected: root.pickedOutputId === modelData.id

                                    Layout.fillWidth: true
                                    implicitHeight: 48
                                    radius: 6
                                    color: selected
                                        ? Qt.rgba(63 / 255, 213 / 255, 184 / 255, 0.16)
                                        : (outMa.containsMouse ? "#22252C" : "#1B1D22")
                                    border.color: selected ? "#3FD5B8" : "#2A2E37"
                                    border.width: 1

                                    ColumnLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 10
                                        anchors.rightMargin: 10
                                        anchors.topMargin: 6
                                        anchors.bottomMargin: 6
                                        spacing: 2

                                        RowLayout {
                                            Layout.fillWidth: true
                                            spacing: 6

                                            Text {
                                                Layout.fillWidth: true
                                                text: String(outCard.modelData.name || "")
                                                color: Theme.textColor
                                                font.pixelSize: 14
                                                font.weight: outCard.selected ? Font.Bold : Font.Medium
                                                elide: Text.ElideRight
                                            }

                                            Text {
                                                text: outCard.modelData.isHardware ? "HW" : "VIRT"
                                                color: outCard.modelData.isHardware ? "#22C55E" : Theme.placeholderTextColor
                                                font.family: Theme.monoFont.family
                                                font.pixelSize: 11
                                                font.weight: Font.Bold
                                            }
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            text: String(outCard.modelData.manufacturer || outCard.modelData.id || "")
                                            color: Theme.placeholderTextColor
                                            font.pixelSize: 12
                                            elide: Text.ElideRight
                                        }
                                    }

                                    MouseArea {
                                        id: outMa
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: root.pickedOutputId = String(outCard.modelData.id)
                                    }
                                }
                            }
                        }
                    }

                    Text {
                        anchors.centerIn: parent
                        visible: appController.midiOutputEndpoints.length === 0
                        text: "未检测到 MIDI 输出端点"
                        color: Theme.placeholderTextColor
                        font.pixelSize: 13
                    }
                }
            }
        }
    }

    footerItem: RowLayout {
        spacing: 8

        CustomButton {
            text: "刷新端点"
            defaultHeight: 34
            defaultRadius: 6
            leftPadding: 14
            rightPadding: 14
            font.pixelSize: 13
            onClicked: appController.refreshMidiEndpoints()
        }

        CustomButton {
            text: "自动匹配硬件"
            defaultHeight: 34
            defaultRadius: 6
            leftPadding: 14
            rightPadding: 14
            font.pixelSize: 13
            buttonColor: "#1E3A5F"
            hoveredColor: "#254A7A"
            buttonTextColor: "#DBEAFE"
            onClicked: {
                if (appController.autoConnectHardware()) {
                    root.pickedInputId = appController.selectedInputEndpointId
                    root.pickedOutputId = appController.selectedOutputEndpointId
                }
            }
        }

        Item { Layout.fillWidth: true }

        CustomButton {
            text: "断开连接"
            defaultHeight: 34
            defaultRadius: 6
            leftPadding: 14
            rightPadding: 14
            font.pixelSize: 13
            enabled: appController.mode === "hardware" && appController.connected
            onClicked: {
                appController.disconnectHardware()
                root.pickedInputId = ""
                root.pickedOutputId = ""
            }
        }

        CustomButton {
            text: "连接选中端点"
            defaultHeight: 34
            defaultRadius: 6
            leftPadding: 14
            rightPadding: 14
            font.pixelSize: 13
            font.weight: Font.DemiBold
            enabled: root.pickedInputId.length > 0 || root.pickedOutputId.length > 0
            buttonColor: enabled ? "#1E463F" : Theme.buttonDisabledColor
            hoveredColor: "#265950"
            buttonTextColor: enabled ? "#A7F3D0" : Theme.disabledTextColor
            onClicked: appController.connectHardware(root.pickedInputId, root.pickedOutputId)
        }
    }
}
