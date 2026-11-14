# AstroController Monorepo

统一的硬件控制台平台全量仓库（`NorthBoundWisdom/AstroController`，方案 B）：把共享库与全部硬件控制台收纳在同一仓库内，按目录独立成包（Multi-Package Monorepo），无需跨仓锁文件与重复拉取，同时保持各硬件之间编译期完全隔离。

## 目录结构

```text
AstroController/
├── packages/
│   ├── SurfacePlugins/        # 共享业务合同、插件、SDK 与场景 fixture（原 e0835ce）
│   └── ControlSurfaceKit/     # 设备无关的控制器内核（原 b881686）
├── devices/
│   ├── bcr2000/               # Behringer BCR2000（原 d8dde2e）
│   ├── xtouch-compact/        # Behringer X-Touch Compact（原 56c7ddd）
│   ├── xtouch-one/            # Behringer X-Touch One（原 874d89c）
│   └── faderport/             # PreSonus FaderPort v2（原 e941bc1）
├── configs/
│   ├── manifest.json          # 全部包与硬件的统一注册表
│   ├── workflow.py            # 统一构建 / 测试 / 校验 / 启动入口
│   └── select_ci_targets.py   # CI 变更路径到受影响目标的筛选器
└── .github/workflows/ci.yml   # 按路径过滤的并行矩阵 CI（300 秒预算门）
```

> 说明：6 个原仓库均以完整 Git 历史合入（保留原始提交 SHA）。各硬件目录内当前保留原有代码结构，公共 UI 壳、CoreMIDI 与脚本的去重重构将在后续按需推进。

## 常用命令

```bash
# 查看已注册的共享库与硬件
python3 -B configs/workflow.py list

# 构建 / 测试单个目标（或 packages / devices / all）
python3 -B configs/workflow.py build faderport
python3 -B configs/workflow.py test xtouch-one
python3 -B configs/workflow.py check faderport
python3 -B configs/workflow.py check all

# 启动某台设备的桌面应用（macOS）
python3 -B configs/workflow.py app faderport
python3 -B configs/workflow.py app xtouch-one
```

## 接入一台新硬件

1. 在 `devices/<new-hardware>/` 下创建独立的 `Package.swift`，直接引用同仓公共库：
   ```swift
   dependencies: [
       .package(path: "../../packages/ControlSurfaceKit"),
       .package(path: "../../packages/SurfacePlugins"),
   ]
   ```
2. 在 `configs/manifest.json` 的 `devices` 数组中登记一行即可自动接入统一命令与路径过滤 CI。
3. 各硬件之间禁止互相依赖，保持编译期隔离。
