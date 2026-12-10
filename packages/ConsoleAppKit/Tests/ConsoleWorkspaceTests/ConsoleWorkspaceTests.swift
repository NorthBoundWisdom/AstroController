import ConsoleWorkspace
import Foundation
import SurfaceDeviceContracts
import SurfacePluginContracts
import Testing

struct ConsoleWorkspaceTests {
    private static let testProfile = ConsoleWorkspaceProfile(
        deviceName: "TEST CONSOLE",
        valueControls: ["fader", "encoder.turn"],
        triggerControls: ["button.0", "button.1"],
        faderMaximum: 16383,
        standardParameters: [
            try! ParameterDefinition(
                id: "level", nameKey: "推子", group: "主控", minimum: 0, maximum: 16383, defaultValue: 0, step: 1
            ),
            try! ParameterDefinition(
                id: "encoder", nameKey: "编码器", group: "主控", minimum: 0, maximum: 127, defaultValue: 0, step: 1
            )
        ],
        standardBindings: ["fader": .parameter("level"), "encoder.turn": .parameter("encoder")]
    )

    @Test func scalesFaderRunsMacrosScenesAndUndo() throws {
        var workspace = try ConsoleWorkspace(profile: Self.testProfile)
        let event = try DeviceInputEvent(
            elementID: "fader", kind: .absolute, value: .number(16383),
            context: try DeviceContext(id: "default", generation: "1", mappingRevision: nil),
            endpoint: try EndpointProvenance(
                endpointID: "sim", deviceID: nil, connectionGeneration: 1, transportOrigin: .localVirtual
            ),
            source: .simulation, at: 0
        )
        _ = try workspace.receive(event)
        #expect(workspace.values["level"] == 16383)
        try workspace.saveScene(named: "high")
        try workspace.set("level", to: 100)
        #expect(workspace.values["level"] == 100)
        try workspace.recallScene(named: "high")
        #expect(workspace.values["level"] == 16383)
        workspace.undo()
        #expect(workspace.values["level"] == 100)
        workspace.redo()
        #expect(workspace.values["level"] == 16383)
    }

    @Test func storeRoundTripsSavedWorkspace() throws {
        let dir = FileManager.default.temporaryDirectory.appendingPathComponent("console-ws-\(UUID().uuidString)")
        defer { try? FileManager.default.removeItem(at: dir) }
        let store = ConsoleWorkspaceStore(url: dir.appendingPathComponent("workspace.json"))
        let saved = SavedConsoleWorkspace(
            configuration: Self.testProfile.standardConfiguration,
            values: ["level": 42, "encoder": 7],
            library: ["preset1": Self.testProfile.standardConfiguration],
            midi: ConsoleMIDISelection(mode: "native", channel: 1, sourceID: nil, destinationID: nil, autoConnect: true)
        )
        try store.save(saved)
        let loaded = try store.load(profile: Self.testProfile) { _ in }
        #expect(loaded == saved)
    }
}
