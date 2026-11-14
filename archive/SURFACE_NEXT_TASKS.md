# Surface 模拟下一轮任务（N 轮：合同 1.2 与底盘纵切前置）

制定：2026-11-12 21:00，监督窗口。执行：用户已授权按本文完成本轮工作，三个 GPT-6.1 Sol high 子代理分别实施 A/B/C，监督审查后按本文顺序快进推送；不打标签、不创建 Release。上一轮（R4 整改、合同 1.1、P3）的记录见 [SURFACE_DEV_PLAN.md](SURFACE_DEV_PLAN.md) 和 [SURFACE_REVIEW_ISSUES.md](SURFACE_REVIEW_ISSUES.md)；本文是**当前要做的事**。

**执行状态：N-A1–A5、N-B1–B4、N-C1–C4 均完成，监督审查通过并快进推送。最终共享8a9f3b3 / BCR caceb4c / XTouch4a1b88d，交付哈希与验证见 [SURFACE_SIMULATION_DELIVERY.md](SURFACE_SIMULATION_DELIVERY.md) 最后一节。本文保留本轮任务规格，不重复开工。Pipe1.2需由消费窗口更新白名单/SDK/schema/映射后再联调。**

三个开发窗口按下表分工，监督窗口负责审查和推送：

| 窗口 | 仓库 | prompt |
| --- | --- | --- |
| A | `SurfacePlugins/` | [prompts/N-A-surface-plugins.md](../prompts/N-A-surface-plugins.md) |
| B | `BCR2000Dev/` | [prompts/N-B-bcr-host.md](../prompts/N-B-bcr-host.md) |
| C | `XTouchCompactDev/` | [prompts/N-C-xtouch-host.md](../prompts/N-C-xtouch-host.md) |

`prompts/` 下不带 `N-` 前缀的三份是历史 prompt，不要再用。

## 1. 起点

| 仓库 | 我们最后推送的提交 | 说明 |
| --- | --- | --- |
| SurfacePlugins | `e527bd0` | 合同 1.1、SDK 1.1.0、fixture v1 与 v1.1、`integrations/pipe` |
| BCR2000Dev | `fbcc04c` | 之后有硬件侧提交，开工先 fetch |
| XTouchCompactDev | `4a00114` | 之后有硬件侧提交，开工先 fetch |

两个宿主都锁共享 `e527bd0`。交付件路径和哈希见 [SURFACE_SIMULATION_DELIVERY.md](SURFACE_SIMULATION_DELIVERY.md) 最后一节。

消费方 Pipe（`/Users/ethan/Documents/RobimPipe`，**只读**）的现状，2026-11-12 20:45 核对：

- 已完成合同 1.1 的只读消费者（它们的 B1）和底盘遥操作桥 `pipe-controller-teleop`（B2，提交 `402356e`）。桥目前只有假主机、假平台、假 MQTT 的单元测试。
- 下一步是整链场景（B3）：用我们的模拟器程序包，在它们自建的 Mock 栈上实际驱动底盘。X-Touch 可以直接做，BCR 被 N-B1 卡住。
- 它们给我们的需求在 `robimweld_pipe/docs/requirements/surface-control-consumer.md`（SC-R01–SC-R08）。SC-R01–03、05–07 上一轮已处理；本轮处理 SC-R04、SC-R08，以及 SC-R05、SC-R06 里需要改 schema 的部分。
- 我们写给它们的文档在 `RobimPipe/ASTROCONTROLLER_ISSUES.md` 和 `ASTROCONTROLLER_TODO.md`。

## 2. 本轮目标

1. **BCR 能装配底盘四角色**（使能、速度、转向、停止，加三路反馈），让 Pipe 的 B3 可以在 BCR 上跑。
2. **合同 1.2**：反馈写入不再和输入抢序号；只读方能看到当前租约；profile 标出哪些控件接受输入。全部是可选的加法，1.1 的请求继续有效。
3. **两个宿主采用 1.2**，重建交付件，两宿主逐步结果一致。
4. 收尾上一轮留下的三件小事（见 N-B3、N-C3、N-A4）。

不在本轮：真实设备 Worker 的整链场景由 Pipe 窗口做（它们的 B3）；实体硬件；版本标签和 Release。

## 3. 合同裁定 D22（合同 1.2）

`contract_version` 升为 `"1.2"`，`schema_version` 保持 1。只做加法：1.1 的请求和响应形状继续有效，新字段都是可选的；旧宿主靠严格解析拒绝新字段。SDK 升到 1.2.0，同时接受 1.1 和 1.2 的宿主。

| 编号 | 裁定 | 对应 |
| --- | --- | --- |
| D22-1 | **反馈写入可以不带序号。** `surface_control_feedback` 的 `expected_sequence` 变成可选。不带时：只校验 `expected`（实例、profile、映射、epoch），不做序号比较，**仍然写一条 feedback 事件并占用一个序号**。带时：行为和 1.1 完全一样。输入、reset 不变，仍然必须带序号。新能力 `feedback.unsequenced` | SC-R08 |
| D22-2 | **输入方的序号冲突是预期行为，SDK 给出明确的处理方式。** 反馈占了序号之后，输入方手里的序号会过期，得到 `stale_sequence`。这次输入**没有被执行**，不是未知结果。SDK 新增 `refresh_sequence()`：只读一次 snapshot 更新本地序号，不重发任何东西；由调用方决定是否用新序号再发一次。文档写清：`stale_sequence` = 确定未执行；传输失败 = 结果未知，仍然不重试 | SC-R08 |
| D22-3 | **事件页带当前租约。** `surface_control_events` 的结果新增可选字段 `holds`（控件 ID → deadline），含义与 snapshot 的 `holds` 相同，没有租约时省略 | SC-R04 |
| D22-4 | **profile 标出可输入的控件。** 描述符新增可选布尔字段 `accepts_input`。省略表示“未声明”（1.1 的行为，按宿主文档）。宿主声明了能力 `controls.input_declared` 时，每个控件都必须带这个字段，并且必须如实：`false` 的控件输入会被拒绝，`true` 的控件在权限齐全时会被接受。该字段计入 `mapping_revision` | SC-R06 |
| D22-5 | **写入者标识本轮不做。** 需要先定身份模型（谁签发、是否与凭据绑定），留到之后。合同文档里保留为 open topic | SC-R05 |
| D22-6 | **fixture 新增 v1.2 文件**，v1 和 v1.1 逐字不变。新场景：不带序号的反馈在输入并发时仍被接受；输入因此得到 `stale_sequence` 后刷新序号再发成功；事件页的 `holds` 随获得、续期、到期变化；`accepts_input: false` 的控件拒绝输入 | — |

监督执行补充：`accepts_input: false` 的共享拒绝优先于宿主层状态；XTouch 只有声明为 `true` 的非活动层输入返回 `ignored/inactive_layer`。当前 Pipe 解析器只认 1.1 和旧能力词表，N-B1 先验证 1.1 的真实角色装配；最终 1.2 若被消费侧版本/能力白名单拒绝，B/C 如实列出 Pipe 所需改动，供应方不修改 Pipe 源码或猴补解析器冒充通过。

对两个宿主的要求：声明 `feedback.unsequenced` 和 `controls.input_declared`；profile 版本升到 1.2；`mapping_revision` 会因为新字段而变化，这是预期的，交付件 manifest 里记新值。

## 4. 任务

### N-A（SurfacePlugins）

| 编号 | 任务 | 完成标准 |
| --- | --- | --- |
| N-A1 | 实现 D22-1 至 D22-4：合同类型、校验、工具描述、schema 生成器和 `docs/surface-control-tools.json`、能力词表 | `swift test` 全过；生成器输出与文档文件逐字一致；1.1 的全部既有测试不改断言仍通过（因版本号变化必须改的逐条列出） |
| N-A2 | fixture v1.2 及其 schema、场景文档（D22-6） | schema 校验脚本通过；v1、v1.1 文件 `git diff` 为空 |
| N-A3 | SDK 1.2.0：反馈默认不带序号（宿主声明了 `feedback.unsequenced` 时）；`refresh_sequence()`；事件游标读取 `holds`；`accepts_input` 校验辅助 | 单测覆盖；对 1.1 宿主的行为不变 |
| N-A4 | `integrations/pipe/pipe_surface_trial.py` 的 `delivery()` 补校验 `schema_version`、`source`、`source_dirty`；BCR 交付件有两份 manifest，脚本对 `manifest.json` 成立即可，文档说明 | 单测覆盖；对两个宿主现有交付件的 manifest 都通过 |
| N-A5 | `docs/surface-control.md` 新增 “Contract 1.2 changes”；更新 Consumer guidance 里对应的 open topic | 每条行为变化都写了 |

N-A1 至 N-A3 审查通过并推送后，监督窗口通知 B、C 新的共享 SHA。

### N-B（BCR2000Dev）

| 编号 | 任务 | 完成标准 |
| --- | --- | --- |
| N-B1 | **可配置的模拟参数集（R4-36）。** 现在 `--simulation-profile` 是写死的配置。新增 `--simulation-configuration <file>`：读一份模拟专用的配置文件，声明参数和控件绑定；只在内存 Mock 下可用，不读写用户配置和数据目录。仓库里附一份底盘示例（使能键、速度轴、转向轴、停止键、速度/转向/停稳三路反馈），控件选择要能被 Pipe 的映射示例装配 | 用示例配置启动后，discover 给出的 profile 里这些控件都有 mapping；Pipe 的 `resolve_chassis_roles`（只读导入）对这个 profile 装配成功；不带该选项时行为与现在完全相同 |
| N-B2 | 采用合同 1.2：锁新共享 SHA；声明两个新能力；每个控件如实给出 `accepts_input`（BCR 的规则是“绑定到可写且未保护的参数才接受”）；反馈不带序号的路径；事件页 `holds` | v1、v1.1、v1.2 三个 fixture 全过；transport 验证覆盖“输入和不带序号的反馈并发” |
| N-B3 | 给 GUI 宿主里“长同步主线程操作会推迟租约到期”这个前提补证据：要么实测并写进文档，要么把到期处理挪到不受主线程长操作影响的位置。交付文档里把这一条写成明确的限制 | 文档有实测数字或修复说明 |
| N-B4 | 重建交付件（两份 manifest 的做法不变），manifest 里带示例配置的 `mapping_revision` | 干净 HEAD、`source_dirty=false`；源树外复核 |

N-B1 不依赖共享包，可以立刻开始。N-B2 等监督通知。

### N-C（XTouchCompactDev）

| 编号 | 任务 | 完成标准 |
| --- | --- | --- |
| N-C1 | 采用合同 1.2：锁新共享 SHA；声明两个新能力；每个控件如实给出 `accepts_input`（X-Touch：活动层的未分配控件和参数绑定控件接受；动作绑定的不接受）；反馈不带序号的路径；事件页 `holds` | v1、v1.1、v1.2 三个 fixture 全过；真实 HTTP 测试覆盖“输入和不带序号的反馈并发” |
| N-C2 | 重建交付件，manifest 字段保持与共享约定一致 | 干净 HEAD、`source_dirty=false`；源树外复核 |
| N-C3 | 在当前最新的硬件侧提交上全量复测模拟器；`accepts_input` 与层切换的关系写进文档（切层后哪些控件可输入是运行时状态，`accepts_input` 描述的是“在其所在层活动时是否接受”） | 测试全过；文档写明 |
| N-C4 | 提供一条底盘示例的启动说明：现有演示配置下，Pipe 示例用的控件（`a.touch.1`、`a.fader.1`、`a.encoder.9`、`a.button.3`，反馈 `a.encoder.10`、`a.encoder.11`、`a.button.4`）各自的 `accepts_input` 和反馈种类，确认 Pipe 的映射示例在 1.2 profile 下仍能装配 | Pipe 的 `resolve_chassis_roles`（只读导入）装配成功，或列出它需要改的地方 |

N-C3 可以立刻开始。N-C1 等监督通知。

## 5. 顺序

```text
立刻开始   A：N-A1 → N-A2 → N-A3 → N-A4 → N-A5
           B：N-B1、N-B3
           C：N-C3
A 审查通过并推送后
           B：N-B2 → N-B4
           C：N-C1 → N-C2 → N-C4
两宿主推送后
           监督：比对三个 fixture 的逐步结果；回填 RobimPipe/ASTROCONTROLLER_TODO.md；更新交付记录
```

## 6. 每个窗口都要遵守的规则

来自 [AGENTS.md](../AGENTS.md)，尤其是 D6、D19、D20、D21 和第 7 节。最容易出错的几条：

- **只改自己的仓库。** 另外两个仓库和 RobimPipe 只读。`/Users/ethan/Documents/BCR2000Dev`、`/Users/ethan/Documents/XTouchCompactDev` 是硬件开发的检出，不读不写。
- **硬件侧在往同一个远端推送。** 开工和提交前 `git fetch origin`。落后且没有本地提交时只 `git merge --ff-only`；已有本地未推送提交时，把它们 rebase 到 `origin/main`，冲突里保留硬件侧的语义，判断不了就停下报告；rebase 后重跑全量测试。不 merge，不 stash，不改写已推送的提交。
- **不 push，不打标签。** 提交留在本地，监督窗口审查后推送。
- **不改宿主的硬件部分**：`TODO.md`、`TODO_HISTORY.md`、硬件验收文档、MIDI 协议、硬件映射、电机和灯、设备预设。模拟相关文档只写 `docs/SURFACE_*.md`。
- **不删除、不放宽已有测试断言。** 因合同变化必须改的，在交接里逐条列出原因。
- **每个提交单独检出都要能编译和通过测试。** 上一轮有一个提交做不到，以后会妨碍 `git bisect`。
- **凭据不进文件、不进报告、不进回复。** 读含凭据的状态文件时只取需要的字段。
- **不碰机器上别人正在运行的容器**（名字形如 `pipe-dev-*`）和已有的数据卷。本轮不需要启动 Pipe 平台。
- **交接**：做完在 `reports/A.md`、`reports/B.md` 或 `reports/C.md` 末尾追加一节（只追加）：任务编号、提交哈希、改了什么、跑了哪些检查和结果、没验证的部分、有意的行为变化、偏离本文的地方和原因。测试数量如实写，包括失败和跳过。

## 7. 监督窗口的审查清单

- 读实际 diff，不只读交接。
- 共享包：没有宿主名、设备名、Pipe 业务名漏进去；1.1 的行为没有被悄悄改变；v1、v1.1 fixture 逐字未变。
- 宿主：改动只在模拟路径；`accepts_input` 与实际拒绝/接受行为一致（抽查三个控件）；Provider 1.0、X-Touch 旧工具、硬件路径没有变化。
- 两宿主锁同一共享 SHA；三个 fixture 的逐步语义字段差异为 0。
- 交付件 manifest 的哈希由监督复算；`source_commit` 等于已推送的 HEAD。
- 推送前 fetch 确认是快进；推送后 `ls-remote` 与本地一致。先推 SurfacePlugins，再推宿主。

## 8. 完成后

监督窗口更新：`SURFACE_REVIEW_ISSUES.md`（R4-36、R4-37 的状态）、`SURFACE_SIMULATION_DELIVERY.md`（新版本和哈希）、`AGENTS.md` 第 6 节的当前阶段、`RobimPipe/ASTROCONTROLLER_TODO.md` 第 3、4 节。
