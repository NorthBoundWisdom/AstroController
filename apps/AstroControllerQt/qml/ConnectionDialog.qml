import QtQuick
import QtQuick.Layouts
import GeoControls 1.0

// Hardware MIDI endpoint discovery & connection modal built with GeoControls DialogShell.
DialogShell {
    id: root

    width: 640
    height: 530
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

    // Keep peer Mock devices in their own group. Selecting one picks only its
    // matching return path; the controller also verifies both IDs before open.
    function selectEndpoint(row, input) {
        if (row.isMock) {
            const other = input ? appController.midiOutputEndpoints : appController.midiInputEndpoints
            const pair = other.find(ep => ep.isMock && ep.instance === row.instance
                && ep.mockDeviceId === row.mockDeviceId)
            pickedInputId = input ? row.id : (pair ? pair.id : "")
            pickedOutputId = input ? (pair ? pair.id : "") : row.id
        } else {
            if (input) {
                pickedInputId = pickedInputId === row.id ? "" : row.id
                if (appController.midiOutputEndpoints.some(ep => ep.id === pickedOutputId && ep.isMock))
                    pickedOutputId = ""
            } else {
                pickedOutputId = pickedOutputId === row.id ? "" : row.id
                if (appController.midiInputEndpoints.some(ep => ep.id === pickedInputId && ep.isMock))
                    pickedInputId = ""
            }
        }
    }

    readonly property bool incompleteMockPair:
        appController.midiInputEndpoints.some(ep => ep.id === pickedInputId && ep.isMock)
        !== appController.midiOutputEndpoints.some(ep => ep.id === pickedOutputId && ep.isMock)

    component EndpointColumn: ColumnLayout {
        id: column
        required property bool input
        readonly property var endpoints: input ? appController.midiInputEndpoints : appController.midiOutputEndpoints
        readonly property string picked: input ? root.pickedInputId : root.pickedOutputId
        readonly property string connectedId: input ? appController.selectedInputEndpointId : appController.selectedOutputEndpointId
        Layout.fillWidth: true
        Layout.preferredWidth: 1
        Layout.fillHeight: true
        spacing: 6

        Text {
            text: (column.input ? "MIDI 输入端点" : "MIDI 输出端点") + " (" + column.endpoints.length + ")"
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
            clip: true

            CustomScrollView {
                id: endpointScroll
                anchors.fill: parent
                anchors.margins: 6
                contentWidth: availableWidth

                ColumnLayout {
                    width: endpointScroll.availableWidth
                    spacing: 6

                    Repeater {
                        model: [false, true]
                        delegate: ColumnLayout {
                            id: group
                            required property bool modelData
                            readonly property var rows: column.endpoints.filter(ep => !!ep.isMock === modelData)
                            Layout.fillWidth: true
                            visible: rows.length > 0
                            spacing: 6

                            Text {
                                visible: appController.allowMockConnections
                                text: group.modelData ? "AstroController · Mock 联调" : "常规端点"
                                color: group.modelData ? Theme.highlightColor : Theme.placeholderTextColor
                                font.pixelSize: 12
                            }

                            Repeater {
                                model: group.rows
                                delegate: Rectangle {
                                    id: card
                                    required property var modelData
                                    readonly property bool selected: column.picked === modelData.id
                                    enabled: !modelData.isMock || modelData.mockDeviceId === appController.activeDeviceId
                                    opacity: enabled ? 1 : 0.5
                                    readonly property bool connected: root.hardwareConnected && column.connectedId === modelData.id
                                    objectName: "endpoint-" + (column.input ? "in-" : "out-") + modelData.id
                                    Layout.fillWidth: true
                                    implicitHeight: 48
                                    radius: 6
                                    color: selected ? "#153832" : mouse.containsMouse ? "#272523" : "#1F1D1B"
                                    border.color: selected ? Theme.highlightColor : connected ? "#22664A" : Theme.dividerColor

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
                                                text: card.modelData.name
                                                textFormat: Text.PlainText
                                                color: Theme.textColor
                                                font.pixelSize: 14
                                                font.weight: card.selected ? Font.Bold : Font.Medium
                                                elide: Text.ElideRight
                                            }
                                            Text {
                                                visible: card.connected
                                                text: "已连接"
                                                color: "#86EFAC"
                                                font.pixelSize: 10
                                            }
                                            Text {
                                                text: !card.enabled ? "型号不符" : card.modelData.isMock ? "MOCK" : card.modelData.isHardware ? "HW" : "VIRT"
                                                color: card.modelData.isMock ? Theme.highlightColor
                                                    : card.modelData.isHardware ? "#22C55E" : Theme.placeholderTextColor
                                                font.family: Theme.monoFont.family
                                                font.pixelSize: 11
                                                font.weight: Font.Bold
                                            }
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            text: card.modelData.isMock
                                                ? "PID " + card.modelData.pid + " · " + card.modelData.instance
                                                : String(card.modelData.manufacturer || card.modelData.id)
                                            textFormat: Text.PlainText
                                            color: Theme.placeholderTextColor
                                            font.pixelSize: 12
                                            elide: Text.ElideRight
                                        }
                                    }

                                    MouseArea {
                                        id: mouse
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: root.selectEndpoint(card.modelData, column.input)
                                    }
                                }
                            }
                        }
                    }
                }
            }

            Text {
                anchors.centerIn: parent
                visible: column.endpoints.length === 0
                text: column.input ? "未检测到 MIDI 输入端点" : "未检测到 MIDI 输出端点"
                color: Theme.placeholderTextColor
                font.pixelSize: 13
            }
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
                        text: "连接输出后，设备可自动初始化并发送心跳，操作反馈控件会直接发送。电动推子需点击「发送位置」。"
                        color: Theme.placeholderTextColor
                        font.pixelSize: 12
                        wrapMode: Text.WordWrap
                    }
                }
            }

            CustomCheckBox {
                objectName: "allowMockConnections"
                Layout.fillWidth: true
                text: "允许连接其他 AstroController 实例的虚拟设备"
                tooltipText: "仅本次运行有效，关闭后立即断开联调连接"
                font.pixelSize: 13
                Binding on checked { value: appController.allowMockConnections }
                onClicked: {
                    appController.allowMockConnections = checked
                    root.pruneStalePickedEndpoints()
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 12
                EndpointColumn { input: true }
                EndpointColumn { input: false }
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
                text: root.incompleteMockPair ? "缺少配对端点" : root.selectionMatchesConnected
                    ? "已连接"
                    : (root.switchingEndpoints ? "切换连接端口" : "连接选中端点")
                defaultHeight: 34
                defaultRadius: 6
                leftPadding: 14
                rightPadding: 14
                font.pixelSize: 13
                font.weight: Font.DemiBold
                enabled: root.hasPickedEndpoints && !root.incompleteMockPair && !root.selectionMatchesConnected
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
