# AstroController Monorepo 重构与去重计划（执行 Prompt）

> 用途：本文件是 `/Users/ethan/Documents/AstroController` 单仓化（方案 B）完成后的**正式重构任务书**。
> 后续开工时，直接按本计划分 Phase 推进；**严禁大爆炸式重写**，每个 Phase 独立提交、独立验证、逐段交付。

---

## 1. 背景与重构目标

当前 `/Users/ethan/Documents/AstroController` 已将原 6 个独立仓库（`SurfacePlugins`、`ControlSurfaceKit`、`BCR2000Dev`、`XTouchCompactDev`、`XTouchOneDev`、`FaderPortDev`）完整合入单一仓库，并跑通了路径过滤 CI。但目前只是“原样搬迁 + 接线”，仓库内部仍保留了多仓时代积累的大量重复代码与历史架构包袱。

本次重构要达成四个可量化目标（对齐 [ARCHITECTURE.md](ARCHITECTURE.md) 终态）：

1. **消除跨设备复制粘贴**：CoreMIDI 传输、抓包/复核、通用 SwiftUI 桌面壳、MCP/CLI 服务壳、构建/打包/校验脚本全仓只维护一份。
2. **新硬件真正做到“只写设备知识”**：接入第 5 台及以后的硬件，只需在 `devices/<name>/` 编写协议编解码、控件档案与能力声明、设备安全策略（电机/层/触摸）、专属面板图与模拟器，目标代码量压到 **1,500–2,000 行以内**（目前 `xtouch-one`/`faderport` 每台 8,600–10,000 行，约 75% 为复制样板）。
3. **清理多仓时代的废弃机制**：清零残留的跨仓锁文件、拉锁脚本、嵌套 GitHub Actions、4 份重复 FreeCM vendor 代码，以及两套并存的宿主构建体系。
4. **守住安全与性能底线**：全部不变量（INV-01–INV-12）零退化；硬件之间保持编译期零互依；每台设备 CI 严格控制在 300 秒以内。

---

## 2. 现状盘点（问题清单）

### 2.1 多仓遗留死代码（无业务价值，可直接清理）
- 4 个 `devices/*` 内各残留：
  - `configs/control_surface_kit.lock.json`、`configs/surface_plugins.lock.json`
  - 3 套受管依赖拉取脚本（`managed_git_dependency.py` 等）
  - 4 份逐字节一致的 `configs/_vendor/freecm/`
  - 7 个已失效的嵌套 `.github/workflows/*.yml`
- 全仓存在 **13 组逐字节完全重复的 Python 脚本**。

### 2.2 新一代设备高度复制（`xtouch-one` 9,991 行 vs `faderport` 8,592 行）
| 模块 | 当前体量（每台） | 重复度 | 实际设备差异 |
|---|---|---|---|
| `*CoreMIDI`（`UniversalPackets`/`AutoConnection`/`Endpoints`） | ~410 行 | **99%–100%** | 仅 3–5 行厂商/型号匹配谓词 |
| `*Capture`（`Capture`/`Inspection`/`Review`） | ~335 行 | **100%** | 仅类型前缀与设备标签 |
| `*App` 通用 UI（`Theme`/`OverflowScrollView`/`Readout`/`BarMetrics`/`ReferenceArmView`/`SoftwareWorkspaces`/`ModeBar`/`WorkspaceStore`/`CaptureWorkspace`） | ~2,200+ 行 | **90%–100%** | 仅 `led`/`lcd` 颜色映射与个别配置项 |
| `*Surface` / `*-monitor` / `*-review` / `*-surface` | ~1,650 行 | **85%–95%** | 仅设备 Profile、动作表与 LED 映射 |
| `*Adapter` + `PanelFace` + `PanelView` + `*Simulator` | ~1,800 行 | 低（设备专属） | **应保留在 `devices/<name>/`** |

### 2.3 老架构重设备的结构债（`bcr2000` 60,190 行、`xtouch-compact` 36,356 行）
- **两代宿主架构并存**：`bcr2000`（16 个 Swift target、161 个 `.py`）与 `xtouch-compact`（8 个 Swift target、103 个 `.py`）各自维护独立的 App 壳、MIDI 驱动、测试运行器、打包流程，与新一代 `xtouch-one`/`faderport` 割裂。
- **调度抽取未闭合**：`xtouch-compact` 仍有未切换的推子待发/挂起/回执策略与历史影子证明。
- **CI 预算债与兼容层**：`bcr2000` 冷构建超 300s 预算（335s），且仍承载 Provider 1.0 兼容层（需等消费方 RobimPipe 迁走后再退役）。

### 2.4 缺少中层共享包
目前 `packages/` 下只有最底层的 `SurfacePlugins`（业务能力）和 `ControlSurfaceKit`（纯确定性内核），缺少中间的 **传输 / 抓包 / 服务壳 / 桌面 UI 壳** 共享包，这是导致“每来一台新硬件就要复制整套前后端”的根本结构原因。

---

## 3. 目标架构与依赖边界

```text
AstroController/
├── packages/
│   ├── SurfacePlugins/        # [已有] 业务合同、插件、SDK、场景 fixture（Foundation-only，支持 Linux）
│   ├── ControlSurfaceKit/     # [已有] 确定性控制器内核（无 MIDI/UI/IO，支持 Linux）
│   ├── ConsoleCoreMIDI/       # [新增] 统一 CoreMIDI 端点发现/监听/收发、UMP 编解码、自动连接策略
│   ├── ConsoleCapture/        # [新增] 统一 JSONL 抓包、覆盖率统计、离线复核引擎
│   ├── ConsoleSurfaceHost/    # [新增] 统一无界面服务壳（MCP stdio/HTTP、JSON CLI、来源与权限门禁、诊断模式）
│   └── ConsoleAppKit/         # [新增] 统一 SwiftUI 控制台壳（Theme/OverflowScrollView/ModeBar/Inspector 框架/SoftwareWorkspaces/ReferenceArmView/WorkspaceStore）
├── devices/
│   ├── faderport/             # 瘦身后仅含：FaderPortAdapter + PanelFace/PanelView + Simulator + 专属测试
│   ├── xtouch-one/            # 瘦身后仅含：XTouchOneAdapter + PanelFace/PanelView + Simulator + 专属测试
│   ├── xtouch-compact/        # 收敛后保留：协议/A-B层/9电机安全门禁 + 面板 + 专属回归
│   └── bcr2000/               # 收敛后保留：协议/BCL预设事务 + 面板 + 专属回归（Provider 1.0 按计划退役）
└── configs/
    ├── manifest.json          # 全仓唯一包与设备注册表
    ├── workflow.py            # 统一 build / test / check / app / package 入口
    ├── select_ci_targets.py   # 路径过滤 CI 矩阵生成器
    ├── check_boundaries.py    # [新增] 编译期与目录级架构红线守卫脚本
    └── new_device.py          # [新增] 新硬件最小脚手架生成器
```

### 架构依赖铁律（自动化检查强制执行）
1. **单向依赖**：`devices/*` → `packages/Console*` → `packages/{ControlSurfaceKit,SurfacePlugins}`；禁止任何反向依赖。
2. **设备间零互依**：任意 `devices/A/Package.swift` 不得引用 `devices/B`。
3. **跨平台纯净度**：`SurfacePlugins`、`ControlSurfaceKit`、`ConsoleCapture` 及各设备 `*Adapter` / `*Simulator` / `*Surface` 必须持续支持 Linux 构建与测试；macOS 专属代码（`CoreMIDI`、`SwiftUI`、`AppKit`）严格通过 `#if os(macOS)` 或独立包边界隔离。
4. **设备安全策略留在设备适配层**：触摸所有权、换层电机副作用、回声窗口、BCL 预设事务不得为了“统一”而强行抹平或削弱。

---

## 4. 分阶段实施路线

每个 Phase 必须以**小步、可独立回滚、每步全绿**的方式推进；完成一个 Phase 并通过验收后，再进入下一个 Phase。

### Phase 0：清理多仓遗留 & 建立架构护栏
- **范围**：
  1. 盘点并移除 4 个 `devices/*` 中不再需要的跨仓锁文件（`*.lock.json`）、拉锁脚本（`*dependency*.py`）、失效的嵌套 `.github/workflows/*.yml` 和重复 `configs/_vendor/freecm/`。
  2. 处理 `bcr2000` / `xtouch-compact` 中原本专门测试“外部锁拉取”的 Python 用例（与单仓无关的退役，涉及打包/边界/产品回归的改写为校验同仓 `packages/`）。
  3. 新增 `configs/check_boundaries.py` 并接入 `.github/workflows/ci.yml` 的 `plan` job：检查无设备互依、无残留 `*.lock.json`、无嵌套 workflow、`manifest.json` 与 `devices/*` 一致。
  4. 更新 `AGENTS.md` 与 `TODO.md` 中已过时的多仓推送顺序与锁规则，改为单仓协作规范。
- **验收标准**：`check_boundaries.py` 通过；全仓 `workflow.py check all` 与远端 CI 全绿。

### Phase 1：抽出 `packages/ConsoleCoreMIDI` 与 `packages/ConsoleCapture`
- **范围**：
  1. 从 `devices/xtouch-one` 和 `devices/faderport` 的 `*CoreMIDI` 提取 `packages/ConsoleCoreMIDI`：
     - 统一 `UniversalPackets`、`AutoConnection`、`MIDIEndpoint`、`MIDISetupObserver`、`MIDILink`、`VirtualEndpointPair`。
     - 用结构化 `MIDIDeviceMatcher`（厂商/型号/关键词匹配器）替代硬编码的 `isXTouchOne` / `isFaderPort`。
  2. 提取 `packages/ConsoleCapture`：统一抓包帧模型、JSONL 读写、覆盖率审计与离线 review 入口。
  3. 将 `devices/xtouch-one` 与 `devices/faderport` 切换至两个新包（可保留极薄 `typealias` 或直接采用新类型），删除两设备内重复的 `*CoreMIDI` 与 `*Capture` 实现。
- **验收标准**：两设备全套单测 + `--coremidi-loopback` + 实机只读探测通过；净减少 ~1,500 行重复代码；Linux + macOS CI 全绿。

### Phase 2：抽出 `packages/ConsoleAppKit`（统一桌面 UI 壳）
- **范围**：
  1. 提取设备无关的 SwiftUI 基础设施到 `packages/ConsoleAppKit`：
     - 样式与容器：`ConsoleTheme`、`OverflowScrollView`、`Readout`、`BarMetrics`、`CardModifier`、`InsetModifier`、`StatusPill`。
     - 通用视图与状态：`ModeBar`、`ReferenceArmView`、`WorkspaceStore`、`CaptureWorkspace`、`SoftwareWorkspaces`（Agent / 参数 / 组织 / 录制页）、右侧分栏与 Inspector 容器骨架。
  2. 定义清晰的设备 UI 协议（例如 `ConsoleDevicePresentation`），让每个硬件 App 只提供：
     - 硬件专属面板视图（`PanelFace` + `PanelView`）
     - 硬件专属 LED/LCD 颜色映射与 Inspector 专属卡片
     - 硬件专属连接/电机召回绑定
  3. 先将 `devices/faderport` 和 `devices/xtouch-one` 迁到 `ConsoleAppKit`。
- **验收标准**：
  - 两个 App 打包、启动、Mock/Hardware 切换正常；
  - 迁前/迁后对 `default`、`narrow (1100×740)`、`lights` 三组快照做视觉比对，确认布局与「更多」溢出提示零退化；
  - 净减少 ~4,000+ 行重复 SwiftUI 代码；未来改一处 UI 壳所有设备同步生效。

### Phase 3：抽出 `packages/ConsoleSurfaceHost` & 打造新设备脚手架
- **范围**：
  1. 抽取 `packages/ConsoleSurfaceHost`，统一：
     - 无界面 MCP stdio / HTTP 服务框架、工具注册表与 JSON-RPC 编解码；
     - JSON CLI `session` 交互框架（`monitor` / `review`）；
     - 统一的来源判定（simulation vs hardware）、写策略门禁（默认只观察、远程永不表达电机命令）、诊断模式与交付打包元数据。
  2. 先将 `devices/faderport` 与 `devices/xtouch-one` 切换到 `ConsoleSurfaceHost`，删除各自重复的 `*-surface` / `*-monitor` / `*-review` 样板代码。
  3. 编写 `configs/new_device.py` 新硬件脚手架与接入清单，实测用脚手架生成一个最小虚拟设备并通过 CI 边界与符合性测试（验证后不提交临时测试设备）。
- **验收标准**：`xtouch-one` 与 `faderport` 的 `check_control_session.py`、`check_surface_stdio.py` 及全部单测全绿；单台轻量硬件代码量压降至 ~2,000 行左右。

### Phase 4：`devices/xtouch-compact` 收敛接入公共层
- **范围**：
  1. 评估并完成 `ControlSurfaceKit` 剩余调度范围（Compact 推子待发、挂起、回执策略），按 D40 规则在切换签收后退役仅用于迁移的影子基准（保留产品回归、安全测试与黄金样本）。
  2. 将 `XTouchCompactApp` 的通用壳、`CompactRemoteMIDI` 的公共帧逻辑与 `configs/` 下的重复脚本逐步收敛到 `ConsoleAppKit` / `ConsoleCoreMIDI` / 根 `configs/`。
  3. **强约束**：A/B 换层门禁、9 根电动推子触摸保护与抗抖动/反向阈值逻辑原样留在 `devices/xtouch-compact`，所有 205 项 `ControllerRegressionAcceptance` 与硬件安全测试一条不删、断言不放宽。
- **验收标准**：`devices/xtouch-compact` 全套 Swift 测试、模拟器集成测试与远端 macOS/Linux CI 全绿（≤ 300s）。

### Phase 5：`devices/bcr2000` 瘦身、CI 提速与历史兼容层清理
- **范围**：
  1. 治理 `bcr2000` 的 161 个 Python 脚本与构建编排，归并重复脚本到根 `configs/`，优化 target 拆分与编译缓存，消除 300s 冷构建预算债。
  2. 将 `BCRAgentConsole` 的通用 UI 壳、MIDI 基础封装与服务基础设施逐步对齐 `ConsoleAppKit` / `ConsoleCoreMIDI` / `ConsoleSurfaceHost`。
  3. 保留 BCR 专属的 32 编码器组逻辑、BCL 预设事务与硬件安全路径；Provider 1.0 按 `reports/W_PROVIDER10_MIGRATION.md` 在消费方 RobimPipe 完成迁移后再正式退役（不得单方面破坏冻结交付件）。
- **验收标准**：`devices/bcr2000` 全 8 个测试目标（920+ 用例）与 `H10_REPORT_VALIDATION` 全绿，推送 CI 稳定 ≤ 300s。

---

## 5. 执行红线（给后续执行 Agent 的强制约束）

1. **安全不变量红线**：严格遵守 [ARCHITECTURE.md](ARCHITECTURE.md) 第 3 节全部 12 条不变量（INV-01–INV-12）。任何重构不得弱化默认只监听、不得让远程通道表达电机运动或实体输入、不得用默认值/静默期替代未知状态。
2. **禁止破坏硬件测试与实机结论**：重构期间不向任何物理 MIDI 设备自动发送字节；所有已验证的硬件协议常量（BCR2000、X-Touch Compact、X-Touch One、PreSonus FaderPort v2 Native 模式）不得未经实机复核而改动。
3. **禁止刷绿与删测试**：不得为了迁就重构而删除、跳过或放宽产品回归、安全门禁与协议编解码测试。
4. **单步可验证提交**：每次只重构一个明确模块；本地跑通 `python3 -B configs/check_boundaries.py` 与 `python3 -B configs/workflow.py check <受影响目标>`，涉及 UI 时必须渲染并人工/截图复核。
5. **CI 300 秒质量门**：推送后必须用 `gh` 核对精确 SHA 的 `Monorepo Checks` 结果；超 300s 视为结构问题，当轮处理或明确记录。
6. **不触碰外部受限区域**：不修改 `deliveries/` 中已冻结的交付件目录，不改动 `references/`（本地只读参考，已 gitignore）。

---

## 6. 下次开工指令（可直接复制给 Agent）

```text
请阅读根目录的 REFACTOR_PROMPT.md、ARCHITECTURE.md 和 AGENTS.md，先确认当前 git 状态干净。
本轮只执行 REFACTOR_PROMPT.md 的【Phase 0】（或指定 Phase N）：
1. 先列出本 Phase 的具体文件变更清单与受影响的测试，和我确认后再改代码；
2. 严格遵守第 3 节架构依赖铁律与第 5 节执行红线；
3. 每完成一个子任务就运行本地构建、测试与边界检查，UI 改动附快照验证；
4. 全部通过后按 Conventional Commit 提交并推送 main，用 gh 核对精确 SHA 的 CI 结果。
```
