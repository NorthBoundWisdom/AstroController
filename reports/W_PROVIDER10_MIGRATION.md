# W-6.3 · Pipe 的 BCR Provider 1.0 迁移盘点

只读核对 `robimweld_pipe@85ab97756420105bc33cbda3d5f8f82e278321b0` 的调用方和供应方合同。Pipe 当前仍固定 F 件。

| Pipe 现行调用 | 现有能力与迁移缺口 |
| --- | --- |
| `provider_capabilities`、MCP `tools/list`。`BoundProvider` 校验 Provider ID 与 1.0，F 用显式 `robot/chassis/surface/console` 开关比对冻结目录与描述符。 | 通过 `surface_control_discover` 固定来源、实例、profile、epoch、mapping revision 和能力，并保留 BCR Provider ID 传输校验、单元/部署绑定及角色化目录检查。SDK 支持 `BCR-Provider-Id`，Surface trial 客户端接受 MCP `2025-11-25`／`2026-07-28`。 |
| `get_status`、`list_parameters`、`list_controls`。`controller_bridge` 和 `controller_program_review` 的准备/复核依赖原生双向端点、持久化/诊断/运动门、保护过的参数定义及实际 MIDI 绑定。 | `discover` 提供控制 ID、映射、编码/范围，`snapshot` 提供 link 与已观测值。现行通用合同只发布连接状态和映射标识，双向端点身份、BCR 持久化/诊断/OSC 状态和完整学习绑定无同义字段。迁移须把实际配置/学习映射及这些门禁的可信证据固定在宿主或部署侧。 |
| `console_events`。`ConsoleEvents` 用于启动、读连续事件和提交前核验，要求新鲜、已接受、`source=origin=hardware` 的四路输入。 | 用 `surface_control_events` 与 SDK 游标按 instance/epoch/mapping/link/序列核验，保留两秒时限、全 OFF 后重臂、提交前复核和未知结果不重放。新 epoch 的未观察值保持未知。实体会话拒绝远程 `input`、`renew`、`reset`。1.5 专用输入分页是显式选项。 |
| `create_parameter`（显式 `setup`）；`set_parameters`（状态、进度、链路显示）。`controller_feedback_check` 另经交付诊断 CLI 调用 `provider_capabilities`、`get_status`、`console_diagnostics` begin/end 并回读原生设备。 | 建参数与配绑定由宿主本地配置完成，现行合同无远程配置替代。`surface_control_feedback` 按三个独立显示控制 ID 与声明范围逐项写，须保留 BCR `write` 策略和显示权限；它没有批量事务或参数写后读回语义。现行 Surface 诊断只捕获合同观察和发送证据；原生回读/诊断会话没有等价替代。 |
| `provider_reference_check` 开发验收使用 `provider_state`、`simulation_advance`，经 `ReferenceRobot/ReferenceChassis` 调用 `robot_*`/`chassis_*` 的 `state/command/trace`。`provider_contract` 在固定目录校验范围内，无产品直接调用。 | `surface_control` 没有参考机器人/底盘命令、实际态或 trace。独立的模拟域 `surface_capabilities`、`surface_{robot,chassis}_*` 可承接模型发现、快照、lease/控制、advance 和 trace；显式故障注入与跨单元聚合对比须另由模拟测试覆盖。 |

**保留的旧入口和精确配对。** `artifact.py` 默认 Provider 1.0／SDK 1.0.0；正式 bridge CLI 只接收 v3/v4。当前 F 使用独立 owner FD，三个固定旧 manifest 仅在 v3 显式 `legacy_reproduction=true` 时使用；旧环境 token、`BCR` 会话 MCP 2025-11-25、v1/v2 参数轮询和未见运行入口使用的 `BoundProvider.events()` 需核实调用方后清理。Surface 模拟允许 1.1/1.1.0、1.2/1.2.0、1.3/1.3.0，另仅 F 模拟 manifest 允许 1.3/1.4.0；`v13.py` 另锁历史发布字节。实体只接受 1.4/1.4.0，并锁 F 或历史 E manifest、profile/mapping 和 ZIP 内容。换件要同审 SDK、manifest、角色 schema 与能力词表。

**退役门。** Pipe 先迁 bridge、program review、反馈诊断和参考模拟验收，重做隔离及角色/映射负控，证明停机、换代、过期、部分反馈或未知回执均安全失败，再由 Pipe 确认部署和历史复现用户已迁离。供应方须提供等效的原生诊断路径与可信宿主预检；若部署侧无法满足现有门禁，待裁定的合同请求限于添加只读就绪/路由证明及其失效语义，具体字段由消费者需求确定。本轮只盘点，保持发布接口与 F pin。

源码定位 · Pipe `controller/{bridge,provider,program_review}.py`、`console.py`、`binding.py`、`artifact.py`、`catalogue.py`、`devices.py`、`{surface_sim,surface_hw}/delivery.py`、`tools/{controller_feedback_check,provider_reference_check}.py`；供应方 [Surface Control](../SurfacePlugins/docs/surface-control.md)、[模拟域 tools](../SurfacePlugins/docs/remote-tools.md) 及 O 件 `diagnostics/bcr_device_diagnostics.py`。
