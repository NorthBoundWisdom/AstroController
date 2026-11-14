# W 轮 Pipe 交付采用预演

Pipe `robimweld_pipe/main` 取 `85ab97756420105bc33cbda3d5f8f82e278321b0` 的 `git archive`。样件为 `bcr2000-surface-1.3-75b6a2e`、`xtouch-surface-1.4-3b71ef9` 和 X-Touch 独立 `simulation/`。命令、完整哈希和日志留在 `build/w/pipe-dryrun/`。Pipe 继续固定 F 件。是否采用候选件由 Pipe 决定。

F 仓内基线 324 个离线单元测试通过。完整 F 包对照和真实 O 包预演使用同一组 26 个案例，含 22 个模拟加载、事件和 writer 检查及 4 个实体静态加载与角色检查。完整 F 包全过。O 只换目录和 manifest SHA 时，模拟 22 个以 `unsupported_delivery` 拒绝，实体 4 个以 `delivery_unpinned` 拒绝。导出源码与包未修改。网络审计钩子覆盖测试主进程及其 Python 子进程，未运行依赖本机监听的用例或部署脚本。

| 顺序 | 实测门槛 | Pipe 复核位置（相对于 `drivers/bcr_provider/pipe_bcr_provider/`） |
| --- | --- | --- |
| 1 | manifest 不在已登记的范围 | `final_deliveries.py`、`surface_hw/delivery.py::F_PINS`、`surface_sim/delivery.py::SIM_MANIFESTS`。同时复核两个 `teleop_bridge.py` 对专用 display 凭据和模拟 operator writer pin 的适用范围。 |
| 2 | 增加 manifest 后，当前 SDK 版本配对仍拒 1.5.0 | `surface_sim/delivery.py::_pinned_manifest`、`surface_hw/delivery.py::verify`、`sdk` 与归档名。采用 O 后的默认合同仍为模拟 1.3、实体 1.4。 |
| 3 | 增加 1.5.0 后，运行时 SDK 哈希仍与 F 不同 | `final_deliveries.py` 和 `surface_package.py::verified_members`。按候选件登记 SDK ZIP 和共享源码 SHA，按新文件名验证测试 ZIP；其内容 SHA 与 F 相同。 |
| 4 | 增加精确 SDK 和共享来源 SHA 后，包成员白名单仍拒绝 | `surface_package.py::verified_members`。O 增加 `surface_panel_demo/` 的两个 Python 模块和三个 JSON 资产，按精确清单及成员来源审定。 |

逐层在测试进程内临时登记以上精确值后，26 个案例通过，仍校验完整包逐文件及 SDK 成员来源。模拟使用既有 chassis discovery 与内存事件；默认演示映射不能直接代替显式 chassis 场景。实体 BCR 默认仍不满足四角色，候选 `0283a140c7e310a1` 的地图与就绪记录相同，Pipe 的静态候选描述应按新包复核。默认 O discovery、能力词、映射及工具 schema 未观察到语义变化。另行启用合同 1.5 时才会遇到 `events.input_retention`、`surface_control_input_events`、角色 schema 和游标迁移事项，涉及 `surface_sim/{delivery,roles,chassis_roles.schema.json}` 与 `surface_hw/{delivery,roles,follower}.py`。

正式 BCR Provider 1.0 还需独立复核 `controller/provider.py`、`controller/bridge.py` 与 Pipe `tools/controller_bridge.f-final.example.json` 的 schema 4 精确 F pin；Provider schema 和工具兼容登记文件与 F 字节相同。本次证据适用于离线加载和消费者单元行为，正式联机流程、角色枚举、实体执行及硬件资格不在范围内。

## W 件复验

同一隔离源码、同一组 26 个检查，用本轮已登记的 `bcr2000-surface-1.3-c5f5415` 和 `xtouch-surface-1.4-b8f5fa0`（含独立模拟子目录）重跑。严格替 pin 时 26 个都拒绝。依次补齐精确 manifest、SDK 1.5.0 与源码/ZIP 哈希，仍分别见版本或哈希拒绝和 `Unexpected SDK member`。将五个精确新增成员加入临时审定列表后，26 个全过。原包、Pipe 源码、pin 和程序配置均保留，只有隔离副本的测试进程临时接受新的来源。证据见 `build/w/pipe-dryrun/w/`。
