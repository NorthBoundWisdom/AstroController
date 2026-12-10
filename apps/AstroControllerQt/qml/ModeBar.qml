import QtQuick
import QtQuick.Layouts
import GeoControls 1.0

Rectangle {
    id: root
    implicitHeight: 30
    color: "#0D1015"

    // Top 1px border
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 1
        color: "#2D3644"
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 14
        spacing: 12

        // Connection status dot + active device
        RowLayout {
            spacing: 6

            Rectangle {
                width: 7
                height: 7
                radius: 3.5
                color: appController.connected ? "#22C55E" : "#EF4444"
            }

            Text {
                text: appController.activeDeviceTitle
                color: "#E2E8F0"
                font.pixelSize: 11
                font.weight: Font.DemiBold
            }
        }

        Text {
            text: "·"
            color: "#475569"
            font.pixelSize: 12
        }

        // Mode tag
        Text {
            text: appController.mode === "hardware" ? "HARDWARE" : "SIMULATION"
            color: appController.mode === "hardware" ? "#F59E0B" : "#38BDF8"
            font.family: Theme.monoFont.family
            font.pixelSize: 10
            font.weight: Font.Bold
        }

        Text {
            text: "·"
            color: "#475569"
            font.pixelSize: 12
        }

        // Connection summary
        Text {
            Layout.fillWidth: true
            text: appController.connectionSummary
            color: "#94A3B8"
            font.pixelSize: 11
            elide: Text.ElideRight
        }

        // Capture indicator
        RowLayout {
            visible: appController.captureActive
            spacing: 5

            Rectangle {
                width: 7
                height: 7
                radius: 3.5
                color: "#EF4444"
            }

            Text {
                text: "REC " + appController.captureRecordCount
                color: "#FCA5A5"
                font.family: Theme.monoFont.family
                font.pixelSize: 10
                font.weight: Font.Bold
            }
        }

        // MIDI log counter
        Text {
            text: "MIDI: " + appController.midiLog.length
            color: "#94A3B8"
            font.family: Theme.monoFont.family
            font.pixelSize: 10
        }

        // Safety invariant pills
        Rectangle {
            implicitHeight: 20
            implicitWidth: inv01Text.implicitWidth + 12
            radius: 4
            color: appController.listenOnly ? "#0B291A" : "#3B1D0A"
            border.color: appController.listenOnly ? "#166534" : "#92400E"
            border.width: 1

            Text {
                id: inv01Text
                anchors.centerIn: parent
                text: appController.listenOnly ? "INV-01 Listen-Only" : "INV-01 Write Active"
                color: appController.listenOnly ? "#86EFAC" : "#FDE68A"
                font.family: Theme.monoFont.family
                font.pixelSize: 10
            }
        }

        Rectangle {
            implicitHeight: 20
            implicitWidth: inv02Text.implicitWidth + 12
            radius: 4
            color: appController.motorRecallEnabled ? "#451A03" : "#181D24"
            border.color: appController.motorRecallEnabled ? "#D97706" : "#2D3644"
            border.width: 1

            Text {
                id: inv02Text
                anchors.centerIn: parent
                text: appController.motorRecallEnabled ? "Motor Armed" : "Motor Gated"
                color: appController.motorRecallEnabled ? "#FDE68A" : "#94A3B8"
                font.family: Theme.monoFont.family
                font.pixelSize: 10
            }
        }
    }
}
