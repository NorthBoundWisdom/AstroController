# E 轮：让真实控制台接上 RobimPipe 的真实业务（可执行方案）

更新：2026-11-14。监督维护。裁定编号 **D35**。整体架构见 [ARCHITECTURE.md](../ARCHITECTURE.md)。

## 1. 目标

RobimPipe 是实际落地的业务。它的模拟链已经签收，一直挂着的是实体链：

| Pipe 在等的 | 现状 |
|---|---|
| 真实 BCR2000 经 Provider 进入正式操作员桥（Pipe 文档里的 C03、C05 实体验收） | 自 2026-11-11 起 pending，等实体设备 |
| 真实 X-Touch Compact 的实体支持 | Pipe 明确写着“没有声明”，页面与桥保持不可用 |

E 轮把这两件事需要的**全部开发**做完，并准备好现场清单。开发阶段不连接实机；开发结束、监督验收通过后，由监督和用户一起在两台实机上做最终验收和修复。

此前方案里的“公共硬件包、双设备联动”（`SURFACE_L_PLAN.md` 的 M、N 轮）搁置：Pipe 两车独立，没有这个需求。

## 2. 交付什么

| 编号 | 交付 | 仓库 |
|---|---|---|
| E-A | 控制合同 **1.4**：允许 `source: hardware`；SDK 1.4.0；测试用的假实体宿主；实体场景 fixture；符合性检查器支持实体档案 | SurfacePlugins |
| E-B | BCR：Provider 在硬件源上提供合同 1.4；1.0 实体链在“只观察”缺省下的反馈可见性；现场验收清单；本地交付件 | BCR2000Dev |
| E-C | X-Touch：新的无界面实体服务 `XTouchSurfaceHardware`（只读输入 + 灯与灯环显示，**不能驱动电机、不能换层**）；现场验收清单；本地交付件 | XTouchCompactDev |
| E-P | Pipe：实体链启动方式核对；合同 1.4 的实体消费者与遥操作桥；整链现场清单 | RobimPipe（由 Pipe 窗口做） |

## 3. 合同 1.4 裁定（E-A 照此实现，E-B、E-C、E-P 照此消费）

原则：**实体来源下，远程永远不能注入输入，也永远不能让机构运动。** 输入只来自设备，远程只能读和写显示。

| 条目 | 规定 |
|---|---|
| 版本 | 实体来源的会话宣告 `contract_version: "1.4"`。模拟来源的会话仍宣告 `"1.3"`，发现结果、四个冻结 fixture、1.3 的 schema 示例**逐字节不变** |
| 来源 | `discover` 的 `source` 为 `"hardware"`；能力里有 `hardware`，且与 `simulation` 互斥。事件的 `source` 为 `hardware`，输入事件的 `origin` 为 `hardware`，由可信宿主注入，请求里仍不接受来源字段 |
| 输入 | 档案必须声明 `controls.input_declared`，且**所有控件 `accepts_input: false`**。`surface_control_input` 一律返回 `permission_denied`；`surface_control_renew` 返回 `unsupported_hold`；`surface_control_reset` 返回 `unsupported_tool`。档案不得声明 `input.hold` |
| 设备输入的记录 | 宿主通过可信的内部 API 把解码后的设备输入记入会话，产生 `input` 事件，占用输入序号，照常带 accepted / ignored 及原因。这个 API 不出现在远程工具里 |
| 未知 | 新代次开始时所有输入值为“未知”，`snapshot` 里不出现该控件的值，直到设备真的上报。不用默认值、最近发送值或上一代次的值填充 |
| 链路 | `snapshot` 与 `events` 页新增 `link` 对象：`{"state": "connected" 或 "disconnected"}`。端点断开、恢复、被替换，映射或模式变化，宿主都必须换代；旧代次的请求得到 `stale_epoch`。消费者据此失效关闭 |
| 按住 | 实体按键的按下、松开各是一条事件。没有远程租约。消费者的“按住使能”由 按下事件 + 未见松开 + 代次未变 + `link` 为 connected 共同成立 |
| 触摸 | 推子触摸作为独立的布尔控件上报（按键种类），与位置控件是两个稳定 ID |
| 显示反馈 | `surface_control_feedback` 只允许写不产生机构运动的显示（灯、灯环）。会产生运动的端点（电动推子）在实体档案里**不声明任何反馈种类**，写它返回 `unsupported_feedback`。宿主未开启显示权限时返回 `permission_denied`。反馈被传输层接受只表示已发出，不表示设备已显示 |
| 额度与写入者 | 沿用 1.3 |
| SDK | 1.4.0。缺省只接受 `simulation`；消费者显式声明接受 `hardware` 才能连实体会话。1.0–1.3 的行为不变。1.3 及更早的 SDK 遇到 1.4 或 `hardware` 会拒绝，这是预期的失效关闭 |
| 测试替身 | SDK 仓库提供一个**只用于测试**的假实体宿主（进程内或回环 HTTP），能按脚本产生设备输入、断开、恢复、换代。名字和文档都标明是测试替身，不进运行时的 SDK zip 主包，不得用于任何验收证据 |

## 4. 安全边界（D35）

1. 开发阶段**不连接实机**。全部用 Mock、假 MIDI 服务、假实体宿主验证。现场清单只准备、只用替身演练。
2. X-Touch 实体服务的输出路径只能编码按键灯、灯环显示、灯环样式三类消息。电机 CC 与 Program Change 在该进程里**不可表达**，并有用例证明。
3. BCR 的实体显示反馈必须同时满足：进程以 `--hardware-output write` 启动，且开启了显示反馈权限。缺一即拒绝并可见。
4. 不改设备预设、已学习映射、设备档案；不做 BCL 写入；不通过软件切换设备模式或层。
5. 不改 Provider 1.0 的工具名、Schema、错误语义；不改合同 1.0–1.3 的行为、四个冻结 fixture、已发布的附件。
6. 不删除、不放宽已有测试断言；不用重试、跳过、预期失败标记让检查变绿。
7. 不 push、不打标签、不发 Release。宿主通过本地获取源锁定共享库的本地提交（`SURFACE_PLUGINS_SOURCE=../SurfacePlugins`），推送顺序在最终验收后由用户授权。
8. Pipe 五个子仓库对本工作区只读。本工作区只写 Pipe 根目录的三份 `ASTROCONTROLLER_*.md`。
9. D32–D34 中与本条不冲突的边界继续有效。实机授权（D34）已随 FV 轮结束；下一次连接实机在最终联合验收时由用户当场授权。

## 5. 顺序

```text
E-A（共享合同 1.4）
   └─ 完成后 → E-B（BCR）与 E-C（X-Touch）并行
                  └─ 两者完成、本地交付件就绪 → E-P（Pipe 窗口）
                                                   └─ 监督验收 → 联合实机验收
```

本工作区由根目录窗口按 `prompts/E-MAIN.md` 调度三个 subagent，中途不审查。Pipe 一侧由 RobimPipe 根目录窗口按 `prompts/PIPE-E-MAIN.md` 调度它自己的 subagent。

## 6. 现场清单（各方准备，联合验收时用）

分工不变：agent 操作全部软件；用户只看硬件、按提示动硬件。每一步含命令、要对用户说的话、要问的一个问题、脚本的自动判定。

| 清单 | 内容 | 准备方 |
|---|---|---|
| BCR 1.0 实体链 | 真实 BCR → Provider（`write`）→ 输入事件为 hardware 来源且连续；反馈回写到设备；断开、重连、换映射后的代次（C03、C05 的内容） | E-B |
| BCR 合同 1.4 | 真实 BCR → 1.4 事件、未知值、断开换代、灯环显示反馈 | E-B |
| X-Touch 合同 1.4 | 真实 Compact → 推子位置与触摸、按键、编码器事件；断开换代；按键灯与灯环显示；确认进程从不发电机与换层 | E-C |
| Pipe 流程 | 真实 BCR → 正式操作员桥 → 自有 Mock 平台：准备、启动、暂停、取消；状态回写到设备 | E-P |
| Pipe 遥操作 | 真实 X-Touch（再换 BCR）→ 1.4 遥操作桥 → 自有 Mock 底盘：触摸或按住使能、推速度、松手即停、拔线即停 | E-P |

## 7. 完成标准

- 三个仓库各自的全量检查通过；新增的实机相关测试默认跳过并有明确原因。
- 两个宿主各有一份本地交付件登记在 `deliveries/INDEX.json`，manifest 标明合同 1.4、来源 hardware、SDK 1.4.0。
- 模拟来源的发现结果和四个冻结 fixture 在两宿主上逐字节不变。
- 五份现场清单齐全，并各自用替身演练通过。
- Pipe 一侧：1.4 实体消费者只在“自有 Mock 部署 + 明确的实体现场范围”下可用；正式操作员桥与模拟链的行为不变。

## 8. 文件与发给谁

| 文件 | 发给谁 |
|---|---|
| `prompts/E-MAIN.md` | **AstroController 根目录的窗口**（`/Users/ethan/Documents/AstroController`）。它自己下发 subagent 到三个子目录 |
| `prompts/E-A-surface-plugins.md`、`E-B-bcr-host.md`、`E-C-xtouch-host.md` | 由上面那个窗口派给 subagent，不需要用户粘贴 |
| `prompts/PIPE-E-MAIN.md` | **RobimPipe 根目录的窗口**（`/Users/ethan/Documents/RobimPipe`）。等 E-MAIN 报告完成后再发；它开工前会自己检查供应方的交付说明是否已出现 |
| `prompts/SOLO-XTOUCH-ci-linux-trace.md` | **`/Users/ethan/Documents/XTouchCompactDev` 的窗口**。独立任务，随时可发 |
| `prompts/SOLO-BCR-ci-mcp-integration.md` | **`/Users/ethan/Documents/BCR2000Dev` 的窗口**。独立任务，随时可发 |

两个独立任务与 E 轮互不依赖。它们推送后远端会前进，E 轮的宿主 subagent 开工与提交前会 fetch 并 rebase 自己未推送的提交。
