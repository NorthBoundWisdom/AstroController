
## 2026-11-11 A1 合同

提交：见 SurfacePlugins `feat: establish neutral surface plugin contracts`（下条补充短哈希）。新增 Swift 6 合同产品、MIT LICENSE，沿用现有初始 README。参数元数据不可变，构造和 Codable 解码均校验，ParameterID 单字符串 JSON。参数取值保留零锚点、端点、平分取低、toggle 中点规则；非有限输入有意改为结构化 invalidParameter 错误。插件值由宿主持有。

检查：`swift build --build-path build/swiftpm` 通过；`swift test --build-path build/swiftpm` 5 项通过；`git diff --check` 通过。边界脚本随 A2 建立。Linux 未验证（没有使用平台框架，仅 Foundation）；硬件未连接，未验证实体行为。公开 API 首次建立，清单在 A2 汇总；无宿主改动、无推送/标签/远端。

### A1 哈希补充

A1 提交：`2637f1f`。

## 2026-11-11 A2 一致性测试与虚构宿主

提交：`acf` 前缀占位不使用，请以本节后附实际哈希为准。新增 SurfacePluginConformance 独立测试支持产品，覆盖相同序列/时间结果、重复 snapshot、未知动作、索引越界、停止拒写、非有限/倒退时间以及失败不改变快照；参数/动作/指示灯唯一且带命名空间。两个虚构宿主只在测试中定义布局与呈现。边界脚本限制 Sources 导入和实际 manifest target 依赖方向，CI 配置 macOS/Linux。README 说明单产品及环境覆盖本地联调。

检查：`swift build --build-path build/swiftpm` 通过；`swift test --build-path build/swiftpm` 共 8 项通过（参数 5、一致性/布局 3）；`python3 configs/check_boundaries.py`、`git diff --check` 通过。Linux 未验证，已配置 CI，Foundation-only/Swift 6 严格并发；硬件与实际宿主适配未验证。无宿主行为改动。

**请求宣布合同可用**。公开 API 清单：

- 标识：StringIdentifier、PluginID、ParameterID、ActionID、IndicatorID（单字符串 Codable）。
- 参数：ParameterKind、ParameterDefinition（throwing init；显式 defaultValue；validated Codable；midpoint / clamp / normalized）。
- 错误/数据：JSONValue、PluginErrorCode、PluginError（code/fields）。
- 清单/时间/来源：PluginManifest、PluginSource、PluginTime（Double）、InputOrigin（hardware/interface/remote）。
- 控制台面：ActionReference（pluginID/actionID/index）、ActionDescriptor（indexCount）、IndicatorDescriptor、IndicatorSemantic（idle/queued/active/attention/done/stopped/fault）、IndicatorState、SurfaceDescriptor。
- 输入输出：PluginInput（start/stop/advance/invoke/parameterChanged）、ParameterWrite、PluginEvent、PluginUpdate、PluginSnapshot（isStarted/indicators）、ControlPlugin。
- 测试支持：TimedInput、ConformanceFailure、PluginConformance.check/declarations。

语义细节：动作索引从 1 开始；时间 finite/nondecreasing；失败不消费时间；stop 后 start 可重新激活。未知输入用 PluginError，参数非法解码与构造同样校验。AgentPlugin A3 会增加独立产品，不改变以上合同 API。

### A2 哈希补充

A2 实际提交为 `b8c5251`；上节占位文字无对应提交，应忽略。A1 实际提交为 `2637f1f`。

## 2026-11-11 A3 AgentPlugin

提交：`1af4848`。新增独立 AgentPlugin 产品，仅依赖合同。7 状态及原转换表原样保留（含同态和任何态转 error），公开值类型 AgentStateMachine，配置槽位数默认 8、无合同上限，越界抛结构化错误。Mock 时间线改为调用方 advance 与绝对 deadline，保留 .45/.55 与 .60/.45 间隔、全部进度阶段以及准备 .58 后同刻等待 .60。按事件逐阶段输出、快照给最终语义灯与进度，不含设备值。默认 anyOrigin Mock 可从硬件批准；interfaceOnly 实例仅界面来源可批准，硬件/远程拒绝且状态不变。

有意变化：移除领域本地化和实时时钟，改稳定 statusKey/注入时间；非有限/倒退时间明确错误，错误不消费时间；stop 中断 active slots、取消所有时间线，重新 start 不自动恢复。start 不启动单槽任务，primary 才启动。尚未装配到实际宿主；真实后端 I/O 和审批身份仍在宿主。

公开 API 新增（SurfacePluginContracts API 没有变化）：AgentRunState（isActive/nameKey/indicatorSemantic）、AgentSlot（id/state/progress/statusKey/lastUpdated）、AgentStateMachine（throwing slotCount/at init、slots、slot、transition、updateProgress、allows）、AgentApprovalPolicy（anyOrigin/interfaceOnly）、AgentPlugin（throwing init、static pluginID/primaryActionID/indicatorID、manifest/approvalPolicy/machine/isStarted/slots/surface、handle/snapshot、interrupt）。命名空间 agent，动作 agent.primary，一基索引；灯 agent.slot.N。

监督审查回应：

- 必须修复的非零 anchor 浮点边界：已按绝对 `time >= anchor + offset` 比较；补 anchor 10 和 1_000_000，初始及批准后每个精确 deadline 测试。
- 已批准 typed API 增补：`interrupt(_:at:)` 用于 decline/明确中断，active -> interrupted、取消单槽时间线，inactive no-op，越界/非法时间/stop 后返回错误；多槽隔离、waiting 不批准测试通过。批准依据为监督转达 B 的真实 App/Provider 用例，不扩展合同。

检查：`swift build --build-path build/swiftpm` 通过；`swift test --build-path build/swiftpm` 共 20 项通过（合同 5，布局/一致性 3，Agent 12；Agent 内遍历全部 49 转换对）；`python3 configs/check_boundaries.py`、`git diff --check` 通过。Linux 未验证（配置 CI 但未运行）；硬件未连接未验证。未改宿主，未推送/打标签/建远端。后续 Robot/Chassis/Output 未开始。

## 2026-11-12 A3 文档勘误与哈希更新

按监督核实结果，远端仓库已存在，origin/main 仍为初始提交 `09191a9`，没有版本标签。README 修正文案：远端已存在，但本次实现尚未推送，精确版本 `0.1.0` 尚未发布，因此集成仍需本地路径覆盖。仅此文案变化，无代码或公开 API 变化。

已 amend 自己未推送的 A3 提交：新哈希 `58f69af`，替代 `1af4848`。检查：查看实际 README diff，`git diff --check` 通过，提交后工作区干净；按监督要求不重复全套测试，既有代码测试结论不变。未 push、未 tag、未创建或修改远端；Linux、硬件和跨宿主 M1 仍未验证。

## 2026-11-12 A4 机器人与共同控制权

提交见随后哈希通知。新增 SimulationContracts（DeviceControl、proof/grant/metadata、SimulationError/Validation），RobotPlugin 独立产品（原 RobotSimulator/RobotModel/Actual/Snapshot/Trace typed API、ControlPlugin wrapper）。保留参考链运动、TTL、代次、序号、actual/target 分离和有界 trace。纯核心移除 UUID，要求宿主显式唯一 instanceID/namespace，内部计数确定；跨实例 namespace 隔离，重置不互扰。原错误 code 保留，message 改为稳定 reasonKey，`docs/simulation-error-mapping.md` 给宿主旧消息映射表。运动 stop 撤权后仍推进减速，pending-stop 拒写，完成才报告未启动。

有意变化：必须由宿主注入实例标识，错误文案外移，新增中性表面；未改物理硬件语义。检查：build、28 测试（新增机器人 8，迁入机器人领域原用例并加合同/隔离/运动停止）、边界、diff check 通过；Linux/硬件未验证。两个宿主需使用新的 SimulationContracts 类型，旧 Provider 错误翻译由宿主负责；API 已通知 B，源码无宿主修改。A5 下一步迁移底盘，不导入 RobotPlugin。

### A4 提交哈希

A4 为 `b9406bb`。

## 2026-11-12 A5 Ackermann 底盘

新增独立 ChassisPlugin，typed ChassisSimulator/AckermannModel/Actual/Snapshot/Trace 保持旧模拟语义，仅依赖 SurfacePluginContracts 和 SimulationContracts，不导入 RobotPlugin。实例唯一 ID 必须注入；跨同型 proof 拒绝，重置一实例不影响另一实例；保留转向速率、加减速、差速轮速、精确 TTL/command expiry 边界、stop barrier 和 bounded trace。ControlPlugin pending stop 减速完成才报告停用。

检查：build、39 项测试（底盘原有 8 + 合同/隔离/运动 stop 3，共增加 11）、边界、diff check 均通过。Linux/硬件未验证。行为变化与 A4 一致：随机 namespace 改宿主注入、错误消息改稳定键，无运动参数改变。源码不改宿主，旧 Provider 兼容由宿主负责。

### A5 哈希与 R2-01 必修闭环

A5 为 `a547a89`。R2-01 修复提交 `edb2163`：旧的 namespace.grant.N 可预测值已移除，DeviceControl / RobotSimulator / ChassisSimulator acquire 新增必须由可信宿主注入的 `controlToken: String`，同实例拒绝重复 token；宿主外层每次用新 opaque token（如 UUID），远程 payload 不得注入。公开 generation 不能推导授权。新增重授权/旧 proof 拒绝、旧 token 重用拒绝、公开 metadata 无 token、猜测计数 token 拒绝测试。保留跨实例 proof 拒绝测试。同步给 B/C。

另外修正 DeviceControl.advance 残留人类字符串为稳定键并补旧消息映射。检查：build、40 项测试、边界、diff check 通过；Linux/硬件未验证。合同公开 API 没有变化，仅 Simulation typed acquire 必须输入扩充。

## 2026-11-12 A6 参数输出、安全门和显式示例

新增 ParameterOutputPlugin（MotionSafetyGate、MotionLimit、ParameterSample/Frame、decision/status/snapshot、OSCCodec、JSONParameterLink、ControlPlugin wrapper）以及独立 ExampleParameterSets（referenceArm、protectedParameterIDs）。只依赖合同；无网络/回调/系统时钟，JSON session 和 OSC prefix 显式由宿主给出。迁移原完整安全门 11 测试、OSC 编码 5 测试、JSON session/epoch/sequence 3 测试，并补 3 合同/示例保护/非有限时间/stop 用例。

检查：build、62 测试、边界、diff check 通过；Linux/硬件未验证。`docs/output-differences.md` 列出两宿主差异与保守裁定：标量安全门新增新鲜 actual、独立 heartbeat、默认 .3 秒超时且边界过期、off/on rearm、per-cycle cap、ASCII；完整安全门改 Double 时间、非有限时间 fail closed、稳定 reason key。错误键映射在 docs/output-reason-mapping.md。示例保持九参数含 arm.enabled 双重保护，布局仍归宿主。actual/heartbeat 只供可信宿主 typed 投递，不开放远程伪造观测。公开 API 已准备供两宿主替换重复纯核心，套接字/认证留宿主。

### A6 哈希与 R2-02 必修闭环

A6 提交 `f91088f`；R2-02 修复 `fdb7031`。新 heartbeat 到达前距上次 >= timeout 时，立即清 armed/observedDisabled，但不永久 latch fault；新 heartbeat/actual 可存储，evaluate 仍等待 off/on，不能掩盖失联并自动恢复。新增等 .3 和大于 .3 边界回归，确认 disabled->enabled 后从新 actual 恢复。差异表注明这也比原完整安全门更严格。定向测试通过，随 A7 全部 73 测试再次通过。

## 2026-11-12 A7 共享远程绑定与注册表

提交：`2003f8b`。新增 RemoteToolContracts（strict descriptors/schema/arguments/context/failure、RemoteBinding、RemoteRegistry、RemoteEventJournal），四个独立 AgentRemoteBinding / RobotRemoteBinding / ChassisRemoteBinding / OutputRemoteBinding 产品；每绑定只依赖自身插件，无插件间导入。工具按监督批准 surface_ 前缀及最小集合；详见 docs/remote-tools.md。未开放 fault、actual、heartbeat 远程工具。output enable 依赖可信 context flag，disable 经动作立即评估停用帧。

注册表独占各实例值，通用 handle 驱动 hardware/UI/clock，typed binding lookup/replace 支持旧 Provider 访问同一个 simulator；无 remote shadow。整批安装原子、校验合同版本、surface命名空间与名称、实例冲突、同插件完整manifest/surface/tool descriptor一致、不同插件跨嵌套namespace碰撞。capabilities仅显示实际装配；surface_events实际读取同一有界日志，返回epoch/gap/latestSequence/events；有效mutation与明确状态更新才append，快照/非法输入/读取不消费时间或写事件。typed replace是可信显式同步入口，领域详细事件可由宿主共享日志追加。

R2-04：整数schema与typed读取对 JSONValue.number 保留原Int，double仅finite+Int(exactly:)接受；9007199254740993/Int.max/Int.min精确保留，fractional/NaN/inf拒绝。审批新增localOrigins（hardware/interface可批、remote拒），原anyOrigin/interfaceOnly不变；origin矩阵测试完整覆盖。

检查：build、73 测试（新增远程 10，含所有robot/chassis工具、registry原子/多实例/冲突、纯快照、host entropy、output权限/停帧、真实surface_events缺口、审批矩阵与精确整数）、边界、diff check 全过。Linux由监督独立Docker验证，本线程未声称通过；硬件未连接。未推送/打标签/创建远端。已通知 B/C 可编译SHA与最终API。响应丢失无重试引擎，宿主必须报告outcomeUnknown并快照恢复，重连不得重放副作用；HTTP/认证仍归宿主。

### A7 R2-03 / R2-05 必修及 typed model 构造补充

提交 `1bc0100`（替代尚未交接的中间 amend 哈希 ce2b23c）。新增 `RemoteRegistry.replace(binding, at: PluginTime, event: PluginEvent)`，验证metadata和event可编码后原子提交 canonical binding 与 journal；失败时两者不变。无事件重载限定可见snapshot不变的非状态同步，不用于生产mutation。新增本地typed命令经surface_events可见、纯快照不append、非法/回退时间更新不改变state/journal测试。B/C已通知生产typed操作必须调用新重载。

统一 `RemoteRegistry.validIdentifier` 完整匹配小写命名空间规则 `[a-z][a-z0-9_-]*(\.[a-z0-9_-]+)*`，manifest ID、所有surface IDs都校验；空白、换行、空local、重复点/非法字符均拒绝；清理重复surface比较。

按 B5 真实自定义model桥接用例新增 RobotModel / AckermannModel 全字段 public init，validate算法不变，公开typed构造测试通过。检查：build、76 测试、边界、diff check 全通过；Linux/硬件未验证。本次无宿主源码改动、无推送/标签。

### S6 注册表收敛

按监督建议删除本轮未发布的无事件 `replace(binding)` 重载：generic snapshot 无法证明隐藏actual/sequence/lastTime未变化，没有真实兼容用例，不保留临时旁路。所有可信typed写统一 `replace(binding, at:event:)`，idle clock通过handle按变化决定是否append。检查：build、76测试、边界、diff check通过；Linux由监督验证，硬件未验证。B/C需使用带事件重载；无生产接口兼容承诺受影响。

S6 收敛提交：`a4ad3ee`。目前共享包最终SHA；旧重载已从源码与文档完全删除。

### A7 R2-06 必修闭环：远程生命周期门禁

新增 RobotPlugin / ChassisPlugin 的只读 acceptsWrites（started && !stopping）及 advanceSimulation(dt)（推进同一个 simulator 且完成 lifecycle pending-stop）。所有远程设备写在typed操作前检查门禁；stop或pending-stop时 initialize/acquire/enable/renew/release/move/drive/reset/stop 都明确stopped。advance仍允许完成安全减速，不会复活实例；snapshot/trace纯读保留。显式host start之后才可远程写，不隐式启动。

新增robot/chassis两套运动中lifecycle.stop后全部写拒绝、pending acquire拒绝、远程advance完成减速、完成后所有写仍拒绝、读仍可用回归。检查：build、77测试、边界、diff check通过；Linux/硬件未验证。此前仅typedSimulator绕过门禁的缺陷已修，不再把未经审查SHA称最终。

R2-06 提交哈希：`2c3ae9f`，已交监督审查并通知 B/C；不是未经审查的验收声明。

## 2026-11-12 S6 文档与依赖说明

提交 `bc6b2faf2fb66c340722851e86d901a7b430338b`。README 对齐新 D2：提交remote+完整commit锁，Python stdlib/Git helper物化到host build/dependencies/SurfacePlugins，SwiftPM仅编译受管输入；SOURCE/PATH只是获取源，不编译相邻未提交源码；远端发布仍由用户决定。新增 docs/consolidation.md 评估已移入共享核心、唯一registry/原子事件与保留宿主控制台引擎的原因；不为少量wrapper重复增加抽象，无新产品/API。

纯文档检查：查看实际diff，`git diff --check` 通过；按范围不重复全套测试，最近代码提交2c3ae9f的77项通过结论不变。包工作区干净。Linux与两宿主验收证据由监督/宿主交接记录维护，本线程未把模拟或macOS单包结果当作实体/跨宿主验收。此提交交监督确认后冻结SHA；未推送/标签/远端创建。

### A7 R2-07 必修闭环与审批字段修正

RobotPlugin/ChassisPlugin.handle 比较真实 simulator.control.revision，变化时返回稳定 robot/chassis.simulation.updated 事件（仅revision字符串和simulated_time_s，无proof/token）。因此持续active的actual/time变化、同semantic下invoke stop撤权/制动都会进入registry全局日志，不依赖genericSnapshot捕捉隐藏typed状态。零dt/已完成stop后的无推进不造事件，Agent idle逻辑不变。

新增两种模拟器连续active两次advance真实actual变化各有事件、同semantic stop也有事件、snapshot不append、零dt/停稳tick不append测试。localOrigins拒远程字段改allowedOrigins=[hardware,interface]，interfaceOnly保requiredOrigin=interface，有针对性断言。检查：build、79测试、边界、diff check通过；Linux/实体硬件本线程未验证。最新提交交监督审查，宿主等待冻结通知后统一pin。

R2-07 提交哈希：`be63ff63228e02d73c2cb3e1f5a3cf46cc75842b`。

### B6 真实兼容请求：安全决策关联参数

提交 `570bcdd7f45e51576a890793d54473d51b5b8219`。MotionSafetyDecision 新增 public let parameterID: ParameterID?，public init(status:reason:command:limited:parameterID:) 默认 nil；waitingActual / actualOutOfLimits / invalidTarget 三个原失败点填入 limit.id，其余 nil。稳定reason键及remote schema不变。宿主可按field恢复原参数提示，不用重复gate校验。新增三失败关联第二参数ID、其他分支nil及public initializer默认值测试。

首轮编译检查发现机械替换错误（非有限clock分支误引用局部parameterID），已在交接前修正并amend同一任务提交；最终 `swift test --build-path build/swiftpm` 81项通过，build/边界/diff check通过，工作区干净。Linux需监督对后继SHA复核；硬件未验证。无其他API变更、无推送/标签。

### R2-09 MCP trace 输出对象兼容

RobotRemoteBinding / ChassisRemoteBinding 两个新 trace 工具的 outputSchema 从顶层 array 改 object{samples:array}，实际响应同步包 samples；旧 Provider trace 无改动，runtime/codec/模拟逻辑不变。新增 registry.tools 所有输出schema均为object的测试，两个trace严格samples shape测试，原运动trace回归改验证非空samples；文档仅同步该shape。

检查：`swift test --build-path build/swiftpm` 82项通过，build/边界/diff check通过，包工作区干净。Linux后继SHA由监督独立确认，硬件未验证。新提交交监督review后通知宿主同pin。

R2-09 提交哈希：`abc51e8db3cda36288954603679fa48b075298e3`。

### Float32 初始 baseline 边界复核（仅复现与方案，未改冻结SHA）

使用真实共享gate的临时 XCTest，独立 `--build-path build/review-floatwire` 运行1项通过后删除临时测试；源码git干净。日志 `SurfacePlugins/build/floatwire-review.log`（ignored）94–96：.float32 + actual Double(0.1)、limits0...0.1、off/on同刻 -> ready且enabled command0.1；wire Double(Float(.1))=0.10000000149011612>max。真实OSC Float actual在同边界已被actualOutOfLimits拒绝；Double actual + .double gate保留.1且不需Float转换。

只读路径核对：B OutputController对OSC/WebSocket/rosbridge均.float32，但OSC actual由.float解码回Double，JSON actual/command为Double。C shared gate为.float32，trustedOSCActual typed入口允许任意Double。建议待监督裁定：shared.float32首次seed要求实际值精确Float可表示，否则invalidActual+关联ID，输出停帧并要求重新off/on，不放epsilon或修改actual；已有representable baseline后原quantized fallback才安全。同时B按实际wire选择OSC.float32、JSON.double，避免不存在的JSON->Float wire组合被新增误拒。C真正OSC Float遥测不受影响，任意Double typed遥测会明确拒绝。此条仅方案，未改代码/提交/pin。

### R2-12 Float32 初始/重武装 baseline 安全修复

按监督基于复现的必修裁定，仅在 precision.float32 且需重新seed（previous != ready）时检查actual的 Float 转换有限且回转Double严格等于actual；否则 invalidActual + parameterID，稳定新键 output.actual_not_float32_representable，停帧并清armed/observedDisabled。没有epsilon、不修改actual、不放大零movement区间。新鲜可表示actual不会自动恢复，必须实际off/on；已ready的可表示output不因无关Doubleactual重seed，正常quantized保留，.double路径不变。

新增5项测试：max.1/actualDouble.1、内部非repr与Float溢出seed拒绝；真实Float可表示actual零位移通过；double.1通过；fresh actual后必须off/on；ready output保持可表示且baseline不被无关actual覆盖，重武装再严格检查。完整87测试、build、边界、diff check通过。新reason语义及有意保守变化写入输出文档；B按wire选OSC.float32/JSON.double，C据reason给提示，由各自宿主实现。Linux后继SHA由监督复核，硬件未验证。源码无其他API变更，提交后包工作区干净。

R2-12 提交哈希：`649a7066d372c6f2a978f9126f3ed175858bf3f7`（待监督review冻结）。

## 发布前审查 Stage 1：P1 事件噪声与静默提交

按本轮监督裁定，replace(binding,at:event:PluginEvent?)允许显式nil，仍验证metadata与finite/nonregressing独立lastCommittedTime；handle无事件和remote成功mutation同样消费写时钟，读不消费。失败state+journal+写时钟均不提交。没有无at重载。默认journal容量1024。

新增共同SimulationEventState/Policy，排除time/revision/sequence/trace计数，只比较phase/motion/control/fault/actual。critical/首末即时，持续actual默认.25s（不允许<.25），空闲无事件；Robot/Chassis提供simulationEvent(at:)供B typed更新复用，与handle同一策略，Provider计数/trace算法不变。旧R2-07两次通知测试第二步改.4，并单独证明.2被抑制、.25才通知、invalid/backward helper不污染观察标记。文档写清1024容量和多实例速率保留公式。

检查：build、93测试（含idle10000ticks无事件、steadyoutput1000静默提交、nil独立clock原子、运动限频与首末/fault即时、两运动实例两分钟960记录保留）、边界、diff check通过。仅macOS本机检查，Linux后继由监督统一验证；无硬件。后续catch-up/P3尚在进行，API阶段已给B/C并行接入，不宣称最终pin。

### Stage 1 提交哈希

`87d89a858a1bea91760d300e0ae54210e88306bd`。

## 发布前审查 Stage 2：P2-2/P2-3/P3-1–4

Robot/Chassis wrapper新增maxCatchUpGap默认2秒（构造校验有限正值），超限handle.advance注入host_clock_gap撤权并冻结当前位置，不循环追帧；成功更新重锚hosttime，后续小步能推进clock但不会清fault或恢复运动。typed simulator Provider1.0积分/revision/trace算法不变。ControlPlugin边界捕SimulationError映射PluginError，fields保domainCode/reasonKey；typed simulator仍SimulationError。

各独立binding新增defaultInstanceID：agent.mock / robot.reference / chassis.reference / output.parameters，推荐capabilities发现实际装配。JSONValue新增roundedIntValue/exactIntValue，intValue保无deprecation的旧rounded alias；新RemoteArguments统一exact，number(Int)保全位。ParameterDefinition.defaultValue仅要求finite不拒越界，文档明确宿主在存储/应用前clamp/canonicalize，并测试正范围default0旧JSON可读。

DeviceControl近期token guard限定256 FIFO，同代次近期重复拒绝，generation换代清空；global fresh opaque token仍可信host责任，不再承诺无限历史检测。长期10000次acquire/release内存计数始终<=256、旧proof/freshgrant/跨代次安全测试通过。

检查：build、100测试、边界、diff check均通过，包工作区干净。新增7项覆盖两种模拟器大gap冻结/撤权/重锚fault不清、配置/错误边界、token长期有界、整数兼容、旧默认值、默认实例ID。Linux后继SHA由监督独立验证；实体硬件未验。B/C宿主接入及output/授权/UI整改由对应窗口完成，本线程未改宿主代码/未推送标签。

### Stage 2 提交及命令观察基线补充

Stage 2：`0d36301872efd5c65c4d4f771cf16fa3f163c36f`。

按监督补充，两个远程simulation binding成功typed命令后同步调用同一simulationEvent helper（仅更新观察policy，命令仍由registry统一记录一次）。这样initialize/acquire后的下一个idle tick不会重复critical；B typed命令也须调用该helper后写显式command事件，已通知。新增两项测试覆盖robot/chassis typed及remote两条命令后idle不重复、原命令历史两条完整保留。检查：build、102测试、边界、diff check通过；Linux待监督独立验证、硬件未验证。无API再扩大，包干净。

命令观察基线补充提交：`35fda60e0058439cbd6f056aae0e9dd7dc66ed15`。

### Stage 2 必修：pending lifecycle.stop 遇大gap仍保持停用

大gap分支捕获wasStopping；若此前在完成生命周期停用，注入host_clock_gap后将started=false再清stopping，不能因故障处理重新获得acceptsWrites。普通active实例仍started+fault等待显式reset，不改变既定恢复语义。新增两模型运动stop->大gap后isStarted/acceptsWrites=false、remote reset/acquire仍stopped、snapshot/trace可读回归，并对原active-gap用例明确断言保持started。

检查：build、103项测试、边界、diff check通过；包干净。Linux由监督独立复核，硬件未验；无新API/无Providertyped算法变动。本次后继交监督审查，再发最终同锁SHA。

pending-stop gap 必修提交：`add3c2404e4d2dbe3f9d0861bbda01c013018669`。


## 2026-11-12 · S1-A 可选公开模拟控件合同

- 提交：`194e062`（feat: publish optional simulation control contract），main 本地提交，未 push/tag。
- 新增独立 `SurfaceControlContracts`：稳定 profile/control ID 与版本、absolute/relative/button 编码、独立反馈范围、只读 mapping 描述、严格 `surface_control_discover/snapshot/input/feedback/events/reset` 请求和公开 Schema。新增 `surface-control-schema` 生成器与受测的静态 Schema 文件。
- 生命周期：所有事件固定 simulation，origin 由可信宿主注入；instance/epoch/mapping/profile 与精确十进制 sequence CAS fencing；accepted/ignored 均消费序号；独立有界控制日志（默认1024），旧epoch/未来或丢失cursor明确报错；feedback不产生input。宿主先验证、复制engine/session、按实际结果记录后一起提交。
- 时钟：写入/seed/reset验证有限单调时间；reset保留新时钟水位；snapshot/events注入当前server_time但不推进提交时钟。host-only seed仅从当前已知Mock raw状态，epoch内首次、seq0、整批原子校验，不生成操作事件。
- 检查：完整 `swift test` 通过115测试（历史103+新12）；`swift run surface-control-schema`成功，发布Schema与descriptor一致测试通过；`git diff --check`通过。未改写/减少旧断言。Python jsonschema包未安装，未声称外部JSON Schema验证器通过。
- 有意行为变化：仅增加显式可选simulation合同；新mutating工具要求CAS，重复请求拒stale_sequence，未知编码/profile拒绝；旧Provider1.0/业务surface工具未改。权限、protected规则、实际engine处理与布局保留宿主负责。
- 未验证：两host真实Mock接入、网络/进程/交付件、Linux、Pipe消费联调和任何硬件。本轮只读Pipe P4/console.py，未改外部项目。
- 后续：B/C锁定本提交从受管目录编译；root审查后修订。S2需通过真实host驱动fixture，未新增抽象随机/故障引擎。


## 2026-11-12 · S1-A审查修正 / S2-A可重复场景规格

- 提交：`5d09c90`（fix: align control output validation with published schemas）与 `1510821`（test: specify reproducible cross-host simulation scenarios）；当前完整SHA `15108219ea5f760ce0201bd2a359a1f1560561a6`，main clean，本地提交未push/tag。
- S1修正：mapped_value只接收有限number/bool/非空string；object/array/null/nonfinite/empty-string统一invalid_result、失败不记账。生成器 `--examples` 产生6工具7对真实typed请求/结果，含accepted及ignored input；文档说明当前native整数grid及seed/last-accepted raw输入语义，不把feedback位置或snapshot当操作/actual证据。
- S2交付：中性版本化JSON fixture、JSON Schema与执行规范；4场景40步骤，涵盖4逻辑输入/3反馈角色、CAS拒绝旧请求、fresh-CAS同raw ignored、反馈不产输入、epoch reset/坏编码、capacity4 gap、inprocess NaN/clock与两实例restart隔离。B/C均确认可驱动各自真实Mock/session；核心不新增假engine、随机或抽象fault层。
- 检查：完整 `swift test` 116测试全过（历史103+新13）；外部隔离 `/tmp/astro-control-schema-venv` 的 jsonschema 4.26验证13份Schema定义、7对typed请求结果与4场景40步骤全部通过；可复现脚本输出 `{status:pass,schema_definitions:13,typed_request_result_examples:7,scenario_count:4,scenario_steps:40}`。`git diff --check`通过。Python验证器仅开发工具，无产品依赖、未改全局Python。
- 有意变化：新合同output与已公布schema对齐；S2仅提供供真实host运行的输入规格，不把schema pass写成场景/网络通过。旧业务/Provider合同及既有源码未改。
- 未验证：两host最终fixture执行、独立Linux与新交付件联调待对应窗口/监督执行；外部Pipe只读，实体硬件未连接。


## 2026-11-12 · S1-A 边界检查登记修复

- 提交：`53f20869d64491d841b50213452e93cd6c1eccb4`（fix: register simulation control target boundaries），main clean，未push/tag。
- 监督独立Linux复验发现：`1510821` 的116 Swift测试通过，但 `configs/check_boundaries.py` 因未登记新target而失败；此前A交接只报告swift/schema/diff检查，未执行boundary。这一遗漏现已修复。
- 仅在既有allowed映射增加两个精确target依赖：SurfaceControlContracts→SurfacePluginContracts+RemoteToolContracts；SurfaceControlSchema→SurfaceControlContracts+SurfacePluginContracts。没有放宽其他导入、平台、命名或全局依赖规则。
- 本机实际运行 `python3 configs/check_boundaries.py` 输出 `Boundary checks passed`；`git diff --check`通过。该提交只有脚本2行，Sources/Package无diff，因此按监督要求未重复116测试。
- 未验证：后继提交Linux boundary由监督补验；两host后继锁定/真实场景与网络由对应窗口负责。行为变化仅使检查器认识已存在的正确依赖图，无产品行为变化。

## P1-A 合同 1.1 + SDK/schema/fixture/集成示例收归共享（2026-11-12）

基线 `53f2086`（开工 fetch：领先 origin 5、无分叉、工作区干净）。提交前再次 fetch：origin 未动、无分叉。均为本地提交，未 push、未打 tag。

提交：
- `34e5fb1` feat(contract): mappingRevision、能力词表、数值规范化、input.hold/renew、contract_version 1.1、重新生成 docs/surface-control-tools.json
- `584c03e` test(fixture): 新文件 fixtures/surface-control-software-v1.1.json（v1 原文件逐字节不变）、scenario schema 增 advance/renew 等可选字段、校验脚本覆盖两份 fixture
- `ed59e21` feat(sdk): clients/python/surface_control SDK 1.1.0 + clients/python/tests
- `05f645d` feat(integration): integrations/pipe/pipe_surface_trial.py + 测试 + README；check_boundaries 新增 clients/integrations 隔离检查
- `68b7a5c` docs: docs/surface-control.md「Contract 1.1 changes」逐条行为变化、README 目录说明

改动要点：
- `ControlProfile.mappingRevision`：每控件 id/input_kind/encoding/range/feedback_range/feedback_kinds(排序)/mapping/hold 规范化 JSON（按控件 ID 排序、sortedKeys、无空白；整数值且 |x|<2^53 输出整数，其余 Swift `Double.description` = Python `repr`）→ FNV-1a 64 → 16 位小写 hex。自写序列化（`ControlCanonicalJSON`），不依赖 JSONEncoder。Swift 与 Python 有同一钉死用例互验（示例 profile → `99b95ecb012073e4`）。
- `validateExpected` 顺序 instance → profile → mapping → epoch。
- `ControlCapability.registered` 词表 + `x.<host>.<name>` 私有前缀；`validate()` 做一致性检查。
- `SurfaceControlSession.normalized` / `isUnchanged(_:)`；seed、input、feedback、event value、mapped_value、snapshot 统一数值表示。
- hold：`ControlHold{rest_value,max_hold_s}`、`ControlInput.hold_s`、`ControlEvent.hold_deadline`、`ControlSnapshot.holds`（可选）、`ControlRenew`/`ControlRenewResult`、`renew(_:at:)`/`validateRenew`、`dueHoldExpiries(at:)`、`recordHoldExpiry(controlID:mappedValue:at:)`、`nextHoldDeadline`、`validateNoPendingExpiry(at:)`；错误码 `unsupported_hold`/`hold_expired`/`hold_expiry_pending`。
- 便利 API：`SurfaceControlSession(instanceID:epoch:profile:)`、`reset(expected:expectedSequence:epoch:profile:at:)` 自动用派生 revision；显式 `mappingRevision:` 版本保留。
- `RemoteToolDescriptor.init` 新增默认空的 `optional:` 参数（源码兼容）；SurfaceControlTools 严格解析改为“必填全在、无未知字段”。

检查（本机 macOS，Swift 6.4.2，Python 3.14.10）：
- `swift build --build-path build/swiftpm`：通过
- `swift test --build-path build/swiftpm`：129 tests，0 failures（新增 ControlV11Tests 13 个；ControlTests 13 个）
- `python3 configs/check_boundaries.py`：Boundary checks passed
- `swift run surface-control-schema --examples > /tmp/sc-examples.json` + `build/venv-jsonschema`（jsonschema 4.26.0）运行 `scripts/validate_surface_control_schemas.py`：pass；15 schema 定义、11 个类型化示例；v1 fixture 4 场景/40 步，v1.1 fixture 6 场景/65 步
- 生成器输出与 docs/surface-control-tools.json 一致（diff 无差异）
- `python3 -m unittest discover -s clients/python/tests`：24 OK；`-s integrations/pipe/tests`：1 OK

既有断言因合同变化而修改（逐条）：
1. ControlTests `profile()` capabilities 增加 `feedback.value`、`feedback.indicator`（新一致性规则要求）。
2. `testRelativeFeedbackRange...` 的 profile 增加 capabilities `["input.relative","feedback.value"]`（原为空）。
3. `contract_version` 断言 "1.0" → "1.1"。
4. 工具数 6 → 7（新增 renew）。
5. `testJournalOverflow...` reset 后用旧 expected（旧 mapping + 旧 epoch）期望由 `stale_epoch` 改为 `stale_mapping`（校验顺序变化），并新增同 mapping 旧 epoch → `stale_epoch` 断言。
6. Python SDK 测试迁移自 BCR 原件：所有原断言保留；`discover` 不再内置 profile 白名单；`readback` 事件改为必须拒绝（加入无效事件列表）。
未删除或放宽其它断言。

未验证：Linux（CI 已配置但未推送，未跑）；未在任一宿主上运行 1.1 fixture（属 P2）；SDK 的真实 HTTP 传输未在本仓测（仅 fake call；宿主现有 HTTP 集成测试在 P2 改用本 SDK 时覆盖）；Pipe 演练脚本只跑了“已有输出目录零变更”单测，未连真实 Pipe/宿主。

有意的行为变化：
- **旧 profile 校验失败**：BCR 当前 capabilities（`stable_control_ids`、`display_only_feedback`、`explicit_input_permissions`）与 XTouch（`display_feedback`、`absolute_input`、`button_input`、`layered_controls`、`touch_protection`）均不在词表且无 `x.` 前缀，锁定本 SHA 后 `SurfaceControlSession.init` 会抛 `invalid_profile`。宿主必须在同一提交里改用词表（私有能力改成 `x.bcr.*` / `x.xtouch.*`），否则启动失败。
- **校验顺序**：mapping 先于 epoch，旧 identity 若 mapping 也变返回 `stale_mapping`。
- 数值规范化：快照/事件里整数值的 `.double` 改为 `.number`（JSON 线上 `80.0`→`80`）。
- `contract_version` 1.1；1.0 请求照常接受；SDK `discover` 默认接受 1.0/1.1，profile 白名单由调用方传入（默认不限）。
- SDK：`readback` 事件被拒；`Client` 的 `provider_id` 必须与 `provider_header` 同时给出（原 SDK 写死 `BCR-Provider-Id` 头，现由调用方命名——BCR 需传 `provider_header="BCR-Provider-Id"`）。
- Pipe 演练：on/off 原始值由 127/0 改为控件 range 最大/最小（boolean 控件用 true/false）；需要 SDK 1.1.0 zip。

给 B/C 的 P2 采用说明：
1. 锁定新 SHA（本仓 HEAD `68b7a5c`，推送前从本地 Git source 物化）。
2. 会话：用 `SurfaceControlSession(instanceID:epoch:profile:)` 与 `reset(expected:expectedSequence:epoch:profile:at:)`（或显式传 `profile.mappingRevision`）；删除随机/常量 revision。XTouch 切层若不换映射，revision 不变、epoch 照换（D19-7 下切层不换 epoch）。
3. capabilities 改词表：至少声明实际出现的 `input.*`、`feedback.*`；`simulation`、`controls.stable_ids`、XTouch `controls.layered`；私有能力 `x.bcr.*` / `x.xtouch.*`。
4. no_change 判断改用 `session.isUnchanged(input)`；seed 可直接传 `.double`，会话内会规范化。
5. hold（如宿主声明 `input.hold`）：描述符加 `hold`；宿主必须在无请求时也按自身单调时钟推进到期（BCR MainActor 定时任务；XTouch accept 循环带超时 poll）：对每个 `dueHoldExpiries(at: now)` 先把 `restValue` 作用到自身引擎，再 `recordHoldExpiry(controlID:mappedValue:at:)`；`nextHoldDeadline` 可用于排程。所有读写在未处理到期时抛 `hold_expiry_pending`，宿主须原样透传该码。
6. 新工具 `surface_control_renew`：`SurfaceControlTools.parse` 返回 `.renew(ControlRenew)`；需要 simulation input 许可并计入写预算；调用 `session.renew(_:at:)`，返回 `ControlRenewResult`；不推进 sequence、不写事件。错误码新增 `unsupported_hold`、`hold_expired`、`hold_expiry_pending` 需在传输层保留。
7. 1.1 fixture：`fixtures/surface-control-software-v1.1.json`，新增 role `hold_input`（button/boolean 且带 hold）、操作 `renew`/`advance`，语义见 docs/surface-control-scenarios.md。
8. 从受管依赖（BCR `build/seed/SurfacePlugins`，XTouch `build/dependencies/SurfacePlugins`）打包的文件清单：
   - SDK zip（`surface-control-sdk-1.1.0.zip`，zip 内为 `surface_control/__init__.py`）：`clients/python/surface_control/__init__.py`
   - Schema：`docs/surface-control-tools.json`、`docs/surface-control-scenario.schema.json`
   - Fixture：`fixtures/surface-control-software-v1.json`、`fixtures/surface-control-software-v1.1.json`
   - 文档（可选随交付）：`docs/surface-control.md`、`docs/surface-control-scenarios.md`
   - **不进通用交付**：`integrations/pipe/*`、`clients/python/tests/*`
   - 删除宿主副本：`Clients/Python/surface_control`、`Schemas/SurfaceControl`、`SOURCE.json`、`examples/pipe_surface_trial.py` 及其测试；BCR `verify_surface_control_transport.py`、XTouch `test_http_simulator.py` 改为从受管依赖导入 SDK（`CommandCursor`/`Client` API 兼容，`Client(provider_id=...)` 需加 `provider_header`）。manifest 记录 `surface_plugins_revision` 与逐文件 sha256，`surface_control_contract: "1.1"`、`surface_control_sdk: "1.1.0"`。

偏离 D19 之处：见交接最终回复（hold 不允许用于 relative 控件；accepted 的非 rest 无 hold_s 输入亦清除租约；renew 推进写时钟；快照新增可选 `holds`；fixture 用新文件而非原文件升版）。

## P3-A Pipe 集成导入面修复 + 消费者指引 + 交付 manifest 约定（2026-11-12）

基线 `68b7a5c`（开工 fetch：与 origin/main 一致、工作区干净）。提交前再次 fetch：origin 未动、无分叉，本地领先 3。均为本地提交，未 push、未打 tag（由监督推送）。未改 Swift 合同、已发布 1.1 schema、fixture、SDK。

提交：
- `9212a73` fix(integration): Pipe 演练改为从可安装包导入（R4-34），profile 前置校验，progress 按声明范围换算
- `8e7e555` docs: `docs/surface-control.md` 新增 Consumer guidance；新增 `docs/surface-control-delivery.md`（回应 SC-R03..07）
- `e527bd0` docs(readme): 从受管依赖 cache 直接导入 SDK 须关闭 bytecode（C-s5-2）

改动要点：
- `integrations/pipe/pipe_surface_trial.py`：新参数 `--pipe-package <.../drivers/bcr_provider>`，导入 `pipe_bcr_provider.controller.trial`（owned_mock/save/prepare/validate_trial）与 `.bridge`（JsonHTTP/ActionGate/Journal/dispatch/feedback_values），校验两个模块文件确在该目录下，导入前记录 sha256、演练后复核，写入报告 `pipe_tool_hashes` 与 `pipe_import`。`--pipe-tools` 保留为显式 legacy：仅当该目录 `controller_trial.py` 自带这些符号时可用，否则以固定文案报错并指向 `--pipe-package`，零变更。两者必须且只能给一个。
- discover 之后、输出目录预留与 reset 之前校验 profile：七个角色各有唯一 parameter 映射；state/link 控件须声明 `indicator` 反馈；progress 须声明 `value` 反馈且有数值范围。Pipe 的 progress 为 0..127，按控件 `feedback_range`（否则 `range`）换算并落在 step 网格上。
- `--provider-id` 与 `--provider-header` 必须成对（BCR 用 `BCR-Provider-Id`，XTouch 两者都不给）。
- 失败时 stderr JSON 新增 `reason`：仅本脚本自己的固定文案，传输/被导入模块的异常文本仍不打印。
- 文档：时钟换算规则（SC-R07）、写入者/只读者模型（SC-R05）、无 mapping 控件能否输入属宿主声明（SC-R06）、续租对只读观察者不可见（SC-R04），后三项的合同级改动列为 open topic；manifest 公共字段约定（SC-R03）。

检查（本机 macOS）：
- `swift build` / `swift test --build-path build/swiftpm`：129 tests，0 failures（未受影响）
- `python3 configs/check_boundaries.py`：Boundary checks passed
- schema 校验脚本（build/venv-jsonschema）：pass，15 schema 定义、11 示例，v1 4 场景/40 步，v1.1 6 场景/65 步
- 生成器输出与 `docs/surface-control-tools.json` 逐字一致；`fixtures/`、`Sources/`、`Tests/`、`clients/`、scenario schema 相对 HEAD 无 diff
- `python3 -m unittest discover -s clients/python/tests`：24 OK；`-s integrations/pipe/tests`：7 OK（原 1 个）
- 对真实 Pipe 检出（只读，`python3 -B`，未写入任何文件）仅验证导入面：`--pipe-package` 路径成功导入 trial/bridge 且文件位置校验通过；`--pipe-tools` 指向其 `tools/` 时按预期报 thin entry point 错误。

既有断言变化：原单测“已有输出目录零变更”保留（reset/input/feedback 调用为空、输出目录仍为空、未调用 prepare），改为经假包走真实导入路径而不是 patch `import_module`。新增 6 个用例：整段演练（假包形状与当前 Pipe 一致）、progress 换算、legacy thin entry 报错、legacy 带符号仍可用、参数互斥/缺失、profile 不满足时 reset 前失败。

未验证：未对真实宿主进程 + 真实 Pipe Mock 部署端到端运行演练（假 SDK/假 Pipe 包单测 + 真实 Pipe 仅导入）；Linux 未跑。

有意的行为变化：
- `--pipe-tools` 不再必填；`--pipe-package`/`--pipe-tools` 二选一，否则失败。
- profile 缺角色映射或反馈种类不符，现在在 reset 之前失败（原先在 reset 之后 KeyError 或宿主拒绝）。
- progress 反馈值由 Pipe 原始 0..127 改为按声明范围换算（127 范围下数值不变）。
- 报告新增 `pipe_import`；`pipe_tool_hashes` 的键在 package 布局下为 `pipe_bcr_provider/controller/{trial,bridge}.py`。

给 B/C：
- B 立即可用的命令行见 `integrations/pipe/README.md` Usage。
- manifest 对齐 `docs/surface-control-delivery.md`：BCR 现缺 `schema_version`、`source`、`source_dirty`（现为 `dirty`）、`profile_id`、`profile_version`、`mapping_revision`、`surface_plugins_files_sha256`（现为 `surface_control_sources`），`artifact` 现为产品名；XTouch 现缺 `artifact`（现为 `product`）、`mapping_revision`。两宿主 `files_sha256` 均需含 `control-contract.json`。
- 宿主测试若直接从受管依赖 cache 导入 SDK，须 `PYTHONDONTWRITEBYTECODE=1` / `-B`。

遗留与请求：
- 演练依赖 Pipe 的 `pipe_root()`：包不在 Pipe 检出内时需设 `ROBIMWELD_PIPE_ROOT`。
- BCR 当前 manifest 仍能通过脚本的 `delivery()`（只查 contract/sdk/files_sha256/source_commit），但字段名未对齐前不满足 SC-R03。
- open topic（需升 schema，本轮未做）：事件带稳定写入者标识、profile 标注可输入控件、events 页携带 holds。

## N-A1 — 2026-11-12

提交 `a766a25c20b403d62b304610562fb678c8eab810`。合同升 1.2（schema_version=1）：新增 capability-gated 可选反馈序号、事件页读取时刻 holds、accepts_input 声明及 profile 完整一致性校验；false 输入共享 session 返回 permission_denied。新字段计入 canonical revision；不带新字段的旧示例仍固定 99b95ecb012073e4，新字段示例 Swift/Python 算法对照固定 d7291a4e96e8aba4。可信 seedInputs 可种入只读控件 raw state，仍检查 encoding/value/time，且不生成输入。

验证：swift run schema / schema --examples 成功；swift test --build-path build/swiftpm 全部 133 XCTest（8个测试产品）通过，0失败/跳过，日志 build/n-a1-swift.log；boundaries通过；生成器与 docs JSON diff 为空；jsonschema校验15 schema /13 typed examples，旧fixture4场景40步与6场景65步通过；SDK原24 / Pipe原7单测通过。完整 swift build 已由生成器构建覆盖，本轮最终再跑指定裸命令。新增4项Swift测试。既有断言仅 ControlTests.testTwoProfilesUseIdenticalInputSemanticsAndExplicitSimulationSource 的 contract_version 从1.1改1.2，理由为D22版本升号，其余不改。

有意变化：省序号仅在声明 feedback.unsequenced 时接受，仍占序号；显式序号保原CAS。所有identity/time/pending-expiry约束保留；input/reset仍必带序号。accepts_input声明不完整或未声明能力却带字段均invalid_profile。事件页holds省略表示无租约。无硬件/Linux/宿主执行验证；开发窗口不push/tag。省略历史Claude署名，按监督纠正不虚假归属。

## N-A2 — 2026-11-12

提交 `ea5b8452fead5a231453ae3e45e42484e2967f17`。新增v1.2夹具（9场景83步），完整重复1.1场景并增加无序号反馈/旧输入CAS拒绝/显式snapshot刷新、事件页当前租约获得/续租/到期、accepts_input=false拒绝。scenario schema新增可选omit_sequence、expected_sequence、hold_deadlines_at_s、role accepts_input及refresh_sequence操作；场景文档逐条定义。blocked_input不限编码，minimum按numeric minimum或boolean false解释。jsonschema 15定义/13示例及三个fixture4/40、6/65、9/83全部通过；git diff e527bd0 -- 两旧fixture为空；diff --check通过。无Swift源码变化，沿用N-A1全量133测试；无宿主执行验证。新fixture是交错序列，实际并发由宿主transport测试证明，不冒称并发执行。未偏离D22；未push/tag。

## N-A3 — 2026-11-12

提交 `1ddfdaf2ae1fb565020d06be3284824d97fb5b7b`。SDK1.2.0支持1.0/1.1/1.2：feedback()在capability存在时默认不送CAS，返回序号可大于旧本地值+1；可显式sequenced=True保旧CAS；不支持时显式False拒绝。refresh_sequence()只读1次snapshot返回序号，保identity/单调时间与序号栅栏，无重发。accepts_input()/Client.accepts_input()给True/False/None三态，validate_input_declarations()在discover验证完整声明；mapping_revision加入字段。EventCursor.holds及holds_server_time/holds_request_started_monotonic/holds_received_monotonic暴露读取时刻租约，不变造输入事件或意图。

验证：SDK35单测（原24+新增11）全部通过，Pipe原7通过，boundary及diff --check通过；Swift无变化沿用133。既有Python断言有三类必要版本修改：ClientTests.test_version 1.1.0→1.2.0；test_contract_versions 中拒绝未知宿主1.2→1.3、拒绝未知SDK allowlist1.2→1.3。Fixture.discovery辅助的派生revision分支覆盖1.2（并非放宽断言）。既有1.1映射哈希99b95ecb012073e4断言原样通过；新Swift/Python1.2哈希d7291a4e96e8aba4一致。无SDK自动重试，stale_sequence确定未执行；transport_unknown仍未知结果。未验证真实transport/硬件/Linux；不push/tag，无D22偏离。

## N-A4 — 2026-11-12

提交 `c023506bdda708167d70b26c3ab27003fbece814`。Pipe示例delivery()在SDK导入前严格验证schema_version为integer1（拒bool）、source为simulation、source_dirty为boolean false；支持合同1.2与SDK1.2.0，保留现有1.1.0交付件加载。文档明确两宿主均以根manifest.json成立；BCR另份surface-control-manifest.json无需特判。仍验证每个files_sha256条目相对路径、regular非symlink、边界与hash。

集成单测10（原7+3新）全过，覆盖字段错误/缺失、pin错误、任意文件hash被改、两SDK版本、Provider私有额外字段。实际只读delivery验证：BCR build/p3b-provider，根manifest SHA e62004598a42015a57f888d32f1e16de4c1002d988d37f7b903da31f3b005842，全部32文件hash通过；XTouch build/deliveries/xtouch-surface-simulator-4a00114，根manifest SHA 59b9ba54420cbc8821715c9a635f67fa40067558ab9663e93ef2d56582959c33，全部15文件hash通过。两zip内surface_control/__init__.py hash也匹配各manifest.surface_plugins_files_sha256对应字段，SDK1.1.0成功导入。未运行Pipe平台/不改Pipe源码，不冒称任务闭环。不push/tag；SDK版本兼容扩展是采用N-A3的必要配套，无D22偏离。

## N-A5 / N-A 最终交接 — 2026-11-12

文档提交 `8a9f3b31f6fe2d5c3bde171da305dc7059060de0`。新增Contract1.2 changes，逐条写明省CAS但占序号、stale_sequence确定未执行与显式refresh、事件页当前holds、完整输入声明与permission_denied、hash兼容、SDK新API和时钟换算。Consumer guidance已关闭输入声明/事件页租约两个open topic，仅保留写入者身份及其凭据绑定模型。根manifest规范示例采用1.2。无D22扩展/未改Pipe源码/未push或tag。共5个主题提交均可独立构建（后三个无Swift源修改），HEAD干净。

最终指定验收（HEAD相同代码/文档提交前完成；日志build/n-a-final-{build,swift}.log）：
- `swift build` 通过。
- `swift test --build-path build/swiftpm` 133 XCTest，8产品计数7/3/30/12/27/30/12/12，0失败/0跳过；另Swift Testing各产品0测试输出不计数。
- `python3 configs/check_boundaries.py` 通过。
- `swift run surface-control-schema > /tmp/sc-tools.json && diff ... docs/surface-control-tools.json` 逐字相同。
- `swift run surface-control-schema --examples` 成功；build/venv-jsonschema校验15 schema定义、13 typed request/result examples、fixture v1=4场景40步、v1.1=6场景65步、v1.2=9场景83步全部pass。
- Python `-B` SDK35、Pipe集成10单测全部通过，0失败/跳过；既有测试版本断言变化完整清单在N-A1/N-A3中，无其他旧断言删除/放宽。
- `git diff e527bd0 -- fixtures/surface-control-software-v1.json fixtures/surface-control-software-v1.1.json` 为空；`git diff --check`通过。
- 两现有交付件delivery()及全部文件hash/SDK源码hash验证详见N-A4；本轮未执行真实HTTP场景、Linux、Pipe平台、实体硬件，不将它们称为通过。

给B/C采用说明：
- 锁定完整共享HEAD `8a9f3b31f6fe2d5c3bde171da305dc7059060de0`（监督审查推送后）；profile version改1.2，同时声明`feedback.unsequenced`、`controls.input_declared`。
- 每个ControlDescriptor构造器增加`acceptsInput:`，布尔必须如实，false输入共享session报permission_denied。未声明cap时所有字段必须nil，否则profile invalid。可信seedInputs仍可种入false控件初始raw。不得把输入声明当授权。
- ControlFeedback.expected_sequence现String?，显式CAS保旧语义；nil需cap支持，仍记录事件/占号。宿主如另行validateSequence请改为有值才比较，始终走session验证身份/时钟/到期。输入/reset保持必带CAS。ControlEventPage.holds直接来自session.events读取时刻，不由历史事件拼装。
- mapping_revision含accepts_input新字段；profile.mappingRevision自动计算。两语言旧无字段示例99b95ecb012073e4、新字段按钮示例d7291a4e96e8aba4已钉死。
- 新fixture runner：feedback.omit_sequence=true；step.expected_sequence显式旧CAS；operation refresh_sequence只读一次snapshot更新runner CAS；expect.hold_deadlines_at_s完整role→相对deadline；blocked_input role选择accepts_input=false控件，minimum numeric为range.minimum/button为false。具体见docs/surface-control-scenarios.md。
- 打包SDK1.2.0 zip、docs/surface-control-tools.json、scenario schema和三个fixture（旧两份字节不变）；保留SDK来自受管依赖单一来源及禁止bytecode污染。manifest合同1.2/SDK1.2.0及新mapping_revision，仍根manifest.json公共字段。

规格问题：未发现需改D22的缺口。唯一偏离历史prompt是经监督明确纠正后省略虚假的Claude Co-Authored-By，未将工作归给未参与模型。后续实际身份模型仍open topic。每次提交前fetch均确认origin/main仍e527bd0；本地5提交未push。

## 2026-11-12 M-A1 / M-A3 / M-A2 第一阶段

- 开工 fetch 确认 `8a9f3b31f6fe2d5c3bde171da305dc7059060de0` 等于 origin/main，工作树干净。三个任务均在 main 独立提交，提交前再次 fetch 确认 origin 未变；未推送、未打标签。
- M-A1 `d6ecbb504ad68d13d227d4835955f4ddb38d02e9`：Package.swift 声明最低 macOS 14（与双宿主一致，Linux 无最低平台限制）；CI 拆 macos-15 自带 Swift 6 与官方 `swift:6.2-noble` 双 lane，去掉第三方 Swift 安装 action。两个 lane 均跑 build/test、SDK、Pipe 单测、生成器逐字比对和边界检查。边界检查只读源码及 SwiftPM 元数据，不调用 git，因此无需全局 safe.directory。外部 jsonschema 校验未入 CI，避免给 stdlib Python lane 增加 pip 依赖；生成器与发布工具描述逐字比对已入 CI。
- M-A3 `3ca457b`：新增集成式 SDK 单测，初始 cursor=0、其他写入者事件1/2、无CAS反馈3、本次输入CAS3得到4，确认 Client.latest_sequence=3/4，EventCursor仍为0，下一poll按0读全1/2/3/4；断言写入各一次，未自动重试。SDK行为已正确，无需修改实现。
- M-A2 `6071354e454bf1c5584e4608aa4ecf022c58238a`：文档明确input/feedback/renew/reset共享默认60/s写预算，建议变化时2–5Hz反馈、约租约1/3续期；解释无CAS反馈影响输入CAS、stale确定未执行及显式refresh、CAS highwater不跳事件cursor；hold只给可输入且rest恢复静止的效果。
- macOS本地真实验证（Swift6.4.2，声明target macOS14）：`swift build --build-path build/swiftpm`、完整Swift133项、SDK35项（A1）/36项（A3）、Pipe10项、schema生成逐字diff、check_boundaries、git diff --check全过。Swift日志 `SurfacePlugins/build/m-a1-swift-test.log`。既有断言未删除/放宽。
- `git diff 8a9f3b3 -- fixtures/ Sources/SurfaceControlContracts/ docs/surface-control-tools.json` 为空。合同1.2/schema/fixture及SDK实现不变；有意行为变化仅编译平台声明和CI覆盖，不改运行时合同。
- 官方镜像拉取/本地Linux验证还在进行，稍后追加真实结果。GitHub runner/远端CI必须等监督推送后查验；本节不声称远端已绿。宿主可以升锁6071354（后续A4仅提案文档，无编译输入变化）；建议最终按监督通知锁同最终SHA。

### M-A4 提案交付

- 提交 `03d3e8e66b872aee72dbb4a08789569782fbb124`，仅新增 `docs/proposals/surface-control-1.3.md`。推荐独立input_sequence CAS+统一连续journal；旧expected_sequence仍比较全局序号，恰选一字段显式opt-in；expiry与ignored计入input域、renew静默。比较last_input_event及双日志方案，列出Swift/parser/schema/SDK/fixture同步和迁移验收。
- 按用户身份裁定推荐host-owned credential-bound opaque principal，禁止raw token/SHA(token)公共指纹；可信host注入，request不增可伪造writer字段；同credential多个client诚实视同principal，系统expiry独立身份。分类额度建议显式独立模式，保留旧--write-limit聚合语义，具体预算/字段等监督Q裁定。
- 特别列出独立input CAS不自动改变BinaryRoleCursor.verify全局superseded语义，需单独安全裁定。租约owner/抢占、多反馈batch/联合身份留待真实需求。
- `git diff --check`通过，纯文档未重复Swift测试；此前133/SDK36/Pipe10及合同diff空结论仍适用。本提交不改Sources/SDK/fixtures/schema，未实现1.3。root已确认6071354推送成功；本提案仅本地提交，由监督独立审查后推送。

### M-A Linux本地补验（冻结源码，2026-11-12）

- 从已提交 `03d3e8e` 用git archive导出到 `SurfacePlugins/build/m-a-linux-source`，以新专属 `astrocontroller-m-a-linux-603` 容器运行并--rm清理；只挂载本次冻结源码，不动任何Pipe容器或卷。使用既有官方Swift6.0.3衍生、预装Python镜像 `astrocontroller-swift-review:6.0.3-python`（image ID `sha256:9dfb290c55042fccf2b836f51a608d731e212a16ba0e25125fdd8a450922609b`）。
- Linux arm64 Swift6.0.3：build、Swift133项、SDK36项、Pipe10项、schema生成逐字diff、check_boundaries全过，日志 `SurfacePlugins/build/m-a-linux-603.log`。这证明最低工具链/Linux未受macOS14声明影响，不等同于工作流Swift6.2容器验证。
- 工作流同款 `swift:6.2-noble` 镜像仍在下载；是否能本地完整复现及GitHub CI结果由后续记录补充。

## 2026-11-12 Q-A 合同1.3 / SDK1.3.0（D24）

- 已完整阅读根 `SURFACE_Q_TASKS.md`，监督正式裁定后才开工。M交付锁6071354/合同1.2不改历史，Q为独立后继；不改两host/Pipe源码。提交前fetch确认已推A4 `03d3e8e` 为origin/main；工作树清理后main ahead2，未push/tag。
- Q-A1 `6644f5e645ad28b864e6715a0bb6b26832fd37aa`：global journal+连续input计数；能力input.independent_sequence，input恰一CAS、旧global义不变，新失败stale_input_sequence。accepted/ignored/expiry加input、feedback不加、renew静默、reset双清零。新全局/输入增长检查不依赖可选time；internal counters仅供@testable耗尽边界，不加public状态注入API。
- trusted writerID在validate/record input/feedback及expiry API中注入，cap events.writer_id必填合法ID，无请求身份字段、无凭据/哈希/签发逻辑。ControlWriteLimits值类型及discovery可选字段和cap保持一致；host计时/额度/凭据文件管理不进共享core。
- 新schema/typed examples逐字输出已提交；通用RemoteToolDescriptor仅增加custom inputSchema初始化，旧descriptor行为不变。场景schema可选扩展；新v1.3 fixture完整重复旧83步+14步新场景（10/97），v1/v1.1/v1.2旧文件diff空。
- Q-A2 `face82c381aa7776d2f9c4d41b7870d2755284e6`：SDK1.3.0接受1.0–1.3，input(cas=auto/global/input)按能力选择，refresh_input_sequence新增，global refresh原义保留。两highwater与EventCursor独立，分页历史值不回退CAS；kind一致输入序号和writer/cap/额度字段严格验证，未知传输结果不重试，BinaryRoleCursor旧global superseded语义不变。loader加1.3版本允许及回归；CI双lane新增typed examples逐字比对；合同/交付/场景/README文档同步。
- macOS真实验收：Swift140（旧133+新7）、SDK44（旧36+新8）、Pipe10全过；schema definitions15、typed examples13，fixture4/40、6/65、9/83、10/97通过既有隔离venv的jsonschema校验；两个生成器逐字diff、boundaries、git diff --check通过。Swift日志 `SurfacePlugins/build/q-final-swift.log`。
- 失败记录：开发中首次Swift仅发布schema未生成导致testPublishedSchemasMatchDescriptors失败，重新生成后完整140过；Pipe新增1.3用例首次因SUPPORTED_CONTRACTS漏更新失败，已修且完整10过。原断言仅必需版本更新：Swift contractVersion1.2→1.3一条，SDK __version__1.2.0→1.3.0一条；原“未知1.3”两条改“未知1.4”，未放宽旧协议/安全断言。
- 有意行为：只在新能力下接受input CAS/要求writer/描述分类额度；旧global CAS仍会被feedback使stale。SDK auto在新host默认新input CAS，旧真实并发证据必须显式cas=global，新case另验无反馈冲突，已通知监督。公共writer ID仅principal，不声称同凭据逐客户端区分。
- 两提交各自冻结Linux6.0.3全验进行中，后补结果；远端CI需监督推送核实。M607/A4远端双lane绿由监督直接确认。官方6.2本地拉取长时间未完成，已终止自有docker pull进程，不声称本地同镜像跑过。全部本地容器为astrocontroller专属、--rm，无既有Pipe容器/卷操作。

### Q-A 两个提交独立冻结Linux验证补充

- 通过git archive分别冻结 `6644f5e`、`face82c` 到build/q1-linux-source、build/q2-linux-source；各自独立的新--rm容器完整执行CI命令。arm64 Swift6.0.3（官方镜像衍生+Python）两者build/Swift140、生成器schema+examples逐字比对、boundaries全过。Q-A1原SDK1.2.0的36项及Pipe10项通过；Q-A2 SDK1.3.0的44项及Pipe10项通过。证明各提交独立检出可编译、可测试。
- 日志 `SurfacePlugins/build/q1-linux-603.log` / `build/q2-linux-603.log`。无失败/跳过，--rm容器已退出清理；镜像与M补验相同。远端Swift6.2/macOS最终CI仍由监督推送后核验。

## 2026-11-12 R-3 真实设备插件Surface场景

- 监督审查Q通过并授权后实施，独立提交 `cc37282cba55444849627aaa2e890d45b83635d4`。提交前fetch核对origin/main为已推 `face82c`；未amend/rebase已推提交，未push/tag。只改Package.swift测试target、私有测试资源/测试consumer、独立说明文档、CI测试报告env；`git diff face82c -- Sources/ clients/ fixtures/`为空，Q生产runtime不改。
- 新test target `SurfaceDeviceScenarioTests`，资源位于其Fixtures而不是公共协议fixtures。真实链路为parse→session.validateInput→复制session+consumer→recordInput→仅消费新accepted input→真实Agent/Robot/Chassis/Output核心→原子提交；每操作前统一注入时钟advance、在hold边界恢复rest并消费系统expiry，然后继续模型制动；显示反馈单独parse/recordFeedback，不进入设备输入。业务映射、设备grant/proof只在test消费者，核心无消费者业务依赖。
- 四场景共51步：Agent8（primary排队/运行/interrupt、重复/旧epoch）；Robot10（目标≠actual、真实advance、snapshot反馈不改raw input、撤使能与制动停稳）；Chassis17（surface hold比设备grant/command TTL先到期、系统writer/撤使能/制动、非归中重武装拒绝、rest+归中再使能、断流锁存与重复不复活）；Output16（缺actual拒绝enabled frame、伪display不制造actual、可信actual仍需off/on及归中、首帧actual、限幅、心跳过期/断流关闭）。
- 计数如实：新增1个XCTest case，执行4个资源场景51步，不把51步称51项Swift测试。完整macOS Swift141、SDK44、Pipe10；schema15/typed13与四公共fixtures校验、boundary、生成器逐字检查、diff check全过。macOS日志 `SurfacePlugins/build/r-final-swift.log`，机器报告 `build/r-device-report.json`。
- 冻结本提交git archive到build/r-linux-source，新专属--rm Linux arm64 Swift6.0.3+Python容器执行全部CI命令：build、Swift141、SDK44、Pipe10、schema/examples逐字diff、boundaries全过，日志 `SurfacePlugins/build/r-linux-603.log`，报告 `build/r-linux-source/build/device-scenarios.json`。两平台完整JSON报告解析后精确相等（包括每步target/actual/clock/序号/状态/命令计数），四场景pass=true。容器已退出清理，未碰Pipe容器或卷。
- 开发失败记录：首轮test consumer用Agent slot0，实际合同1起，定向测试据此失败，已修1；Output再使能时轴仍非零，consumer正确拒绝，fixture补显式轴归中后通过。未放宽生产或既有断言；资源场景的明确准备条件补齐。
- 机器报告只含脱敏状态与pass，未知actual为null，不含设备grant/token、凭据或principal私有记录。CI macOS/Linux跑完整Swift测试并输出build/device-scenarios.json；本最终提交远端CI由监督审查推送后核验。文档 `docs/surface-device-scenarios.md`明确范围：本测试消费者+真实模型确定性验证，不替代host HTTP/Pipe Worker/实体硬件证据。R-1按用户跳过；R-4没有新增外部遥测/batch需求，不扩生产合同。

## 2026-11-13 T-A：live checker、SDK版本矩阵与交付/发布文档

任务：按 T-A5 → T-A1 → T-A2 → T-A3 → T-A4 完成。开工与每次提交前均 fetch，远端一直是 `cc37282cba55444849627aaa2e890d45b83635d4`，本地只用 main，未 push/tag/Release。提交：

- T-A5 `6b1feac`：统一交付目录与索引约定、checker打包文件与CLI/角色映射初稿。
- T-A1 `0962691`：标准库live checker、逐步报告/schema、假宿主单测、边界检查、Mac/Linux CI显式checker/schema验证。
- T-A2 `69b6f7c`：SDK 1.3.0分别对1.0/1.1/1.2/1.3行为的16例矩阵；不改SDK生产源码，不删改旧断言。
- T-A3 `e137dfd`：`docs/versioning.md` 与 `CHANGELOG.md`，从既有合同整理版本/映射规则及1.0–1.3历史。
- T-A4 `7905ff5`：`docs/release-checklist.md`，仅写可执行清单与当次授权边界，没有执行发布。
- T-A1自审补充 `2754e70`：正向mutation返回须匹配请求及实际journal事件；reset返回须匹配新发现且保持profile/instance；增加故意错误control_id返回的拒绝测试。角色schema_version拒boolean。

检查及结果：

- `swift build --build-path build/swiftpm`、`swift test --build-path build/swiftpm`：141 XCTest通过，0失败；完整输出 `SurfacePlugins/build/t-a-swift-test.log`。Swift Sources未变。
- `python3 configs/check_boundaries.py`：通过；checker仅stdlib + 同目录SDK，不含host/消费方名，不进Swift target。
- `swift run --build-path build/swiftpm surface-control-schema > build/t-a-tools.json` 后与 `docs/surface-control-tools.json` 逐字diff空。
- `swift run --build-path build/swiftpm surface-control-schema --examples > build/t-a-examples.json` 后与 `docs/surface-control-examples.json` 逐字diff空。
- 隔离venv安装开发用jsonschema后 `scripts/validate_surface_control_schemas.py --examples build/t-a-examples.json`：15 schema definitions、13 typed examples，四fixture40/65/83/97步均通过schema验证。
- `python3 -B -m unittest discover -s clients/python/tests`：最终71通过，0失败/跳过（原44 + checker11 + version matrix16）。`test_sdk_version_matrix.py`中ContractV10/V11/V12/V13各4例，覆盖发现/快照/输入/反馈/事件/reset，1.1起hold+renew、1.2起不带CAS反馈、1.3独立输入CAS/writer；旧host不存在的功能在SDK本地拒绝且证明未发请求。
- `python3 -B -m unittest discover -s integrations/pipe/tests`：10通过，0失败/跳过。
- `build/schema-validation/bin/python -B scripts/validate_surface_conformance_reports.py`：正向完整假宿主报告35pass/0fail/62skip（总97），另有transport_unknown负向报告0pass/1fail/1skip，两份均过报告schema；schema拒skip但executed:true的伪证。
- checker11例涵盖实际pass/fail/skip、descriptor mismatch、unknown expectation、响应偏离请求、transport unknown仅发一次写入、缺role/精确时钟传播、reset拒绝、atomic不执行且不taint已知不变poststate、reset恢复taint；可达期望逐项故意改坏会失败。
- `git diff cc37282 -- fixtures/ Sources/ docs/surface-control-tools.json`：空。`git diff --check`通过。无合同/SDK生产行为变化、四fixtures原字节不变。

有意行为与监督裁定：

- live checker全部pass步骤逐项验证自己的expect；未知expect失败，不忽略。`atomic`包含不可公开读的private engine state，按监督裁定整步skip且不提交该写入，不能把公开snapshot/journal的部分比较冒充完整atomic pass。
- 本应error+atomic的skip探针不执行，也不改变其期望poststate，后继独立公开步骤仍可跑；缺失成功mutation/advance/restart的前置则显式taint后继，成功reset可恢复。真正fail/transport_unknown停止本场景且不重试。下一场景独立reset，reset无权限整场skip。每个skip有executed:false和原因，无伪造actual。
- scope inprocess、非默认event容量、精确注入时钟deadline/advance/restart/nonfinite等均skip；不是网络通过，不靠sleep凑时间。fixture可旧于host同major，报告分别记录fixture_contract_version与host contract_version，不篡改host版本。
- 冻结SDK1.1/1.2的版本allowlist拒绝1.3是真实门禁；versioning与release-checklist已明确不把它叫成功往返，不改旧SDK/host版本。原T-B3/C3“成功往返”若按字面无法实现，需要监督裁定，供应方不伪造通过。

给B/C的接入约定：

- 运行：`PYTHONPATH=<extracted-sdk> python3 -B -m surface_conformance --url http://127.0.0.1:<port>/mcp --token-file <private-token-file> --instance-id <instance> --fixture <fixture.json> --roles <roles.json> --report <outside-delivery-report.json>`；可选 `--protocol 2025-11-25|2026-07-28`；需要时成对`--provider-id`/`--provider-header`。失败报告退出1，纯pass/skip退出0，配置/发现失败退出2。纯skip的0不表示完整符合。
- `conformance-roles.json`格式：`{"schema_version":1,"roles":{"input_a":"control.id","blocked_input":null},"writer_ids":{"remote":"public-host-issued-writer-id"}}`。role可省略/null，必须如实匹配descriptor，不能虚构accepts_input:false。writer_ids可省略；不从origin猜writer身份；角色文件只能带公共opaque IDs，不能复制private principal registry。
- SDK zip并排增加完整`surface_conformance/__init__.py`和`__main__.py`，保留`surface_control/__init__.py`原字节；交付另带host角色文件、`docs/surface-control-conformance.md`与`docs/surface-control-conformance-report.schema.json`；fixture保持原字节。shared复制文件记入shared-source哈希，host角色文件只记delivery哈希。报告放交付件外。
- root目录`deliveries/`；子目录`<host>-surface-<contract>-<host commit前7位>`，短SHA相撞而full SHA不同拒覆盖。INDEX为schema_version1/deliveries[]，entry字段host/path/manifest_sha256/contract_version/sdk_version/source_commit/surface_plugins_revision/profile_id/profile_version/generated_at（UTC Z）。唯一key(host,full source_commit,contract_version)，重复替换、排序、保无关项；坏索引/重复key报错。
- 两host共用root/.index.lock的原子mkdir独占锁，覆盖读INDEX→校验目录归属→发布完整目录→INDEX原子RMW全流程；bounded等待、不因年龄自动删他人锁，finally释放自己的锁。单独atomic replace不能防lost update。本任务依约仅写共享文档，不生成/验证INDEX，host自行实现。

未验证：真实两host网络报告由B/C生成；本窗口没有连接实体硬件、没有执行Pipe整链；未跑Linux容器/真实GitHub runner。工作流双lane已加checker、版本矩阵由SDK discover覆盖，以及开发venv里的协议/报告schema验证；远端CI要由监督推送后核验，不以本地成功声称远端green。没有操作其他repo/服务/卷或旧build目录。

### T-A 审查整改补充（2026-11-13，HEAD `7918923`）

监督审查要求补正两项，已按裁定完成独立提交 `7918923 fix(conformance): validate full wire journal and select fixture role maps`；此段覆盖上一段关于“最终71例”和单文件角色格式的旧阶段描述，不改写历史。

- **一份角色文件跑四fixture**：新版本1格式为 `{"schema_version":1,"fixtures":{"surface-control-software-v1":{"roles":{...}},"surface-control-software-v1.1":{"roles":{...}},"surface-control-software-v1.2":{"roles":{...}},"surface-control-software-v1.3":{"roles":{...}}},"writer_ids":{"remote":"public-opaque-id"}}`。top writer_ids可省略/共用；每个entry只可有roles，选中fixture按自己的roles严格校验extra key。旧top roles单fixture模式仍支持，两模式互斥。没有硬编码九个角色的词表；新/私有fixture照常可用。缺entry配置错误，不跨entry fallback。缺role省略/null；XTouch默认没有blocked_input时如实省略，不造false descriptor。
- **统一wire/journal不变量**：对每次完整epoch journal使用浅拷贝SDK client + SDK EventCursor从零校验，全局/input序号canonical/连续/增量、simulation source、expected、kind/origin、ignored reason、单调event/server time、capability一致的writer与holds；拷贝隔离CAS，未偷推进fixture expected override。补snapshot profile/highwater/已知input/feedback/hold校验，event和feedback值按descriptor验证；显式events结果必须等于完整journal对应slice。正向mutation响应匹配请求control/value/encoding/source/origin/kind、必须是新事件且与journal一致；reset使用SDK.reset强校验，不再raw bypass。
- **凭据反射**：所有host错误码先做类型/固定ASCII码格式校验，并拒与真实token相同/包含token的反射，输出固定credential_reflection或untrusted_error，不回显host原串。CLI发现失败、场景失败报告/stdout/stderr均有secret-echo单测。
- checker单测增至14例：一份per-fixture角色文件运行四fixture，typo/双模式拒绝；无fixture expect时11种损坏source/kind/sequence/input sequence/writer/control/encoding/origin/time journal仍失败；CLI真实主入口凭据反射无泄漏。**最终Python SDK+checker总74通过（旧44 + checker14 + matrix16），Pipe10通过**；报告schema正负2份通过（35pass/0fail/62skip与0pass/1fail/1skip），边界/diff-check通过。`Sources/`、四fixture和tool schema相对cc37282仍diff空。Swift未受Python整改影响，前述141全测仍有效；GitHub runner/真实两host留监督/B/C核验。
- 修改前fetch，origin仍cc37282；不push/tag。新版准确格式与CLI已发监督及B/C。`docs/surface-control-conformance.md`已同步，不再用一个latest top roles文件直接跑四fixture。

T-A最后自审：`c6b3083 fix(conformance): check event lease capability and deadlines` 补event级hold_deadline必须是input、存在input.hold能力及该control.hold、deadline晚于event time；12种非法wire/journal突变均被拒（原11种加不支持控件伪造lease）。测试数量仍74/14/16，报告schema/边界全部通过；fetch后origin仍cc37282，最终clean HEAD `c6b3083`，未push/tag。此前全Swift141和schema生成逐字检查适用于同一未变Swift/fixture输入。

## E-A（2026-11-14）：合同 1.4 / SDK 1.4.0 本地开发交接

### 状态与提交

- 开工 fetch 后：HEAD = origin/main = `236705c4805505aa8a42bfc880bca0e926d7a675`，main 干净。
- 结束 fetch 后：origin/main = `236705c4805505aa8a42bfc880bca0e926d7a675`；最终 HEAD = `fddc05396710fa2fba9ad766b4083fb5f0c1191b`。
- 结束工作树干净，领先 origin/main 6 个提交，落后 0。未 push、未 tag、未 Release；根文档仓库未提交。

| 任务 | 状态 | 结果 |
| --- | --- | --- |
| E-A1 | 完成 | hardware 会话宣告 1.4；可信输入两段 API、未知状态、link 与换代、远程写拒绝均已实现和验证。 |
| E-A2 | 完成 | hardware 专用 schema/示例及合同、版本文档；默认生成的 1.3 文件逐字节不变。 |
| E-A3 | 完成 | SDK 1.4.0 显式来源 opt-in，hardware 事件/显示与本地输入、renew、reset 拒绝；旧版本行为矩阵通过。 |
| E-A4 | 完成 | 独立测试替身包、脚本 CLI、带 token 回环 HTTP、断开/恢复/换端点/缺口与 E2E 测试。 |
| E-A5 | 完成 | hardware fixture 4 场景 32 步；Swift 进程内完整执行；只读符合性检查器及显式显示开关。 |

提交列表（全部本地，顺序从旧到新）：

- `baa0d8f9ad86c27c6e1e8650dbeafb8812117619` feat: add hardware source control contract sessions
- `7056f26b3b4116d5b859f54cb9fa8204409c698e` feat: document and generate hardware contract 1.4 schemas
- `a74bda8ff0fe088df53cf36d5609c5b54811ce72` feat: require explicit hardware opt-in in SDK 1.4.0
- `06fde5598d3532e262c474209d6d421829ef61ed` feat: provide isolated test-only hardware host double
- `d175a88c41e237c51b33879cc2a060ed64d28e7f` feat: add hardware fixture and passive conformance checks
- `fddc05396710fa2fba9ad766b4083fb5f0c1191b` test: add common hardware lifecycle fixture coverage

### 给宿主开发者的接入说明

锁定完整 SHA：`fddc05396710fa2fba9ad766b4083fb5f0c1191b`，以本地 `../SurfacePlugins` 为获取源，仍通过各自受管物化脚本获取，不能直接以开发克隆作为编译依赖。

1. 档案 capabilities 使用 `hardware`，不得同时包含 `simulation`；必须有 `controls.input_declared`、全部控件 `acceptsInput: false`，不得有 hold 或 `input.hold`。按实际种类登记 `input.absolute` / `input.relative` / `input.button` 和反馈能力。触摸是单独 button/boolean 控件。运动端点不要声明任何反馈。
2. 使用现有 `SurfaceControlSession(instanceID:epoch:profile:eventCapacity:writeLimits:)` 构造；来源由档案决定，hardware discovery 自动宣告 1.4，simulation 仍为 1.3。hardware 初始 link 为 disconnected、inputs 空；不能 `seedInputs`。
3. 可信宿主在端点连接、断开、恢复、替换、映射或模式变化时，调用 `transitionHardware(epoch:linkState:profile:at:)`，每次给新 epoch，linkState 是 `.connected` / `.disconnected`。启动已经连接也先做此调用。它清空输入、反馈、日志和序号，保留单调时间约束。旧 epoch events 返回 `stale_epoch`；映射确实变化的写请求仍按既有顺序可能先得到 `stale_mapping`。
4. 解码设备报文后构造 `ControlHardwareInput(expected:controlID:encoding:value:)`。调用 `validateHardwareInput(_:at:writerID:)`，在复制的本机引擎中处理，再对复制的会话调用 `recordHardwareInput(_:disposition:mappedValue:reason:at:writerID:)`，两份只在全部成功后共同提交。ignored 必须有 reason；accepted 更新已知输入，ignored 不更新输入值但照常消耗日志/输入序号。不能把这两个 API 绑定为远程工具。
5. 设备输入 source 和 origin 自动均为 hardware。若档案声明 `events.writer_id`，为设备输入传宿主可信 public opaque writer ID；不声明时不要传。四类额度、写入者归属继续由宿主维护，合同不会推断身份或凭据。
6. 显示反馈沿用 `validateFeedback(_:at:writerID:)` → 宿主权限/类型化传输 → `recordFeedback` 的复制与提交顺序。必须由宿主确认显示许可；BCR 还须 write 策略。传输失败时不得记录 accepted。没有声明反馈的控件返回 `unsupported_feedback`；传输接受不是物理显示或位置证据。
7. 远程工具继续用严格 `SurfaceControlTools.parse`。实体会话 `validateInput`/`recordInput` 为 `permission_denied`，`validateRenew`/`renew` 为 `unsupported_hold`，`reset` 为 `unsupported_tool`；这些拒绝不占序号、不改状态。先查 expected 身份，所以旧身份优先得到身份错误。不存在任何远程声明 source/origin 或注入实体观察的参数。
8. 工具目录使用 `SurfaceControlTools.descriptors(source: .hardware)`，模拟仍使用旧 `descriptors`（或 source simulation）。hardware 输出描述为 snapshot/events 必带 link；三个拒绝工具结果为 code。`swift run --build-path build/swiftpm surface-control-schema --hardware` 和加 `--examples` 分别生成对应文件。共享已入库 `docs/surface-control-hardware-tools.json`、`docs/surface-control-hardware-examples.json`；原 1.3 两文件不变。
9. 新 fixture 是 `fixtures/surface-control-hardware-v1.4.json`。角色映射仍为 `{"schema_version":1,"fixtures":{"surface-control-hardware-v1.4":{"roles":{...}}}}`，角色：`input_a`、`relative_input`、`button_input`、`touch_input`、`feedback_state`、`feedback_progress`，各映射不同实际控件 ID。没有相对/触摸时映射 null 或省略并明示 skip，不能伪造该种控件。`common_absolute_lifecycle` 只依赖 `input_a` 与 `feedback_state`，两宿主仍可完整执行它。较丰富场景保留精确序号断言，缺失角色影响的后续依赖断言也要明示 skip。
10. 进程内 runner 规范在 `docs/surface-control-scenarios.md`，参考本库 `Tests/SurfaceControlContractsTests/HardwareFixtureTests.swift`。`hardware_input` 为可信 API，`hardware_link` 为可信换代；布尔 minimum/maximum 为 false/true；`expected_scope: initial` 对 events 使用场景初始 epoch。每场景从新 connected 会话与指定容量开始。没有远程执行这些操作的工具。
11. 新错误路径：混合来源、hardware 缺输入声明/有 hold/可远程输入 → `invalid_profile`；实体播种/远程输入 → `permission_denied`；远程 renew → `unsupported_hold`；远程 reset → `unsupported_tool`；未连接的可信输入/非硬件 transition → `invalid_transition`；旧身份、非法编码/值/时间与日志缺口继续保留既有码。
12. 交付约定已扩展：SDK zip 在 `surface_control/`、`surface_conformance/` 旁加独立 `surface_control_testing/`（包括 README）；测试替身不嵌套进运行时主包。manifest 加 `test_artifacts: [{"artifact":"surface-control-test-only-hardware-double","qualification":"test-only"}]`。hardware 交付 common 字段使用 artifact `surface-control-hardware` / contract `1.4` / SDK `1.4.0` / source `hardware`；BCR 双档案可用 `surface_control_profiles` 数组，每项 contract_version/source/profile_id/profile_version/mapping_revision，主字段仍说明默认档案。所有复制的共享文件按既有规则哈希，索引沿用共享独占锁约定。

### 给消费方的说明

SDK 版本为 1.4.0。实体来源必须显式构造：

```python
from surface_control import Client, EventCursor
client = Client(url, token, instance_id, accepted_sources=("hardware",))
client.discover(versions=("1.4",), profiles=(profile_id,), profile_versions=(profile_version,))
snapshot = client.snapshot()
# 未观察输入不在 snapshot["inputs"]；不要填默认值。
cursor = EventCursor(client)
cursor.bootstrap(snapshot)  # 要求 connected；不重放历史输入。
entries = cursor.poll()
# client.feedback(control_id, "indicator", "on") 只写声明过的显示，权限由宿主独立控制。
```

不提供 accepted_sources 的旧调用方式只接受 simulation，连 hardware 会以 `unsupported_contract` 明确失败；错误文本提示显式 hardware opt-in。hardware 的 `input`、`renew`、`reset` 方法分别在本地以 `permission_denied`、`unsupported_hold`、`unsupported_tool` 拒绝，零网络请求。不要用低层 call 绕过 SDK 门禁；宿主仍应独立拒绝。SDK 校验 hardware profile、内容 mapping_revision、link 与事件来源；输入事件必须 hardware origin。link 断开、旧 epoch、缺口、时间/序号异常会使事件游标失效，必须停止并重新明确准备。

测试替身仅用于测试，不是实体设备，不能作为任何验收证据。SDK zip 的独立 `surface_control_testing/` 目录包含它。启动：

```sh
PYTHONPATH=/path/to/extracted-sdk python3 -B -m surface_control_testing \
  --token-file /private/test-token --ready-file /tmp/test-double-ready.json \
  --script /tmp/test-script.json
```

脚本为 JSON 数组，每步有单调 `at_s` 和 `operation`。输入例子 `{"at_s":1,"operation":"input","control_id":"axis","value":64}`；示例控件 axis 是绝对值、delta 是相对增量、button 是按键、touch 是独立触摸。按键/触摸 value 用 true/false。ignored 输入额外带 `disposition:"ignored"` 与非空 reason。生命周期步骤 operation 是 disconnect、reconnect、endpoint（替换并换代）、gap（制造日志缺口）；它们不需要 control_id/value。启动警示、模块/类名和 ready 文档 artifact 均明确 test-only。进程内也可用 `TestOnlyHardwareHost` context manager 与可信 `apply_step` 做确定性测试，详见其 README。脚本不能通过公共 HTTP 工具提交。该替身不模拟并发额度执行或完整生产解析器加固，不能据它签收宿主传输层。

1.4 与 1.3 的差异：仅 hardware 会话宣告 1.4；simulation 仍 1.3 且字节不变。实体输入只能来自可信设备记录；新代次所有输入未知；snapshot/events 带 link；断开、恢复、端点/映射/模式变化须换代；远程没有输入/租约/重置能力；显示仅允许声明过的非运动反馈。触摸与位置分控件；按住使能必须同时有按下未见松开、同代次、connected，而非模拟租约。写入者与分类额度沿用 1.3。SDK 显式接受 hardware 不授予实体资格；每台设备与交付件仍要独立现场验收。旧 SDK 拒绝 hardware/1.4 是预期失效关闭。

只读检查器用 `--accept-hardware` 显式接受来源。缺省零显示写入，始终不发 surface_control_input/renew/reset。三个拒绝探针仅验证 SDK 本地门禁并在报告中标明 `executed:false` 及 scope，不虚称宿主远程拒绝已由该只读报告证明；远程拒绝另由宿主的进程内/HTTP 测试验证。只有另加 `--allow-hardware-feedback` 才写一项声明过的显示。需要可信注入/换代/时钟的 fixture 步骤明确 skip，报告带 source hardware。只读带 skip 的通过不是完整符合性或实体资格。

本库历史 `integrations/pipe/pipe_surface_trial.py` 仍是 simulation-only 的旧试验入口，SDK 白名单截止 1.3.0，未擅自扩展其既有白名单或当作硬件消费者；使用新交付件的 Pipe 1.4 接入应直接使用上面的显式 SDK 接口，并按 Pipe 自己的授权更新消费侧入口。

### 模拟逐字节不变证据

- `ControlV14Tests.testSimulationDiscoveryBytesMatchFrozen13Example`：以未改动的 `docs/surface-control-examples.json` 第一条 discovery 为黄金，构造同档案会话，再用 sorted-key JSONEncoder 对 JSONValue 编码的数据逐字节比较。没有对带缩进的跨平台 JSONSerialization 文本做字节比较。
- `surface-control-schema` 默认生成 tools 与 `--examples` 两份输出，各与原 `docs/surface-control-tools.json`、`docs/surface-control-examples.json` diff 为 0。
- `git diff --exit-code 236705c4805505aa8a42bfc880bca0e926d7a675 --` 四个 `fixtures/surface-control-software-v1*.json` 及上述两个 docs JSON，退出 0，六文件没有字节变化。
- 四冻结 fixture 场景数/步数保持：v1 = 4/40；v1.1 = 6/65；v1.2 = 9/83；v1.3 = 10/97。schema 校验仍全通过。

### 最后全量检查（macOS；证据目录 SurfacePlugins/build/e-a）

起点：Swift 141 通过 / 0 失败 / 0 跳过；Python SDK/符合性总组 74/0/0；Pipe 10/0/0。

| 检查 | 最后结果 | 证据 |
| --- | --- | --- |
| swift build --build-path build/swiftpm | 通过 | e-a-final-build.log |
| swift test --build-path build/swiftpm | 145 通过 / 0 失败 / 0 跳过 | e-a-final-swift.log；按 Test Case passed/failed/skipped 行计数，Swift Testing 额外 0 tests 不计作实际用例。 |
| python3 -B -m unittest discover -s clients/python/tests | 81 通过 / 0 失败 / 0 跳过 | e-a-final-python.log |
| 独立 test_surface_conformance.py 组 | 14 通过 / 0 失败 / 0 跳过 | e-a-final-conformance.log；这 14 已包含在总组，不相加。 |
| integrations/pipe/tests | 10 通过 / 0 失败 / 0 跳过 | e-a-final-pipe.log |
| schema 工具与示例黄金比对 | 两份 diff = 0 | build/surface-control-tools.json、build/surface-control-examples.json |
| validate_surface_control_schemas.py | pass；旧 schema 定义 15、旧示例 13；额外 hardware tools/examples 校验通过；hardware fixture 4 场景 32 步 | e-a-final-schema.log |
| validate_surface_conformance_reports.py | pass；旧正/负报告 2；hardware 只读报告 1（6 pass / 0 fail / 33 skip） | e-a-final-reports.log |
| configs/check_boundaries.py | Boundary checks passed | e-a-final-boundary.log；新增对独立测试包的标准库检查和运行时主包不得引用替身检查。 |
| 格式 | git diff --check 通过 | 无额外 formatter 工作流；沿用仓库格式。 |
| Linux | 未在 Linux 运行 | docker 命令存在，但 Docker socket 不存在、daemon 不可用。没有宣称 Linux CI 已运行。 |

受新增 fixture 共同场景影响，最终重新运行 Swift 全量、Python 总组、schema、报告 schema 与边界检查，全部通过。独立符合性 14、Pipe 10、build 和默认生成字节比对在此前最后一次全量执行后，其相关实现未再改动。

`HardwareFixtureTests.testSharedHardwareFixtureWithTrustedObservations` 执行全部 4 场景 / 32 步，完整角色与测试档案不依赖任何设备。新增的 common_absolute_lifecycle 是为了让无相对输入/触摸的宿主也有独立完整场景；前三场景的精确序号/计数断言保留。HTTP E2E 包含原始工具的三拒绝、未知、各输入种类、按下/松开、触摸、断开 stale_epoch、恢复未知、缺口、显示和 token 拒绝。测试替身演练不作为实机证据。

### 出入、限制与未验证

- 兼容出入：旧 1.0–1.3 合法测试档案有未声明 simulation 能力的形状，不能为“hardware 与 simulation 恰有一个”而破坏它们。保留旧模拟档案；新增 hardware 档案严格要求 hardware 且禁止 simulation，所有输入声明与禁 hold 条件均强制执行。
- 只读检查器不向真实 endpoint 发输入，故三拒绝中的远程宿主拒绝不由该报告证明；本地拒绝探针和远程 E2E 分开陈述，未伪造覆盖。
- 无合同变更请求。E-A1 至 E-A5 无未完成项；没有连接真实设备，没有运行实机测试；未在 Linux 运行；未做实体资格或发布资格判定。
- 未修改四冻结 fixture、1.3 生成文件、已发布附件、标签、两宿主、Pipe 或根仓库既有报告内容。

## E 后续推进（2026-11-15）

### 状态、范围与提交

- 开工 status/fetch：main 干净；HEAD=`fddc05396710fa2fba9ad766b4083fb5f0c1191b`，origin/main=`236705c4805505aa8a42bfc880bca0e926d7a675`，ahead6/behind0。
- 提交前 fetch：origin/main 未变，无需 rebase，无冲突。
- 新提交：`3033ffb3b28931960c39913f0b16679f0f51323b` — `test: add independent hardware input and display scenarios`。
- 最终共享库完整 SHA：`3033ffb3b28931960c39913f0b16679f0f51323b`。main 工作树干净，origin/main 仍为上述 SHA，ahead7/behind0；全部仅本地，未 push/tag/Release，根文档仓库未提交。
- 本次没有修改 `Sources/`、运行时 Python `surface_control/`、公共工具、合同 1.0–1.4 生产行为、SDK 版本、四冻结 software fixture、原 hardware fixture 或原 `HardwareFixtureTests.swift` 的任何字节。SDK 仍1.4.0。无合同变更请求。

### 缺口与新增场景

已有 E-B/E-C 交接分别因无relative/touch、无relative而整场跳过17/13步；B 当前52个已学习按钮均 visualizationOnly/ignored，无indicator；C可记录accepted按键与独立touch。因此值得补的是不依赖relative的按键政策、位置/触摸隔离、value显示失败原子性。没有为数量重复原有可执行的绝对值gap/远程拒绝场景。

新增文件 `fixtures/surface-control-hardware-independent-v1.4.json`，scenario_id=`surface-control-hardware-independent-v1.4`，是独立交付文件，原有 `surface-control-hardware-v1.4.json` 的4场景32步原样保留。

| 新场景 | required_roles | 步数 | 独立覆盖 |
| --- | --- | --- | --- |
| accepted_button_edges_and_recovery | button_accepted | 12 | accepted按下/松开分别已知；断开清空；断开期间可信输入拒绝且原子；恢复重新未知；旧epoch与三个远程写拒绝；新代次不重放。 |
| ignored_button_edges_remain_unknown | button_ignored | 4 | ignored按下/松开都消耗序号、产生hardware事件，但输入始终未知，绝不把ignored转换成有效按住使能。 |
| position_touch_independent_edges | input_a、touch_input | 8 | 位置不播种触摸；触摸不改位置；位置变化保留触摸；松手保留位置；端点替换同时清除两者。 |
| value_feedback_failures_are_atomic | input_a、feedback_progress、input_only | 8 | value显示成功不改输入；传输拒绝、非有限数值、不支持的按键反馈均保持完整snapshot与journal不变，已有反馈值不会被失败请求替换。 |

参考运行器 `Tests/SurfaceControlContractsTests/IndependentHardwareFixtureTests.swift` 在不包含任何relative控件的档案上执行4场景32步，每个expect都检查；保留原参考运行器及32步断言不动。原有绝对值未知/link/gap/远程拒绝仍由旧场景执行；新增的生命周期断言专门覆盖按钮边沿与位置/触摸独立，不以重复绝对值用例凑数。

### 给宿主开发者的接入说明

1. 将锁升至 `3033ffb3b28931960c39913f0b16679f0f51323b`，仍仅以本地检出作为获取源、经受管物化目录编译。Sources和运行时SDK字节没变，但照旧核对模拟描述与四冻结fixture。
2. 打包保留原hardware fixture，额外复制 `surface-control-hardware-independent-v1.4.json`，按共享来源/交付文件哈希规则登记它。原schema_version/SDK版本不变。静态符合性可使用新fixture ID的独立角色表；公共只读检查器仍不运行可信注入或失败钩子。
3. 角色表以新fixture ID为独立键，例如 `{"schema_version":1,"fixtures":{"surface-control-hardware-independent-v1.4":{"roles":{...}}}}`。每场景有明确 `required_roles`，只由该集合决定是否能执行；缺少顶层其他角色不能阻断当前场景。每个已执行场景保留所有精确序号、值、事件数与原子性断言；缺失角色只让本场景明示skip。
4. 角色：`button_accepted`和`button_ignored`为button/boolean且分别有真实accepted/ignored路线；`input_a`为absolute/scalar；`touch_input`为独立button/boolean；`feedback_progress`为value显示；`input_only`为已有且无任何反馈的独立boolean控件。角色映射仍必须彼此不同。不能伪造relative、touch或accepted按钮，不能把ignored事件解释成accepted。`button_ignored`的非空实际忽略原因由宿主如实提供，fixture的reason只是参考运行器输入，不要求把实际原因改成另一字符串。
5. B 当前映射可将实际ignored按钮映射为 `button_ignored`，另一无反馈按钮映射 `input_only`，绝对值和灯环分别映射 `input_a`/`feedback_progress`；`button_accepted`、`touch_input`保持null并明确写政策/角色不存在。不要改既有学习映射来制造能力。C可映射 `button_accepted`、推子位置/触摸、灯环与无反馈encoder按压；若没有可用ignored路线，`button_ignored`保持null。最终执行/跳过数量由各宿主实际命令取得，A不预报宿主通过数量。
6. 新场景沿用 `known_inputs`：从输入descriptor解析minimum/maximum（布尔false/true），比较snapshot对应role的已接受值。显示值优先使用feedback_range，不能误用输入range。`atomic:true`比较拒绝前后同注入时刻的完整snapshot和整个当前代次journal，包括反馈、序号、身份与输入。
7. 新测试词表 `feedback_kind` 明确value/indicator，尤其用于向input_only声明不存在的indicator，要求unsupported_feedback而不是runner访问空feedback_kinds后崩溃。`invalid_value:"nan"`仅由可信运行器构造非有限值，要求invalid_value，不能发给显示出口。
8. 新操作 `feedback_failure` 与feedback字段相同：先正常权限与preflight，再在宿主自己的假显示传输适配器里注入拒绝，禁止record accepted，检查输入/反馈/完整日志原子不变。运行器只把该**测试注入**失败归一化为 `test_transport_rejected`；它不是生产错误码、远程工具、HTTP字段、启动选项或实机操作，不允许改变Provider1.0或合同公开错误语义。宿主还应核对自己的accepted-send记录没有错误更新。共享参考运行器演示validate与commit之间失败；真正宿主必须接到其假传输出口，不能仅伪造返回错误。
9. 独立Python测试替身提供可信进程内 `host.reject_next_feedback()`，只作用于下一次合法且获授权的显示请求，在append/状态写入前抛test_transport_rejected。HTTP上没有任何启用此钩子的入口。新增HTTP用例证明已有显示反馈后失败请求保持完整snapshot和journal不变，随后正常显示仍可提交。替身依旧仅测试、非实体证据。

### 最后全量检查与保持证据

完整命令、退出码、耗时：`SurfacePlugins/build/e-followup/results.json`；完整输出同目录各检查log。最后代码/fixture变更后运行一次全量，均没有通过重试、改旧断言或标预期失败刷绿。

| 检查 | 结果/数量 | 证据 |
| --- | --- | --- |
| swift build --build-path build/swiftpm | exit0 | build.log |
| Swift全量 | 146通过/0失败/0跳过 | swift.log；按实际Test Case结果行计数，未重复计suite或额外0 tests摘要。 |
| Python SDK/符合性/替身全量 | 82通过/0失败/0跳过 | python.log |
| 独立旧符合性测试组 | 14通过/0失败/0跳过，已包含在82中 | conformance.log |
| Pipe本库历史integration测试 | 10通过/0失败/0跳过 | pipe.log；没有读写Pipe目录。 |
| schema工具默认输出 | exit0；与原1.3 docs字节一致 | tools.log；results.json byte_identical:true |
| schema默认示例输出 | exit0；与原1.3 docs字节一致 | examples.log；results.json byte_identical:true |
| schema/fixture验证 | pass；四软件fixture仍4/40、6/65、9/83、10/97；原hardware4/32；新增independent4/32；required_roles恰好覆盖本场景实际使用角色 | schema.log |
| 正负符合性报告schema | pass；旧正负2份、原hardware只读1份 | reports.log；原6pass/0fail/33skip断言保持。 |
| 边界 | Boundary checks passed | boundaries.log |
| 格式 | git diff --check exit0 | format.log |
| Linux | 未运行 | linux-availability.log；docker info exit1，Docker daemon socket不存在，未启动或宣称运行Linux。 |

与开工 `fddc053` 的逐字节对照（Python读取Git对象与文件bytes相等），原hardware fixture SHA256=`aa1e48bb414cdb9a2043ec6198e1180490e3af47fa5e43231183557806798144`；原 `HardwareFixtureTests.swift` SHA256=`5f56193e371d8c7428944036d280b871bc01ee2b9a842aa569403781a30062c6`。四冻结software fixture的SHA256依次仍为：

- v1：`e7d1fe278026778fd1c148f8d1fcfa334cbac6a3202ec01bf52594c205d80f18`
- v1.1：`e94698d0ff44125648cf541498ee88219e590ff65a7829100a31fe6f31248aec`
- v1.2：`0109293e0aceff6c57d0dee271511ad2a2fc1f3f87e552b34466f93c1c0dcf34`
- v1.3：`fd153591d8f4815357068b36141e9dc418f2f67f787367e3f75e945283eabb85`

### 给消费方的说明

共享提交追加了独立测试fixture `surface-control-hardware-independent-v1.4.json`，原fixture与合同生产行为、SDK1.4.0接口及默认simulation白名单全部不变。消费方仍须显式 `accepted_sources=("hardware",)` 才能接受实体来源；未知、link、代次和事件缺口的失效关闭规则不变。

新fixture使没有relative的真实档案也能独立验证本来支持的按钮或触摸，而不会因同场景缺少其他种类而整场失去覆盖。B当前学习映射的按钮仍是ignored，不因新增测试变成正式使能/停止；C的触摸仍必须与位置分别解释。请按实际角色/政策记录skip，不伪造硬件能力。

测试替身增加的 `reject_next_feedback()` 是可信进程内、测试专用的显示拒绝钩子；公共网络接口与生产错误码没有变化。只读检查器不启用它；它不能证明物理设备传输或现场资格。新增fixture与替身文件应由宿主交付件按共享来源哈希携带，SDK版本仍1.4.0。

### 未验证与待宿主完成

- 本次A收尾已完成；未连接设备、未运行实机测试、未接触执行器、未做Pipe/人工GUI/现场验收，Linux未运行。
- 宿主升锁、独立fixture真实假传输接入、完整本地检查与重建交付由B/C各自执行；本段不声称它们已通过。
- 未修改宿主仓库、Pipe、根规则、既有报告内容或已发布资产；无需要扩大生产合同的请求。

## E 扩展推进（2026-11-15）

### 状态与提交

- 开工 status/fetch：HEAD=`3033ffb3b28931960c39913f0b16679f0f51323b`，origin/main=`236705c4805505aa8a42bfc880bca0e926d7a675`，main干净，ahead7/behind0。
- 提交前fetch origin/main未变，无需rebase、无冲突。
- 新本地提交：`a9558995012a0fff1111d3f1fd8a078c41858636` — `feat: add bounded read-only surface diagnostics`。
- 最终完整共享SHA：`a9558995012a0fff1111d3f1fd8a078c41858636`。结束main干净，origin/main仍为上述236705c完整SHA，ahead8/behind0。
- 未push/tag/Release，未提交根文档仓库；未修改宿主、Pipe、规则或历史报告内容。

### 已完成的诊断链与边界

独立包 `clients/python/surface_control_diagnostics/`，仅3个文件：`__init__.py`、`__main__.py`、自包含`README.md`。不嵌入运行时SDK主包；SDK仍1.4.0。只依赖标准库、既有`surface_control` SDK和`surface_conformance.safe_error`反反射策略；不会导入测试替身、设备驱动、业务映射或执行器。

- capture复用SDK Client的显式hardware接受、profile/版本/身份pin及严格hardware档案校验，复用EventCursor的连续序号、输入序号、来源/origin、link与时间检查，并用其fresh检查事件新鲜度。
- 工具客户端出口只允许discover/snapshot/events三项；反馈、输入、renew、reset连拒绝探针也不调用，所有失败路径同样不能发送写工具。SDK初始化握手不属于写工具。
- 一次采集固定在同一instance/profile/mapping/epoch，不重新发现、不自动接续新代次、不重放历史；初始snapshot高水位之前的事件不作为新输入。
- 默认10秒、100页轮询、1024事件、8MiB输出，interval0.1秒、max_age2秒；配置有实现硬上限，离线文件最多16MiB。时间预算在读之间检查，event请求timeout缩到剩余预算；初始化或进行中的SDK请求可能在名义时间预算之后结束，不声称硬实时deadline。
- 未知值保持缺失。只有accepted输入能令控件成为已知，ignored不能。默认要求profile所有控件已知才可能exit0；调用方可显式选择required_controls子集，报告明确该scope，不把未选控件补成已知或宣称已验证。
- 保留发现、初始快照、有界页、精确SDK单调轮询tick、终止原因与未完成项；最后一页若被SDK拒绝则标error，不能计为有效事件。无响应的错误只保留已验证前缀，结束原因本身标为没有响应证据，不能伪称已离线证明远端状态。
- 离线verify把保存数据喂给内存SDK Client/EventCursor，不打开网络；验证已记录的结构、身份、profile/mapping、来源、link、序号、时间/新鲜度、值、字节/数量上限、unknown及结束计数。完整性是已记录不变量的一致性，不是签名认证；不会将缺失的发现/快照/事件、未知或未观察的新输入当作测试通过。
- 捕获前对响应key/value递归拒绝已知凭据反射，拒绝未知响应字段，不保存URL/token-file路径/HTTP头；错误使用既有反反射规则再加固定错误码白名单，不输出原始异常文本。CLI参数错误也不回显参数。文件以0600临时文件+fsync+原子替换写出，token-file不能兼任输出/report。

### 给宿主开发者的接入说明

锁共享SHA至 `a9558995012a0fff1111d3f1fd8a078c41858636`，仍经受管物化脚本获取。共享Swift Sources、运行时Python SDK和所有fixture相对3033ffb逐字节未变；合同1.0–1.4生产行为、SDK1.4.0及四冻结fixture都没有变化。

SDK ZIP在既有独立包旁增加 `surface_control_diagnostics/` 的3个文件，全部字节与锁定共享源一致，并按既有source/delivery文件哈希约定登记。额外交付两份文档：

- `docs/surface-control-diagnostics.md`
- `docs/surface-control-diagnostic-capture.schema.json`

不要把运行捕获、token文件或HTTP头打入冻结交付；采集文件和报告应在交付目录以外生成。schema只定义结构，语义不变量须用离线verify；包README可在解压后独立使用。诊断依赖SDK和已有符合性包的safe_error，所以仍需保留这两个并列包。

标准CLI：

```sh
PYTHONPATH=/path/to/extracted-sdk python3 -B -m surface_control_diagnostics capture \
  --url http://127.0.0.1:8787/mcp --token-file /private/token \
  --instance-id explicit-instance --profile-id explicit.profile --profile-version 1.4 \
  --accept-hardware --max-polls 1 --output /tmp/capture.json --report /tmp/report.json

PYTHONPATH=/path/to/extracted-sdk python3 -B -m surface_control_diagnostics verify \
  --capture /tmp/capture.json --report /tmp/offline-report.json
```

capture必填url/token-file/instance-id/profile-id/profile-version/output，硬件来源必须`--accept-hardware`；省略仍只接受simulation。可重复`--require-control`限定明确范围。可设`--duration-s`、`--interval-s`、`--max-polls`、`--max-events`、`--max-bytes`、`--max-age-s`，以及SDK既有`--protocol`选择。没有发送、重置、设备控制、换代恢复或忽略校验选项。

### 退出码、artifact和报告（供源树外断言）

capture与verify使用相同退出码：

| code | 含义 |
| --- | --- |
| 0 | 已记录的有界窗口一致，至少一页成功校验，所选required_controls已知且无未消费backlog；仅软件数据一致，不代表设备、操作者动作或业务链被验证。 |
| 1 | capture结构/已记录不变量可验证，但诊断未完成或失败：unknown、disconnected、旧epoch、gap、stale、transport、byte bound或pending events等。 |
| 2 | 配置/文件I/O/损坏capture/离线不变量校验失败；`capture_integrity: not_verified`，不把失败标成有效。 |

capture顶层schema_version=1、artifact=`surface-control-diagnostic-capture`、qualification=`software-diagnostic-only`；含sdk_version/requested/limits/discovery/snapshot/pages/clock_origin_s/elapsed_s/end。page保存started_s、received_s（精确SDK本地单调域）、page原数据、result和固定error_code；end保存trigger/reason/exit_code/event_count/poll_count/unknown_controls/pending_events。poll_count是保留页数，失败而无响应不伪造一页数据。

**初始disconnected的具体预期：** capture和verify均exit1；capture中`discovery.source=hardware`、`snapshot.link.state=disconnected`、`pages=[]`、`end.reason=link_disconnected`、`end.exit_code=1`。verify输出/report中：

```json
{
  "capture_integrity": "verified_recorded_invariants",
  "diagnostic_status": "incomplete_or_failed",
  "exit_code": 1,
  "termination": "link_disconnected",
  "validated_page_count": 0,
  "rejected_page_count": 0,
  "source": "hardware",
  "authenticity_verified": false,
  "physical_qualification": false
}
```

报告还含qualification、checked、unavailable、event_count/page_count/unknown_control_count、required_control_scope/required_control_count。初始断开时unavailable明确包含connected_cursor_baseline_unavailable、successful_event_pages_not_captured、event_pages_not_captured、new_events_not_observed。合法断开artifact只验证“记录确实表达了未连接”，绝不算完整诊断成功，更不算实体资格。最终拒绝页单列sdk_reproduced_terminal_page_rejection，不能计入validated_page_count。

### 最后全量检查

证据：`SurfacePlugins/build/e-diagnostics/results.json`及同目录各log。实现结束后单次全量，无通过重试/跳过/删旧断言来刷绿。

| 检查 | 结果/数量 | 出处 |
| --- | --- | --- |
| Swift build | exit0 | build.log |
| Swift全量 | 146通过/0失败/0跳过 | swift.log，按实际Test Case行计数，未重复计suite摘要。 |
| Python全量 | 94通过/0失败/0跳过 | python.log；其中新增诊断12项。 |
| 独立旧符合性组 | 14通过/0失败/0跳过，已包含在94中 | conformance.log |
| 本库Pipe历史integration测试 | 10通过/0失败/0跳过 | pipe.log；未读取真实Pipe目录。 |
| 默认tools/示例 | 均exit0、与1.3原docs字节一致 | tools.log/examples.log及results.json的byte_identical:true |
| schema/全部fixture | pass；软件4/40、6/65、9/83、10/97；hardware4/32；independent4/32 | schema.log |
| 报告与新诊断artifact schema | pass；旧正负2、新hardware只读1、初始disconnected诊断1 | reports.log；断开capture结构通过但诊断明确非零。 |
| 边界/标准库依赖 | Boundary checks passed | boundaries.log；独立诊断包纳入既有边界检查。 |
| 格式 | git diff --check exit0 | format.log |
| Linux | 未运行 | linux-availability.log；docker info exit1，daemon socket仍不存在。 |

新增12项实际回环HTTP/CLI/离线检查覆盖：未知初始与非零、accepted/ignored跟随、明确subset、初始disconnected、同代link断开、换代stale_epoch、gap、event bound/backlog、duration/byte上限、数据与错误中的凭据反射、缺省拒绝hardware、transport失败、stale事件年龄、四写工具在客户端出口零请求、离线验证禁止网络、CLI私有原子产物，以及多种损坏结构/序号/origin/身份/值/结束计数与JSON重复键拒绝。这里12按unittest方法计数，各subTest不额外累加。

### 给消费方的说明

新增的surface_control_diagnostics是独立只读工具包，可采集一个有界、固定身份的观察窗口，再离线检查已记录的不变量。它不改变SDK1.4.0、合同或业务适配；不调用任何反馈/输入/renew/reset，不创建执行器。hardware必须显式接受，并固定profile与版本。未知值保持缺失；ignored不是有效操作意图；断链、换代、缺口和stale会终止，不自动恢复或重放。

采集与离线验证都把结构有效和运行结果分开：断开的记录可以结构有效，但两个命令都返回1，报告diagnostic_status=incomplete_or_failed；0也仅表示所选范围的有界软件记录一致，不是实体或业务验收。没有采集的部分明确列入unavailable，不计作通过。报告始终physical_qualification=false、authenticity_verified=false。

可按上面的CLI从交付件解压SDK运行。默认全profile未知检查较严格；若仅检查一组明确控件，可重复--require-control选择子集，报告会标explicit_subset。保存capture和报告于隔离运行目录，不能将它们当作旧输入重放源，不能从SDK已知快照推导物理机构到位。

### 未验证与范围终点

本条诊断链已完成。未连接真实设备、未运行实机测试、未做Pipe整链、未验证物理设备或操作者行为；Linux未运行。宿主的源码外交付接入/真实包内离线模式HTTP采集由B/C各自验证，本报告不代替其结果。没有新增生产合同请求，没有改四冻结fixture、现有hardware fixtures、已发布资产、宿主、Pipe或根规则。


## F-A（2026-11-15）：Provider加法裁定、测试支持隔离规则与冻结模拟回归

### 范围、提交与状态

独占`SurfacePlugins/`；按监督派发读取根规则、E方案与`reports/F_AUDIT.md`。未写宿主、Pipe或产品运行代码；未连接设备、未push/tag/Release、未在根仓库提交。

- 开工status干净，fetch后HEAD=origin/main=`b7d9d417e2288363c53f8748033a87c3ce246b62`。
- 本地提交1：`f66622190cbd91397f0ef4f9a9eaafb8455d642e`，`docs: define additive Provider tools and isolate test support archives`。
- 本地提交2/最终HEAD：`8388873f43dacbcd5c0fc4e3eda5590c42b41e90`，`test: pin pre-hardware simulation fixtures and discovery bytes`。
- 提交前均fetch；最终fetch后origin/main仍为`b7d9d417e2288363c53f8748033a87c3ce246b62`，领先2/落后0，main工作树干净，无rebase。
- 本仓没有SDK ZIP打包入口；F-AUDIT-02实际打包修复与成员反断言由B/C负责，本仓只修正误写的公共交付规则和测试替身使用说明。没有修改已发布附件。

F-2公共裁定在`docs/versioning.md`新增原文：

> Provider 1.0 的冻结范围是已有工具的名字、Schema、错误语义；新增工具属于加法，不破坏兼容。
> 加法须登记且可核对，仅对应显式开启能力的工具在该能力启用时才出现。

BCR拥有冻结25项/新增项登记与目录检查器；公共规则要求交付冻结描述及hash、启用条件和只读核对命令，不能仅凭目录项数判兼容，也不能把Schema/SDK ZIP相同当作错误语义已经验证。

`docs/surface-control-delivery.md`明确runtime SDK ZIP不得包含`surface_control_testing/`（并列目录也不行）；测试支持必须在独立test-only ZIP/目录，manifest记录独立位置与test-only身份并逐文件hash。`surface_control_testing/README.md`改为显式加载独立test-support与runtime SDK两条路径。旧规则“不嵌入runtime Python子包”不足，已更正为“不进runtime SDK ZIP主包”。

### 起点与最终全量（均macOS，数量取自命令输出）

以下命令工作目录为`SurfacePlugins/`。阶段目录分别是`build/f/baseline/`与`build/f/final/`；每条完整命令、exit_code、日志路径在该目录`commands.json`。统一摘要`build/f/summary.json`。

| 检查/命令 | 起点通过/失败/跳过 | 最终通过/失败/跳过 | 两阶段日志名 |
|---|---|---|---|
| `swift build --build-path build/swiftpm` | exit0 | exit0 | `build.log` |
| `swift test --build-path build/swiftpm`（`SURFACE_DEVICE_SCENARIO_REPORT=build/f/<阶段>/device-scenarios.json`） | 150/0/0 | 150/0/0 | `swift.log` |
| `python3 -B -m unittest discover -s clients/python/tests` | 97/0/0 | 99/0/0 | `python.log` |
| `python3 -B -m unittest discover -s clients/python/tests -p test_surface_conformance.py` | 14/0/0 | 14/0/0 | `conformance.log`；已包含在97/99内，不累加 |
| `python3 -B -m unittest discover -s integrations/pipe/tests` | 10/0/0 | 10/0/0 | `pipe.log`（本库历史样例，不访问真实Pipe） |
| `python3 configs/check_boundaries.py` | exit0 | exit0 | `boundaries.log` |

Swift数逐条计`Test Case '…' passed/failed/skipped`，不重复计suite摘要，也不把Swift Testing的额外0 tests算成执行。Python原输出：起点`Ran 97 tests … OK`，最终`Ran 99 tests … OK`。起点无失败或skip，没有本轮以外的失败测试待列。未删除、修改或放宽既有断言。

两阶段均另运行以下完整检查，均exit0：

- `swift run --build-path build/swiftpm surface-control-schema`（`tools.log`及`surface-control-tools.json`）
- `swift run --build-path build/swiftpm surface-control-schema --examples`（`examples.log`及`surface-control-examples.json`）
- `swift run --build-path build/swiftpm surface-control-schema --hardware`（`hardware-tools.log`及`surface-control-hardware-tools.json`）
- `swift run --build-path build/swiftpm surface-control-schema --hardware --examples`（`hardware-examples.log`及`surface-control-hardware-examples.json`）

每条stdout与对应`docs/`文件原字节比较相等，`commands.json`各`byte_identical=true`。并非仅解析JSON等价。

- `build/schema-validation/bin/python -B scripts/validate_surface_control_schemas.py --examples build/f/<阶段>/surface-control-examples.json`，`schema.log`：schema_definitions=15、typed_request_result_examples=13；四软件fixture场景/步数4/40、6/65、9/83、10/97；hardware4/32、independent4/32。
- `build/schema-validation/bin/python -B scripts/validate_surface_conformance_reports.py`，`reports.log`：旧正负报告2、新hardware只读1、诊断capture1，disconnected_capture_keeps_nonzero=true。结构检查通过不等于断链诊断成功或实体资格。
- 最终`git diff --check` exit0（`build/f/final/format.log`）。

### 新增持续回归与修复前后证据范围

新增`clients/python/tests/test_frozen_simulation.py`两项：

1. `FrozenSimulationTests.test_four_fixtures_and_v13_schema_examples_keep_original_bytes`：钉住四冻结fixture以及1.3工具、示例6文件的精确SHA-256。
2. `FrozenSimulationTests.test_v13_discovery_keeps_e_before_canonical_bytes`：钉住1.3发现结果的固定JSON编码长度1095及SHA-256=`10271322a0b0a58fab15f1a6f9c1d15e04e41aa26cc2bbb0135856f49284a728`。

hash通过直接读取E前`236705c4805505aa8a42bfc880bca0e926d7a675` Git对象取得，再与起点文件逐字节比较；原始证明在`build/f/baseline/frozen-baseline.json`。四fixture哈希与独立审查报告一致。未改任何冻结文件。

定向命令`python3 -B -m unittest discover -s clients/python/tests -p test_frozen_simulation.py -v`输出`Ran 2 tests … OK`，`build/f/frozen-regression.log`。最终全量99项包含这2项。

现有Swift `ControlV14Tests.testSimulationDiscoveryBytesMatchFrozen13Example`保持原断言，将真实session发现结果与已固定原字节的黄金示例按相同JSONEncoder.sortedKeys编码逐字节比较，起点/最终均通过。新增hash防止实现与黄金同时漂移。固定编码相等不宣称JSON任意原始键序逐字节稳定；各真实宿主profile仍由B/C独立基准回归，本库example不能替代宿主profile。

修复前失败输出：**N/A（本仓没有产品行为修复）**。文档更正不适用产品red/green；新回归是对已经正确且未变化的冻结值加持续保护，首次即通过，没有制造失败。F-AUDIT-02的实际ZIP成员缺陷“之前失败/之后通过”证据由宿主提供。

### Linux与交付边界

本机Linux未运行：`docker info` exit1，daemon socket不存在，日志`build/f/baseline/linux-availability.log`。新两个本地SHA未推送，因此没有新SHA的远端Linux/macOS CI结果，不能沿用起点CI当新提交结果。未来推送由用户授权另行执行。

最终本地候选SHA已通知B/C用于受管升锁。按用户F-4例外，只从修复后的本地未推送干净提交打包，不增加远端HEAD闲置包；manifest须如实记远端基点/领先数。状态：**未推送、未发布、未经实机验收**。本仓没有实体资格、没有实机/平台整链证据。无返工、无生产合同变更请求。


## G-A 只读预评估（2026-11-16；G-9实现未开始）

按监督分工先调查G-9/G-8并跑共享基线；没有改产品、测试、fixture、SDK或CI，没有提交/推送、连接设备、写Pipe/旧检出/其他仓产品。HEAD=origin/main=`8388873f43dacbcd5c0fc4e3eda5590c42b41e90`，开工fetch/结束status均clean。完整评估`SurfacePlugins/build/g/assessment.md`，实验源码与原始结果均在ignored build/g，不能称为G-9改后结果。

| 基线命令（cwd=SurfacePlugins） | pass/fail/skip或exit | 墙时秒/日志 |
|---|---|---|
| `swift build --build-path build/swiftpm` | exit0 | 2.081291334；build/g/baseline/build.log |
| `swift test --build-path build/swiftpm` | 150/0/0 | 8.482569125；baseline/swift.log；逐Test Case计数，不重复suite |
| `python3 -B -m unittest discover -s clients/python/tests` | 99/0/0 | 1.667901250；baseline/python.log |
| `python3 -B -m unittest discover -s clients/python/tests -p test_surface_conformance.py` | 14/0/0，已含99 | 0.654847167；baseline/conformance.log |
| `python3 -B -m unittest discover -s integrations/pipe/tests` | 10/0/0 | 0.143452584；baseline/pipe.log，仅本库样例，不访问真实Pipe |
| `python3 configs/check_boundaries.py` | exit0 | 0.378300417；baseline/boundaries.log |

另逐项运行surface-control-schema无参数、--examples、--hardware、--hardware --examples，4份stdout与对应docs原字节相同；schema与报告验证均exit0，完整commands/exit/耗时在build/g/baseline/commands.json。Linux未本地跑：baseline/linux-availability.log的docker info exit1（daemon不可用）。没有修改、移动、重命名或新增产品测试，故没有本次产品改动的最终全量/CI；本轮实现待监督另行放行。

G-9关键反例：JSONValueParser只为JSONEncoder产物设计，不能直接用于任意旧HTTP JSON。当前raw parser遇duplicate/escaped duplicate key、BOM、trailing comma返回nil，当前标准JSONDecoder会接受；更关键`0.9999999999999999999999999999999999999999` fast为double1而旧为number1，`9223372036854775807.0` fast为number(Int.max)，旧为double9.223372036854776e18，后者重新编码bytes也不同。JSONSerialization/NSNumber亦不能代替旧JSONDecoder：9007199254740993.0丢掉一位精度，1e-1000旧decode为0而Serialization拒绝。证据build/g/parser-probe.json、number-foundation-probe-corrected.log；最初独立探索用try!遇极小数fatal，原number-foundation-probe.log保留，非产品测试/崩溃。

公共Decoder协议没有value-kind API，保留任意外部Decoder的Codable兼容时，init(from:)无context fallback必须存在。可研究“自有Data入口统一兼容scanner，typed/nested在每次新建Foundation decoder中注入不可变raw-tree按codingPath取值”，但须先证明上述数字/容错完全等价，保留外部自定义strategy和任意Decoder回退，不用私有反射或全局缓存。不把保留fallback称为彻底消灭throw。评估列了B HTTP/WebSocket/schema/readiness、X双服务/ExternalServices、共享decoded<T>全部初始调用点及鉴权/分派duplicate语义风险。G-9当前仅评估，未开始实现；直接复用方案因改变外部行为不能做。

只读性能潜力测量：同机swiftc -O、ContinuousClock、预热、7轮交替顺序并核对语料值相等。281-byte RPC每轮2000次，旧JSONDecoder中位0.067293958秒、现raw parser0.007758125秒；46175-byte原tools每轮200次，分别0.942983250/0.053129958秒。完整命令源码及7轮数在build/g/parser_benchmark.swift、parser-benchmark.json/log。它比较的是两个已有路径，不是G-9已实现后的前后数字，也不是XCTest hook下或端到端收益。

G-8共享评估完成：保持现有单一SwiftPM路径，不迁B专用批量runner。实测150tests命令8.483秒，当前无超过5分钟的瓶颈依据；B runner依赖xcrun/.xctest及XCTest identifier，直接用于共享Linux不成立，用于XTouch混合Swift Testing也会漏/拒绝。源码证据B configs/xctest_runner.py:96/128/132。共享8388873既有CI43735388075为success、67秒（主窗口已核），不冒充本机Linux或新CI。本轮无新源码SHA，未动交付件/INDEX；等待监督最后G-9阶段决定。


## G-A 最终监督裁定（2026-11-16；G-9本轮不实施）

监督最终裁定：G-9本轮不实施。直接复用现有raw parser已证明会改变既有数值分类/重编码字节、容错和Decoder行为；完整兼容scanner加typed/nested context的方案目前尚未证明等价，因此不提交半项实现。此前七轮性能数字仅为两条现有路径的潜力对比，不是本轮改后收益；没有“G-9完成”或“解析彻底不再抛错”的结论。这不是断言兼容方案在数学上不可能，后续须先提出并证明完整兼容方案，再议实现。

G-8共享测试运行器评估完成，沿用现有SwiftPM路径，理由与基线见前节。最终本机核对共享HEAD与origin/main均为`8388873f43dacbcd5c0fc4e3eda5590c42b41e90`，工作树干净，领先0/落后0；本轮共享无产品提交、无推送、无锁变更。共享仍沿用监督核对的既有CI `43735388075`，success、67秒；没有声称跑过新的共享CI或本机Linux。此后不再改代码/锁。


## H-A 开工与起点全量（2026-11-16；第一组期间只读规划）

共享库开工 `git status --short` 空；`git fetch origin` 后 HEAD=origin/main=`8388873f43dacbcd5c0fc4e3eda5590c42b41e90`。无共享库子级 AGENTS.md。已读根规则、H-MAIN、架构指定章节、TODO、G监督/终审及Pipe交接；任务引用的 `reports/ARCH_MEMO.md` 不存在，T01–T30真实来源为 `reports/ARCH_MEMO_CONTROL_SURFACE_2026-11-14.md` 20.2节。此节只是开工证据，没有产品改动、提交或推送，没有新CI结论。

| 起点命令（cwd SurfacePlugins） | 输出结果 pass/fail/skip 或 exit | 日志 |
|---|---|---|
| `swift build --build-path build/swiftpm` | exit0，2.795739792秒 | `build/h/a/baseline-swift-build.log` |
| `swift test --build-path build/swiftpm` | 150/0/0，7.015614709秒；逐Test Case结果计数不重复suite | `build/h/a/baseline-swift-tests.log` |
| `python3 -B -m unittest discover -s clients/python/tests` | 99/0/0，1.538222792秒 | `build/h/a/baseline-python-tests.log` |
| `python3 -B -m unittest discover -s integrations/pipe/tests` | 10/0/0，0.132522625秒；仅本库示例，不访问Pipe | `build/h/a/baseline-pipe-tests.log` |
| `python3 configs/check_boundaries.py` | exit0，0.346008917秒 | `build/h/a/baseline-boundaries.log` |

命令/返回码/墙时原件 `build/h/a/baseline-commands.json`。另四次 `swift run --build-path build/swiftpm surface-control-schema`（无参数、`--examples`、`--hardware`、`--hardware --examples`）输出分别与对应docs字节完全相同，原件 `baseline-{tools,examples,hardware-tools,hardware-examples}.json` 和 `baseline-schema-commands.json`。系统 `python3` 跑schema/report validators均因 `ModuleNotFoundError: jsonschema` 退出1，保留 `baseline-{schemas,reports}.log`；使用已有 `build/schema-validation/bin/python` 跑相同脚本后均exit0，原件 `baseline-{schemas,reports}-venv.log`。schema输出15定义/13类型请求结果样例，四冻结fixture步数40/65/83/97与两硬件fixture各32步；report validator正负/只读/诊断检查全部pass。未修改源码或断言来排除环境失败。

H-2只读事实：`SurfaceControlSession.swift` 230–251行是统一FIFO，输入与反馈（含ignored）都递增global sequence并占一个记录；只有input递增input_sequence。缺省容量1024，合法上限65536；分页缺省128/上限1024，落后明确`event_gap`，SDK `EventCursor.poll()`失败后永久invalidated。反馈会挤历史输入，不能宣称有独立input保留区；240反馈/秒下1024/240约4.27秒仅数学预算，非测量结果。现有1.3统一日志与分页语义不变；宿主H-2需证持续追读、缺口失败关闭。需要独立保留区或过滤能力时必须先提出合同变更，不能由宿主暗改。

起点CI同名的重复conformance步骤另实际执行：`python3 -B -m unittest discover -s clients/python/tests -p test_surface_conformance.py`，14/0/0，`build/h/a/baseline-conformance.log`；此14已包含上述99，不再累计。


## H-A H-3 共享显示演示交接（2026-11-16；本地完整任务，待监督审推）

本任务提交 `2e1c65b4296c640539b6a22bfc71a52a283318e1`（`feat: add display-only synthetic status panel demo`），起点与提交前fetch所得origin/main均 `8388873f43dacbcd5c0fc4e3eda5590c42b41e90`。提交后工作树clean，领先1；**未推送、无新SHA CI、未实机**，不冒充主窗口已审或整个双宿主H-3已交付。H-10按监督指示未开始，未提交场景数据半项。

代码在 `clients/python/surface_panel_demo/`，文档 `docs/status-panel-demo.md`，API `DisplayClient` / `ReferenceSource` / `load_mapping` / `run`，CLI `python3 -B -m surface_panel_demo --url URL --instance-id ID --token-fd FD --mapping bcr|compact --source simulation|hardware --hz 1 --duration 15`。只收独立display token的pipe FD+EOF（不收全三角色record）；不把凭据放参数、环境、配置、报告。DisplayClient.call白名单仅discover/snapshot/feedback，不input/renew/reset/events。默认1Hz、只写变化值，无重试/重发现/角色升级；宿主的显示预算/写策略/显示权限继续由宿主判定。

参考数据由新增 `PanelReferenceTraceTests.swift` 调现有 RobotSimulator/ChassisSimulator reference模型生成真实的**模拟actual**（非target、非另写正弦），读取后只在显示记录里保留六位小数。45帧、4.4秒，首尾六关节全0/速度0/转向0；离线记录循环发布使用新本地单调publication时间。生成测试逐字节比对checked-in JSON并证明每关节/速度/转向中途变化，末端静止；运行时完全不依赖Swift。源停止不重标旧数据为新鲜，`--source-stops-after`有显式失鲜演示。

映射仅稳定ID/来源字段/范围/静止值，无CC地址。BCR六关节+速度/转向只在group1八个pushEncoder；阶段为常驻encoder.1.1，新鲜为button.1.1 indicator。Compact八个a.encoder加第一排八按钮，fresh=a.button.8，实体环只用1..13常亮位置/rest0，不含推子。整份映射及完整帧先校验再写。fresh一律indicator/off，禁止把未知灯环样式的数值0冒充熄灭。

**监督预审纠正两点并落实（未推送前实施，不算已交付返工）**：初始BCR阶段/新鲜用group2顶排，不能与group1同时可见，已改常驻下排阶段+真实indicator新鲜；初始假定环0可灭，但1dot/12dot的0仍亮一粒，已取消numeric freshness并新增负例。默认BCR硬件所有按钮无feedback资格，因此本映射在discover后、任何write前明确unsupported_feedback；只有原有显式candidate按钮反馈与其readiness前提可用于fake/后续现场，未改资格、未晋默认。Compact实体需现有trusted layer A观察，demo不能建证据/换层/制造输入；由本地在场步骤或fake fixture建立，未知/不符正常失败。双宿主真实进程、GUI反馈、现场清单与打包由B/C接续，不能拿共享假服务冒充这些证据。

正常结束、信号、KeyboardInterrupt、源停止/失鲜、失败均执行原pin静止清除，新鲜先灭；已确认本来为rest的目标不冗余发。同一次未知显示结果也记录attempt并发新的rest清除，不重试旧请求。换epoch/断线/权限撤销不跨代清除，cleanup_failed>0则exit1，明确不能证明物理复位。只显示合成源，不读取/写入任何业务服务或实体。

### 最终全量与原始证据

最终受测对象即上述提交源码，测试之后只git add/commit，无代码差异。完整命令、返回码、墙时原件 `SurfacePlugins/build/h/a/complete-commands.json`。先前 `final-*` 是补SDK zip独立运行用例前的118 Python测试快照，不充最终；`complete-*` 才是最后完整对象。

| 最终命令（cwd SurfacePlugins） | pass/fail/skip或exit | 墙时秒/日志 |
|---|---|---|
| `swift build --build-path build/swiftpm` | exit0 | 1.548004875；complete-swift-build.log |
| `swift test --build-path build/swiftpm` | 151/0/0（起点150，新增1） | 7.394152250；complete-swift-tests.log / complete-swift-case-results.txt |
| `python3 -B -m unittest discover -s clients/python/tests` | 119/0/0（起点99，新增20） | 2.292542750；complete-python-tests.log |
| `python3 -B -m unittest discover -s clients/python/tests -p test_surface_conformance.py` | 14/0/0，已含119 | 0.565443750；complete-conformance.log |
| `python3 -B -m unittest discover -s integrations/pipe/tests` | 10/0/0 | 0.121724792；complete-pipe-tests.log |
| `python3 configs/check_boundaries.py` | exit0 | 0.345735750；complete-boundaries.log |
| `build/schema-validation/bin/python scripts/validate_surface_control_schemas.py --examples build/h/a/baseline-examples.json` | exit0 | 0.170420292；complete-schemas.log |
| `build/schema-validation/bin/python -B scripts/validate_surface_conformance_reports.py` | exit0 | 0.222964750；complete-reports.log |

新增Python包受同一边界检查保护且只许stdlib/运行SDK/自身引用，不允许test-double引用；原包导入白名单保持。既有产品/测试/四冻结fixture/工具Schema/SDK核心文件完全未修改，无移动/改名/删除/旧断言放宽。`build/h/a/unchanged-contract-fixture-proof.json`对14个原合同源、运行SDK、fixture和schema相关文件逐个比对开工Git对象SHA256，全部相同；四份schema stdout与docs字节证据见开工节。新增功能无“修前旧产品失败”声称；first/current/demo-tests-final/zip日志是递增新用例的开发检查，均保留，最终20例见完整119。最初Swift生成器产生不可解码let初始化值警告，改只需编码的类型为Encodable后最终无该警告，不改模型/数值算法。

全部新增用例（原名均保留，旧覆盖没有缩小）：
- `PanelReferenceTraceTests.testReferenceActualTraceMatchesSimulatorOutputAndHasRestingLoopBoundary`
- `PanelDemoTests.test_real_http_writes_actual_projection_and_cleans_freshness_first`
- `PanelDemoTests.test_source_stop_ages_out_and_cleans_without_reconnecting`
- `PanelDemoTests.test_keyboard_interrupt_and_source_exception_both_clear`
- `PanelDemoTests.test_epoch_change_retains_original_pin_and_reports_failed_cleanup`
- `PanelDemoTests.test_transport_rejection_still_clears_the_attempted_target`
- `PanelDemoTests.test_lost_successful_reply_is_not_retried_and_attempted_target_is_cleared`
- `PanelDemoTests.test_interruption_or_staleness_during_a_frame_cleans_before_freshness_is_lit`
- `PanelDemoTests.test_display_fence_rejects_input_renew_reset_before_transport`
- `PanelDemoTests.test_invalid_mapping_and_unknown_profile_cause_zero_writes`
- `PanelDemoTests.test_future_or_invalid_source_frame_is_rejected_before_any_write`
- `PanelDemoTests.test_wall_clock_rollback_is_not_used_and_monotonic_rollback_fails`
- `PanelDemoTests.test_bundled_maps_use_only_declared_targets_and_disjoint_freshness`
- `PanelDemoTests.test_rotary_map_has_visible_group_and_a_real_extinguishable_freshness_target`
- `PanelDemoTests.test_missing_default_button_feedback_is_a_real_http_zero_write_preflight`
- `PanelDemoTests.test_numeric_freshness_mapping_cannot_claim_that_ring_zero_is_dark`
- `PanelDemoTests.test_only_changed_values_are_sent_between_cleanups`
- `PanelDemoTests.test_token_pipe_rejects_files_and_full_role_record`
- `PanelDemoTests.test_cli_signal_interrupt_clears_display_in_real_subprocess`
- `PanelDemoTests.test_cli_invalid_arguments_do_not_reflect_values`
- `PanelDemoTests.test_demo_runs_from_sdk_zip_without_checkout_or_swift`

`test_cli_signal_interrupt_clears_display_in_real_subprocess`分别给真实Python子进程发送SIGINT/SIGTERM，等待fake已收到fresh=on才中断，断言退出原因/interrupted、清除成功、末状态全rest、请求白名单与凭据不反射。`test_demo_runs_from_sdk_zip_without_checkout_or_swift`只打运行SDK+example资源成zip，在临时cwd、独立PYTHONPATH启动真实子进程连loopback fake，验证资源可由zip读取、清除成功，不依赖本地checkout或Swift。所有时钟/源故障负例由注入驱动，无重试、skip或预期失败；运行对真实设备零访问。

需要监督下一步：读此任务diff/证据后才能推共享main，精确SHA CI成功后B/C才升受管锁。host新交付件必须递归打包 `surface_panel_demo` 的.py/.json资源及 `docs/status-panel-demo.md`；共享包没有自行改宿主打包脚本或交付件。共享CI预期只增加一个Swift用例及20个Python用例，本机新增Python全量耗时仍约2秒，不是以删用例换取速度。


## H-A H-3 正式返工1（2026-11-16；b4a9e3d，待复审推送）

监督指出 `2e1c65b` 的真实缺陷：某目标先确认rest0，随后非rest写入已执行但响应丢失；旧previous[目标]=0未失效，finally误以为仍为rest跳过，留下非静止显示。原新增lost-reply测试只覆盖首次写，漏了这个分支，接受监督拒绝推送。此项为正式返工1，未删除/放宽原20个Python用例或其断言。

先增真实HTTP用例 `PanelDemoTests.test_lost_nonrest_after_acknowledged_rest_invalidates_old_rest_cache`：第一帧axis0 ACK+fresh on，第二帧axis127已由fake接受但客户端丢成功响应；要求fresh先off，再axis0，原127只执行一次、discover只执行一次、最终全rest。**修前**同21例20pass/1fail，`build/h/a/rework1-before.log`精确显示记录只有 `[('axis',0),('button','on'),('axis',127),('button','off')]`，缺最后rest；命令exit1，不把旧通过日志冒充缺陷已覆盖。

修复只在每次反馈发送尝试前 `previous.pop(key,None)` 使旧ACK缓存失效；本次成功响应后才再保存已确认值。未知写入不能再被旧rest遮蔽。**修后**相同命令 `python3 -B -m unittest discover -s clients/python/tests -p test_surface_panel_demo.py` 21/0/0，`rework1-after.log`，exit0；最后记录与要求的五步精确相同。

独立返工提交 `b4a9e3d560c1b3cc9f8e16f20560aa04a1a8e03a`（`fix: invalidate display acknowledgement before each attempt`），前序完整功能提交保留，不改写历史。提交前status+fetch，origin/main仍8388873；HEAD现b4a9e3d，工作树clean，未推送/无新CI。本报告前节“complete-*”的151/119是返工前完整快照，**最终应取以下rework1-complete-*的151/120**。

最终全量命令与上一节相同，准确命令/返回码/墙时原件 `build/h/a/rework1-complete-commands.json`：swift build exit0/1.423384292秒；swift test **151/0/0**、6.583374458秒（逐Test Case原件`rework1-complete-swift-case-results.txt`）；Python SDK **120/0/0**、2.131864500秒；重复conformance **14/0/0**（已含120）、0.540451500秒；库内Pipe样例 **10/0/0**、0.108082667秒；boundaries/schema/report validators分别exit0，0.315937083/0.149273042/0.194668583秒。各日志 `build/h/a/rework1-complete-{swift-build,swift-tests,python-tests,conformance,pipe-tests,boundaries,schemas,reports}.log`。新增用例总计Swift1/Python21，名单 `rework1-new-test-names.json`；无移动/改名/删除。返工不碰合同/fixture/运行SDK/映射/trace，前节14文件原样字节证据仍成立。最终测试之后仅git add/commit，没有源码后改。


### H-A 监督推送与精确CI补记（2026-11-16）

监督复审接受2e1c65b与返工b4a9e3d后，快进推送main至`b4a9e3d560c1b3cc9f8e16f20560aa04a1a8e03a`。精确SHA CI `43798265043` success，Linux/macOS均success；created `2026-11-16T03:27:06Z`→updated `03:28:17Z`，整轮71秒。原JSON `build/h-main/ci-a-h3.json`。宿主仅在本CI成功后获准升锁。没有tag/Release、没有实机；H-10仍未开始。


## H-A G-9 文档遗留补齐与H-10未提交接口草案（2026-11-16）

监督补查发现G-9差异清单此前仅在ignored `SurfacePlugins/build/g/assessment.md` 和根交接，未在共享库可交付docs中。核查 `rg` 共享docs/README确认缺失后，新增 `docs/json-decoding-differences.md` 并README链接。独立纯docs提交 `f84ac775075fc9182e87a43af47a91852c46245b`（`docs: preserve JSON decoding compatibility assessment`），仅两份Markdown，共72新增行，未推送、等待监督审查/新SHA CI。提交前status+fetch，origin/main=b4a9e3d；只显式stage README与该doc，没有把未完成H10带入提交。

文档记录两个现存路径的范围与G-9不做裁定，数值/类型分类、Int边界与重编码、重复/escaped key首值语义、BOM/trailing容错、NSNumber精度/下溢差异、任意Decoder与typed/nested/自定义strategy边界，以及原始证据文件、可复现编译/对比方法。所有观测限定G轮Apple Swift6.4.2 arm64 macOS，未把它外推Linux；局部七轮benchmark仅注明两条已有路径，未宣称优化已实现。没有重新实现parser、改SDK/schema/fixture，未补不必要的产品测试。

产品/测试对象等同已完整测并监督接受的b4a9e3d：`build/h/a/g9-docs-object-proof.json`逐Git blob对比全部102个非Markdown跟踪文件，暂存对象与b4完全相同，两个staged文件精确为README/doc。因此复用b4最终Swift151/0/0、Python120/0/0、库内Pipe10/0/0及boundary/schema/report结果（详前节rework1-complete-*），不把它写成新跑全量；f84新CI由监督核对。H10五个未跟踪文件明确排除，不属于此提交/受测产品对象。

H-10按监督续派已起草**唯一中性数据** `fixtures/controller-regression-v1.json`（30场景78步骤）、严格闭合 `docs/controller-regression.schema.json`、结果schema、标准库校验脚本 `scripts/validate_controller_regression.py`、接口文档 `docs/controller-regression.md`。这五个文件仍untracked/未提交，等待双宿主真正执行器，不升级共享锁、不把数据半项提交。当前HEAD=f84ac77，跟踪文件无未提交修改，但有上述五项未跟踪草案，不能笼统称整个工作树clean。开发发射脚本只在ignored `build/h/a/h10/generate_draft.py`，不是产品生成依赖；以后更改唯一数据须同步schema/校验并重新冻结哈希。

数据给出逻辑实例、独立in/out端点、参数、页面绑定、注入时间和操作/期望；不含宿主MIDI地址或Swift测试名。T03须真独立in/out物理能力与实发证据，B同址协议可真实NA；T18不得用常量表示GUI/remote授权一致；T24隔离simulation实例先真执行action再丢响应；T27若无authority→UI接线必须真实fail，不能造理想状态机/NA；T25无条件journal overflow，单独motor触摸分支可step-NA而整场不可NA。所有NA仅物理/协议能力缺失才准。结果校验重算expect，并按actual effect trace重算输出counter，拒绝缺metric、未知步骤、假pass、无依据NA、错哈希；合法失败结果仍保留conformance=fail，不将schema成功当行为通过。

首版接口自检：`python3 -B scripts/validate_controller_regression.py` exit0，实际输出30场景78步骤。两份schema经已有 `build/schema-validation/bin/python` 的Draft202012Validator.check_schema成功，数据经该独立实现验证成功。`build/h/a/h10/interface-checks.json`保留13项接口检查：未知字段/旧测试名操作/设备地址参数/未声明实例/模拟误指实体/缺最终断言/假metric/重复参数/非有限数全部拒绝；合成的validator单元数据报告可合法但明确30 fail；无依据T25整场NA、T27软件缺失NA均拒绝。这个合成报告只测试校验器，不是任何宿主执行结果，更不是H10符合性证据。尚未写永久校验测试/接CI，双宿主执行器尚未交付，所以H10只能记“部分准备、未完成未提交”，不能记完成。已将接口路径、限制、result结构发B/C；监督后续followup再联调完整任务。


### H-A G-9文档监督推后CI补记（2026-11-16）

监督审查接受纯docs提交`f84ac775075fc9182e87a43af47a91852c46245b`后推main；精确CI`43801540094` success，created `2026-11-16T04:01:23Z`→updated `04:02:34Z`，71秒，原件`build/h-main/ci-a-g9-docs.json`。仅两Markdown文件；宿主继续锁已验证的b4a9e3d，没有为纯文档重复升运行时锁。H-10五文件仍未提交，校验器通过不表示宿主场景通过。


## H-A H-10 联调前接口修正、永久校验与CI准备（2026-11-16；仍不提交）

按监督续派，协议新增硬规则：fixture只能中性ID到本机既有API翻译、fake时钟/故障注入与真实值/效果采集；不能另写权限、排队、去重、连接或authority reducer。T21若GUI undo缺通用motor权限入口，不能用fixture布尔拦截，真发送就如实fail；T27同理不能造理想authority模型。缺产品门禁/接线不算NA。规则已直接发B/C并写入 `docs/controller-regression.md`。T24可用现有隔离GUI/mock Agent远程工具，必须在宿主伴随报告写明真实工具、成功dispatch证据、丢回复边界与现有SDK低层transport；hardware拒绝/unsupported_mapping不充成功动作证据。

**监督事先批准T14中性单位修正**（双方尚未产完整结果）：原sent_value==64假定所有设备wire单位相同，C实际native ring将desired64投影为位置7。唯一数据的两次desired仍64，第2步oracle改为 `value_projection_output_count increased` + `sent_value unchanged`。sent_value读本机实际lastOutput/wire/cache（B64/C7皆可），不新造semantic cache。effects的value_projection必须同时display，新计数仅包含真实transport accepted的数值投影，style-only与rejected attempt不计；原device/display/motor等call-count语义不变。标准库validator从effects重算该计数并检验本机cache前后一致。此项是执行前消除跨设备单位假定，不是按已测失败修改oracle，也未改任何产品行为。

旧数据候选SHA256 `6b242f77c98ae3b293b646e4bde2e7e14b9cfe8e92272e8ec8f08541bee29121`撤为旧接口，不提交；新冻结SHA256 **`9332e8dd3140b80be745a8ccaabed3fbe2812c07cf74d83fc33917fd2625a319`**，30场景78步不变，已发B/C。后续只有必要联调的监督裁定才可改oracle/SHA。唯一数据仍 `fixtures/controller-regression-v1.json`，不得宿主各造一份变体。

新增永久 `clients/python/tests/test_controller_regression.py`：18个validator单元用例（含schema正负、重复ID/悬空引用、未知字段/操作/设备地址参数/metric、模拟误指实体、缺最终断言、重复key/非有限数、Bool与number区别、未知schema关键词、合法失败报告与符合性失败分离、错hash/缺场景/缺步骤、无依据NA、T25保journal/仅motor分支NA、T14真wire7重投、style-only/拒绝投影不冒充accepted值投影、value_projection必须display、假sent-cache/缺观测/假pass汇总与CLI语义）。全部synthetic unit data仅测试validator，不是宿主执行器或30×2结果。名单 `build/h/a/h10/permanent-validator-test-names.json`。

命令与实际输出：`python3 -B -m unittest discover -s clients/python/tests -p test_controller_regression.py` **18/0/0**，2.431秒，`build/h/a/h10/permanent-validator-tests-first.log`；共享Python全量 `python3 -B -m unittest discover -s clients/python/tests` **138/0/0**，4.014秒，`python-full-before-host-integration.log`（120既有+18新，未删除/移动/改名/放宽既有断言）；`python3 configs/check_boundaries.py` exit0，`boundaries-before-host-integration.log`；stdlib data检查exit0实际30/78；独立完整Draft202012Validator检查两份schema与fixture exit0实际schemas=2/fixture_scenarios=30。新增开发脚本 `scripts/validate_controller_regression_schemas.py`复用现有jsonschema开发环境；运行示例/SDK仍无第三方依赖。

CI两个lane均仅追加stdlib data校验及完整Draft202012 schema校验；18永久用例被原Python全量自动收集，不重复启动host/设备。所有CI接线和H10文件**仍未提交**，本地HEAD/origin保持已审的f84ac77，无新SHA CI，未升任何宿主锁。此阶段只证明接口校验与既有Python回归通过；双宿主真实执行器与逐步证据未齐，H10不算完成，不提交数据半项。最终完整提交前还须两宿主30项实际结果、root审查、共享全量/精确CI、再宿主升锁。


## H-A H-10 T07/T08 原意与计划/意图区分裁定落实（2026-11-16；未提交）

C首次真实候选基于9332数据得到22 pass / 5 fail / 3 NA，其中T07/T08的raw显示：共享初稿默认把F1/F2都绑p1，真实 `CompactSession.setFader(1,100)` 生成ring+F1+F2计划；触F1后产品filter撤掉F1，仍合法发F2=100，同时保留semantic pendingF1=1。监督要求先按原文与有效不变量审oracle，不改产品或按结果刷绿。

A只读核查的决定性证据：ARCH_MEMO 20.2 T07/T08只要求受触摸具体计划撤销/最终状态重检，T17才明确两推子共享参数；9.2–9.3定义pendingIntent为触摸暂缓且仍有效的意图，触摸撤未发计划，释放后需重检仍有效意图。现有已接受 `XTouchCompactDev/Tests/XTouchCompactCoreTests/KRegressionTests.swift:15–33` 对T07/T08明确同时断言真实filter/反馈为空、`isMotorPending(1)==true`。Core `CompactState.swift:209–230`移除lastMotorCommands并不允许受触摸命令通过，同时保留deferred intent；`reconcileReleasedFader:172–185`在新release重检并重新生成命令。GUI `ConsoleModel.swift:957`也调用同一产品filter。INV-05约束受影响电机，INV-04约束跨连接/映射/权限/页面的旧意图；没有要求纯触摸期间抹掉仍有效desired。C这两个Core/fake owner是合适的L0 race边界，不因此授GUI/实机资格。

监督据此批准纠正**未提交草稿**：默认motor setup保F2物理控件但无参数绑定，只有T17将F2与F1共同绑定；T07/T08准备步骤先验 `prepared_motor_plan_count >= 1`，flush验 `revoked_motor_plan_count >= 1` + `motor_output_count == 0`；T07删初稿错误的semantic pending0条件，真实pending仍保留观测。不是删除/放宽既有产品用例，原K用例与断言完全未动，也不是两宿主的产品缺陷修复。T21/T27/T30的原oracle与真实失败仍保留；T21随默认setup不再带无关F2绑定，但undo权限失败判断/真实输出不被掩盖。

唯一数据新冻结SHA256 **`7a59a0a499441a9807fbcb4d405ac154e65fba490478ed82e6c619fd6b54bccd`**，30场景78步不变。旧9332报告/raw/执行器由C完整冻结，A另在ignored `build/h/a/h10/fixture-9332-pre-plan-correction.json`保留精确9332字节（重建后强制SHA必须完全等于旧值才保存，不是第二份活动场景）。`plan-semantics-change-proof.json`逐场景列变化：T07/T08 setup与步骤变；T09/10/11/13/16/21仅默认F2绑定setup变，步骤/期望不变；T17仍原双绑定，T27/T30无变化。已将新SHA/规则/变更简报直接发C与新的开发B_finish，禁止宿主自改oracle或提前锁未提交对象。

两个新plan计数只来自真实生成array及实际产品filter输入/输出**motor多集差**，保重复消息数量；计划不充I/O计数。协议要求raw保生成计划、filter前后与最终fake TX。标准库validator对这两个字段只做非负整数结构与expect判断，**不能从transport-only effects独立还原plan**；输出新增 `plan_evidence_verification=supervisor_raw_required`，监督/终审必须核raw与API调用才可接受这两场景。实际I/O counters仍独立从effects重算，不能由plan计数冒充。

永久validator测试追加4例，现22/0/0：只T17双绑定、保F2控件；真实plan计数与IO/deferred pending区分；负数/小数/Bool计划计数与虚增IO拒绝；未准备/未撤销不能假pass。`python3 -B -m unittest discover -s clients/python/tests -p test_controller_regression.py`实际22 passed、0fail/0skip、0.809秒，`build/h/a/h10/plan-semantics-validator-tests.log`；Python全量实际 **142/0/0**、2.430秒，`python-full-after-plan-correction.log`；stdlib数据30/78与独立完整Draft两schema验证均exit0，`data-after-plan-correction.log`、`schemas-after-plan-correction.log`。22名单 `plan-semantics-validator-test-names.json`。所有这些是validator单元/既有Python回归证据，不是新的宿主matrix。

状态：root批准的f84ac77之后仍没有新提交/推送，H10文件、18+4永久测试和CI接线保持未提交，等待双方完整执行器与root对真实raw验收。既有产品/冻结合同/SDK/四fixture/实机路径均不改。本项不声明H10完成，不把原9332的两条fixture误判说成产品已修复。


A随后的只读交叉核查：C `XTouchCompactDev/build/h/h10/run-7a59-final/{controller-regression-results.json,controller-regression-raw.json}` 已实测，A实际运行共享validator独立复算为 validation=pass / conformance=fail，24pass/3fail/3NA、72 assertions，原件 `SurfacePlugins/build/h/a/h10/xtouch-7a59-independent-validation.log`。A亲读T07/T08 raw与执行器新增计数代码：实际plan含ring+F1=100；调用真实 `session.filterFeedbackForDelivery(original)` 返回仅ring；按原始motor数组逐项firstIndex/remove在返回motor多集中匹配，差集F1=1（保重复），最终TX只有ring，semantic pending仍1。计数仅观测，不参与产品过滤；fixture没有加前置安全布尔拦截。上述满足root要求的这两场景原始plan证据审查，不把validator结构pass单独当充分证明。T21/T27/T30仍真实fail；原9332冻结未覆盖。B执行器尚待完整交接，故共享H10仍不提交。


## H-A H-10 T29 辨识性预审强化（2026-11-16；未提交）

独审指出：旧T29 p1/p2初始都0，错留旧页也可能满足display_plan_valid；C旧preview固定setDisplayRing(1,0)+codec roundtrip可能空list真，B旧fullFeedback只认地址，均不足以证明“新页显示计划正确”。A先只读确认生产入口与方案，监督批准**仅T29 setup p2.initial=96、p1仍0**；原steps/expect完全不改，其它29场景逐对象不改。display_plan_valid仍必须真实new page axis→p2 binding、真实p2值96、非空真实value projection及现有codec一致；固定0、仅地址或空allSatisfy不能充证据。若真实API不产正确plan必须fail，不在fixture造render策略，也不改Source。此项在最终执行前加强辨识性，防旧页错误假绿；与T07按原K断言纠正不当pending条件性质不同。

唯一数据新冻结SHA256 **`546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384`**，30/78保持，已直接发B_finish/C并要求保7a59全部候选。`build/h/a/h10/T29-discriminator-change-proof.json`深比较精确只一处 `$.scenarios[28].setup.parameters[1].initial` 从0到96；T29步骤与其它29全部相同。旧7a59精确字节在修改前直接复制至 `fixture-7a59-pre-T29-discriminator.json` 并验原SHA。之前9332、6b24原字节也均已保在ignored证据目录且逐个SHA核对；不是第二份活动数据。

本轮三次未发布数据预审修正链完整列于 `build/h/a/h10/unpublished-fixture-review-chain.json`：①6b24→9332，T14去跨设备wire=64假定，保desired64、真accepted值重投及本机sent不变；②9332→7a59，按原文/K断言区分具体计划与deferred intent，仅T17共享绑定、T07/8加真plan准备/撤销证据，保9332的C22/5/3原件；③7a59→546f，单T29把新旧页值分开防错页假绿，所有旧期望保持。没有发布或产品行为变化。

永久validator新增T29两用例：只有T29 p2初始96且新旧axis绑定不同；不正确实际projection不可假pass、仍可合法保fail。现定向 **24/0/0**、2.114秒（`python3 -B -m unittest discover -s clients/python/tests -p test_controller_regression.py`，`T29-discriminator-validator-tests.log`）；Python全量 **144/0/0**、2.676秒（`python-full-after-T29-discriminator.log`）。stdlib data实际30/78、独立完整Draft两schema/fixture验证exit0，`data-after-T29-discriminator.log`、`schemas-after-T29-discriminator.log`；`git diff --check`成功。24新增名单 `T29-discriminator-validator-test-names.json`。这些只属validator/共享Python回归，不冒充宿主最终matrix或已推CI。

共享H10仍保持所有data/schema/protocol/tests/CI未提交，HEAD仍f84ac77；等待双方在546f固定SHA下重新交完整30项和root真实API/raw复审。此前7a59双方真实结果（C24/3/3、B17/3/10）均按旧候选原样保留，不能拿旧hash结果作为546f最终证据。


## H-A H-10 最终共享提交与监督推送事实（2026-11-16；停止写入）

根与独立audit已接受双方546f集中补强后的真实API/raw（B17pass/3fail/10NA，C24pass/3fail/3NA，差异保留），授权共享完整任务提交。A最终完整fetch**等待命令结束**，当时HEAD=origin/main=f84ac775075fc9182e87a43af47a91852c46245b；最终仅stage已定8文件并检查staged精确清单、546f fixture哈希、测试输入未变。单任务提交 **`83247ee4a70ed9e366e8653137e5f762144b294d`**，`test: add neutral cross-controller regression scenarios`，8files/8782新增行。提交只含唯一数据、两schema、validator、协议、24永久单元测试与CI接线；没有Runtime/SDK/旧fixture/默认发现变化。文档已去“未提交草稿/执行器待完成”状态，但仍清楚区分report validation与实际conformance。

最终完整全量原始命令/返回码/墙时 `SurfacePlugins/build/h/a/h10/final/commands.json`；所有命令exit0。Swift环境变量 `SURFACE_DEVICE_SCENARIO_REPORT=build/h/a/h10/final/device-scenarios.json`另记execution-environment.json。最终结果：

| 命令（cwd SurfacePlugins） | pass/fail/skip 或exit | 墙时秒 / final目录日志 |
|---|---|---|
| `swift build --build-path build/swiftpm` | exit0 | 2.286081708 / swift-build.log |
| `swift test --build-path build/swiftpm` | **151/0/0** | 6.679576333 / swift-tests.log、swift-test-case-results.txt、swift-test-case-counts.json |
| `python3 -B -m unittest discover -s clients/python/tests` | **144/0/0** | 2.866721958 / python-tests.log |
| `python3 -B -m unittest discover -s clients/python/tests -p test_surface_conformance.py` | **14/0/0，已含144，不重复相加** | 0.468233208 / conformance-subset.log |
| `python3 -B -m unittest discover -s integrations/pipe/tests` | **10/0/0** | 0.087461583 / pipe-tests.log |
| `python3 configs/check_boundaries.py` | exit0 | 0.290133083 / boundaries.log |
| `python3 -B scripts/validate_controller_regression.py` | exit0；实际30场景/78步 | 0.097503583 / controller-data.log |
| `build/schema-validation/bin/python -B scripts/validate_controller_regression_schemas.py` | exit0；实际2schema/30场景 | 0.184604917 / controller-schemas.log |
| `build/schema-validation/bin/python -B scripts/validate_surface_control_schemas.py --examples build/h/a/h10/final/surface-control-examples.json` | exit0 | 0.153991292 / contract-schemas.log |
| `build/schema-validation/bin/python -B scripts/validate_surface_conformance_reports.py` | exit0 | 0.177006542 / contract-reports.log |

四次 `swift run --build-path build/swiftpm surface-control-schema` 的无参、--examples、--hardware、--hardware --examples输出全部与原docs逐字节相同；四原stdout/stderr与same_bytes/耗时保在同final目录及commands.json，不估算。24新用例完整方法名与无移动/改名/删除/旧断言变化清单 `final/new-test-inventory.json`；方法在 `ControllerRegressionValidatorTests`，144=既有120+新24；此前H3的21新Python与1Swift名单见前节，不能遗漏或重复计数。

冻结与受测对象证据：`final/frozen-runtime-object-proof.json`核对 **123个旧跟踪文件**，仅既有CI workflow发生预期4行加法，其余全部字节相同；其中19个SDK/合同/fixture/默认发现相关保护输入全部相同，四旧软件fixture及两个硬件fixture均未动。**130个受测输入文件** = 123旧跟踪+7新文件，测试前后SHA全部相同，`tested-inputs-sha256.json` / `tested-input-stability.json`。这是不同统计口径，不混算。提交前又逐个核对与受测manifest一致；测试后只有git stage/commit，无产品或测试后改。A没有因新数据重跑/改写旧产品逻辑，未连设备。

双方546f报告由A实际独立校验：`final/bcr-independent-report-validation.log`为B17/3/10、48 assertions、1个motor分步NA；`xtouch-independent-report-validation.log`为C24/3/3、72 assertions。两者validation=pass、conformance=fail，plan_evidence_verification=supervisor_raw_required。报告路径/哈希/原host_revision见 `host-report-provenance.json`，30×2接受候选表见 `scenario-matrix-546f.md`。这不是宿主升锁后最终HEAD的冒充结果；根会在锁与最终全量后汇总。B失败T18动态display全局门禁目标无等价本机接线、T27authority→UI缺接线、T30provenance；C失败T21本机undo通用motor门禁目标缺接线、T27、T30。它们不是让数据文件过结构检查就自动变绿的行，也未本轮改产品刷绿。T07/8 raw计划多集审查与三次未发布数据修正链完整保留前述证据，旧候选不覆盖。

A提交后未自行push。根已读最终8文件、151/144/10日志和冻结证明，监督接受并实际推送83247ee；A随后再次 `git status --short`（空）+`git fetch origin`并等其完整结束，核实**HEAD=origin/main=83247ee4a70ed9e366e8653137e5f762144b294d、工作树clean**。根正在用gh核精确SHA CI，A此时没有新CI运行号/结论，不能写成CI已过；两宿主升锁尚未获准。后续由根记录精确CI与升锁放行。按根要求，此节报告事实后A停止写入，不再重复全测/改源/改fixture。


### H-A H-10 监督推送与精确 CI 补记（2026-11-16）

监督审读8文件diff、数据修正链、双方真实执行器/原始trace及最终全量后，完整fetch确认远端未前进，推main至`83247ee4a70ed9e366e8653137e5f762144b294d`。精确CI `43816966861` completed/success，Linux和macOS均success；created `2026-11-16T06:28:21Z`→updated `06:29:40Z`，整套79秒，根原件`build/h-main/ci-a-h10.json`。只有在此结论后监督才授权两宿主升锁。没有tag/Release或实机；场景报告的真实fail仍保留，不把CI/schema通过称为30场景全符合。


## J-A 起点全量与 J-2 迁移准备（2026-11-16；只读源树，未实现迁移）

开工 `git -C SurfacePlugins status --short --branch`、`git -C SurfacePlugins fetch origin`、`git -C SurfacePlugins rev-parse HEAD origin/main`：二者均 `83247ee4a70ed9e366e8653137e5f762144b294d`，工作树干净；最终复核仍干净。未修改产品、SDK、fixture、schema、测试、CI或合同，未提交或推送；未连接设备、未访问Pipe配置。当前唯一写入为本追加交接与根忽略目录中的原始证据。

完整基线命令、退出码、实际耗时及日志逐项列于 `build/j-main/a/baseline-commands.json`。所有命令退出0：

|检查|通过/失败/跳过|实际原件|
|---|---|---|
|`swift build --build-path build/swiftpm`|编译通过（非测试计数）|`baseline-swift-build.log`|
|`swift test --build-path build/swiftpm`|151/0/0；9个XCTest bundle；Swift Testing另有0用例，不重复计|`baseline-swift-test.log`、`baseline-swift-counts.json`|
|`python3 -B -m unittest discover -s clients/python/tests`|144/0/0|`baseline-python-clients.log`|
|同一目录 `-p test_surface_conformance.py`|14/0/0（是144的子集，不累加）|`baseline-python-conformance.log`|
|`python3 -B -m unittest discover -s integrations/pipe/tests`|10/0/0|`baseline-python-integration.log`|
|`python3 -B scripts/validate_controller_regression.py`|data validation pass：30场景/78步；不是宿主30格符合性成绩|`baseline-controller-validator.log`|
|`python3 -B configs/check_boundaries.py`|Boundary checks passed|`baseline-boundaries.log`|
|4次 `swift run --build-path build/swiftpm surface-control-schema`（无参数、`--examples`、`--hardware`、`--hardware --examples`）|四份生成stdout与各自docs JSON逐字节全同|`baseline-schema-{tools,examples,hardware-tools,hardware-examples}.json`及各stderr|
|既有schema venv Python运行 `validate_surface_control_schemas.py`、`validate_surface_conformance_reports.py`、`validate_controller_regression_schemas.py`|全部退出0；完整输出保留|`baseline-schema-{surface,conformance,controller}.log`|

151条Swift来自原生每bundle最终总行：Contracts10、Conformance3、SurfaceDeviceScenario2、SurfaceControlContracts42、Robot12、RemoteBinding28、ParameterOutput30、Chassis12、Agent12；不存在把多个“All tests”重复相加。原四冻结fixture与全部Swift/SDK Python源码SHA保存在 `baseline-preservation.json`，供迁移后比对。起点精确SHA已有远端CI `43816966861` success，2026-11-16T06:28:21Z→06:29:40Z，79秒；`baseline-ci.json`是本轮重新查询的原件，不把旧CI冒作尚未实施的J-2 CI。

### J-2 迁移清单与监督门槛

唯一场景文件 `fixtures/controller-regression-v1.json` SHA256仍为 `546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384`。`build/j-main/a/j2-migration-manifest.json`保存七文件的精确字节数/物理行数/SHA和24个原Python方法的完整名称：fixture、两schema、两个validator、`clients/python/tests/test_controller_regression.py`、`docs/controller-regression.md`。建议前六类按同相对路径复制到Kit，Python测试放Kit `Tests/Python/`，仅调整ROOT定位，全部24方法体/断言逐AST对应保持。源数据、两schema、stdlib validator、Draft2020-12独立验证脚本必须先逐字节核对；文档若更新归属则另保原文件hash与diff。

执行顺序：K先复制与验证；监督核哈希和24方法映射后才授权A删除原数据/验证器/原测试并移除两个CI里的重复检查；旧文档路径留明确迁移链接说明（无第二份数据或规则）。A不写Kit或宿主。源树不新增对Kit的依赖；宿主仍锁shared832的中间状态可独立编译/测试，随后按受管远端完整SHA机制锁Kit。删除原测试是原样迁移，不能减少跨仓覆盖，也不能在Kit未经核对前先删。

截至本节：J-2未实现，新增/移动/改名方法0；没有修复红绿、影子运行、宿主矩阵新结果或G-6新黄金结果可由A宣称。当前60格仍以B/C各自报告为准。

### J-6 合同变更请求草案（未批准、未实现）

已发布1.3 `SurfaceControlSession.append`把所有input/feedback写入同一有界`records`并从队首裁剪；`events`按全局sequence连续检查`event_gap`，`input_sequence`虽独立却没有独立保留队列（`Sources/SurfaceControlContracts/SurfaceControlSession.swift` 224–251；`docs/surface-control.md` 47–53、1.3节）。所以不能直接改成“反馈不裁剪输入”或静默过滤events：这会改变已发布保留/游标语义。

建议加法方向供监督裁定：保留旧session及七工具默认Schema/输出/错误完全不变；仅未来显式声明新能力（建议名`events.input_retention`，名称未定）时，增加独立输入保留接口与独立输入游标，显示流量不消耗该保留额度。新接口必须有自己的容量/缺口/epoch/未知保留规则，输入本身超量仍明确gap，不保证无限历史；旧global journal/CAS完全保留。该能力是否用新版本/单独tool描述或可选新参数，需先由监督裁定一页正式协议再实现，当前未授权实现，不能据这段草案改变1.3。替代“加大FIFO”或要求更快poll不能满足永久不挤输入的要求，故不冒作修复。

BCR按钮初查：`BCRProviderMCPAdapter/HardwareSurfaceControlAdapter.swift` 41–48实际已为非visualizationOnly按钮声明`.indicator`；`docs/PROVIDER_API.md` 131–133明确visualization-only按钮只观察ignored且无feedback。因此不能把特定实体档案无按键灯说成公共合同不支持按键灯。具体默认/候选档案为什么设置visualizationOnly仍需B对对应数据给证据，本A未读个人学习映射/改资格，未申请或实现新的档案声明。


## J-A J-2 中性场景所有权迁移提交交接（2026-11-16）

监督核K七文件复制原件后授权本任务。A先在Kit真实相对路径只读执行迁入的原测试与两validator：`python3 -B -m unittest discover -s clients/python/tests -p test_controller_regression.py -v` **24通过/0失败/0跳过**（2.463秒原unittest输出）；stdlib validator报告30场景/78步validation pass；既有schema venv Python执行迁入Draft2020-12 validator报告2schema有效、30场景。三个真实命令/退出0/耗时和日志在 `build/j-main/a/j2-migrated-copy-validation.json`、`kit-migrated-{python-tests,validator,schemas}.log`。运行时只读Kit源，没有写Kit文件或依赖其未提交产品API。

A亲自逐字节核七文件与shared83247原件全同（含整个Python测试文件，连ROOT也未改），fixture仍SHA `546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384`。`j2-test-method-mapping.json`列出24项**原类名.方法名→同类名.同方法名**、新旧完整路径及每项AST相等；当前Kit保原相对路径 `clients/python/tests/test_controller_regression.py`，所以先前建议`Tests/Python/`并未采用；此处是最终对应，不扩大覆盖或改断言。原fixture/两schema/stdlib validator/Draft validator/24方法的实现已从Surface移除，旧docs路径仅保迁移说明链接；README标两库并列和唯一归属。CI只移除两job各自的两条controller-validator命令；原Swift、其他Python/集成/schema/边界/cache命令全部保留，24迁入测试由Kit的完整检查/CI承接，无放宽/删除断言。

**单任务提交：`12ba0edbc1f2c46eea5311f9b8f982d563c55b75 refactor: move neutral controller conformance ownership to kernel`**。9文件19新增/8782删除；大删除是原样跨仓迁移而非减少规则。提交前完整status/fetch后HEAD=origin/main=83247ee、ahead/behind0/0；提交后main领先1、工作树clean，未push/未tag/未Release，等监督读diff后推送。`j2-commit-identity.json`固定本地与远端身份；推送后精确CI需监督核，**本节不提前称J-2 CI成功**。

最终全量命令/每项退出0/实际耗时都在 `final-commands.json`，日志：

|检查|最终通过/失败/跳过|原件（同目录）|
|---|---|---|
|`swift build --build-path build/swiftpm`|编译通过|`final-swift-build.log`|
|`swift test --build-path build/swiftpm`|151/0/0；9 bundle分项与起点完全同|`final-swift-test.log`、`final-swift-counts.json`|
|`python3 -B -m unittest discover -s clients/python/tests`|120/0/0；原144减迁入Kit的原24，跨仓仍120+24=144|`final-python-clients.log`|
|`python3 -B -m unittest discover -s clients/python/tests -p test_surface_conformance.py`|14/0/0（120内子集）|`final-python-conformance.log`|
|`python3 -B -m unittest discover -s integrations/pipe/tests`|10/0/0|`final-python-integration.log`|
|`python3 -B configs/check_boundaries.py`|Boundary checks passed|`final-boundaries.log`|
|原四次surface-control-schema生成|四份stdout逐字节与docs不变|`final-schema-{tools,examples,hardware-tools,hardware-examples}.json`及stderr|
|既有surface schema与conformance report两个脚本|全部退出0；保positive/negative/hardware/diagnostic结构检查|`final-schema-{surface,conformance}.log`|

`final-preservation-proof.json`逐文件确认四冻结fixture、所有Swift Sources与运行时SDK/符合性/诊断/面板Python源码相对起点SHA全部不变；`git diff --numstat -- Sources ... Package.swift 四fixture`为空；无新库依赖、无合同字段/能力/错误变化。`git diff --check`通过。此任务是所有权迁移，不是bug修复，没有伪造“旧版失败”的红灯；只读Kit原24方法实跑通过与字节/AST迁移证明是覆盖未缩的证据。

场景的完整60格、宿主影子对比、G-6三黄金由B/C与监督审查，本A不运行宿主或虚构新矩阵；A的数据验证不是设备执行。新J-6合同请求仍仅草案、监督未批准实施，发布1.3统一FIFO未改变。BCR按钮档案未改。A到此停止源码写入，等待监督推CI或具体返工；不在根仓提交。


### J 轮监督补记：最终远端 CI（2026-11-16）

监督已独立用 `gh run view` 核精确提交 `12ba0edbc1f2c46eea5311f9b8f982d563c55b75` 的 CI：[43842997727](https://github.com/NorthBoundWisdom/SurfacePlugins/actions/runs/43842997727)，macOS/Linux 均 success；created `2026-11-16T09:47:57Z` → updated `2026-11-16T09:49:06Z`，整套分别见原始时间（含排队/准备/收尾，不作冷构建豁免）。原件 `build/j-main/supervision/ci-a-j2.json`。HEAD 与 origin/main 对齐、工作树干净；无 tag/Release。最终全量与逐方法原件沿用上节，不把 CI 状态补记算作再次本地测试。

## J-MAIN 续轮 A：J-6 正式请求及真实起点（2026-11-16）

开工 status+完整 fetch 后 HEAD=origin/main=`12ba0edbc1f2c46eea5311f9b8f982d563c55b75`、工作树干净。读 J-MAIN/ARCHITECTURE/REVIEW 终审：J0–J2 接受，J3–J6 继续；输入保留此前只有未批准草案。现正式一页请求见 `reports/J_INPUT_RETENTION_REQUEST.md`：显式 `events.input_retention` / 新只读 input_events / 独立输入区与游标、旧 FIFO/CAS/错误/默认 bytes 保留、建议 opt-in contract1.5 + SDK1.5.0、cleanup 与 GUI 缺口边界。**尚未获监督裁定、未实施任何产品代码；没有提交/推送。**

本轮全部真实基线原件位于 `build/j-main-cont/a/`，`baseline-commands.json` 和 `baseline-python-commands.json` 含每条完整 argv/cwd/exit/真实耗时，`baseline-inputs.json` 为精确源码起点及 protected 跟踪文件 hash；`baseline-summary.json` 为逐测试方法计数和四冻结 fixture hash，检查后 protected 文件 changed=[]。

|真实命令（cwd SurfacePlugins；完整绝对 build path 见 ledger）|结果|真实耗时秒/原日志|
|---|---|---|
|`swift build --build-path ../build/j-main-cont/a/swiftpm`|exit0|7.934 / swift-build.log|
|`swift test --build-path ../build/j-main-cont/a/swiftpm`|151 passed、151 unique、0 failure/skip|13.904 / swift-tests.log；逐case清单 baseline-summary.json|
|`python3 -B -m unittest discover -s clients/python/tests -v`|120/0/0|2.965 / python-clients.log|
|`python3 -B -m unittest discover -s integrations/pipe/tests -v`|10/0/0|0.114 / pipe-integration.log|
|`python3 configs/check_boundaries.py`|exit0|0.589 / boundaries.log|
|原四次 `swift run … surface-control-schema` 无参/examples/hardware/hardware examples|四份 stdout 与各 docs 逐字节相同|1.249/0.839/0.818/0.829；schema-*.json/stderr|
|现有独立 jsonschema venv 执行 validate_surface_control_schemas.py / validate_surface_conformance_reports.py|均 exit0|0.154/0.181 / schema-validation.log、conformance-report-validation.log|
|`git diff --check`|exit0|0.007 / diff-check.log|

四原冻结 fixture SHA256（实际从本次 bytes 计算，不引用旧结论）：v1 `e7d1fe278026778fd1c148f8d1fcfa334cbac6a3202ec01bf52594c205d80f18`；v1.1 `e94698d0ff44125648cf541498ee88219e590ff65a7829100a31fe6f31248aec`；v1.2 `0109293e0aceff6c57d0dee271511ad2a2fc1f3f87e552b34466f93c1c0dcf34`；v1.3 `fd153591d8f4815357068b36141e9dc418f2f67f787367e3f75e945283eabb85`。没有重跑/改写宿主黄金、场景库或旧附件，没有连接真实设备/访问旧宿主/Pipe，没有根仓提交。151 是实际 passed case 的去重计数，不把各 suite 和 All tests 总行相加。前一轮迁入 Kit 的24项仍归 Kit，本次120不把它们重复加回。

## J-MAIN 续轮 A：J-6 显式输入保留/演练合同完整本地提交（2026-11-17）

监督逐条批准 `reports/J_INPUT_RETENTION_REQUEST.md` 及 owned-virtual-rehearsal 追加段后实施，完成单任务本地提交 **`de0b8a41ae481f0f34d6ab5b3f17b4337bcdf4df`**（`feat: add explicit input retention and virtual rehearsal contracts`）。提交前 status+完整fetch：origin/main仍`12ba0edbc1f2c46eea5311f9b8f982d563c55b75`，无分叉；29文件全部与受测 manifest相同后提交，当前main clean/ahead1，**未push，无本SHA远端CI结论**。未改宿主/Kit/Pipe或锁，不在根仓提交。宿主J3仍锁SP12ba，不混入本块。

### 最终行为与调用面

- `events.input_retention` 必须同时有 `input.independent_sequence`，session显式 `inputEventCapacity: N`（1…65536），两者严格对应；宿主未来显式 `--surface-input-event-capacity N` 才注册。缺省nil不创建额外历史流；新模式1.5，缺省simulation1.3/hardware1.4。独立 `SurfaceControlInputEventsTools` / `ControlInputEventsRequest` / `ControlInputEventPage` 与 `session.inputEvents(expected:afterInputSequence:limit:at:)`，**旧七工具enum/parser/descriptor文件原bytes**。新工具只读，宿主沿用认证/读权限，不消费写预算；完整expected→time→expiry→cursor顺序见正式协议。新错误仅新接口 `unsupported_input_retention/input_event_gap`。
- 同一成功append把同一不可变ControlEvent写旧FIFO与有界inputRecords；后者只是历史日志，不是参数权威。accepted、ignored、成功hold expiry全保；feedback不会消费输入区；renew/seed/read不记条。旧全局FIFO/CAS/gap保持，输入自身溢出明确gap；分页按input_sequence连续、global可跳feedback，UInt64末值与F−1边界无溢出。过期失败/两序号耗尽/缺writer不能半记或清lease；reset/硬件transition清两区/两计数/未知值，容量保留。
- 独立 `session.owned_virtual_rehearsal` 仅hardware；可不启用retention而单独宣告1.5，不增加写工具/显示词汇。共享只能声明，**不能证明端点所有权**；专用profileID、持续log `owned_virtual_rehearsal=true/physical_evidence=false`、只create+connect自有ref/零枚举/不能切真端点由B/C后续实现和验证。SDK1.5的硬件分支按source守门，1.5的input/renew/reset仍分别本地拒绝permission_denied/unsupported_hold/unsupported_tool，Swift可信实体入口才可记输入，link必需；没有电机/PC新词汇。
- SDK升级1.5.0，显式 `InputEventCursor` 才读新流；整页完整验证后才提交游标/CAS，坏第二条不会留下第一条；保留调用方新CAS、不把历史页高水位回退，不重试/重建/fallback。原 `EventCursor/BinaryRoleCursor/CommandCursor` 类AST完整相同，旧全局superseded规则不变。新SDK接受旧1.0–1.4并补1.5来源/能力组合；hardware仍需accepted_sources显式启用。诊断仅rehearsal capture/report加标记，offline拒缺失/篡改且physical_qualification=false；普通模式不加rehearsal字段。SDK1.5独立diagnostic schema，旧1.4 schema原bytes，当前离线工具仍可验真实旧SDK1.4生成的capture。
- `surface_panel_demo` 清除失败此前已caller可见，没有伪造产品修复。新增真实CLI子进程经回环HTTP代理实测两分支：清除遭permission拒绝；清除在upstream真实成功后下游TCP回复被丢。两者caller JSON cleanup_failed=1、exit1、仅一次清除请求、不重发现/重放、不输出凭据，输入状态始终空。两可选通用CLI参数 `--provider-id/--provider-header` 仅转给既有Client身份pin，双协议无宿主默认；GUI入口/权限壳仍由B/C做，未把旧业务工具当合同绕过。

### 真实红绿、保留覆盖、源码身份

原件统一 `build/j-main-cont/a/`。`retention-old-red-swift.log/json` 在12ba真实运行新增Activation方法，**1测试/2失败**（cap为invalid_profile、发现实际1.3而期望1.5），非缺符号编译假红；修后新Swift11项全绿。`provider-flags-old-red.log/json` 在未改12ba CLI上真实1测试1失败（返回2而要求0），新flags后绿。第一次provider定向命令是test导入路径错误，保留 `provider-flags-harness-import-failure.*`，纠正测试路径后才有上述产品缺口红，不混记。新游标预审发现list型origin/disposition漏出TypeError，`retention-malformed-type-red.*`真实2错误；补类型门后完整Python绿。`retention-python-first.*`保留新实现初次漏注册hardware cap的5错误，修补registered词表后绿，无重试刷绿。

版本断言没有改数字掩盖：12ba完整945行SDK原件存 `clients/python/tests/fixtures/sdk_1_4_0.py`，SHA256 **`13ef593f197a9036b6012e2796d213e1061605f211d2759c8bde3dd93d8dfc80`**，逐字节同原Git blob，不进运行时包。原 `test_surface_control.py:ClientTests.test_version` 方法体AST原样移至 `test_legacy_sdk.py:LegacyClientTests.test_version`，作用域加载该1.4原件；新方法明确断言当前1.5并测原件拒1.5。`test-preservation-map.json`列全部**108个原Python test方法定义**的旧→新路径/类/方法及AST相同，其中仅此1项移动；原矩阵mix-in在运行时展开，所以原总数是120而不是108。旧1.0–1.3 matrix及1.4 hardware断言全部保留；matrix仅docstring去过时SDK版本。新增运行时17项，最终137=120+17；没有删/放宽/skip旧断言。新Swift11项逐方法名见 `final-preservation-summary.json`，原151项全部仍在并通过。

### 最终完整验证（实际输出，不沿用旧结论）

`final-native-ledger.json`、`final-v2-ledger.json`含完整argv/cwd/退出码/真实耗时。末次SDK类型门后Python/Pipe/边界/两个依赖SDK的schema检查重跑；Swift源与Tests相对原native final逐文件hash全同，未重复编译不相关Swift。

|命令（cwd SurfacePlugins；绝对路径/完整argv见ledger）|最终结果|真实耗时秒/日志|
|---|---|---|
|`swift build --build-path …/build/j-main-cont/a/swiftpm`|exit0|2.054 / final-swift-build.log|
|`swift test --build-path …/build/j-main-cont/a/swiftpm`|**162 passed/162 unique/0fail/0skip**，151旧+11新|7.848 / final-swift-tests.log|
|`python3 -B -m unittest discover -s clients/python/tests -v`|**137/0/0**|4.005 / final-v2-python-clients.log|
|`python3 -B -m unittest discover -s integrations/pipe/tests -v`|**10/0/0**|0.140 / final-v2-pipe.log|
|`python3 configs/check_boundaries.py`|exit0|0.879 / final-v2-boundaries.log|
|四次原surface-control-schema生成（缺省/examples/hardware/hardware examples）|四stdout逐字节同原docs|1.154/1.020/1.033/1.054 / final-schema-*|
|既有validate_surface_control_schemas.py|exit0|0.168 / final-schema-existing.log|
|validate_surface_conformance_reports.py|正负/硬件报告+当前SDK1.5capture+冻结SDK1.4真实capture原schema均pass|0.263 / final-v2-report-schema.log|
|新validate_surface_input_retention.py|4显式生成文件字节同、7 typed pages、正负rehearsal schema全pass|2.917 / final-v2-retention-schema.log|
|`git diff --check`|exit0|0.012 / final-v2-diff-check.log|

第一次schema复核误把venv python symlink resolve成全局解释器，出现jsonschema未安装，保 `schema-first-commands.json`/日志；改为原venv完整路径后才取得schema绿灯，没有改断言/全局环境。CI原两job每job仅加一行新validator，不删原检查；**尚无本地Linux或本SHA远端CI成绩**，后续监督审准push后核精确SHA整套≤300s。

`final-inputs-before-tests-v2.json`保存139个受测跟踪/待跟踪输入的SHA/长度，`staged-manifest-proof.json`证29个staged文件逐字节同受测输入，`final-preservation-summary.json`记录检查后changed=[]、Swift受测身份、原三cursor AST、旧对象哈希及162/137名单。四冻结fixture、原四静态JSON、原scenario/conformance/diagnostic schema、旧SurfaceControlTools.swift全部与12ba原bytes相同（每件hash在summary），此前发布附件/tag/Release完全未动。没有新设备资格或真实端点/机构验证；本块只完成共享合同/SDK/工具证据，GUI与Releaseowned-virtual宿主行为待B/C后续采用。不把本地全绿称为新交付或远端CI签收；等待监督审commit后推送。

## J-MAIN 续轮 A：J6 集中返工1—诊断 Schema URI 隔离（2026-11-17）

监督审de0b8a4后指出新SDK1.5 diagnostic schema沿用了冻结旧URI，会在同registry覆盖旧resource。已完成独立本地修复提交 **`5ffbac79699505a76298172e8e6f28f7de3df88b`**（`fix(schema): isolate diagnostic SDK schema resource identities`），parent为de0b8a4，**不amend、不push**。提交前完整status+fetch：HEAD de0、origin12ba，main ahead1，无远端前进；仅stage并提交2文件，当前main clean/ahead2，无本SHA远端CI成绩。

仅新 `docs/surface-control-diagnostic-capture-v1.5.schema.json` 的 `$id` 从旧 `urn:surface-control:diagnostic-capture:1` 改为唯一 **`urn:surface-control:diagnostic-capture:1:sdk:1.5.0`**；instance schema_version仍1、其余内容全同。冻结旧schema与其URI逐字节不动。另一文件只加强既有开发validator `scripts/validate_surface_conformance_reports.py`：真实referencing.Registry同时注册旧+新resource，先断言旧URI仍指旧内容，再以 `$ref` 对两个真实SDK分别生成的capture按正确URI校验；交叉版本必须失败；故意把新resource重新放入旧URI的负控必须覆盖旧内容且拒绝真正SDK1.4 capture。没有新增产品依赖，referencing是既有jsonschema开发环境依赖，运行时SDK/Swift代码与全部测试源对de0完整字节未变。

**真实红→绿**原件在 `build/j-main-cont/a/schema-identity/`：`collision-red.log/json` 在修改URI前、同一新增注册断言下真实exit1，错误明确 `SDK1.5 schema overwrote frozen SDK1.4 resource URI`，含完整argv/退出/耗时/脚本与两schema SHA；不是只检查字符串不等。改新URI后同一validator exit0，日志输出两个共存URI、真实旧/当前capture正确解析及故意碰撞拒绝旧capture。递归检查docs下全部JSON内 `$id`，现在只有旧scenario、旧diagnostic、新diagnostic三个唯一值；新增四份input-retention工具/示例无$id，没有其他新增ID碰撞，也没有为消差改旧ID。库存与每件hash见 `schema-id-audit-and-tested-inputs.json`。

|真实复核命令（完整argv/cwd在commands.json）|结果|实际耗时秒/日志|
|---|---|---|
|现有venv Python `validate_surface_conformance_reports.py`|exit0；正负/硬件报告、SDK1.4/1.5捕获、双resource按URI解析及碰撞负控全过|0.197 / registry-and-original-report-schema.log|
|现有venv Python `validate_surface_input_retention.py --build-path …/build/j-main-cont/a/swiftpm`|exit0；4显式文件/7typedpages/rehearsal正负schema|2.701 / new-schema.log|
|现有venv Python `validate_surface_control_schemas.py --examples …/final-schema-examples.json`|exit0；旧schema/fixture校验保留|0.152 / old-schema.log|
|`python3 -B -m unittest discover -s clients/python/tests -v`|**137/0/0**|4.137 / python-complete.log|
|`git diff --check`|exit0|0.030 / diff-check.log|

`final-proof.json`更新精确HEAD、clean、检查后changed=[]、旧默认四JSON/四fixtures/旧scenario+conformance+diagnostic schema/旧SurfaceControlTools.swift原SHA逐件全同；对12ba的108个原测试方法AST映射重新核对全部相同，完整旧SDK原件SHA仍`13ef593f197a9036b6012e2796d213e1061605f211d2759c8bde3dd93d8dfc80`。Swift所有Sources/Tests及Python运行时/测试blob相对de0无变化，所以按监督要求没有无因重跑Swift/Pipe全量；前一块162/137/10原件仍在，不能把旧native结果说成新SHA远端CI。新commit仍须监督审查推后核精确SHA整套CI≤300s。未碰hosts/Kit/Pipe/锁/原附件/tag/Release、未连接MIDI或实机、未在根提交。

## J-MAIN 续轮 A：监督复审通过、共享推送与精确 CI 收口（2026-11-17）

监督已审de0的双日志/独立parser、InputEventCursor整页提交及hardware1.5 source门禁、旧三cursor/SDK原版本断言迁移与caller证据，并集中指出新diagnostic `$id` 误复用旧URI；返工5ff将**仅新URI**隔离后，监督复审真实registry旧/新resource并存、按各自$id校验与交叉拒绝/碰撞负控通过，准正常推送。原de0与返修5ff两个完整对象均保留，未amend/改写历史。

A再次status+完整fetch确认 HEAD=`5ffbac79699505a76298172e8e6f28f7de3df88b`、origin12ba、clean/ahead2，正常 `git push origin main` 成功（12ba→5ff）。推后仅本次push触发，未rerun：精确 [CI run43912111727](https://github.com/NorthBoundWisdom/SurfacePlugins/actions/runs/43912111727) **completed/success**，headSha精确5ff，**macos、linux均success**。created `2026-11-16T16:51:34Z` → updated `16:52:52Z`，整套实测 **78秒≤300秒**，没有剔除排队或cache时间。完整gh JSON/job步骤/真实时刻、摘要与下载原日志分别保 `build/j-main-cont/a/ci-5ffbac7.json`、`ci-5ffbac7-summary.json`、`ci-5ffbac7.log`。两job原全套build/Swift/Python/Pipe、原四默认生成器diff、旧schema/report validator、新retention validator及boundary全部完成，不靠删/放宽断言。此时才具备本共享精确SHA的Linux与macOS CI成绩；此前“未push/尚无CI”记载保留为当时事实。

最后再次fetch确认 **HEAD=origin/main=5ffbac79699505a76298172e8e6f28f7de3df88b、工作树clean**，本块产品冻结。原默认四生成JSON/四软件fixture/旧tool及旧schema字节证据与108原test方法AST映射均见前两节及final proof；URI误碰撞的真实红和修复负控在schema-identity目录完整保留，没有覆盖旧证据或旧resource。原SDK1.4测试原件945行/47384字节、SHA13ef593f…仍逐字节完整；当前SDK1.5及新schema只在新交付件采用时打包，不改旧ZIP/附件。J3宿主仍维持SP12ba，**A未升任何宿主或Kit锁**，J6何时升锁由监督另放；远端可取到5ff不表示宿主已采用或新交付已做。无tag/Release/实机/实体资格，不改Pipe。本A到此结束本块产品写入并交还slot；后续仅按监督具体返工任务继续。

## J-MAIN 续轮 A：只读宿主J6接入设计（2026-11-17）

按监督另行委派，只读已推B `36692f1422b0c3952f9048847a0bafd65421bc72` / C `5593d7b448fb2c33ddb586badceb499a79a261d9` Git对象，交付 `reports/J6_HOST_INTEGRATION_DESIGN.md`。两树J3 WIP仅看status，没有以WIP替代已推事实、没有编辑/运行hosts/Kit/Pipe/GUI/服务/MIDI/测试；共享SP5ff产品保持冻结。只读源快照逐件SHA/行数在 `build/j-main-cont/a/host-design/manifest.json`。

设计列独立Release owned-ref factory与现有全局枚举接缝、retention参数/所有重建与role whitelist、新GUI默认关闭/永久Mock-only门禁、真实provider/header/FD/ready、SDK1.5与双diagnostic schema打包/版本硬断言迁移。B生产adapter已引用GUI同SurfaceSession，可复用；C standalone simulator另建session/mock且有standalone-only touchHold语义，不能直接挂GUI，需canonical port与不虚报hold的GUI自有profile。文字扫描在当前已推scope未找到活跃错误v3 help，旧迁移说明/候选未资格事实不应强改。此稿只是具体实施接缝/验收清单，不宣称任何宿主J6已完成或实测成立。J3仍SP12ba，后续升锁/实现由监督另放。

## J-MAIN 续轮 A：GUI private profile 一页正式请求（2026-11-17）

按监督要求读B `build/j-main-cont/b/j6-gui/PLAN.md`（基线3b57/SP5ff/Kit545），新增 **`reports/J_GUI_PROFILE_REQUEST.md`**，交监督裁定，尚未批准B实施。建议 `bcr2000.gui.virtual/version1/x.bcr.gui_virtual` 作为新opt-in simulation宿主档案，使用既有x.*扩展和profile独立版本规则；无N合同1.3、显式N才既有retention1.5/第8read，不用hardware-only owned_virtual_rehearsal，不新增共享语义/字段/工具/SDK或Schema代码。请求明确profile首版两组合、后续版本/epoch纪律与cap非权限/零MIDI证明，GUI canonical owner/最小display scope/底层禁真实factory仍由B实测，C名称待自己的方案。

纯SDK/Schema针对性4/0/0（unittest实际0.024s，完整命令wall耗时见command.json），证据 `build/j-main-cont/a/gui-profile-request/`：源从精确SP5ff Git对象导出、source-manifest含SHA/长度及B PLAN hash；check脚本SHA/完整argv/exit与四测试输出保留。真实接受新ID/version/private cap的1.3与已有N1.5组合；错ID/版本allowlist拒绝；private cap不会默开retention；simulation冒加hardware-only cap拒绝。样本controls为既有typed example，仅证明共享形状支持，不冒称B最终GUI profile/owner/Release门禁。所有产品/宿主/共享源码/锁未写，未跑GUI/宿主/MIDI/网络或全量，SP HEAD=origin5ff、clean。本请求等监督裁定，不push/不提交根文档仓库。

## J-MAIN 续轮 A：C GUI初始profile独立正式请求（2026-11-17）

按监督新任务，只读C已推固定对象 `eca6f3bb1f5c04018e319691b67640340d379345` 与SP5ff，向 `reports/J_GUI_PROFILE_REQUEST.md` **末追加独立“C GUI初始profile请求”**；未改旧B段/监督裁定。建议`xtouch.compact.gui.virtual/version1/x.xtouch.gui_virtual`、source simulation；无N1.3、显式已有retention N才1.5，profile/epoch不由minor或mapping hash代替，hardware-only owned cap不可贴GUI。共享x.*、profile schema/SDK已有机制足够，暂不申请新generic字段/工具/SDK或共享代码。明确C未交完整GUIplan、不批准实现/硬件输出；canonical ConsoleModel/session/mock唯一，独立CompactSurfaceSimulator及其momentary-touch/hold不可照搬，C需证明实际GUI层/手势/灯环/按钮/未知与最小display凭据、beforefactory永久Mock-only门禁。

验证仅1条纯SDK/Schema命令、4测试/0fail/0error/0skip，unittest实际0.023s；从精确SP5ff Git对象加载SDK1.5/Schema，示意3控制无hold profile两组合接受，caller错ID/版本与私有cap误用/硬件cap误用负例拒绝。完整argv/wall/exit、源码/脚本hash与C固定Git引用hash位于 `build/j-main-cont/a/c-gui-profile-request/{command.json,shared-source-manifest.json,host-source-manifest.json,check.log,results.json}`；不把示意样本称为C最终GUIprofile/事件/安全证明。C工作树J4 WIP只看status，未读作依据/未写入；未启动GUI/MIDI/宿主/网络/host测试/全量，SP产品继续5ff冻结、未升锁、不在根提交。请求待root裁定，之后释放slot。

## J-MAIN 续轮 A：J6文字残留/按键灯原因独立只读收口（2026-11-17）

新增只追加报告 `reports/J6_TEXT_AND_PROFILE_REVIEW.md`，固定读B3b57/Ceca6/SP5ff Git对象，40 blob hash/完整git-show argv与最终字面v3扫描原件在 `build/j-main-cont/a/text-profile-review/`。未改host J4 WIP/共享产品/锁、未读用户硬件配置/学习map、专门硬件验收文档/冻结资产或旧检出；未运行GUI/MIDI/服务/host tests/全量。初次word-boundary查询漏匹配已知迁移注释，已保初始日志并用实际字面grep确认：B仅HardwareMap49迁移注释，C无活跃命中；没有错误v3 help可造修改。

确证活跃文档残留：B SURFACE_SIMULATION206/315仍SDK1.3ZIP而当前packageSDK1.5，308成员说明漏诊断/面板；C SURFACE_SIMULATOR375对当前锁定SDK与wire1.3混称，建议精确措辞。候选unverified/software-ready≠实体资格、真实协议地址表/历史迁移保留；GUI“未开放shared endpoint”在固定基线当下仍真，只在实际GUI J6完成后补显式例外。

按键灯正式一页判断建议**无需新共享合同/字段/cap，维持当前默认及资格状态**：现有indicator、CC/Note编码、Mock渲染都支持；hardware builder只按实际learnedMap条目，visualization-only则无feedbackKinds，非visual按钮既有代码可声明indicator。默认map空、BCL新读/preview保visualization-only、enable功能默认关闭，是静态原因；代码条件不是qualification database，未读实际map所以不冒称当前设备每项已核。现有readiness原因和hardware_qualified=false、候选缺preset/edge/LED/在场整链证据已够解释；建议B活跃README/API公开原因，不改map/资格/预设/Provider1.0/旧Schema，不为收尾加发送。报告给B/C后续完整文档/GUI组最小位置与建议，等待监督采用；本A结束释放slot。

## J-MAIN 续轮 A：J8交付行为清单只读准备（2026-11-17）

新增只追加 `reports/J_CONT_DELIVERY_CHANGES.md`，固定SP5ff、B800010bd0fbe023b27155d3d6ba151a9c2ee8c19、Ceca6f3bb1f5c04018e319691b67640340d379345；对F/H/J2全部基点实查祖先关系并保存逐SHA标题/路径，续轮B7提交/C13提交。40个新固定源blob hash/行数/完整read argv和累计log在 `build/j-main-cont/a/delivery-changes/`，沿用原text-profile-review40pinned静态原因，不混scope或称测试重跑。外窗口GUI/protocol/flags/库/macros/arm/capture/打包/history/scenes/color等仍纳入F/H→J2旧完整清单；另实际核C F对象已含undo/redo/scenes，不重复当续轮新增。Git不证明物理电脑来源，本清单不按作者/机器排除已进main的任何提交。

新清单独立列B366/Ca532连接publication安全修复（真实行为变化）、J3双host实际Kit采用、B800实际J4 plan/preflight/receipt而scheduler仍native、Ceca尚无J4cut、显式retention1.5/只读新tool/SDK1.5与默认1.3/1.4、Release owned refs/非实体标识/有界入口/typed与receipt归属/清理口径。两host真实锁不同：B800 Kit49ad、Ceca Kit545，均SP5ff；不把后续Kit260/8c绿说成两host都采用。**B800精确CI585秒failure仍阻塞，未称可交付**；GUI两边未完成，留待真实SHA补全。旧fixtures/default字节、C8c75固定编码与静态键序区别、显式fixture配额、平台/Release/实体范围及真实证据路径都注明。

未运行测试/构建/产品/GUI/MIDI/Pipe，未改任何产品/锁/SDK/CI/INDEX/ARCH/TODO/旧报告或旧交付；未读用户硬件配置或旧Documents检出。只写本新追加文档/本A交接与ignored证据，未在根提交。交root供最终J8审查/通知复用，不构成新方案或签收。
