import QtQuick
import QtQuick.Layouts
import GeoControls 1.0

// Live selected-control inspector restoring the clarity and ergonomics of InspectorView.swift.
Rectangle {
    id: root

    color: Theme.baseColor
    radius: 10
    border.color: Theme.dividerColor
    border.width: 1
    clip: true

    readonly property var info: appController.selectedControlInfo || ({})
    readonly property string controlId: info.id !== undefined ? String(info.id) : ""
    readonly property string badgeText: info.badge !== undefined ? String(info.badge) : "CTRL"
    readonly property string controlTitle: info.title !== undefined ? String(info.title) : "未选择控件"
    readonly property string protocolTag: info.protocolTag !== undefined ? String(info.protocolTag) : ""
    readonly property string kind: info.kind !== undefined ? String(info.kind) : "fader"
    readonly property int faderIndex: info.faderIndex !== undefined ? Number(info.faderIndex) : -1
    readonly property int encoderIndex: info.encoderIndex !== undefined ? Number(info.encoderIndex) : -1
    readonly property real value01: info.value01 !== undefined ? Number(info.value01) : 0.0
    readonly property int rawObserved: info.rawObserved !== undefined ? Number(info.rawObserved) : 0
    readonly property int rawMax: info.rawMax !== undefined && Number(info.rawMax) > 0 ? Number(info.rawMax) : 127
    readonly property real target01: info.target01 !== undefined ? Number(info.target01) : value01
    readonly property bool touched: Boolean(info.touched)
    readonly property bool touchKnown: info.touchKnown !== undefined ? Boolean(info.touchKnown) : true
    readonly property bool pressed: Boolean(info.pressed)
    readonly property bool ledOn: Boolean(info.ledOn)
    readonly property bool hasLed: info.hasLed !== undefined ? Boolean(info.hasLed) : true
    readonly property bool hasRgb: Boolean(info.hasRgb)
    readonly property string rgbHex: info.rgbHex !== undefined ? String(info.rgbHex) : ""
    readonly property string txAddress: info.txAddress !== undefined ? String(info.txAddress) : "--"
    readonly property string rxAddress: info.rxAddress !== undefined ? String(info.rxAddress) : "--"

    readonly property bool canSendOutput: appController.mode === "mock" || !appController.listenOnly
    readonly property bool canRecallMotor: canSendOutput && appController.motorRecallEnabled && !touched

    // Draft target position for fader recall slider (0..1)
    property real recallDraft: 0.5
    property string _lastTrackedControlKey: ""

    function syncRecallDraftIfControlChanged() {
        var key = appController.activeDeviceId + "::" + controlId
        if (key !== _lastTrackedControlKey) {
            _lastTrackedControlKey = key
            recallDraft = Math.max(0.0, Math.min(1.0, target01))
        }
    }

    Component.onCompleted: syncRecallDraftIfControlChanged()

    Connections {
        target: appController
        function onSelectedControlChanged() {
            root.syncRecallDraftIfControlChanged()
        }
        function onActiveDeviceChanged() {
            root._lastTrackedControlKey = ""
            root.syncRecallDraftIfControlChanged()
        }
    }

    CustomScrollView {
        id: inspectorScroll
        anchors.fill: parent
        anchors.margins: 1
        contentWidth: availableWidth

        ColumnLayout {
            width: inspectorScroll.availableWidth
            spacing: 12

            // Outer padding container
            ColumnLayout {
                Layout.fillWidth: true
                Layout.margins: 14
                spacing: 10

                // 1. Header Row: [Badge] [17px Bold Title] [Right 12px Mono Protocol Tag]
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Rectangle {
                        Layout.alignment: Qt.AlignVCenter
                        implicitHeight: 26
                        implicitWidth: Math.max(32, badgeLabel.implicitWidth + 14)
                        radius: 6
                        color: Qt.rgba(63 / 255, 213 / 255, 184 / 255, 0.16)
                        border.color: Qt.rgba(63 / 255, 213 / 255, 184 / 255, 0.55)
                        border.width: 1

                        Text {
                            id: badgeLabel
                            anchors.centerIn: parent
                            text: root.badgeText
                            color: "#3FD5B8"
                            font.family: Theme.monoFont.family
                            font.pixelSize: 12
                            font.weight: Font.Bold
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignVCenter
                        text: root.controlTitle
                        color: Theme.textColor
                        font.pixelSize: 17
                        font.weight: Font.Bold
                        elide: Text.ElideRight
                    }

                    Text {
                        Layout.alignment: Qt.AlignVCenter
                        text: root.protocolTag
                        color: Theme.placeholderTextColor
                        font.family: Theme.monoFont.family
                        font.pixelSize: 12
                    }
                }

                // 2. Interactive Control Section (Fader / Encoder / Button / Jog)
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: controlCardCol.implicitHeight + 20
                    radius: 8
                    color: "#191715"
                    border.color: "#2C2A28"
                    border.width: 1

                    ColumnLayout {
                        id: controlCardCol
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.margins: 10
                        spacing: 8

                        // === FADER SECTION ===
                        ColumnLayout {
                            visible: root.kind === "fader"
                            Layout.fillWidth: true
                            spacing: 8

                            // Readout Row: 目标 | 观察 | 触摸
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 22

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: "目标 (" + Math.round(root.recallDraft * 100) + "%)"
                                        color: Theme.placeholderTextColor
                                        font.pixelSize: 12
                                    }
                                    Text {
                                        text: String(Math.round(root.recallDraft * root.rawMax))
                                        color: "#3FD5B8"
                                        font.family: Theme.monoFont.family
                                        font.pixelSize: 24
                                        font.weight: Font.Bold
                                    }
                                }

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: "观察 (" + Math.round(root.value01 * 100) + "%)"
                                        color: Theme.placeholderTextColor
                                        font.pixelSize: 12
                                    }
                                    Text {
                                        text: String(root.rawObserved)
                                        color: "#3FD5B8"
                                        font.family: Theme.monoFont.family
                                        font.pixelSize: 24
                                        font.weight: Font.Bold
                                    }
                                }

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: "触摸"
                                        color: Theme.placeholderTextColor
                                        font.pixelSize: 12
                                    }
                                    Text {
                                        text: !root.touchKnown
                                            ? "未知"
                                            : (root.touched ? "已触摸" : "未触摸")
                                        color: !root.touchKnown
                                            ? Theme.placeholderTextColor
                                            : (root.touched ? Theme.warningColor : Theme.successColor)
                                        font.pixelSize: 18
                                        font.weight: Font.Medium
                                    }
                                }

                                Item { Layout.fillWidth: true }
                            }

                            // Target Recall Slider + Send Button
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10

                                Text {
                                    Layout.alignment: Qt.AlignVCenter
                                    text: "召回目标"
                                    color: Theme.placeholderTextColor
                                    font.pixelSize: 13
                                }

                                CustomSlider {
                                    id: faderRecallSlider
                                    Layout.fillWidth: true
                                    Layout.minimumWidth: 100
                                    showTitle: false
                                    showValueLabel: false
                                    showStepButton: false
                                    from: 0.0
                                    to: 1.0
                                    stepSize: 0.005
                                    value: root.recallDraft
                                    onValueEdited: function (val) {
                                        root.recallDraft = val
                                    }
                                    onValueCommitted: function (val) {
                                        root.recallDraft = val
                                    }
                                }

                                CustomButton {
                                    Layout.alignment: Qt.AlignVCenter
                                    text: "发送位置"
                                    defaultHeight: 32
                                    defaultRadius: 6
                                    leftPadding: 14
                                    rightPadding: 14
                                    font.pixelSize: 13
                                    font.weight: Font.DemiBold
                                    enabled: root.canRecallMotor
                                    buttonColor: enabled ? "#1E463F" : Theme.buttonDisabledColor
                                    hoveredColor: "#265950"
                                    pressedColor: "#2F2D2B"
                                    buttonTextColor: enabled ? "#A7F3D0" : Theme.disabledTextColor
                                    tooltipText: root.touched
                                        ? "触摸中：松手后再发送电机召回"
                                        : (!appController.motorRecallEnabled
                                           ? "请先在顶部工具栏开启「电机召回」"
                                           : "向本地电动推子发送目标位置")
                                    onClicked: appController.recallMotor(
                                        root.faderIndex >= 0 ? root.faderIndex : 0,
                                        root.recallDraft
                                    )
                                }
                            }

                            // Quick Recall Presets (0% / 50% / 100%) + safety status hint
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8

                                Text {
                                    Layout.alignment: Qt.AlignVCenter
                                    text: "快捷目标"
                                    color: Theme.placeholderTextColor
                                    font.pixelSize: 12
                                }

                                Repeater {
                                    model: [
                                        { label: "0%", val: 0.0 },
                                        { label: "50%", val: 0.5 },
                                        { label: "100%", val: 1.0 }
                                    ]

                                    delegate: CustomButton {
                                        required property var modelData
                                        text: modelData.label
                                        defaultHeight: 28
                                        defaultRadius: 5
                                        leftPadding: 12
                                        rightPadding: 12
                                        font.pixelSize: 12
                                        onClicked: {
                                            root.recallDraft = modelData.val
                                            if (root.canRecallMotor) {
                                                appController.recallMotor(
                                                    root.faderIndex >= 0 ? root.faderIndex : 0,
                                                    modelData.val
                                                )
                                            }
                                        }
                                    }
                                }

                                Item { Layout.fillWidth: true }

                                Text {
                                    visible: !root.canRecallMotor
                                    text: root.touched
                                        ? "松手后可发送"
                                        : (appController.mode === "hardware" && appController.listenOnly
                                           ? "只监听已锁定"
                                           : "顶部开启电机召回后可发送")
                                    color: Theme.warningColor
                                    font.pixelSize: 12
                                }
                            }
                        }

                        // === ENCODER SECTION ===
                        ColumnLayout {
                            visible: root.kind === "encoder"
                            Layout.fillWidth: true
                            spacing: 12

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 24

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: "当前值"
                                        color: Theme.placeholderTextColor
                                        font.pixelSize: 12
                                    }
                                    Text {
                                        text: root.rawObserved + " / " + root.rawMax
                                        color: "#3FD5B8"
                                        font.family: Theme.monoFont.family
                                        font.pixelSize: 24
                                        font.weight: Font.Bold
                                    }
                                }

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: "百分比"
                                        color: Theme.placeholderTextColor
                                        font.pixelSize: 12
                                    }
                                    Text {
                                        text: Math.round(root.value01 * 100) + "%"
                                        color: "#3FD5B8"
                                        font.family: Theme.monoFont.family
                                        font.pixelSize: 24
                                        font.weight: Font.Bold
                                    }
                                }

                                Item { Layout.fillWidth: true }
                            }

                            CustomSlider {
                                id: encoderSlider
                                Layout.fillWidth: true
                                showTitle: false
                                showValueLabel: false
                                showStepButton: false
                                enabled: appController.mode === "mock"
                                from: 0.0
                                to: 1.0
                                stepSize: 0.01
                                value: root.value01
                                onValueEdited: function (val) {
                                    appController.setParameterValue(root.controlId, val)
                                }
                                onValueCommitted: function (val) {
                                    appController.setParameterValue(root.controlId, val)
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8

                                CustomButton {
                                    Layout.fillWidth: true
                                    text: "-10%"
                                    defaultHeight: 30
                                    defaultRadius: 6
                                    font.pixelSize: 13
                                    enabled: appController.mode === "mock"
                                    onClicked: appController.nudgeEncoder(
                                        root.encoderIndex >= 0 ? root.encoderIndex : 0,
                                        -0.1
                                    )
                                }

                                CustomButton {
                                    Layout.fillWidth: true
                                    text: "归零"
                                    defaultHeight: 30
                                    defaultRadius: 6
                                    font.pixelSize: 13
                                    enabled: appController.mode === "mock"
                                    onClicked: appController.zeroEncoder(
                                        root.encoderIndex >= 0 ? root.encoderIndex : 0
                                    )
                                }

                                CustomButton {
                                    Layout.fillWidth: true
                                    text: "+10%"
                                    defaultHeight: 30
                                    defaultRadius: 6
                                    font.pixelSize: 13
                                    enabled: appController.mode === "mock"
                                    onClicked: appController.nudgeEncoder(
                                        root.encoderIndex >= 0 ? root.encoderIndex : 0,
                                        0.1
                                    )
                                }
                            }
                        }

                        // === BUTTON SECTION ===
                        ColumnLayout {
                            visible: root.kind === "button"
                            Layout.fillWidth: true
                            spacing: 12

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 28

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: "按键状态"
                                        color: Theme.placeholderTextColor
                                        font.pixelSize: 12
                                    }
                                    Text {
                                        text: root.pressed ? "按下" : "松开"
                                        color: root.pressed ? "#3FD5B8" : Theme.textColor
                                        font.pixelSize: 20
                                        font.weight: Font.Bold
                                    }
                                }

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: "LED 状态"
                                        color: Theme.placeholderTextColor
                                        font.pixelSize: 12
                                    }
                                    Text {
                                        text: root.hasLed ? (root.ledOn ? "亮" : "灭") : "无背光"
                                        color: root.ledOn ? Theme.successColor : Theme.placeholderTextColor
                                        font.pixelSize: 20
                                        font.weight: Font.Bold
                                    }
                                }

                                Item { Layout.fillWidth: true }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10

                                CustomButton {
                                    Layout.fillWidth: true
                                    text: root.ledOn ? "熄灭按键灯" : "切换按键灯"
                                    defaultHeight: 32
                                    defaultRadius: 6
                                    font.pixelSize: 13
                                    enabled: root.hasLed && root.canSendOutput
                                    buttonColor: enabled && root.ledOn ? "#1E463F" : Theme.buttonColor
                                    onClicked: appController.toggleButtonLed(root.controlId)
                                }

                                CustomButton {
                                    Layout.fillWidth: true
                                    text: "模拟按下"
                                    defaultHeight: 32
                                    defaultRadius: 6
                                    font.pixelSize: 13
                                    enabled: appController.mode === "mock"
                                    tooltipText: enabled ? "在模拟模式下触发按键按下/松开" : "实体硬件模式下不可注入模拟输入"
                                    onPressed: appController.pressButton(root.controlId, true)
                                    onReleased: appController.pressButton(root.controlId, false)
                                }
                            }

                            // Native RGB color presets for FaderPort v2 RGB buttons (channels 0x91–0x93)
                            RowLayout {
                                visible: root.hasRgb
                                Layout.fillWidth: true
                                spacing: 6

                                Text {
                                    Layout.alignment: Qt.AlignVCenter
                                    text: "RGB 颜色"
                                    color: Theme.placeholderTextColor
                                    font.pixelSize: 12
                                }

                                Repeater {
                                    model: [
                                        { label: "红", hex: "#EF4444", r: 127, g: 0, b: 0 },
                                        { label: "绿", hex: "#22C55E", r: 0, g: 127, b: 0 },
                                        { label: "蓝", hex: "#38BDF8", r: 0, g: 72, b: 127 },
                                        { label: "琥珀", hex: "#F59E0B", r: 127, g: 80, b: 0 },
                                        { label: "青", hex: "#06B6D4", r: 0, g: 127, b: 127 },
                                        { label: "紫", hex: "#A855F7", r: 127, g: 0, b: 127 },
                                        { label: "白", hex: "#F8FAFC", r: 127, g: 127, b: 127 }
                                    ]

                                    delegate: CustomButton {
                                        required property var modelData
                                        Layout.fillWidth: true
                                        text: modelData.label
                                        defaultHeight: 26
                                        defaultRadius: 5
                                        leftPadding: 4
                                        rightPadding: 4
                                        font.pixelSize: 11
                                        enabled: root.canSendOutput
                                        buttonColor: enabled ? Qt.rgba(modelData.r / 127.0, modelData.g / 127.0, modelData.b / 127.0, 0.25) : Theme.buttonDisabledColor
                                        onClicked: appController.setFaderPortButtonRgb(
                                            root.controlId, modelData.r, modelData.g, modelData.b
                                        )
                                    }
                                }
                            }
                        }

                        // === JOG SECTION ===
                        ColumnLayout {
                            visible: root.kind === "jog"
                            Layout.fillWidth: true
                            spacing: 12

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 24

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: "滚轮角度"
                                        color: Theme.placeholderTextColor
                                        font.pixelSize: 12
                                    }
                                    Text {
                                        text: root.rawObserved + "°"
                                        color: "#3FD5B8"
                                        font.family: Theme.monoFont.family
                                        font.pixelSize: 24
                                        font.weight: Font.Bold
                                    }
                                }

                                Item { Layout.fillWidth: true }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10

                                CustomButton {
                                    Layout.fillWidth: true
                                    text: "逆时针 -1 格"
                                    defaultHeight: 32
                                    defaultRadius: 6
                                    font.pixelSize: 13
                                    enabled: appController.mode === "mock"
                                    onClicked: appController.nudgeJog(-1.0)
                                }

                                CustomButton {
                                    Layout.fillWidth: true
                                    text: "顺时针 +1 格"
                                    defaultHeight: 32
                                    defaultRadius: 6
                                    font.pixelSize: 13
                                    enabled: appController.mode === "mock"
                                    onClicked: appController.nudgeJog(1.0)
                                }
                            }
                        }
                    }
                }

                // 3. MIDI Address Card (recessed #191715)
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: addrCol.implicitHeight + 18
                    radius: 8
                    color: "#191715"
                    border.color: "#2C2A28"
                    border.width: 1

                    ColumnLayout {
                        id: addrCol
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.margins: 9
                        spacing: 5

                        Text {
                            text: "MIDI 地址"
                            color: Theme.placeholderTextColor
                            font.pixelSize: 12
                            font.weight: Font.DemiBold
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10

                            Text {
                                Layout.preferredWidth: 74
                                Layout.alignment: Qt.AlignTop
                                text: "输入 (TX)"
                                color: Theme.placeholderTextColor
                                font.pixelSize: 13
                            }

                            Text {
                                Layout.fillWidth: true
                                text: root.txAddress
                                color: Theme.textColor
                                font.family: Theme.monoFont.family
                                font.pixelSize: 13
                                wrapMode: Text.WordWrap
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10

                            Text {
                                Layout.preferredWidth: 74
                                Layout.alignment: Qt.AlignTop
                                text: "反馈 (RX)"
                                color: Theme.placeholderTextColor
                                font.pixelSize: 13
                            }

                            Text {
                                Layout.fillWidth: true
                                text: root.rxAddress
                                color: Theme.textColor
                                font.family: Theme.monoFont.family
                                font.pixelSize: 13
                                wrapMode: Text.WordWrap
                            }
                        }
                    }
                }
            }
        }
    }
}
