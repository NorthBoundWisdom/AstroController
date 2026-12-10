# AstroController 的 FreeCM 工作区入口

在 macOS、Linux 或 Windows 上用 VS Code 打开 `AstroController/`，安装推荐的 FreeCM 扩展，执行 **FreeCM: Show Workflow Panel**，即可在工作区根面板使用以下命令（定义在 [configs/freecm.commands.jsonc](configs/freecm.commands.jsonc)）。

| 操作 | 面板选项 | 内容 |
| --- | --- | --- |
| **Config** | **macOS Qt6 (Ninja)** / **Linux Qt6 (Ninja)** / **Windows Qt6 (Ninja)** | 通过 [configs/dependencies.py](configs/dependencies.py) 物化锁定版 `NorthBoundWisdom/GeoControls`，自动探测本机 Qt 6.8+/6.12 SDK 并运行 CMake 配置。 |
| **Build** | **Build All (macOS / Linux / Windows Qt6)** | 编译全部 C++20 分层库、四台隔离设备适配器、无头 CLI（`astro-surface` / `astro-monitor` / `astro-review`）与桌面应用 `AstroControllerQt`。 |
| **Test** | **Full Test Suite** | 执行全量 CTest（含 `Qt6::QuickTest`）、4 面板无头 `--smoke-quit` 与 Python CLI 端到端集成测试。 |
| **Run** | **FaderPort v2**（默认）、**X-Touch One**、**X-Touch Compact**、**BCR2000** | 构建并启动 `AstroControllerQt`（默认 Mock 模式 + Listen-Only 锁定，不向物理设备发字节）。 |
| **Package** | **macOS / Linux / Windows Qt6 ZIP** | 打包桌面应用与 CLI 工具至 `build/package/`。 |

本机 SDK 或 `GeoControls` 自定义路径可通过根目录未入库的 `build.local.json`（模板见 [configs/build.local.example.json](configs/build.local.example.json)）配置，支持 `ASTROCONTROLLER_QT_PREFIX`、`GEOCONTROLS_SOURCE_ROOT`、`CMAKE_PREFIX_PATH` 与 `VCPKG_ROOT`。

也可以在终端直接调用同一套脚本：

```sh
python3 -B configs/qt_workflow.py config --configuration Release
python3 -B configs/qt_workflow.py build --configuration Release
python3 -B configs/qt_workflow.py test --configuration Release
python3 -B configs/qt_workflow.py run --device faderport
```
