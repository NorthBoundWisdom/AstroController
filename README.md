# AstroController Monorepo

统一的硬件控制台平台全量仓库（`NorthBoundWisdom/AstroController`）：将共享业务合同、控制器内核、中层基础设施与全部硬件控制台收纳在同一仓库内，按目录独立成包（Multi-Package Monorepo），无跨仓锁文件与重复拉取，同时通过自动化边界检查保证各硬件之间编译期完全隔离。

## 目录结构

```text
AstroController/
├── packages/
│   ├── SurfacePlugins/        # 基础层：共享业务合同、四业务插件、Python SDK 与场景 fixture（macOS + Linux）
│   ├── ControlSurfaceKit/     # 基础层：设备无关的控制器内核（合同、绑定、连接状态、反馈计划与调度）（macOS + Linux）
│   ├── ConsoleCoreMIDI/       # 中层：跨平台 UMP 编解码、端点匹配、自动连接与 CoreMIDI I/O 封装（macOS + Linux）
│   ├── ConsoleCapture/        # 中层：通用 MIDI 帧化、JSONL 录制、离线审阅与电机输出审计（macOS + Linux）
│   ├── ConsoleAppKit/         # 中层：跨平台 ConsoleWorkspace 与 macOS SwiftUI 通用控制台外壳（macOS + Linux）
│   └── ConsoleSurfaceHost/    # 中层：统一 MCP stdio、HardwareRuntime、Capture Review CLI 与 Monitor/JSON 会话（macOS + Linux）
├── devices/
│   ├── bcr2000/               # Behringer BCR2000 宿主、GUI 与 Provider（macOS；便携核心支持 Linux 切片）
│   ├── xtouch-compact/        # Behringer X-Touch Compact 宿主、模拟器与硬件服务（macOS + Linux）
│   ├── xtouch-one/            # Behringer X-Touch One 适配、面板与服务（macOS + Linux）
│   └── faderport/             # PreSonus FaderPort v2 适配、面板与服务（macOS + Linux）
├── configs/
│   ├── manifest.json          # 全部共享包与硬件的统一注册表
│   ├── workflow.py            # 统一构建 / 测试 / 校验 / 启动入口
│   ├── check_boundaries.py    # 单仓架构依赖边界与红线自动化守卫
│   ├── select_ci_targets.py   # CI 变更路径到受影响目标的筛选器
│   ├── new_device.py          # 新硬件脚手架生成器
│   ├── format_repo.py         # 全仓 SwiftFormat + Ruff 统一格式化入口
│   ├── validate_repo_commands.py # FreeCM 清单统一校验脚本
│   ├── restore_git_mtimes.py  # CI 缓存 mtime 恢复脚本
│   └── _vendor/freecm/        # 唯一一份内嵌 FreeCM 清单校验器（MIT）
├── deliveries/                # 冻结交付件（本地未追踪二进制；仅跟踪 INDEX.json）
├── reports/                   # 交接报告、独立审查与实机记录
├── archive/                   # 已结束轮次的归档文档（非现行，不据此开工）
└── .github/workflows/ci.yml   # 按路径过滤的 macOS + Linux 并行矩阵 CI（300 秒预算门）
```

## 常用命令

```bash
# 查看已注册的共享包与硬件
python3 -B configs/workflow.py list

# 检查架构边界与 CI 目标筛选器自测
python3 -B configs/check_boundaries.py
python3 -B configs/select_ci_targets.py --self-test

# 构建 / 测试 / 全量检查单个目标（或 packages / devices / all）
python3 -B configs/workflow.py build faderport
python3 -B configs/workflow.py test xtouch-one
python3 -B configs/workflow.py check faderport
python3 -B configs/workflow.py check all

# 启动某台设备的桌面应用（macOS）
python3 -B configs/workflow.py app faderport
python3 -B configs/workflow.py app xtouch-one
python3 -B configs/workflow.py app xtouch-compact
python3 -B configs/workflow.py app bcr2000

# 全仓代码格式化与格式检查（需要 swiftformat 与 ruff）
python3 -B configs/format_repo.py
python3 -B configs/format_repo.py --check
```

## 接入一台新硬件

使用脚手架自动生成符合单仓规范的最小设备包并登记到 `configs/manifest.json`：

```bash
python3 -B configs/new_device.py <device-id> --name "<Device Display Name>" --register
python3 -B configs/check_boundaries.py
python3 -B configs/workflow.py check <device-id>
```

脚手架会自动接入 `SurfacePlugins`、`ControlSurfaceKit`、`ConsoleCoreMIDI`、`ConsoleCapture`、`ConsoleAppKit` 与 `ConsoleSurfaceHost`；开发者只需在 `devices/<device-id>/Sources/` 中补齐该设备的协议常量、输入解码、显示编码与硬件专属安全策略。各硬件之间禁止互相依赖，保持编译期完全隔离。

## 文档导航

| 文档 | 内容 |
| --- | --- |
| [ARCHITECTURE.md](ARCHITECTURE.md) | 最终架构、设计原则、12 条长期不变量（INV-01–INV-12）与工程体系 |
| [TODO.md](TODO.md) | 当前现状、剩余待办与外部等待条件 |
| [AGENTS.md](AGENTS.md) | 工作区协作规则、单仓边界与有效决定索引 |
| [FREECM.md](FREECM.md) | VS Code FreeCM 工作区面板入口 |
| 设备文档 | [BCR2000](devices/bcr2000/README.zh-CN.md) · [X-Touch Compact](devices/xtouch-compact/README.md) · [X-Touch One](devices/xtouch-one/README.md) · [FaderPort v2](devices/faderport/README.md) |
