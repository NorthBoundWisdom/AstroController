import FaderPortAdapter
import FaderPortPanel
import SurfaceDeviceContracts
import SurfacePluginContracts
import Testing

struct WorkspaceTests {
    @Test func scalesFourteenBitFaderRunsMacrosScenesAndUndo() throws {
        var workspace = try FaderPortWorkspace()
        let context = try DeviceContext(id: "faderport.Native.ch1", generation: "1", mappingRevision: nil)
        let endpoint = try EndpointProvenance(
            endpointID: "mock",
            deviceID: nil,
            connectionGeneration: 1,
            transportOrigin: .localVirtual
        )

        let faderMax = try DeviceInputEvent(
            elementID: "fader", kind: .absolute, value: .number(16383),
            context: context, endpoint: endpoint, source: .simulation, at: 1
        )
        _ = try workspace.receive(faderMax)
        #expect(workspace.values["level"] == 16383)

        let encStep = try DeviceInputEvent(
            elementID: "encoder.turn", kind: .relative, value: .number(2),
            context: context, endpoint: endpoint, source: .simulation, at: 2
        )
        _ = try workspace.receive(encStep)
        #expect(workspace.values["encoder"] == 2)

        try workspace.saveScene(named: "A")
        try workspace.run([.set("level", 100), .step("encoder", 5)])
        #expect(workspace.values["level"] == 100 && workspace.values["encoder"] == 7)
        #expect(workspace.canUndo)
        workspace.undo()
        #expect(workspace.values["level"] == 16383 && workspace.values["encoder"] == 2)
        workspace.redo()
        #expect(workspace.values["level"] == 100)

        try workspace.recallScene(named: "A")
        #expect(workspace.values["level"] == 16383 && workspace.values["encoder"] == 2)

        var bad = FaderPortConfiguration.standard
        bad.device = "WRONG"
        #expect(throws: FaderPortWorkspaceError.incompatibleConfiguration) { try bad.validate() }
    }
}
