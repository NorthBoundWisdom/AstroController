# Surface 模拟下一阶段规划（T 轮起）

制定：2026-11-13 01:40，监督窗口。上一阶段（M、Q、R）的规格和状态在 [SURFACE_ROADMAP.md](SURFACE_ROADMAP.md)，裁定在 [SURFACE_Q_TASKS.md](SURFACE_Q_TASKS.md)，交付件和哈希在 [SURFACE_SIMULATION_DELIVERY.md](SURFACE_SIMULATION_DELIVERY.md)。本文是**接下来要做的事**。

## 1. 现状

阶段已收尾，见 [AGENTS.md](../AGENTS.md) 当前状态。

| 仓库 | 已验收的交付提交 | 内容 |
| --- | --- | --- |
| SurfacePlugins | `c6b3083` | 合同1.3/SDK1.3.0、四fixture保持；新增live checker/版本矩阵/文档 |
| BCR2000Dev | `d8e15a4` | `deliveries/bcr2000-surface-1.3-d8e15a4`，通用独立XCTest进程与严格证据校验 |
| XTouchCompactDev | `83f6c2b` | `deliveries/xtouch-surface-1.3-83f6c2b`，Mac及同CI Linux6.2.4验证 |

- 三个指定SHA远端CI均completed/success，两宿主同锁完整共享c6b3083。root下载B539条真实child stdout/两XML重新验证，详情和run链接见第9节及交付记录。
- 本轮从旧冻结ed213e1/885e412分别ff到硬件4bb5939/72e4e64后全量回归；后续硬件推送仍按D20，不把未审后继冒充本轮资格。
- 新统一出口及INDEX全部5条已复算；最终T仅B d8e/C83f，B bfa/069、C953是保留阶段库存。旧M1.2两份继续给Pipe用，未改pin或删除。
- Pipe D29 bundle已签收：1.2 strong peer7/7、1.3四单车抽样4/4，原单车故障矩阵带D30明示not_recorded例外签收；详见reports/P_REVIEW.md最新D29 / V-1签收。
- R7/R8本轮供应方任务已关闭；R5-11/V-F01已随D30带例外签收关闭；R5-13（多凭据）仍按D25延后；U仅起草推荐值。V-4按V3修正语义已执行：5删/0保留/45,227,253逻辑bytes；其他28项匹配V2整树指纹，统一出口及1.2 pin未变。

- D29-2(a)(b)(c)已全部满足，V-1按D30带例外签收；X2与勘误1/2明确授权的三仓冻结提交/标签/附件已正式发布并下载复核。

## 2. 这一阶段的思路

合同功能已经够 Pipe 用了，接下来不再加合同字段。重点转到三件事：

1. **让别人能独立验证和使用**：给交付件配一个可以自己跑的符合性检查；交付件有固定的存放位置和索引，不再散落在三十多个 build 目录里。
2. **防止已经做对的东西退化**：SDK 对旧版本宿主的兼容、两个宿主对旧版本客户端的兼容、依赖升级后的回归，都放进 CI。
3. **为发布做好准备**：版本规则、变更记录、发布检查清单先写好；等 D25 的三个条件满足再向用户申请授权。

## 3. 裁定 D28

| 编号 | 裁定 |
| --- | --- |
| D28-1 | **这一阶段不改合同。** `contract_version` 保持 1.3，四个协议 fixture 逐字不变。发现合同缺口只登记，不实现 |
| D28-2 | **符合性检查器放在共享包里。** 一个只用标准库的命令行工具，对着一个正在运行的宿主（地址、token、实例 ID）跑协议 fixture 里标为可以走真实传输的场景，输出机器可读的报告。它和 SDK 一起随交付件发布。需要注入时钟的场景标为跳过并写明原因，不算通过 |
| D28-3 | **交付件有固定出口。** 每个宿主的打包脚本支持一个统一的输出根目录（工作区根下的 `deliveries/`，不进 git），目录名带合同版本和主机提交；根目录有一份索引 `deliveries/INDEX.json`，列出每个交付件的路径、manifest 哈希、合同版本、主机提交、共享包版本、生成时间。旧的 build 目录不删，由监督在本轮结束后统一清理 |
| D28-4 | **兼容矩阵进 CI。** 共享包：SDK 1.3.0 对 1.0、1.1、1.2、1.3 四种宿主行为的测试必须齐全。两个宿主：用交付件里冻结的旧 SDK（1.1.0、1.2.0）对着当前宿主跑一遍往返，证明旧客户端还能用 |
| D28-5 | **版本规则和变更记录。** 共享包新增一页版本规则（合同版本、SDK 版本、profile 版本、`mapping_revision` 各自什么时候变、谁来变）和一份按版本的变更记录（从现有 “Contract 1.x changes” 整理，不新写内容）。两个宿主各自的模拟文档指向它 |
| D28-6 | **发布检查清单先写，不执行。** 一份清单文档，列出打标签前要逐项确认的事。打标签和创建 Release 仍然需要用户当次授权 |
| D28-7 | **硬件侧后继提交的回归。** 每个宿主在最新的 `origin/main` 上重跑模拟相关的全部检查，确认硬件窗口的新提交没有破坏模拟；有破坏只修模拟一侧 |


## 3A. 裁定 D29（用户2026-11-13）

- **D29-1**：Pipe可在24GiB Docker VM内并行两辆新自有临时车跑P3 strong peer，P7同类peer共用授权；由Pipe Root调度/端口/归属/清理，不动release R3常驻A/B，不放宽TTL/断言。供应方只下发不启停/连接资源；连续开盖接电条件未授权。
- **D29-2**：“Pipe整链跑通”同时要求(a)1.2整链及故障矩阵含strong双车隔离，V-1签收；(b)T轮1.3 live checker两host各88pass/197明确skip/0fail；(c)Pipe自行采用1.3后，用T件两host各release/operator_kill共4单车抽样，实际停稳与不重放成立。P_REVIEW须同时有1.2签收和1.3抽样核对；之后仍需用户当次tag/Release授权。
- **D29-3**：用户已批准精确5个旧目录43.13MiB，逐项hash/lsof/文档引用/INDEX及git/路径检查，任一不符即保留。其他28目录、统一出口阶段件和构建缓存不动；proof记录执行结果。

| D29-2 子条件 | 当前状态 |
| --- | --- |
| (a) 1.2整链/完整故障含strong peer且V签收 | 已满足：D30/X2勘误2，strong peer7/7与原故障矩阵带明示not_recorded例外签收 |
| (b) 1.3供应方两host live checker 88/197/0 | 已满足，T轮证据保持 |
| (c) Pipe采用1.3后四个单车抽样 | 已满足：fe570fb用T件两host各release/operator_kill，4/4通过 |

## 4. T 轮任务与完成标准（已验收，过程见第9节）

| 窗口 | 仓库 | prompt |
| --- | --- | --- |
| A | `SurfacePlugins/` | [prompts/T-A-surface-plugins.md](../prompts/T-A-surface-plugins.md) |
| B | `BCR2000Dev/` | [prompts/T-B-bcr-host.md](../prompts/T-B-bcr-host.md) |
| C | `XTouchCompactDev/` | [prompts/T-C-xtouch-host.md](../prompts/T-C-xtouch-host.md) |

**T-A（SurfacePlugins）**

| 编号 | 任务 | 完成标准 |
| --- | --- | --- |
| T-A1 | 符合性检查器（D28-2）：`clients/python/surface_conformance/`，命令行入口；读协议 fixture，按角色映射文件把逻辑角色对到宿主控件；对真实宿主执行可执行的场景；输出报告（每步通过、失败、跳过及原因） | 单测用内存假宿主覆盖通过、失败、跳过三种；报告格式有 schema；不改 fixture |
| T-A2 | 兼容矩阵（D28-4 的共享包部分）：整理 SDK 测试，使 1.0、1.1、1.2、1.3 四种宿主行为各有一组明确命名的用例；缺的补上 | 测试文件里能按版本找到用例；CI 通过 |
| T-A3 | 版本规则与变更记录（D28-5）：`docs/versioning.md`、`CHANGELOG.md` | 内容与现有合同文档一致，不引入新承诺 |
| T-A4 | 发布检查清单（D28-6）：`docs/release-checklist.md` | 清单可逐项执行；写明哪些步骤需要用户授权 |
| T-A5 | 交付约定补充（D28-3）：`docs/surface-control-delivery.md` 加上目录命名和索引文件的字段约定；符合性检查器列入交付件应包含的文件 | 两个宿主可据此实现 |

**T-B（BCR2000Dev）**

| 编号 | 任务 | 完成标准 |
| --- | --- | --- |
| T-B1 | D28-7：快进到最新 `origin/main`，重跑模拟相关的全部检查 | 结果如实记录；有回归只修模拟一侧 |
| T-B2 | D28-3：打包脚本支持统一输出根目录和索引（等 T-A5 的约定） | 生成的目录名和索引条目符合约定；重复打包同一提交不产生重复条目 |
| T-B3 | D28-4：用交付件里冻结的 SDK 1.1.0 和 1.2.0 对当前宿主跑往返，放进传输验证脚本 | 旧客户端的输入、反馈、事件读取都成功；失败就是兼容性回归 |
| T-B4 | 交付件带上符合性检查器和 BCR 的角色映射文件；对自己的交付件跑一遍，报告随证据保存（等 T-A1） | 报告里通过和跳过的数量与进程内 fixture 的结果对得上 |
| T-B5 | 模拟文档指向共享包的版本规则；整理 `docs/SURFACE_SIMULATION.md`，把已经过时的 1.1、1.2 过渡说明移到一节“历史” | 当前行为的说明里不再混着过渡期内容 |

**T-C（XTouchCompactDev）**

| 编号 | 任务 | 完成标准 |
| --- | --- | --- |
| T-C1 | D28-7：快进到最新 `origin/main`，重跑模拟相关的全部检查（Mac 和 Linux 两条 CI 线对应的命令） | 同 T-B1 |
| T-C2 | D28-3：打包脚本支持统一输出根目录和索引（等 T-A5） | 同 T-B2 |
| T-C3 | D28-4：用冻结的 SDK 1.1.0 和 1.2.0 对当前模拟器跑往返，放进真实 HTTP 测试并进 Linux CI | 同 T-B3 |
| T-C4 | 交付件带上符合性检查器和 XTouch 的角色映射文件；对自己的交付件跑一遍（等 T-A1） | 同 T-B4 |
| T-C5 | 模拟文档指向共享包的版本规则；整理 `docs/SURFACE_SIMULATOR.md` 的历史说明 | 同 T-B5 |

顺序：

```text
立刻开始   A：T-A5 → T-A1 → T-A2 → T-A3 → T-A4
    B：T-B1、T-B3、T-B5
    C：T-C1、T-C3、T-C5
A 的 T-A5、T-A1 审查通过并推送后
           B：T-B2、T-B4        C：T-C2、T-C4
最后        监督：核对三仓 CI；复算索引里的哈希；用符合性检查器的两份报告做跨宿主比对；清理旧 build 目录
```

规则、交接格式沿用 [SURFACE_NEXT_TASKS.md](SURFACE_NEXT_TASKS.md) 第 6 节和 D23-1（交接里要有远端 CI 结果）。开发窗口不 push，不打标签。

## 5. 监督窗口自己的工作

| 编号 | 工作 | 前置 |
| --- | --- | --- |
| V-1（已带例外签收） | **P-3：核对 Pipe 的整链报告。** 按 `reports/P_REVIEW.md` 的清单逐项核对：报告引用的交付件哈希、主机提交、profile 版本、`mapping_revision` 与我们的记录一致；松手、掉线不续期、租约到期三种情况都有 Mock 实际停稳的证据；A、B 两车互不影响；反馈被拒绝次数和输入重发次数有记录 | Pipe 交出报告 |
| V-2 | Pipe 在需求记录里新提的条目（SC-R09 起）：登记、裁定、排进下一轮 | Pipe 提出 |
| V-3 | T 轮审查：读 diff、核对 CI、复算索引哈希、跨宿主比对符合性报告 | 各窗口交接 |
| V-4 | 清理精确5项目录：按V3检查无运行位置/交付来源/pin/测试输入/验收证据依赖；清理管理记录不阻断，不明上下文保留 | D29-3持续有效，V3已5删/0保留/45,227,253 bytes；其他28匹配V2，见cleanup-proof-v3.json |
| V-5 | 维护 `RobimPipe/ASTROCONTROLLER_*.md`：交付件位置变了要同步；Pipe 采纳的条目标记为已并入 | 持续 |

## 6. 之后各轮（先写内容和前置，条件满足再出 prompt）

| 轮次 | 内容 | 前置 |
| --- | --- | --- |
| U：已只起草 | prompts/U-surface-guidance.md；expiry→0约0.23–0.27秒，候选hold约0.2秒、续期约hold/3，合同1.3/fixture不变，已发布附件不改 | D30授权起草完成，待用户确认；未下发/执行 |
| W：多凭据 | 宿主支持多个凭据，各自对应一个写入者标识和独立的许可开关，让只读方能区分“操作者”和“桥”。完整满足 SC-R05 | Pipe 在需求记录里写出具体用例（D25-4） |
| X：已正式发布 | SurfacePlugins v1.3.0、BCR v0.2.0、XTouch0.2.0；指定冻结提交与附件已发布/下载复核，Pipe自行改pin | D30 / X2及勘误1/2已执行，D29-2(a)(b)(c)满足 |
| Y：第二个项目 | 用符合性检查器和最小消费者示例接一个不是 Pipe 的项目，验证合同没有带进 Pipe 的假设 | 用户确定项目 |
| Z：遥测和批量反馈 | 多个显示值一次原子写入；外部遥测通道 | 有具体消费需求。Pipe 计划里的 P4（运动中的实际值遥测）如果需要供应方配合，从这里排 |

## 7. 这一阶段不做的事

- 不加合同字段，不升合同版本。
- 不改 Pipe 的任何子仓库；只在它的根目录维护三份 `ASTROCONTROLLER_*` 文档。
- T实现阶段不自行发布；X2已获得D30对精确标签/提交/附件的当次授权并完成。
- 不碰硬件路径、设备预设、硬件验收文档。
- 不删任何不是本工作区自己创建的 Docker 资源。

## 8. 需要用户知道的

- **P-3已带例外签收。** D29 strong peer7/7与1.3抽样4/4成立，历史not_recorded例外按D30保留；不宣称实体硬件资格。
- **D29-2(a)(b)(c)已全部满足。** D30对本次三个精确冻结目标/标签/附件的授权已执行，Release及下载哈希已复核。
- **V-4已按V3全部删除精确5项**，45,227,253逻辑bytes（43.13MiB）；其他28项目录与V2一致，构建缓存、统一deliveries和当前1.2 pin不动。清理管理记录的自我命中不作运行依赖，其他上下文有依赖或不明仍应保留。


## 9. T轮执行快照（2026-11-13，最终三仓CI全部通过）

三个GPT-6.1 Sol high窗口代码全部完成，监督实际diff审查/整改/独立验收通过。最终共享c6b3083、B d8e15a4、C83f6c2b指定CI均completed/success，run分别43274304577/43287814198/43274879222。B前两CI失败完整保留，最终通用worker1每case独立进程，所有原时间阈值与生产保持；本地539/111、远端539真实child/111均通过，root已下载并重验原raw/两XML，未刷同SHA绿。R8三项关闭，T-A/B/C全部验收。

最终候选是共享c6 / B d8e / C83f，同锁c6；统一出口/INDEX/8进程跨实现并发已核。root复算B47/C25文件、各17共享源与SDK恰3成员，SDK相同；285步11字段跨host差异0，live每host88pass/197明确skip/0fail且逐步报告一致，12报告schema通过。完整hash/路径/限制见SURFACE_SIMULATION_DELIVERY.md最新T节。旧B bfa/069、C953阶段索引保留，不当最终资格。C同CI本地Swift6.2.4镜像已全验（149/57/HTTP36pass2skip），无本地工具链局限。

V2现已重做V-1并取代上一快照：两host单车16/16、14 moving→fresh实际0/2 pre-entry资格分开，全部verified stop/无重放，逐case stale重发总3已满足。strong peer仍not_run_resource_precondition；只读survivor不能替代。反馈/host hold_expired事件sequence/time、显式shared字段、按错误码反馈拒绝/统一时长周期、其他容器前后对照和Pipe对保护边界目标的书面说明仍缺。V-F01判为操作者→桥hold≈1s参数选择，不是供应方缺陷，不改合同；1.117/1.223s与该租约一致。D29-1授权后续最少7 peer case，执行仅Pipe Root；D29-2(a)未满足/(b)已满足/(c)1.3四单车抽样未交。新任务同步根ASTROCONTROLLER_PROMPT_CHAIN D29段及TODO新结论，不改五子仓/资源。

V-4按V3修正引用规则重做完成：5目录所有门禁通过，逐一完整字面路径删除且复查不存在，合计45,227,253逻辑bytes；其他28整树指纹与V2一致，统一deliveries/INDEX/两M1.2 pin未变。V2 proof保留，新proof-v3记录每个引用位置/语义裁定及删除时间。V2的0删状态已被本段取代，V4现在才是完成。

### U轮V-F01文档推荐值

操作者→桥由意图hold决定；桥→Worker由300ms watchdog/500ms平台deadman决定，桥持续发新命令时后两者不负责识别操作者掉线。若消费目标为500ms内实际停稳，由Pipe选择更短hold（候选0.3–0.5s）并约hold/3续期，留足桥/传输/制动余量实测，不能直接把hold=.5当500ms硬保证。不改供应方合同或放宽任何安全TTL/断言。P6 B授权路径约0.88–1.17s越1s Native grant仅作同类预算参考，不归因供应方，也不认定历史唯一主机/数据库/合盖根因。

D29执行任务已正式同步到RobimPipe/ASTROCONTROLLER_PROMPT_CHAIN.md的2026-11-13 D29段；最新V2结论/缺项/1.3 pins/清理结果已追加ASTROCONTROLLER_TODO.md。原有前缀和完整prompt正文逐字校验，证据build/t-review/v2-handoff-proof.json。


### V3接收与U起草门禁（历史快照，已由X2签收取代）

P3 handoff仍旧16/16+限定survivor，没有D29之后的七项补证/strong peer收口；没有新1.3抽样交接或Pipe完成回填。(a)/(c)未齐、(b)既有T checker基准已满足。COMPLETION_MATRIX有P7 Nudge lease_loss局部peer通过，而P7 handoff尚旧；该报告不带Surface交付身份，也不覆盖P3两host×三故障+对调七case，且两P7整批未通过，不转移资格。未触发本轮A/B正式接收核对，不重做旧16。

未见Pipe V-F01书面目标值或SC-R09+，所以当前不生成U prompt；V2里“若目标500ms”的供应方示例不是Pipe已确认目标。条件满足后只起草交用户确认，不开执行窗口；三项X前置全齐也只报告等待当次tag/Release授权，不执行X。


## 10. X2正式发布完成（2026-11-13）

| 仓库 / 标签 | 冻结目标提交 | Release |
| --- | --- | --- |
| SurfacePlugins / v1.3.0 | c6b3083de6e96a8315aee58c7bf18d97003aa21a | [Release](https://github.com/NorthBoundWisdom/SurfacePlugins/releases/tag/v1.3.0) |
| BCR2000Dev / v0.2.0 | d8e15a4cb7cfc5ec0ae2cff25d6917966acee0d4 | [Release](https://github.com/NorthBoundWisdom/BCR2000Dev/releases/tag/v0.2.0) |
| XTouchCompactDev / 0.2.0 | 83f6c2b7c6d093970532917a09e8c07c33065d0b | [Release](https://github.com/NorthBoundWisdom/XTouchCompactDev/releases/tag/0.2.0) |

V-1带明示历史not_recorded例外签收，D29-2三项全满足；资产完整SHA256见SURFACE_SIMULATION_DELIVERY.md最新“正式发布”及build/x-release/artifacts.json。U草稿仅起草待确认，未下发执行；W/Y/Z前置保持。旧段落是历史，不能替代本节当前状态。
