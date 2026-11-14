# AstroController 三仓审查 TODO（2026-11-12）

> 状态：此审查所有P1/P2/P3已关闭，原文和整改证据保留供追溯。后继开发见 [根目录TODO](../TODO.md)，不要从下面历史问题重新启动整改。
审查方式：只读代码和架构，未运行任何测试或构建。三仓 `main` 均干净，审查范围为本地 `main` 相对远端的全部改动：

| 仓库 | 范围 | 规模 |
| --- | --- | --- |
| SurfacePlugins | `09191a9..649a706`（17 提交） | 48 文件 +4508 |
| BCR2000Dev | `25cbf57..19455b4`（8 提交） | 69 文件 +3967 / −1665 |
| XTouchCompactDev | `6cf23c1..0b40a25`（9 提交） | 43 文件 +2289 / −227 |

两宿主的 `configs/surface_plugins.lock.json` 都锁 `649a7066…`，`surface_plugins_dependency.py` 两份逐字相同。

## 总体结论

整体架构和设计基线一致：共享包只依赖 Foundation，插件是注入时间的同步值类型，没有回调或定时器；每个宿主只有一个 registry 和一个 journal；两宿主的 Agent 都用 `.localOrigins`；remote 工具的授权完全由宿主注入（control token、`permitsOutputEnable: false`）。安全门（`MotionSafetyGate`）逐条读过，没有发现失效时放行（fail-open）的路径：未连接、心跳、实际值新鲜度、软限位、off/on 重武装、Float32 首帧，以及时钟非有限或回退时，都会停帧。依赖物化脚本做到了锁定 revision、ownership marker、dirty 拒绝、原子 rename 和 flock，没有发现问题。

下面这些问题以前的 `reports/REVIEW.md` 都没有覆盖。P1 会让 M3 的事件接口在实际运行时基本不可用，建议在发布（D6/U1）之前处理。

---

## P1（建议发布前修改）

### P1-1 共享事件 journal 被周期性记账事件刷满，`surface_events` 实际不可用

**位置**
- SurfacePlugins
  - `Sources/RemoteToolContracts/RemoteContracts.swift:135`：`replace` 每次都必须带一个事件写进 journal。
  - `EventJournal.swift:22`：容量默认是 256。
  - `Sources/SimulationContracts/DeviceControl.swift:117`：`advance` 不管设备是否初始化、是否在运动，都会递增 revision。
  - `Sources/RobotPlugin/RobotPlugin.swift:63`（Chassis 相同）：只要 revision 变了就发出 `*.simulation.updated` 事件，所以空闲设备每次 `.advance` 也会让 `RemoteRegistry.handle` 写一条 journal。
- BCR2000Dev
  - `Sources/BCRProviderApplication/ProviderApplication.swift:119,133`：realtime 时钟每 20 ms 推进一步，每一步都调用 `runtime.replace(... "host.robot.advance" / "host.chassis.advance")`。
  - `Sources/BCRAgentConsole/OutputController.swift:318`：输出运行时，每 20 ms tick 写一条 `host.output.evaluate`。
  - 同文件 `:131` 每个心跳写一条，`:279` 每批实际值写一条。
- XTouchCompactDev
  - `Sources/XTouchCompactCore/PluginHost.swift:88`：每 250 ms 推进时，robot 和 chassis 各写一条 `surface.state.updated`。
  - `Sources/XTouchCompactApp/ExternalServices.swift:167`：`output.evaluated`。
  - `ConsoleModel.swift:378,394`：实际值和心跳。

**失败情形**
- BCR 无界面 Provider 打开 robot 和 chassis（realtime）时，即使两台设备都没初始化，也有约 100 条/秒的 advance 事件，256 条容量只能保留约 2.5 秒。
- GUI 输出运行时至少 50 条/秒，再加上心跳和实际值。
- 远程客户端如果轮询间隔超过约 2 秒，几乎每次都拿到 `gap=true`，只能重新取快照；Agent 状态、命令、故障等有意义的事件几秒内就被挤出。R2-10 修好的分页语义在实际运行中用不上。
- XTouch 用 `--robot-plugin --chassis-plugin` 启动后，即使空闲也有约 8 条/秒，保留时间约 30 秒。
- 每 20 ms 一次 `replace` 还会带来这些开销：复制 registry 值、对事件做一次 JSON 编码、广播给所有 observer。

**要求的改法**（新增 API 需要按合同变更流程交给开发者 A）
1. 在共享合同里提供“提交 binding 但不写 journal”的途径，例如 `replace(_:at:event: PluginEvent?)` 或单独的 `commit`。也可以规定只有可观察状态变化时才写 journal。
2. Robot/Chassis 插件只在可观察状态变化时发事件：phase、`motion_active`、control 字段、fault，或者处于运动中（运动中推进的事件是 R2-07 的要求，需要保留）。空闲推进不发事件。`revision`/`sequence` 的语义不要改，Provider 1.0 依赖它。
3. 宿主侧：output 只在 status、reason 或 limited 变化时写 journal；心跳和实际值的记账不写；BCR 的 advance 路由改走不写 journal 的提交。
4. 补回归测试：
   - 空闲 robot 推进 N 次，journal 不增加；
   - 输出处于 ready 稳态，journal 不增加；
   - 运动中、故障、命令仍然各有事件。
5. 改完后重新评估 256 这个容量，在 `docs/remote-tools.md` 里写明预期事件速率。

---

## P2（建议修改）

### P2-1 同一组共享工具，在两个宿主上的授权语义不一致（XTouch 偏宽）

- BCR `Sources/BCRProviderMCPAdapter/ProviderMCPModule.swift:18-19`：
  - `surface_*_advance` 只在 `manual` 时钟下、且具备 `simulationControl` 时允许；
  - `surface_*_reset` 需要 `simulationControl`；
  - 所有写都要过 `consumeWrites` 限速。
- XTouch `Sources/XTouchCompactApp/ExternalServices.swift:56`：所有 mutation 只检查 `mcpWritesAllowed` 一个开关。
- 失败情形：XTouch 宿主始终用 realtime 自动推进（250 ms）。远程客户端可以在这之上反复调用 `surface_robot_advance`，每次 0.1 秒、次数不限，把模拟时间快进。结果是控制租约（包括别的 owner 的）提前过期、运动提前完成；`reset` 也只需要写开关。M3 的工具名一致，但语义不一致。
- 改法：XTouch 在宿主驱动时钟时拒绝 `surface_robot_advance` 和 `surface_chassis_advance`（返回 `permissionDenied`），并补测试。如果有意保持不同，就写进两边的 `SHARED_REMOTE*.md`，并由监督窗口记为决定。

### P2-2 时钟大间隔：两宿主对同一插件的处理不一致，插件内部追帧没有上限

- BCR `ProviderApplication.swift:177`：间隔超过 2 秒时注入 `host_clock_gap` 故障并撤权。
- XTouch 走插件的 `.advance`（`SurfacePlugins/Sources/RobotPlugin/RobotPlugin.swift:43-49`、`ChassisPlugin.swift:43-49`）。任何间隔都按 0.1 秒一步同步补完，没有上限。
- 失败情形：主线程长时间停顿（App Nap、调试暂停或卡顿）之后：
  - XTouch 的模拟运动会一次跳到终点，并且在主线程上同步执行大量步；
  - BCR 遇到同样情形会故障撤权。

  同一个插件在两边的安全语义不同。
- 改法：二选一。
  - 把“最大追帧间隔”做成插件配置，超出时 fault 或 revoke，两宿主使用相同阈值；
  - 或者 XTouch 在宿主层照搬 BCR 的 2 秒间隔策略。

  无论选哪种都要补测试。

### P2-3 两宿主的默认 `instance_id` 不同

- BCR：`agent.mock`、`robot.reference`、`chassis.reference`、`output.parameters`。
- XTouch：`agent`、`robot`、`chassis`、`output`。
- 失败情形：远程脚本如果写死 `instance_id`，换个宿主就失败（返回 `unsupported`）。M3 的“同一组工具”只在工具名层面成立。
- 改法（发布前改成本最低）：对齐默认实例 ID；如果不对齐，就在共享包 `docs/remote-tools.md` 和两宿主文档里明确写“`instance_id` 必须通过 `surface_capabilities` 发现，不得写死”，并给出跨宿主示例。

### P2-4（需复核）BCR `OutputController` 在初始化时就构造安全门

- 位置：`Sources/BCRAgentConsole/OutputController.swift:111`。
- 原来的行为是 `start()` 时才建安全门；现在初始化时就用 `settings.limits` 构造 `MotionSafetyGate`。如果当前配置没有连续参数，`defaults` 的 limits 为空；或者保存的 limits 不合法。这两种情况下构造会抛 `output.reason.002`，然后被写进 `self.error`。
- 可能的失败情形：每次启动都显示一条输出错误，而用户根本没打开输出。`reports/B.md` 里没有看到这项行为变化的说明。
- 改法：初始化时构造失败不当作用户可见错误（输出未启用时静默，等 `start()` 时再报），或者在交接记录里补充说明；补一个“配置里没有连续参数”的启动测试。

---

## P3（低优先级/清理）

- **P3-1** `SurfacePlugins/Sources/SurfacePluginContracts/JSONValue.swift:89`：`intValue` 对 `.double` 先 `rounded()`，所以 `1.6` 会变成 `2`。这是 BCR 旧语义，现在升成了两宿主共用的公开合同。BCR 旧 Provider 的 `command_sequence` 和 `delta`（`ProviderMCPModule.swift:164,330`）仍然依赖它。建议改名为 `roundedIntValue`，或者在文档里注明会四舍五入；新代码统一用 `RemoteArguments.exactInteger`。
- **P3-2** `ParameterDefinition.swift:30`：`defaultValue` 只检查是否有限，不检查是否在 `[minimum, maximum]` 内。宿主各自做 clamp，可以兜住。建议在合同层拒绝越界默认值，或者写明“默认值会被 clamp”。
- **P3-3** `RobotPlugin.swift:48` 和 `ChassisPlugin.swift:48`：`ControlPlugin.handle(.advance)` 可能抛出 `SimulationError`，不是 `PluginError`。经过 `RemoteFailure.from` 会变成 `outcomeUnknown`；一致性测试的 replay 会判为 `replay.result`。建议在插件边界转换成 `PluginError`，并把 `reasonKey` 放进 fields。
- **P3-4** `SimulationContracts/DeviceControl.swift:52`：`usedTokens` 只增不减，长期运行的无界面 Provider 每次 acquire 都会多存一个 UUID。可以按 generation 限定作用域，或者只保留最近 N 个。
- **P3-5** BCR `OutputController.policyTime`：传输层回调用的是墙钟 `Date`，再按 `wallAnchor` 映射到单调时间。墙钟一旦跳变（被直接调整，而不是 NTP 那种渐进校时），就会误报 clockError 或“心跳倒退”，需要重连才能恢复。这种情况仍然会停帧，不影响安全，只影响可用性。建议适配器收到数据时直接用单调时钟打时间戳。
- **P3-6** XTouch 正式产品里没有可信遥测来源（`receiveTrustedOSC*` 刻意没有调用方），所以 OSC 使能永远无法成功。这符合 D11。建议 UI 直接说明“需要可信回传源”，或者在没有遥测源时禁用开关，避免用户反复尝试。

---

## 可直接转给开发窗口的话

**给 A（SurfacePlugins）：**
> 合同变更请求（监督窗口待裁定）：`RemoteRegistry.replace` 现在每次都强制写 journal，Robot/Chassis 空闲推进也每步发 `*.simulation.updated`（`DeviceControl.advance` 无条件递增 revision）。在宿主 20 ms 节拍下，256 条容量只能保留约 2 秒，`surface_events` 基本失效。请提供不写 journal 的提交路径（如 `event: PluginEvent?`），并把 sim 事件改为只在可观察状态变化或运动中发出；`revision` 语义不变。补测试：空闲 N 次推进 journal 不增加，运动、故障、命令仍有事件。顺带处理 P3-1 到 P3-4。

**给 B（BCR2000Dev）：**
> 共享合同支持后：ProviderApplication 的 advance 路由，以及 OutputController 的 evaluate、心跳、实际值记账，不再每 tick 写 journal；output 只在 status、reason 或 limited 变化时写。确认 `OutputController.swift:111` 初始化建门在“无连续参数”配置下是否每次启动都报错，按 P2-4 修复或补披露。建议用单调时钟打传输时间戳（P3-5）。

**给 C（XTouchCompactDev）：**
> 1. 宿主驱动时钟时拒绝 `surface_robot_advance` 和 `surface_chassis_advance`，`reset` 也要对齐 BCR 的授权粒度，并考虑写入限速（P2-1）。
> 2. 时钟大间隔与 BCR 对齐：超过阈值时 fault 或撤权，不要静默追帧（P2-2）。
> 3. `tickOSC` 和遥测记账不要每 tick 写 journal（P1-1 宿主部分）。
> 4. 默认 `instance_id` 与 BCR 对齐，或者在文档里写明必须通过 `surface_capabilities` 发现（P2-3）。

**给监督窗口/用户：**
> P1-1 和 P2-3 都会改变对外可见的 remote 语义（事件流内容、实例 ID），建议在 U1（推送/0.1.0 发布）之前定下来；否则发布后再改就是兼容性变更。


## 整改进度（监督窗口追加，原审查正文保留）

第三轮整改已实现、实测并完成监督审查。上面的原文仍是用户只读发现，不改成“用户已实测”。三main随后已按用户2026-11-12明确授权推送并核对远端SHA；版本标签/Release未创建。

最终本地main：SurfacePlugins `add3c2404e4d2dbe3f9d0861bbda01c013018669`；BCR `7546e5b950cf96a23d441818359dd6adf0715bd0`；XTouch `42a843aab1d7de1c2dbc106c6ba8c2d69299a0b6`。三仓和两host受管cache均干净，两host锁/实际build物化同一共享SHA。

| 条目 | 最终处理与证据 |
| --- | --- |
| P1-1 | 已闭环。显式event:nil+at原子提交与独立write clock；idle/HB/actual/稳态output静默，最新state/UI/frames仍更新；motion默认≤4Hz/实例、critical/command即时，journal1024且说明保留公式。B bec66e7两组10000步、C42a843a 3000步steady保早期Agent/command/fault，无gap；Provider1.0 revision/time/512trace/legacy SSE计数不改 |
| P2-1 | C42a843a新surface工具realtime恒拒advance、reset需writes+独立默认关闭admin、fixed window60次/1s。预算与新admin不改legacy3工具，权限/速率/legacy隔离测试通过 |
| P2-2 | 共享maxCatchUpGap默认2s，超限fault/revoke/freeze/reanchor、不追帧；小步不清fault、不自动复活。pending-stop交叉问题额外修正，已知actual保持、未知actual不伪造stopped；共享及C active/unknown/stop回归通过，B原2s策略保留 |
| P2-3 | 共享defaultInstanceID常量统一agent.mock/robot.reference/chassis.reference/output.parameters，B/C均使用；C发布前短ID不留alias，action/indicator namespace不变，文档继续推荐capabilities发现 |
| P2-4 | B84e9e94复现并修。inactive空/only-toggle/坏limits不启动误报，显式start仍报；真实decode错误仍可见，不覆盖保存数据。3新测试通过 |
| P3-1 | 明确roundedIntValue与exactIntValue；legacy intValue保原舍入兼容，旧Provider显式使用rounded，新remote parser用exact。不是把旧wire整数语义暗改为严格 |
| P3-2 | 采用文档化host clamp并补兼容测试，保旧正范围default0配置；没有新增拒绝越界default的破坏变化 |
| P3-3 | ControlPlugin边界统一PluginError并保domainCode/reasonKey；typed simulator仍为SimulationError，错误边界回归通过 |
| P3-4 | 最近token FIFO最多256且generation清空，10000次grant验证有界；host仍负责fresh opaque token，未声称无限历史复用检测 |
| P3-5 | B7546e5b生产OSC queue/WS detached reader在实际收包处采uptime，有界handoff保age，gate/RTT/ping cadence仅mono，Date仅兼容/审计。5项真实UDP/WS/rosbridge wall跳变、650ms actor排队、buffer overflow、dual callback回归全过；overflow无owner也关闭 |
| P3-6 | C42a843a持续三语说明可信actual+独立heartbeat与无内建receiver配置，旧1s帮助改实际0.3s；三语离屏帮助完整显示，不加假receiver/假观测 |

最终检查：macOS Swift共享103、BCR408、XTouch161；B workflow66/client6、C workflow25、共享boundary/B20边界/format/commands/diff均通过。Root独立Linux Swift6.0.3 arm64共享103+boundary、XTouch Core81+L10n3=84、common manager11通过，networknone与冻结archive/独立buildpath，不是远端CI。

BCR最终native build/签名/双语1200×760 startup、新旧HTTP双协议（App共享8/headless24工具）、原样Provider14组黑盒全过。Provider `build/plugin-review/b10-artifact/manifest.json`记录source精确7546e5b、dirty=false，25文件SHA256复算匹配。XTouch clean42a843a Debug/Release/签名/ZIP/DMG/隔离startup通过，双Info.plist来源精确、dirty=false，sidecars匹配，hardwareAccessed:false。

独立静态核对：两helper/11fixtures逐字相同，build锁/cache同add3c24；Provider两个Schema相对起点不变、C03/C05状态和X硬件清单不变，未动设备预设/已学习映射。原始日志与具体变更见reports/A.md、B.md、C.md；监督逐diff结论和额外闭环见reports/REVIEW.md。真实硬件、执行器、人工鼠标验收、远端CI/最终SHA HTTPS获取和发布仍未执行。


推送补记（2026-11-12）：用户明确要求提交并推送三个仓库全部diff到主分支。本轮开始三仓已全部提交且干净；SurfacePlugins已同步，BCR推送1个现有提交、XTouch推送10个现有提交。最终三个远端main均精确匹配上述最终SHA，未force push/打标签/发布Release。原软件验证仍对应完全相同提交，未重复无变化的测试；不声称远端CI已通过。
