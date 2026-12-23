import QtQuick
import QtTest
import "../../apps/AstroControllerQt/qml/panels"

Item {
    id: testRoot
    width: 1280
    height: 820

    // Complete mock ConsoleAppController matching the exact QML contract
    QtObject {
        id: mockController

        property string mode: "hardware"
        property string activeDeviceId: "test"
        property bool canSendOutput: true
        signal connectionChanged()
        property string selectedControlId: ""

        property var calls: []

        property var faderPortState: ({
            faderPosition: 0.45,
            faderTarget: 0.75,
            faderTouched: false,
            encoderValue: 0.5,
            buttons: [
                { id: "button.8",  label: "Solo",   pressed: false, ledOn: true,  rgbHex: "#FBBF24", hasRgb: false },
                { id: "button.16", label: "Mute",   pressed: false, ledOn: false, rgbHex: "#EF4444", hasRgb: false },
                { id: "button.0",  label: "Arm",    pressed: false, ledOn: false, rgbHex: "#EF4444", hasRgb: false },
                { id: "button.70", label: "SHIFT",  pressed: false, ledOn: false, rgbHex: "#F59E0B", hasRgb: false },
                { id: "button.3",  label: "Bypass", pressed: false, ledOn: true,  rgbHex: "#38BDF8", hasRgb: true  },
                { id: "button.77", label: "Touch",  pressed: false, ledOn: false, rgbHex: "#F59E0B", hasRgb: true  },
                { id: "button.75", label: "Write",  pressed: false, ledOn: false, rgbHex: "#EF4444", hasRgb: true  },
                { id: "button.74", label: "Read",   pressed: false, ledOn: true,  rgbHex: "#34D399", hasRgb: true  },
                { id: "button.94", label: "Play",   pressed: false, ledOn: true,  rgbHex: "#34D399", hasRgb: false }
            ]
        })

        property var xTouchOneState: ({
            faderPosition: 0.35,
            faderTarget: 0.80,
            faderTouched: false,
            encoderRing: 6,
            jogAngle: 0.0,
            sevenSegText: "010010203004",
            lcdTopLine: "CH 01  ",
            lcdBottomLine: "VOCAL  ",
            lcdColorHex: "#38A3E8",
            meterLevel: 5,
            buttons: [
                { id: "button.0",   label: "REC",    pressed: false, ledOn: false },
                { id: "button.8",   label: "SOLO",   pressed: false, ledOn: true  },
                { id: "button.16",  label: "MUTE",   pressed: false, ledOn: false },
                { id: "button.24",  label: "SELECT", pressed: false, ledOn: true  },
                { id: "button.94",  label: "PLAY",   pressed: false, ledOn: true  },
                { id: "button.101", label: "SCRUB",  pressed: false, ledOn: false }
            ]
        })

        property var xTouchCompactState: _makeCompactState("A", false)
        property var bcr2000State: _makeBcrState(0)
        property var command8State: _makeCommand8State(true)
        property var miraboxState: _makeMiraboxState()

        function _makeMiraboxState() {
            var keys = []
            for (var k = 0; k < 18; ++k) {
                var lcd = k < 15
                keys.push({
                    index: k,
                    id: lcd ? ("lcd." + (k + 1)) : ("button." + (k - 14)),
                    label: lcd ? ("K" + (k + 1)) : ("B" + (k - 14)),
                    hasDisplay: lcd,
                    row: lcd ? Math.floor(k / 5) : 3,
                    column: lcd ? (k % 5) : (k - 15),
                    pressed: k === 2,
                    toggled: k === 1,
                    displayText: lcd ? (k === 1 ? "LIVE" : ("K" + (k + 1))) : undefined,
                    inputCode: lcd ? k + 1 : [0x25, 0x30, 0x31][k - 15],
                    text: lcd ? ("K" + (k + 1)) : undefined,
                    backgroundHex: lcd ? "#1D4ED8" : undefined,
                    textHex: lcd ? "#F8FAFC" : undefined
                })
            }
            var leds = []
            for (var l = 0; l < 24; ++l) leds.push(l % 2 === 0 ? "#780000" : "#000000")
            return { keys: keys, leds: leds, brightness: 60, connected: true, hidOpen: true, writeActive: false, columns: 5, rows: 3 }
        }

        function setMiraboxKeyFace(index, text, bgHex) {
            calls.push({ fn: "setMiraboxKeyFace", index: index, text: String(text), bgHex: String(bgHex) })
        }

        function setMiraboxBrightness(percent) {
            calls.push({ fn: "setMiraboxBrightness", percent: percent })
        }

        function setMiraboxLedColor(hex) {
            calls.push({ fn: "setMiraboxLedColor", hex: String(hex) })
        }

        function pushMiraboxFaces() {
            calls.push({ fn: "pushMiraboxFaces" })
        }

        function _makeCompactState(layer, mismatch) {
            var faders = []
            for (var f = 0; f < 9; ++f) {
                faders.push({
                    index: f,
                    label: f === 8 ? "MAIN" : ("CH " + (f + 1)),
                    position: 0.25 + f * 0.07,
                    target: 0.5,
                    touched: false
                })
            }
            var encoders = []
            for (var e = 0; e < 16; ++e) {
                encoders.push({
                    index: e,
                    label: "E" + (e + 1),
                    value: 0.5,
                    ringStyle: e % 2 === 0 ? "fan" : "pan"
                })
            }
            var buttons = []
            for (var b = 0; b < 39; ++b) {
                buttons.push({
                    index: b,
                    label: "B" + (b + 1),
                    pressed: false,
                    ledOn: (b % 5 === 0)
                })
            }
            return {
                activeLayer: layer,
                layerMismatch: mismatch,
                faders: faders,
                encoders: encoders,
                buttons: buttons
            }
        }

        function _makeBcrState(group) {
            var topEnc = []
            for (var t = 0; t < 8; ++t) {
                topEnc.push({
                    index: t,
                    label: "P" + (group + 1) + "." + (t + 1),
                    value: 0.5,
                    pushed: false,
                    ringMode: "fan"
                })
            }
            var lowerEnc = []
            for (var l = 0; l < 24; ++l) {
                lowerEnc.push({
                    index: 8 + l,
                    label: "L" + (l + 1),
                    value: 0.4,
                    ringMode: "pan"
                })
            }
            var buttons = []
            for (var b = 0; b < 20; ++b) {
                buttons.push({
                    index: b,
                    label: b >= 16 ? ["Store", "Learn", "Edit", "Exit"][b - 16] : ("B" + (b + 1)),
                    pressed: false,
                    ledOn: b === 0
                })
            }
            return {
                activeGroup: group,
                displayText: "P0" + (group + 1) + " ",
                presetName: "StudioMix",
                topEncoders: topEnc,
                lowerEncoders: lowerEnc,
                buttons: buttons
            }
        }

        function _makeCommand8State(online) {
            var strips = []
            for (var s = 0; s < 8; ++s) {
                strips.push({
                    index: s,
                    label: "CH " + (s + 1),
                    faderPosition: 0.2 + s * 0.08,
                    faderTarget: 0.5,
                    faderTouched: false,
                    encoderValue: 0.5,
                    ringMask: 32,
                    meterLevel: s % 6,
                    lcdTop: "CH " + (s + 1) + "   ",
                    lcdBottom: "PAN 0  ",
                    selectId: "strip." + (s + 1) + ".select",
                    soloId: "strip." + (s + 1) + ".solo",
                    muteId: "strip." + (s + 1) + ".mute",
                    selectPressed: false,
                    selectLedOn: s === 0,
                    selectGreenLedOn: s === 0,
                    soloPressed: false,
                    soloLedOn: false,
                    mutePressed: false,
                    muteLedOn: false,
                    recArmLedOn: false
                })
            }
            return {
                online: online,
                connected: true,
                strips: strips,
                buttons: [
                    { id: "transport.play", label: "PLAY", pressed: false, ledOn: true, accentHex: "#22C55E" },
                    { id: "transport.stop", label: "STOP", pressed: false, ledOn: false, accentHex: "#F59E0B" },
                    { id: "transport.rec",  label: "REC",  pressed: false, ledOn: false, accentHex: "#EF4444" }
                ]
            }
        }

        function sendCommand8Heartbeat() {
            calls.push({ fn: "sendCommand8Heartbeat" })
        }

        function resetCalls() {
            calls = []
        }

        function pressButton(buttonId, pressed) {
            calls.push({ fn: "pressButton", buttonId: String(buttonId), pressed: Boolean(pressed) })
        }

        function recallMotor(index, value01) {
            calls.push({ fn: "recallMotor", index: index, value01: value01 })
        }

        function setFader(index, value01) {
            calls.push({ fn: "setFader", index: index, value01: value01 })
        }

        function setFaderTouch(index, touched) {
            calls.push({ fn: "setFaderTouch", index: index, touched: Boolean(touched) })
        }

        function nudgeEncoder(index, delta) {
            calls.push({ fn: "nudgeEncoder", index: index, delta: delta })
        }

        function pushEncoder(index, pressed) {
            calls.push({ fn: "pushEncoder", index: index, pressed: Boolean(pressed) })
        }

        function nudgeJog(delta) {
            calls.push({ fn: "nudgeJog", delta: delta })
        }

        function setActiveLayer(layer) {
            calls.push({ fn: "setActiveLayer", layer: String(layer) })
            xTouchCompactState = _makeCompactState(String(layer), xTouchCompactState.layerMismatch)
        }

        function setEncoderGroup(group) {
            calls.push({ fn: "setEncoderGroup", group: group })
            bcr2000State = _makeBcrState(group)
        }

        function selectControl(controlId, label, value, meta) {
            selectedControlId = String(controlId)
            calls.push({ fn: "selectControl", controlId: String(controlId), label: String(label), value: value, meta: String(meta) })
        }
    }

    FaderDraft {
        id: draftState
        controller: mockController
    }

    // Active panel host container (switches visibility so each panel is crisp & top-most during interaction tests)
    FaderPortPanel {
        id: faderPortPanel
        draft: draftState
        anchors.fill: parent
        visible: true
        controller: mockController
    }

    XTouchOnePanel {
        id: xTouchOnePanel
        draft: draftState
        anchors.fill: parent
        visible: false
        controller: mockController
    }

    XTouchCompactPanel {
        id: xTouchCompactPanel
        draft: draftState
        anchors.fill: parent
        visible: false
        controller: mockController
    }

    BCR2000Panel {
        id: bcr2000Panel
        anchors.fill: parent
        visible: false
        controller: mockController
    }

    Command8Panel {
        id: command8Panel
        draft: draftState
        anchors.fill: parent
        visible: false
        controller: mockController
    }

    MiraboxM18Panel {
        id: miraboxPanel
        anchors.fill: parent
        visible: false
        controller: mockController
    }

    // Standalone null-controller panel instances to verify zero TypeErrors when controller === null
    Item {
        id: nullPanelsContainer
        width: 960
        height: 640
        visible: false

        FaderPortPanel { id: nullFp; anchors.fill: parent; controller: null }
        XTouchOnePanel { id: nullXto; anchors.fill: parent; controller: null }
        XTouchCompactPanel { id: nullXtc; anchors.fill: parent; controller: null }
        BCR2000Panel { id: nullBcr; anchors.fill: parent; controller: null }
        Command8Panel { id: nullC8; anchors.fill: parent; controller: null }
        MiraboxM18Panel { id: nullMb; anchors.fill: parent; controller: null }
    }

    TestCase {
        id: testCase
        name: "ConsolePanels"
        when: windowShown

        function showOnly(panel) {
            faderPortPanel.visible = (panel === faderPortPanel)
            xTouchOnePanel.visible = (panel === xTouchOnePanel)
            xTouchCompactPanel.visible = (panel === xTouchCompactPanel)
            bcr2000Panel.visible = (panel === bcr2000Panel)
            command8Panel.visible = (panel === command8Panel)
            miraboxPanel.visible = (panel === miraboxPanel)
            waitForRendering(panel)
        }

        function hasCall(fnName, predicate) {
            for (var i = 0; i < mockController.calls.length; ++i) {
                var c = mockController.calls[i]
                if (c.fn === fnName && (!predicate || predicate(c))) {
                    return true
                }
            }
            return false
        }

        function verifyDraft(fader, index) {
            verify(hasCall("selectControl", function(c) { return c.controlId === "fader." + index }))
            verify(!hasCall("setFaderTouch"))
            verify(!hasCall("setFader"))
            verify(!hasCall("recallMotor"))
            verify(draftState.pending > 0 && draftState.pending < 1)
            var cap = findChild(fader, "faderDraftCap")
            verify(cap.visible && cap.opacity > 0 && cap.opacity < 1)
            var y = cap.y
            draftState.edit(index, 1)
            verify(cap.y < y)
            draftState.edit(index, 0)
            verify(cap.y > y)
            compare(findChild(fader, "faderTouchBadge").visible, false)

            mockController.connectionChanged()
            compare(draftState.pending, -1)
            verify(!cap.visible)
            draftState.edit(index, 0.5)
            compare(draftState.pending, 0.5)
            mockController.canSendOutput = false
            mockController.resetCalls()
            compare(draftState.canEdit, false)
            compare(draftState.pending, -1)
            mouseDrag(fader, fader.width / 2, fader.height * 0.7, 0, -50)
            draftState.edit(index, 1)
            compare(draftState.pending, -1)
            verify(!cap.visible)
            verify(!hasCall("setFaderTouch") && !hasCall("setFader") && !hasCall("recallMotor"))
            verify(hasCall("selectControl"))

            mockController.mode = "mock"
            compare(draftState.canEdit, false)
            mockController.canSendOutput = true
            mockController.resetCalls()
            compare(draftState.canEdit, true)
            mouseDrag(fader, fader.width / 2, fader.height * 0.7, 0, -50)
            verify(hasCall("setFaderTouch", c => c.index === index && c.touched))
            verify(hasCall("setFader", c => c.index === index && c.value01 > 0 && c.value01 < 1))
            verify(hasCall("setFaderTouch", c => c.index === index && !c.touched))
            draftState.edit(index, 1)
            verify(hasCall("setFader", c => c.index === index && c.value01 === 1))
            verify(!hasCall("recallMotor"))
            compare(draftState.pending, -1)
            verify(!cap.visible)
            mockController.mode = "hardware"
            mockController.canSendOutput = true
            draftState.edit(index, 0)
            verify(cap.visible)
        }

        function test_01_all_panels_load_with_valid_geometry_and_null_safety() {
            verify(faderPortPanel.width > 0 && faderPortPanel.height > 0)
            verify(xTouchOnePanel.width > 0 && xTouchOnePanel.height > 0)
            verify(xTouchCompactPanel.width > 0 && xTouchCompactPanel.height > 0)
            verify(bcr2000Panel.width > 0 && bcr2000Panel.height > 0)
            verify(command8Panel.width > 0 && command8Panel.height > 0)
            verify(miraboxPanel.width > 0 && miraboxPanel.height > 0)

            // Verify null-controller standalone panels have positive geometry and safe defaults
            verify(nullFp.width > 0 && nullFp.height > 0)
            verify(nullXto.width > 0 && nullXto.height > 0)
            verify(nullXtc.width > 0 && nullXtc.height > 0)
            verify(nullBcr.width > 0 && nullBcr.height > 0)
            verify(nullC8.width > 0 && nullC8.height > 0)
            verify(nullMb.width > 0 && nullMb.height > 0)
        }

        function test_02_faderport_interactions_and_touch_visual() {
            showOnly(faderPortPanel)
            mockController.resetCalls()

            // Press Play button
            var playBtn = findChild(faderPortPanel, "faderPortPlayButton")
            verify(playBtn !== null)
            mouseClick(playBtn)
            verify(hasCall("pressButton", function(c) { return c.buttonId === "button.94" && c.pressed === true }))
            verify(hasCall("pressButton", function(c) { return c.buttonId === "button.94" && c.pressed === false }))

            // Drag motorized fader -> preview only
            mockController.resetCalls()
            var fader = findChild(faderPortPanel, "faderPortFader")
            verify(fader !== null)
            mouseDrag(fader, fader.width / 2, fader.height * 0.7, 0, -80)
            verifyDraft(fader, 0)

            // Drag rotary encoder -> nudgeEncoder
            mockController.resetCalls()
            var encoder = findChild(faderPortPanel, "faderPortEncoder")
            verify(encoder !== null)
            mouseDrag(encoder, encoder.width / 2, encoder.height / 2, 0, -24)
            verify(hasCall("nudgeEncoder", function(c) { return c.index === 0 && c.delta > 0 }))

            // Click encoder without drag -> pushEncoder
            mockController.resetCalls()
            mouseClick(encoder)
            verify(hasCall("pushEncoder", function(c) { return c.index === 0 && c.pressed === true }))
            verify(hasCall("pushEncoder", function(c) { return c.index === 0 && c.pressed === false }))

            // Verify faderTouched safety visual reflects state
            var touchBadge = findChild(fader, "faderTouchBadge")
            verify(touchBadge !== null)
            compare(touchBadge.visible, false)
            var nextFp = Object.assign({}, mockController.faderPortState, { faderTouched: true })
            mockController.faderPortState = nextFp
            compare(touchBadge.visible, true)
            mockController.faderPortState = Object.assign({}, mockController.faderPortState, { faderTouched: false })
            compare(touchBadge.visible, false)
        }

        function test_03_xtouch_one_jog_fader_encoder_and_touch_visual() {
            showOnly(xTouchOnePanel)
            mockController.resetCalls()

            // Press Play button
            var playBtn = findChild(xTouchOnePanel, "xTouchOne_PLAY")
            verify(playBtn !== null)
            mouseClick(playBtn)
            verify(hasCall("pressButton", function(c) { return c.buttonId === "button.94" && c.pressed === true }))

            // Drag Jog Wheel -> nudgeJog
            mockController.resetCalls()
            var jog = findChild(xTouchOnePanel, "xTouchOneJogWheel")
            verify(jog !== null)
            mouseDrag(jog, jog.width * 0.3, jog.height * 0.25, 70, 0)
            verify(hasCall("nudgeJog", function(c) { return c.delta !== 0 }))

            // Drag X-Touch One V-Pot Encoder -> nudgeEncoder
            mockController.resetCalls()
            var enc = findChild(xTouchOnePanel, "xTouchOneEncoder")
            verify(enc !== null)
            mouseDrag(enc, enc.width / 2, enc.height / 2, 0, -24)
            verify(hasCall("nudgeEncoder", function(c) { return c.index === 0 && c.delta > 0 }))

            // Verify faderTouched visual reflects state
            var fader = findChild(xTouchOnePanel, "xTouchOneFader")
            verify(fader !== null)
            var touchBadge = findChild(fader, "faderTouchBadge")
            verify(touchBadge !== null)
            compare(touchBadge.visible, false)
            mockController.xTouchOneState = Object.assign({}, mockController.xTouchOneState, { faderTouched: true })
            compare(touchBadge.visible, true)
            mockController.xTouchOneState = Object.assign({}, mockController.xTouchOneState, { faderTouched: false })
            compare(touchBadge.visible, false)

            mockController.resetCalls()
            mouseDrag(fader, fader.width / 2, fader.height * 0.7, 0, -60)
            verifyDraft(fader, 0)

            // Verify 12-digit 7-segment display text
            var seg = findChild(xTouchOnePanel, "xTouchOneSevenSeg")
            verify(seg !== null)
            compare(seg.displayedText, "010010203004")
        }

        function test_04_xtouch_compact_layer_switch_mismatch_and_controls() {
            showOnly(xTouchCompactPanel)
            mockController.resetCalls()

            // Verify layerMismatch amber warning badge reflects state
            var mismatchBadge = findChild(xTouchCompactPanel, "layerMismatchBadge")
            verify(mismatchBadge !== null)
            compare(mismatchBadge.visible, false)

            mockController.xTouchCompactState = mockController._makeCompactState("A", true)
            compare(mismatchBadge.visible, true)

            // Click Layer B button -> invokes setActiveLayer("B")
            var layerBBtn = findChild(xTouchCompactPanel, "layerBButton")
            verify(layerBBtn !== null)
            mouseClick(layerBBtn)
            verify(hasCall("setActiveLayer", function(c) { return c.layer === "B" }))
            compare(xTouchCompactPanel.activeLayer, "B")

            // Clear mismatch
            mockController.xTouchCompactState = mockController._makeCompactState("B", false)
            compare(mismatchBadge.visible, false)

            // Interact with channel 0 fader & encoder
            mockController.resetCalls()
            var fader0 = findChild(xTouchCompactPanel, "xtCompactFader_0")
            verify(fader0 !== null)
            mouseDrag(fader0, fader0.width / 2, fader0.height * 0.7, 0, -60)
            verifyDraft(fader0, 0)

            mockController.resetCalls()
            var mainFader = findChild(xTouchCompactPanel, "xtCompactMainFader")
            mouseDrag(mainFader, mainFader.width / 2, mainFader.height * 0.7, 0, -60)
            verifyDraft(mainFader, 8)

            mockController.resetCalls()
            var enc0 = findChild(xTouchCompactPanel, "xtCompactEncoder_0")
            verify(enc0 !== null)
            mouseDrag(enc0, enc0.width / 2, enc0.height / 2, 0, -24)
            verify(hasCall("nudgeEncoder", function(c) { return c.index === 0 && c.delta > 0 }))
        }

        function test_05_bcr2000_group_switch_encoders_and_buttons() {
            showOnly(bcr2000Panel)
            mockController.resetCalls()

            // Switch from Group 1 (index 0) to Group 3 (index 2)
            compare(bcr2000Panel.activeGroup, 0)
            var group2Btn = findChild(bcr2000Panel, "bcrGroupButton_2")
            verify(group2Btn !== null)
            mouseClick(group2Btn)
            verify(hasCall("setEncoderGroup", function(c) { return c.group === 2 }))
            compare(bcr2000Panel.activeGroup, 2)
            compare(group2Btn.ledOn, true)

            // Drag top push encoder 0 -> nudgeEncoder
            mockController.resetCalls()
            var topEnc0 = findChild(bcr2000Panel, "bcrTopEncoder_0")
            verify(topEnc0 !== null)
            mouseDrag(topEnc0, topEnc0.width / 2, topEnc0.height / 2, 0, -24)
            verify(hasCall("nudgeEncoder", function(c) { return c.index === 0 && c.delta > 0 }))

            // Drag lower encoder 0 -> nudgeEncoder (index 8)
            mockController.resetCalls()
            var lowerEnc0 = findChild(bcr2000Panel, "bcrLowerEncoder_0")
            verify(lowerEnc0 !== null)
            mouseDrag(lowerEnc0, lowerEnc0.width / 2, lowerEnc0.height / 2, 0, -24)
            verify(hasCall("nudgeEncoder", function(c) { return c.index === 8 && c.delta > 0 }))

            // Press assignable button 0 -> pressButton
            mockController.resetCalls()
            var btn0 = findChild(bcr2000Panel, "bcrButton_0")
            verify(btn0 !== null)
            mouseClick(btn0)
            verify(hasCall("pressButton", function(c) { return c.buttonId === "button.0" && c.pressed === true }))
            verify(hasCall("pressButton", function(c) { return c.buttonId === "button.0" && c.pressed === false }))

            // Verify 4-digit 7-segment display updates with active group
            var seg = findChild(bcr2000Panel, "bcrSevenSegDisplay")
            verify(seg !== null)
            compare(seg.displayedText, "P03 ")
        }

        function test_05b_command8_strips_transport_and_heartbeat() {
            showOnly(command8Panel)
            mockController.resetCalls()

            // Click transport Play button -> pressButton("transport.play")
            var playBtn = findChild(command8Panel, "command8PlayButton")
            verify(playBtn !== null)
            mouseClick(playBtn)
            verify(hasCall("pressButton", function(c) { return c.buttonId === "transport.play" && c.pressed === true }))
            verify(hasCall("pressButton", function(c) { return c.buttonId === "transport.play" && c.pressed === false }))

            // Click heartbeat online badge -> sendCommand8Heartbeat()
            mockController.resetCalls()
            var onlineBadge = findChild(command8Panel, "command8OnlineBadge")
            verify(onlineBadge !== null)
            mouseClick(onlineBadge)
            verify(hasCall("sendCommand8Heartbeat"))

            // Drag strip 0 fader -> preview only
            mockController.resetCalls()
            var fader0 = findChild(command8Panel, "command8Fader_0")
            verify(fader0 !== null)
            mouseDrag(fader0, fader0.width / 2, fader0.height * 0.7, 0, -50)
            verifyDraft(fader0, 0)

            mockController.resetCalls()
            var seventh = findChild(command8Panel, "command8Fader_6")
            mouseDrag(seventh, seventh.width / 2, seventh.height * 0.7, 0, -50)
            verifyDraft(seventh, 6)
            compare(findChild(fader0, "faderDraftCap").visible, false)
            mockController.activeDeviceId = "new device"
            compare(draftState.pending, -1)

            // Drag strip 0 encoder -> nudgeEncoder
            mockController.resetCalls()
            var enc0 = findChild(command8Panel, "command8Encoder_0")
            verify(enc0 !== null)
            mouseDrag(enc0, enc0.width / 2, enc0.height / 2, 0, -24)
            verify(hasCall("nudgeEncoder", function(c) { return c.index === 0 && c.delta > 0 }))
        }

        function test_05c_mirabox_keys_face_editor_brightness_and_leds() {
            showOnly(miraboxPanel)
            mockController.resetCalls()

            // Pressed and toggled states from the model + press/release forwarding on an LCD key
            var key1 = findChild(miraboxPanel, "miraboxKey_1")
            verify(key1 !== null)
            verify(key1.isToggled)
            compare(key1.shownText, "LIVE")
            var key2 = findChild(miraboxPanel, "miraboxKey_2")
            verify(key2 !== null)
            verify(key2.isDown)
            var key0 = findChild(miraboxPanel, "miraboxKey_0")
            mouseClick(key0)
            verify(hasCall("pressButton", function(c) { return c.buttonId === "lcd.1" && c.pressed === true }))
            verify(hasCall("pressButton", function(c) { return c.buttonId === "lcd.1" && c.pressed === false }))
            compare(mockController.selectedControlId, "lcd.1")

            // Bottom mechanical button
            mockController.resetCalls()
            mouseClick(findChild(miraboxPanel, "miraboxButton_2"))
            verify(hasCall("pressButton", function(c) { return c.buttonId === "button.3" && c.pressed === true }))

            // Face editor applies directly (no separate 写入 button) and stays synced across key switches
            verify(findChild(miraboxPanel, "miraboxApplyFace") === null)
            verify(findChild(miraboxPanel, "miraboxFeedbackBanner") === null)
            mockController.selectedControlId = "lcd.4"
            mockController.resetCalls()
            var input = findChild(miraboxPanel, "miraboxLabelInput")
            verify(input !== null)
            compare(input.text, "K4")
            input.text = "REC"
            input.accepted()
            verify(hasCall("setMiraboxKeyFace", function(c) { return c.index === 3 && c.text === "REC" && c.bgHex === "#1D4ED8" }))
            mockController.resetCalls()
            mouseClick(findChild(miraboxPanel, "miraboxFaceSwatch_4"))
            verify(hasCall("setMiraboxKeyFace", function(c) { return c.index === 3 && c.text === "REC" && c.bgHex === "#BE123C" }))
            mockController.selectedControlId = "lcd.2"
            compare(input.text, "K2")

            // Global brightness slider, LED ring swatches, and hardware repaint button
            mockController.resetCalls()
            var track = findChild(miraboxPanel, "miraboxBrightness")
            mouseClick(track, track.width * 0.25, track.height / 2)
            verify(hasCall("setMiraboxBrightness", function(c) { return c.percent >= 20 && c.percent <= 30 }))
            mouseClick(findChild(miraboxPanel, "miraboxLedSwatch_3"))
            verify(hasCall("setMiraboxLedColor", function(c) { return c.hex === "#22C55E" }))
            verify(findChild(miraboxPanel, "miraboxRepaint").visible)
            mouseClick(findChild(miraboxPanel, "miraboxRepaint"))
            verify(hasCall("pushMiraboxFaces"))

            compare(findChild(miraboxPanel, "miraboxLed_0").colorHex, "#780000")
            mockController.resetCalls()
            mockController.canSendOutput = false
            verify(!input.enabled)
            verify(!track.enabled)
            verify(!findChild(miraboxPanel, "miraboxLedSwatch_3").enabled)
            verify(!findChild(miraboxPanel, "miraboxRepaint").enabled)
            mouseClick(track)
            mouseClick(findChild(miraboxPanel, "miraboxRepaint"))
            verify(!hasCall("setMiraboxBrightness"))
            verify(!hasCall("pushMiraboxFaces"))
            mockController.canSendOutput = true
            verify(input.enabled && track.enabled)
            verify(!hasCall("pushMiraboxFaces"))
            // Mock mode hides 全部重绘 and applies text edits immediately on typing
            mockController.mode = "mock"
            verify(!findChild(miraboxPanel, "miraboxRepaint").visible)
            mockController.selectedControlId = "lcd.2"
            compare(input.text, "K2")
            mockController.resetCalls()
            input.forceActiveFocus()
            keyClick(Qt.Key_X)
            verify(hasCall("setMiraboxKeyFace", function(c) { return c.index === 1 && c.text.toUpperCase().indexOf("X") >= 0 }))
            mockController.mode = "hardware"
            verify(findChild(miraboxPanel, "miraboxRepaint").visible)
            mockController.selectedControlId = ""
        }

        function test_06_responsive_viewport_sizing() {
            var sizes = [
                { w: 960,  h: 640 },
                { w: 1280, h: 820 }
            ]
            var panels = [faderPortPanel, xTouchOnePanel, xTouchCompactPanel, bcr2000Panel, command8Panel, miraboxPanel]
            for (var s = 0; s < sizes.length; ++s) {
                testRoot.width = sizes[s].w
                testRoot.height = sizes[s].h
                for (var p = 0; p < panels.length; ++p) {
                    showOnly(panels[p])
                    verify(panels[p].width === sizes[s].w)
                    verify(panels[p].height === sizes[s].h)
                    verify(panels[p].panelScale > 0.4 && panels[p].panelScale <= 1.25)
                }
            }
        }
    }
}
