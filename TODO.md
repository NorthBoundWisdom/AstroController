# AstroController 待办

更新：2026-12-11（全仓已迁移至 **Qt6 (C++20 + Qt Quick/QML + GeoControls) + FreeCM** 跨平台体系，并下线 Swift/SwiftUI 目标）。方向见 [ARCHITECTURE.md](ARCHITECTURE.md)，工作规则见 [AGENTS.md](AGENTS.md)。

本文只写三件事：现在到哪了、接下来做什么、哪些事在等外部条件。过程记录不在这里，见第 4 节的索引。

## 1. 现状

| 事项 | 状态 |
|---|---|
| 跨平台技术栈（Qt6 + FreeCM） | 全仓核心库、设备适配层、无头 CLI 与桌面前端已完整迁移至 **C++20 + Qt 6.8+/6.12 + Qt Quick/QML + `NorthBoundWisdom/GeoControls`**，由 `CMakeLists.txt`、`configs/qt_workflow.py`、`configs/dependencies.json` 与 `configs/freecm.commands.jsonc` 统一编排，支持 **macOS / Linux / Windows** 三端一致开发；旧 Swift/SwiftUI 目标已视觉对比后下线。 |
| 分层库架构 | `src/SurfacePlugins`（仅 `Qt6::Core`）、`src/ControlSurfaceKit`（仅 `Qt6::Core`，零业务依赖）、`src/ConsoleMIDI`（CoreMIDI / ALSA / WinMM + 虚拟环回）、`src/ConsoleCapture`（JSONL 录制与电机审计）、`src/ConsoleWorkspace`（绑定/宏/场景/撤销与 JSON 持久化）、`src/ConsoleSurfaceHost`（MCP 2025-11-25 stdio、Review/Monitor/JSON 会话）、`src/ConsoleUI`。 |
| 已接入设备（4 台） | `src/Devices/{FaderPort,XTouchOne,XTouchCompact,BCR2000}` 编译期完全隔离（`configs/check_boundaries.py` 强制守卫）；统一桌面应用 `AstroControllerQt` 内置 4 台硬件交互面板与暗色控制台壳层，并已在本机实插的 **PreSonus FP2** 上完成硬件端点探测、MCP `origin=hardware` 拒写验证与 `--mode hardware` 只听自动连接验收。 |
| 冻结资产与 Python SDK | `packages/SurfacePlugins/{fixtures,docs,clients}`（137 项 Python 测试）与 `packages/ControlSurfaceKit/{fixtures,docs,clients}`（24 项 Python 回归测试）原样保留并全绿；`deliveries/`、`reports/`、`archive/` 未改动。 |
| 消费方固定的交付件 | Pipe 仍固定 F 件 `deliveries/bcr2000-surface-1.3-e6152d7`、`deliveries/xtouch-surface-1.4-1fc23c5`。两份 W 件已验收并登记（见 [deliveries/INDEX.json](deliveries/INDEX.json)），不要求现在采用。 |
| CI | 保持单任务全仓编译与验证（`.github/workflows/ci.yml`，`Full Monorepo Build`，Qt 6.12 + Ninja + CTest + QuickTest + QML smoke + CLI 集成测试 + 冻结 Python 套件）。 |

## 2. 接下来

顺序对应 [ARCHITECTURE.md](ARCHITECTURE.md) 第 15 节。

- [ ] **步骤 ① 收尾：控制台的联合实机验收**（用户在场），操作单 [reports/ACCEPTANCE_DAY.md](reports/ACCEPTANCE_DAY.md)。通过后把 BCR 候选映射转为默认档案，并决定是否发布实体链版本。
- [ ] **Linux / Windows 真机 MIDI 端到端实测**：在现场 Linux 机（ALSA `libasound2-dev`）与 Windows 机（WinMM）上复核实机硬件连接与桌面打包产物。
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
| Monorepo Phase 0–5（2026-12-10） | 单仓化清理、抽出中层公共包与四台设备收敛 | [归档任务书](archive/REFACTOR_PROMPT_2026-12-10.md) |
| Qt6 + GeoControls 跨平台迁移（2026-12-11） | 全量迁移至 C++20 + Qt6 Quick/QML + GeoControls + FreeCM，完成 4 面板前端视觉对比与 PreSonus FP2 实机只听验收并下线 Swift/SwiftUI | 见 [README.md](README.md) 与 [FREECM.md](FREECM.md) |
