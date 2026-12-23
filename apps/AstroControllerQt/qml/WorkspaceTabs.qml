import QtQuick
import QtQuick.Layouts
import GeoControls 1.0

// Spacious 7-tab workspace panel built with GeoControls:
// 数值 | 按键灯 | MIDI 监视 | 参数 | 组织 | Agent | 录制
Rectangle {
    id: root

    color: Theme.baseColor
    radius: 10
    border.color: Theme.dividerColor
    border.width: 1
    clip: true

    readonly property var tabKeys: ["values", "lights", "midi", "parameters", "organize", "agents", "capture"]
    readonly property var tabLabels: ["数值", "按键灯", "MIDI 监视", "参数", "组织", "Agent", "录制"]
    readonly property int tabIndex: Math.max(0, tabKeys.indexOf(appController.activeTab))
    readonly property bool canSendOutput: appController.canSendOutput

    // Reactive continuous control rows for the "数值" (Values) tab (only evaluated when visible)
    readonly property var valueRows: {
        if (root.tabIndex !== 0) {
            return []
        }
        var dev = appController.activeDeviceId
        var rows = []
        if (dev === "faderport") {
            var fp = appController.faderPortState || ({})
            var fpPos = Number(fp.faderPosition || 0)
            var fpEnc = Number(fp.encoderValue || 0)
            rows.push({
                id: "fader.0", badge: "F", name: "电动推子 (14-bit)", kind: "fader", index: 0,
                value01: fpPos, display: String(Math.round(fpPos * 16383)) + "  (" + Math.round(fpPos * 100) + "%)"
            })
            rows.push({
                id: "encoder.0", badge: "ENC", name: "声像 / 参数旋钮", kind: "encoder", index: 0,
                value01: fpEnc, display: String(Math.round(fpEnc * 127)) + "  (" + Math.round(fpEnc * 100) + "%)"
            })
        } else if (dev === "xtouch-one") {
            var xto = appController.xTouchOneState || ({})
            var xtoPos = Number(xto.faderPosition || 0)
            var xtoRing = Number(xto.encoderRing || 0)
            var xtoJog = Number(xto.jogAngle || 0)
            rows.push({
                id: "fader.0", badge: "F", name: "电动推子 (14-bit)", kind: "fader", index: 0,
                value01: xtoPos, display: String(Math.round(xtoPos * 16383)) + "  (" + Math.round(xtoPos * 100) + "%)"
            })
            rows.push({
                id: "encoder.0", badge: "ENC", name: "V-Pot 通道旋钮", kind: "encoder", index: 0,
                value01: xtoRing / 11.0, display: String(xtoRing) + " / 11"
            })
            rows.push({
                id: "jog.0", badge: "JOG", name: "Jog / 穿梭滚轮", kind: "jog", index: 0,
                value01: (xtoJog % 360) / 360.0, display: String(Math.round(xtoJog)) + "°"
            })
        } else if (dev === "xtouch-compact") {
            var xtc = appController.xTouchCompactState || ({})
            var faders = xtc.faders || []
            for (var fi = 0; fi < faders.length; ++fi) {
                var f = faders[fi]
                var fpVal = Number(f.position || 0)
                rows.push({
                    id: "fader." + fi, badge: "F" + (fi + 1),
                    name: fi < 8 ? ("推子 " + (fi + 1) + " (CH " + (fi + 1) + ")") : "主推子 (MAIN)",
                    kind: "fader", index: fi,
                    value01: fpVal, display: String(Math.round(fpVal * 127)) + "  (" + Math.round(fpVal * 100) + "%)"
                })
            }
            var encs = xtc.encoders || []
            for (var ei = 0; ei < encs.length; ++ei) {
                var e = encs[ei]
                var ev = Number(e.value || 0)
                rows.push({
                    id: "encoder." + ei, badge: "E" + (ei + 1),
                    name: "旋钮 ENC " + (ei + 1),
                    kind: "encoder", index: ei,
                    value01: ev, display: String(Math.round(ev * 127)) + "  (" + Math.round(ev * 100) + "%)"
                })
            }
        } else if (dev === "command8") {
            var c8 = appController.command8State || ({})
            var strips = c8.strips || []
            for (var si = 0; si < strips.length; ++si) {
                var st = strips[si]
                var fv = Number(st.faderPosition || 0)
                rows.push({
                    id: "fader." + si, badge: "F" + (si + 1),
                    name: "推子 CH " + (si + 1) + " (10-bit)",
                    kind: "fader", index: si,
                    value01: fv, display: String(Math.round(fv * 1023)) + "  (" + Math.round(fv * 100) + "%)"
                })
            }
            for (var ci = 0; ci < strips.length; ++ci) {
                var st2 = strips[ci]
                var ev2 = Number(st2.encoderValue || 0.5)
                rows.push({
                    id: "encoder." + ci, badge: "E" + (ci + 1),
                    name: "通道旋钮 CH " + (ci + 1),
                    kind: "encoder", index: ci,
                    value01: ev2, display: String(Math.round(ev2 * 127)) + "  (" + Math.round(ev2 * 100) + "%)"
                })
            }
        } else if (dev === "mirabox-m18") {
            var mb = appController.miraboxState || ({})
            var bv = Number(mb.brightness !== undefined ? mb.brightness : 60) / 100.0
            rows.push({
                id: "display.brightness", badge: "LCD",
                name: "屏幕亮度 (CRT LIG)",
                kind: "brightness", index: 0,
                value01: bv, display: String(Math.round(bv * 100)) + "%"
            })
        } else {
            var bcr = appController.bcr2000State || ({})
            var tops = bcr.topEncoders || []
            for (var ti = 0; ti < tops.length; ++ti) {
                var te = tops[ti]
                var tv = Number(te.value || 0)
                rows.push({
                    id: "topEncoder." + ti, badge: "TOP",
                    name: "顶部旋钮 " + String(te.label || ("E" + (ti + 1))),
                    kind: "encoder", index: ti,
                    value01: tv, display: String(Math.round(tv * 127)) + "  (" + Math.round(tv * 100) + "%)"
                })
            }
            var lowers = bcr.lowerEncoders || []
            for (var li = 0; li < lowers.length; ++li) {
                var le = lowers[li]
                var lv = Number(le.value || 0)
                rows.push({
                    id: "lowerEncoder." + li, badge: "MAT",
                    name: "下排旋钮 " + String(le.label || ("L" + (li + 1))),
                    kind: "encoder", index: 8 + li,
                    value01: lv, display: String(Math.round(lv * 127)) + "  (" + Math.round(lv * 100) + "%)"
                })
            }
        }
        return rows
    }

    // Active device button list for the "按键灯" (Lights) tab (only evaluated when visible)
    readonly property var activeButtons: {
        if (root.tabIndex !== 1) {
            return []
        }
        var dev = appController.activeDeviceId
        if (dev === "faderport") return (appController.faderPortState && appController.faderPortState.buttons) ? appController.faderPortState.buttons : []
        if (dev === "xtouch-one") return (appController.xTouchOneState && appController.xTouchOneState.buttons) ? appController.xTouchOneState.buttons : []
        if (dev === "xtouch-compact") return (appController.xTouchCompactState && appController.xTouchCompactState.buttons) ? appController.xTouchCompactState.buttons : []
        if (dev === "command8") {
            const buttons = appController.command8State.buttons || []
            return buttons.filter(button => button.hasLed)
        }
        if (dev === "mirabox-m18") {
            const keys = (appController.miraboxState && appController.miraboxState.keys) ? appController.miraboxState.keys : []
            return keys.filter(k => k.hasDisplay).map(k => ({
                id: k.id,
                label: k.label + " · " + (k.displayText || k.text || ""),
                pressed: k.pressed,
                ledOn: Boolean(k.toggled),
                rgbHex: k.toggled ? "#10B981" : k.backgroundHex,
                hasRgb: true
            }))
        }
        return (appController.bcr2000State && appController.bcr2000State.buttons) ? appController.bcr2000State.buttons : []
    }

    // Cached tab-scoped snapshots so hidden tabs never trigger C++ QVariantList copies
    readonly property var activeMidiLog: (root.tabIndex === 2 && appController.midiLog) ? appController.midiLog : []
    readonly property var activeParameterList: (root.tabIndex === 3 && appController.parameterList) ? appController.parameterList : []

    function agentStateColor(stateStr) {
        var s = String(stateStr || "").toLowerCase()
        if (s === "running") return "#22C55E"
        if (s === "waitingapproval" || s === "waiting_approval") return "#F59E0B"
        if (s === "failed") return "#EF4444"
        if (s === "completed") return "#3B82F6"
        if (s === "paused") return "#A855F7"
        return "#979692"
    }

    function agentStateLabel(stateStr) {
        var s = String(stateStr || "").toLowerCase()
        if (s === "running") return "Running"
        if (s === "waitingapproval" || s === "waiting_approval") return "Approval"
        if (s === "failed") return "Failed"
        if (s === "completed") return "Done"
        if (s === "paused") return "Paused"
        if (s === "offline") return "Offline"
        return "Idle"
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 12

        // Top Full-Width 7-Tab GeoControls SegmentedControl
        SegmentedControl {
            id: tabSeg
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            implicitHeight: 36
            radius: 7
            color: "#141210"
            border.color: Theme.midColor
            model: root.tabLabels
            currentIndex: root.tabIndex

            onActivated: function (idx) {
                if (idx >= 0 && idx < root.tabKeys.length) {
                    appController.setActiveTab(root.tabKeys[idx])
                }
            }
        }

        Connections {
            target: appController
            function onActiveTabChanged() {
                if (tabSeg.currentIndex !== root.tabIndex) {
                    tabSeg.currentIndex = root.tabIndex
                }
            }
        }

        // Tab Body Stack
        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: root.tabIndex

            // =================================================================
            // Tab 0: 数值 (Values)
            // =================================================================
            ColumnLayout {
                spacing: 10

                CustomScrollView {
                    id: valuesScroll
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    contentWidth: availableWidth

                    ColumnLayout {
                        width: valuesScroll.availableWidth
                        spacing: 8

                        Repeater {
                            model: root.tabIndex === 0 ? root.valueRows.length : 0

                            delegate: Rectangle {
                                id: valRow
                                required property int index
                                readonly property var rowData: (index >= 0 && index < root.valueRows.length && root.valueRows[index])
                                    ? root.valueRows[index]
                                    : ({ id: "", badge: "", name: "", kind: "", index: index, value01: 0, display: "" })
                                readonly property bool isSelected: appController.selectedControlId === rowData.id

                                Layout.fillWidth: true
                                implicitHeight: 46
                                radius: 8
                                color: isSelected ? "#292725" : "#191715"
                                border.color: isSelected ? "#3FD5B8" : "#2C2A28"
                                border.width: 1

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: appController.selectControl(
                                        valRow.rowData.id,
                                        valRow.rowData.name,
                                        valRow.rowData.value01,
                                        ""
                                    )
                                }

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 12
                                    anchors.rightMargin: 10
                                    spacing: valRow.width < 440 ? 6 : 10

                                    // Badge pill
                                    Rectangle {
                                        Layout.alignment: Qt.AlignVCenter
                                        implicitWidth: Math.max(38, rowBadgeTxt.implicitWidth + 12)
                                        implicitHeight: 24
                                        radius: 5
                                        color: "#272523"
                                        border.color: "#42403C"
                                        border.width: 1

                                        Text {
                                            id: rowBadgeTxt
                                            anchors.centerIn: parent
                                            text: valRow.rowData.badge
                                            color: "#3FD5B8"
                                            font.family: Theme.monoFont.family
                                            font.pixelSize: 12
                                            font.weight: Font.Bold
                                        }
                                    }

                                    // Control name
                                    Text {
                                        Layout.fillWidth: true
                                        Layout.preferredWidth: 145
                                        Layout.maximumWidth: 145
                                        Layout.minimumWidth: 76
                                        Layout.alignment: Qt.AlignVCenter
                                        text: valRow.rowData.name
                                        color: Theme.textColor
                                        font.pixelSize: 14
                                        font.weight: Font.Medium
                                        elide: Text.ElideRight
                                    }

                                    // Clean progress bar (interactive slider for global brightness)
                                    Rectangle {
                                        id: valBarTrack
                                        Layout.fillWidth: true
                                        Layout.preferredWidth: 48
                                        Layout.minimumWidth: 30
                                        Layout.alignment: Qt.AlignVCenter
                                        height: valRow.rowData.kind === "brightness" ? 10 : 8
                                        radius: height / 2
                                        color: valRow.isSelected ? Qt.alpha(Theme.textColor, 0.14) : "#2B2927"

                                        Rectangle {
                                            width: parent.width * Math.max(0.0, Math.min(1.0, Number(valRow.rowData.value01 || 0)))
                                            height: parent.height
                                            radius: parent.radius
                                            color: valRow.rowData.kind === "brightness" ? "#06B6D4" : "#3FD5B8"
                                        }

                                        MouseArea {
                                            anchors.fill: parent
                                            anchors.topMargin: -6
                                            anchors.bottomMargin: -6
                                            enabled: valRow.rowData.kind === "brightness" && root.canSendOutput
                                            cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                            onReleased: function(mouse) {
                                                var pct = Math.round(Math.max(0, Math.min(1, mouse.x / Math.max(1, width))) * 100)
                                                appController.setMiraboxBrightness(pct)
                                            }
                                        }
                                    }

                                    // Bold monospace readout
                                    Text {
                                        Layout.preferredWidth: 104
                                        Layout.alignment: Qt.AlignVCenter
                                        horizontalAlignment: Text.AlignRight
                                        text: valRow.rowData.display
                                        color: Theme.textColor
                                        font.family: Theme.monoFont.family
                                        font.pixelSize: 13
                                        font.weight: Font.Bold
                                    }

                                    // Zero / reset button
                                    CustomButton {
                                        objectName: "resetValue-" + valRow.rowData.id
                                        Layout.alignment: Qt.AlignVCenter
                                        text: valRow.rowData.kind === "brightness" ? "默认" : "清零"
                                        defaultHeight: 28
                                        defaultRadius: 5
                                        leftPadding: 10
                                        rightPadding: 10
                                        font.pixelSize: 12
                                        enabled: (valRow.rowData.kind === "brightness" && root.canSendOutput)
                                            || (appController.mode === "mock" && (valRow.rowData.kind === "fader" || valRow.rowData.kind === "encoder"))
                                        onClicked: {
                                            if (valRow.rowData.kind === "fader") {
                                                appController.setFader(valRow.rowData.index, 0.0)
                                            } else if (valRow.rowData.kind === "encoder") {
                                                appController.zeroEncoder(valRow.rowData.index)
                                            } else if (valRow.rowData.kind === "brightness") {
                                                appController.setMiraboxBrightness(60)
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                // Bottom Values Summary Card
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: summaryCol.implicitHeight + 20
                    radius: 8
                    color: "#191715"
                    border.color: "#2C2A28"
                    border.width: 1

                    ColumnLayout {
                        id: summaryCol
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.margins: 10
                        spacing: 6

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 12

                            Text {
                                text: "已点亮/闪烁按键灯"
                                color: Theme.placeholderTextColor
                                font.pixelSize: 13
                            }
                            Item { Layout.fillWidth: true }
                            Text {
                                text: appController.litButtonCount + " / " + appController.totalButtonCount
                                color: "#3FD5B8"
                                font.family: Theme.monoFont.family
                                font.pixelSize: 14
                                font.weight: Font.Bold
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 12

                            Text {
                                text: "当前按住控件"
                                color: Theme.placeholderTextColor
                                font.pixelSize: 13
                            }
                            Item { Layout.fillWidth: true }
                            Text {
                                text: appController.heldControlsSummary
                                color: Theme.textColor
                                font.pixelSize: 13
                                font.weight: Font.Medium
                                elide: Text.ElideRight
                            }
                        }
                    }
                }
            }

            // =================================================================
            // Tab 1: 按键灯 (Lights)
            // =================================================================
            ColumnLayout {
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Text {
                        Layout.fillWidth: true
                        text: "按键背光控制 · 已点亮 " + appController.litButtonCount + " / " + appController.totalButtonCount
                        color: Theme.placeholderTextColor
                        font.pixelSize: 13
                    }

                    CustomButton {
                        text: "交替点亮一半"
                        defaultHeight: 30
                        defaultRadius: 6
                        leftPadding: 14
                        rightPadding: 14
                        font.pixelSize: 13
                        enabled: root.canSendOutput
                        onClicked: appController.lightHalfLeds()
                    }

                    CustomButton {
                        objectName: "allLedsOff"
                        text: "全部熄灭"
                        defaultHeight: 30
                        defaultRadius: 6
                        leftPadding: 14
                        rightPadding: 14
                        font.pixelSize: 13
                        enabled: root.canSendOutput
                        onClicked: appController.allLedsOff()
                    }
                }

                CustomScrollView {
                    id: lightsScroll
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    contentWidth: availableWidth

                    GridLayout {
                        width: lightsScroll.availableWidth
                        columns: Math.max(3, Math.floor((lightsScroll.availableWidth + 8) / 136))
                        rowSpacing: 8
                        columnSpacing: 8

                        Repeater {
                            model: root.tabIndex === 1 ? root.activeButtons.length : 0

                            delegate: Rectangle {
                                id: ledCard
                                required property int index
                                readonly property var btnData: (index >= 0 && index < root.activeButtons.length && root.activeButtons[index])
                                    ? root.activeButtons[index]
                                    : ({ id: "", label: "", ledOn: false, rgbHex: "" })
                                readonly property bool isLit: Boolean(btnData.ledOn)
                                readonly property string ledHex: (btnData.rgbHex && String(btnData.rgbHex).length >= 4)
                                    ? String(btnData.rgbHex)
                                    : "#3FD5B8"

                                Layout.fillWidth: true
                                implicitHeight: 42
                                radius: 7
                                color: isLit
                                    ? Qt.rgba(63 / 255, 213 / 255, 184 / 255, 0.14)
                                    : (ledMa.containsMouse ? "#272523" : "#191715")
                                border.color: isLit ? ledHex : "#33312D"
                                border.width: 1

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 10
                                    anchors.rightMargin: 10
                                    spacing: 8

                                    Rectangle {
                                        width: 10
                                        height: 10
                                        radius: 5
                                        color: ledCard.isLit ? ledCard.ledHex : "#42403C"
                                        border.color: ledCard.isLit ? "#FFFFFF" : "transparent"
                                        border.width: ledCard.isLit ? 1 : 0
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        text: String(ledCard.btnData.label || ledCard.btnData.id)
                                        color: ledCard.isLit ? Theme.textColor : "#C1C0BC"
                                        font.pixelSize: 13
                                        font.weight: ledCard.isLit ? Font.Bold : Font.Medium
                                        elide: Text.ElideRight
                                    }
                                }

                                MouseArea {
                                    id: ledMa
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        appController.selectControl(
                                            String(ledCard.btnData.id),
                                            String(ledCard.btnData.label || ledCard.btnData.id),
                                            ledCard.isLit ? 1.0 : 0.0,
                                            ""
                                        )
                                        if (root.canSendOutput) {
                                            appController.toggleButtonLed(String(ledCard.btnData.id))
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // =================================================================
            // Tab 2: MIDI 监视 (MIDI Monitor)
            // =================================================================
            ColumnLayout {
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Text {
                        Layout.fillWidth: true
                        text: "实时 MIDI 监视 · 共 " + root.activeMidiLog.length + " 条记录"
                        color: Theme.placeholderTextColor
                        font.pixelSize: 13
                    }

                    CustomButton {
                        text: "清空日志"
                        defaultHeight: 30
                        defaultRadius: 6
                        leftPadding: 14
                        rightPadding: 14
                        font.pixelSize: 13
                        onClicked: appController.clearMidiLog()
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 8
                    color: "#161412"
                    border.color: "#2C2A28"
                    border.width: 1
                    clip: true

                    CustomScrollView {
                        id: midiScroll
                        anchors.fill: parent
                        anchors.margins: 6

                        ListView {
                            id: midiListView
                            clip: true
                            spacing: 4
                            boundsBehavior: Flickable.StopAtBounds
                            model: root.activeMidiLog.length

                            delegate: Rectangle {
                                id: logRow
                                required property int index
                                readonly property var entry: (index >= 0 && index < root.activeMidiLog.length)
                                    ? root.activeMidiLog[index]
                                    : ({ direction: "", hex: "--", summary: "", time: "" })
                                readonly property bool isIn: String(entry.direction || "").toLowerCase() === "in"

                                width: midiListView.width
                                height: 30
                                radius: 5
                                color: "#1D1B19"

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 8
                                    anchors.rightMargin: 8
                                    spacing: 10

                                    Rectangle {
                                        implicitWidth: 38
                                        implicitHeight: 20
                                        radius: 4
                                        color: logRow.isIn
                                            ? Qt.rgba(63 / 255, 213 / 255, 184 / 255, 0.18)
                                            : Qt.rgba(245 / 255, 158 / 255, 11 / 255, 0.18)

                                        Text {
                                            anchors.centerIn: parent
                                            text: logRow.isIn ? "IN" : "OUT"
                                            color: logRow.isIn ? "#3FD5B8" : "#F59E0B"
                                            font.family: Theme.monoFont.family
                                            font.pixelSize: 11
                                            font.weight: Font.Bold
                                        }
                                    }

                                    Text {
                                        Layout.preferredWidth: 100
                                        text: String(logRow.entry.hex || "--")
                                        color: "#93C5FD"
                                        font.family: Theme.monoFont.family
                                        font.pixelSize: 13
                                        elide: Text.ElideRight
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        text: String(logRow.entry.summary || "")
                                        color: Theme.textColor
                                        font.family: Theme.monoFont.family
                                        font.pixelSize: 13
                                        elide: Text.ElideRight
                                    }

                                    Text {
                                        text: String(logRow.entry.time || "")
                                        color: Theme.placeholderTextColor
                                        font.family: Theme.monoFont.family
                                        font.pixelSize: 12
                                    }
                                }
                            }
                        }
                    }

                    Text {
                        anchors.centerIn: parent
                        visible: root.activeMidiLog.length === 0
                        text: "暂无 MIDI 报文。操作面板推子、旋钮或按键即可查看实时报文。"
                        color: Theme.placeholderTextColor
                        font.pixelSize: 13
                    }
                }
            }

            // =================================================================
            // Tab 3: 参数 (Parameters)
            // =================================================================
            ColumnLayout {
                spacing: 10

                Text {
                    Layout.fillWidth: true
                    text: "控制面参数表 (" + root.activeParameterList.length + " 项) · 拖动滑块可直接驱动模拟控件"
                    color: Theme.placeholderTextColor
                    font.pixelSize: 13
                }

                CustomScrollView {
                    id: paramsScroll
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    ListView {
                        id: paramsListView
                        clip: true
                        spacing: 8
                        boundsBehavior: Flickable.StopAtBounds
                        model: root.activeParameterList.length

                        delegate: Rectangle {
                            id: paramRow
                            required property int index
                            readonly property var paramData: (index >= 0 && index < root.activeParameterList.length)
                                ? root.activeParameterList[index]
                                : ({ id: "", label: "", value: 0, writable: false })

                            width: paramsListView.width
                            height: 46
                            radius: 8
                            color: "#191715"
                            border.color: "#2C2A28"
                            border.width: 1

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 12
                                anchors.rightMargin: 12
                                spacing: 12

                                Text {
                                    Layout.preferredWidth: 160
                                    Layout.alignment: Qt.AlignVCenter
                                    text: String(paramRow.paramData.label || paramRow.paramData.id)
                                    color: Theme.textColor
                                    font.pixelSize: 14
                                    font.weight: Font.Medium
                                    elide: Text.ElideRight
                                }

                                ConsoleSlider {
                                    Layout.fillWidth: true
                                    Layout.minimumWidth: 100
                                    showTitle: false
                                    showValueLabel: false
                                    showStepButton: false
                                    from: 0.0
                                    to: 1.0
                                    stepSize: 0.01
                                    enabled: Boolean(paramRow.paramData.writable)
                                    value: Number(paramRow.paramData.value || 0)
                                    onValueEdited: function (val) {
                                        appController.setParameterValue(String(paramRow.paramData.id), val)
                                    }
                                    onValueCommitted: function (val) {
                                        appController.setParameterValue(String(paramRow.paramData.id), val)
                                    }
                                }

                                Text {
                                    Layout.preferredWidth: 56
                                    Layout.alignment: Qt.AlignVCenter
                                    horizontalAlignment: Text.AlignRight
                                    text: Math.round(Number(paramRow.paramData.value || 0) * 100) + "%"
                                    color: "#3FD5B8"
                                    font.family: Theme.monoFont.family
                                    font.pixelSize: 14
                                    font.weight: Font.Bold
                                }
                            }
                        }
                    }
                }
            }

            // =================================================================
            // Tab 4: 组织 (Organize — Scenes & Bindings)
            // =================================================================
            ColumnLayout {
                spacing: 12

                // Scene creator row
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    CustomTextField {
                        id: sceneNameField
                        Layout.fillWidth: true
                        defaultHeight: 34
                        defaultRadius: 6
                        leftPadding: 10
                        rightPadding: 10
                        alignRightWhenFocused: false
                        showEmptyIndicator: false
                        placeholderText: "输入新场景名称，例如：排练初始态..."
                    }

                    CustomButton {
                        text: "保存场景"
                        defaultHeight: 34
                        defaultRadius: 6
                        leftPadding: 16
                        rightPadding: 16
                        font.pixelSize: 13
                        font.weight: Font.DemiBold
                        buttonColor: "#1E463F"
                        hoveredColor: "#265950"
                        buttonTextColor: "#A7F3D0"
                        onClicked: {
                            appController.saveCurrentScene(sceneNameField.text)
                            sceneNameField.text = ""
                        }
                    }
                }

                CustomScrollView {
                    id: orgScroll
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    contentWidth: availableWidth

                    ColumnLayout {
                        width: orgScroll.availableWidth
                        spacing: 12

                        // Saved Scenes
                        Text {
                            text: "已保存场景 (" + appController.workspaceScenes.length + ")"
                            color: Theme.placeholderTextColor
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                        }

                        Flow {
                            Layout.fillWidth: true
                            spacing: 8

                            Repeater {
                                model: appController.workspaceScenes

                                delegate: Rectangle {
                                    id: sceneCard
                                    required property var modelData

                                    implicitHeight: 38
                                    implicitWidth: sceneRow.implicitWidth + 20
                                    radius: 7
                                    color: "#191715"
                                    border.color: "#373531"
                                    border.width: 1

                                    RowLayout {
                                        id: sceneRow
                                        anchors.centerIn: parent
                                        spacing: 10

                                        Text {
                                            text: String(sceneCard.modelData.name || sceneCard.modelData.id)
                                            color: Theme.textColor
                                            font.pixelSize: 13
                                            font.weight: Font.Medium
                                        }

                                        CustomButton {
                                            text: "召回"
                                            defaultHeight: 26
                                            defaultRadius: 5
                                            leftPadding: 10
                                            rightPadding: 10
                                            font.pixelSize: 12
                                            onClicked: appController.recallScene(String(sceneCard.modelData.id))
                                        }
                                    }
                                }
                            }
                        }

                        Text {
                            visible: appController.workspaceScenes.length === 0
                            text: "尚未保存场景。输入名称后点击「保存场景」以记录当前工作区数值。"
                            color: Theme.placeholderTextColor
                            font.pixelSize: 13
                        }

                        // Bindings List
                        Text {
                            Layout.topMargin: 4
                            text: "控件绑定映射 (" + appController.workspaceBindings.length + ")"
                            color: Theme.placeholderTextColor
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 6

                            Repeater {
                                model: appController.workspaceBindings

                                delegate: Rectangle {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    implicitHeight: 38
                                    radius: 6
                                    color: "#191715"
                                    border.color: "#2C2A28"
                                    border.width: 1

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 12
                                        anchors.rightMargin: 12
                                        spacing: 10

                                        Text {
                                            text: String(modelData.controlId || "")
                                            color: "#3FD5B8"
                                            font.family: Theme.monoFont.family
                                            font.pixelSize: 13
                                            font.weight: Font.Bold
                                        }

                                        Text {
                                            text: "→"
                                            color: Theme.placeholderTextColor
                                            font.pixelSize: 13
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            text: String(modelData.parameterId || modelData.label || "")
                                            color: Theme.textColor
                                            font.pixelSize: 13
                                            elide: Text.ElideRight
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // =================================================================
            // Tab 5: Agent (2x4 Grid of 8 Agent Slots)
            // =================================================================
            ColumnLayout {
                spacing: 10

                Text {
                    Layout.fillWidth: true
                    text: "Agent 语义槽位 (8 路 · D4/D5 七态确定性状态机)"
                    color: Theme.placeholderTextColor
                    font.pixelSize: 13
                }

                CustomScrollView {
                    id: agentScroll
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    contentWidth: availableWidth

                    GridLayout {
                        width: agentScroll.availableWidth
                        columns: agentScroll.availableWidth >= 560 ? 4 : 2
                        rowSpacing: 10
                        columnSpacing: 10

                        Repeater {
                            model: appController.agentSlots

                            delegate: Rectangle {
                                id: slotCard
                                required property var modelData
                                readonly property color stateCol: root.agentStateColor(modelData.state)

                                Layout.fillWidth: true
                                implicitHeight: slotCol.implicitHeight + 20
                                radius: 8
                                color: "#191715"
                                border.color: Qt.rgba(stateCol.r, stateCol.g, stateCol.b, 0.55)
                                border.width: 1

                                ColumnLayout {
                                    id: slotCol
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.top: parent.top
                                    anchors.margins: 10
                                    spacing: 8

                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: 6

                                        Text {
                                            text: "Slot " + (Number(slotCard.modelData.index) + 1)
                                            color: Theme.textColor
                                            font.pixelSize: 14
                                            font.weight: Font.Bold
                                        }

                                        Item { Layout.fillWidth: true }

                                        Rectangle {
                                            implicitHeight: 22
                                            implicitWidth: stateLbl.implicitWidth + 14
                                            radius: 5
                                            color: Qt.rgba(slotCard.stateCol.r, slotCard.stateCol.g, slotCard.stateCol.b, 0.18)

                                            Text {
                                                id: stateLbl
                                                anchors.centerIn: parent
                                                text: root.agentStateLabel(slotCard.modelData.state)
                                                color: slotCard.stateCol
                                                font.family: Theme.monoFont.family
                                                font.pixelSize: 12
                                                font.weight: Font.Bold
                                            }
                                        }
                                    }

                                    GridLayout {
                                        Layout.fillWidth: true
                                        columns: 2
                                        rowSpacing: 6
                                        columnSpacing: 6

                                        CustomButton {
                                            Layout.fillWidth: true
                                            text: "Idle"
                                            defaultHeight: 28
                                            defaultRadius: 5
                                            font.pixelSize: 12
                                            onClicked: appController.triggerAgentState(slotCard.modelData.index, "idle")
                                        }
                                        CustomButton {
                                            Layout.fillWidth: true
                                            text: "Run"
                                            defaultHeight: 28
                                            defaultRadius: 5
                                            font.pixelSize: 12
                                            onClicked: appController.triggerAgentState(slotCard.modelData.index, "running")
                                        }
                                        CustomButton {
                                            Layout.fillWidth: true
                                            text: "Wait"
                                            defaultHeight: 28
                                            defaultRadius: 5
                                            font.pixelSize: 12
                                            onClicked: appController.triggerAgentState(slotCard.modelData.index, "waitingApproval")
                                        }
                                        CustomButton {
                                            Layout.fillWidth: true
                                            text: "Fail"
                                            defaultHeight: 28
                                            defaultRadius: 5
                                            font.pixelSize: 12
                                            onClicked: appController.triggerAgentState(slotCard.modelData.index, "failed")
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // =================================================================
            // Tab 6: 录制 (Capture JSONL)
            // =================================================================
            CustomScrollView {
                id: captureScroll
                contentWidth: availableWidth

                ColumnLayout {
                    width: captureScroll.availableWidth
                    spacing: 14

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: capCardCol.implicitHeight + 28
                        radius: 8
                        color: "#191715"
                        border.color: appController.captureActive ? "#EF4444" : "#2C2A28"
                        border.width: 1

                        ColumnLayout {
                            id: capCardCol
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.margins: 14
                            spacing: 14

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 14

                                CustomButton {
                                    text: appController.captureActive ? "停止录制" : "开始录制 JSONL"
                                    defaultHeight: 40
                                    defaultRadius: 7
                                    leftPadding: 20
                                    rightPadding: 20
                                    font.pixelSize: 14
                                    font.weight: Font.Bold
                                    buttonColor: appController.captureActive ? "#7F1D1D" : "#1E463F"
                                    hoveredColor: appController.captureActive ? "#991B1B" : "#265950"
                                    pressedColor: appController.captureActive ? "#631717" : "#2F2D2B"
                                    buttonTextColor: appController.captureActive ? "#FECACA" : "#A7F3D0"
                                    onClicked: appController.toggleCapture()
                                }

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: "已录制事件数"
                                        color: Theme.placeholderTextColor
                                        font.pixelSize: 12
                                    }
                                    Text {
                                        text: String(appController.captureRecordCount)
                                        color: appController.captureActive ? "#F87171" : "#3FD5B8"
                                        font.family: Theme.monoFont.family
                                        font.pixelSize: 22
                                        font.weight: Font.Bold
                                    }
                                }

                                Item { Layout.fillWidth: true }

                                // Live status badge
                                Rectangle {
                                    implicitHeight: 28
                                    implicitWidth: capStateRow.implicitWidth + 18
                                    radius: 6
                                    color: appController.captureActive
                                        ? Qt.rgba(239 / 255, 68 / 255, 68 / 255, 0.16)
                                        : "#272523"

                                    RowLayout {
                                        id: capStateRow
                                        anchors.centerIn: parent
                                        spacing: 6

                                        Rectangle {
                                            width: 8
                                            height: 8
                                            radius: 4
                                            color: appController.captureActive ? "#EF4444" : "#64748B"
                                        }

                                        Text {
                                            text: appController.captureActive ? "录制中" : "待机"
                                            color: appController.captureActive ? "#FCA5A5" : Theme.placeholderTextColor
                                            font.pixelSize: 13
                                            font.weight: Font.DemiBold
                                        }
                                    }
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 4

                                Text {
                                    text: "JSONL 录制文件路径"
                                    color: Theme.placeholderTextColor
                                    font.pixelSize: 12
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: appController.capturePath.length > 0
                                        ? appController.capturePath
                                        : "尚未开始录制（点击上方按钮自动生成带时间戳的 JSONL 文件）"
                                    color: Theme.textColor
                                    font.family: Theme.monoFont.family
                                    font.pixelSize: 13
                                    wrapMode: Text.WrapAnywhere
                                }
                            }
                        }
                    }

                    // Motor-Output Audit Indicator Card
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: auditRow.implicitHeight + 24
                        radius: 8
                        color: "#191715"
                        border.color: Qt.rgba(34 / 255, 197 / 255, 94 / 255, 0.45)
                        border.width: 1

                        RowLayout {
                            id: auditRow
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.margins: 12
                            spacing: 10

                            Rectangle {
                                width: 10
                                height: 10
                                radius: 5
                                color: "#22C55E"
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2

                                Text {
                                    text: "电机输出审计守卫已启用 (INV-03 / D35)"
                                    color: "#4ADE80"
                                    font.pixelSize: 13
                                    font.weight: Font.DemiBold
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: "所有出站 MIDI 报文均经过电机输出审计分类；远程会话永不注入输入、永不触发物理电机运动。"
                                    color: Theme.placeholderTextColor
                                    font.pixelSize: 12
                                    wrapMode: Text.WordWrap
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
