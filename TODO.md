# AstroController 待办

更新：2026-12-11（Monorepo 单仓化与 Phase 0–5 全量重构已完成）。方向见 [ARCHITECTURE.md](ARCHITECTURE.md)，工作规则见 [AGENTS.md](AGENTS.md)。

本文只写三件事：现在到哪了、接下来做什么、哪些事在等外部条件。过程记录不在这里，见第 4 节的索引。

## 1. 现状

| 事项 | 状态 |
|---|---|
| Monorepo 架构 | 全部共享库与硬件宿主已整合至单仓 `NorthBoundWisdom/AstroController`（6 个共享包 + 4 台硬件），由 `configs/manifest.json`、`configs/workflow.py`、`configs/check_boundaries.py`、`configs/format_repo.py`、`configs/new_device.py` 与 `.github/workflows/ci.yml` 统一编排；跨仓锁文件与拉锁机制已退役。 |
| 共享包体系 | 基础层：`SurfacePlugins`（SDK 1.5，冻结 fixture 与兼容基线不变）、`ControlSurfaceKit`（中性合同、绑定、连接状态、反馈计划与调度）；中层：`ConsoleCoreMIDI`、`ConsoleCapture`、`ConsoleAppKit`（含跨平台 `ConsoleWorkspace`）、`ConsoleSurfaceHost`（MCP stdio、HardwareRuntime、Review/Monitor/JSON 会话）。全 6 包支持 macOS + Linux。 |
| 已接入设备（4 台） | `devices/bcr2000`、`devices/xtouch-compact`、`devices/xtouch-one`、`devices/faderport` 均已收敛接入公共层；其中 `xtouch-one`（`Midi`/`MidiRel` 通道 1）与 `faderport`（`Native` 通道 1）已完成 macOS 在场实机基础验证。 |
| 消费方固定的交付件 | Pipe 仍固定 F 件 `deliveries/bcr2000-surface-1.3-e6152d7`、`deliveries/xtouch-surface-1.4-1fc23c5`。两份 W 件已验收并登记（见 [deliveries/INDEX.json](deliveries/INDEX.json)），不要求现在采用。 |
| 回归场景库 | 30 个场景、78 步；47 通过、13 不适用、0 失败；数据与断言位于 `ControlSurfaceKit`，场景文件哈希不变。BCR `H10_REPORT_VALIDATION`（55 断言）与 Compact 205 项 `ControllerRegressionAcceptance` 全绿。 |
| 实机资格 | 必要的安全门禁已在实机验证（`reports/FV.md`）；实体链的联合实机验收未做；BCR 四角色映射仍是候选。 |
| CI | 精简为单任务全仓编译与边界检查（`.github/workflows/ci.yml`，`Full Monorepo Build`，macOS），本地完整测试通过 `configs/workflow.py check all` 执行。 |

## 2. 接下来

顺序对应 [ARCHITECTURE.md](ARCHITECTURE.md) 第 15 节。

- [ ] **步骤 ① 收尾：控制台的联合实机验收**（用户在场），操作单 [reports/ACCEPTANCE_DAY.md](reports/ACCEPTANCE_DAY.md)。通过后把 BCR 候选映射转为默认档案，并决定是否发布实体链版本。
- [ ] **步骤 ⑤ 合同收敛**：一条版本线、来源是能力；与 Pipe 约定 Provider 1.0 的迁移与退役（见 [盘点与前提](reports/W_PROVIDER10_MIGRATION.md)）。
- [ ] **BCR 现场硬件项**：`devices/bcr2000/PLAN.md` H 节中需要人在设备旁配合的其余硬件项，按现场安排推进。
- [ ] **X-Touch One / FaderPort 剩余硬件覆盖**：X-Touch One 的 `CChg`/`CChgRel` 与脚踏采样；FaderPort v2 的外接脚踏、`MCU` 模式与显示吞吐上限。
- [ ] **旧交付目录清理**：`deliveries/` 下被取代的阶段件须先与 Pipe 核对引用，删除须用户另批。

已裁定不做或关闭的：`tick()` 成本调查（关闭，无优化依据）；`JSONValue` 解析统一（不做，差异清单留在共享库文档）；内核按 token 缓存解析结果（实测有回退，不采用）；H 轮状态面板候选（Pipe `dad89e8`、PAD `0fc9206`）用户 2026-11-18 决定放弃、不合并，以后有现场需要再在当时的 `main` 上重做。

## 3. 等外部条件

| 事项 | 等什么 |
|---|---|
| 用真实控制台驱动真实底盘或机器人 | 执行端的独立安全评审（硬件急停、执行端看门狗、现场程序）；评审之前不连接 |
| 第二个消费项目 | 用户确定项目 |
| 运动中的遥测 | 消费方提出具体用例（显示预算与批量显示已有用例：状态面板） |
| X-Touch Compact 的编辑器预置与 MC 模式 | 先在实机上采集协议证据 |
| BCR 相对编码、NRPN 的实体资格 | 设备上有这类控件的预设，由用户决定是否配置 |
| DriverKit 驱动的正式分发、Developer ID 公证 | 用户决定公开分发 |
| macOS 14 真机安装验收 | 一台 macOS 14 的机器 |
| 两台控制台联动同一个参数 | 消费方有这个需求（Pipe 的两车相互独立，目前没有） |

## 4. 已结束的各轮（索引）

| 轮次 | 内容 | 记录 |
|---|---|---|
| S0–S4、R4、N | 首条业务纵切、合同 1.0–1.2、模拟交付 | `archive/SURFACE_BUSINESS_SPEC.md`、`SURFACE_DEV_PLAN.md`、`SURFACE_NEXT_TASKS.md`、`SURFACE_REVIEW_ISSUES.md` |
| M、P、Q、R | CI、合同 1.3、Linux、设备插件场景、配合 Pipe 整链 | `archive/SURFACE_ROADMAP.md`、`SURFACE_Q_TASKS.md` |
| T、U、V、X、Y1 | 符合性检查器、版本规则、签收、正式发布、旧交付清理 | `archive/SURFACE_PLAN_NEXT.md`、`SURFACE_SIMULATION_DELIVERY.md`、`SURFACE_CLEANUP_REVIEW.md` |
| K、L | 硬件入口收紧、跨设备词汇的纸面验证 | `archive/SURFACE_K_PLAN.md`、`SURFACE_L_PLAN.md`、`HARDWARE_CONTRACT_DRAFT.md` |
| FV | 两台设备的实机验证 | `archive/SURFACE_FV_PLAN.md`、`reports/FV.md` |
| E | 合同 1.4、两个实体服务、Pipe 实体消费者 | `archive/SURFACE_E_PLAN.md`、`archive/reports/J/REVIEW.md` 的三段 E 汇总 |
| CI 与测试提速（2026-11-15） | 三仓 CI 降到 5 分钟内、BCR 测试时间注入与批量运行器 | 各设备提交记录；`devices/bcr2000/docs/testing/test-performance.md` |
| F、G、H、I（2026-11-15 至 16） | 实体来源独立审查与最终交付件、宿主内部收敛、状态面板的供应方支持与场景库、验收准备 | `archive/reports/J/REVIEW.md` 各轮监督汇总与终审；`reports/F_AUDIT.md`；`archive/reports/G_AUDIT.md`、`H_AUDIT.md`、`I_AUDIT.md` |
| J（2026-11-16 至 18，主体） | 建内核仓库、J-0 至 J-3 与 J-5 完成、J-4 部分、J-6 大部分 | `archive/reports/J/REVIEW.md`、`reports/J_AUDIT.md`、`archive/reports/J/J_CONT_DECISIONS.md` |
| O（2026-11-18） | 反馈采用、退役旧比较、测试目标拆分、两份开发交付、调度 API 和纸面接入 | [监督汇总](archive/reports/O/REVIEW.md)、[总审](archive/reports/O/O_AUDIT.md) |
| W（2026-11-18） | MCP 验收、调度切换和退役、双交付、Intel 构建编排、共用打包、Pipe 对接 | [监督汇总](archive/reports/W/REVIEW.md)、[独立总审](reports/W_AUDIT.md)、[采用预演](reports/W_PIPE_ADOPTION_DRYRUN.md) |
| Monorepo Phase 0–5（2026-12-10） | 单仓化清理、抽出四套中层公共包（`ConsoleCoreMIDI`/`ConsoleCapture`/`ConsoleAppKit`/`ConsoleSurfaceHost`）、新设备脚手架 `configs/new_device.py` 与四台设备全量收敛 | [归档任务书](archive/REFACTOR_PROMPT_2026-12-10.md) |
