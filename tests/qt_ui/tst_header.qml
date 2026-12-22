import QtQuick
import QtTest
import "../../apps/AstroControllerQt/qml"

Item {
    width: 1100
    height: 64

    QtObject {
        id: appController
        property string mode: "hardware"
        property bool listenOnly: true
        property bool connected: false
        property string connectionSummary: ""
        property string activeDeviceSubtitle: ""
        property string activeDeviceId: "command8"
        property var availableDevices: [{id: "command8", name: "Command|8"}]
        signal activeDeviceChanged()
        signal safetyStateChanged()
        onListenOnlyChanged: safetyStateChanged()
        function setListenOnly(value) {
            listenOnly = value
        }
    }

    HeaderBar {
        id: header
        width: parent.width
    }

    TestCase {
        name: "HeaderSafety"
        when: windowShown

        function test_switch() {
            const gate = findChild(header, "hardwareSafetySwitch")
            verify(gate !== null)
            for (let i = 0; i < 2; ++i) {
                mouseClick(gate, gate.width * 0.75, gate.height / 2)
                compare(appController.listenOnly, false)
                compare(gate.currentIndex, 1)
                compare(gate.indicatorColor, "#22c55e")
                mouseClick(gate, gate.width * 0.25, gate.height / 2)
                compare(appController.listenOnly, true)
                compare(gate.currentIndex, 0)
                compare(gate.indicatorColor, "#f59e0b")
            }
            mouseClick(gate, gate.width * 0.75, gate.height / 2)
            appController.setListenOnly(true)
            compare(gate.currentIndex, 0)
        }
    }
}
