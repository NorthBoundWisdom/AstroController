# Surface 模拟后续开发计划（R4 整改 → 合同 1.1 → S5）

建立：2026-11-12。问题清单见 [SURFACE_REVIEW_ISSUES.md](SURFACE_REVIEW_ISSUES.md)，总排期见 [TODO.md](../TODO.md)，裁定 D19/D20 已写入 [AGENTS.md](../AGENTS.md)。

## 0. 分工背景

- `/Users/ethan/Documents/BCR2000Dev`、`/Users/ethan/Documents/XTouchCompactDev` 是**硬件本体开发**检出（例如 XTouch 踏板、参数持久化、电机门 `4d91cec`），与本工作区推送到同一远端。本工作区只做 **Surface 模拟与业务对接**，不读写那两个检出，也不修改设备本体逻辑（MIDI 协议、硬件映射、电机/灯、启动读回、设备预设）。
- 本工作区三个检出：`SurfacePlugins`（A）、`BCR2000Dev`（B）、`XTouchCompactDev`（C）。

## 1. 阶段

```text
P1（并行）  A：共享合同1.1 + SDK/schema/fixture/集成示例收归共享包
            B：BCR 宿主侧缺陷 R4-01/02/13–18/24
            C：XTouch 宿主侧缺陷 R4-19–23/27（含新基线复验）
              │ 监督逐 diff 审查 A
P2（并行）  B、C：锁定 A 的同一新 SHA；采用 mapping_revision/能力词表/数值规范化/hold；
            从受管依赖打包 SDK/schema/fixture，删除本仓副本；跑 1.1 场景；重建交付件
              │ 监督审查 + 两宿主同场景语义一致
P3（需用户决定后）S5 设备 Worker 纵切：Pipe 底盘 → 既有原生 Mock CAN，deadman 用 input.hold
```

P1 中 B/C 的工作不依赖 A；P2 依赖 A 审查通过。P3 需要 Pipe 侧适配（Pipe 源码只读，先列文件清单）以及推送授权。

## 2. D19 合同裁定（P1-A 实现，P2 宿主采用）

合同版本从 `1.0` 升为 `1.1`，只做**可选、加法**变更。旧请求按 1.0 语义仍被接受；新字段由严格解析在旧宿主上拒绝（fail closed）。

1. **旧 mock 输入与新合同互斥（R4-01）。** 宿主启用 surface control 后，旧的模拟输入工具（BCR `console_mock_input`）返回 `permission_denied`，消息指向 `surface_control_input`。未启用时 Provider 1.0 行为完全不变。所有模拟输入必须走 CAS 栅栏。
2. **mapping_revision（R4-06）。** 共享包提供 `ControlProfile.mappingRevision`：对每个控件的 `id/input_kind/encoding/range/feedback_range/feedback_kinds/mapping/hold` 做规范化 JSON（sortedKeys），取 FNV-1a 64 位，输出 16 位小写 hex。宿主必须使用它，不得用随机值。`validateExpected` 的顺序改为 instance → profile → **mapping → epoch**，使“映射变了”与“只是换代”可区分。epoch 仍在任何换代时更换。
3. **能力词表（R4-07）。** 登记值：`simulation`、`controls.stable_ids`、`controls.layered`、`input.absolute`、`input.relative`、`input.button`、`input.hold`、`feedback.value`、`feedback.indicator`。宿主私有能力必须以 `x.<host>.` 为前缀（如 `x.bcr.indicator_blink_as_on`）。`validate()` 拒绝未登记且无前缀的值，并检查一致性：出现某类 input/feedback 的控件就必须声明对应能力，声明 `input.hold` 就必须至少有一个控件带 hold 描述。
4. **数值规范化（R4-08）。** 会话在 seed/record 时把数值规范为：整数值且在 Int 范围内用 `.number`，否则用 `.double`；事件 `value` 同样规范化。提供 `SurfaceControlSession.isUnchanged(_ input:) -> Bool` 供宿主判断 no_change，宿主不再自行比较 JSONValue。
5. **input.hold（R4-12，S5 前置）。**
   - 描述符新增可选 `hold: {rest_value, max_hold_s}`；`rest_value` 必须在输入编码/范围内；`max_hold_s` 取值 (0, 10]。
   - `surface_control_input` 新增可选 `hold_s`（(0, max_hold_s]）。控件没有 hold 描述时返回 `unsupported_hold`。以非 rest 值接受的带 hold 输入，到期时间为 `time + hold_s`；输入 rest 值则清除该 hold。事件新增可选 `hold_deadline`。
   - 新工具 `surface_control_renew({expected, control_id, hold_s})`：**不消耗 sequence、不写事件**（与 D14 的静默记账一致）。只有当前持有 hold 且未到期的控件才能续期，返回 `{control_id, hold_deadline, server_time}`；已到期或未持有返回 `hold_expired`。续期需要宿主的 input 许可并计入写预算。
   - 到期处理：共享包提供纯函数 `dueHoldExpiries(at:)`，返回需要回到 rest 的控件；宿主先把 rest 值作用到自己的引擎，再调用 `recordHoldExpiry(controlID:mappedValue:at:)`，记一条 `input/accepted/origin remote/reason "hold_expired"` 事件。**只要存在 deadline ≤ t 的未处理到期，任何时刻为 t 的读写都抛 `hold_expiry_pending`**，保证宿主必须先处理到期，否则 fail closed。reset 清除全部 hold。
   - 宿主须在没有请求时也按自身单调时钟推进到期：BCR 使用 MainActor 定时任务，XTouch 让 accept 循环带超时 poll。
   - fixture 新增 hold 场景（获得、续期、到期回 rest、到期后续期被拒、到期未处理时读写被拒、reset 清除），新增 `advance` 操作（注入时钟推进并要求宿主处理到期）。
6. **SDK 与交付物唯一来源（R4-05/09/10/11/25）。**
   - SurfacePlugins 新增 `clients/python/surface_control/`（SDK 1.1.0，标准库实现）及其 unittest；`docs/` 中的 schema 与 `fixtures/` 是唯一来源；`integrations/pipe/pipe_surface_trial.py` 及其测试作为集成示例，不进通用 SDK zip，文档写明演练进程即实例 owner、需要 reset 许可（R4-25）。
   - SDK 中性化：`Client.discover(profiles=None, versions=...)` 的 profile 白名单由调用方传入；接受合同 `1.0`/`1.1`。`EventCursor` 负责续号、gap、epoch、新鲜度。`BinaryRoleCursor(mapping)` 接受任意角色名，按所绑定控件的 range 中点二值化，不写死 0..127。`CommandCursor` 保留为四角色的兼容包装。删除 `readback`。新增 `renew()` 与可选的 hold 续期辅助（不自动重试）。
   - 宿主在 P2 从受管依赖（BCR `build/seed/SurfacePlugins`，XTouch `build/dependencies/SurfacePlugins`）复制 SDK/schema/fixture 打包，删除 `Clients/Python/surface_control`、`Schemas/SurfaceControl`、`SOURCE.json` 及演练示例副本，并在 manifest 中记录共享 revision 和逐文件 hash。
7. **XTouch 层选择（R4-19）。** 物理 A/B 层键作为公开 button 控件（`global.layer.a`/`global.layer.b`），按下即为一次普通 input 事件。切层**不换 epoch**（控件 ID 与映射解释不变，只是非活动层输入被 ignored）。硬件侧已加入的踏板可作为 `a|b.expression.1`（absolute）/`a|b.footswitch.1`（button）加入 profile。profile 版本升为 `1.1`。

## 3. D20 与硬件开发并行的仓库纪律（R4-26/27/28）

- 开工和提交前执行 `git fetch origin`。若本地落后且无本地提交，只做 `git merge --ff-only`；若已分叉，**不 rebase、不 merge、不 push**，在交接记录中报告，由监督与用户处理。
- 不改 host 仓的 `TODO.md`、`TODO_HISTORY.md`、硬件验收文档（NATIVE_ACCEPTANCE、MIDI_PROTOCOL、硬件清单）和设备本体代码。模拟相关文档只写 `docs/SURFACE_*.md` 与 `reports/`。
- 不推送、不打标签（D6）。远端推送顺序固定为：**先推 SurfacePlugins，再推锁定它的宿主**。当前远端宿主已锁定未推送的 `53f2086`（R4-26），需要用户授权推送共享 main。

## 4. 任务书

### P1-A（SurfacePlugins，开发者 A）

实现 D19-2 至 D19-6：合同 1.1 类型/校验/工具描述/schema 生成与 `docs/surface-control-tools.json` 更新、hold、数值规范化、能力词表、mappingRevision、fixture 增补 hold 场景及 schema、`clients/python` SDK 1.1.0 和测试、`integrations/pipe`。保持 Foundation-only、Sendable、注入时间。每条行为变化写入 `docs/surface-control.md`。验收：`swift test`、`configs/check_boundaries.py`、schema 校验脚本、`python3 -m unittest`（SDK 与集成示例）。按主题分多个 Conventional Commit，交接写入 `reports/A.md`。

### P1-B（BCR2000Dev，开发者 B）

先在当前锁 `53f2086` 上修复 R4-01、R4-02、R4-13 至 R4-18，核实 R4-24。每项配回归测试；旧 Provider 1.0 Schema、错误语义和 14 组黑盒不得变化（R4-01 仅在显式启用 surface control 时生效）。不改 host TODO.md、硬件文档、设备本体代码。交接写入 `reports/B.md`。

### P1-C（XTouchCompactDev，开发者 C）

先在含 `4d91cec` 的新基线上构建并跑全量测试（R4-27），再修复 R4-19 至 R4-23。R4-19 按 D19-7 实现层选择，并可加入踏板控件；需要依赖共享 1.1 的部分（mappingRevision、能力词表）留到 P2。交接写入 `reports/C.md`。

### P2-B / P2-C（A 审查通过后）

锁定 A 的新 SHA（两宿主同一 SHA）；采用 D19-2 至 D19-6；宿主实现 hold 到期推进与 `surface_control_renew`；从受管依赖打包并删除副本；运行 1.1 fixture 全部场景并在报告中给出逐步结果；在本地重建交付件（manifest `dirty=false`，source 为当前 HEAD）。

### P3（S5，待用户决定）

Pipe 底盘纵切：模拟控件（`input.hold` 作 deadman）→ 公开平台租约/明确 Worker → 既有原生 Mock CAN → 模拟速度/转向/停稳 → Surface 反馈。开工前先给出 Pipe 侧需改动的文件清单，并取得用户对修改 Pipe 仓库的明确授权。

## 5. 完成标准

- SURFACE_REVIEW_ISSUES 中 P1/P2 项全部 `closed`，每项都有提交、测试和审查记录。
- 两宿主锁定同一共享 SHA；SDK/schema/fixture 在两份交付件中与共享源逐字节相同。
- 1.1 fixture 在两宿主语义结果一致（hold 场景含到期、续期拒绝、到期未处理拒绝）。
- Provider 1.0 / XTouch 旧 3 工具 / 共享 `surface_` 业务工具行为不变；硬件文档与 C03/C05 状态未被改动。
