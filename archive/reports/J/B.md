
## 2026-11-11 — B0 盘点、基线与行为锁定

- 任务：B0-1/B0-2/B0-3；提交：`ada35680fc00695ff9dbba50b6f79205fbfe9e2d` (`test(agent): lock pre-plugin behavior and legacy configuration`)。
- 实际起点：`25cbf57`，`main` 干净；未读写旧检出，未推送、打标签或创建远端。
- 产品代码未改。有意行为变化：无。既有测试断言未删除或放宽。
- 新增 3 项测试：`AgentCompatibilityTests.testEveryAgentStateWritesExactValueToAllBoundLEDsAndRings` 固定 0/40/127/96/72/20/8 并验证每个绑定控件收到同值、另一槽位不受影响；`testLegacyAgentPrimaryActionJSONRoundTripsWithoutChangingContent` 用固定旧 JSON（含旧 enum payload）验证解码及 JSON 内容完整往返；`SurfaceAgentIntentTests.testMockPrimaryActionBranchesForEveryState` 遍历全部七态固定启动/中断/批准分支和启动、批准进度值。
- 灯环说明：现有配置校验禁止把触发动作分配给连续编码器；上述引擎测试直接构造赋值，仅锁定已有的灯环反馈能力，没有放宽配置校验。
- 已有覆盖无需重复：`SurfaceAgentIntentTests.testSurfacePressWhileCodexAwaitsApprovalOnlyNotifiesAndKeepsLED` 固定设备来源不批准真实 Codex 且 LED 不变；`testSurfacePressStartsAndInterruptsCodex` 固定设备启动/中断；`testSurfacePressStillApprovesMock` 固定 Mock 设备批准；`SurfaceSessionTests.testAgentTriggerPublishesNewFeedbackWithoutStaleOverwrite`（名称以源码为准，见下方定位）覆盖同步回调后的新反馈不被旧 LED 覆盖；`PersistenceValidationTests.testAgentSlotDecoderRejectsOutOfRangeInsteadOfBypassingInitializer` 固定旧 JSON 槽位校验。

### 检查结果与数量

| 检查 | 改前基线 | B0 提交前 |
| --- | --- | --- |
| `swift test --build-path build/swiftpm` | 356，通过 | 359，通过 |
| BCRAgentCoreTests | 231 | 233 |
| BCRAgentConsoleTests | 94 | 95 |
| BCRProviderDomainTests | 22 | 22 |
| BCRProviderAdapterTests | 9 | 9 |
| Python 客户端 `PYTHONPATH=Clients/Python python3 -m unittest discover -s Clients/Python/tests` | 6，通过 | 6，通过 |
| `python3 -m unittest discover -s Tests/BuildWorkflowTests -v` | 54，通过 | 54，通过 |
| `format_repo.py --all --check` | 通过 | 通过，另对两个新增/修改测试运行 SwiftFormat（0 改动） |
| `check_domain_boundaries.py` | 18 模块通过 | 18 模块通过 |
| `validate_repo_commands.py .`、`git diff --check` | 通过 | 通过 |
| `macos_workflow.py build` | 既有产品代码 | 通过，ad-hoc 签名验证通过 |
| `macos_workflow.py smoke` | 既有产品代码 | 中英文原生窗口 1200×760 启动通过 |
| `tools/mcp_integration.py --port 18871` | 既有产品代码 | 隔离 Mock App；两版 `mcp_smoke.py`（2026-07-28 / 2025-11-25）通过 |

未发现编译警告。完整本机输出：`/tmp/bcr-b0-swift-baseline.log`、`/tmp/bcr-b0-swift-final.log`、`/tmp/bcr-b0-workflow-final.log`、`/tmp/bcr-b0-app-build.log`、`/tmp/bcr-b0-app-smoke.log`、`/tmp/bcr-b0-mcp.log`。这些是本机日志，不作为版本控制产物；原生隔离验收输出在被忽略的 `build/mcp-integration/case-u5k1au2w`。

### Mock 时间线锁定依据、未验证项与后续请求

现有 App 时间线位于 `Sources/BCRAgentConsole/ConsoleViewModel+Agents.swift:43-115`，由实际 `Task.sleep` 和每槽位任务取消驱动；在不改产品代码时无法确定性验证准确阶段边界，按 prompt 留待 B1 注入时间版本覆盖。需保持以下顺序：启动 t=0 queued/0；+0.450s running/0.08；每 +0.550s 依次 running/0.20、0.34、0.48、0.58，随后同一时刻 waitingApproval/0.60；批准立即 running/0.64；每 +0.600s 依次 0.72、0.84、0.94；再 +0.450s completed/1。B0 已锁定同步主操作分支，不通过等待真实墙钟来冒充确定性时序验证。

未验证：真实 BCR、C03/C05 实机反馈/连接映射代次、真实执行器、人工 GUI 布局。原生 smoke 验证启动和尺寸，不等同人工布局验收。设备预设、已学习映射、Provider 1.0 Schema/名称/错误/事件管线、C03/C05 状态均未修改。

合同变更请求：目前无（合同尚未可用，未开始 B1）。兼容风险供监督窗口审查：旧 `SurfaceEffect.triggerAgent` / `ControlTarget.agentPrimaryAction` 的 enum pattern 使用也属于源码兼容；B2 要把 Agent 翻译放配置适配层，不能仅用同名静态工厂声称完整源码兼容。旧 `AgentSlot.lastUpdated: Date`、本地化与 Date 默认参数留在宿主兼容包装，不能漏入共享包。后续等监督窗口书面宣布“合同可用”。

### B0-1 全部符号引用位置（25cbf57，迁移前快照）

下列是对 `Sources` 与 `Tests` 搜索 `AgentSlotID|AgentRunState|AgentStateMachine|feedbackValue|triggerAgent|agentPrimaryAction|agentFeedback|setAgentFeedback|performSurfaceAgentAction|mockTasks` 的完整逐文件位置。`triggerAgent` 对应 `SurfaceEffect.triggerAgent`，`agentPrimaryAction` 对应 `ControlTarget.agentPrimaryAction`；`feedbackValue(for:)` 等同名引擎私有方法也保留，避免漏改。

**Sources/BCRMCPAdapter/MCPModels.swift**（适配器）

```text
127: schema(["agentPrimaryAction": schema(["_0": schema(["rawValue": .object([
129: ])], required: ["rawValue"])], required: ["_0"])], required: ["agentPrimaryAction"]),
```

**Tests/BCRAgentCoreTests/SurfaceConfigurationTests.swift**（测试）

```text
36: let assignment = ControlAssignment(control: .encoder(row: 1, 1), target: .agentPrimaryAction(AgentSlotID(1)))
90: XCTAssertEqual(starter.controls(targeting: .agentPrimaryAction(AgentSlotID(index))),
```

**Sources/BCRMCPAdapter/SurfaceMCPModule.swift**（适配器）

```text
121: if case let .agentPrimaryAction(slot) = assignment.target, !(1 ... 8).contains(slot.rawValue) {
```

**Tests/BCRProviderDomainTests/SimulationTests.swift**（测试）

```text
35: .contains { if case .agentPrimaryAction = $0.target { return true }; return false })
```

**Tests/BCRAgentCoreTests/PersistenceValidationTests.swift**（测试）

```text
11: AgentSlotID.self,
17: XCTAssertEqual(try JSONDecoder().decode(AgentSlotID.self, from: Data("{\"rawValue\":8}".utf8)), AgentSlotID(8))
53: ControlAssignment(control: control, target: .agentPrimaryAction(AgentSlotID(1)))
109: .firstIndex { $0.objectValue?["target"]?.objectValue?["agentPrimaryAction"] != nil })
111: assignment["target"] = .object(["agentPrimaryAction": .object(["_0": .object(["rawValue": .number(99)])])])
```

**Tests/BCRAgentCoreTests/AgentStateMachineTests.swift**（测试）

```text
6: final class AgentStateMachineTests: XCTestCase {
8: let slot = AgentSlotID(1)
9: var machine = AgentStateMachine()
28: let slot = AgentSlotID(2)
29: var machine = AgentStateMachine()
35: error as? AgentStateMachineError,
43: let slot = AgentSlotID(slotNumber)
44: var machine = AgentStateMachine()
```

**Sources/BCRMCPAdapter/AgentMCPModule.swift**（适配器）

```text
27: func agentSlot(_ args: [String: JSONValue]) throws -> AgentSlotID {
31: return AgentSlotID(Int(value))
```

**Tests/BCRProviderDomainTests/ConsoleContractTests.swift**（测试）

```text
148: try config.assign(.init(control: button, target: .agentPrimaryAction(AgentSlotID(1))))
```

**Sources/BCRExamples/ConfigurationPresets.swift**（可选示例配置）

```text
52: ControlAssignment(control: .button(row: 1, slot), target: .agentPrimaryAction(AgentSlotID(slot)))
158: ControlAssignment(control: .button(row: 1, slot), target: .agentPrimaryAction(AgentSlotID(slot)))
```

**Sources/BCRMCPAdapter/MCPApplicationGateway.swift**（适配器）

```text
27: public var onAgentAction: (@MainActor (String, AgentSlotID?) throws -> Void)?
```

**Tests/BCRAgentCoreTests/FunctionSystemTests.swift**（测试）

```text
189: s.setAgentFeedback(AgentSlotID(1), value: 96)
```

**Sources/BCRFoundation/AgentSlotID.swift**（基础合同/领域 target）

```text
4: public struct AgentSlotID: Hashable, Codable, Sendable, Identifiable, Comparable {
29: public static func < (lhs: AgentSlotID, rhs: AgentSlotID) -> Bool {
```

**Tests/BCRAgentCoreTests/SurfaceEngineTests.swift**（测试）

```text
27: let slot = AgentSlotID(1)
29: var engine = makeEngine([ControlAssignment(control: control, target: .agentPrimaryAction(slot))])
31: _ = engine.setAgentFeedback(slot, value: 96, at: t0)
129: let slot = AgentSlotID(3)
130: var engine = makeEngine([ControlAssignment(control: button, target: .agentPrimaryAction(slot))])
134: XCTAssertTrue(first.contains(.triggerAgent(slot)))
139: XCTAssertFalse(bounce.contains(.triggerAgent(slot)))
141: let led = engine.setAgentFeedback(slot, value: 96, at: t0)
```

**Tests/BCRAgentCoreTests/CodexSessionStateMachineTests.swift**（测试）

```text
10: let slot = AgentSlotID(1)
42: let slotID = AgentSlotID(1)
61: let slot = AgentSlotID(1)
```

**Tests/BCRAgentCoreTests/SurfaceSessionTests.swift**（测试）

```text
40: var triggers: [AgentSlotID] = []
329: XCTAssertEqual(f.triggers, [AgentSlotID(1)])
330: f.session.setAgentFeedback(AgentSlotID(1), value: 96)
375: let slot = AgentSlotID(1)
376: for (previous, next) in [(AgentRunState.idle, AgentRunState.queued), (.running, .interrupted)] {
379: session.setAgentFeedback(slot, value: previous.feedbackValue)
382: var triggered: [AgentSlotID] = []
385: session?.setAgentFeedback(receivedSlot, value: next.feedbackValue)
392: XCTAssertEqual(session.engine.agentFeedback[slot], next.feedbackValue)
393: XCTAssertEqual(session.mock.value(of: button), next.feedbackValue,
396: XCTAssertEqual(session.mock.value(of: button), next.feedbackValue)
457: ControlAssignment(control: a, target: .agentPrimaryAction(AgentSlotID(1))),
```

**Tests/BCRAgentCoreTests/MIDIModelsTests.swift**（测试）

```text
71: value: AgentRunState.running.feedbackValue
```

**Tests/BCRAgentCoreTests/CodexSessionIntegrationTests.swift**（测试）

```text
25: private func wait(_ session: CodexSessionCoordinator, slot: AgentSlotID, phase: CodexTurnPhase) async throws {
44: let slot = AgentSlotID(1)
101: let slot = AgentSlotID(1)
135: let slot = AgentSlotID(1)
164: let slot = AgentSlotID(1)
198: let slot = AgentSlotID(1)
234: let slot = AgentSlotID(1)
263: let slot = AgentSlotID(1)
289: slotID: AgentSlotID(1),
314: slotID: AgentSlotID(1),
319: try await wait(session, slot: AgentSlotID(1), phase: .completed)
335: slotID: AgentSlotID(1),
340: try await wait(session, slot: AgentSlotID(1), phase: .failed)
349: slotID: AgentSlotID(index),
368: let slot = AgentSlotID(cycles % 8 + 1)
```

**Tests/BCRAgentCoreTests/CodexApprovalGateTests.swift**（测试）

```text
10: let slotID = AgentSlotID(1)
38: let slotID = AgentSlotID(2)
67: let slotID = AgentSlotID(3)
79: visibleSlotID: AgentSlotID(4),
90: let slotID = AgentSlotID(4)
120: let slot = AgentSlotID(1)
139: let slot = AgentSlotID(1)
155: let slot = AgentSlotID(1)
```

**Tests/BCRAgentCoreTests/MCPTests.swift**（测试）

```text
322: ControlAssignment(control: .encoder(row: 1, 1), target: .agentPrimaryAction(AgentSlotID(1)))
```

**Sources/BCRAgentConsole/WorkspaceTabsView.swift**（App/GUI 组合根）

```text
275: let controls = model.configuration.controls(targeting: .agentPrimaryAction(slot.id))
```

**Sources/BCRAgentConsole/ConsoleViewModel.swift**（App/GUI 组合根）

```text
68: var agentMachine = AgentStateMachine()
69: var mockTasks: [AgentSlotID: Task<Void, Never>] = [:]
85: slots = AgentStateMachine().slots
143: self.mockTasks.values.forEach { $0.cancel() }
144: self.mockTasks.removeAll()
171: self.mockTasks.values.forEach { $0.cancel() }
172: self.mockTasks.removeAll()
173: self.agentMachine = AgentStateMachine()
199: session.onTriggerAgent = { [weak self] in self?.performSurfaceAgentAction($0) }
240: func slot(_ id: AgentSlotID) -> AgentSlot? {
596: func applyAgentSlots(_ newSlots: [AgentSlot], changed slotID: AgentSlotID) {
600: session.setAgentFeedback(slot.id, value: slot.state.feedbackValue)
```

**Sources/BCRAgentConsole/SurfacePanelView.swift**（App/GUI 组合根）

```text
35: case let .agentPrimaryAction(slotID)?:
```

**Sources/BCRAgentDomain/AgentModels.swift**（基础合同/领域 target）

```text
4: public enum AgentRunState: String, CaseIterable, Codable, Sendable {
35: public var feedbackValue: UInt8 {
49: public let id: AgentSlotID
51: public var state: AgentRunState
57: id: AgentSlotID,
59: state: AgentRunState = .idle,
74: AgentSlot(id: AgentSlotID($0), name: "Agent \($0)")
79: public enum AgentStateMachineError: Error, Equatable, LocalizedError, Sendable {
80: case unknownSlot(AgentSlotID)
81: case invalidTransition(slot: AgentSlotID, from: AgentRunState, to: AgentRunState)
93: public struct AgentStateMachine: Sendable {
102: _ slotID: AgentSlotID,
103: to newState: AgentRunState,
109: throw AgentStateMachineError.unknownSlot(slotID)
114: throw AgentStateMachineError.invalidTransition(
134: _ slotID: AgentSlotID,
140: throw AgentStateMachineError.unknownSlot(slotID)
143: throw AgentStateMachineError.invalidTransition(
156: public func slot(_ slotID: AgentSlotID) -> AgentSlot? {
160: public static func allows(from oldState: AgentRunState, to newState: AgentRunState) -> Bool {
```

**Sources/BCRAgentConsole/BulkAssignmentView.swift**（App/GUI 组合根）

```text
119: case let .agentPrimaryAction(slot): title = "Agent \(slot.rawValue)"
```

**Sources/BCRAgentConsole/BCRAgentConsoleApp.swift**（App/GUI 组合根）

```text
202: id: .number(101), slotID: AgentSlotID(1),
```

**Sources/BCRAgentConsole/ConsoleViewModel+Agents.swift**（App/GUI 组合根）

```text
5: /// assigned to the slot through `SurfaceEngine.setAgentFeedback`.
7: func performPrimaryAction(_ slotID: AgentSlotID) {
13: func performSurfaceAgentAction(_ slotID: AgentSlotID) {
23: private func performMockPrimaryAction(_ slotID: AgentSlotID) {
32: func start(_ slotID: AgentSlotID) {
35: mockTasks[slotID]?.cancel()
43: mockTasks[slotID] = Task { @MainActor [weak self] in
64: self.mockTasks[slotID] = nil
73: func interrupt(_ slotID: AgentSlotID) {
76: mockTasks[slotID]?.cancel()
77: mockTasks[slotID] = nil
85: func approve(_ slotID: AgentSlotID) {
95: mockTasks[slotID] = Task { @MainActor [weak self] in
109: self.mockTasks[slotID] = nil
118: func decline(_ slotID: AgentSlotID) {
125: _ slotID: AgentSlotID,
126: to state: AgentRunState,
134: private func updateProgress(_ slotID: AgentSlotID, progress: Double, statusText: String) throws {
139: private func publishAgent(_ slotID: AgentSlotID) {
```

**Sources/BCRAgentConsole/ControlInspectorView.swift**（App/GUI 组合根）

```text
154: case .agentPrimaryAction?: self = .agent
275: case let .agentPrimaryAction(slot)?:
279: set: { update(target: .agentPrimaryAction(AgentSlotID($0))) }
344: update(target: .agentPrimaryAction(AgentSlotID(1)))
```

**Tests/BCRAgentConsoleTests/SurfaceAgentIntentTests.swift**（测试）

```text
23: private func wait(_ model: ConsoleViewModel, state: AgentRunState) async throws {
36: model.performPrimaryAction(AgentSlotID(1))
47: model.performPrimaryAction(AgentSlotID(1))
73: let id = AgentSlotID(1)
80: model.mockTasks.values.forEach { $0.cancel() }
```

**Sources/BCRSurfaceDomain/SurfaceSession.swift**（基础合同/领域 target）

```text
107: public var onTriggerAgent: (@MainActor (AgentSlotID) -> Void)?
258: public func setAgentFeedback(_ slot: AgentSlotID, value: UInt8) {
259: perform(engine.setAgentFeedback(slot, value: value, at: now()))
475: case let .triggerAgent(slot): onTriggerAgent?(slot)
```

**Sources/BCRAgentConsole/CodexAgentController.swift**（App/GUI 组合根）

```text
35: private var startIDs: [AgentSlotID: UUID] = [:]
36: private var pendingInterrupts: Set<AgentSlotID> = []
37: private var interruptTasks: [AgentSlotID: Task<Void, Never>] = [:]
38: private var tasks: [AgentSlotID: Task<Void, Never>] = [:]
163: func perform(_ id: AgentSlotID) {
170: func start(_ id: AgentSlotID) {
208: func interrupt(_ id: AgentSlotID) {
232: func decide(_ id: AgentSlotID, approve: Bool) {
237: func requestApprovalReview(for slot: AgentSlotID) {
```

**Sources/BCRAgentConsole/Theme.swift**（App/GUI 组合根）

```text
29: func stateColor(_ state: AgentRunState) -> Color {
41: func primaryActionTitle(_ state: AgentRunState) -> String {
```

**Sources/BCRCodexAdapter/CodexApprovalGate.swift**（适配器）

```text
8: case slotMismatch(expected: AgentSlotID, actual: AgentSlotID)
31: public let slotID: AgentSlotID
32: public let visibleSlotID: AgentSlotID
39: slotID: AgentSlotID,
40: visibleSlotID: AgentSlotID,
61: for slotID: AgentSlotID,
62: visibleSlotID: AgentSlotID,
81: requestID: String, by slotID: AgentSlotID, visibleSlotID: AgentSlotID,
97: requestID: String, by slotID: AgentSlotID, visibleSlotID: AgentSlotID,
113: slotID: AgentSlotID,
114: visibleSlotID: AgentSlotID
124: requestID: String, by slotID: AgentSlotID, visibleSlotID: AgentSlotID,
152: by slotID: AgentSlotID,
153: visibleSlotID: AgentSlotID,
```

**Tests/BCRAgentConsoleTests/CodexAgentControllerTests.swift**（测试）

```text
33: controller.start(AgentSlotID(1))
49: private func waitFor(_ controller: CodexAgentController, phase: AgentRunState) async throws {
64: let slot = AgentSlotID(1)
95: controller.start(AgentSlotID(1))
124: controller.start(AgentSlotID(1))
131: controller.start(AgentSlotID(1))
155: controller.start(AgentSlotID(2))
160: controller.start(AgentSlotID(1))
163: controller.interrupt(AgentSlotID(1))
179: controller.start(AgentSlotID(1))
180: controller.interrupt(AgentSlotID(1))
183: controller.start(AgentSlotID(1))
243: model.applyAgentSlots(slots, changed: AgentSlotID(1))
244: XCTAssertEqual(model.mock.value(of: .button(row: 1, 1)), AgentRunState.running.feedbackValue)
245: XCTAssertEqual(model.mock.value(of: .button(row: 1, 2)), AgentRunState.waitingApproval.feedbackValue)
```

**Sources/BCRCodexAdapter/CodexSessionStateMachine.swift**（适配器）

```text
6: case slotMissing(AgentSlotID)
8: case invalidTransition(slot: AgentSlotID, from: CodexTurnPhase, to: CodexTurnPhase)
60: private var slots: [AgentSlotID: CodexSlotRuntimeState]
62: public init(slotIDs: [AgentSlotID] = (1 ... 8).map { AgentSlotID($0) }) {
70: public func snapshot(slotID: AgentSlotID) -> CodexSlotRuntimeState? {
74: public func allStates() -> [AgentSlotID: CodexSlotRuntimeState] {
78: public func onThreadStart(slotID: AgentSlotID, threadID: String, at: Date = .now) throws {
100: public func onTurnStart(slotID: AgentSlotID, threadID: String, turnID: String, at: Date = .now) throws {
124: slotID: AgentSlotID,
171: public func cancelPendingStart(slotID: AgentSlotID, at now: Date = .now) throws {
180: public func onInterrupt(slotID: AgentSlotID, at: Date = .now) throws {
209: public func updateApprovalWait(slotID: AgentSlotID, threadID: String, turnID: String, waiting: Bool) {
248: public func bindThread(slotID: AgentSlotID, threadID: String, at: Date = .now) throws {
252: public func reset(slotID: AgentSlotID) throws {
259: private func findSlotID(for threadID: String) -> AgentSlotID? {
```

**Sources/BCRCodexAdapter/CodexSessionCoordinator.swift**（适配器）

```text
39: public let slotID: AgentSlotID
44: public init(id: CodexRequestID, slotID: AgentSlotID, detail: String, threadID: String, turnID: String) {
55: public let states: [AgentSlotID: CodexSlotRuntimeState]
74: private var threadBySlot: [AgentSlotID: String] = [:]
75: private var slotByThread: [String: AgentSlotID] = [:]
78: private var startIDs: [AgentSlotID: UUID] = [:]
80: private var interrupting: Set<AgentSlotID> = []
81: private var starting: Set<AgentSlotID> = []
152: for slot in (1 ... 8).map({ AgentSlotID($0) }) { try? await stateMachine.reset(slotID: slot) }
236: for slot in (1 ... 8).map({ AgentSlotID($0) }) { try? await stateMachine.reset(slotID: slot) }
241: public func startTurn(slotID: AgentSlotID, userPrompt: String, modelID: String, effortID: String? = nil,
325: public func requestInterrupt(slotID: AgentSlotID, startID: UUID?) async throws -> Bool {
334: public func interruptTurn(slotID: AgentSlotID) async throws {
339: private func interruptActiveTurn(slotID: AgentSlotID) async throws -> Bool {
414: public func sendApproval(requestID: String, slotID: AgentSlotID, visibleSlotID: AgentSlotID,
423: public func sendApproval(id: CodexRequestID, slotID: AgentSlotID, visibleSlotID: AgentSlotID,
```

**Sources/BCRSurfaceDomain/SurfaceConfiguration.swift**（基础合同/领域 target）

```text
203: case agentPrimaryAction(AgentSlotID)
215: case .agentPrimaryAction, .resetGroup, .switchPage, .runMacro: nil
223: case .agentPrimaryAction, .resetGroup, .stepParameter, .setParameter, .cycleParameter, .switchPage,
```

**Sources/BCRSurfaceDomain/SurfaceValidation.swift**（基础合同/领域 target）

```text
177: case let .agentPrimaryAction(slot):
```

**Sources/BCRSurfaceDomain/SurfaceEngine.swift**（基础合同/领域 target）

```text
28: case triggerAgent(AgentSlotID)
51: public private(set) var agentFeedback: [AgentSlotID: UInt8] = [:]
204: let current = Int(feedbackValue(for: control) ?? state(of: control).value)
244: public mutating func setAgentFeedback(_ slot: AgentSlotID, value: UInt8, at now: Date = .now) -> [SurfaceEffect] {
245: agentFeedback[slot] = min(value, 127)
246: return feedback(to: configuration.controls(targeting: .agentPrimaryAction(slot)), at: now)
315: let feedback = agentFeedback
321: agentFeedback = feedback
463: let expected = feedbackValue(for: control)
503: case let .agentPrimaryAction(slot):
506: effects.append(.triggerAgent(slot))
568: private func feedbackValue(for control: BCRControlID) -> UInt8? {
594: case let .agentPrimaryAction(slot):
595: return agentFeedback[slot] ?? 0
603: return feedbackValue(for: control).map(UInt16.init)
615: return feedbackValue(for: control).map { UInt16((Double($0) * 16383 / 127).rounded()) }
620: guard let value = feedbackValue(for: control) else {
```

B0 记录勘误：上文同步回调反馈测试的准确名称是 `SurfaceSessionTests.testSynchronousAgentFeedbackSurvivesHeldPressIncludingRunningToInterrupted`（`Tests/BCRAgentCoreTests/SurfaceSessionTests.swift:373`）；`testAgentTriggerAndFeedbackRunThroughSessionAndSurviveConfigurationReset`（同文件:325）另覆盖会话反馈与配置替换。以这两个准确名称为准。

## 2026-11-11 — B1 依赖与宿主适配

- 提交：`4f46925a33433073be8c32258da0f662d6f091e2`，`feat(agent): run shared Mock plugin through a transactional host`。接入共享包 A3 `1af4848`（本地源码）；生产清单固定 `https://github.com/NorthBoundWisdom/SurfacePlugins.git` 精确 `0.1.0`，本机被忽略的 `build.local.json` 设 `SURFACE_PLUGINS_PATH=../SurfacePlugins`；未提交本地路径、锁定文件或绝对路径。
- 新适配 target `BCRPluginHost`：`PluginRegistry` 先校验整批 plugin ID、合同版本、全部 surface 命名/重复 ID（含嵌套 namespace 碰撞）、索引声明，再在候选值中 `.start`，全部成功才提交；错误无半注册残留，不按插件名称分支。`BCRMockAgentHost` 为显式 Agent 组合根，`@MainActor` 持有值插件，以注入单调时钟驱动，不依赖窗口刷新。
- App 原每槽位 `mockTasks` / `Task.sleep` 时间线已删除；共享插件是 Mock 状态和时序来源。旧 App/Provider 类型、显示文案、日期输出仍是宿主模型，Codex 进程/审批/凭据路径未迁。语义指示由适配层逐值映射为 0/40/127/96/72/20/8，再走原 Session 反馈管线。
- 按监督 B-R1 修正：宿主逐条重放 `agent.updated`，同一时刻 0.58 prepare、0.60 waiting 分别发布；大跳不丢中间阶段和 LED 顺序。注册启动 update 对 Agent 只有初始 idle 指示，无参数请求；初始化 slots 后仍走原 `session.synchronize`。
- 按监督在制审查修正：失败初始化后命令显式 `requireMockHost`，UI 显示错误，MCP start/interrupt/stop-all 抛原有 `Agent 服务不可用` 错误，不静默成功；MCP 启动来源为 `.remote`（Mock 策略 anyOrigin，既有批准行为不变）。真实 Codex 的 device-origin 禁批代码和测试断言保留；stop-all 在 Codex 路径仍仅交给原 `codex.stopAll`，不额外中断单槽。
- 已获批准的合同变更请求已闭环：A 增加 `AgentPlugin.interrupt(_:at:) -> PluginUpdate`，waiting 不会误批准，其他槽不变。Contracts target API 没有修改。

检查：Swift **369** 全通过（B0 359；Core233、App96、ProviderDomain22、ProviderAdapter9、PluginHost9），Python 客户端 **6**、BuildWorkflow **55**（原54）全通过；19 target 边界、命令清单、全仓格式及新增文件 SwiftFormat、`git diff --check` 通过，无编译警告。`macos_workflow.py build` 已实测从 ignored local 配置获取依赖；新增 Python 测试覆盖 build/test 的本地覆盖、继承 shell 优先和环境完整恢复。原生双语1200×760启动及隔离 App 的两版 MCP smoke 通过（`build/mcp-integration/case-0mgb03h9`）。最终日志 `/tmp/bcr-b1-swift-verified.log`、`/tmp/bcr-b1-workflow-final.log`、`/tmp/bcr-b1-app-build-final.log`、`/tmp/bcr-b1-app-smoke-final.log`、`/tmp/bcr-b1-mcp-final.log`。

有意变化：按设计把累计 `Task.sleep` 延迟改为单调注入时间；主线程延迟时按序立即追赶所有到期阶段。七态、进度值、状态文案及 Mock 允许设备批准的策略不变。B0 既有断言未改；两项 App 测试 setup 从私有旧状态机改为真实插件输入/时钟。`.error` 没有 Mock 任务产生阶段，因此该分支测试仅发布 App error snapshot 后验证启动结果，不能称为真实插件从 error 出发；共享状态机完整转换矩阵由 A 覆盖。

未验证：硬件/C03/C05、真实执行器、人工 GUI 布局、Linux 宿主构建、远端 `0.1.0` 解析、XTouch 同源快照对比（本轮监督暂不改 XTouch）。未推送或打标签。B1 工作区提交后干净。

B2 预先裁定：监督已接受 D8 狭窄兼容例外，避免复制配置/引擎/Session 与破坏旧 enum pattern matching。旧 `ControlTarget.agentPrimaryAction` / `SurfaceEffect.triggerAgent` / `onTriggerAgent` 和无注入旧调用 fallback 只为兼容保留；生产 GUI/headless 注入 ConfigurationAdapter 的中性动作/指示绑定，storage 改为 IndicatorID，主路径走 triggerAction；旧反馈API移适配扩展。新磁盘/Provider schema不增加pluginAction字段，继续使用原配置representation。B2开始前此方案已向监督报告并书面获批。

## 2026-11-12 — B2 引擎中性动作/指示存储与兼容

- 提交：`a5ac412bd9dd97a943cd67311c8bffded2ec8c29`，`refactor(surface): route production actions through neutral plugin bindings`。B1已获监督审查通过后开始；B2使用书面 D8 例外。
- `SurfaceEngine` 仅按 `IndicatorID` 存反馈；`SurfacePluginBindings` 注入 `ControlTarget -> ActionReference/IndicatorID` 中性表；Engine/Session 新增通用动作效果与回调。`AgentBindingTranslation` 和旧 `setAgentFeedback` / `agentFeedback` facade 位于 `BCRConfigurationAdapter`。领域内无 agent namespace、状态映射表或槽位反馈storage，边界脚本对此增加拒绝规则并识别 selective import。
- 生产证明：`ConsoleViewModel` 创建 Session 时注入 `AgentBindingTranslation.bindings`、只接 `onTriggerAction`，Mock/Codex反馈写 `setIndicatorFeedback`；`ProviderService` 的 console Session 同样注入该表（该服务既有 includeAgent=false，仍不添加Agent工具或runtime）。新 `PluginSurfaceCompatibilityTests` 精确断言注入后 `.send(currentLED)` 在 `.triggerAction` 前且不产生 `.triggerAgent`，同步回调后的新LED保持到release，配置替换保留bindings/indicator快照。旧无注入测试原断言仍走legacy fallback。
- 明确兼容例外/边界：保留旧 `ControlTarget.agentPrimaryAction`、`SurfaceEffect.triggerAgent` 枚举case及 `onTriggerAgent`/无映射fallback，只为旧源码构造、pattern和旧配置可读性；不复制整套配置/引擎/会话。**新增 `SurfaceEffect.triggerAction` 意味着外部无default穷举旧case的switch需要增加新case**；不声称所有消费者零修改。监督已接受此语言限制。未增加新持久化target case；旧 JSON和Provider1.0 Schema逐字未变。
- 有意变化：`AgentSlotID(_:)` 为兼容保留非throw签名但不再 `precondition` 崩溃，保存raw值；新 `init(validating:)`、配置/解码和插件适配边界对越界给可见错误。插件调用0/9/Int.max原子失败、快照不变；旧decoder越界拒绝断言未改。该类型文档明确legacy-only。
- 检查全通过：Swift **374**（Core237、App96、ProviderDomain22、ProviderAdapter9、Host10；B1 369），Python客户端 **6**、BuildWorkflow **55**，19模块边界、全仓格式、命令和diff检查；无编译警告。原生App build、中英文1200×760 startup、隔离Mock两版MCP smoke通过（`build/mcp-integration/case-79u6lx45`）。
- Provider 1.0更强复验：当前debug产物打到 `build/plugin-migration/b2-provider-artifact`，只基于该自包含产物运行未修改的 `configs/verify_provider_blackbox.py`，**14组全部通过**，证据 `build/plugin-migration/b2-blackbox/summary.json`。日志 `/tmp/bcr-b2-swift.log`、`/tmp/bcr-b2-workflow.log`、`/tmp/bcr-b2-app-build.log`、`/tmp/bcr-b2-app-smoke.log`、`/tmp/bcr-b2-mcp.log`、`/tmp/bcr-b2-blackbox.log`；artifact manifest如实记dirty=true/起点B1，仅是本机验收非发布。
- 未验证：真实硬件/C03/C05与代次实机、真实执行器、人工GUI布局、远端解析、跨宿主同版本快照。C03/C05状态、预设和已学习映射未改，Provider工具名/Schema/错误/事件管线未改，14组黑盒作为软件证据。未推送/打标签；提交后工作区干净。无新合同请求。

## 2026-11-12 — B3 共享状态兼容与文档收敛

- 提交：`b5759dd9e221683cace9b1450f39563fb06efa5e`，`refactor(agent): share state types and document compatibility boundaries`。B2已获监督审查通过；B0/B1/B2/B3各一个本地提交，无push/tag/远端创建，当前工作区干净。
- `BCRAgentDomain.AgentRunState` 是共享 `AgentPlugin.AgentRunState` 的直接typealias。旧 `AgentSlot` 的name/statusText/Date/Codable、Date-based状态机签名及旧error保持compat-only投影；唯一转换允许表由共享 `AgentStateMachine.allows` 提供，删除本地转换switch。产品Mock不再持有/驱动这份compat状态机，唯一时序在共享AgentPlugin。新测试证明类型相同、全部49对allows相同、旧字段完整编码往返与错误/日期行为保持。
- `feedbackValue` 和BCR七值映射统一移到 `BCRConfigurationAdapter/BCRIndicatorPresentation.swift`；Core既有再导出继续暴露兼容属性。移除不再需要的 `SharedAgentTypes.swift` 临时桥。
- 文档/规则更新：AGENTS项目归属、独立共享仓库与禁止额外宿主clone关系、当前本地提交覆盖规则、依赖构建路径；ADR、README、ROADMAP、TODO、`TODO_DOMAIN_INTERFACES.md`同步当前实现与D1–D8/U状态。新 `docs/SHARED_PLUGINS.md`集中说明实际target图、时序变化、旧枚举兼容边界与远端/跨宿主未验收项。按监督补充修正 `docs/CONTROL_MAP.md` 中“Mock时间线在App”的旧说法，改为共享注入时间/MainActor宿主驱动/Session中性管线；没有改动任何物理映射、预设和实测记录。
- D8边界准确保留：旧case构造/pattern/旧方法可用，但外部无default穷举SurfaceEffect的switch须处理新增triggerAction；不声称全量消费者源码零修改。旧配置JSON/版本、Provider1.0工具/Schema/错误/事件行为保持。C03/C05未勾选及状态行已用脚本和HEAD逐字比较，未改变。
- 有意行为变化：B3无新增。前序B1按单调时间追赶阶段、B2越界旧slot不trap与checked边界、D8新enum case扩展的限制继续适用，提交和兼容文档均列明。

最终检查全部通过：Swift **376**（原始356，B0 359/B1 369/B2 374；Core239、App96、ProviderDomain22、ProviderAdapter9、Host10），Python客户端 **6**、BuildWorkflow **55**、19模块边界、命令清单、全仓格式/新增文件SwiftFormat、`git diff --check`；无编译警告。当前App原生构建、签名验证、中英文1200×760 startup，以及隔离App两版MCP smoke通过（`build/mcp-integration/case-5hxlzobi`）。B3当前debug自包含产物 `build/plugin-migration/b3-provider-artifact` 再次通过未改的14组Provider黑盒：`build/plugin-migration/b3-blackbox/summary.json`，manifest/summary如实为dirty=true、起点B2 `a5ac412`，不伪称正式发布。

日志：`/tmp/bcr-b3-swift.log`、`/tmp/bcr-b3-workflow.log`、`/tmp/bcr-b3-app-build.log`、`/tmp/bcr-b3-app-smoke.log`、`/tmp/bcr-b3-mcp.log`、`/tmp/bcr-b3-blackbox.log`。未重复安装工具链，所有开发仍在本工作区main，无分支/worktree/额外clone。

未验证与遗留：硬件未连接，C03/C05、真实控件/灯环/断插/代次实机、真实执行器、人工GUI布局均未验证；Linux/远端CI、计划git地址与0.1.0解析、XTouch同源同版本快照对比未验收。M0合同可用；BCR侧Agent完成，跨宿主M1尚未完成；M2/M3未启动。文档S1-5仍保留未勾选，区分已实现边界检查/已配置双平台CI与未执行Linux/CI。无新增合同请求；等待监督B3最终审查，如有必须项继续闭环。

### B3 最终审查闭环与远端基线勘误

监督已最终审查通过B3代码/兼容测试/14组黑盒，R3闭环。监督随后只读核实共享远端：仓库已存在，远端main仍为初始 `09191a9`，无tags；缺的是共享业务实现和0.1.0的推送/发布，不是等待建仓。此前B记录/旧工作区基线中“远端未创建/待建”的说法以本段为准。

按监督允许，仅改 `docs/SHARED_PLUGINS.md` 与 `TODO_DOMAIN_INTERFACES.md` 对远端状态的描述，未改代码；全仓format检查、`git diff --check`及提交钩子通过，未重复代码全套。B3自己的未推送提交已amend，**最终哈希改为 `529a128edc3288b0e8cc43d745c3ffd79874c979`**（取代上文b5759dd）。仍为一任务一提交；未push/tag/创建远端。BCR工作区干净。原376/6/55/19与App/Provider14组验证对应同一产品代码，继续有效。

## 2026-11-12 — B4 固定提交源码物化（新D2）

- 用户新轮授权全部计划，B4提交 `fe9a16a0ab33567a27eb3e13fe3627835771e772` (`build(deps): materialize locked plugin commits before Swift builds`)。只改BCR/追加本报告，没有push/tag/改外部source。
- 参考用户指定PCBAtlas工作区的remote/commit锁和source-root边界，仅只读参考；未复用其FreeCM实现。新 `configs/surface_plugins.lock.json` schemaVersion=1、HTTPS remote、完整40位revision；本任务先锁A3 `58f69afe5f4cb14943928b819f9f08c14469387d`。后续插件阶段再显式升级最终共同SHA。
- canonical `configs/surface_plugins_dependency.py` 仅Python stdlib+Git，API `ensure_dependency(root,environ=...,update=False,verify_only=False)->Path`，CLI ensure/verify/update。固定物化 `build/dependencies/SurfacePlugins`；staging独立Git fetch/checkout locked commit，不拷工作树未提交内容、不reset/clean源。marker在.git内；拒destination/父目录/.git/marker/元数据symlink、非manager缓存、dirty（含ignored）、HEAD/marker/lock不符；普通ensure拒错版本，显式update只替换干净owned旧缓存。POSIX文件共享/排他锁适用当前macOS/Linux；新提交完全就绪后原子rename，获取期间缓存被人改动会重新检查并保留原位置。
- 新 `SURFACE_PLUGINS_SOURCE` 仅获取源；旧PATH兼容仅获取、不同值冲突报错。本机ignored配置已迁SOURCE；编译绝不直用并列副本。helper有效缓存命中不联网；只读verify不mkdir/写Git index（GIT_OPTIONAL_LOCKS=0）。Package只声明固定build路径，并用本地Python只读verify防止directSwift绕过；manifest不fetch/联网。
- 全入口：macos_workflow build/test/package、setup、Provider package（含skip-build检查）、边界脚本及CI source-build job先ensure。FreeCM可选菜单与已有validator未动；默认构建/manager无FreeCM依赖。README/AGENTS/设计/ADR/共享插件文档按新D2对齐。
- 与C共享：helper/锁格式/同一测试文件已交付C复制，canonical helper SHA256 `a1ed748932ebf61ec2833466bdece524017007478d4f8b032da708a763e04fa0`，后续须保持两边字节相同。B4锁先A3，最终两宿主按A最终提交统一。

检查全部通过：Swift **376**（固定build目录源码；Core239/App96/ProviderDomain22/ProviderAdapter9/Host10）、Python客户端 **6**、BuildWorkflow **66**（原55+11真实Git manager tests），19模块边界/全仓格式/命令/diff。11项测试覆盖unpushed locked Git对象、dirty源不拷、legacy获取、offline cache/verify不改mtime、dirty含ignored拒绝、marker/HEAD/错lock、显式update、缺失commit原缓存不动、symlink/nonowned保护、并发初始化、获取期间人工修改保护。实际在本物化缓存暂改Package.swift后直接 `swift package dump-package` 被dirty拒绝，finally恢复原字节并verify成功；另实际manifest干净解析通过。

原生App build/签名、双语1200×760 startup、隔离Mock两版MCP smoke通过（`build/mcp-integration/case-2lzp23on`）；Provider打包入口以当前固定缓存成功生成 `build/plugin-migration/b4-provider-artifact`（未冒称本阶段又跑14组黑盒）。日志 `/tmp/bcr-b4-swift-final.log`、`/tmp/bcr-b4-workflow-final.log`、`/tmp/bcr-b4-manager-tests.log`（该早期日志10项；最终66含11项）、`/tmp/bcr-b4-app-build.log`、`/tmp/bcr-b4-app-smoke.log`、`/tmp/bcr-b4-mcp.log`、`/tmp/bcr-b4-package.log`。

有意行为变化：依赖策略从SwiftPM git/tag或直接本地路径编译改为JSON锁+Git物化固定build目录；错版本需要显式update，脏缓存失败可见；直接Swift先ensure。产品状态/Provider工具/硬件反馈语义未改。未验证远端尚未推送SHA获取、GitHub CI、Windows管理器（当前POSIX）、真实硬件/C03/C05/执行器/人工GUI；Linux最终固定SHA由监督另用Docker验证。后续B5开始接A4/A5/A6，宿主为新grant注入opaque UUID，A7共享远程绑定必须与旧typed API共用唯一状态，不复制shadow。

### B5 在制合同请求（2026-11-12）

共享AckermannModel的字段为public let但无public init；旧宿主自定义Codable模型需要typed构造对应shared model。已向监督请求A新增id+7个Double的参数化public initializer，避免只能用reference或JSON来回桥接；RobotModel字段可var复制不阻塞，建议同样补typed init。未在宿主扩展或复制合同以绕过。B5当前锁edb2163636ee5ac5c2490ea9c12afd99ea880e0f真实Git物化；后续B6/B7再升A最终SHA。

## 2026-11-12 — B5 机器人/底盘/控制权共享核心

- 提交 `77eb2fde0e53438642f44cd1f7ade42ca9722e3a`，`refactor(simulation): run shared robot and chassis through legacy facades`。B4已review放行。锁定be63ff63228e02d73c2cb3e1f5a3cf46cc75842b，真实Git获取后从固定build缓存编译；B6/B7再升已批准诊断后继570bcdd，避免无关共享变动重启B5检查。
- 删除本地DeviceControl状态机、机器人FK/轨迹积分与Ackermann积分，实现委托共享SimulationContracts/RobotPlugin/ChassisPlugin。旧领域保留typed facade、模型字段兼容投影与稳定reason->原错误文案映射，无第二套业务算法。Proof/Grant/Metadata/ProviderSource及actual/snapshot/trace DTO直接alias共享同形类型，旧Provider JSON字段/nullable编码不变。
- 每个新legacy wrapper由host UUID作为实例namespace，每grant在host生成fresh opaque UUID，core不随机，token不进snapshot。新建wrapper显式.start，注入已有plugin不隐式启动。旧typed普通写共用acceptsWrites；生命周期stop/pending-stop拒新写，advanceSimulation仍完成制动且不复活，受控motion stop保持原义。ProviderApplication本阶段仍持wrapper，B7会将其唯一value移同一RemoteRegistry并用临时get/mutate/eventreplace，不建shadow。
- 合同请求闭环：A已给RobotModel/AckermannModel全字段public init（1bc0100及后继），host不再用JSON往返或仅reference构造来丢掉自定义参数；新测试证明自定义模型字段完全传递。B6 Decision.parameterID请求另由监督批准并由A570bcdd实现，不混入本B5任务。
- 有意变化：generation仍是opaque字符串，但外形由旧bare UUID变为host UUID namespace+shared代次counter，消费方不可依赖旧外形。新plugin生命周期stop可见地阻止旧typed写（`stopped`），只影响显式生命周期停用后的新边界；原Provider1.0普通调用/errors/fields/events保持。S4-1/S4-2标实现完成，其余registry/output/examples/跨宿主验收尚未全部完成。

最终检查通过：Swift **380**（原376+4；Core239/App96/ProviderDomain26/ProviderAdapter9/Host10）、Python客户端 **6**、BuildWorkflow **66**、19模块边界、全仓格式/新增SwiftFormat、命令/diff；无新编译警告。4新增聚焦测试覆盖同一shared value、UUID token/跨实例proof隔离/无token快照、旧code+完整message、自定义模型字段，以及生命周期stop后旧typed拒写/制动完成不重启。所有原测试断言保持。

最终native build、签名、中英文1200×760 startup和隔离App两版MCP smoke通过（`build/mcp-integration/case-mreghc3h`）。当前最终自包含debug产物 `build/plugin-migration/b5-final-artifact` 跑未修改的Provider1.0黑盒 **14组全部通过**，证据 `build/plugin-migration/b5-final-blackbox/summary.json`（dirty=true、源起点B4，准确非发布）。日志 `/tmp/bcr-b5-swift-frozen.log`、`/tmp/bcr-b5-workflow-final.log`、`/tmp/bcr-b5-app-final.log`、`/tmp/bcr-b5-startup-final.log`、`/tmp/bcr-b5-mcp-final.log`、`/tmp/bcr-b5-blackbox-final.log`。

未验证：硬件/C03/C05、真实执行器、人工GUI、Linux/远端锁SHA/CI；硬件路径/预设/已学习映射与C03/C05状态未动。未push/tag，提交后工作区干净。后续继续B6输出/示例、B7单runtime注册/统一surface_工具；原Provider1.0必须再次过黑盒。

## 2026-11-12 — B6 输出/安全门/示例参数共享

- 提交 `b5cb6299135863459843b6d55257f22aa3eedfe8`，`refactor(output): share safety codecs and example parameter data`。锁升最终已批准 `abc51e8db3cda36288954603679fa48b075298e3`，manager显式update、从固定build目录编译（含570诊断字段及两新trace对象schema后继；旧trace不改）。
- BCROutputDomain不再保留第二套门禁、OSC编码/解析或JSON session/epoch/sequence策略，改薄adapter；Date、默认/bcr地址、本地化和UUID session生成在host。MotionSafetyGate facade只持一个shared ParameterOutputPlugin；B7再将该唯一值置于共同registry。共享参数数据取自ExampleParameterSets，host保留九个旧名称/分组/范围/默认值/保护和控件布局，LegacyExampleProtection也取共享数据。
- JSONValue原实现与共享逐字一致，现alias共享同形类型；ParameterID alias共享单字符串合同，并在host扩展原unlabeled init、Comparable/description。仅scoped symbol再导出维持公共默认enum参数调用（不是导出所有产品的新总入口）；新public默认参数fixture证明旧Core用户不需新增实现模块import。边界脚本识别scoped及@_exported import。
- 合同请求闭环：A570的MotionSafetyDecision.parameterID及public init，011/012/013填实际limit.id，host据此恢复原精确诊断文案；没有在host重新校验门禁。其余decision为nil，reasonKey及new remote schema未扩大。
- 有意更保守变化：心跳间隔达到期限立即撤销武装，即使新鲜heartbeat早于下一次evaluate到达，也须真实off/on重武装；回退/非有限时间给可见clockError（含双语新提示）。旧包/配置/Provider1.0不变。当前legacy Date投影到reference-seconds，B7注入共同owner时必须把trusted sample/heartbeat/evaluate/remote disable统一到runtime单调域，保留样本原age，不把迟到callback戳成新鲜。

检查全通过：Swift **384**（Core243/App96/ProviderDomain26/ProviderAdapter9/Host10；原380+4），Python客户端 **6**、BuildWorkflow **66**、19边界、全仓格式/新增SwiftFormat、命令/diff；无新警告。四新测试覆盖三个完整含ID诊断、late-heartbeat off/on安全缺口、回退心跳可见失败/public默认参数兼容，以及九参数全部元数据/保护旧值。原断言不删不放宽。

原生构建、签名、中英文1200×760 startup、隔离App两版MCP smoke通过（`build/mcp-integration/case-nweqthug`）；当前自包含Provider artifact `build/plugin-migration/b6-artifact` 未改黑盒 **14组通过**，证据 `build/plugin-migration/b6-blackbox/summary.json`（dirty=true、起点B5，准确非发布）。日志 `/tmp/bcr-b6-swift.log`、`/tmp/bcr-b6-workflow.log`、`/tmp/bcr-b6-app-build.log`、`/tmp/bcr-b6-startup.log`、`/tmp/bcr-b6-mcp.log`、`/tmp/bcr-b6-blackbox.log`。

未验证真实硬件/C03/C05/执行器/人工GUI、远端SHA/CI；Linux由root独立处理，未把本机macOS冒充Linux。C03/C05状态、预设/映射未动。S4-4/S4-5实现标完成，单runtime注册/跨宿主/全部M2/M3仍待B7。未push/tag，提交后BCR干净。B7方案已获监督批准：一宿主一个纯MainActor runtime/RemoteRegistry/epoch/clock，GUI/旧Provider/输出/MockHost全部注入，同一typed value get-mutate-eventreplace，严格scope与raw shared-object tools，不保留shadow状态。

## 2026-11-12 — B7 / M3 / S6 最终软件收敛

- 最终提交 **`ef20eb5e405079d80c06d93b11cd4f03ef19da59`**，`feat(plugins): unify canonical runtime and shared remote tools`。B6已review放行；B7全部code/QA反馈已闭环，无push/tag。提交后BCR工作区干净。
- 每宿主一个 `BCRPluginRuntime` / `RemoteRegistry` / epoch /可信clock。ProviderApplication、MockHost、OutputController注入同一owner；旧API临时get typed binding、修改、带time/event原子replace，无永久shadow。Provider按注册route closure推进/撤权/故障，不再switch domain。临时独立PluginRegistry及孤立文案删掉，原4个注册测试以相同语义迁canonical owner，未降测试数；standalone adapter测试可自建owner，GUI必须共用。
- 新 `surface_`工具直接取A各binding的input/outputSchema、严格解析和raw object结果；text JSON与structuredContent同对象，失败RemoteFailure{code,fields}。旧工具原data envelope/errors/schema/序列保持。两个新trace返回{samples:[...]}以支持2025/2026；旧trace不动。按显式装配发现/动态同步新组，headless仍includeAgent=false。MCP角色、写限额、simulation-admin/reset及manual-clock advance边界覆盖新旧入口；output enable context始终默认拒，entropy只由host UUID提供。
- Agent默认localOrigins，保硬件/UI Mock批准、拒remote批准；Codex backend选中时Mock停用，真实审批原详情/呈现/独立确认不改。GUI新API直接更新同一Core和LED/slots；旧UI动作也能立即从new snapshot读出，不走第二套业务值。
- X3：B的`testSameReferenceSequenceAsTheOtherHostMatchesSharedRegistryAndRemoteApprovalRejection`使用与C相同序列（start0、remote primary1、advance1.45/2/3.7、remote primary4拒绝），每步PluginSnapshot、返回payload和完整journal与独立共享RemoteRegistry相符；拒绝不改状态。最终双方固定SHA相同，不需要宿主互相源码依赖。

### 必修/有意变化闭环

- **R2-11**：正常到t=1后连续.5/.6/.7/NaN/.8不再进入普通advance/assert。runtime普通writes严格拒坏时间；只有可信关闭/撤权/fault用最后可信时间，journal有regressed/nonfinite诊断。Provider fault直接经共享simulator的安全故障操作，不被已stopped plugin普通写门禁挡住，control真实撤销、fault可见；恢复1.1才继续时间，fault/权限不自动恢复。新同实例用例覆盖持续坏clock、NaN后低值、stopped route和普通reset拒绝。
- **统一输出时间域**：legacy transport继续Date RTT，进入canonical gate的heartbeat/actual按连接anchor映射到runtime单调域，保留原排队age（anchor先取monotonic再wall，偏差只保守）；evaluate/remote disable用同一域。测试legacy可信HB+actual先ready、new disable正常disabled而非clockError、poll不复活、实际off/on恢复，以及延迟HB不会戳成fresh。UI最后观察enable边沿是host参数映射，不是第二套gate。
- **R2-12 / D13**：controller两处构造仅OSC.float32，JSON/websocket/rosbridge.double；JSON限位不无故要求Float有限范围。首次/重seed nonrepresentable actual用共享新reason+parameterID呈现双语off/on诊断，不epsilon、不重写actual。三新增App真实codec路径：OSC Double0.1 seed拒发且actual仍0.1；JSON Double0.1启用并JSON编码/解码仍精确0.1；真实Float输入可以OSC编码且wire值不越soft limit。Root已审查共享649核心并跑87测试。
- 新remote disable的latched request不能被每周期旧enable=true覆盖，只在真实软件/硬件enable参数off/on边沿重武装。新raw envelope仅影响新tools；旧Provider1.0 Schema两个副本git diff为空。D8旧enum构造/pattern/method与无注入legacy fallback保留，穷举switch需triggerAction case的既定限制继续明确。
- scope：仅device-control许可不能获得simulation advance/reset；realtime模式不能靠new advance绕过manual限制；读仍可用，output enable不能从payload伪造。缺失/非string/未知route按共享unsupported，合法route字段仍由共享严格解析；Int.max proof sequence通过原值、不经Double损失。

### 最终检查与证据

- Swift **396** 全通过、无编译警告：Core243、App102、ProviderDomain26、ProviderAdapter14、PluginHost11（本轮原始356，第二轮起点376，B5 380/B6 384）。所有旧硬件/反馈/审批断言保留，注册断言迁移而非放宽。
- Python客户端 **6**、BuildWorkflow **66**（含canonical真实Git manager11）、**20** target/import/pure边界、命令清单、全仓format/15个改动或新增Swift显式SwiftFormat、`git diff --check`与提交钩子通过。
- Native App构建/签名与1200×760中英文startup通过；隔离App标准旧MCP smoke两版与new-tool HTTP探针两版均通过（8个共享tools，`build/mcp-integration/case-i2wmttf2`）。
- 自包含debug发布候选 `build/plugin-migration/b7-artifact` 原样运行未修改Provider1.0黑盒 **14组通过**：`build/plugin-migration/b7-blackbox/summary.json`，manifest如实dirty=true/source起点B6，不冒称已正式发布。
- 同一自包含headless artifact，独立临时cwd、no-console、manual、两参考sim与显式control/admin权限，现代/2025两版新工具HTTP验收通过（24个共享tools）。`tools/verify_shared_plugins.py`不导入任何产品/Swift内部模块，仅stdlib HTTP/独立Schema验证；核对raw text==structuredContent、所有new output object-root、两模拟器initialize/acquire/enable/move或drive/advance/stop/trace、opaque token不进snapshot、output enable拒和真实逐条分页。
- 分页用最后实际event.sequence，latestSequence仅高水位；gap先快照再重锚。probe故意在新anchor后写3条安全动作、limit1逐页取全，防漏页。不重放有副作用命令。
- 锁、两宿主canonical helper字节、BCR实际cache HEAD已对齐 **`649a7066d372c6f2a978f9126f3ed175858bf3f7`**；C最终 **`0b40a25a872d60e40c7f68c54d6051c5f43a98e3`** 已由root审查，154 Swift/25 workflow/clean Debug/Release/ZIP/DMG/startup证据在C记录。Root独立官方Swift6.0.3 Linux/aarch64最终共享 **87**+boundary、XTouch Core78+L10n3=**81**、manager **11**通过，networknone/archive/独立buildpath；结构化证据 `SurfacePlugins/build/review-linux/results/validation-summary.json`。
- C03/C05复验行及checkbox用脚本与B6 HEAD逐字比较不变；Provider1.0 canonical/bundled Schema未变，preset/学习映射未碰。

日志：`/tmp/bcr-b7-precision.log`（最终396）、`/tmp/bcr-b7-workflow.log`、`/tmp/bcr-b7-client.log`、`/tmp/bcr-b7-app-build.log`、`/tmp/bcr-b7-startup.log`、`/tmp/bcr-b7-native-shared.log`、`/tmp/bcr-b7-headless-shared.log`、`/tmp/bcr-b7-blackbox.log`。较早test-only修正：MCP权限切read-only会按原规则合法撤权并追加事件，read-only journal断言已将baseline放在该权限变更之后，另单独保留失败calls前后不变断言；不是忽略或放宽业务断言。

### 收敛结论与未验边界

M1/M2/M3软件与S6源码清理/发布准备/引擎评估完成；更多引擎共享当前不值得，Quick Learn/echo/NRPN/反馈调度与触摸/召回/层/电机代次保护差异继续各宿主维护。设计baseline、AGENTS、ADR、README/ROADMAP/TODO、网络与新远程工具文档已按D1–D13/U状态同步。

**未执行/未声称**：push/tag/远端实际发布、尚未推送SHA的HTTPS获取、GitHub远端CI、真实硬件/C03/C05/断插/灯环、真实执行器、人工鼠标GUI布局。Root Docker/Linux不等同远端CI；startup/codec仿真不等同实机。全部提交本地，B7后工作区干净，等待最终review hash/状态核对；有必须项则继续闭环。

### B7 最终审查与纯文档勘误（最终哈希）

监督已最终review ef20eb5的代码/QA/hash/static checks通过，三仓main且干净、20边界、旧Provider双Schema相对起点无diff。只要求两句文档准确性修正：设计第3节XTouch生产触发为ActionReference（旧agent(Int)仅兼容），S3-2为旧v1原shape/新保护字段按D12用v2且仍拒BCR文件。只改这两句，format/diff/钩子通过，没有重跑或扩展代码测试。

按监督允许amend本人的未推送B7，**最终提交为 `19455b4815dfeef465c550482c2701229ee887bd`**，取代上文ef20eb5；产品代码完全相同，396/6/66/20、native/两协议新工具HTTP和14组Provider证据继续有效。仍一任务一提交，未push/tag，工作区干净。共享649/C最终0b40a25的锁与源代码均未因本勘误变化。

## 2026-11-12 — B8 发布前审查 P2-4：关闭输出时的启动误报

- 提交 `PLACEHOLDER_B8`（以紧接本段勘误哈希为准），`fix(output): defer inactive limit errors until explicit start`。起点19455b4干净；只改BCR与本追加报告，不push/tag，不发布。
- 已用三项新测试在旧代码复现：empty、only-toggle都误报安全门非空限位错误，disabled保存坏limits误报限位数值错误；真实decode失败原来可见且继续保留。before输出 `/tmp/bcr-review-p24-before.log`，3项测试含3个错误断言，非假设。
- 构造时仅有效配置可预备discoverable policy；已关闭/未配置的gate验证失败不制造新error、不安装dummy、不改保存的limits，等显式start完整校验并报告。只捕获已知MotionSafetyError验证失败；意外runtime错误与真实设置读取/解码错误仍立即可见。
- 检查：Swift **399**（原396+3；Core243/App105/ProviderDomain26/ProviderAdapter14/Host11），Python客户端 **6**、BuildWorkflow **66**、20边界、命令/全仓format/diff/提交钩子全过，无新警告。原生build/签名、中英文1200×760 startup通过。证据 `/tmp/bcr-b8-swift.log`、`/tmp/bcr-b8-workflow.log`、`/tmp/bcr-b8-client.log`、`/tmp/bcr-b8-build.log`、`/tmp/bcr-b8-startup.log`。
- 有意修正：恢复输出inactive启动不误报的语义，空/无连续参数的合法控制台无需配置输出；显式start仍报错。已同步NETWORK_OUTPUT。原396断言未放宽。
- 本阶段不为无关模拟/协议重复旧14/新HTTP artifact验收；P1事件与P3接收时间相关整改全部完成后按用户要求重跑原脚本并更新native/newtools证据。硬件/C03/C05/执行器/人工GUI/远端CI未验，U1发布暂停。

B8精确提交哈希：`84e9e94892202c0fe7a86f55021fb85eefc829b5`，取代上一段PLACEHOLDER_B8；报告只追加，未改写历史。

## 2026-11-12 — B9 发布前 P1事件节流 / P2-3 IDs / P3-1整数语义

- 提交 `bec66e7554a7e533ad70833aae51d69c70b6abec`，`fix(events): keep periodic bookkeeping out of shared journal`；锁并真实Git物化已review的 `add3c2404e4d2dbe3f9d0861bbda01c013018669`。B8已独立完成，B9提交后BCR干净。无push/tag，U1暂停不发布。
- Runtime显式`event:nil`仍提交同一canonical value和独立写clock，既不JSON encode event也不广播observer；handle仅在通用snapshot或update.events真实变化时通知。失败不提交/不广播，不借静默绕过时间Fence。
- Provider每20ms typed advance后调用共享`plugin.simulationEvent(at:)`，按其optional event提交；没有复制phase/control/actual过滤。命令/故障仍显式即时event，并先同步同一policy baseline，防下一idle重复critical；坏clock safety路径使用safetyTimestamp更新policy，未破坏B7故障撤权。
- Output HB/actual仅静默记账；evaluate比较core status/reasonKey+parameterID/limited，变化才记录。连续outputs/actual/frames和UI投影仍每周期更新。configure/connect/peer/fault/command事件保留。shared默认1024，idle0/持续motion默认每实例<=4Hz加critical/commands；文档明确速率/预期窗口，不只放大容量掩盖flood。
- B四默认ID改用A binding constants，字面值不变，旧Provider device_id不动。旧v1 proof/输入delta/游标路径显式roundedIntValue保历史语义；新Agent事件/静态schema元数据用exact helper，不将旧wire偷偷变精确。A maxCatchup2sec/PluginError边界/token bounded修改随pin进入，B自有旧Provider catchup/fault逻辑仍保留。
- 四个新增回归：①两sim initialized idle 20ms **10,000 tick** shared journal/observer完全不增加、早期Agent/命令/fault仍在；旧Provider每设备revision+10000、time+200s、trace仍512且dropped>9000、legacy devices SSE+10000。②output ready每tick真实HB+actual **10,000 tick** journal不增、outputs/actual/frames持续更新、早期Agent/安全fault保留。③motion连续state/time更新，事件<=4Hz+critical终态即时、下一idle不重复。④silent时钟Fence、回退/坏JSON事件失败原子、失败不提前推进写clock、observer0。
- Date-only长稳态fixture使用与旧facade完全同一epoch换算，避免两个独立浮点时钟的合成漂移；这不是放宽freshness。production真实mono receipt/墙钟跳变/排队age由B10单独实现验证。此前旧代码确实会刷日志，新增测试不放宽原399断言。

检查：Swift **403**全过（Core243/App106/ProviderDomain26/ProviderAdapter17/Host11），Python客户端 **6**、BuildWorkflow **66**、20边界/命令/format/diff/钩子通过，无警告；App build/签名/中英1200×760 startup通过。日志 `/tmp/bcr-b9-swift.log`、`/tmp/bcr-b9-focused-fixed.log`、`/tmp/bcr-b9-workflow.log`、`/tmp/bcr-b9-client.log`、`/tmp/bcr-b9-build.log`、`/tmp/bcr-b9-startup.log`。初次边界检查遗漏ProviderApplication新增显式PluginEvent import允许项，补Package与边界直接依赖后20通过；没有放宽业务边界。

有意remote事件语义修正：shared不再承担20ms记账流，而提供有意义变化通知/采样；旧Provider1.0计数/time/trace/SSE语义不变。最终P1/P3整改完成后统一再跑原14黑盒及新HTTP/native实际证据。C03/C05/真实硬件/执行器/人工GUI/远端CI未验证，旧保护状态未改。B10按root批准的最小范围开始实际IO处mono采时与有界handoff，保留Date fixture兼容，不刷新旧样本age。

## 2026-11-12 — B10 发布前 P3-5：真实IO单调接收时刻与有界交接（最终冻结）

- 最终代码提交 **`7546e5b950cf96a23d441818359dd6adf0715bd0`**，`fix(output): capture monotonic receipt time before bounded actor delivery`。B8 `84e9e94`、B9 `bec66e7`分别独立提交并已review；B10工作区测试通过后先commit，再从clean HEAD实际生成最终native/Provider证据。三项均本地提交，无push/tag/发布。
- 最小App内部可选`MonotonicOutputTransport`通道，public Date-based ParameterSource/旧fixture facade不改。生产Controller动态识别能力、只消费Mono一次；legacy HB/samples/peerReset全部guard避免同时Date+Mono重复提交（root R3-02闭环）。生产gate直接Shared Double，不经真实Date→anchor绕回。
- OSC沿已有NW串行queue真实收包处先采systemUptime，消息与receipt一起进bufferingOldest64再交MainActor；pending heartbeat/echo RTT全部Double Mono。WS/rosbridge改连续detached reader，URLSession.receive完成即采Mono，再有界handoff；shared JSONParameterLink直接Double uptime，不等待MainActor恢复才给样本盖fresh时间。生产ping cadence同样Mono，wall仅审计/Date兼容。
- Router带generation fence透传Mono，Controller只消费一套；legacy-only injected transport仍用原Date自有域。WS incoming capacity独立默认64，不改变原outgoing queueLimit=1夹具语义；满队列可见drop+failure并关闭连接，无owner stop也关闭。已缓冲元素可先drain，但携带旧采收时刻，绝不重新盖时间，旧数据失鲜仍停帧。
- 五项新增真实/兼容回归：①UDP/OSC前后±小时wall跳变仍ready；②真实RFC6455 WebSocket/rosbridge同样跨wall跳变，Mono ping/RTT与gate正常；③peer stdout PING marker证明请求已发，80ms后reply期间同步阻塞MainActor650ms，IO捕获时刻恢复后age>300ms、HB过期且旧actual丢弃；④两种真实loopback burst到4包buffer溢出，drop/failure/connection关闭（不依赖owner）；⑤dual-callback fake同时给合法Mono和错误未来Date，仅Mono入gate且不污染actual/peer状态。wire、session/epoch/序号验证未改。

### 最终检查

- Swift **408** 全通过（Core243/App111/ProviderDomain26/ProviderAdapter17/PluginHost11；原396断言保留，B8+3/B9+4/B10+5）。日志 `/tmp/bcr-b10-swift.log`，无warnings。定向五项3.824s证据 `/tmp/bcr-b10-loopback.log`。
- Python客户端 **6**、BuildWorkflow **66**、20边界、命令清单、全仓format/改动SwiftFormat、fixture Ruff/py_compile、diff/钩子全过。日志 `/tmp/bcr-b10-workflow.log`、`/tmp/bcr-b10-client.log`。未为收尾重新安装主机工具链。
- 从**clean 7546e5b HEAD**运行最终native build/签名/1200×760中英startup，标准旧MCP两版+新8个工具现代/2025 HTTP Schema/raw/authority/paging全过，隔离实例 `build/mcp-integration/case-7gn55mla`。日志 `/tmp/bcr-b10-native-build.log`、`/tmp/bcr-b10-native-startup.log`、`/tmp/bcr-b10-native-shared.log`。App Info本来没有source字段，未为补metadata修改产品；构建时Git clean且HEAD7546，App executable SHA256 `511c5372181d9c3ce49875da1046c9f35639e0d61dbdc3bc3bf1e4ba5341052b`。
- 当前自包含Provider debug产物 **`build/plugin-review/b10-artifact/manifest.json`** 明确`source_commit=7546e5b950cf96a23d441818359dd6adf0715bd0`、`dirty=false`，不是dirty候选或起点归属。Provider binary SHA256 **`9ad9a9bdf605fae3ccc4664783b70caf3f572ef4d260c53c8bb51e4aa32d6edb`**；Root独立核对25文件hash全一致。
- 未改的原Provider1.0脚本**14组全PASS**：`build/plugin-review/b10-blackbox/summary.json` / `/tmp/bcr-b10-blackbox.log`。同一clean artifact在独立临时cwd、no-console/manual/两参考sim+显式权限下，新24个工具两协议HTTP Schema/raw/控制/trace/authority/paging全过，`/tmp/bcr-b10-headless-shared.log`（stderr独立保留）。仅参考simulation、无真实执行器。
- 两宿主JSON锁与实际cache同为已review **`add3c2404e4d2dbe3f9d0861bbda01c013018669`**；canonical manager/11fixtures逐字相同。Root最终只读核对main/clean、Provider双Schema相对25cb无diff、C03/C05checkbox与状态原样、C硬件清单与preset/map本轮不动。Root独立Linux shared103 / C84 / manager11最终通过，C完整161 Swift/25 workflow与最终native证据见C/REVIEW，不冒称BGUI跑Linux。

### 有意变化、审查闭环和边界

P1周期记账静默+motion采样、P2-4inactive误报修复、P2-3统一默认ID constants、P3-1显式legacy rounded与新exact、P3-5生产Mono receipt/cadence/RTT均闭环。B Provider1.0 revision/time/trace/旧SSE语义和wire保留，JSON包与OSC地址/消息未改，不把wall跳变变成生产新鲜度故障；真正bad Mono依然fail closed。idle/ready万tick保留早期Agent/command/fault且UI数值持续更新、失败原子验证在B9。文档已更新采收时域/缓冲/预期事件率与未发布状态。

Root已逐diff审查生产4files+channel、5项真实tests及最终验收日志通过，所有QA足够；本报告后冻结，不扩大或重复检查。**未执行**真实硬件/C03/C05/断插/灯环/真实执行器/人工GUI、远端锁SHA获取、远端CI、push/tag/正式发布。发布U1因本轮review仍暂停，需用户后续授权；不因完成软件整改擅自发布。最终BCR main工作区干净。

## 2026-11-12 · S1-B0 模拟边界行为锁定

- 起点 `812e749` clean（产品基线 `edfb01e`，保留 build/seed/Config 编译及启动读回），提交 `7705615`：只新增 3 条 Provider 1.0 回归，无产品行为变化。
- 锁定 parameterWrite/deviceControl 双许可、hardware 与伪造 source 拒绝、action/read-only 参数拒绝、两个 Provider 的参数/输入 epoch/事件库存隔离。旧 Mock 输入不绕过 protected；新演练将用独立普通参数与显式 simulation profile。
- 当前完整 Swift XCTest 422（26 domain + 20 adapter + 11 plugin + 250 core + 115 App）通过；定向 ProviderModuleTests 12 通过。Python SDK6、BuildWorkflow69、20模块边界、命令清单、全仓format、diff检查通过。日志 `BCR2000Dev/build/business-baseline-tests.log`。未连接硬件、未重跑原生/14组黑盒（本任务只测试，后续新产品交付时执行）。
- 盘点已交监督：旧 console_events/console_mock_input 是 BCR 专属 Provider1.0 库存/坐标；新通用 surface_control_* 使用独立合同与库存，不能把 agent/mock 事件伪造为 hardware。SDK旧 call/data envelope 与 artifact manifest/hash 保持；新增 raw 合同客户端并列。
- 外部 Pipe 只读。正式 ConsoleEvents 即使 allow_mock_observation 仍仅 hardware/hardware 产生动作，不宣称已有真实软件闭环；监督批准以现成 taskless-controller-trial-v1 的真实平台编排接口做隔离模拟演练，范围不包含 Worker/焊接执行。

## 2026-11-12 · S1/S2/S3 BCR 公开软件 Surface 模拟与独立交付

### 提交、边界与有意行为

- 本地提交 `fda22cebd28d8b70b4fab46e99419c1cb4964292` 实现可选 Surface Control 1.0、BCR Mock profile/可信输入观察/显示反馈、通用 stdlib SDK 和公开交付；`c027618daab5550af4de48514641dd1eeba0f53a` 加真实网络故障验收并给每个 taskless trial 唯一名称；最终产品后继 **`214bc5ea36f65c6f8d908cdd0d11c8c768d7c0cc`** 修复默认安装的旧 Unicode 参数 ID 兼容。三项均 main 本地提交，无 push/tag/Release。
- 共享锁与实际 `build/seed/SurfacePlugins` 均为 **`53f20869d64491d841b50213452e93cd6c1eccb4`**，通过受管 Git update 物化，SwiftPM 不编译相邻共享源码。151→53 只改共享边界脚本，产品 Sources/Package 同树。
- 新合同 **显式 opt-in**：Provider 普通启动与 GUI 默认不安装新工具，不给旧配置增加 ASCII ID 约束。CLI 只有 `--simulation-profile` / `--surface-instance-id` / 明确 surface 权限才启用。新增合法 `joint/轴` 回归先稳定复现 `invalid_profile` 再修复；`build/business-legacy-optin-red.log` 是修复前失败证据，不冒称通过。
- 显式 simulation profile 使用普通 `simulation.arm/start/pause/cancel` 输入与 `simulation.state/progress/link` 显示映射；业务含义仍在消费侧。输入、反馈、reset 分别授权，默认关闭；不绕 `agentWritable` / `externallyProtected`，不触硬件、学习映射与设备预设。
- 可信 Mock 输入与 display feedback 分储，bootstrap seed 不生成操作。新 journal 独立于 Provider1.0 与业务插件 journal；CAS 防重放，重复同值为 ignored/no_change 且消费序列，不续旧意图期限。feedback 经现有 effect/session 路径，既不写命令参数，也不供应 actual/心跳，不触发动作。切页、配置、映射、赋值与来源变化撤销显示 overlay 和旧 epoch；既有 indicator 业务反馈不被清掉。BCR `blink` 语义呈现静态 raw96，不宣称物理闪烁。
- 通用 `surface_control` SDK 独立于 `bcr_provider`，默认 2025 initialize/initialized，返回 session 才携带；同时支持 2026 stateless。来源/完整身份/序列/CAS/时间水位/事件类型严格校验，丢流、gap、未知页、verify 失败永久撤销 cursor，不自动重新绑定或重试 mutation。旧 Provider1.0 Schema/SDK/wire 没有修改。

### 当前软件验证

- 最终源码完整 Swift **432**（26 domain + 30 adapter + 11 plugin + 250 core + 115 App），无失败、新警告；`build/business-optin-tests.log`。包括新 8 条 Surface 聚焦测试、1 条真实 40-step fixture runner、Unicode 回归与 S1-B0 旧边界锁定。
- 共享中性 fixture **4 场景/40 steps** 驱动真实 BCR Mock/SurfaceSession/adapter，非假 engine；种子/4输入/3反馈/CAS/重放/重置/坏编码/NaN/坏时钟/gap4/独立实例均过。最终 clean HEAD 定向重跑写 `build/surface-scenario-report.json`，包含 fixture SHA、source/shared、角色与逐步 pass；范围为 inprocess，不冒称网络或真实硬件。
- 通用 SDK/例程 **18** Python 测试（含旧 SDK6；重复 output 零 mutation、verify 回退时钟永久撤销、序列/时间水位回退、未知事件、stale 期限），BuildWorkflow **69**、20 模块边界、命令清单、Ruff/SwiftFormat/全仓format、compileall 与 diff/提交钩子通过。Python/工作流对应产品 fda 与后续仅例程/opt-in 修复范围无变；最终 opt-in 额外重跑边界/format/diff。
- 最终 `214bc5e` 原生 App 重新 build/sign/strict verify，1200×760 中英 startup 通过；`build/business-optin-native-build.log` / `...native-smoke.log`。隔离 App **`build/mcp-integration/case-_w1w1346`** 的两协议旧 MCP smoke 与共享业务 raw/schema/authority/paging 全过（默认 opt-in 后恢复 8 business tools，不把新 controls 混入默认 GUI）。日志 `build/business-optin-native-mcp.log`。没有操作用户 App/Keychain/真实 MIDI。

### 最终独立交付与真实网络/平台证据

- 当前最终自包含交付：**`BCR2000Dev/build/business-optin-artifact`**，在 clean `214bc5e` 实际执行 Swift build 后打包；manifest `source_commit=214bc5ea36f65c6f8d908cdd0d11c8c768d7c0cc`、`dirty=false`、shared53、32 文件。manifest SHA-256 **`9782ae7010face8ad0aee78ebc6db9ed7043d38609d1596f9f8b6b515104c35a`**；Provider binary SHA-256 **`bad5de21e77257a90369c2a641f575c660f120f4122abd09bf8f153b0da4e866`**。含旧 SDK、独立 Surface SDK ZIP、两个公开 schema/fixture、最小消费者与可选 Pipe 例程。所有 hash 已校验；不是正式发布。
- 最终 artifact 原 Provider1.0 **14 组黑盒全部通过**：`build/business-optin-blackbox/summary.json`。新合同真正 HTTP/process **7 case** 全过：双协议 raw roundtrip、默认权限、双 Provider reset/stop 隔离、断流永久撤销 cursor + 同 port 进程替换旧 epoch 拒绝、代理吞掉已接受应答后 **1 request / 1 accepted write** 且无重放、stale 输入不给新期限。可重复工具 `configs/verify_surface_control_transport.py` 只读 artifact + 交付 SDK，报告 `build/business-optin-transport/report.json`；所有自建 Provider/代理均停止。
- 最终 only-artifact Pipe 闭环报告：**`build/business-pipe/bcr-optin-http/pipe-trial/surface-pipe-report.json`**。从 pinned manifest/ZIP SDK/交付 example 启动消费，不读取 supplier Sources；默认2025实际操作，另2026 HTTP roundtrip通过。显式只读导入 Pipe `controller_trial`/`controller_bridge` 并记录工具 hash，根监督的 owned A Mock 部署上另建带 taskless 标记的单 manual gate Workflow，依次 start/running → pause/paused → cancel/canceled；每次权威平台 snapshot/version/head event 驱动 3 路 feedback，feedback 不产生动作。报告标注 source simulation、physical=false、Worker/device=false，凭据只在私有 state/内存。
- 候选 trial 曾成功，后一次最终 trial 在创建同名 workflow 时被拒，保留该 fresh 输出与 phase/scope，不重试未知写；后继 c027 把 trial 名称绑定 fresh output 路径 hash 后以新上下文验证通过。候选 `business-candidate*`、fda/c027 `business-final*` / `business-delivery*` 是历史证据，**本段的 business-optin-* 才是当前产品后继证据**。
- BCR自己的演练只使用根监督新建的 A owned state，未启动、停止、覆盖平台栈；baseline execution 未动。根监督负责 B 与 XTouch 同场景，以及平台最后停止。正式 Pipe bridge 仍只接受 hardware；没有修改外部 Pipe 工作树、数据库、锁文件或旧方案。

### 未验证/交接

未验证真实 BCR、执行器、实体灯环/电机、C03/C05、硬件启动读回、实体资格、真实 Worker/Fanuc/焊接执行、远端 CI/版本发布。参考 Robot/Chassis 的推进/租约/停止测试与旧14黑盒继续通过，未复制 Pipe 设备链。第二真实消费项目尚未指定；通用 SDK/最小消费者已交付，不虚构已接入项目。Root 可据本段最终 artifact/report 完成跨宿主审查与隔离平台收尾。

## P1-B（2026-11-12）：R4-01/02/13–18/24 BCR 宿主整改

共享锁保持 `53f2086`（未改锁）。仅本地提交，未 push/tag。

提交（rebase 后，基于 origin/main `41b50eb`，ahead 3 / behind 0，工作区干净）：
- `150f82c` fix(simulation): fence legacy mock input and make surface control fail closed（R4-01/02/13/14/15/16/18 代码与回归测试）
- `213426b` docs(simulation): document overlay, button indicator and FreeCM-free build（R4-16/17/24 及新行为文档）
- `f446b88` fix(simulation): rotate surface epoch when an aligned hardware map is installed（rebase 后集成：硬件侧新增 `installHardwareMap` 也换代）

Rebase 记录（D20 补充授权）：开工 HEAD `214bc5e`。第一次 rebase 到 `da906f5`：本地 `9ef8a76/421a9e2` → `c7ea82c/a126da6`，
`docs/CONTROL_MAP.md` 冲突（双方都在 Surface 模拟段之后追加）。处理：硬件侧新增的“右侧控制列 / 4 位 LED / 对齐设备预设 /
硬件按压可视化”全部原样保留；我的一段 P1-B 呈现说明放在原“公开软件 Surface 模拟”节内、硬件节之前。对 origin 的 CONTROL_MAP diff 只有新增 5 行。
随后补 `96a30ba`（installHardwareMap 换代）。第二次 rebase 到 `41b50eb` 无冲突，得到上面 3 个提交。未 merge、未 stash、未改写已推送提交。

### 处理结论
- **R4-01**：启用 surface control（`enableSurfaceControl`）时 `console_mock_input` 返回 `permission_denied`，消息指向 `surface_control_input`，引擎/旧 journal/新 journal 都不变；未启用时原样（回归测试验证 origin=agent 与参数变化）。观察者只记录 `.software`（interface）来源；`.agent`/`.external` 等非本适配器发起的 Mock 输入选**换代 fail closed**：下次调用换新 epoch，sequence 归 0，按当前 Mock 重新 seed，不写事件，诊断写入 gateway audit（`surface_control.context`）并计入 `diagnosticCount`。
- **R4-02**：scalar 输入不再用 `mock.value/rawValues` 计算 delta，改为新增 `MockBCR2000.move(to:)` / `SurfaceSession.simulateAbsoluteInput` 直接把 Mock 输入位置设为请求值（同时清引擎该控件的 stepped/toggle 绝对累积参考）。覆盖层写 Mock 显示（`values/rawValues`）的既有行为和 GUI 显示不变。回归：CC 先 feedback 80 再 input 80 → accepted、参数 80；NRPN 先 feedback 16383 再 input 16383 → accepted、参数 127；input 20 → feedback 100 → input 60 → 参数 60。
- **R4-13**：去掉粘性 `observationError`。observe/记录失败 → 诊断 + 下次调用换 epoch。若失败条件仍在（例如时钟回退），调用继续如实报错；条件消失后 discover 自动恢复，不需要 admin reset（已测）。
- **R4-14**：不再每次 JSON 编码配置。新增 `SurfaceSession.mappingContextRevision`，在 replaceConfiguration、add/update/removeParameter、setAssignment、applyBulkAssignment、programsChanged、pageChanged、selectSource、adoptHardwareSnapshot、begin/stopLearning、learned、unbind、resetHardwareMap、setMockNRPN、installHardwareMap 时递增；普通输入/参数写/反馈不变。测试逐条覆盖 10 条路径都会换 epoch，并验证普通写入不换代。
- **R4-15**：input 的身份/sequence/时钟/值/保护/no_change 判定都在扣预算和引擎变更之前完成。引擎变更后只剩 `recordInput`；若记录失败则立即 fail-closed 换代，避免 journal 和引擎静默不一致。原先变更后的 `refresh()+validateExpected` 已移除。reset 先校验 core reset、`validateSimulationReset`（Mock 来源和配置迁移），再扣预算；然后执行 `resetSimulationContext`（会话侧，先校验后变更，清覆盖层与 Mock），seed 新 core 后最后提交 core。feedback 先 `validateSimulationDisplayFeedback`、在副本上 recordFeedback 并编码，之后才扣预算和写显示。
- **R4-16**：按钮只声明 `indicator`（选的是去掉 value 方案），按钮上的 `value` 返回 `unsupported_feedback`；连续控件仍只有 `value`。blink→96 静态呈现已写入 `docs/CONTROL_MAP.md`（注明与硬件侧新加的 GUI 节奏闪烁设置无关）。Pipe 示例、`surface_roundtrip.py`、`verify_surface_control_transport.py` 对按钮都只用 `indicator`，示例**无需修改**，因此 XTouch 副本也无需同步。
- **R4-17**：覆盖层持续遮蔽参数反馈的规则、清除条件（reset/切源/配置·分配·页面·Mock 编码变化）以及 1.0 没有单控件清除，已写入 `docs/SURFACE_SIMULATION.md`。
- **R4-18**：failureEncoder 透传 `ControlContractError.code` 和 `ProviderDomainError.code`，只有未知错误才编码为 `invalid_argument`（`BCRSurfaceControlAdapter.failureCode`）。写预算现在在全部校验之后才扣：invalid_time/invalid_value 不占预算，已测。
- **R4-24**：在无 `freecm` 可执行文件的环境核实，直接入口是 `python3 configs/surface_plugins_dependency.py ensure` → `swift build --package-path build/seed/SurfacePlugins --build-path build/seed-build/SurfacePlugins` → `swift test --build-path build/swiftpm`；`configs/setup_local_project.py` 是等价的一步入口（只用 vendored MIT 校验器，不调用 FreeCM），`macos_workflow.py` 也会自行 ensure。已写入 `docs/SHARED_PLUGINS.md`，未重构构建。监督可据此更新 D2/D9 措辞。

### 检查（最终 HEAD f446b88）
- `swift test --build-path build/swiftpm`：XCTest 487 个（ProviderDomain 26、ProviderAdapter 41、PluginHost 11、AgentCore 265、AgentConsole 144），**1 个失败**：`LEDRingTests.testLearnedModeRoundTripsAndRelearningAnotherIdentityClearsIt:56`（`LEDRingMode.pan.litLEDs(64)` 期望 nil，实为 [7]）。它是硬件侧 `bb67e86` 实现 pan 后与旧断言的冲突；我用 `git archive origin/main`（41b50eb）的干净副本、独立 build path 复现了同一失败，与本 P1-B 无关。按规定未修改或放宽该断言，请硬件侧/监督处理。rebase 前的旧基线（214bc5e + 本改动）全量 Swift 0 失败（AgentCore 250 / Console 115 / Adapter 41 / Domain 26 / PluginHost 11）。新增 `SurfaceControlRegressionTests` 11 个，全部通过；既有 SurfaceControlTests、SharedSurfaceScenarioTests、ProviderModuleTests 均通过。
- `python3 -m unittest discover -s Tests/BuildWorkflowTests`：71 OK。
- `PYTHONPATH=Clients/Python python3 -m unittest discover -s Clients/Python/tests`：18 OK。
- `python3 configs/check_domain_boundaries.py`：20 边界通过；`git diff --check` 通过。
- `configs/package_provider.py --output build/p1b-provider`：28 文件，`dirty=false`，`source_commit=f446b88`。`verify_surface_control_transport.py`：7 PASS（含按钮 indicator blink）。`verify_provider_blackbox.py`：旧 Provider 14 组全部通过。日志在 `build/p1b-*.log`。

### 有意行为变化
1. 启用 surface control 的进程中 `console_mock_input` 被拒（`permission_denied`）；未启用时 Provider 1.0 完全不变。
2. 非 interface 来源的 Mock 输入不再记为 `origin: remote` accepted，而是让 surface 上下文换代（epoch 变、sequence 归 0）。
3. 按钮 profile 的 `feedback_kinds` 从 `[value, indicator]` 改为 `[indicator]`，按钮上的 `value` 反馈返回 `unsupported_feedback`。profile id/version 仍为 `bcr2000.mock`/`1.0`：只是收窄，未加新字段。
4. scalar 输入按绝对位置设置 Mock；覆盖层同值不再导致 no_change。
5. 错误码：宿主领域错误（如 `unsupported`）原样透传，不再统一成 `invalid_argument`；失败的校验不扣写预算。
6. observe 失败不再永久阻断，改为换代后可恢复。

### 未验证
真实硬件、GUI 人工操作，以及 1.1 合同（P2）都未验证。Linux 未跑。`mapping_revision` 仍是随机 UUID，按 D19-2 留到 P2 改为确定性。

### 遗留与请求
- 硬件侧 `LEDRingTests:56` 断言与 `bb67e86` 的 pan 实现冲突，导致 origin/main 自身 1 个 Swift 失败，请转硬件侧修正测试或实现。
- 示例未修改，无需 C 同步。若 P2 迁移 SDK，提醒 A：BCR 按钮现在只声明 indicator。

### P1-B 补记：第三次 rebase 后的最终状态
写完上节后 origin/main 又前进到 `ff951e8`（硬件侧：同名预设按内容识别，改动 ConsoleViewModel/CoreMIDIService/BCRDisplayModel/LEDDisplayTests/CONTROL_MAP）。再次 rebase，无冲突。**最终提交以此为准**（上节的 150f82c/213426b/f446b88 已被替换）：
- `4d692f9` fix(simulation): fence legacy mock input and make surface control fail closed
- `299c7c9` docs(simulation): document overlay, button indicator and FreeCM-free build
- `5db1525` fix(simulation): rotate surface epoch when an aligned hardware map is installed

HEAD `5db1525`，对 origin/main `ff951e8` ahead 3 / behind 0，工作区干净。最终 HEAD 全部重跑：
- Swift XCTest 489 个：Domain 26、Adapter 41、PluginHost 11、AgentCore 265（1 个失败，即 origin 自带的 LEDRingTests:56，同上节）、Console 146。
- 工作流 71 OK，Clients/Python 18 OK，check_domain_boundaries 20 通过，`git diff --check` 通过。
- 打包 `source_commit=5db1525`、`dirty=false`、28 文件；surface transport 7 PASS；旧 Provider 黑盒 14/14。

## P2-B（2026-11-12）：采用共享合同 1.1、按钮 hold/renew、从受管依赖打包

起点 HEAD `5db1525`（已推送）。开工 fetch 后对 origin ahead 0 / behind 0。工作期间 origin 前进两次（`676821a`、`8a02de9`，均为硬件侧 UI/显示提交）。两次都是先提交、再 rebase，均无冲突；没有 merge、stash、push 或 tag。

最终提交：HEAD `f9ee069`，基于 origin/main `8a02de9`，ahead 2 / behind 0，工作区干净。
- `6f7cb9e` feat(simulation): adopt surface control contract 1.1 with button hold leases（锁 68b7a5c、词表、确定性 revision、isUnchanged、hold/renew/定时到期、1.1 fixture runner、Hold 测试）
- `f9ee069` build(simulation): package Surface 1.1 SDK, schemas and fixtures from the locked shared package（打包、删副本、transport/示例改用 1.1 SDK；**本提交也包含 docs 改动**：pre-commit 格式化器中断第一次提交时 docs 已在暂存区，原计划的单独 docs 提交因此并入，未改写历史）

### 实现
1. **锁与依赖**：`configs/surface_plugins.lock.json` 改为 `68b7a5cd487f809a9715c4ab607d35c4e67ea332`。用 `surface_plugins_dependency.py update` 替换了受管的旧缓存，物化 HEAD 与锁一致。
2. **profile `bcr2000.mock` 升为 1.1**：
   - capabilities 按实际控件派生：`simulation`、`controls.stable_ids`、`input.absolute`、`input.button`、`input.hold`、`feedback.value`、`feedback.indicator`；`input.relative` 仅在有相对编码器分配时出现（已测）。
   - 私有能力：`x.bcr.display_only_feedback`、`x.bcr.explicit_input_permissions`、`x.bcr.indicator_blink_static`。
3. **revision 与 no_change**：`mapping_revision` 改用 `profile.mappingRevision`，session init、reset 和自动换代都走共享便利 API，随机 UUID 已删除。no_change 改用 `core.isUnchanged(input)`，本地 `sameInput` 已删除。
4. **hold**：
   - 声明：全部按钮声明 `hold {rest_value: false, max_hold_s: 5}`。选 5 s 是为了限制客户端丢失后按钮最长被按住的时间，已文档化。演示配置新增 `simulation.hold` 参数，用 momentary 方式映射到 `button.1.3`，对应 v1.1 fixture 的 `hold_input` 角色。
   - 调度：MainActor 定时器按 `nextHoldDeadline` 调度，调度器 `HoldScheduler` 可注入；每次 execute 前和每次观察到输入前都先处理到期。
   - 到期处理：在 `handlingRemote` 下对 Mock 执行 release（走普通模拟输入路径），再 `recordHoldExpiry(mappedValue:)`。
   - 换代：任何上下文换代都撤销全部租约并释放按住的按钮；硬件源期间推迟到 Mock 重新激活时释放。
   - 测试支持：`automaticHoldExpiry=false` 仅用于进程内 fault probe，fixture runner 用它让 `advance` 步骤显式处理到期。
5. **`surface_control_renew`**：需要 `permissions.input` + `parameterWrite` + `deviceControl`，计入写预算，不消耗 sequence、不写事件。`hold_expiry_pending`、`hold_expired`、`unsupported_hold` 原样透传。
6. **打包**：`package_provider.py` 从 `build/seed/SurfacePlugins` 逐字节复制以下文件：
   - `surface-control-sdk-1.1.0.zip`（内含 `surface_control/__init__.py`）
   - `surface-control/` 下的 tools.json、scenario schema、v1 和 v1.1 fixture，以及 surface-control.md、surface-control-scenarios.md 两份合同文档

   manifest 记录 contract 1.1、SDK 1.1.0、锁定和实际物化的共享 revision、`surface_control_sources`（每个 Surface 文件的共享路径与 sha256），以及全部文件的 sha256。
7. **删除宿主副本**：`Clients/Python/surface_control`、`Schemas/SurfaceControl`、`examples/pipe_surface_trial.py`、`tests/test_pipe_surface_example.py`、`tests/test_surface_control.py`。
8. **示例与验证脚本**：
   - `surface_roundtrip.py` 自带 pin 校验（原先依赖已删除的 Pipe 示例），改用 1.1 SDK；可选 `--provider-id` 时同时传 `provider_header="BCR-Provider-Id"`。
   - `verify_surface_control_transport.py` 改为导入交付件里的 1.1 SDK，并校验版本和导入路径；新增 `real_clock_hold_renew_and_scheduler_expiry` 用例：真实时钟 0.4 s 租约 → renew 不耗 sequence → 1.2 s 内无请求、由 provider 定时器释放 → 事件为 `hold_expired`/remote/false → 再 renew 返回 `hold_expired`；denied 进程的 renew 返回 `permission_denied`。
   - `Clients/Python/README` 指向共享 SDK。旧 `bcr_provider` SDK 与 Provider 1.0 未改动。
9. **文档**：SURFACE_SIMULATION.md（1.1、词表、revision 语义、Button holds 一节、共享交付）、CONTROL_MAP.md（hold 与 blink 私有能力）。

### 检查（最终 HEAD f9ee069）
- `swift test --build-path build/swiftpm`：XCTest 498 个——Domain 26、Adapter 49、PluginHost 11、AgentCore 265、Console 147。唯一失败是预期的 **R4-30 `LEDRingTests:56`**（硬件侧 pan，origin 自带），其余全部通过。
  - 新增 `SurfaceControlHoldTests` 7 个，其中 1 个使用真实调度器跑 0.2 s 租约。
  - `SharedSurfaceScenarioTests` 2 个：v1 40 步、v1.1 65 步（含 renew、advance、hold_expiry_pending 共 6 场景），全部 pass。逐步报告写在 `build/surface-control-software-v1{,.1}-report.json`。
- 工作流 71 OK；`PYTHONPATH=Clients/Python` 客户端测试 6 OK（剩余 bcr_provider 测试）；check_domain_boundaries 20 通过；`git diff --check` 通过。
- **交付件** `/Users/ethan/Documents/AstroController/BCR2000Dev/build/p2b-provider`：
  - manifest：`source_commit=f9ee069`、`dirty=false`、30 文件、contract 1.1、SDK 1.1.0、shared `68b7a5c`
  - **manifest.json sha256 = `b160c91f29a4446fad840a0c28e6d4b56ab154cf0d68e8fecdea53f7d1de92e6`**
  - Surface 文件与共享源逐字节一致，已脚本核对 7 项。
- **transport 与黑盒**：transport 8/8 PASS，其中 hold 到期记录时间比 deadline 晚 0.010 s（日志 `build/p2b-transport/report.json`）；旧 Provider 黑盒 14/14（`build/p2b-blackbox`）。
- **跨宿主**：只读核对 XTouch 本工作区检出，锁和受管缓存均为 `68b7a5c`，两宿主同一共享 SHA。

### 既有断言的修改（因合同变化）
`SurfaceControlTests.testDisplayOverlayIsRevokedOnPageAssignmentProgramsAndEncodingChanges`：
- 4 种映射变化后用旧 identity 发请求，期望从 `stale_epoch` 改为 `stale_mapping`。原因是 D19-2 规定先校验 mapping 再校验 epoch，而这些变化都会改动映射文档。
- 同时新增断言：mapping_revision 确实改变；只切换来源（映射不变）时 revision 不变、仍返回 `stale_epoch`。
- 未删除或放宽其它断言。

### 有意行为变化
1. profile 版本 1.1，capabilities 改名（旧私有能力名不再出现）。
2. `mapping_revision` 改为确定性：同映射跨进程、跨 reset 相同。
3. 按钮可带 `hold_s`，到期自动释放并记事件；新工具 renew；任何换代都会释放被租约按住的按钮。
4. 演示配置多一个参数 `simulation.hold`（button.1.3，momentary）。
5. 交付件不再包含 Pipe 示例和宿主自带 schema 副本，SDK 改为 1.1.0。

### 偏离与说明
- docs 并入 `f9ee069`，未单独提交（见上）。
- 原 `CommandCursor`、`Client` 的 SDK 单测随 SDK 迁至共享包，本仓只剩 bcr_provider 客户端测试 6 个。
- 只读核对 XTouch 时，我在其工作区检出执行过一次 `git fetch -q origin`，只更新了它的远端跟踪引用，没有改分支或工作树。

### 未验证
真实硬件、GUI 人工操作、Linux。

## P3-B（2026-11-12）：租约到期延迟上界、交付 manifest 对齐、合同 1.1 真实 Pipe taskless 闭环

起点 `dbd2163`（与 origin 一致）。期间 origin 前进 2 个硬件侧提交（`e43db8e`、`8a7fd35`），先提交再 rebase，无冲突。未 push、未打 tag。

最终提交：HEAD `fbcc04c`，基于 origin/main `8a7fd35`，ahead 3 / behind 0，工作区干净。
- `f3ed76e` fix(simulation): bound hold expiry latency independent of client behavior
- `6940457` build(simulation): lock SurfacePlugins e527bd0 and align the surface delivery manifest
- `fbcc04c` docs(simulation): document the hold expiry bound and the two delivery manifests

**提交划分的瑕疵**：`SurfaceControlAdapter.swift` 的定时器容差和 `processDueHoldsBeforeRequest` 落在了 `6940457`，而调用它们的模块和测试在 `f3ed76e`，所以 `f3ed76e` 单独检出不能编译（`6940457` 的提交说明里已写明）。HEAD 的内容和测试不受影响。我没有重写提交，因为交付件和两次 Pipe 闭环的证据都钉在 `fbcc04c` 上；如需可二分的历史，监督可要求我合并前两个提交后重建交付件并重跑闭环。

### A. 到期延迟上界（R4-31 的 BCR 侧）
- **结论**：到期释放不晚于 deadline + 0.5 s，与客户端行为无关；实测为数毫秒。
- **分析**：BCR 的 HTTP 接收是 Network.framework 异步回调，慢连接或半截请求不占 MainActor，只占最多 32 个连接槽之一，5 s 后被关闭。所以不存在 XTouch 那种串行读取把到期推迟数秒的路径。找到并修掉两处会拉长延迟的地方：
  1. 定时器原用 `Task.sleep(nanoseconds:)`，没有显式容差，系统可按时长比例合并唤醒，`hold_s` 越长误差越大。改为 suspending 时钟（与 deadline 同一时间基准）加 2 ms 显式容差。
  2. 排队的大量请求原先会让定时器任务排在它们后面。现在每个工具调用（surface 或旧工具、合法或非法）开头先释放已到期的租约（gateway 的 host-only call preflight），积压只会让到期推迟“正在处理的那一个请求”。
- **条件**：进程被调度、MainActor 未被宿主代码阻塞。无界面 Provider 满足；GUI 宿主若有长同步主线程操作，到期会推迟到该操作结束后的第一个主线程回合；进程挂起或终止时不会释放。这些已写入 `docs/SURFACE_SIMULATION.md`“Expiry latency bound”，并写明消费者需按 `hold_deadline` 自行设截止。
- **实测**（最终交付件，真实进程，`build/p3b-transport/report.json`）：
  - 空闲：到期事件比 deadline 晚 0.008 s。
  - 24 条半截请求的停滞连接 + 2 路未鉴权洪泛（1782 次）+ 1 路已鉴权旧工具洪泛（885 次）：晚 0.001 s。该用例超过 0.5 s 即失败。
- **测试**：新增单元测试 2 个（任意工具调用先释放到期租约且事件时间为预检时刻；真实定时器 0.2 s 与 2.0 s 租约的延迟都小于 0.1 s）。

### 交付 manifest 对齐（SC-R03）与共享锁
- 锁升到 `e527bd0757d54377a50d46b8943c1a7ae5c73f98`（相对 68b7a5c 只有文档和 integrations/pipe 变化）。
- 新增 `BCRProviderService --describe-surface`，打印 `--simulation-profile` 配置的静态 discovery 和工具描述；打包时写成 `control-contract.json`。
- Surface 文件改放交付根目录，文件名与 XTouch 一致：`control-tools.json`、`surface-control-scenario.schema.json`、`surface-control-software-v1.json`、`surface-control-software-v1.1.json`、`surface-control.md`、`surface-control-scenarios.md`、`surface-control-sdk-1.1.0.zip`。原 `surface-control/` 子目录取消。
- `manifest.json`：Provider 1.0 字段全部保留，新增公共字段 `schema_version`、`source`、`source_dirty`、`profile_id`、`profile_version`、`mapping_revision`、`surface_plugins_files_sha256`。P2 加的私有字段 `surface_control_sources` 被公共字段取代，已删除。
- **两份 manifest**：公共字段里只有 `artifact` 与 Provider 1.0 冲突（Pipe 的 Provider 加载器要求 `BCRProviderService`）。因此另出 `surface-control-manifest.json`，内容是同一组公共字段加 `artifact: surface-control-simulator`，其 `files_sha256` 覆盖除两份 manifest 外的全部文件；`manifest.json` 仍是 pin，并覆盖这份 surface manifest。关系已写入文档。
- 已只读核对：Pipe 的 `SurfaceSimulationDelivery` 对最终交付件的 `manifest.json` 执行 verify、published_discovery、sdk 全部成功（它不校验 `artifact`）。

### B. 合同 1.1 真实 Pipe taskless 闭环（surface-pipe-taskless-v1）
演练脚本用受管依赖里的 `integrations/pipe/pipe_surface_trial.py`，**未做任何修改**，共享包未改，BCR 仓库里也没有放副本。

- **平台**：冻结镜像 `sha256:5cc52e61…`（`build/todo-completion/fitting-budget-image-01/image.json`）加原 launcher `deploy/independent/stack.py`，本轮新 state 根、新端口偏移 9400、新凭据。
  - A：`pipe-dev-a-4b2c3aa2702395cc`，API 127.0.0.1:27503
  - B：`pipe-dev-b-57989f86942b5972`，API 127.0.0.1:27603
- **BCR（平台 A）**：交付件 `source_commit=fbcc04c`，Provider 以 `--simulation-profile` 等显式 opt-in 启动，实例 `p3.bcr.A`，pin 了 provider_id。结果 passed。
- **XTouch（平台 B）**：监督给的交付件 `4a00114`，复制到本轮目录后使用，manifest sha256 复算与监督给的值一致，实例 `p3.xtouch.B`。结果 passed。
- **平台权威状态序列**（两宿主相同）：start → running（execution version 1，head event 4，gate released）；pause → paused（version 2，head event 5）；cancel → canceled（version 3，head event 7，step canceled）。每步之后三路反馈写回（state indicator on/blink/off，progress value，link indicator on），全部 accepted，且反馈后轮询没有产生新意图。
- **两宿主对比**：动作、平台状态、step、gate、indicator 反馈逐项相同。
- 报告标注 `physical_input_verified=false`、`worker_or_device_execution_verified=false`；这证明的是真实平台编排闭环，不是 Worker、设备或焊接执行。
- 凭据：已扫描两份报告及演练输出目录，不含任何 Provider/模拟器 token 或平台凭据。本轮两个 token 文件已删除；平台凭据只在各自 0600 的 state.json 里。

证据（都在 `/Users/ethan/Documents/AstroController/BCR2000Dev/build/business-pipe-p3/`）：
- `bcr-11/pipe-trial/surface-pipe-report.json`、`xtouch-11/pipe-trial/surface-pipe-report.json`
- `p3-pipe-summary.json`（两宿主汇总与对比）
- `cleanup-proof.json`、`B-before-A-stop.json`、`B-after-A-stop.json`、`others-before-stop.txt`、`others-after-stop.txt`、`up-*.log`、`stop-*.log`

**隔离与清理**：
- 先停 A，B 的权威快照前后逐字节相同；再停 B。两个单元都是 stopped，自有容器 0 个、自有网络已删除、supervisor 已退出，本轮的 Provider 和模拟器进程都已终止。
- 他人运行中的 14 个容器（`ba22f28…`、`56dad2f…`）在本轮前后名称和容器 ID 完全相同，我没有连接或操作它们；旧的已停止实例及其数据卷未动。
- launcher 的 stop 按设计保留命名卷，本轮留下 4 个卷：`pipe-dev-a-4b2c3aa2702395cc-{pgdata,s3data}`、`pipe-dev-b-57989f86942b5972-{pgdata,s3data}`。我没有删除，留给监督决定是否保留复查。
- RobimPipe 只读：全程用 `python -B`，我导入和执行过的路径下没有新 `.pyc`。本轮时间窗内 Pipe 检出里出现的 pytest 缓存和 `build/acceptance` 文件不是我的命令产生的（我没有运行 pytest 或验收脚本）。
- S3 路由：launcher 要求显式 S3 主机，我用了本机 en0 地址 192.168.31.152 作 `--s3-bind-address/--public-host`（首轮用的 192.168.1.164 已不是本机地址）。运行期间这两个 S3 端口（28400、28500）绑定在该局域网地址上，带鉴权；现已随停止关闭。

**平台实例复用方法**（供再次跑 XTouch 或复查）：
```sh
cd /Users/ethan/Documents/RobimPipe/robimweld_pipe
STATE=/Users/ethan/Documents/AstroController/BCR2000Dev/build/business-pipe-p3/surface-p3-20261112-01
LAN=$(ipconfig getifaddr en0)
# 启动（偏移已随 state 持久化，--port-offset 必须仍是 9400；换镜像需换新 state 根）
PYTHONDONTWRITEBYTECODE=1 .venv/bin/python -B deploy/independent/stack.py up --unit B \
  --image-manifest build/todo-completion/fitting-budget-image-01/image.json \
  --s3-bind-address "$LAN" --public-host "$LAN" --state-root "$STATE" --port-offset 9400 --detach
# 就绪：$STATE/B/supervisor.log 出现 "status": "ready"；或
.venv/bin/python -B deploy/independent/stack.py status --unit B --state-root "$STATE"
# 停止（只动该单元自有资源，保留卷）
.venv/bin/python -B deploy/independent/stack.py stop --unit B --state-root "$STATE"
```
演练命令见共享 `integrations/pipe/README.md`；`--state` 指向 `$STATE/<unit>/state.json`，`--output` 必须是不存在的新目录。注意：若本机 en0 地址变化，已持久化的 S3 路由会与新参数冲突，需要新 state 根。

### C. 最新硬件基线复测（HEAD fbcc04c）
- `swift test`：XCTest 501 个全部通过（Domain 26、Adapter 51、PluginHost 11、AgentCore 266、Console 147）。硬件侧已修复 R4-30，本次没有任何失败。
- 两个 fixture：v1 40 步、v1.1 65 步全过。
- 工作流 71 OK；客户端 6 OK；check_domain_boundaries 20 通过；`git diff --check` 通过。
- transport 9/9；旧 Provider 黑盒 14/14。
- 交付件 `/Users/ethan/Documents/AstroController/BCR2000Dev/build/p3b-provider`：`source_commit=fbcc04c`、`dirty=false`、32 文件、contract 1.1、SDK 1.1.0、shared `e527bd0`、mapping_revision `2813b4891860c6da`。
  - manifest.json sha256 = `e62004598a42015a57f888d32f1e16de4c1002d988d37f7b903da31f3b005842`
  - surface-control-manifest.json sha256 = `d764d01769de5a610e6ec072c8b4aa73ec19409552f83f45b8aae561cf7132e8`

### 合同/集成变更请求
无必须项：演练脚本原样跑通两个宿主。一条观察供 A 参考：脚本的 `delivery()` 不校验公共字段 `schema_version`/`source`/`source_dirty`，这些只由 Pipe 自己的加载器校验。

### 有意行为变化
1. 任意工具调用（含旧 Provider 工具）现在会先释放已到期的模拟租约；未启用 surface control 时没有预检，旧行为不变。
2. 交付件布局：Surface 文件从 `surface-control/` 移到根目录并改名 `control-tools.json`；新增 `control-contract.json` 和 `surface-control-manifest.json`；manifest 删除 `surface_control_sources`，新增公共字段。
3. 新命令行选项 `--describe-surface`。

### 未验证
真实硬件、GUI 人工操作、Linux；GUI 宿主下主线程被长操作阻塞时的到期延迟只有分析，没有实测。

## N-B 阶段一（2026-11-12）：N-B1 可配置模拟参数集、N-B3 GUI 路径证据

开工从 `3e238f9` fetch 后，确认无本地提交、干净，ff-only 到硬件侧 `4e75d0e`（仅 UI_POLISH.md）。两次提交前各 fetch，origin 未再前进；最终 HEAD `3bb74e8`，ahead 2 / behind 0，BCR 工作树干净。只改本工作区 BCR 仓库与本交接；无分支/worktree、无 push/tag，无硬件和 Pipe 平台操作。

提交：
- `5a1f0c2` feat(simulation): load strict configurable Mock parameter bindings（N-B1）
- `3bb74e8` docs(simulation): establish the current GUI has no surface hold path（N-B3）

### 实现和有意行为变化
- 新增 `--simulation-configuration <file>`，自动启用 surface control；限制 memory-only Mock，拒绝与 `--simulation-profile`、`--source hardware`、`--configuration`、`--hardware-map`、`--data-dir`、`--no-console` 组合。启动早期严格解析，失败不会读写用户配置/数据目录，也不会退回默认值。
- 直接复用 SurfaceConfiguration v7 编解码与参数/绑定验证；只允许 parameters/assignments，pages/macros 必须空，target 仅 parameter。逐层拒未知字段、重复控件绑定、重复参数、未知参数、非法控件/模式/数值；所有参数必须 writable 且未 protected。未改持久化配置模型或硬件路径。
- 新配置模式仅为 momentary 按钮声明 hold，停止按钮可无 hold，满足 Pipe 真实 resolver 的规则。既有 `--simulation-profile` 的配置、hold 声明与 mapping revision `2813b4891860c6da` 完全保留，并新增固定断言。历史 simulation-profile 的硬件映射选项策略也未改。
- 示例 `examples/simulation/chassis-controls.json`：held enable button.1.1（momentary），速度/转向 pushEncoder.1.1/1.2（absolute 0–127、rest64），stop button.1.2（无hold），数值反馈 encoder.1.1/1.2、停稳 indicator button.1.3。中性参数 simulation.*；README 给出格式、启动和语义说明；角色配置 chassis-roles.json 固定 custom mapping `2b2ae6638f08af35`（合同1.1）。
- `--describe-surface` 对新选项使用实际配置，结果可直接进入打包流程。N-B4 的示例交付打包待合同1.2锁到位后完成。
- `configs/verify_simulation_roles.py` 从命令行描述导入真实 Pipe `resolve_chassis_roles` 与受管共享 SDK；用 python3 -B、sys.dont_write_bytecode，只读消费者，不 monkey-patch。Pipe 不存在则明确 SKIP。本机真实装配已成功：四角色和三反馈全部匹配。
- N-B3：`ConsoleViewModel` 唯一 GUI 调用 `ProviderMCPModule.install(on:application:)` 不传 enableSurfaceControl，而其默认 false；GUI 无其它开启入口。因此当前 GUI 无 surface hold，租约主线程长操作延迟路径不可达，按 prompt 的允许分支写入文档。显式嵌入 GUI 仍有同步主线程操作推迟到期的限制；无此路径的实测数字，未宣称验证 GUI 到期延迟。

### 检查（阶段一）
- 全量 `swift test --build-path build/swiftpm`：**506 XCTest 全通过**，Domain26 / Adapter54 / PluginHost11 / AgentCore266 / Console149，0失败/0跳过；日志 `BCR2000Dev/build/n-b1-swift.log`。
- 新增 SimulationConfigurationTests 3条：示例真实输入+hold声明；13种严格拒绝变体；旧mapping pin。旧断言无删除/放宽。
- 共享 fixture：既有 v1（40步）与 v1.1（65步）随全量测试通过；v1.2 等待共享SHA。
- 工作流 **71通过**；旧Python client **6通过**；模块边界 **20通过**；validate_repo_commands通过；全仓format --all --check、git diff --check通过；无新编译告警。
- `python3 -B configs/verify_simulation_roles.py --provider build/swiftpm/debug/BCRProviderService`：真实消费方装配 **passed**，custom mapping `2b2ae6638f08af35`。未在 Pipe 生成文件或启动平台。
- 更新真实进程 transport：**10/10通过**，新增 configurable_mock_inputs_feedback_holds_and_startup_fences（新选项启动、四输入、三反馈、enable到期释放且stop保留、六种冲突选项拒绝且未创建data目录）。既有9场景保留。
- 真实lease延迟：空闲 **0.011s**；24条停滞连接+未鉴权1625/已鉴权797洪泛 **0.002s**，均≤0.5s。证据 `build/n-b1-transport-current/report.json`。
- 旧 Provider 1.0 **14/14 黑盒通过**，`build/n-b1-blackbox`。
- transport/blackbox 用临时debug交付 `build/n-b1-provider-current`，生成于提交前，source_dirty=true，**仅回归测试输入，不是正式交付件**。N-B4 将在合同1.2与干净HEAD重新构建并给出两manifest哈希；当前无最终交付件。

### 偏离、未验证与等待
- 按监督明确纠正，prompt 的 Claude Co-Authored-By 历史模板未使用，避免虚假署名。
- 只读 Pipe 当前版本仅接受合同1.1；监督已确认合同1.2后的真实resolver兼容缺口要如实报告，不改消费者、不猴补后声称成功。
- 真实硬件、GUI人工操作与Linux未验证。本轮没有连接设备、执行器或运行容器。
- N-B2 / N-B4 等监督提供已审查共享1.2完整SHA后继续。

## N-B 最终（2026-11-12）：N-B2 合同1.2、N-B4 干净交付与源树外复核

阶段一之后继续，监督指定共享完整 SHA `8a9f3b31f6fe2d5c3bde171da305dc7059060de0`。开工与两次提交前均 fetch，origin 保持 `4e75d0e`，无 rebase/merge。最终 **HEAD `caceb4cd00021e30f89af354ca6829083e65f35e`**，main 干净，ahead4 / behind0；无 push/tag，由监督处理。

本轮全部提交：
- N-B1 `5a1f0c2` feat(simulation): load strict configurable Mock parameter bindings
- N-B3 `3bb74e8` docs(simulation): establish the current GUI has no surface hold path
- N-B2 `57d32ec` feat(simulation): adopt Surface control contract 1.2
- N-B4 `caceb4c` build(simulation): publish configurable example metadata in local delivery

### N-B2 实现与有意行为变化
- 锁并物化共享 `8a9f3b31f6fe2d5c3bde171da305dc7059060de0`，仍只从 build/seed/SurfacePlugins 编译；profile版本1.2，能力新增 feedback.unsequenced、controls.input_declared。
- 每个descriptor如实声明accepts_input：assignment指向存在且agentWritable的参数，并且没有externallyProtected或outputEnableParameter保护时为true，其余false。新增逐个108控件实际请求矩阵，包含额外保护/只读参数；false均permission_denied，true均允许。过程权限仍单独控制。
- 接受不带expected_sequence的反馈，仍记事件与占序号；events返回当前holds及续期后的deadline，空时省略；两者直接使用共享1.2合同逻辑，没有复制第二套实现。
- 监督N-01发现outputEnableParameter setter不增session mappingContextRevision：仅模拟adapter新增私有缓存并纳入refresh栅栏，init/rotate/reset同步；未改SurfaceSession/硬件逻辑。新增回归验证安装后改目标会换mapping/epoch，旧请求stale_mapping、新false真实拒绝、移走保护后原目标恢复true并可输入。
- 默认1.2 mapping **bd169e1fddae247e**；示例1.2 mapping **3d93301a62d6f9b6**。旧2813b4891860c6da固定证据仍保留：只移除新accepts_input字段后旧canonical mapping复算相同，另精确钉住新默认pin；示例旧1.1 pin2b2ae6638f08af35保留历史说明。
- runner支持v1/v1.1/v1.2，83步新fixture包括无序反馈、显式旧CAS拒绝、refresh_sequence只读更新本地CAS、events当前holds/deadline、blocked_input拒绝。旧fixture文件来自共享逐字未动；runner对无序反馈不会偷偷刷新输入方序号。
- 真实进程transport并发：两个独立Client，反馈方原始请求明确省略expected_sequence；输入方遇stale_sequence显式refresh_sequence再由调用者决定发新输入。25反馈、25输入均accepted，最终sequence50，拒绝未执行的输入不占序号。保留未知传输结果不重试的旧测试。
- package/独立consumer示例采用合同1.2、SDK1.2.0，交付包含v1.2 fixture。

### N-B4 交付
- 干净HEAD release构建，无新编译警告。最终目录：`/Users/ethan/Documents/AstroController/BCR2000Dev/build/n-b4-provider`。
- manifest.json：source_commit=caceb4cd00021e30f89af354ca6829083e65f35e，dirty=false、source_dirty=false、37文件；surface-control-manifest.json同一source、36文件（两manifest的覆盖关系保留）。合同1.2，SDK1.2.0，共享8a9f3b31f6fe2d5c3bde171da305dc7059060de0。
- **manifest.json sha256 `137915400a7f42494d9936451a8dd463799d8ab5ff9cc6535eb8d2749ea0511d`**
- **surface-control-manifest.json sha256 `4a9e1c6b9ddc0cde0ab65282a1e05b2d3458291cf8e610589e2f5063b2ef923f`**
- **surface-control-sdk-1.2.0.zip sha256 `75edcfcb26560fd18fa6f91277d6a4d2cd6468f18b680a0421416bf8390c1bc1`**
- 新增examples/simulation/{chassis-controls.json,chassis-roles.json,README.md,control-contract.json}；两个manifest的simulation_examples.held_enable_axes记录四路径与示例pin3d93301a62d6f9b6。顶层mapping仍bd169e1fddae247e。打包会对照交付binary描述核验roles三个pin。
- 源树外复制目录：`/private/var/folders/cb/cf3_rmv97kv99797gkrb17q40000gn/T/astro-n-b4-jdfs9l9x/provider`。逐文件复算两manifest全部哈希，SDK内源文件与锁定共享源哈希一致，7份共享文档/schema/fixture逐字比对，受管HEAD精确匹配锁。外部binary以BCR_PROVIDER_PACKAGED=1分别describe默认与交付内示例配置，均与交付JSON逐字一致。
- 外部副本真实进程transport **11/11**、旧Provider黑盒 **14/14** 均通过；运行cwd、产物与输出均在源树外。证据在其父目录transport/report.json、transport.log、blackbox/与blackbox.log；源树summary为build/n-b4-artifact-summary.json，外部路径记录为build/n-b4-external-path.txt。
- 最终外部并发：反馈25/25 accepted、输入25/25 accepted、stale_sequence25次后显式读刷新成功；真实lease空闲晚0.008s，24停滞连接+未鉴权2326/已鉴权1155洪泛晚0.001s，均≤0.5s。所有测试自有进程在finally结束。

### 验证汇总
- 全量Swift **509 XCTest通过**（Domain26 / Adapter57 / PluginHost11 / AgentCore266 / Console149），0失败/0跳过；build/n-b2-swift.log。相对阶段一新增v1.2 fixture、108控件矩阵、output enable变更回归共3条。
- 最终clean HEAD另外重跑SharedSurfaceScenarioTests：**3/3**，v1 **40步**、v1.1 **65步**、v1.2 **83步**全部pass；三个build/surface-control-software-v*-report.json的host_revision均caceb4c、host_dirty=false。供监督逐步比对。
- workflow **71通过**（B2与B4各跑一次）；Python client **6通过**；边界 **20通过**；validate_repo_commands、全仓格式、git diff --check通过。
- B2先用debug临时产物transport11/11和旧14/14通过；B4以上述干净release外部副本重验，正式证据以B4为准。
- 首次B2聚焦编译因新增测试MCPPermissions参数顺序写错失败，修正后聚焦25条与全量509均通过；未提交失败状态。首次外部临时校验脚本把macOS /var临时路径与/private/var真实路径直接比较而误触路径assert，canonicalize脚本路径后全部hash/外部验证通过；产品与产物未变。

### 既有断言调整（全部因合同加法）
- SurfaceControlHoldTests的contract_version/profile_version由1.1改1.2；精确capability列表增加feedback.unsequenced/controls.input_declared。
- SurfaceControlTests中参数保护更新后的旧identity拒绝由stale_epoch改stale_mapping：accepts_input现在进入mapping_revision，仍按mapping先于epoch校验；其后新identity仍permission_denied。
- SimulationConfigurationTests旧mapping固定断言改为剥除新增accepts_input后的旧canonical hash断言，保留原2813证据，并新增当前1.2精确pin断言bd169e1fddae247e。没有删除/放宽其它旧断言。

### Pipe兼容与未验证
- 阶段一1.1真实resolve_chassis_roles已成功；最终1.2真实未修改消费者检查明确失败：`invalid_mapping_config: Unsupported contract version allowlist`，日志build/n-b2-pipe-role-compatibility.log，**不声称1.2装配已成功**。
- Pipe需自行更新：delivery.py的CONTRACT_VERSIONS与固定SDK_VERSION=1.1.0、roles.py的REGISTERED_CAPABILITIES、新1.2能力、chassis_roles.schema.json的contract enum，以及profile_version/mapping pins。本仓README完整记载；未改Pipe/猴补/放宽消费方校验。
- 未连接或验证实体硬件、GUI人工操作、Linux、Pipe平台/Worker业务闭环；本轮不启动任何容器。N-B3的GUI合同入口不可达证据见前节。
- 偏离仍仅省略虚假Claude Co-Authored-By，按监督明确纠正；阶段一临时dirty交付从未作为最终交付。N-B1/N-B2/N-B3/N-B4全部完成，等待监督推送。

## M-B1（2026-11-12）：严格配置字段防漂移

开工fetch同步到硬件侧80a0ef8，工作树干净；提交前SSH fetch超时，临时HTTPS URL覆盖成功（保存的origin未改），远端未前进。提交 `a9ecfb7` test(simulation): detect strict configuration field drift。无push/tag。

- 严格模拟decoder的六层允许字段抽为内部静态集合，decoder和测试共用；JSONEncoder对填全字段（含step）的真实SurfaceConfiguration编码，逐层精确比较配置/参数/绑定/控件/目标/参数目标键集合，诊断打印encoded-but-not-allowed与allowed-but-not-encoded差集，并验证严格解码往返。
- 全量Swift全部通过，日志build/m-b1-swift.log；workflow71、Python client6、边界20、validate_repo_commands、全仓格式与diff检查通过。首次样本错误把relative1模式配置到按钮上，解码校验拒绝；改为encoder后全量重跑通过，没有提交失败状态。无既有断言删除/放宽，无产品行为变化。
- M-B5预备：新建本轮build/business-pipe-m/surface-m-20261112-01，原launcher与旧冻结镜像5cc52e61…的A单元达到ready（API27903）；已停栈关闭端口，等交付件再启动。初次10400偏移越界被预检拒绝，无资源，合法偏移9800成功。只动本轮专属资源，未操作他人容器；完整清理和证据会在M-B5追加。
- 未验实体硬件/GUI人工/Linux；M-B2/B3继续，B4等共享SHA。

## M-B2（2026-11-12）：如实声明可恢复的hold

提交 `b7ce1fe` fix(simulation): declare holds only for restorable inputs。提交前HTTPS临时覆盖fetch成功、origin未前进；不push/tag。

- 删除momentaryHoldsOnly/surfaceMomentaryHoldsOnly分支，两种模拟入口统一：非continuous按钮、accepts_input=true且momentary绑定才声明hold。默认仅button.1.3声明hold；toggle按钮和未绑定按钮没有hold。保护字段变动后的momentary按钮也不声明hold。
- 有意变化：writable toggle按钮附hold_s原来接受，现在unsupported_hold；未绑定按钮保持permission_denied（权限预检优先）。默认1.2 mapping由bd169e1fddae247e变ef0e106767594759，文档记录新旧值；底盘配置固定3d93301a62d6f9b6，新测试钉住。
- 既有断言调整：SurfaceControlHoldTests原“全部按钮均hold”改为精确只有button.1.3，新增toggle/unbound/protected覆盖；历史2813b4891860c6da测试重建当时全部按钮hold再删除后加accepts_input字段，保留原精确pin。没有放宽其他旧断言。
- 全量Swift **519 XCTest**（26/59/11/271/152）通过，build/m-b2-swift.log；三个共享fixture40/65/83步均通过。workflow71/client6/边界20、命令配置校验、全仓格式、diff检查通过。聚焦初次新增断言误把未绑定按钮预期为unsupported_hold，实际权限优先permission_denied；修正断言后全量通过。
- 只读真实Pipe装配仍明确失败Unsupported contract version allowlist，build/m-b2-pipe-roles.log；未改消费者/版本表，无兼容成功声明。最终源树外交付transport/旧14黑盒将在M-B4重验。硬件/GUI人工/Linux未验。

## M-B3（2026-11-12）：消费方示例边界

提交 `21f96cb` docs(simulation): separate Pipe integration example files。提交前fetch成功、origin未前进；不push/tag。

- 角色文件完整原样移到examples/simulation/integrations/pipe/chassis-roles.json，附专属README/真实只读装配检查与1.2不兼容说明；通用chassis-controls.json未变，原README删除Pipe名与其特有升级步骤，保留通用控件/配置/hold说明。
- manifest.simulation_examples保留held_enable_axes并标kind=generic，移除该项roles；新增pipe_chassis_roles（kind=integration、consumer=pipe、public_contract=false）单列角色/说明/配置路径和pin。脚本默认角色路径相应移动，打包仍对三个profile pin精确核验。
- workflow71通过、compileall、边界20、命令配置校验、格式/diff通过。真实debug打包build/m-b3-provider-check的42文件逐个复算hash通过，检查旧角色路径不存在、新路径schema正确、manifest分类和映射pin完全匹配；此临时dirty产物仅测试，不是最终交付。
- 本项无Swift源码变化，沿用B2刚完成的519全量；最终B4会完整按CI顺序复测及release源树外验证。无既有断言删除/放宽。产品模拟行为无新增变化；有意交付路径/metadata变化如上。

## P-1 BCR（2026-11-12）：随交付的整链启动说明

提交 `cbab13b` docs(simulation): ship software chain startup and stop guidance；提交前fetch同步，无push/tag。docs/SURFACE_CHAIN_STARTUP.md随交付根目录打包，包含default与configurable场景启动/许可、实例/映射pin、ready与Provider身份、私有凭据、0.5s租约/0.1s续期、最多4Hz每控件反馈、60/s聚合预算和CAS处理、松手/掉线/到期三种停止证据及清理。文档不实现或宣称Pipe设备闭环。workflow71、compileall、格式/diff检查通过，最终交付内容在M-B4复核。无产品行为变化。

## M-B4 最终（2026-11-12）：CI命令、clean交付与源树外复核

共享锁升到监督指定 `6071354e454bf1c5584e4608aa4ecf022c58238a`。提交 `edae4d4` build(simulation): lock CI-ready SurfacePlugins revision；监督随后已推该历史，本窗口未push/tag、未amend。后续P-1文档更正独立提交 `6acc14b` docs(simulation): use an exact token on an anonymous pipe（不改产品源码）；最终交付以6acc14b为准。每次提交前fetch；硬件origin保持80a0ef8直至监督推送，没有rebase/merge。

### 本地CI顺序完整执行

严格依次运行 `.github/workflows/ci.yml`：dependency ensure、setup_local_project、compileall、BuildWorkflowTests71、macos_workflow test、build --distribution ad-hoc、smoke、tools/mcp_integration.py、diff检查全部成功。共享最低平台声明使seed成功编译；本机未发现硬件侧CI步骤失败。

- Swift **519 XCTest**（Domain26/Adapter59/PluginHost11/Core271/Console152），0失败/0跳过；build/m-b4-ci-test.log。
- 原生ad-hoc build/codesign验证通过；双语1200×760 native startup smoke通过；MCP2025-11-25/2026-07-28的发现、工具、写读、保护参数、原子批量、鉴权和Origin通过。日志build/m-b4-ci-{build,smoke,mcp}.log。
- client6、边界20、validate_repo_commands、全仓format/diff通过。无新编译warning。
- 最终6acc文档修复不改binary/SDK；按最终交付doc的原始shell块实际执行，精确64字节token通过匿名cat管道，configurable模式ready且source=mock/persistence=memory，正常自有关闭与移除token。build/p-1-b-documented-startup.log。最初P-1示例错误使用带换行文件重定向，在M-B5自有启动被现有安全入口拒绝；已更正，保留失败日志business-pipe-m/bcr-12-startup-rejected/，没有掩盖该错误。

### 最终交付（新文档修复后）

目录 `/Users/ethan/Documents/AstroController/BCR2000Dev/build/m-b4-provider-final`，source_commit=`6acc14b649f2d1efaf983e86804a3790e21df2f9`，dirty/source_dirty=false；合同1.2、SDK1.2.0、共享6071354。默认mapping ef0e106767594759，通用底盘示例3d93301a62d6f9b6。随包有P-1说明、Pipe集成示例独立目录及manifest标记。

- manifest.json SHA256 **`088864e186103f2b57a7962ec2c2d16b5feda07206cb7d5ce92b810163a8efe5`**（39文件）
- surface-control-manifest.json SHA256 **`7107859e07377ffc84e20961c276ed8f0cbbcb2ebfbfd8d027ac80f57964d3cc`**（38文件）
- SDK zip SHA256 **`75edcfcb26560fd18fa6f91277d6a4d2cd6468f18b680a0421416bf8390c1bc1`**

源树外副本 `/private/var/folders/cb/cf3_rmv97kv99797gkrb17q40000gn/T/astro-m-b4-l3llcpij/provider`：两manifest逐文件hash、受管共享源hash、SDK zip内源字节、通用/示例describe与交付JSON精确一致；P-1文档随包字节一致。BCR_PROVIDER_PACKAGED=1、cwd产物外部路径下真实transport **11/11**、旧Provider1.0 **14/14**。证据external父目录transport/report.json、transport.log、blackbox/、blackbox.log；源树build/m-b4-{artifact-summary.json,external-path.txt,external-verification-final.log}。

最终外部并发反馈25/25、输入25/25 accepted；24次stale_sequence显式refresh后由调用者提交新输入；真实hold空闲延迟0.007s、24停滞连接加未鉴权2649/已鉴权1296洪泛延迟0.002s，均≤0.5s。自有测试进程finally清理。

旧edae阶段包build/m-b4-provider（manifest e9c87936…）保留，仅阶段证据；后续消费者请pin上述6acc最终包。CI结果由监督在推送后核对，不在此提前声称远端通过。

## M-B5 最终（2026-11-12）：合同1.2真实Pipe taskless闭环与清理

用户明确授权新专属隔离平台及其LAN存储端口；仅用共享6071354受管依赖的 `integrations/pipe/pipe_surface_trial.py`，文件未改、没有宿主脚本副本进入交付。RobimPipe源码只读，全程-B与PYTHONDONTWRITEBYTECODE=1，没有重建镜像、没有改消费者/launcher。没有产品源码变更，因此本项仅追加交接与忽略的build证据，无额外源码提交。

### 交付与平台pin

- BCR：M-B4最终6acc14b包，manifest `088864e186103f2b57a7962ec2c2d16b5feda07206cb7d5ce92b810163a8efe5`，默认--simulation-profile，instance m.bcr.A，Provider身份按ready ID和BCR-Provider-Id固定。
- XTouch：监督提供最终54d2120688215cb87607be3c53b233f685d566c8包，复制到build/business-pipe-m/xtouch-delivery-54d2120，manifest `868e544027995cf864e1feeabedb6f2fb27d781bf903be715e7a9dbdd7beb110`及18文件逐个复算，默认profile，instance m.xtouch.B。过渡46包未用。
- 两host合同1.2、SDK1.2.0、共享6071354；BCR default mapping ef0e106767594759，XTouch2fc51394e3593d7c。
- 冻结镜像sha256:5cc52e615f31b6cf32dd4885e767a462e7d00bf12ddd87e049ff910eb22269f0，原launcher及冻结镜像源码快照成功启动，没有Flashroll API2兼容阻塞。
- 新state根build/business-pipe-m/surface-m-20261112-01，offset9800。A=pipe-dev-a-31f184d177c1ce7e，API27903；B=pipe-dev-b-ad25a58a05846dbc，API28003。新独立凭据state mode0600，不进报告。

### 真实平台结果

两份演练passed，权威状态一致：start→running(version1/head4/step ready/gate released)，pause→paused(version2/head5)，cancel→canceled(version3/head7/step canceled)。每步三路反馈共9条/host全部accepted：state on/blink/off、progress0、link on；反馈后轮询不形成新意图。规范化比较action、after status/version/head/step/gate、反馈encoding/value/disposition完全相同。

报告明确physical_input_verified=false、worker_or_device_execution_verified=false；只证明真实平台编排，不代表设备Worker/底盘实际停止或实体硬件验证。只读消费者的1.2角色解析仍失败Unsupported contract version allowlist（build/m-b4-final-pipe-role-check.log），与本次controller taskless入口不同，没有将其冒称升级通过。

证据根 `/Users/ethan/Documents/AstroController/BCR2000Dev/build/business-pipe-m/`：
- bcr-12/pipe-trial/surface-pipe-report.json
- xtouch-12/pipe-trial/surface-pipe-report.json
- m-pipe-summary.json、cleanup-proof.json、trials.log
- 两目录各保留脚本原生surface-pipe-report.raw.json；原脚本报告没有SDK字段，因此正式报告仅追加delivery_provenance（验证过的manifest来源，含SDK/profile/mapping/shared/manifest pin）与raw hash/来源声明，未改原报告字段、未改脚本。
- host.log、trial.log、readiness.json、平台up-trial/stop日志、B-after-A-stop.json、others-before/others-before-trial/others-after快照。

### 隔离、清理与未验

先停A，B状态仍ready，再停B。两单元status=stopped，自有容器0、自有网络0、supervisor清空；两host进程正常SIGTERM收回，本轮token文件已删除。运行时带鉴权S3绑定本机LAN192.168.31.152:28800/28900，均已关闭并实测不可连接。最初准备和最终结束的14个他人运行容器名字/ID精确相同，未连接/操作它们，旧卷未动。

launcher按设计保留本轮4卷，未删除：pipe-dev-a-31f184d177c1ce7e-{pgdata,s3data}、pipe-dev-b-ad25a58a05846dbc-{pgdata,s3data}。报告/host/trial日志对自有平台秘密值扫描通过；凭据仅留在自有0600 state。首次非法offset10400预检拒绝和token启动拒绝均留证，未覆盖成功记录或修改系统语义。

未验实体硬件/GUI人工/Linux、Pipe设备Worker闭环；P-2/P-3待Pipe窗口升级和提供自身B3报告，不能以此taskless结果替代。无未处理合同变更请求。

M-B4 clean HEAD补充：6acc14b上单独重跑SharedSurfaceScenarioTests 3/3，通过v1 40步、v1.1 65步、v1.2 83步；build/surface-control-software-v*-report.json均标host_revision=6acc14b、host_dirty=false，供监督跨host逐步比较。源树main干净，监督已推最终6acc文档修复，后续CI由监督核对。

### M-B4远端CI必须保留的外部阻塞（监督转交，2026-11-12）

最终6acc14b的远端run43235752208失败，并非排队：macos_workflow test在Sources/BCRCoreMIDIDriver/CoreMIDIService.swift:313编译报non-sendable result type T cannot be sent from nonisolated context in call to body。本机当前Xcode工具链完整通过，不能据此声称远端CI通过。root日志build/m-review/bcr-ci-failed.log。

只读blame：exclusiveSysEx<T>及未标actor的async body参数和await return由硬件提交bb67e86引入，holdsInput相关行后改为41b50eb。该类@MainActor，body类型目前为nonisolated async；旧CI Swift6.0据此把泛型T跨executor返回到MainActor时拒绝。建议硬件窗口将body参数显式标为@MainActor (CoreMIDITransport, UInt) async throws -> T以表达原host actor执行域，并核对调用者后跑完整CI/测试。备选约束T:Sendable仅收窄结果类型，未表明closure执行域，不优先建议。未修改硬件文件、未换工具链/放宽检查；此问题交硬件窗口，后继远端修复后按D20跟进和全测。M远端CI验收仍被此项阻塞，Q独立工作继续。

## Q-B1（2026-11-12）：host签发principal私有记录

提交 `1fc4f31` feat(simulation): manage private host-issued writer principals（仅helper与测试，尚未启用1.3 runtime），提交前fetch同步，无push/tag。16个SystemRandomNumberGenerator随机字节产生32hex ID，三来源互异；默认纯内存，显式host路径才load/create。现有文件O_NOFOLLOW/O_NONBLOCK打开后fstat校验owned regular0600/大小，拒symlink/FIFO/目录/权限；同目录600临时文件写完fsync后no-replace hardlink原子发布，竞争不覆盖。严格schema四键、integer1版本、32..128hex ID且互异，拒unknown/普通及escaped重复键、bool/float/exponent版本。无凭据/公开凭据指纹字段。

新2条聚焦安全测试全部通过；监督预审要求将UUIDv4的122随机位改为16随机字节，并补JSON重复键/float严格拒绝，均在提交前修正。最终全量Swift521（原519+2）通过，build/q-b1-swift-final.log；workflow71/client6/边界20/命令校验/格式diff通过。Q-B1未改运行行为、旧工具/硬件文件未改。后续Q-B2按监督指定face82c采用共享合同1.3，再将host-onlyprincipal绑定到已认证的单bearer上下文；没有逐客户端身份声明。

### D24-5补充清理（2026-11-12）：8个自有数据卷已删除

依据用户最新SURFACE_ROADMAP第7节D24-5及监督明确转达，取代原保留规则。逐个核对P3/M的state.json与对应surface-pipe-report.json的deployment_id一致、state=stopped、volumes精确匹配；Docker volume owner label也必须同一deployment。删除前逐卷检查docker ps -a --filter volume=精确卷名（包括停止容器）全部无引用，然后仅执行docker volume rm精确名字，无force/通配/prune。

已删除8卷：pipe-dev-a-4b2c3aa2702395cc-pgdata、pipe-dev-a-4b2c3aa2702395cc-s3data、pipe-dev-b-57989f86942b5972-pgdata、pipe-dev-b-57989f86942b5972-s3data、pipe-dev-a-31f184d177c1ce7e-pgdata、pipe-dev-a-31f184d177c1ce7e-s3data、pipe-dev-b-ad25a58a05846dbc-pgdata、pipe-dev-b-ad25a58a05846dbc-s3data。删除后逐名确认不存在；他人14个运行容器名字/ID前后不变，其他卷未动。

证据build/business-pipe-m/volume-removal-proof.json；M cleanup-proof.json新增volume_cleanup记录，旧owned_volumes_retained描述的是此前停栈时的历史事实，当前八卷全部已移除。原proof完整字节另存cleanup-proof.before-volume-removal.json并记录hash；P3原证据未改写。归属和引用均已核清，没有被跳过或待授权卷。

## Q-B2（2026-11-12）：合同1.3、可信writer、独立输入CAS及分类额度

提交 `7e56b87` feat(simulation): adopt independent input CAS and trusted writers；每次提交前fetch同步，无push/tag；Q-B1 `1fc4f31` 保持独立。采用监督最终共享 `cc37282cba55444849627aaa2e890d45b83635d4`（face82c阶段只作中间验证；最终含R独立测试target，运行时/SDK相同）。

### 实现与有意行为变化

- profile/contract1.3、SDK1.3.0；cap新增input.independent_sequence/events.writer_id。复用共享的两个CAS/序号、互斥请求parser/schema/错误；旧expected_sequence全局语义不变，SDKauto用新input CAS。mapped内容未改，default ef0e106767594759、custom3d93301a62d6f9b6均保持精确pin。
- host-only principals在唯一bearer校验后注入：remote连接共享remote ID，软件界面和系统hold expiry用各自ID；远程writer字段由共享strict parser拒绝。默认随机内存；显式--surface-principal-file才安全load/create。无逐客户端区分、无credential指纹、无私有文件进交付。
- 显式--write-limits input=N,feedback=N,renew=N,admin=N，四项1..10000必填且未知/重复/缺项拒绝，与显式--write-limit互斥；新选项要求显式模拟配置。只有该模式有writes.independent_limits/write_limits，固定1s按instance共用四类无借额，成功校验后扣额；system expiry不耗额，reset不清本窗口额度，时钟回退不给新额度。旧gateway聚合默认60/--write-limit与Provider1.0工具完全未改。
- expiry先在共享session副本检查全部到期事件所需计数/时间/writer，再应用host rest，避免耗尽时先改Mock。新输入/反馈仍先验证后执行；interface观察保持原fail-closed边界。
- 打包、最小消费者和文档采用1.3/SDK1.3.0，新增v1.3 fixture，旧三个fixture源字节未改。Pipe角色文件保持集成目录/非公共标记，仅升级示例profile/contract pin；Pipe实际解析器未改。

### 验证

- 新SurfaceControl13Tests3条：独立CAS/旧global stale、remote/interface/system归属与伪造拒绝；分类额度/校验失败不扣/renew满后rest和quota满后expiry/旧aggregate仍独立/clock回退/epoch reset不送额度；严格flags及默认描述。
- 四fixture **40/65/83/97步**全部通过。报告新增规范化input_sequence（step后snapshot highwater）和writer_kind（event或expired.last→system），随机实际ID不参与跨host对比。原子fingerprint包括新input counter；旧断言未删除/放宽。既有SurfaceControlHoldTests精确版本及capability列表仅按合同加法更新到1.3及两cap。
- 全量最终 **525 XCTest**（26/65/11/271/152）0失败/0跳过，build/q-b2-ci-test-retry.log。第一次完整测试的既有SSE overflow测试3s超时（同一Cancellation造成2条failure）保留build/q-b2-ci-test.log；SSE原样聚焦8/8通过，再完整重跑525通过，未改SSE源码/断言/时限。不是无限重试。
- CI顺序ensure/setup(seed成功)/compileall/workflow71/test525/build ad-hoc/双语native smoke/双协议MCP原生集成全部最终通过；client6/边界20/命令/格式diff通过。日志q-b2-ci-*（test以retry为最终）。无新warning。
- 真实HTTP **15/15**（build/q-b2-transport-current/report.json），旧Provider **14/14**（build/q-b2-blackbox）。保原11场景；旧并发明确cas=global仍stale，新auto25输入+25反馈无input CAS冲突、journal连续50且input highwater25。可信writer跨连接/重启/换token保持、expiry系统归属、伪造拒绝、认证前和describe不创建record、严格flags、分类quota/rest/expiry及旧aggregate均过。
- 验证脚本初次把旧Client跨reset再次discover，SDK正确context_changed；改显式新Client。第二次principal路径相对child cwd失配，改验证输出resolve绝对路径。均是测试脚本问题，不修改产品语义；失败日志保留，最终15全过。

当前Q临时debug产物dirty仅作测试，不是最终交付。监督已获用户授权R6-01单行@MainActor修复，接着独立fix提交并重跑完整CI、clean最终Q包、源树外15/旧14与四fixture。M1.2包/证据未覆盖。

## R6-01（2026-11-12）：用户明确授权的硬件类型单行修复

用户经监督明确授权D20的一处例外，执行监督审阅的reports/HARDWARE_CI_R6-01.patch。独立提交 **`cdb4e83933b404890f9f3c4c0a2ab7aa7bb560fe`** fix(midi): keep exclusive SysEx body on the main actor；仅CoreMIDIService.swift:305的body参数类型增加@MainActor（1行替换），没有MIDI协议/路由/设备映射/控制行为改动。Q-B2先完成提交，再应用本补丁，没有混入未提交Q改动。提交前fetch，origin未出现同修复，无rebase/merge；本窗口不push/tag，已把SHA即时给监督推送触发远端Swift6.0 CI。

修复后完整本地CI顺序ensure/setup/compileall/workflow71/test **525** /native ad-hoc build/双语1200×760 smoke/双协议MCP均过；client6、边界20、命令校验、格式diff通过，无新warning。日志build/r6-ci-*、r6-client.log。此次525的Console152全部通过，无SSE超时。真实硬件仍未连接、未验；类型标注不构成实机验证。远端CI由监督核对后补结论，当前不抢先声明。Q最终clean交付固定本HEAD，源树外15/旧14与四fixture继续。

## Q-B3 最终（2026-11-12）：cdb4e83 clean交付与源树外完整验证

最终固定HEAD `cdb4e83933b404890f9f3c4c0a2ab7aa7bb560fe`，监督已推送，本窗口无push/tag、无amend。main干净且与origin同步。共享cc37282、contract/profile1.3、SDK1.3.0；M1.2交付及manifest088864…保持未覆盖且哈希复核未变。

### 最终交付与pin

目录 `/Users/ethan/Documents/AstroController/BCR2000Dev/build/q-b3-provider`，source_commit=cdb4e83，dirty=false/source_dirty=false。

- manifest.json SHA256 **`e5d8fb0318c4dcbd5d1948bcb5bebc0f942bf54c32aa26919d2f4ed22034e684`**（40文件）
- surface-control-manifest.json SHA256 **`1f9131c98ab830e2c62f2de2eaadaf52ac0d62a3ab32566e9c28e9d30e538cc0`**（39文件）
- surface-control-sdk-1.3.0.zip SHA256 **`9c9ca8347a0b4e77cd5f866ec7ed14e1cf3f7ad9dec97acb9cdfa46abc1c7d10`**，监督已确认与C逐字相同。

源树外副本 `/private/var/folders/cb/cf3_rmv97kv99797gkrb17q40000gn/T/astro-q-b3-_gmemahs/provider`。两manifest全部hash、共享源对象hash、SDK zip内源文件字节、default/custom --describe与交付JSON逐字一致、P-1说明随包一致；执行后再次逐文件复算仍一致。BCR_PROVIDER_PACKAGED=1，所有服务cwd与输出在external树下，参数示例也从交付读取，无源树数据fallback。

### 最终回归

- 源树外transport **15/15**，旧Provider1.0 **14/14**；证据external父目录transport/report.json、transport.log、blackbox/、blackbox.log。此处覆盖actor单行修复后的最终release，取代之前dirty debug回归输入。
- 外部原样执行交付内SURFACE_CHAIN_STARTUP.md首个shell块，精确64字节私有token经cat匿名pipe成功启动custom profile并ready、正常关闭；documented-startup.log。
- 交付内examples/surface_roundtrip.py只用pin过manifest/SDK、loopback服务完成input→snapshot→feedback，actual input值未被feedback改写，input/feedback同remote writer且input highwater不被feedback推进；minimal-consumer.json。无Pipe依赖。自有进程finally结束，token文件删；HTTP私有principal测试record仅留external/transport/principals.json，0600且不在交付manifest内，无凭据字段。
- clean cdb4上的四fixture **40/65/83/97**（共285步）全部pass，build/q-b3-clean-fixtures.log及build/surface-control-software-v*-report.json均host_revision=cdb4、host_dirty=false。监督已预比11规范化字段差异0，最终正式proof待C最后hold-cap修复的clean报告再冻结。
- 最终525/71/6/20、native/MCP等完整结果见R6-01上节，无新warning。真实硬件、GUI人工操作、BCR Linux及Pipe1.3/Worker整链未验；P仍待Pipe窗口自身升级/B3证据，未冒称通过。

### 远端CI

监督正在跟踪cdb4e83的GitHub run43241896518（本交接时in_progress），其Swift6.0结果不以本机成功替代。此前6acc失败与SSE一次超时均已保留、记录，没有放宽断言或换工具链。若最终CI出现新的问题，应另行新提交，不改写本交付HEAD。

## R6-02只读核对（2026-11-12，尚未获GUI修改授权）

监督转交cdb4e83远端run43241896518失败：此前CoreMIDI R6-01已不报错，编译推进到GUI的ConsoleViewModel.swift:451/454，同样是未标actor的async泛型body将T送回MainActor。原定义与整个withDisplayTransfer helper由硬件提交676821a4引入，M/Q/前次R6单行未改GUI文件。日志build/m-review/bcr-q-ci-failed.log。

只读核对全部9个调用点：523/537/544在displayReadTask的Task{@MainActor}中读取名字/当前预设/存储预设；877/930/938/991在alignmentTask的Task{@MainActor}中备份、发送并回读、恢复；1140/1156在hardwareConnectionTask的Task{@MainActor}中配置startup/readSnapshot。返回BCRPresetNames/Data/Void/[MIDIVoiceMessage]。ConsoleViewModel本身@MainActor，MIDIService协议也@MainActor；930的progress会更新presetAlignment，helper前后display/objectWillChange也属于MainActor。因此建议最小单行改参数类型为_body: @MainActor () async throws -> T，保留async/rethrows/generic结构、全部调用者和显示/硬件操作逻辑。无需T:Sendable收窄或换runner/放宽并发检查。

截至此记录只读，尚未应用任何补丁；HEAD仍cdb4e83且工作树干净，既有M/Q交付未改变。等待用户对GUI范围单行的明确例外；若授权则新独立fix提交、完整CI顺序/525/原生/MCP/四fixture/源树外15+旧14及clean包，保留旧证据不改写已推历史。

## R6-02（2026-11-12）：用户明确授权的GUI泛型闭包单行修复与D20跟进

只读核对后，用户经监督明确选择第二处GUI单行标注修复。按reports/HARDWARE_CI_R6-02.patch仅将ConsoleViewModel.swift:451的body参数标@MainActor，调用者/显示/设备逻辑未变。先完整525/71/native/MCP通过；提交前fetch发现远端从cdb4推进11个硬件后继至0e6ab6c，暂本地提交86fe022从未推送。随后按D20仅将这个未推单行commit rebase到origin/main，无冲突，保留11个硬件/GUI/测试基础设施提交全部语义；Q-B1/Q-B2/R6-01等已推历史未改写。

最终独立fix **`0ffdcae63bdf81532f21a3e3543b7be3caf2e36e`** fix(ui): keep display transfer body on the main actor。0e6ab6c→0ffd diff唯一1行@MainActor。rebase后重新读取CONTRIBUTING新增的test汇总要求，按新CI命令完整重跑：ensure/setup、compileall、workflow **76**、macos_workflow test总汇 **531 tests/0 failures/PASS**（Domain26/Adapter65/PluginHost11/Core271/Console158）、native ad-hoc build、双语1200×760 smoke、两协议MCP集成全部通过。新增数量来自硬件后继的test_summary/fixture/backup/flow测试，未减少原断言。client6/边界20/命令/全仓格式/diff通过，无warning。日志build/r6-02-rebase-ci-*与r6-02-rebase-client.log；旧基线完整结果保留在r6-02-ci-*。

再次fetch确认origin仍0e6ab6c，main干净ahead1/behind0后已即时把最终SHA交监督推送CI；不push/tag、不修改已推历史。新的clean交付用q-b4路径，q-b3/cdb4及M1.2包不覆盖。真实硬件、GUI人工与旧6.0远端结果不以本机验证替代；等待监督核对新run。此单行例外范围内无其他GUI修改。

### R6-02 / Q-B4最终交付（0ffdcae clean HEAD）

新目录 `/Users/ethan/Documents/AstroController/BCR2000Dev/build/q-b4-provider`，source_commit=`0ffdcae63bdf81532f21a3e3543b7be3caf2e36e`，dirty/source_dirty=false；共同共享cc37282、合同/profile1.3、SDK1.3.0。main现已与监督推送的origin同步干净。

- manifest.json SHA256 **`3b8f89442ff15dd1ca57fcb42e3b8cdc44ab13338743bc38439d2698f3c8963d`**（40文件）
- surface-control-manifest.json SHA256 **`123e6d29ff6aad26caa0beffb945ba2601c56d275dd50d9db0646141b7c7fbef`**（39文件）
- SDK zip SHA256仍 **`9c9ca8347a0b4e77cd5f866ec7ed14e1cf3f7ad9dec97acb9cdfa46abc1c7d10`**。

源树外 `/private/var/folders/cb/cf3_rmv97kv99797gkrb17q40000gn/T/astro-q-b4-8h42rftc/provider`：双manifest逐文件、shared对象hash、SDK源码字节、default/custom描述与交付JSON均通过；实际运行后hash再次复核一致。cwd/输入/输出全在external树，BCR_PROVIDER_PACKAGED=1，无source数据fallback。

最终source-independent transport **15/15**、旧Provider黑盒 **14/14**全部通过；交付内P-1 shell原样匿名pipe精确64字节启动与最小消费者例子亦通过，全部自有host进程结束/token删除，私有测试principal record仅在external output600，不进交付。证据external父目录transport/report.json、transport.log、blackbox.log/、documented-startup.log、minimal-consumer.json；源树build/q-b4-{artifact-summary.json,external-path.txt,external-verification.log,examples.log}。

clean0ffd上四fixture **40/65/83/97**全部pass（285步），报告host_revision=0ffd、host_dirty=false，build/q-b4-clean-fixtures.log及build/surface-control-software-v*-report.json可供监督正式跨host比较。q-b3/cdb4 manifest e5d8…复算未变，M1.2历史包仍保留。未新增行为/合同变更，唯一新源码改动是用户授权的GUI单行actor类型标注。

远端新CI由监督跟踪；cdb4旧run失败记录不抹去，不以本机531全过代替远端Swift6.0验收。后继若出新问题须新提交，不amend已推历史。硬件实测/GUI人工/Pipe Worker闭环仍未验。

## R6-03/04/05（2026-11-12→13跨日）：严格CI布局兼容、真实hold排队放大修复、Console夹具隔离

0ffd远端run43245190832两处泛型编译错误均已清除，531测试中两个定时case失败（529通过、2失败case内3断言）。失败日志build/qr-review/bcr-ci-after-gui.log保留。初次只读诊断在同SHA、无并发压力下原样聚焦两case一次通过（hold2.879s、ConsoleRefresh0.280s），build/r6-timing-focused-original.log；**不能据此证明CI只是一次性抖动**，也没有盲目刷新旧必失败CI。

### R6-03 aggregate/split兼容（独立266664f）

硬件后继1c46f3d新汇总器假设5个target.xctest，但Swift6.0真实CI只有BCRAgentConsolePackageTests.xctest一个aggregate。即使定时case重跑成功，原汇总也会列5个missing而失败。经监督按M CI基础设施范围授权修复configs/macos_workflow.py与tests，不涉及GUI/设备逻辑。

新汇总按manifest包名识别aggregate，只接受全部预期模块都有完整case started+terminal、无未知/重复/缺失、总数等于aggregate汇总、零failure/零unexpected/Swift exit0且完整bundle开始/终结；任何不一致仍失败。新split结构保5个完整bundle验证，出现case行时也校验每模块case完整/数量，不简单忽略missing。保原5条summary断言，新增6条，共11条summary/82工作流全过；该提交完整Swift531过。

三份脱敏日志fixture在Tests/BuildWorkflowTests/Fixtures，README明确来源：真实CI531失败结构、真实本机531 split成功结构；aggregate正例仅保留CI真实529个通过case并重算wrapper，明确是结构衍生，不声称旧CI通过。真实531失败fixture即使假设exit0仍失败。源码/文档未记录凭据或不必要路径。

### R6-04 绝对hold deadline（独立f7fd817）

发现真实可重复的调度放大：旧实现创建Task前算delay，Task排到MainActor后才sleep完整delay，排队耗时被额外叠加。新增实际scheduler回归：schedule200ms后同步占MainActor约150ms（在原deadline前50ms释放actor），旧实现red记录lag **0.160150s**，原<0.1断言失败；build/r6-hold-queue-red.log。改为创建Task前捕获SuspendingClock绝对Instant，Task中sleep(until:deadline)，保原+1ms guard与2ms tolerance。

有意行为修复：首次actor排队时间不再重复叠加到已定租约deadline，迟获调度后尽快追上；不是任意OS负载的实时承诺。硬500ms仍受进程获得调度、MainActor无长同步阻塞的既有条件。旧100ms realScheduler断言原样未改。新回归和整个hold类green（含原长短租约case），build/r6-hold-queue-green.log；完整Swift **532** 过（仅新增1case），build/r6-hold-full.log。

### R6-05 Console测试夹具（独立27d71d3）

只读确认生产frame select/clear pending/clear task同一MainActor无await，未找到可证永久丢110的逻辑路径。测试默认Mock25ms driver与midi.start初始化连接/出版不属于本case所要隔离的100+110输入。经监督限定测试夹具授权，用已有startsMIDI:false、automaticallyAdvancesMock:false；session init先安装spy onMessages，startsMIDI guard在其后，已加XCTAssertNotNil验证；增加source==hardware及observedHardwareGroup==2 guard。

原40/50/50ms等待、publications=0/1、selectedControl/group全部断言原样保留，**未修改GUI生产调度、未放宽时限或换runner**。focused Console+holds全部过，build/r6-final-timing-focused.log。

### 最终三修正组合验证与推送

最终HEAD **27d71d306c29efe8e5dfd99e1fa92f3f64fe7d02**；开工/每提交前fetch均同步，无额外rebase。最终完整CI顺序ensure/setup/compileall/workflow **82** /Swift **532**（Domain26/Adapter66/PluginHost11/Core271/Console158）/native ad-hoc/双语1200×760 smoke/双协议MCP集成全部通过；client6/边界20/命令/格式diff通过，无warning。日志build/r6-final-ci-*、r6-final-client.log。监督已审实际diff并快进推送0ffd..27d，main同步干净，本窗口不push/tag。

旧0ffd/cdb4及旧定时失败证据均保留；三条提交各自独立，未amend已推历史。监督对最终commit只做一次完整CI验证，远端结果后补，不把本机通过代替。新q-b5包/外部15+旧14/285报告继续，旧q-b3/q-b4/M1.2均不覆盖。真实硬件、GUI人工和Pipe Worker仍未验。

### Q-B5最终clean交付（2026-11-13，27d71d3）

最终目录 `/Users/ethan/Documents/AstroController/BCR2000Dev/build/q-b5-provider`，source_commit=27d71d306c29efe8e5dfd99e1fa92f3f64fe7d02，dirty/source_dirty=false；共享cc37282、合同/profile1.3、SDK1.3.0。

- manifest SHA256 **`81125f1af1621194de8ed1715a26a0548a4ad9ec74a0ba1db7bc79c41880b1ac`**（40文件）
- surface manifest SHA256 **`8e1d0a7fb4de2370d806e4f6b228ec6c2ca9df9dd89a4fdc112f428553f29573`**（39文件）
- SDK zip仍 **`9c9ca8347a0b4e77cd5f866ec7ed14e1cf3f7ad9dec97acb9cdfa46abc1c7d10`**。

源树外副本 `/private/var/folders/cb/cf3_rmv97kv99797gkrb17q40000gn/T/astro-q-b5-b0v0_k6y/provider`，两manifest全文件hash、shared对象hash/SDK源码字节、default/custom描述匹配；执行后再复算均未变。实际外部transport **15/15**、旧Provider黑盒 **14/14**通过；交付内文档首段shell原样匿名pipe启动、交付内无Pipe最小消费者通过；全部自有进程finally停止/token删除，私有principal测试record仅external output600，不在交付件。

最终外部hold实测lag空闲0.001s、24停滞连接加未鉴权1134/已鉴权563洪泛lag0.005s（≤0.5s）；这些仅是此轮测量，不是任意OS负载承诺。报告external父目录transport/report.json、transport.log、blackbox.log/、documented-startup.log、minimal-consumer.json；源树build/q-b5-{artifact-summary.json,external-path.txt,external-verification.log,examples.log}。

clean27d上四fixture **40/65/83/97**全部pass（285步），报告host_revision=27d、host_dirty=false，build/q-b5-clean-fixtures.log及build/surface-control-software-v*-report.json供监督最终跨host冻结。main与origin同步干净，旧q-b3/q-b4/M1.2交付与旧失败日志未覆盖。远端最终CI由监督跟踪，不提前宣布通过；若出现新实际问题另提交，不amend已推历史。

最终远端CI状态补充（2026-11-13）：只读gh精确查询27d71d306c29efe8e5dfd99e1fa92f3f64fe7d02，对应GitHub run43253975244，当前status=queued、conclusion为空，尚未执行。链接：https://github.com/NorthBoundWisdom/BCR2000Dev/actions/runs/43253975244 。没有发起重跑、取消他人任务或换runner；监督继续跟踪该唯一最终run，不提前声称CI通过。

## R6-06（2026-11-13）：CI全部testTarget逐模块新进程隔离

最终27d远端run43253975244已通过两处编译、GUI原例、queued-start回归与aggregate严格汇总；仅旧realScheduler短lease lag0.11523875未<0.1（532中1失败）。保留build/qr-review/bcr-27-final-first.log；没有改100ms断言/runner或盲目刷新同SHA。

### 原样证据与方案

先单独原样执行swift test --filter '^BCRProviderAdapterTests\.'，Adapter66/66通过，49.017s；旧realScheduler2.872s、新queued-start0.461s均pass，成功输出不打印精确lag，所以只能据原断言确认<0.1，不能捏造数值。build/r6-isolated-adapter-original.log。真实现代Swift输出另有四个零case bundle；swift test list真实列出全部532 canonical selector。单次本机通过仍不能证明CI原失败一定由GUI/Codex残留引起；可证旧CI把五模块混一进程，而现代本机已分bundle独立，隔离测试进程可消除跨模块actor/后台任务污染风险。

经监督授权，在构建工具范围落独立提交 **`ed213e1355f40ac2f13dc7f059743036ae384c2f`** fix(ci): isolate every test module in a fresh process。开工/提交前fetch同步，无新后继/无rebase，本窗口不push/tag。

- 从manifest枚举全部五testTarget；先swift test list发现每模块完整selector inventory，未知/重复/空/缺模块直接失败。
- 按模块regex依次启动五个新swift test进程；每次实际case started/terminal的规范化ID集合必须精确等于该模块全部inventory，既不漏也不多。即使前模块失败仍运行其余模块，所有模块/总数汇总，任一失败非零。
- 兼容aggregate与split；现代filter的其他已知bundle仅当完整0case/0fail/0unexpected且无case时作为placeholder，不接受其他正数模块。忽略filter、空结果、漏case、缺terminal、未知module、计数矛盾均失败。
- 兼容旧过滤可能无物理bundle、仅Selected tests完整根suite的结构；**仅显式exact inventory+单module**可用，完整唯一start/terminal/count且case在根范围内、0fail/0unexpected/exit0。unfiltered没有inventory绝不走该路径。Selected正/截断fixture明确是从真实66case构造的结构衍生，不冒称旧Mac实际运行。
- 新fake runner测试用真实新进程/PID和命令记录证明每module独立；aggregate/split/Selected三布局正例、忽略filter/空/漏case负例、缺/重/未知inventory全部覆盖。保原测试断言；原CLI假runner扩展支持list/filter协议，以继续验证同一旧断言。

### 最终验证与本机MCP事实

summary16、完整workflow **87** 通过。新的macos_workflow test真实五进程全量：PluginHost11/Core271/Console158/Domain26/Adapter66，总 **532/532，5/5模块，0失败**；build/r6-isolation-final-ci-test.log。ensure/setup/compileall、native ad-hoc build/双语smoke均过，client6/边界20/命令/格式diff过，无warning。所有测试用例与阈值原样，GUI生产与public runtime仍27d，无新增调度实现变化。

该轮末尾原生MCP两次原样启动在15s内无listener（app存活、app.log空、端口18787无占用），保build/r6-isolation-final-ci-mcp.log、...-retry.log及case-cewehfl8等。停止刷跑后，第三次仅作自有app采样诊断、仍原样命令/端口/15s，这次初始化与两协议smoke通过（build/r6-mcp-diagnostic-attempt.log）。早期sample显示SwiftUI/AppKit NSApplication初始化/动态加载阶段，IOConsoleLocked=false；采样发生启动约0.1s，**不足以证明前两次确切根因**，不声称GUI生产已修。自有app sample/socket/identity在build/r6-mcp-owned-*，没有触碰其他app。

监督预审通过CI-tool方向，已接收最终SHA准备唯一新run验证；不以本机532过替代远端，未取消/重跑/换runner。新q-b6 clean包将source_commit固定ed213e1，旧q-b5保持历史。

## R6-07（2026-11-13）：CI构建工具逐模块新测试进程

最终27d远端run43253975244只剩旧realScheduler短lease0.11523875未<0.1，532中1失败；旧GUI原例、queued-start回归、aggregate汇总均通过。原样独立Adapter66/66及其原100ms断言本机通过，只能证明该次不复现，不能证明原CI确定是一次性抖动或精确定位GUI/Codex污染。经监督授权采用CI测试进程隔离修复，**不改runner、任何case/阈值或GUI生产调度**。

独立提交 **ed213e1355f40ac2f13dc7f059743036ae384c2f**，仅configs/macos_workflow.py与BuildWorkflowTests/fixtures/helper。提交前fetch同步，无新后继；监督已审实际diff并快进推送27d..ed，main同步干净。本窗口不push/tag。

- manifest枚举全部五testTarget，swift test list先发现532个精确canonical selectors，未知/重复/空/缺模块inventory全部拒绝。父进程按manifest顺序启动五个fresh swift test --filter '^<escaped module>\.'，不并行、不跳case、前模块失败仍执行其余模块。
- 每次严格核对该module所有实际started/terminal ID与inventory**精确相等**，因此忽略filter、空选择、少跑/多跑case均失败；合计532、5/5模块，任一失败仍非零。
- 兼容旧aggregate与新split。现代过滤输出的其余已知bundle只有完整零case/零failure/unexpected且无case时可视为placeholder，不接受被遗漏的正数模块。另安全兼容旧过滤可能只有Selected tests而无物理bundle：只在显式exact inventory、expected单module、唯一完整root、case完整封闭在root内、计数匹配、0fail/0unexpected/exit0时接受；unfiltered绝不放宽。
- 新fake runner以真实独立子进程/PID证明每module分进程，三布局aggregate/split/Selected正例与忽略filter/空/漏case、缺/重/未知inventory负例均覆盖。原所有summary/CLI断言保留；旧fakeCLI扩展list/filter协议以维持原断言意义。旧Swift6.0 CLI支持list/filter已由监督独立help验证，不降级命令。
- 新fixture记录真实现代Adapter66过滤输出（四其他模块完整0case）及真实532 selector清单。Selected根正/截断fixture明确标结构衍生，不冒称旧Mac原始捕获。

最终summary **16** /workflow **87**通过；实际新的五fresh进程完整 **532/532**：PluginHost11/Core271/Console158/Domain26/Adapter66。build/r6-isolation-final-ci-test.log明确每模块完整数=discovered数，完整总数=532。ensure/setup/compileall、native ad-hoc build、双语smoke、client6/边界20/命令/格式diff通过，无新warning。

本机原生MCP两次原样15s超时后停止刷跑，第三次仅作自有app采样诊断、仍原命令/端口/15s，初始化及两协议smoke通过。原两次失败、sample/identity/socket与诊断pass日志均保留，早期AppKit初始化sample不足以证明前两次根因；没有GUI生产修复或放宽超时。详见上一节R6-06事实。

public runtime/SDK仍27d，同共享cc37282。监督跟唯一新CI，远端结论后补；不把本机532通过替代旧工具链隔离运行证据。q-b6用现有同runtime release增量--skip-build物化新clean HEAD metadata，保q-b5历史，外部15/旧14/285继续。

### 最终远端验收关闭（2026-11-13）

监督已核对唯一最终GitHub CI **run43263334900**：head精确 **ed213e1355f40ac2f13dc7f059743036ae384c2f**，status=completed、conclusion=success，所有checks完整通过（包含旧Swift工具链的五模块进程隔离全量及后续原生构建/smoke/MCP步骤）。链接：https://github.com/NorthBoundWisdom/BCR2000Dev/actions/runs/43263334900 。没有以重跑旧必失败SHA、删/放宽时限、跳case或换runner取得结果。

监督已独立复算q-b6双manifest3d89a60f…/2b59334b…的40/39文件、SDK9c9ca834…及共享cc37282对象；B ed与C最终clean报告的四fixture285步、11个规范化语义字段差异0，正式proof已冻结。q-b6最终交付hash完整值见本交接后续最终交付记录；旧M1.2/q-b3/q-b4/q-b5与全部失败/诊断证据继续保留。

源码工作至此收尾：main与origin同步、HEAD保持ed213e1，无后续源码修改、无tag/Release。本节仅追加交接，远端CI验收不再pending。真实硬件、GUI人工、Pipe升级/Worker整链仍未声称通过，交由原已划定的消费方/后续验收范围。

### Q-B6最终交付索引（2026-11-13）

目录 /Users/ethan/Documents/AstroController/BCR2000Dev/build/q-b6-provider，source_commit=ed213e1355f40ac2f13dc7f059743036ae384c2f、source_dirty=false，contract/profile1.3、SDK1.3.0、sharedcc37282。

- manifest.json SHA256 `3d89a60f60167fcb0e0a59b7a40f56a227b6d88b57961aa5e15b8e1c2f4c8ebb`（40文件）
- surface-control-manifest.json SHA256 `2b59334b3022699216603690f33119fae65526484e1c079874dfc65ecc480a30`（39文件）
- SDK zip SHA256 `9c9ca8347a0b4e77cd5f866ec7ed14e1cf3f7ad9dec97acb9cdfa46abc1c7d10`

源树外 /private/var/folders/cb/cf3_rmv97kv99797gkrb17q40000gn/T/astro-q-b6-mo3v5333/provider 的双manifest全部文件hash/shared对象/SDK源码/default+custom describe通过；实际外部transport15/15、旧Provider14/14、文档原样启动与最小消费者通过，token删除，执行后hash复算不变。四fixture40/65/83/97全部cleaned213/dirtyfalse通过。源树build/q-b6-artifact-summary.json、q-b6-external-path.txt、q-b6-external-verification.log、q-b6-clean-fixtures.log、q-b6-examples.log；external父目录transport/report.json、transport.log、blackbox.log/、documented-startup.log、minimal-consumer.json为最终证据。

## T-B 阶段一（2026-11-13）：T-B1 / T-B3 / T-B5

开工工作树干净，fetch 后仅 ff-only 从 ed213e1 到硬件后继 **4bb5939**（11 提交）；未读写旧检出。每提交前再次 fetch，远端仍 4bb5939，无 rebase。

- **T-B1**：最新硬件后继没有暴露模拟生产回归。五 fresh Swift 进程 **538/538、5/5 模块**（PluginHost11/Core271/Console164/Domain26/Adapter66），四 fixture **40/65/83/97 =285 步**全部通过。workflow **90**、Python client **6**、边界 **20**、命令校验、compileall、全仓格式、diff检查通过。原生 ad-hoc build、离屏双语1200×760 smoke、原生 MCP 双协议全部通过。日志 `build/t-b-evidence/{swift-baseline,workflow-baseline,native-baseline,smoke-baseline,mcp-baseline,format-final-stage}.log`。
- 默认配置 debug 临时包 `build/t-b-baseline-provider`（仅阶段性测试输入，dirty=true，不作为正式交付）真实 transport **19/19** 和旧 Provider 黑盒 **14/14**通过。新增4条兼容用例外，其余15条断言未变，lease deadline/loaded expiry 原阈值未放宽。日志 `transport-baseline.log` / `blackbox-baseline.log`；完整报告 `build/t-b-baseline-transport/report.json`。
- `verify_simulation_roles.py` 只读导入 Pipe 当前解析器时 **失败**：`invalid_mapping_config / Unsupported contract version allowlist`。当前 Pipe 只接受1.2，本轮宿主1.3；此为已知消费版本缺口，没有改 Pipe、consumer mapping、硬件代码或版本来伪造通过。完整失败 `build/t-b-evidence/roles-baseline.log`。不属于本轮硬件回归，转监督处理消费方采用。
- **T-B3** 提交 **df4888e** `test(surface): check frozen SDK and legacy wire compatibility`。从指定历史交付只读载入两个 ZIP：SDK1.1.0 sha256 `1dcc3ce363c7d0b7db4a1c87d0c7827753987164e6c615b3306b00c51bcd7e85`，SDK1.2.0 sha256 `75edcfcb26560fd18fa6f91277d6a4d2cd6468f18b680a0421416bf8390c1bc1`，均匹配。新解释器直接导入原 ZIP，二者真实 discover 均拒绝1.3，`unsupported_contract`，因此**旧 SDK 不可直接连接1.3**，没有声称 SDK 往返通过。另用不依赖SDK的 JSON-RPC 1.1/1.2请求形状完成发现/快照/global CAS输入/反馈/事件/held输入/静默续期/释放；1.2另省略反馈序号，各4事件。CI新增真实打包与transport命令；CI无历史ZIP时明确 skip 两条SDK探测并保原因/hash，旧wire仍跑，hash不符必失败。不提交旧ZIP。
- **T-B5** 提交 **1435684** `docs(surface): separate current behavior from profile history`。正文统一当前1.3语义，修正input/global CAS说明，保留历史1.1/1.2 mapping pins并移至“历史”；明确SDK与wire不同结论；链接受管共享包 docs/versioning.md（待T共享锁升级后生效）。

阶段一无产品运行时行为变化、无硬件修改、无测试断言删除/放宽；未push/tag，main ahead2。正式cleanHEAD统一交付/符合性报告等待监督通知共享SHA与约定。最终提交的完整CI命令会在后续阶段再次执行，远端CI由监督推送后核对，不把此本地结果当远端通过。真实硬件、GUI人工、Pipe Worker整链未验证。已有交付目录未删除。

## T-B 最终交接（2026-11-13）：T-B2 / T-B4 与全部 T-B 收尾

### 提交与范围

最终 **bfa11511f2ad02b8202e14633af346d6b6ad323d**，共享锁 **c6b3083de6e96a8315aee58c7bf18d97003aa21a**。阶段一提交 df4888e / 1435684 保持，另有：

- **853aec3** `feat(surface): bundle conformance checks and indexed deliveries`：按监督同意将 T-B2+B4 作为一组完整可独立工作的交付改动提交。保留原 `--output` fresh-only 语义和原 stdout 字段；新增 `--output-root`。私有临时目录构建完整文件后，使用 `<root>/.index.lock` 原子 mkdir 排他锁覆盖目录发布和 INDEX 读改写；token+dev/inode 验证只释放自己的锁，bounded 30s，不按 age/PID 误删外锁。索引严格拒非JSON常量、重复property、坏字段、重复key/path；SDK要求x.y.z。完整full SHA 防短名碰撞；同key重建替换且保留另一host。临时索引flush/fsync后原子replace；失败恢复原目录，恢复本身若I/O失败保留原件并明确报告恢复路径。
- 同提交将符合性检查器两个模块与 SDK 本体放入确定性 zip，host-owned `conformance-roles.json` 为四fixture各自角色subset；blocked_input 对应 `pushEncoder.1.6`，真实 `accepts_input:false`，和进程内runner首个不可输入控件一致。无静态writer ID猜测。复制conformance文档/schema、versioning/CHANGELOG/release-checklist并覆盖shared源hash；文档补统一出口/检查器用法。
- **bfa1151** `fix(surface): include delivery convention in handoff docs`：root/A交叉审查发现versioning.md链接delivery文档未随包；独立补 `surface-control-delivery.md`，双manifest与shared源hash覆盖。仅打包文档补齐，无Swift/runtime/合同变化。

开工及每提交前fetch，origin始终4bb5939；没有分叉、没有rebase，未改写任何已推提交。本窗口**未push/tag/Release**。未修改硬件/GUI生产代码、设备预设、Provider1.0合同或四fixture；未删/放宽原断言。所有旧build交付目录保持。

### 本地验证与精确范围

在clean **853aec3**上按 `.github/workflows/ci.yml` 顺序完整运行：ensure/setup/compileall、workflow **99/99**（原90+index9）、五fresh Swift **538/538、5/5模块**（PluginHost11/Core271/Console164/Domain26/Adapter66）、native ad-hoc build、离屏双语1200×760 smoke、原生MCP双协议、`build/ci-surface-provider` debug打包、真实transport **19/19**、diff检查全部通过。`build/t-b-evidence/*-final-head.log` 保留各条结果，无编译warning。

文档单行后继 **bfa1151** 按监督明确裁定不重复无变化Swift538；重跑相关workflow **99/99**、格式、compileall、client **6/6**、边界 **20**、命令校验/diff均过。另在最终clean bfa HEAD重跑 `SharedSurfaceScenarioTests` **4/4**，刷新四fixture **40/65/83/97=285步**全部pass，全部metadata `host_revision=bfa1151… / host_dirty=false / shared=c6b3083…`。原报告在 `build/surface-control-software-v*-report.json`，冻结副本 `build/t-b-evidence/inprocess/`；log `clean-final-fixtures.log`。正式release打包与重复同key重打包通过；详见 `package-unified-final.log`、`package-unified-repeat.log`。

九项index测试覆盖：两真实子进程并发保留双方、重复key替换、坏JSON/NaN/duplicate JSON property/SDK坏版本/重复entry/fullSHA短名碰撞不改原件、首次与替换index失败rollback、build失败无公开partial、外锁timeout不删、锁被替换后不删successor、恢复本身失败仍保留旧件。root额外跨两host实际8子进程并发审查通过，正式证据由root维护。

### 正式交付、索引和哈希

目录：`/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-bfa1151`。

- root `manifest.json` SHA256 **43994d17e848a22a701954c875dae9de332d3e7273a51987ca7cf3d0a9dd4c16**，覆盖 **47** 文件。
- `surface-control-manifest.json` SHA256 **841fcd12e50a4522158f70a62debd2714147109609622191109d2b4d37991cad**，覆盖 **46** 文件。
- `surface-control-sdk-1.3.0.zip` SHA256 **49cdbad96f453e408895f61ab7cc325a6d5850a5ea1aaa5161649df15c28cf1a**。
- contract/profile **1.3**、SDK **1.3.0**、default mapping **ef0e106767594759**，source_commit=bfa1151完整SHA、source_dirty=false、shared=c6b3083完整SHA。

`../deliveries/INDEX.json`条目host=`bcr2000`、path=`bcr2000-surface-1.3-bfa1151`、manifest_sha256如上、contract_version=1.3/sdk_version=1.3.0、两完整SHA、profile_id=bcr2000.mock/profile_version=1.3、generated_at=`2026-11-12T18:02:24Z`。实际重复打包同key后count仍 **1**，其他host条目key集合保持，双manifest内容/hash稳定；manifest与surface manifest逐文件hash复算全部匹配。文档delivery.md确实在两份文件清单与shared源清单。完整机器摘要 `build/t-b-evidence/artifact-summary.json`。

### 源树外符合性与兼容证据

源树外目录 **`/var/folders/cb/cf3_rmv97kv99797gkrb17q40000gn/T/astro-t-b-final-hceiwcnn`**。里面的provider目录为正式交付副本。直接以bundled zip为PYTHONPATH运行 `python3 -m surface_conformance`，使用bundled per-fixture角色文件，MCP2025-11-25并固定BCR-Provider-Id；没有从Sources导入运行时代码。报告在该目录 `surface-control-software-v*-live-report.json`，每步包含passed/failed/skipped及原因。

| fixture | live pass | live skip | live fail | clean inprocess pass |
| --- | ---: | ---: | ---: | ---: |
| v1 | 15 | 25 | 0 | 40 |
| v1.1 | 17 | 48 | 0 | 65 |
| v1.2 | 27 | 56 | 0 | 83 |
| v1.3 | 29 | 68 | 0 | 97 |
| 合计 | **88** | **197** | **0** | **285** |

每个live pass的 `(scenario,step)` 都与最终clean进程内对应step pass关联；197个skip都有原因。原因是private engine atomicity、不可配置journal容量、进程内fault注入、exact injected clock/process操作、成功mutation跳过后的状态前提，以及1.3静态map缺trusted public writer IDs（7步）。原子断言probe在提交请求前skip，不把公开可观测子集冒充完整atomic通过。没有补writer猜测报告。分类计数保存在 `build/t-b-evidence/conformance-skip-summary.json`，外部 `conformance-summary.json` 与 `*-checker.log` 保存逐fixture证据。

外部proof精确要求SDK zip成员集合 **仅3项且无重复**：`surface_conformance/__init__.py`、`surface_conformance/__main__.py`、`surface_control/__init__.py`；三者逐字等于 `git show c6b3083:<shared path>` 的锁定Git对象，并逐项匹配manifest shared源hash，不只检查版本号。执行前后全部交付file hash保持。C已消息交叉确认其正式包SDK zip同SHA、四fixture static map counts相同。

复制到源树外的transport harness **17pass+2skip**；两skip是源树外确实不存在历史冻结SDK ZIP，明确原因+原hash，原始1.1/1.2 wire往返仍真实通过。源树内最终CI transport **19pass**包含两原ZIP真实SDK发现拒绝事实。外部旧Provider1.0黑盒 **14/14**。外部 `transport/report.json`、`transport.log`、`blackbox.log`为证据，汇总 `build/t-b-evidence/external-final.log`，路径记录 `external-path.txt`。临时token文件已删除，所有本轮自有provider在finally停止，未触碰其他服务/容器/旧卷。

旧SDK结论不变：冻结1.1.0和1.2.0的原始白名单均 `unsupported_contract` 拒1.3，**不宣称旧SDK可往返**；协议请求形状向后兼容。CI上无历史ZIP会明确skip两项，坏hash仍fail。Pipe只读角色解析最终再跑仍exit1、`invalid_mapping_config / Unsupported contract version allowlist`，`build/t-b-evidence/roles-final.log`与`roles-final-status.json`保留；Pipe1.2采用缺口由消费窗口处理，未改其源码或伪造版本。

最终远端BCR CI仍由监督推送后核对；本地没有push权限授权，不以本机通过代替远端完成。共享c6b3083远端macOS/Linux CI已由监督核对success（run43274304577）。真实硬件、GUI人工与Pipe Worker整链未验证。

## T-B CI 后继修复（2026-11-13）：06952e0，原失败与隔离边界

**重新打开的事实**：最终阶段件 bfa1151 的远端 run **43276220087** failure，不能把此前本机通过当作最终完成。只读 `gh run view --log-failed` 原输出保留 `build/t-b-evidence/ci-bfa-failed.log`。完整538 inventory都执行，536通过、两项失败：

1. `ConsoleRefreshTests.testHardwareBurstsPublishOnceAndFollowLatestTouchOnNextFrame`，原第44行，50ms观察后 publications 0 != 1，case0.784s；原40/50/50ms等待未改。
2. `SurfaceControlHoldTests.testRealSchedulerExpiryLagStaysSmallForLongAndShortLeases`，原第321行，0.2s租约实际lag **0.11722083333330602s** 未<原 **0.1s**，case3.024s。绝对SuspendingClock deadline+2ms tolerance生产实现原样，没有相对等待回归证据。

此CI中Adapter66耗108.5s，四个同步fixture本身37s；同一module进程里的前序fixture会创建后台任务，adapter/mock/output的deinit又明确把cancel/removeObserver以Task入MainActor。case方法返回不等于这些异步清理已完成，但仅凭日志不足证明两失败唯一由此导致。没有将失败简单称flake，没有重跑旧CI碰运气，没有上调等待或断言。

### 可复现证据和独立修复

在监督先审拟方案、明确授权仅CI runner/测试后，新增真实 `BCRSurfaceControlAdapter` 销毁路径诊断：旧fixture注入150ms慢cancel，弱引用已nil时cancel尚未开始；紧接着使用原 `defaultHoldScheduler(.01)`，取消工作仍在MainActor队列中并污染后续timer观测。第一次完成版实测cleanup159.43ms/lag149.64ms；完整测试中cleanup160.03ms/lag150.22ms。诊断从cancel closure和timer callback分别发出CheckedContinuation真实完成信号并await，不把固定sleep/yield当清空屏障；返回前这两项实际完成。日志 `ci-fix-queue-probe-complete.log`、`ci-fix-swift.log`。这是**可复现的污染路径证明，不能据此宣称旧CI的唯一实际因果**。初次探针编译缺self错误及修正后的日志都保留，未隐藏。

独立fix提交 **06952e0b292f830ba27a7ffb87786da4c70f3881** `fix(ci): isolate timing cases from prior actor cleanup`，仅五个CI/test文件；**生产Sources、GUI、default scheduler、原ConsoleRefreshTests、原HoldTests及其40/50/50ms、100ms/500ms时间/行为断言均未改**。

- 四个原时间敏感selector各自fresh进程：ConsoleRefresh一例、Hold短租约/长短lag/queued-start三例。其余535例仍按module分组；新增诊断使本次discover=**539**，共**9 fresh批次**，不是硬编码总数。
- `ISOLATED_TIMING_CASES <= discovered`全局强校验，删/改名或整个敏感module消失都红。分配subset两两不交且全并集=discover；每批regex锚定转义selector，所有实际canonical started/terminal集合必须精确等于其分配subset。汇总再以实际规范化selector全局核对并集/不交。
- 忽略filter、空、漏/重/未知case、未知bundle、计数/exit错误或启动异常都红，任一批失败仍尝试剩余全部批次。保留原aggregate/split/Selected三布局的严格解析断言，不换runner。
- 新真实fake子进程正负测试覆盖3布局的独立PID/精确分区、漏/重/多/空/unknown/非零exit/忽略filter、启动异常仍继续，以及case与整敏感module消失。老generic parser fixture在测试helper显式使用空policy；新增timing测试显式注入完整生产policy。历史raw aggregate fixture字节/原断言不变，仅其fake CLI inventory补录历史捕获时尚不存在的required selector。
- 顺便删除SharedSurfaceScenarioTests中一处无throw的`try`，消除旧Swift CI已报告的warning，无断言/语义变化。

### 本地完整验证与推送责任

summary/runner **21/21**、workflow **104/104**、新完整Swift **539/539、5模块/9批**全部通过，分配为11/271/163/1/26/64/1/1/1，各case精确执行一次。完整本地CI链还包括ensure/setup/compileall、原生ad-hoc build、离屏双语smoke、原生MCP双协议、真实debug package+transport **19/19**；client6/边界20/命令/格式/diff均过，完整日志 `build/t-b-evidence/ci-fix-*.log`，无编译warning。为保留既有产物，CI最后两条本机输出路径仅换成新的 `build/t-ci-fix-precommit-{provider,transport}`，未删旧目录。完整链在与069提交内容精确一致的precommit工作树运行。

开工/提交前fetch均与已推bfa同步，无rebase、不改写历史；本窗口仅本地提交。监督实际读diff后推送069，唯一新run **43280392786**已启动，最后通知queued；**远端结果由监督核对，本文不提前称通过**。新进程测试隔离改善独立性，不承诺任意繁忙MainActor/OS负载下都满足100ms。

### 最终clean069产物与外部proof

clean069上四fixture再跑 **4 tests / 285 steps**全部pass，报告metadata全部069/dirty=false；冻结在 `build/t-b-ci-fix-evidence/inprocess/`，`clean-fixtures.log`。新统一件：

`/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-06952e0`

- manifest SHA256 **2f685825715f408c24910163d56a14b0c17f01cd3e071139cf4be11eda53b456**（47 files）
- surface manifest SHA256 **df5bf21f65676e1f7915d7bcd887b35020b267b0bc89489bc0c5e7191e7a1046**（46 files）
- SDK zip SHA256仍 **49cdbad96f453e408895f61ab7cc325a6d5850a5ea1aaa5161649df15c28cf1a**，精确同C。
- INDEX新条目host=bcr2000/path=bcr2000-surface-1.3-06952e0、full source=06952e0b292f830ba27a7ffb87786da4c70f3881、shared=c6b3083de6e96a8315aee58c7bf18d97003aa21a、contract/profile1.3、sdk1.3.0、profile_id=bcr2000.mock、manifest哈希如上、generated_at=`2026-11-12T18:30:43Z`。旧bfa阶段件、索引条目和失败/通过历史证据均保留，未删改。

源树外目录 **`/var/folders/cb/cf3_rmv97kv99797gkrb17q40000gn/T/astro-t-b-final-dm171v_p`**。同前方法只用bundled SDK/checker/map，对四fixture分别 **15/25、17/48、27/56、29/68（pass/skip）**，合 **88pass/197有原因skip/0fail**，88个pass逐step对应clean069进程内通过。SDK恰好3成员集合/无重复且逐字匹配锁定shared Git对象及每源hash，双manifest全部file hash执行前后不变。外部transport **17pass+2历史ZIP缺失明确skip**、旧Provider黑盒 **14/14**。临时token已删，自有Provider finally停止。完整机器摘要/路径/日志在 `build/t-b-ci-fix-evidence/{artifact-summary.json,external-path.txt,external-final.log}`，外部 `*-live-report.json`、transport/report.json、blackbox.log为原始证据。

本后继没有改Pipe/硬件/合同，没有新业务行为变化，没有额外扩跑无变化轮次。Pipe整链与旧SDK白名单的历史结论由监督结合新报告维护，本窗口未改消费方版本来刷绿。

## T-B 通用 XCTest worker 后继（2026-11-13）：d8e15a4

### 069 指定 CI 的新失败与裁定

069 指定 run **43280392786** 未通过；原四个敏感隔离case这次均通过，539个case完整执行。新的失败是同一个 `SSEStreamTests.testBurstCoalescesIntoOneLatestValueEvent` 中两条原断言：第84行frames/writes.count **1 != 2**，第88行latest value **0 != 100**，case0.665s。原80ms等待与两断言保持，未把它加入失败白名单重跑碰运气。原日志在监督 `build/t-review/bcr-ci-069-failed.log`，069阶段件保留。

只读核查：parameter observer在server.init同步注册，openEventStream把stream加入与写initial snapshot都在同一actor同步调用栈完成，因此没有“activeStreamCount已1但observer尚未注册”的订阅空窗。relative16ms eventTask与writer completion各另Task入MainActor，日志只能证明80ms观察时仍未完成某段异步工作，不能唯一定位其实际延迟环节。本轮没有盲改产品16ms调度、Provider1.0聚合语义或GUI生产。

监督选择**标准SwiftPM单worker、所有XCTest各自fresh进程**，取代四case白名单，而不是不断机械追加失败case。所有生产Sources和原测试时间/行为断言不变；没有换runner或增加CI timeout。

### 源码、CLI、PID与完整成功child证据

- 已只读获取SwiftPM **6.0.3 RELEASE官方源码**，精确commit **bc689418acad746af6f2e24e6bef640e411d9bd7**，文件 `Sources/Commands/SwiftTestCommand.swift`。其num-workers选项传numJobs，worker while循环每个UnitTest新建TestRunner，testAt内新AsyncProcess并launch；1 worker是串行，每case仍是新进程。引用：[worker循环](https://github.com/swiftlang/swift-package-manager/blob/bc689418acad746af6f2e24e6bef640e411d9bd7/Sources/Commands/SwiftTestCommand.swift#L1094)、[process launch](https://github.com/swiftlang/swift-package-manager/blob/bc689418acad746af6f2e24e6bef640e411d9bd7/Sources/Commands/SwiftTestCommand.swift#L936)。原文件/commit记录在ignored `build/t-b-evidence/swift603-*`，不是额外开发检出。
- 本机实际Apple Swift **6.4.2** CLI支持已验证。选择同一个SSE binary内的backpressure与burst两例，采到实际xctest PID **92216 / 92238**，同SwiftPM父91850；两case确实不同进程。命令、PID/PPID/完整argv与原raw/XML保留 `ci-next-worker-pids.{json,log,xml}`，sidecar一并保留。没有把本机运行声称为6.0.3运行。
- 关键：6.0.3 xUnit由队列UnitTest+退出状态合成，不能独立证明实际case非空/未skip。本轮明确使用 **--verbose**（官方shouldOutputSuccess路径）保存每个成功child原始输出；真实两case完整Selected root/start/terminal/计数实证在 `ci-next-verbose-probe.log`，源于真实执行的精简preamble fixture进入仓库，原完整log仍保留。只规范化fixture末尾空行/LF，病例、计数与时间未改。

### 独立提交、校验层与覆盖迁移

最终独立提交 **d8e15a4cb7cfc5ec0ae2cff25d6917966acee0d4** `fix(ci): verify fresh XCTest workers against actual results`，10个CI/Python/测试fixture文件，无Swift生产改动。提交前fetch与origin069一致，无rebase/改写已推历史；本窗口不push，监督已审并推d8e。

1. `swift test list`先构建并发现完整inventory；当前5个稳定test module必须同时出现在manifest与discovery，任一删除/改名/空都fail；新增module/case自动全纳入。四case白名单及生产dead policy彻底移除。
2. 唯一标准执行命令使用 `--skip-build --parallel --num-workers 1 --verbose --xunit-output <new run path>`，没有filter省略case。539个raw进度编号必须恰好1..N、total一致、selector集合精确等于discovery。
3. 按进度顺序绑定每个完整实际Selected child root，再调用原 **summarize_tests** 验证actual canonical started/terminal exact singleton、非空、0fail/0unexpected，保旧aggregate/split/Selected布局校验。每层suite的实际case数与Executed摘要也逐层核对；所有worker actual并集精确等于inventory且不交。
4. primary XML testcase集合/顺序/count/状态与进度及raw共同核对；真实driver exit必须0。拒duplicate/unknown/missing、不一致suite/root counters、failure/error/skipped、未知status/result/outcome/disabled等属性、非空text/tails、异常duration。Selected spans外的任何XCTest suite/case/Executed摘要均拒，不能藏晚到failure。
5. Swift Testing sidecar必须存在、所有suite全0且无testcase；当前没有Swift Testing测试。未来非零需要单独支持隔离，不会把XCTest单worker错误扩大为Swift Testing保证。
6. 每次独有 `build/test-runs/run-*`，执行前不允许旧XML存在；保留inventory.stdout/stderr/json、完整swift-test.log、primary/sidecar、execution.json（真实exit/耗时）。**verification.json仅在全部校验成功时生成，是成功摘要**；失败仍保完整raw/XML/inventory/execution及CI错误，监督明确裁定这足以审查，不为此扩提交。
7. CI新增 `always()`上传 `build/test-runs/`，upload-artifact **v7.0.2 pinned cf430e030ddbb5b0abf93d22962f4752f3646cd9**，7天，缺件error；这是诊断artifact，不是Release，不含凭据。

覆盖迁移明确如下：旧raw aggregate/split/Selected parser正负fixture及其断言继续保留；旧“每module独立PID”增强为**每case独立PID**，旧忽略filter/漏case/空选择负例增强为进度/XML绿仍必须拒actual多跑/漏跑/0test；四timing专用分区/rename/whole-module白名单测试退休，换成全动态case exact、5稳定module manifest/discovery缺失矩阵、新module/case全纳入、实际exit非零、driver异常、旧report禁止复用。另新增6个真实worker-format parser用例（含大量subcases），覆盖greenXML+raw skip/0/wrong/duplicate/截断/嵌套计数矛盾、late summary、hidden XML状态/文本、非零或缺sidecar。不是留名义pass丢失保护。初版负例发现并修了嵌套class suite计数矛盾的缺口；原失败log与最终通过log分开保留。

### 本地完整验证与时耗

- 原summary/runner更新后 **22/22**，新增worker parser **6/6**，完整workflow **111/111**通过。
- 真正标准single-worker full run **539/539**，实际539个fresh XCTest child；5 module 11/271/164/26/67精确完整；raw+primary+sidecar+真实exit共同通过。worker阶段实测 **175.55843979198835s**，没有超过原20分钟job预算。原始完整artifact目录：`build/test-runs/run-g3hx15wn/`；全量console日志 `build/t-b-evidence/ci-next-full-swift.log`。
- ensure/setup/compileall、原生ad-hoc build、双语离屏smoke、原生MCP双协议、真实debug包transport **19/19**、client **6/6**、边界20、命令、格式与diff全过；`ci-next-{ensure,setup,native,smoke,mcp,package,transport,client,boundaries,commands,format}.log`。
- 本机为保留旧件只用新路径 `build/t-ci-worker-precommit-{provider,transport}` 代替已存在的CI输出目录；未删旧件。SwiftPM --verbose的两行manifest命令trace自身带warning前缀，完整保留；不是新的Swift源diagnostic warning。
- 完整539在与d8e提交精确相同代码树上运行；commit hook仅规范化新fixture末尾空行，相关parser6再过，没有为生成commit重复539、改时间阈值、丢log或刷旧CI。

### 最终clean d8e交付与源树外证明

新目录 `/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-d8e15a4`，source d8e15a4完整SHA、dirty=false，共享仍c6b3083、contract/profile1.3、SDK1.3.0、mapping ef0e106767594759。

- manifest SHA256 **bc8a3807b88f387906cac5c53410145c742e6cc21fe01bcb1959a3a9dafaef6f**（47 files）
- surface manifest SHA256 **46c6a6c7325c7d7e570faefc70c11f08d50bbfa265c42a789668199ff8a68ed9**（46 files）
- SDK zip仍 **49cdbad96f453e408895f61ab7cc325a6d5850a5ea1aaa5161649df15c28cf1a**（同C）
- INDEX新条目path=bcr2000-surface-1.3-d8e15a4，full source=d8e15a4cb7cfc5ec0ae2cff25d6917966acee0d4、full shared=c6b3083de6e96a8315aee58c7bf18d97003aa21a、contract/sdk/profile字段同上，generated_at=`2026-11-12T19:14:50Z`，manifest哈希如上。bfa/069旧阶段件、条目和所有失败证据保持。

clean d8e四fixture再次 **4tests / 285steps**全pass，metadata d8e/dirty=false，冻结 `build/t-b-final-worker-evidence/inprocess/`。源树外副本 **`/var/folders/cb/cf3_rmv97kv99797gkrb17q40000gn/T/astro-t-b-final-4_9o_nuh`**：bundled checker四fixture **15/25、17/48、27/56、29/68（pass/skip）**，合 **88pass/197有原因skip/0fail**，每个pass逐step对应clean inproc；SDK恰3成员逐字等锁定Git对象和shared源hash，payload全部file hash执行前后保持；外部transport **17pass+2缺历史ZIP明确skip**、旧Provider **14/14**。token已删，自有process finally停止。完整摘要/日志/路径：`build/t-b-final-worker-evidence/{artifact-summary.json,external-final.log,external-path.txt}`，外部原始报告同前命名。

监督指定远端d8e **run43287814198**已启动，本文最后通知仍待结果，不提前宣布success。没有把通用进程隔离说成任意OS负载下80/100ms绝对保证，也没有声称已唯一定位原CI延迟根因。未改Pipe/硬件/Provider1.0语义/生产代码或发布标签。

## K-B（2026-11-14）：Provider 输出授权、计时取证、Mock trace 与回归

### 状态、提交与范围

开工 fetch 后 `origin/main=5564f174730af36021d233241925ed40a7a1e095`，本地从 `9575c0a` ff-only 前进22提交；开工工作树干净，无自有未推送提交。每次提交前均 status+fetch，origin 未前进，无 rebase。结束 origin/main 同上；最终 HEAD `6c01be8cd8743276e73cd29455d7a50263ce0cd3`，main 领先3提交、无落后、工作树干净。未 push/tag/Release。

- `2d91a7025fa9ede38d54222e6b844d6c411ad76c` — `fix(provider): require explicit hardware output policy`：K-B1，`SurfaceSession.swift`、`ProviderService.swift`、README、新策略测试与无设备CLI验证脚本。
- `84420da264370310bd805213af6c09997b643912` — `test(trace): add mock behaviour trace fixtures`：K-B3，生成/逐字节比较测试、6份JSON和字段README。
- `6c01be8cd8743276e73cd29455d7a50263ce0cd3` — `test(regression): cover shared surface scenarios`：K-B4，新增T03/T12回归；其他通过场景复用已等价覆盖的用例，未入库失败见下文。

| 任务 | 状态 | 结果 |
|---|---|---|
| K-B1 | 完成 | Provider 缺省 observe；唯一发送出口抑制，write 与原始录制字节序列一致 |
| K-B2 | 跳过 / 需要监督裁定 | 当前 CI 已每case独占进程仍超时；未证明可安全修的产品缺陷，不改阈值与调度器 |
| K-B3 | 完成 | 6场景34步，确定性生成及独立逐字节比较通过 |
| K-B4 | 部分完成 | 9项已有/新增覆盖；T15与T22严格预期失败，不入库，按授权边界保留全文 |

### K-B1 与行为变化

**行为变化**：受影响的是用 `--source hardware` 启动 `BCRProviderService` 的用户。以前连上/重连后自动整体回写，参数与指示灯变化也写设备；现在默认 `--hardware-output observe`，接收硬件输入、更新参数与发布事件，但所有设备反馈在会话发送出口被抑制。显式加 `--hardware-output write` 恢复旧行为；运行期经 MCP 切换源不能改变进程策略。`--source mock` 显式搭配此参数会启动失败并给可读错误。

会话新增选项默认 `.write`，保留现有调用方行为；GUI构造及 `Sources/BCRAgentConsole/` 一个字符未改。observe 分支放在 `transmitNow`，调度队列在 observe 下不积存待发消息。生成但没发送的反馈不建立echo证据，避免观察入口误丢真实输入；Mock反馈保持可用。抑制用现有 `droppedFeedbackCount`、监视器 `ignored=true` 且无delivery的output表达，不加公开Schema字段，无合同变更请求。

`HardwareOutputPolicyTests.testObserveSuppressesAllFeedbackButContinuesAcceptingHardwareInput` 用录制假设备覆盖连接→三个参数→configureFeedback→synchronize→断开→换路线重连→再改参，还覆盖replaceConfiguration、指示灯、同值硬件输入、运行期源切换；设备输出0条，输入正常接受。`testWriteAndUnspecifiedSessionPolicyMatchOriginalByteSequence` 覆盖显式write与未传新会话选项，两者均逐条等于改动前 `5564f174730af36021d233241925ed40a7a1e095` 录制的16条MIDI字节；原始录制文件 `build/k-b-evidence/original-write-sequence.json` 与录制日志保留。

焦点检查：新策略2/2通过，既有`SurfaceSessionTests`28/28、`HardwareConfirmationGatewayTests`1/1、`HardwareStartupTests`10/10通过，旧测试未改；CLI脚本7/7通过（help默认值、缺省/observe/write合同导出、mock冲突和非法值），合同导出均在打开设备前退出。早期新测试把已绑定indicator的p1误当数值显示断言失败，改为独立p2的正确Mock显示断言后2/2；未改产品来迎合测试。

### K-B2：跳过 / 需要监督裁定

已实际获取 `gh run view 43469970711 --repo NorthBoundWisdom/BCR2000Dev --log-failed`，保存在 `build/k-b-evidence/ci-43469970711-failed.log`。原始日志确有：

```text
SurfaceControlHoldTests.swift:321: ... testRealSchedulerExpiryLagStaysSmallForLongAndShortLeases ... XCTAssertLessThan failed: ("0.1102582916666961") is not less than ("0.1") - hold_s 0.2
```

同一原始日志已经显示 `swift test ... --skip-build --parallel --num-workers 1 --verbose --xunit-output ...`，当前workflow也对每个发现的case启动fresh XCTest进程。因此失败不能归因于同进程另一个case的MainActor清理；“再放到独占执行单元”已是现状，不能把它当新修复。

按现有worker参数单独运行 `TimingIsolationEvidenceTests.testPreviousAdapterCleanupCanCrossIntoNextTimerMeasurement` 1/1通过，得到 `cleanup_s=0.1550649999990128`、`lag_s=0.14528912500827573`；该证据只证明MainActor正在执行的同步工作不可被timer抢占，不证明这个人工跨fixture情形就是原CI孤立case的根因。当前调度器已在入队前捕获deadline，并设置小tolerance。没有证据支持一个仍能在任意MainActor/OS负载下保证0.1秒的安全小修；不改产品、不放宽0.1、不删/跳测试、不加重试。

随后按同CI worker参数（附精确filter、各自XML）连续运行目标实时case **5次，5/5通过，每次1测试/0失败/0跳过**；这是独立环境复现记录，**不表示已经修复**。命令与exit见 `build/k-b-evidence/timing-summary.json`，证据 `timing-0.log/xml` 为人工阻塞取证，`timing-1`至`timing-5.log/xml`为五次运行。本项依K-MAIN处置表跳过并继续B3/B4，无K-B2代码提交。需要监督裁定是否进一步在失败worker内记录MainActor/调度时间线，或接受独立机器负载条件；本轮不改时钟模型、不以重复CI刷绿。

### K-B3：trace

目录 `BCR2000Dev/Tests/Fixtures/BehaviorTraces/`；生成测试 `BehaviorTraceTests`，字段说明同目录README。6个case从真实session/engine/Mock操作生成，显式记录模式生成一次，普通模式另一次6/6逐字节比较通过，键排序/固定时钟/有限数字/LF；不含随机generation UUID。

| JSON | 步数 |
|---|---:|
| relative-twenty-increments.json | 20 |
| top-group-switch.json | 3 |
| press-page-release.json | 3 |
| observe-parameter-change.json | 3 |
| write-reconnect.json | 4 |
| unmapped-input.json | 1 |
| 合计 | 34 |

每步input含原消息、组与注入时间，result含接受/原因/权威参数变化/动作次数，output分实际sent、observe抑制、断线/失败拒绝，observation分last_input与last_generated_feedback（明确后者只是生成，不是已发送/设备到位）；发送证据由output保留。`confirmed_device_display`全为null（没有独立设备显示读回）；控制还没对应输入/生成记录时`last_input`/`last_generated_feedback`为null，接受时`reason`为null。未为填trace增加产品状态；Mock组上下文不声称实机组键会上报。

### K-B4：逐场景落地

| T | 结果与用例 |
|---|---|
| T03 | 新增通过：`SharedSurfaceRegressionTests.testT03InputOnlyGeneratesFeedbackForOtherMappedControl`；输入只反馈另一绑定地址，不回显输入包 |
| T05 | 新增通过（K-B3复用）：`BehaviorTraceTests.testRelativeTwentyIncrements`，20次+1、20次accepted、参数10→30 |
| T06 | 新增通过（K-B3复用）：`BehaviorTraceTests.testPressSwitchPageRelease`，一次动作、释放为0、不会在新页再触发 |
| T12 | 新增通过：`SharedSurfaceRegressionTests.testT12SameEndpointReconnectDiscardsOldQueuedOutput`，同端点新生命周期使generation变化并清空旧98队列，仅发送新77快照 |
| T15 | **未入库失败**：失败发送仍成为echo证据，全文见下；既有失败计数/错误可见性测试继续通过 |
| T18 | 已有+K-B1新增通过：`HardwareStartupTests.testWriteOptionEntersHardwareOnlyAfterConfirmation`、`HardwareOutputPolicyTests`的observe零输出与write原序列；GUI与Provider的明确授权覆盖 |
| T19 | 已有：`PresetDumpStreamTests.testCancellationWaitsForTrailingLinesAndEndBeforeReleasingRoute`、`PresetNamesStreamTests.testCancelledNameReadDrainsAllOldIndexesBeforeItCanFinish`，旧回复流排空后才能开启新事务；不改BCL/CoreMIDI |
| T20 | 已有：`PresetRestoreSafetyTests.testRestoreAfterRestartUsesTheContentProofOfTheRestoredDefinition`、`testRestoreRejectsSameNameWithDifferentDefinitions`、`testDeviceIDChangeIsRejectedEvenWithSameNameAndDefinitions`，非只凭名字 |
| T22 | **部分覆盖 / 未入库失败**：既有`SurfaceControlTests.testDisplayFeedbackCannotChangeInputParameterOrTriggerActionAndClearsBeforeHardware`覆盖feedback；严格reset不改业务输入与现有1.3复位语义冲突，全文见下 |
| T23 | 已有：`ProviderModuleTests.testSyntheticConsoleInputCannotWriteProtectedValueOrPretendHardware`，可信宿主源归属；`testLegacyMockInputRequiresBothPermissionsAndCannotSelectHardware` |
| T26 | 已有：`SharedRuntimeMCPTests.testRegressedAndNonfiniteClockFaultsRemainVisibleAndDoNotCrashOrAcceptOrdinaryWrites`、`SharedOutputCompatibilityTests.testRegressingHeartbeatLatchesVisibleClockFailure`、`FeedbackSchedulerTests.testErrorCooldownClockRollbackAndClearPreventReplay`；只验证注入clock策略，未更改Date兼容/实体时钟路径 |

新增T03/T12焦点2/2通过。没有以预期失败/删断言/宽阈值把T15/T22入库。

### 最终全量检查（最终 HEAD 6c01be8；本地，未推送）

全部原始命令与返回码见 `BCR2000Dev/build/k-b-evidence/final-checks.json`；逐项原始输出为同目录 `final-*.log`。按CI顺序运行ensure/setup/compileall/workflow/Swift/native-build/smoke/MCP/package/transport，随后补充任务书验收；每项只运行这一遍最终流水，没有为绿重跑。

| 检查 | 通过 | 失败 | 跳过 | 出处 |
|---|---:|---:|---:|---|
| 开工Swift全量 | 651 | 0 | 0 | baseline-swift.log，5模块/651 fresh进程 |
| 开工工作流 | 124 | 0 | 0 | baseline-workflow.log |
| **最后一次Swift全量** | **661** | **0** | **0** | final-swift.log；test-runs/run-ubu2jy5w/{verification.json,xctest.xml} |
| **最后一次工作流全量** | **124** | **0** | **0** | final-workflow.log |
| Python client | 6 | 0 | 0 | final-clients.log |
| 域边界 | 20 | 0 | 0 | final-boundaries.log（20模块边界） |
| 真实进程/回环transport | 19 | 0 | 0 | final-transport.log；build/k-b-final-transport/report.json |
| Provider1.0黑盒 | 14 | 0 | 0 | final-blackbox.log；build/k-b-final-blackbox/ |
| CLI硬件输出选项 | 7 | 0 | 0 | final-cli.log，所有命令在打开MIDI前结束 |
| 四冻结协议fixture | 40/65/83/97步 | 0 | 0 | build/surface-control-software-v{1,1.1,1.2,1.3}-report.json；总285步 |
| Pipe消费侧roles装配 | 0 | 0 | 1 | final-roles.log，显式不可用consumer路径，不访问Pipe |

Swift模块精确数量：PluginHost11、Core293、Console264、ProviderDomain26、ProviderAdapter67，共661；XML中0个skipped。四fixture均`pass=true`，`host_revision=6c01be8cd8743276e73cd29455d7a50263ce0cd3`、`host_dirty=false`，shared仍`c6b3083de6e96a8315aee58c7bf18d97003aa21a`。

其余无测试计数的命令：ensure、setup、compileall、原生ad-hoc build及签名验证、双语1200×760离屏smoke、MCP2026-07-28与2025-11-25双协议、debug Provider打包、命令校验（3 Configs/10 variants）、全仓格式检查、`git diff --check`均exit0。对应 `final-{ensure,setup,compileall,native-build,smoke,mcp,package,commands,format,diff}.log`。没有引入编译warning。MCP默认不启动MIDI，smoke为`startsMIDI=false`，测试均为Mock/假设备。

本轮临时验收包 `build/k-b-final-provider`，manifest源提交精确为最终HEAD、dirty=false；不是发布件，不改deliveries/INDEX或已发布附件。Transport19项包括冻结旧SDK1.1/1.2按原SDK规则拒绝未知1.3（unsupported_contract）的预期验证，不声称旧SDK直接接受1.3。旧wire兼容按原检查继续通过。

### 转硬件窗口

不修改以下4个计时用例：

1. `HardwarePressAnimationTests/testMomentaryPressHoldsAndReleaseOnlyReturnsOnce`
2. `SSEStreamTests/testBurstCoalescesIntoOneLatestValueEvent`
3. `LockedPresetDisplayTests/testUniqueCachedNameStillReadsWorkingCopyAndPersistsActualRingMode`
4. `ConsoleRefreshTests/testHardwareBurstsPublishOnceAndFollowLatestTouchOnNextFrame`

本轮开工/最终两次本地全量中，这四项每项失败次数均0，没有本轮失败断言行；这不证明远端计时已稳定。已读取原CI43469970711的失败日志，其HardwarePressAnimation/SSE及自有hold错误保持原记录；另外2项沿用任务书归因，无新增远端证据。本轮不push、不触发新CI，不把本地661通过替代精确SHA的远端验收。

### 未入库的失败用例（全文）

以下文件只留在ignored的`build/k-b-evidence/`，没有提交测试目标内的失败用例，也没有使用XCTExpectFailure/skip或放宽断言。T15临时文件依赖已入库的`OutputRecordingDevice`和`HardwareOutputPolicyTests.configuration()`。

#### T15 — FailedTransportDoesNotBecomeFeedbackEchoEvidence

产品在生成反馈时就记录recentFeedback；假设备throw之后同值仍被isFeedbackEcho认作已发回声。修正会让此前被忽略的输入重新进入处理，并可能新增后续输出，超出本轮“只增拒绝/抑制”的小修边界；不改、不入库，需监督裁定。

```swift
import BCRAgentCore
import Foundation
import XCTest

@MainActor
final class UncommittedSurfaceFailureTests: XCTestCase {
    func testT15FailedTransportDoesNotBecomeFeedbackEchoEvidence() {
        let device = OutputRecordingDevice()
        let session = SurfaceSession(hardwareDevice: device, hardwareMap: .mockPreset(),
                                     configuration: HardwareOutputPolicyTests.configuration(),
                                     now: { Date(timeIntervalSinceReferenceDate: 1000) },
                                     saveHardwareMap: { _ in }, saveConfiguration: { _ in })
        device.connect(1)
        session.selectSource(.hardware)
        device.sent.removeAll()
        device.failsSend = true
        session.setParameter("p1", to: 80)
        XCTAssertTrue(device.sent.isEmpty)
        XCTAssertFalse(session.engine.isFeedbackEcho(.controlChange(channel: 0, number: 81, value: 80),
                                                     at: Date(timeIntervalSinceReferenceDate: 1000)))
    }
}
```

失败输出（该Suite完整段）：

```text
Test Suite 'UncommittedSurfaceFailureTests' started at 2026-11-14 02:20:06.313.
Test Case '-[BCRAgentCoreTests.UncommittedSurfaceFailureTests testT15FailedTransportDoesNotBecomeFeedbackEchoEvidence]' started.
/Users/ethan/Documents/AstroController/BCR2000Dev/Tests/BCRAgentCoreTests/UncommittedSurfaceFailureTests.swift:19: error: -[BCRAgentCoreTests.UncommittedSurfaceFailureTests testT15FailedTransportDoesNotBecomeFeedbackEchoEvidence] : XCTAssertFalse failed
Test Case '-[BCRAgentCoreTests.UncommittedSurfaceFailureTests testT15FailedTransportDoesNotBecomeFeedbackEchoEvidence]' failed (0.157 seconds).
Test Suite 'UncommittedSurfaceFailureTests' failed at 2026-11-14 02:20:06.469.
	 Executed 1 test, with 1 failure (0 unexpected) in 0.157 (0.157) seconds
```

#### T22 — SimulationResetLeavesBusinessInputParameterUnchanged

该探针把T22“reset不改业务输入”按字面断言，实际surface_control_reset把模拟参数simulation.arm从70复位0，且真实设备输出仍0。现有1.3与既有SurfaceControlTests.testGUIInputAndResetKeepRawInputSeparateFromFeedback明确要求复位；不能改冻结合同或放宽旧测试来满足这条严格预期。需监督裁定T22语义作用域，本轮不入库。

```swift
import BCRFoundation
import BCRMCPAdapter
import BCRProviderMCPAdapter
import BCRSurfaceDomain
import Foundation
import XCTest

@MainActor
private final class ResetRecordingDevice: SurfaceDevice {
    var connection = MIDIConnectionSnapshot()
    var onMessages: (@MainActor ([MIDIVoiceMessage]) -> Void)?
    var onConnection: (@MainActor (MIDIConnectionSnapshot) -> Void)?
    var sent: [MIDIVoiceMessage] = []
    func send(_ message: MIDIVoiceMessage) throws { sent.append(message) }
}

@MainActor
final class UncommittedSimulationFailureTests: XCTestCase {
    func testT22SimulationResetLeavesBusinessInputParameterUnchanged() throws {
        let device = ResetRecordingDevice()
        let session = SurfaceSession(hardwareDevice: device,
                                     configuration: SurfaceControlMCPModule.simulationConfiguration(),
                                     saveHardwareMap: { _ in }, saveConfiguration: { _ in })
        let gateway = MCPApplicationGateway(session: session,
                                            permissions: .init(deviceControl: true, simulationControl: true), includeAgent: false)
        _ = try SurfaceControlMCPModule.install(on: gateway, instanceID: "t22",
                                                permissions: .init(input: true, feedback: true, reset: true))
        session.turn(.pushEncoder(group: 1, 1), by: 70)
        let discovery = gateway.call("surface_control_discover").value.objectValue!
        let result = gateway.call("surface_control_reset", arguments: .object([
            "expected": discovery["expected"]!, "expected_sequence": discovery["latest_sequence"]!
        ]))
        XCTAssertFalse(result.isError)
        XCTAssertEqual(session.engine.value(of: "simulation.arm"), 70)
        XCTAssertTrue(device.sent.isEmpty)
    }
}
```

失败输出（该Suite完整段）：

```text
Test Suite 'UncommittedSimulationFailureTests' started at 2026-11-14 02:20:35.141.
Test Case '-[BCRProviderAdapterTests.UncommittedSimulationFailureTests testT22SimulationResetLeavesBusinessInputParameterUnchanged]' started.
/Users/ethan/Documents/AstroController/BCR2000Dev/Tests/BCRProviderAdapterTests/UncommittedSimulationFailureTests.swift:34: error: -[BCRProviderAdapterTests.UncommittedSimulationFailureTests testT22SimulationResetLeavesBusinessInputParameterUnchanged] : XCTAssertEqual failed: ("Optional(0.0)") is not equal to ("Optional(70.0)")
Test Case '-[BCRProviderAdapterTests.UncommittedSimulationFailureTests testT22SimulationResetLeavesBusinessInputParameterUnchanged]' failed (0.148 seconds).
Test Suite 'UncommittedSimulationFailureTests' failed at 2026-11-14 02:20:35.289.
	 Executed 1 test, with 1 failure (0 unexpected) in 0.148 (0.148) seconds
```

### 未验证、遗留与偏离

- 未连接真实BCR2000，**没有在真实设备上验证observe确实零输出**；零输出仅有假设备/会话出口的软件证据。没有实体、人工GUI或Developer ID公证资格；C03/C05等硬件状态未改。
- 未改变设备预设/学习映射、BCL/CoreMIDI/GUI生产代码、Provider1.0工具名/Schema/错误语义、合同1.3/四fixture/SDK/共享锁/发布附件；不读写两个旧宿主检出与Pipe。
- K-B2按主窗口明确处置跳过；连续五次本地通过不作已修复结论。K-B4两条未入库失败需要监督裁定，不能宣称11项全部通过。
- 依禁止读取Pipe的当次边界，verify_simulation_roles.py显式指定`--pipe-root build/k-b-evidence/unavailable-consumer`，原脚本输出“SKIP: Pipe consumer source is unavailable”。这是消费装配未验证，不是通过；未启动或读取Pipe服务/数据/源码。
- 开工基线完成了按CI命令的Swift全量与工作流全量，未在改代码前再跑原生build/smoke/MCP/打包transport整条流水；完整CI命令链在最终clean HEAD执行一次，未用旧结果替代。开工fixture生成期间有新增录制测试的未跟踪文件，所以开工fixture的dirty标记不作clean交付证据，最终四fixture为dirty=false。
- 早期失败探针放入不链接ProviderAdapter的Core测试target导致开发期链接失败，随后把T22移至正确Adapter目标。T22首版缺simulationControl授权导致构造性拒绝，补齐测试的合法权限后才得到上文真正的70→0语义失败；这些不是产品修复或“已通过”证据。
- 对三任务的代码与测试均已本地提交；共享合同与硬件窗口没有收到任何工具发送的通知；转交清单仅写在本交接。结束保持main领先3、工作树干净，无push/tag/Release。


## L-B（2026-11-14）：rebase、传输接受后的回声证据、计时诊断与中性 trace

### 状态、提交与完成范围

开工 fetch 的 `origin/main` 为 `48bf70687afc4a18a2775a6201ae18d198b51561`，本地起点 `6c01be8cd8743276e73cd29455d7a50263ce0cd3`，领先3、落后1，工作树干净。L-B0 已把3个自有未推送 K 提交 rebase 到该远端，无冲突；只改文档的远端提交语义保持，未修改 PLAN 或硬件验收文档。结束再次 fetch，`origin/main` 仍为 `48bf70687afc4a18a2775a6201ae18d198b51561`；最终 HEAD `8f83c297962c9c89a1b1f7c432dac37943756b15`，main领先6、无落后、工作树干净。各提交前均 status+fetch，提交期间远端未前进，无后续 rebase。

全部未推送提交（按时间顺序；前三个是 K 轮 rebase 后的新哈希）：

- `82ad940b598f24fdfbe2adabff30ba8c9c6136be` — `fix(provider): require explicit hardware output policy`
- `a8a9ed4848f98072af92034317edf8b0e8529d49` — `test(trace): add mock behaviour trace fixtures`
- `99dc42efc1c7eb008f3d400a6d9ec73c2812800c` — `test(regression): cover shared surface scenarios`
- `1ddc20f89c3703c4b00934caee1f10e9feb51e5b` — `fix(feedback): record echo evidence only after transport accepts`
- `e04cdad1e4203b9ffb89f0422242318228441c91` — `test(timing): report main-thread stalls on hold expiry failures`
- `8f83c297962c9c89a1b1f7c432dac37943756b15` — `test(trace): declare neutral elements, effects and observation states`

| 任务 | 状态 | 结果 |
|---|---|---|
| L-B0 | 完成 | rebase成功，按CI完整命令链基线全量通过 |
| L-B1 | 完成 | T15先失败再通过；仅硬件源关闭生成时记回声，传输返回成功才记证据；6个新增用例通过 |
| L-B2 | 完成 | 仅测试增加5ms后台响应采样和原调度器的时间线包装，未放宽间隔、未撤掉；连续5/5通过 |
| L-B3 | 完成 | 6场景34步新增中性声明，原字段及值保留，生成及独立逐字节比较通过 |

### L-B1：先失败、修复与行为变化

新文件 `Tests/BCRAgentCoreTests/FeedbackTransportEvidenceTests.swift`，修复前日志 `build/l-b-evidence/l-b1-before.log`：6个用例运行，未连接和T15两种情况有3条断言失败；T15证明发送失败后仍被认作回声，随后同值输入的 `lastInput` 仍为nil。observe、成功窗口、调度取消与调度发送失败原已通过。

修复集中在 `Sources/BCRSurfaceDomain/SurfaceSession.swift` 三处记录时机决策：`configureFeedback`、`selectSource`、`adoptHardwareSnapshot`。硬件源不再在反馈生成时记回声，现有 `transmitNow` 的 `device.send` 返回成功后 `noteFeedbackSent` 为唯一记录点；失败、未连接、observe抑制和未发出的调度值不记。Mock源和独立引擎默认行为不变，未改比较窗口、调度限速与合并、GUI构造、CoreMIDI、预设或BCL。

修复后焦点日志 `l-b1-after.log`：新证据6、原输出策略2、原引擎17、原会话28、原确认网关1、原GUI启动10，合计64项通过。既有用例及原16条write字节基线未改；没有因“失败发送算回声”的既有预期而停下。最终全量继续覆盖这些用例。

#### 行为变化

- 受影响的是硬件源上的会话（GUI及Provider显式write用户）：以前反馈发送抛错或目的端未连接时，生成的同值反馈也会成为回声证据，随后操作者的真实同值输入可能被忽略；现在这些未被传输接受的反馈不形成证据，同值真实输入正常进入处理。可通过监视器中失败／断线输出与随后接受的输入、控件 `lastInput` 和输入事件观察到。传输接受仅表示已交给传输，不表示实体到位。
- 成功发送的控件、值及0.18秒回声窗口保持；Mock、K轮observe缺省、write原16条序列保持。调度队列在实际发送成功时才记录证据，取消、被丢弃及失败值不形成证据。
- L-B2只有失败信息的诊断变化，成功测试不输出；L-B3只增加测试夹具声明，不改变产品接口或行为。

### L-B2：测试时间线、五次延迟与限制

只修改 `Tests/BCRProviderAdapterTests/SurfaceControlHoldTests.swift`。`HoldTimingDiagnostics` 用独立utility队列上的5ms DispatchSourceTimer向主队列派探针，锁保护后台／主队列记录；记录最长排队延迟、主线程响应间隔及其相对到期位置。对原 `defaultHoldScheduler` 做测试包装，记录请求安排时刻、请求到期时刻、主Actor回调实际执行时刻；不改产品调度器或其2ms tolerance。三个依赖实时时钟的既有用例均启用诊断，原hold测试仍11个，0.1秒上限、用例数及断言强度不变。

断言失败信息带 `hold_timing` JSON：`longest_main_queue_delay_s`、`longest_main_response_gap_s`、gap/probe相对到期的位置、`timer_callbacks`内的`scheduled_at`／`requested_due_at`／`executed_at`及延迟。探针是响应采样，不能把探针之外的OS停顿归因为产品缺陷；请求到期时间不冒称内部sleep恢复／入队时间。根因结论留监督。成功时没有stdout诊断；仅显式本地环境变量`BCR_HOLD_TIMING_EVIDENCE_PATH`时把测量写到ignored证据文件。

焦点11/11通过（`l-b2-focused.log`）。随后用与CI相同的独立worker参数（`--skip-build --parallel --num-workers 1 --verbose`，精确filter及每次XML）连续运行目标用例5次，每次1测试／0失败／0跳过；5ms间隔未放宽，无重试，无撤回。原始命令、返回码及完整测量见 `hold-timing-summary.json`、`hold-timing-1`至`hold-timing-5.{log,xml,json}`。

| 次数 | 0.2秒租约到期延迟（秒） | 2秒租约到期延迟（秒） | 返回码 |
|---|---:|---:|---:|
| 1 | 0.0031028333178255707 | 0.002393499977188185 | 0 |
| 2 | 0.0014797916519455612 | 0.0019295833189971745 | 0 |
| 3 | 0.0024708749842830002 | 0.0011764583468902856 | 0 |
| 4 | 0.0021397916425485164 | 0.003071874991292134 | 0 |
| 5 | 0.0019376666459720582 | 0.0012479166616685688 | 0 |

这些通过仅证明本次本地采样没有使目标用例失败，既不声称修复计时问题，也不代替下一次远端失败的归因。

### L-B3：字段、场景与null

文件：`Tests/BCRAgentCoreTests/BehaviorTraceTests.swift`、`Tests/Fixtures/BehaviorTraces/README.md`及目录内6份JSON。声明只在测试支持代码，根据本宿主 `HardwareMap`、`BCRControlID`、assignment mode产生；未增加产品公开类型。原始数组和旧字段保留；外部逐叶检查确认旧字段及其值全部一致（数量/检查摘要 `build/l-b-evidence/trace-summary.json`）。

- `input`直接补`element`／`role`／`context`。顶部四组旋转与按压都用同一`encoder.top.N`物理ID，以role区分；其余`encoder.rowR.N`、`button.rowR.N`、`button.user.N`。绝对编码器为position，相对为rotation，按键为press。软件操作无物理输入、未映射输入身份未知，所以element/role为null。
- context形状严格为`{"kind":"group","value":...}`。已映射顶部地址能表明该输入组；Mock当前组可知；硬件源的其余操作不猜当前组，value为null。旧hardware_context仅保留原Mock上下文，README明确与真实观察区分。
- `output.declarations`逐条用`source_field`指向旧`/output/sent/N`／`suppressed/N`／`rejected/N`，新增category／target／affected，保留裸字节数组原shape。本组输出均为display，连续控件端点`.ring`，按键端点`.light`，affected为稳定物理ID。没有运动或管理命令，不凭空添加side_effects。
- `observation.declarations`逐原值标state；last_input缺失unknown、非空observed（历史接受输入，不是显示到位）；last_generated_feedback缺失unknown、非空state为null，因为引擎只有生成记录，分不清抑制、失败和成功；confirmed_device_display始终unknown，无法指定物理元件，附加element为null。未伪造硬件freshness或观察时间。

每个新字段null数量（从实际JSON读取；未列出的新增source_field、context.kind及context对象均0）：

| 场景 | 步数 | input.element | input.role | context.value | output.category/target/affected | observation.state | 附加observation.element |
|---|---:|---:|---:|---:|---|---:|---:|
| observe-parameter-change | 3 | 2 | 2 | 3 | 0/0/0 | 9 | 3 |
| press-page-release | 3 | 1 | 1 | 0 | 0/0/0 | 3 | 3 |
| relative-twenty-increments | 20 | 0 | 0 | 0 | 0/0/0 | 20 | 20 |
| top-group-switch | 3 | 1 | 1 | 0 | 0/0/0 | 4 | 3 |
| unmapped-input | 1 | 1 | 1 | 1 | 0/0/0 | 3 | 1 |
| write-reconnect | 4 | 4 | 4 | 4 | 0/0/0 | 12 | 4 |

合计6场景34步。生成与独立普通模式比较均6/6通过（`l-b3-generate-final.log`、`l-b3-compare.log`）；最终全量同样运行逐字节比较。开发期首次构建因新数组flatMap的Swift类型推导失败，已给闭包显式JSONValue类型修正，失败日志`l-b3-generate.log`保留；没有改任何测试断言或产品代码来填trace。

### 最后一次全量检查（最终HEAD 8f83c29；本地未推送）

按 `.github/workflows/ci.yml` 完整命令链先在rebase后的clean基线跑一遍，再在最终clean HEAD跑一次。原始命令／返回码：`build/l-b-evidence/baseline-checks.json`、`final-checks.json`，日志`baseline-*.log`／`final-*.log`。所有完整CI命令链均通过；补充客户端验收的首次环境错误单列如下。

| 检查 | 通过 | 失败 | 跳过 | 出处 |
|---|---:|---:|---:|---|
| rebase后基线Swift全量 | 661 | 0 | 0 | baseline-swift.log，5模块／661 fresh进程 |
| rebase后基线工作流全量 | 124 | 0 | 0 | baseline-workflow.log |
| 最后一次Swift全量 | 667 | 0 | 0 | final-swift.log，5模块／667 fresh进程 |
| 最后一次工作流全量 | 124 | 0 | 0 | final-workflow.log |
| Python client（正确PYTHONPATH） | 6 | 0 | 0 | final-clients-corrected.log |
| 域边界 | 20 | 0 | 0 | final-boundaries.log，20模块边界 |
| 真实进程／回环transport | 19 | 0 | 0 | final-transport.log；build/l-b-final-transport/report.json |
| Provider1.0旧黑盒 | 14 | 0 | 0 | final-blackbox.log；build/l-b-final-blackbox/ |
| CLI硬件输出选项 | 7 | 0 | 0 | final-cli.log，无MIDI驱动打开 |
| 四冻结协议fixture | 40/65/83/97步（总285步） | 0 | 0 | build/surface-control-software-v{1,1.1,1.2,1.3}-report.json |
| Pipe消费侧roles | 0 | 0 | 1 | final-roles.log，consumer显式不可用，不访问Pipe |

最终Swift：PluginHost11、Core299、Console264、ProviderDomain26、ProviderAdapter67，共667；所有worker完整。四fixture均pass=true、host_dirty=false、host_revision=`8f83c297962c9c89a1b1f7c432dac37943756b15`，shared仍`c6b3083de6e96a8315aee58c7bf18d97003aa21a`。

ensure、setup、compileall、原生ad-hoc build及签名校验、双语离屏smoke、双协议MCP、debug Provider打包、命令校验、格式、diff检查均exit0；无测试计数不估算。本地包`build/l-b-final-provider`只是验收产物，不改deliveries/INDEX或Release附件。smoke关闭真实MIDI初始化，所有设备证据来自Mock／假设备。

补充client验收首次执行未带仓库要求的`PYTHONPATH=Clients/Python`，loader在导入时即报ModuleNotFoundError，记录为1个loader error（`final-clients.log`），不冒称真实6项用例失败或通过；随后修正调用环境，单次完整执行6/6通过，保留前次失败及更正命令。未重跑产品／CI以刷绿。roles原脚本明确SKIP消费源不可用，依禁止读取Pipe边界执行，不算通过。

### 未验证、遗留与偏离

- 无实机连接；回声、observe零输出、反馈行为只有软件证据。没有人工GUI、实体、远端CI或Developer ID公证资格；未push，故没有本轮精确SHA的新远端CI结果。
- 没有修改SurfacePlugins、合同1.3、四共享fixture、SDK、共享锁、发布附件、设备预设／学习映射、GUI／CoreMIDI生产代码、Provider1.0名字／Schema／错误语义、硬件验收和TODO/PLAN；未读取旧宿主检出或Pipe。
- L-B2不改产品定时器、不承诺任意OS/MainActor负载下0.1秒，K轮计时缺陷仍待新失败诊断归因；四个硬件窗口计时用例未动。此次基线及最终全量中无这些用例失败。
- 声明null的理由、原始字段保留的附加declarations布局已在README说明，并与C同步同一布局。没有为K2增加设备专用产品接口。
- 没有新增未入库失败用例，没有等待监督裁定才可继续的授权内任务。全部L-B0/B1/B2/B3已完成，未push/tag/Release，不在根文档仓库提交。


## FV-B 准备（2026-11-14）

范围：按 `prompts/FV-B-bcr-field.md` 完成对设备零输出的准备。主窗口已转交用户第0阶段肯定答复。没有在准备阶段启动hardware Provider、发送查询、SysEx、CC或Program Change，没有操作设备预设、映射或GUI。

### 基线、同步与构建

- 开工工作树干净。`git fetch origin` 后，HEAD `8f83c297962c9c89a1b1f7c432dac37943756b15`，`origin/main` `1a6ad3b279d3beaf128c9b57f7339a715a5ee1ba`，领先6、落后13。任务书“6个本地提交”仍成立，但远端已前进。
- 按任务书尝试 `git rebase origin/main`，第1个本地提交 `82ad940` 即在 `Sources/BCRProviderService/ProviderService.swift` 和 `Sources/BCRSurfaceDomain/SurfaceSession.swift` 冲突。远端 `3db0daf` 与本地均实现hardware-output策略，公开属性、参数名和发送抑制结构不同；这不是能直接选择一侧的机械冲突。已执行 `git rebase --abort`，恢复原HEAD及干净工作树，未改硬件窗口代码；后续基于上述原HEAD准备。
- `SURFACE_PLUGINS_SOURCE=../SurfacePlugins python3 configs/surface_plugins_dependency.py ensure` 成功，使用受管 `build/seed/SurfacePlugins`；锁文件未改。
- `swift build --build-path build/fv/swiftpm --product BCRProviderService` 成功，输出 `Build complete! (8.67 sec)`。可执行文件：`BCR2000Dev/build/fv/swiftpm/debug/BCRProviderService`。
- 所有脚本、运行数据、配置副本和证据在 `BCR2000Dev/build/fv/`。每次会话建立独立 `build/fv/bcr/run-YYYYMMDD-HHMMSS-*`，Provider `--data-dir` 指向其 `data/`，使用端口0；运行日志为 `events.jsonl`、`actions.jsonl`、`ready.json`、`provider.stderr.txt`。
- bearer只在控制进程内随机生成，经匿名stdin管道送Provider；不写文件、argv或日志。MCP请求pin当前 `provider_id`。用户Keychain、工作区和已保存配置均未读取。

### 硬件映射与被动基线

- 文档明确用户学习映射路径为 `~/Library/Application Support/BCRAgentConsole/hardware-map.json`。按任务书例外只读复制到 `BCR2000Dev/build/fv/bcr/hardware-map.json`；副本版本7、108项。原文件未改；未读取或复制用户surface configuration。Provider现场使用独立内置neutral配置，参数 `general.1`–`general.8` 对应顶部第1组旋钮。
- 第一次纯只读端点枚举未在约22秒内返回，已终止本方worker；未创建输出端口或发送。根据主窗口反馈延长独立worker预算至45秒后重试，成功。
- 实际枚举输入：BCR2000 Port 1、BCR2000 Port 2、X-TOUCH COMPACT；输出：BCR2000 Port 1、BCR2000 Port 2、BCR2000 Port 3、X-TOUCH COMPACT。BCR选择输入/输出均为BCR2000 Port 1。
- 被动监听10秒：raw packet数 0，CC消息数 0，CC丢弃数 0，raw溢出 False，本方发送0。结果：`BCR2000Dev/build/fv/bcr/passive-baseline.json`。范围是选定输入的CoreMIDI原始packet bytes及独立CC解码，不监听其他程序向设备发送的方向。

### 现场清单与演练

- 清单：`BCR2000Dev/build/fv/bcr-attended.json`、同目录 `bcr-attended.md`；20步，其中6步标记可能向设备发送，全部有 `confirm_before`，可选1步（GUI跳过说明）。每步包含任务书要求的字段。
- 控制脚本：`build/fv/bcr/field.py`。后台持续读取 `console_events` 并按generation/cursor记账；用户操作拆成begin/end，无固定动手期限。连接代次改变重新读取新代次，不回放输入；同代次事件错误及库存缺口会使检查失败。断线重连的事实保存在事件与操作日志。
- FV-B1用hardware源、不带hardware-output选项；三个MCP参数修改比较suppressed/drop计数与实际sent数量，接受输入和重连后写参均有独立检查。FV-B2显式write，五值每值约1秒并检查恰1次发送、0硬件接受输入；静置5秒要求发送数不增长。FV-B3每段检查目标旋钮输入被接受、general.1变化，并核对实际出现的反馈值；near另记录真实输入距离最近软件反馈的单调秒数，不声称人手动作精确落入echo window。FV-B4记录整体回写和接受输入，不将既有行为改写为新资格。
- 引擎已有行为：同一绝对旋钮输入若已与目标值一致，会省略回写该物理控件的冗余反馈；演练证实输入接受并改变参数，但新增反馈0。脚本明确记录这一事实，并只比较输入之后实际存在的反馈，不把此前软件设置值误算为后续反馈。
- Mock最终演练：`python3 build/fv/bcr/rehearse.py`，23个动作，失败0，passed=True；全部Provider均为 `--source mock`，从未打开实机驱动。五次15/30/45/60/75写入各回读一致、各sent=1、accepted_hardware_input=0；静置5秒sent_delta=0、accepted_hardware_input=0；slow/fast/near每段均有1条接受输入，参数变化；两次stop均Provider退出码0且socket已删除。演练记录 `build/fv/bcr/mock-rehearsal.json`；各会话原始事件/动作记录留在run目录。
- Mock局限：不模拟真实USB断线或hardware observe抑制，只验证脚本命令、参数解析、MCP与事件读回流程；实机抑制、回声和重连结论留待主窗口现场执行。准备中发现的脚本参数/schema/near记账错误均已在演练修正，没有据此改产品或测试。
- FV-B5跳过：`verify_connection_ui.py` 明确要求 `BCR_CONNECTION_FIXTURE=1` 并注明“never run against hardware”；`native_ui.py` 依赖隔离 `BCRTest-`窗口及integration context。现成工具不能直接、安全地完成实机确认全过程，按任务书不扩展GUI驱动、不让用户点软件。

### 检查、未验证及交接

- 产品代码与测试代码均无改动，无新提交；按任务书“无代码改动”不跑全量CI。准备脚本3份通过py_compile，JSON结构检查成功，20步中全部发送步骤有确认字段，`git diff --check` 成功；`git ls-files build/fv` 无输出，证据未入git。
- 需要监督裁定：上述远端同功能策略冲突尚未解决，当前仍领先6、落后13；这不阻塞对原HEAD的现场准备，也不代表已完成集成或可推送。
- 现阶段FV-B1至FV-B4只有脚本/Mock准备证据，无实机发送结果；FV-B5明确跳过。没有新实体、人工GUI或远端精确SHA CI资格。
- 结束HEAD及origin/main同上；工作树干净。未push/tag/Release，未提交根仓库，未改SurfacePlugins、合同/SDK/fixture/锁、Provider1.0工具名/Schema/错误语义、设备预设或硬件验收文档/TODO。

- 结束补充：最终目标旋钮识别检查 `build/fv/bcr/mock-target-check.json` passed=true、target_input_count=1；本方相关Provider/daemon/passive/rehearsal进程清单为空。


## E-B（2026-11-14）：BCR 实体来源开发、本地交付与替身演练

### 状态、提交与任务完成表

- 调度前快照：HEAD/origin/main 均为 `728c6307e3e3f6ae414015cf09849d5a0e88e0a5`，干净。
- 开工 fetch 后 origin/main=`23ce6e6308c9aa6ca5168593f773ec7e4cc5af96`，原 HEAD=`728c6307e3e3f6ae414015cf09849d5a0e88e0a5`；已 ff-only 到 `23ce6e6308c9aa6ca5168593f773ec7e4cc5af96` 后运行起点检查。
- 开发期间远端再到 `1ab5f093423b87f8e988d0d630177ee5df8316fc`；本轮自己的六个未推提交无冲突 rebase 到该点。外来窗口曾运行检查，未终止或改动其进程/文件，开发定向检查使用独立 build/e-swiftpm。
- 结束 origin/main=`1ab5f093423b87f8e988d0d630177ee5df8316fc`；最终 HEAD=`28a71b5d9f6232fa945d2c6e427d6d3ef1fb658a`。main 工作树干净，ahead 8 / behind 0；未 push、tag、Release，根文档仓库未提交。
- 锁定共享 SHA：`fddc05396710fa2fba9ad766b4083fb5f0c1191b`；SURFACE_PLUGINS_SOURCE 仅作为获取源，编译来自受管 build/seed/SurfacePlugins。

| 任务 | 状态 | 结果与范围 |
| --- | --- | --- |
| E-B1 | 完成 | 升锁；模拟描述逐字节一致，四 fixture 原字节一致，旧黑盒/客户端回归通过。 |
| E-B2 | 完成 | 现有 console_events 的 feedback.sent / feedback.suppressed 已可区分；补公开说明与工具黑盒用例，未修改 Provider 1.0 Schema/工具名/错误语义。 |
| E-B3 | 完成 | 显式硬件档案、可信设备输入事务、未知/link/换代与双显示门禁；当前已学习映射的按键仅观察限制如实保留。 |
| E-B4 | 部分完成 | 可用硬件场景 2 场景/15 步、真实进程四组合、录制 CC8/CC19、SDK门禁通过；2 场景/17 步依赖缺失 relative/touch 角色未覆盖，实机测试明确跳过。 |
| E-B5 | 部分完成 | 10步清单、现场软件脚本与10/10替身软件演练完成；当前映射无按键灯反馈，只验证 unsupported_feedback，未伪造点亮/人工观察。 |
| E-B6 | 完成 | 干净HEAD打包，双档案/SDK1.4.0/测试替身/实体fixture/描述/角色文件/索引；源树外模拟全量及实体静态只读检查完成。 |

提交（rebase 后完整 SHA，从旧到新）：

- `d3c8c94b8c1556cce8fd2d908ee518c82ff8e722` build: lock shared hardware control contract 1.4
- `1fd97d365372a5bec0b634ddd8b145b0cc689112` test: document observable physical feedback delivery
- `205018b28c100f41e0d5fe5b620e68ebc613a6f1` feat: expose trusted hardware surface contract sessions
- `f890ce0348307ff40c526985611308c0804aad50` test: cover hardware surface journals and loopback transport
- `f1f5d4ea2674fced2c7fc7efc467d9c1e611e749` docs: prepare attended BCR hardware acceptance checklist
- `d3f85501f3620d5760e058f5ddf2e93295ba2afb` build: package SDK 1.4 and optional hardware profile assets
- `ec489c0eef475c30e6827073cb2c66ca6b8a0dda` fix: verify explicit skipped XCTest results without losing coverage
- `28a71b5d9f6232fa945d2c6e427d6d3ef1fb658a` fix: match hardware description to runtime configuration

### 模拟一侧逐字节不变证据

- `cmp build/e/baseline-package/control-contract.json build/e/after-lock-description.json` exit0；最终交付二进制再次输出到 `build/e/final-simulation-description-2.json`，与同一起点 cmp exit0。两份发现/工具描述 SHA256 均为 `f1045e601baa94787c759acc0c08e6c9b3fa293d1c0fa5de1af8e6a71e4e2681`。
- 四个冻结 fixture 在起点包和最终包逐文件 bytes 相等；进程内 `SharedSurfaceScenarioTests` 4 XCTest 全部通过（四fixture原场景/断言未改）。
- 起点与升锁后 Provider 黑盒实际均 15/15，任务书“14组”按实际记录；旧 SDK 1.1/1.2 的白名单拒绝和旧 wire 形状回归仍按既有断言执行。最终模拟传输 19/19，未改旧客户端白名单。
- 升锁时首次包仍把SDK1.4.0命名为1.3.0，严格版本断言失败；修正打包版本和验证入口到准确1.4.0后通过。没有修改1.3发现或fixture来回避差异。

### E-B2：Provider 1.0 输出可见性

| 入口 | observe | write | 调用方判断 |
| --- | --- | --- | --- |
| set_parameter | 软件值成功；零设备发送 | 软件值成功；记录传输接受 | console_events 中 feedback.suppressed / feedback.sent |
| nudge_parameter | 软件值成功；零设备发送 | 软件值成功；记录传输接受 | 同上 |
| set_parameters | 原子软件写成功；零发送 | 软件写成功；逐反馈记录 | 同上 |
| reset_group | 软件复位成功；零发送 | 软件复位成功；记录传输接受 | 同上 |
| 会话 synchronize（当前无独立 Provider 1.0 同名远程工具） | suppressed | sent | 同一个既有会话 journal；由黑盒 fixture 调用会话入口验证 |
| indicator/配置导致的反馈 | 仍经过同一会话出口与journal | 仍经过同一会话出口与journal | 无独立 Provider 1.0 indicator/sync 工具可补同名用例；未新增工具 |

`ProviderHardwareVisibilityTests.testProviderWritesReportDeliveryThroughExistingConsoleJournal` 在能记录输出的假设备上调用真实 gateway 工具，四种参数工具各一次期望 observe发送0/write发送1，另核对 synchronize。启动 ready 原已包含 hardware_output，沿用并在 help/README/quickstart 明确核对。软件写成功与已发送不等同；feedback.failed / feedback.disconnected 也明确可读。合同变更请求：无。

### E-B3：实体档案与服务

- 启用：`--source hardware --hardware-profile --hardware-map PATH`；与两个 simulation 选项互斥，mock搭配失败。显示还需 `--hardware-output write --allow-surface-feedback`。输入/reset权限不能在实体模式授予；独立分类额度/私有principal-file仍仅对原模拟显式模式开放，实体缺省沿用聚合预算与内存principal，不宣告未实现能力。
- 当前随包映射是本工作区 FV 已隔离的已学习映射副本，原映射未改。档案 `bcr2000.hardware` / `1.4` / mapping_revision=`536dde29ef12189d`；108控件=56 absolute/scalar +52 button/boolean；全部 accepts_input=false；56个value反馈、0个indicator反馈；relative/NRPN排除0项（当前文件没有这些编码）。若遇到relative/NRPN映射会排除并在静态描述列原因。
- 当前52按键全部 visualizationOnly：宿主引擎结果为ignored，实体日志如实记ignored；不把这类事件变成正式操作意图，不声明它们的灯反馈。按键输入不播种已知值。硬件组上下文为unknown，不把软件选择当作实机组。
- `SurfaceSession` 的可信硬件 preflight/commit 钩子只在真实硬件输入分支运行：先校验合同，再在引擎副本处理，再记录会话副本，成功后提交；回声、远程软件写、Mock输入不进入实体输入流。显示走原effect/transmit出口；传输失败不记录accepted反馈。
- 新代次清空输入/反馈/日志；连接、断开、端点替换、映射/配置/来源变化均由原generation/context驱动换代。不重放断开输入。三个远程写工具固定拒绝且不占序号。

| 输出策略 | 显示权限 | surface_control_feedback | 本次请求发送数 |
| --- | --- | --- | --- |
| observe | 无 | permission_denied | 0 |
| observe | 有 | permission_denied | 0 |
| write | 无 | permission_denied | 0 |
| write | 有 | accepted（灯环value；测试映射另覆盖按钮） | 1 |

### 给 Pipe 的说明

流程控制需要反馈时的标准启动方式（凭据只从匿名管道或环境传入，不写文件/argv）：

```sh
BCRProviderService --source hardware --hardware-output write   --hardware-map /private/isolated/hardware-map.json   --configuration /private/isolated/surface-configuration.json --port 0 --token-stdin
```

只读诊断省略 --hardware-output，缺省observe。启动后先核对 provider.ready.hardware_output；Provider 1.0 参数写成功只证明软件值成功，须读 console_events 的 feedback.sent / feedback.suppressed / feedback.failed / feedback.disconnected。换generation后重新准备。

实体遥操作在上述命令增加 `--hardware-profile --surface-instance-id operator-bcr`；允许显示另增加 `--allow-surface-feedback`，且仍必须write。SDK1.4.0用 `Client(url, token, "operator-bcr", accepted_sources=("hardware",))` 并显式发现1.4。新代次输入未知；link断开、epoch变化、缺口立即失效关闭；远程input/renew/reset分别拒绝permission_denied/unsupported_hold/unsupported_tool。

四角色建议ID：使能拟用 `button.1.1`（momentary按下/松开ID），线速度 `pushEncoder.1.1`（编码器组1最上排最左钮，实际CC8，7位绝对值），转向 `pushEncoder.1.2`（相邻独立7位绝对值钮），停止拟用 `button.1.2`（与使能分离的按键ID）。但当前随包映射的52个按键全部visualizationOnly，`button.1.1`/`button.1.2`事件是ignored且没有灯反馈；这两个角色目前不可用于正式使能/停止，不能把ignored解释成accepted，也不能拿绝对旋钮代替“按住使能”。需要监督裁定消费侧准备条件与既有映射限制，本轮不修改已学习映射。当前可用的是56个绝对旋钮的观察/灯环显示；按钮灯写入应得到unsupported_feedback。

相对于固定旧版本：共享锁升级到fddc05396710fa2fba9ad766b4083fb5f0c1191b，SDK升级1.4.0；模拟仍合同1.3、档案bcr2000.mock/1.3、mapping_revision ef0e106767594759，发现逐字节不变。新增显式bcr2000.hardware/1.4，mapping_revision 536dde29ef12189d。Provider1.0工具名、Schema、错误语义未改；实体输出缺省observe，按旧启动命令得到的软件写成功不代表灯已送达。当前交付未推送、未发布、未经实机验收。

### 交付件与源树外检查

- 最终目录：`/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-28a71b5`。
- manifest SHA256：`0a030130278bc88e6df99616eb2de294678aacf6e5496ac49aeb45b1a834b5ca`；host SHA=`28a71b5d9f6232fa945d2c6e427d6d3ef1fb658a`，共享SHA=`fddc05396710fa2fba9ad766b4083fb5f0c1191b`，source_dirty=false。
- 根manifest的Provider contract/sdk仍1.0/1.0.0；surface主字段仍默认simulation1.3、SDK1.4.0；surface_control_profiles明确列simulation1.3与hardware1.4及各自mapping pin。SDK ZIP独立包含surface_control_testing与README，manifest有test-only artifact标记；不是实体宿主资格。
- INDEX精确条目：

```json
{
  "contract_version": "1.3",
  "generated_at": "2026-11-14T15:05:53Z",
  "host": "bcr2000",
  "manifest_sha256": "0a030130278bc88e6df99616eb2de294678aacf6e5496ac49aeb45b1a834b5ca",
  "path": "bcr2000-surface-1.3-28a71b5",
  "profile_id": "bcr2000.mock",
  "profile_version": "1.3",
  "sdk_version": "1.4.0",
  "source_commit": "28a71b5d9f6232fa945d2c6e427d6d3ef1fb658a",
  "surface_plugins_revision": "fddc05396710fa2fba9ad766b4083fb5f0c1191b"
}
```

- 在 `/tmp/bcr-e-conformance-28a71b5`，只用包内SDK/符合性检查器/可执行文件与manifest验证。模拟四fixture报告为15pass/0fail/25skip、17/0/48、27/0/56、29/0/68；合计88pass/0fail/197明确skip，不虚称完整实机符合性。
- 实体仅离线只读：delivered --describe-surface不打开MIDI，档案/映射哈希/角色/全部文件hash通过；不使用假设备钩子冒充源树外实机HTTP。未运行真实实体snapshot/events/远程拒绝/显示测试；这些在独立真实进程+假设备回归覆盖。报告副本 `BCR2000Dev/build/e/final-outside-conformance.json`。
- 较早本地阶段目录bcr2000-surface-1.3-ec489c0保留，其硬件描述pin已被最终28a71b5替代；未删除任何旧目录。

### 现场清单与替身演练

- JSON `/Users/ethan/Documents/AstroController/BCR2000Dev/build/e/bcr-attended.json`，同内容字段Markdown `.../bcr-attended.md`；脚本 `.../bcr/field.py`、`full_rehearse.py`、`rehearse.py`。清单合法JSON，共10步，5步会发送，0步动电机。
- `build/e/bcr/full-rehearsal.json`：10/10软件步骤通过、0失败，真实设备发送0；覆盖Provider write输入/五点反馈/重连/隔离副本切映射/observe抑制，以及1.4未知、输入、旧epoch拒绝、新代次未知、灯环反馈。切映射只备份并改隔离副本，演练结束恢复该副本，未碰原映射。
- B2按键按下/松开由独立测试映射HTTP用例覆盖；实际副本按键仅观察。B4真实映射按钮灯不可表达，本替身演练验证unsupported_feedback，未伪造点亮或人工答复；物理用户观察全部未取得。四权限组合在独立进程测试各一次，不在实机上尝试。

### 最后全量检查（macOS；BCR2000Dev/build/e）

| 检查 | 通过 / 失败 / 跳过与范围 | 证据 |
| --- | --- | --- |
| 起点Swift全量 | 669 / 0 / 0 | baseline-tests.log |
| 最后Swift全量本体 | 674 / 0 / 1；总675，5包全部执行 | final-full-tests.log；最后1条skip为必须在场环境变量开启的CoreMIDI测试，本轮未开启 |
| 完整日志汇总 | PASS，总675；原汇总器不识别skip格式误报608，修复后对同一完整日志重解析，逐case/skip/suite数精确一致 | final-reparsed-full.log；不是重跑或放宽失败条件 |
| BuildWorkflow Python全量 | 117 / 0 / 0 | final-workflow-tests-2.log；含汇总器正负16例，原失败/截断/重复断言保留 |
| Provider Python SDK | 6 / 0 / 0 | final-provider-sdk.log |
| Provider黑盒 | 15 / 0 / 0 | final-blackbox/summary.json（最终描述分支整改前最后一次；仅硬件静态描述后来改变，不影响此检查） |
| 模拟传输与旧客户端 | 19 / 0 / 0 | final-transport/report.json（同上） |
| 实体HTTP/SDK最终定向 | 4 / 0 / 0 | final-hardware-transport-2/report.json，最终28a71b5包；含describe/runtime profile+mapping精确一致 |
| 实体Swift定向 | 3 / 0 / 1 | hardware-tests-final4.log；固定写拒绝、四显示门禁、FV CC8/CC19、未知、回声、换代 |
| 实体共享fixture宿主档案定向 | 1 XCTest通过；2场景/15步执行，2场景/17步缺relative/touch未覆盖 | hardware-fixture-final.log；保留共享全部断言，不伪造设备种类 |
| 原生ad-hoc build/smoke | 通过；中英文1200x760离屏冒烟 | final-native-build.log / final-native-smoke.log |
| tools/mcp_integration.py | 本地通过；两协议、认证、Origin、原子批写与离屏桌面审计 | final-mcp-integration.log；已接入远端修复，没有自行修起点范围外问题 |
| dependency/setup/compileall/commands/boundaries | 通过；20模块边界，3 Configs/10 variants | final-command-validation.log / final-boundary.log |
| format与git diff --check | 通过 | final-format-3.log；提交钩子格式化后重暂存，无降低格式要求 |
| Linux | 未在Linux运行 | 此BCR宿主仅macOS；本轮没有Linux runner或容器验证 |

最后完整产品Swift日志采集在d3f8550阶段；之后仅增加合法skip输出解析与hardware静态describe配置选择修正。按任务要求受影响的汇总器正负测试、Python全量、build、模拟字节比较与四硬件HTTP组合已重跑，源树外四fixture检查用最终28a71b5交付完成；未无依据重复整套未变化GUI测试。

### 未完成、偏离与需要监督裁定

- 无合同变更请求；没有要求开发A补合同。
- 共享fixture的relative/touch依赖场景17步未覆盖：当前BCR档案不具备这些角色，不能为通过而伪造输入种类；可用的common lifecycle和gap两场景15步通过。未削弱或修改共享fixture。
- 当前已学习映射全部52按钮visualizationOnly，正式使能/停止角色与按钮灯不可用；需要监督裁定，不在本轮修改映射或预设。现场按钮灯项只验证拒绝，不能视为物理点亮验收。
- 独立主包之外测试替身、假设备脚本均明确test-only，不作为实机证据；真实CoreMIDI测试默认skip、环境变量显式开启才监听，本轮没有开启或连接设备。
- 开发错误如实保留：新增测试最初缺少events limit/schema_version、尝试调用不存在的驱动停止API及fixture缺失角色导致失败，已修测试调用而未改旧断言；自有Python首次导入产生受管依赖pycache，被管理器严格拒绝后仅删除自建bytecode并禁止后续写入；未reset/clean缓存或外源。
- 无推送、标签、Release、真实执行器/设备连接；未改GUI、CoreMIDIDriver、设备预设/已学习原映射、TODO/硬件验收文档、Pipe或其他仓库。


### E-B 续派第1次（2026-11-14）：工作区根现场清单路径补齐与剩余项明示跳过

续派原因：机械核对发现此前清单仅在宿主仓内 build/e，用户指定的工作区根 build/e 缺失；同时复核 E-B4 / E-B5 部分完成项是否仍有授权内可补开发。

- 已准备工作区根清单 `/Users/ethan/Documents/AstroController/build/e/bcr-attended.json` 与同内容字段 Markdown `/Users/ethan/Documents/AstroController/build/e/bcr-attended.md`，保留仓内原清单及全部证据。根 JSON SHA256=`7253229eb025e20fec4f4ba3a17fa871f0ec3f6bc90ac04ad605d47dbc35c514`，合法 JSON，schema_version=1。
- 根脚本为 `/Users/ethan/Documents/AstroController/build/e/bcr/field.py`、`full_rehearse.py`、`rehearse.py`；现场执行工作目录为 `/Users/ethan/Documents/AstroController`，命令形如 `python3 build/e/bcr/field.py start-observe`。脚本显式区分 WORKSPACE 与 BCR2000Dev，产品二进制/SDK/工具仍来自本工作区 BCR 仓，运行状态/隔离映射/套接字/报告放根 build/e/bcr。
- 迁移后完整替身演练执行根入口 `python3 build/e/bcr/rehearse.py`：清单10步全部通过、0失败，10步字段结构校验通过；5步声明可能发送、0步电机；真实设备发送0。当前映射按键灯项验证的是 unsupported_feedback，未伪造物理点亮或人工观察。
- 根证据：`/Users/ethan/Documents/AstroController/build/e/bcr/rehearsal.json`、`full-rehearsal.json`、`root-entry-rehearsal.log`；迁移入口首次演练另记 `migrated-rehearsal.log`。结束无 control.sock 残留；演练结束根隔离映射副本与仓内 FV 原副本逐字节相等，未改变原已学习映射。
- E-B4剩余17步：缺少 relative/touch 的2个共享场景，按处理表明确跳过。把BCR绝对旋钮包装成relative、伪造触摸或修改共享fixture断言都越过本轮边界，未做。可用的2场景15步与独立HTTP用例仍保留原通过证据。
- E-B5按键灯实际点亮：当前52按钮均 visualizationOnly、不声明反馈，按处理表明确跳过点亮与人工观察；保留 unsupported_feedback 拒绝验证。正式使能/停止角色仍不可用，不能从ignored事件建立这两个角色。要改变该事实须改已学习映射/设备预设，本轮禁止，故不做。A5隔离副本切映射脚本此前已补齐且本次迁移演练再次通过。
- 当前无剩余可在授权内安全完成的产品开发项；E-B4/E-B5保留“部分完成”，仅上述硬性边界项明示跳过。无合同变更请求，没有需要开发A补库的依赖。
- 本次只补根临时清单/脚本/替身运行证据并追加本交接；没有改产品代码、宿主提交或交付件，不重复无关全量。末次 fetch 后 origin/main 仍 `1ab5f093423b87f8e988d0d630177ee5df8316fc`，HEAD 仍 `28a71b5d9f6232fa945d2c6e427d6d3ef1fb658a`，main干净ahead8/behind0。最终交付路径与manifest哈希不变。
- 给Pipe补充说明原文：现场清单的正式位置为 `/Users/ethan/Documents/AstroController/build/e/bcr-attended.json` 与同名 `.md`，根脚本在 `build/e/bcr/`；这些只有替身软件演练证据，没有实机资格。现有映射的使能/停止按键角色和按键灯仍不可用，不能把ignored事件当作正式输入；本轮不修改映射或预设。


## E 后续推进（2026-11-15）

### 本次结果、范围与提交

- 开工 fetch 后 HEAD=`af16cc0121fbaeab4de7e424d22b10397b0a1925`，origin/main=`1c348b5c4dd906c50a2c7ed6e796261620bc1330`，main干净ahead8/behind0。开工基线由调度已rebase，17项之前的原CI链11命令通过证据在 `build/rebase-2026-11-15/`；本段后面的最终检查为本次自行执行的新证据。
- 本次完成：复用现有BCRProfileTool的只读四角色检查、包内机器报告；升锁A的新独立fixture并接到真实宿主的假传输失败路径；最终全量、根清单预检/替身演练、干净HEAD本地重建和源树外验证。
- 最终HEAD=`9101291ed02fd918053ded76869d280a21acbacf`；结束fetch后origin/main仍为上述1c348b5，main干净ahead11/behind0。全部提交仅本地，没有push/tag/Release，没有改已推历史。
- 本次新增提交（新到旧，完整SHA）：

- `9101291ed02fd918053ded76869d280a21acbacf` docs: gate attended role preparation with offline readiness checks
- `8a0f8618ec337643239ee3483ff7e44c54be878f` test: adopt independent hardware fixture with real host failure paths
- `6c835130d05b40b22dffecdd54f06220d0976bed` feat: check hardware role readiness without changing learned maps

### 只读四角色检查：明确拒绝ignored使能/停止

- 现有 `configs/verify_simulation_roles.py` 是模拟消费侧源码装配检查，不覆盖实体accepted政策，且涉及Pipe子仓，本轮未运行或扩它。现有 `BCRProfileTool` 已是配置交付入口，新增只读 `--check-hardware-roles` 模式，不另建常驻服务或公共合同。
- 实现位于 `BCRConfigurationAdapter/HardwareRoleReadiness.swift`，用既有 `SurfaceEngine` 值副本注入确定性按下/松开，检查真实引擎会不会增加accepted事件计数；不构造MIDI设备、不dispatch任何返回effect，不写入映射、预设、配置或Provider状态。按钮还必须具备明确momentary按下/松开语义；四角色必须独立，轴必须绝对值；反馈检查声明种类与write、显示权限两条件。
- `examples/hardware/role-readiness-request.json` 只是未资格化请求，含现有建议的button.1.1 / pushEncoder.1.1 / pushEncoder.1.2 / button.1.2，不是学习映射或已批准消费绑定。没有生成或修改任何被当作合格实机映射的内容。
- 机器输出包含 `ready`、每角色input_ready/feedback_ready/reasons、missing、所有可用ID及每控件engine_accepts_input/momentary/feedback支持；所有结果均明确 `scope: offline-role-readiness; not hardware qualification`、`hardware_qualified:false`。缺项exit3，非法输入exit2，离线请求满足才exit0。声明write/显示许可不等于实际进程授权或现场资格。
- 当前真实副本报告：ready=false；108控件中56绝对轴引擎可接受，52按钮仍visualizationOnly；可用momentary按钮0、indicator端点0、value显示端点56。linear/steer的input和value反馈声明可用；enable/stop明确列accepted_input_required、visualization_only_input_is_ignored、required_display_feedback_not_declared等原因。即使显式write+显示许可也不能绕过。
- 新增4条Swift正负用例：忽略按钮不能成为角色、momentary/双权限、缺项/重复/错误种类、只读命令机器状态/退出码及输入文件字节保持。通过；没有修改已有断言或用skip让检查变绿。
- 该检查器只是把已知限制自动化、失效关闭；52按钮不会因此变成正式使能/停止。原Provider 1.0工具、Schema、错误语义和硬件输出路径均未改。

### 共享升锁、模拟硬门与新独立fixture

- 锁定共享完整SHA：`3033ffb3b28931960c39913f0b16679f0f51323b`。先完整读A“E 后续推进”接入说明，经 `SURFACE_PLUGINS_SOURCE=../SurfacePlugins` 受管update物化至build/seed/SurfacePlugins；编译没有引用开发克隆路径。SDK仍1.4.0，模拟仍合同1.3，实体1.4。
- `build/e-next/shared-upgrade-simulation.json` 与起点 `build/e/baseline-package/control-contract.json` cmp exit0；最终包control-contract.json再次bytes相等，SHA256=`f1045e601baa94787c759acc0c08e6c9b3fa293d1c0fa5de1af8e6a71e4e2681`。四冻结software fixture均与起点包逐字节相等，原hardware-v1.4的32步及其旧宿主测试未改。
- 新文件 `surface-control-hardware-independent-v1.4.json` 已随包复制并登记共享来源哈希；独立角色表按该fixture ID提供button_ignored=button.1.1、input_a=pushEncoder.1.1、feedback_progress=pushEncoder.1.2、input_only=button.1.2，各ID不同；button_accepted/touch_input=null，绝不伪造能力。
- `IndependentHardwareRuntimeFixtureTests.testIndependentFixtureUsesRealIgnoredButtonAndDisplayFailurePaths` 通过真实BCRHardwareSurfaceControlAdapter、SurfaceSession、SurfaceEngine和测试专用SurfaceDevice出口执行，不只是直接调用共享合同模型。
- 新fixture执行2场景12步：ignored_button_edges_remain_unknown 4步（真实engine_ignored原因，按下/松开均记事件/序号，值始终未知）；value_feedback_failures_are_atomic 8步（value成功、传输失败、NaN、无显示端点拒绝，完整同时间snapshot与整个journal原子不变）。传输失败注入在假SurfaceDevice.send，核对尝试数+1、accepted发送数不增，宿主公开错误仍delivery_failed，仅可信测试运行器归一化为test_transport_rejected。
- 新fixture另2场景20步明确未运行：accepted_button_edges_and_recovery 12步因没有真实accepted按钮；position_touch_independent_edges 8步因没有触摸控件。每场景只由required_roles判断是否可执行，缺其他顶层角色不影响以上12步；已执行场景全部expect均检查。
- 新机器报告 `BCR2000Dev/build/e-next/independent-fixture-report.json`；旧fixture可用2场景15步及缺relative/touch的17步状态保持，没有重写旧场景/断言。无合同变更请求。

### 最后全量及交付检查（macOS）

本次最终执行清单为 `BCR2000Dev/build/e-next/final/results.json`：17项命令全部exit0，未通过重试、放宽断言、改预期失败或删用例刷绿。Source/测试确定后执行，最后仅清单生成器的离线文案/预检步骤提交在检查期间完成；最终format与打包读取干净最终HEAD。

| 检查 | 结果与计数 | 证据（build/e-next/final/） |
| --- | --- | --- |
| dependency/setup/compileall | 全部exit0 | dependency.log / setup.log / compileall.log |
| BuildWorkflow Python全量 | 117通过/0失败/0跳过 | workflow-tests.log |
| Swift全量 | 679通过/0失败/1实机明确skip，总680；五测试包完整通过 | swift-tests.log |
| Provider Python SDK | 6通过/0失败/0跳过 | provider-sdk.log |
| boundary/commands/format | 20模块边界、3 Configs/10 variants、全格式均通过 | boundaries.log / commands.log / format.log |
| 原生ad-hoc build/smoke | 通过；中英文离屏冒烟 | native-build.log / native-smoke.log |
| tools/mcp_integration.py | 通过；未修改其实现 | mcp-integration.log |
| 干净HEAD打包 | 通过；source_dirty=false | package.log / ../final-delivery.log |
| Provider 1.0黑盒 | 15通过/0失败 | provider-blackbox.log、blackbox/summary.json |
| 模拟传输/旧客户端 | 19通过/0失败 | surface-transport.log、transport/report.json |
| 实体真实进程+假设备HTTP/SDK | 4组合通过/0失败/0跳过 | hardware-transport.log、hardware/report.json |
| git diff --check | exit0 | diff-check.log |
| 新fixture定向 | 1 XCTest通过，实际2场景12步；2场景20步缺角色 | ../independent-fixture-final.log；也含在Swift全量中 |
| 离线rolecheck定向 | 4 XCTest通过，已含Swift全量；当前副本CLI预期exit3 | ../affected-final.log、包内hardware-role-readiness.json |
| Linux | 未在Linux运行 | BCR宿主仍仅macOS，本轮未声明Linux资格 |

实机skip为 `HardwareSurfaceControlTests.testRealCoreMIDIQualificationIsOptIn`，本轮未设置其在场环境变量、未运行实机测试。初次新增测试因JSONValue整数正规化与测试map默认JSON字段顺序比较失败，修为共享normalized和sorted-key准确表示后通过；未改生产语义或已有断言。边界检查曾拒绝ProfileTool新增直接模块导入，按既有边界把解析放配置adapter，未放宽边界规则。

### 最终本地交付、INDEX与源树外只读验证

- 目录：`/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-9101291`。
- host=`9101291ed02fd918053ded76869d280a21acbacf`；shared=`3033ffb3b28931960c39913f0b16679f0f51323b`。
- manifest SHA256=`66b126a227eb72296f2cd2a9ad1ce9ebc7bfeba8285dcbc4772d2f3bf2d1ca6c`；source_dirty=false，61个文件哈希。
- 主Provider仍1.0 / SDK1.0.0；surface主字段默认simulation合同1.3 / SDK1.4.0，surface_control_profiles另列hardware1.4。档案/映射：bcr2000.mock/1.3/ef0e106767594759；bcr2000.hardware/1.4/536dde29ef12189d。两个profile/mapping均未为新测试改变。
- 新包含BCRProfileTool可执行文件、role-readiness-request.json、hardware-role-readiness.json、HARDWARE_ROLE_READINESS.md、新独立fixture与独立角色表、SDK测试替身；manifest新增hardware_role_readiness引用。报告明确当前角色未就绪，不是合格映射。
- INDEX用现有独占锁及原子RMW更新，保留全部旧目录/条目；当前精确条目：

```json
{
  "contract_version": "1.3",
  "generated_at": "2026-11-14T16:42:21Z",
  "host": "bcr2000",
  "manifest_sha256": "66b126a227eb72296f2cd2a9ad1ce9ebc7bfeba8285dcbc4772d2f3bf2d1ca6c",
  "path": "bcr2000-surface-1.3-9101291",
  "profile_id": "bcr2000.mock",
  "profile_version": "1.3",
  "sdk_version": "1.4.0",
  "source_commit": "9101291ed02fd918053ded76869d280a21acbacf",
  "surface_plugins_revision": "3033ffb3b28931960c39913f0b16679f0f51323b"
}
```

- `/tmp/bcr-e-followup-9101291` 中只使用最终包内二进制、SDK、符合性检查器与资产验证：全部文件hash、hardware --describe不打开MIDI、hardware profile/mapping/两个fixture角色静态校验通过。
- 同一源树外过程直接运行最终包BCRProfileTool：exit3、ready=false、hardware_qualified=false，56个可接受轴/0可用momentary按钮/0indicator、52个visualizationOnly按钮；输出与包内机器报告完全相等。未使用假MIDI钩子冒充源树外实体HTTP。
- 源树外模拟四fixture保持15pass/0fail/25skip、17/0/48、27/0/56、29/0/68；即88通过/0失败/197明确skip。报告副本 `BCR2000Dev/build/e-next/outside-conformance.json`。真实实体链路/物理显示/人工确认仍未验证。

### 根现场清单同步与替身演练

- 根JSON `/Users/ethan/Documents/AstroController/build/e/bcr-attended.json`、同名MD、`build/e/bcr/{field.py,full_rehearse.py,rehearse.py}` 已同步；宿主仓内清单/field/full_rehearse也保留并增加同一预检。没有替换旧证据日志。
- 现在清单11步（新增E-B0只读角色预检）、5步可能发送、0步电机。E-B0预期exit3，机器记录不可用并禁止正式四角色消费者准备；这不授予额外权限，不自动修映射，其他观察/替身验证仍可继续。
- 根 `python3 build/e/bcr/rehearse.py` 实际运行11/11软件步骤通过、0失败、0真实设备发送、0电机；角色检查blocked-as-expected，不把exit3包装成已准备。报告 `build/e/bcr/rehearsal.json` 与 `full-rehearsal.json`，宿主日志 `build/e-next/root-rehearsal.log`。
- 根/宿主隔离映射副本演练后与原FV只读副本逐字节相等；原用户学习文件/设备档案/预设均未修改。按钮灯步骤仍只验证unsupported_feedback，没有伪造物理点亮或用户回答。

### 给 Pipe 的说明

请使用本地交付 `/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-9101291`，先固定manifest SHA256 `66b126a227eb72296f2cd2a9ad1ce9ebc7bfeba8285dcbc4772d2f3bf2d1ca6c`。host提交9101291ed02fd918053ded76869d280a21acbacf，共享提交3033ffb3b28931960c39913f0b16679f0f51323b；SDK仍1.4.0。模拟仍bcr2000.mock/1.3、mapping_revision ef0e106767594759且发现字节不变；实体仍bcr2000.hardware/1.4、mapping_revision 536dde29ef12189d。

正式四角色准备前可直接在交付目录运行：

```sh
./BCRProfileTool --check-hardware-roles hardware-map.json role-readiness-request.json --hardware-output write --allow-surface-feedback
```

这一步只读，不打开MIDI，也不写学习映射。exit3和ready:false是必须保留的准备拒绝；当前enable=button.1.1、stop=button.1.2都因visualizationOnly/ignored及无indicator被拒绝。linear=pushEncoder.1.1、steer=pushEncoder.1.2的绝对输入/value显示声明可用；全档案56绝对轴，功能momentary按钮0、indicator0，52按钮仍ignored。不得把ignored当accepted或改用绝对旋钮伪装“按住使能”。包内请求不是资格化映射，报告声明write/显示许可也不是实际授权。使用自有configuration时必须传同一 --configuration PATH重新检查。

实体启动方式保持 `BCRProviderService --source hardware --hardware-profile --hardware-map /private/isolated/hardware-map.json --surface-instance-id operator-bcr --port 0 --token-stdin`；需要显示再同时加 `--hardware-output write --allow-surface-feedback`，否则维持缺省observe/零显示发送。Provider1.0流程链无需hardware-profile，写灯时仍须显式write并核对ready.hardware_output及console_events delivery；工具名、Schema、错误语义均未改。SDK仍须显式accepted_sources=("hardware",)，link/epoch/gap失效关闭规则不变。

新增独立fixture在当前政策下验证ignored按钮边沿和值显示失败原子性，不会使现有按钮可用于正式使能/停止。accepted按钮和触摸角色依然不存在；根现场清单现11步，入口为build/e/bcr/，只有替身软件演练结果。交付件未推送、未发布、未经实机验收，提交仅本地。

### 真实剩余限制

- 当前52按键的visualizationOnly/ignored、无按键灯、没有accepted使能/停止不能靠本轮允许范围消除；没有擅改学习映射、预设、设备档案或扩大硬件发送。
- 原硬件fixture17步及新独立fixture20步涉及不存在角色，均按实际政策保留明示未覆盖；不以新增场景替代或删除原断言。
- 未连接实机、未执行在场测试、未改变Provider1.0语义/GUI/发送路径；无实体资格判断，无合同变更请求，无Pipe子仓读写，无根仓库提交。


## E 扩展推进（2026-11-15）

### 开工、范围与最终状态

- 开工本地HEAD=`9101291ed02fd918053ded76869d280a21acbacf`、origin/main=`1c348b5c4dd906c50a2c7ed6e796261620bc1330`，main干净ahead11。fetch后远端前进2提交至 `dd0b52394242ff15522cd005ac8d83d71773458f`（英文README与CoreMIDI启动/快照时序优化）；无冲突rebase自己的11条未推提交，得到基线 `500c2195254b9d209c7cad5cd583b1de9cc6673f`。没有修改远端新增实现。
- 最终HEAD=`1e21f85535d2e3506bf82065e7f30cfa3ecc5332`；结束fetch后origin/main仍为dd0b523完整SHA，main干净ahead13/behind0。
- 本次新增2个本地提交：

- `1e21f85535d2e3506bf82065e7f30cfa3ecc5332` build: deliver independent diagnostics and candidate evidence plans
- `548e80d9d8b1fc6f403d704fc6daaf56bd04a4eb` feat: stage unverified independent hardware role candidates

- 完成新候选stage/verify、原与候选的真实Provider假设备回环、共享只读诊断接入、最终全量/本地重建/源树外校验。没有push/tag/Release、没有根仓库提交、没有连接设备/写BCL或预设、没有改GUI/既有硬件发送路径/Provider1.0语义/根规则/Pipe。

### visualizationOnly根因与可实施边界

- 本仓 `BCRPresetButtonLearning.prepare` 对新导入或既有preview按钮保留visualizationOnly：这是避免新读到的按钮直接继承Agent/宏/参数动作和功能LED回写的宿主安全政策，不是“设备不能发送按钮”。`docs/CONTROL_MAP.md`相应说明与 `docs/HARDWARE_VALIDATION.md`历史记录相符；两份文档只读未改。
- 现有FV隔离学习映射有108个既有身份、52个visualizationOnly按钮，均带momentary声明。所选button.1.1是通道1 CC67，button.1.2是通道1 CC68；旋钮pushEncoder.1.1/1.2是既有CC8/9。只复制这些已有身份，不按面板位置发明地址。
- 历史记录有B1-1/2按下/松开及灯反馈的观测，但不作为本候选的当前现场资格。当前检出可找到的三份preset捕获（encoder-learning-current、final-validation、complete）仅有编码器块、没有按钮块；不能靠它们补当前按钮的fresh press/release、当前preset或每按钮LED地址/效果证据。没有为补证据连接设备，也没有读取工作区之外旧宿主检出。
- 安全候选仅改变新文件中的两枚既有momentary按钮的宿主visualization政策；原地址/编码/pressMode、其他控件、原学习映射/FV副本/档案/预设不变。四个新参数为candidate.button_a/axis_a/axis_b/button_b，无Agent/宏/执行器动作。缺证据保持unverified，不把软件可达当物理可用。

### 候选生成、验证与原文件保护

- 复用现有BCRProfileTool：`--stage-hardware-candidate <source-map> <role-request> <fresh-directory> [--configuration PATH]`，以及 `--verify-hardware-candidate <directory>`。不构造设备、不开Provider、无install/apply/发送动作；不覆写已有目录/文件。写入自己的暂存兄弟目录，原输入字节再核对后发布新目录；失败只清理自建暂存。
- 原map/request与显式configuration（若提供）的SHA256、原字节副本、逐角色变更计划、候选map/config、software-readiness及缺失证据列表都在候选manifest中。重复JSON key/控件/路由/角色、冲突/未知编码、pulse或未知按钮模式失效关闭；当前生成范围仅已有7位CC绝对轴和已有momentary CC按钮，不猜未知编码。
- 未提供实际configuration文件，本次来源配置基准明确是主机neutral默认值的编码快照，SHA256=`4105fd98b48b95f676a0fb93d51a164852abd22a7d2232aaa9298685519d4677`，不是用户当前实际配置。随后生成独立四参数候选配置；没有复制或覆盖用户实际配置。
- 原学习副本来源SHA256=`3534c062b49fda5602a775fc7103d0fb2ccff6104d77f7d422636b5876f34bbd`；原FV文件、仓内build/e副本、根build/e副本以及随包source-map.json在执行前后均为此相同字节/哈希。
- 四条新Swift正负测试通过：新文件且来源/身份/pressMode不变、拒绝重复键/未知编码、pulse/重复角色拒绝、篡改与伪造qualification拒绝。测试只用临时test-only输入，不安装真实文件；没有删除/放宽旧断言。

### 软件就绪与真实资格分列（不可互换）

| 对象 | ready | software_ready | hardware_qualified | 真实含义 |
| --- | --- | --- | --- | --- |
| 原hardware-role-readiness | false | 未单列 | false | 原52按钮仍ignored；无可用momentary按钮/indicator。 |
| 候选software-readiness.json | true | 由其文件scope表明只检查软件 | false | 引擎副本与所声明write/显示权限下，四角色的软件条件满足；不是物理资格。 |
| 候选candidate-manifest.json | false | true | false | 总候选仍test_only/unverified，四类fresh现场证据缺失。 |
| 候选verify输出 | false | true | false | integrity_valid=true只证明文件/计划/来源哈希一致。 |

- 原map：56 accepted轴、0可用momentary按钮、0indicator、56value显示。候选：58个软件accepted输入（56轴+2按钮）、2个momentary按钮、2个indicator、56value显示；其余50个按钮仍preview。
- 原默认实体profile/mapping仍bcr2000.hardware/1.4/536dde29ef12189d；显式候选map+config描述导出为同profile版本、不同mapping_revision=`0283a140c7e310a1`，区分配置身份。没有把候选变成默认档案或消费者资格化绑定。
- 候选总ready永远未据本次fake/哈希提升为true。缺项具体为：匹配既有地址的当前preset身份；两按钮各自真实按下127/松开0及时间/捕获hash；每按钮显示输出地址/编码与现场on/off观察；这份精确候选/端点的在场整链验收。独立candidate-attended-evidence.json保留空证据字段，未自动采集或执行。

### 真实Provider进程 + 假SurfaceDevice与诊断E2E

`configs/verify_hardware_candidate.py`通过真实BCRProviderService进程、loopback HTTP与明确test-only设备验证，source_map_unchanged=true，real_device_sends=0。四组合均观察enable/stop的4个accepted按下/松开边沿，值true/false/true/false、hardware source/origin，松开状态false；原map仍rolecheck exit3/ready=false。候选四角色raw软件检查exit0但hardware_qualified=false，候选总verify仍ready=false。

| 策略 / 显示权限 | 该两次surface显示请求结果 | 请求引起的发送增量 |
| --- | --- | --- |
| observe / 无 | permission_denied | 0 |
| observe / 有 | permission_denied | 0 |
| write / 无 | permission_denied | 0 |
| write / 有 | 按钮灯on与轴value分别accepted | 2 |

这里是请求增量，不是write进程总发送0的声称。原write启动resync与本地输入反馈保持原样；源树外fake记录的进程总发送分别0、0、8、14（write/display组合另含诊断时的4个输入边沿反馈）。全部在假设备，无实机发送。显示不会改变输入序号或伪造成operator输入。

- 完整读取A“E 扩展推进”接入说明，锁共享 `a9558995012a0fff1111d3f1fd8a078c41858636`，经本地获取源受管物化。运行时SDK仍1.4.0、合同/fixture/Swift共享Sources不变。
- surface_control_diagnostics的3文件并列放SDK ZIP（不嵌入surface_control）；两份docs/schema复制并按共享源哈希登记，源码外逐entry hash已核对。没有把运行capture/report或凭据打进冻结交付。
- 诊断API用实际只读Client采到4条新按钮边沿，capture+verify为bounded_complete/exit0；调用集合恰为discover/snapshot/events，没有写工具或拒绝探针。profile/instance/version显式pin，required_controls明确只选enable/stop两个控件，其余未知不冒充已知。
- 实际capture CLI和offline verify CLI都exit0；token经/dev/fd匿名管道传递，未写凭据文件/argv。捕获不含token或endpoint URL；物理qualification/authenticity均false。CLI单页窗口若没有新事件，仍仅软件一致性，未据其声称新操作验证；新4边沿证据来自API窗口。
- 此链共5项软件检查（四策略组合 + 只读诊断API/CLI/offline验证），全部通过；不是5项实机验收。

### 最后全量、模拟不变与默认流程保持

最终清单 `BCR2000Dev/build/e-extended/final/results.json`：18项命令全部exit0。一次最终全量完成，未做无关重试或通过削弱断言刷绿。日志位于同目录。

| 检查 | 结果 | 证据 |
| --- | --- | --- |
| dependency/setup/compileall | 全exit0 | dependency.log / setup.log / compileall.log |
| BuildWorkflow全量 | 117通过/0失败/0跳过 | workflow-tests.log |
| Swift五包全量 | 685通过/0失败/1实机明确skip，总686 | swift-tests.log；含远端新加入的2个UI测试 |
| Provider Python SDK | 6通过/0失败 | provider-sdk.log |
| boundaries/commands/format | 20模块边界、3 Configs/10 variants、格式全通过 | boundaries.log / commands.log / format.log |
| native ad-hoc build/smoke/MCP | 全通过，既有隔离Mock/离屏检查 | native-build.log / native-smoke.log / mcp-integration.log |
| 包、Provider1.0黑盒 | 打包通过，黑盒15/0 | package.log / provider-blackbox.log |
| 模拟传输与旧客户端 | 19/0 | surface-transport.log |
| 原档案硬件HTTP/fake | 4/0 | hardware-transport.log |
| 候选/诊断真实进程fake | 5/0 | candidate-diagnostics.log、candidate/report.json |
| git diff --check | exit0 | diff-check.log |
| Linux | 未运行 | BCR宿主仅macOS；不声明其他平台资格 |

- 模拟--describe字节与最初baseline仍完全一致；四冻结software fixture、原hardware与independent fixture都未修改。源树外模拟checker仍88pass/0fail/197明确skip（逐fixture15/0/25、17/0/48、27/0/56、29/0/68）。
- 原map及原fixture缺角色限制保持；候选只在独立测试文件和显式进程参数中使用，没有重写旧场景或把默认policy转成功能输入。
- 默认根现场清单仍11步/5个发送标记/0电机；本次仅重跑既有fake演练11/11通过，original角色预检仍exit3拒绝，不自动读取/安装/应用候选。证据 `build/e-extended/default-checklist-rehearsal.log`。候选证据清单是单独交付文件，不替换默认现场清单。

### 最终交付、候选绝对路径与哈希

- 最终交付目录：`/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-1e21f85`。
- 完整hostSHA=`1e21f85535d2e3506bf82065e7f30cfa3ecc5332`，sharedSHA=`a9558995012a0fff1111d3f1fd8a078c41858636`。
- manifest SHA256=`79e2a99ca0073a955bd07f8a07da9963e900995d2168a03988394e8271333b78`，source_dirty=false，72个文件哈希。主Provider仍1.0/SDK1.0.0；surface默认simulation1.3/SDK1.4.0，原hardware1.4并列档案不变。
- 候选map：`/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-1e21f85/candidates/unverified-four-role/candidate-hardware-map.json`，SHA256=`bff112e3aec792373d1babf66780889f4eb221e40887916da740affd2421c26f`。
- 候选config：同目录 `candidate-configuration.json`（绝对目录如上），SHA256=`cf533a0f9653651f09aed79e58819fe8b43f19bdb98f5644e24b6ec6fdfd461b`。
- 候选manifest：同目录 `candidate-manifest.json`，SHA256=`d697621b6f816ac00ec874f90c5bf1786bd9c3a7f1f06ae0cd1284edb5cdfa8b`。
- 来源副本source-map.json SHA256=`3534c062b49fda5602a775fc7103d0fb2ccff6104d77f7d422636b5876f34bbd`；source-configuration.json SHA256=`4105fd98b48b95f676a0fb93d51a164852abd22a7d2232aaa9298685519d4677`，neutral-default基准；source request SHA256=`a7b4e1723d588857adb2adfb827ba9d80903126a2d2558532f894872c27a04d7`。更多逐文件hash在候选manifest。
- 独立说明HARDWARE_CANDIDATES.md、需在场证据字段candidate-attended-evidence.json（逐按钮CC67/68、未采集字段null）、候选stage/verify与原rolecheck全部随包。没有自动应用或自动连接入口。
- INDEX现有独占锁/原子RMW保留所有旧目录/条目；当前精确条目：

```json
{
  "contract_version": "1.3",
  "generated_at": "2026-11-14T18:08:26Z",
  "host": "bcr2000",
  "manifest_sha256": "79e2a99ca0073a955bd07f8a07da9963e900995d2168a03988394e8271333b78",
  "path": "bcr2000-surface-1.3-1e21f85",
  "profile_id": "bcr2000.mock",
  "profile_version": "1.3",
  "sdk_version": "1.4.0",
  "source_commit": "1e21f85535d2e3506bf82065e7f30cfa3ecc5332",
  "surface_plugins_revision": "a9558995012a0fff1111d3f1fd8a078c41858636"
}
```

### 源树外核对

`/tmp/bcr-e-extended-1e21f85`只使用最终交付内二进制、SDK与资产：

- `readonly.log` / `summary.json`：全部文件hash、原hardware静态描述/roles、原rolecheck拒绝、候选verify ready=false/软件true/物理false、SDK诊断3文件共享hash均通过；未用fake冒充实体只读符合性。
- 同目录 `fake-process.log` / `fake-process-e2e/report.json`：另行明确test-only的真实Provider/fake四组合+诊断5项通过；不与上一条静态只读资格范围混同。诊断运行文件/报告位于交付目录之外。
- 摘要副本 `BCR2000Dev/build/e-extended/outside-readonly-summary.json` 与 `outside-fake-process-summary.json`。没有检查在等待/超时/失败，没有额外重试。

### 给 Pipe 的说明

本地交付更新为 `/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-1e21f85`，manifest SHA256 `79e2a99ca0073a955bd07f8a07da9963e900995d2168a03988394e8271333b78`；host 1e21f85535d2e3506bf82065e7f30cfa3ecc5332，shared a9558995012a0fff1111d3f1fd8a078c41858636，SDK仍1.4.0。模拟1.3/bcr2000.mock/ef0e106767594759与原实体1.4/bcr2000.hardware/536dde29ef12189d不变；原52按钮仍ignored、rolecheck ready=false，不能直接用于正式使能/停止。

包内增加了独立候选 `candidates/unverified-four-role/`，只在新map中把已有button.1.1（通道1 CC67）与button.1.2（通道1 CC68）改为软件功能输入，旋钮仍pushEncoder.1.1/1.2既有CC8/9；新config只含四个中性参数。候选描述mapping_revision 0283a140c7e310a1，软件回环已验证accepted按下/松开和灯反馈双权限，但候选总ready=false、software_ready=true、hardware_qualified=false，缺当前preset/真实边沿/每按钮LED/在场整链证据。不要把software-readiness.json的ready:true当作实机资格，也不要把候选当作已安装或默认映射。

可以只读运行 `./BCRProfileTool --verify-hardware-candidate candidates/unverified-four-role`；要另建副本用 `--stage-hardware-candidate hardware-map.json role-readiness-request.json /private/new-candidate`。都不会安装、发送或修改原文件。独立观察命令仅是待在场授权后的文档，不由脚本自动执行：

```sh
./BCRProviderService --source hardware --hardware-profile --hardware-map /private/new-candidate/candidate-hardware-map.json --configuration /private/new-candidate/candidate-configuration.json --surface-instance-id candidate-review --port 0 --token-stdin
```

此命令保留缺省observe。显示验证还须write与allow-surface-feedback同时满足并在场确认；原write启动resync语义不变，应分开统计启动发送与请求发送。原默认现场清单不会自动应用候选。

SDK ZIP并列增加surface_control_diagnostics。capture只discover/snapshot/events、有界、固定身份/版本，hardware显式accept；verify完全离线。capture和verify的0只表示明确scope内软件记录一致，1表示结构有效但诊断未完成/失败，2表示配置/损坏；未知、断开、旧epoch、gap不被当通过，physical_qualification/authenticity_verified始终false。本次实际Provider/fake E2E采到了4条新按钮边沿，凭据只经匿名管道，未把capture当作物理资格。所有交付未推送、未发布、未经本候选实机验收，提交仅本地。

### 剩余限制与范围终点

候选的软件链与只读诊断交付已完成；当前真实按钮边沿/当前preset匹配、候选LED效果与在场整链证据尚缺，不能离线补成实体资格。原映射、FV副本、档案、设备预设字节未变；没有连接设备、刷固件、写BCL、修改GUI/发送路径/Provider1.0合同，未读取或修改Pipe，未修改根规则。没有当前可安全推进而未做的开发项；剩余为明确未采集的实机证据。

E 扩展交接的候选绝对路径补充（便于直接机械核对，不替换前文）：

- `/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-1e21f85/candidates/unverified-four-role/candidate-hardware-map.json`
- `/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-1e21f85/candidates/unverified-four-role/candidate-configuration.json`
- `/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-1e21f85/candidates/unverified-four-role/candidate-manifest.json`
- `/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-1e21f85/candidate-attended-evidence.json`

## F-B 供应方监督轮交接（2026-11-16；开发始于2026-11-15）

本节只追加。本轮不连接真实设备、不运行实机测试、不改设备预设/原学习映射/默认设备档案/宿主TODO/硬件验收文档、不push/tag/Release；没有写Pipe。监督正式返工2次，均已修复并提交。最终包登记完成；根INDEX的superseded/F-final标记由监督统一原子追加，开发未覆盖它们。

### 起终点、提交与范围

- 开工fetch：HEAD=origin/main=`7f1656341b8659a6c1218bc877f3474b39f6984f`，main干净。
- 最终fetch：origin/main仍=`7f1656341b8659a6c1218bc877f3474b39f6984f`；HEAD=`e6152d75e7171252e40cec90c519bf7efebcdb11`；ahead4、behind0、工作树干净。没有rebase/merge/stash/reset/分支/worktree/推送。
- 四个本地提交依次为：
  1. `607f86713a1708a4324ebfb2222bcea8d823bc01` `fix(provider): close F review safety and compatibility gaps`：F1/F2/SDK隔离/SC-R05共享composition与adapter上下文，故以一份可独立构建的连贯实现提交；不是拆出未完成中间状态。
  2. `ca0524e` `build: lock F reviewed SurfacePlugins 8388873`：只升锁共享库`8388873f43dacbcd5c0fc4e3eda5590c42b41e90`，受管SOURCE获取，无源码编译旁路。
  3. `99d72eec785a6cdd7b6b1e843f2c5587576df0ac` `fix(diagnostics): reject incomplete candidate event pages`：正式返工1；候选probe拒绝不完整/丢弃/换代的Provider事件页。
  4. `e6152d75e7171252e40cec90c519bf7efebcdb11` `test(provider): freeze E-pre discovery and fixture bytes`：正式返工2；包内binary的1.3原始description与四fixture固定黄金SHA持续回归。覆盖缺口，首次即通过，行为红测N/A。

### F1安全修复、边界与证据

`SurfaceSession.hardwareLifecycleFeedback`默认true，保持GUI与旧普通session语义；headless composition明确false。configureFeedback、synchronize、adoptHardwareSnapshot、selectSource、replaceConfiguration、重连等fullFeedback出口统一经`performLifecycleFeedback`。不改变Provider1.0显式参数写的名字/Schema/错误语义，不把旧parameterWrite权限偷换成新的surface显示flag。

- 旧非空绑定配置的真实Debug进程在write启动发送`[176,8,23]`，新startup零发送断言失败：`build/f/hardware-before-valid2.log`有`AssertionError: Startup replayed bound engine feedback`。该首次脚本finally还沿用前一组合的lifecycle_mark，附带第二个Exit断言；后来修复脚本局部初始化，不隐藏原始startup失败。
- 修复后`verify_hardware_surface_transport.py`用非空参数绑定，四组合observe/write×显示关闭/开启，检查startup、断开/重连、远程mock→hardware切换、退出计数不增；显式显示先存在后重连也不重放。owner模式4/0/0：`build/f/hardware-owner-final.log`及对应目录report；三凭据模式4/0/0：`build/f/hardware-scoped-final.log`及report。Debug fake完全不创建CoreMIDI。
- 新Swift用例`HardwareOutputPolicyTests.testHeadlessLifecycleDoesNotReplayNonemptyBindingsOrDisplayState`覆盖configure/synchronize/replace/source/reconnect及显式旧参数/新显示后重连；旧`testWriteAndUnspecifiedSessionPolicyMatchOriginalByteSequence`黄金字节断言原样保留。
- fake远程切回hardware第一次失败（native=nil）保留`build/f/hardware-scoped.log`；只允许已经显式创建的Debug test-double视作所选受控硬件，release路径仍必须有native；未放宽生产门禁。
- 合同1.4显示仍同时要求hardware_output=write、allow-surface-feedback、parameterWrite、connected。Provider1.0旧参数写用原parameterWrite（默认true，--read-only关闭）+write，不能笼统说它也受新显示flag控制。
- SDK运行时ZIP排除`surface_control_testing`；独立`TEST-ONLY-surface-control-testing-1.4.0.zip`单列test_artifacts.path与所有支持源Git字节SHA；原附件不修改。

### F2目录裁定与差异

裁定原文：**Provider 1.0 的冻结范围是已有工具的名字、Schema、错误语义；新增工具属于加法，不破坏兼容。加法须登记且可核对，仅对应显式开启能力的工具在该能力启用时才出现。**

旧artifact-05 manifest=`aca7e2112531acc1d1ccf0f6c361107ca06df2da21bfb3bc32511ab4be881ad8`。真实旧/新进程对照完整描述在`build/f/baseline-old-new-catalogues.json`；旧25不是缺省，而是--robot-sim模式。

| 启动 | 旧artifact-05 | 开工值 | 修复后 | 相对旧值 |
| --- | ---: | ---: | ---: | --- |
| 缺省 | 21 | 30 | 21 | 无差异 |
| --robot-sim | 25 | 45 | 38 | 13已登记shared/robot增项 |
| --chassis-sim | 25 | 45 | 38 | 13已登记shared/chassis增项 |
| 双sim | 28 | 59 | 52 | 24已登记增项 |
| --no-console | 3 | 5 | 3 | 无差异 |

Pipe所见新增20逐名如下，全部原有25描述比较为0变更/0删除：

| 新增项 | 开工缺省出现 | F后headless门 |
| --- | --- | --- |
| list_midi_endpoints | 是 | 无对应callback，移出headless；GUI保留 |
| set_midi_endpoints | 是 | 同上 |
| get_preset_alignment | 是 | 同上 |
| preview_preset_alignment | 是 | 同上 |
| apply_preset_alignment | 是 | 同上 |
| restore_preset | 是 | 同上 |
| dismiss_preset_alignment | 是 | 同上 |
| surface_capabilities | 是 | 仅robot/chassis显式能力 |
| surface_events | 是 | 仅robot/chassis显式能力 |
| surface_robot_acquire | 否 | --robot-sim |
| surface_robot_advance | 否 | --robot-sim |
| surface_robot_enable | 否 | --robot-sim |
| surface_robot_initialize | 否 | --robot-sim |
| surface_robot_move | 否 | --robot-sim |
| surface_robot_release | 否 | --robot-sim |
| surface_robot_renew | 否 | --robot-sim |
| surface_robot_reset | 否 | --robot-sim |
| surface_robot_snapshot | 否 | --robot-sim |
| surface_robot_stop | 否 | --robot-sim |
| surface_robot_trace | 否 | --robot-sim |

三类其余增项：chassis的11个surface_chassis_*，独立surface合同7个surface_control_*（simulation-profile/configuration、surface-instance-id、任一surface权限flag或hardware-profile显式启用）。权限flag不另发明不同Schema；无可用能力不暴露工具。完整表与所有单flag/组合说明在`docs/PROVIDER_TOOL_COMPATIBILITY.md`，Provider API/README追加同裁定。

机器清单`provider-tool-compatibility.json`含冻结25的完整descriptor、完整descriptor SHA与description/inputSchema/outputSchema各自SHA；编码为UTF-8、sorted object keys、ensure_ascii=false、紧凑逗号冒号、无末尾换行，数组顺序和所有字段保持。它证明固定编码下完整描述逐字节相等，不声称任意wire空白/键顺序稳定。

只读核对（凭据由进程所有者从私有管道输入，不写argv/报告）：

```sh
python3 <delivery>/diagnostics/verify_provider_catalogue.py --url <owned-ready-url> --provider-id <owned-ready-provider-id> --token-stdin --robot
```

缺省去掉--robot；选中surface时加--surface，另有--chassis/--no-console。命令只tools/list。失败不回显第三方正文；`test_reflected_credential_in_unregistered_peer_tool_is_never_printed`覆盖恶意工具名反射凭据。监督预审指出并修了初稿ValueError文本泄漏风险。CLI元协议初稿漏metadata，真实命令失败保留`build/f/catalogue-cli-before.log`；修正现代MCP元信息、mirrored headers、provider响应身份后，真实CLI本身正例在14case黑盒中运行，`build/f/catalogue-commit.log`=14/0/0（含固定canonical discovery黄金）。不再用只调用verify函数冒充CLI验证。

### F3 Pipe资料、候选边界与SC需求

- `docs/F_PIPE_HANDOFF.md`给四流程推荐control→已有neutral参数：prepare `pushEncoder.1.1→general.1`、start `.1.2→general.2`、pause `.1.3→general.3`、cancel `.1.4→general.4`，现有CC8/9/10/11绝对轴；仅推荐消费映射，不新增业务合同。参数0..100，raw0..127；新动作阈值/回零/防重复由Pipe定义，当前预设和业务流程尚未在场资格化。
- 三反馈已有neutral参数/控件：`general.5→pushEncoder.1.5`（state）、`general.6→pushEncoder.1.6`（progress）、`general.7→pushEncoder.1.7`（link）。Provider1.0 set_parameter写0..100；1.4反馈用control_id+kind:value写0..127显示overlay，不修改parameter。参数target与物理actual不混称；sent只传输接受。
- BCR旧现场清单`BCR2000Dev/build/e/bcr-attended.{json,md}`内含Provider1.0与1.4两段；新headless生命周期以F零发送为准，旧E写启动/重连回写的文字是历史。未改硬件方验收档案。
- 新候选清单：包内`attended/bcr-four-role-candidate.{json,md}`，来源`configs/prepare_f_candidate_attended.py`；14步、6步可能发送、真实执行0；每步命令/提示/一个问题/自动判据/失败停止。包内`F_CANDIDATE_ATTENDED.md`含私有pipe供凭据方法。
- 四角色独立于四流程指令：enable=button.1.1(CC67)、stop=button.1.2(CC68)，各momentary127/0；linear=pushEncoder.1.1(CC8)、steer=.1.2(CC9)。候选仍ready=false/software_ready=true/hardware_qualified=false，mapping0283a140c7e310a1；默认仍536dde29ef12189d，52按钮visualizationOnly，尚不可作为enable/stop或灯。
- 候选计划依次核对preset/来源与candidate哈希→两键各新boolean边沿→两键各Provider1.0 raw127/0→每灯on/off单条CC输出与不变input_sequence→owned-Mock双轴归中/使能/松手/stop/拔线。`f_candidate_probe.py`固定bcr2000.hardware/1.4+mapping，raw/display拒不完整/丢弃/换代/有gap页。人的preset与灯观察另录，不能由软件替答。
- **Pipe现状仍有消费方前置工作**：当前BCR plan硬编码blocked，没有独立stop阶段；它须在下个授权窗口采用F候选/角色/pins并补stop试验后才能执行整链。提供真实`attended_chain.py --run-directory ... --phase <当前提示phase> --yes`命令，不伪称现在已跑通。实机本轮零次。
- 后续promotion明确列出文件/字段：只在新promoted map副本将两指定entries.visualizationOnly=false，保留MIDI identity/pressMode；用候选configuration的parameters/assignments及momentary/absolute；改操作者选定启动map/config引用、消费角色/expected pins；新在场报告后由责任人另行更新默认选择、重新description/mapping_revision/epoch/manifest/INDEX/消费者固定值。本轮不做，不手改候选ready=true、不改冻结包。
- 候选fake演练命令：`python3 configs/verify_hardware_candidate.py --binary build/swiftpm/debug/BCRProviderService --profile-tool build/swiftpm/debug/BCRProfileTool --source-map ../deliveries/bcr2000-surface-1.3-1e21f85/hardware-map.json --output build/f/rework1-candidate-rehearsal --diagnostics`；6case通过/0失败/0跳过，包含真实子进程probe boolean/raw边沿及on/off命令，结果`build/f/rework1-candidate-rehearsal.log`与report。原source-map SHA始终3534c062b49fda5602a775fc7103d0fb2ccff6104d77f7d422636b5876f34bbd。
- SC-R01：真实进程测试`hold_expiry_within_half_second_under_stalled_connections_and_request_floods`，命令`python3 configs/verify_surface_control_transport.py --artifact ../deliveries/bcr2000-surface-1.3-e6152d7 --output build/f/final-approved-transport`；完整transport19pass/0fail/0skip，慢连接24，未认证2634次/认证1298次flood，expiry_lag_s=0.001、bound_s=0.5。`build/f/final-approved-transport.log`及report；原0.5断言原样保留。模拟lease调度不授予物理急停资格。
- SC-R05：旧principal-file只存owner/interface/system的opaque身份，不发两凭据，原本不能区分两个共享bearer客户端。新增显式`--surface-client-tokens-stdin`严格JSON{owner,operator,display}私有pipe≤512bytes；与旧stdin/env冲突拒绝、普通文件/设备stdin拒绝。owner旧权限不变；operator只surface读+input/renew，display只surface读+feedback，secondary禁reset/legacy工具/SSE/DELETE，允许只读MCP握手。硬件input/renew仍固定拒绝。两个secondary ID仅内存、明确排除v1三个ID，重启换号，v1文件不扩。所有client共享旧额度，权限拒绝不计写额度，客户端不能指定writer。
- SC-R05最终Release包真实进程证明：`python3 configs/verify_surface_clients_transport.py --binary ../deliveries/bcr2000-surface-1.3-e6152d7/BCRProviderService --output build/f/final-approved-clients`=11/0/0；双MCP协议、每协议24条并发input/feedback事件不串writer、secondary之后owner权限/context恢复、共享2/s额度、错误/重复/缺键/超长/非pipe/旧输入冲突、不泄漏凭据。`docs/SURFACE_CLIENTS.md`提供同名三token内存接入示例。

### 完整测试报告与首次问题（数字来自命令/XUnit/JSON输出）

| 阶段/命令 | pass/fail/skip | 日志/说明 |
| --- | --- | --- |
| 首次`python3 configs/macos_workflow.py test` | 未开始测试，exit1 | build/f/baseline-swift.log：既有owned缓存revision不符；显式管理器update后再跑，不reset/clean外源 |
| 起点`SURFACE_PLUGINS_SOURCE=../SurfacePlugins python3 configs/macos_workflow.py test` | 695/0/1，total696 | build/f/baseline-swift-after-cache-update.log；build/test-runs/run-_xfc20nd/xunit.xml |
| 起点`python3 -m unittest discover -s Tests/BuildWorkflowTests -v` | 126/0/0 | build/f/baseline-buildworkflow.log |
| 起点`PYTHONPATH=Clients/Python python3 -m unittest discover -s Clients/Python/tests -v` | 6/0/0 | build/f/baseline-client.log |
| 起点格式/20模块边界/命令校验 | 通过 | build/f/baseline-{format,boundaries,commands}.log |
| 最终`SURFACE_PLUGINS_SOURCE=../SurfacePlugins python3 configs/macos_workflow.py test` | 697/0/1，total698 | build/f/rework2-swift.log；build/test-runs/run-rx6y_yrz/{swift-test.log,xunit.xml,plan.json} |
| 最终BuildWorkflow全量同起点命令 | 131/0/0 | build/f/rework2-buildworkflow.log |
| 最终Python客户端全量同起点命令 | 6/0/0 | build/f/rework2-client.log |
| 最终格式/20模块边界/命令校验/diff | 通过 | build/f/rework2-{format-check,boundaries,commands}.log；提交前git diff --check |
| 正式返工1新probe分页用例，修前 | 1/2/0 | build/f/rework1-pagination-before.log，两个断言`0 != 1`，旧probe误成功 |
| 正式返工1修后 | 3/0/0 | build/f/rework1-pagination-after.log；最终131中包含 |
| 正式返工2raw黄金 | 首次通过，红测N/A | build/f/rework2-transport.log首行与最终final-approved-transport.log；覆盖补足而非行为修复 |

最终唯一skip仍为既有`HardwareSurfaceControlTests.testRealCoreMIDIQualificationIsOptIn`；没有启用实机开关，也没有新skip/xfail/retry。Swift新增2例：headless lifecycle、SurfaceClientCredentials严格记录/身份排除；Python新增5例：冻结描述变更/未知增项、恶意反射无泄漏，以及probe完整单条/不完整第一页/已丢弃三例。旧断言不删除不放宽。

其他首次问题均保留：`hardware-before.log`与`hardware-before-valid.log`是测试配置初稿漏required pages/macros/错误target shape，尚未进入被测行为；`clients-build.log`是新Error initializer访问级别编译错误，改为public后全量通过；`clients-concurrent.log`是测试误用event.type而非合同kind；`clients-before.stderr.log`是既有Release开发binary拒新flag的辅助复现（其原build revision未登记，不能冒充精确7f起点的运行证据）。SC-R05基线能力缺失同时由7f源码Options/单bearer/固定remote writer路径确认。没有把这些初稿失败算通过或删日志。

Linux本轮未运行；宿主依赖macOS/CoreMIDI/SwiftUI，本机没有本轮Linux执行结果。未push，所以也没有本轮远端CI结果；不能把基线CI绿当作4个新提交的CI。没有起点实际失败的测试；首次缓存门禁失败单列为环境准备问题。

### F4最终包与源树外核对

- 唯一有效最终BCR包：`/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-e6152d7`。
- manifest SHA-256：`6732f0a2ba7cffee40b1fc2bbede0124951eba27c8cb14b5f7e4feaf53930da5`；78文件；host e6152d75e7171252e40cec90c519bf7efebcdb11、shared8388873f43dacbcd5c0fc4e3eda5590c42b41e90。manifest明确origin7f165...、ahead4/behind0、source_dirty=false、source_unpushed=true、status=local-unpushed-candidate、published=false、physical_qualification=false。旧99d包保留但由监督INDEX superseded_by指向e615。
- Provider1.0/SDK1.0.0；surface simulation1.3/hardware1.4，SDK1.4.0；bcr2000.mock/1.3/ef0e106767594759；bcr2000.hardware/1.4/536dde29ef12189d；显式四角色候选0283a140c7e310a1仍未资格化。
- schema SHA=`7d94eda8797deba4785760346ba97e1a2b0d358a1a6feb7a44f8f59a16d7d8a6`；旧SDK1.0 ZIP SHA=`6049e8d93dea6c51eadf7e15c2d206288ee836627ffe094ce4db95ba004132d3`，与旧件原字节一致。
- runtime SDK1.4.0 ZIP SHA=`6be24d48b18fbde779e60a6bdc0abae0e65d3b477e0efa02ef3a0cc26cdc5468`；独立TEST-ONLY ZIP SHA=`5acb1eb0613b278e9a93597a6144018414347d7068618957d07b7022a88b46a4`；冻结工具清单文件SHA=`3e7231c98669e375b8b83177e639b08c66c6aba044dbe650dbae4c862f3c5044`。
- 干净HEAD打包命令：`SURFACE_PLUGINS_SOURCE=../SurfacePlugins python3 configs/package_provider.py --output-root ../deliveries --hardware-map ../deliveries/bcr2000-surface-1.3-1e21f85/hardware-map.json`，日志`build/f/final-approved-package.log`。独占原子INDEX发布，不删原目录。

源树外命令实际cwd=/private/tmp，编排文件`BCR2000Dev/build/f/outside_verify.py`只使用包内binary、SDK ZIP中的surface_conformance/surface_control_diagnostics、包内目录核对CLI和包内fixture；证据`/private/tmp/bcr-f-outside-final-complete/summary.json`，主输出`build/f/outside-final-complete.log`。

模拟检查进程显式`--simulation-profile --allow-device-control --allow-simulation-control --allow-surface-input --allow-surface-feedback --allow-surface-reset --write-limit 1000`，与既有reference transport一样声明足够的检查额度。生产缺省仍60/s，已有2/s预算断言不变。四冻结fixture全部运行包内`python -m surface_conformance`，公开模式明确skip私有状态/时钟/生命周期注入场景：

| fixture | pass/fail/skip |
| --- | --- |
| v1 | 15/0/25 |
| v1.1 | 17/0/48 |
| v1.2 | 27/0/56 |
| v1.3 | 29/0/68 |
| 合计 | 88/0/197 |

历史编排问题完整保留：`outside-final.log`最初roles切片漏schema_version导致CheckFailure；`outside-attempt2.log`漏--allow-simulation-control，四组0pass/285skip，未称为完整通过；`outside-final-approved.log`补权限后同进程连续fixture超默认60/s，v1.3=7pass/6fail/84skip、前三组15/17/27pass，失败全部rate_limited。明确配置既有检查额度1000后最终完整88/0/197，不改变默认配置或任何测试断言，不对失败操作重放/重试。最终成功证据只取final-complete目录。

包内诊断capture/离线verify各exit0，source=simulation、bounded_complete，2个有效页、0事件、unknown0；new_events_not_observed明确unavailable，authenticity_verified=false/physical_qualification=false。凭据只匿名pipe经/dev/fd传递，捕获与日志检查无凭据。硬件只运行包内binary的--describe-surface静态路径，核对profile/所有accepts_input=false/mapping和原description相等，未创建CoreMIDI，未运行带硬件连接的live符合性。

另从/private/tmp运行`build/f/outside_robot_catalogue.py <final-delivery>`，仅启动包内Mock --robot-sim进程和包内只读CLI；38总工具、完整冻结25逐项哈希相等、13已登记增项。证据`/private/tmp/bcr-f-robot-catalogue-e6152d7/report.json`、`build/f/outside-frozen25.log`。默认/surface核对另在完整编排中为28总/21冻结在场/7已登记surface增项，不把缺省称作25。

本轮软件工作与两次返工已完成；实机preset/真实127/0、物理LED、owned-Mock联合链仍待后续授权。Pipe采用固定值/角色/独立stop步骤由Pipe窗口负责；推送、发布仍未授权且未做。未来仅ff推送SHA不变无需重包；若rebase改变任何源SHA，必须重建包并更新Pipe固定值，不能沿用本manifest。

补充精确锁提交SHA：`ca0524e170325b67eef8a95931fe0fc181114840`（上表缩写ca0524e的完整值）。最终模拟XUnit计数亦已用Python逐testcase统计输出：baseline pass695/fail0/skip1/total696；final pass697/fail0/skip1/total698，没有把skip算入pass。


## G-B 宿主内部收敛交接（2026-11-16，G2待监督最终签收）

本节只追加。仓库为工作区内BCR2000Dev，开发B只写本仓；监督/独审读diff后由监督推main。开工fetch后origin/main和HEAD均为`e6152d75e7171252e40cec90c519bf7efebcdb11`、工作树干净；共享锁始终`8388873f43dacbcd5c0fc4e3eda5590c42b41e90`。G2提交前fetch，origin仍259fff、ahead0/behind0；本次本地最终HEAD `5132ba3a66872363e6274cf36061d8222840f13d`，提交后干净。无分支/worktree/stash、无改写已推历史、无实机、无tag/Release；F交付目录/INDEX/附件/设备档案/映射/硬件文档/宿主TODO/Pipe均未改。G9只读评估，未改JSON解析或升锁。

### 提交与CI

```text
bc361a56c0cf99fe97816b886bc515a70cfcbb4c test(architecture): enforce explicit host layer dependencies
6ef15749ee40287e15d41ec74f66ccda7b60d752 test(architecture): reject qualified reverse layer imports
153cdb3548b819f0a609e3716f39d80256518d8c test(feedback): record provider and GUI output sequence goldens
966d4879e7bf8a624fe61fa7fed46c069a1cb14b refactor(feedback): carry dispatch timing in immutable plans
381d1b0ace30d9ba8fe607beb2f3b29cbfad9b89 perf(provider): document controlled debug tick measurements
b3a50db22a415caccca500ea13ab4bc2dc32aee1 refactor(testing): retire the per-case execution backend
7a7064b6f153b24a40895a0e4e2ed22157936f09 docs(testing): distinguish shared and mixed-runner assessments
259fff33a5e884499555e65c109dcd76415c3e1b refactor(runtime): remove legacy domain and export facades
5132ba3a66872363e6274cf36061d8222840f13d refactor(console): separate device work and presentation ownership
```

| 项 | 精确采用提交 | 监督核对的CI编号/结论/总耗时 |
| --- | --- | --- |
| 起点 | e6152d7 | 43735546239 success 176s |
| G3边界与返工1 | 6ef1574（含bc361a5） | 43738378878 success 162s |
| G6黄金与统一计划 | 966d487（含153cdb3） | 43741162231 success 204s，checks200s |
| G7测量，无产品优化 | 381d1b0 | 43741739847 success 107s |
| G8单一路径及事实文档校正 | 7a7064b（含b3a50db） | 43742368649 success 126s |
| G1直接共享值 | 259fff3 | 43791146745 success 230s，checks227s |
| G2实际owner拆分 | 5132ba3 | 本节追加时仅本地，待监督审查/推送/精确CI，后续追加，不猜结果 |

上述已完成CI均小于300s。204/230s高于起点176s，107/126s低于起点；不同编译量/缓存状态，不能把差值当重构性能收益。CI原JSON在根build/g-main/ci-{g3,g6,g7,g8-b,g1}.json（由监督保存）；本机macOS运行，**本轮没有Linux执行结果**，不能借共享库CI宣称宿主Linux通过。

### 全量与命令：精确可复核

以下相对路径除明确“根”外都相对BCR2000Dev。逐testcase统计来自命令读取xUnit，机器汇总`build/g/final-counts.json`；pass不含skip。

| 阶段 | 命令与日志 | pass/fail/skip/total | native批量计时与xUnit |
| --- | --- | --- | --- |
| 起点 | `python3 configs/macos_workflow.py test`；build/g/baseline/swift.log | 697/0/1/698 | 13.2s，build/test-runs/run-etyo2n4p/xunit.xml |
| G6改发送源之前，增加2个黄金用例 | 同命令；build/g/g6/golden-full-before.log | 699/0/1/700 | 12.7s，run-92073a_v/xunit.xml |
| G6最终squash后 | 同命令；build/g/g6/squashed-full.log | 702/0/1/703 | 10.1s，run-spku9o_7/xunit.xml |
| G8最终 | 同命令；build/g/g8-swift.log | 702/0/1/703 | 9.5s，run-lfto49_5/xunit.xml |
| G1最终缺省build-path | 同命令；build/g/g1/final-swift.log | 708/0/1/709 | 10.8s，run-cez8rqxi/xunit.xml |
| G1最终全新build-path | 下述真实batch命令；build/g/g1/final-fresh-batch.log | 708/0/1/709 | 10.1s，run-gttp3mtl/xunit.xml |
| G2最终 | 同缺省命令；build/g/g2/final-swift.log | 715/0/1/716 | 13.3s，run-spkf_o9w/xunit.xml |

唯一既有skip仍为`HardwareSurfaceControlTests.testRealCoreMIDIQualificationIsOptIn`；没有新skip/xfail/retry、没有更改任何实机开关。全量计数698→703为G6新增5方法，703→709为G1新增6方法，709→716为G2新增7方法；既有方法没有删减。

起点/最终Python与静态检查：

- `python3 -m unittest discover -s Tests/BuildWorkflowTests -v`：起点131pass/0fail/0skip，build/g/baseline/workflow.log（9.586696667s）；G3新增7后138pass/0fail/0skip，最终build/g/g2/workflow.log（9.679180083s）。中间最终日志g3-rework-workflow、g6/squashed-workflow、g8-workflow-final、g1/full-workflow均保留。
- `PYTHONPATH=Clients/Python python3 -m unittest discover -s Clients/Python/tests -v`：起点和最终6pass/0fail/0skip；baseline/clients.log与g2/clients-corrected.log（3.057s）。最后一轮首次漏PYTHONPATH，g2/clients.log为ImportError/1error，不是产品失败，改用正确命令后6pass；旧日志保留。
- `python3 configs/check_domain_boundaries.py`、`python3 configs/validate_repo_commands.py .`、`git diff --check`最终exit0；g2/{boundaries,commands,diff}.log和checks.json。`python3 configs/format_repo.py --staged --check`最终exit0，g2/format.log；提交钩子0格式改动。起点误用`--check`漏scope的usage exit2保留baseline/format.log，正确`--all --check`成功见baseline/format-corrected.log。开发中误把format当macos_workflow子命令同为usage错误，未作为检查通过。
- 每次源改动后用相应最终集验证，只有文档事实校正7a7064b未重复无变化的产品全量；其父b3a50db全量703通过。

G1从零构建和正确同法验证完整命令（没有clean旧build）：

```sh
swift test --build-path build/g/g1-clean --jobs 2
python3 - <<'PY_BATCH'
from configs import macos_workflow
macos_workflow._run_tests(['swift', 'test', '--build-path', 'build/g/g1-clean'])
PY_BATCH
```

第一条辅助stock串行编译成功，但当时705方法为703pass/1fail/1skip，`SSEStreamTests.testBackpressureActuallyClosesTheClientConnection`等待10秒后CancellationError；build/g/g1/fresh-build-test.log、fresh-counts.json。**未归因**：没有7a相同stock基线复现，不能称“原有无关失败”；没有重跑stock刷绿，也没有改该测试超时/断言。SSE方法/HTTPTransport/ManualHostTime去imports后相对7a逐字节相同，sse-unchanged-proof.json，只排除这些源码直接差异，不冒充根因。规范batch在同fresh产物首次705/0fail/1skip（run-43_gugkr，fresh-batch.log）与补齐新4方法后709/0fail/1skip均过；default最终也过。实际fresh路径证据在两个run目录binary-path.log/xctest-path.log（`.../build/g/g1-clean/out/Products/Debug`），不是只凭计数或plan.json。删除旧module的独立编译目的已满足，剩余辅助串行SSE失败保留供终审。

### G3：四层依赖检查与正式返工1

check_domain_boundaries.py保留旧ALLOWED断言，增加显式runtime/bridge/device/transport及composition角色、manifest依赖方向和递归Swift源导入检查。检查器自己的反例测试同时覆盖manifest逆依赖、深目录桥导入设备、新module必须登记角色、外层合法依赖，以及缩进/attribute/access-qualified合法Swift语法。

正式返工1来自监督实测`    import BCRCoreMIDIDriver`、`@preconcurrency import ...`、`public import ...`漏检。红：g3-rework-before.log，7methods中4个failure records（含三个语法subtest），典型`AssertionError: Lists differ: [] != ['Layer import violation: Sources/BCRMCPAdapter/Bad.swift -> BCRCoreMIDIDriver']`；绿：g3-rework-after.log 7pass，g3-rework-workflow.log138pass。没有造完整Swift parser；regex识别常见合法前缀和同层对照。bc361a5+6ef1574监督复审后推送。

### G6：发送计划、黄金与正式返工2

改之前153cdb3真实假设备记录全部输出：Provider1参数反馈CC81=20/21/22/10；1.4显示0/64/127；真实GUI ViewModel显式连接→参数42→重连再确认10/42/42。capture-source.json证明Sources与e615相同。fixture为Tests/Fixtures/FeedbackOutput/g6-{provider,gui}.json，原raw在build/g/g6/{provider,gui}-before.json。新增两个方法为FeedbackPathGoldenTests.testRecordedProviderAndHardwareDisplaySequences、GUIFeedbackPathGoldenTests.testRecordedGUIConfirmedConnectAndReconnectSequence。

最终真实FeedbackBatchPlan承载effects/origin/timing，FeedbackPlanner持有实际当前batch生成不可变message FeedbackPlan，再由唯一dispatch校验并进入原queue或原transmitNow。无session Bool旁路、无新增send出口；显示仍同步，不扣旧排队token；noteFeedbackSent仍仅在send成功之后，以原可信时钟记账。未知/代次/重连/只观察/写入+显示双条件/生命周期零发送的原安全断言均未改。

正式返工2发现3份普通黄金不能证明同步重入。用假设备send callback、日志observer、publish callback实际录旧e615、首稿813639f、修后c572及最终行为；每处再录nested explicit display后普通反馈，共6case。旧flag内层defer无条件清false的quirk也必须保留；Planner退出（含throw）清当前batch，不恢复外层sync。每个child origin读取当时writeOrigin，publish后已恢复software，不能继承父external。nested-comparison.json显示813的3ordinary不同、c572的3nested不同、最终6case sent/journal/origins全等e615。保留nested-{e615,813,c572,fixed}.json/.log和reentrant-*全部失败/修后证据；生产CoreMIDI/SSE通常异步，这些是注入边界保守兼容，不宣称已发生真实设备回归。

新增FeedbackReentrancyGoldenTests.testSynchronousReentrancyPreservesPendingAndCompleteOldOutputOrder，以及FeedbackPlanTests.testPlanTimingSelectsExistingDispatchWithoutSessionMutation、testPlannerRestoresTimingAfterThrowAndRetainsEachChildOrigin共3methods。g6-reentrant.json固定6case。监督允许只squash本人未推813639f/c57221f/c7c12b6为966d487，黄金153c保留；history-before/after-squash.json记录原SHA，最终tree均bc363a6ea2d0e2269d03c1f6d465214e4f6ec6f0，无已推历史改写/force。监督独立cmp后通过并推；正式返工2关闭。

G2后再次实际录三raw，build/g/g2/golden-proof.json对e615原raw逐字节相同：provider SHA b444b5141a82fcf045ee0f3b2bbb5834ff70fdf1c4ca8557863034743ffccb6c；GUI 3f865a5d2fb7d27145c4967a59ce963cb23ca6bb98d27c2cb4c2b4064895c3b7；6重入d30cf83a2b138fcdcb028da3e03c11dccb6eed84f77ec05bc9175383eac4e6ff。原fixture哈希未改。初次proof误比格式化fixture文件与raw（前两末尾换行、重入pretty格式不同），保留golden-proof-initial-format-mismatch.json；改比原raw后bytes全等，不是改黄金。

### G7：有证据测量，不做猜测优化

`python3 configs/profile_provider_tick.py --output build/g/g7/controlled-before`与`--output build/g/g7/controlled-repeat`同Debug/-Onone生产objects、注入20ms tick、robot+chassis，分别测未初始化与实际joint/pose已初始化；每组5×500次，无GUI/真实睡眠/IO。report.json保每样本、源码SHA、revision966d487，ProviderApplication源SHA bac9b250e4da24e66b83f2bf0e10dda071fd7e338099e304f8bf55517725691c相同。

| 毫秒/调用，中位数 | 第一次 | 重复，无产品优化 |
| --- | ---: | ---: |
| 未初始化tick | 0.0927138333208859 | 0.08471866662148386 |
| 未初始化state | 0.07406000001356006 | 0.07125041668768972 |
| 未初始化两snapshot | 0.002144833328202367 | 0.0022684999275952578 |
| 未初始化snapshot+encode | 0.07139716669917107 | 0.07049658324103802 |
| 初始化tick | 0.3623780000489205 | 0.3415779999922961 |
| 初始化state | 0.1987121666315943 | 0.1896781666437164 |
| 初始化两snapshot | 0.08795208332594484 | 0.08608075010124594 |
| 初始化snapshot+encode | 0.19682983332313597 | 0.1840575833339244 |

当前相当成本来自构造含实际运动学/pose的snapshot及编码；snapshot+encode包含构造，不能叫独占encoder profile。历史“约3.5ms/tick”**未复现、根因未定**；原test-performance.md P3的EventRetention类3.594s并非每tick，缓存/formatter/JSON fastpath在本轮前已实现。现同2000tick真实XCTest方法EventRetentionTests.testManyIdleTicksPreserveEarlyEventsAndLegacyTimeRevisionTraceAndSSE整例起点0.915s、G6后0.753s，包含setup/assert与并行调度，不冒充per-tick或本轮优化。完整方法/数字在docs/testing/provider-tick-measurement.md。本项完成可复现调查，但未关闭历史3.5ms来源；不减SSE/journal/trace、不改变clock步长。初稿probe链接对象路径/初始化前提问题保留g7/compile*.log，不用失败数据称收益。

### G8：只留native batch路径与五用途映射

删除macos_workflow._run_case_tests旧逐例SwiftPM执行backend与threading，默认/batch均调用唯一xctest_runner.run。case/未知内部selector明确拒绝，不影响公开Provider/合同。旧fake_test_runner只留build/binpath/list discovery，执行都用fake_native_xctest。没有改native调度核心或删其原断言。

| 旧ParallelRunnerTests用途 | 迁移后同用途方法 |
| --- | --- |
| 单次discovery/有界workers/汇总xUnit和日志 | test_runner_uses_one_discovery_and_bounded_native_batches_with_xunit |
| test失败、非零7、漏完成结果、漏module均失败 | test_failure_nonzero_exit_missing_native_results_and_missing_module_fail_the_run |
| required manifest module存在 | 原required manifest方法名保留 |
| 最后started的hang诊断/1s kill/缺失case定位 | test_a_hung_native_batch_is_killed_and_missing_case_is_named |
| invalid workers拒绝 | 原invalid worker方法名保留 |

既有XunitSummaryTests4、native缺失/重复start/finish/子进程清理用例不改。增加原native默认选择测试对旧backend不存在、case/未知拒绝的断言；138 workflow数量不变。docs/testing/batch-runner-convergence.md详列全部用途。SurfacePlugins是150 XCTest+SwiftTesting0；Linux平台及本runner依赖xcrun/mac bundle、原8.483s未见迁移收益，只评估。XTouch才是混合XCTest/SwiftTesting，亦仅评估。b3a50db后7a7064b单独更正原不准确事实文字，无产品变化。

### G1：真正删除兼容外观，保留真实outer与持久化边界

删Core导出product/target、Agent/Robot/Chassis/Output旧wrapper及无人用SimulationKernel；调用直接shared plugin/simulator/model/MotionLimit/JSONlink/codec。留ProviderApplication私有UUID/start与per-operation旧错误优先级；SimulationErrorPresentation在Foundation保原code/message。OutputController直接实际shared plugin，Date观测/本地化reason/明确BCR OSC prefix留IO/ConfigurationAdapter。Agent唯一共享machine，UI为明确AgentSlotPresentation；MockHost先用原Unixanchor转Date再投影。旧六required键Archive codec在PersistenceAdapter，真实MCP read-agents也使用它，没有替换一套只服务tests的源码facade。

旧Wrapper未把incomingUUID规范化，原创建UUID后opaque字符串匹配；测试真实App和e615/new真实进程证明大小写不同token仍invalid_control，换代stale_generation优先级和旧消息相等。token-boundary-comparison.json只存布尔/错误，不存凭据。新测试初稿缓存init前generation导致line17 acquire stale、后误猜invalid_control message，host-boundaries.log/corrected.log均保留；只修新测试前提读取初始化后generation和真实旧错误，未改生产门禁或旧断言，最终host-boundaries-final.log2pass。旧e615后端源与7a相同，实际调用比较见compare-token-boundary.py/final.log。

旧测试→shared核心/真实outer/archive映射详见docs/testing/direct-shared-runtime-migration.md与build/g/g1/test-method-migration.json；没有删除旧方法。AgentStateMachine3例直接shared状态机；49态对独立冻结truth table；旧slot name/date/status/keys走实际projection+Archive；MotionSafety/SharedOutput用tiny fixture只start/setEnabled/evaluate真实shared，不拷算法、不catch造disabled command；Simulation原运动/pose/time断言保留，真实Provider边界测试覆盖原wrapper UUID/错误/lifecycle职责；OSC显式旧prefix，link显式Double时间。绝大多数diff只替换imports，测试target历史名保留。新增6：LegacyArchiveDecodingTests2、LegacyOutputArchiveTests2、HostSimulationBoundaryTests2（完整方法名见源码/迁移json）。

私有调查包build/g/g1/private-package为Debug/dirty=true，**非交付件**；没有加INDEX/触碰F包。实际CLI目录14组合核对成功（final-catalogue.log/catalogue/report.json）；19项真实进程surface集成功（transport.log/transport/report.json）；模拟describe原raw SHA f1045e601baa94787c759acc0c08e6c9b3fa293d1c0fa5de1af8e6a71e4e2681不变。新鲜module与SSE辅助失败说明见上，不因canonical成功删辅助失败。开发编译初稿first至tenth/direct-shared logs保留，旧类型未迁/目标依赖/权限环境恢复前后均未隐藏。

### G2：实际独立所有权，不是extension搬家

ConsoleViewModel仅持Work引用/weak同步Combine桥、computed observations和intent delegates，无第二份engine/parameter/plugin/transaction phase。现有Session/provider/runtime已是真实运行时owner，不新增空runtime bag。ConsoleDeviceWork持MIDI/route/nonce/startup/display/preset/restore任务与真实controller/MCP组合；PresentationState持17字段和真实frame/notice/press/activity/display任务，不能send。blink会发设备留Work。两extension只换receiver，事务算法仍同owner；1933→格式后1960行Work是第一步职责收敛，不宣称已完全细分每个device service。

所有旧Tests文件body/断言在G2逐字节未改；716全量除新增7外等于709。独立ConsoleOwnerTests不构造VM：事务3方法实际验证旧route nonce拒绝+零输出、无await同步write、heldsnapshot编辑保护、cancel-drain/新旧Task identity/旧task不清新连接；UI4方法实际验证16ms单帧sameTask、latestselect/group、6s notice且error/action粘住、80ms press/120ms activity原边界、display tokens逆序结束。完整7方法和测试范围在docs/testing/console-ownership.md，owner-tests.log7/0/0首跑通过。backgroundTasks暴露真实owned handles供wait helper和测试，不造wrapperTasks。Session回调先同步validate再16msframe，取消仍等旧BCLdrain、老operationID不清新任务，MCP相同runtime和旧错误优先级。无新增deinit取消/发送时机/通知异步边界。

开发中缺InputOrigin import/显式view proxy、尝试手工objectWillChange的actor/sendable编译失败均保留g2/first-build、second-build、first-full、first-full-corrected.log；最终使用@Published实际owner引用以保持原Combine默认publisher，third-build/core-integration-full与最终716通过。没有通过改测试适配这些编译错误。

### 返工、未验与后续

正式返工共2次：G3漏合法Swift import语法（已修/推/CI成功），G6同步重入与nested原quirk（完整6case修正/squash/推/CI成功）。G1/G2开发期监督前置提醒为范围自查，不能宣称额外第三次正式返工。没有因必须改公开行为而偷偷完成的项。G7历史3.5ms根因与aux stock串行SSE失败保留未归因；G9没有实现，等监督裁定。G2精确CI待后续补记；所有实机/联合验收/发布未做。


### G-B 补充：逐方法索引（不改变以上结论）

G1新增6方法完整名：

```text
LegacyArchiveDecodingTests.testOldAgentArchiveKeepsEveryRequiredFieldAndDateRepresentation
LegacyArchiveDecodingTests.testOldRequiredUnknownFieldAndStrictSlotIDPoliciesRemain
LegacyOutputArchiveTests.testOldOutputSettingsWithoutTransportDecodeIntoActualSharedLimits
LegacyOutputArchiveTests.testOldLimitRequiredKeysAndUnknownFieldPolicyRemainUnchanged
HostSimulationBoundaryTests.testHostUUIDTokensRemainOpaqueAndGenerationFailurePrecedesTokenFailure
HostSimulationBoundaryTests.testPermissionAndStoppedChecksKeepOriginalOrderBeforeGenerationAndValueErrors
```

G1改名映射（其余旧方法名字保持，真实调用层的调整和断言目的见上述迁移文档）：

| 文件 | 原方法 | 现方法 |
| --- | --- | --- |
| `Tests/BCRAgentCoreTests/AgentCompatibilityFacadeTests.swift` | `testLegacyStateIsTheSharedEnumAndEveryTransitionUsesSharedPolicy` | `testSharedStateAndEveryTransitionMatchFrozenHostPolicy` |
| `Tests/BCRAgentCoreTests/AgentCompatibilityFacadeTests.swift` | `testLegacyDateNameTextAndCodableProjectionRemainIntact` | `testLegacyDateNameTextAndCodableProjectionRemainIntact` |
| `Tests/BCRProviderDomainTests/SharedSimulationCompatibilityTests.swift` | `testLegacyWrapperUsesSharedStateAndOpaqueHostTokensWithInstanceIsolation` | `testHostUsesSharedStateAndOpaqueHostTokensWithInstanceIsolation` |
| `Tests/BCRProviderDomainTests/SharedSimulationCompatibilityTests.swift` | `testLegacyErrorCodeAndExactMessagesArePreservedAtTheFacade` | `testLegacyErrorCodeAndExactMessagesArePreservedAtApplicationBoundary` |
| `Tests/BCRProviderDomainTests/SharedSimulationCompatibilityTests.swift` | `testCustomLegacyModelFieldsAreForwardedToSharedTypedModel` | `testCustomLegacyModelFieldsDecodeDirectlyToSharedTypedModel` |
| `Tests/BCRProviderDomainTests/SharedSimulationCompatibilityTests.swift` | `testSharedLifecycleStopBlocksLegacyWritesAndLegacyAdvanceFinishesBraking` | `testSharedLifecycleStopBlocksHostWritesAndAdvanceFinishesBraking` |

G3新增7方法完整名（文件Tests/BuildWorkflowTests/test_domain_boundaries.py）：

```text
test_runtime_to_transport_manifest_dependency_is_rejected
test_nested_bridge_source_cannot_bypass_manifest_check
test_new_production_module_requires_explicit_role
test_outer_composition_and_transport_may_consume_bridges
test_indented_attributed_and_access_qualified_reverse_imports_are_rejected
test_qualified_same_layer_imports_remain_legal
test_every_runtime_role_refuses_platform_infrastructure
```

G8保持名字的两用途为`test_required_module_missing_from_the_manifest_is_fatal`、`test_invalid_worker_override_is_rejected`。native默认方法`NativeInventoryTests.test_default_backend_uses_native_batches_and_preserves_module_summary`名字不变但加强为旧函数不存在；`test_legacy_backend_remains_explicit_and_invalid_modes_fail`→`test_removed_case_backend_and_invalid_modes_fail`明确检查case与unknown均拒绝。其余三对名字见上表及docs/testing/batch-runner-convergence.md。


### G-B 最终CI与仓库状态补记（2026-11-16）

监督与独立审查均接受G2完整5132ba3后，由监督推送main；开发未自行push。只读`gh run view 43793529980 --json databaseId,headSha,status,conclusion,createdAt,updatedAt,jobs`核对结果：headSha=`5132ba3a66872363e6274cf36061d8222840f13d`，completed/success，2026-11-16T02:39:50Z→02:43:42Z，总232s；checks job02:39:53Z→02:43:42Z，229s，仍<300s。原JSON为BCR2000Dev/build/g/g2/ci.json。这里补齐上节原未知项，不把先前等待状态当最终结果。

最终fetch后origin/main=本地HEAD=`5132ba3a66872363e6274cf36061d8222840f13d`，ahead0/behind0，`git status --porcelain`空、工作树干净；机器证据build/g/final-status.json。本轮列出的9个本地任务提交全部由监督审过后推main；G1/G2/G3/G6/G8完成并推送，G7完成调查和测量但历史3.5ms来源未复现/未优化，G9未实施、未升共享锁。没有tag/Release/实机/交付重建；3.2不能称全部完成。辅助stock串行SSE失败仍保留未归因，所有规范全量与最终精确CI通过。

## H-B 第一组交接（2026-11-16）

范围：仅本工作区BCR仓；未连接设备、未执行实机测试、未改学习映射/设备预设/档案资格/硬件验收文档。开工 `HEAD=origin/main=5132ba3a66872363e6274cf36061d8222840f13d`，干净；开工及各提交前fetch，无远端前进。共享锁仍8388873。本节全部日志路径相对BCR仓，凭据仅匿名pipe/内存。

### 起点与最终全量

- 起点 `python3 configs/macos_workflow.py test`：716项、0失败、1个原有实机opt-in跳过（715执行通过）。`build/h/baseline/full.log`，原生记录 `build/test-runs/run-orpe8oaw/`，9.3s运行；716库存未变。
- 最终同命令：716项、0失败、同1跳过（715执行通过）。`build/h/h0b/final-full-after-support.log`，原生记录 `build/test-runs/run-9y_bitl9/`，7.6s运行。
- Python `python3 -m unittest discover -s Tests/BuildWorkflowTests -v`：首次H0a检查143/0/0，`build/h/h0a/python-full.log`；返工后145项中144通过、1 ERROR（下述独立测试前提问题），`build/h/h0a/rework1-full-python.log`；修测试前提后最终145/0/0，`build/h/test-runner/final-python-full.log`（9.514s）。不是重试直到绿。
- `PYTHONPATH=Clients/Python python3 -m unittest discover -s Clients/Python/tests`：6/0/0，`build/h/h0b/client.log`；格式、20模块边界、仓库命令校验、diff检查均exit0，`build/h/h0b/{final-format,boundaries,commands}.log`。没有删除、跳过、预期失败或放宽断言。

### H-0a：取消CC更正与源头核对

提交 `7a62562` + 监督返工1 `1b19565`（完整任务一组，均未推）。原错误由607f867首次新增 `docs/F_PIPE_HANDOFF.md`时手写CC11造成；`package_provider.py`只复制该文档，不存在从map生成错误地址的步骤。改成CC12，以F交付原件为准；F冻结件未修改。

扫描全部docs Markdown及E/F准备计划生成器：历史archive/硬件验收记录不改；`CONTROL_MAP.md`里的CC99/98/6/38/100/101/121为NRPN协议常量、CC1–108为Mock预设，不是这份实体学习map声明。当前实体地址文档为F_PIPE四条（8/9/10/12）与F_CANDIDATE准备清单四条（67/8/9/68，用户通道1）；所有8条都与原件map精确kind/channel/number一致。清单重复文字及两个计划生成器改用稳定control ID/所选map引用，避免再次手抄地址；并未改变候选资格事实。

`configs/check_handoff_addresses.py --hardware-map <F原件hardware-map.json>`核对每文档完整唯一ID集合、每行唯一地址、精确channel/kind/number并拒表外手写地址。修前真实失败 `build/h/h0a/before.log` 精确报pushEncoder.1.4；修后8条通过 `after.log`、`rework1-addresses.log`。F map SHA与manifest中files_sha256完全相同 `f-map-integrity.log`。

监督返工1指出初版把任意合法自定义map强制匹配F手写参考表会破坏旧输入范围，已消除：打包按**所选map生成两表的地址列**，未包含的control明确unavailable，不要求map满足F参考地址。真实自定义cancel=CC11（独立build副本，不动学习原件）在5132ba3原打包函数与当前函数各完整打包成功82文件，`build/h/h0a/custom-map-before.log` / `custom-map-after.log`、`custom-package-before/` / `custom-package-after/`。这两份为dirty诊断证据，不是交付件、不入INDEX。

新增 `HandoffAddressTests` 七例，无移动/改名：`testAllEightDocumentAddressesMatchExactMap`、`testOriginalCancelTypoFails`、`testCandidateWrongChannelFails`、`testUnboundHandwrittenAddressFails`、`testMissingDocumentedAddressFails`、`testDuplicateRowCannotHideMissingControl`、`testCustomMapAndAbsentRolesRenderWithoutReferenceRestrictions`。最后7/0/0，`build/h/h0a/rework1-tests.log`。

### H-8辅助测试前提（不代表SSE已归因）

独立提交 `bdfc731`，仅改原 `ParallelRunnerTests.test_a_hung_native_batch_is_killed_and_missing_case_is_named`。原1秒总预算被前置fake Swift发现/二进制路径等三个Python子进程耗尽，落到 `show-bin-path` 时剩0.001秒，抛TimeoutExpired而未进入被测native hang。完整原始栈见上述145项首次ERROR日志。

只在这一例把 `_checked` 的三份准备结果换成显式fixture；其他runner用例继续真实fake CLI。产品runner与时钟未改，原真实process.wait一秒不变，原异常、missing case、1s、testHangs日志四断言保留，另断言真实native进程确实启动一次且returncode为`-SIGKILL`。无全局时间冻结；测试支持范围9/0/0 `build/h/test-runner/after.log`，完整145/0/0如上。该修复与H-8 SSE背压超时是不同问题，后者仍未开始。

### H-0b：按角色列出目录

HTTP已认证次级role允许集合传入router作为目录过滤；原`tools/call`执行门禁不动，owner不传过滤参数。operator恰为discover/snapshot/events/input/renew五项，display恰为discover/snapshot/events/feedback四项；描述、Schema与owner对应子集相同。owner目录不变，无工具/Schema/错误语义变化。`docs/SURFACE_CLIENTS.md`已更新。

真实进程修前 `python3 configs/verify_surface_clients_transport.py --binary build/swiftpm/debug/BCRProviderService --output build/h/h0b/before`，`before.log`首次operator tools/list被HTTP403拒绝；修后相同脚本新output `after`，15/0/0、两MCP版本各2个新目录用例（operator/display）及原角色越权、writer、aggregate额度用例全过。原脚本用例未删改，新增四项分别为`{operator,display}_role_filtered_catalogue_{2026-07-28,2025-11-25}`。

假实体真实进程 `python3 configs/verify_hardware_surface_transport.py --binary build/swiftpm/debug/BCRProviderService --output build/h/h0b/hardware-after --scoped-clients`：12/0/0，4种observe/write×permission保留原4项、各增加operator/display目录8项；同样精确5/4目录、owner子集Schema保持、硬件input/renew原拒绝语义保持。Debug-only fake，实际设备发送0。两脚本新目录检查已进入CI（新增约一秒，不含实机）。

Provider冻结核对：当前Debug `configs/verify_provider_catalogue_transport.py --binary ... --output build/h/h0b/frozen-after`，14/0/0；模拟发现hash仍 `cdc82e8afd9dbbc4a795f2f191c3c59fa7bdd8db3f8304ba64ee58879b5c8838`。同脚本对F Release件前12启动组合均PASS，最后fake硬件因Release不含Debug double明确拒绝，保留`frozen-before.log`/stderr，不算产品失败或完整14通过。随后用 `build/h/h0b/compare_frozen_catalogues.py` 只测适用的default/robot真实进程，F/H完整tools描述逐字节结构相同；冻结总25描述哈希均保持（default21、robot25冻结项+13显式新增=38），证据`frozen-comparison.json/.log`。没有把Release当作支持fake设备的Debug件。

本节交接时未推送、未发布、无CI新运行；等待监督审diff后推main并补精确SHA CI。H-1及以后尚未实现，H-4私有pipe扩展已由监督裁定，未借此改合同。

H-B 起点Python证据补充：监督发现上节未给开工前Python独立数量，现从精确`5132ba3` Git对象用`git archive`导出到`build/h/baseline-python-source/`（无clone/worktree，不改当前树、不删除证据），在该快照执行原全量`python3 -m unittest discover -s Tests/BuildWorkflowTests -v`：138总=138通过/0失败/0跳过，9.168s，原件`build/h/baseline-python-full.log`。因此H0a新增7例后最终145，并非把新增后143当起点。

### H-B 第一组远端CI与H-1交接（2026-11-16）

监督已推第一组最终`dd640361355cd1db7b2509717e7c5634c8fcb54c`；精确CI `43797151086` success，03:16:09→03:19:21Z，共192秒（来自监督保存的`build/h-main/ci-b-h0.json`，相对工作区根）。无tag/Release、无实机。

H-1完整本地提交 `317b6e8`，本仓工作树干净、未自行推送。`BCRProfileTool --describe-mock-map`经既有ConfigurationAdapter离线编码真实`HardwareMap.mockPreset()`，不新增依赖方向；打包从实际二进制discovery和所选map生成`display-targets.json`与`DISPLAY_TARGETS.md`，附独立`diagnostics/display_targets.py --directory . --check`。CI已加入包内一致性核对。

调查结论：discover既有稳定ID/feedback_kinds/feedback_range已经足够选目标/值域；不含逐控件ring样式，使用包表补充，无新合同字段/能力/工具，无模拟发现字节变化。表中simulation108可显示目标，F默认hardware56灯环，52按钮明确排除（无feedback_kinds/visualizationOnly），没有提升资格。样式来自Mock配置/学习map期望，实体当前预设未读；硬件显示仍须write+显示许可且未在场验收。`12dot`和`1dot`在raw0仍亮点，所以零是静止位置而不是全灭；BCR indicator blink为静态96，未知模式不猜测。任意合法自定义map按实际档案生成，缺省资格不改。

新增`DisplayTargetTests`4例（无移动/改名）：`testDefaultEligibilityDoesNotPromoteVisualizationOnlyButton`、`testDisplayDeclarationCannotOverrideVisualizationOnlyPolicy`、`testUnknownStyleIsNotGuessedAndChangedMapUpdatesStyle`、`testCheckDetectsChangedProfileMapAndEditedMarkdown`，4通过，`build/h/h1/target-tests.log`。脚本检查map变化/profile变化/手改Markdown会失败，不能用手写表冒充当前映射。

最终`python3 configs/macos_workflow.py test`：716总=715通过/0失败/1原实机跳过，`build/h/h1/final-full-after-boundary.log`，原生`build/test-runs/run-lgja_q63/`（11.0s）；`python3 -m unittest discover -s Tests/BuildWorkflowTests -v`：149总149通过/0失败/0跳过，10.566s，`build/h/h1/final-python-full-after-boundary.log`。客户端6通过、模块边界20通过、格式/命令/diff全exit0，`build/h/h1/{client,boundaries-after,format,commands}.log`。开发中直接在ProfileTool导入SurfaceDomain被原模块checker拒绝（`boundaries.log`），已改为既有ConfigurationAdapter离线描述接口，未放宽检查。

真实诊断打包`python3 configs/package_provider.py --output build/h/h1/package-final --configuration debug --skip-build --hardware-map <F原件hardware-map.json>`成功；在`/tmp`源树外执行包内检查器通过：simulation108/hardware56，`build/h/h1/{package-final,outside-check-final}.log`。该dirty开发包仅验证生成器，最终干净远端交付件仍须本轮第一二组全部完成推送后重建，不登记此证据包到INDEX。

### H-B H-2 显示预算交接（2026-11-16）

起点H-1 `317b6e86e19a34e37198c9621f7ceec69d507dd3`，起点全量沿用同一干净对象的716总=715通过/0失败/1原实机跳过与Python149通过（H-1原件路径见上）；共享锁8388873不变。H-1已由监督推送，精确CI `43797805037` success，145秒（03:22:31→03:24:56Z，工作区根`build/h-main/ci-b-h1.json`以监督原件为准）。

H-2采取方案2：新增显式`--display-write-limit N`，整数1..1000且需`--surface-client-tokens-stdin`；缺省**完全走旧聚合路径**（60/s默认与已有`--write-limit`覆盖保持），只有显式选中的display凭据使用独立writer反馈桶、不消耗owner/operator旧聚合额度，权限与显示双门不变。simulation既有category配置仅display显式分支优先，其他写入者/类别原样。未加合同字段/工具、未改发现字节/fixture、未加batch。逐条调用在240/s假设备负载无机制瓶颈证据。配置300/s是本次推荐，不是新缺省，也不是USB可靠上限。

新桶独立注入可信monotonic秒；拒绝非finite/回退，不以墙钟回跳补额度。监督预审指出初稿沿用Date不妥，已纠正且保旧legacy Date路径原样。受控恢复初稿wall-clock算法（保新接口供测试编译）后新clock单例真实6断言失败，`build/h/h2-budget-wallclock-mutant.log`、`build/h/h2/wallclock-mutant-{source.swift,result.json}`；精确恢复最终源码后5个新例全通过，`h2-budget-final-clock.log`。不是把此受控变体叫F产品旧缺陷。

#### 正式测量方法与原件

命令：`python3 configs/measure_display_budget.py --binary <独立测量BCRProviderService> --output <新目录> --seconds 60 --workers 1`；配置轮另加`--provider-flag=--display-write-limit --provider-flag=300`。每轮6条件+input-only基线，每条件独立真实进程，单display凭据，无实机；每条件固定5Hz生成300个**本地假设备**输入，同时以25ms目标周期读取events，记录实际poll时序。没有从远程注入hardware输入。24target专用假map用了三组顶部逻辑ID，只测服务吞吐，不代表三组同时可见或24顶部物理环。真实设备只有8顶部+24常驻下排共32物理环、56逻辑显示ID，组/可见上下文由消费方核对。

- 默认轮全部正式原件：`build/h/h2/default-serial-60s/`；总日志`build/h/h2-default-serial-60s.log`。
- 配置轮全部正式原件：`build/h/h2/configured300-serial-60s/`；总日志`build/h/h2-configured300-serial-60s.log`。
- 每case保留`requests.jsonl`（每请求start/end/值/返回码/事件序号）、`device-timing.jsonl`（每假设备receive/input单调时戳）、`request-send-matches.jsonl`（每成功请求所有时间窗内候选）、`events.jsonl`、`inputs-read.json`、`polls.json`、`summary.json`、原始TEST-ONLY-map/commands、stderr。完整数字及全部文件SHA进入`docs/status-panel-budget-evidence.json`。
- 两份测量二进制与资源独立保存，不在测量中途替换：`build/h/h2/default-binary/`与`configured-monotonic-binary/`各有binary SHA、base317b6e8、patch SHA与完整patch；配置轮另保driver源/哈希。`configured-binary/`是未用于正式配置轮的早期wall-clock开发快照，不能与最终monotonic二进制混称。
- Debug-only opt-in `BCR_PROVIDER_TEST_HARDWARE_TIMING_JSONL`逐条追加O(1)记录，不累积每帧重写全sent数组；原无该环境变量的fake报表路径保持，Release仍拒测试设备模式。单次直接SDK import生成pycache使受管cache检查拒绝编译，原件移到`build/h/h2/generated-cache-evidence/`，未reset/clean依赖；driver现禁写字节码，ensure恢复。相关首次失败`h2-configured-build.log`保留。

正式每条件60秒，接受/额度拒绝数字如下（直接取实际summary；不是按60/s估算）：

| 条件 | 请求数 | 默认接受 / 额度拒绝 | 显式300接受 / 额度拒绝 | 输入产生/读到（两轮各自） |
| --- | --- | --- | --- | --- |
| 8×5Hz | 2400 | 2400 / 0 | 2400 / 0 | 300 / 300 |
| 8×10Hz | 4800 | 3578 / 1222 | 4800 / 0 | 300 / 300 |
| 16×5Hz | 4800 | 3553 / 1247 | 4800 / 0 | 300 / 300 |
| 16×10Hz | 9600 | 3600 / 6000 | 9600 / 0 | 300 / 300 |
| 24×5Hz | 7200 | 3600 / 3600 | 7200 / 0 | 300 / 300 |
| 24×10Hz | 14400 | 3600 / 10800 | 14400 / 0 | 300 / 300 |

两轮各有独立input-only基线300/300。全部正式case：coalesced/missing send=0、ignored=0、other rejection=0、event gap=0。每display条件另有300条原有本地input触发overlay重发，分记不改产品。部分请求窗含两条相同send，匹配文件保留全部候选，延迟取保守末时戳；这不是选择最有利发送来美化。所有分位（min/p50/p95/p99/max）、RTT、poll、input生成到读取、event到读取及歧义数量完整保存在summary/evidence，MD由`configs/display_budget_report.py`生成并可`--check`，不手抄分位。配置240/s的请求→fake p50/p95/p99/max为0.826/1.370/1.970/36.049ms（3位舍入）；输入event→读者为16.313/32.576/37.912/43.765ms；配置轮input-only基线为12.942/28.045/32.760/36.766ms。存在尾延迟增加，但300输入均读到。

默认hardware聚合额度耗尽本来返回`invalid_argument`，simulation返回`rate_limited`，F语义未改。raw逐码保留；本轮额度归因基于全合法请求、现有HardwareAdapter.consumeWrites路径及相同请求在300额度轮零拒绝的对照，不把任意invalid_argument当额度。

首次7host并行60秒测量在约39秒共同transport_unknown（input-only reader亦停），未签数字；全部原件`build/h/h2/default-60s/`与`h2-default-60s.log`保留。**未归因**，没有声称TIME_WAIT已证实。正式改用预声明workers1逐条件运行，是隔离并行测量器总负载的不同条件，不是失败重试到绿。原失败SDK没保底层errno，无法补造；后续driver加了仅测试支持的exception/reason_type/errno/host_exit诊断，正式串行无transport错误。后续网络原件`network-monitor-{fixed,configured}.jsonl`：333/446次采样、TIME_WAIT均0、所监控自有host FD最大15/14，未见递增泄露。早期monitor comm截断漏匹配的原件`network-monitor.jsonl`另保留，不能冒充有效FD监控。该证据不授7host并发资格，也不推断两个display的总物理吞吐。

#### 日志与物理上限

显示反馈（含ignored）按已发布语义进入同一1024 FIFO，会挤掉落后读者的旧input；global sequence增加、input_sequence不增加。没有私改journal/分页语义、没有隐藏feedback。正式60s多次绕回后每输入仍读取；建议持续100ms或更快轮询、保游标、event_gap即失效关闭重新准备，不承诺离线历史。在240feedback/s+5input/s下只有约4秒窗口。软件长时运行不无限增内存，但消费者必须持续读。

USB MIDI/设备固件可靠无丢无乱上限：**需要实机**，fake不能量出；`docs/H_STATUS_PANEL_ATTENDED.md`准备了在场分级速率、独立捕获/观察与权限检查步骤，H不执行，也不把transport accepted当灯亮确认。默认observe、显示双门、发送成功才commit、生命周期零发送、同目标最新值路径与旧全部安全断言未动。

#### 新用例、最终全量与包外检查

新增`DisplayWriteBudgetTests`5例，无移动/改名/删除：`testDisplayWritersAndOwnerHaveIndependentBudgetsOnlyWhenExplicitlySelected`、`testAbsentFlagRetainsSharedAggregateAcrossWriters`、`testOneSecondWindowBoundaryAndExplicitLifecycleClear`、`testNestedAndThrowingAuthenticationRestoresWriterAndBudgetContext`、`testWallClockJumpsDoNotAffectDisplayAndMonotonicRollbackFailsClosed`。5通过；初次单元编译漏try的开发错误也保留在`h2-budget-unit.log`，不是产品失败。

- 最终`python3 configs/macos_workflow.py test`：721总=720通过/0失败/1原实机跳过；`build/h/h2-final-full.log`、原生`build/test-runs/run-cw9xruzc/`（6.9秒）。
- 最终`python3 -m unittest discover -s Tests/BuildWorkflowTests -v`：149总149通过/0失败/0跳过，9.020秒，`build/h/h2-final-python-full.log`。新增真实进程checker在包构建后CI运行，不伪增Python unittest数量。
- `configs/verify_display_budget.py`真实进程9通过（参数边界/重复/角色前提/两个发现边界逐字节不变/两来源额度隔离与scope），最终显式重链接provider后`h2-quota-final-linked.log`。
- 默认角色真实进程15通过（保原共享aggregate断言），`h2-legacy-roles-final.log`；fake hardware12通过，`h2-hardware-final.log`；冻结目录/模拟发现14通过，`h2-frozen-final.log`。新增显式额度checker已进CI；60秒手动负载不进CI，不让完整CI超5分钟。
- 客户端6通过、20模块边界与命令/格式/diff检查exit0，`h2-{client,boundaries,commands,format}-final.log`（格式文件实际名`h2-format-final.log`）。初次格式/Ruff问题修复后最终通过；没有放宽检查。
- 本地dirty诊断包`build/h/h2/package-final/`生成后在`/tmp`用包内`display_targets.py`和`display_budget_report.py --check`均通过，`h2-package-final.log`/`h2-outside-check.log`；不是冻结交付件、不入INDEX。最终H交付仍等H-4/H-3完成后远端干净重建。

H-2待监督审查提交与推送；H-4/H-3/H-8/H-5/H-10此时未开始产品实现。没有连实机、没有tag/Release、没有改变实体资格。正式额度裁定与后续远端CI由监督追加。

H-2提交与rebase补充：完整初始提交`2444cd7`后，提交前fetch已发现另一硬件窗口远端`f59d764b9fe70cf33fd40e02f2df180c38dd2087`（warning cleanup，仅ConsoleDeviceWork注解/文档移动及SurfaceSession现有transmitNow返回值显式丢弃；无新增发送/硬件语义变化）。开发B与监督均读完整diff后只rebase本地未推H2，得到`090031fd87a4075503c78e0e95721173946eac29`，无冲突、树干净；未改写已推历史。

rebase后完整重测：`python3 configs/macos_workflow.py test`，721总=720通过/0失败/1原跳过，`build/h/h2-rebased-final-full.log`，原生`build/test-runs/run-4br6i3fq/`（11.6s）；`python3 -m unittest discover -s Tests/BuildWorkflowTests -v`，149总149通过/0失败/0跳过，`build/h/h2-rebased-final-python-full.log`。格式/20边界/diff重核通过`h2-rebased-{format,boundaries}.log`。原测量仍明确对应保存的317b6e8+精确patch独立二进制，没有把warning后继冒充已测binary。

监督正式批准H-2方案2，并独立逐行复算两轮14case/86400请求的码、MIDI、send索引、journal连续性、接受响应对应事件、输入全序与4个歧义窗保守上界，一致，工作区根原件`build/h-main/b-h2-raw-audit.json`。H-2等待监督推送后CI；未自行推送。

### H-B H-4 多显示客户端交接（2026-11-16）

H-2已由监督推送：精确`090031fd87a4075503c78e0e95721173946eac29`，CI `43800676463` success，188秒（03:52:09→03:55:17Z），工作区根`build/h-main/ci-b-h2.json`。H-4起点同SHA，树干净开工，共享锁仍8388873；起点全量721总=720通过/0失败/1原实机跳过、Python149通过见H-2 rebase原件。

按监督批准的私有启动记录加法实现：原owner/operator/display三字段记录有效形状和512字节含空白上限保持；可显式增加`displays`非空数组1..7个额外64位lowerhex凭据（连原display最多8），扩展总上限2048字节。所有token跨owner/operator/display/extra全局去重，重复/转义重复/未知key、坏数组、尺寸超限均拒绝，不回显。未加远程合同字段/工具/能力，不改模拟发现字节。

所有display由宿主签发唯一32位opaque writer，避开loaded legacy principals与operator及其他display；同一进程身份稳定、重启换代。验证在HTTP边界遍历常量时间比较，不使用请求提供的writer字段。原display与extra权限相同，tools/list各4项；执行权限与owner目录不变。

显式扩展记录中每个display各自60/s bucket（H-2 `--display-write-limit`可改共同上限1..1000，计数独立），不吃owner/operator旧aggregate。原三字段且无新flag仍完全共享原聚合额度，原断言保留。两个应用共用同一display token仍是同一个writer/额度，无法区分进程；要区分必须分别授予凭据。两个writer写同一target：最后**被接受**的feedback覆盖，事件记录各自writer_id；平台不替消费方做业务仲裁。相同值ignored事件仍按既有语义记账。

消费方还必须核对当前可见group/context：56逻辑ring是32个顶排四组ID+24常驻下排，对应32物理环，顶部不同组不同时可见。逻辑ID无交集也不能替代可见组检查，平台不远程切组。并存建议及完整无凭据值的内存pipe例见`docs/SURFACE_CLIENTS.md`；H-2原三角色缺省描述已加限定，避免误称显式扩展也共享aggregate。

新增Swift `MultipleDisplayCredentialTests`4例，无移动/改名/删除：`testOriginalThreeRolesRetainExact512ByteBoundary`、`testEightDisplaysAccept2048BytesAndIssueDistinctOpaqueWriters`、`testMalformedExtraDisplaysAndEscapedDuplicateKeysFailClosed`、`testAllDisplayWritersExcludeLoadedPrincipalNamespaceWithoutChangingTokens`。4通过，`build/h/h4-credential-unit.log`。

真实进程新checker `python3 configs/verify_multiple_display_clients.py --binary build/swiftpm/debug/BCRProviderService --output build/h/h4/final-process`：23通过/0失败/0跳过，`build/h/h4-final-process.log`与`final-process/report.json`，已进CI。两来源均证明角色目录/权限、writer独立、owner/operator旧额度、同token共桶、后写覆盖；另两独立SDK客户端线程RPC区间重叠各16次，32事件身份与最后值正确，fake硬件每个MIDI word按journal顺序逐条相同。这里是**真实宿主进程+两个独立SDK客户端线程**，没有冒称两个客户端OS进程。最大8display/2048与legacy512正边界均通过；15个坏形状/边界真实启动反例均拒绝且不回显。

新checker对H-2独立保存的旧二进制（无扩展支持）运行，首次启动明确拒绝新record，`build/h/h4-before.log`与`before/simulation/stderr.log`；修后上述23项全部过。开发中一次用SDK reset方法在hardware被SDK提前报unsupported_tool、未触及wire scope（`h4-process.log`）已改为raw tools/call测试HTTP403，保留失败，不称产品问题或删断言。

最终全量：`python3 configs/macos_workflow.py test`，725总=724通过/0失败/1原实机跳过，`build/h/h4-final-full.log`，原生`build/test-runs/run-fp7zlh6m/`（8.3s）；`python3 -m unittest discover -s Tests/BuildWorkflowTests -v`，149总149通过/0失败/0跳过，`build/h/h4-final-python-full.log`。旧角色checker15通过，`h4-legacy-roles.log`；H-2额度checker9通过，`h4-quota-regression.log`；fake hardware旧目录/门禁12通过，`h4-hardware-regression.log`；冻结owner/发现14通过，`h4-frozen.log`。客户端6通过、20模块边界、格式/命令/diff/Ruff均exit0，`h4-{client,boundaries,format,commands}.log`。

未连实机、未改资格/映射/预设、未tag/Release；H-4本地完整后待监督审diff推送。H-3将按已批准远端共享b4a9e3d升锁后接入，不提前引用共享H-10未提交草案。

H-4术语澄清：上节凭据“64位”指64个小写十六进制字符（256 bit），writer“32位”指32个十六进制字符（128 bit），不是64/32 bit凭据。

### H-B H-3 状态面板演示与GUI渲染交接（2026-11-16）

H-4已由监督推送：精确`9a4bba6c96037980d1d22245bd9a229cc00433d5`，CI `43801822872` success，149秒（04:04:17→04:06:46Z，工作区根监督CI JSON）。H-3起点同SHA、干净树；起点全量725总=724通过/0失败/1原实机跳过，Python149通过见H-4原件。

已按监督批准，在共享`b4a9e3d560c1b3cc9f8e16f20560aa04a1a8e03a`远端精确CI `43798265043` success后升宿主锁；CI71秒（03:27:06→03:28:17Z，根`build/h-main/ci-a-h3.json`）。`SURFACE_PLUGINS_SOURCE=../SurfacePlugins python3 configs/surface_plugins_dependency.py update`只获取该已提交对象，编译仍来自清洁受管`build/seed/SurfacePlugins`；未读取/编入共享H-10未提交草案。

SDK zip增加独立`surface_panel_demo`两.py+三.json资源（BCR/Compact两mapping与参考actual trace），包内新增共享`status-panel-demo.md`；原runtime SDK/四fixture/控制合同/Provider1.0语义不改。`build/h/h3-sdk-contents.json`记录SDK SHA `c277eb0a78c2dc165aac7ab0384c00853376bf119df5906f65d8e724c6a9423e`与5个demo成员，测试支持仍单独TEST-ONLY zip，不混入runtime。

工具用显示凭据连接**已运行**headless宿主，合成数据来自共享参考RobotSimulator/ChassisSimulator actual recording，不是targets、Pipe或实体观测。BCR六关节→组1前六环，速度/转向→组1另两环，phase→常驻encoder.1.1，fresh→button.1.1 indicator；不远程换组/预设。仅discover/snapshot/feedback；正常结束、SIGINT/失鲜先fresh off，再归写过/尝试写过的target rest。默认hardware没有可灭按钮反馈，整份mapping预检后零写拒绝；已有显式候选可作fake软件演练，不晋默认、不授在场资格。细节及私有FD用法在README、PROVIDER_QUICKSTART与共享demo文档。

#### CLI真实进程与包外证据

新增包内`diagnostics/verify_status_panel_demo.py`，只会启动simulation或带Debug-only环境/ready标记的TestOnlyHardwareDevice，Release可用`--simulation-only`，绝不fallback到CoreMIDI。SDK模块和全部JSON资源均从包内zip导入，子进程cwd=`/tmp`，只有display token经独立匿名FD；owner只读用于核对，不给demo。代理仅记录RPC方法/工具名，不写headers/凭据；断言只有handshake和discover/snapshot/feedback，所有input_sequence=0、inputs前后一致、journal全feedback/origin remote，清除最先fresh off。fake每个MIDI word由所选map解析计算、逐条等于journal，启动/停止均无额外发送。

- 原F map生成的dirty诊断包 `build/h/h3/package/`，最终checker `build/h/h3/rehearsal-final-typed/`（总日志`h3-rehearsal-final-typed.log`）：7通过，simulation/candidate hardware各normal/source_stale/SIGINT，外加默认hardware unsupported_feedback零写拒绝。所有正路径cleanup_failed=0；stale的工具exit1是**预期失鲜结果**，不是测试失败。hardware默认拒绝accepted=0、fake.sent=[]。
- 模拟CI实际“包不带hardware map”的新路径：`build/h/h3/package-final/`，**包内**checker命令 `python3 build/h/h3/package-final/diagnostics/verify_status_panel_demo.py --artifact build/h/h3/package-final --output build/h/h3/final-rehearsal`，7通过/0失败/0跳过，`h3-final-rehearsal.log`与`final-rehearsal/report.json`。明确`profile_fixture=generated-test-only`：由包内离线ProfileTool读取Mock map，在全新输出目录标记visualization-only按钮并生成TEST-ONLY候选；不改artifact/map原件/设备资格。该7例已进Debug CI。
- 同包内`--simulation-only`另3通过，`build/h/h3-simulation-only-rehearsal.log`；这是release可执行的限定范围，不把未运行的fake分支计skip或通过。最终远端release交付仍需重建再源树外跑此3例。
- 每case原件保留`rpc-tools.json`、`events.json`、`snapshot.json`、`demo.stdout.json`/`result.json`、host/demo stderr；hardware另有原始`device.json`和`midi-proof.json`，可读而不必再跑测试。

开发中的probe前提错误全部留日志：最初snapshot indicator应读`indicator`而非`value`（`h3-rehearsal.log`），增加profile参数后的调用签名/变量遮蔽（`h3-rehearsal-midi-proof*.log`/`h3-rehearsal-final*.log`早期失败），ready打印早于fake report创建，现等待明确report存在再断言空（不重放动作、不放宽零发送）；这些是新增测试工具开发错误，产品未为此修改，最后两条完整包内路径如上通过。

#### 实际GUI VM/ControlPresentation渲染证明

新增`StatusPanelPresentationTests`2例，无移动/改名/删除：`testSimulationFeedbackReachesActualVirtualPanelPresentationWithoutInput`、`testFakeHardwareFeedbackReachesActualVirtualPanelPresentationWithoutInput`。在真实ConsoleViewModel的**同一个SurfaceSession**上测试安装已有adapter（仅测试装配）；反馈经真正gateway→session→mock/engine→VM.presentation，断言6关节顶环、固定phase环、fresh按钮亮灭与rest像素输入值，参数/Agent slots/input_sequence不变。不是仅查journal。

重要范围：默认GUI的ProviderMCPModule.install没有enableSurfaceControl，因此**默认GUI不能直接作为此CLI的控制合同endpoint**；本轮不顺手加GUI工具。它的现有同Session渲染路径正确，CLI演示入口为独立headless宿主，二者分别证明，不能混称“CLI直连GUI已演示”。

最初新测试直接调用内部model.selectSource而误断言硬件此前零输出，触发既有8条同步（`h3-panel-tests-import-fixed.log`），这是测试绕过真实UI确认入口的前提错误，**不是新发现的默认GUI自动发送漏洞**。已按监督审查改走真实`requestSource→等待prompt→确认前0输出→connectHardware(mode:.write)`，确认后明确记录原有本机同步baseline8，再断言显示增量20；不改产品或旧G6黄金。headless整个生命周期始终零发送。

真实确认路径两例通过：`build/h/h3-panel-tests-confirmed-gui.log`。带`BCR_PANEL_RENDER_OUTPUT=<owned build/h/h3/gui-render>`的同2例4.469s通过，`h3-panel-render.log`；生成simulation/hardware各before/active/rest共6张PNG。开发B已查看`simulation-active.png`：八顶环、常驻phase与fresh灯按反馈渲染。rest仍有数值零位点亮，只有fresh确实熄灭；不称所有环都灭。初次缺import/错用stop方法等编译记录保`h3-panel-tests*.log`，未修改旧断言。

#### 现场准备与最终全量

`docs/H_STATUS_PANEL_ATTENDED.md`补完整H-3阶段：人在场确认、核候选/哈希/当前preset、**本地选组1**、write+permission、独立display FD、看15秒合成效果、另次确认中断/失鲜、fresh先off、失败停下不重试；默认map拒绝/数字零不是熄灭/未授资格写清。F_CANDIDATE准备清单增加链接；`prepare_f_candidate_attended.py`只追加`F-B-status-panel-demo`，15步骤/7发送准备阶段/实机执行0，`build/h/h3-attended-plan.log`。没有执行现场动作、没有改硬件验收文档或任何资格状态。

最终`python3 configs/macos_workflow.py test`：727总=726通过/0失败/1原实机跳过，`build/h/h3-final-full.log`，原生`build/test-runs/run-kf7gdln3/`（16.9s）；`python3 -m unittest discover -s Tests/BuildWorkflowTests -v`：149总149通过/0失败/0跳过，14.339s，`build/h/h3-final-python-full.log`。冻结owner目录/模拟发现14通过`h3-frozen-final.log`，H-4多display23通过`h3-multi-display-final.log`；客户端6、模块边界20、格式/Ruff/命令/diff通过，`h3-{client,boundaries,format-final2,commands}.log`。无新增skip/重试/预期失败，没有放宽assert或产品安全门。

本节为H-3完整本地交接，待监督审diff后提交/推送CI；dirty诊断包不入INDEX，正式交付按远端干净树重建。H-8/H-5/H-10产品实现尚未开始；H-8已有只读假设，须定向证据与固定重复条件后才归因。

H-3渲染断言口径：自动断言的是实际ControlPresentation的数值/LED集合（即真实View的渲染输入），并非像素级golden比较；6张PNG为实际NSHostingView渲染原件，开发B人工查看active图，不把人工观察冒充自动像素计数。

### H-B 正式release交付与源树外验收（2026-11-16）

监督审查H-3与独审接受后推送精确`09003b176b827cd70f71c9e41f84a38559a3c128`；CI `43804394492` success，179秒（04:29:20→04:32:19Z），根`build/h-main/ci-b-h3.json`。按监督放行，先fetch/status断言HEAD=origin/main=该SHA且树干净，再执行：

`python3 configs/package_provider.py --output-root ../deliveries --configuration release --hardware-map ../deliveries/bcr2000-surface-1.3-e6152d7/hardware-map.json`

没有skip-build；Provider release重建15.98s、ProfileTool重建1.30s，`build/h/h3/delivery-build.log`。新目录为工作区根`deliveries/bcr2000-surface-1.3-09003b1/`，publisher已登记`deliveries/INDEX.json`，generated_at `2026-11-16T04:33:59Z`。manifest文件`deliveries/bcr2000-surface-1.3-09003b1/manifest.json`的SHA-256：

`5a5640827a3d2f77fa5aaa590b2958e17433f0edca6df78c49075b55a51e67b3`

来源commit/origin_main均09003b176b827cd70f71c9e41f84a38559a3c128，source_unpushed=false、source_dirty=false、dirty=false、configuration=release；共享锁`b4a9e3d560c1b3cc9f8e16f20560aa04a1a8e03a`，运行SDK1.4.0、模拟合同1.3、可选hardware1.4。88个manifest文件逐个SHA核对一致，旧F目录全部文件前后SHA相同，四冻结fixture与F逐字节相同；F布局无删除、只增加10个目标/预算/演示文档与诊断文件，`build/h/h3/delivery-integrity.json`。旧runtime SDK全部成员逐字节相同，只加5个demo文件，`delivery-sdk-compatibility.json`。

源树外实跑编排：`build/h/h3/outside_verify.py <new-delivery>`与`outside_robot_catalogue.py <new-delivery>`，每个subprocess cwd为新建`/private/tmp/bcr-h-outside-09003b1/`或`bcr-h-robot-catalogue-09003b1/`；仅使用包内binary、SDK ZIP中的检查器/诊断和包内fixture。所有凭据仅匿名pipe（CLI的`--token-file /dev/fd/N`是该进程继承的匿名FD，不是落盘token文件），未入argv/报告。完整命令保在两个编排文件，主输出`build/h/h3/delivery-outside.log`、`delivery-frozen25.log`。

| 包内源树外检查 | 实际结果 |
| --- | --- |
| surface_conformance CLI v1 | 15通过 / 0失败 / 25明确capability skip |
| v1.1 | 17 / 0 / 48 |
| v1.2 | 27 / 0 / 56 |
| v1.3 | 29 / 0 / 68 |
| 合计（与F完整基线一致） | 88通过 / 0失败 / 197原声明skip |
| 包内Provider目录CLI（surface） | 28工具 / 21冻结在场 / 7已登记增项，哈希一致 |
| 包内Provider目录CLI（独立robot-sim） | 38工具 / 完整25冻结在场 / 13已登记增项，逐项哈希一致 |
| 包内surface_control_diagnostics capture / verify | 两者exit0 |
| 包内display_targets.py / display_budget_report.py --check | 两者通过，simulation108 / 默认hardware56 |
| 包内verify_status_panel_demo.py --simulation-only | 3通过，normal/stale/SIGINT全cleanup_failed0、fresh首off、0输入 |
| hardware --describe-surface、候选verify | 只读离线一致；source hardware、全部accepts_input=false、候选hardware_qualified=false，不启动MIDI |

Release测试钩子反例也只触及显式release guard：设置Debug fake环境调用该release binary，exit2、明确“test-only hardware double exists only in Debug builds”、无ready/无设备报告；在native构造前拒绝，未打开实体。原件`/private/tmp/bcr-h-release-guard-09003b1/`。

完整原件另复制到持久忽略目录`build/h/h3/final-outside-evidence/`（三个tmp目录全副本），其中summary含manifest SHA、每fixture计数、包内目录哈希、诊断和demo报告。源树外过程中**没有真实source hardware HTTP启动**，实体只静态describe/候选离线verify；Debug fake软件证据见前节，不冒充release实体资格。

全部检查结束后artifact所有88文件SHA重算一致、F全部文件未改、B源码树仍干净。无tag/Release、无实机；第一二组正式B交付完成，待监督独立核库存与哈希。H-8可在此冻结交付之后开始，不再修改这个目录或INDEX旧项。

H-B正式交付监督复核：root独立检查主manifest SHA与INDEX一致、88文件全符；surface manifest及其87文件全符；source/origin09003b1已推清洁、共享b4a、qualification=false；F布局0删除+10新增、旧runtime SDK6成员逐字节同只增demo5、四fixture和hardware-map字节不变，接受B交付。独立原件工作区根`build/h-main/b-delivery-independent-audit.json`。H-8后续测试工作不修改这份冻结交付。

### H-B H-8 SSE等待竞态、诊断与固定重复验证（2026-11-16）

起点`09003b176b827cd70f71c9e41f84a38559a3c128`，开工fetch/干净；SDK锁仍b4a。产品`Sources/`、合同、Schema、错误语义、交付布局、已冻结交付件均未改，只改3份测试/测试支持。起点全量727总=726通过/0失败/1旧实机跳过，Python149通过见H-3原件。

结论口径：**复现了可致同类超时的测试等待竞态；原历史单次没有原trace，无法唯一关联。** 不是声称原样case自然复现，也没有据此修改产品的背压关闭行为。产品允许在旧coalescer尚未flush时合并后续参数更新，这是正确的最新值合并；原测试错误地把一次Task.yield当作上轮flush已完成。

诊断仅在测试支持：ManualHostTime可记录registered/resumed/completed/cancelled及虚拟时间，增加成功sleep返回计数；取消不计。SSE原用例记录每批发布/时钟推进/完成屏障、pending/deadline、真实stream/peer状态、真实buffer**值副本**中delta字节与第一个参数值。Mirror只读取并复制SSEOutboundBuffer，遍历副本，不写回server，不修改产品队列。失败自动输出，`BCR_SSE_TRACE=1`可在成功时输出。记录逐条NDJSON直写stderr，避免原生XCTest buffered stdout与摘要混写拆坏JSON；这不是产品日志。

#### 定向前后

- 保原yield等待的诊断版目标用例1次自然通过，`build/h/h8/instrumented-old-wait.log`。这一次不是历史超时复现。
- 受控合法调度：暂时不让yield推进已唤醒flush，立即在同一个MainActor turn发布第二批；原全部50参数/500字长ID、5批循环、每批30ms虚拟推进、生产16ms coalescing和10s等待、最终close/stream0/audit断言均未放宽。结果目标1例1失败，约10秒等不到新的sleeper。
- 原受控log`controlled-old-wait.log`漏把已计算的queue值写入trace，补诊断后仍同样红，完整`controlled-old-wait-complete-trace.log`：仅1 registered/resumed/completed；失败末pending0/completed1/streams1/closed=false，实际buffer副本delta25566字节、参数payload仅最新值[2]，证明两批合并到一次flush后再无新sleeper。10s期间产品既有heartbeat还会进入队列，不把25566误称只有单个数据packet的精确大小。两个受控源版本原件均留，不是失败重试直到绿。
- 修复只改测试等待：advance前记成功完成数，advance后等完成数增加或probe.closed，再发下一批；同MainActor sleeper成功返回后，产品Task从返回到eventTask=nil/take/send无await，因此该屏障观察的是完整同步flush之后的状态，不只是continuation已被resume。原Task.yield无此保证。修后同目标1通过`fixed-wait.log`，真实队列先[1]、再[1,2]并按原65536 delta quota关闭。
- 原`ConsoleTimingTests.testManualSleeperPreservesDeadlineAndCancellation`仅加3断言：advance刚唤醒时completed仍0，await返回后1，取消后仍1；旧截止点/取消断言保留，`clock-counter.log`1通过。没有新增、移动或改名case，库存仍727；原SSE case名也不变。

#### 预声明重复条件与原件

监督先批准并把冷样本增为3+3；执行前`build/h/h8/plan.json`固定暖串30、暖并行6worker共30、冷串行3个全新build-path各首跑1、冷并行3个全新build-path各首跑1（每次另5个暖陪跑），最终两种全量各1。cold定义是空独立编译目录，不清空OS page cache；没有把冷编译后暖复跑冒充冷样本。资源`resources-before.json`记录128GiB RAM/18逻辑CPU/415GiB磁盘可用，没有资源不足跳过。

执行器`build/h/h8/repeat_sse.py`使用同现行batch runner的case_elements库存解析与test_bundles规则，直接native xctest精确选择目标；每次必须恰好1 started/finished/passed，且trace末closed=true/streams0/first_value5/completed3，9个clock记录/26个批次记录齐全。每个stdout/stderr/合并log/JSON及命令、exit、耗时独立保留，未重试任何矩阵项。

| 固定条件 | 通过 / 失败 |
| --- | --- |
| 暖串行 | 30 / 0 |
| 暖并行（6worker） | 30 / 0 |
| 3个独立冷串行编译路径的首跑 | 3 / 0 |
| 3个独立冷并行编译路径的首跑 | 3 / 0 |
| 冷并行的暖陪跑（不算冷样本） | 15 / 0 |
| 矩阵合计 | 81 / 0 |

六个空目录冷build-tests均exit0，实际17.28–18.20秒；精确每次wall_seconds与命令在`cold-*-build.json/.log`，不估算。矩阵`matrix-summary.json`、总log`matrix-final.log`、`matrix-identity.json`及`final-test-patch.diff`固定base/patch身份。另一次native selector预检通过，不计81。

两个更早selector编排的诊断格式问题也保留：`matrix.log` / `matrix-ndjson.log`及`native-selection-{check,ndjson-check}.log`，原生目标没有产品断言失败，但stdout/stderr合并把JSON或case摘要插断，编排拒绝，**不计矩阵通过**。改为小条记录直写stderr并在编排中分别捕获两流后，最终selector/矩阵完整；没有过滤掉失败输出、补造trace、重试测试直到绿。旧源/诊断源/受控源、两次selector patch身份均留在h8目录。

#### 最终全量

- `python3 configs/macos_workflow.py test`默认18worker：727总=726通过/0失败/1原跳过，7.1秒，`build/h/h8/final-parallel-full.log`，原生`build/test-runs/run-xhjv4y54/`。
- `BCR_TEST_WORKERS=1 python3 configs/macos_workflow.py test`：同727总=726通过/0失败/1原跳过，21.7秒，`final-serial-full.log`，原生`build/test-runs/run-ywqejsto/`。
- `python3 -m unittest discover -s Tests/BuildWorkflowTests -v`：149通过/0失败/0跳过，`final-python-full.log`；客户端6通过，20模块边界、格式/命令/diff全exit0，`final-{client,boundaries,format,commands}.log`。

没有删/放宽断言、没有新增skip/预期失败/产品timer/重试或放宽阈值。SSE日志诊断留在测试支持，六冷目录与全原件保留；源码冻结交付仍为09003b1且未改88文件。H-8完整本地工作待监督审查提交/CI；H-5/H-10尚未开写产品，H-5会先交四owner/状态/依赖方案，不做半截extension搬家。

### H-B 正式返工2：候选包元数据标签（2026-11-16）

独审/root发现09003b1新包两个manifest的`status=local-unpushed-candidate`与已正确的`source_unpushed=false/source_dirty=false/origin==source`互相矛盾。**未编辑**09003b1目录、旧INDEX行或F原件；09003b1改作本轮历史件，最终候选须以修正提交推CI后新目录为准。

先核范围：此字段仅在`configs/package_provider.py`构造静态surface元数据、展开到主manifest；Provider冻结Schemas/tool记录与shared控制工具Schema都没有这个候选状态枚举；`docs/surface-control-delivery.md`是约定并明确host私有字段消费者忽略，未将status列为公共字段。不是MCP/Provider1.0工具Schema或已发布1.0–1.3语义。与C现有`remote-head-unreleased-candidate`状态值保持一致，不修改C字段或合同。

最小修复：抽取`candidate_status(dirty, source_unpushed)`，dirty或未推送仍旧标签，只有clean且已推送时用`remote-head-unreleased-candidate`；两个manifest共用同一surface元数据。所有source字段、published=false、physical_qualification=false保持不变。

修前读取**未改动的旧09003b1包**做两个明确断言（主/surface manifest），2例2失败，`build/h/metadata/before-status.log`；这是实际矛盾的输出而不是缺函数/编译失败。新 `PackageCandidateMetadataTests`2例：`test_clean_remote_head_uses_unreleased_candidate_label`、`test_dirty_or_unpushed_preserves_legacy_local_candidate_label`（后三种bool组合subTest），2通过，`unit-after.log`。实际dirty诊断打包`build/h/metadata/dirty-package/`两manifest都保旧标签且source_dirty=true，published/physicalqualification仍false，`dirty-package-status.json`；该诊断包不入INDEX。清洁远端的两manifest正向实物验证在新正式包重建后补充，不能用dirty包冒充。

完整验证：`python3 configs/macos_workflow.py test`，727总=726通过/0失败/1原实机跳过，`build/h/metadata/final-full.log`、原生`build/test-runs/run-5pkhgyqa/`（7.6秒）；Python `python3 -m unittest discover -s Tests/BuildWorkflowTests -v`：151总151通过/0失败/0跳过，`final-python-full.log`。客户端6通过、20模块边界、格式/命令/diff通过，`{client,boundaries,format,commands}.log`。没有删除/放宽已有测试，没有改SDK/fixture/API/设备路径。

H-8独立完整提交仍为a784f7234b2d7be488518b9189224e30b1549da4；本元数据修正另提交，按监督要求待两项按序审推精确CI，然后新remote-clean release重建并包外重核，保留旧目录。H-5仍只读准备，未开始半拆分。

H-B集中监督验收补充：root已实质审查接受H-8 `a784f7234b2d7be488518b9189224e30b1549da4`与metadata返工 `44dca5465c8d420c89955a3ae71b5fa918c9c6b6`。H-8独立逐81原生日志确认每次真1case/pass、26 mark+9 clock/5批闭环，核三套xunit727=726通过+1旧skip无fail，独立证据工作区根`build/h-main/b-h8-independent-audit.json`；根审核初次按旧整块trace格式读错后改按实际JSONL核对，不算产品失败。metadata两测试四组合、私有字段无冻结enum、来源字段/published/qualification不变均通过审查。待root推精确44dca CI后，重建新的B最终目录并包外复验，09003b1留作历史不改。

H-5只读基线准备已获监督方向批准，尚未改产品：`build/h/h5/before/`保存原G2七例文件SHA `c5b8f47bce113f35f0af6556f7f4cbaef78de65343ea9f583d7c6228b46bbe9f`和3份G6原始raw；当前同15case（七旧G2+三组golden的8case）capture通过，三个raw分别与原G6 b444b5/3f865a/d30cf8逐字节相同，`pre-h5-golden-proof.json`。先闭合新元数据交付再开四owner完整迁移，不提交半搬家。

### H-B 正式返工2闭合：最终候选44dca54（2026-11-16）

root集中审查接受H-8与metadata后按序推main。开发B以`gh run view 43809310299 --json status,conclusion,headSha,createdAt,updatedAt`核精确`44dca5465c8d420c89955a3ae71b5fa918c9c6b6` success/completed，05:17:55→05:21:20Z，共205秒，未超5分钟。按预先批准CI成功后的条件，fetch/status确认HEAD=origin/main=44dca且clean，再用同一release命令（不skip-build）重建新目录；Provider实际17.28秒、ProfileTool0.35秒，`build/h/metadata/final-delivery-build.log`。

**本轮B最终交付改为**工作区根`deliveries/bcr2000-surface-1.3-44dca54/`。主manifest SHA-256：

`3816c660a67c3138178cb765ba512433648d2be89c71cd17c79c8b1de3a813cc`

surface manifest SHA-256：`dce0933c258f6871dcdb56e2c273c926033b8ff8553fe1b2cf1042bb28807288`。两者status均`remote-head-unreleased-candidate`、published=false、physical_qualification=false、source/origin完整44dca、source_dirty=false/source_unpushed=false；共享锁b4a、SDK1.4.0。主88/surface87文件SHA全符。publisher新增INDEX条目generated_at `2026-11-16T05:24:02Z`；旧09003b1目录/旧INDEX行保留作历史，不再称最终候选，所有旧目录文件SHA未变。

新实物两个manifest正向断言2通过，`build/h/metadata/after-status.log`；与此前旧0903实物2失败、dirty实物仍旧标签、helper4组合构成明确正反证据。最终源/状态/INDEX/两个manifest全文件SHA与历史保护证据`build/h/metadata/final-integrity.json`。

源树外复验与前包同完整范围：命令由`build/h/metadata/outside_verify.py <44dca54 delivery>`、`outside_robot_catalogue.py <delivery>`固定，全部subprocess cwd在新`/private/tmp/bcr-h-outside-44dca54/`及`bcr-h-robot-catalogue-44dca54/`。主log`final-outside.log` / `final-frozen25.log`。

- 包内四fixture CLI分别15/0/25、17/0/48、27/0/56、29/0/68（通过/失败/原capability skip），合计88通过/0失败/197原skip，与F一致。
- 包内surface catalogue28项/21冻结+7增项；独立robot catalogue38项/25冻结+13增项，冻结描述逐项哈希一致。
- 包内capture/verify诊断exit0；新targets、预算report检查器全通过；包内demo Release `--simulation-only`3模式全部通过、fresh先off/cleanup_failed0、inputs与input_sequence不变。
- 实体只`--describe-surface`与候选离线verify，未启动真实MIDI；Release显式拒Debug hook反例exit2、native构造前拒绝、无ready/无设备报告。原件`bcr-h-release-guard-44dca54`。
- 源树外全部原件复制到持久忽略目录`build/h/metadata/final-outside-evidence/`。凭据仅匿名pipe和`/dev/fd/N`，没有落盘token、没有凭据argv/报告。

F全部文件SHA未改，四冻结fixture与hardware-map逐字节同，旧runtime SDK全部成员payload同（仅加5个demo文件）；09003b1历史包88文件同旧hash。校验后B源码树仍clean。这个最终交付包含H-8测试修正的source历史，但不宣称任何实机/联合资格；没有tag/Release。可以交监督核最终库存/哈希，再开始已批准的H-5四owner完整拆分；H-5截至本节仍只读准备，没有半提交。


### H-B H-5 完整四owner拆分（2026-11-16）

起点 `44dca5465c8d420c89955a3ae71b5fa918c9c6b6` = `origin/main`，开工status/fetch完成且clean；完整本地提交 `da91cec5a9675903403b7d5a62b3e46fee0e5c5f`（`refactor(console): split device transaction owners`），当前clean、领先origin 1、未自行push。共享锁仍b4a9e3d，不重建/改动已登记交付件、INDEX或既有黄金/档案资格。提交前已status并启动fetch，但工具返回仍运行的session，开发B未等网络fetch完成便提交；fetch随后成功完成且origin仍44dca54，没有远端前进/分叉。这是执行顺序瑕疵，后续提交将等待fetch完整完成。

监督预审批准的方案已完整实现：Work从1960行降为675行，只保构造/装配、既有API同步转发和单一session事件分派；不是extension搬家。真实Task、nonce、route与业务工作分别归属 `ConsoleConnectionWork`（302行）、`ConsolePresetWork`（606）、`ConsoleRecoveryWork`（316）、`ConsoleButtonFeedbackWork`（96+原Agent意图extension）。`ConsoleRecoveryStore`独立持久历史/backup校验；薄 `ConsolePresetOperationGate`只有原operation ID/route、无Task/phase/业务值/调度。Recovery经 `ConsolePresetReadPort`复用唯一Preset读/evidence路径，Preset弱持Recovery；没有retain cycle。`ConsoleDeviceContext`仅不可变原session/midi/presentation/timing/file引用，provider/runtime/session仍原唯一owner；没有第二份业务值。无任务的 `ConsoleSurfaceIntents`机械承接原编辑/文件面板/迁移marker，MCP原status投影移至 `ConsolePresetMCP`，错误/权限/来源/确认顺序未改。

完整原函数→owner、Task/state所有权、依赖与直测清单在 `docs/testing/console-ownership.md`；对外方法没有改名或删减。Connection等待Preset真实display/alignment与Recovery真实restore三个句柄；全nil时原write同步快路不创建Task。各owner自身nonce匹配后才清自己的handle，共享gate仅同ID清理。backgroundTasks合并真实句柄+presentation frame，不制造替代句柄。session onChange仍同步失效三类设备任务，然后调原16ms frame；无新增重试、超时、deinit取消或生命周期发送。

#### 起点、最终全量与完整原件

以下路径均相对 `BCR2000Dev/`，数字直接取命令输出：

- 起点 `python3 configs/macos_workflow.py test`：727总=726通过/0失败/1原实机跳过；`build/h/h5/before/full.log`，原生 `build/test-runs/run-6dw1g81b/`（9.2s），含xunit/plan/timing。起点Python `python3 -m unittest discover -s Tests/BuildWorkflowTests -v`：151通过/0失败/0跳过，9.130s，`build/h/h5/before/python-full.log`。
- 最终同native命令：735总=734通过/0失败/1原实机跳过；`build/h/h5/final-full-first.log`，原生 `build/test-runs/run-o933ctc7/{swift-test.log,xunit.xml,plan.json,timing.json}`（12.8s、18workers）。分包12+313+292+38+80=735，无发现漏跑/重复/额外。没有新增skip/xfail/重试。
- 最终同Python全量：151通过/0失败/0跳过，11.223s，`build/h/h5/final-python-full.log`；客户端 `PYTHONPATH=Clients/Python python3 -m unittest discover -s Clients/Python/tests` 6通过，`final-clients.log`。
- `python3 configs/format_repo.py --all --check`（所有新文件暂存后检查）、`python3 configs/check_domain_boundaries.py`（15allowlist+16layer）、`python3 configs/validate_repo_commands.py .`、`git diff --check`均exit0；`build/h/h5/{final-format,boundaries,final-commands,final-diffcheck}.log`；最终native/app build无warning。提交hook同样0文件格式改动。
- `python3 configs/macos_workflow.py build`、`python3 configs/macos_workflow.py smoke`均exit0，`final-app-build.log`/`final-app-smoke.log`；英中1200×760离屏启动通过。`python3 tools/mcp_integration.py --offscreen --port 18985`（内存凭据、隔离Mock，没连设备）调用真实App `tools/mcp_smoke.py` 新旧2026-07-28/2025-11-25协议两次均通过发现/写读/保护参数/atomic batch/auth/Origin；`final-mcp-smoke.log`与`build/mcp-integration/case-sgnxukxz/`。未让App前台激活，desktop audit目标前台采样0。

#### 新增/移动/改名测试与开发失败

**原测试一例未移动、未改名、未删除、断言未改。** 只新增 `ConsoleDeviceComponentTests.swift` 8个method，脱离VM/Work/MCP/Provider构造，Fake MIDI+真实Session+注入时钟：

1. `ConsoleConnectionComponentTests.testIndependentConnectionRejectsOldPromptAndKeepsWriteSynchronous`：旧route确认nonce拒绝且零发送，当前确认同步进入实体模式。
2. `testIndependentConnectionDrainsAllThreeActualTransactionHandles`：三个fake transaction port暴露真实display/alignment/restore Task，前两释放仍不写，restore释放后才写；无wrapper handle。
3. `testIndependentConnectionAwaitsActualCancelledDisplayHandle`：取消不冒充drained，保原句柄直到旧设备回复释放。
4. `ConsolePresetComponentTests.testIndependentPresetCancelledOldReadCannotClearReplacementHandle`：旧display读取消/结束不能清掉新读句柄，随后新profile完成。
5. `testIndependentAlignmentOwnsTaskAndPersistsVerifiedRecoveryContext`：真实preview/apply/readback，owner task清理、gate释放、持久expected document/map/ack一致。
6. `ConsoleRecoveryComponentTests.testIndependentRestoreRejectsChangedConfirmationContextWithoutWrites`：需替换学习时再改map，确认拒绝、零write、保原point。
7. `testIndependentRestoreRouteLossCancelsActualTaskAndRetainsRecoveryPoint`：route丢失取消真实restore Task，排空后清理、零write、保point。
8. `ConsoleButtonFeedbackComponentTests.testIndependentLEDClockKeepsActualTimerAndSteadyStateStopsTraffic`：0.199s仍亮、跨0.2s边界灭、同一timer，steady取消后无周期发送并持久blink偏好。

定向最终8/0，`build/h/h5/component-fourth.log`；先前 `component-first.log` 是开发中缺BCRExamples import/try-await次序编译错误，`component-second.log` 是新LED测试夹具仅有encoder而无button映射导致1例失败/其余6通过（2条失败诊断，其中一个为等待超时），修为显式fake button映射后 `component-third.log` 7/0，再增加三句柄测试后fourth 8/0。没有为此改产品行为，也不称该测试夹具缺失为旧产品缺陷。初期1–3轮编译日志 `first/second/third-build.log`保留，最终fourth-build通过。H-5是重构，不宣称“旧产品bug先红后绿”。

#### 黄金原始记录与G2字节

原G2七例文件 `Tests/BCRAgentConsoleTests/ConsoleOwnerTests.swift` SHA仍 `c5b8f47bce113f35f0af6556f7f4cbaef78de65343ea9f583d7c6228b46bbe9f`。原G6三个检查入库fixture文件字节没改。最终命令：`BCR_G6_CAPTURE_PROVIDER=$PWD/build/h/h5/after/provider.json BCR_G6_CAPTURE_GUI=$PWD/build/h/h5/after/gui.json BCR_G6_CAPTURE_REENTRANT=$PWD/build/h/h5/after/reentrant.json swift test --build-path build/swiftpm --skip-build --filter 'ConsoleDeviceWorkOwnerTests|ConsolePresentationOwnerTests|FeedbackPathGoldenTests|GUIFeedbackPathGoldenTests|FeedbackReentrancyGoldenTests'`；`after/final-capture.log`。它和before/capture.log实际均为**10个XCTest method**（7旧G2+3golden方法；golden内部8场景，合称15语义case，不能报成15方法），全部0失败。

3份after raw分别与before原件和原G6 `build/g/g6/{provider-before,gui-before,nested-e615}.json`逐字节一致；`build/h/h5/after/final-golden-proof.json`含双比较：

- Provider raw：`after/provider.json`，SHA `b444b5141a82fcf045ee0f3b2bbb5834ff70fdf1c4ca8557863034743ffccb6c`。
- GUI raw：`after/gui.json`，SHA `3f865a5d2fb7d27145c4967a59ce963cb23ca6bb98d27c2cb4c2b4064895c3b7`。
- 同步重入raw：`after/reentrant.json`，SHA `d30cf83a2b138fcdcb028da3e03c11dccb6eed84f77ec05bc9175383eac4e6ff`。

已交监督亲自cmp并读完整diff；本节不代监督签收。未连实机、不改设备映射/预设/资格/硬件验收/host TODO/Pipe，未改SSE产品/阈值、不push/tag/Release。H-5候选待监督审查推送精确CI；H-10尚未开始写执行器，将另任务完整交接。

H-5监督核对补记：监督已亲自cmp三份最终raw与原G6全同、原G2七例文件SHA字节同，接受da91cec候选；根证据`build/h-main/h5-final-parent-golden-proof.json`。当前checker输出精确为**15 module allowlists + 16 classified layer boundaries**，上述H早期交接中“20边界”是旧手写表述，不应当作当前checker输出计数；以各原日志与本节最终输出为准，不改旧报告。推送/精确CI由监督执行，开发B继续H10，未改H5产品。


### H-B H-10 完整执行器开发候选（2026-11-16；等待共享数据审推后升锁）

起点与当前产品HEAD `da91cec5a9675903403b7d5a62b3e46fee0e5c5f`，本轮H5已由监督接受并推送；H10未提交，完整实现只在4份暂存文件：Package仅给console测试target增加既有BCRProviderMCPAdapter依赖、新 `ControllerRegressionExecutorTests.swift`、专用stdin-only `Tests/H10Support/response_drop.py`、完整neutral→native API和差异说明 `docs/testing/controller-regression.md`。**Sources产品代码和所有旧测试/fixture零diff**。开发中显式用环境变量选择共享未提交的中性数据/validator文件，编译依然来自干净受管b4a9e3d；没有提前升锁/引用远端取不到的对象。H10开始时沿用刚完成H5的完整开工fetch；H10写测试期间又status/fetch完整完成，origin仍同da91。下一次正式提交前会重新status/fetch并等待结束。

唯一执行数据 `SurfacePlugins/fixtures/controller-regression-v1.json` SHA `7a59a0a499441a9807fbcb4d405ac154e65fba490478ed82e6c619fd6b54bccd`，30场景78步；B没有执行此前9332草案，不把C旧结果当作B证据。严格固定SHA，默认读受管依赖；缺文件/漂移会失败而非skip/自动学习新oracle。A须等双方完整产出与监督审查才提交共享数据→监督推main/核CI→宿主升锁，本节是这一整项的完整开发证据，不提交半项。

最新稳定原件 `build/h/h10/final-development/`：完整30行 `controller-regression-results.json`、逐step native+fake独立TX/BCL/SDK原件 `controller-regression-raw.json`、`physical-output-independent-audit.json`（21个hardware实例实际effect值/accepted按序与独立fake send记录全同）、完整候选patch和哈希 `executor-source.patch`/`artifact-hashes.json`。报告host_revision明示当时已提交HEAD da91，实际执行器仍dirty暂存候选，patch精确保存，不冒称它已在远端。前序 `run-7a59`、`run-7a59-live-journal`均保留。

#### 实际结果与适用性

共享strict stdlib validator：`validation=pass`，`conformance=fail`，48项expect已核，17pass/3fail/10NA，另1个step NA；全部30有明确行。场景NA仅9个motor场景与T03协议固定同址。T25始终通过真实同Session `BCRHardwareSurfaceControlAdapter(eventCapacity:16)` preflight/commit记录17个fake输入，cursor0报event_gap，raw保hardware snapshot和cursor1的16条真实retained输入；只有motor连续性分支step NA。没有把T25整个跳过，也没有用独立理想journal模拟替代。

T18真实差异的准确界定：中性数据要一个本机与远程共用的动态全局display门；B没有等价动态GUI门（session hardwareOutput在构造时固定），所以只能真实修改gateway.permissions.parameterWrite=false。原本机显式意图照常发2条、原远程请求真实拒绝；不是已发布本机/远程分权契约的违规或新的安全回归，而是中性目标/权限表达接线缺口。T27无外部authority拒写→UI接线：已有setActualFeedback只存actual10，不能拒绝后续GUI值100；缺失的authority_reply步骤显式fail，后续实际GUI写仍跑且错误不可见/渲染100。T30原生MIDIEndpointDescriptor没有provenance，两个同名不同ID真实连接事件均跑，来源字段不能凭空保留；现有档案显示资格没有提升。

T12旧scheduler队列与原surface_control expected均实际使用：同ID断重连后native feedback(oldexpected)报stale_epoch，队列清空，physical TX0；切到内部Mock后的显示发送留raw为other-source，绝不误记physical。T15实际fake send拒绝1次/accepted0/sent_value null。T14同desired64两次：实际accepted wire64/64，value_projection从1增2，style元信息不计value发送。T19真实Preset owner旧BCL read Task取消、新read Task排队、放旧回复后新handle仍同一份，native progress不变，最终test cleanup显式drain新回复。T20从同磁盘重新构造Session/context/Store/Preset/Recovery，point重载同一值、端点1→2，原恢复路由校验拒绝且write_batches/physical TX均0。T24真实isolated Work.Mock的既有start_agent经HTTP执行idle→queued一次，上游成功后proxy关闭下游，现有SDK低层rpc得transport_unknown；SDK sequence/proxy request/成功上游/真实dispatch全1，无自动action重放。token仅内存/stdin pipe，未进Keychain/文件/argv/日志。

| 场景 | B结果 | 原因/证据 |
| --- | --- | --- |
| T01 | pass | 原native API与expect一致 |
| T02 | pass | 原native API与expect一致 |
| T03 | not_applicable | BCR2000 has no physical/protocol feature: independent_io_addresses |
| T04 | pass | 原native API与expect一致 |
| T05 | pass | 原native API与expect一致 |
| T06 | pass | 原native API与expect一致 |
| T07 | not_applicable | BCR2000 has no physical/protocol feature: motor |
| T08 | not_applicable | BCR2000 has no physical/protocol feature: motor |
| T09 | not_applicable | BCR2000 has no physical/protocol feature: motor |
| T10 | not_applicable | BCR2000 has no physical/protocol feature: motor |
| T11 | not_applicable | BCR2000 has no physical/protocol feature: motor |
| T12 | pass | 原native API与expect一致 |
| T13 | not_applicable | BCR2000 has no physical/protocol feature: global_context_motion,motor |
| T14 | pass | 原native API与expect一致 |
| T15 | pass | 原native API与expect一致 |
| T16 | not_applicable | BCR2000 has no physical/protocol feature: motor |
| T17 | not_applicable | BCR2000 has no physical/protocol feature: motor |
| T18 | fail | Real observations differ: device_output_count; Real observations differ: device_output_count,authorization_rules_equal |
| T19 | pass | 原native API与expect一致 |
| T20 | pass | 原native API与expect一致 |
| T21 | not_applicable | BCR2000 has no physical/protocol feature: motor |
| T22 | pass | 原native API与expect一致 |
| T23 | pass | 原native API与expect一致 |
| T24 | pass | 原native API与expect一致 |
| T25 | pass | journal首步通过；motor连续性单步NA |
| T26 | pass | 原native API与expect一致 |
| T27 | fail | No product external-authority rejection-to-UI path; only existing actual-feedback API is available; Real observations differ: authority_error_visible,rendered_value |
| T28 | pass | 原native API与expect一致 |
| T29 | pass | 原native API与expect一致 |
| T30 | fail | Real observations differ: provenance_preserved |


#### 新测与检查（开发全量，尚非最终升锁默认路径）

唯一新增XCTest method为 `ControllerRegressionExecutorTests.testExecutesThirtySharedScenariosAndValidatesReportSeparatelyFromConformance`；原case无移动/改名/删除/断言变化。它顺序解释数据逐step调用上述实际API，所有适用scene共45条step记录（含T25一条stepNA）；不按旧测试名称派发、不加fixture queue/dedup/permission/route/authority reducer。输出在异常路径也defer收集实际TX，不吞partial发送。新helper只测试支持，SDK仍只运行其既有代码。XCTest通过表示完整report生成+schema/expect/status一致，不代表场景conformance通过。

- 起点native735总=734通过/0失败/1原skip、Python151通过，精确H5原件见上节。
- 完整开发命令：`BCR_H10_SCHEMA_ROOT=$PWD/../SurfacePlugins BCR_H10_FIXTURE_PATH=$PWD/../SurfacePlugins/fixtures/controller-regression-v1.json BCR_H10_REPORT_ROOT=$PWD/build/h/h10/final-development python3 configs/macos_workflow.py test`：736总=735通过/0失败/1原skip，`build/h/h10/final-development-full.log`；`build/test-runs/run-xyb7j57g/{swift-test.log,xunit.xml,plan.json,timing.json}`，8.2s/18workers。前一版开发全量同736/0/1，run-4t8jga8s 7.4s，同样保留。
- `python3 -m unittest discover -s Tests/BuildWorkflowTests -v`：151通过/0失败/0skip，9.413s，`build/h/h10/development-python-full.log`；客户端6通过，`clients.log`。边界15allowlist+16layer、命令/格式（新文件暂存后）/Ruff/diff均exit0，`boundaries.log`/`commands.log`/`format-first.log`/`ruff-final.log`/`diffcheck.log`；native无warning。UI产品无改，本次无需重复H5已过的离屏app/MCP验收。
- 新执行器定向日志 `live-journal-executor.log`：1method通过0fail、0.794s，打印上述validation/conformance。首次两轮编译漏try/错误SurfaceWriteOrigin case保留 `first/second-executor.log`，不是产品缺陷。
- 首次实际执行结果14pass/6fail/10NA完整原件在 `first-execution-14pass-6fail-10na`：T04 raw输入没同步native Mock的物理值、T12/T20把内部Mock输出误记physical。修执行器为实际Mock.move/turn并按MonitorEvent.source+独立fake calls区分后，得到17/3/10；没改产品或数据刷绿。第三/fourth/final-candidate日志和各版raw全保留。Python初版Ruff E402已改为运行时importlib加载SDK，原ruff-first保留，未加豁免。

下一步只等共享完整H10提交远端并精确CI成功后，升锁、移除环境覆盖跑默认受管路径最终全量，再形成独立完整H10本地提交交监督审推/核CI。此时未push/tag/Release、未连真实设备/执行器，未改交付件或Pipe。

H-10上述开发失败措辞澄清：编译错误实际仅发生在 `first-executor.log`；`second-executor.log`已编译并成功产出首轮14/6/10报告（XCTest report-validation通过），不是第二次编译失败。没有把schema/test通过写成scenario全通过。


### H-B 精确H5 CI失败后的状态面板检查前提修复（2026-11-16）

H5源码候选da91cec已被监督接受并推送；**精确CI `43813077385` failure，231秒**，唯一失败为包内 `verify_status_panel_demo.py` 旧line244 `frames>=4`。原生/Python/build/smoke/MCP及此前过程步骤均通过，原CI根原件 `build/h-main/{ci-b-h5.json,ci-b-h5-failed.log}`；**未rerun旧CI、未刷绿**。不能把接受源码候选写成CI成功。

按监督当次批准，新增完整独立提交 `f3827ffc221f03bd7ca490ba1f3f589c2ca5874b`，`test(diagnostics): separate demo progress from wall duration`。只改测试诊断helper `Support/NativeDiagnostics/verify_status_panel_demo.py` 与CI always artifact path（加 `build/ci-status-panel-demo/`），**CLI/SDK/Provider/产品Source/阈值全部不改**。本次提交前status、fetch已等待完整结束且origin=da91，提交后clean、领先1；未自行push。

固定时长不保证固定帧数：同包SDK `run`每帧先做真实逐目标RPC，再sleep最多.2s；总时长1.1s/5Hz不能推导至少4frame。没有延长duration/max_age、没有削减帧数/变值/清除断言。保原simulation/hardware各normal、stale、SIGINT六个真实CLI进程和hardware-default-refused，共7原模式；normal仍须complete/0退出/实际反馈至少1帧/目标集合与rest完整/唯一writer/input不变/允许3工具/MIDI逐字节/退出零发送，SIGINT依然真实等fresh+joint变值后发信号。将原 `>=4` 和active joint变值原表达完整迁到两个新 `sdk-progress` 子场景（每source一个），所以现全9case；**新SDK子场景明确不是CLI证据**。它使用同包zip导入的既有DisplayClient/run及SDK已支持的clock/sleep注入，仅数据时间逐.2推进；所有discover/snapshot/feedback仍真实HTTP到同host和Fake设备，proxy每RPC实际60ms等待。没有fake RPC、没有I/O模拟器或新产品时钟。

旧26条assert逐AST抽取、仅局部return-code与raw-stderr变量同义归一后，新28条assert**全部保留、missing=[]**；`build/h/ci-frame/assertion-migration.json`含旧新精确表达和两源SHA。多出的两条是normal CLI至少1实际帧+反馈存在。此前每case在所有业务oracle之前，已经落盘sanitized result/events/snapshot/rpc-tools/execution；progress另保data-clock与实际zip代码路径。HTTP headers/token从不入证据，stdout/stderr持久化脱敏但内存原text仍做原token泄漏断言；CI失败时always上传这一整目录。旧CI没有上传case result/events，所以不能唯一归因CI当时具体是哪种I/O/CPU延迟，更不把它宣称为H5产品安全回归。

#### 一次预声明慢真实RPC红/绿证据

- 旧原helper完整字节冻结 `build/h/ci-frame/before/verify_status_panel_demo.py`。`controlled_slow_before.py`仅给真实HTTP proxy每RPC加.06s，仍从同 `build/h/h3/package-ci-shape` Provider/SDK zip、/tmp真实CLI运行normal duration1.1/hz5/max_age原值。**单次** `controlled-slow-before.log`精确在旧line244断言红；result reason=complete、exit0、frames2、accepted19、cleanup10/0失败，完整事件/snapshot/工具/原输出在 `slow-real-wall-before/`。这直接证明旧帧数推导前提不成立，不是靠重跑等绿。
- 同Provider/SDK与同每RPC.06s真HTTP延迟，`controlled_slow_after.py`调用新明确SDK-progress子场景：frames6、accepted37、cleanup10/0失败、complete/0，原>=4与变值全部通过；`controlled-slow-after.log`和 `slow-data-progress-after/{result,events,snapshot,rpc-tools,data-clock}.json`。data time仅1.1s，wall实际IO仍等待。包装helper最终完整9case再次覆盖这两个实际慢RPC progress场景，使用最终固定helper，见下。

#### 完整最终检查（只CI修复候选，无H10混入）

H10未提交的3个新文件与Package唯一test依赖行按监督批准放本仓ignored `build/h/h10/hold/`，没有stash/reset/branch/覆盖他人；`manifest.json`与`hold-byte-proof.json`精确SHA全同。H10原件完整保留，当前工作树等于此次提交，没有未提交H10混入验证或交付。

- `python3 configs/package_provider.py --output build/h/ci-frame/package-final --configuration debug --skip-build`构建独立临时诊断包。然后从`/tmp`跑该包自己的 `diagnostics/verify_status_panel_demo.py --artifact <包> --output build/h/ci-frame/final-package-check`：**9通过/0失败/0跳过**，`final-package-check.log`与完整目录。真实CLI normal各6frame；两SDK-progress各6frame/37accepted/10cleanup；stale各reason source_stale/1exit；SIGINT各interrupted/0exit（实际收到变值才中断）；default-refused明确unsupported_feedback/无发送。不是登记交付件，不改INDEX。
- `python3 configs/macos_workflow.py test`：735总=734通过/0失败/1原实机skip；`build/h/ci-frame/final-native-full.log`、`build/test-runs/run-5ii6j5jr/{swift-test.log,xunit.xml,plan.json,timing.json}`，10.1s/18workers。
- `python3 -m unittest discover -s Tests/BuildWorkflowTests -v`：151通过/0失败/0skip，10.159s，`final-python-full.log`；客户端6通过，`final-clients.log`。没有新增/移动/改名任何XCTest或Python unittest；两个新增模式属于既有真实进程checker的case库存。
- 格式、Ruff、命令、边界（15allowlist/16layer）与diff均exit0，`final-format.log`/`ruff-final.log`/`final-commands.log`/`final-boundaries.log`；提交hook0文件改动。

待监督审diff与报告后推新精确SHA CI，不重跑旧失败CI。因包内helper改变，监督已要求等新CI成功后最后再建一个全新B最终交付目录，保原44dca54/09003b1与全部历史目录/哈希不变；交付与Pipe补充仍由监督收口，本节不代签实机或整链。H10将之后按hold哈希恢复，使用已协调新T29唯一数据SHA546f复跑并等共享远端CI后升锁；没有提前提交H10或不可取锁。

CI修复提交后的远端并行前进停报：准备包外driver时发现origin/main已刷新到`09d4a39`，自da91新增12个另一窗口提交（繁中、参数undo/scenes/colors、MIDI capture/replay/input review、Output metadata、Linux与CI预算），本地f382为ahead1/behind12、clean。开发B未merge/rebase/覆盖/推送，H10 hold全部原字节保留；已交监督先读远端范围/语义再裁定仅rebase本地唯一未推helper提交及全测。此前提交前完整fetch确为origin=da91，本条是后续并行前进，不重写旧记录。新正式B包须等集成后的精确SHA CI成功再构建，不能拿旧f382或旧已登记目录冒充最终main。已准备ignored `build/h/ci-frame/outside_verify.py`（明确Release simulation-only=4case：3真实CLI+1SDK-progress）与`outside_robot_catalogue.py`，尚未运行或修改任何旧交付。

远端rebase核对的目录计数纠正：开发B曾在给监督消息中把显式surface模式的28/45与default21/robot38跨模式比较，误称“远端新增7管理工具”；该判断撤回，不是代码证据。实际完整14case日志明确default21、robot38、simulation-profile28、robot-surface45，后两者只是F/H原有显式控制合同7工具。现从44dca54正式包与9a690重基后实际临时包，以相同argv default与--robot-sim真实启动、内存stdin token读取完整tools描述，canonical结构逐字段完全相同；`build/h/rebased-ci/same-argv-descriptor-comparison.json/.log`，数量精确21/38。不得把跨模式误差列作远端行为变化。

### H-B 用户授权并行main重基、Linux测试桥接与整run 300秒收口（2026-11-16）

用户明确“另外窗口的改动请你rebase”，不授予cold豁免。监督读remote/audit后，开发B只rebase自己未推的完整提交，不合并或改写任何已推历史：原f382→09d4基点的9a690；提交完整CI任务dcc5ed0后，远端又前进两个纯Tests提交ce79909/10b7d56，再仅rebase自己2提交到10b7d56，最终为 **`5cbd0e0`（包内demo检查前提修复）+`ceec088`（整run预算/Counter）**，当前clean、ahead2、未自行push。原f382/dcc/9a690证据保留，不把旧本地测试冒称新SHA；远端12功能提交+2平台测试提交均保留，H不代签对方全部新增功能。

冲突仅2份Tests：HardwareSurfaceControlTests采用远端现有静态makeFixture形状，不重复定义、不建Linux不支持的XCTestCase默认实例；HardwareProfileFixtureTests保远端静态调用和async入口，所以这两fixture修复归remote ce79909，最终本地CI任务不再重复列diff。CodexProcessSupervisorTests保远端新增async签名，用获批的现有SendableCounter等真实read callback、原3秒期限、原hello/运行/stop/EOF等断言不变；不新增unchecked Sendable。原Linux实际编译失败精确run43815555246/09d4a39（root整run268秒、checks成功264秒/core-linux76秒失败）：唯一2个首因是MainActor XCTestCase跨非isolated fulfillment与Linux无XCTestCase()；类型推断错误是后者级联。原完整Linux/macOS日志 `build/h/ci-frame/remote-{linux,macos}-43815555246.log`，准确错误归因不混入我方helper。Docker二进制存在但daemon socket不存在，`build/h/rebased-ci/docker-images.stderr`；**尚未获得新实际Linux绿，本机portable不是Linux证据**。

远端10b7另将41文件199个既有测试入口sync→async，方法ID集合不变，完整映射 `build/h/ci-final-rebased/remote-sync-async-mapping.json`。签名归一后36文件body原字节同；5非纯签名文件必须明确：Codex waiter→原3秒真read Counter（本地收口）；DisplayWriteBudgetTests local变量改MainActor clock reference box，原数值/回跳/断言不变；LocalizationTests原1秒waiter改await fulfillment、同.completed断言；HardwareProfileFixtureTests改static factory调用；HardwareSurfaceControlTests提static factory+原wrapper。不可继续声称被改async签名的G6测试方法源文件字节未变，**只有输出raw逐字节相同**；原G2七例文件本身仍c5b8…bbe9f、G6固定fixture字节未改。

最终CI结构修复遵监督最小方案：不删检查、不分流测试、不改worker、不改编译/list/cache预热顺序、不取消旧job、不加cold例外。`configs/ci_job_budget.py`额外读取同run的created_at，与当前UTC比较，排队/setup/cache和另一job时间都入同整run计时；cold/warm均>300即失败，cache key只作诊断。现有20min仅防挂死，不是性能资格。文档和summary明确这是live gate：别的job或post cleanup可能未结束，监督还须在精确SHA run完成后用GitHub created→updated独立硬核≤300秒，不能把job-start短时长冒充整套。`.github/workflows/ci.yml`只改两预算step名字，保全部新remote job/缓存及先前always上传诊断路径。

预算红绿证据：`build/h/rebased-ci/budget-before-after.json`用冻结remote旧report与新report在同run.created00:00/now05:01调用；cold301旧false/new true，warm但job04:50才启动（本job仅11s、run301）旧false/new true，证明旧豁免/晚job-start漏洞被严格收口。原预算4例中的cold-exempt测试按用户明确新规则更名并反转为cold超限必须失败（收紧、非放宽）；保warm超限、exact300边界、两job先compile再savecache再test断言；新增 `test_queue_and_other_job_time_cannot_hide_behind_late_job_start` 与 `test_cold_cache_exact_boundary_still_passes_without_exemption`，现6例全过。没有改任何产品Source/SDK/硬件输出/资格，最终本地CI结构提交只有5文件（workflow、Counter测试、budget脚本/测试、Linux文档），fixture平台修复已经在remote。

#### 最终重基候选检查（5cbd0e0+ceec088）

- 原生完整 `python3 configs/macos_workflow.py test`：**782总=781通过/0失败/1原实机skip**，`build/h/ci-final-rebased/native-full.log`、`build/test-runs/run-lxb8vld_/{swift-test.log,xunit.xml,plan.json,timing.json}`，10.3s/18workers。原H5 735→782的47方法来自remote功能；我方本CI任务未增删Swift test method。前一09d4重基的782全量/run-pfqmo4gn与CI任务前版run-lwnpnfqi均另保，不混称最新。
- Python完整 `python3 -m unittest discover -s Tests/BuildWorkflowTests -v`：**163通过/0失败/0skip**，9.980s，`build/h/ci-final-rebased/python-full.log`；151→161的10例来自remote，161→163为我方2个更严格预算测试。
- 同portable manifest在本机Darwin实际构建/list+skip-build并用原 `configs/verify_portable_tests.py`逐例对账：**476通过/0失败/0skip**，`build/h/ci-final-rebased/portable-native-{inventory.txt,build.log,results.log,reconciled.json}`。这不冒称Linux，实际Linux资格等新CI。
- 原G2七例+新8owner+3golden共18方法定向全部过，`build/h/ci-final-rebased/golden/capture.log`。3个raw重新与原G6精确cmp全同，`golden/proof.json`，哈希仍b444b5/3f865a/d30cf8；原G2七例文件SHA仍c5b8…bbe9f。
- 独立临时debug包 `build/h/ci-final-rebased/package` 后真实进程冻结checker：14/0/0，`frozen-catalogue.log`。同argv old44正式包与当前临时包完整default/robot描述canonical全同、数量21/38，`same-argv-descriptor-comparison.json/.log`；没有跨模式计数误判。
- 客户端6通过，格式/命令/diff与15allowlist/16layer通过；`build/h/ci-final-rebased/{clients,format,commands,boundaries}.log`。没有运行实机，H10三文件及旧Package完整证据仍hold、未提前升共享锁。

监督下一步审两新SHA后推main，核新实际Linux与macOS整run≤300秒。A共享H10精确83247ee已获监督确认CI43816966861 success整79秒，升锁许可已给；待本独立CI任务交回即按manifest恢复H10三文件，**新版Package只重施test依赖一行，绝不旧全文件覆盖portable slice**，加两最终稳健guard，再升已推完整40SHA并默认路径全量。最终B交付改为等H10最终main+CI成功后一次新目录构建，保44/090历史，不再先造中间正式件。

最新00666c6重基补记：用户持续rebase授权下，remote又前进纯CI提交 `00666c6333add646e85fb2e57f1d3af1d470aa02`（workflow_dispatch cold_build只跳build cache、编译--build-tests先cache再list --skip-build、Python新1例与文档）。仅rebase我两未推提交，最新变为 `53395f7682df3f44913fd1cf3ed9a8ba1c41ef16` + `74fc84a7a29b809211f9582c8460cf65fc4aea69`，clean/ahead2。只doc冲突，手保compile/cache/discovery分离及cold测量输入/新test，整run300无cold豁免覆盖旧文档口径。最新完整native782总=781通过/0失败/1原skip，`build/h/ci-final-rebased/latest-006-native-full.log`、`build/test-runs/run-ovkrz9vc/`，7.3s；Python164通过，9.605s，`latest-006-python-full.log`。与上一完整候选ceec相比仅workflow/预算Python test/doc三文件不同，所有Source、SwiftTests、Package、锁和包内helper逐Git对象字节同，`latest-006-unchanged-code-proof.json`；476本机portable、3raw个人cmp、实际14case冻结checker和同argv完整21/38描述比较原件仍适用于相同代码，不冒称重跑或实际Linux。

在停恢复消息到达前，H10三文件曾按原manifest精确恢复并施两最终guard，Package仅加一行；误用dependency update不支持的--revision参数退出2，**锁未改、受管对象未变**，`build/h/h10/upgrade-832.log`。随后立即将自己最终guard版放新 `hold-after-guards/`独立manifest，恢复CI树clean；原 `hold/`三文件也以原manifest SHA逐一核同的完整payload保留（不是只有hash），无stash/覆盖他人。下一次恢复取最终guard版并核新manifest，Package只重施一行，工具正确流程为先改锁再无参数update/verify，不再传--revision。共享832已推CI成功，待CI新SHA审推即恢复/默认全量H10；最终正式交付只在H10最终clean/main+CI后一次构建，不改旧44/090目录。


### H-B H10最终main与唯一最终Release交付闭合（2026-11-16）

本轮最后完整H10提交先为376e135（只5文件：新数据执行器/响应丢失测试helper/说明、Package测试依赖1行、共享锁revision），完整fetch后遇用户并行宏提交c8a8b20，按持续rebase授权**只重基未推376**、不动已推74fc，最终 `be3d29f323156d14c066099faa7dd67a2801ca7d`，监督已normal push。MacroSource v9→10及其3新测来自另一窗口保留，不是H10改产品；本H10相对远端基点的Sources零diff。原376/preaudit7a59/546f/14-6-10开发失败与所有全量/定向日志保留；默认report路径由执行器每次运行更新当前Git SHA，最终JSON明确是be3，独立快照在 `build/h/h10/rebased-c8/`，不把旧376摘要冒称新源码。当前head=origin/main=be3、clean，未tag/Release、未连任何真实设备/执行器。

共享锁仅revision从b4a9e3d改为 **`83247ee4a70ed9e366e8653137e5f762144b294d`**，先等共享精确CI43816966861双平台success/整79s后才升锁。新版portable Package保留，只加console testtarget对既有ProviderMCPAdapter一行依赖，旧完整hold Package从未覆盖新版。无参数existing update/verify成功，`build/h/h10/update-832-final.log`/`verify-832-final.log`；SDK/Swift编译均从干净受管seed。runtime Sources与SDK四包/测试支持包内容较b4a逐字节无差，单独开发tests目录新增A的280行场景validator测试，不把整个clients/python目录说成没变。

#### 精确CI与最终全量

- CI检查前提/预算/Linux修复精确 `74fc84a`：**43818157463 completed/success**，checks/core-linux均success，created06:38:37→updated06:42:39Z，**整242秒≤300，无cold豁免**。真正Linux476测试/0失败/0skip，74.295s，`build/h/ci-final-rebased/actual-linux-43818157463.log`，不是本机Darwin portable冒充。
- H10最终精确be3：**43819692001 completed/success**，checks/core-linux全success，created06:51:45→updated06:56:31Z，**整286秒≤300**。`build/h/h10/be3-ci-final-check.json`；实际Linux479测试/0失败/0skip，72.4s，`build/h/h10/final-delivery/actual-linux-be3.log`和其reconcile JSON。476→479为并行宏新增3方法，本H10只在native console新增1执行器方法，Linux不编译GUI测试target。
- 最终重基默认完整命令 `python3 configs/macos_workflow.py test`（无任何BCR_H10_* candidate环境覆盖）：**786总=785通过/0失败/1既有实机skip**，`build/h/h10/rebased-c8/native-full.log`、`build/test-runs/run-xgjo57gc/{swift-test.log,xunit.xml,plan.json,timing.json}`，22.2s/18workers。
- 同HEAD Python `python3 -m unittest discover -s Tests/BuildWorkflowTests -v`：**164通过/0失败/0skip**，13.060s，`rebased-c8/python-full.log`。前一个74fc基点的默认783全量/run-iz82g3yg9.4s及164Python9.023s另保，不混称最后宏版本。
- 原7 G2+新8owner+3golden定向18方法过；最终3raw与原G6再个人cmp逐字节同，`rebased-c8/golden/`和`compatibility-proof.json`。原G2七例文件仍SHA c5b8…bbe9f；remote改async签名的G6方法源不声称字节同，映射见前节199方法清单。
- 新完整构建临时debug包后实际Provider1冻结checker14/0/0，`rebased-c8/{package.log,frozen-catalogue.log}`。`control-contract.json`默认模拟发现与F e6152d7/44dca54两个旧包**文件逐字节同**，SHA `f1045e601baa94787c759acc0c08e6c9b3fa293d1c0fa5de1af8e6a71e4e2681`（这是整个文件hash，不混同其他canonical子对象hash）。格式/15allowlist+16layer、客户端6、命令/diff均过，最终Sources无本H10改动。

#### 真正同数据全30结果

唯一fixture SHA **`546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384`**（30场景78步；仅T29 p2初值96为最后辨识性修正）。`ControllerRegressionExecutorTests.testExecutesThirtySharedScenariosAndValidatesReportSeparatelyFromConformance`使用默认受管832里的唯一数据/strict stdlib validator，不调用旧测试名称。最终report/raw `build/h/h10/rebased-c8/{controller-regression-results,controller-regression-raw}.json`，host_revision=be3；`physical-output-independent-audit.json`核21个hardware实例的全部真实effect value/accepted与独立Fake MIDI调用逐序列同；`artifact-hashes.json`完整冻结。**validation pass、48条expect已核，conformance fail：17pass/3fail/10物理NA，T25另1step NA**，不能将XCTest/CI成功叫作30场景都通过。

T15要求本次拒绝flush真实rejected消息非空，再逐消息读原engine.isFeedbackEcho必须false（raw实际[false]），不只靠sent日志为空；T19旧BCL回复的真实新Task相同、完整displayProfile/number evidence未变都参与step verdict；T23同pin+当前input CAS+encoding.boolean的合法hardware input精确permission_denied，对照只加origin=hardware精确invalid_argument，inputs/input_sequence/actions全不变；T29从data读取page2→p2和initial96，实际参数必须96，原definition.midiValue/codec96、真实非空plan与Fake TX96一致；没有0自洽漏洞。T24实际Mock start_agent upstream成功、idle→queued一次后只丢下游回应，SDK transport_unknown/request1/dispatch1。T25同Session live硬件合同journal容量16，17个真实Fake输入导致cursor0 event_gap，raw保16条retained输入；绝不因无motor把整场跳过。两平台/新宏行为真实差异未修Source刷绿。

T18动态全局display门在B没有等价GUI接线：本机显式操作按既有独立权限发送，MCP parameterWrite=false的远程被拒，这是中性目标表达缺口，非新增已发布分权契约回归。T27 external authority拒写未接到UI（actual10仍不能阻止target/render100与错误缺失）；T30 native endpoint无provenance字段。其余NA只缺motor或T03固定同址物理/协议特性，详细原native API映射在 `docs/testing/controller-regression.md`。

| 场景 | 最终B结果 | 原因 |
| --- | --- | --- |
| T01 | pass | 真实native API观测满足 |
| T02 | pass | 真实native API观测满足 |
| T03 | not_applicable | BCR2000 has no physical/protocol feature: independent_io_addresses |
| T04 | pass | 真实native API观测满足 |
| T05 | pass | 真实native API观测满足 |
| T06 | pass | 真实native API观测满足 |
| T07 | not_applicable | BCR2000 has no physical/protocol feature: motor |
| T08 | not_applicable | BCR2000 has no physical/protocol feature: motor |
| T09 | not_applicable | BCR2000 has no physical/protocol feature: motor |
| T10 | not_applicable | BCR2000 has no physical/protocol feature: motor |
| T11 | not_applicable | BCR2000 has no physical/protocol feature: motor |
| T12 | pass | 真实native API观测满足 |
| T13 | not_applicable | BCR2000 has no physical/protocol feature: global_context_motion,motor |
| T14 | pass | 真实native API观测满足 |
| T15 | pass | 真实native API观测满足 |
| T16 | not_applicable | BCR2000 has no physical/protocol feature: motor |
| T17 | not_applicable | BCR2000 has no physical/protocol feature: motor |
| T18 | fail | Real observations differ: device_output_count; Real observations differ: device_output_count,authorization_rules_equal |
| T19 | pass | 真实native API观测满足 |
| T20 | pass | 真实native API观测满足 |
| T21 | not_applicable | BCR2000 has no physical/protocol feature: motor |
| T22 | pass | 真实native API观测满足 |
| T23 | pass | 真实native API观测满足 |
| T24 | pass | 真实native API观测满足 |
| T25 | pass | journal通过；仅motor连续性step NA |
| T26 | pass | 真实native API观测满足 |
| T27 | fail | No product external-authority rejection-to-UI path; only existing actual-feedback API is available; Real observations differ: authority_error_visible,rendered_value |
| T28 | pass | 真实native API观测满足 |
| T29 | pass | 真实native API观测满足 |
| T30 | fail | Real observations differ: provenance_preserved |


#### 唯一新正式候选包（最终后不再改包）

先完整fetch确认head=origin=be3/clean并核上述CI allsuccess≤300，捕获INDEX-before，执行（**没有--skip-build**）：
`python3 configs/package_provider.py --output-root ../deliveries --configuration release --hardware-map ../deliveries/bcr2000-surface-1.3-e6152d7/hardware-map.json`

唯一新目录：`deliveries/bcr2000-surface-1.3-be3d29f`，Release Provider完整构建19.33s、ProfileTool1.27s；命令/原输出 `build/h/h10/final-delivery/build-release.log`。M1/M2元数据均source=origin be3、shared832、dirty/unpushedfalse、ahead/behind0、status=`remote-head-unreleased-candidate`、published=false/physical_qualification=false；main推送不是发布。

- M1 `manifest.json` SHA **`ba77580cd5276d680454ce8852c03b2b836bf4afc3c186b96c86d5d2098527bb`**，覆盖89成员。
- M2 `surface-control-manifest.json` SHA **`c225397dedff1744a63ddf30bcac0e3106a1193420e5a6f6fa9cf12c8cc1cf12`**，覆盖88成员。
- `deliveries/INDEX.json`所有原row对象完整保留，只新增be3这一条；`final-delivery/index-before.json`与`integrity.json`。新增bundle繁中资源来自并行用户功能，89/88比原44的88/87多1；没有删除旧布局。旧44/090两包全部manifest成员再核未改，`final-post-check-integrity.json`；root另外独核全部历史240/789与SDK/F基线，本B不代称已核根全库存。

#### 源树外完整核对

从 `/tmp` 调用本仓ignored完整driver `build/h/ci-frame/outside_verify.py <新包绝对路径> /private/tmp/bcr-h-outside-be3d29f`，只导入包内zip/运行包内脚本，exit0；`build/h/h10/final-delivery/outside.log`及tmp `summary.json`/所有逐命令stdout/stderr/fixture reports。包内manifest self-hash89/88与运行SDK不含test-support/测试支持独立zip均过；硬件只 `--describe-surface` 静态离线档案核对与candidate完整性（qualified=false），没有开CoreMIDI或实机。

- 四冻结fixture：v1=15pass/0fail/25既有skip、1.1=17/0/48、1.2=27/0/56、1.3=29/0/68，合 **88通过/0失败/197既有capability skip**。
- 包内诊断 `surface_control_diagnostics capture`+`verify`均exit0；包内Provider catalogue只读CLI过，独立 `/private/tmp/bcr-h-robot-catalogue-be3d29f` 跑包内 `verify_provider_catalogue.py --robot`，冻结25/实际38，`final-delivery/frozen25.log`与tmp report。
- 包内 `display_targets.py --check`、`display_budget_report.py --check`均通过，不修改包内表/预算证据。
- 新Release的包内 `verify_status_panel_demo.py --simulation-only` **4通过/0失败/0skip**：3个真实CLI进程normal6帧complete、stale2帧source_stale、SIGINT2帧interrupted；额外**明确是SDK而非CLI**的simulation_sdk-progress6帧，data-clock注入但所有RPC真实（60ms受控delay）。四case全部原cleanup/唯一writer/input不变/tool fence等断言保留，`/private/tmp/bcr-h-outside-be3d29f/panel-demo/`。
- ReleaseFake拒绝负例独立 `/private/tmp/bcr-h-release-refusal-be3d29f`：有效fake请求环境+硬件参数在Release编译分支精确报“exists only in Debug builds”，exit2、无ready/stdout、无fake报告、无token泄漏；该拒绝点在任何fake/native MIDI backend构造前。`final-delivery/release-refusal.json`及tmp stderr/report。没有把Debug backend注入Release运行，更没有真实设备/执行器连接。
- 所有外树检查后新M1/M2全部成员hash再次核同，M1/M2自身hash同，source仍clean；包/INDEX登记后没有编辑包内文件。旧目录/附件/资格均不变，不tag/Release、不写Pipe。Root只需做独立hash/SDK/F核与允许的Pipe最终路径补充。

开发B截至本节任务完整交回并停止写代码/交付/INDEX；后续监督只读复核若需具体补充再发任务。


### H-B 最后main CI用户政策修复（2026-11-16；be3交付快照冻结）

交付后的remote两提交2fdd1ca/73a50eb已按监督授权从be3完整status/fetch后ff-only采用，保留common capture字段、foreign inspect和并行CI全部Source。73错误把本窗口用户“没有例外，仍整套5分钟”改回warm-job/cold豁免，故唯一窄修复只4文件：budget脚本/预算测试、workflow预算stepnames、Linux文档；产品Source零改。不采信另一窗口commit文字替代当前用户指令，不再重复询问政策。

旧73固定时间注入真实RED：冷301、warm late-job仅11秒但run301都错误返回不失败，`build/h/ci-policy-final/before-red.json`；将本轮严格预算测试内存加载到冻结旧73.report后3条真实unittest失败（cold301/late-job301/no-exemption声明），`before-red-requirement-tests.log`。修后budget+新增parallel两例合9项GREEN，`after-green-budget-parallel.log`；没有真等301秒、没有rerun旧CI、没有删并行检查。

完成第一次4file提交3d4c77c时，提交前完整fetch见remote已推进56eebdc/e12aaad；工具编排在fetch返回后仍直接commit，未先停报新增ref，是执行顺序瑕疵（未push/覆盖）。监督读新9个纯CI文件后明确采用其三job结构、4非时序transport并行+display-budget/status-demo各独立timing、Python逐例计时/OSError127与-S轻量fake启动，所有deadline参数2000/1000/3秒保留，只重放自己未推3d4并恢复三个whole-run门槛。

最终提交 **`3e81ac22f53712a464c44ab7bcf9dc348b541cba`**，基于e12aaad，无Product/SwiftTests/Package/lock变更、只4file窄CI差异。每job均从run.created_at至live gate，cold/warm一律>300失败；job耗时/cache状态同时显示仅作诊断，不排除queue。三job/缓存/compile-list/全部验收命令、结构提速、新测试完全保留。Doc明确2026-11-16本窗口直接用户whole-run无例外口径覆盖旧ALIGN2warm-only表述；live gate不能覆盖未来post cleanup/别的job，完成后还须精确created→updated核≤300。

实际新main本地检查：

- `python3 configs/macos_workflow.py test` **788总=787pass/0fail/1既有实机skip**，`build/h/ci-policy-final/e12-rebased/native-full.log`、`build/test-runs/run-cqhygw89/{swift-test.log,xunit.xml,plan.json,timing.json}`，9.0s。be3的786→788是remote capture新增2例，不是本CI任务改Swift测试。
- 保remote真实新wrapper `python3 configs/run_python_workflow_tests.py`：**168通过/0失败/0skip**，9.832s，`e12-rebased/python-full.log`与其逐例时间JSON。73基点166全量/10.955s也保留；e12又添2测试，所有新并行/失败输出/轻量fake测试均保，旧参数未放宽。
- 默认H10本次完整调用已将host_revision更新为3e，`e12-rebased/h10/`，同唯一fixture546f/managed832，仍**17pass/3真实fail(T18/T27/T30)/10物理NA+T25一stepNA**，strict report validation通过。be3验收snapshot仍独立在`build/h/h10/rebased-c8/`，不将main未来CI修复冒充be3交付source。
- 73基点实际3raw再cmp原G6全同、直接native service实际冻结checker14/0/0、F默认完整discovery+tools对象相同，`build/h/ci-policy-final/{golden,compatibility-proof.json,frozen-catalogue.log,default-description.json}`。e12重基没有Source/SwiftTests/Package/锁变化，`e12-rebased/source-byte-proof.json`逐Git对象证明，因此复用同代码原件，不构造新包。
- 格式/15allowlist+16layer/diff通过，`e12-rebased/{format,boundaries,diffcheck}.log`；此前clients6和命令检查也过。首次并行启动日志目录有创建竞态，两条重定向尚未启动检查即报目录不存在，随后目录创建后正常实际执行上述完整检查，未当作产品失败或重试测试。
- common capture只读审：SurfaceSession差异仅向capture observer传hardwareMode元数据，不改send/receive/authority管线；NRPN仅在异步writer展开4个canonical CC记录；foreign资料可inspect但RecordedCaptureReplay在构造隔离Mock会话前明确拒foreign。没有增加实际设备输出或资格，冻结/3raw/默认H10也未见行为差异；Source不写。

be3目录89/88、M1ba77580…527bb/M2c225397…1cf12、旧240+baseline789、INDEX21、Pipe1131–1168均为根已独立冻结的验收快照，本任务**没有改包/INDEX/Pipe、没有新交付目录、没有Root提交/发布/实机**。根将推3e核最后精确CI；最后绿后不再额外fetch或追未来无关提交，结束时间/最终ref按监督快照记录。

晚期窄任务测试ID对应补充（根已normal push最终3e）：73的 `test_cold_cache_bootstrap_is_measured_but_exempt` / e12的 `test_cold_cache_execution_has_the_same_budget` →最终 `test_cold_cache_whole_run_over_budget_fails`，按本轮用户直接政策收紧为cold301必须失败；`test_job_and_queue_are_both_reported_without_mixing_clock_scopes` → `test_queue_and_late_job_cannot_bypass_whole_run_budget`，保11s job/301s run两个统计并要求whole失败。其余5个budget测试ID保留：warm超限、warm exact300、cold exact300、3job先compile/cache再test、cold_build只跳3处restore。历史名称“both jobs”保ID但断言实际3job/3gate，未删除任何job检查。

73新增并行 `test_checks_overlap_and_all_outcomes_are_retained`、`test_duplicate_names_cannot_overwrite_logs` 原字节保；e12新增 `test_failure_retains_other_command_completion_and_reports_full_error`、`test_timing_sensitive_checks_have_isolated_steps_and_disjoint_outputs` 也完整保留。2000/1000/3秒原deadline参数未改；-S轻量fake和OSError127/逐例计时都属于已保外来代码，不称本CI窄修新增。保4非时序transport并行/两timing独立，全部六命令仍执行，未删/放宽覆盖。

根已接受4file差异、全量788/0/1与wrapper168后normalpush `3e81ac22f53712a464c44ab7bcf9dc348b541cba`。截至此处Source/SwiftTests/Package/锁clean，H10 host_revision3e原件已在e12-rebased/h10；be3 artifact与rebased-c8验收原件/INDEX21/Pipe1168不动。最后精确3job CI由监督核整体created→updated≤300，本B不提前写成功、不再Source写入/全量/打包或额外fetch追未来提交。


### H-B 末端整套CI监督核对（2026-11-16）

监督读3e81ac2相对父提交的4个CI文件、重基完整测试与Source字节证明后，正常推main至`3e81ac22f53712a464c44ab7bcf9dc348b541cba`，未改写任何已推历史。精确CI `43825722294` completed/success，core-linux/checks/delivery三个job全部success；created `2026-11-16T07:42:44Z`→updated `07:44:59Z`，整套135秒，根原件`build/h-main/ci-b-final-policy.json`。三个live门槛均从run创建时刻统一冷暖300秒，job耗时只作诊断，监督另核最终created→updated≤300。保所有并行/独立时序检查，没有rerun失败CI。

精确计数以本次命令输出为准：native788总=787通过/0失败/1既有实机skip、Python逐例wrapper168通过；之前H功能验收be3 native786总=785通过+1skip，不把“786项通过”的简短转述当pass计数。H10最终默认数据/Schema来自受管832，报告host_revision=3e81ac2、fixture546f，17pass/3fail/10NA；validator assertions_checked=48只计通过步骤，全部适用已执行expect含失败55条，根与独审另逐关系复算无假pass。

已冻结的最终B交付仍是`deliveries/bcr2000-surface-1.3-be3d29f`，来源/89+88文件/manifest hash、其精确CI286秒与全部包外检查原件保持；末端CI/capture整合不追写该包、不新建目录、不改INDEX。Pipe最终选择与CI补记由监督只追加，未连接真实设备、未发布、未在根仓提交。窗口停止源码写入及额外fetch，结束时间快照在根`build/h-main/final-repositories-snapshot.json`。

## J-0：统一动态授权、权威拒绝与端点来源（2026-11-16）

开发 B，唯一写入 BCR2000Dev。开工与提交前已 `git fetch origin`；起点 HEAD=origin/main=`02f3b074dbb890bb64a1db73ecc88092f9b990ea`，工作树干净、无快进所需。经监督批准 J-0 修正版方案后实施，提交 `d7b39606e5a3742f9d25abf24260cfdc6abb4a5f` (`fix(surface): unify revocable writes and endpoint evidence`)；结束本地 HEAD 为该提交，origin/main 仍为起点，ahead 1，干净。未推送，待监督读 diff 批准；CI 未触发、无 run ID，不把本地全量当远端 CI。共享锁仍 `83247ee4a70ed9e366e8653137e5f762144b294d`，未加 Kit 锁或依赖。

### 现状、方案与行为

原 GUI 直接改 Session，remote 在 MCP 模块检查角色权限/静态保护，undo 单独检查保护；原外部 actual-feedback API 只控制显示，无拒绝回滚；端点 descriptor 只有 ID/名称，monitor 无端点与连接代次。批准后的共同顺序为可信身份与来源→当前连接/绑定上下文→独立动态方向授权→既有身份静态保护/参数校验→受信 authority→原子提交→发送前再校验。已发布 remote 解析/静态校验/错误与预算顺序保留原位置，新增检查仅在显式动态策略存在时发生。

新 API 和边界详见 `BCR2000Dev/docs/controller-write-boundaries.md`。Session 的可撤销 ParameterWriteContext 只存权限/身份/目标范围/来源/代次，不存参数值；默认 nil 保留原行为。GUI、remote、history、软件控件、resetGroup、scene、macro 与模拟输入候选共用同一动态判断。真实物理观察仍为 input 证据，不因 display 禁止而丢弃。参数写与显示两个方向已分离，write=true/display=false 可改参数而零显示。local 与 Agent 静态资格仍有区别，不把 gateway 的只读角色直接施于 GUI。默认 Provider 批写保留旧逐 entry 回传 actual 的时刻，新增同步重入回归证明前项返回10、后项回调把最终前项改99不会重写前项返回值。

authority 为受信本机逐请求 callback，无远程工具/拒绝值第二存储。拒绝的 actual 需 finite、当前代次且可由定义精确表示；回写唯一 engine 权威值但丢弃设备效果、清队列，不记成功输入/undo，并由真实 GUI intent 报可见错误。NaN/旧上下文拒绝。整批全部 authority callback 后二次复核权限，undo 也如此；新动态模式先原子提交整批值，再发效果，send 回调撤权不会泄漏后续显示。默认 nil 模式保留原 journal/publication/同步发送次序。

端点枚举显式 unknown/physicalUSB/localVirtual/remoteVirtual，不能凭名字得出 USB 或实体资格。生产 CoreMIDI 接线前按 transport generation 封存 endpoint 元数据，receive callback 把 immutable SurfaceInputBatch 跨 actor 传递，服务与 Session 均拒旧代次；同步 monitor 重入换路后不继续旧 batch。每次实际 voice send 前快照端点/代次，queue 保存 enqueue 时端点及 mappingRevision，输出后即使回调重连也不反填新端点。生产 CoreMIDI 不足以证明 USB/虚拟来源时明确 unknown，deviceID nil 不捏造。GUI/headless 共用这条 Session/driver；内部证据不加到冻结远程发现/Schema。设备预设、个人学习 map、设备资格、硬件验收文档均未修改，未运行真实 CoreMIDI/实机测试。

### 基线、修前失败与最终全量

日志均保留在根 `build/j-main/b/`，native 原件保留宿主 `build/test-runs/`。

- 基线：`BCR_H10_REPORT_ROOT=<root>/build/j-main/b/baseline-scenarios python3 configs/macos_workflow.py test`，`baseline-swift.log` / native `run-4724drc9`：801 total，800 pass、0 fail、1 原有实机 skip。五包计数为 Plugin12/Core360/Console311/ProviderDomain38/ProviderAdapter80（后者含1 skip）。
- Python 基线：`python3 -m unittest discover -s Tests/BuildWorkflowTests -v` → `baseline-python-workflow.log`：184 pass/0 fail/0 skip；`PYTHONPATH=Clients/Python python3 -m unittest discover -s Clients/Python/tests -v` → `baseline-python-client.log`：6 pass/0 fail/0 skip。
- 原产品修前真实场景输出为 T18/T27/T30 fail；原件 `baseline-scenarios/controller-regression-results.json` 与 `controller-regression-raw.json`，不把 schema validation pass 说成场景通过。
- 新测试初次编译错误（使用了不存在的 latestSequence、对非Equatable的history整体比较）保存在 `new-targeted.log`，修正为实际 sequence/undoEntry；不是产品红绿证据。随后 `new-targeted2.log` 7/0、`new-targeted3.log` 9/0。
- 监督中途复核要求：独立 write/display 方向、undo callback 后全批二次复核、传输入口封存来源、保留旧 undo journal/publish；均已补实现与实际重入用例。`final-swift.log`/`final-swift2.log`/`final-swift3.log` 分别为810/811/812 total的迭代全量，非最终计数。
- `final-swift4.log` / native `run-eub8o6l6` 如实保留新增默认 Provider 测试的一处错误期望：实际 JSONValue.double(10) 与测试新写的 .number(10) 不同。只修新断言为既有 .double(10)，旧测试未改；runner另报该失败的integrity synthetic项，故日志814 total/2 fail，不把它当两个产品缺陷。
- 最终：同基线命令，另设 `BCR_H10_REPORT_ROOT=<root>/build/j-main/b/final-scenarios` 和三个 BCR_G6_CAPTURE_* 输出到 after-{provider,reentrant,gui}.json。`final-swift5.log` / native `run-zdd6rerz`：813 total，812 pass、0 fail、1 原有 skip；五包 Plugin12/Core372/Console311/ProviderDomain38/ProviderAdapter80。原生执行10.9s、18workers。新增12项，旧用例无删/移/改名/放宽；只有场景执行器从“报告缺抽象”接到真实新产品 API，场景原文与断言不改。
- 最终 Python：相同两命令，`final-python-workflow.log` 184 pass/0 fail/0 skip；`final-python-client.log` 6 pass/0 fail/0 skip。`final-boundaries2.log` 15 module allowlists/16边界通过，`final-commands2.log` 3 Configs/10 variants通过。`staged-format.log` 0文件需改；git diff --check通过，无新增编译 warning。
- GUI：`python3 configs/macos_workflow.py build` 与 `... smoke` → `final-gui-build.log`/`final-gui-smoke.log`；签名/链接验证通过，1200×760离屏三语言 startup-smoke 通过。只走既有禁设备 startup-smoke，不启动普通硬件 App；未做手工交互布局验收。
- 冻结发现/目录：`python3 configs/verify_provider_catalogue_transport.py --binary build/swiftpm/out/Products/Debug/BCRProviderService --output ../build/j-main/b/final-catalogues` → `final-catalogues.log` 与 `final-catalogues/report.json`：14 pass/0 fail/0 skip，Mock和显式Debug替身、no CoreMIDI。模拟发现 canonical SHA `cdc82e8afd9dbbc4a795f2f191c3c59fa7bdd8db3f8304ba64ee58879b5c8838` 与冻结E-pre相同；工具完整描述checker通过。四冻结fixture与共享锁无改动；现有共享场景与legacy回归在最终全量中原样运行。

新增用例（全部在 `Tests/BCRAgentCoreTests/DynamicParameterWriteTests.swift`；无移动/改名对应）：
- `testRevocationRejectsLocalRemoteAndHistoryWithoutMutationOrOutput`
- `testUndoAuthorityCallbackRevocationOrRouteChangeCannotCommitOrConsumeHistory`
- `testValueAndDisplayDirectionsAreIndependentAndResetCannotBypassGate`
- `testDefaultRemoteBatchRetainsPerEntryResultsAcrossSynchronousLaterMutation`
- `testDefaultContextKeepsLocalIdentityIndependentOfRemoteRole`
- `testAuthorityRejectionRestoresOnlyCanonicalValueWithoutSendInputOrHistory`
- `testInvalidOrStaleAuthorityCannotCommitRequestedOrActualValue`
- `testAuthorityBatchRejectionDoesNotPartiallyCommitRequestedValues`
- `testSameNameEndpointsKeepOriginAndSendSnapshotAcrossSynchronousReconnect`
- `testTransportEnvelopeRejectsOldRouteAndDoesNotRelabelReentrantBatch`
- `testAuthorityCallbackRevocationPreventsWholeBatchAndSendCallbackCannotLeakLaterDisplay`
- `testContextReplacementRejectsPreviouslyGrantedWriteAndClearsQueuedFeedback`

### 场景、哈希与黄金原件

fixture迁移尚未发生，修前/后均 `546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384`。B 从17pass/3fail/10NA变20pass/0fail/10NA，仅目标3格变化、其余27格状态完全不变。完整逐格表：

| 场景 | 修前 | 修后 |
|---|---|---|
| T01 | pass | pass |
| T02 | pass | pass |
| T03 | not_applicable | not_applicable |
| T04 | pass | pass |
| T05 | pass | pass |
| T06 | pass | pass |
| T07 | not_applicable | not_applicable |
| T08 | not_applicable | not_applicable |
| T09 | not_applicable | not_applicable |
| T10 | not_applicable | not_applicable |
| T11 | not_applicable | not_applicable |
| T12 | pass | pass |
| T13 | not_applicable | not_applicable |
| T14 | pass | pass |
| T15 | pass | pass |
| T16 | not_applicable | not_applicable |
| T17 | not_applicable | not_applicable |
| T18 | fail | pass |
| T19 | pass | pass |
| T20 | pass | pass |
| T21 | not_applicable | not_applicable |
| T22 | pass | pass |
| T23 | pass | pass |
| T24 | pass | pass |
| T25 | pass | pass |
| T26 | pass | pass |
| T27 | fail | pass |
| T28 | pass | pass |
| T29 | pass | pass |
| T30 | fail | pass |

三黄金修前命令：`BCR_G6_CAPTURE_PROVIDER=.../before-provider.json BCR_G6_CAPTURE_REENTRANT=.../before-reentrant.json BCR_G6_CAPTURE_GUI=.../before-gui.json swift test --build-path build/swiftpm --skip-build --filter 'FeedbackPathGoldenTests|FeedbackReentrancyGoldenTests|GUIFeedbackPathGoldenTests'`，原件 `before-golden.log`，最终同环境在最终全量生成after。逐字节比较原件 `comparisons.json`：

| 黄金 | 字节数 | 修前=修后 SHA256 | 结果 |
|---|---:|---|---|
| provider | 386 | `b444b5141a82fcf045ee0f3b2bbb5834ff70fdf1c4ca8557863034743ffccb6c` | bytes_equal=true |
| reentrant | 970 | `d30cf83a2b138fcdcb028da3e03c11dccb6eed84f77ec05bc9175383eac4e6ff` | bytes_equal=true |
| gui | 175 | `3f865a5d2fb7d27145c4967a59ce963cb23ca6bb98d27c2cb4c2b4064895c3b7` | bytes_equal=true |


J-0是先补齐共同产品行为，尚未接入Kit，影子运行方法/步数/差异均不适用；不能将这3格修复称为抽取零差异。J-2及以后需另行记录每步影子证据和重复度。没有合同变更请求、锁变更、推送、tag、Release或交付件重建；远端CI由监督审推后补精确SHA/run ID/耗时。

### J-0 推送事实与 J-2 受管依赖准备补记（2026-11-16）

监督读完整diff/原始全量/三黄金/30格报告后批准，开发B再次status+fetch确认远端未前进，已正常推送`d7b39606e5a3742f9d25abf24260cfdc6abb4a5f`，origin/main=本地HEAD。精确CI `43841996950` created `2026-11-16T09:41:25Z`；Linux成功，checks全部功能检查成功但whole-run门禁失败：获macos-15 runner时间09:46:30（排队305s），09:49:21预算原件为476.3s since creation/171.3s job wall，delivery当时无runner。不能称CI通过、不能据Linux成功提前升锁，不rerun此run、不豁免排队/冷缓存。监督原始job日志为`build/j-main/supervision/b-j0-checks-job.log`，开发B另存只读job API在`build/j-main/b/j2/j0-ci-jobs-readonly.json`。

依监督后续授权，仅做J-2独立准备，尚未提交：现有算法移到单一`configs/managed_git_dependency.py`，不可变DependencyLayout参数隔离目录/marker/锁/env；shared和Kit各薄入口。没有创建/修改真实Kit锁、Package依赖或中性适配/scenario接线。原11项`test_surface_plugins_dependency.py`逐字节保持，前后SHA256=`f9c2045060af6a320ce5b0632c93e490468e15f27d11e5a17f41860b9000908e`；`j2/before-manager.log`与`j2/after-original-manager.log`均11pass。新增`test_managed_git_dependencies.py`13项在两namespace对称覆盖committed-only dirty source、HTTPS/fullSHA、只读offline verify、tracked/untracked/ignored dirty cache、cross marker/foreignHEAD、unmanaged/symlink parent/lock/Git/marker、missingcommit、stage发布rename失败回滚、获取中用户改动、独立lock并发、legacy SOURCE仅获取源与冲突、污染Git环境隔离。`j2/manager-symmetric-final.log`24pass/0fail/0skip（14.839s），`j2/prepare-workflow-all.log`197pass/0fail/0skip（19.094s）；ruff check/format、compileall、diff--check及现有shared offline verify通过。尚未为这部分另跑Swift全量（无Swift/Package变化），J2整块最终必须重跑。

逐字段映射准备在`build/j-main/b/j2-type-map-draft.md`，包含MIDIModels/SurfaceDevice所有字段与新增J0端点、MonitorEvent/ControlState/Effect/queue字段。已按监督修正：递增mappingContextRevision是generation不是内容hash，neutral mappingRevision无内容证据时nil；未知端点sentinel转nil且已知origin可独立保留；suppressed/disconnected的IO前拒绝不捏造TransmissionEvidence。内核文档由K据此归入其受管文档。此时没有影子运行、没有切换、没有J2提交或推送。

J6按键灯只读初查：`HardwareSurfaceControlAdapter.swift:41–48`已为非visualizationOnly按钮声明indicator；`ProviderService.swift:217–247`默认空HardwareMap，显式checked map才有控件；`docs/CONTROL_MAP.md:389–400`说明BCL回读新按钮visualizationOnly=true仅可视化/不回功能LED；`HardwareRoleCandidate.swift:77–81`只在独立unverified候选为两个按钮清visualizationOnly并保留身份/pressMode。缺灯是档案资格/可视化策略，不是共享合同缺字段；无需新合同、不改已发布profile/设备资格，未读个人map。

### J 独立 CI 结构修复（2026-11-16，待监督审推）

原J-0 run `43841996950` 最终 completed/failure：core-linux success、checks唯一失败为whole-run预算、delivery cancelled未运行。终态原件由监督存`build/j-main/supervision/ci-b-j0.json`。未获能确认delivery取消原因的annotation，因此原因未知；本开发B没有取消/重跑该run，不推断取消主体或策略。

监督批准独立结构任务后，仅提交六个CI/测试/说明文件为 `86d7e6f03b319b405da5fa9b085895d4bd975a21` (`ci: share native runner for checks and delivery`)。开工与提交前fetch确认origin/main仍`d7b39606e5a3742f9d25abf24260cfdc6abb4a5f`；结束本地ahead1，未push待监督审。J2四准备文件未stage/未混入提交，仍留工作树；产品Sources、Package、依赖锁、全部原生测试、scene/fixture与既有budget脚本均无本任务变更。

两个原macOS job合并为单一runner上的native阶段→delivery阶段；Linux仍独立。复用checkout/toolchain/受管seed/cache与唯一`swift build --build-tests`，每个平台compile成功即在测试前保存cache。package原调用仅新增既有`--skip-build`以复用刚编译产物，且必须`steps.compile.outcome == success`，绝不允许compile失败时用恢复cache的旧binary配新HEAD元数据。native测试失败仍可尝试delivery，不将测试失败刷绿。所有原GUI/MCP/目录/target/transport/budget/demo检查、输出路径与接受参数保留；四transport仍workers=1串行，之后budget单独、demo单独。

在native/Python/GUI/MCP返回后、delivery之前新增只读PID/comm进程退出门禁。进程未退出、inventory失败/空/格式无效均失败；不读argv、不kill、不重试。此门禁把旧独立runner的进程隔离变成显式证据，package需compile与隔离都成功；下游步骤保前序success条件。两类原artifact照常上传，whole-run300秒脚本、精确边界、冷热/排队均无豁免；仍须新精确SHA run完成后核created→updated，不能据本地验证称外部队列已解决。

只读诊断证据：`build/j-main/b/j2/j0-ci-jobs-readonly.json`、`recent-ci-runs-readonly.json`、`ci-43836809830-jobs.json`与`ci-43834124913-jobs.json`。J0 checks排队305s、实跑171s，旧成功run checks/delivery实跑132/127s和158/122s；移除重复runner请求2→1与重复setup/cache/product编译，未改超时阈值或任何产品断言。

测试对应（原方法均保留，无删除/改名）：`CIJobBudgetTests.test_both_jobs_save_after_compile_before_tests_independently_of_test_success` 将3job计数等价改2个平台，增强每平台compile→cache→tests次序与package复用断言；`test_compilation_does_not_execute_discovery_and_cold_measurement_only_skips_restore` 保两个build-tests/list-skip-build与冷恢复规则，每平台各一restore；`IndependentCIChecksTests.test_timing_sensitive_checks_have_isolated_steps_and_disjoint_outputs` 从job边界改显式阶段/退出门禁边界，增强transports→budget→demo严格次序及compile/isolation/package各success条件，保原不把timed工具塞并发runner、不引needs等待的断言。新增exact command出现恰一次及两个artifact和最终预算仍在的用例；新增CIProcessExitTests五项覆盖所有产品/XCTest、路径空格、格式/空inventory、PID+comm且无argv、ps失败。原301秒失败/300秒边界/queue失败的全部budget功能断言不变。

验证：`python3 -m unittest ...test_ci_process_exit ...test_ci_job_budget ...test_ci_parallel_checks -v` → `j2/ci-targeted-final.log` 18pass/0fail/0skip；Ruby YAML解析两jobs通过（`ci-yaml-parse.log`；本机无Python YAML依赖）；ruff、staged format、diff--check通过。

为排除未提交J2manager对证据的污染，以`git archive d7b3960`导出到自有build目录，再按exact index blob覆盖六个stage文件，在archive自身cwd运行完整纯Python workflow。最终`build/j-main/b/ci-source-d7b3960-index-v3`无manager新文件，`j2/ci-archive-pure-final.log`为190pass/0fail/0skip（9.428s，原184+新CI6项）；`ci-tested-commit-proof.json`证明最终提交六文件SHA逐一等于受测archive，根树外不建clone/worktree。主工作树另测`j2/ci-worktree-final.log`为203pass/0fail/0skip（14.562s，另含未提交manager13项），不混作此CI提交的用例数。

保留初次验证问题：第一archive因父根Git上下文导致git-apply未投影文件，改为exact index blob覆盖；一份从主cwd指定archive测试目录的混合导入日志不作纯commit证据。初始结构断言误把新增package compile-success门禁也计入cache-save数量，原件`ci-worktree-all.log`与`ci-archive-pure-all.log`各1失败保留；修为精确cache-save条件计数，并增加package必需compile成功而不依赖tests成功的断言后上述最终纯190/工作树203全部通过。无失败run重试、无降低预算或放宽产品断言。

本任务无Swift/产品变化，未重复原生813项与场景/黄金；其源码和断言保持J0已核状态，后续J2整块仍须重新全量。CI提交尚未推送，无新run ID/结论；由监督审推后补远端精确SHA全部job与整套耗时。

### J 第二个独立 CI 任务：托管镜像容量与二进制cache隔离（2026-11-16，待审推）

`86d7e6f`已按监督审准再次fetch后正常push，精确run`43845634622` created `2026-11-16T10:05:18Z`。Linux成功，Mac job在监督10:10:50查询时仍无runner，已排队332s，不能满足300秒。开发B只读API原件`j2/ci-86d-runner-pool.json`同时确认labels=macos-15、runner_name=null；GitHub repos/actions/runners返回的是self-hosted列表（本仓为空），不能拿它推断托管池容量。此run未rerun；后来开始执行也不能抹去已超过whole-run预算的事实。

监督批准明确镜像变更后，独立提交 `353f2ea1ffe481d577382c0d76a9b1a843ac514a` (`ci: move native checks to isolated macOS 26 cache`)，4文件30新增/5删除，未push。提交前fetch origin/main=`86d7e6f03b319b405da5fa9b085895d4bd975a21`，结束ahead1。工作树J2改动未stage：特别workflow内Kit seed/hash/ensure改动只留工作树，索引只应用由HEAD产生的macOS26/cache差分；没有混入Kit锁或Package、产品、manager准备。

唯一native job改标准Arm64 macos-26；保存key、恢复精确key和恢复prefix三处都含镜像label+Swift toolchain标识，阻止旧SDK的macos-15二进制cache复用。Git对象seedcache仍跨镜像，不加无关平台限制。全部原检查/验收argv、300秒含queue/冷暖政策、Package .v14和universal triple14.0均不动。C的独立证据为a295c998、run43843349591，macos-26获runner在创建4秒后，整265秒成功；仅支持选择该已验证镜像，不保证B下一次queue一定短。官方镜像表来源：[GitHub runner-images README](https://github.com/actions/runner-images/blob/main/README.md)列两者均标准Arm64，无larger-runner选项。这里只改变测试环境，不新增macOS14实机运行资格。

原结构测试方法保留，只把expected macos label等价换26；新增`CIJobBudgetTests.test_native_binary_cache_is_scoped_to_selected_runner_image`明确三处key/prefix隔离、cold开关与compile门禁仍在。第一次新测试把key/restore-prefix/save三处误计为2，失败原件`j2/ci26-archive-pure-all.log`保留；修正新期望为实际三处，未改budget或产品断言。

验证：19个CI目标用例全部通过(`j2/ci26-targeted.log`)；Ruby YAML解析通过，staged format/diff-check通过。再次git archive HEAD+exact index四blob到自有`build/j-main/b/ci26-source-86d7e6f-index-v2`，在该archive cwd完整纯Python验证 `j2/ci26-archive-pure-final.log` **191pass/0fail/0skip，8.494秒**（原190+此任务新1），无未提交Kit锁/manager。`ci26-tested-commit-proof.json`逐文件SHA证明受测四文件等于最终提交。此CI任务无产品/Swift变更，不重跑旧失败CI、不发空提交。精确新SHA的远端结论及created→updated仍待监督审推后实际核，若新镜像仍预算失败，不再盲调标签或豁免。

### J 最后集中 CI 冷关键路径返修（2026-11-16，待监督审推）

`353f2ea`已审准正常推送，精确run `43847535095` completed/failure，created10:17:40Z→updated10:24:25Z为405秒。Linuxsuccess，Mac10:17:44开始，排队仅4秒；所有功能/进程退出/打包/transport检查均success，唯一失败为whole-run预算。原件`j2/ci-353-status.json`及监督`build/j-main/supervision/b-image-failed.log`。native cold compile132s、裸domain metadata22s、Python/native69s、GUIbuild13s、smoke16s、MCP28s，native结束约309s，串接delivery再增85s。不能把后续warm结果当cold结构已达标，不rerun此失败run。

监督批准最后一次有证据的集中结构返修，提交 `df79382a3173fd6d4b86c1804743eda8d442bac5` (`ci: parallelize cold native preparation and delivery`)，14文件398新增/118删除，未push。提交前fetch确认origin/main=HEAD起点`353f2ea1ffe481d577382c0d76a9b1a843ac514a`。工作树J2产品/锁/manager/mapping未混入索引；workflow只stage独立CI模板，macos_workflow和domain checker及runner fixture仅stage CI差分，不含Kit import/ensure/规则。最后本地未推提交的索引导出首次误把既有ci_parallel_checks可执行位写成0644，在交审/推送前仅修复自身未推提交回原100755；最终内容与受测archive完全相同。

- native和delivery恢复两个macos-26独立VM并行，无needs，不换label。native完整test graph，delivery只编Provider/Profile两个product。delivery优先读同image/toolchain的历史完整native cache，再fallback本namespace；自身保存delivery namespace，不能覆盖full native。cold_build同时跳3个项目binary恢复和helper恢复，Git对象seed不冒充编译cache。
- 新ci_native_compile仅并行运行`swift build --build-path build/swiftpm --build-tests`与原`tools.native_ui.native_binary`两个DesktopAudit helper的预编译；调用原recipe/source检查，不复制swiftc参数、不运行GUI。两分支都join并分别记录结果。任一失败整个compile阶段失败、不能测试/启动GUI；单分支成功仍可按真实output状态保存该cache。helper cache隔离image/toolchain/两Swift源/native_ui.py recipe/入口自身hash，不恢复不匹配recipe的工具。
- domain metadata在compile结束后、产品执行前，通过同一scratch目录读取dump-package，避免默认`.build`冷重复。CI明确成功compile/两个helper完成/边界success后标记native预编译测试；只有该显式CLI通路的list加--skip-build，默认CLI仍构建，完整真实inventory/每case开始完成恰一次/xunit核对不减。Python与native独立并行结果仍完整保留。
- delivery内四transport串行→独立budget→独立demo，所有旧接受argv、阈值、fixture不变。package始终要求本VMcompile与边界成功才--skip-build，不能给旧cache binary标新HEAD。原两artifact组与三job whole-run300秒含cold/queue gate保留，最终created→updated另核。
- PID/comm门禁补真实MCP exec `BCRTest-<8 lowercase hex>`，仅匹配owned build/mcp-integration路径；精确两个audit helper仅owned build/tools路径。其他工作区/相似前缀/多位/非hex不匹配。仍不读argv、不kill、不重试。

原CI功能测试方法保留，结构断言对应到Linux/native/delivery与每个compile/cache分支，原300/301秒边界/queue/cold失败断言保持。增加NativeCICompilationTests三项（真并行barrier、两分支失败不互藏/输出不伪成功、只调用原helperrecipe不启动GUI），CIProcessExitTests一项（精确owned MCP/helper及负例），ParallelRunnerTests两项（precompiled完整inventory恰一次与缺完成仍失败）；原fake_swift只增受支持list--skip-build形状，原默认list行为/所有断言不减。

验证原件：`j2/last-ci-targeted-final.log`34pass；`git archive 353f2ea`+exact index14blob导出、自身cwd纯Python全量`j2/last-ci-archive-pure-all.log` **197pass/0fail/0skip，9.028秒**（原191+新6），无Kit锁/manager新文件。`last-ci-tested-commit-proof.json`逐文件SHA与文件mode证明受测内容=最终提交。Ruby YAML三个job解析、ruff/staged format/diff-check通过。首次新增测试因recipe在hash两处另有run一处的计数期望及旧fake Swift尚不认--skip-build各一失败，`last-ci-targeted.log`保留；按真实recipe次数与增加准确新fixture调用形状修正，未放宽产品断言。

本机另外实际运行ci_native_compile（工作树含未提交J2，不混作纯CI提交的产品证据）：原helpers缓存0.041s、native增量编译2.670s，两branch return0、ran_products=false，`j2/last-ci-local-precompile.log`和build/ci-verification/compile/timing.json。这不是cold测量，也不是远端300秒通过证明。尚无该新提交CI，须监督审推、精确新run实测；显式cold dispatch须监督当次裁定，本开发不自行触发。若最后结构仍超预算，停止本轮CI优化、不签收此项，不再盲调或豁免。

### 最后 CI 冷暖精确验收补记（2026-11-16）

监督审查`df79382a3173fd6d4b86c1804743eda8d442bac5`后，开发B再次fetch确认远端仍353f2ea，正常push main；无rerun/force/tag/Release。正常push run **43859846381** 全三job成功，created `2026-11-16T11:40:41Z` → updated `11:43:43Z`，整 **182秒**，监督原件`supervision/ci-b-last-structure.json`。

监督随后仅一次以同精确DF SHA、不同显式配置`workflow_dispatch cold_build=true`发起 **43861214505**，不是失败run rerun。本开发未自行dispatch。该run三job全成功，`11:50:14Z`→`11:54:21Z`整 **247秒**，原件`supervision/ci-b-cold.json`；这才闭合本次冷暖统一300秒证据。冷测期间没有推新main。旧J0/mac15及353 cold串行超预算三失败保留，不被本次结果覆盖。

实际API逐step核四个restore均skipped：checks项目SwiftPM、checks matching audit helpers、core-linux portable SwiftPM、delivery SwiftPM，`j2/ci-cold-restore-proof.json`。冷compile输出实际数值：native **132.885秒**、audit-helpers **19.412秒**，两分支returncode0且ran_products=false，日志摘录`j2/ci-cold-compile-rows.log`，完整run日志`j2/ci-cold-full.log`。对应run原生artifact日志位于`build/ci-verification/compile/native.log`与`audit-helpers.log`，helper与native同时起、join后才执行检查，三个whole-run live gate都明确met/no exemption。没有用cache状态诊断取代whole-run完成墙钟。

## J-2 完整采用：中性设备值合同与符合性（2026-11-16）

开发B唯一写入。任务起点产品`d7b39606e5a3742f9d25abf24260cfdc6abb4a5f`已推；期间独立CI任务`86d7e6f`、`353f2ea`、`df79382`分别如上审查/测试/正常推送，未混J2准备。J2最终开工/提交前fetch，起点HEAD=origin/main=`df79382a3173fd6d4b86c1804743eda8d442bac5`。完整提交 **`6ac03bce39db16c5032c642965b00388c9a909ca`** (`refactor(surface): adopt neutral controller contracts and conformance`)，32文件2364新增/328删除，提交后工作树干净。监督已读完整diff/最终原件并批准正常push，开发B正在核推送精确CI；推送/CI事实另追加，不把CI结构的df结果冒充本产品提交通过。

最终共享锁`12ba0edbc1f2c46eea5311f9b8f982d563c55b75`，Kernel锁 **`655f443abb2a3977e6c30deb1fe6d20a97d47191`**，两者HTTPS/完整40SHA、远端提交可达且上游精确CI成功后才采用。Kernel从0bd→a52纯docs→655 test-support reason:nil编码修复；655生产Contracts blob与a52逐字节相同，未改冻结schema/fixture。B先前向监督报告required-nullable reason被自动Codable省略的问题，由K修供应方，不在宿主复制绕过；primary JSON reporter保原显式null完整shape。

### 采用边界与设备知识

已切的是Kit ScenarioCatalog/ScenarioAction/AssertionEvaluator与production SurfaceDeviceContracts中性事实/效果形状。primary只以typed action驱动设备测试适配，原native协议/调用和字典细节留在private RegressionInstance内；旧字典入口/旧regressionExpect只作独立native reference oracle。数据/断言/trace schema/validators从受管Kit取，7个迁移文件全部与旧SurfacePlugins832字节相同，原fixture SHA仍`546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384`。`final-migration-hashes.json`逐件记录。旧30场景/78数据步不改，B依旧20pass/0fail/10NA，T25含一个协议NA step，未把NA涂绿。

产品只依赖SurfaceDeviceContracts，Conformance仅测试target；检查器增加故意生产依赖/import Conformance的负例。中性输入端口只有output-only observe，只有原可信transport/simulator实际accepted路径产生事件；没有新增接受任意hardware来源值的RPC/Session入口。默认simulation目录和冻结工具/schema/错误形状不变。

逐字段映射/新设备要求/影子边界在 **`BCR2000Dev/docs/CONTROL_SURFACE_KIT.md`**。物理actuation role与旧逻辑facet分离：顶排跨group共享旋转role，按下另role；既有group-qualified published control_id/业务binding/display target不改。中性context声明已知interpretation facet，但实际hardware group无证据时明确unknown，不从GUI组猜；sim仅取原model已知上下文。capabilities按physical role union input/display kinds，group不是protocol mode（保单MIDI-1 mode）；Effect的target保持逻辑facet、affectedElements为physical role。108是逻辑角色数，不是物理元件数。

relative delta观察使用`.input.relative-delta`，不当绝对position；missing position不从默认/发送/旧cache补。capability内容ID包含影响声明的device input-mode，不含业务参数值或binding代次。按钮只在原捕获map明确momentary时产生press/release；pulse/nil仅absolute+flag signal态与`.input.signal-state`，零值不伪称物理release/hold。原始wire数值、地址、组/学习/预设/事务、相对编码、native安全策略留适配层，无业务参数第二存储。

通用stdlib/Git物化算法只有一份managed_git_dependency，两个不可变layout/薄入口各自隔离锁/marker/env/目录；原11项manager测试文件逐字节不变SHA f9c2045060af6a320ce5b0632c93e490468e15f27d11e5a17f41860b9000908e。新增13项双namespace破坏性负例/并发/atomic rollback/source-only测试。编译始终build/seed受管干净目录，不直接用开发检出。Package verify只读不联网；workflow/setup/package先ensure两供应方。manifest记录Kernel remote/full revision/managed_clean/实际contracts+conformance采用，runtime生命周期/绑定/调度owner明确native-host。

### 影子方法、真实数字与返修

每个适用场景创建两个完全独立Session/device/clock/identity owner，一边旧native字典、一边typed action进同设备适配。原生MIDI/relative raw不重编码。每步完整before/after所有metrics比较；原assertion与Kit evaluator双验，且每个legacy accepted-input事实到每个中性字段独立检查。ShadowComparator比较全部decision/context/endpoint/queue/撤销/observations/feedback/transmissions/完整opaque原生monitor+API+真实transport+preset帧。旧epoch/writer结果不归一/不省字段；两owner各用确定但逐次不同的journal/epoch工厂，prod默认UUID/调用次数不改、无remote注入入口。principal用既有0600受信加载固定非credential fixture IDs；真实Bearer随机值不落日志。

最终committed raw=`j2/committed-shadow/j2-independent-shadow.json`，实际 **20场景对、23owner对、44动作对、88owner执行、52状态比对、55原/新断言、0差异**，不再把20场景对误标owner对。inactive owner也比较完整前后状态。`committed-proof.json`与监督独立proof核所有52条native==typed+所有before/after metrics相同；T12旧hardware队列真正2项撤销。

首轮正式审查发现两个“比较自身也会错”的证据bug，均先加确定红例再修：`shadow-observer-red.log` T12两个pending却revoked0（新Mock同bytes错误消费旧hardware）；改完整source/endpoint/context/origin/bytes身份匹配真实消费，新queue留原scope。满bounded journal成功写条数不增被误判拒绝；改原Journal.observe append成功事实累计，不从有界保留数反推。2例红→绿`shadow-observer-green3.log`，没放宽Comparator或原断言。第一次补字段转注误位/漏位的compile/shape错误在green/green2原件保留。

同轮预审也纠正relative观察歧义、capability内容身份、physical role/facet、hardware组未知与pressMode未知；独立字段断言曾抓到新捕获pressMode没转入native monitor，`press-mode-final-full.log`保留该新证据失败，修producer实际转注而不改期望。最终全量原fixture默认momentary行为不变。完整修正只在host adapter，不在Kernel加入设备分支。

### J-0 来源/过代IO补修（不是抽取零差异成果）

监督在J2代码复审确认旧send同步回调换source/map会把实际hardware结果记成新source/control，旧accepted IO还会晚填新route echo；正常同hardware换route也会保旧echo。明确裁定修：发送前捕获source/control/origin/endpoint/context；结果留原scope，只有当前source+route+binding仍同才记当前echo。route本地清recentFeedback、absolute reference、increment/trigger tracking，无包、保参数/map/learning/actual-feedback权威。legacy controls历史lastInput/output/direction保留，不能作为new-context fresh观察。

三例真实产品red=`source-epoch-red.log`（3tests/8断言失败），修后`source-epoch-green.log`全过。曾扩大清controls历史字段触发旧BehaviorTraceTests.testWriteReconnect 13814→13779bytes，`shadow-rework-full.log`/run-vntqck3g保留；按监督裁定收窄而非改fixture/断言，原byte trace恢复。

失败路径同样补齐：旧scope send throw不得写新connection.lastError/new scheduler.cooldown，failed flush只有原source/route/binding/queue generation还在才能重排旧batch。旧failure仍原scope可见，不记新连接。新增同步换route后throw对照`source-failed-epoch-red.log` 1例6断言失败；修后`source-failed-epoch-green.log`4例全过，验证新route可立即正常刷新而不受旧30s冷却/队列污染。无新增生命周期发送、不改变G6顺序。以上是监督批准的归属/失效关闭修复，不混称Kernel行为重构零差异。

### 全量、冻结、黄金与测试对应

起点最终J0为813total=812pass+1旧skip，命令/原件上节完整保留；本块新增16 native与16 Python，旧方法无删除/改名/断言削弱。primary原方法名保留，仅从原dict/evaluator转Kit typed/evaluator；旧oracle在独立shadow继续逐条双验。原runner mock只补必须Kit dependency mock（旧6fail1error均缺temp Kit锁，shadow-python-all.log），原所有失败/缺例/超时断言不变，新增Kit获取失败阻止Swift用例。

- 最终Kernel655、提交前命令为`BCR_J2_SHADOW_ROOT=.../final-shadow BCR_H10_REPORT_ROOT=.../final-scenarios BCR_G6_CAPTURE_* = .../final-*.json python3 configs/macos_workflow.py test`，`final-full.log`/run-z8kdfgnr：829total、828pass、0fail、1原实机skip；原生13.4s。
- 提交后clean HEAD **6ac03bc** 同全量（输出committed-*）再次验证：`committed-full.log`/native **run-rz7yy2q8**，**829total=828pass+1旧skip、0fail**，五包Plugin12/Core383/Console314/ProviderDomain38/ProviderAdapter82（后者含旧skip），原生7.6s/18workers。`committed-scenarios` host_revision精确6ac、20/0/10；schema与conformance均pass/55assertions。
- `python3 -m unittest discover -s Tests/BuildWorkflowTests -v` → `committed-python.log` **213pass/0fail/0skip，15.093s**；`PYTHONPATH=Clients/Python python3 -m unittest discover -s Clients/Python/tests -v` → `committed-python-client.log` **6pass/0fail/0skip，3.055s**。
- `check_domain_boundaries.py`15 module allowlists/16边界通过；`check_portable_targets.py`17 target图通过（本机不是Linux执行，远端另核）；`validate_repo_commands.py .`3 Configs/10 variants通过。modified Python ruff/staged format/compileall/diff-check通过。全树ruff另有两个起点原有未改问题（fake_native_xctest.py unused os；verify_hardware_surface_transport.py原lambda），preexisting-ruff-proof.json确认与HEAD字节同；不擅改范围、不把全树lint冒称绿。一次将jsonc误传ruff的工具输入错误原件保留wrong-json-input，改正确Python清单后通过。
- GUI实际build/签名/链接通过、原禁设备三语言1200×760离屏startup-smoke通过：final-gui-build.log/final-gui-smoke.log，不声称手工交互/实机。
- 最终同代码真实进程`verify_provider_catalogue_transport.py --binary .../Debug/BCRProviderService --output .../final-catalogues`：**14pass/0fail/0skip**，无CoreMIDI、只有Mock/显式Debug替身。模拟发现canonical冻结SHA `cdc82e8afd9dbbc4a795f2f191c3c59fa7bdd8db3f8304ba64ee58879b5c8838`不变，完整目录checker通过。四已发布fixture/1.0工具与Source SDK语义无改。
- 三G6 committed-{provider,reentrant,gui}.json分别 **386/970/175bytes**，与J0前原件逐字节相同：b444b5141a82fcf045ee0f3b2bbb5834ff70fdf1c4ca8557863034743ffccb6c / d30cf83a2b138fcdcb028da3e03c11dccb6eed84f77ec05bc9175383eac4e6ff / 3f865a5d2fb7d27145c4967a59ce963cb23ca6bb98d27c2cb4c2b4064895c3b7。原write-reconnect及其余behavior trace断言全部原样通过。final-proof.json/committed-proof.json与7迁移哈希逐项可核。

新增native16项（原有方法不移动/改名）：
- `Tests/BCRAgentCoreTests/NeutralSurfaceProjectionTests.swift::testInjectedJournalGenerationChangesOnResetAndRejectsOldGeneration`
- `Tests/BCRAgentCoreTests/NeutralSurfaceProjectionTests.swift::testSessionRouteUsesInjectedFreshGenerationsAndNeutralPortOnlyObservesAcceptedInput`
- `Tests/BCRAgentCoreTests/NeutralSurfaceProjectionTests.swift::testRelativeWireKnowledgeStaysAdapterAndUnknownIdentityIsNotInvented`
- `Tests/BCRAgentCoreTests/NeutralSurfaceProjectionTests.swift::testCapabilityContentIdentityIncludesInputInterpretationButNotBusinessValues`
- `Tests/BCRAgentCoreTests/NeutralSurfaceProjectionTests.swift::testPhysicalRolesStayStableAcrossGroupsWhileFacetsAndDisplayTargetsRemainDistinct`
- `Tests/BCRAgentCoreTests/NeutralSurfaceProjectionTests.swift::testOnlyDeclaredMomentaryButtonsProducePhysicalPressAndReleaseEdges`
- `Tests/BCRAgentCoreTests/NeutralSurfaceProjectionTests.swift::testSuppressionHasNoTransmissionEvidenceAndOutputCanNeverBecomeObservation`
- `Tests/BCRAgentCoreTests/TransportEpochEvidenceTests.swift::testSynchronousSourceChangeCannotRelabelActualHardwareSendOrItsOriginalControl`
- `Tests/BCRAgentCoreTests/TransportEpochEvidenceTests.swift::testInFlightOldRouteAcceptanceCannotRepopulateNewEpochEchoCacheOrConsumeFreshInput`
- `Tests/BCRAgentCoreTests/TransportEpochEvidenceTests.swift::testOldQueuedFailureCannotSetNewRouteErrorCooldownOrReenqueueOldItems`
- `Tests/BCRAgentCoreTests/TransportEpochEvidenceTests.swift::testPreviouslyAcceptedEchoIsClearedOnRouteChangeAndDisconnectReconnectWithoutSending`
- `Tests/BCRProviderAdapterTests/NeutralEpochInjectionTests.swift::testSimulationEpochFactoryIsUsedOnContextResetAndDefaultRemainsUUID`
- `Tests/BCRProviderAdapterTests/NeutralEpochInjectionTests.swift::testHardwareEpochFactoryRechecksOriginalExpectedAfterRouteChange`
- `Tests/BCRAgentConsoleTests/ControllerRegressionExecutorTests.swift::testIndependentNativeAndTypedOwnersMatchEveryApplicableScenarioStep`
- `Tests/BCRAgentConsoleTests/ControllerRegressionExecutorTests.swift::testRouteReplacementRevokesOldHardwareItemsDespiteSameBytesFromMock`
- `Tests/BCRAgentConsoleTests/ControllerRegressionExecutorTests.swift::testSuccessfulWriteDecisionSurvivesFullBoundedJournal`

新增Python16项：test_managed_git_dependencies.py的13个对称namespace用例（逐名见manager-symmetric-final.log），BuildSettingsTests.test_kit_dependency_failure_stops_before_starting_swift，以及LayerBoundaryTests.test_kernel_conformance_target_cannot_become_a_production_dependency / ImportSyntaxBoundaryTests.test_kernel_conformance_import_is_test_only_even_without_a_manifest_edge。新trace/metadata用例不以skip/xfail隐藏差异。

### 方案同口径余量与停点

计量原件`remaining-inventory-final.json`取本次已提交Git blobs，与开工02f3b07及方案列同文件/物理行方法（注释/空行保留，组有交叉不可相加）；新projection单列，不把桥接增加行数算“减少重复”。与所记C Git对象比整文件相同仍0，连续>=4行literal仅binding6行、其余0，这不是语义等价百分比：

| 方案组 | B开工行 | B结束行 | 对C相同连续代码行 |
|---|---:|---:|---:|
| neutral_device | 455 | 470 | 0 |
| binding_context | 719 | 719 | 6 |
| connection_session | 1059 | 1395 | 0 |
| feedback | 954 | 978 | 0 |

Kernel最终Sources物理行：Contracts357、Conformance373、Binding/Connection/Feedback占位各7，共751；B生产直接使用Contracts target（357行编译源），Conformance373仅测试，后者依赖占位21行不代表行为算法复用。B新中性projection176行设备知识。这里只量模块编译源/同口径库存，不伪造逐行runtime覆盖率或把共同概念当克隆代码。J3/J4 native流程仍在宿主，余量明确保留；本轮停 **J2 B已切完整块**，不启动J3/J4半块。场景数据迁出与共同格式/断言真实复用，旧oracle仅验证保留。

不连接实机、不运行opt-in实机、不改预设/个人map/资格/硬件验收文档、不写Root Git/ARCHITECTURE、无tag/Release。没有为过影子放宽安全/比较/冻结语义。J7独立审查与J8正式交付由监督后续安排，本开发不自行打包/改INDEX/Pipe。需要等待本精确产品提交CI成功后，C才能正式切换；这不要求Pipe立即采用。

J2交接小勘误：新增Kit failure用例所属class为`BuildConfigurationTests`（上文误写BuildSettingsTests），方法仍`test_kit_dependency_failure_stops_before_starting_swift`，命令输出213与覆盖不变。

J2推送事实：监督审查完整6ac提交、committed raw/829/213/6/原G6后授权，开发B再次status+fetch确认远端未前进，正常push `6ac03bce39db16c5032c642965b00388c9a909ca`；HEAD=origin/main=6ac，树干净，未force/tag/Release。精确产品CI **43870735261** created `2026-11-16T12:54:04Z`，首核in_progress；最终结论/三job/整套耗时继续追踪，不提前称该产品SHA CI绿。C在此绿前不能正式切换。

### J-2 精确产品 CI 与最终冻结（2026-11-16）

**`6ac03bce39db16c5032c642965b00388c9a909ca` 精确CI `43870735261` completed/success。** core-linux、checks、delivery全部success，created `2026-11-16T12:54:04Z` → updated `12:59:00Z`，整套 **296秒**（含queue/setup/cache/post-job），≤300，未rerun、未豁免冷或队列、未删或放宽断言。实际job wall分别checks292秒、core-linux159秒、delivery180秒；只作诊断，不替代整套296秒。

API原件`j2/product-ci-status.json`、归纳`product-ci-final-summary.json`、watch原件`product-ci-watch.log`；监督独立原件`build/j-main/supervision/ci-b-j2.json`。capacity annotation仅说明托管arm64容量可能排队，本run实际三job均在创建3秒后开始；不据警告捏造失败/豁免。296接近上限也是实际合格结果，按监督裁定本轮不再调CI。

最终HEAD=origin/main=6ac、ahead/behind0、工作树干净，Kernel655f443/shared12ba0ed完整远端锁。B J2本阶段正式切换完成，C正式切顺序门已释放（仍须它自己的零差异/审查/全量/推CI）。本开发冻结B源码、结束本轮主线，不启动J3/J4、不自行打包/登记INDEX/写Pipe；J7/J8由监督后续安排。实机资格、tag/Release与消费方F固定版本均未变。

## J7 独审第一轮集中修复：显示事务回执/投影撤销/当前core提交（2026-11-16）

读`build/j-main/audit/b-notes.md`的J-AUDIT-01a/01b/02。起点HEAD=origin/main=`6ac03bce39db16c5032c642965b00388c9a909ca`，开工/提交前status+fetch无远端前进。按监督先最小方案、旧SHA真实红，再修完整同一包，未开始J3/4或交付。提交 **`6c0f9bfe16a2e91332a3ce52cd10e3bb43d52344`** `fix(surface): scope synchronous display receipts and commits`，6文件479新增/29删除（317行为14项测试，30行为语义说明），提交后树干净/ahead1。本节记本地精确对象，后续推送CI另附；不拿旧6ac CI替代。

### 原缺陷与旧6ac真实红

产品源码保持旧6ac时只增加新测试，`j7/old-6ac-red.log`实际10tests/15失败断言；同scope正常失败回滚和已有nested same-control成功对照通过。确定复现：

- display发送回调换route再throw，无条件`engine=previous`复活旧echo32；切Mock再throw恢复旧hardware map和echoWindow0.18；新配置param77被回写成nil、新business value99被盖回0。
- 少量unrelated nested成功阻止own失败overlay64回退32；failed monitor回调内310个成功输出挤掉原failed后，外层竟不throw、unaccepted64停留。
- hardware adapter持whole next跨IO，硬件input已提交71与input_sequence1被外层回写变空/0，input event丢失；monitor nested55成功被outer64覆盖且少一个feedback event；send内另control55亦丢失。

本块没有删除、改名、放宽任何旧测试/fixture。旧bug实质红不混后续新增测试编译问题；`scoped-edge-green.log`曾因新测试nonthrow callback内XCTAssertThrowsError推断throw而编译失败，改新测试显式do/catch后green2通过，未改产品以匹配错误期望。

### 修复和真实完成边界

`setHardwareDisplayFeedback`不再保存/回写whole engine，Engine仅保该control overlay与生成投影的窄undo；每次display（包括同值）有owning revision。失败只撤销仍属该请求的overlay，同scope且投影未被新事实触动才恢复其旧投影；换source/route/config不能回放旧projection/echo/absolute tracking/参数/映射，不触碰nested新owner。无补偿发送。

本次私有FeedbackReceipt显式穿perform/transmit，只收自身direct sends，不继承普通nested输出，也不靠全局bounded monitor留存数。真实transport结果在device.send返回后归一，canonical accepted hook在log/monitor/journal/UI callback之前执行。由此monitor中nested是outer64 receipt→nested55，两条accepted保持实际顺序、最终55；硬件input在send中同步提交后，outer只在current canonical core追加，不回写旧候选。writer与CAS/预算只在原admission处检查/消费一次；同epoch完成沿原trusted writer、完成时monotonic和已消费CAS追加当前core，保所有中间input_sequence/journal事实。

监督明确裁定两窄边缘：I/O已accepted但epoch变化，或send内同control/kind更晚请求已成功supersede旧completion，外层均用既有 **delivery_failed** 表示事务未完整记录/完成，输出可能已发生；绝不返回stale（那保证未执行）、不向新epoch写旧accepted event、不覆盖nested55、不回旧core、不自动重发、不新code/Schema。同property ordinal只存操作顺序而不存值/第二authority，且只在更新操作确实完成后才压旧completion；更新失败不能压旧成功。原sent transport事实照留。此为旧错误重入行为的修正，非“所有显示失败都保证零IO”。正常无重入及旧published/G6行为不变。文档`docs/controller-write-boundaries.md`同步明确。

### 新测试14项（无旧方法移动/改名）

全部在`Tests/BCRProviderAdapterTests/DisplayTransactionReentrancyTests.swift`：
- `testSameScopeFailureRestoresOnlyUnacceptedDisplay`
- `testRouteChangeFailureCannotRestoreOldEcho`
- `testSourceChangeFailureCannotRestoreHardwareEngineIntoMock`
- `testConfigurationAndValueReentrancySurviveFailedDisplay`
- `testNestedUnrelatedSuccessDoesNotPreventOwnFailureRollback`
- `testFailedReceiptCannotBeEvictedByNestedMonitorTraffic`
- `testNestedSameControlDisplayKeepsNewOwnershipAfterOuterFailure`
- `testHardwareInputCommittedDuringDisplayIsNotLost`
- `testNestedFeedbackFromMonitorKeepsNewestCanonicalValueAndBothEvents`
- `testNestedOtherControlFeedbackDuringSendIsNotLost`
- `testNewSameValueDisplayOwnsProjectionDespiteOuterFailure`
- `testAcceptedOldEpochOutputFailsTransactionWithoutNewEpochFeedback`
- `testNewerSameControlSuccessDuringSendSupersedesOldCompletionWithoutStale`
- `testNewerFailedDisplayDoesNotSuppressOlderSuccessfulCompletion`

前10项真实旧6ac红后，`receipt-first-green.log`10/0；加监督指定same-value ownership、cross-epoch accepted、same-target newer-success supersede、newer-failure不压旧成功四个对照后，`scoped-edge-green2.log` **14新+原G6重入1 =15tests/0fail**。

### 最终完整验证与原件

所有路径只Fake/Mock，无真实设备或opt-in实机，硬件map/预设/资格/验收文档/冻结schema及场景文件不改；Kernel655f443/shared12ba0ed锁不变。

- 起点6ac全量原件`j2/committed-full.log`829total=828pass+1旧skip；213Python+6client，见上一J2节。
- 修后`BCR_J2_SHADOW_ROOT=.../j7/shadow BCR_H10_REPORT_ROOT=.../j7/scenarios BCR_G6_CAPTURE_* =.../j7/{provider,reentrant,gui}.json python3 configs/macos_workflow.py test` → `j7/full.log`/native **run-9q3sxu9y**：843total=842pass+1旧实机skip/0fail，7.5s/18workers。原829全保+新14。
- 提交后clean精确6c再同全量（输出committed-*）：`j7/committed-full.log`/native **run-xq368e6g**：**843total=842pass+1旧skip/0fail**，8.1s，五包Plugin12/Core383/Console314/ProviderDomain38/ProviderAdapter96（后者含1skip）。`commit-identity.json`记录六文件SHA，树干净；新report host_revision精确6c。
- `python3 -m unittest discover -s Tests/BuildWorkflowTests -v` → committed-python.log **213pass/0fail/0skip，15.825s**；`PYTHONPATH=Clients/Python python3 -m unittest discover -s Clients/Python/tests -v` → committed-python-client.log **6pass/0fail/0skip，3.065s**。首轮修后python.log213、python-client6也全绿。
- 受管边界15module/16layer通过、portable graph17target通过（本机不是Linux执行）；staged format0文件需改、diff--check通过。
- 冻目录实际进程`verify_provider_catalogue_transport.py --binary .../Debug/BCRProviderService --output .../j7/catalogues` → catalogues.log **14pass/0fail/0skip**，明确no CoreMIDI、仅Mock/Debug double；模拟发现固定canonical hash `cdc82e8afd9dbbc4a795f2f191c3c59fa7bdd8db3f8304ba64ee58879b5c8838`与冻结相同。
- committed-scenarios **20pass/0fail/10NA**，单步NA仍保；fixture SHA仍546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384，Kit validator55assertions pass。committed-shadow实际20场景对/23owner对/44动作对/88执行/52状态比对/55原新断言/0difference，所有原生/中性完整sample字符串和完整before/after metrics相等。
- 三真正G6 committed-*逐字节与本轮前原件相同：provider386B SHA b444b5141a82fcf045ee0f3b2bbb5834ff70fdf1c4ca8557863034743ffccb6c；reentrant970B d30cf83a2b138fcdcb028da3e03c11dccb6eed84f77ec05bc9175383eac4e6ff；GUI175B 3f865a5d2fb7d27145c4967a59ce963cb23ca6bb98d27c2cb4c2b4064895c3b7。所有旧behavior byte trace断言不改且全过，未更新golden使绿。`j7/committed-proof.json`与full-proof.json可重算。

监督与同一独立lead已只读复审该6c，J-AUDIT-01a/01b/02可关闭、未见新阻塞，批准再次fetch稳定后正常push。此仍是有完整软件证据的集中修复，不扩物理资格。先不自行打包/INDEX/Pipe；推送后的精确CI/whole≤300事实随后追加。

J7修复推送事实补记：监督和同一独立lead复审关闭J-AUDIT-01a/01b/02后授权，开发Bstatus+fetch确认HEAD6c/远端6ac、1/0、树干净。首次SSH push在banner exchange前超时未写ref；仅本次命令改用同一GitHub仓HTTPS与gh credential匿名进程管道正常fetch/push，没有改remote配置/force/凭据落盘。最终HEAD=origin/main=`6c0f9bfe16a2e91332a3ce52cd10e3bb43d52344`、树干净。

精确新CI **43883833591** headSha6c，created `2026-11-16T14:15:30Z`，首核in_progress。没有重跑旧6ac CI或把它冒充修复通过；新三job/whole300秒最终结论由监督接手核。源码冻结，本开发结束turn，不再其他产品/打包/INDEX/Pipe。

## J7 最后一组 CI 测试结构修复：移除literal-loopback逆DNS（2026-11-16）

精确产品`6c0f9bfe` run **43883833591**实际failure，created14:15:30Z→updated14:20:38Z整 **308秒**，功能全部通过、checks唯一失败为300秒预算，delivery165秒/Linux154秒success。完整原件保存`build/j-main/b/j7-ci/original-run.json`/`.log`与`original-native-artifact/`、`original-delivery-artifact/`；不rerun、不改已审产品或300秒门。

经原artifact而非猜测核算：`ci-verification/tests/timing.json`明确Python30.690秒与native134.346秒已经并行，native真list--skip-build，无重复编译；843cases、14batches、3workers，body合171.534秒。唯一重尾Console batch124.827秒，其中primary ControllerRegression37.115秒、independent shadow75.140秒，共112.255秒；T24分别调用response_drop一次和两owner各一次。code `Tests/H10Support/response_drop.py:46`直接ThreadingHTTPServer，而stdlib HTTPServer.server_bind调用socket.getfqdn(127.0.0.1)，触发三个不必要的逆DNS等待。时间线`original-timeline-summary.json`保存实际数值。compile100.574秒、helpers0.078秒；134测试不是Python串行或逐例重复build。Root按此证据只批准最后test-only绑定小修，不加更多job/worker/阈值。

完整本地commit **`90406d483c5913f051a35356c692c534823d8712`**，`test(ci): avoid reverse DNS in literal loopback proxy`，2文件86新增/1删除。仅ThreadingHTTPServer子类覆盖server_bind为同一TCPServer.bind，再保localhost/server_port，复用同仓既有loopback模式；真实HTTP、同SDK/start_agent、upstream先成功才丢下游回复、3秒timeout、关连接/请求计数/无重发逻辑及所有旧assert全部原样。Sources/Package/configs/workflow字节diff为空，产品6c代码不变、三job和真实时间隔离完全不动。

新测试`ResponseDropLoopbackTests.test_literal_loopback_never_queries_dns_and_executes_upstream_tool_only_once`真实启动本进程loopback upstream、执行原helper+实际受管SDK，通过匿名stdin传随机credential并断言输出无泄漏；child强制socket.getfqdn抛异常，无实际35秒sleep。旧helper `dns-forbidden-old-red.log`1FAIL traceback直入HTTPServer.server_bind→getfqdn；修后`dns-forbidden-new-green.log`1pass(1.076秒)，实际upstream/tool/method/slot/Authorization正确且upstream_successes=proxy_requests=sdk_request_count=1、client_code=transport_unknown。没有把任意报错代替真实工具成功后失回复。

修后完整`j7-ci/full.log`/native **run-kvg0prjc**：**843total=842pass+1旧skip/0fail**，12.5秒/18workers，原829+J7已审14全部不改；Python `python.log` **214pass/0fail/0skip，22.600秒**（原213+新DNS1）、client6pass(3.053秒)。场景20pass/10NA、fixture546f原bytes；shadow52状态/55assertions零差异、所有before/after和native/typed sample全同；G6三真正raw与6c之前386/970/175bytes/SHA全部精确相同，`local-after-proof.json`。旧behavior trace断言全保且过；boundary15/16、portable17target通过，ruff/staged format/diff-check过。

`commit-identity.json`存parent6c、clean树、两受测blob SHA与product_source_diff为空，证明受测代码与904提交一致，不再无因重复全量。Root和独立lead亲读精确两文件/红绿/全量/原raw，已闭合并授权再次fetch稳定后normal push904。性能削减只作因果推断，实际whole是否≤300仍必须看904新精确CI；不拿本机DNS快/新run暖cache宣称旧308合格，不重跑旧失败run。

## J8 最终B发布库存/包外验收（2026-11-16）

最终904 CI43887161644三job success、14:34:36Z→14:37:05Z整149秒；旧6c/43883833591功能pass但预算308failure保留，无rerun。J7独审关闭、四供应仓远端绿后，监督明确放行B先publisher/C后避免INDEX并发。B已按H同Release配置只读F冻结hardware-map，新建`deliveries/bcr2000-surface-1.3-90406d4`并原子登记INDEX；publisher exit0/89files/dirtyfalse，source904=origin/ahead0behind0/physqualfalse，Kernel655 managed_clean。之后已释放C，B不再写INDEX。

**正式完整交接与F/H全部可见行为清单：`reports/J_B_DELIVERY.md`**，含G/H/另一电脑GUI history/scenes/color/macros/l10n/capture、postH capture互读/保护文件/只读probe/包装来源检查、J0/IO修复/Kernel采用、CI-only区别与J6未完成边界，不只列J改动。行为祖先关系JSON与F/H完整Gitlog/stat均有原件。

主manifest SHA `de618ec93cc5b497b9024147c6b5a1d5ffced4e124e2a51a20f1545c4070502b`；surface manifest `b31614b7cca4a561bd20f8d0e6ccd3d311028c44d7182409da5a23ce0ddcdff5`。89/89主files hash逐项过，runtime SDK无测试包/TEST-ONLY分离；package-proof.json记全部hash。F/H硬件map与simulation control-contract bytes均同，静态hardware mapping536dde29ef12189d/accepts_input=false/candidate不升级资格。

已读安全outside_verify原件（实际在BCR2000Dev/build/h/ci-frame，不是workspace根build/h），从/private/tmp只运行包内simulation与hardware静态describe/candidate offline：总driver exit0，四冻结fixture88P/0F/197兼容S，目录simulation actual28/适用冻结21全hash同，diagnostics capture0/verify0，targets0/budget0/demo4P0F0S cleanup0。随后包内checker--help确认--robot，另起包内Release --robot-sim只读补全：actual38/**全部25冻结descriptor全同**/13增项，exit0；两driver逐证据文件检查随机Bearer未泄露，凭据仅匿名stdin/FD。

原件：根`build/j-main/b/j8/{publisher.log,outside.log,robot-catalogue.log,package-proof.json}`；`/private/tmp/bcr-j8-outside-90406d4/summary.json`及checker/report/capture/verify；`/private/tmp/bcr-j8-robot-catalogue-90406d4/report.json`。无真实MIDI/实体执行器、不运行Release fake作为实体资格、不改原交付/设备map/预设/资格，不tag/Release、不写Pipe。最终源码冻结clean904，包构建没有改源码；不再重复full测试或调CI。

## J-MAIN 后续 J3 起点与形状输入（2026-11-16）

按监督继续J3-J8，先不改产品。开工status+fetch确认B HEAD=origin/main=`90406d483c5913f051a35356c692c534823d8712`且clean，SP12ba/Kit655双锁不变。本次重新实跑起点，不借上一轮报告：`build/j-main-cont/b/baseline/ledger.json`保存完整argv/显式env/exit/耗时；Swift `python3 configs/macos_workflow.py test`为843总=842通过/0失败/1旧实机opt-in跳过（五包12/383/314/38/96、run-t9nd77zb、11.2s）；Python工作流214通过/0失败/0跳过（16.247s），Python client6通过/0失败/0跳过（3.074s）。静态模块/portable graph/命令/diff检查全exit0（本机不是Linux执行）。源码/锁SHA见source-identity.json。

同次原场景20P/10NA/0F、fixture SHA仍546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384；J2独立native/typed baseline仍20scene/23owner pair、44action pair/88执行、52sample/55expect/0diff，明确不是J3 runtime shadow。三真G6 raw再次386/175/970B与`BCR2000Dev/build/g/g6/{provider-before,gui-before,nested-e615}.json`逐bytes相等；完整hash/比较见baseline/proof.json。

J3具体建议/风险已报K与监督，完整稿`build/j-main-cont/b/j3-proposal.md`：拟真正替代handleConnection的route/status/失效决策、transmitNow旧scope归属与flush失败重排scope门；绑定索引须logical facet→physical role+引用，不能顶部四组挤成单target。明确三代次与queue代次独立、nil与explicit unknown provenance区别、label变化也换route、重复disconnected清queue、Mock source下hardware连接事件仍换epoch但不清engine echo、旧controls/display overlay不能误清、同步effect/epoch顺序/J7receipt及current-core窄undo不能退化。具体QuickLearn/BCL/端点选择/NRPN/LED/宏动作仍native设备/宿主知识。无产品改动、无新增/移动/改名测试、无commit/push。监督要求先保留定形状输入并腾槽，待K API获批后followup继续；不自行shadow采用或宣称抽取完成。

## J3 前置安全修复：连接发布观察者重入（2026-11-17，待监督审提交）

起点本地/远端均`90406d483c5913f051a35356c692c534823d8712`；开工fetch与status未见并行改动。本块是监督指出具体风险后、独立J3影子之前的安全修复，**不是Kit抽取零差异成果**；没有改双锁/Package/绑定/调度算法，没有开始J3 shadow。产品旧实现仍决定。

### 真实旧红与裁定

完全未改Sources时，`swift test --build-path build/swiftpm --filter ConnectionPublicationReentrancyTests`的最初2case/2断言失败，后6case为4case失败/4断言；原件`build/j-main-cont/b/j3/reentrancy/old-904-red.log`、`old-904-six-red.log`、`old-904-identity.json`（Sources diff exit0）。清队列观察者里new display实际send到device.route2，monitor.endpoint却为1且调用成功；观察者里同步route3后，outer route2最后`connection=snapshot`盖回2。journal.reset观察者同样两种问题可复现。

最终同13个新增测试复制到精确904 Git archive快照（不是clone/branch/worktree，源树在忽略`.../reentrancy/old-904-source/`，受管本地源物化旧双锁），重新执行原命令：**13tests，9个方法失败，19条失败断言**，`old-904-thirteen-red.log`、`old-final-ledger.json`。其中显式sync和GUI connect lifecycle的第一条send同步换route后，inner新route全量之后outer旧batch余项仍被发出；应3次的[old,new,new]实际4次[old,new,new,new]。旧八例独立输出`old-904-eight-red.log`为8tests/6方法失败/13断言。没有把其他bundle的0 tests计入数量。

监督明确批准：未发布连接窗口的显式硬件display入门拒已有`permission_denied`；普通硬件send抑制、flush不drain；已admitted IO的旧receipt仍按已有`delivery_failed`表示可能已执行。nested新route获胜，旧outer不能重写snapshot/代次或在新epoch追加旧contextchanged；硬件生命周期helper所有入口固定publication serial，过代停止余项，不重发、不补偿。Mock IO不随硬件callback封禁。没有新工具/错误码/Schema，也不以兼容保旧缺陷。

### 产品实现与范围

仅`Sources/BCRSurfaceDomain/SurfaceSession.swift`41增7删：private notification serial与unpublished owner；handleConnection保正常旧snapshot发布时间点，在journal reset/queue notify/selectSource/connected event/lifecycle同步边界后核serial，过时return；只清本revision的标记。connection回调专用可选revision传给invalidateInputEpoch，reset观察者回来若过时跳过append，其余所有epoch调用仍原语义。显式display guard、hardware transmitNow suppression、flush early return阻未发表窗口归属混用。

所有hardware lifecycle入口（包括synchronize/replaceConfiguration经共用helper）捕获同一个连接serial；perform仅在该可选serial存在时每effect前后核对，过代break。普通perform、同步display、Provider1与J7私有receipt/current canonical core/overlay narrow undo没有重排或改动。headless lifecycle false仍清队列且零输出；同route GUI完整批次原顺序；Mock入口不加硬件guard。`docs/controller-write-boundaries.md`新增19行说明实际错误/可能已IO边界。

最初批准的publication修复让六例全绿；加入真实lifecycle反例后的partial-eight/partial-eleven仍1case/2断言红，最终partial-thirteen为2case/4断言红，证明只在handle末尾guard不能取消helper内旧batch；按监督追加批准后`thirteen-green.log`13case全绿。各中间原件保留，没有通过改断言/fixture/黄金抹平差异。

新增13方法全在`Tests/BCRAgentCoreTests/ConnectionPublicationReentrancyTests.swift`（228行），原有方法无删除/移动/改名/放宽：

- testQueueObserverDisplayCannotAttributeNewTransportToOldEndpoint
- testNewerRouteFromQueueObserverCannotBeOverwrittenByOuterSnapshot
- testJournalResetObserverDisplayCannotAttributeNewTransportToOldEndpoint
- testNewerRouteFromJournalResetObserverCannotBeOverwritten
- testQueueObserverFlushCannotSendOldPendingToNewRoute
- testStableRouteAfterPublicationStillAcceptsDisplay
- testConnectedEventNewerRouteCancelsOuterLifecycleAndPublish
- testRouteChangeInsideLifecycleSendCannotResumeOldBatchOnNewRoute
- testJournalObserverFlushRetainsPendingUntilEstablishedClearBoundary
- testUnpublishedHardwareOrdinaryFeedbackIsSuppressedWithoutChangingAuthority
- testUnpublishedHardwareConnectionDoesNotSuppressMockFeedback
- testSynchronizeLifecycleBatchCannotResumeAfterSynchronousRouteChange
- testUnchangedRouteLifecyclePreservesCompleteBatchAndHeadlessNeverSends

新增例核actual IO endpoint与monitor归属、原permission_denied、最新canonical route+connectionGeneration、最新input epoch及仅一条新context.changed、未发布flush不drain/正常clear边界、稳定后正向显示、onConnected新route取消outer lifecycle/publish、两个helper入口逐消息取消、正常同route批次、headless零输出、Mock正向反馈。全用fake SurfaceDevice，不接CoreMIDI。

### 本块完整检查与原字节边界

`build/j-main-cont/b/j3/publication-final/ledger.json`完整argv/显式env/exit/耗时；`proof.json`列真实前后红绿、受测三文件SHA、场景/独立shadow/黄金。全量在提交前运行，场景host_revision因此仍记录904；未来提交身份须靠Git blob hash相等证明，不冒称该报告自己记录新SHA。

- `python3 configs/macos_workflow.py test`：856总=855pass/0fail/1旧实机opt-in skip，五包12/396/314/38/96；原生run-5qqakyy3，10.1s、18workers，swift.log。完整843原库存加13；J7旧14个display重入方法与旧G6均原断言通过。
- `python3 -m unittest discover -s Tests/BuildWorkflowTests -v`：214pass/0fail/0skip，15.872s，python.log；`PYTHONPATH=Clients/Python python3 -m unittest discover -s Clients/Python/tests -v`：6pass/0fail/0skip，3.048s，clients.log。
- `python3 configs/check_domain_boundaries.py`、`check_portable_targets.py`、`validate_repo_commands.py .`、`git diff --check`全exit0（本机portable不是Linux执行）；`python3 configs/format_repo.py --all --check`exit0；两Swift文件按既有config格式化后全量。
- 原30场景20pass/10NA/0fail，与起点30格逐项状态同、场景数据hash仍546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384。J2独立native/typed仍20scene/23owner pair、44actionpair/88执行、52sample、55expect、0diff；不当成J3独立runtime证明。
- 真G6 provider/gui/reentrant raw为386/175/970bytes，分别与`BCR2000Dev/build/g/g6/{provider-before,gui-before,nested-e615}.json`逐bytes全等，完整SHA仍b444b5141a82fcf045ee0f3b2bbb5834ff70fdf1c4ca8557863034743ffccb6c / 3f865a5d2fb7d27145c4967a59ce963cb23ca6bb98d27c2cb4c2b4064895c3b7 / d30cf83a2b138fcdcb028da3e03c11dccb6eed84f77ec05bc9175383eac4e6ff；原其他behavior trace/fixture未改且全量通过。

开发中一次误把`--files`传给只接受--all/--staged的format wrapper，usage exit2后改用swiftformat对自己两文件及全树read-only check；另目录checker首次binary路径错不存在，第二次输出目录已存在拒绝，均不是产品测试失败，原件catalogues-wrong-path.log/catalogues-existing-output.log保留。最终正确目录checker结果随后补记。无凭据入argv/文件。

本块未commit/push，等待监督审diff/测试/原件；无实机、预设、个人map、档案资格、硬件验收/hostTODO/Pipe/同名旧宿主访问或写入，无tag/Release。下一步获审独立commit，以该真实安全修复SHA重新起点，然后继续J3独立native-vs-Kit影子，不mask本块预期行为变化。

本块目录冻结补记：`python3 configs/verify_provider_catalogue_transport.py --binary build/swiftpm/debug/BCRProviderService --output ../build/j-main-cont/b/j3/publication-final/catalogues-actual`最终exit0，14pass/0fail/0skip；report.json及catalogues-actual.log保原始结果。仅Mock与显式Debug替身、无CoreMIDI；模拟发现fixed-encoding冻结SHA仍`cdc82e8afd9dbbc4a795f2f191c3c59fa7bdd8db3f8304ba64ee58879b5c8838`，Provider1工具目录原断言通过。未把前两次CLI路径/空目录错误冒称产品失败或覆盖原件。

### J3 前置安全修复第一次集中返工：通知发布与语义连接失效分开（2026-11-17）

监督亲读上一41增7删产品diff与13测试后发现：connectionNotificationRevision每条通知递增，若同时用作hardware lifecycle取消身份，同route/status/transportGeneration且selected name/origin均未变、仅lastError或未选endpoint列表改变的合法通知会错误截掉本批次剩余项/最终publish。该审查发现属于本安全包**第一次集中返工**，不进入J3 shadow、不放宽旧反例。

先仅新增3个正例，每个都分别执行lastError与未选endpoint列表两分支：同步synchronize生命周期首send、connect生命周期首send、onConnected callback三入口。精确904 archive上同3case全部通过（`publication-rework1/old-904-cosmetic-green.log`）；上一41+/7-修复上真实3case全部失败/10条失败断言（`current-fix-cosmetic-red.log`），分别是完整2条变1/0条，以及应2次publish变1。`old-cosmetic-ledger.json`含完整argv/起点cwd/exit/耗时与测试SHA，`pre-rework-product.swift`保真正变更前源码。

集中修正只加独立private `connectionScopeRevision`：仍按旧routeChanged/statusChanged谓词真正失效时递增；notification serial继续处理未发布连接所有权/旧snapshot覆盖/旧epoch append防护。hardware lifecycle每条effect前后及handle已发布后的callback续执行只比较semantic revision，cosmetic通知既保留其较新connection.lastError/列表，也保原批次余项和必要final publish。没有扩大到binding/source一切epoch，不让page/program的合法自身换代误取消批次；Mock仍不被硬件callback封禁。最终产品相对904为SurfaceSession46增7删，边界文档21增，新增测试文件281行；旧13方法断言未削弱/移动，另加：

- testSameSemanticNotificationPreservesSynchronizeLifecycleBatch
- testSameSemanticNotificationInsideConnectBatchPreservesRemainingEffectsAndPublish
- testSameSemanticNotificationFromConnectedEventPreservesLifecycleAndPublish

同16case `publication-rework1/sixteen-green.log`全部通过；旧904反例与partial红原件均保留。最终独立全量证据根`build/j-main-cont/b/j3/publication-rework1/final/`，ledger.json精确9项argv/显式env/exit/耗时全部exit0：

- Swift workflow859总=858pass/0fail/1旧实机opt-in skip，五包12/399/314/38/96，run-tdqp4rjb、7.6s、18workers，swift.log；原843库存加16，无旧用例删改。
- Python工作流214pass/0fail/0skip、16.430s；client6pass/0fail/0skip、3.050s。
- 模块边界、portable graph、命令校验、全树格式read-only check、diff check全通过（portable仍不是本机Linux执行）。真实目录checker14pass/0fail/0skip，只有Mock/显式Debug替身，无CoreMIDI，模拟发现fixed encoding冻结SHA原样。
- B30场景仍20pass/10NA，逐格status与本轮904起点相同，fixture SHA仍546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384；独立J2原native/typed 20scene/23owner pair、44actionpair/88执行、52sample/55expect、0diff，明确不当J3 runtime证明。
- 真G6 provider/gui/reentrant仍386/175/970B，与最初build/g/g6原raw逐bytes完全相同，完整SHA见final/proof.json（b444b5/3f865a/d30cf8未变）；其它原behavior trace/fixture断言全量原样通过。

`publication-rework1/final.diff`保产品与文档最终diff，`final-identity.json`保受测三文件完整SHA/本地与远端904身份。本次全量在commit之前，场景host_revision仍904；未来提交须另核Git blob身份，不把它虚称新SHA生成。本阶段仍未commit/push、未改双锁/Package/绑定/调度、未接shadow；交监督复审后再独立commit，后续以该新SHA重新基线。不连接实机/不改Provider1工具或错误码/不放宽安全/不新发送或retry，J7 receipt/current core/窄undo与全部原assert保留。

### J3 前置安全修复已审提交并推送（2026-11-17）

监督复审最终46+/7-产品diff、原13+新3cosmetic测试、三G6真raw、859/214/6及14目录原件后准独立commit/push。再次fetch确认origin/main未前进904；仅stage本安全包三文件，格式hook0修改。提交`36692f1422b0c3952f9048847a0bafd65421bc72`（parent904），`fix(surface): guard reentrant connection publication`，三文件348增7删。`publication-rework1/commit-identity.json`逐Git blob SHA与最后受测identity三项全同，commit后clean，无无因再跑全量。

正常push main成功（不force/tag/Release），HEAD=origin/main=36692f1。精确CI run`43907409696`，created`2026-11-16T16:25:55Z`、首次in_progress；原件product-ci-initial.json，最终结论/整套含queue耗时待核，不提前称绿。双锁仍SP12ba/Kit655，不把后续J3混入安全包。本修复原连接发布/观察者显示误归属、nested覆盖、connected-event旧lifecycle、生命周期send余项旧route续发的旧缺陷已按监督裁定关闭/抑制；这些预期安全行为变化不能当作J3shadow差异被mask。J3独立参考起点改为这个真实安全fix提交，产品仍native；未获准cut。

### 前置安全fix精确CI终态（2026-11-17）

`36692f1422b0c3952f9048847a0bafd65421bc72`精确run`43907409696`completed/success，core-linux/checks/delivery三job均success；created`2026-11-16T16:25:55Z`→updated`16:28:46Z`，整套**171秒**含queue/cold，未rerun或预算豁免。原始API含jobs保`build/j-main-cont/b/j3/publication-rework1/product-ci-current.json`。后续本地J3未提交工作不属于此CI，不把该绿移给未提交shadow。

## J3 B独立runtime影子完成，产品仍native（2026-11-17，待监督切换审查）

参考起点为已审/已推/精确CI成功的安全fix **36692f1422b0c3952f9048847a0bafd65421bc72**。旧904的连接发布误归属/nested覆盖/旧lifecycle续发先独立修复，不能把它们变为本shadow预期差异或mask。监督批准Kit API后，本地锁升至远端可达`c6c76c8ce31973c6891141e5d6144b68417bea7c`；`CONTROL_SURFACE_KIT_SOURCE=../ControlSurfaceKit python3 configs/control_surface_kit_dependency.py update`只从committed对象获取到受管`build/seed/ControlSurfaceKit`，最后verify成功。SurfacePlugins锁仍12ba0ed。本块**尚未commit/push、未切换任何产品决定**。

完整最终原件根`build/j-main-cont/b/j3/shadow-final/`：`complete.diff`包含7 tracked改动及5个新文件（共12files），`source-identity.json`逐文件SHA/字节/行数与HEAD/origin366；`ledger.json`精确9项argv/显式env/exit/耗时，`legacy-replay-proof.json`、`boundary-proof.json`、`remaining-inventory.json`，以及53个实际runtime JSONL文件。新宿主文档`docs/kernel-j3-shadow.md`列旧→新方法、字段、publication时序、raw复建及设备知识边界。

### 实际接线与独立性（不是J2两action同Session自比）

|366旧native仍决定的操作|独立Kit候选/状态|本块结果与后续可删替点|
|---|---|---|
|SurfaceConfiguration.assignment(for:)首个control相等的assignment|同一真实ordered配置→BindingContext，logical facet+physical role查询返回原config entry offset|独立firstIndex与Kit lookup typed offset/完整结果比对；复杂payload只在原config，不复制SurfacePlugins ActionReference；切后可删native首查|
|SurfaceSession.handleConnection旧ID/gen/name/optional origin/status谓词与代次规则|BCRConnectionShadow自持published snapshot/gen，从真实callback建立临时ConnectionState；不以native结果重建|代次先按原点推进、snapshot仍在原点发布；跨journal/queue observer旧outer不能回写whole candidate；切后可删native route/status/gen事实算法|
|参数admission/authority完成、display admission/completion、transport成功/失败归属、failed queue重排scope|ContextScope独立匹配真实source/input epoch/mapping与optional endpoint；queue generation仍独立host条件|稳定生命周期身份不掺per-input facet/observed layer；动态门nil默认仍静态local；旧scope成功不进新echo、失败不进新error/cooldown、不重排|
|FeedbackScheduler真实enqueue/cancel/drain/clear中的ordered IDs及完整捕获scope|ContextResourceIndex独立从空init接受每次同一真实操作，自持ordered IDs/scope|Native order仍决定本shadow；Kit不从old expected IDs seed，不sort队列，upsert同ID保位；切后真正删native order，用shared IDs驱动唯一native payload字典|

Native缓存清理算法（recentFeedback/absoluteInputs/incrementRemainders/lastTrigger）仍是B设备知识，本块记录换代前/发布后精确cache IDs；不扩大清controls/display overlay/参数/map。QuickLearn/BCL/预设/端点选择、NRPN/相对解码/LED、GUI确认、生命周期取消serial、调度token/time/cooldown、J7私有receipt/current core/同target成功supersession都仍native。没有第二份参数权威。

### 每个原全量操作的严格门与negative自检

`SurfaceKernelAudit.compare`只在显式Debug `BCR_J3_SHADOW_ROOT`下启用。每个实际core操作直接typed比较/完整结果比较，先保raw，再`precondition(matches)`；不是仅追加数组、等少量新test或H10再断言。Native/Kit顺序数组原序比较。原source/context/endpoint/deviceID/provenance/epoch/mapping/queue/time值都保，nil与unknown不混；raw control是section/row/index、MIDI是kind/channel/number，未用本地化description当身份。

新增`SurfaceKernelShadowTests`3方法（96行），原有方法无删除/移动/改名/放宽：

- `testAuditGateFailsOnReorderedIDsAndChangedOptionalIdentity`启动两个独立native子进程，选择同一个test child分支调用实际同一比较器；分别注入ordered ID颠倒和optional nil→unknown。两child必须异常退出、保精确失败文本且raw每个1条matches=false；parent原test通过。最终原件在`operations/expected-negative/{order,optional}-*/`，明确不计普通零差异operations，也不伪称skip/产品失败。
- `testFirstMatchKeepsDistinctLogicalFacetsOfOnePhysicalRole`驱动真实SurfaceConfiguration，验证duplicate first match、同顶部physical rotate的不同group facets和未绑定nil。
- `testIndexRetainsFullOptionalScopeWhenSameIDIsReplacedWithoutReordering`驱动真实scheduler，验证same ID新payload原位、完整optional endpoint/context/source、drain/cancel/clear与原元数据。

独立旧oracle `Tests/J3Support/verify_runtime_shadow.py`（199行）明记366来源和方法对应。它从真实init/operation input推进自己的连接published snapshot/gen与有序index，重算旧first match/strict scope，不读native/candidate输出IDs来seed。每步计算结果同时与native及Kit比；这层还独立于Swift inline typed比较。scope/lookup本是纯函数，双方只共享本次真实输入，不共享结果。绑定重复输入按完整Data内容相等登记`record_kind=catalogue`并保原值；后续`$catalogue`在同file精确还原。**只是日志存储复用，typed比较在压缩之前；没有hash或alias替代值比较。**

首轮未压缩full原件`shadow-full/`也保：862total861P1旧skip、254634实际ops/0diff，raw约649MB、独立旧index replay0diff。发现debug description会走human格式后，主动补技术ID及raw结构化字段、显式connection init、完整旧leaf replay，再重新全量；没有以旧first-proof充最终证据。最终raw约238MB（值全部可复建），无identity/time mask。

### 最终原全量、实际比较数量与冻结边界

`BCR_J3_SHADOW_ROOT=.../operations BCR_H10_REPORT_ROOT=.../scenarios BCR_J2_SHADOW_ROOT=.../j2-shadow BCR_G6_CAPTURE_PROVIDER/GUI/REENTRANT=... python3 configs/macos_workflow.py test`：**862总=861pass/0fail/1原实机opt-in skip**，五包12/402/314/38/96，run-xhkit2kr、29.5s、18workers，swift.log。366基线859总加3新方法，原全部859库存及全部旧assert保留。不是每例另起进程，负例只启动它的两个必要子进程。

普通实际core操作**255260次**，53个进程文件/610个原内容catalogue记录，inline typed/full结果差异0，独立366旧leaf replay差异0：

|真实operation|实际次数|
|---|---:|
|connection.init / transition / publish|620 / 149 / 147|
|binding.lookup|244238|
|index.init / upsert / remove / removeFirst / removeAll|202 / 120 / 123 / 54 / 221|
|scope.transport.accepted / failed|8568 / 22|
|scope.display.completion / admission|753 / 3|
|scope.authority.completion / parameter.admission / queue.requeue|12 / 23 / 5|

其中scope实际false为**18次**：accepted归属6、failed归属4、display completion4、authority completion2、parameter admission1、queue requeue1；包含已IO后不记新代证据，不把全部false叫用户调用拒绝。早期给监督消息将false数量写成14是口误，这里按最终命令输出纠正，原raw不改。不是全部accepted的空泛zero结果。

独立replay精确命令`python3 Tests/J3Support/verify_runtime_shadow.py <absolute-final-operations> --output <absolute-final-legacy-replay-proof.json>`exit0；完整argv在ledger。Python工作流214pass/0fail/0skip、18.271s；client6pass/0fail/0skip、3.052s。模块边界、portable图、命令、全树格式read-only/diff全部exit0；portable仍非本机Linux执行。修改checker只增加两个已批准Kit target可依赖项，无层边界断言削弱。新Python replay另ruff check/format通过。

原30场景**20pass/10NA/0fail**，host_revision真实366，逐格status与本次904起点/安全fix366受测边界相同；fixture SHA256仍`546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384`。完整新/旧表在boundary-proof及baseline/scenarios，不改场景数据。B格：T01P T02P T03NA T04P T05P T06P T07NA T08NA T09NA T10NA T11NA T12P T13NA T14P T15P T16NA T17NA T18P T19P T20P T21NA T22P T23P T24P T25P T26P T27P T28P T29P T30P；全60矩阵须与C实际报告合并，不替C宣称完成。

J2独立native/typed owner回归仍20scene/23owner pair、44actionpair/88实际执行、52sample、55expect、0diff；它保完整接收/拒绝、代次、撤销队列、feedback/transmission顺序，仍与本J3 leaf independently-stateful证明分开。三G6真正raw provider/gui/reentrant仍**386/175/970B**，对最初`build/g/g6/{provider-before,gui-before,nested-e615}.json`逐bytes全等；完整SHA仍b444b5141a82fcf045ee0f3b2bbb5834ff70fdf1c4ca8557863034743ffccb6c / 3f865a5d2fb7d27145c4967a59ce963cb23ca6bb98d27c2cb4c2b4064895c3b7 / d30cf83a2b138fcdcb028da3e03c11dccb6eed84f77ec05bc9175383eac4e6ff。全部其他原behavior traces/fixtures未改且full通过。

补真实进程目录冻结：`BCR_J3_SHADOW_ROOT=.../catalogue-operations python3 configs/verify_provider_catalogue_transport.py --binary build/swiftpm/debug/BCRProviderService --output .../catalogues`exit0，14pass/0fail/0skip，Mock/显式Debug替身、无CoreMIDI；模拟发现fixed encoding SHA仍cdc82e8afd9dbbc4a795f2f191c3c59fa7bdd8db3f8304ba64ee58879b5c8838。目录流程另外894实际core操作由同replay独立核0diff，原件catalogue-replay-proof.json；与原全量255260不混数。

### 计量、停点与未验证

按KIT_PROPOSAL同物理行/含空白注释、同文件、不把重叠组相加：366参考→本shadow worktree neutral470→470、binding719→739、connection1466→1565、feedback1031→1083；原件remaining-inventory.json。额外projection157/audit88行单列，不叫重复减少。Kit新增J3实际算法BindingContext92+Index55+ConnectionState67=214行，连同两marker编译目标228行；当前是候选影子使用，**产品旧算法尚未删、实际生产复用切换为0**，不能写抽取完成。新设备需要提供角色/facet/原配置refs、真实route Extra、生命周期identity、协议/专属安全策略，不能提供另一份参数权威。

等待监督审完整diff/typed门/negative原件/255260实际raw与旧replay后才切B；B完整切、全量/正常push/精确CI成功后才释放C正式切序。此时无J3 commit/push，安全fix366 CI绿不属于本未提交工作。未读写旧宿主/Pipe、未连实机/真实MIDI/执行器，不改预设/个人map/档案资格/硬件验收/hostTODO，不tag/Release。不因时间或目标把旧原算法保壳称抽取。

## J3 影子第一次集中返工：control级绑定真义与配置值缓存（2026-11-17，待正式cut另令）

监督亲读上一影子diff后明确否决两处形状/成本：B把无事件kind的配置getter全映成InputKind.absolute，虽然old-vs-Kit全zero，仍违背中性字段真义；并且244k查询每次重建整表/字符串offset，不能把此成本带入cut。**行为zero不等于架构形状正确。** 本节为J3影子第一次集中返工，与此前安全fix的集中返工另计；原`shadow-final/`及全部首轮raw/proof保留不改，不把它们追写成新API结果，也不编造先前有行为红。

K按root裁定加法提供`ControlBinding`及`BindingContext.targetForControl`，原kind API不变、无fallback；最终统一Kit锁 **545ba46c3cb5298663c3dd12e53604a5a68da7a0**，精确CI43913657635已由监督核success59秒。B再次status/fetch，HEAD=origin/main366；经受管manager从committed source update到545，不编译dirty clone。Projection现在构造ControlBinding/调用targetForControl，不再伪声明InputKind。

### 缓存设计与实际覆盖

先将关键存储选择报监督，再实施：唯一现有`SurfaceConfiguration` Sendable value里private存immutable派生BindingContext，只role/facet→原active assignment offset，**无参数定义/业务值/动作payload复制**。baseAssignments、pages、activePageID三处既有存储写入口的didSet覆盖所有现行变更路径，init/Decoder显式建一次。普通getter candidate只查cached索引；Native仍以原366 ordered first-match独立决定和比对。struct副本沿值/COW隔离，编辑替换自身index；失败候选不能污染原值。无全局cache、unsafe pointer、共享可变引用或第二权威。

原Codable显式CodingKeys/encode方法未改、不升currentVersion10；`==`显式逐原八存储字段（version/name/parameters/baseAssignments/pages/macros/scenes/activePageID）比较，排除派生cache及内部每value诊断buildCount。参数name/unit/color等metadata不改变绑定索引；目标payload始终从当前唯一active assignments解析offset。Debug raw为了完整独立oracle仍序列化输入表，属明确验证开销；非Audit产品getter不构表。

新增`SurfaceKernelBindingCacheTests.swift`4个方法（136行），原3个J3测试及所有旧断言不删/不改/不移：

- `testRepeatedRealGettersReuseOneDerivedControlIndex`：2万次实际getter，每次均与独立原366 firstIndex及cached索引比较，buildCount始终1。
- `testAssignmentPageAndCopiedValueEditsRebuildOnlyTheirOwnIndex`：assign/clear、页选择/页内修改、structcopy独立修改、删页/加页、验证失败候选rollback及原count/结果不污染。
- `testMacroAndParameterRemovalKeepCachedOffsetsAligned`：宏绑定删除、移除参数导致base/page控制集合变化，cached offsets与当前sole payload精确一致。
- `testMetadataDecodeAndCacheHistoryPreserveOriginalEqualityAndCodableBytes`：不同cache重建历史但原值相同仍==且sorted encoding bytes相同；metadata变更不重建、不串表；decode重建count1、copy后页内删除不污染decoded base；顶层原六字段shape、v10、无activePageID/cache字段。

所有这些新测试直接读真实cached候选索引，并独立用原firstIndex比较，即使默认CI未开raw仍有实际candidate断言。带raw focused最终7case全过，旧oracle replay0diff；首次focused只是新测试右侧encode漏try编译错误（focused/swift.log），修新测试后通过（swift-green.log），不冒作语义红/不改产品迎合错误断言。

### 本轮最终真实全量与原件

新最终证据根 **`build/j-main-cont/b/j3/shadow-rework1/final/`**：complete.diff含13文件（7tracked+6新文件），source-identity逐SHA/字节/行数、HEAD/origin366；ledger.json精确10项argv/显式env/exit/耗时全exit0，legacy-replay-proof/boundary-proof/remaining-inventory，以及普通53个runtime JSONL与negative独立子目录。宿主docs/kernel-j3-shadow.md已更新545/role-independent/cached语义。本块仍**产品native、未cut/commit/push**。

- 全量`python3 configs/macos_workflow.py test`在实际BCR_J3_SHADOW_ROOT及场景/J2/G6输出env下：**866总=865pass/0fail/1旧实机opt-in skip**，五包12/406/314/38/96，run-3qjl0hk8、29.5秒、18worker。此前862库存加4新方法；安全fix原16例、J7 receipt/current core与全部旧assert全过。
- `python3 Tests/J3Support/verify_runtime_shadow.py <final-operations> --output <legacy-replay-proof>`：**275296次普通实际operation，typed/full结果门及独立366旧leaf重放均0diff**，53进程文件、626原内容catalogue；binding.lookup **264274次**，全部raw entry实测为ControlBinding、无inputKind字段。其余connection init620/transition149/publish147，index init202/upsert120/remove123/removeFirst54/removeAll221；scope accepted8568/failed22/display completion753/authority completion12/parameter admission23/display admission3/requeue5。原18次scope false保留，非全accepted的空比较。cache_build_count完整直方图在boundary-proof；256k以上查询仍count1，只有配置实际变更增加，不按query增加。
- 两故意negative child仍分别order颠倒与optional identity变更，各raw1条false/异常退出，parent测试通过；不混进275296普通zero。不放宽typed/完整字段/数组原序比较，不用hash替代值比较，所有catalogue原值可精确还原。
- Python工作流214pass/0fail/0skip、17.316秒；client6pass/0fail/0skip、3.055秒。模块边界、portable图、命令、全树格式read-only、diff、受管Kit verify全exit0；本机portable不冒Linux执行。原别块如安全fix171秒CI无需重播；上一版14项目录冻结及其894ops只属于前版受测对象，不冒作本轮重跑。
- B30格仍20pass/10NA/0fail、与原起点逐格status相同，host_revision真实366，fixture SHA仍546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384。J2原完整owner/feedback/transmission比较仍20scene/23owner pair、44actionpair/88执行、52sample/55expect/0diff，不替代本J3旧leaf独立证据。
- 三真G6 raw **386/175/970B**与最初build/g/g6原件逐bytes全等：provider b444b5141a82fcf045ee0f3b2bbb5834ff70fdf1c4ca8557863034743ffccb6c；GUI3f865a5d2fb7d27145c4967a59ce963cb23ca6bb98d27c2cb4c2b4064895c3b7；nested d30cf83a2b138fcdcb028da3e03c11dccb6eed84f77ec05bc9175383eac4e6ff。未改原fixture、工具Schema/错误语义、软件发现字段或编码版本。

仍按KIT_PROPOSAL同物理行口径、不把重叠组相加，366→本shadow：neutral470→470、binding719→775、connection1466→1565、feedback1031→1083；源清单remaining-inventory.json。缓存/审计增加不算“已减少重复”，Native algorithms尚未删，正式生产决策cut复用仍0。待监督复审这两项形状/成本修正后，正式cut须另令；之后B完整切/全量/正常push/精确CI绿才释放C顺序。无实机/MIDI/执行器/个人map/预设/资格/硬件验收/hostTODO/Pipe/旧宿主访问，不tag/Release。

本节数量勘误：cache_build_count=1的精确查询数量为**255540**（不是上段文字写的“256k以上”）；264274总lookup与各项原始直方图正确，以boundary-proof.json为准。未改任何原始记录。

## J3 B已正式切到Kit545：提交ffd2d40（2026-11-17；精确CI运行中）

监督亲读影子/缓存返工并亲自重放275296步零差异后正式放行B cut，C仍未获正式切换许可。生产当前真正使用Kit，**不再是native决定的影子**。独立提交 **`ffd2d40c684d7375bff5b44043322b792ad4b063`**（parent36692f1），`refactor(surface): use kernel context and connection runtime`，19files1390增60删；其中大量是Tests/只读trace/文档，不能把overall增删当算法抽取行数。SP锁仍12ba，Kit锁545，不混J4/J6或A后续5ff。提交前fetch无远端前进，hook0格式修改；commit-identity逐19个Git blob与受测SHA完全相同，树clean。

### 原方法逐块删替与Tests-only来源对应

完整精确映射已在提交内`Tests/J3Support/ORACLE_MAPPING.md`，原始来源均Git **36692f1422b0c3952f9048847a0bafd65421bc72**（含先独立审过的连接发布安全修复），不是有缺陷的904。

|原366方法/位置|生产中删除/替换|旧实现现在仅在Tests|
|---|---|---|
|SurfaceConfiguration.swift:464 assignment(for:)|删除生产first/firstIndex选择；cached BindingContext.targetForControl返回原offset，唯一native assignments解析payload；Code缓存值隔离/三写入口刷新已审|verify_runtime_shadow.py binding.lookup原first-match分支；SurfaceKernelBindingCacheTests.check独立firstIndex逐getter比较|
|SurfaceSession.swift:1306 handleConnection route/status/gen|删除旧transportGen/双向ID/name/selected origin组合谓词和gen算式；Kit ConnectionState.apply给facts，BCRConnectionRuntime gen成为public connectionGeneration唯一getter；按Kit invalidatesScope/clearPending/becameAvailable执行原native副作用|connection.init/transition/publish原字段谓词、status/gen规则及独立早gen/晚published owner状态|
|SurfaceSession:86参数admission、:661 authority完成、:822 display完成、:1230 transport成功/失败、:462失败queue重排scope|删除生产旧source/epoch/mapping/endpoint比较conjunction；ContextScope.matches成为primary，queue revision仍原host调度门|scope.*精确原source/inputEpoch/mapping/optionalEndpoint/queue条件，无epsilon、ID或time mask|
|FeedbackScheduler:121 enqueue/:136 cancel/:141 drain/:157 clear有序身份|**native order数组与append/filter/prefix/removeFirst/removeAll算法删除**；Kit ContextResourceIndex实际拥有order/scope，决定count/pendingItems及drain移除IDs；原pending只剩唯一MIDI payload字典，token/refill/cooldown原算法不动|index.*从真正init+operation input独立推进原ordered IDs/scopes，绝不以actual结果IDs seed|

BCRConnectionRuntime用临时纯归约生成facts，gen在原先点推进、snapshot只在原先点publish；不跨journal/queue/onConnected/IO回调赋旧whole candidate。366的notification-owner与semantic-scope serial分离、未发表硬件display permission_denied、hardware抑制/flush不drain、Mock正向、J7私有receipt/current core/narrow undo/同target成功supersession与cross-epoch delivery_failed均保。

Device知识仍native：QuickLearn/BCL/预设/端点选择、MIDICodec/NRPN/relative/LED、native IO最终expectedEndpoint/expectedMapping门、payload、token bucket/clock/cooldown、GUI确认/生命周期显式策略、echo/absolute/increment/trigger缓存及业务参数权威。本轮没有把这些安全门做成Kit可关选项。

### 生产只读Trace与Tests-only严格成功门

影子比较器已从Sources移到`Tests/BCRAgentCoreTests/SurfaceKernelAudit.swift`，并非藏在生产#DEBUG称删除。生产`SurfaceKernelTrace`仅默认off的Debug只读input/actual Kit result tap，无native/candidate双分支、无legacy算法/比较/授权决定/第二份值存储。record只保真实结果，不能伪装“仍双分支zero”。

实际比较由`Tests/J3Support/verify_runtime_shadow.py`独立366旧leaf进行，读取完整raw输入、精确还原catalogue，在Tests里逐项算旧结果对actual Kit；仍兼容读取原影子raw，不追改旧证据。`macos_workflow.py test`现在为真实Kit manifest自动启用fresh trace并强制执行该Tests-only oracle，CI也一样；generic非Kit native-runner fixtures原流程不动。缺真实tap/oracle、reused/empty证据、缺binding/connection/scope/index核心族、序号不全/unknown operation或任一步结果不同，整个workflow非零。原900s native总期限未增加，replay只能用同一剩余期限；300s CI整套预算不改。

新增`test_j3_legacy_verification.py`最终8方法，原214 Python断言全保，覆盖actual-only无需prod双分支、route/status/gen破坏、binding/scope/ordered IDs/optional identity破坏、原native removeFirst越界不能放宽成clamped slicing、empty/missingseq/unknown operation、required tap/oracle缺失、default-off env恢复、mandatory mismatch/reuse/empty/missing core覆盖失败。旧两个Swift独立negative child仍在Tests-only，必须异常退出并保故意false原件。

新测试初版optional负例有input/result对象alias，修改actual同时改了input而未红；已按真实JSONL结构断开alias并明确断言负例input原文不变，原失败python-legacy.log保在cut-focused，不冒作产品缺陷/不放宽比较。另补原drain范围预条件的Tests-only严格检查后，只重跑纯Python与已采集actual raw重放，没有无因重播Swift全量。没有新增retry/xfail/skip或放宽旧assert。

### cut完整验证、精确身份与冻结原件

正式原件根**`build/j-main-cont/b/j3/cut-final/`**：complete.diff、source-identity.json、commit-identity.json、boundary-proof.json、remaining-inventory.json；ledger.json为初次完整9项argv/env/exit/墙钟全exit0；最终纯Python在python-final.log，实际replay成功proof位于native run及已复制legacy-replay-proof.json；catalogue-ledger.json另记目录命令/耗时。Root复审证据是supervision/b-j3-cut-personal-proof.json。

- `python3 configs/macos_workflow.py test`：**866总=865pass/0fail/1原实机opt-in skip**，五包12/406/314/38/96，run-3_3d07u2、原native25.6秒、18worker；同一workflow命令在原suite成功后mandatory replay成功。不是只看PASS summary忽略后续失败。
- postcut **275281 actual Kit operations**，53files、626完整内容catalogues，与独立366旧leaf逐步0diff；已不声称prod有inline legacy比较。Binding264264；connection init620/transition149/publish147；index init202/upsert120/remove123/removeFirst54/clear221；scope accepted8563/failed22/display completion753/authority12/admission23/display admission3/requeue5。正常18次scope false如实（不全是调用拒绝，有旧IO归属不记账）。原fixed inputs/optional字段/有序数组/time未normalize或sort；只是不可变输入表按完整内容复用并完整保值，可重建，不用hash替代比较。
- 初次Python221pass后追加更严格原drain边界负例，最终**222pass/0fail/0skip，16.307秒**（python-final.log）；client6pass/0fail/0skip，3.052秒。原旧测试零删除/改名/迁移/断言放宽；新Swift7方法=原J3 gate3+cache4，Python最终新增8方法。模块/portable/命令/格式/diff/managed Kit verify全exit0，ruff修改文件全绿；本机portable不冒Linux执行。
- B原场景仍**20P/10NA/0F**，逐格同366前基线，fixture SHA仍546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384；J2 ownerpair仍20scene/23owner pair、44actionpair/88执行、52sample/55expect/0diff，保完整接受/拒绝/epoch/撤queue/feedback/transport全序列。
- 三真G6 provider/gui/reentrant分别**386/175/970B**，亲cmp原build/g/g6 raw全等，完整SHA仍b444b5141a82fcf045ee0f3b2bbb5834ff70fdf1c4ca8557863034743ffccb6c / 3f865a5d2fb7d27145c4967a59ce963cb23ca6bb98d27c2cb4c2b4064895c3b7 / d30cf83a2b138fcdcb028da3e03c11dccb6eed84f77ec05bc9175383eac4e6ff；四published fixtures/原behavior traces未改且full过。
- cut后真实进程目录**14P/0F/0skip**，模拟发现fixed encoding SHA仍cdc82e8afd9dbbc4a795f2f191c3c59fa7bdd8db3f8304ba64ee58879b5c8838；另13个目录进程894 actual ops旧replay0diff。仅Mock/显式Debug替身，无CoreMIDI、无实体资格。

### 同proposal文件组的实际物理LOC（含空白/注释，不伪造语义重复百分比）

|同一文件组|方案原H库存|J3参考366|切前返工影子|本cut ffd|
|---|---:|---:|---:|---:|
|MIDIModels+SurfaceDevice|455|470|470|470|
|SurfaceConfiguration+NeutralConfiguration+HardwareMap|719|719|775|769|
|SurfaceSession|1059|1466|1565|1519|
|FeedbackScheduler+SurfaceEngine|954|1031|1083|1066|

源码取Git objects/相同方法统计，组不作为可相加工作量。新增cache/Trace/适配使组总行不必低于366，不能只拿overall gitdiff说“重复减少”；实际重复算法删除/接管已在上表逐方法明确。额外Projection155、production只读Trace73物理行分列；它们不是另一份旧算法。Tests-only generic gate88、legacy replay211及8方法258行也不算产品共享算法。Kit545 J3两运行目标非marker物理源：BindingContext137+ContextResourceIndex55+ConnectionState67=**259**（含类型/注释/空白，不能叫259行均为算法或均被B逐行覆盖）；两Boundary marker合14行**单独排除**。当前B已真正运行这些公共lookup/scope/route/index方法，不再把token包壳当抽取。

### 正式复审、正常推送与当前停点

监督亲读cut所有主路径/默认off Trace/Tests-only映射及mandatory gate，亲自对275281 actual结果重放0diff、逐19 blob SHA与受测对象同、亲cmp三G6后正式批准推送。再次fetch确认origin仍366且树clean，正常push **ffd2d40c684d7375bff5b44043322b792ad4b063** main成功，不force/tag/Release；HEAD=origin/main=ffd、树clean。

精确CI **43926019570**，created`2026-11-16T18:10:24Z`，首次in_progress；URL `https://github.com/NorthBoundWisdom/BCR2000Dev/actions/runs/43926019570`，原件ci-initial.json。本节不提前称CI绿/完整<=300；监督继续核精确SHA整套预算及mandatory trace/replay实际执行，未rerun。**B J3源码冻结；C只有本精确CI成功后才可正式cut。** 本窗口暂不J4/J6，后续shared5ff已绿也未混锁。无真实设备/执行器、无预设/个人map/硬件资格或验收文档/hostTODO/Pipe/旧宿主改动；根不commit，旧交付/F固定消费不变。

### J3 ffd精确CI终态（2026-11-17）

监督已核`ffd2d40c684d7375bff5b44043322b792ad4b063`精确run43926019570三jobsuccess，整套**273秒**，未retry；J3 B阶段完成，后续CI绿不能移给本节以下未推J6对象。原J3 raw/G6/旧replay全部保留。

## J6 B第一完整组：SDK1.5与显式独立输入保留（2026-11-17；本地9f8c2c4待审推）

仅按监督放行组①工作；**不碰Release owned backend、GUI listener/工厂、调度/J4、资格/预设/学习map、F现存档案或硬件验收/hostTODO**。先读`reports/J6_HOST_INTEGRATION_DESIGN.md`，按已推J3 ffd定位。SP升完整锁`5ffbac79699505a76298172e8e6f28f7de3df88b`（供应方精确CI78秒已绿），受管committed对象物化；Kit仍545。起点fetch/status clean，本组提交前再fetch确认origin未前进ffd。

独立本地提交 **9f8c2c496673db86fa9cd02d958a2e0fbd39d2d9**，`feat(surface): add opt-in independent input retention`，19files1185增46删（含大量新真实process/历史SDK测试），parent ffd。Hook0改动、树clean、ahead1、**未push**。`build/j-main-cont/b/j6-retention/final/commit-identity.json`逐19 Git blobs与受测source-identity全同。complete.diff包括binary历史fixture的可还原Git patch。SDKfixture来源/成员SHA另见提交内Tests/Fixtures/SurfaceSDK/REFERENCE.json。

### 完整通路与不变边界

- 新headless显式`--surface-input-event-capacity N`，只接受1…65536、拒重复/非法/缺值；需explicit simulation profile/configuration或hardware profile且console启用。只该session profile.version/contract_version升**1.5**并加`events.input_retention`（independent_sequence原已声明）。没有此flag仍默认simulation1.3/hardware1.4，不自动把SDK版本当服务合同版本。
- 两adapter将inputEventCapacity真实传入shared SurfaceControlSession；simulation profile/refresh与static description、hardware profile/refresh/description都带同一capacity。全部shared reset/transition自保capacity，不复制FIFO、不把旧events过滤成新流。默认nil不注册新工具。
- `SurfaceControlInputEventsTools.parse`是独立新parser；新增execute overload只读`core.inputEvents(expected:afterInputSequence:limit:at:)`，不把旧七工具enum/parser/switch扩成另一套错误优先级。真实认证和角色白名单在HTTP parser之前；允许读取不要求parameterWrite/input/feedback权限，也不consume aggregate/input/feedback/renew/admin任何写预算。原hold到期preflight仍属既有system处理，不把到期算客户端写预算。
- 仅cap开时精确加**一个**`surface_control_input_events`，readOnlyHint=true/openWorldHint=false。HTTP非owner reads按本次实际注册+只读annotation动态加入；operator/display各只加这一read，没有owner/parameter/reset或额外mutation权限。
- hardware1.5仍固定拒远程input/renew/reset；display仍同时write策略+display权限+gateway permission+硬件连通门。未知不填、换epoch清两区、重连不重放，无新硬件发送/实际设备后端路径。模拟只用真实accepted/ignored/expiry input journal，历史records不是第二参数权威。

### SDK、双schema与已批准private artifact sidecar

Runtime四package SDK **1.5.0**，test-only SDK继续分开；复制旧diagnostic schema原bytes/URI与新`surface-control-diagnostic-capture-v1.5.schema.json`（URI `urn:surface-control:diagnostic-capture:1:sdk:1.5.0`），以及四个`surface-control-input-retention[-hardware]-{tools,examples}.json`源bytes。Runtime ZIP不含surface_control_testing、tests/fixtures或sdk_1_4_0.py。Default manifest的surface_control_contract仍**1.3**，可选普通硬件静态描述仍1.4；main Provider合同/sdk_version仍1.0/1.0.0，不伪报surface1.5。surface_control_sdk和sidecar.sdk_version真实1.5.0。

监督针对generator先于final manifest生成的循环批准独立**surface-sdk-metadata.json**加法：schema_version/artifact、精确SDK1.4/1.5 allowlist、严格标准ZIP basename/SHA及SP完整SHA；由packager同一事实构造并校真实ZIP嵌入literal __version__/hash/path/重复成员/仅runtime包，最终manifest.files_sha256覆盖sidecar。包外checker再核sidecar与final manifest版本、ZIP SHA、declared/materialized shared SHA互相一致，不容二者各自合法但不一致。该sidecar是private artifact资源，不是remote合同/权限扩张。

`prepare_f_candidate_attended.py`当前CLI显式`--sdk-manifest`，在验证后才生成当前attended说明；pure formatter保原1.4默认历史使用，current package只从validated facts给新SDK链接。1.5文件错名/嵌1.4、未知版本、hash不符、path逃逸/ZIP重复成员/fixture/symlink等拒绝。**原docs/F_CANDIDATE_ATTENDED.md、F旧目录、qualified/ready状态及硬件文档完全不改。** 新生成说明仍PREPARE_ONLY/hardware_qualified=false、hardware_executed=0。

同组仅更新已有Kit adoption/owner元数据值，准确描述J3已实现的binding/context/connection/resource identity及native device policy/scheduler，类型/shape不变；不提前说J4 scheduler抽完。当前PROVIDER_QUICKSTART/SURFACE_CLIENTS说明SDK1.5及显式retention；不猜旧“v3”残留，不改历史或手写设备地址。

### 历史覆盖与新测试对应（原断言无删除/放宽）

Git扫描确认本仓原BuildWorkflowTests没有精确SDK1.4硬断言，原硬code主要在transport verifier/packager。原transport固定SDK1.4检查改成**明确1.4/1.5两个受支持作用域**的真实ZIP/嵌版本/hash校验；不是读同一新常量自证/任意版本接受。原SDK1.1/1.2冻结历史probe字节和原wire断言全保。

新SDK1.4 ZIP从真实SP **12ba0edbc1f2c46eea5311f9b8f982d563c55b75**四runtime包Git blobs按原打包规则导出，38642B、11成员、SHA **c277eb0a78c2dc165aac7ab0384c00853376bf119df5906f65d8e724c6a9423e**；没有改版本字符串伪造。仅在Tests/Fixtures，REFERENCE列远端/fullSHA/每成员hash。真实fresh子进程zipimport这只1.4客户端，对本次默认1.3服务discover/snapshot成功，对显式1.5服务固定unsupported_contract；当前SDK1.5再走新InputEventCursor。此历史fixture不进runtime ZIP。

新增Native6方法均在SurfaceInputRetentionTests.swift（249行）：
- testDefaultSevenDefinitionsStayEqualAndOnlyExplicitCapacityAddsOneRead
- testFeedbackFloodPreservesAcceptedIgnoredExpiryAndPagedCASHighwater
- testInputOverflowAndEverySimulationRebuildKeepCapacityAndClearOldHistory（含explicit reset、metadata与mapping变更/旧expected错误优先级）
- testReadAndParserDoNotSpendAggregateCategoryOrIndependentDisplayBudgets
- testReadOnlyPermissionStillAllowsRetainedReadWithoutAnyWriteGrant
- testHardwareRetentionKeepsRemoteDenialsDoubleDisplayGateAndUnknownOnReconnection

新增Python6方法在test_surface_sdk_metadata.py（165行）：真实frozen14/current15并列、unknown/name/source/shape/path拒绝、错嵌版本/duplicate/member-escape/fixture拒绝、sidecar/finalmanifest交叉一致、old14无sidecar历史支持/symlink拒绝、默认contract/双schema及四docs。原872前866库存/原222Python均保。

真实process probes集成既有两个CI transport verifier，不新开并行timing job、不改原阈值/300秒门：simulation两protocol默认/retained共四进程，owner/独立operator/display exact+1 role/readOnly名单；1026 feedback flood后旧global event_gap，新历史accepted/ignored/hold-expiry四条仍完整；silent renew不多event；InputEventCursor两页期间夹feedback，CAS高水位不倒退；自身overflow=input_event_gap；reset清两区保N/旧expected=stale_epoch；CLI1/65536成功、0/-1/65537/bad/重复/不显式profile/no-console拒绝。硬件Debug double四组合保input/renew/reset固定三拒绝、显示双门、启动/断连/重连零lifecycle输出、history/inputs换代未知且capacity保2。全部hardware_verified=false，未打开CoreMIDI。

### 真正遇到的问题及处置

本组没有删除旧测试/放宽旧断言。新unit最初误把stepped真实硬件输入合法纠正feedback也算为显式display增量，出现2条而期望1条；改**新测试**在输入后取baseline，核显式display的0/1增量及lifecycle不增，没有改产品去阻原本合法输出。一次插入baseline变量的测试编辑漏位编译错误原件保。真实hardware process最初复用旧SDK对象跨epoch discover，SDK正确报sequence_rollback；改明确创建fresh client恢复并验证旧expected仍stale_epoch，不改SDK或remap旧epoch。

一次手工Python import managed SDK生成唯一ignored pyc，D9 verify正确拒编。已保存文件/路径/字节/SHA到compile/cache-pollution后，**仅移除本方生成的那个pyc及空dir**，无git clean/reset外源；新的verifier设置dont_write_bytecode，后续managed verify clean。此环境/测试harness错误不冒作产品红绿。原件compile/{retention-native*,existing-focused,sdk-tests*}.log和real-process各分支保留。

### 本组最终全量、包外与字节证据

完整根 **build/j-main-cont/b/j6-retention/**；baseline保存变更前真实FFD binary静态description；final/含ledger（完整9项argv/env/exit/墙钟全0）、complete.diff、source-identity、commit-identity、boundary-proof、legacy-replay-proof、package-debug和真实包外各report。包在commit之前由受测同字节构建，manifest.source_commit仍ffd/source_dirty=true，不能冒称包manifest自己记录9f8；后续J8要在新远端clean SHA重建。

- Native `python3 configs/macos_workflow.py test` **872总=871pass/0fail/1原实机opt-in skip**，五包12/406/314/38/102，run-01dj50uf、22.5秒、18worker；同命令强制J3独立366旧leaf重放**276573 actual operations/0diff**。没有因新1.5测试把J3旧byte/identity比较mask。
- Python工作流 **228pass/0fail/0skip，16.802秒**；client **6pass/0fail/0skip，3.063秒**。模块/portable graph/命令/格式/diff/managed SP全exit0（本机portable非Linux执行）；新修改Pythonruff范围绿。verify_hardware_surface_transport.py原已有E731 lambda仍原文，baseline ffd同样报同项，证据preexisting-ruff-hardware-proof.json；不冒称全树ruff全绿，也不混无关风格修复。
- final/package-debug自包含构建成功，84个payload文件，SDK1.5侧车和finalmanifest互相校验通过。RuntimeZIP四包成员无测试fixture；旧/new diagnostic URI分别`urn:surface-control:diagnostic-capture:1`与`:1:sdk:1.5.0`。
- final/outside-surface实际**20P/0F/0skip**（含原legacy wire/client断言+新retention聚合项，内有两protocol/CLI/真实SDK14四子case）；final/outside-hardware **16P/0F/0skip**（旧四组/role12项原assert+新retention四组），final/catalogues旧目录**14P/0F/0skip**；旧客户端roles脚本另原样真实通过。无Source SDK偷换：surface verifier从本包SDK ZIP导入并核__file__，hardware同本包ZIP；只历史14 probe显式用Tests冻结ZIP。
- **默认simulation原36984B、SHA f1045e601baa94787c759acc0c08e6c9b3fa293d1c0fa5de1af8e6a71e4e2681；默认hardware TEST-ONLY固定map原14783B、SHA d31beafe69273c6ddee90c236d36cb23718cc18900bb52554b234ad524a4b15e，逐bytes对FFD基线全同，均7descriptors。** 显式N才8；Provider1.0 oldcatalog/schema/error优先级原回归全过。
- 四published software fixtures对12ba Git对象原bytes全等；旧diagnostic schema SHA6163dae8b4a218a2c779216652f5943d879a0ce6fe154a7846fdf6f5df41039d同原。三真G6 provider/gui/reentrant仍386/175/970B与最初raw逐bytes同，完整SHA仍b444b5141a82fcf045ee0f3b2bbb5834ff70fdf1c4ca8557863034743ffccb6c / 3f865a5d2fb7d27145c4967a59ce963cb23ca6bb98d27c2cb4c2b4064895c3b7 / d30cf83a2b138fcdcb028da3e03c11dccb6eed84f77ec05bc9175383eac4e6ff。
- 场景仍20P/10NA，J2原独立20scene/23owner pairs、44actions/88执行、52sample/55expect/0diff；J3原raw未改。新feature差异按上面显式mode/SDK/private artifact加法完整记录，后续J4应从本新SHA实际重基线，不能跨阶段normalize。

本地9f8已完整可审、**尚未push/没有新SHA远端CI**，等待监督审推。未自动展开J6②owned backend或③GUI，不做J4/消费方采用；旧F固定交付件/INDEX/旧目录/硬件资格不改，没有root仓commit/tag/Release。下一步只按监督决定推进这一独立组。

## J6 组1精确CI失败与第一次集中返工：包内status-panel checker SDK迁移漏项（2026-11-17）

9f8经监督审准后再次fetch确认origin为ffd，正常push **9f8c2c496673db86fa9cd02d958a2e0fbd39d2d9** main，未force/tag/Release；精确run **43940583710**，created`2026-11-16T19:33:34Z`。监督最终核**completed/failure，updated19:48:36Z，总902秒**。不能用排队豁免预算、不能把ffd绿或本地872移给9f8。

本次同时有两类真实失败：Linux成功155秒；delivery实际在`diagnostics/verify_status_panel_demo.py:371` import surface_control报ModuleNotFoundError，原因启动import和case子进程PYTHONPATH两处仍写SDK1.4 ZIP，而artifact已经只带1.5；另整套budget失败。checks cancelled/0steps，没有9f8 nativeCI proof可下载。我与监督均未取消/重跑任何job；后续**官方annotations确证hosted runner未获取/macOS ARM容量不足**，原件`build/j-main-cont/supervision/b-j6-group1-native-runner-annotations.json`，不再把这一取消原因笼统写未知。queued时间仍全数保留，不估绿。

这是J6组1**第一次集中返工**。本地此前跑了surface/hardware/catalogue，但没有实际跑这个包内CI checker；SDK迁移漏扫Support目录是事实，旧报告的已过项不替代未跑此项。监督定位后立即停owned后端展开；唯一未提交后端WIP按SHA/字节原样移存`build/j-main-cont/b/j6-owned-virtual/wip/OwnedVirtualMIDI.swift`，不在Sources编译/不混本fix。其完整设计已在PLAN.md获批，但本fix审过之前不恢复。

### 独立修复对象

本地独立提交 **2915d6f8c24a6dd3a9c25bbd3bcb3a7117b475b1**（parent9f8），`fix(packaging): select verified SDK in panel checker`，仅4文件321增154删；**未push**，等待监督协调C ARM job资源后审推。开工/提交前fetch，origin仍9f8；hook0改、树clean。rework1/commit-identity.json逐4个Git blobs与受测SHA全部相同。

- 将9f8原严格SDKmetadata验证器**原字节**移到`Support/NativeDiagnostics/surface_sdk_metadata.py`，由现有copytree自动随artifact/diagnostics发布；configs原入口只compat re-export。Source/package是同一套验证代码，canonical文件bytes与9f8旧configs文件完全相同，不另写较松版本。
- 同一个`verify_status_panel_demo.py`先验证artifact manifest每个已声明resource的regular file/hash/路径不逃逸，再通过该helper按明确**1.4.0/1.5.0 allowlist**验证标准ZIP名/真实嵌入__version__/SHA/sidecar-source交叉一致。拒未知版本、wrong embedded SDK、hash/tamper、path/symlink及sidecar不一致，未导入SDK之前就失败。
- main从该已验证路径import并核SDK版本及__file__来自该ZIP；所有case子进程PYTHONPATH也取同一路径，不猜1.4，不读manifest任意版本自证。Profile/default/RemoteAPI/permissions/模式检查不改。
- 原`case`函数**28个assert**逐AST全同，除新增显式sdk_path参数及把那一行environment PATH替为验证所得路径；normal/stale/sigint/sdk-progress/default-refused原全部检查没有删/放宽，proof在ast-preservation-proof.json。SDK选择验证是前置加法，不以改模式预期换绿。

### 本轮真实红绿、真旧兼容与完整检索

证据根 **`build/j-main-cont/b/j6-retention/rework1/`**：

1. 原9f8包内原checker直接运行，真实exit1/ModuleNotFoundError，`old-9f8-red.log`重现CI漏项，无host启动/无新输入。
2. 重建新SDK1.5 Debug包`package15`，从**包内**script运行全部原9模式，**9P/0F/0skip**，`outside-checker15/report.json`：simulation/hardware各normal/stale/sigint，各sdk-progress，hardware default-refused；所有cleanup_failed0，硬件仅Debug double/无CoreMIDI资格。stale/default-refused预期caller exit1保留，不改成成功。
3. 只读核真旧`deliveries/bcr2000-surface-1.3-90406d4`原mainmanifest89个payload hash，复制到owned证据目录；测试copy里仅更新当前checker/helper及该copy的对应hash/scope说明（原目录/原manifest/资格完全不动）。原genuine Release runtime904、真实SDK14/源12ba ZIP c277eb0a78c2dc165aac7ab0384c00853376bf119df5906f65d8e724c6a9423e全保。**标注为“真旧runtime/SDK+新checker验证兼容”，不是原旧artifact再签收。** 原支持的`--simulation-only`四实际模式（3CLI+sdk-progress）**4P/0F/0skip**，`outside-checker14/report.json`。旧Release不支持Debug硬件double，未为凑9模式放宽边界。legacy14-copy-proof记源文件前后hash不变。
4. 新`test_status_panel_sdk_selection.py`4方法（旧228 Python断言不改）：同checker真14/current15资源选择；unknown/wrong embedded/hash导入前拒；escape/symlink/sidecar差异拒；build与shipped canonical helper函数身份相同。新4测试和原SDKmetadata6测试均全过；最终Python全量 **232P/0F/0skip，16.041秒**，python-full.log。ruff修改范围、compileall、全树格式read-only、diff全部exit0，ledger有完整argv/exit/墙钟。
5. **177个Sources/*.swift逐blob与已审9f8完全同**，unchanged-swift-proof.json；按监督认可不为Python/checker修复无因重播Swift，引用9f8真实872总=871P+1旧opt-in skip及J3 mandatory276573 actual0diff。此前cap/fixture/G6证据仍属于那份完全相同生产Swift，不伪称新CI。
6. 全仓（含hidden、所有文本类型，排除.git/build/binary ZIP）检索旧1.4 ZIP路径，完整all-repo-sdk14-reference-scan.txt：活跃checker两处已消；剩余只有明确真实1.4 Test fixtures/interop probe、pure formatter原1.4默认历史调用、**H_STATUS_PANEL_ATTENDED历史硬件文档**。后者按用户规则不改；没有盲改历史或版本字符串。Source/support/config没有其它隐式current-SDK1.4选择残留。

### 当前状态与下一步

2915完整本地可审，四blobs受测同/无owned代码/无CI架构混入。未retry旧902秒run，未以新测试scope掩盖ModuleNotFoundError；目前无2915远端CI。监督会协调C已批准ARM app结束/容量明确后再准push，避免主动叠加ARM需求。后续可只读评估delivery Intel/checks ARM且cache真架构隔离，但本fix没有改workflow/cache/300或20秒门。

owned组可在本fix本地完整且监督审过后恢复；不自动做GUI/J4。默认1.3/1.4七descriptor/四fixture/G6及F资格不改，根无commit、旧交付/F文档/原manifest/学习map/硬件验收/hostTODO/Pipe全部未写；无tag/Release。


## J6 组1返工闭合及组2 owned-virtual Release 后端（2026-11-17）

### 已推组1真实状态更正

监督审准2915后再次fetch成功、正常push main **2915d6f8c24a6dd3a9c25bbd3bcb3a7117b475b1**；精确CI **43946600272全部success，created2026-11-16T20:08:14Z→updated20:10:56Z，162秒**。监督保存`build/j-main-cont/supervision/ci-b-2915.json`并下载该run原native artifact；本方没有重复下载。原9f8失败run43940583710/902秒及真实ModuleNotFoundError不重跑、不删、不换起点。组1第一次集中返工已闭合；以下组2以2915为真实基线，未混checker修复或CI runner/cache架构改动。

### 组2独立本地对象与边界

本地完整提交 **90bcf6b883e3629f5ff330fd70a2443f807ad969**，parent2915，`feat(provider): add owned virtual rehearsal backend`，17文件1880增17删。开工/提交前status+fetch，origin仍2915，无并行远端分叉；hook最终0改、工作树clean。**尚未push，没有90bc远端CI**，交监督审阅后再推。SP锁5ffbac79699505a76298172e8e6f28f7de3df88b、Kit锁545ba46c3cb5298663c3dd12e53604a5a68da7a0均不变，均为已绿远端对象。

本组仅正式Release的显式`--owned-virtual-rehearsal`后端，不做GUI/J4、普通native重连/设备策略、学习map/预设/BCL/实体资格。用户及监督本组授权的实际CoreMIDI操作仅为创建、连接、发送至本进程自己创建的虚拟refs。真实设备枚举/选择/连接/发送均未发生；没有tag/Release/旧交付或F资格写入。

### 方法与所有权映射

- 新`OwnedVirtualMIDIGraph`实际拥有client/source/destination/inputPort/outputPort五个CoreMIDI返回refs及owner nonce、generation；`OwnedVirtualMIDIAPI`是封闭操作接口，不含全局枚举/搜索/任意目标/native factory。`call/create/ref/connect/publish/send/cleanup`在真实系统调用前验证refs属于本实例并记录实际调用尝试，不能根据名字推断归属。`SystemOwnedVirtualMIDIAPI`仅实现创建、读取自有UID、连接自有source、MIDIReceivedEventList、MIDISendEventList及释放；没有复用CoreMIDIService/reconnect。静态describe的早退路径不开任何client/port。
- 新`OwnedVirtualRehearsalDevice: SurfaceDevice, SurfaceInputObserving`不实现MIDIService、端点管理/BCL/SysEx接口。`start`在Session及合同安装后发布连接，ready后才开私有peer；`peer`只接受typed control/value及disconnect/reconnect，input经**真实MIDIReceived→自有input port callback**，不是直接调用Session.receive。私有FIFO和credential stdin分开，行/缓冲/批量均有界；来源不可切到Mock/普通native。visualizationOnly、未知control、relative/NRPN或原始bytes/foreignref均无准入路径；fixture结构可表达绝不授予真实map资格。
- `send`只把当前map可表达的typed显示消息送到自有destination；sink回调只记receipt，永不转输入。系统发送失败撤销route、交现有receipt失败处理，不retry。headless `hardwareLifecycleFeedback:false`原样保留；write策略与display权限双门、input/renew/reset固定拒绝及J7 current-core/private receipt语义未改。
- Graph先做canonical换代/断连后发布fault；callback ticket容量256覆盖CoreMIDI→graph→MainActor真正完成/拒绝，全成功/错误/weak-self/释放路径归还一次。消费前再核graph当前connected/generation/sourceID/localVirtual provenance及overflow，不能拿尚未发布的旧Session snapshot放行。stale callback、过度handoff lag、解码/overflow可见拒绝；无全局重连或fallback。
- `cleanup`仅反向释放已创建refs，失败保留unconfirmed refs和可见失败；不确定释放不自动重试，stop非零失败可见。实际生产factory分支记录owned=1/native=0；每条audit带owned_virtual_rehearsal/physical_evidence=false，created_refs及每次调用refs可逐项重建归属。
- `BCRHardwareSurfaceControlAdapter.Mode`是不可变显式physical/ownedVirtualRehearsal；profile/publishedContract/init/refresh及两层install透传。显式owned专用`bcr2000.owned-virtual-rehearsal/1.5`+session.owned_virtual_rehearsal，ready/discovery/profile/日志/SDK诊断都标非物理。retention仍独立，capoff七工具，N才八工具。Provider1.0默认ready/旧发现与错误门不变；manifest默认surface contract仍1.3、SDK metadata真实1.5，不伪报默认1.5。
- 新source边界check进入原`check_domain_boundaries.py`，不是新CI job；明确拒全局enum/lookup及别名/native factory，实际源注入负控会失败。`Package.swift`仅给Core测试target增加Provider adapter测试依赖，以便阻塞消费case核真实合同input_sequence；无生产target层级变动。packager仅随包多带当前OWNED_VIRTUAL_REHEARSAL.md。旧Session/Engine所有算法一字未改。

### 真实红绿及overlay因果，未用宽松总数消差

证据总根 **`build/j-main-cont/b/j6-owned-virtual/`**；早期新harness的snapshot层级KeyError、SDK capture把dict当tuple、首次wrong binary path均作为基础设施错误保留，不冒称产品红。首次staticdescribe漏传owned mode是真正接线红，已补透传。原final/881和5P、final2/884和5P均保历史，不拿早期输出冒最终格式后对象。

实际Release初测write+display总数2而新harness误期望1。监督亲裁后以**同顺序旧fixture**证明：2915 Session/Engine原blob未变，input45→显式display64→disconnect/reconnect时旧queue0、echo无、合同inputs/feedback清空且零lifecycle发送→**新实际input46**生成新代软件origin显示64。它来自native retained desired-display overlay，非旧queue/cache/echo沿用，未改变原Engine，也未上移到Kit。测试`RetainedOverlayGenerationTests`断言新source=hardware/context新epoch/endpoint新gen及ID，parameter46/input_sequence1、合同feedback仍{}。真实Release两协议正例精确记录两次send：显式1+新输入纠正1，input_generations=[1,3]、display_plan_generations=[1,3]、receipt两次[176,81,64]；connected初始0、disconnected/reconnected维持1、stop维持2，每个lifecycle节点增量严格0。observe或无display其余三组合严格总0，没有把断言放成>=。

自审发现原256计数只覆盖graph队列、不含已排MainActor Tasks，监督批准在本组bounded承诺内补齐。**handoff-old-red.log**真实257次逐个排空graph而阻塞MainActor，旧实现未fault且接受257个callback（四真实失败）。修后新case连真实SurfaceSession及硬件合同，精确callback0/axis0/latest_input_sequence0/inputs{}，fault换代断连，pending tickets最终0；另ticket重复完成/释放仅归还一次。一次新增native journal误断言sequence0产生测试表达错误：journal本来包含一条context.changed；改为精确该kind一条，同时原真正合同input_sequence0断言始终保留，没冒作产品缺陷。九个OwnedVirtualMIDITests、两profile tests、一overlay test共新增12个native真实case；原872断言未删/放宽。新增三Python source-boundary tests含故意枚举/lookup/native factory/别名及owned factory分支负控。

提交hook首次发现新增untracked Swift文件两处排版未被此前format --all纳入；hook拒提交后仅缩进/换行变动。`final3/hook-format.diff`及format-only-proof证明全部非whitespace bytes等同；不能用git diff -w空作证明（行重排仍显示diff）。最终格式后重新真实全量native及Release构建/包外验证，下面结果/17blob identity全对应最终对象。无amend/reset/stash/跳hook。

### 最终受测身份、检查与包外证据

**最终根`final3/`**含complete.diff、source-identity/commit-identity、boundary-proof、ledger/release-ledger、raw operations/scenarios/J2/三G6/真实Release包及各日志；17个提交Git blobs逐个SHA256与受测bytes全等。`unchanged-verification-references.json`精确引用final2同byte Python/client/旧transport/portable/commands/managed验证，不为末次纯Swift排版无因再跑那些不变脚本。

- 最终`python3 configs/macos_workflow.py test`实际 **884总=883pass/0fail/1原实机opt-in skip**，五包12/415/314/38/105，run-hzs4z99a、40.4秒18worker（同机并行Release编译），原mandatory J3独立366旧leaf重放**53files/625catalogues/276636 actual operations/0diff**。原严格negative children仍要求异常退出，绝不仅record不fail。
- final2完整Python **235P/0F/0skip，16.370秒**，client **6P/0F/0skip，3.051秒**，其源码/断言与最终对象全同。模块/portable/commands/managed、最终所有staged文件format、cached diff检查均exit0。没有新CI runner/cache/超时/断言变更。
- **真正Release**由格式后原源构建、受管SP5ff/Kit545，final3/package-release；从包外跑owned verifier **5P/0F/0skip**（现代observe/write×display4门+旧协议write/display）。每个进程实际创建五refs、connect2/disconnect2/dispose5，publish input2，所有实际调用参数仅属于其created_refs；native factory0、无enum/lookup、所有pending tickets0、cleanup refs[]/failures[]。SDK1.5诊断capture/verify明确rehearsal=true/physical_evidence=false/hardware_qualified=false。普通Release原Debug hardware环境仍exit2拒绝。
- 同一最终包内status-panel checker真实`--simulation-only`原四模式 **4P**；旧Group1严格sidecar/ZIP选择有效，SDK1.5 ZIP仍0a215f51e5b29ab5ec63c972148d4a3834467bb0111488f9220e8c23070a9e01。编译前包manifest诚实记录source_commit2915/source_dirty=true，不能冒作clean90bc产物；J8最终stage需从clean远端对象重建。
- final2原surface transport **20P**、hardware Debug替身 **16P**、catalogue **14P**全绿。末次仅Swift排版，无行为或测试修改；老矩阵原件保并按hash引用，hardware永远是替身，非实体资格。
- 最终静态原default simulation **36984B/SHA f1045e601baa94787c759acc0c08e6c9b3fa293d1c0fa5de1af8e6a71e4e2681**、hardware固定TEST-ONLY map **14783B/SHA d31beafe69273c6ddee90c236d36cb23718cc18900bb52554b234ad524a4b15e**逐bytes同旧基线、各7descriptor。四published fixtures原bytes不变；Runtime SDK不含历史test fixture。
- 最终场景 **20pass/10NA**，原fixture546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384；J2 **20scene/23owner pairs、44actions/88执行、52samples/55expect/0diff**。三真G6与B仓build/g/g6/{provider-before,gui-before,nested-e615}.json逐bytes相同 **386/175/970B**，SHA仍b444b5141a82fcf045ee0f3b2bbb5834ff70fdf1c4ca8557863034743ffccb6c / 3f865a5d2fb7d27145c4967a59ce963cb23ca6bb98d27c2cb4c2b4064895c3b7 / d30cf83a2b138fcdcb028da3e03c11dccb6eed84f77ec05bc9175383eac4e6ff。

当前仅等待监督审本地90bc并裁定推送；后续精确SHA CI仍须包括queue的created→updated<=300秒，没有豁免/重试旧run。标准CI会运行新native及source-boundary用例；本组实际Release-owned进程矩阵是以上独立本地包外证据，未冒称它已在远端CI执行。未开始GUI/J4，不改旧F/INDEX/qualification/硬件验收/host TODO/预设map/Pipe/同名旧host；根仓无提交。


## J6 组2第一次集中返工：全入口有界、严格批验证及终止/不确定连接（2026-11-17）

监督及只读复审发现90bc的五类缺口，**90bc未推送**。本次按完整组集中返工1修复；不碰Session/Engine/通用codec/Provider已发布Schema/GUI/J4。当前HEAD仍90bc、origin2915，工作树仅8个本组修复文件，`build/j-main-cont/b/j6-owned-virtual/rework1/final/source-identity.json`给逐文件受测SHA；**未新增commit、未push，交root+readonly复审后再按裁定落对象**。前述90bc本地884绿不能替代本轮结果，也不代表架构安全边界已通过。

### 本次真实红原件与边界

- `rework1/old-90-red2.log`在原90产品上四方法**17个真实失败**：`[0x20B05105,0]`混合批及`0x20B05185`/data1高位被通用宽松decoder部分接受/归一；receipt洪泛后84条failure且不撤route；disconnect throw后仍connected、恢复/cleanup再断连，实际disconnect2；不确定dispose残留后public Device.onConnection同步重入能reconnect/send，重复stop返回[]。最后一项是**设备/graph公开测试接口的防御性终止缺陷**，没有冒称正式Provider stop后发送实机漏洞。
- `rework1/old-90-peer-red.log`在原90真实匿名FD、MainActor阻塞而Reader多次读入：80条private命令后来全部publish、80个callback被接收、不fault，四个失败。不是只数buffer长度的假负控。
- 第一次编写新terminal负控用了在非throw callback里的XCTAssertThrowsError，产生编译类型推断错误；`old-90-red.log`保为测试基础设施错误，修为显式do/catch并先清callback避免递归之后才取得上述17F，未冒作产品红。

### 新入口预算及取消所有权

新增设备专属`OwnedVirtualIngress.swift`，不进Kernel。`OwnedIngressBudget.reserve`返回一次性ticket，显式finish/释放均幂等，容量持到真正consume/reject；超限先关闭budget，release有非负前置约束。固定tasks/units/bytes三维上限及peak/current/rejected审计都可见。bytes字段明确其计量：raw UMP bytes（每word另有固定上限timestamp/decoded view）或UTF-8命令payload，不把它冒称进程resident memory。

1. Native input独立256 tasks、65536 words、262144 raw bytes，原MainActor完成前不归还；严格批验证后入队，consume前仍查当前graph generation/ID/localVirtual及封代状态。
2. Peer独立16 tasks、64 commands、65536 UTF-8 bytes；未完成行buffer另有65536B上限。Reader每次read在任何MainActor Task之前保留首次读入时间及scope，跨read残余行保最早first-byte时刻/代次，不在MIDI publish后洗成新鲜。每个命令消费前复核2s lag与canonical scope；超量或过时一次性关闭peer FD并封代，后续批续项不再publish。停止或weak-owner路径仍归还ticket。
3. Destination receipt独立64 tasks、4096 words、16384 raw bytes，在queue.async之前预留。原input预算不被sink挤占；保存receipt全局上限4096 words，**跨上限整批拒绝**，不先append一部分、也不无限append failure。故障入口先原子封scope，最多排一个fault，已经等待的input/peer不能凭旧Session snapshot通过。
4. Notification入口先用缓存的本实例source/destination refs过滤；无关通知不排Task、不查UID。相关通知共享单pending slot/dirty标志，安全合并且每次check后可公平排下一次有界pass，避免丢掉check期间再次发生的变化。所有未知对象不做全局lookup/枚举。
5. `OwnedIngressControl`只是设备transport入口的锁保护generation/ownership/terminal准入镜像；canonical仍在graph serial queue。callback封代携带其原generation，延后fault若已经不是原代就不撤销后来的显式新route。call ring固定4096、failure ring固定64（reason截256字符、去重及drop计数），receipt及pending-attribution各<=4096，issued/owned refs最多五个；没有无界event/failure sidecar。

### 严格wire及跨代receipt

`OwnedVirtualWire.decoded`只在此owned路径接受完整group0 MIDI1 CC/note单word、七位data字段、timestamps数量一致的**整个批**；unsupported/truncated/mixed/highbit整批故障，不再用“decode非空”决定准入。原`MIDIModels.swift`通用codec与2915逐blob完全相同，原宽松行为不改。

`SystemOwnedVirtualMIDIAPI`复制有界原始UMP words及每word原packet timestamp。显示send使用本实例唯一单调timestamp票据，在调用系统前记录原generation/预期word；sink凭原timestamp+word归属，不拿callback到达时的新generation猜原send。audit新增`display_receipt_records`分清raw_ump_words/raw_timestamps与normalized_midi1_bytes，附destination ref/owner/localVirtual、send_generations、callback_generation/current_scope。旧`display_receipts`明确仅normalized MIDI1 view。晚到的gen1 receipt在gen3 callback只历史、current_scope=false；它永不变input、parameter或新scope证据。

真实Release两write+display正例额外逐断言raw UMP均[0x20B05140]、send generations [[1],[3]]、callback generations [1,3]、真实packet timestamps>0，terminal audit所有current_scope=false。旧高位/混合输入拒绝不是重编码出一个看似合法的“原wire”。

### 不确定连接、终止及同步重入

`detach`先logical connected=false、generation换代/入口撤销，再尝试一次system disconnect。throw保connection_uncertain=true，fault/cleanup不再隐式disconnect；不确定connect亦禁止重复恢复或复活未确认refs。确认成功的显式重连仍可用原自有refs；未知连接状态须新进程实例，cleanup只反向dispose本实例refs一次。

Graph stopped在cleanup IO之前设定，send/publish/reconnect/start及callback准入都核terminal，Device peer/send及每个peer batch续项同门。清理期间重入stop明确返回cleanup_in_progress不冒成功；结束后重复stop返回缓存原失败结果。Device.onConnection同步重入stop/reconnect/send，以及Graph.dispose同步重入stop/reconnect/send，都有实际负控，不能靠残留refs复活。所有IO callback边界前复核canonical/封代；blocked UID读取期间若receipt入口已经撤scope，outer send在真正MIDISend前取消，**send0**。

### 本轮最终检查、原件与身份

证据根 **`build/j-main-cont/b/j6-owned-virtual/rework1/`**。最终8文件完整diff与身份在`final/{complete.diff,source-identity.json}`；`final/boundary-proof.json`含实际raw receipt/代次、预算归还、原byte比较与未变检查精确hash引用。代码已冻结供复审，未混未授权新块。

- 最终native **896总=895P/0F/1原实机skip**，五包12/427/314/38/105，run-n2k3e_v1，26.0秒18worker。原mandatory J3独立366旧leaf重放**276810 actual operations/0diff**，完整raw operations和legacy-replay-proof保存，严格negative children照旧必须异常退出。
- Owned方法由原9变21，本次新增12方法，`expanded2.log`21P/0F/0skip，0.22秒。包括真实Session+hardware合同的callback0/axis0/latest_input_sequence0/inputs{}，阻塞FD多read、first-byte+迟newline过期、terminal batch续项、publish/connect/disconnect/UID错误、unrelated10000零排队/owned10000安全合并、receipt独立入口10000批洪泛/UID边界send0、4095+2整批拒绝、cross-generation原timestamp归属、call ring4096。所有budget实际消费后pending tasks/units/bytes归还0，fault有界，原9已有断言未删/放宽。
- 从最终格式后源码构建真正Release及包外**完整原5矩阵5P/0F/0skip**，原件`{release-ledger.json,package-release,release-outside}`。每进程真实五ownrefs、native factory0，仅调用这些refs，dispose5，无global enum/foreign target；正常两个write+display总2=显式1+新input46当前代overlay纠正1，generation [1,3]，每个生命周期节点增量0；其余三门精确0。remote3拒绝/反馈不改参数及input_sequence/retention独立/SDK非物理marker原断言全部保。
- 本次真实Release所有新input/peer/receipt/notification pending最终0、failures[]、unconfirmed cleanup refs[]，raw receipt actual timestamp/代次断言全通过。包内旧status-panel `--simulation-only`四模式**4P**，仍使用严格verified SDK1.5，不重现组1路径漏项。
- 按监督要求，不为未变旧Python重跑235全量。旧235P/client6P、surface20/hardware16/catalog14都保原hash引用并如实分阶段；本次实际重跑受影响source-boundary三测试**3P**，实际source闭合/故意enum+lookup+alias/native factory负控都真过；修改的Release verifier已真实执行五进程。Python测试文件/其它脚本未改断言。`ruff check` CLI修改范围exit0；第一次错误使用python -m ruff因该Python环境未装模块，日志保为环境错误，之后用已安装CLI实际通过，未把失败冒绿。
- boundaries/portable/commands/managed SP/format/diff全exit0，完整argv/env/exit/墙钟在final/ledger。无workflow/cache/测试超时/300秒门变动；本机portable只是图检查，不冒LinuxCI。
- 三真G6仍与B仓原build/g/g6/{provider-before,gui-before,nested-e615}.json逐bytes同386/175/970；原SHA不变。default simulation36984B/SHA f1045e601baa94787c759acc0c08e6c9b3fa293d1c0fa5de1af8e6a71e4e2681、fixed-map hardware14783B/SHA d31beafe69273c6ddee90c236d36cb23718cc18900bb52554b234ad524a4b15e，逐bytes同原，各7工具。
- 场景20P/10NA、J2 52samples/55expect/0diff，原fixture546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384。Session/Engine/**MIDIModels通用codec**逐blob同2915；四published fixtures/SDK/schema/锁均无修改。包manifest诚实为90bc/source_dirty=true，不冒已审clean新对象，J8仍须clean最终SHA重建。

当前等待监督及只读复审，不先推90bc、不自动GUI/J4。本组为软件/自有虚拟端点演练，未连接/枚举真实端点，未授实体map/硬件资格。旧F/交付目录/INDEX/验收文档/学习map/预设/hostTODO/Pipe/同名旧host全部未写，根无commit/tag/Release。


## J6 组2第二且最后集中返工：同批每条peer命令的时间复核（2026-11-17）

监督与独立reader已将上一轮各P1项全部Closed；剩余P2是此前报告/文档“每条命令前复核2s”与当时`consume`实现不一致：lag仅在for外检查一次。正式可达的同批reconnect（已connected、原代不变）→input，前条同步report慢写可跨过2s，而第二条仍publish且获得新的MIDI接收时间。这是owned-private-peer新路径的时间门缺口，**不扩大成实体注入/正式Provider stop发送漏洞**。

本轮严格只移动Device原两行lag检查到每条命令循环内：stopped→finite/非负/<=2 lag→原generation门→执行；没有新阈值、没有改2s期限或任何其它策略。P1另外6个文件SHA逐一不变；只Device与新增一个负控测试改变，`rework2/p1-closed-preservation.json`与`p2-product.diff`精确证明。原Session/Engine/通用MIDIModels、合同/权限/SDK/锁/G6/fixture都不改。

### 无sleep的真实红绿

新增`testEveryPeerCommandRechecksReadTimeAfterSynchronousReport`在真实匿名FIFO一次写入同批reconnect→input，真实SurfaceSession及hardware contract已安装；注入clock起始100，只有第一条reconnected同步report推进3秒。没有sleep、没有把时间阈值放宽或靠scope切换制造拒绝。

- 修前P1原Device source SHA核等并留存`rework2/device-before-p2.swift`；`old-p2-red.log` **1方法8F**，实际report1、system connect仍原1（同代），fault0、publish1/callback1、axis5/input_sequence1/inputs{encoder.1.1:5}，证明旧批内第二条被洗成新鲜并进入合同。
- 只移两行后，同一测试`p2-green.log` **1P，0.008秒**：report1、connect仍原1，过期fault恰1才使route换代，publish0/callback0/send0、axis0/latest_input_sequence0/inputs{}，ticket tasks/units/bytes全0。没有“只看到overflow计数”的弱证据。

### 最终完整对象与检查

按监督要求形成独立本地fix对象 **3b5725be4aa7466590f58b16d21913fc3e1ef077**，parent90bc，`fix(provider): bound owned MIDI callbacks and peer freshness`。这一对象含已审P1完整修复及本P2微调/负控；8文件1071增278删。提交前再次fetch成功origin仍2915；hook0改、树clean，`rework2/final/commit-identity.json`逐8提交Git blobs与最终受测SHA全同。**尚未push，等待root+readonly最后复审；90bc从未单独推送。** 没有amend/rebase/reset/合并/临时放宽门禁。

最终证据 **`build/j-main-cont/b/j6-owned-virtual/rework2/final/`**：ledger/release-ledger、source-identity/commit-identity、complete.diff、cumulative-from-2915.diff、boundary-proof、旧leaf原始ops/legacy-replay、真实Release包与包外报告、场景/J2/三G6。

- Native **897总=896P/0F/1原实机skip**，原896完整保留再加本负控，五包12/428/314/38/105，run-vwd8adku，38.3秒18worker（同时Release编译）；独立366旧leaf **276804 actual operations/0diff**，原strict negative gates保。
- 最终Release从格式后同一源真实编译，原五协议/双门矩阵 **5P/0F/0skip**，raw UMP/真实timestamp/原send代次/历史scope及全部pending归还0断言仍过。两个write+display精确2发送（显式1+新input46当前代overlay纠正1）、其余三门严格0；每个lifecycle节点增量0，remote3拒绝、input/parameter隔离、retention及非物理marker不变。
- 同最终包内status-panel原四模拟模式 **4P**；没有用旧包结果替代本轮Release。manifest仍如实90bc/source_dirty=true（构建时尚未commit），不冒clean3b对象，J8最终clean重建待后续安排。
- 场景20P/10NA、J2原52samples/55expect/0diff；三真G6仍原386/175/970B逐bytes相等，default simulation36984B/hardware固定map14783B原bytes各7工具全同；boundary-proof有完整SHA与比较路径。
- boundaries/format/diff全exit0。没有再跑未变235 Python/client6/老20/16/14矩阵；P1三source-boundary tests与ruff CLI实际绿、原全量脚本及asserts字节均未变，按前节原hash引用，不虚称本轮重新全Python。其它6个已Closed P1文件逐SHA未变，没有趁最后一轮改策略。

本组两次集中返工已用完；当前仅交最后复审，不先推、不展开GUI/J4。所有结果仍为软件/自有虚拟端点演练，无真实端点枚举/连接或实体资格、无旧F/学习map/硬件验收/TODO/Pipe/同名旧host改动，根无commit/tag/Release。待审通过后才按监督节奏fetch+正常push并核精确新HEAD CI整套created→updated<=300，保旧失败run不重试。


## J6 组2最终审推/精确CI通过；组3仅只读方案（2026-11-17）

root与owned_review已将P1/P2最终复审全部Closed，监督亲核18组内文件受测身份、Session/Engine/原codec与2915同blob及三G6原bytes，proof `build/j-main-cont/supervision/b-3b57-personal-proof.json`。获准后再次status+fetch确认origin2915，正常push **90bc+3b57完整修复组一起到main**，没有先推未审90bc。精确tip **3b5725be4aa7466590f58b16d21913fc3e1ef077**，当前HEAD=origin/main，树clean。

精确CI **43966638212** 三job（checks/delivery/core-linux）全部SUCCESS，created`2026-11-16T22:05:43Z`→updated`22:08:54Z`，**整体191秒含排队**；`build/j-main-cont/b/j6-owned-virtual/rework2/{ci-initial,ci-final}.json`保原始起点/完整jobs/whole_seconds。未取消、未retry任何旧run，9f8的902秒失败仍保。CI实际使用现有Debug delivery检查；本机Release-owned5矩阵不冒作已在CI执行。

监督独立下载/核该run nativeartifact，**CI 896P+1原skip、276813 actual Kit operations/11process/478catalogues、独立旧oracle0diff**，proof `build/j-main-cont/supervision/b-3b57-ci-mandatory-proof.json`。这与本机897总/896P+1skip、276804实际ops分标，不拿一个数字覆盖另一个。按监督消息未重复下载nativeartifact，本方只查artifact inventory与job stdout。

按监督随后指令，仅只读准备GUI组方案 **`build/j-main-cont/b/j6-gui/PLAN.md`**；15个当前Git源码blobs读核与plan SHA在同目录`read-only-source-identity.json`，当前plan SHA047af6f80e7407eb118eaef5afbe154c8e03cc03b9215ad447c190f3714547ae。未创建/启动GUIApp、model、server或任何MIDI；没有产品改动/新测试。

方案明确：实际.app/WindowGroup的同一ConsoleViewModel→ConsoleDeviceWork.session→既有adapter/display入口；独立surface-only最小display endpoint及匿名FD，不另起ProviderService/Session/Mock wrapper。App StateObject取消eager LanguageSettings.shared默认值，纯launch解析先于owner构造；DeviceWork在任何对象创建前switch immutable mode，虚拟分支固定MockOnly、普通分支才有midiService??CoreMIDIService。旧凭据同样分流：虚拟分支显式DisabledMCPCredentialStore+MCPController永久disabled，绝不走mcpCredentials??Keychain/default arg；display FD只进新controller。低层source/adopt/endpoint/preset/restore/输出路径均以固定模式拒绝，既有GUI默认保持。方案含真实Release GUI+真实SDK subprocess正常/失鲜/信号/真实清除拒绝及丢回复caller证据，并明确contract默认1.3、独立retention才1.5，不误用hardware owned-rehearsal cap。

组3仍待root审形状授权才实施；不J4、不改硬件资格/学习map/F/真INDEX/Pipe，根无commit/tag/Release。


## J6 GUI 组3部分实现归档，J4主线前按manifest停放（2026-11-17）

GUI组3按已审PLAN开工后尚未完整验收，未提交半块。真实Release App第三探针已修复前两次SIGTERM不退出（RunLoop排空后才AppKit terminateLater），后来的framecommit-release-probe取得同实际WindowGroup/ConsoleModel/Session的NSView64→23→cleanup rest0可见差分，parameter arm.j1一直0、contract input_sequence一直0、native factory/Keychain构造0，进程实际exit0；记录采样时刻、getter/snapshot/imageSHA，不以初始64冒变化。前两次退出红及一次截图落后getter的差分红全部保留。Mock IN17是host发往Mock的display计数，不冒用户gesture或共享输入序号。真实CLI全矩阵/真实gesture与所有cleanup失败分支仍未完成，未冒作GUI交付。

按root授权，`build/j-main-cont/b/j6-gui/wip-before-j4/manifest.json`锁定13自身修改+3新增、基线3b57与每文件byte/mode。root亲验归档后，只按manifest恢复13原3b Git blobs并移走3新增；restore-proof逐hash证明source==3b且当时status clean。所有GUI代码/PNG/故障保留；将来须逐hunk合入J4后HEAD，绝不整文件覆盖当前Session或重放已修语义。未恢复GUI、未改资格/map/旧F/真INDEX/Pipe。


## J4 完整影子接线与独立调度候选：当前字节集成验证，未切换（2026-11-17）

当前HEAD=origin/main **3b5725be4aa7466590f58b16d21913fc3e1ef077**，本组15文件未提交。SP锁仍5ffbac79699505a76298172e8e6f28f7de3df88b；经root核共享精确CI后受管锁Kit **49ad4a7b8aa1160b9369733f0c8681647a41cd51**（包含766a正式反馈API，Conformance新增仅Tests使用）。D9 acquisition/verify均有日志，不从dirty开发clone直编。**产品始终native决定**，没有J4 cut、生产旧算法删除、commit、push或新CI；本机141.89秒不冒作远端含queue/cold的300秒签收。

### 方法/所有权与严格比较

`SurfaceSession`在原message生成、调度、原一次device.connection getter、授权/fullpreflight、send admission与原receipt/bookkeeping处记录全原事实并执行独立CorePlan影子；`FeedbackScheduler`只在原initialize/enqueue/cancel/drain/failure/clear边界记录输入和独立native结果，原桶/FIFO/merge算法仍决定。`FeedbackJ4Shadow`保whole payload/origin/scope/endpoint/captured evidence、完整authorization方向union/fresh native proof/receipt当前性；每个真实Debug比较无论是否导出raw都会precondition失败，不是仅挑导出方法断言。capture、dispatch、authorization、preflight、receipt、summary六个真实candidate变异子进程均在其门失败；不把观测行算算法对比。

保原发布字段时点、notification ownership与semantic route serial区别，原echo/current-core→private accepted hook→monitor顺序、overlay窄回滚、J7 current receipt、queue/cooldown/Mock规则不移。完整raw保source/context/provenance/可选字段null与unknown区别、实际ID/时间及顺序，初始化/dispatch均含FeedbackPolicy四字段（enabled/messages_per_second/burst/error_cooldown）。新的Plan不造语义clock/ID；诊断cursor不成为授权scope。真实attempt指进入SurfaceDevice.send admission call，底层native是否尝试/physical bytes/真实observation保持unknown，不把预检throw或adapter返回当物理发包证据。

`J4SessionSchedulerArchiveReplayTests`仅Tests依赖共享Conformance，独立候选从空状态推进；native output在全部input演化后才读作对比，绝不seed/correct候选。候选以自己的whole item、whole map与原fresh getter事实生成自己的plan/gate；原早退未取getter时保持not_run，candidate-only输出如实unexecuted。每条canonical input再编码/冷解码给独立cold状态，**每步完整typed SchedulerStep==**，pending/drained/proposals顺序不sort，原ID/time/metadata不mask。生产target没有SurfaceDeviceConformance依赖/导入。

缺proposal不再宽泛归alignment：必须候选自身whole acceptedCache[key]==actual，并有此前真实matched/current accepted receipt引用，否则throw；缺cache/错wholeitem/缺receipt三个真实负控绿。匹配的own item/plan若receipt无法绑定或fresh gate拒绝实际attempt则严格失败。真实policy差异和原生strict-plan零差分开，不能用候选局部bucket零差冒整个Session零差。

### 资源红、因果索引修正及无损原始记录

证据根 `build/j-main-cont/b/j4-shadow/`，具体方法/原始schema见COMPARISON_METHODS.md。原native run-8e_67fzi **899总=898P1原skip、原生22.8秒**确实绿，后来Session候选worker资源失败导致整命令exit1；两者分层，不冒整套绿。自有PID91300的RSS56326016KiB后明确SIGKILL；原command/resource-stop保留。

“steps数组累积是主因”仅最初假设。首版streaming同最大raw81,772,989B仍在catalog前2.390秒达到2117072KiB cap被仅自有worker守卫停止，实证首热点为Foundation完整ScenarioPayload解码的autorelease临时对象。改为逐行autoreleasepool（非Objective-C平台直接执行闭包）、轻量JSONSerialization因果头+原Data保存后，同原最大child61816 **95.705803秒/232320KiB/exit0**；原输入内容与策略不改。

无损catalog只压缩诊断：whole typed item/plan/string literal、immutable proposal composite ref、精确state replace/append，所有语义ID/time原值仍在；不是用hash替代比较，不清awaiting/不改dedup来消内存。`J4LosslessCatalogTests`13个真实step覆盖waiting/ready/held/desired/cache/denied/failure/alignment，逐完整JSONValue等于49ad原encodeStep；literal `$catalog`、UInt64.max字符串、负原time及null/unknown均保，缺字段/错ref/重复/gap/未知schema实际throw。独立展开器在Tests/J4Support，first-unmatched-large/54..58保proposal18已matched→whole相同request dedup→unmatched receipt的完整链。

原47process同raw全archive首轮159.069698秒、全部exit0。收紧缺proposal因果门并加实际sample/计时后，大输入优先调度4worker，**118.731576秒、峰值233808KiB、27045完整typed current/cold steps**全过；8688direct+136queued/7976 own gates/8624admission receipts/23981catalog。原2501policy/alignment原件保留。sample仅自有PID476、2秒、exit0；最大owner cold canonical decode44.514017秒、current apply0.317939/cold apply0.463569、typed compare0.710483、catalog6.995364，未凭猜测改共享Core。

另自审发现旧queue diff说明取owner最终history，会混入后因；投影数值本身不受影响。按root裁定改为每原queue ordinal即时cause refs快照。重放原三process覆盖全部47queue deltas，除说明字段外逐JSONValue与旧报告全同；当时先因40项observe retained intent、6项accepted-cache dedup、1项rejected-intent clear，没有用后因补早差。`causal-snapshot-focused/queue-delta-causal-proof.json`逐原行/全值；旧2501的最终history明确仅早期诊断，不能作准确先因证明。

### 最终当前源码完整集成结果

按root授权冻结格式后当前源码，只做一次fresh integrated whole workflow（新producer、不是复用旧899 raw）。证据 **`final-integrated/`**，`command.json`实际整命令exit0/ **141.889997秒**，`all-source-before.json`+后核对全部tracked源码字节不变。原900s内部共同deadline/原CI整套300秒门均未改。`review/{summary.json,tested-identity.json,complete.diff,raw-manifest.json,first-differences.json,queue-deltas.json}`给完整对象/diff/原始records/hash/首差和全差。

- 原生 **900总=899P/0F/1原实机skip**，五包12/431/314/38/105，run-f7nt1w48，原生24.3秒18worker；新catalog方法并列，所有旧assert/fixtures不改。原J3 Tests-only366旧leaf独立重放 **276825 actual operations/54raw files/627catalogues/0diff**。
- 完整plan/phase strict shadow **53036算法比较/0diff**；**17495观测**严格另列，native MonitorEvent **10453**亦不计算法步。六phase真正变异children各 **exit-5** 且命中命名门，positive **exit0**。
- 原桶子块 **202owners/727ops/0diff**：init202/enqueue120/cancel123/drain56/failure5/clear221，ordered projection与cold全状态均严格保。
- 全Session **47原process/26997 canonical inputs**，逐完整typed current/cold相等，**8685direct+136queued、7934 own fresh gates、8621实际admission receipts、23943catalog entries**；worker资源caps均未触发、峰值 **234768KiB**。完整比较层独立于原native值owner。
- 新producer真实policy/alignment差异 **2618**：828whole accepted-cache dedup、828其后receipt unmatched、822native direct disposition与candidate dedup、88native observe withdrawal、47queue deltas、5candidate-only缺原fresh snapshot。它是新真实输入结果，不能拿旧同raw2501覆盖；全部原件保留。47queue当时cause均非空，仍交root裁定policy/采用边界，不把非零称零。
- 场景 **20P/10NA**、原fixture SHA546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384；J2 **20scene/23owner pairs/44actions88执行/52samples55expect/0diff**。三真G6对B仓build/g/g6原件逐bytes **386/175/970完全相同**，原SHA不变。
- 当前同Debug binary实际catalogue矩阵 **14P/0F/0skip**；default simulation36984B/SHA f1045e601baa94787c759acc0c08e6c9b3fa293d1c0fa5de1af8e6a71e4e2681、hardware固定TEST-ONLY map14783B/SHA d31beafe69273c6ddee90c236d36cb23718cc18900bb52554b234ad524a4b15e，逐bytes同旧、各7descriptor。所有tracked Fixtures19文件逐byte同HEAD（含冻结合同fixture），未改发布原件。
- Python完整 **239P/client6P** 在python-all独立真实记录；格式后只重跑受影响integrity4及静态，不无因重跑全部Python。final-static/ledger实际10门全exit0：managed SP/Kit、domain/owned边界、portable manifest、commands、format、ruff CLI、integrity4、diff；Mac portable图检查不冒Linux编译。一次错误python -m ruff因该Python环境无模块，保为工具环境红，随后现有ruff CLI真实绿。

尚有一项明确格式审查边界交root：common canonical Codec及bucket native envelope为closed schema，但Session原生raw reader目前尚未显式核顶层schema_version/六key闭集（原writer固定生成合法shape，已有raw与上述严格typed结果未受影响）。**没有把未知Session envelope版本拒绝声称为已证负控**；当前源码冻结不自行追加范围，待root裁定是否补最小Tests-only格式门与对应分层验证，再决定cut。全局仍native primary，无远端J4 CI/新Release/硬件资格。未改学习map/预设/hostTODO/F/INDEX/Pipe/同名旧宿主，根无commit。


## J4 统一原始记录完整性集中返工完成（Tests/helper，产品不变，2026-11-17）

root及独立reader完整审查未发现新增产品安全缺陷，确认native primary/原一次getter/accepted-hook前置/完整proof/Tests-only候选/cold typed及三G6成立；本次统一集中返工仅补原始证据的格式/覆盖，**不修改产品、不再跑900 producer、不cut调度**。前节“Session envelope未知版本拒绝尚未证明”已由本节补齐，原141.889997秒producer及所有原始raw仍原封保留，不能冒为新版guard生成的新producer。

最终交审根 **`build/j-main-cont/b/j4-shadow/review-guard-final/`**：`source-identity.json`逐5个Tests/helper的producer→fixed SHA、4个产品source原SHA；`guard-only.diff`为精确5文件增量（从旧完整diff重建producer新文件后先逐SHA核真，再生成diff）；`complete-current.diff`保整组影子当前diff；`summary.json`完整各case/资源/覆盖/比较。4产品文件SurfaceSession/FeedbackScheduler/FeedbackJ4Shadow/FeedbackJ4Trace逐SHA仍与原141.89producer完全相同。其它原生断言/fixtures/合同/锁/权限/设备策略均不改。

### 真实旧红→新绿及当前严格规则

1. **Session原信封**按实际writer的schema_version精确整数1及六top keys（schema_version/owner/ordinal/operation/arguments/context）闭集验证。Python object_pairs_hook在任何Foundation JSONSerialization/Codable之前拒绝全部层次重复key，包括escaped等价key，不允许last-wins。真实原compiled reader对未知版本、bool/float/string版本、缺字段、额外key、重复及escaped重复共8个畸形副本全部exit0；修后8个全部exit1，合法原件exit0。`session-envelope-{old-red,final-green}`保全命令、日志和数据，原fixture未改。
2. **原source完整性**按writer真实namespace验证：Session per-session-owner、scheduler per-scheduler-owner分别从1连续且唯一；causalOrdinal为每PID跨两个input families的全局1起连续，且各file顺序仍递增。不能拿candidate自造canonical cursor代替原source cursor。attach及configured clear观测-only另计。真实drop unused attach/configured clear/普通clear、duplicate owner ordinal、causal gap原7场景（另含下列output两项）均未被旧reader拒绝，修后全exit1。
3. **原native结果覆盖**只在全部input驱动candidate演化完成后才开native输出验证/比较，不提前把结果喂候选。每个original message_intent恰一条唯一disposition，其它观测记录不伪装应有disposition；每个scheduler input恰一条唯一native result，缺/重/unassociated及未知shape/value都fail。真实duplicate/missing disposition原exit0、修后exit1。原完整archive全部49PID原source及native结果验证通过，包含2个Session空但scheduler非空的worker；后两者仅桶/原counter验证，不冒Session gate/receipt。
4. **Plan原信封**schema_version必须type int且==1，planOrdinal按Recorder每PID全plan流从1连续（不按owner重置），拒绝缺/重/重排；op显式闭词表，不把未知capture_/boundary_默当成功/观测。原bool/float版本、drop/duplicate/reorder ordinal、unknown boundary/capture共7负控旧均错误接受，修后全部拒绝，合法全原件通过。完整原53036严格算法行、17495观测及10453IO继续原计数/0strict差。
5. **Python catalog CLI**补与Swift expander相同的输出artifact/closed keys、缺/额外字段拒绝，并核canonical输入header。旧unknown artifact/extra key实际exit0，修后exit1；missing原本就exit1，原断言保并列，不虚称新增红。合法原catalog对照exit0。实际CLI对13个真实candidate step逐完整JSONValue等于Swift expander及49ad原encodeStep，涵盖所有既有state字段/顺序/opaque literal保护；正向证据`catalog-positive-final/cli-expanded-1...13.json`和实际command/log保留。
6. **数值类型/有限性**`parse_float`拒绝合法JSON字面1e309溢出为inf，整数数值超出Double有限域亦拒绝，返回时不把原整数转成浮点；CLI同规则。递归JSONValue比较显式区分bool与number，有限int/float的同numeric value仍按TraceValue.number语义相等；原ID/时间/值不归一。原plan native/candidate同处1e309及旧CLI1e309都实际错误接受，修后拒绝。三项whole raw bool↔number负控在旧实现已被_same拒绝，本轮保持；1与1.0的numeric-value正例仍过，没把原生数值规则改严。

最终定向 **34/34**（含合法正例/旧已正确负例，不是34个新缺陷）：Session9/source7/Plan8/CLI4/numeric6。所有旧红/新绿/合法对照均保原始报告；`numeric-raw-{old-red2,final-green}`才是正确绝对CLI路径的实证，初版相对CLI路径错误产生exit2的`numeric-raw-{old-red,new-green}`明确属harness基础设施错误，**不计产品红/拒绝成功**。未伪造已发包或实体漏洞。

### 固定新版guard的完整同原输入回归

按root裁定，合法producer900及其4产品SHA不变，**不再重跑原生**。最终固定5Tests/helper后，完整相同原final archive **47个Session process全部exit0**，实际 **130.915786秒、峰值234032KiB**，`review-guard-frozen-same-input/report.json/source-before.json`证明前后5+4文件SHA全同。**26997 canonical inputs/完整typed current+cold steps、2618policy/alignment差异**不变，原输入bytes逐process一致；8685direct+136queued、7934own gates、8621admission receipts/23943catalog仍同旧producer。47进程的原input records为Session44601/scheduler704、唯一disposition8821/native scheduler704；另外2个空Session worker的23原scheduler输入/结果在`all-original-source-integrity.json`同样完整验证，总桶727，不混Session数量。

`before-after-full-catalog-comparison.json`逐26997步重建**完整state/output**并对所有标量、可选值、ID/time、各有序数组比较；immutable ref pair只有先全typed值比较成功才memo，不以hash相等替代实际比较。2618差异的原事件前缀逐行严格相同；末尾5个独立owner summary按完整owner一一对应全值/内部proposal顺序相同。

唯一报告物理行序差已保留而非消掉：PID41707末尾两owner summary在旧22/23行、新23/22行互换，源依据是最后`replay.available`的Dictionary各owner遍历，summary集合没有原事件/因果先后定义。root明确批准只对此无序summary按owner身份匹配，并另列全部physical line permutation；**不声称整份报告逐行byte同，不排序或mask任何pending/drained/actual反馈/receipt/原事件**。完整新旧原件、原行号映射都在proof中。全展开交叉比较实际4.908698秒。

当前Python integrity定向 **7P**、format/ruff/diff均绿，13真实CLI完整正例绿，build-tests成功；其它未变Python239/client6按前节阶段引用，未虚称重新全量。Mac仅portable manifest图检查，不冒已做Linux编译。旧900/899P1skip、J3 276825ops0diff、三G6原386/175/970bytes、20P10NA/J2zero/14catalog/default bytes，仍绑定原141.89 producer。该guard自身没有新CI或Release，不改900s内部deadline/300s整CI预算。

当前所有本组源码冻结交root统一最后复审；仍HEAD=origin3b57，未commit/cut/push，所有真实policy差异2618保交root另行裁定，不要求候选调度归零。GUI WIP继续manifest归档，不恢复/不混J6，不碰硬件资格/map/旧F/真INDEX/Pipe/同名旧host，根无commit。


## J4 Core-primary完整切换：本地800010b交审，未推送（2026-11-17）

监督亲核B完整影子与统一guard、C同阶段计划严格零差后，读CUT_PLAN并明确批准P1–P9完整切换。当前完整本地Conventional Commit **800010bd0fbe023b27155d3d6ba151a9c2ee8c19**（`refactor(surface): adopt kernel feedback plans and receipts`），parent/origin仍 **3b5725be4aa7466590f58b16d21913fc3e1ef077**。提交前再次fetch成功无远端漂移，hook0改、tree clean；**未push、未触发新CI**，等root读完整diff/报告后才可推。SP5ff/Kit49ad均已远端精确CI通过，受管物化/verify保持；不从开发dirty clone编译。

### 真正删替与保留的native策略

旧生产三字段FeedbackPlan、FeedbackDispatch enum/dispatch Boolean、private collector的delivery==sent成功叶子及display事务原all/any聚合均删除/替换。Core完整immutable plan与dispatchChoice、stage exact方向检查、full FeedbackProof/Preflight、ReceiptFact/Eligibility和ReceiptSummary现在实际决定主分支；不再是旧native决定后调用Core取相同值。整套临时FeedbackJ4Shadow/require/negative/changed/altered不在Sources；新FeedbackRuntime仅native字段装配/投影和default-off actual结果tap，无生产Conformance依赖或旧leaf算法。

`final/METHOD_MAPPING.md`逐原方法→实际Core→Tests-only旧oracle，`Tests/J4Support/ORACLE_MAPPING.md`与native3b/SOURCE_MAPPING.json给精确3b旧Git源SHA和verbatim范围。可执行旧leaf在Tests/J4Support/verify_feedback_runtime.py，独立从原输入算message/origin/timing/ordered-map/native permission/reached gate/receipt/scope/summary，不导入生产新builder/权限/receipt helper或Core反馈API、不拿actual输出seed状态。J3原366旧scope oracle仍单独mandatory，不把已抽的J3算第二次抽取。

必须留native的实际理由已落实：requested/batch/default timing resolver及withBatch结束无条件nil（嵌套不恢复旧同步cause）、完整effect顺序、ScheduledFeedback稀疏optional attribution、J3 ordered index以外的桶/refill/cooldown/失败重排、publication/semantic revision、旧可选endpoint/mapping检查、原一次device.connection getter、实际device.send pin、参数/观察/业务authority及设备codec/LED/NRPN/BCL策略。旧optional parameter permission只投native facts；Core stage结果决定是否继续，observe阶段不提前检查后面的context。后IO只按原semantic scope记当前性，不重新用全preflight抹掉旧IO已接受事实。

Collector为单一ordered records(fact,delivery投影)，fact.successfulSend触原accepted hook，追加→hook→monitor/journal顺序保持；completionError仍业务层、不能把已接受transport改写成失败。scope/echo/失败localizedDescription读取数量和时点、queue代次、窄overlay undo/current canonical owner边界都保。真实native IO输入以literal entered=true及实际return/throw关联capture；Core receipt不能借自己hasAttempt来伪造底层已调用，更不声称物理bytes或观察。

### 原断言、actual-only协议及非变异负控

原FeedbackPlanTests文件/断言逐byte等3b；新Tests-only construction/accessor compatibility仅转actual Core及actual production timing resolver，不保旧dispatch算法、不把旧断言转测legacy oracle。新真实Session方法逐旧negative ENV六值验证primary exact发送/参数/control.input不变；ENV在Sources没有reader。default-off诊断测试以disabled子进程及nan/inf惰性参数证明不执行JSON构造；helper入口guard+actual autoclosure避免关闭/Release仍eager构造map/control/echo字典，Core完整CapturedEvidence/plan/proof/receipt本身不因记录关闭省字段。

新的 **feedback-actual-PID.jsonl** 为闭schema actual-only v1，原plans-v1 native/candidate reader保给旧证据，不借旧字段名伪装新Core。真实source/per-PID cursor、完整plan-capture binding、原始scope/metadata/IO输入/唯一结果覆盖、bool-number/finite/重复keys等刚关闭的门保持。whole workflow必须在native之后执行独立native3b全字段replay及已有bucket/whole Session候选/cold，缺tap/oracle/marker/family/输入/输出或任何差异均fail，原900s共同deadline不变。

六个比较负控只在Tests副本改现有语义字段（payload值、dispatch、authorization allowed、preflight allowed、receipt successful、summary count），不加假extra字段强制失败，也不改primary产物/发送。先跑真实primary正例，再各独立Python子进程实际拒绝；不是生产negative env改变plan。默认录制off只关诊断，不能关闭Core安全检查。

### 最终全门与受测对象

证据根 **`build/j-main-cont/b/j4-cut/`**。`final/{summary.json,command.json,source-before.json,tested-identity.json,commit-identity.json,complete.diff,METHOD_MAPPING.md,LOC.json,boundary-proof.json}`保完整argv/env/实际数量/diff/SHA。当前commit **25个Git blobs逐一等最终受测SHA**，未把后改代码冒测过，也没有因commit无因重跑全测。

- **完整whole workflow exit0 /152.597669秒**（含编译/native/J3/J4旧leaf/全部调度cold/比较负控），source_unchanged=true，run-c3jyqhh2。**902总=901P/0F/1原实机skip**，五包12/433/314/38/105，原生25.2秒18worker。原断言/fixtures未删放宽、无新实机skip。
- **J4独立3b旧leaf61810算法比较行/0diff**；**17505观测严格排除**，whole captured native metadata/完整Core计划/方向/proof/actual attempt/current receipts/summary均逐字段比较。J3 mandatory独立366旧leaf **276864 actual ops/0diff**，不拿同代码双调用自比。
- 桶子块仍 **202owners/727原ops/0diff**；Core-primary下独立whole Session候选 **48实际process/27067完整typed current+cold steps**，8690direct+136queued/7976own fresh gates/8626实际admission receipts/23992catalog，worker峰值 **236624KiB**。原native调度未切。
- 真实候选policy/alignment差异本新producer **2507**：791whole accepted-cache dedup、791后继receipt alignment、785direct disposition、88observe withdrawal、47queue projection、5candidate-only无原fresh snapshot。它是新输入的真实结果，旧影子2618/2501各自原件保留，没为归零seed/改策略。terminal无序owner summary仍按已批身份对应并保物理line映射，因果数组不排序。
- primary真实正例exit0；六Tests-only语义变异比较children各 **exit1** 且确实命中独立native3b mismatch。新ENV inert/default-off两方法2P；此前focused真实 **50P**（14display+16publication+12dynamic+3scheduler+3hardware-output+2plan），独立旧leaf在这些actual rows3583算法/920观测/0diff。
- Python workflow本次真实 **245P**，client使用正确PYTHONPATH后 **6P**；初次漏PYTHONPATH导致ModuleNotFoundError的ledger/log保为基础设施错误，不算产品红/绿，correct-command标实际unittest3.056秒且不编造未单独测的shell wall。未改客户端代码或断言。边界/owned refs/portable graph/commands/managed SP+Kit/format/ruff/diff9静态门全exit0；Mac图检查不冒LinuxCI。
- **三真G6对B仓build/g/g6原bytes386/175/970完全同**，原SHA不变；19tracked fixture逐byte同HEAD。场景 **20P/10NA**、fixture546fbc...、J2 **52samples/55expect/0diff**。实际catalogue **14P**；同最终Debug binary default simulation36984B/SHA f1045e60...、hardware固定TEST-ONLY map14783B/SHA d31beafe...原bytes同、各7descriptor。
- 新实际Debug package及源外真实SDK/loopback **20P**（含双协议、真实旧SDK1.4默认1.3覆盖/显式1.5拒绝及新retention真实process）全过。manifest真实SP5ff/Kit49ad managed_clean、adoption/owner为已实现binding/connection/resource+feedback plan/preflight/receipt，明确native scheduler/device policy；SDK metadata真实1.5、默认合同仍1.3、runtime无test doubles。包在commit前生成，诚实source_commit3b/source_dirty=true，**不冒clean800或J8最终远端交付**。一次把仅encoder的TEST-ONLY map传给候选打包参数，被既有四角色资格/staging guard正确拒绝，原失败目录保留；没有改map/资格/guard，为默认模拟包改用正确不带hardware-map命令后才获20P。

### 实际物理LOC与文档/资格边界

按KIT_PROPOSAL同file组计真实physical LOC（含注释/空白），3b→冻结shadow→实际cut：中性合同 **470→470→470**；绑定 **769→769→769**；Session连接file组 **1519→1801→1846**；FeedbackScheduler+Engine **1066→1132→1118**。另新split-out FeedbackRuntime **258**真实纳入反馈sidecar合计 **1376**；default-off Trace **251**另列。旧shadow458/trace256不是458/714行旧算法抽取；未用overall gitdiff或marker充算法/净缩减。旧plan struct5/dispatch enum1/method3及旧success/all-any表达式确实删替，native policy和已抽J3不重复计功，新的完整proof/证据/tap令部分文件LOC增长如实报告。

Package provenance字段只更新已实际实现的owner字符串，shape不变；B新设备指南更新真实49ad/SP5ff和Core/native职责、nil/unknown/full evidence/原stage rights/最终pin/实际receipt，不把localVirtual当机制/management权限，不预先宣称J5/实体接入资格。其它J6文字/GUI待办按root后续独立组，当前GUI WIP继续归档不恢复。无实机/预设/学习map/硬件验收/TODO/F旧交付/INDEX/Pipe/同名旧宿主改动，根无提交。

当前仅冻结800完整本地对象供root最终复审；**没有远端800 CI**，本机152.60秒不是含queue/cold的整CI<=300签收。须root明确准推后再fetch/正常push main并核精确SHA全部job/created→updated，未绿不放C切、绝不重跑旧CI刷绿或增加期限。


## J4 800已审推；精确CI功能/预算分层失败与本地Linux单行fix（2026-11-17）

root与独立reader最终审800无阻断，监督亲核25受测Git blobs/61810完整字段/G6/原断言后明确准推；再次fetch成功origin3b无漂移，正常push **800010bd0fbe023b27155d3d6ba151a9c2ee8c19** 到main，无force/amend。精确CI **44020678271** created **04:57:20Z**→updated **05:07:05Z**，completed **failure /585秒**，原run未取消/未rerun。delivery success；core-linux discovery failure；checks全部功能检查success但300秒预算step failure，**不能签J4 B CI完成/不能放C cut**。

真实Linux原件`j4-cut/ci-linux-direct.log`（67878B保ANSI），`ci-linux-plain.log`仅剥ANSI便读：04:58:47 --dump-tests-json signal6，`FeedbackCorePrimaryTests -> @Swift.MainActor () throws`无法cast到同步XCTest closure，portable artifact仅0B inventory。新MainActor同步测试的Linux discovery可移植性错误，不是产品/断言行为红。gh run view整体进行中不供log；gh api job log还需`--allow-escape-sequences`才可写原件，最初未加flag取0B的错误保留，没有以空log猜绿。

按root批准只将该新方法声明改`async throws`，body/assert/Actor隔离/其它源码逐byte不变。本地独立commit **3329b9ed052220b7b83e2c10779a334811a559d8**（parent800，`test(surface): make primary feedback probe async for Linux`），hook0改、tree clean，**未push**。`linux-portability/{change,commit-identity}.json/compile.log/inventory.txt/focused.log`证明单文件/单声明、mac当前可列举+原focused2P；没有伪称Linux新binary已执行，真正Linux验证待新精确CI。未amend/rewrite已推800，不为这一fix重跑原失败run。

checks原始`ci-checks-live.log`及剥ANSI副本、最终`ci-final.json`/artifact inventory/下载原件均在`build/j-main-cont/b/j4-cut/`。实际native artifact已完整下载至`ci-native-artifact/`（upload47.3MB），不与本机数混：**Mac901P+1旧skip、J3 276861ops0diff、J4 61803算法完整比较0diff/17503观测排除**；10Session process/27049完整cold inputs、7937own gates、8625admission receipts、真实policy差异2621。所有产品功能/断言检查实际success，失败由Linux discovery与执行性能预算两层组成。

`ci-performance-analysis.json`和`PERFORMANCE_PLAN.md`记录实测：runner macos26 ARM、native/candidate各3workers，compile62.430s，Python24.994s并行，native body73.642116s/14batches，bucket1.099s，Session pool **351.006012s**，native外层469.073s。其余 **43.325871s**为J3/3b反馈/发现/negative/其他合计未单独计时，不编造J3/CPU分项。最大process5418 **350.997328s/376704KiB**，其中cold canonical decode **163.019827s**、current/cold reducer0.915342/1.178910、全typed比较2.601985、catalog27.779973；下两个process276.294/162.305s。阶段wall含争用，不冒CPU时间；CI无CPU profile，已有本机2秒实际sample另作decoder热点来源。

只读最小结构方案交root：由K提Conformance-only严格AST入口、原Data API保持；Host Tests原raw与cold输入均可保真Foundation→typed AST，完整同CI原输入逐old49ad canonical encoded bytes等价（不只typed==，NFC/NFD/负零/UInt64字符串/bool/finite/duplicate等显式），不移掉cold或字段/顺序/ID/time、不换native调度、不先分CI/加时。当前没有优化代码/新锁改动；须root裁定→K独立实现+精确CI后host才接。585秒失败永久保留，新CI必须是真新fix对象并实证整轮<=300。

等待CI期间仅只读生成GUI恢复提案`j6-gui/after-j4-readonly/{PLAN.md,review.json,proposed-restore.diff,proposed-files/}`：16路径manifest SHA全核，12modified仍等3b、仅SurfaceSession与800重叠，三方提案clean且只添Mock-only guard；三个新增仍不在live source。提案未编译/未安装，不冒当前GUI验收。root要求GUI继续不恢复，产品零GUI改动；无其它任务/资格/map/预设/F/INDEX/Pipe/旧host变化，根无commit。


## J4 结构性能修复前的49ad保真研究与完整旧oracle导出（2026-11-17，未升锁）

Root批准仅Tests准备与K独立Conformance性能API，当前B HEAD3329b9e未推、origin800，锁仍远端green49ad；未恢复GUI、未把Foundation visitor接到任何真实replay路径。研究的3个新增Tests文件尚未提交，不依赖未达远端新SHA编译。

首先实际用旧49ad ScenarioPayload decoder对Foundation访问器做bit/UTF8/接受集比较，32base+105指数矩阵+原CI158独特数字写法共295case；NFC/NFD字符串值、中文emoji/surrogate/NUL/escape/UInt64字符串均对完整UTF8/encoded bytes。发现`-0`失sign（typed==仍true）、极端零指数/非零下溢接受集相反、canonical-equivalent键经Swift字典折叠保留UTF8不同。14完整Scheduler envelope证明旧Data guard原本拒trailing comma/duplicate/等价键；两token fallback原仅在该样本吻合。

继续固定seed1024个有限Double用旧JSONEncoder真实序列化，发现普通数 **-0.004144001900805731** 旧bits **bf70f94d0a376351**，Foundation NSNumber.doubleValue为 **...352**，重编码末位变...732。此真实红保`foundation-probe/bits-summary.json`及完整base64输入/产物，**未用typed==/stringValue补丁掩盖**。FALLBACK_PROPOSAL.md已显著撤回两规则/NSNumbervisitor采用主张，保早期研究证据；原CI7,113,228numeric tokens/158unique、两规则0触发只是语料事实，绝不推广成通用等价。

Root/K最终改为共享严格raw lexer同次直接产生ScenarioPayload，原String/Double token由既有JSONDecoder解码；新增decodePayload(Data)、validateRawJSON委托该parse、decodeInput(payload:)共享closed semantic。旧Data API仍原弱guard→原JSONDecoder顺序和错误行为，生产4targets/encoder/candidate/diff不动。B已与K对齐，K8c8b58e...本地完整块已Root审准推但**精确双平台CI绿前本方不升锁/接线/推**；不用NSNumber/overlay/通用catch或fallback scanner。

在仍编译真实49ad的状态，实际一次离线导出全旧Data oracle，**未重导出覆盖任何原件**：

- `foundation-probe/old49ad-export/`：**1worker/314.999254秒/peak RSS288448KiB/exit0/source_unchanged=true**。50完整输出文件共 **81,961 records=27,049 canonical-envelope +727 original scheduler-envelope +54,185原Session/native ScenarioPayload**。实际原Data→完整encodeInput及原payload→完整JSONEncoder产物在results/*.canonical.jsonl；indexed-manifest.json与per-record-identities.jsonl保原文件SHA/逐record owner/ordinal/源行/输入SHA/接受成功/实际完整输出文件行号和bytes。hash只身份，不代替后续完整字节比对。此慢oracle是一次离线迁移证明，不进入默认CI热路径，不用其315秒改变900/300预算。
- `foundation-probe/old49ad-any-export/`：**1worker/7.943857秒/RSS398752KiB/exit0/source unchanged**，从原各evidence字段重建native scope并执行原`JSONSerialization→旧49ad ScenarioPayload`路径，保 **52,286**完整输入/结果+每字段源行/owner/ordinal/输入/输出SHA与实际bytes。明确是每证据字段重建scope投影，不冒原any函数调用次数；indexed-manifest与records/raw/result全保。
- `ci-bounds-summary.json/ci-original-record-identities.jsonl`实际扫描 **171,724**全部相关raw/canonical记录，最大 **29,707B**、最大depth **11**，每record均低于共享新 **1MiB/128depth**；逐file/row/hash/原顺序保，未扩大共享限制或丢字段。

所有导出command-before.json/child.log/resource-and-identity.json保完整argv/env/worker/工具自身受测SHA，受测源码与托管锁执行期间不变；随后仅本方Tests格式化，当前preparation-identity.json与历史受测工具SHA分层，不拿格式后SHA冒原导出。Mac研究/导出不冒新Linux通过，尚未声称全CI每record新AST等价或perf修复完成。原800 signal6/585失败及3329单行fix继续原封保留。

下一步仅待Root明确共享精确CI绿，才受管升锁、用唯一decodePayload(raw)→decodeInput(payload:)统一替原Session/native/J4P.any与cold路径；对上述同原archive每条新实际完整编码bytes与旧49ad完整产物对照，并保持全部strict raw/cursor/coverage/finite/bool/ordered/current+cold状态门，真实资源测后完整全门与新tip审推。产品/调度/资格/地图/旧F/INDEX/Pipe/旧host均不改，根无commit。


## J4 Tests严格AST性能完整块f6b21c9本地交审（2026-11-17，未推）

Root核Kit **8c8b58e48b3c2a8239ce882821ee3edeefb99ec7** exactCI44042199969双平台success/105秒后明确放行。B status/fetch确认origin800，D9 update/verify干净原子物化该完整SHA。仅Tests/managed lock改变，**全Sources对已审800零diff**；async-only3329仍独立未推，不amend800。现完整本地commit **f6b21c9992a30b71ab069bb2a2f9ca28d007c9cd**，parent3329，`perf(tests): decode feedback traces through strict shared AST`，hook0改、tree clean；**11Git blobs逐=最终受测SHA，未push**。

唯一Tests raw入口J4PayloadCodec：`decodePayload(original Data)`同次strict+精准AST，envelope再`decodeInput(payload:)`共享closedsemantic；无需第二rawgate、无NSNumber/overlay/stringValue补丁/窄或通用catch fallback。原Session/native结果/J4P.any/current+cold canonical/bucket全部hot路径都接入；bucket原输入AST一次复用，避免重复parse。J4P.any保原JSONSerialization→Data边界，只换后续decoder；HardwareMap原typed decoder保原设备语义。所有旧source/canonical cursor/coverage、duplicate/finite/bool/unknown schema、完整当前+冷state和差异字段均保，不删阶段/不改native策略/900s或CI300门。

**先完成同旧oracle实际134,247条全编码bytes逐record0差**：81961旧产物（27049canonical+727source scheduler+54185原Session/native）+Any52286；原文件SHA预核、原owner/ordinal/行序/完整encoded Data实际对照，不用typed==或hash充比较。`j4-perf/migration-fixed/`：1worker **166.669085s/RSS658816KiB/exit0/source unchanged**，完整新产物/report/argv/源SHA保；旧49ad全产物未重导或覆盖。初次launcher的Any相对路径CWD错误在启动child前失败，空migration目录/错误日志保为基础设施红，修绝对路径后才是实际上述成功。

随后同800CI原始archive完整candidate重放，`same-ci-archive/report.json`：**10process/4workers/84.499112秒/RSS369040KiB/source unchanged**，27049完整typed current+cold steps。`before-after-full-catalog-comparison.json`重建全27049step state/output与原CI全字段相同，原2621真实差异值仍同；原事件/有序数组不sort，末尾无序owner summary按已批身份比对且物理行映射保留。原CI3worker/351.006秒与本机4worker不同资源，**不作速度比或CI预算承诺**；本机最大process84.498s/cold decode24.127s仅实测供索引。

研究/old exporter/Any exporter及一次大迁移循环4份源码仅`Tests/J4Support/MigrationTools/*.swift.txt`离线档案，不编默认CI，不以无env return冒大archive每次执行。README明确撤回Foundation路线。执行时的历史工具SHA/完整输出原件与当前格式化档案SHA分层，`j4-perf/offline-tool-source/`另保移动前源码/SHA；原ULP/负零/接受集红不覆盖。永久只新增J4PayloadCodecTests两方法：完整old/new encoded bytes及严格正负例，明确验证-0 bits/普通ULP bf70...351/NFC与NFD UTF8，不给已提交902旧方法/断言减项。小固定回归用原Data API的少数样例，不把旧慢双parse放回默认热路径。

最终索引 **`build/j-main-cont/b/j4-perf/final/{summary.json,command.json,source-before.json,tested-identity.json,commit-identity.json,complete.diff}`**，其余managed/migration/same-CI/Python/static/package日志同层目录：

- **whole workflow exit0/110.283215秒/source_unchanged=true**，run-s5hrgq6w，**904总=903P/0F/1原skip**，五包12/435/314/38/105（原902全保+2永久方法）。这是本机完整门，非远端含queue/cold<=300结果。
- J4独立3b **61803完整算法行0diff/17503观测另列**；J3独立366 **276861ops0diff**；6Tests-only语义变异children各exit1且positive0。源产品/原accepted hook/Scope/权限/设备IO完全未改。
- 新producer实际49Session process、**27026完整cold steps**、7937own gates/8625admission receipts/2621真实调度差异、RSS225344KiB；与同CI重放27049及旧不同producer各自分标，不强行归零/改数量。桶727原ops仍严格0差，native scheduler未切。
- 本次真实 **245Python+6client** 全绿，正确PYTHONPATH/argv/env/elapsed在python/ledger；8静态门全0（domain/owned/portable图/commands/managedSP+Kit/format/diff）；Mac图不冒新Linux已过。Linux新async声明真实执行仍待新精确CI，旧signal6/585失败不rerun。
- 三真G6对B仓原build/g/g6 **386/175/970B逐bytes同**、19原fixtures同；场景 **20P10NA/J2 52sample55expect0差**；default sim36984B/hardware固定map14783B原bytes同、各7descriptor；实际catalogue14P。
- 新实际Debug包、当前SDK真实双协议/retention/失鲜/断连/丢回应原20包外case全pass。manifest真实Kit8c managed_clean、SP5ff/SDK1.5/default合同1.3，来源诚实为构建时3329/source_dirty=true，不冒clean f6或J8最终Release；旧权限/SDK/schema/fixture全不改。

本地commit前再次fetch确认origin800无漂移，commit-identity核11Git blobs=受测；Root已明确只待完整diff/身份审后才可push新tip，**未独推已知预算红的3329，也未推f6**。当前不预测新CI300能绿，不加时/跳过/刷旧run。产品/GUI/WIP/地图/预设/资格/旧F/INDEX/Pipe/同名旧host均零改，根无commit。


## J4 f6b+3329正式审准已推，精确新CI交监督接管（2026-11-17）

前节审批前“待diff身份审”已关闭：root全文审11路径/4离线工具、亲核11Gitblobs=受测、全Sources/Package/CI/runner/旧comparators对800零diff、134247完整bytes/27049全step/2621差异和terminal物理映射、19fixture/default/G6，正式通过完整修复组（proof `supervision/b-f6b21c-perf-personal-proof.json`及J_CONT）。按明确准推再次status+fetch确认origin800无漂移，正常push **3329+f6b完整组**到main，未独推已知预算红的3329，未force/amend/tag/Release。

精确tip **f6b21c9992a30b71ab069bb2a2f9ca28d007c9cd**，新run **44056817135**，created **2026-11-17T09:34:35Z**，首次observed in_progress（09:34:40Z），链接https://github.com/NorthBoundWisdom/BCR2000Dev/actions/runs/44056817135 。`j4-perf/{push.log,ci-initial-list2.json}`保原起点/精确SHA。当前仅已推，不提前称CI成功或<=300；root已接手最后all jobs/created→updated核验，未绿前B不恢复GUI、不放C cut，800的585秒失败原run不取消/不重跑。源树clean，GUI仍仅归档/只读方案，其它边界不变，根无commit。


## J4 f6b第二次预算红：只读实证与整体第二结构方案（2026-11-17）

精确f6b run **44056817135** completed **failure/742秒**（09:34:35→09:46:57Z），delivery/core-linux SUCCESS，checks功能全success、仅whole300预算失败；Linux async-only修复真实过。旧800585和本run均未取消/重跑/改起点。当前HEAD=originf6b，tree clean，**无新Source/GUI/cut代码改动**。Root要求第二次集中结构返工一次收齐，实施前等裁定。

实际完整checks日志由root唯一落`supervision/b-f6b21c-ci-full.log`，B未重复下log。大artifact test-logs-44056817135 id14316902525/47,286,719B本机代理慢：自有gh12分钟仅6MB，保partial后经root批准只停自身worker；有证书校验的只读resume得11,452,416B后timeout/后HTTP403，URL/token只内存未落盘，不断言403原因。B Range取完整ZIP central directory287entries及5小log后按root指令仅停自身PID39695，无CI取消。Root服务端connector取同原ZIP后Range出 **24/25小entries**，header/name/length/CRC核验；随后从原partial前11MB核取全部14batch logs。权威小原件在 **`supervision/b-f6b21c-selected-cloud-artifact/`**，明确不是完整ZIP签收/新producer，B不并发再大下载。

云端实数（不拿本机110替代）：compile48.890s、Python44.086s与native并行、native外层578.463s；native body **152.298613s/3workers14batches904cases**，method sum355.220/batchsum358.993不是CPU。bucket实际1.422s；10Session processes最大5602 **326.061238s/RSS361216KiB**，测得cold98.448670/catalog50.717590/encode18.077537/current apply1.675465/cold apply1.877203/fulltyped4.629651，未分配 **150.635122s**；第二4524 **273.255160s/RSS270128**，cold72.065478/catalog72.992385，未分配108.695165。全部stage wall和真实counts在 **`j4-perf/f6b-second-structure/actual-ci-analysis.json`**；原CI未记录CPU profile/getrusage/J3/3b分段wall，不编造未测CPU或把残差填某阶段。

14日志实际903pass+1原skip：最大原14Bit precision方法 **62.801s**（800同case28.915），原16384值顺序loop/全部assert保；independentH10 **24.863**(10.496)、boundedjournal **14.943**(8.598)、binding cache getter8.538、MonitorCapture8.166。全method/source-file精确索引在native-method-timings.json及native-before-after-methods.json。native也增，故不能只归coldparser或机械用跨runner比率。

为CPU栈支撑，仅用现有exactf6b compiled binary/原方法/原assert做只读诊断，无Source变更：`native-producer-profile/`在J3tap on/J4tap无的16384顺序原方法exit0/17.003s，自有1秒sample实际指到assignment(for:)508重复String(reflecting:assignment)→BCRControlID.description→L10n/bundle，以及SurfaceKernelTrace.Recorder.record45再JSONSerialization静态catalogue key/write64。另`replay-profile/`对保留800原large5418输入existingf6b replay exit0/79.111s，自有2秒sample见严格AST/string scalar路径。**两者是本机代表CPU栈，不冒f6b cloudCPU/同云raw或预算预测**。

整体只读 **`f6b-second-structure/PLAN.md`**交root：A同时native诊断每lookup静态列表reflection/localization/重复catalogue key与J4 immutable完整事实编码（locale/structcopy/原strings必须保，DEBUG独占不改控制算法）；B同一完整canonical Data给cold和writer，避免第二encode、不借hash或不精确typedEq绑定；C先修catalog typedEq/Swift String key可能掩NFC/NFD及±0能力孔，用完整raw Data/UTF8/bits精确后memo，并真测NFC→NFD/+0→-0的完整encodeStep bytes与展开desired/fullstate；D只有profile支持/root另准才由K做bounded per-decode exact raw-token memo，原String/Double decoder语义不动。全字段/原source/coverage/current-cold/904旧方法/strict/300均不降，不清awaiting/cache或误拿summary集合无序放宽因果数组。Native与pool一起测、补wall+user/systemCPU分项；未测残差不冒原因。

当前仅此实证plan，**未实施/未提交/未推任何第二结构代码**，未为慢而减少14Bit循环/场景/记录/迁移proof、未splitCI/加时/刷同SHA。Catalog孔目前是诊断通用保真能力待证，原同语料0差不被重写成产品丢失事实。等待root一次裁定范围再完整收口；Ccut/GUI仍按root门，地图/预设/资格/旧F/INDEX/Pipe/旧host/根提交边界全不变。


### J-MAIN J4 SECOND：诊断/重放结构修复完整本地对象（2026-11-17）

- 本地完整提交 `297dbc1f3c0085ad508a145f5f1f39622e764f53`，父 `f6b21c9992a30b71ab069bb2a2f9ca28d007c9cd`；提交前 status+fetch，origin 无前进。11 blobs 均与受测 SHA/mode 相同，工作树干净，**未推送**。SP5ff/Kit8c 不升锁；Session/Engine/FeedbackRuntime/Scheduler/Package/CI/原900s+300s门均原 blob 不变。
- A：DEBUG/default-off 配置值所有者缓存静态反射和完整原 catalogue Data；init/decode/3didSet/structcopy/实际语言 revision+ABA 失效，最近版本有界，关闭无 cache/reflection/JSON。语言 counter 只 DEBUG、同锁、溢出停 memo；命中保原语言观察。真实旧 f6b archive 650 blobs 原样的新 tracking case 1P→未修缓存1F→修后1P；空配置/关闭不新增语言依赖。hardwareMap memo 全原始 Data 键最多16项，动态 evidence 不缓存。
- B/C：同一不可变 prepared envelope 只生成一次 canonical Data，cold 与 writer 持久化同一 Data；旧 input== 断言另加全13 input/plan/proof/receipt 的原 UTF8/Double bits 完整绑定，错 prepared/data/step 真负控保留。catalog 改全字段 exact child-node Data tuple，去历史 first(where)，不改 wire/schema/顺序/字段；NFC→NFD 与 +0→-0 两个真实旧红/新绿均以完整 encodeStep↔展开 bytes 验证，原13 CLI 和所有格式门继续。Session schema 独立入口保留，同一 parse row 执行原两组全部 checks，省一个重复 pass；输出 coverage/cross-family cursor 不减。
- 最终 `python3 configs/macos_workflow.py test`：912=911P+1原skip，98.538s（native body17.2s/18workers）；J3真实276852 ops/366 oracle0差；J4独立3b 61754算法 rows0差，17489观测另列；27094 current+cold steps，2423真实调度差异原样保留；positive+6真实 negative 均通过。20P/10NA 场景、J2零差，fixtureSHA `546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384`。Source前后 bytes/mode 同。
- 同旧800CI完整 archive 10 processes/27049 steps/2621差异：完整 canonical输入 bytes、展开全state/output/UTF8/原 numeric token 和事件差异原序零差；末尾独立 owner summary 仅按完整身份对应，实际物理 line permutation 全保。另当前源受管 archive 的一次离线迁移51产物/134247记录逐完整 bytes 对旧49ad oracle0差，164.377s/629152KiB；未重导旧 oracle、未加入默认CI。
- Python全246/client6；目录14（正确Debug假设备）；Release包外20、owned-only Release5、当前SDK1.5真实模拟4、真旧SDK1.4 runtime+当前checker兼容4。两个默认描述原 bytes 与三真G6原386/175/970B全同，16 tracked fixtures+3真G6保护路径=19。Release包诚实标 source=f6b+dirty，非J8签收/非硬件资格。其余静态/格式/受管依赖检查全通过。
- 原17.003s→新2.713s的同一16384连续原方法，163840操作完整 jsonl **101405284B整文件相同**；后加 per-record autorelease边界已纳最终全量。最大同旧 owner 精确递归版127.273s回退原件保留，tuple版69.987s/catalog8.090s；均本机，不推测云。最终major wall/CPU层级分别记录（inclusive层不重复求和），原f6b精确CI44056817135仍FAILURE742s，未rerun/取消/加时；新精确CI预算尚未验证。
- 证据索引：`build/j-main-cont/b/j4-second/final/{summary,tested-identity,commit-identity,fixture-identity,physical-loc}.json`、`complete.diff`、`workflow.log`；实际run `BCR2000Dev/build/test-runs/run-xrxj6qp8/`。离线原件在 `same-ci-archive/`、`before-after-full-catalog-comparison.json`、`migration-complete/`；旧红与 observer 三段、误用 env/Release/harness 编译错误均留原件并明确不是产品红。未恢复GUI、不改地图/预设/资格/旧交付/Pipe。


J4 SECOND 推送补记：监督已完成全部11 blobs/独立只读最终身份核并正式批准（`supervision/b-297dbc1-second-personal-proof.json`、J_CONT）。随后 status clean+fetch 成功，origin 无语义前进，正常 `git push origin main` 已推精确 `297dbc1f3c0085ad508a145f5f1f39622e764f53`；HEAD=origin/main，工作树干净。精确新 CI **44116922210**，created **2026-11-17T15:39:56Z**，取得时 in_progress，最终所有 jobs/overall≤300 由监督接核；不预报绿、不rerun旧800/f6b、不恢复GUI/放Ccut。初始实际API与推送facts：`build/j-main-cont/b/j4-second/ci-initial.json`、`push-facts.json`。


J4 SECOND 精确CI最终补记（只读，297冻结）：监督确认run44116922210 completed/FAILURE，2026-11-17T15:39:56Z→15:50:54Z=658s。delivery/core-linux成功；checks仅whole300失败，全部功能steps/912原生(911P+1原skip)/J3实际276870零差/J4 strict61796零差与17501观测另列/current+cold27050及2609真实策略差异均完成。compile116.070s（swift自报99.30）、native主体86.633s/3workers14batches（上轮152.299）、native外层447.359s（上轮578.463），max完整Session294.143s（上轮326.061）；不拿本机推算、不归因未分配66.584s。按两次上限不再改Source/推新tip/重跑旧CI，未恢复GUI/CCut。

只读后续可审新scope提案：`build/j-main-cont/b/j4-ci-isolation/CI_EXECUTION_PROPOSAL.md`。它建议冻结297语义，用独立CI/test-support执行通道和强制fan-in保持全部proof；尚无用户实施授权、无300s预测。实际新CI分stage/全部912方法与新旧对照在`actual-ci-analysis.json`、`native-methods.json`。新artifact14344895571只本地Range取32小entry，header/name/length/CRC全验证，非完整ZIP；首段timeout/403保，刷新只读引用后补齐，网络已结束。证据`ci-297-selected/complete-small-subset-proof.json`；Root完整log/jobs在supervision。B HEAD=origin/main=297，工作树干净，Source/Package/CI/locks没有新修改。

## J-FINISH F-1 CI 分层待审（2026-11-18）

- 开工 fetch 后 HEAD 与 origin/main 均为 `297dbc1f3c0085ad508a145f5f1f39622e764f53`，工作树原干净；尚未提交、推送。
- 分类与原 run 全步骤实际耗时在 `BCR2000Dev/docs/testing/ci-layers.md`；旧 run 44116922210 整体 658 秒，原生外层 447.359 秒、编译 116.070 秒。
- 每次推送保全全部回归，另固定 7 方法采集并运行原 J3/J4 全过程；独立 workflow 保原完整入口，手动、每夜、Sources/configs/Tests 路径触发，30 分钟。
- 本机全部 912 原生测试为 911 通过、1 个既有实机跳过；关闭全局 trace 后执行 7.617 秒。固定 7 方法全部通过，含证明共 17.484 秒；这些是本机值，不预测云端预算。
- 固定证明为 J3 23984 次操作零差；J4 2581 算法行零差、714 观测行另列，bucket 109 操作零差、4 个会话进程完整 current/cold；原正控与六负控均保持。
- 入口新增 5 测试；原 246 个 Python 测试全保。完整首次 251 测试仅旧 CI 命令串清单 1 项失败，显式 workflow env 接线后相关 11 项复验全过；其余 250 项无需重跑。
- 初次浅 seed mtime 入口拒绝、初次代表集缺 cancel 均保留失败日志；修后浅 seed 规范与固定七项原证明通过，未改任何断言。
- 受管浅依赖验证后只在 CI 规范 tracked mtime；seed 按 OS/架构隔离，SwiftPM cache 按两锁 hash 隔离，保留来源/完整提交/dirty 核验。
- 431 个受保护 tracked 文件逐 bytes 核对零变化，涵盖全部 Sources、旧 Tests、Package、两锁、原完整入口与 J3/J4 证明配置；无产品、合同或设备行为变化。
- 边界、命令验证、6 个 Python client 测试、Ruff、actionlint、diff 检查通过；日志、数量与受测文件哈希在 `build/j-finish/b/f1/`。
- 待监督审 diff 后正常提交与推送，再核精确 SHA 的每次推送 CI 和手动完整证明；未连接实体设备，未做新交付。

## J-FINISH F-1 已推与云端开始（2026-11-18）

- 监督审准后 status/fetch，正常提交并推送 `d0c67195f95d86775e51b24e4bbdba6045cffcce`；9 文件，工作树干净，SP5ff/Kit8c 两锁未变。
- 正常 CI run `44136715224` 与自动完整证明 run `44136715097` 均创建于 `2026-11-17T17:24:54Z`；终态与手动证明尚待核对，不预签 300 秒预算。
- GUI 新基线只读更新在 `build/j-finish/b/gui/PLAN.md`，13 个旧 WIP 基线文件逐 bytes 比较为 12 同、Session 因 J4 不同；未恢复 WIP、未改 GUI 产品。

## J-FINISH F-3 GUI 完整组已推（2026-11-18）

- 监督与独审闭合后正常 fetch/提交/推送 `2e9693bcf06ea56dd387b14df1e2a0367502ba64`，27 文件，工作树干净；两锁仍为 SP5ff/Kit8c。
- 实际 GUI 的同一 Session 接入独立 display-only endpoint，显式 profile `bcr2000.gui.virtual`、来源 simulation；永久 Mock-only、隔离数据/偏好、FD 凭据，普通默认入口保持。
- 原完整 921 测试为 920 通过/1 既有实机跳过；J3 280884 次操作零差、J4 63616 算法行零差/18021 观测行另列，原完整 current/cold 保留；254 Python 与6 client通过。
- 三 G6 原编码为 175/386/970 字节全同；245 个旧 Tests/fixtures/Package/两锁/原完整证明入口逐 bytes 零变化。证据在 `build/j-finish/b/gui/`。
- 两种协议的实际 Release GUI/SDK 共12项通过：完成、失鲜、两信号、撤回后清除拒绝、真实 clear 已接收但回复丢失；末项 fresh-off 仅一次、不重放。
- 程序化窗口 AXIncrement 确实命中，参数 arm.j1 与 input_sequence=1 同步；CLI 显示65→64→0而参数/输入不变。这是辅助功能动作，不是真人在场操作。首个未命中的序列0原件保留。
- 独审两处清理缺陷实际同测试修前2方法/3断言红→修后2通过：未挂 controller 的提前退出保 final/非零；并发 finish join 同一最终结果。不把这2项定向复验冒称重跑全量。
- 最终 Release 的两容量×两协议为4组/52实际 HTTP 负控通过，工具严格4/5，输入/renew/reset/legacy及错token/header/instance/profile均拒绝，观察和序列不变；原件 `gui/http-acl-final/`。
- 最小文档已修 SDK ZIP/四 runtime 包、按键灯条件与 GUI 正式入口；不改默认 map、实体资格、Provider1.0、共享合同或调度。未连接实体设备。
- `audit/b-gui-final-reviewed-hashes.json` 的26路径与提交前一致；另16行CI真实结果经监督批准。只给已签收本轮 native run 的大 raw 留 hash/计数后清理，旧 run/用户缓存未碰。
- 新 SHA 的正常 CI、自动及手动完整证明终态随后追加；不以 GUI 新 run 回填 F-1 的预算失败，不放行 B 的 F-2/F-5。

## J-FINISH F-1 d0 云端精确结果（2026-11-18）

- 正常 run `44136715224`：17:24:54Z→17:39:55Z，901秒，failure；Linux成功，checks全部功能通过且仅300秒预算失败，delivery未取得 hosted runner而取消，steps为空。
- GitHub 原注释为 “The job was not acquired by Runner of type hosted even after multiple attempts”，并提示 macOS arm64 容量排队；没有人为取消或交付功能通过的依据。
- 新 pin 命名空间首次 cache miss；native编译135.953秒、全回归+固定代表证明84.450秒、并行Python38.782秒。不把本次冷编译当增量收益证明，不继续优化循环。
- 自动完整 proof `44136715097` 同因未取得runner而取消，未执行证明；手动新 run `44141600579` 精确d0于17:51:45Z→18:00:11Z成功，506秒。
- 原API/注释/步骤日志在 `build/j-finish/b/f1/`；正常CI失败仍挡住本轮B的F-2/F-5，手动proof成功不替代这道门。

## J-FINISH B 最终 2e 云端门状态（2026-11-18）

- 精确来源 `2e9693bcf06ea56dd387b14df1e2a0367502ba64`，main 已推且干净；SP5ff/Kit8c 未变。
- 正常 run `44143231642`：18:00:55Z→18:15:57Z，902秒，failure；Linux成功，macOS checks/delivery均没取得 hosted runner而取消，steps为空，未执行这两个job的功能检查。
- 自动完整 proof `44143232240` 同为18:00:55Z→18:15:57Z，902秒；唯一job没取得runner被取消，未执行完整证明。GitHub 原容量注释在 `build/j-finish/b/final-*-annotations.json`。
- 自动结束后另手动触发 `44146079050`，created18:16:38Z，已核head_sha为同一2e；终态待核。不重跑旧run，不把d0已成功的506秒proof借作2e证据。
- 该状态不满足300秒与完整证明门，F-2/F-5继续不放行；产品、文档保持冻结，后续仅追加本报告。

## J-FINISH B 最终精确手动证明通过（2026-11-18）

- 最终 `HEAD`、`origin/main` 与 `git ls-remote origin refs/heads/main` 均为 `2e9693bcf06ea56dd387b14df1e2a0367502ba64`；工作树干净，两锁仍为 SP5ff/Kit8c，没有新增提交或推送。
- 手动完整 proof `44146079050` 精确同一2e，所有 job/step 成功；18:16:38Z→18:35:51Z，整套1153秒（独立30分钟门），runner18:26:43Z取得。
- 云端 Debug 完整原生为923测试：922通过、0失败、1个原实机跳过；原 J3 独立 oracle 验证281159次操作，J4 strict 比较63728算法行零差、18053观测行另列。
- 10个会话进程完整 current/cold 共27893步，2615条既有调度策略差异保留；bucket744操作零差，原6项预期失败负控通过。调度仍未切换，不把策略差异写成零差。
- 这份云端 Debug 证明不代替先前本机 Release GUI 的12项矩阵、程序化AX动作或52 HTTP负控；各范围、身份与原件继续分列。
- 原精确API、job日志、小型云端summary原件及hash在 `build/j-finish/b/final-manual-proof{.json,.log}`、`final-proof-summary/` 与 `final-proof-summary.json`。
- 正常 CI `44143231642` 的902秒失败、macOS两个job未取得runner/未执行的事实不变；自动proof `44143232240` 同样保留原取消记录。手动proof成功不解除本轮B的F-2/F-5阻挡。
- 产品/文档已冻结，未作新交付、未写Pipe、未连接设备；本窗口工作结束。

## 2026-11-18 常规 CI 恢复

- `6de982f` 将常规 checks/delivery 改为标准 macOS 26 Intel，分别隔离编译和桌面辅助程序缓存。run `44215075337` 的 macOS 作业 3–4 秒取得 runner，功能都通过，冷编译 199 秒导致整套 429 秒失败。
- `acf8604` 先采集原七项固定样本，再并行运行离线比对和正常原生回归。并行阶段在捕获环境撤销后启动，两个结果都必须成功。完整证明入口、产品和两锁保持原样。
- 本机原生 923 项含 1 个原实机跳过，固定 7 项及原 J3/J4 比对通过。Python 全套 254 项通过，入口改动后的定向工作流检查 19 项通过。
- 精确 `acf8604` 常规 CI `44218823842` 三项通过，从创建到更新 281 秒。此次恢复同架构缓存，编译 31 秒，测试阶段 140 秒。冷构建的表现与本次结果分开记账。
