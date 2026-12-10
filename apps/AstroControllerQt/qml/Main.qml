import QtQuick
import QtQuick.Controls as QQC
import QtQuick.Layouts
import GeoControls 1.0
import GeoControls.AppShell 1.0

ApplicationShell {
    id: root
    visible: true
    width: 1280
    height: 820
    minimumWidth: 960
    minimumHeight: 640
    title: "AstroController — " + appController.activeDeviceTitle

    function panelUrlForDevice(deviceId) {
        if (deviceId === "xtouch-one") return Qt.resolvedUrl("panels/XTouchOnePanel.qml")
        if (deviceId === "xtouch-compact") return Qt.resolvedUrl("panels/XTouchCompactPanel.qml")
        if (deviceId === "bcr2000") return Qt.resolvedUrl("panels/BCR2000Panel.qml")
        return Qt.resolvedUrl("panels/FaderPortPanel.qml")
    }

    function loadActivePanel() {
        panelLoader.setSource(panelUrlForDevice(appController.activeDeviceId), {
            "controller": appController
        })
    }

    Component.onCompleted: loadActivePanel()

    Connections {
        target: appController
        function onActiveDeviceChanged() {
            root.loadActivePanel()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        HeaderBar {
            id: headerBar
            Layout.fillWidth: true
            onConnectionsRequested: connectionDialog.open()
        }

        // Main Split Body: [Hardware Surface + Workspace Drawer] | [InspectorPane]
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // Primary Left/Center Stage
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0

                // Recessed Dark Pro-Audio Hardware Surface Stage
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    color: "#111419"
                    clip: true

                    // Subtle hardware bay backdrop frame
                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: 12
                        radius: 12
                        color: "#141921"
                        border.color: "#242C38"
                        border.width: 1
                        clip: true

                        Loader {
                            id: panelLoader
                            anchors.fill: parent
                            anchors.margins: 10
                            asynchronous: false
                        }
                    }
                }

                // Collapsible Bottom Workspace Drawer
                WorkspaceTabs {
                    id: workspaceTabs
                    Layout.fillWidth: true
                    Layout.preferredHeight: expanded ? 236 : 35
                    Layout.minimumHeight: expanded ? 180 : 35
                }
            }

            // Crisp 1px vertical separator
            Rectangle {
                Layout.fillHeight: true
                implicitWidth: 1
                color: "#2D3644"
            }

            // Right Inspector Pane
            InspectorPane {
                id: inspectorPane
                Layout.preferredWidth: 270
                Layout.minimumWidth: 250
                Layout.maximumWidth: 290
                Layout.fillHeight: true
                onConnectionsRequested: connectionDialog.open()
            }
        }

        ModeBar {
            id: modeBar
            Layout.fillWidth: true
        }
    }

    ConnectionDialog {
        id: connectionDialog
    }
}
