# AstroController 待办

更新：2026-12-10（Monorepo 单仓化完成，正在按 [REFACTOR_PROMPT.md](REFACTOR_PROMPT.md) 分阶段重构）。方向见 [ARCHITECTURE.md](ARCHITECTURE.md)，工作规则见 [AGENTS.md](AGENTS.md)。

本文只写三件事：现在到哪了、正在做和接下来做什么、哪些事在等外部条件。过程记录不在这里，见第 5 节的索引。

## 1. 现状

| 事项 | 状态 |
|---|---|
| 已发布版本 | SurfacePlugins v1.3.0、BCR v0.2.0、XTouch 0.2.0；Pipe 已采用模拟交付 |
| 消费方固定的交付件 | Pipe 仍固定 F 件 `deliveries/bcr2000-surface-1.3-e6152d7`、`deliveries/xtouch-surface-1.4-1fc23c5`。两份 W 件已验收并登记，不要求现在采用。 |
| 共享合同 | SDK 1.5 已在 `main`：显式输入保留能力与自有虚拟端点演练（只增不改，默认发现与冻结 fixture 不变） |
| 控制器内核 `ControlSurfaceKit` | 中性设备合同与场景、绑定上下文与连接失效、反馈计划（J-4）两宿主均已采用。X-Touch 原发送 pin、编码顺序及失败事务回归已签。BCR 合并反馈使用内核队列，Compact 的按钮灯、灯环和样式使用内核生成去重。构建期打包工具两宿主共用 |
| “接一台新设备只写设备知识” | W 切换后复验最小假想设备的 17 个场景、35 步和 50 条断言，13 个负控按预期失败。X-Touch One 的 4 项纸面策略使用共享调度机制 |
| 回归场景库 | 30 个场景、78 步；47 通过、13 不适用、0 失败；数据与断言已迁入内核，场景文件哈希不变 |
| 实机资格 | 必要的安全门禁已在实机验证（`reports/FV.md`）；实体链的联合实机验收未做；BCR 四角色映射仍是候选 |
| H、I 两轮终审 | J-FINISH 独立终审已覆盖上次 J 交付来源之后四仓 40 个提交，无剩余产品独审阻塞；CI/交付/实体资格各自验收 |

### Monorepo 状态（2026-12-10）

原 6 个独立仓库已合入单一仓库 `NorthBoundWisdom/AstroController`（`packages/SurfacePlugins`、`packages/ControlSurfaceKit`、`devices/bcr2000`、`devices/xtouch-compact`、`devices/xtouch-one`、`devices/faderport`），统一由根目录 `configs/manifest.json`、`configs/workflow.py`、`configs/check_boundaries.py` 与 `.github/workflows/ci.yml` 编排验证。跨仓锁文件与拉锁机制已退役；300 秒质量门与 D41 例外继续有效。

## 2. 当前重构路线（[REFACTOR_PROMPT.md](REFACTOR_PROMPT.md)）

- [x] **Phase 0**：清理多仓遗留（锁文件、拉锁脚本、嵌套 workflow、重复 `_vendor/freecm/`）、接入 `configs/check_boundaries.py`、更新单仓规范。
- [x] **Phase 1**：抽出 `packages/ConsoleCoreMIDI` 与 `packages/ConsoleCapture`，迁移 `faderport` 与 `xtouch-one` 并删除重复实现。
- [x] **Phase 2**：抽出 `packages/ConsoleAppKit`（含跨平台 `ConsoleWorkspace` 与 macOS SwiftUI 壳）并迁移 `faderport`、`xtouch-one`，三组快照比对零退化。
- [x] **Phase 3**：抽出 `packages/ConsoleSurfaceHost`（MCP stdio、HardwareRuntime、Capture Review CLI、Monitor & JSON Control Session）并迁移 `faderport`、`xtouch-one`，新增 `configs/new_device.py` 脚手架并完成端到端构建测试闭环。
- [x] **Phase 4**：`devices/xtouch-compact` 收敛接入公共层：`CompactState` 推子待发/挂起/提议状态统一到 `ControlSurfaceKit` 的 `FeedbackRequestState`，`MIDI1UMPCodec` 接入 `ConsoleCoreMIDI`，`XTouchCompactApp/Theme.swift` 接入 `ConsoleAppKit`，重复 Python 校验/mtime 脚本提升到根 `configs/`；全部 205 项 `ControllerRegressionAcceptance` 与 211 项 `BuildWorkflowTests` 全绿。
- [x] **Phase 5**：`devices/bcr2000` 收敛接入公共层（`BCRSurfaceDomain` 接入 `ConsoleCoreMIDI`、`BCRAgentConsole/Theme.swift` 接入 `ConsoleAppKit`、全四台设备统一复用根 `configs/validate_repo_commands.py` 与 `configs/restore_git_mtimes.py`、`.github/workflows/ci.yml` 增加 PR 并发取消、保留 Provider 1.0 兼容层）；全仓 6 个共享包 + 4 台设备与便携切片全绿。

### 历史最近两轮（多仓时期）

### W 轮（已结）

- [x] **W-1** 修复 BCR 验收的 MCP 就绪等待，保留原 15 秒期限和就绪后协议检查。精确常规 288 秒、独立证明 390 秒通过。
- [x] **W-2** BCR 队列与 Compact 三类生成缓存已切换并签收；对应影子按 D40 退役。两份 Release 件已从干净远端源码构建并在源码树外验收。[交付库存](deliveries/INDEX.json)。
- [x] **W-3** 一次结构试验使同锁整套 CI 从 255 降至 229 秒。Intel GUI 与 Provider 并行，同锁缓存命中免重复上传。首次新锁冷构建仍有预算债。
- [x] **W-4** 两宿主已采用同一受管 Kit 打包工具。同源 BCR 265 与 Compact 156 个文件逐字节一致，包含 manifest、ZIP 与索引。
- [x] **W-5** 五份交接按原字节归档，根文档及库存完成更新。Pipe 三份供应方文档已更新，保留 F pin，留在 ConsumerRoot 工作树。
- [x] **W-6** 确认 CC12，O 件角色目录实测 7/5/4。共享仓旧 Pipe 演练退役，Provider 1.0 完成迁移盘点。W 件离线预演在临时审定精确 SDK 配对、哈希和成员后 26 项全过。

### O 轮（已结）

任务书 `prompts/O-MAIN.md`（已移出，见根仓库历史）。

- [x] **O-0 CI**：BCR 开工 `acf8604` 281 秒成功；X-Touch 第二次结构修复 `8cb23d3` normal 236 秒成功，全部四 job 绿；含排队和原期限，旧失败原样保留。
- [x] **O-1 反馈计划**：两宿主已采用。X-Touch `c01e61f` 将放行接回原发送 pin，保留普通与 owned 的原错误顺序，直接产品反例、独立审查及精确 CI 双门均通过。
- [x] **O-2 退役影子**：两端已退役已签收的纯迁移证明。B 测试目标拆分签收。原场景、产品、安全回归、黄金和仍需的调度证明保留。
- [x] **O-3 交付**：包外验收通过并登记 `deliveries/bcr2000-surface-1.3-75b6a2e`、`deliveries/xtouch-surface-1.4-3b71ef9`，manifest 哈希见 `deliveries/INDEX.json`。原 23 条库存逐一保存。
- [ ] **O-4 调度停点**：Kit API、共享队列最小设备和 X-Touch One 纸面策略完成。B 影子 744 次零差，常规 MCP 实际失败，保留原调度。C 按 B 先切顺序保留原调度，只有接入草稿。[验收与留待项](archive/reports/O/REVIEW.md)。
- [x] **O-5 仅方案**：[服务统一方案](reports/O_SERVICE_PLAN.md) 已备，本轮未实施。
- [x] **O-6 文档**：规则及报告原样滚动，Pipe 三份供应方根文档已按实际 O 件定稿，无 Pipe 提交。

## 3. 接下来

顺序对应 [ARCHITECTURE.md](ARCHITECTURE.md) 第 15 节。

- [ ] **BCR 冷预算债**。W-3 同锁实测 229 秒。W-4 首次新锁冷缓存实际 335 秒，Intel GUI 构建 207 秒。保留 300 秒质量门。
- [ ] **步骤 ③ 调度剩余范围**。Compact 的推子待发、挂起和接受回执策略仍由宿主管理，历史证明继续运行。设备安全策略留在原适配层。
- [ ] **步骤 ④ 统一服务形态**。构建期工具已共用。运行时启动、诊断、交付布局及部署按独立方案演进。
- [ ] **步骤 ⑥ 第三台设备 X-Touch One**。W 已复核纸面共享调度策略。`XTouchOneDev` 的首批离线适配实现四种固定 MIDI 模式的输入解码和显示编码，复用 Kit 设备合同。到货后按 [适配器 README](XTouchOneDev/README.md) 采集固件、端点和控制报文。
- [ ] **步骤 ① 的收尾：控制台的联合实机验收**（用户在场，两台设备），操作单 `reports/ACCEPTANCE_DAY.md`。用户 2026-11-18 决定延后；通过后把 BCR 候选映射转为默认档案，并决定是否发布实体链版本。
- [ ] **步骤 ⑤ 合同收敛**：一条版本线、来源是能力；与 Pipe 约定 Provider 1.0 的迁移和退役。[盘点与前提](reports/W_PROVIDER10_MIGRATION.md)。
- [ ] BCR 仓库里需要人在设备旁配合的其余硬件项（`BCR2000Dev/PLAN.md` H 节）由设备开发一侧安排。
- [ ] 旧交付目录清理（`deliveries/` 下被取代的阶段件）：需要先和 Pipe 核对引用，删除须用户另批。

已裁定不做或关闭的：`tick()` 成本调查（关闭，无优化依据）；`JSONValue` 解析统一（不做，差异清单留在共享库文档）；内核按 token 缓存解析结果（实测有回退，不采用）；H 轮状态面板候选（Pipe `dad89e8`、PAD `0fc9206`）用户 2026-11-18 决定放弃、不合并，以后有现场需要再在当时的 main 上重做。

## 4. 等外部条件

| 事项 | 等什么 |
|---|---|
| 用真实控制台驱动真实底盘或机器人 | 执行端的独立安全评审（硬件急停、执行端看门狗、现场程序）；评审之前不连接 |
| 第二个消费项目 | 用户确定项目 |
| 运动中的遥测 | 消费方提出具体用例（显示预算与批量显示已有用例：状态面板） |
| X-Touch 的编辑器预置与 MC 模式 | 先在实机上采集协议证据 |
| BCR 相对编码、NRPN 的实体资格 | 设备上有这类控件的预设，由用户决定是否配置 |
| DriverKit 驱动的正式分发、Developer ID 公证 | 用户决定公开分发 |
| macOS 14 真机安装验收 | 一台 macOS 14 的机器 |
| 两台控制台联动同一个参数 | 消费方有这个需求（Pipe 的两车相互独立，目前没有） |

## 5. 已结束的各轮（索引）

| 轮次 | 内容 | 记录 |
|---|---|---|
| S0–S4、R4、N | 首条业务纵切、合同 1.0–1.2、模拟交付 | `archive/SURFACE_BUSINESS_SPEC.md`、`SURFACE_DEV_PLAN.md`、`SURFACE_NEXT_TASKS.md`、`SURFACE_REVIEW_ISSUES.md` |
| M、P、Q、R | CI、合同 1.3、Linux、设备插件场景、配合 Pipe 整链 | `archive/SURFACE_ROADMAP.md`、`SURFACE_Q_TASKS.md` |
| T、U、V、X、Y1 | 符合性检查器、版本规则、签收、正式发布、旧交付清理 | `archive/SURFACE_PLAN_NEXT.md`、`SURFACE_SIMULATION_DELIVERY.md`、`SURFACE_CLEANUP_REVIEW.md` |
| K、L | 硬件入口收紧、跨设备词汇的纸面验证 | `archive/SURFACE_K_PLAN.md`、`SURFACE_L_PLAN.md`、`HARDWARE_CONTRACT_DRAFT.md` |
| FV | 两台设备的实机验证 | `archive/SURFACE_FV_PLAN.md`、`reports/FV.md` |
| E | 合同 1.4、两个实体服务、Pipe 实体消费者 | `archive/SURFACE_E_PLAN.md`、`archive/reports/J/REVIEW.md` 的三段 E 汇总 |
| CI 与测试提速（2026-11-15） | 三仓 CI 降到 5 分钟内、BCR 测试时间注入与批量运行器 | 各仓库提交记录；`BCR2000Dev/docs/testing/test-performance.md` |
| F、G、H、I（2026-11-15至16） | 实体来源独立审查与最终交付件、宿主内部收敛、状态面板的供应方支持与场景库、验收准备 | `archive/reports/J/REVIEW.md` 各轮监督汇总与终审；`reports/F_AUDIT.md`；`archive/reports/G_AUDIT.md`、`H_AUDIT.md`、`I_AUDIT.md` |
| J（2026-11-16至18，主体） | 建内核仓库、J-0 至 J-3 与 J-5 完成、J-4 部分、J-6 大部分 | 任务书 `prompts/J-MAIN.md`（已移出，见根仓库历史）；`archive/reports/J/REVIEW.md` 的 J-MAIN/J-FINISH 汇总、`reports/J_AUDIT.md`、`archive/reports/J/J_CONT_DECISIONS.md`（续轮全部裁定） |
| O（2026-11-18） | 反馈采用、退役旧比较、测试目标拆分、两份开发交付、调度 API 和纸面接入 | [监督汇总](archive/reports/O/REVIEW.md)、[总审](archive/reports/O/O_AUDIT.md) |
| W（2026-11-18） | MCP 验收、调度切换和退役、双交付、Intel 构建编排、共用打包、Pipe 对接 | [监督汇总](archive/reports/W/REVIEW.md)、[独立总审](reports/W_AUDIT.md)、[采用预演](reports/W_PIPE_ADOPTION_DRYRUN.md) |
