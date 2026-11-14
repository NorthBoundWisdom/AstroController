# K 轮：硬件入口收紧与跨设备合同验证（可执行方案）

更新：2026-11-14。监督维护。裁定编号 **D32**。整体架构见 [ARCHITECTURE.md](../ARCHITECTURE.md)。本文取代
[架构备忘](../reports/ARCH_MEMO_CONTROL_SURFACE_2026-11-14.md)第 19、24 节的阶段与任务单；备忘其余部分只作参考。

> **状态（2026-11-14）：K 轮开发已结束并审查。** 结论见 `reports/REVIEW.md` “K-S1 监督纠偏”；后续见 [SURFACE_L_PLAN.md](SURFACE_L_PLAN.md)。
> 本文保留为执行记录。与原计划的出入：K-B2 跳过；K-B4 的 T22 是任务书写错，已关闭；K2 改判为“未判定”，L 轮重跑。

## 1. 结论

1. **现在只做 K1**：把两个宿主里已经确认存在的“未经授权向实体设备输出”和“错误释放电机”的入口收紧，并让 BCR CI 可信。这些工作不依赖任何新抽象，做完即有价值。
2. **不创建 `ControlSurfaceKit` 仓库。** 两台设备已实现的交集集中在显示反馈、调度和连接校验（BCR 没有电机和触摸；Compact 的预设与模式事务尚未开发），当前没有第三台设备，也没有双设备联动的需求方。
3. **K2 只做一轮纸面合同验证**：用 K1 产出的行为 trace 检验“一套事件/观察/效果词汇能否同时表达两台设备”。产出是一份文档和一份不可表达项清单，不产出包、target 或宿主改动。
4. **K3 以后不排期**，由第 6 节的触发条件决定是否启动。

## 2. 与备忘的差异（以本文为准）

| 备忘主张 | 本文处理 | 原因 |
|---|---|---|
| 固定快照 BCR e99173d | 作废，按第 3 节重定 | BCR `origin/main` 已到 5564f17 |
| R0-3 Provider 默认 observe | 采纳，K-B1 | 缺口属实，BCR `PLAN.md` D3 已登记待裁定 |
| R0-2 BCR CI 归因 | 采纳并已归因，K-B2 | 见第 3.2 节：轮换出现的实时计时用例，不是单一缺陷 |
| R0-4 Compact 副作用清单 | 采纳并具体化，K-C1、K-C2 | 已定位到具体代码行 |
| R0-5 trace 夹具 | 采纳，缩小为 K-B3、K-C3 | 只做 K2 需要的场景 |
| R0-6 三仓文档状态清理 | 不做 | 会触及禁止修改的宿主 TODO 与硬件验收文档 |
| R1 新建仓库与三个产品 | 不做，改为 K2 纸面验证 | 无需求方；两个样本不足以定型 6 类身份、11 项权限 |
| R2–R8 | 不排期 | 见第 6 节触发条件 |
| 任务编号 A01–A10、R0–R8 | 改为 K-B / K-C / K-S | 避免与开发 A、R 轮、R4/R5 问题编号混淆 |
| INV-01–12、T01–T30 | 保留为审查口径与场景库 | 内容正确，且与现行规则一致 |

与 D18“模拟主线”的关系：K 轮不改变主线。K1 是对硬件路径的**安全收紧**，不是硬件功能开发；模拟交付件、合同 1.3、四个 fixture、已发布 Release 均不变。

## 3. 基线（2026-11-14 监督实测）

### 3.1 提交与锁

| 仓库 | `origin/main`（`git rev-parse origin/main`） | 本工作区检出（`git status -sb`） |
|---|---|---|
| BCR2000Dev | `5564f174730af36021d233241925ed40a7a1e095` | `9575c0a`，落后 22，无未推送提交 |
| XTouchCompactDev | `1976d487264473392164778612f348d460cd826e` | `05ad8a9`，落后 1，无未推送提交 |
| SurfacePlugins | `236705c4805505aa8a42bfc880bca0e926d7a675` | 与远端一致 |

两宿主 `configs/surface_plugins.lock.json` 的 `revision` 均为 `c6b3083de6e96a8315aee58c7bf18d97003aa21a`。

### 3.2 CI

| 仓库 | 运行 | `headSha` | `conclusion` |
|---|---|---|---|
| BCR | 43469970711 | 5564f17 | failure |
| XTouch | 43405964868 | 1976d48 | success |
| SurfacePlugins | 43407511405（沿用 AGENTS 记录，本轮未重查） | 236705c | success |

BCR 最近 8 次运行（`gh run list --limit 8` 的 `conclusion`）：7 次 failure，1 次 success（00fbe7d）。失败步骤都是 `python3 configs/macos_workflow.py test`，其后步骤被跳过。从失败日志的 `FAIL Test Case` 行读到的用例：

| 运行 | 失败用例 | 归属 |
|---|---|---|
| 43469970711 | `HardwarePressAnimationTests/testMomentaryPressHoldsAndReleaseOnlyReturnsOnce` | 硬件窗口 |
| 43469970711、43467342903 | `SSEStreamTests/testBurstCoalescesIntoOneLatestValueEvent` | 硬件窗口 |
| 43469970711、43466262868 | `SurfaceControlHoldTests/testRealSchedulerExpiryLagStaysSmallForLongAndShortLeases`（43469970711 实测 0.1103 秒，上限 0.1） | 本工作区 B |
| 43467342903 | `LockedPresetDisplayTests/testUniqueCachedNameStillReadsWorkingCopyAndPersistsActualRingMode` | 硬件窗口 |
| 43466262868 | `ConsoleRefreshTests/testHardwareBurstsPublishOnceAndFollowLatestTouchOnNextFrame` | 硬件窗口 |

其余 4 次失败运行（43463817515、43462739752、43461312106、43459632113）的日志未取到用例行，不作归因。末尾的 `FAIL worker verification` 是用例失败的后果，不是独立根因。

**判断**：每次失败的用例不同，都依赖真实时钟或帧节奏，属于 CI 负载下的计时敏感，不是某次提交引入的确定性缺陷。

### 3.3 已定位的代码事实（均在上表 `origin/main`）

| 编号 | 位置 | 事实 |
|---|---|---|
| F1 | BCR `Sources/BCRSurfaceDomain/SurfaceSession.swift:163` | `requiresHardwareConfirmation` 默认 `false` |
| F2 | BCR `Sources/BCRProviderService/ProviderService.swift:310–318` | Provider 构造会话不传该选项，随后 `selectSource`；会话在选源和重连时执行 `fullFeedback` |
| F3 | BCR `README.md:166`、`PLAN.md:278` | 仓库自己已写明“无界面服务连接后仍自动整体回写”，登记为 D3 待用户裁定 |
| F4 | XTouch `Sources/XTouchCompactCore/CompactState.swift:126` | `receive` 对任何解码成功的事件无条件写 `observedLayer = event.layer`，包括松手 |
| F5 | XTouch 同文件 `reconcileReleasedFader` | 仅在 `!layerMismatch` 时补发电机目标；F4 使一条旧层地址的松手可以先消除不一致再触发补发 |
| F6 | XTouch `Sources/XTouchCompactCore/NonMotorTests.swift:73` | `isNonMotorFeedback` 对 Program Change（编号 ≤1）返回 true，而同文件注释承认换层断言会带动九根电机 |
| F7 | XTouch `CompactState.swift:48` | `validateLayerAssertion` 只检查“当前记录为触摸”，没有“触摸状态未知”的概念 |

F5 是代码阅读得出的推断，尚无测试证明；K-C1 先写测试。固件在跨层后是否真的用旧层地址发松手，是未验证的硬件事实（对应 XTouch `TODO.md` H4）。

## 4. K1：任务与归属

总规则（D32）：

- **只收紧，不放宽。** 对硬件路径的改动只允许增加拒绝或抑制输出，不允许新增任何向实体设备发送的路径，不允许扩大现有发送的时机或范围。
- 全部用 Mock 或录制夹具验证，不连接真实设备，不改硬件验收状态。
- BCR Provider 1.0 的工具名、Schema、错误语义不变；合同 1.3、四个 fixture、SDK、已发布附件不变；两宿主锁不变。
- 不删除、不放宽已有断言；不用重试、跳过或提高阈值让 CI 变绿。
- 不 push、不 tag、不 Release。监督审查后由用户当次授权推送。

### 4.1 开发 B（BCR2000Dev）——prompt：`prompts/K-B-bcr-host.md`

| 任务 | 内容 | 完成判据 |
|---|---|---|
| K-B1 | Provider 硬件输出策略：`--source hardware` 默认只观察、零输出；显式 `--hardware-output write` 才保持现有回写 | 录制假设备在 observe 下全流程输出 0 条；write 下输出序列与改动前一致；GUI 路径逐字节不变；Provider 1.0 黑盒 14 组通过 |
| K-B2 | 自有计时用例 `testRealSchedulerExpiryLagStaysSmallForLongAndShortLeases` 的隔离修复；其余 4 个用例列表转硬件窗口 | 0.1 秒上限不变；该用例在本地按 CI 命令连续 5 次通过；转交清单写进交接 |
| K-B3 | 6 个 Mock 行为 trace 夹具 | 夹具入库，生成测试确定性通过；字段见第 5.1 节 |
| K-B4 | 备忘 T 场景库中适用于 BCR 的 11 个场景落成 Mock 测试 | 通过的入库；小而只收紧的修复可做；其余失败用例不入库、全文进交接 |

### 4.2 开发 C（XTouchCompactDev）——prompt：`prompts/K-C-xtouch-host.md`

| 任务 | 内容 | 完成判据 |
|---|---|---|
| K-C1 | 跨层松手回归（备忘 T10）。先写测试；失败则按“松手不能消除层不一致”修复 | Core 与 App 两级测试通过；跨层松手后零电机输出、不一致证据仍在 |
| K-C2 | 换层断言路径清单与门禁：逐条证明每个能产生 Program Change 的路径要么不面向硬件，要么经过触摸门禁；Program Change 不再被归为“无电机副作用” | 清单进交接；每条路径有对应测试；发现的缺口只以增加拒绝的方式修复 |
| K-C3 | 8 个 Mock 行为 trace 夹具 | 同 K-B3 |
| K-C4 | 备忘 T 场景库中适用于 Compact 的 17 个场景落成 Mock 测试 | 同 K-B4 |

“触摸状态未知”（F7）本轮**不实现**：它需要改状态模型，且依赖 H5/H6 的现场事实。K-C2 只把它记为遗留。

### 4.3 开发 A（SurfacePlugins）

K 轮无任务，不改共享包。

### 4.4 硬件窗口（本工作区之外）——转交件：`prompts/K-H-bcr-hardware-handoff.md`

转交 4 个计时敏感用例的归因，以及“D3 已由 D32 裁定并由本工作区 B 实现”的通知。硬件窗口是否处理由其自行安排，不阻塞 K1 的代码完成；但它们不修，BCR 远端 CI 就不会稳定变绿，这一点在 K-S2 如实记录。

### 4.5 监督（K-S）

| 任务 | 内容 |
|---|---|
| K-S1 | 全部开发结束后一次性纠偏：按 INV-01–12 审查 K-B、K-C 的 diff、交接、未入库的失败用例和 K2 结论，追加到 `reports/REVIEW.md`；需要返工的写成下一份 prompt |
| K-S2 | 用户当次授权后快进推送两宿主 `main`，用 `gh` 核对精确 SHA 的 CI；BCR 若仍因硬件侧用例失败，逐条列出，不重跑刷绿 |
| K-S3 | 把第 4.4 节转交件交用户转发硬件窗口 |

### 4.6 执行方式

由一个主窗口按 `prompts/K-MAIN.md` 调度 subagent：开发 B 与开发 C 同时启动，各自在自己的仓库里顺序完成四项任务；
两者结束后启动 K2。**中途不设审查点**，主窗口只做机械核对和续派，不读 diff；卡点按 K-MAIN 的处置表跳过并记录。
同一仓库不拆给多个 subagent（禁止分支与 worktree）。

## 5. K2：纸面合同验证（K1 开发结束后由主窗口的 subagent 执行，限一轮）——prompt：`prompts/K-2-contract-draft.md`

### 5.1 输入：trace 夹具的最小字段

两宿主各自用本仓库习惯的 JSON 结构，但每一步必须能读出：

- 输入：原始消息或模拟输入、所在硬件层/组、注入时间。
- 结果：是否被接受及拒绝原因、参数值变化、动作触发次数。
- 输出：发往设备的消息序列，以及被抑制或暂缓的输出和原因。
- 观察：该步之后宿主认为的设备状态中，哪些是观察到的，哪些只是已发送。

场景（BCR 6 个）：相对旋钮连续增量、顶部组切换后同一物理旋钮、按下与释放跨页面切换、observe 策略下参数变化、write 策略下重连、未映射输入。

场景（Compact 8 个）：触摸期间软件写参、松手后对位、跨层松手、触摸时请求换层、换层后的观察失效、发送失败后的缓存、样式命令后重发相同灯环值、两根推子联动且其一被触摸。

### 5.2 产出

`HARDWARE_CONTRACT_DRAFT.md`，只含三组词汇：输入事件、观察（未知/已观察/过期/仅已发送）、效果（显示/机构运动/设备管理/查询）及其作用域（连接代次、绑定修订）。另附一个只用标准库的脚本（放 `build/k2/`，不进任何仓库），把 14 个夹具逐步映射到草案，输出**不可表达项清单**。

### 5.3 判定

- 14 个夹具全部可表达，且草案里没有只为某一台设备存在的分支：草案存档，等第 6 节的触发条件。
- 有不可表达项：改草案一次再跑；仍不可表达则记录“当前不具备公共合同的条件”，K 轮结束。
- 无论结果如何，K2 不产生宿主代码改动。

## 6. K3 以后的启动条件

以下三条**同时**成立才立项，且需用户明确决定：

1. 有具名的第三台控制器，或有具体的双设备联动用例（写明哪个参数、哪两台设备、期望行为）。
2. K2 判定为全部可表达。
3. 能指出至少三处两宿主语义相同、测试相同的重复实现（候选：反馈调度去重、连接代次校验、绝对控件接管）。

立项时再决定新包放在哪里、由谁负责、如何进入锁文件和 `deliveries/INDEX.json`。届时参考备忘第 5、19 节，但阶段要重新切分并给出工作量。

**放弃条件**：K2 两轮仍有不可表达项，或 K1 签收后 60 天内（至 2027-01-13）没有出现条件 1，则备忘保持归档，不再主动推进。

## 7. 明确不做

不合并 App；不建新仓库或新 SwiftPM product；不改 BCL 写入、预设事务、CoreMIDI 生命周期；不做 MCU/HUI；不把 BCR 调度时钟从 `Date` 迁到单调时间（D17 已定 `Date` 仅兼容，属硬件窗口范围）；不改用户配置格式；不清理宿主 TODO 或硬件验收文档；不做任何实机操作。

## 8. 文件

| 文件 | 用途 |
|---|---|
| `ARCHITECTURE.md` | 整体架构总览 |
| `prompts/K-MAIN.md` | 主窗口调度 prompt（粘贴这一份即可） |
| `prompts/K-2-contract-draft.md` | K2 subagent 的任务书 |
| `prompts/K-B-bcr-host.md` | 开发 B 的整轮 prompt |
| `prompts/K-C-xtouch-host.md` | 开发 C 的整轮 prompt |
| `prompts/K-H-bcr-hardware-handoff.md` | 交硬件窗口的转交件 |
| `reports/ARCH_MEMO_CONTROL_SURFACE_2026-11-14.md` | 原方案，归档备忘 |
