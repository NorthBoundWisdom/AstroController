import QtQuick

MouseArea {
    id: area
    required property var draft
    required property int index
    required property real observed
    required property real slotX
    required property real topY
    required property real travel
    required property real capWidth
    required property real capHeight
    signal selectFader()

    readonly property bool mock: !!draft && draft.mock
    readonly property bool canEdit: !!draft && draft.canEdit
    readonly property bool editing: canEdit && !mock && draft.controlId === "fader." + index && draft.pending >= 0
    property bool mockTouch: false
    property bool dragging: false
    property real grabOffset: 0
    anchors.fill: parent
    cursorShape: canEdit ? Qt.SizeVerCursor : Qt.ArrowCursor
    preventStealing: true

    function centerY(value) {
        return topY + travel * (1 - value)
    }

    onPressed: function(mouse) {
        selectFader()
        dragging = canEdit
        if (!dragging) return
        if (mock) {
            mockTouch = true
            draft.controller.setFaderTouch(index, true)
        }
        // Keep the grab point fixed when picking up either cap.
        const offset = mouse.y - centerY(observed)
        if (editing && Math.abs(mouse.y - ghost.y - capHeight / 2) <= capHeight / 2) {
            grabOffset = mouse.y - ghost.y - capHeight / 2
        } else if (Math.abs(offset) <= capHeight / 2) {
            grabOffset = offset
        } else {
            grabOffset = 0
            draft.edit(index, 1 - (mouse.y - topY) / travel)
        }
    }
    onPositionChanged: function(mouse) {
        if (pressed && dragging && canEdit && mockTouch === mock)
            draft.edit(index, 1 - (mouse.y - grabOffset - topY) / travel)
    }
    function finishDrag() {
        dragging = false
        if (mockTouch && mock)
            draft.controller.setFaderTouch(index, false)
        mockTouch = false
    }
    onReleased: finishDrag()
    onCanceled: finishDrag()
    onCanEditChanged: if (!canEdit) finishDrag()

    onWheel: function(wheel) {
        if (!canEdit || !wheel.angleDelta.y) {
            wheel.accepted = false
            return
        }
        selectFader()
        draft.edit(index, (editing ? draft.pending : observed) + Math.sign(wheel.angleDelta.y) * 0.03)
        wheel.accepted = true
    }

    Rectangle {
        id: ghost
        objectName: "faderDraftCap"
        visible: area.editing
        width: area.capWidth
        height: area.capHeight
        x: area.slotX - width / 2
        y: area.centerY(area.editing ? area.draft.pending : area.observed) - height / 2
        radius: width / 5
        opacity: 0.72
        border.color: "#00665E"
        border.width: 1.5
        gradient: Gradient {
            GradientStop { position: 0; color: "#DCFFFA" }
            GradientStop { position: 0.48; color: "#16BBA9" }
            GradientStop { position: 1; color: "#AEFFF1" }
        }
        Rectangle {
            anchors.centerIn: parent
            width: parent.width - 6
            height: 2
            color: "#00332E"
        }
    }
}
