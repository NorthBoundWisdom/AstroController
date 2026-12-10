# AstroController Monorepo (Qt6 + C++20)

统一的跨平台硬件控制台平台仓库（`NorthBoundWisdom/AstroController`）：基于 **C++20 + Qt 6.8+ (Qt Quick/QML) + `NorthBoundWisdom/GeoControls`**，由 **FreeCM** 体系统一管理，支持 **macOS、Linux 与 Windows** 三端原生开发、构建与硬件接入，同时完整保留既有的冻结业务合同、Python SDK 与 12 条安全不变量（`INV-01`–`INV-12`）。

## 目录结构

```text
AstroController/
├── CMakeLists.txt             # 根 CMake（C++20 / Qt6 / Ninja / CTest / GeoControls）
├── cmake/
│   ├── GeoControls.cmake      # 本地/锁定版 GeoControls 集成（CMake 配置期零网络 I/O）
│   └── PlatformMIDI.cmake     # 原生 MIDI 后端：CoreMIDI (macOS) / ALSA (Linux) / WinMM (Windows)
├── src/
│   ├── SurfacePlugins/        # 基础层（仅 Qt6::Core）：参数合同、1.3/1.4 控制会话、安全门、四业务插件
│   ├── ControlSurfaceKit/     # 基础层（仅 Qt6::Core，零业务依赖）：设备合同、绑定、连接状态、反馈计划与调度
│   ├── ConsoleMIDI/           # 中层：UMP 编解码、DeviceMatcher、AutoConnection、原生与虚拟环回 MIDI 传输
│   ├── ConsoleCapture/        # 中层：MIDI 帧化、JSONL 录制、离线审阅与电机输出审计
│   ├── ConsoleWorkspace/      # 中层：绑定、宏（≤64 步）、场景、撤销重做与跨平台 JSON 持久化
│   ├── ConsoleSurfaceHost/    # 中层（设备无关）：MCP 2025-11-25 stdio 服务、ReviewCLI、Monitor/JSON 会话
│   ├── Devices/               # 四台完全隔离的硬件适配层（编译期禁止互相依赖）
│   │   ├── FaderPort/         # PreSonus FaderPort v2 协议、安全门与模拟器
│   │   ├── XTouchOne/         # Behringer X-Touch One (MCU) 协议、安全门与模拟器
│   │   ├── XTouchCompact/     # Behringer X-Touch Compact (Standard A/B) 协议、安全门与模拟器
│   │   └── BCR2000/           # Behringer BCR2000 协议、BCL 预设、回声窗口与模拟器
│   └── ConsoleUI/             # Qt6 Quick 桥接层：GeoControlsSetup 与 ConsoleAppController
├── apps/
│   ├── AstroControllerQt/     # 跨平台桌面控制台（暗色专业风格，四台设备交互面板 + 7 标签工作区 + 检查器）
│   └── cli/                   # 无头 CLI：astro-surface（MCP stdio）、astro-monitor、astro-review
├── tests/                     # CTest C++ 单元测试、Qt6::QuickTest 面板测试与 Python CLI 端到端集成测试
├── packages/                  # 冻结的跨语言业务合同、JSON fixtures 与 Python SDK（161 项回归测试）
├── devices/                   # 各硬件型号的历史设计基线、预设与参考文档
├── configs/
│   ├── freecm.commands.jsonc  # FreeCM v2 跨平台工作流清单（macOS / Linux / Windows）
│   ├── qt_workflow.py         # 统一入口：config / build / test / smoke / snapshot / run / package
│   ├── dependencies.json      # 锁定 NorthBoundWisdom/GeoControls 精确 commit
│   ├── dependencies.py        # 纯 stdlib + Git 依赖物化器
│   ├── build_environment.py   # 读取本地可选 build.local.json（不入库）
│   ├── check_boundaries.py    # 单仓 C++/CMake 依赖边界与 FreeCM 清单自动守卫
│   ├── format_repo.py         # clang-format / qmlformat / ruff 统一格式化入口
│   └── _vendor/freecm/        # 唯一一份内嵌 FreeCM 清单校验器（MIT）
├── deliveries/                # 冻结交付件（本地未追踪二进制；仅跟踪 INDEX.json）
├── reports/                   # 交接报告、独立审查与实机记录
├── archive/                   # 已结束轮次的归档文档（非现行，不据此开工）
└── .github/workflows/ci.yml   # 单任务全仓 Qt6 编译与测试 CI
```

## 常用命令

```bash
# 1. 配置并物化 GeoControls（自动探测本机 Qt6，也可在 build.local.json 指定）
python3 -B configs/qt_workflow.py config --configuration Release

# 2. 编译全仓（核心库、4 台设备、桌面端 AstroControllerQt、3 个 CLI）
python3 -B configs/qt_workflow.py build --configuration Release

# 3. 运行全套验证（CTest 6 项套件 + 4 面板无头 smoke + Python CLI 端到端测试）
python3 -B configs/qt_workflow.py test --configuration Release

# 4. 启动桌面控制台（默认 Mock 模式与 Listen-Only 安全锁定）
python3 -B configs/qt_workflow.py run --device faderport
python3 -B configs/qt_workflow.py run --device xtouch-one
python3 -B configs/qt_workflow.py run --device xtouch-compact
python3 -B configs/qt_workflow.py run --device bcr2000

# 5. 无头 CLI 与硬件探测（只读）
build/qt/bin/astro-monitor list
build/qt/bin/astro-monitor probe --device faderport --json
build/qt/bin/astro-surface --device faderport --origin simulation --write

# 6. 架构边界检查、FreeCM 清单校验与代码格式化
python3 -B configs/check_boundaries.py
python3 -B configs/validate_repo_commands.py
python3 -B configs/format_repo.py
```

## 文档导航

| 文档 | 内容 |
| --- | --- |
| [ARCHITECTURE.md](ARCHITECTURE.md) | 最终架构、设计原则、12 条长期不变量（INV-01–INV-12）与工程体系 |
| [TODO.md](TODO.md) | 当前现状、剩余待办与外部等待条件 |
| [AGENTS.md](AGENTS.md) | 工作区协作规则、单仓边界与有效决定索引 |
| [FREECM.md](FREECM.md) | VS Code FreeCM 跨平台工作区面板入口 |
| 设备文档 | [BCR2000](devices/bcr2000/README.zh-CN.md) · [X-Touch Compact](devices/xtouch-compact/README.md) · [X-Touch One](devices/xtouch-one/README.md) · [FaderPort v2](devices/faderport/README.md) |
