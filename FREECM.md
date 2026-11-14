# AstroController 的 FreeCM 工作区入口

在 macOS 上用 VS Code 打开 `AstroController/`，安装推荐的 FreeCM 扩展，执行 **FreeCM: Show Workflow Panel**。在工作区根面板使用以下命令。

| 操作 | 面板选项 | 内容 |
| --- | --- | --- |
| **Config** | **All Projects (macOS)** | 检查 SurfacePlugins 和 ControlSurfaceKit 的 Swift 包配置，然后配置三个宿主并物化各自锁定的依赖。 |
| **Build** | **All Projects (Debug)** | 依次编译五个 Swift 包的 GUI、服务、命令行工具和库。各仓使用自己的 `build/swiftpm`。 |
| **Run** | **BCR2000**、**X-Touch Compact**、**X-Touch One** | 在 Run 下拉菜单选择一台，再点击 Run。默认选择 BCR2000。所选宿主会生成并运行自己的 Debug `.app`，可在终端按 `Ctrl+C` 停止。 |

先等终端显示 `Workspace configuration is ready.`，再执行 Build 或 Run。锁文件或 Swift 包配置变化后重新执行 Config。三个宿主继续按各自的 Git SHA 锁构建，根面板也会单独编译两个共享包的当前工作副本。

也可以在根目录直接执行同一套入口。

```sh
python3 -B configs/workspace_workflow.py config
python3 -B configs/workspace_workflow.py build
python3 -B configs/workspace_workflow.py run xtouch-compact
```

最后一个参数可换成 `bcr2000` 或 `xtouch-one`。
