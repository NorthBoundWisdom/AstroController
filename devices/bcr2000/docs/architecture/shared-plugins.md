# 共享插件与 BCR 兼容边界

更新：2026-12-11。BCR 已在 `AstroController` 单仓内直接引用同仓 `../../packages/` 下的共享包（`SurfacePlugins`、`ControlSurfaceKit`、`ConsoleCoreMIDI`、`ConsoleAppKit`），Agent、机器人、底盘、输出安全门与示例数据均使用共享核心，`surface_` 合同与 Provider 1.0 兼容层同时保留。

## 依赖与本地构建

在单仓结构中，[Package.swift](../../Package.swift) 直接通过相对路径引用 `../../packages/`，不再使用跨仓 `*.lock.json` 或拉锁脚本；由根目录 `configs/check_boundaries.py` 与本目录 `configs/check_domain_boundaries.py` 强制校验依赖边界：

```bash
# 从单仓根目录运行
python3 -B configs/check_boundaries.py
python3 -B configs/workflow.py check bcr2000

# 或在 devices/bcr2000/ 内运行
python3 -B configs/setup_local_project.py
swift test --scratch-path build/swiftpm
python3 -B configs/check_domain_boundaries.py
python3 -B configs/macos_workflow.py build
```

FreeCM 不是构建或测试的必经入口；`configs/validate_repo_commands.py` 委托至根目录唯一一份 `configs/_vendor/freecm/` 执行校验。发布标签与实机验收仍由用户单独决定。
锁定commit不依赖标签是否存在，不提交虚构的 `Package.resolved`。

## 归属与运行

| 模块 | 职责 |
| --- | --- |
| `SurfacePluginContracts` | Foundation-only 的参数/动作/指示合同、命名空间、来源、注入时间及结构化错误 |
| `AgentPlugin` | 唯一的七态转换规则与 Mock 时间线，`Sendable` 值类型、同步确定输入 |
| `SimulationContracts` / `RobotPlugin` / `ChassisPlugin` | 共享控制权与状态合同、参考关节链和 Ackermann 模型；应用层直接使用共享类型并映射 Provider 错误 |
| `BCRPluginRuntime` | 每宿主唯一RemoteRegistry/epoch/单调clock；事务安装、typed value+event原子提交；无domain switch |
| `BCRPluginHost` | Mock Agent adapter/驱动，GUI注入共同owner；逐事件发布旧快照，不持第二份插件 |
| `BCRConfigurationAdapter` | 旧 target 到中性动作/指示 ID 的翻译、设备七位值映射、旧反馈 API 兼容扩展 |
| `BCRSurfaceDomain` | 控制台引擎、MIDI/学习/反馈管线；按 `IndicatorID` 存反馈，不解释 Agent 命名空间/状态 |
| `ParameterOutputPlugin` / `ExampleParameterSets` | 唯一安全门、OSC/JSON链路核心及示例参数数据；旧Date/默认地址/本地化/布局留宿主薄适配 |
| `BCRPersistenceAdapter` | 保留旧 Agent 槽位档案的编码与解码 |
| App / Codex adapter | 后端进程、真实审批、凭据、UI 与协议生命周期 |

注册先校验整个批次的 ID、合同版本和声明命名，再启动候选值，全部成功才生效。失败无半注册残留。
Mock 的阶段与进度保持原值；主线程阻塞后的时间推进按单调注入时钟追赶，依次发布全部到期阶段，
包括同一时刻的 0.58 prepare 与 0.60 waiting。时钟不由窗口刷新驱动。
设备来源仍可批准 Mock；真实 Codex 的设备来源只提示到 Agent 页查看批准，不改变真实审批。
显式中断/拒绝使用共享 typed `interrupt`，只取消指定槽位且不会把 waiting 误批准。

## 旧源码与磁盘兼容

调用方直接导入所属模块。`BCRConfigurationAdapter` 将共享 Agent 状态投影为界面所用的 `AgentSlotPresentation`，持久化适配器负责旧档案字段。
设备反馈 `feedbackValue` 兼容属性在配置适配器扩展中，映射为 idle 0、queued 40、running 127、waitingApproval 96、completed 72、interrupted 20、error 8。

父工作区 D8 明确允许保留旧 `ControlTarget.agentPrimaryAction`、`SurfaceEffect.triggerAgent`、
`onTriggerAgent` 和未注入绑定时的旧 fallback，以保留旧枚举构造与 pattern matching。
GUI 与无界面服务都注入 `AgentBindingTranslation.bindings`，生产引擎主路径只返回 `triggerAction`；
旧 `setAgentFeedback` / `agentFeedback` 是适配器扩展，实际存储始终为中性指示 ID。

新增 `SurfaceEffect.triggerAction` 后，外部无 default 穷举全部旧 case 的 switch 必须处理新 case。
因此这里不承诺所有消费者源码零修改；承诺保留旧成员构造、模式匹配和方法行为。
未添加新的持久化 target case，旧 `agentPrimaryAction` JSON、配置版本、保护标记及 Provider 1.0 Schema 保持原样。

`AgentSlotID(_:)` 是旧非 throw 构造，保留 raw 值并不再 precondition 崩溃。
新调用用 `try AgentSlotID(validating:)`；解码、配置校验及插件绑定边界拒绝越界。
插件自身的槽位数量可配置，BCR 兼容表仍为 1…8。

机器人/底盘的旧Proof/Grant/Metadata/Source及状态DTO直接alias共享合同，JSON字段不变。
模拟计算由共享插件执行。宿主每实例注入UUID命名空间，
每次grant注入新的opaque UUID token；token不进入快照。generation现在是命名空间加本地代次的opaque字符串，
消费方不得依赖旧UUID外形。共享reasonKey经完整映射恢复旧ProviderDomainError的code/message。
插件停止后，typed 写入由 acceptsWrites 检查拒绝，
advanceSimulation仍可完成制动且不会复活；受控motion-stop与生命周期stop保持不同语义。

输出迁移保留旧Date API和包格式；共享核心只接注入秒数，不读系统时钟。JSONValue和ParameterID直接alias同形共享基础类型，
旧单字符串ID/构造/排序/JSON helpers保持。参数失败诊断用core的parameterID还原原文，不复制校验；
JSON session UUID与OSC默认/bcr地址仍由宿主注入。示例九个参数的范围/默认值/名称/显式保护标志保持，布局不进共享数据。
更保守的有意变化：心跳间隔一旦越过期限，即使新心跳先于下一次evaluate到达，也必须真实关闭/开启使能后才恢复；
回退或非有限心跳时间会给可见clockError并保持关闭。

## 权限与输出精度

统一工具、权限、游标与时间域详见 [共享远程工具](../interfaces/shared-mcp-tools.md)。


输出精度：仅OSC使用float32。首次/重武装actual必须精确Float可表示，否则invalidActual+参数诊断，禁止epsilon放宽或改写actual；
JSON/WebSocket/rosbridge保留Double。生产OSC/WS/rosbridge在实际IO接收处采monotonic时间，经有界缓冲原样交MainActor；Controller只消费Mono通道，保持排队age。
生产ping cadence与RTT也全为Mono，不受墙钟跳变；Date仅legacy facade/审计兼容，旧Date-only夹具仍走原投影。坏clock下普通写失败，安全撤权/fault使用最后可信时间并记录诊断。


## Controller value contract dependency

`ControlSurfaceKit` is an independent, managed HTTPS/full-SHA dependency, not a second SurfacePlugins
parameter/plugin/session authority. `configs/control_surface_kit_dependency.py ensure|verify|update` uses
the same stdlib/Git engine as SurfacePlugins with separate ownership marker, cache, lock and source variables.
`CONTROL_SURFACE_KIT_SOURCE` (or its acquisition-only `_PATH` alias) never changes the compilation directory.
Both manifest checks are read-only; workflow/setup/package commands materialize committed objects first.
Push order is SurfacePlugins → ControlSurfaceKit → host. See [the complete adapter map](control-surface-kit.md).
