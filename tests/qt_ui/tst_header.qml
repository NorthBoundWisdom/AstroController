import QtQuick
import QtTest
import "../../apps/AstroControllerQt/qml/panels"
import "../../apps/AstroControllerQt/qml"

Item {
    width: 1100
    height: 680

    QtObject {
        id: appController
        property string mode: "hardware"
        property bool canSendOutput: false
        signal connectionChanged()
        property var selectedControlInfo: ({kind: "fader", faderIndex: 0})
        property int recalls: 0
        property int lightChanges: 0
        function recallMotor(index, value) { if (index === 0 && value === 0.625) ++recalls }
        function allLedsOff() { ++lightChanges }
        function toggleButtonLed(id) { ++lightChanges }
        property bool connected: false
        property string connectionSummary: ""
        property string activeDeviceSubtitle: ""
        property string activeDeviceId: "command8"
        property var availableDevices: [{id: "command8", name: "Command|8"},
                                        {id: "xtouch-one", name: "X-Touch One"}]
        property string activeTab: "values"
        property string selectedControlId: "fader.0"
        property var workspaceScenes: []
        property var workspaceBindings: []
        property var agentSlots: []
        property bool captureActive: false
        property int captureRecordCount: 0
        property string capturePath: ""
        property int litButtonCount: 0
        property int totalButtonCount: 0
        property string heldControlsSummary: ""
        property var command8State: ({strips: []})
        property var xTouchCompactState: ({faders: [{position: 1.0}]})
        property string activeDeviceTitle: "Command|8"
        property var mockPowerStates: ({})
        property bool allowMockConnections: false
        property bool connectedToMock: false
        property string selectedInputEndpointId: ""
        property string selectedOutputEndpointId: ""
        property var midiInputEndpoints: [{id: "hw", name: "Physical", isMock: false, isHardware: true}]
        property var midiOutputEndpoints: []
        function refreshMidiEndpoints() {}
        function selectDevice(id) { activeDeviceId = id }
        function setMockPower(id, on) {
            const next = Object.assign({}, mockPowerStates)
            next[id] = { powered: on, online: on, portName: "Astro " + id, error: "" }
            mockPowerStates = next
        }
        signal activeDeviceChanged()
    }

    FaderDraft {
        id: draftState
        controller: appController
    }

    InspectorPane {
        id: inspector
        draft: draftState
        x: 128
        y: 80
        width: 440
        height: 420
    }

    HeaderBar {
        id: header
        width: parent.width
    }

    DeviceTabRail {
        id: rail
        y: 64
        height: 600
    }

    WorkspaceTabs {
        id: workspace
        x: 572
        y: 418
        width: 440
        height: 290
    }

    ConnectionDialog {
        id: dialog
        parentItem: rail.parent
    }

    TestCase {
        name: "HeaderSafety"
        when: windowShown

        function test_compactValuesFitMinimumWindow() {
            appController.activeDeviceId = "xtouch-compact"
            const reset = findChild(workspace, "resetValue-fader.0")
            verify(reset !== null)
            waitForPolish(workspace)
            tryVerify(function() {
                return reset.width > 0 && reset.mapToItem(workspace, reset.width, 0).x <= workspace.width - 14
            })
            appController.activeDeviceId = "command8"
        }

        function test_independentPower() {
            appController.mode = "mock"
            const choose = findChild(rail, "deviceTab-xtouch-one")
            const power = findChild(rail, "power-xtouch-one")
            const first = findChild(rail, "power-command8")
            verify(power.visible)
            mouseClick(power)
            compare(appController.activeDeviceId, "command8")
            verify(appController.mockPowerStates["xtouch-one"].powered)
            mouseClick(first)
            mouseClick(choose, 10, 62)
            compare(appController.activeDeviceId, "xtouch-one")
            verify(appController.mockPowerStates.command8.powered)
            mouseClick(first)
            verify(!appController.mockPowerStates.command8.powered)
            verify(appController.mockPowerStates["xtouch-one"].powered)
            appController.mode = "hardware"
            verify(!power.visible)
        }

        function test_mockPair() {
            appController.activeDeviceId = "command8"
            dialog.openDialog()
            tryCompare(dialog, "opened", true)
            const optIn = findChild(dialog.contentItem, "allowMockConnections")
            verify(!optIn.checked)
            mouseClick(optIn)
            verify(appController.allowMockConnections)
            const peer = {name: "Astro", isMock: true, pid: 42, instance: "a", mockDeviceId: "command8"}
            const input = Object.assign({}, peer, {id: "in"})
            appController.midiInputEndpoints = [appController.midiInputEndpoints[0], input]
            appController.midiOutputEndpoints = [Object.assign({}, peer, {id: "wrong", instance: "b"}),
                                                 Object.assign({}, peer, {id: "out"})]
            const row = findChild(dialog.contentItem, "endpoint-in-in")
            verify(row !== null)
            tryVerify(function() { return row.width > 0 })
            mouseClick(row)
            compare(dialog.pickedInputId, "in")
            compare(dialog.pickedOutputId, "out")
            dialog.selectEndpoint(appController.midiInputEndpoints[0], true)
            compare(dialog.pickedOutputId, "")
            mouseClick(optIn)
            verify(!appController.allowMockConnections)
            dialog.requestClose("button")
            tryCompare(dialog, "opened", false)
        }

        function test_outputAvailability() {
            appController.mode = "hardware"
            appController.activeDeviceId = "command8"
            appController.activeTab = "lights"
            const state = findChild(header, "connectionStatus")
            const send = findChild(inspector, "sendFaderPosition")
            const allOff = findChild(workspace, "allLedsOff")
            compare(state.text, "未连接")
            verify(!send.enabled && !allOff.enabled && !draftState.canEdit)
            appController.connected = true
            compare(state.text, "仅输入已连接")
            verify(!send.enabled && !allOff.enabled && !draftState.canEdit)
            appController.canSendOutput = true
            compare(state.text, "输出已连接")
            verify(send.enabled && allOff.enabled && draftState.canEdit)
            draftState.edit(0, 0.625)
            compare(appController.recalls, 0)
            compare(appController.lightChanges, 0)
            appController.selectedControlInfo = {kind: "fader", faderIndex: 0, touched: true}
            verify(!send.enabled)
            appController.selectedControlInfo = {kind: "fader", faderIndex: 0, touched: false}
            tryVerify(function() { return send.enabled && send.width > 0 && allOff.width > 0 })
            mouseClick(send)
            compare(appController.recalls, 1)
            compare(draftState.pending, -1)
            mouseClick(allOff)
            compare(appController.lightChanges, 1)
            appController.selectedControlInfo = {kind: "button", id: "button.1", hasLed: true}
            const led = findChild(inspector, "toggleSelectedLed")
            tryVerify(function() { return led.enabled && led.width > 0 })
            mouseClick(led)
            compare(appController.lightChanges, 2)
            appController.canSendOutput = false
            verify(!led.enabled && !allOff.enabled)
            appController.connected = false
            appController.activeTab = "values"
        }
    }
}
