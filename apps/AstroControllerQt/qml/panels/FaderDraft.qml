import QtQuick

QtObject {
    id: draft
    required property var controller
    readonly property string controlId: controller.selectedControlId
    readonly property bool mock: controller.mode === "mock"
    readonly property bool canEdit: controller.canSendOutput
    readonly property string session: controller.activeDeviceId + "/" + controller.mode
    property real pending: -1
    readonly property Connections sessionEvents: Connections {
        target: draft.controller
        function onConnectionChanged() { draft.pending = -1 }
    }
    onControlIdChanged: pending = -1
    onSessionChanged: pending = -1
    onCanEditChanged: pending = -1

    function edit(index, value) {
        if (!canEdit || index < 0 || controlId !== "fader." + index || !isFinite(value))
            return
        const position = Math.max(0, Math.min(1, value))
        if (mock)
            controller.setFader(index, position)
        else
            pending = position
    }
}
