import QtQuick
import QtQuick.Controls as QQC
import QtQuick.Layouts
import GeoControls 1.0

CustomDialog {
    id: root
    title: "MIDI Hardware Connections"
    modal: true
    parent: QQC.Overlay.overlay
    anchors.centerIn: parent
    width: 580
    height: 450
    standardButtons: QQC.Dialog.Close

    property string pickedInputId: appController.selectedInputEndpointId
    property string pickedOutputId: appController.selectedOutputEndpointId

    onOpened: {
        appController.refreshMidiEndpoints()
        pickedInputId = appController.selectedInputEndpointId
        pickedOutputId = appController.selectedOutputEndpointId
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        // Status + safety notice banner
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: bannerCol.implicitHeight + 16
            radius: 6
            color: "#111827"
            border.color: "#1E3A5F"
            border.width: 1

            ColumnLayout {
                id: bannerCol
                anchors.fill: parent
                anchors.margins: 8
                spacing: 4

                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        text: appController.activeDeviceTitle
                        color: "#F8FAFC"
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                    }
                    Item { Layout.fillWidth: true }
                    Text {
                        text: appController.connectionSummary
                        color: "#38BDF8"
                        font.family: Theme.monoFont.family
                        font.pixelSize: 10
                    }
                }

                Text {
                    Layout.fillWidth: true
                    text: "Safety invariant: Hardware connections always start in Listen-Only mode with Motor Recall disabled. Zero MIDI bytes are emitted on scan or connect."
                    color: "#94A3B8"
                    font.pixelSize: 11
                    wrapMode: Text.WordWrap
                }
            }
        }

        // Two-column endpoint picker
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 10

            // Inputs
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 6

                Text {
                    text: "MIDI Inputs (" + appController.midiInputEndpoints.length + ")"
                    color: "#CBD5E1"
                    font.pixelSize: 11
                    font.weight: Font.DemiBold
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 6
                    color: "#0F1318"
                    border.color: "#2D3644"
                    border.width: 1

                    ListView {
                        id: inList
                        anchors.fill: parent
                        anchors.margins: 4
                        clip: true
                        spacing: 3
                        model: appController.midiInputEndpoints

                        delegate: Rectangle {
                            id: inRow
                            required property var modelData
                            readonly property bool selected: root.pickedInputId === modelData.id

                            width: inList.width
                            height: 36
                            radius: 4
                            color: selected ? "#1E3A5F" : (inMa.containsMouse ? "#1A222D" : "transparent")
                            border.color: selected ? "#38BDF8" : "transparent"
                            border.width: selected ? 1 : 0

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 5
                                spacing: 1

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text {
                                        text: inRow.modelData.name
                                        color: "#F1F5F9"
                                        font.pixelSize: 11
                                        Layout.fillWidth: true
                                        elide: Text.ElideRight
                                    }
                                    Text {
                                        text: inRow.modelData.isHardware ? "HW" : "VIRT"
                                        color: inRow.modelData.isHardware ? "#22C55E" : "#94A3B8"
                                        font.family: Theme.monoFont.family
                                        font.pixelSize: 9
                                    }
                                }

                                Text {
                                    text: inRow.modelData.manufacturer || inRow.modelData.id
                                    color: "#64748B"
                                    font.pixelSize: 9
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                            }

                            MouseArea {
                                id: inMa
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.pickedInputId = inRow.modelData.id
                            }
                        }
                    }

                    Text {
                        anchors.centerIn: parent
                        visible: appController.midiInputEndpoints.length === 0
                        text: "No MIDI inputs found"
                        color: "#64748B"
                        font.pixelSize: 11
                    }
                }
            }

            // Outputs
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 6

                Text {
                    text: "MIDI Outputs (" + appController.midiOutputEndpoints.length + ")"
                    color: "#CBD5E1"
                    font.pixelSize: 11
                    font.weight: Font.DemiBold
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 6
                    color: "#0F1318"
                    border.color: "#2D3644"
                    border.width: 1

                    ListView {
                        id: outList
                        anchors.fill: parent
                        anchors.margins: 4
                        clip: true
                        spacing: 3
                        model: appController.midiOutputEndpoints

                        delegate: Rectangle {
                            id: outRow
                            required property var modelData
                            readonly property bool selected: root.pickedOutputId === modelData.id

                            width: outList.width
                            height: 36
                            radius: 4
                            color: selected ? "#1E3A5F" : (outMa.containsMouse ? "#1A222D" : "transparent")
                            border.color: selected ? "#38BDF8" : "transparent"
                            border.width: selected ? 1 : 0

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 5
                                spacing: 1

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text {
                                        text: outRow.modelData.name
                                        color: "#F1F5F9"
                                        font.pixelSize: 11
                                        Layout.fillWidth: true
                                        elide: Text.ElideRight
                                    }
                                    Text {
                                        text: outRow.modelData.isHardware ? "HW" : "VIRT"
                                        color: outRow.modelData.isHardware ? "#22C55E" : "#94A3B8"
                                        font.family: Theme.monoFont.family
                                        font.pixelSize: 9
                                    }
                                }

                                Text {
                                    text: outRow.modelData.manufacturer || outRow.modelData.id
                                    color: "#64748B"
                                    font.pixelSize: 9
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                            }

                            MouseArea {
                                id: outMa
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.pickedOutputId = outRow.modelData.id
                            }
                        }
                    }

                    Text {
                        anchors.centerIn: parent
                        visible: appController.midiOutputEndpoints.length === 0
                        text: "No MIDI outputs found"
                        color: "#64748B"
                        font.pixelSize: 11
                    }
                }
            }
        }

        // Action row
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            CustomButton {
                text: "Refresh"
                defaultHeight: 30
                onClicked: appController.refreshMidiEndpoints()
            }

            CustomButton {
                text: "Auto-Match Hardware"
                defaultHeight: 30
                buttonColor: "#0C4A6E"
                hoveredColor: "#0369A1"
                onClicked: {
                    if (appController.autoConnectHardware()) {
                        root.pickedInputId = appController.selectedInputEndpointId
                        root.pickedOutputId = appController.selectedOutputEndpointId
                    }
                }
            }

            Item { Layout.fillWidth: true }

            CustomButton {
                text: "Disconnect"
                defaultHeight: 30
                enabled: appController.mode === "hardware" && appController.connected
                onClicked: {
                    appController.disconnectHardware()
                    root.pickedInputId = ""
                    root.pickedOutputId = ""
                }
            }

            CustomButton {
                text: "Connect Selected"
                defaultHeight: 30
                enabled: root.pickedInputId.length > 0 || root.pickedOutputId.length > 0
                buttonColor: "#14532D"
                hoveredColor: "#166534"
                onClicked: appController.connectHardware(root.pickedInputId, root.pickedOutputId)
            }
        }
    }
}
