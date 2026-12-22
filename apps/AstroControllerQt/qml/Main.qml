import QtQuick
import "panels"
import QtQuick.Controls as QQC
import QtQuick.Layouts
import GeoControls 1.0
import GeoControls.AppShell 1.0

ApplicationShell {
    id: root
    visible: true
    width: 1360
    height: 880
    minimumWidth: 1024
    minimumHeight: 720
    color: Theme.windowColor
    title: "AstroController — " + appController.activeDeviceTitle

    function panelUrlForDevice(deviceId) {
        if (deviceId === "xtouch-one") return Qt.resolvedUrl("panels/XTouchOnePanel.qml")
        if (deviceId === "xtouch-compact") return Qt.resolvedUrl("panels/XTouchCompactPanel.qml")
        if (deviceId === "bcr2000") return Qt.resolvedUrl("panels/BCR2000Panel.qml")
        if (deviceId === "command8") return Qt.resolvedUrl("panels/Command8Panel.qml")
        if (deviceId === "mirabox-m18") return Qt.resolvedUrl("panels/MiraboxM18Panel.qml")
        return Qt.resolvedUrl("panels/FaderPortPanel.qml")
    }

    function fallbackNaturalWidth(deviceId) {
        if (deviceId === "xtouch-one") return 500
        if (deviceId === "xtouch-compact") return 820
        if (deviceId === "bcr2000") return 810
        if (deviceId === "command8") return 880
        if (deviceId === "mirabox-m18") return 760
        return 430
    }

    function fallbackNaturalHeight(deviceId) {
        if (deviceId === "xtouch-one") return 640
        if (deviceId === "xtouch-compact") return 610
        if (deviceId === "bcr2000") return 600
        if (deviceId === "command8") return 700
        if (deviceId === "mirabox-m18") return 644
        return 640
    }

    FaderDraft {
        id: faderDraft
        controller: appController
    }

    property string _loadedDeviceId: ""

    function loadActivePanel() {
        if (_loadedDeviceId === appController.activeDeviceId && panelLoader.item)
            return
        _loadedDeviceId = appController.activeDeviceId
        const properties = { controller: appController }
        if (appController.activeDeviceId !== "bcr2000")
            properties.draft = faderDraft
        panelLoader.setSource(panelUrlForDevice(appController.activeDeviceId), properties)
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

        // 1. Unified Top Mode, Device Switcher & Hardware Actions Bar
        HeaderBar {
            id: headerBar
            Layout.fillWidth: true
            onConnectionsRequested: connectionDialog.openDialog()
        }

        // 2. Adaptive ConsoleSurfaceArea + ConsoleSidePanel Split
        Item {
            id: workspaceArea
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true

            readonly property real pad: 18
            readonly property real gap: 18
            readonly property real minSideWidth: 460
            readonly property real minSideHeight: 290

            readonly property real natW: (panelLoader.item && panelLoader.item.naturalWidth !== undefined && Number(panelLoader.item.naturalWidth) > 0)
                ? Number(panelLoader.item.naturalWidth)
                : root.fallbackNaturalWidth(appController.activeDeviceId)
            readonly property real natH: (panelLoader.item && panelLoader.item.naturalHeight !== undefined && Number(panelLoader.item.naturalHeight) > 0)
                ? Number(panelLoader.item.naturalHeight)
                : root.fallbackNaturalHeight(appController.activeDeviceId)

            readonly property real availW: Math.max(240, width - pad * 2)
            readonly property real availH: Math.max(240, height - pad * 2)

            readonly property real beside: Math.min(
                availH / natH,
                Math.max(0.1, (availW - gap - minSideWidth) / natW)
            )
            readonly property real below: Math.min(
                availW / natW,
                Math.max(0.1, (availH - gap - minSideHeight) / natH)
            )
            readonly property bool stacked: (natW / natH >= 1.5)
                || (Math.min(below, 1.35) > Math.min(beside, 1.35) * 1.1)
            readonly property real panelScale: Math.max(0.55, Math.min(stacked ? below : beside, 1.35))

            readonly property real panelBoxW: stacked
                ? Math.min(availW, Math.round(natW * panelScale))
                : Math.min(Math.max(220, availW - gap - minSideWidth), Math.round(natW * panelScale))
            readonly property real panelBoxH: stacked
                ? Math.min(Math.max(200, availH - gap - minSideHeight), Math.round(natH * panelScale))
                : availH

            // Hardware Surface Host (panels scale cleanly inside this exact allocated box)
            Item {
                id: panelHost
                x: workspaceArea.stacked
                    ? Math.round((workspaceArea.width - width) / 2)
                    : workspaceArea.pad
                y: workspaceArea.pad
                width: workspaceArea.panelBoxW
                height: workspaceArea.panelBoxH

                Loader {
                    id: panelLoader
                    anchors.fill: parent
                    asynchronous: false
                }
            }

            // Adaptive Side Panel: Vertical split beside tall consoles, Horizontal split below wide consoles
            CustomSplitView {
                id: sideSplit
                orientation: workspaceArea.stacked ? Qt.Horizontal : Qt.Vertical
                x: workspaceArea.stacked
                    ? workspaceArea.pad
                    : (panelHost.x + panelHost.width + workspaceArea.gap)
                y: workspaceArea.stacked
                    ? (panelHost.y + panelHost.height + workspaceArea.gap)
                    : workspaceArea.pad
                width: workspaceArea.stacked
                    ? workspaceArea.availW
                    : Math.max(240, workspaceArea.width - workspaceArea.pad - x)
                height: workspaceArea.stacked
                    ? Math.max(200, workspaceArea.height - workspaceArea.pad - y)
                    : workspaceArea.availH

                InspectorPane {
                    id: inspectorPane
                    draft: faderDraft
                    QQC.SplitView.preferredWidth: workspaceArea.stacked ? 440 : -1
                    QQC.SplitView.minimumWidth: workspaceArea.stacked ? 360 : 200
                    QQC.SplitView.preferredHeight: workspaceArea.stacked
                        ? -1
                        : Math.max(296, Math.round(workspaceArea.availH * 0.42))
                    QQC.SplitView.minimumHeight: workspaceArea.stacked ? 200 : 240
                }

                WorkspaceTabs {
                    id: workspaceTabs
                    QQC.SplitView.fillWidth: true
                    QQC.SplitView.fillHeight: true
                    QQC.SplitView.minimumWidth: workspaceArea.stacked ? 440 : 200
                    QQC.SplitView.minimumHeight: workspaceArea.stacked ? 200 : 240
                }
            }
        }
    }

    ConnectionDialog {
        id: connectionDialog
        objectName: "connectionDialog"
        parentItem: root.contentItem
    }
}
