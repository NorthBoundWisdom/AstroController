import QtQuick
import QtQuick.Controls as QQC
import GeoControls 1.0

Rectangle {
    id: rail
    implicitWidth: 112
    color: Theme.railSurfaceColor
    readonly property bool mock: appController.mode === "mock"

    Rectangle {
        anchors.right: parent.right
        height: parent.height
        width: 1
        color: Theme.dividerColor
    }

    Flickable {
        id: scroll
        anchors.fill: parent
        clip: true
        contentHeight: tabs.height + 16
        boundsBehavior: Flickable.StopAtBounds
        QQC.ScrollBar.vertical: QQC.ScrollBar {}

        Column {
            id: tabs
            x: 7
            y: 8
            width: scroll.width - 14
            spacing: 6

            Repeater {
                model: appController.availableDevices

                delegate: Item {
                    id: tab
                    required property var modelData
                    readonly property string deviceId: modelData.id
                    readonly property bool selected: deviceId === appController.activeDeviceId
                    readonly property var stateInfo: appController.mockPowerStates[deviceId] || ({})
                    readonly property bool powered: !!stateInfo.powered
                    width: tabs.width
                    height: 92

                    QQC.AbstractButton {
                        id: choose
                        objectName: "deviceTab-" + tab.deviceId
                        anchors.fill: parent
                        hoverEnabled: true
                        Accessible.role: Accessible.PageTab
                        Accessible.name: tab.modelData.name
                        Accessible.selected: tab.selected
                        onClicked: appController.selectDevice(tab.deviceId)
                        background: Rectangle {
                            radius: 8
                            color: tab.selected ? "#153832"
                                : (choose.hovered ? Theme.buttonHoveredColor : "transparent")
                            border.color: choose.visualFocus ? Theme.textColor
                                : (tab.selected ? "#276359" : "transparent")

                            Rectangle {
                                visible: tab.selected
                                anchors.verticalCenter: parent.verticalCenter
                                width: 3
                                height: 38
                                radius: 1.5
                                color: Theme.highlightColor
                            }
                        }

                        // Miniature surface silhouettes distinguish faders, knobs and pads.
                        Canvas {
                            id: icon
                            x: rail.mock ? 13 : (parent.width - width) / 2
                            y: 14
                            width: 38
                            height: 28
                            readonly property color ink: tab.selected ? Theme.highlightColor : Theme.placeholderTextColor
                            onInkChanged: requestPaint()
                            onPaint: {
                                const ctx = getContext("2d")
                                ctx.clearRect(0, 0, width, height)
                                ctx.strokeStyle = ink
                                ctx.fillStyle = ink
                                ctx.lineWidth = 1.5
                                const pads = tab.deviceId === "mirabox-m18"
                                const knobs = tab.deviceId === "bcr2000"
                                const single = tab.deviceId === "faderport" || tab.deviceId === "xtouch-one"
                                if (pads || knobs) {
                                    for (let i = 0; i < 15; ++i) {
                                        const x = 5 + i % 5 * 7
                                        const y = 6 + Math.floor(i / 5) * 8
                                        if (pads) ctx.strokeRect(x - 2, y - 2, 4, 4)
                                        else {
                                            ctx.beginPath()
                                            ctx.arc(x, y, 2, 0, Math.PI * 2)
                                            ctx.stroke()
                                        }
                                    }
                                } else {
                                    const offset = tab.deviceId === "command8" ? 4 : 0
                                    for (let j = 0; j < (single ? 1 : 5); ++j) {
                                        const x = 5 + j * 7
                                        ctx.fillRect(x, 2 + offset, 1, 24 - offset)
                                        ctx.fillRect(x - 2, 7 + (j * 7 + offset) % 13, 5, 4)
                                    }
                                    if (offset) ctx.fillRect(3, 1, 33, 2)
                                    if (single) {
                                        ctx.fillRect(13, 2, 21, tab.deviceId === "xtouch-one" ? 6 : 2)
                                        for (let k = 0; k < 6; ++k)
                                            ctx.fillRect(13 + k % 3 * 8, 13 + Math.floor(k / 3) * 8, 5, 4)
                                    }
                                }
                            }
                        }

                        Text {
                            x: 4
                            y: 47
                            width: parent.width - 8
                            height: 36
                            text: tab.modelData.name.replace("X-Touch Compact", "X-Touch\nCompact")
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            color: tab.selected ? Theme.textColor : "#C7C3BB"
                            font.pixelSize: 12
                            font.weight: tab.selected ? Font.DemiBold : Font.Medium
                            fontSizeMode: Text.Fit
                            minimumPixelSize: 10
                        }
                    }

                    QQC.AbstractButton {
                        id: power
                        objectName: "power-" + tab.deviceId
                        visible: rail.mock
                        width: 34
                        height: 34
                        anchors.right: parent.right
                        anchors.rightMargin: 6
                        y: 11
                        hoverEnabled: true
                        readonly property color ink: !tab.powered ? Theme.placeholderTextColor
                            : (tab.stateInfo.error ? "#FBBF24" : Theme.highlightColor)
                        Accessible.name: tab.modelData.name + (tab.powered ? " 关机" : " 开机")
                        onClicked: appController.setMockPower(tab.deviceId, !tab.powered)
                        background: Rectangle {
                            radius: width / 2
                            color: power.hovered ? Theme.buttonHoveredColor : "#161514"
                            border.color: power.visualFocus ? Theme.textColor : Theme.midColor
                        }
                        contentItem: Canvas {
                            property color ink: power.ink
                            onInkChanged: requestPaint()
                            onPaint: {
                                const ctx = getContext("2d")
                                ctx.clearRect(0, 0, width, height)
                                ctx.strokeStyle = ink
                                ctx.lineWidth = 2
                                ctx.lineCap = "round"
                                ctx.beginPath()
                                ctx.arc(17, 18, 7.5, -0.94, Math.PI + 0.94)
                                ctx.moveTo(17, 8)
                                ctx.lineTo(17, 16)
                                ctx.stroke()
                            }
                        }
                        CustomToolTip {
                            visible: power.hovered
                            delay: ToolTipConfig.shortDelay
                            text: power.Accessible.name + (tab.stateInfo.error ? "\n" + tab.stateInfo.error : "")
                        }
                    }
                }
            }
        }
    }
}
