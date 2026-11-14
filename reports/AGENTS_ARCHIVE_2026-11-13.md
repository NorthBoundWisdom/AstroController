归档，非现行规则
# AstroController 工作区指导

日期：2026-11-13（2026-11-11 启动，持续更新）。本文是这个工作区的总指导，由监督窗口维护。三个开发窗口和监督窗口都会读到它。

## 1. 目标

当前工作区主线：结合RobimPipe及其他真实业务项目开发Surface与硬件模拟能力。具体排期、消费边界和验收标准见根目录[TODO.md](TODO.md)。暂不结合实体硬件验收；HW/C03/C05/N5等保留历史状态，不作为当前模拟软件开发的前置。两宿主的既有共享基础如下。

BCR2000 控制台和 X-TOUCH COMPACT 控制台共用同一套业务插件：同一份插件源码、同一个版本，
被两个宿主分别装配运行；宿主之间没有源码依赖，插件不认识任何一种控制器。

“业务插件”指控制器之外、赋予控件含义的模块：Agent（动作与状态）、参考机器人和 Ackermann 底盘（设备模拟）、
参数输出与运动安全门、示例参数集。

## 2. 工作区

| 目录 | 内容 | 负责窗口 |
| --- | --- | --- |
| `SurfacePlugins/` | 共享包：合同、Agent/Robot/Chassis/Output/示例及remote bindings已完成并审查通过 | 开发者 A |
| `BCR2000Dev/` | BCR2000 宿主（macOS GUI 加无界面 Provider 服务） | 开发者 B |
| `XTouchCompactDev/` | X-TOUCH COMPACT 宿主 | 开发者 C |
| `prompts/` | 三个开发窗口的启动 prompt；当前一轮是 `T-A`、`T-B`、`T-C` 三份，M/N/Q及其余为历史 | 监督窗口 |
| `reports/` | 开发者的交接记录，每人一个文件 | 各开发者追加，监督窗口阅读 |

- 只在本目录下的这三个检出里工作。`/Users/ethan/Documents/` 下还有 `BCR2000Dev`、`XTouchCompactDev` 的旧检出，不要读写。
- 本目录本身不是 git 仓库；三个子目录各自是独立仓库，各自只用 `main`，不建分支、不建 worktree。
- 每个仓库自己的 `AGENTS.md` 继续有效。与本文冲突时，跨仓协作事项以本文为准，仓库内的硬件与代码规则以仓库为准。

## 3. 设计基线

完整设计在 `BCR2000Dev/TODO_DOMAIN_INTERFACES.md` 的第二部分。其中第 3 节（现状对照）、第 4 节（架构与接口草图）、
第 7 节（验收矩阵）、第 8 节（审查清单）是所有窗口的共同依据。本文负责决定、排期、分工和进度；
两处不一致时以本文为准，并由监督窗口把那份文档改回一致。

B3 已将设计基线中的旧名称 `SurfacePluginKit` / `PluginContracts` 对齐为 D1 名称，
并以 D1–D8 / U1–U4 取代旧前置决定 P01–P06。兼容边界与实际实现以当前设计基线及审查记录为准。

要点：

- 共享的是插件合同，不是控制台引擎。两个宿主各自保留引擎、绑定配置、反馈调度、设备适配。
- 插件对宿主只暴露三样：参数（定义由插件声明，值由宿主持有）、动作（一次性触发）、指示灯（语义状态，呈现由设备适配器决定）。
- 插件核心是 `Sendable` 值类型状态机：注入时间、同步、确定；没有回调、异步、定时器、`Date.now`。
- 共享包只依赖 Foundation，能在 Linux 上构建和测试；不含宿主名、设备名、控件数量、槽位数量、MIDI 值域、本地化资源。
- SwiftPM 静态组合：宿主在组合根显式列出插件。不做动态库或热替换。

## 4. 已定事项

下列按建议默认采用，开发者照此执行。用户可以改，改动由监督窗口写回这里。

| 编号 | 决定 |
| --- | --- |
| D1 命名 | 包名与目录名 `SurfacePlugins`。target：`SurfacePluginContracts`、`SurfacePluginConformance`（测试支持）、`AgentPlugin`，后续 `RobotPlugin`、`ChassisPlugin`、`ParameterOutputPlugin` |
| D2 依赖方式（本轮用户改定；BCR 04d1e63后FreeCM configure只是可选包装，无FreeCM直接入口见BCR docs/SHARED_PLUGINS.md，R4-24已核实） | 两宿主提交 `configs/surface_plugins.lock.json`，固定 remote + 完整 commit。轻量 Python stdlib + Git 管理器先获取到宿主受管build目录（BCR当前为`build/seed/SurfacePlugins`，XTouch为`build/dependencies/SurfacePlugins`），SwiftPM 仅从该受管路径编译；不依赖 FreeCM。`SURFACE_PLUGINS_SOURCE` 是获取源覆盖，旧 `SURFACE_PLUGINS_PATH` 仅兼容为获取源，均不直接编译相邻源码。两宿主最终锁同一 SHA；未推送 SHA 可从本地 Git source 获取已提交对象 |
| D3 参数取值规则 | 以 BCR 现有语义为基线：`step` 可选；网格以 0 为锚点并包含两个端点；平分时取较小值；toggle 以中点分界。XTouch 向它对齐 |
| D4 Agent | 采用 BCR 的 7 状态机和转换表；槽位数由插件配置给出，默认 8，越界返回错误；Mock 时间线改为注入时间 |
| D5 指示灯呈现 | BCR 逐值复现现有 7 位值：idle 0、queued 40、running 127、waitingApproval 96、completed 72、interrupted 20、error 8。XTouch 复现现有规则：running 为 on，waitingApproval 为 blink，其余 off |
| D6 提交与推送 | 每个任务一个本地提交（Conventional Commits）。默认不自动推送/打标签/创建远端。用户2026-11-12明确授权“提交并推送三个仓库全部diff到主分支”，本次已执行并验证三远端main精确同步；此授权不包括版本标签或GitHub Release，后续发布仍由用户决定 |
| D7 测试 | 开发者在自己的仓库里跑测试并把结果写进交接记录。硬件未连接，任何实机结论都不写成已验证 |
| D8 BCR 源码兼容例外 | 为保持旧 enum 模式匹配，`BCRSurfaceDomain` 可保留 `ControlTarget.agentPrimaryAction`、`SurfaceEffect.triggerAgent`、`onTriggerAgent` 和未注入映射时的旧调用 fallback，均标为 legacy-only。生产 GUI / 无界面组合根必须注入 `BCRConfigurationAdapter` 提供的中性动作/指示灯绑定，引擎主路径只触发通用动作，实际反馈存储只按 `IndicatorID`；Agent 命名空间、状态与映射规则不进入引擎。旧反馈 API 移到宿主配置适配器兼容扩展。此例外避免为 enum 源码兼容复制整个配置、引擎和会话。新增 `triggerAction` 意味着外部穷举旧 `SurfaceEffect` 的 switch 需补 case；旧 case 构造/模式匹配/旧方法行为保持，不宣称全量消费者零修改 |
| D9 构建缓存边界 | `build/` 下受管依赖检出是用户本轮明确授权的构建输入，不是额外开发克隆；必须锁定 revision、检查归属与dirty，原子物化，失败可见，不reset/clean外部源。迁移阶段B/C曾复用相同helper；BCR04d1e63后迁入seed并在Config编译，两者当前不再逐字相同，仅在阻碍业务模拟交付时评估统一，见根目录TODO配套工作；参考PcbAtlas固定输入/物化模式，不导入其FreeCM策略或依赖 |
| D10 本轮全部计划 | 恢复XTouch C0–C3，继续M2全部插件（两宿主均可显式装配）及M3共享新远程工具；仍不连接真实执行器、不push/tag。新工具统一`surface_`前缀，旧Provider1.0/XTouch3工具保持。S6仅做源码收敛/发布准备与引擎共享价值评估，实际发布仍受D6约束 |
| D11 输出安全收敛 | 采用更保守的共享完整安全门：独立心跳、每参数新鲜实际值、off/on重武装、软限位/单周期/速度。XTouch旧OSC无实际回传时明确拒发并展示原因，不用last-sent/request伪造actual，不保留第二份scalar核心；可信host遥测注入只供已认证source，remote不可伪造观测。保留有效遥测下原发送/编码测试，新增缺失遥测拒发测试。有意行为收紧必须文档化 |
| D12 XTouch 保护字段兼容 | 新增独立可选externallyProtected保留两个写保护语义；含新增字段的新配置用v2防旧App忽略保护，普通旧v1仍原shape解码/往返，默认neutral保持v1；显式新示例为v2。当前App支持v1/v2，拒v1伪装携带新字段，旧App应拒v2。不改BCR旧格式 |
| D13 Float32 首帧精度 | Float32初始/重武装的实际值须精确、有限地在线上表示，否则invalidActual+参数ID并停帧/撤武装，需fresh actual及off/on恢复；不得epsilon放宽、改实际值或放大零步长。已ready保持量化原义；JSON/WebSocket/rosbridge按真实Double线精度，OSC才Float32。此为确认复现的旧门禁数值漏洞修复，需两宿主同后继再验 |
| D14 审查整改与发布冻结 | 用户TODO_REVIEW.md曾使U1发布就绪结论重开；整改现已全部通过，本次三main推送按D6明确授权完成，版本标签/Release未授权。共享提交显式允许带at且event:nil的可信记账更新，独立write clock不依赖journal；命令/fault/控制/phase即时，idle计数/heartbeat/actual/ready数值记账不写。运动actual通知默认.25s最多4Hz/实例，首末即时；默认容量1024，原Provider1.0 revision/time/trace/SSE语义不变 |
| D15 两宿主远程/时钟一致性 | 默认instance统一agent.mock/robot.reference/chassis.reference/output.parameters，仍用capabilities发现。XTouch realtime拒绝显式advance，reset需独立simulation-admin默认false与write许可，新工具60次/s，旧3工具保持；sim正向追帧默认最大2s，超过fault/revoke/freeze而非无限主线程追帧 |
| D16 兼容清理 | legacy intValue保rounded语义但明确命名/文档，exact新解析不舍入；声明default可越界，host clamp，避免拒旧正范围default0配置；ControlPlugin边界只出PluginError并保domainCode/reasonKey；最近token guard有界256且换代清空，fresh entropy仍host责任 |
| D17 低优先级可用性 | BCR输出未启用且无连续参数/坏limits不在每次启动报构门错误，显式start才诊断，真实配置decode错误仍可见。生产output在I/O接收处采monotonic，保队列age、RTT/心跳周期同域；legacyDate仅兼容。XTouch UI持续说明本版本无内建可信回传receiver及开启条件，不制造观测 |
| D18 业务模拟主线（用户最新决定） | 本工作区面向RobimPipe及更多项目提供Surface/设备模拟，按根目录TODO S0–S4推进；实体硬件验收暂不纳入且不阻塞。复用消费项目已有Mock/Worker，通用合同留供应方、业务映射留消费侧；模拟来源显式标记，不伪造hardware输入。首轮已由三个GPT6.1 Sol high子代理实现、root审查通过，交付见SURFACE_SIMULATION_DELIVERY.md；RobimPipe源码只读，S3可复用其冻结镜像在本工作区build下启动本轮专属隔离模拟环境，禁止动既有服务/数据 |
| D19 R4整改与合同1.1（2026-11-12监督裁定） | 依据SURFACE_REVIEW_ISSUES R4：启用surface control时旧mock输入工具拒绝；mapping_revision由profile映射内容确定性派生，校验mapping先于epoch；共享能力词表+`x.<host>.`扩展；会话内数值规范化与isUnchanged；可选`input.hold`+静默`surface_control_renew`+到期fail-closed作S5 deadman前置；SDK/schema/fixture/Pipe集成示例唯一来源移入SurfacePlugins，宿主从受管依赖打包并删副本；XTouch物理层键作公开输入且不换epoch。细节见SURFACE_DEV_PLAN.md第2节 |
| D20 与硬件本体开发并行 | `/Users/ethan/Documents/`下两宿主检出正在做硬件本体开发并推送同一远端。本工作区只做Surface模拟：开工/提交前fetch，落后仅ff-only，分叉时只允许把本工作区自己尚未推送的提交rebase到最新origin/main（监督2026-11-12补充：硬件侧持续推送同一远端，长期分叉会放大冲突）；解决冲突时保留硬件侧语义，硬件逻辑冲突无法判定则停止报告；rebase后必须重跑全量测试；任何时候不merge、不push、不改写已推送提交；不改host TODO.md/TODO_HISTORY.md/硬件验收文档/设备本体代码；推送先SurfacePlugins后宿主。用户2026-11-12明确授权“rebase然后推送全部”：SurfacePlugins已快进推送53f2086..68b7a5c，R4-26解决；两宿主待子代理rebase到最新origin、监督审查通过后由监督推送，不force、不打标签 |
| D21 P3与Pipe文档（用户2026-11-12） | R4-30已由用户转交硬件窗口。用户授权监督直接处理R4-31/32/33：该改就改、跑测、需要就rebase、提交并推送（仍快进、不force、不打标签）。S5的Pipe侧工作以issue与todo文档形式写在`/Users/ethan/Documents/RobimPipe`根目录，不改Pipe子仓库源码；真实Pipe闭环只在本工作区build下新建本轮专属隔离实例，不触碰机器上他人正在运行的pipe-dev容器或旧数据卷 |
| D22 合同1.2与N轮（监督2026-11-12裁定） | 只做可选加法：反馈写入可不带序号（仍写事件占序号）；SDK提供refresh_sequence，stale_sequence=确定未执行；事件页带holds；描述符可选accepts_input并计入mapping_revision，能力feedback.unsequenced、controls.input_declared；写入者标识本轮不做；fixture新增v1.2。BCR新增可配置模拟参数集。任务、顺序、审查清单见SURFACE_NEXT_TASKS.md，三个窗口的prompt为prompts/N-A、N-B、N-C；开发窗口不push，监督审查后推送；本轮已完成8a9f3b3/caceb4c/4a1b88d，未tag/Release |
| D23 M轮与CI（监督2026-11-12裁定） | N轮独立复审发现三仓远端CI全红（R5-01）：自此CI结果是完成标准的一部分，窗口先按工作流命令本地跑，监督推送后用gh核对。SurfacePlugins声明最低平台macOS 14。hold只声明在“接受输入且回到rest能让效果回到静止”的控件上，BCR默认配置随之改变mapping_revision。XTouch补可配置模拟参数集与可调写入额度。消费方专用文件不进通用交付约定。合同1.3先出提案不写代码。任务见SURFACE_ROADMAP.md第2节，prompt为prompts/M-A、M-B、M-C |
| D24 后续各轮与Q字段级裁定 | 按用户选择完成M/P/Q/R可执行项：M-B5已在1.2真实双host taskless通过；Q采用独立连续input_sequence和统一journal、可信host签发凭据绑定opaque writer、显式input/feedback/renew/admin分类预算且旧global CAS/聚合额度保原义，详细以SURFACE_Q_TASKS.md为准。P3和M本轮8个自有测试卷按精确名单核对后已删除并留proof；R-2 Linux CI和R-3四插件surface-driven场景执行，R-1/R-4本轮不做；不打标签/Release。见SURFACE_ROADMAP.md第7节 |
| D25 Pipe只读与发布时机（用户2026-11-12 22:10） | Pipe的五个子仓库对本工作区永久只读，不授权修改；只在RobimPipe根目录写ASTROCONTROLLER_TODO.md、ASTROCONTROLLER_ISSUES.md、ASTROCONTROLLER_DEV_GUIDE.md告诉Pipe窗口怎么做，不改其PLAN/TODO、不在子仓库目录写文件。其余待决按监督推荐：标签/Release现在不做，待三仓CI通过、合同1.3两宿主采用并重建交付、Pipe整链跑通三者齐备后再申请当次授权；第二个接入项目与多凭据写入者现在不做。合同1.3的字段级裁定以SURFACE_Q_TASKS.md为准，SURFACE_ROADMAP.md第7节已对齐 |
| D26 R6-01硬件范围单行例外（本聊天用户明确授权） | 用户已选择授权在CoreMIDIService.exclusiveSysEx的body形参加@MainActor，作为独立fix提交并全量测试/推送验证CI。仅此一处类型标注例外，不扩大其他硬件改动；不改写已推历史。授权问答与补丁见reports/HARDWARE_CI_R6-01.md/.patch |
| D27 R6-02 GUI单行例外（本聊天用户明确授权） | Core修复后CI新暴露ConsoleViewModel.withDisplayTransfer的同类泛型跨actor返回错误；用户另行明确授权body形参加@MainActor这一行，独立fix/全量测试/推送CI。已核9调用者均处MainActor，不扩大其他GUI行为或硬件协议改动。补丁见reports/HARDWARE_CI_R6-02.patch |
| D28 T轮起的下一阶段（监督2026-11-13裁定） | M/Q/R已验收（共享cc37282/BCR ed213e1/XTouch885e412），P-3等Pipe整链报告。下一阶段不改合同（保持1.3、四个fixture逐字不变）：共享包提供可对真实宿主运行的符合性检查器；交付件统一输出到工作区根`deliveries/`并维护INDEX.json；SDK与旧客户端兼容矩阵进CI；版本规则、变更记录、发布检查清单先写不执行；两宿主在最新硬件后继提交上回归。任务见SURFACE_PLAN_NEXT.md，prompt为prompts/T-A、T-B、T-C；另有V-P3-review（核对Pipe报告）、W-multi-credential（前置：Pipe提出用例）、X-release（前置：D25-2三条件齐备且用户当次授权）。旧build交付目录由监督在T轮结束后列清单经用户确认再删 |
| D29 双车、发布前置与清理（用户2026-11-13） | D29-1：授权Pipe在现有24GiB Docker VM内同时运行两辆新建自有临时车，用于P3 strong --with-peer及P7同类peer；排期、端口、归属/清理由Pipe Root负责，不碰release R3常驻A/B、不放宽TTL/断言，供应方不启停/连接资源；不包含连续开盖接电条件。D29-2：D25-2的Pipe整链跑通须(a)1.2完整整链/故障含strong双车隔离且V-1签收，(b)T轮1.3两host live checker各88pass/197明确skip/0fail（已满足），(c)Pipe先自行采用1.3，再用T交付两host各release/operator_kill共4个独立单车抽样，实际停稳/不重放成立；P_REVIEW须同时有1.2签收与1.3抽样核对，齐备仍需用户当次tag/Release授权。D29-3：批准清理清单内精确5项目录43.13MiB，逐项五检查失败即保留并记proof；其他28目录、统一deliveries阶段件及构建缓存不动，28目录待Pipe换1.3 pin后另议 |
| D30 X2签收与发布授权（用户2026-11-13） | 授权及精确清单见prompts/X2-signoff-and-release.md；勘误1/2以原始字段替代描述性数字，描述差异记录后继续，安全语义/身份/附件/CI/凭据差异仍停。V-1/P-3带明示not_recorded例外签收，D29-2(a)(b)(c)齐备。仅SurfacePlugins c6b3083de6e96a8315aee58c7bf18d97003aa21a用v1.3.0，BCR d8e15a4cb7cfc5ec0ae2cff25d6917966acee0d4用v0.2.0，XTouch83f6c2b7c6d093970532917a09e8c07c33065d0b用0.2.0；创建/推送注释标签并发布指定SDK/两个tar.gz与各自SHA256SUMS。不得推main/force/移删标签或Release，不重跑测试/构建，不改冻结交付内容；U仅起草不下发执行。 |

## 5. 需要用户处理的事项

- [x] **U1 远端版本发布。** D30/X2与勘误1/2下已正式发布：SurfacePlugins v1.3.0→c6b3083、BCR v0.2.0→d8e15a4、XTouch 0.2.0→83f6c2b；三个注释标签/远端peeled SHA及Release下载附件哈希全部核对。V-1带明示历史not_recorded例外签收、D29-2(a)(b)(c)齐备；URL与完整资产哈希见SURFACE_SIMULATION_DELIVERY.md最新“正式发布”。未推main/重跑测试/改冻结件，U只起草待用户确认。
- [x] **U2 XTouch 改动归属。** 用户本轮明确恢复；本工作区已为干净 `6cf23c1`，包含 `1611be8` 非电机测试工作台及后续文档/CI提交。以此为新基线继续，不访问旧检出、不搬运旧改动。
- [x] **U3 XTouch 可选插件。** 按本轮“完成全部计划”，实现机器人、底盘、参数输出与安全门均可显式装配及状态可见；默认不启用可选模拟器，不自动召回电机。
- [x] **U4 许可证。** 两个宿主采用 MIT，版权人 `NorthBoundWisdom`（LICENSE 由用户从旧检出提交）。
  `SurfacePlugins` 使用相同的许可证，开发者 A 在 A1 中加入 LICENSE 文件。

## 6. 里程碑与排期

| 里程碑 | 内容 | 完成判据 |
| --- | --- | --- |
| M0 合同 | `SurfacePluginContracts`、`SurfacePluginConformance`、参数取值规则、两个虚构布局的测试宿主 | 包独立构建测试；监督窗口审查通过后宣布“合同可用” |
| M1 Agent | `AgentPlugin` 在两个宿主里用同一版本运行 | 两个宿主既有测试不减少且通过；同一输入序列在两边得到相同的插件快照 |
| M2 其余插件 | 机器人、底盘、参数输出与安全门、示例参数集 | 任一插件可单独引入；Provider 1.0 黑盒场景原样通过 |
| M3 远程合同 | 两个宿主对同一插件暴露同一组远程工具 | BCR 的 Provider 1.0 不变，XTouch 现有 3 个工具不变 |

N轮已完成（三个 GPT-6.1 Sol high 子代理执行，监督审查并快进推送）：见[SURFACE_NEXT_TASKS.md](SURFACE_NEXT_TASKS.md)与`prompts/N-A-surface-plugins.md`、`N-B-bcr-host.md`、`N-C-xtouch-host.md`。`prompts/`下不带`N-`前缀的三份是历史prompt。

当前一轮（X2正式发布已完成）：T轮三仓指定提交/CI保持；V-1按D30带明示例外签收，1.2 strong peer7/7、1.3抽样4/4。三个Release及附件已下载复核。U草稿见prompts/U-surface-guidance.md，未下发执行；W/Y/Z仍按各自真实需求前置。

当前阶段（2026-11-13 X2已发布）：**共享v1.3.0/c6b3083、BCR v0.2.0/d8e15a4、XTouch0.2.0/83f6c2b；三指定CI成功，两host同锁c6，全部远端tag目标与Release附件哈希吻合。V-1带明示历史not_recorded例外签收，D29-2三条件齐备。既有285步11字段差异0、live88/197/0保持；本轮不重跑测试，不推main。U草稿仅待确认，W未执行。deliveries与旧build保留。**

上一阶段（2026-11-13 M/Q/R已验收，P当时待外部整链报告）：**三仓main最后审查提交均已快进推送且CI全部success：共享cc37282 / BCR ed213e1 / XTouch885e412，两host锁同cc37282；Swift141/532/250（C Linux147）、workflow B87/C46、B外部15+旧14/C外部33，四fixture285步11字段差异0。M1.2双host真实taskless通过；Q1.3独立input CAS/可信writer/显式分类预算、R2 Linux真实HTTP CI、R3四插件51步Mac/Linux报告相同均交付。B两处actor类型修复分别获D26/D27用户授权；CI汇总/进程隔离、hold绝对deadline及测试夹具修复未放宽断言/更换runner，历史失败保留。Pipe P1的1.2采用已提交1eae989及后继02ea140，固定值匹配、provider214通过/5跳过、全量2661通过/7跳过且0失败；P-1说明/P-2对接已交付，P-3无B3 Worker/Mock CAN报告不签收。R-1/R-4、多凭据、标签/Release按D25不做。最终版本/哈希/证据见SURFACE_SIMULATION_DELIVERY.md最后两节。**

上一轮阶段（2026-11-12 N轮完成）：**合同1.2与SDK1.2.0、BCR可配置模拟参数集、双宿主采用与clean HEAD交付均已审查通过；三main已快进推送SurfacePlugins8a9f3b3 / BCR caceb4c / XTouch4a1b88d，锁同共享SHA。三个fixture每宿主40/65/83步，逐步语义差异0。R4-36/38及R4-37的SC-R04/06关闭；SC-R05延后。当前Pipe解析器需升级版本/SDK/schema/能力与映射pin，未声称1.2整链通过；未动Pipe源码/服务/数据，未打标签/Release。见SURFACE_SIMULATION_DELIVERY.md最后一节。**

上一轮阶段（2026-11-12 P3收尾）：**R4-01至R4-35全部关闭，三仓main按用户授权快进推送：SurfacePlugins e527bd0、BCR fbcc04c、XTouch 4a00114，两宿主锁同一共享SHA；未打标签/Release。P3内容：租约到期延迟上界≤0.5s（两宿主真实进程测试，实测毫秒级）、合同1.1下真实Pipe taskless闭环（BCR单元A、XTouch单元B，仅平台编排）、manifest公共字段、Pipe演练脚本导入面。Pipe侧S5的issue/todo在`/Users/ethan/Documents/RobimPipe/ASTROCONTROLLER_{ISSUES,TODO}.md`。仍开放：R4-36（BCR可配置模拟参数集）、R4-37（需升schema的合同议题）；S5的Pipe侧B2/B3由Pipe窗口决定。详见SURFACE_REVIEW_ISSUES.md、reports/REVIEW.md。**

此前阶段：**业务模拟首轮S0–S3与通用交付已完成并review通过：shared53f2086 / BCR214bc5e / XTouch7cfcbb1。两种公开产物分别完成真实Pipe A/B taskless平台闭环；设备Worker纵切为根目录TODO S5下一轮，实体硬件验收不纳入。旧M0–M3/A/B/C表格为历史记录。**

```text
开发者 A：A1 合同 ──► A2 一致性测试与虚构宿主 ──► A3 AgentPlugin ──► （M2 的插件核心）
                 │ 监督窗口宣布“合同可用”
开发者 B：B0 盘点与行为锁定测试 ──► B1 宿主适配 ──► B2 引擎去 Agent 化 ──► B3 兼容与文档
开发者 C：C0 盘点与行为锁定测试 ──► C1 参数规则对齐 ──► C2 宿主适配与替换 ──► C3 文档
```

上述A/B/C排期已经完成，保留用于解释历史分工；不要重复执行。新任务按根目录TODO及用户新指令安排。

## 7. 协作规则

- **各管各的仓库。** 开发者只改自己负责的目录。需要别的仓库改动时，写进自己的交接记录，由监督窗口转达。
- **合同变更只有一个入口。** B、C 发现合同不够用时，在交接记录里写“合同变更请求”：缺什么、为什么、宿主侧的具体用例。
  由监督窗口裁定，开发者 A 实现。宿主不在自己仓库里复制或扩展合同类型来绕过。
- **交接记录。** 每完成一个任务，在 `reports/<A|B|C>.md` 末尾追加一段：任务编号、提交哈希、改了什么、
  跑了哪些检查及结果、没有验证的部分、有意的行为变化、遗留问题和请求。只追加，不改写旧记录。
- **行为变化必须写明。** 提交说明和交接记录里没有列出的行为变化，审查时按缺陷处理。
- **工作区可能被别人改动。** 开工前看 `git status`；不覆盖、不 stash、不 reset 别人未提交的内容。
- **不碰的东西。** 不改设备预设与已学习映射，不连接真实执行器，不改 BCR 的 Provider 1.0 工具名与错误语义，
  不改 `BCR2000Dev/TODO_DOMAIN_INTERFACES.md` 中 C03、C05 的状态。

## 8. 监督窗口

职责：审查三个开发者的提交，更新目标与排期，纠正偏差，把决定写回本文和 prompt。不写产品代码。

每轮的做法：

1. 读本文第 9 节的进度，再读 `reports/` 里上次之后新增的内容。
2. 在三个仓库里看上次审查之后的提交：`git log`、`git show`、`git status`。读实际的 diff，不只读交接记录。
3. 按 `BCR2000Dev/TODO_DOMAIN_INTERFACES.md` 第 8 节的审查清单逐条检查，另外核对：
   - 交接记录声称的内容和 diff 是否一致，声称跑过的检查是否与改动范围相称；
   - 共享包里有没有漏进宿主或设备的假设；
   - 两个宿主对同一合同的用法是否一致，有没有各自私下扩展；
   - 有没有删掉或放宽既有测试的断言。
4. 默认不跑完整测试，因为开发窗口可能正在同一个构建目录里构建。有疑点时让对应开发者重跑并贴出输出；
   确实需要自己跑时使用单独的 `--build-path`。
5. 把审查结论写进 `reports/REVIEW.md`（按日期追加）：每条问题给出仓库、文件与行号、具体的失败情形、要求的改法，
   并标明是必须修改还是建议。需要开发者处理的内容，同时整理成可以直接贴给对应窗口的一段话。
6. 更新本文第 9 节，以及因决定变化而需要修改的 prompt 和设计基线。

裁定原则：先保证两个宿主的既有行为和硬件保护规则，其次是合同的中性和最小，最后才是进度。
合同里每加一个类型或字段，都要有两个宿主中至少一个的真实用例。

## 9. 进度

监督窗口每轮更新这一节。

2026-11-13 X2最终：D30与勘误1/2已执行，V-1/P-3带例外签收；共享v1.3.0→c6b3083、BCR v0.2.0→d8e15a4、XTouch0.2.0→83f6c2b正式发布。三个远端注释标签与全部下载附件/远端digest精确匹配，原交付内容/权限不变；原指定CI保持success，标签触发的两次新工作流在build/test前取消，不重跑、不推main。所有URL/哈希见交付记录最新“正式发布”。Pipe仅两根文档追加，pin由Pipe自行采用。U草稿已起草但未下发/执行，W仍未启动。

2026-11-13 X2勘误2：描述性数字按原始字段计算后继续。V-1/P-3现已按D30带明示例外签收，1.2双车7/7、1.3抽样4/4；D29-2(a)(b)(c)全部满足。既有234引用/三CI/冻结交付哈希复核保持，不重跑。正在准备原样归档与发布，尚不标X/U1完成。

2026-11-13 X2勘误1后续：两条已更正；两交付manifest/INDEX/逐文件47与25/SDK哈希全部符合，source_dirty=false。新发现5例expiry→零速观察完成范围0.225389–0.269167s，原prompt约0.23–0.25s只接近1.3两例；依勘误要求再次停在签收/发布前，未tag/Release/重跑测试，U未起草。证据build/x-release/corrigendum-1-preflight.json。

2026-11-13 X2最新：234个bundle引用哈希全部匹配，两个summary及三指定CI通过；发现X2描述的peer恒定5.95rpm与实际升至约23.81rpm不一致，expiry相对deadline最大7.824ms而非约1ms。依X2要求停在签收/发布前，无tag/Release/main推送、无重跑测试，U未起草。授权保留为D30；详见reports/P_REVIEW.md最新X2节及build/x-release/preflight-deviations.json。

2026-11-13最新：T轮三个GPT-6.1 Sol high子代理全部交付，root实际diff审查/退回整改/独立验收完成。最终共享c6b3083/BCR d8e15a4/XTouch83f6c2b三main已快进推送且指定CI全部success；两host同锁c6。B本地539/111、远端539真实独立child/111，root下载原raw/XML重验，原生产与时间断言不变；C Mac252/Linux6.2.4 149/57/HTTP36pass2缺旧zip skip。最终285步11字段跨host零差异、live88pass197skip0fail。完整提交/hash/来源与两次CI失败保留见SURFACE_SIMULATION_DELIVERY.md最新T节和reports/REVIEW.md。V2已取代上一快照：单车16/16核对，stale3已齐，strong peer/报告补项未齐不签；V-F01是消费侧hold选择非供应方缺陷，U记录缩hold/约1/3续期建议；W/X前置不满不执行。D29-3授权下V3五门禁重做全通过，5删/0保留/45,227,253逻辑bytes，28整树匹配V2、deliveries/INDEX及1.2 pin未变。 V3：D29后P3七项补证/1.3四case抽样尚未交回，(a)/(c)等待、(b)已满足；P7局部peer不替P3。未见Pipe目标值或SC-R09+，U仅待触发后起草，不下发/执行；X仍未执行。

N轮最终（2026-11-12）：共享8a9f3b3 / BCR caceb4c / XTouch4a1b88d均已推送且工作树干净；Swift133/509/239、SDK35/Pipe10、工作流B71/C46、源树外B transport11+旧14/C HTTP26均过。两个交付件已复算hash，SDK zip逐字相同。BCR新增严格模拟配置与held-enable/axes示例；动态output enable保护声明换代N-01已修。各任务交接见reports/A/B/C，最终审查见reports/REVIEW。

当前业务模拟：S0需求与fixture、S1公开合同/双host适配、S2场景与隔离、S3真实平台taskless闭环、S4通用SDK/最小消费者/文档均已交付；按需功能及设备Worker业务为下一轮。最新验证与产物以SURFACE_SIMULATION_DELIVERY.md为准；下表仅迁移历史。

| 任务 | 状态 | 备注 |
| --- | --- | --- |
| A1 合同 | 已审查通过 | `2637f1f`；参数合同与取值规则 |
| A2 一致性测试与虚构宿主 | 已审查通过 | `b8c5251`；8 测试通过，Linux 未验证 |
| A3 AgentPlugin | 已审查通过 | `58f69af`（末次纯文档勘误）；20 测试通过 |
| B0 盘点与行为锁定测试 | 已审查通过 | `ada3568`；Swift 356 → 359 |
| B1 宿主适配 | 已审查通过 | `4f46925`；Swift 369，工作流55 |
| B2 引擎去 Agent 化 | 已审查通过 | `a5ac412`；Swift 374；Provider 14组黑盒通过；D8例外 |
| B3 兼容与文档 | 已审查通过 | `529a128`；Swift 376；最终产物14组黑盒通过 |
| C0 盘点与行为锁定测试 | 已审查通过 | `72e19f9`；新起点6cf23c1，含nonmotor；131总Swift |
| C1 参数规则对齐 | 已审查通过 | `e18afc3`；D3数值与metadata严检变化已明示 |
| C2 宿主适配与替换 | 已审查通过 | `ec131f6`；137总Swift，唯一registry与七态 |
| C3 文档 | 已审查通过 | `2f6e9d4`，后续文档/收敛并入9cc69b5 |
| A4–A7 其余插件与共享远程合同 | 已审查通过 | 当前 `add3c24`；103测试，第三轮事件/时钟/P3闭环 |
| B4 依赖物化 | 已审查通过 | `fe9a16a`；11真实Git用例，66工作流 |
| B5 机器人/底盘迁移 | 已审查通过 | `77eb2fd`；380 Swift，14组黑盒 |
| B6 输出/安全门/示例迁移 | 已审查通过 | `b5cb629`；384 Swift，14组黑盒 |
| B7 统一runtime/新远程工具 | 已审查通过 | `19455b4`；396 Swift、新HTTP与旧14黑盒 |
| C M2/M3 及收敛 | 第三轮最终审查通过 | `42a843a`；161完整/25工作流，cleanHEAD原生两配置/打包/隔离启动全过 |
| Linux 验证 | 第三轮最终已通过 | Swift6.0.3 arm64：shared103 / XTouch84（Core81+L10n3）/ manager11，冻结源码独立容器 |
| B8 启动空配置 | 已审查通过 | `84e9e94`；399 Swift/66工作流/6客户端/20边界 |
| B9 事件降噪 | 已审查通过 | `bec66e7`；403 Swift/66工作流/6客户端/20边界与native双语startup |
| B10 单调I/O | 第三轮最终审查通过 | `7546e5b`；408 Swift/66工作流/6客户端/20边界；真实IO5回归、cleanHEAD native/旧14/双协议新HTTP全过 |

合同状态：**合同可用**（监督窗口已审查 A1/A2；2026-11-11，`b8c5251`）。

### 历史基线与过程（当前状态以表格为准）

起始基线：`BCR2000Dev` 位于 `c71d42d`，与远端一致；`XTouchCompactDev` 位于 `0e4e157`，领先远端 5 个提交，工作区干净；
`SurfacePlugins` 为空目录。

首轮启动（2026-11-11）：用户授权两个 GPT-6.1 Sol high 子代理完成 A、B prompt，监督窗口负责 review。
实际起点：`SurfacePlugins` 已有初始提交 `09191a9`（README），`BCR2000Dev` 为 `25cbf57`，
`XTouchCompactDev` 为 `0e4e157`；三仓启动时工作区干净。历史起始基线保留供追溯。

首轮完成（2026-11-12）：A 最终 `58f69af`，B 最终 `529a128`；两仓均干净，全部为本地提交，未推送/打标签。
XTouch 始终为 `0e4e157` 且干净，未修改。最终审查与兼容例外见 `reports/REVIEW.md`；
Linux/远端版本解析/真实硬件及跨宿主 M1 仍未验收。

第二轮启动（2026-11-12）：用户授权三个线程继续全部计划，并明确要求依赖拉取到build后编译、不依赖FreeCM。
A负责共享M2/M3，B负责受管依赖canonical helper及BCR全部后续接入，C负责XTouch全程；监督窗口审查。
新任务：A4 Robot/SimulationContracts、A5 Chassis、A6 Output/安全门/示例、A7共享remote bindings；
B4依赖物化、B5–Bn其余插件/Provider注册/M3/文档；C0–C3及可选插件/M3/依赖物化；最后三仓同SHA验收。

第二轮审查进度：C0 `72e19f9` 已通过（122 Swift / 14工作流）；A4 `b9406bb`、A5 `a547a89` 加控制令牌修复 `edb2163` 已通过（40测试），A6/A7进行中。

第二轮依赖审查：B4 `fe9a16a` 已通过（376 Swift / 66工作流 / 11真实Git依赖用例）；C1 `e18afc3` 已通过参数语义审查（133总Swift，另含9 XCTest计数补正），C2与A7继续。

第二轮最新：共享A4–A7/S6及R2-01…07/09已审查通过，冻结`abc51e8db3cda36288954603679fa48b075298e3`（82测试）。
B5 `77eb2fd`已审查（380 Swift、Provider14组黑盒），B6/B7进行中。C0–C3和M2 `a3c01fa`已审查（145 Swift），C M3进行中。

第二轮收尾：B6 `b5cb629`已审查（384 Swift、Provider14组），B7进行中；C全计划完成最终`9cc69b5`、锁`abc51e8`已review，151完整+分页1定向/25工作流与原生两配置包均过，Linux另验。

第二轮最终（2026-11-12）：共享649a7066、BCR19455b4、XTouch0b40a25全部审查通过、main干净。
两host只从build受管相同SHA编译，helper/fixtures逐字一致、无FreeCM依赖。macOS测试87/396/154、
Linux87/81与manager11、新HTTP协议与旧Provider14组、原生产物验证通过。正式发布及远端CI待D6授权，C03/C05/硬件/人工GUI未验。

第三轮启动（2026-11-12）：用户三仓只读审查未运行测试，详见TODO_REVIEW.md。Root承认此前漏验steady-state事件保留窗口；A共享合同/P3，B日志调用/空配置/单调I/O，C权限/时钟/ID/日志/UI。Stage1共享87d89a已读diff审查，Stage2 0d3630在审。此前发布问题暂停，未得到push/tag授权。


第三轮最终（2026-11-12）：TODO_REVIEW的P1/P2/P3全部闭环；A add3c240、B7546e5b、C42a843a三仓main干净。Mac Swift103/408/161、workflow B66/C25、client6、旧Provider14、新工具双协议、原生/包/隔离启动全过；独立Linux shared103/XTouch84/manager11通过。事件idle/steady静默而最新state/frames仍更新，motion4Hz/critical即时，journal1024；权限/2s gap/ID/P3清理完成。监督额外pending-stop复活与dual heartbeat接线缺陷已修并回归。最终证据见TODO_REVIEW整改表及reports/REVIEW，仍不发布、不触碰真实硬件。


用户授权推送完成（2026-11-12）：三仓均无待提交diff，使用已有审查通过提交；SurfacePlugins原已同步add3c24，BCR推送1提交至7546e5b，XTouch推送10提交至42a843a。SSH推送BCR时22端口被关闭，临时HTTPS覆盖完成B/C推送，保存的origin地址未改。未force push、未跟随/创建标签。三次远端ls-remote与本地HEAD精确一致，工作区均干净。

本轮用户补充：直接完成SURFACE_ROADMAP前四轮；R-1第二项目本轮跳过；Q写入者身份采用宿主签发并绑定凭据。M阶段仅写1.3提案，监督裁定后另行进入Q代码实现。Pipe源码仍只读，P前置以真实源码升级和B3报告为准，不替消费侧写通过结论。

交付冻结后硬件远端继续前进：B d08f941/C72e4e64（本轮ED/885均main可达）。本轮工作区保留已验HEAD和对应clean artifact，没有未推提交；后继不混写manifest或冒称本轮验证，后续开工D20 ff-only再验。
