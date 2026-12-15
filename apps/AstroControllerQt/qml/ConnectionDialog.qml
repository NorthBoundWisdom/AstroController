import QtQuick
import QtQuick.Layouts
import GeoControls 1.0

// Hardware MIDI endpoint discovery & connection modal built with GeoControls DialogShell.
DialogShell {
    id: root

    width: 640
    height: 490
    cornerRadius: 10
    showHeader: false
    showCloseButton: false
    showFooter: true
    showFooterSeparator: true
    bodyFillHeight: true
    contentMargin: 0
    topSpacerHeight: 0
    bottomSpacerHeight: 0
    footerTopMargin: 10
    footerBottomMargin: 10

    background: Rectangle {
        radius: root.cornerRadius
        color: Theme.windowColor
        border.color: Theme.midColor
        border.width: 1
        antialiasing: true
    }

    property string pickedInputId: appController.selectedInputEndpointId
    property string pickedOutputId: appController.selectedOutputEndpointId

    readonly property bool hardwareConnected: appController.mode === "hardware" && appController.connected
    readonly property bool hasPickedEndpoints: pickedInputId.length > 0 || pickedOutputId.length > 0
    readonly property bool selectionMatchesConnected: hardwareConnected
        && pickedInputId === appController.selectedInputEndpointId
        && pickedOutputId === appController.selectedOutputEndpointId
    readonly property bool switchingEndpoints: hardwareConnected
        && hasPickedEndpoints
        && !selectionMatchesConnected

    function endpointListContains(list, targetId) {
        if (!targetId || targetId.length === 0) {
            return false
        }
        for (var i = 0; i < list.length; ++i) {
            if (list[i] && String(list[i].id) === targetId) {
                return true
            }
        }
        return false
    }

    function pruneStalePickedEndpoints() {
        if (pickedInputId.length > 0 && !endpointListContains(appController.midiInputEndpoints, pickedInputId)) {
            pickedInputId = ""
        }
        if (pickedOutputId.length > 0 && !endpointListContains(appController.midiOutputEndpoints, pickedOutputId)) {
            pickedOutputId = ""
        }
    }

    onOpened: {
        appController.refreshMidiEndpoints()
        pickedInputId = appController.selectedInputEndpointId
        pickedOutputId = appController.selectedOutputEndpointId
    }

    bodyItem: ColumnLayout {
        spacing: 0

        // Compact 34px dialog title bar (avoids DialogShell's missing Layout.preferredHeight on header)
        Rectangle {
            objectName: "dialogTitleBar"
            Layout.fillWidth: true
            Layout.minimumHeight: 34
            Layout.preferredHeight: 34
            Layout.maximumHeight: 34
            color: Theme.alternateBaseColor
            radius: root.cornerRadius
            antialiasing: true

            // Square off bottom corners of header
            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: root.cornerRadius
                color: parent.color
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 8
                spacing: 8

                Text {
                    Layout.fillWidth: true
                    text: "MIDI 硬件连接 — " + appController.activeDeviceTitle
                    color: Theme.textColor
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }

                Rectangle {
                    Layout.alignment: Qt.AlignVCenter
                    implicitWidth: 24
                    implicitHeight: 24
                    radius: 5
                    color: closeMa.pressed ? Theme.buttonPressedColor : (closeMa.containsMouse ? Theme.buttonHoveredColor : "transparent")

                    Text {
                        anchors.centerIn: parent
                        text: "✕"
                        color: closeMa.containsMouse ? Theme.textColor : Theme.placeholderTextColor
                        font.pixelSize: 12
                        font.weight: Font.Medium
                    }

                    MouseArea {
                        id: closeMa
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.requestClose("button")
                    }
                }
            }

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 1
                color: Theme.dividerColor
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.leftMargin: 16
            Layout.rightMargin: 16
            Layout.topMargin: 12
            Layout.bottomMargin: 12
            spacing: 10

            // Safety & connection summary card
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: bannerCol.implicitHeight + 20
                radius: 8
                color: "#191715"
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
                        spacing: 12

                        Text {
                            text: appController.activeDeviceTitle
                            color: Theme.textColor
                            font.pixelSize: 14
                            font.weight: Font.Bold
                        }

                        Text {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignRight
                            text: appController.connectionSummary
                            color: "#3FD5B8"
                            font.family: Theme.monoFont.family
                            font.pixelSize: 12
                            elide: Text.ElideRight
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: "安全守卫：硬件连接始终以「只监听」状态启动，扫描与连接过程不发送任何 MIDI 字节。"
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
                    color: "#181614"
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
                                    readonly property bool isConnectedEndpoint: root.hardwareConnected
                                        && appController.selectedInputEndpointId === modelData.id

                                    Layout.fillWidth: true
                                    implicitHeight: 48
                                    radius: 6
                                    color: selected
                                        ? Qt.rgba(63 / 255, 213 / 255, 184 / 255, 0.16)
                                        : (inMa.containsMouse ? "#272523" : "#1F1D1B")
                                    border.color: selected ? "#3FD5B8" : (isConnectedEndpoint ? "#22664A" : "#312F2B")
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

                                            Rectangle {
                                                visible: inCard.isConnectedEndpoint
                                                implicitWidth: inConnLabel.implicitWidth + 10
                                                implicitHeight: 16
                                                radius: 4
                                                color: "#143D2C"
                                                border.color: "#22664A"
                                                border.width: 1

                                                Text {
                                                    id: inConnLabel
                                                    anchors.centerIn: parent
                                                    text: "已连接"
                                                    color: "#86EFAC"
                                                    font.pixelSize: 10
                                                    font.weight: Font.DemiBold
                                                }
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
                    color: "#181614"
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
                                    readonly property bool isConnectedEndpoint: root.hardwareConnected
                                        && appController.selectedOutputEndpointId === modelData.id

                                    Layout.fillWidth: true
                                    implicitHeight: 48
                                    radius: 6
                                    color: selected
                                        ? Qt.rgba(63 / 255, 213 / 255, 184 / 255, 0.16)
                                        : (outMa.containsMouse ? "#272523" : "#1F1D1B")
                                    border.color: selected ? "#3FD5B8" : (isConnectedEndpoint ? "#22664A" : "#312F2B")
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

                                            Rectangle {
                                                visible: outCard.isConnectedEndpoint
                                                implicitWidth: outConnLabel.implicitWidth + 10
                                                implicitHeight: 16
                                                radius: 4
                                                color: "#143D2C"
                                                border.color: "#22664A"
                                                border.width: 1

                                                Text {
                                                    id: outConnLabel
                                                    anchors.centerIn: parent
                                                    text: "已连接"
                                                    color: "#86EFAC"
                                                    font.pixelSize: 10
                                                    font.weight: Font.DemiBold
                                                }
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
    }

    footerItem: Item {
        implicitHeight: footerRow.implicitHeight

        RowLayout {
            id: footerRow
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 16
            anchors.rightMargin: 16
            spacing: 8

            CustomButton {
                text: "刷新端点"
                defaultHeight: 34
                defaultRadius: 6
                leftPadding: 14
                rightPadding: 14
                font.pixelSize: 13
                onClicked: {
                    appController.refreshMidiEndpoints()
                    root.pruneStalePickedEndpoints()
                }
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
                enabled: root.hardwareConnected
                onClicked: appController.disconnectHardware()
            }

            CustomButton {
                id: connectBtn
                objectName: "connectEndpointsButton"
                Layout.minimumWidth: 112
                text: root.selectionMatchesConnected
                    ? "已连接"
                    : (root.switchingEndpoints ? "切换连接端口" : "连接选中端点")
                defaultHeight: 34
                defaultRadius: 6
                leftPadding: 14
                rightPadding: 14
                font.pixelSize: 13
                font.weight: Font.DemiBold
                enabled: root.hasPickedEndpoints && !root.selectionMatchesConnected
                buttonColor: "#363430"
                hoveredColor: "#46433E"
                pressedColor: "#2B2926"
                buttonTextColor: "#F3F1EC"
                highlightedTextColor: "#F3F1EC"
                disabledColor: root.selectionMatchesConnected ? "#143D2C" : Theme.buttonDisabledColor
                disabledTextColor: root.selectionMatchesConnected ? "#86EFAC" : Theme.disabledTextColor
                onClicked: {
                    if (appController.connectHardware(root.pickedInputId, root.pickedOutputId)) {
                        root.pickedInputId = appController.selectedInputEndpointId
                        root.pickedOutputId = appController.selectedOutputEndpointId
                    }
                }
            }
        }
    }
}
