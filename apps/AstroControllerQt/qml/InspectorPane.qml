import QtQuick
import QtQuick.Controls as QQC
import QtQuick.Layouts
import GeoControls 1.0

Rectangle {
    id: root
    color: "#151A22"

    signal connectionsRequested()

    readonly property bool hasSelection: appController.selectedControlId.length > 0
    readonly property bool selectedIsButton: appController.selectedControlId.startsWith("button.")
    readonly property bool hasMotorFader: appController.activeDeviceId !== "bcr2000"

    CustomScrollView {
        id: inspectorScroll
        anchors.fill: parent
        contentWidth: availableWidth

        ColumnLayout {
            width: inspectorScroll.availableWidth
            spacing: 12

            Item {
                implicitHeight: 2
            }

            // Card 1: Selected Control Inspector
            Rectangle {
                Layout.fillWidth: true
                Layout.leftMargin: 12
                Layout.rightMargin: 12
                implicitHeight: selCol.implicitHeight + 24
                radius: 8
                color: "#181D24"
                border.color: "#2D3644"
                border.width: 1

                ColumnLayout {
                    id: selCol
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 8

                    Text {
                        text: "INSPECTOR"
                        color: "#64748B"
                        font.family: Theme.monoFont.family
                        font.pixelSize: 10
                        font.weight: Font.Bold
                    }

                    Text {
                        Layout.fillWidth: true
                        text: root.hasSelection ? appController.selectedControlLabel : "No Control Selected"
                        color: "#F1F5F9"
                        font.pixelSize: 15
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                    }

                    Text {
                        Layout.fillWidth: true
                        visible: root.hasSelection
                        text: appController.selectedControlId
                        color: "#38BDF8"
                        font.family: Theme.monoFont.family
                        font.pixelSize: 11
                        elide: Text.ElideRight
                    }

                    // Value readout box
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 54
                        radius: 6
                        color: "#0F1318"
                        border.color: "#242C38"
                        border.width: 1

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 8
                            spacing: 6

                            RowLayout {
                                Layout.fillWidth: true

                                Text {
                                    text: "Normalized"
                                    color: "#8B96A8"
                                    font.pixelSize: 11
                                }

                                Item { Layout.fillWidth: true }

                                Text {
                                    text: root.hasSelection
                                          ? (appController.selectedControlValue.toFixed(3) + "  ("
                                             + Math.round(appController.selectedControlValue * 100) + "%)")
                                          : "--"
                                    color: "#38BDF8"
                                    font.family: Theme.monoFont.family
                                    font.pixelSize: 12
                                    font.weight: Font.Bold
                                }
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                height: 6
                                radius: 3
                                color: "#1E293B"

                                Rectangle {
                                    width: parent.width * Math.max(0, Math.min(1, root.hasSelection ? appController.selectedControlValue : 0))
                                    height: parent.height
                                    radius: 3
                                    color: "#38BDF8"
                                }
                            }
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: root.hasSelection && appController.selectedControlMeta.length > 0
                              ? appController.selectedControlMeta
                              : "Click any fader, encoder, or button on the console surface to inspect its live MIDI state."
                        color: "#8B96A8"
                        font.pixelSize: 11
                        wrapMode: Text.WordWrap
                    }
                }
            }

            // Card 2: Manual Feedback & Motor Test Actions
            Rectangle {
                Layout.fillWidth: true
                Layout.leftMargin: 12
                Layout.rightMargin: 12
                implicitHeight: actionsCol.implicitHeight + 24
                radius: 8
                color: "#181D24"
                border.color: "#2D3644"
                border.width: 1

                ColumnLayout {
                    id: actionsCol
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 8

                    Text {
                        text: "MANUAL FEEDBACK"
                        color: "#64748B"
                        font.family: Theme.monoFont.family
                        font.pixelSize: 10
                        font.weight: Font.Bold
                    }

                    CustomButton {
                        Layout.fillWidth: true
                        text: "Toggle Selected LED"
                        enabled: !appController.listenOnly && root.selectedIsButton
                        defaultHeight: 30
                        onClicked: appController.toggleButtonLed(appController.selectedControlId)
                    }

                    Text {
                        visible: root.hasMotorFader
                        text: "Motor Fader Recall (Local Operator)"
                        color: "#94A3B8"
                        font.pixelSize: 11
                        Layout.topMargin: 2
                    }

                    RowLayout {
                        visible: root.hasMotorFader
                        Layout.fillWidth: true
                        spacing: 6

                        CustomButton {
                            Layout.fillWidth: true
                            text: "0%"
                            enabled: !appController.listenOnly && appController.motorRecallEnabled
                            defaultHeight: 28
                            onClicked: appController.recallMotor(0, 0.0)
                        }
                        CustomButton {
                            Layout.fillWidth: true
                            text: "50%"
                            enabled: !appController.listenOnly && appController.motorRecallEnabled
                            defaultHeight: 28
                            onClicked: appController.recallMotor(0, 0.5)
                        }
                        CustomButton {
                            Layout.fillWidth: true
                            text: "100%"
                            enabled: !appController.listenOnly && appController.motorRecallEnabled
                            defaultHeight: 28
                            onClicked: appController.recallMotor(0, 1.0)
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: appController.listenOnly
                              ? "Output gated: disable Listen-Only in the header to test LEDs or motor recall."
                              : (root.hasMotorFader && !appController.motorRecallEnabled
                                 ? "LED feedback unlocked. Arm Motor Recall in the header to test fader motion."
                                 : "Local feedback path active. Remote motor output remains strictly blocked (INV-03).")
                        color: appController.listenOnly ? "#86EFAC" : "#FDE68A"
                        font.pixelSize: 10
                        wrapMode: Text.WordWrap
                    }

                    CustomButton {
                        Layout.fillWidth: true
                        Layout.topMargin: 4
                        text: "Reset Surface State"
                        defaultHeight: 28
                        onClicked: appController.resetDeviceState()
                    }
                }
            }

            // Card 3: Safety Invariants Summary
            Rectangle {
                Layout.fillWidth: true
                Layout.leftMargin: 12
                Layout.rightMargin: 12
                implicitHeight: safetyCol.implicitHeight + 24
                radius: 8
                color: "#181D24"
                border.color: "#2D3644"
                border.width: 1

                ColumnLayout {
                    id: safetyCol
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 7

                    Text {
                        text: "SAFETY GUARDRAILS"
                        color: "#64748B"
                        font.family: Theme.monoFont.family
                        font.pixelSize: 10
                        font.weight: Font.Bold
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "Listen-Only"; color: "#CBD5E1"; font.pixelSize: 11 }
                        Item { Layout.fillWidth: true }
                        Text {
                            text: appController.listenOnly ? "LOCKED" : "OPEN"
                            color: appController.listenOnly ? "#22C55E" : "#F59E0B"
                            font.family: Theme.monoFont.family
                            font.pixelSize: 10
                            font.weight: Font.Bold
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "Motor Recall"; color: "#CBD5E1"; font.pixelSize: 11 }
                        Item { Layout.fillWidth: true }
                        Text {
                            text: appController.motorRecallEnabled ? "ARMED" : "GATED"
                            color: appController.motorRecallEnabled ? "#F59E0B" : "#22C55E"
                            font.family: Theme.monoFont.family
                            font.pixelSize: 10
                            font.weight: Font.Bold
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "Remote Motor (D35)"; color: "#CBD5E1"; font.pixelSize: 11 }
                        Item { Layout.fillWidth: true }
                        Text {
                            text: "DENIED"
                            color: "#22C55E"
                            font.family: Theme.monoFont.family
                            font.pixelSize: 10
                            font.weight: Font.Bold
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "Origin Mode"; color: "#CBD5E1"; font.pixelSize: 11 }
                        Item { Layout.fillWidth: true }
                        Text {
                            text: appController.mode === "hardware" ? "HARDWARE" : "SIMULATION"
                            color: appController.mode === "hardware" ? "#F59E0B" : "#38BDF8"
                            font.family: Theme.monoFont.family
                            font.pixelSize: 10
                            font.weight: Font.Bold
                        }
                    }

                    CustomButton {
                        Layout.fillWidth: true
                        Layout.topMargin: 4
                        text: "MIDI Endpoints..."
                        defaultHeight: 28
                        onClicked: root.connectionsRequested()
                    }
                }
            }

            Item {
                implicitHeight: 8
            }
        }
    }
}
