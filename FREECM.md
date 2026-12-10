# AstroController 的 FreeCM 工作区入口

在 macOS 上用 VS Code 打开 `AstroController/`，安装推荐的 FreeCM 扩展，执行 **FreeCM: Show Workflow Panel**，即可在工作区根面板使用以下命令（定义在 [configs/freecm.commands.jsonc](configs/freecm.commands.jsonc)）。

| 操作 | 面板选项 | 内容 |
| --- | --- | --- |
| **Config** | **All Projects (macOS)** | 按 [configs/manifest.json](configs/manifest.json) 校验全部 6 个共享包与 4 台硬件的 `Package.swift` 清单并写入 `build/freecm-configured`。 |
| **Build** | **All Projects (Debug)** | 依次编译全部共享库与硬件宿主（GUI、服务、命令行工具与库），各自使用目录内的 `build/swiftpm`。 |
| **Run** | **FaderPort v2**（默认）、**X-Touch One**、**X-Touch Compact**、**BCR2000** | 在 Run 下拉菜单选择一台设备，编译、打包并运行对应 Debug `.app`（默认 Mock 模式，不打开 MIDI 端口），可在终端按 `Ctrl+C` 停止。 |

先等终端显示 `Workspace configuration is ready.`，再执行 Build 或 Run。所有设备均直接引用同仓 `packages/` 下的共享包，无需锁文件或外部依赖拉取；修改 `configs/manifest.json` 或任意 `Package.swift` 后重新执行 Config 即可。

也可以在根目录直接运行同一套入口：

```sh
python3 -B configs/workspace_workflow.py config
python3 -B configs/workspace_workflow.py build
python3 -B configs/workspace_workflow.py run faderport
```

最后一个参数可换成 `bcr2000`、`xtouch-compact` 或 `xtouch-one`。无界面单包构建、测试与检查推荐使用 [configs/workflow.py](configs/workflow.py)（见 [README.md](README.md)）。
