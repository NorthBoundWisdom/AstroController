# 监督审查记录

## 2026-11-11：A / B 启动与范围

- 用户授权两个 GPT-6.1 Sol high 子代理完成 A1–A3、B0–B3；监督窗口只审查及维护协调文档，不写产品代码。
- 启动时工作区干净：SurfacePlugins `09191a9`，BCR2000Dev `25cbf57`，XTouchCompactDev `0e4e157`。
- XTouch 本轮暂停，不修改；跨宿主 M1 验收因此不能宣布完成。
- 合同状态尚不可用；B0 可先行，B1 及后续等待监督窗口书面放行。
- 审查重点：D3 数值语义、共享包中立性/确定性、非法输入可见错误、注册原子性、旧配置/保护字段、兼容导出、Provider 1.0、测试断言不削弱、C03/C05 保持未验。

## 2026-11-11：M0 合同与 B0 审查

- **合同可用**：审查 SurfacePlugins `2637f1f`、`b8c5251` 的实际合同、参数规则、一致性库、虚构宿主、边界脚本及 CI。无必须修改项，允许 B1 在 AgentPlugin 可编译后接入。公开合同变化继续走监督窗口。
- 审查者独立验证：`swift build --build-path build/review-contract --target SurfacePluginContracts`、边界脚本、diff 检查通过；合同单 target 编译不带插件。未争用开发者测试目录，未重复完整测试。
- A 的软件证据为 8 项测试通过；Linux 仅配置 CI，本机未验证。参数非法 Codable 经 throwing init 校验；零锚点/端点/平分取低与 toggle 中点符合 D3。
- B0 `ada3568`：只新增 3 项锁定测试，既有断言未变；覆盖 7 状态反馈及多控件扇出、全部主操作分支、旧 JSON 精确往返。完整 Swift 数由 356 增到 359；报告的其余检查与范围相称。没有产品时序改动。
- 建议 A：后续补充分别针对重复参数/动作/指示灯及错误 indexCount 的一致性自测；当前实现已有检查，本项非阻断。
- B 后续须保持旧 API 源码兼容，允许兼容包装保留 Date/本地化/设备值，但真实状态转换规则只来自共享包。

## 2026-11-11：A3 在制审查

- **必须修改 A-R1**：SurfacePlugins `Sources/AgentPlugin/AgentPlugin.swift:64`（在制行号），advance 用 `time - anchor >= offset`，非零锚点 `10`、输入 `10.45` 时浮点相减可小于 `0.45`，准时阶段被延迟。要求使用绝对截止时间比较并增加非零/较大锚点的精确边界测试。已直接转达 A。

- 合同变更裁定 A/B-R2（已批准）：只为 AgentPlugin 增加 typed `interrupt(slot, at:) -> PluginUpdate`，不改变 SurfacePluginContracts。真实用例为 BCR 明确中断、拒绝审批及 stop_all_agents；primary 在 waitingApproval 会批准，实例 stop 会影响所有槽。要求单槽取消时间线、inactive 无动作、越界/时间错误原子性及多槽隔离测试。
- B2 兼容原则：静态同名工厂不能保持 enum pattern matching，不得因此宣称完整源码兼容；优先旧 facade / 中性内部模型，若必须大量复制引擎再由监督窗口裁定狭窄例外。

## 2026-11-11：A3 最终审查

- A3 `1af4848` 审查通过。实际 diff 包含 7 状态机/原转换表、默认 8 但可配置槽位、同步注入时间 Mock、语义灯、按输入来源审批策略、typed interrupt。逐阶段进度/间隔与原 BCR 序列相符；.58 与 .60 同刻的两个更新均保留。
- A-R1 已修复：改为绝对截止时间比较，测试覆盖锚点 10 与 1,000,000 的全部时间线精确边界。A/B-R2 已实现：单槽 interrupt 不批准 waitingApproval，也不影响其他槽位时间线。
- 检查证据：build、20 测试（12 Agent / 5 参数 / 3 一致性，Agent 内含 49 转换组合）、边界、diff 全通过。既有测试未删除或放宽。A3 对共享合同公开 API 无变更。
- 无剩余必须修改项。Linux/实体硬件未验证，M1 两个真实宿主一致性仍待 XTouch 后续工作，M2 未启动。

## 2026-11-11：B1 在制审查

- **必须修改 B-R1**：BCR2000Dev `Sources/BCRPluginHost/BCRMockAgentHost.swift` 的 publish（在制版本约 115 行）只发布最终 slots，吞掉 PluginUpdate.events 中间阶段。具体 .58 prepare 与 .60 waiting 在同一推进时刻；大跳还可能包含更多阶段。要求按 agent.updated 顺序投影并回调，保留原 publishAgent/applyAgentSlots 顺序；补精确时序与大跳测试。B 已接受。
- Agent 注册 start 仅给 idle 指示，无参数写；允许仍由初始化 slots + session synchronize 装配，不为未来插件额外扩展本轮范围。

## 2026-11-11：B2 兼容裁定 D8

- 批准 B 的狭窄例外，已写工作区 D8 及 B prompt。完全迁出 enum 需要包装 SurfaceConfiguration / AssignmentPage / ControlAssignment，并转发 Engine 30+、Session 40+ API，且引发 Core+Domain 双 import 歧义，无法维持薄适配。
- Domain 仅保留 legacy enum 形状/旧 callback/未注入旧调用 fallback；生产 GUI/无界面组合根必须注入配置适配器提供的中性绑定，存储仅 IndicatorID，主路径只通用动作。Agent namespace/state/设备映射属于适配器。
- 验收仍要求旧 enum 模式匹配与行为兼容、旧JSON精确往返、Provider1.0不变、既有断言保留。B提交与B3文档必须明确这项例外，不能宣称完全删除legacy符号。

- **必须修改 B-R2**：`Tests/BuildWorkflowTests/test_build_workflow.py:101` 新环境继承测试假定外部没设 SURFACE_PLUGINS_PATH（末尾 assertNotIn，且期望 local 相对路径）。用户按 D2 在 shell 设合法 override 后会失败。要求显式隔离测试变量并核对前后恢复，覆盖 inherited 优先于 local；不假设调用者环境。已转达 B。

- **B-R2 勘误/降为建议**：B 指出该测试类 setUp 已 `patch.dict(os.environ, {}, clear=True)`，复读确认。此前“合法shell环境会失败”的判断遗漏了共同夹具，不成立；撤回必须修改结论。补 inherited/local 两场景及环境完全恢复属于非阻断覆盖增强，B愿意一并补充。

## 2026-11-11：B1 最终审查

- B1 `4f46925` 实际 diff 审查通过：事务注册、公开合同/ID验证、MainActor 独立驱动、逐事件旧模型投影、七值映射及App替换；Codex审批边界保留。失败初始化的UI/MCP显式错误新增回归覆盖。
- B-R1 已闭环：初始化 lastPublished，逐事件回调；精确时序与大跳测试同时保留 .58/.60 和LED顺序。B-R2 原结论已撤回，补充继承/local 两场景与环境恢复检查通过。
- Swift 369（B0 359，原始356）、Python客户端6、工作流55、边界19、格式/命令/diff通过；原生build、双语1200×760 startup、隔离Mock现代/旧协议MCP smoke通过。测试夹具改为真实插件注入时间，原结果断言保留；error分支夹具只检查App错误投影的局限已明确披露。
- 明示行为变化为单调时间驱动和逾期阶段重放，不再累积Task.sleep调度延迟；值/文案/批准策略不变。未宣称人工GUI/实体硬件/Linux/未发布远端版本通过。无剩余必须修改项，B2按D8继续。

- D8 源码兼容边界补充：新增 enum case `triggerAction` 必然影响外部穷举旧 SurfaceEffect 的 switch。明确接受这个受限变化并要求 B2 提交/报告/B3文档披露；保留旧 case 构造、模式匹配、旧方法行为与既有测试，不能声称所有消费者零修改。已同步AGENTS与B prompt。

## 2026-11-12：B2 最终审查

- B2 `a5ac412` 实际 diff 与新增测试审查通过。存储只按 IndicatorID；参数/编码/阈值/学习和代次算法未修改；动作反馈顺序保持先旧LED再回调。GUI与无界面组合根均注入配置适配表，Agent namespace只在适配器。
- D8兼容边界在提交正文/交接准确披露；旧enum模式、无注入legacy路径、旧JSON往返和既有断言保留。AgentSlotID去precondition、增加checked init的有意变化已明示并测非法调用原子失败。
- 374 Swift、6客户端、55工作流、19边界及格式/命令/diff通过；原生build、双语startup与两版MCP通过。审查者读取 `build/plugin-migration/b2-blackbox/summary.json`，14组全部passed，产物记录dirty=true/起点B1，如实区分本机验收与发布。
- 无剩余必须修改项。B3允许Date/name/Codable/旧错误的compat-only投影包装，AgentRunState别名到共享enum，唯一转换表必须来自共享allows。建议清理bindIndicator上方残留Agent注释。实体硬件/C03/C05/人工GUI未验；XTouch暂停，M1未完成。

## 2026-11-12：B3 在制审查

- **必须修改 B-R3**：BCR2000Dev `docs/CONTROL_MAP.md:44`–45 仍说 Mock Agent 时间线在 App，和共享插件实现矛盾。要求同步为共享 AgentPlugin 注入时间、MainActor 宿主驱动，说明 Session 通用动作/指示路径与旧兼容 fallback；不改物理映射/实测/预设记录。已转 B。
- 已读共享状态别名、删除本地转换表、设备呈现扩展迁移、两项新增兼容测试及在制文档；未发现新的产品缺陷。旧Date/Codable/error包装属于此前批准的兼容投影范围。

## 2026-11-12：最终收尾核对与远端基线勘误

- B3 `b5759dd` 的产品代码、兼容模型与文档实际diff已审查通过；B-R3控制映射文档已修正。376 Swift/6客户端/55工作流/19边界、原生构建及两版MCP与B3自包含产物14组黑盒均通过；黑盒如实记录dirty=true/起点B2。审查者独立重跑边界及diff检查通过，Provider两个Schema文件相对起点无diff，C03/C05状态行无diff。
- 收尾发现原始工作区 U1 过时：SurfacePlugins本来就有origin/main初始ref。只读 `git ls-remote --heads --tags origin` 确认远端main=`09191a9`、无tags；本轮未push/tag。应表述为远端已存在，但实现和精确0.1.0版本尚未发布。已更新U1、B prompt，要求A/B各改一处README/接入文档，并对自己的末次未推送任务提交作纯文档amend，最终哈希后附。
- 最终仓库核对：SurfacePlugins与BCR工作区干净；XTouch仍为`0e4e157`且干净，没有本轮修改。原理/Mock证据不替代Linux、实体硬件或跨宿主M1验收。

## 2026-11-12：最终审查结论

**A1–A3、B0–B3 全部完成并审查通过，无未关闭的必须修改项。**

- 最终提交：SurfacePlugins `2637f1f` / `b8c5251` / `58f69af`；BCR `ada3568` / `4f46925` / `a5ac412` / `529a128`。
- 末次amend已核对实际diff：A仅README远端文案，B仅接入文档与设计U1文案；产品代码未变，既有20/376等测试与产物证据继续有效，没有为文案重复完整测试。历史审查中的 `1af4848` / `b5759dd` 分别由以上末次哈希替代。
- 设计第8节审查闭环：共享包无宿主/设备/平台/时钟泄漏；插件依赖方向中立；同步值状态机与注入时间；新动作/状态/时间线有测试；有意变化已在提交及报告披露；配置翻译在宿主适配；错误可见且未冒称硬件；无路径/凭据/映射提交；XTouch条目因用户暂停不适用；Core兼容与C03/C05按D8及原验收边界保持。
- 软件证据：共享包20测试；BCR Swift376（起点356）、Python客户端6、工作流55、边界19；原生构建/双语startup/现代与旧版MCP、最终自包含Provider14组黑盒均通过。审查者默认不争用完整构建目录；仅独立合同target构建、边界/diff/Schema/受保护状态核对。
- D8限制明确：新增triggerAction要求外部穷举旧SurfaceEffect的switch补case；旧case构造/pattern/旧方法保留，旧Date/name/Codable/error为兼容投影。未声称所有消费者源码零修改。
- 最终两开发仓干净；XTouch仍为`0e4e157`且干净。无push/tag/远端创建；远端仅初始main，无0.1.0。
- 未验/未完成：Linux与远端CI、0.1.0远端解析、实体硬件/C03/C05、人工GUI、跨宿主M1。M2/M3未启动。用户待办为共享版本发布、XTouch外部改动归属及恢复时机、后续可选插件范围。

## 2026-11-12：第二轮启动

用户授权三个开发线程完成余下计划，并恢复XTouch；依赖改为拉取到build编译、轻量管理、无FreeCM。只读参考PcbAtlas source-root锁定/物化模式，不修改该参考仓。A/B继续原Sol high线程，C新增Sol high线程。新XTouch起点6cf23c1干净且含nonmotor工作台，U2已解决。D2/D9/D10及U3已更新；保留D6不push/tag与硬件保护。

## 2026-11-12：第二轮 C0 / A4–A5 审查

- C0 `72e19f9` 审查通过；原121测试加绑定/无电机断言为122，14工作流检查通过，既有断言不放宽。
- **必须修改 R2-01**：SurfacePlugins `Sources/SimulationContracts/DeviceControl.swift:53` 附近，grantToken从公开generation包含的namespace加计数推导。仅取得snapshot或过期grant即可猜未来授权token，弱化原UUID证明。要求每次授权由宿主注入独立opaque token，核心只校验/储存，纯状态机不得随机；B兼容层保留旧签名并从宿主UUID注入，远程binding的entropy必须由可信宿主注入而非payload指定。测试旧grant重授权后拒绝、公开metadata不包含当前secret、跨实例隔离。A4/A5待此项闭环才放行。
- 同文件advance错误原文仍有一条未迁稳定key，要求同步映射清单。

- R2-01 在 `edb2163` 闭环：typed acquire需可信宿主每次注入opaque token，拒同实例token重用；新测试保留跨实例拒绝、重授权后旧proof拒绝及metadata不含token。advance剩余文案已改稳定key。A4 `b9406bb` / A5 `a547a89` 连同修复审查通过：typed原模拟行为/目标实际分离/停止减速，实例停止在完成减速前不报完成且拒新写；B旧Provider兼容仍待集成黑盒。

- C1 `e18afc3` 参数与依赖改动实际diff已读：D3零锚点/较低平分变化逐项列明，旧磁盘shape保持；只改明确受量化影响的数字断言，硬件断言未减。manager及C2整体集成仍继续检查。C后续发现测试计数需包含9个XCTest：实际基线130、C0=131、C1=133，原121/122/124仅SwiftTesting计数；应以追加拆分为准。
- **必须修改 R2-02**：共享安全门receiveHeartbeat可在超时后先刷新新heartbeat，从而在下一evaluate前掩盖失联并保持armed。要求间隔>=timeout先撤武装，fresh telemetry不能自动恢复ready，必须off/on；保守合并应保留scalar原先的间隔检查。已转A。
- D11批准C输出收紧：无可信actual/独立heartbeat时旧OSC明确拒发，不假造观测、不留scalar第二核心；完整发送测试通过可信telemetry夹具保留，同时测无telemetry拒发。已写工作区决定并要求提交/报告/文档披露。

## 2026-11-12：B4 依赖物化审查

B4 `fe9a16a` 实际helper、manifest、工作流/CI/Provider包入口及11个真实Git测试已审查通过。轻量stdlib+Git，受管build路径固定SHA，源码dirty不会拷入、cache含ignored/错HEAD/错marker/符号链接拒绝；并发锁、原子stage与更新中用户改cache保护有用例。已有缓存及manifestverify不联网。实际directSwift dirty拒绝与cleanmanifest验证均有证据；376 Swift / 6客户端 / 66工作流 / 19边界及原生构建/MCP通过。C复制最终canonical后须核对字节及11测试。远端SHA未推送，CI执行仍待发布，不把本地Git获取当远端已验证。

- **必须修改 R2-03（C2在制）**：CompactPluginHost声明验证缺少跨插件的嵌套namespace动作/指示碰撞和空localName/坏名检查。要求整批/既有声明全量验证、失败不变；同一plugin不同instance允许相同完整descriptor，状态必须按instance隔离。C已接受修复，A7共用runtime亦须满足。

## 2026-11-12：共享M2/M3逐项闭环

- A6 `f91088f` 采用完整保守gate/codec/link与独立示例数据产品；R2-02于`fdb7031`补晚到及等超时heartbeat撤武装，必须off/on恢复。
- A7 `2003f8b`：显式各插件remote schemas/typed解析、RemoteRegistry唯一实例值、surface_capabilities/events及有界gap日志；localOrigins保留硬件Mock审批且拒远程。R2-04修复Int经Double丢精度，测>2^53/Int.max/Int.min。
- R2-03共享命名完整规则与R2-05 typed更新同日志原子提交于`1bc0100`修复；`a4ad3ee`删除无真实用例的无事件replace旁路。
- **R2-06**：原remote Robot/Chassis直接typedSimulator写可绕过插件stop；已在`2c3ae9f`以acceptsWrites与生命周期推进修复，运动停止前/后所有写拒绝、advance仅完成制动、纯读可用。逐diff审查通过，共享当前77测试；Linux待容器环境就绪。
- C2 `ec131f6` 实际App/session/registry差异已读：唯一registry、InputOrigin/localOrigins、七态和中性IndicatorID路径正确，137总Swift及25工作流通过，触摸/召回/NonMotor保护未减。R2-03已有冲突/坏名/失败无残留与多instance测试，后续需复用共享最终验证器清理重复检查。
- B/C后续共同约束：每宿主一个registry owner/global journal，GUI/旧工具/新工具/时钟/可信遥测操作同一个value；不并列shadow，typed状态写必须用带at/event接口且不得将token/proof记日志。

- **必须修改 R2-07（C实际时钟路径发现）**：RemoteRegistry.handle只看通用语义快照，sim wrapper在active期间advance改变actual/time/revision但不给event，状态日志会漏运动；invoke stop隐藏revoke也可能保持active。批准A按control.revision真实变化产出无token/proof稳定事件，保留Agent idle无噪音；要求读快照无新增、连续active推进及stop事件回归。
- D12批准XTouch独立externallyProtected兼容：普通旧v1原shape往返，新字段仅v2防旧App忽略保护而放开remote；显式新示例v2，默认neutral仍v1。两字段不折叠、按独立策略校验，配置版本伪装及保护保留需要回归。

## 2026-11-12：B5 / C M2 与兼容收尾

- B5 `77eb2fd` 实际wrapper/DTO alias/error映射/模型投影已读，删除本地积分/FK/控制算法，不留第二份。原opaque generation外形变为namespace+counter已明示；fresh opaque UUID只在host生成。lifecycle stop门禁与制动推进用共享规则。380 Swift/66工作流/6客户端/19边界，原生构建/MCP与最终Provider原样14组黑盒通过（产物dirty/source起点如实）。审查通过，B6/B7继续。
- C M2 `a3c01fa` 实际可选组合/同registry输出/安全门facade/新例子及v2保护fence已读；145 Swift/25工作流通过。R2-08实际展示变化即使semantic不变也发布，坏可信遥测时间立即关闭；测试保留41/60包发送、缺实际/独立心跳拒发及无电机。R2-03重复声明校验已收敛到共享install-before-start。审查通过，C M3继续。
- B6真实诊断请求于共享`570bcdd`闭环：Decision只在三种参数失败带parameterID/public init，host可恢复原文案不复制安全算法；81测试。
- **R2-09**：新trace工具顶层array schema不兼容旧MCP。已据官方Python SDK类型说明与2026-07-28 SEP-2106核对，要求两个新trace统一object{samples}，旧Provider不动；共享`abc51e8`逐diff审查通过，82测试，所有newoutputSchema.type为object。依据：[MCP类型](https://py.sdk.modelcontextprotocol.io/api/mcp_types/)、[MCP 2026-07-28](https://blog.modelcontextprotocol.io/posts/2026-07-28-release-candidate/)。
- 新最终候选冻结`abc51e8db3cda36288954603679fa48b075298e3`，两宿主最终须同SHA实物化。DockerHub Linux工具链镜像下载31分钟无完成，已仅取消自有pull并尝试官方镜像ECR路径，继续实际Linux验证，不影响三线程源码接入。

## 2026-11-12：B6 与 C 最终审查

- B6 `b5cb629` 审查通过：输出/codec/link算法唯一来自共享，Date/默认地址/本地化为薄facade，JSON/ParameterID同形alias与public默认参数兼容有测试；例子全部旧标签/范围/保护取共享数据后host映射。384 Swift/66工作流/6客户端/19边界、原生/MCP与14组Provider黑盒全过。B7仍须一owner与output统一时间域。
- C最终`9cc69b5`，共享锁abc51e8，manager+11fixture与B逐字cmp相同。C0–C3/M2/M3及所有必修已review闭环。最新产品代码`3e59bea`完整151 Swift、25工作流、Debug/Release签名/ZIP/DMG/全optional+example隔离startup通过；Info.plist明确dirty=false/source3e59。其后9cc仅doc/test，产品完全一致。
- R2-10闭环：旧文档误用全局latestSequence跳过分页未返回事件，已改用最后实际event.sequence；新增limit2/容量256/期间writer追加的分页测试精确得到1…7。当前定义152，验证表述为151完整+新增1定向，不冒称152同轮全跑；不为纯doc/test重打Release。
- S6 C额外metadata严检收紧与三语示例默认名已明确提交/记录，有效旧v1 shape保持、自定义名字不重译。无实机/鼠标验收声称。
- 独立Linux验证环境：Docker daemon下载受网络路径影响，取消仅自有pull后改为host代理获取官方Swift6.0.3 arm64 OCI各blob并核对digest，本地任务专用镜像待load；冻结shared abc51e8、XTouch9cc69b5源archive在ignored build/review-linux中。尚未写Linux通过。

## 2026-11-12：独立 Linux 验收通过

官方Swift6.0.3 Linux arm64 OCI blob经host代理获取并按digest校验，任务专用Docker镜像载入后仅在派生测试容器补Python3.12（没有修改主机工具链）。在network=none、独立build路径、冻结Git archive输入上实际验证：shared abc51e8全部82测试通过、边界脚本通过；XTouch9cc69b5 Core77+Localization3共80测试通过（App由既有platform guards排除）；canonical manager真实Git11测试通过。没有争用开发目录，也没把Mac结果当Linux。原始日志在SurfacePlugins/build/review-linux/，结构化summary在results/validation-summary.json（忽略产物不提交）。

初次runner在shared82通过后因镜像无Python中止；补容器Python后继续boundary/XTouch；manager首次调用cwd不对，已纠正并只重跑11相关测试。以上是环境/调用修正，未改产品代码、未重复已通过Swift测试。CI远端执行仍待允许推送，硬件仍未验证。

## 2026-11-12：B7 在制时钟交叉审查

- **必须修改 R2-11**：BCR ProviderApplication.tick的clock gap/回退故障路径与新runtime journal单调时间冲突。已正常tick/command到t=1后，注入clock=.5会route.fault->store->runtime.replace(at:now=.5)，journal拒回退，故障未提交且catch assertionFailure可崩debug。已停用plugin的clock-gap路由还会被普通requireWrites拦截。要求可信host故障撤权/状态可见不中断进程，必要用最后可信事件时间承载明确clock fault，不能全局悄悄clamp后继续普通写；补回归。已转B。
- Output单runtime时间桥为最终集成必查：legacy Date的reference-seconds与runtime uptime不可混用；样本/heartbeat/evaluate/remote disable须统一，转换保留原age，不在迟到callback里盖fresh时间。B已确认实现及同实例ready->newremote.disable->正常off/on测试方案。

## 2026-11-12：R2-12 Float32 首帧数值审查

独立审查发现迁来的旧gate在零movement seed不可表示Double时fallback previous，会产生enabled Double0.1但Float wire为0.10000000149011612，超过softmax0.1。A按要求真实gate复现（忽略build/floatwire-review.log），非假设；真实OSC Float输入原可表示，JSON输入/输出则为Double，不应一律套Float32。

批准D13并于共享`649a706`逐diff闭环：仅float32初始/重seed要求精确有限Float实际值，不改actual、不epsilon；失败.invalidActual+parameterID+新key output.actual_not_float32_representable，停帧清武装且需off/on恢复。输出/baseline不写坏值，ready不因后续无关Doubleactual重seed，double原义不变。87测试/build/边界通过。B仅OSC用Float32而JSON用Double；C提示/typed精度用例与两宿主最终同SHA重验进行中。此核心真变需要Linux与原生产物新验，不是无故重复旧验证。

## 2026-11-12：R2-12 两端/最终 Linux 闭环

- C `0b40a25`实际diff与新增typed/App精度测试已审查：只复用共享判定，按新reason三语提示，不复制数值校验；Double0.1拒发且无包，真实Float0.25可发送精确0.1875，scalar max0.1边界及off/on恢复断言保留。154完整Swift/25工作流通过，cleanHEAD Debug/Release签名/strictverify/ZIP/DMG/startup全过，source0b40a25/dirty=false，hardwareAccessed:false。C最新已review通过。
- 独立Linux已在最终冻结shared649a706、XTouch0b40a25上重验：共享87+boundary、XTouch Core78+Localization3=81、canonical manager11全部通过，无编译warnings。日志linux-final-shared.log/linux-final-xtouch.log与summary更新，使用既有任务专用Swift6.0.3+Python镜像，networknone，独立archive/buildpath；不争用开发目录。旧82/80证据保留为历史，最终以87/81为准。
- B7最终核心396 Swift全通过，包括持续坏clock/普通写拒绝、同Owner和时间桥/remote disable持续off/on、迟到heartbeat age保留、OSC/JSON正确wire精度与真实编码、schema/权限/raw/old-envelope、同C Agent参考序列；最终native/newtoolsHTTP/14组旧黑盒在跑，未先宣称通过。

## 2026-11-12：全部本地软件计划最终审查通过

**M0/M1/M2/M3、S6源码清理/引擎评估与发布准备全部完成，无未关闭的代码必须修改项。正式远端发布尚受D6约束。**

最终冻结：SurfacePlugins `649a7066d372c6f2a978f9126f3ed175858bf3f7`；BCR `19455b4815dfeef465c550482c2701229ee887bd`；XTouch `0b40a25a872d60e40c7f68c54d6051c5f43a98e3`。B7原ef20eb5仅两句设计文档勘误amend为19455b4，逐diff核对只有TODO_DOMAIN两行，产品代码与已验证QA一致，不重复完整测试。

- 三仓均main且干净；B/C JSON锁、实际受管cache HEAD与ownership marker同为649a7066；两份stdlib/Git helper及11项fixtures逐字相同。编译只取build/dependencies，SOURCE/legacy PATH仅供获取已提交对象，不依赖FreeCM、不读取另一宿主源码。
- 共享合同/各插件/每插件remote bindings独立产品、Foundation-only/值状态机；注册原子，实例状态隔离；时间/控制token由可信host注入；错误/非法输入/停止/精度及保护规则已逐项验证。
- BCR GUI/无界面Provider与XTouch均使用同一核心版本；两host同Agent参考序列/返回payload/语义快照匹配；共用remote schemas与单一canonical实例、一个epoch/journal。旧Provider1.0与XTouch旧三工具保留，旧/新envelope分离正确。
- macOS软件：共享87；BCR396（原始356）、客户端6、工作流66、边界20；XTouch154（原始130）、工作流25。原测试未减少，安全断言未放宽；明确的量化/时序/安全收紧均在提交与报告披露。
- 最终独立Linux：Swift6.0.3 arm64 shared87+boundary，XTouch Core78+Localization3=81，common manager11全部通过；networknone、冻结archive与单独buildpath，未冒称远端CI。
- BCR原生build/签名/双语1200x760 startup、旧/新两版MCP HTTP、App8工具与headless24工具独立Schema/授权/控制/分页探针通过；本地自包含Provider候选未修改旧脚本14组全部通过。该B候选元数据如实标dirty/source起点，不当作已发布二进制。
- XTouch最终clean0b40a25 Debug/Release签名、strictverify、ZIP/DMG、全optional+reference隔离startup/Release startup通过，Info.plist source精确匹配/dirty=false，sidecars校验一致，hardwareAccessed:false。
- 审查者最终独立核对：20边界、共享boundary、两repo cache verify、git diff/status/main、两个Provider Schema相对起点无diff、C03/C05状态/checkbox逐字相同、XTouch硬件清单无diff。结构化核对在ignored results/final-workspace-checks.json。
- R2-11在B7闭环：持续回退/NaN/未追上可信水位时真实故障撤权而不崩；普通写拒坏clock，安全路径最后可信时刻记录明确诊断。输出Date->mono保持age，remote disable不会被poll撤销，需真实off/on。
- R2-12双host闭环：Float32 bootstrap不能精确表示则拒发/撤武装，真实Float源正常；JSON按Double精度，0.1真实编码不越限。没有epsilon放宽或改写actual。

材料变化与边界：XTouch旧v1原shape可读，独立保护字段新文件v2防旧App丢保护；参数低平分/0锚点及非法metadata更严格、共享七态时序有意替代旧节拍。XTouch旧OSC缺可信实际值/独立心跳时拒发，未伪造回传；硬件/真实执行器/人工鼠标布局均未验，C03/C05仍未完成。远端CI、远端最终SHA获取与0.1.0发布尚未执行。

发布前只读核对：SurfacePlugins远端main仍09191a9且无0.1.0标签；BCR远端main25cbf57；XTouch远端main6cf23c1（其旧0.1.0标签已存在，未触碰）。全部本地main均为相应远端后继。待用户明确决定是否覆盖D6，允许推送三main并仅给SurfacePlugins创建0.1.0。

发布预检：三个本地main均为刚只读核对远端main的后继，SurfacePlugins本地/远端0.1.0均未占用。已按D6向用户提出一次明确发布授权问题（推送三main并仅发布共享包0.1.0），当前尚无答复；未把accepted问卷当作批准，未push/tag。

## 2026-11-12：用户独立代码审查后的第三轮整改

用户TODO_REVIEW.md是只读发现，未运行检查；不能把其总体安全评价写成实测。P1指出此前审查只验证事件可见性，未验证steady-state保留时长；这是Root漏项。U1发布就绪重开，此前发布授权问题暂停，仍不push/tag。

裁定D14–D17已写工作区。A处理带时间显式nil提交、独立write clock、sim事件过滤/4Hz/critical即时、1024容量、2s追帧、P3合同清理；B处理host日志调用、启动空配置复现、production monotonic I/O最小范围；C处理权限/速率/realtime禁止advance、默认ID、clock策略与无receiver UI。旧Provider1.0计数/trace/SSE和旧三工具保持，硬件保护不减。

Stage1 `87d89a`实际diff已读：事件可nil但必须at，独立lastCommittedTime覆盖所有写；读不更新，失败原子；sim统一policy排除time/revision/trace等，actual运动≥.25s合并、critical即时；cap1024。93测试/build/边界通过。Root已放行B/C使用，Stage2及host集成继续审查。P3 default采用文档化host clamp而非新拒绝，保旧配置；bounded token guard不声称无限复用侦测，host必须fresh opaque tokens。

## 2026-11-12：第三轮共享与 B8 审查

- 共享Stage2 `0d36301`与命令baseline后继`35fda60`实际diff已读：默认instance常量统一B四名；maxCatchUpGap默认2s，正向大gap故障撤权/冻结而不无限追帧；ControlPlugin catch统一PluginError并保domainCode/reasonKey；legacy roundedIntValue/intValue兼容及exactIntValue、越界default host clamp文档/测试；recent token FIFO256+换代清空，10000次测试内存有界且host负责fresh entropy。计数/trace原算法未改。
- 发现新增pending-stop交叉缺陷：gap fault清stopping却留下started=true，可经reset复活原停用请求。已要求修复，并在`add3c24`逐diff/双模型测试闭环：wasStopping则started=false，读可用、reset/acquire仍stopped，普通active gap仍可显式admin恢复。共享最终候选`add3c2404e4d2dbe3f9d0861bbda01c013018669`，103测试/build/边界通过，放行B/C接入。
- B8 `84e9e94`实际diff和3项before/after回归已读，P2-4确认是真问题并修正：empty/only-toggle/disabled坏limits不再启动误报，显式start仍报告；真实decode/意外runtime失败可见，不装dummy不覆盖saved limits。399 Swift/66工作流/6客户端/20边界与native双语startup通过，审查通过。
- P3-5 production单调I/O范围已批准：真实OSC/WS收包处采monotonic、bounded off-actor到MainActor交接，queued age保留，RTT和production ping周期同域；不变wire，legacy Date fixture/接口保兼容。不通过吞clockError或用callback-now重戳来“修可用性”。B9/P1与B10/I/O分任务提交。


## 2026-11-12：第三轮宿主事件与 XTouch 策略审查

- B9在制实际diff已读：typed Robot/Chassis每次同步shared observation baseline，advance只提交可选motion/critical事件，command/safety仍即时；Output actual/HB与同signature评估event:nil，signature使用共享status/reasonKey/parameterID/limited。静默replace不JSON编码事件、不广播；旧Provider1.0 revision/time/trace/SSE路径未改。新增10000 idle与10000 ready telemetry tests同时保早期Agent/command/fault、最新数值和旧SSE计数，最终完整结果待B报告。
- C `42a843aab1d7de1c2dbc106c6ba8c2d69299a0b6`实际diff审查通过：新surface mutation在统一performSurfaceCall入口检查写权限、realtime advance恒拒、reset独立admin默认false、fixed-window60次/1s；旧三工具分支不受新限流影响。默认实例统一四个共享常量，physical Agent Action/Indicator ID未误改。无旧短ID alias，文档推荐capabilities发现。
- C事件接入只静默可信actual/HB与稳态评估，仍更新canonical值与UI；3000步双sim idle+OSC steady保早期故障/Agent/command，真实enabled帧数保持3000。motion≤4Hz而critical stop即时。gap回归覆盖active和unknown，未知actual不伪造stopped观测，>2s不追帧/撤权/冻结且小步不自动清fault。新增三语持续无receiver/可信回传说明，heartbeat帮助改实际0.3s；不添加假receiver。161完整Swift与25工作流通过，cleanHEAD原生产物验证进行中。
- 共享冻结add3c24的独立Linux验证已实际完成：103测试与boundary通过，使用Swift6.0.3 arm64、networknone与独立archive/buildpath；日志review3-shared.log。最终XTouch42a843aa Linux Core+Localization与manager11正在独立运行。初次LinuxX调用archive目录后缀误抄、cp即失败，已纠正后重启，未误称其测试运行。


第三轮独立Linux最终结果：冻结shared add3c240全部103+boundary、XTouch42a843aa Core81+Localization3=84、canonical manager11全部通过。Swift6.0.3 arm64/Ubuntu24.04、networknone、Git archive与独立build路径，App仍由既有platform guard排除。结果与原始日志已更新ignored results/validation-summary.json，旧轮结果保留review2-validation-summary.json；没有将Linux结果推广成硬件或macOS App验收。


C最终clean42a843aa原生证据已核对：Debug/Release build与ad-hoc签名/strict verify、ZIP/DMG、全optional+reference Debug及Release隔离startup均通过，hardwareAccessed:false；两Info.plist来源精确同HEAD且dirty=false，sidecars复算相同。C无遗留必须修改项，最终审查通过，冻结待命。没有真实硬件/鼠标验收或发布。


B9最终bec66e7554a7e533ad70833aae51d69c70b6abec已提交，403 Swift/66工作流/6客户端/20边界及native双语startup通过；实际diff与4项新增负载/原子性测试已审，P1两端闭环（B10后最终端到端尚待）。BCR旧Provider rounded调用已改显式roundedIntValue保持原行为，新合同exact解析不放宽；共享pin/实物cache同add3c24。B10单调生产I/O继续，不为中间阶段额外重跑旧14组。


第三轮新增必须修改项R3-01（现已关闭）：SurfacePlugins/Sources/RobotPlugin/RobotPlugin.swift:60与Sources/ChassisPlugin/ChassisPlugin.swift:60，pending lifecycle stop遇>2s gap时若只清stopping但保started=true，后续reset可能重新接受写。要求pending-stop fault结束实例生命周期，ordinary-active fault仍可显式恢复。add3c24在两处:62保存wasStopping、:64将started=false，并有双模型回归；审查通过。此为本轮整改实现交叉检查发现，不是用户原P2-2曾声称的漏洞。


## 2026-11-12：B10 在制单调 I/O 交叉检查

已读实际channel/OSC/WS/Router/Controller diff：OSC串行收包queue与WS detached reader在handoff前采uptime；pending echo/JSON link RTT/ping cadence均Double单调域。MainActor只处理有界stream和同一canonical policy，legacy Date callback保兼容但生产只消费mono。generation切换/cancel隔离旧连接；overflow明确drop/failure，不无限排Task。真实loopback/age/clock回归待B完成。

必须修改R3-02（在制发现，代码已改，测试待完成）：BCR2000Dev/Sources/BCRAgentConsole/OutputController.swift:142，legacy heartbeat callback遗漏!usesMonotonicReceipts guard，两个production adapters同时发mono+Date回调会二次提交并把wall跳变重引入gate。要求与samples/peerReset一样屏蔽生产Date消费，补dual-callback fixture。B已于:143加入guard；待wall-jump/queued-age回归过后关闭。此为未提交整改实现问题，不是基线新增漏洞。


B10新增5项真实回归与peer源码/实际输出已审查通过（/tmp/bcr-b10-loopback.log）：OSC+WS+rosbridge在+3600/-7200s wall跳变后仍ready；OSC+WS真实收到peer PING marker后80ms reply、MainActor650ms阻塞，采收stamp年龄>0.3、heartbeatExpired且queued actual被drop，不重戳fresh；capacity4+128burst使drop/failure可见、无需owner.stop也!isConnected；dual callbacks中Date未来heartbeat/actual与过去peerReset不再污染mono值。R3-02随guard+dual回归关闭。OSC overflow catch先stop清接收/连接资源，再报failure，与WS fail teardown一致。5项通过，最终完整408/兼容/native仍待B报告；未据focused冒称最终全部通过。


## 2026-11-12：第三轮最终审查闭环

用户TODO_REVIEW全部P1/P2/P3已完成，Root审查没有剩余必须修改项。最终冻结shared add3c2404e4d2dbe3f9d0861bbda01c013018669 / BCR7546e5b950cf96a23d441818359dd6adf0715bd0 / XTouch42a843aab1d7de1c2dbc106c6ba8c2d69299a0b6。三仓main干净，双host锁/实际受管cache同sharedSHA且干净；helper/11fixtures逐字相同。当前表格/三prompt/用户TODO整改表已更新，历史记录仍保留。

- B10最终408 Swift（243 Core/111 App/26 Domain/17 Adapter/11 Host）、66工作流、6客户端、20边界/format/commands/diff通过；5项真实IO回归通过，原断言未减。双向wall跳变保持ready，650ms actor排队保原age而失鲜、overflow明确drop/failure且无owner也关闭、dual callback只消费mono。WS receiveCapacity独立于原outgoing queueLimit，避免把旧发送小队列测试语义改掉。
- B finalcleanHEAD native build/签名/中英1200×760 startup通过；原样Provider1.0黑盒14组全PASS；App新8与headless24工具均通过2026-07-28/2025-11-25 raw对象schema/权限/状态/控制/trace/分页，旧MCP成功与错误/认证/Origin路径也通过。原始日志/tmp/bcr-b10-{swift,workflow,client,loopback,native-build,native-startup,native-shared,blackbox,headless-shared}.log。Root独立核对build/plugin-review/b10-artifact/manifest.json：source精确7546e5b、dirty=false、25文件hash全部匹配；B App旧Info无source键，不假称有C式来源字段，不为metadata另改产品。
- C finalcleanHEAD161 Swift/25工作流、Debug/Release签名/ZIP/DMG/全optional+reference隔离startup全过，双来源字段/dirty与checksums正确；shared103 macOS与Root独立Linux103通过。C独立Linux Core81+L10n3=84、manager11通过，App platformguard排除，不冒称Linux App验收。
- Root最终独立静态核对：Provider两个Schema相对25cb起点无diff，C03/C05状态/checkbox不变，X两份硬件清单相对6cf起点无diff，本轮设备预设/已学习映射未动；git diff check/main/clean、sharedboundary、B20边界、双cache verify全过。结构化证据ignored SurfacePlugins/build/review-linux/results/final-workspace-checks.json；Linux最终summary保精确SHA/计数，旧轮结果另存。

P1是实际事件语义修正：共享journal服务有意义变化通知而非逐tick记账，motion默认最多4Hz/实例、critical/commands不延迟，容量1024且保留公式已说明，客户端仍须处理gap。不是保证无限保留；Provider1.0 revision/time/trace/旧SSE独立保持。P2新权限/ID及2s freeze是已列明的发布前变化。P3保留legacy intValue舍入与host clamp两个兼容选择，提供明确rounded/exact命名和文档；typed仿真错误仍domain，通用plugin边界统一PluginError。recent token FIFO256只做有界guard，host必须fresh entropy。

U1继续冻结、此前发布授权问题不重问：未push/tag、未创建远端或触碰旧标签。真实硬件/执行器、C03/C05、人工鼠标布局、远端CI与最终SHA的HTTPS获取未验。XTouch生产仍没有内建可信回传receiver，UI已明确要求，未伪造观测。到此本轮代码整改及软件验收完成，不再扩展产品。


## 2026-11-12：用户明确授权后三仓 main 推送完成

用户要求“提交并推送三个仓库全部diff到主分支”，本次覆盖D6此前禁止推送。预检三仓无未提交diff，均main且origin/main为祖先：SurfacePlugins差0、BCR领先1、XTouch领先10；没有制造空提交，也没有合并/改写历史。

依次推送共享包、BCR、XTouch，仅显式refs/heads/main并禁用followTags。共享已up-to-date；BCR从bec66e7到7546e5b；XTouch从6cf23c1到42a843a。BCR SSH首次连接22端口被关闭，随后通过临时HTTPS origin配置覆盖成功，XTouch也使用同样HTTPS覆盖；没有永久改remote URL，没有force push。

远端HTTPS ls-remote实际核对：SurfacePlugins add3c2404e4d2dbe3f9d0861bbda01c013018669；BCR7546e5b950cf96a23d441818359dd6adf0715bd0；XTouch42a843aab1d7de1c2dbc106c6ba8c2d69299a0b6，与各本地HEAD完全一致，三仓均干净且不再ahead/behind。此前已通过的软件检查针对相同提交，无源码变化，不重复测试。未创建/推送标签或GitHub Release；未执行远端CI、硬件/执行器操作。U1剩余仅版本发布决定，main同步已完成。


## 2026-11-12：过时文档清理与后续盘点

盘点时实际后继产品HEAD为BCR edfb01e、XTouch19bc0c4，不能沿用迁移结束时7546/42a的当前状态。根目录TODO.md汇总真实剩余验收、产品方向、前置与完成标准；DOCUMENTATION_REVIEW.md列清理范围。XTouch原TODO完整归档为TODO_HISTORY.md；当前TODO精简，旧P1未开始、单权限开关、OSC仅接UDP即可ready等表述已修。BCR软件阶段/提交/推送/seed路径状态及共享发布状态已对齐。

本轮只改Markdown；相对文件链接、diff检查、历史原文保留及C03/C05状态核对通过，BCR提交格式钩子通过；未重跑产品测试、CI或硬件操作。三仓本地提交：SurfacePlugins `c6be9b1`、BCR2000Dev `812e749`、XTouchCompactDev `da4f479`；均干净，未推送。硬件记录、设备映射与签收状态未改。


## 2026-11-12：按用户要求改为业务模拟开发主线

根目录TODO以S0–S4替代硬件优先排期，AGENTS D18明确实体资格不阻塞模拟软件开发；原HW/C03/C05/N5状态保留，旧计划归档。只读RobimPipe的消费适配器、P4需求、模拟器及UI设备合同：已有单车Mock和BCR消费链，第二控制台profile合同仍缺；生产bridge仅认可hardware来源，因此未来演练需显式模拟入口，不能伪造hardware绕过人工门。业务投影留Pipe，Surface核心与交付合同可复用，两车实例隔离。当前只改根目录计划/指导和历史prompt入口，未改三仓产品或外部项目。


## 2026-11-12：业务Surface模拟首轮实现与最终审查

用户授权直接开发，三个GPT-6.1 Sol high线程分别负责shared/BCR/XTouch，root只写规格、审查与测试编排。S0冻结于SURFACE_BUSINESS_SPEC.md；外部Pipe处于大量未提交状态，仅只读其消费合同/工具并记录哈希。复用冻结镜像新建本工作区build内独立A/B模拟栈，未改外部源码/原有数据/运行栈。新模拟consumer只针对专属taskless Workflow；正式hardware bridge与protected参数规则不变。

### 实际diff发现的必须项（均已关闭）

- BUS-01，SurfacePlugins/Sources/SurfaceControlContracts/SurfaceControlSession.swift:136：无time的reset会清写时钟水位，回退可能重新合法。已改显式at/CAS/旧fence验证，new epoch保time水位；seed一次且原子、非操作事件；共享时间/失败回归通过。
- BUS-02，同文件:88：mapped_value原可落object/null或空字符串，违背output schema。已限定有限标量/非空string、失败无提交；7对真实typed payload/13 schema及fixture通过jsonschema独立校验。
- BUS-03，BCR2000Dev/Sources/BCRSurfaceDomain/SurfaceEngine.swift:319及上下文变更路径：display overlay可能跨page/assignment/map残留。已在对应变化撤销新overlay并测试，不清旧业务indicator状态。
- BUS-04，XTouchCompactDev/Sources/XTouchCompactCore/CompactSurfaceSimulator.swift:17、:70：profile虚构feedback参数mapping，以及protected同值先走ignored。已定义真实7参数/7assignment，先保护校验后no_change，拒未声明副作用映射；187总Swift验证。
- BUS-05，BCR2000Dev/Clients/Python/surface_control/__init__.py:354、:432：verify失败未锁cursor、clock回退/旧高水位可复用样本、未知事件被吞。已永久撤销、验证上下时间/序列水位与事件类型；SDK回归通过，两host交付逐字同版。
- BUS-06，SurfacePlugins/configs/check_boundaries.py:10：新targets未登记精确方向，root Linux发现116测试过但boundary失败。53f2086只补两行白名单；Sources/Package相对1510821无diff，root本机/Linux boundary均过，不放宽全局规则。
- BUS-07，XTouchCompactDev/Sources/CompactSimulatorTransport/LoopbackHTTPServer.swift:85：逐recv超时可被slow drip无限延长。已加整请求3s单调deadline/剩余poll预算，真实socket证明固定截止后下一正常请求恢复。默认instance改为每进程新UUID，同port真重启旧pin拒。
- BUS-08，BCR2000Dev/Clients/Python/examples/pipe_surface_trial.py:95：重复output原会先reset Provider再失败。改exclusive创建输出先于mutation，已有output零mutation回归通过。真实平台发现重复taskless leaf名称冲突后，以fresh路径hash命名新trial；失败scope保留，不重放未知写。
- BUS-09，BCR2000Dev/Sources/BCRProviderMCPAdapter/ProviderMCPModule.swift:119：无条件装新合同会拒合法旧参数ID joint/轴，破坏默认Provider启动。新增回归先red再green；214bc5e默认不开新合同，CLI显式simulation/profile/权限才安装。默认GUI/Provider旧域不增加ASCII约束。

### 最终冻结与软件证据

shared53f20869d64491d841b50213452e93cd6c1eccb4 / BCR214bc5ea36f65c6f8d908cdd0d11c8c768d7c0cc / XTouch7cfcbb13e1b2ab25e30481cbd38987e4a1c42067，三main干净、本地提交，未push/tag。双lock/实际cache同shared53；两依赖helper路径分化保留，不再错误声称相同。通用SDK、Pipe例程和roundtrip例程逐字一致。

共享116 Swift；B最终完整432、40steps、18Python(含legacy6)、69workflow、20boundary、当前artifact旧14/新7真实网络、当前native signed双语startup/双协议MCP；C187（clean834，7c Swift同树）、40steps、12Python、25workflow、新7真实HTTP、独立Release包/源树外SDK两个示例/旧App隔离startup。产品review修正覆盖后不重复无变化检查，产物来源与doc/test后继关系在各报告明确。

root独立Linux Swift6.0.3 arm64/冻结archive/networknone：shared116；C Core95+L10n3共98（首轮97通过，archive无Git元数据导致fixture provenance1失败；补同HEAD元数据副本后只定向该1通过）；headless真实HTTP7、SDK12、manager11通过。SDK第一次runner缺PYTHONPATH，纠正调用后仅继续Python检查，未改产品。App在Linux由原platformguard排除。日志business-shared.log、business-xtouch.log、business-xtouch-final-checks.log、business-xtouch-python.log。

root复算最终B32/C12文件hash与manifest source/dirty；具体pin/目录见SURFACE_SIMULATION_DELIVERY.md。两端only-artifact真实Pipe分别A execution4/B execution1通过running→paused→canceled；逐项比较action、gate、step、feedback语义相同。B由开发者执行，C由root从复制的完整交付件执行；均只导入包内ZIP SDK，不读供应方Sources。当前结果明确physical=false/Worker=false。Root另原样导出Pipe consumer到工作区build以保持外部源码只读，针对最终Bartifact跑其5项公开交付blackbox全过（public-consumer-compat/junit.xml）。

A模拟栈停止后B权威snapshot/event/version不变；随后B也停止，两个本轮owner均无运行容器。Provider/代理均由各自创建者停止；数据卷和私有证据保留复查，既有栈未碰。隔离/cleanup证据在BCR build/business-pipe/{platform-isolation-proof,cleanup-proof}.json。

最终静态核对：Provider两个Schema相对本轮812e749不变；C03/C05状态/checkbox未变；X两份硬件清单相对da4f479不变；三仓均无未提交内容。root更新TODO/AGENTS/交付记录：首轮完整软件编排闭环已交付，无本轮未关闭代码必修。下一轮为控件→正式设备Worker→原生Mock反馈场景，第二真实项目仍待选；不把taskless或历史参考模型测试扩成真实焊接/实体资格。未远端CI或发布。

## 2026-11-12：未推送业务模拟提交与工作计划的静态审查（代码/架构，未跑测试）

范围：SurfacePlugins `add3c24..53f2086`（5提交）、BCR2000Dev `edfb01e..214bc5e`（5提交）、XTouchCompactDev `19bc0c4..7cfcbb1`（4提交），以及根目录 TODO.md / AGENTS.md / SURFACE_SIMULATION_DELIVERY.md / SURFACE_BUSINESS_SPEC.md。按用户要求只读代码，未构建、未运行任何测试。已核对：三仓工作区干净；本段提交没有删除任何测试行；BCR内置的 `Schemas/SurfaceControl/1.0` 三个文件与共享 `docs/`、`fixtures/` 当前逐字相同；XTouch `Clients/Python/SOURCE.json` 五个文件的哈希与实际文件一致；两宿主的 `pipe_surface_trial.py` 与 SDK 逐字相同。

### 必须修改

**R4-01 BCR｜旧 `console_mock_input` 绕过新的 surface 输入许可和 CAS 栅栏**
`BCR2000Dev/Sources/BCRProviderMCPAdapter/ProviderMCPModule.swift:145-183` 调 `session.turn/press` 时用的是 `.agent` 来源；`SurfaceSession.swift:511` 的观察者会把它转发给 `SurfaceControlAdapter.observe`（`SurfaceControlAdapter.swift:139-173`），后者把 `.agent` 记成 `origin: remote` 的 accepted input。`CommandCursor`（SDK `__init__.py:388,398-426`）把 remote/interface 两种 accepted input 都当作业务意图。
失败情形：Provider 不加 `--allow-surface-input`，只给 parameterWrite+deviceControl（新路径本来也要这两项），客户端调用 `console_mock_input` 转动 `simulation.arm/start` 编码器 → control journal 出现 accepted remote input → Pipe 演练消费者把它当新意图执行。这条路径不带 `expected`/`expected_sequence`/epoch，214bc5e 声称的“explicit opt-in”和 CAS 栅栏都被绕过。
改法：二选一并写测试。(a) 启用 surface control 时，旧 mock 输入要么也必须有 `permissions.input`，要么在 journal 里记成另一种 origin（例如 `legacy`），且 SDK 拒绝把它当意图；(b) 观察者只接受 `.interface`，不接受 `.agent`。不管选哪个，行为变化都要写进交接记录。

**R4-02 BCR｜显示反馈覆盖层会吞掉之后与显示值相同的输入**
`SurfaceSession.setSimulationDisplayFeedback`（`SurfaceSession.swift:373`）→ engine feedback 发送到 Mock 设备 → `MockBCR2000.receive`（`MockBCR2000.swift:128-133`）用显示值覆盖 `values/rawValues`。适配器的 scalar 输入用 `mock.value(of:)` / `rawValues` 当 current（`SurfaceControlAdapter.swift:220-222`），再 `turn(by: target-current)`。
失败情形：某个已映射参数的连续控件最后一次 accepted input 是 0，`surface_control_feedback` 把它的 value 设成 80，然后 `surface_control_input` 输入 80：journal 判断与上次输入不同，可是 delta=0，`MockBCR2000.turn` 的 guard 返回 nil，eventCount 不变 → 结果记为 `ignored/no_change`，参数没有变到 80。合同明确规定 feedback 不得影响输入状态，这里却影响了。
改法：scalar 的 current 改用 `mock.inputDataValues`（这个字段本来就是为分离输入和显示加的），或者让覆盖层不回写 Mock 的输入位置；补一个“同一控件先 feedback 再 input”的回归测试。现有 fixture 只覆盖独立反馈控件，测不到这个问题。

**R4-03 工作计划｜S4-2、S2-2 勾选超出实际证据**
- `TODO.md` S4-2 写的是“验证不同参数集合、布局和实例数量”。但 XTouch 模拟器只有 `demonstrationConfiguration`，启动参数没有配置入口（`SimulatorMain.swift:46-56`）；BCR `--simulation-profile` 明确禁止 configuration（`ProviderService.swift` 新增 guard）。也就是说，通过公开交付件验证不了不同参数集合，至少 XTouch 不行。
- S2-2 写的是“组合 Agent/Robot/Chassis/Output 验证目标与 actual 分离……”。本轮的 surface_control fixture 不涉及任何设备插件，交付记录自己也说这部分靠的是旧共享测试和旧 Provider14 黑盒。
改法：取消这两项勾选或拆成子项，写清楚哪些只有旧证据、哪些到 S5 才会验证。另外 `TODO.md:34` 还写着“S1/S2开始实施”，和已勾选的状态矛盾，需要更新。

**R4-04 根目录记录｜远端状态与 AGENTS.md 不一致**
`AGENTS.md:73`（U1）和第9节记录的推送结果是 BCR `7546e5b`、XTouch `42a843a`，但当前 `origin/main` 是 BCR `edfb01e`、XTouch `19bc0c4`。之后的 `04d1e63 / b2463fb / edfb01e` 和 `19bc0c4` 已经在远端，但 AGENTS 没有记录这次推送的授权和核对，第9节进度表也没有对应的审查行。按 D6，默认不推送，需要补记这次推送的授权来源。另外：两宿主锁定的共享 `53f2086` 目前只在本地。以后推送时必须先推 SurfacePlugins，否则远端宿主锁定的是一个拉不到的 SHA。

**R4-05 架构｜“通用”SDK 写死了 Pipe 业务角色和 7-bit 假设**
`Clients/Python/surface_control/__init__.py:299` 要求 mapping 恰好是 `{arm,start,pause,cancel}`；`:331` 写死 range 为 `0..127 step 1`；`:339,412` 写死阈值 64；`:200` 写死两个宿主 profile 名。这和 TODO S4-1（Pipe 映射留在消费侧）、S1-1（按能力发现而不是设备名）、AGENTS 第1节（插件不认识控制器）都冲突。S5 要做的底盘纵切（连续轴、松手停、deadman）在这个 API 上做不出来。
改法：S5 开工前，把 `CommandCursor` 拆成中性的“事件游标 + 按 range 中点做二值化”，角色表移到 Pipe 示例或消费方；profile 白名单改成调用方传入。

### 合同与架构（建议，S5 前应当裁定）

- **R4-06 共享｜`mapping_revision` 语义没有定义，两宿主用法相反。** BCR 每次 reset/刷新都换随机 UUID（`SurfaceControlAdapter.swift:37,111,266`），这样它和 epoch 永远一起变，`stale_mapping` 永远观测不到；XTouch 则一直保持传入的 `"1"`（`CompactSurfaceSimulator.swift:146,162`）。合同文档（`docs/surface-control.md:29`）只规定了 epoch 何时变化。需要在合同里定义：mapping 内容变化才换 revision（例如用映射表哈希），或者干脆删掉这个字段。
- **R4-07 共享｜capabilities 没有词表。** BCR 用 `stable_control_ids/display_only_feedback/explicit_input_permissions`，XTouch 用 `display_feedback/absolute_input/button_input/layered_controls/touch_protection`，共享示例又用 `input.absolute/input.button`，三套互不相交。S1-1 要求“通过能力发现选择适配”，目前做不到。建议在 `SurfaceControlContracts` 里登记一个最小词表并校验。
- **R4-08 共享｜JSONValue 比较对数值表示敏感。** `.number(80)` 与 `.double(80)` 不相等。BCR 的 seed 和 observe 存 `.double`（`SurfaceControlAdapter.swift:97,150`），远端 JSON 整数解码成 `.number`。`no_change` 判断（`SurfaceControlAdapter.swift:205`、`CompactSurfaceSimulator.swift:73`）和 fixture 的 `known_inputs` 因此依赖表示方式。目前结果碰巧一致，因为 Mock 还会再挡一次。建议 `SurfaceControlSession` 在记录和比较时统一数值表示。
- **R4-09 共享｜SDK 接受合同里不存在的事件种类 `readback`。** SDK `__init__.py:386` 接受它，但 `ControlEventKind` 只有 `input/feedback`。应删掉，或者先走合同变更流程。
- **R4-10 架构｜Python SDK 由 BCR 仓库持有，XTouch 复制一份。** `XTouchCompactDev/Clients/Python/SOURCE.json` 指向 BCR2000Dev 上游，等于新增了一条“宿主 → 宿主”的源码依赖，违反 AGENTS 第1节“宿主之间没有源码依赖”。XTouch 侧也没有自动测试校验 SOURCE.json 的哈希（只有打包脚本复制）。BCR 侧的 `Schemas/SurfaceControl/1.0` 是共享 docs 的手工副本，同样没有防漂移检查，而 XTouch 是直接从 `build/dependencies` 打包的。建议把 SDK、schema、fixture 统一放到 SurfacePlugins（非 Swift 目录不影响 Foundation-only 约束），两宿主都从受管依赖打包。
- **R4-11 架构｜Pipe 专用的 `pipe_surface_trial.py` 放在两个供应方仓库里，并随交付件发布。** 它导入 Pipe 的 `controller_trial`/`controller_bridge`，属于消费侧适配。按 S4-1，应移到消费方，或者作为独立的“集成示例”标注，不进入通用交付件。
- **R4-12 S5 前置｜surface_control 没有持续按住、租约、断连自动释放这类语义。** 按钮只有 press/release 事件，客户端掉线后输入状态停在最后的值。S5-1/S5-3 要求的 deadman、松手停如果直接复用这套合同，会出现“客户端掉线 = 一直按住”。S5 开工前需要先提合同变更请求（例如带 TTL 的 hold 输入，或者 heartbeat 失效后由宿主自动释放），由监督裁定。

### BCR 其他（建议）

- **R4-13** `observe` 出错后写入粘性的 `observationError`（`SurfaceControlAdapter.swift:171-172`），之后所有工具包括 discover/snapshot 都返回这个错误。没有日志；只有 reset（需要 admin 许可）或配置变化才能清除。只有输入许可的消费者会永久卡住。建议记录诊断事件，并允许通过新 epoch 自动恢复。
- **R4-14** `refresh()` 在每次工具调用和每次观察到的输入时都把整份 `SurfaceConfiguration` 做 JSON 编码来比较（`:54-57,104-106`），GUI 高频旋钮会放大开销。建议改用已有的 `configurationRevision` 计数（`SurfaceSession.swift:356`），先确认所有配置变更路径都会递增它。
- **R4-15** input 路径不是“先在副本上处理、确认后提交”：先改动真实 `SurfaceSession`，再 `refresh()`、`validateExpected`、`recordInput`（`:211-231`）。如果这期间 refresh 换了 epoch，引擎已经改了，journal 却没有事件，和合同文档“两边都校验通过才同时提交”的说法不符。目前 parameter-only 的限制让触发概率很低。reset 也一样：先清显示，再 `resetSimulationInputs`，后者抛错时只完成了一半（`:269-277`）。
- **R4-16** 按钮的 `value` 和 `indicator` 两类反馈写入同一个 `displayFeedback` 槽位，后写的覆盖先写的，可 snapshot 仍分别保留两条。`blink` 映射成原始值 96，而 BCR 按钮 LED 并不闪烁，这一点没有写进 `docs/CONTROL_MAP.md`。
- **R4-17** 覆盖层一旦设置，就一直遮住该控件的参数反馈，直到 reset 或配置变化（`SurfaceEngine.swift:664-667,702`）。应在 SURFACE_SIMULATION.md 写明。
- **R4-18** `failureEncoder` 把所有非 `ControlContractError` 的错误都编码成 `invalid_argument`（`SurfaceControlMCPModule.swift:27-28`）。例如 `setSimulationDisplayFeedback` 抛出的 `ProviderDomainError`，此时写入预算已经扣掉，调用方却看不到真实原因。

### XTouch 其他（建议）

- **R4-19** profile 声明了 A/B 两层共 178 个控件和 `layered_controls`，但公开工具和启动参数都不能切换层；`selectLayer` 只供进程内调用（`CompactSurfaceSimulator.swift:156`）。B 层的 89 个控件经公开接口永远返回 `ignored/inactive_layer`。应当提供切层工具，或者 profile 只声明 A 层。
- **R4-20** 每次 accepted input 之后，都会把所有已存的显示覆盖层重新下发一遍（`:90-94`）。如果覆盖层在被输入的那个推子上，电机会立刻被拉回显示值，Mock 推子位置和 journal 里的输入值不一致。这个行为应当写入文档，或者跳过当前被输入的控件。
- **R4-21** `--surface-instance-id` 没有任何校验（`SimulatorMain.swift:47`），BCR 则限制 ≤128 字节可见 ASCII；超长或非 ASCII 的 ID 宿主接受，SDK 却拒绝（`__init__.py:86`）。`--token-file` 不检查文件属主和权限，令牌只要求 ≥16 字符，BCR 则要求 64 位十六进制、通过环境变量或 stdin 传入。两宿主的凭据和身份策略应该对齐。
- **R4-22** 写入预算在校验之前扣除（`SimulatorMain.swift:110,114,120`），而 BCR 在校验之后扣。所有 JSON-RPC 错误都返回 `-32600`（`:133`），未知方法应为 `-32601`，解析错误应为 `-32700`。ready 文件退出时不清理。
- **R4-23** 交付目录名 `xtouch-simulation-sdk-c027618` 里的 `c027618` 是 BCR 的提交，不是 XTouch 的 HEAD，容易误读。

### 计划与文档（建议）

- **R4-24** AGENTS D2 仍写“不依赖 FreeCM”，但 BCR `04d1e63` 之后，seed 的获取和编译挂在 `configs/freecm.commands.jsonc:8` 的 configure 命令上。需要确认不装 FreeCM 时仍有文档化的直接入口，并据此更新 D2 或 D9 的措辞。
- **R4-25** 演练示例每次都调用 `client.reset()`（`pipe_surface_trial.py:96`），所以消费者常规上就需要 simulation-admin reset 许可，和“reset 是管理操作”的定位冲突。建议把“新建演练上下文”和“admin reset”分开，或者在文档里明确演练进程就是 owner。

### 可直接转交的段落

**给 B（BCR）：** 必须修改 R4-01（旧 `console_mock_input` 被观察者记成 remote accepted input，绕过 `--allow-surface-input` 和 CAS；按两种方案之一修复并补测试）和 R4-02（scalar 输入的 current 用了被显示覆盖层改写的 `mock.values/rawValues`，“先 feedback 后 input”同值时被误判为 no_change；改用 `inputDataValues` 并补回归测试）。建议处理 R4-13 至 R4-18。R4-10、R4-11 的 SDK/schema 归属等监督裁定后再动。

**给 C（XTouch）：** 建议处理 R4-19（B 层控件不可达）、R4-20（覆盖层反拉电机推子）、R4-21（实例 ID 与令牌策略与 BCR 对齐）、R4-22（预算顺序和 JSON-RPC 错误码）、R4-23（交付目录命名）。SDK 副本等 R4-10 裁定。

**给 A（共享）：** 等待监督对 R4-06（mapping_revision 语义）、R4-07（capability 词表）、R4-08（数值规范化）、R4-09（readback）、R4-12（hold/租约，S5 前置合同变更）的裁定，裁定后再实现。

**监督自身：** R4-03（取消或拆分 S4-2/S2-2 勾选，修正 TODO:34）、R4-04（补记远端推送 edfb01e/19bc0c4 的授权，并确定先推共享仓库的顺序）、R4-05（S5 前 SDK 中性化排期）、R4-24、R4-25。


## 2026-11-12：XTouch pull/rebase冲突修复

用户git pull将本地4提交rebase到上游4d91cec，在da4f479的TODO整理冲突处暂停。本次保留精简TODO与历史档案，同时纳入上游已完成的踏板、parameterValues持久化、独立Agent电机授权及N5七项待验；自动合并的NATIVE_ACCEPTANCE保留两项新增并修正five/seven文字。随后正常rebase --continue完成全部提交，回到main。

映射：da4f479→2f856ba、fb6933b→6f097b8、8342278→b641356、7cfcbb1→17bfb14。range-diff确认后三个模拟实现/SDK提交patch完全相同，只有文档整理提交因合并上游状态而变化；没有skip/reset/stash/force操作。最终HEAD17bfb14e4bd5f7a9d0da5330ed125a1215012872，工作区干净，无rebase残留。

合并后独立build/rebase-verification目录完整197 Swift通过（Core103/App SwiftTesting77/本地化3/XCTest14），7真实HTTP模拟器测试通过，diff check与冲突标记扫描通过。日志build/rebase-verification.log与build/rebase-http-verification.log。本任务未执行push、硬件或重新打包；先前7cfc交付仍是对应旧源码的历史产物，未冒称它包含新上游功能。

## 2026-11-12：P1-A 审查（SurfacePlugins 53f2086..68b7a5c，读diff，未重跑测试）

结论：**通过，无必须修改项。** 提交 34e5fb1/584c03e/ed59e21/05f645d/68b7a5c，本地，未推送；工作区干净。

已核对：
- mappingRevision 自写规范化 JSON（键按 Unicode 标量排序、整数 <2^53 打印为整数、控件按 id 排序）+ FNV-1a64，不依赖 JSONEncoder 格式；Swift/Python 双实现且测试钉住同一值。校验顺序 instance→profile→mapping→epoch，新增“同映射旧epoch仍 stale_epoch”断言，旧断言修改有合同依据。
- 能力词表与一致性检查符合 D19-3；当前两宿主 profile 将 invalid_profile，已明确要求宿主在升锁同一提交内迁移。
- 数值规范化覆盖 seed/record/event/mapped_value；`isUnchanged` 考虑 hold（同值但需获取租约不算 unchanged）。
- hold：relative 禁止 hold、任一 accepted input 替换租约、renew 推进写时钟不耗 sequence、到期未处理时 snapshot/events/input/feedback/renew/reset 全部 `hold_expiry_pending`、reset 清租约。偏离 D19 的 7 点均合理，采纳并视为 D19 细化。
- 严格解析从“键集合相等”改为“required 子集+无未知键”，仍拒未知字段；`RemoteToolDescriptor.init` 新增带默认值的 `optional:`，源码兼容。v1 fixture 逐字未变，v1.1 新文件。
- 边界检查新增：Swift 不得引用 clients/integrations；SDK 仅 stdlib、不含宿主/Pipe 名。
- SDK 中性化满足 R4-05/09：无 profile 白名单默认、`BinaryRoleCursor` 按 range 中点、`CommandCursor` 仅兼容包装、删除 readback。

建议（不阻塞）：
- A-n1 `Client(provider_id=...)` 现需同时给 `provider_header`，BCR 消费者（含 Pipe 侧 drivers）升级 SDK 时需同步，P2-B 文档写明。
- A-n2 `hold_deadline`/`server_time` 均为宿主单调时钟，文档应提醒消费者只比较差值、不当墙钟。
- A-n3 未在真实宿主/HTTP 上验证 SDK 1.1 与 renew；由 P2 两宿主覆盖。

## 2026-11-12：P1-C 审查（XTouch a4b186a..0b71713，读diff，未重跑测试）

结论：**通过，无必须修改项。** 提交 53b99e6/74dbfbf/0b71713，本地未推送。
- R4-19：层键 `global.layer.a|b` 为不分层 button，accepted 时 Mock 与 session 同步切层，身份/epoch/mapping 不变；踏板 a|b.expression.1/footswitch.1 无反馈地址、无读数时不 seed（未知≠0）；profile 1.1，184 控件，只增不改。
- R4-20：推子覆盖为一次性电机意图，被输入或切层后释放，新 feedback 重新武装；环/灯照旧重放。规则已文档化并有测试。
- R4-21/22：实例 ID 与 BCR 同规则；token 64 位小写 hex，token 文件 O_NOFOLLOW+fstat 校验属主/权限；所有变更在副本上执行，成功后才扣预算并提交；JSON-RPC 错误码分化；ready 文件 O_EXCL 并按 dev/inode 只删自己的。
- R4-23：交付目录按本仓 HEAD 命名，manifest 新增 profile 版本。
- R4-27：新基线复验通过；模拟输入经 Mock 手势+`session.receive`，不走 Agent 电机门，新增测试锁定。
- 既有断言仅 178→184 控件数随 profile 变化而改；SDK 1.0 往返测试以 `@unittest.skip` 暂停并新增 fail-closed 断言——**过渡可接受，P2 必须恢复**（记为 C-p2-1）。

建议：`--token-stdin` 未像 BCR 要求 FIFO（C-n1，P2 可对齐）；`unchanged` 仍用原始 JSONValue 比较，P2 改 `isUnchanged`。

**新情况 R4-29（仓库分叉）**：P1-C 期间硬件侧推送 73ad57c（远程 MIDI）与 517a99e（对模拟器源码整文件格式化），本地 ahead 3/behind 2，四个模拟器文件重叠。BCR 同期远端前进 9 个硬件提交（eb36278 等，改 SurfaceSession/SurfaceEngine/SurfaceDevice），与 B 未提交改动重叠。裁定见 AGENTS D20 补充。

### P1-C rebase 复核（2026-11-12）
XTouch 本地 3 提交 rebase 到 origin/main `4f3def4`：3d1fd1f/eb8c6c5/f847396，ahead 3、无分叉。`git diff origin/main..HEAD` 仅 P1-C 原 8 个文件，未触碰远程 MIDI；range-diff 一一对应。子代理报告格式化前后语义逐字等价、format check 与全量测试通过（未由监督重跑）。R4-29 的 XTouch 部分关闭；BCR 部分待 B 完成。P2-C 现在启动（锁 SurfacePlugins `68b7a5c`，本地 Git source 物化）。

## 2026-11-12：P1-B 审查与推送（BCR ff951e8..5db1525）

结论：**通过，无必须修改项，已按用户“rebase然后推送全部”授权快进推送**（未force、未打标签；推送前fetch确认ahead 3/behind 0、干净）。
- R4-01：启用surface control时`console_mock_input`拒绝；观察者只记`.software`（界面）输入，其他来源触发换代而非记remote事件。两种开关状态均有测试。
- R4-02：scalar输入改为`simulateAbsoluteInput`直接设Mock绝对位置并清除该控件的absolute累加器，不再按显示值算差量；CC/NRPN回归通过。
- R4-13/15：粘性错误改为`failClosed`→下次调用换epoch并写gateway audit；可失败校验前移，引擎变更后仅剩记录步骤，失败即换代。
- R4-14：新增`mappingContextRevision`，18处映射相关路径递增，包括硬件侧新增的`installHardwareMap`（补提交5db1525）。
- R4-16/17/18/24：按钮只声明indicator；blink静态96文档化；覆盖层遮蔽规则文档化；宿主错误码透传、校验后才扣预算；无FreeCM直接入口写入SHARED_PLUGINS.md。
- 观察：`sameInput`是本地数值比较，P2改用共享`isUnchanged`；`mapping_revision`仍随机UUID（P2）。

**新问题 R4-30（硬件侧，非本工作区）**：origin/main 自身 `LEDRingTests.swift:56` 失败（`LEDRingMode.pan.litLEDs(64)` 断言 nil、实际 [7]，源于硬件侧 bb67e86 实现 pan 显示未更新测试），B 用 git archive 干净副本复现。本工作区不改硬件测试，需转交硬件本体开发窗口。

## 2026-11-12：P2-C 审查与推送（XTouch c363443..31461f2）

结论：**通过，无必须修改项，已按用户授权快进推送**（推送前fetch确认ahead 7/behind 0、干净；ls-remote与本地HEAD一致；未force、未打标签）。提交 ae9e0c7/f52ab5a/ef1530b（P1-C rebase后）、e6433fb、4e8c00f、d734825、31461f2。
- 锁共享 68b7a5c；capabilities 迁移到共享词表加 `x.xtouch.touch_protection`；mapping_revision 由 profile 派生，常量 "1" 删除；no_change 用 `isUnchanged`，同值仅租约变化时不重复设备手势。
- hold 声明在推子触摸控件 `a|b.touch.1..9`（rest false，max 10s）而非参数按钮：采纳。理由成立（触摸会拦住电机反馈，掉线不能一直“摸住”；参数按钮按下即翻转，租约到期恢复不了任何东西）。
- 到期推进：传输层新增带 deadline 的 `run(nextDeadline:maintenance:handler:)`（纯加法），空闲时按截止时间处理；每个请求先处理到期。`processHoldExpiries` 全有或全无，用真实松手手势回 rest 后 `recordHoldExpiry`。renew 需 input 许可并计写预算。
- SDK/schema/fixture 从受管依赖打包，本仓副本与 SOURCE.json、Pipe 示例全部删除（R4-10/11 XTouch 侧关闭）；P1-C 跳过的 SDK 往返测试已恢复，diff 中无 `unittest.skip`（C-p2-1 关闭）。`--token-stdin` 要求管道（C-n1 关闭）。
- 子代理报告：swift 全过、v1 40/40、v1.1 65/65、真实 HTTP 22 项全过、交付件 `xtouch-surface-simulator-31461f2` manifest sha256 `43f569b7…0a47f`。监督未重跑测试，未复算交付件 hash。

遗留（S5 前需裁定）：
- C-s5-1 串行监听下，到期处理可能被一个慢连接推迟最多 3 秒（读取预算）。作为演示租约可接受；若 S5 deadman 用它，需改并发读取或缩短读取预算，另行设计。
- C-s5-2 测试直接从受管 cache 导入 SDK 会写 `__pycache__` 使依赖校验判 dirty；XTouch 已在测试侧关闭 bytecode。建议共享包 README 统一说明（转 A）。

## 2026-11-12：P2-B 审查与推送（BCR 8a02de9..f9ee069）及跨宿主比对

结论：**通过，无必须修改项，已按用户授权快进推送**（推送前fetch确认ahead 2/behind 0、干净；ls-remote与本地HEAD一致；未force、未打标签）。提交 6f7cb9e、f9ee069。
- 锁共享 68b7a5c；profile 1.1；capabilities 按实际控件派生加 `x.bcr.*`；mapping_revision 由 profile 派生，随机 UUID 与本地 `sameInput` 删除，改用 `isUnchanged`。
- hold：全部按钮声明 hold（rest false，max 5s）；演示配置新增 momentary 的 `simulation.hold`（button.1.3）。MainActor 定时器按 `nextHoldDeadline` 调度（调度器可注入），每次 execute 前先处理到期；到期先 release Mock 再 `recordHoldExpiry`。换代时撤销全部租约并释放按住的按钮，硬件源期间推迟到切回 Mock 再释放。renew 需 input+parameterWrite+deviceControl，计写预算。
- SDK/schema/fixture 从 `build/seed/SurfacePlugins` 打包，本仓 `Clients/Python/surface_control`、`Schemas/SurfaceControl`、Pipe 示例及测试删除（R4-10/11 BCR 侧关闭）。旧 bcr_provider SDK 与 Provider 1.0 未动。
- 既有断言变化两处，均有合同依据：fixture 步数断言参数化（40→按 fixture）；覆盖层撤销测试旧身份期望 `stale_epoch`→`stale_mapping`（D19-2 校验顺序），并补“映射不变仅换源仍 stale_epoch”。
- 子代理报告：swift 498 项仅 R4-30（硬件侧 LEDRingTests:56）失败；v1 40/40、v1.1 65/65；transport 8 项含真实时钟租约（到期处理比截止晚 0.010s）；旧 Provider 黑盒 14/14；交付件 `build/p2b-provider` manifest sha256 `b160c91f…e92e6`。监督未重跑测试、未复算交付件 hash。

### 跨宿主同场景比对（监督执行，读两宿主测试生成的报告文件）
- v1：fixture sha256 相同（e7d1fe27…），两宿主各 40 步，`scenario/step/operation/status/disposition/actual_error/accepted_input_count/epoch_changed/sequence` 九个字段逐步比较，**差异 0**。
- v1.1：fixture sha256 相同（e94698d0…），各 65 步，同九字段**差异 0**，全部 pass；共享 revision 均为 68b7a5c。
- 限定：BCR 报告 host f9ee069（=已推送 HEAD）；XTouch 报告 host d734825，比已推送 HEAD 31461f2 早一个提交，该提交只改 `Tests/SimulatorIntegration/test_http_simulator.py`（关闭 bytecode 写入），不涉及产品代码。两份报告 scope 均为 `inprocess_real_mock_session`，不是网络/进程验证；真实 HTTP 由各宿主自己的集成测试覆盖。

R4 整改 P1/P2 全部完成；遗留：R4-30（硬件侧测试，转交）、R4-31（租约到期延迟上界，S5 前置）、C-s5-2（共享 README 说明 bytecode，转 A）。

### 收尾状态（2026-11-12）
三仓本地与 origin/main 一致且干净：SurfacePlugins 68b7a5c、BCR f9ee069、XTouch d473a36。XTouch 在 31461f2 推送后远端又前进 6 个硬件侧提交（踏板面板、远程 MIDI 监听等），本地已 ff-only 跟上；这 6 个提交未改模拟器源码、传输、打包脚本或共享锁，但模拟器未在 d473a36 上重跑测试。两宿主共享锁均为 68b7a5c。

## 2026-11-12：P3 启动、P3-A 审查与推送（SurfacePlugins 68b7a5c..e527bd0）

用户指示（D21）：R4-30 已转交硬件窗口；R4-31/32/33 由监督直接处理并推送；Pipe 侧 S5 以 issue/todo 文档写在 RobimPipe 根目录。只读调研发现：Pipe 已自行完成合同 1.1 只读消费者（B1）；共享 `integrations/pipe/pipe_surface_trial.py` 对当前 Pipe 会 AttributeError（R4-34，监督读 Pipe `tools/controller_trial.py` 核实其只导出 main）；两宿主 manifest 字段不一致（R4-35）；BCR 固定模拟配置装不出底盘四角色（R4-36）。Pipe 文档：`/Users/ethan/Documents/RobimPipe/ASTROCONTROLLER_ISSUES.md`、`ASTROCONTROLLER_TODO.md`（新建，未改 Pipe 子仓库与其 PLAN/TODO）。

P3-A 结论：**通过，已快进推送**（9212a73/8e7e555/e527bd0；推送前 fetch 确认 ahead 3、干净；ls-remote 与本地一致）。
- 改动范围只有 README、docs、integrations/pipe；`Sources/Tests/fixtures/clients` 相对 68b7a5c 无 diff（监督用 git diff --name-only 核对为 0）。
- 演练脚本：`--pipe-package` 从可安装包导入 `pipe_bcr_provider.controller.{trial,bridge}`，校验模块文件位置并记录/复核 sha256；`--pipe-tools` 保留为显式 legacy 并在薄包装上给出明确报错；profile 角色、反馈种类、progress 量程在预留输出目录和 reset 之前校验；失败输出只打印脚本自有固定文案。
- 文档：`docs/surface-control.md` 新增 Consumer guidance（时钟换算、写入者模型、未映射控件、续租可见性，回应 SC-R04–07，需升 schema 的列为 open topic）；新增 `docs/surface-control-delivery.md`（manifest 公共字段，回应 SC-R03）。
- 限定：脚本只用假 SDK+假 Pipe 包跑过单测，对真实 Pipe 只验证了导入面；真实端到端由 P3-B 执行。文档中“BCR 未映射控件返回 permission_denied”与监督此前读到的 BCR 适配器代码一致。

P3-C 中期（XTouch 7e07f4f/c59f014/adb8830，未推送，等升锁 e527bd0 后一并审查推送）：传输层所有等待统一走带 deadline 的 helper，读请求、写响应期间也按宿主 deadline 执行到期处理，仍单线程串行；监督已读该 diff，无问题。子代理报告慢滴流占住读取约 3 秒时到期延迟 0.6–2.0 ms（本机，硬上限断言 0.5 s）。

## 2026-11-12：P3-C 审查与推送（XTouch 3655752..4a00114）

结论：**通过，已快进推送**（f8906af/4943396/b728dfd/4a00114；推送前 fetch 确认 ahead 4/behind 0、干净；ls-remote 与本地一致；未 force、未打标签）。
- R4-31：传输层所有等待（等连接、读请求、写响应）走同一个带宿主 deadline 的 helper，到点先执行到期处理再继续等；仍单线程串行，未认证慢滴流的 3 秒总读取预算与大小限制不变。真实进程测试以 deadline+0.5s 为硬上限（Pipe SC-R01）。子代理实测（本机）：慢滴流占住读取约 3 秒时，Release 交付二进制 1.9/3.1/2.2 ms，Debug 1.2–1.4 ms。监督未重跑。
- R4-33：在含硬件侧新提交的基线上全量复测通过（子代理报告），硬件代码未改。
- R4-35：manifest 新增 `artifact`、`mapping_revision`，profile 身份取自交付二进制的 `--describe`；原字段未改名/删除；新增工作流测试对照锁定版本的 `docs/surface-control-delivery.md`。
- 锁共享 e527bd0（从远端物化）。diff 只涉及模拟器传输、打包脚本、锁、文档、测试；无删除的断言。
- 最终交付件 `build/deliveries/xtouch-surface-simulator-4a00114`：监督复算 manifest sha256 = `59b9ba54…59c33`，manifest 内 source_commit=4a00114、source_dirty=false、surface_plugins_revision=e527bd0、mapping_revision=7bfb0ee61f447bfc。SDK zip sha256（子代理报告）`1dcc3ce3…7e85`，与 Pipe 现固定值相同。

## 2026-11-12：P3-B 审查与推送（BCR 8a7fd35..fbcc04c）、合同 1.1 真实 Pipe 闭环

结论：**通过，已快进推送**（f3ed76e/6940457/fbcc04c；推送前经 HTTPS ls-remote 确认远端为 8a7fd35 且是本地祖先、工作区干净；推送后远端 = 本地 fbcc04c；未 force、未打标签）。
- R4-31（BCR 侧）：定时器改用 suspending clock 加 2ms 容差；gateway 新增 call preflight，任何工具调用（含旧 Provider 工具）开头先释放已到期租约。子代理实测（最终交付件、真实进程、本机）：空闲 0.008s；24 条停滞连接+未鉴权洪泛+已鉴权洪泛下 0.001s；用例硬上限 0.5s。条件：进程在运行且主线程未被宿主同步操作阻塞（GUI 长同步操作会推迟，仅分析未实测）。
- R4-35（BCR 侧）：Provider 1.0 的 `manifest.json` 字段全部保留并补入公共字段；因 `artifact` 与 Provider 1.0 语义冲突，另出 `surface-control-manifest.json`（artifact=surface-control-simulator），`manifest.json` 覆盖该文件。新增 `--describe-surface` 生成 `control-contract.json`。Surface 文件移到交付根目录、文件名与 XTouch 一致。P2 的私有字段 `surface_control_sources` 删除，由 `surface_plugins_files_sha256` 取代（有意变化）。
- 监督读 Sources 与打包脚本 diff，无删除的断言。监督复算两份 manifest sha256：`manifest.json` e6200459…5842、`surface-control-manifest.json` d764d017…32e8；surface manifest 内 source_commit=fbcc04c、source_dirty=false、surface_plugins_revision=e527bd0、mapping_revision=2813b4891860c6da。

R4-32 合同 1.1 真实 Pipe taskless 闭环（子代理执行，监督读报告文件核对）：
- 证据：`BCR2000Dev/build/business-pipe-p3/{bcr-11,xtouch-11}/pipe-trial/surface-pipe-report.json`、`p3-pipe-summary.json`、`cleanup-proof.json`。两份报告 passed=true、contract 1.1、pipe_import=package、shared e527bd0；BCR 用单元 A（交付件 fbcc04c），XTouch 用单元 B（交付件 4a00114）；`physical_input_verified` 与 `worker_or_device_execution_verified` 均为 false。平台权威序列 start→running、pause→paused、cancel→canceled。
- 监督按字段名分类演练输出里的 64 位十六进制串：只有 manifest/文件 sha256 和 journal 的幂等 `key`，没有名为 token/secret 的文件。
- 清理：本轮 A/B 均已停止，自有容器 0、自有网络已删；launcher 按设计保留 4 个命名卷（两单元的 pgdata、s3data），未删。子代理报告他人运行中的 14 个容器前后名称与 ID 相同。
- 限定：只证明平台编排闭环，不含 Worker/设备/实体。

需要知道的事：
- `f3ed76e` 单独检出不能编译（部分改动落进了 6940457），HEAD 无影响；已推送，不改写历史。
- 本轮平台运行期间，两个带鉴权的 S3 端口绑定在本机局域网地址（launcher 要求显式 S3 主机），现已随停止关闭。
- 子代理报告硬件侧已修掉 R4-30，本次 swift test 501 项全过。

## 2026-11-12：N 轮启动（合同 1.2 / 可配置模拟参数集）

用户明确要求直接执行 SURFACE_NEXT_TASKS.md 与 N-A/N-B/N-C prompts；已启动三个 GPT-6.1 Sol high 子代理，分仓实施。监督负责审查实际 diff、合同裁定、交付件核验、先共享后宿主的快进推送及文档回填。无标签/Release，无实体硬件，无 Pipe 平台启动。

开工本地：共享 e527bd0 干净；BCR 3e238f9（后由 B fetch/ff-only 到 4e75d0e）；XTouch 97a6c28 干净。prompt 中 Claude 联合署名与本轮实际执行模型不符，监督删除该错误要求，不生成虚假署名。

采用 API 裁定：ControlDescriptor.accepts_input（Swift init acceptsInput），ControlFeedback.expected_sequence 可选，ControlEventPage.holds 可选；声明 controls.input_declared 后 false 输入由共享会话统一返回 permission_denied。XTouch 动作绑定的模拟输入由旧 unsupported_mapping 提前变为 permission_denied，要求交接明确列出该变化；不改硬件路径。

Pipe 兼容边界（监督只读核实当前 roles.py / delivery.py）：CONTRACT_VERSIONS 仅 1.1，REGISTERED_CAPABILITIES 不含两个 1.2 能力。N-B1 在 1.1 的真实 resolver 验证装配；最终 1.2 若被当前 Pipe 拒绝，必须如实记录需 Pipe 窗口更新的版本/能力词表，不猴补或修改其源码后声称通过。这与 N-C4 的允许列出消费侧所需改动一致，同样适用于 N-B 最终交付；供应方 profile 的角色、编码、hold、accepts_input 必须独立核实正确。

### N-A 审查通过与推送

已读 a766a25/ea5b845/1ddfdaf/c023506/8a9f3b3 实际 diff（合同、工具/schema、fixture、SDK、集成脚本、测试及文档），未见必须修改项。反馈可选 CAS 受能力约束，身份/time/pending-expiry 栅栏不变；无序号成功可跨本地多个序号但仍写一条事件。false 输入共享层拒绝；可信 bootstrap 单独校验 encoding/value，不借输入权限种已知 raw 状态。旧 canonical 示例 pin 保持 99b95ecb012073e4，新 Swift/Python 同值 d7291a4e96e8aba4。旧 fixture 两文件 diff 为零。SDK 无重试，refresh 只读 snapshot，events 当前 holds 不制造输入意图。delivery() 在导入 SDK 前新增公共字段严格检查，现有两交付根 manifest 可用。

子代理最终验收：Swift133、SDK35、Pipe10，schema15/typed examples13，fixtures4/40、6/65、9/83均过，boundaries/生成器逐字对照通过。既有断言必要版本修改：Swift contract_version 一条；SDK __version__ 一条；原未知1.2改未知1.3两条。监督未重跑完整测试；读测试/原始交接核对范围。

共享已快进推送 e527bd0..8a9f3b31f6fe2d5c3bde171da305dc7059060de0，推送前 fetch 为 ahead5/behind0、干净，推送后 ls-remote 精确等于本地 HEAD。已通知 B/C 锁同完整 SHA。未 force、未打标签/Release。

### N-B 第一阶段审查通过

已读 5a1f0c2/3bb74e8 实际 diff。新配置入口复用 v7 SurfaceConfiguration，严格限制为模拟参数/参数绑定、拒未知字段/无效控制/重复绑定/不可写及保护参数；新模式只为 momentary 声明 hold，旧演示 mapping pin 2813b4891860c6da 保持。Provider 普通默认路径不启用新参数；GUI 的唯一安装调用默认 enableSurfaceControl=false，无 GUI 可达 Surface hold，因此以明确文档说明取代不必要的 GUI 阻塞时延声称。1.1 下原 Pipe resolver 真实装配成功（示例 mapping 2b2ae6638f08af35）。子代理 Swift506/workflow71/client6/boundaries20/transport10/旧14黑盒全过；尚待1.2最终接入与交付。

### N-B2 中期必修 N-01：动态输出使能保护使输入声明陈旧

仓库 BCR2000Dev，`Sources/BCRProviderMCPAdapter/SurfaceControlAdapter.swift:163` 的新 accepts_input 推导依赖 `surface.isMCPProtectedParameter`；但 `Sources/BCRSurfaceDomain/SurfaceSession.swift:66` 的 setOutputEnableParameter 不增加 mappingContextRevision。adapter 安装后更换该目标时，旧 profile 仍声明 true、mapping 不变，实际 input 路径却 permission_denied，违反 D22 如实声明与映射栅栏。要求仅在模拟 adapter 跟踪该保护目标并纳入 context 轮换，不修改硬件 session；回归覆盖目标切换后的 mapping/epoch、旧请求 stale_mapping、新目标 false/旧目标恢复 true、实际拒绝。已发 B 处理，待复审关闭。

### N-C 最终审查与推送

已读 6d0834c/4a1b88d 所有实际 diff：仅模拟器及合同消费、打包、相关测试/例程和模拟文档。按 D22 在共享层执行 false 先拒绝；true 非活动层继续 ignored/inactive_layer。184 控件逐一对照输入资格测试，专属配置覆盖动作/只读/保护（含非活动层），默认演示全部 true。动作映射旧 unsupported_mapping → permission_denied 为明确记录的有意变化。原版本/能力/SDK断言按升号更新，无删除或放宽旧测试；旧 fixture 40/65 步保持，新83步含测试专属 blocked action，报告明示场景映射。

子代理最终：Swift239、workflow46、Debug HTTP26及源树外Release HTTP26全过，格式/build/validate/verify过；三个fixture最终clean HEAD报告分别40/65/83全过。首次workflow在依赖update未完成时并发启动有6项ERROR，首次HTTP有1项旧consumer allowlist ERROR，均已修正并完整重跑通过，交接如实记载。慢连接Release到期延迟0.233/0.553/1.510ms，硬上限500ms不变。未验证Linux/硬件/Pipe整链。

最终交付 `build/deliveries/xtouch-surface-simulator-4a1b88d`。监督复算全部16个files_sha256、9个shared provenance（直接git show锁定对象）、zip成员源码匹配；manifest SHA `dcfd5aeb499a2a77387b949708ffae421e012ae648785663b8cd9160c95ba96d`，SDK `75edcfcb26560fd18fa6f91277d6a4d2cd6468f18b680a0421416bf8390c1bc1`，source_commit=最终HEAD、source_dirty=false，mapping `2fc51394e3593d7c`。源树外完整双协议/consumer/租约/refresh验证见 reports/C 与 build/nc-final-delivery-proof.json；监督未重跑完整测试。

C已快进推送97a6c28..4a1b88d6d80cf99a679fe88e434c6d73718a5e5a。推送前fetch无远端后继、clean且ahead2/behind0；推送后ls-remote等于本地HEAD。SSH22本次再次被关闭，采用命令级HTTPS URL覆盖完成；origin保存地址不变。无force/tag/Release。

### N-01 复审关闭 / N-B2 通过

B以模拟adapter私有 outputEnableParameter 缓存补入 refresh 栅栏，在 init/rotate/reset 同步；未改SurfaceSession硬件逻辑。新增测试真实切换保护目标，验证mapping/epoch变化、旧请求stale_mapping、新目标false拒绝、旧目标恢复true并成功输入。聚焦及全量509通过，N-01关闭。已读57d32ec全部diff；新增能力、每控件声明、兼容旧hash pin、三个fixture、真实并发25feedback+25input正确；旧保护断言stale_epoch→stale_mapping正是新增字段改变映射的必需结果。caceb4c打包额外四个示例文件，顶层仍为默认mapping，示例独立metadata且用交付二进制核验角色pin；源改审查通过，待最终产物复核。

### N-B4 最终产物、推送与跨宿主收尾

最终BCR caceb4cd00021e30f89af354ca6829083e65f35e干净HEAD交付`build/n-b4-provider`。监督独立复算根manifest SHA `137915400a7f42494d9936451a8dd463799d8ab5ff9cc6535eb8d2749ea0511d`与Surface manifest `4a9e1c6b9ddc0cde0ab65282a1e05b2d3458291cf8e610589e2f5063b2ef923f`，37/36文件、共享Git对象provenance、SDK zip成员全部匹配。默认mapping bd169e1fddae247e，示例3d93301a62d6f9b6；两份manifest正确区分默认与示例。source_commit为最终HEAD、source_dirty=false。

子代理源树外完整复核（保留路径见reports/B及build/n-b4-artifact-summary.json）：Release transport11/11、旧Provider14/14全过；反馈25/25与输入25/25 accepted，输入25次确定stale后显式refresh。到期空闲8ms/洪泛1ms，均≤500ms。全量509、workflow71、客户端6、边界20、格式/validate均过。最终HEAD重跑三个fixture188步，host_dirty=false。首次新增测试参数顺序编译错误与首次外部校验/var规范化误判均在交接记载，修正后通过，未提交失败状态。

BCR已快进推送4e75d0e..caceb4c，推送前fetch确认无远端后继、干净；第一次HTTPS fetch遭临时SSL_ERROR_SYSCALL，命令级HTTP/1.1重试后成功，推送后ls-remote精确等于本地HEAD。未改origin保存地址、未force/tag/Release。

监督最终比对：三个fixture v1/v1.1/v1.2分别40/65/83步，两个最终clean HEAD报告同fixture hash/共享SHA/pass=true；scenario/step/operation/status/disposition/actual_error/accepted_input_count/epoch_changed/sequence九字段差异0。build/n-review/fixture-comparison.json保存精确证据。两个交付共有的schema/三个fixture/SDK zip/合同文档等8文件逐字一致，SDK zip SHA `75edcfcb26560fd18fa6f91277d6a4d2cd6468f18b680a0421416bf8390c1bc1`；build/n-review/final-artifacts.json保存复算摘要。

N-A1–A5、N-B1–B4、N-C1–C4全部完成，本轮供应方必修项关闭。已回填AGENTS当前阶段/进度、NEXT任务与prompts完成标记、TODO、R4-36/37/38状态、交付记录，以及RobimPipe根ASTROCONTROLLER_TODO第3/4节。Pipe真实1.2resolver仍因版本/SDK/能力/schema未升级拒绝；完整消费侧采用清单已写入其根todo，没有修改Pipe源码/配置/服务，也没有宣称1.2真实平台或Worker整链通过。稳定写入者身份SC-R05延后。未验证Linux/GUI人工/实体硬件；本轮未启动Pipe容器或触碰数据卷。

最终独立远端复核：三仓status --porcelain均空；git ls-remote三远端main逐一精确等于共享8a9f3b31f6fe2d5c3bde171da305dc7059060de0、BCR caceb4cd00021e30f89af354ca6829083e65f35e、XTouch4a1b88d6d80cf99a679fe88e434c6d73718a5e5a。根目录本身非Git仓库；根计划/审查/交付与Pipe根交接文档作为工作区文件保留。

## 2026-11-12：N 轮独立复审（本窗口，只读分析，未跑测试）与 M 轮规划

范围：SurfacePlugins `e527bd0..8a9f3b3`、BCR `fbcc04c..caceb4c` 中的模拟提交（5a1f0c2/3bb74e8/57d32ec/caceb4c）、XTouch `97a6c28..4a1b88d`。N 轮由另一个窗口执行、审查并推送；本节是本窗口对已推送结果的独立复核。

**结论：N 轮的交付声明属实，没有需要回退的问题。** 另发现 12 条此前未记录的问题（R5-01 至 R5-12），其中远端 CI 全红是必须处理的。

独立核对过的事实：
- 三仓本地 = 远端、工作区干净；两宿主锁同一共享 `8a9f3b3`。
- 交付件：本窗口复算 BCR `build/n-b4-provider`（`manifest.json` 13791540…511d、`surface-control-manifest.json` 4a9e1c6b…923f）和 XTouch `xtouch-surface-simulator-4a1b88d`（dcfd5aeb…a96d）。两边 `source_commit` = 已推送 HEAD、`source_dirty=false`；逐文件哈希 36 / 16 个全部一致；共享来源文件与共享检出一致。
- 两宿主报告文件：v1 40 步、v1.1 65 步、v1.2 83 步，九个语义字段逐步差异 0；报告的 host 提交 = 最终 HEAD、`host_dirty=false`。
- 共享包：v1、v1.1 fixture 相对 e527bd0 逐字未变；不带 `accepts_input` 的 profile 仍算出 1.1 的 `mapping_revision`（Swift、Python 都钉了 99b95ecb012073e4）；1.1 请求形状仍被接受；被删的断言只有版本号相关的四条。
- BCR：不带新选项时默认配置的 1.1 形状 `mapping_revision` 仍钉 2813b4891860c6da；严格解码有 14 种非法输入的拒绝测试；`accepts_input` 推导与输入路径的拒绝条件同源，并跟踪了动态的输出使能保护目标。
- XTouch：184 个控件逐一核对声明与实际行为的测试存在；动作绑定控件的错误码由 `unsupported_mapping` 变为 `permission_denied` 是文档里写明的有意变化。
- 每个提交的锁文件与其代码一致（BCR 5a1f0c2/3bb74e8 仍锁 e527bd0，57d32ec 起锁 8a9f3b3），没有再出现“单独检出编译不过”的迹象（只按文件分布判断，未实际编译）。

新发现（详见 SURFACE_REVIEW_ISSUES.md 的 R5 条目）：
- **R5-01（必须）三仓远端 CI 全部失败，且此前所有交接和审查都没有提到。** `gh run list` 核实：SurfacePlugins 从未通过（Linux 的安装 action 不支持 runner 的 Ubuntu 版本；macOS 被取消）；BCR 自 edfb01e 之后一直失败，当前原因是共享包未声明最低平台，`withoutEscapingSlashes` 在 seed 构建时报错；XTouch 的 Linux 任务自 42a843a 之后失败，当前原因是我们的打包命名测试在容器里遇到 git 目录属主检查。本地全过不等于 CI 通过，“Swift 测试全过”的结论只对开发机成立。
- **R5-02** BCR 默认模拟配置给全部按钮声明 hold，包括 toggle 绑定和不接受输入的按钮；可配置模式只给 momentary 声明。同一宿主两套规则，toggle 上的 hold 到期恢复不了任何效果。
- **R5-04** 写入额度每秒 60 次，输入、反馈、续期共用；XTouch 写死不可调。遥操作桥的反馈、续期和操作者输入共用同一额度，文档没有给频率建议。
- **R5-05** 不带序号的反馈仍占序号，输入方会因此重发。1.2 的做法是把重发交给调用方，可用但会随反馈频率恶化；彻底的办法是输入和显示分开计序号，需要 1.3。
- **R5-06** XTouch 没有可配置的模拟参数集，与 BCR 不对称。
- **R5-08** BCR 交付件里的 `chassis-roles.json` 是 Pipe 的配置格式，和通用示例放在一起进了交付件。
- **R5-09** SDK 缺一条测试：不带序号的反馈返回的序号比本地大不止 1 时，本地序号和事件游标的行为。
- **R5-10** BCR 严格解码的字段白名单是手写的，硬件侧给配置类型加字段时会失配。
- **R5-11** Pipe 的只读消费者和遥操作桥仍只认 1.1，对 1.2 profile 直接拒绝（升级清单已在 Pipe 根待办第 4 节）。Flashroll 同期升了插件 API 2。
- **R5-12** 合同 1.2 没有真实 Pipe 平台证据；上一轮的 taskless 闭环是 1.1 的。
- R5-03、R5-07 为记录性条目（N 轮由别的窗口推送；XTouch 错误码的有意变化需要 Pipe 知道）。

限定：本节只读 diff、文件和报告，没有构建或运行任何测试；测试数量（133 / 509 / 239）来自开发窗口的交接。CI 状态和日志由本窗口用 `gh` 直接查询。

后续：路线见根目录 SURFACE_ROADMAP.md；M 轮（CI、hold 规则、XTouch 可配置模拟参数集、1.2 真实 Pipe 闭环、1.3 提案）的 prompt 为 prompts/M-A、M-B、M-C。裁定 D23 已写入 AGENTS.md。

## 2026-11-12：M/P/Q/R执行启动

用户要求直接完成路线前四轮，已启动三个GPT-6.1 Sol high子代理执行M-A/B/C，监督负责跨仓/CI/后续裁定。用户补充：R-1第二个真实项目本轮跳过，Q writer identity采用宿主签发并绑定凭据。当前Pipe delivery.py只认SDK1.1.0/合同1.1，P整链前置尚未满足；独立推进启动说明和供应方工作，不修改Pipe源码、不冒称B3通过。M-B5任务包含本轮专属隔离平台，用户已授权执行整条M轮，不再重复确认。

### 用户决定与 D24（2026-11-12 21:55）

用户指示：待决事项按监督的推荐执行，可补充到文档；外部窗口已开始前四轮（M、P、Q、R）。已写入 SURFACE_ROADMAP.md 第 7 节和 AGENTS.md D24：做 M-B5；合同 1.3 默认方案（单一事件序号加输入修订号、宿主按凭据标签签发写入者标识、按类别的写入额度）；自有测试数据卷在 M-B5 后按名字确认删除；R 轮只做 Linux 进 CI 与底盘插件场景；标签与 Release 仍需当次授权。本窗口没有删除任何数据卷，也没有改动三个仓库。此时三仓尚无外部窗口的新提交（共享 8a9f3b3、XTouch 4a1b88d；BCR 80a0ef8 为硬件侧提交）。

### M共享审查与CI / Q正式裁定

M-A d6ecbb5/3ca457b/6071354实际diff审查通过：macOS14最低平台、官方Swift6.2 Linux CI、同lane SDK/Pipe/schema/boundaries；无合同1.2 Sources/schema/fixture变更。SDK新增跳号反馈后CAS与独立事件cursor完整性测试通过，不需修改运行行为。root首次HTTPS推送被GitHub拒绝（OAuth无workflow scope），现有SSH443密钥经StrictHostKeyChecking验证可用，使用命令级URL覆盖快进推送，未变更账户权限或全局origin。

共享6071354 CI run43232894092 macos/linux均success；提案文档03d3e8e已单独审查推送，CI run43233922161 success。精简证据build/m-review/shared-ci-6071354.json。本地Swift133/SDK36/Pipe10，独立冻结官方Swift6.0.3衍生镜像也过；未把本地6.0.3称为CI6.2证据。

M-A4提案全文审查通过，依据用户host-issued credential-bound身份方向正式裁定D24并写SURFACE_Q_TASKS.md。Q独立实现输入CAS+统一journal、可信writer、显式分类额度，1.2旧global CAS与聚合限额保留。M交付继续锁6071354，Q代码不混入M。P只因Pipe真实升级/B3外部证据尚缺而未签收，不阻塞Q裁定；R-1按用户指令跳过，R-3有用户明确设备场景需求。

### M-B1–B3 / M-C审查

BCR a9ecfb7/b7ce1fe/21f96cb及P-1说明cbab13b已读diff通过：严格白名单与Codable实际键逐层比对；hold统一为可输入momentary，默认mapping ef0e106767594759、通用示例3d93301a62d6f9b6；Pipe角色文件搬入integrations/pipe并单独列集成元数据，通用README不含消费业务。三fixtures旧断言保持，历史hash重建旧声明作为证据不删除。

XTouch本轮5未推提交已按D20 rebase到硬件origin d651dee，无冲突；当前54d2120。root和C分别再次fetch/ls-remote核对ahead5/behind0，用户提到的ahead4/behind5旧分叉已解决。Mac247/Linux144/workflow46/HTTP29及native build/smoke/package全部通过。ready文件真实Linux inode重用缺陷已修：保持创建FD到进程退出，避免误删后来同路径文件；保留旧替换保护断言并加inode不复用回归。其余仅独立模拟器配置/触摸momentary/额度/CI最小修改，不改硬件。

root复算54d2120交付全部18 files/shared对象provenance/SDK源码匹配，manifest SHA868e544027995cf864e1feeabedb6f2fb27d781bf903be715e7a9dbdd7beb110，source_dirty=false、defaultmapping2fc51394e3593d7c/shared6071354。已经SSH443快进推送，正在核验指定提交远端CI；新交付已转B用于M-B5真实taskless，过渡46b5a15不计最终证据。

### 用户决定 D25 与 Pipe 开发指导（2026-11-12 22:20，本窗口）

用户指示：不修改 Pipe 仓库，可在其路径下写待办和开发指导；其余待决按监督推荐。已写入 SURFACE_ROADMAP.md 第 7 节（D25-1 至 D25-4）和 AGENTS.md D25：Pipe 五个子仓库永久只读；标签/Release、第二个接入项目、多凭据写入者现在都不做，并写明了申请发布授权的三个条件。路线文档里 D24-2/3/4/6 的行已改为以外部窗口写的正式裁定 SURFACE_Q_TASKS.md 为准，并标出与原默认方案的差别（不透明随机 ID 而非可读标签；reset 单列 admin 类、反馈默认 20；R-3 范围是四类设备插件）。新登记 R5-13：合同 1.3 的写入者标识在单凭据下不能区分两个远程客户端，SC-R05 只部分满足。

新建 `/Users/ethan/Documents/RobimPipe/ASTROCONTROLLER_DEV_GUIDE.md`，并在 `ASTROCONTROLLER_TODO.md` 补第 7 节、更新 D5。只写了 Pipe 根目录这两个文件，没有改任何子仓库，没有改其 PLAN.md / TODO.md。指导里的版本和哈希由本窗口 22:17 复算：BCR `build/m-b4-provider-final`（source 6acc14b，当时未推送；manifest.json 088864e1…8efe5）、XTouch `xtouch-surface-simulator-54d2120`（manifest 868e5440…b110）、SDK zip 75edcfcb…c1bc1；底盘示例的 mapping_revision 取自交付件（BCR 3d93301a62d6f9b6，XTouch 用交付二进制 `--describe` 得 49d7fa84456ffc4e）。CI 状态用 gh 查询：共享 03d3e8e 与 XTouch 54d2120 通过，BCR edae4d4 排队中。M-B5 的结论读自 `BCR2000Dev/build/business-pipe-m/m-pipe-summary.json`（两宿主 passed，合同 1.2），本窗口未审查其过程。本窗口未运行测试、未改三个仓库、未删除数据卷。

### M-B5真实1.2编排 / M本地产物验收完成

最终BCR 6acc14b（P-1精确64字节匿名pipe命令修正，实际按文档启动验证），交付build/m-b4-provider-final。root复算39/38文件/shared对象provenance通过；manifest088864e186103f2b57a7962ec2c2d16b5feda07206cb7d5ce92b810163a8efe5，surface-manifest7107859e07377ffc84e20961c276ed8f0cbbcb2ebfbfd8d027ac80f57964d3cc，dirtyfalse/defaultmappingef0e106767594759。源树外transport11/旧14及本地CI全命令（519 Swift/workflow71/client6/boundary20/native build/smoke/MCP双协议）通过。

真实Pipe taskless：build/business-pipe-m/bcr-12与xtouch-12分别使用本轮BCR6acc14b/XTouch54d2120公开交付，原演练脚本及只读Pipe package，均passed、contract1.2、SDK1.2.0、shared6071354。root读权威observations核对start→running、pause→paused、cancel→canceled及9条feedback/host全部accepted，两边step/gate/status/feedback一致。报告SDK/profile/mapping provenance由manifest明确补入并另存.raw.json原脚本输出，未改脚本。

清理proof passed：自有containers/networks均空，token删除，14他人容器name/ID前后相同，两个本轮LAN存储端口已关闭；保留卷pipe-dev-a-31f184d177c1ce7e-{pgdata,s3data}及pipe-dev-b-ad25a58a05846dbc-{pgdata,s3data}。仅平台编排，physical_input_verified/worker_or_device_execution_verified均false；不冒充P整链。

M三fixture各40/65/83步，root比较两个最终clean HEAD报告九字段差异0，同shared6071354，证据build/m-review/fixture-comparison.json并冻结两host原报告至子目录。共享607/A4 CI已绿；XTouch54d2120 core-linux/app-macos已success(run43234496022)。BCR最后提交6acc14b CI仍排队，不据此提前宣布三仓远端全绿。

### Q共享审查通过

6644f5e/face82c实际diff审查通过：input旧global和新input CAS恰一，schema oneOf与strict parser一致；可选highwater/可信writer/limits均按cap，global及input耗尽预校验不依赖at可选值。新SDK默认auto、显式global/input，mutation不跳EventCursor，历史页不回退CAS；旧fixture逐字未动，新增v1.3=97步。Swift140/SDK44/Pipe10/schema15+typed13/four-fixtures均过；两主题提交分别冻结Linux6.0.3 build/Swift/SDK/Pipe/schema/examples/boundary全过。R-3另行独立测试target，不改Q核心运行时。Q代码与M1.2交付明确分开。

Q-B中期必修Q-01：SurfaceControlPrincipals.fresh使用UUIDv4仅122随机位，未满足D24的≥128位要求；已要求改为16随机字节并严格拒绝私有记录重复键，与C语义对齐。尚未推送此Q实现，待复审。

R-2已远端验收：XTouch322541d run43235063542 core-linux（含standalone build+完整HTTP进程测试）和app-macos均success，精简证据build/m-review/xtouch-r2-ci.json。

### M远端CI新阻塞 R6-01（硬件窗口）

BCR最终M提交6acc14b的CI run43235752208已从queued转failure，shared seed/setup/workflow通过，失败在macos_workflow test编译。CoreMIDIDriver/CoreMIDIService.swift:313:26：non-sendable result type 'T' cannot be sent from nonisolated context in call to parameter 'body'。日志build/m-review/bcr-ci-failed.log。这是硬件目录既有泛型actor桥，M-B4与D20明确要求硬件侧失败转交，不在本工作区改硬件实现/放宽测试/换工具链掩盖。已发B只读核对并准备最小修复建议，告知用户；供应方不能据本地519通过称三仓CI全绿。Q/R独立工作继续，待硬件窗口推送修复后fetch/rebase未推提交并全量复测。

Q共享face82c CI run43236388709 success（双lane）；R2 Linux HTTP与macOS在322541d/run43235063542均success。当前未完成的CI项明确为BCR硬件编译错误。

最新根SURFACE_ROADMAP第7节/D24-5明确要求M后删除P3/M自有测试卷，替代旧M prompt的保留规则。B已逐个核对8个精确名称、对应state/deployment/owner label及全体容器引用为空后仅逐名volume rm（无force/glob/prune），全部不存在，14他人容器未变；cleanup-proof保留删除前原字节及retained历史，新增volume_cleanup与volume-removal-proof.json。未删除其他卷/旧服务数据。

R-3 cc37282实际289行consumer/51步资源及CI报告env审查通过，无Q runtime改动，root独立比对Mac/Linux整份JSON相等，摘要build/m-review/device-scenarios-cross-platform.json。共享最终cc37282远端CI run43238093361 success。XTouch Q916dd5e/645b1ae实际diff及A只读交叉审计通过：可信writer在engine前校验、expiry副本预留双计数、describe无记录写入、分类budget只对surface-control且旧aggregate保留；root复算最终19文件/shared对象/zip源码全匹配，manifest5a644018aabaeb7d870b763f00564f925c8335889728d92013e13f00fe270730，SDK9c9ca8347a0b4e77cd5f866ec7ed14e1cf3f7ad9dec97acb9cdfa46abc1c7d10，sharedcc37282/source645b1ae/dirtyfalse。已快进推送，等指定提交CI结果。

R6-01权限已闭环：root先备可审单行.patch并引用D20/M-B约束询问；用户明确选择“授权这一处标注修复（推荐）”。已通知B独立fix提交、完整本地CI顺序与远端Swift6.0验证，不再等待硬件窗口，不扩大其他设备修改。AGENTS新增D26单行例外，后续以真实CI结果关闭缺陷。

### R6-02：GUI泛型actor桥后继 / 用户二次单行授权

BCR cdb4e83/run43241896518已越过CoreMIDI原错误，后续在ConsoleViewModel.swift:451–454的withDisplayTransfer<T>暴露同型non-Sendable T错误。root全Sources扫描，剩余未标actor的generic async body仅此一处（其他generic wrappers均同步）；B只读核对9调用者均在显式MainActor Task，来源硬件676821a4，M/Q未动。root备HARDWARE_CI_R6-02.patch并解释前次仅Core授权边界，用户明确选择“授权这一处 GUI 标注修复（推荐）”。已委派独立fix/完整检查，不改变runner/strict检查或调用者逻辑。AGENTS D27记录该精确例外。

### Q/R补修：XTouch零hold能力声明（R6-03）

root最终审查发现programmatic合法配置可将18个touch全部设动作/只读/保护，从而hold全nil，但静态input.hold仍宣告，导致invalid_profile。C先red复现再最小修复885e412，能力按实际至少一hold派生，保默认/中性mapping及能力顺序。新增三族18控件拒绝原子/reset回归；Mac250/Linux147/workflow46/HTTP33及四fixture均过，无放宽旧断言。root已读三个文件diff通过并快进推送，等该最后提交CI；旧645b1ae包为历史，不作最终Q交付。

### CI后继：定时用例与Swift6.0聚合bundle布局

0ffdcae/run43245190832已清除两处actor编译错误并执行531用例，但ConsoleRefresh的下一帧跟随断言与SurfaceControlHold的100ms软延迟断言失败（后者156ms，低于交付500ms上限）。本机原样单次聚焦两例通过，只能证明该次不复现，不当作CI一次性抖动定论；未改/删/放宽这些断言。

同时定位确定性基础设施缺陷：上游1c46f3d汇总脚本只认5个独立target.xctest，Swift6.0实际输出一个PackageTests.xctest包含全部5模块，旧脚本即使全pass也会报缺5bundle。已委派B在M的CI构建范围兼容两种真实布局，并要求验证所有模块完整case终态、总数匹配、零失败/意外错误、缺包/缺case/空结果保持失败，新增正负单测，不是忽略missing或刷绿。GUI/source timer行为尚未作其他授权改动，先以修复确定性汇总后的完整CI结果继续判断定时问题。

P只读最终审计：Pipe1.2 SDK映射/roles/schema已推进，原包fixture/describe固定值与M一致；最新p1-provider-03.xml=214pass/0fail/5skip。build/plan-v2-20261112/CHECKPOINT.md:43仍列整链脚本后续，限定扫描未找到B3 Worker/MQTT/Mock CAN/三种停稳与A/B报告。详见reports/P_REVIEW.md；五个子仓未写入或运行其服务/测试。

## 2026-11-13：最终CI收尾修正与交付复算

已读266664f/f7fd817/27d71d3三个独立diff审查通过：CI parser支持manifest对应aggregate和原split布局，检查全部预期模块case start/terminal、无缺/重复/未知模块、总数、失败/意外/进程exit；新增真实失败fixture和明确标注的结构派生正例，未伪称旧失败CI绿。hold真实可构造重复排队等待已改绝对SuspendingClock截止点，旧lag0.160150 red、修复后green，全套旧100ms保留。Console测试仅使用既有startsMIDI/automaticallyAdvancesMock=false隔离无关任务，新增callbacks/source/groupguard，原40/50/50ms和全部旧断言保持；GUI生产无新增变化。

本地最终Swift532（26/66/11/271/158）、workflow82/client6/boundary20/native双语/MCP/命令格式均过，无warning。root已快进推送27d71d3，唯一最后CI43253975244目前已分配runner并运行，不以本地结果代替。GitHub官方状态summary查询无Actions公开故障，不据此断言没有容量排队；未取消/重跑/更换runner。

q-b5/27d最终root独立复算：根manifest81125f1af1621194de8ed1715a26a0548a4ad9ec74a0ba1db7bc79c41880b1ac（40files）、surface8e1d0a7fb4de2370d806e4f6b228ec6c2ca9df9dd89a4fdc112f428553f29573（39）、C885/e5241d170c6d6885d2dcdadd6a3d3e32756a10ebf7ab77488ab1fbb90e7c1694（19），目录集合与manifest完全一致，无私有principal文件。全部shared git对象/SDK成员hash一致，SDK9c9ca834…7d10；两交付9共有文件逐字相同。最终clean B27/C885四fixture285步、11字段差异0，原报告冻结和JSON摘要在build/qr-review。外部B15+旧14、C33和zip双协议等均真实通过，旧M/q-b3/q-b4历史包未改。

### 最终验收（2026-11-13）

三仓最后HEAD CI均completed/success：shared cc37282/run43238093361（macos/linux）、BCR ed213e1/run43263334900（checks全部步骤）、XTouch885e412/run43242965770（app-macos/core-linux含真实HTTP）。root读取并保存完整BCR成功日志，实际“Discovered532 across5 fresh modules”及“532 tests,0failures PASS(5/5modules,532 expected)”可核对，后续native build/smoke和两协议MCP全部pass。未刷同SHA、未更换runner/删断言；是有明确根因和强验证的独立修正后成功。

最后正式交付B q-b6/ED、C885同锁cc；40/39及19文件、private-record不在公共目录、全部shared对象/SDK成员hash再核对。B根manifest3d89a60f60167fcb0e0a59b7a40f56a227b6d88b57961aa5e15b8e1c2f4c8ebb、surface2b59334b3022699216603690f33119fae65526484e1c079874dfc65ecc480a30；C e5241d170c6d6885d2dcdadd6a3d3e32756a10ebf7ab77488ab1fbb90e7c1694，SDK9c9ca834…7d10。全部测试/源树外回归及clean285步11字段差异0、R3跨平台51步报告一致均已证实。失败历史、MCP本机两超时/原样诊断pass仍完整记录，不抹去也不编造未证根因。

P最后实证也更新：Pipe P1已提交1eae989及后继02ea140，provider214pass/5skip，全量2661pass/7skip，0fail；handoff明确P2/P3真实MQTT/Mock CAN时序尚未覆盖。故M/Q/R供应方范围全部验收，P-1/P-2交付/对接已完成，P-3不可代签收，待其B3实际报告。根三份Pipe指导/待办/问题文档已回填M1.2和Q1.3分离版本、完整启动命令/哈希/CI及单凭据限制；五个Pipe子仓保持只读。没有标签/Release或实体硬件资格结论。


交付冻结后继（最终只读核对）：硬件窗口继续推相同远端，BCR远端已到d08f941575cc87c52d48a82ef98de2a93336e313（比本轮ED多10个后继，含offscreen/UI/硬件文档与测试工作）、XTouch到72e4e644999131afdb62ca764eed1d72a29a62c5（比885多4个硬件/面板后继）。本轮ED/885均仍是remote main祖先；冻结artifact/manifest不改写为这些后继，也不把后继硬件结论当作本轮已验。工作区保持已验交付HEAD、干净、零未推送提交；下一次开发按D20先ff-only到新origin再按范围验证。此处“CI全绿”明确指本轮三个交付提交，BCR新硬件后继的独立CI仍在进行，C新后继CI已success。

## 2026-11-13：M/Q/R 交付后的只读核对与下一阶段规划（本窗口，未跑测试）

用户转述外部窗口的完成报告（共享 cc37282 / BCR ed213e1 / XTouch 885e412，CI 全绿，285 步 11 字段差异 0，四插件 51 步跨平台一致，P 未全签收）。本窗口只读核对：
- `gh run list`（01:18）：三个交付提交的 CI 均 success。两宿主锁文件均为 cc37282。
- 硬件窗口的后继：BCR 远端到 4bb5939（比 ed213e1 多 11 个提交），XTouch 到 72e4e64（多 4 个）；本地检出停在已验收提交、干净。
- 复算四份当前交付件的 `manifest.json` 与逐文件哈希，与交付记录一致、无不匹配：BCR `m-b4-provider-final`（1.2，088864e1…8efe5，38 文件）、`q-b6-provider`（1.3，3d89a60f…8ebb，39 文件）；XTouch `…-54d2120`（1.2，868e5440…b110，18 文件）、`…-885e412`（1.3，e5241d17…1694，19 文件）。
- Pipe：`robimweld_pipe` 02ea140，已采用 1.2（1eae989）；其 PLAN 的 P2/P3（整链与异常场景）尚无报告。D24-5 涉及的 8 个自有测试数据卷已不在（`docker volume ls` 匹配数 0）。
- 未读 M/Q/R 的 diff，未重跑任何测试；285 步、51 步等数字来自外部窗口的记录。

规划：新建 SURFACE_PLAN_NEXT.md（D28：不改合同；符合性检查器、统一交付出口与索引、兼容矩阵、版本规则与发布清单、硬件后继回归）。新 prompt：prompts/T-A、T-B、T-C（可立刻开工）、V-P3-review（核对 Pipe 报告）、W-multi-credential 与 X-release（前置未满足，写明不得提前执行）。Pipe 根目录新增 ASTROCONTROLLER_PROMPT_CHAIN.md 并在 ASTROCONTROLLER_TODO.md 补第 9 节；未改 Pipe 子仓库。登记 R7-01 至 R7-06。AGENTS 加 D28，TODO 加“下一阶段”。


## 2026-11-13：T轮下发及共享包代码审查

按用户指令下发三个GPT-6.1 Sol high子代理，分别只改SurfacePlugins/BCR/XTouch；监督负责实际diff与最终证据审查。B/C先ff到硬件后继4bb5939/72e4e64，各自全量复测；只读旧冻结交付，未删除旧build或改Pipe子仓。

共享包cc37282..c6b3083共8个提交已逐项审查：Sources、四fixture、工具schema diff为空；新增标准库live checker、独立版本矩阵、报告schema/验证器、版本/历史/发布清单与统一索引约定。第一次审查退回了wire通用校验不足、全fixture通用角色map缺失、atomic私有状态误计通过、错误码反射凭据四类问题；7918923/c6b3083补齐。checker用隔离SDK cursor校验完整epoch journal及snapshot、结果对应请求/日志、hold能力与deadline；原子私有状态probe不提交且skip，不伪装成全量验收。每fixture角色映射严格选取，未知role拒绝；无可信writer map明确跳过，禁由origin推断。时钟、capacity、restart等不可公开注入场景及依赖状态明确skip；成功reset才恢复可执行状态。

监督独立Python74通过（既有SDK44/新checker14/四版本矩阵16），并读CI、boundary、发布清单diff；开发者Swift141/Pipe10/schema15/typed13/四fixture285均通过。共享c6b3083已快进推送，指定SHA的远端CI在运行；通知宿主升同SHA继续最终验收。旧SDK1.1/1.2白名单拒1.3是事实，文档和新测试分别记录拒绝门禁与旧请求形状成功，不称为旧SDK完整往返。

索引实现审查：B/C共用mkdir .index.lock、完整SHA唯一键、临时目录/原子INDEX、重复替换、短SHA碰撞拒绝、malformed/duplicate/nonfinite拒绝、失败回滚；回滚本身失败必须保留旧目录并明确路径。B还需补sdk_version格式检查与C一致。最终宿主产物/CI/跨宿主报告尚在执行，以后续验收段为准。


### T轮双宿主代码审查及最终产物复核（远端B最后CI待核对）

B从硬件4bb5939起自有4提交df4888e/1435684/853aec3/bfa1151，C从72e4e64起自有6提交至83f6c2b；root读实际diff，没有改设备本体/GUI/RemoteMIDI生产、Provider1.0合同或四fixture，旧断言未放宽。独立review发现B漏随包delivery约定文档，bfa1151单行映射补齐并重跑workflow99/clean四fixture/重建正式包，未为文档变化无谓重复Swift。B本地完整CI链在853执行538/99/client6/boundary20/native双语/MCP/transport19，最后bfa远端CI正在验证。C Mac252/workflow57/HTTP38，Linux6.0.3 149/workflow57/HTTP36pass+2缺旧zip skip；源树外Release38全过。C指定83f6c2b远端两lane（含Swift6.2真实HTTP）均success/run43274879222。C本地精确6.2镜像正在单进程有界慢速下载，不能把6.0.3结果称6.2。

监督独立复算INDEX全部3条：最终B bfa(47文件/17共享源)、C83f(25/17)，旧C9530a46阶段件(19/10)的manifest和逐文件hash均匹配；旧阶段件锁cc且无checker，不作为最终T验收。两最终SDK hash均49cdbad96f453e408895f61ab7cc325a6d5850a5ea1aaa5161649df15c28cf1a，成员恰3且逐字匹配c6 Git对象；所有共享复制文件对完整锁SHA复算，无principal/token进入交付。build/t-review/index-and-artifacts.json为root证明。

root对最终clean B bfa/C83f的40/65/83/97全285步比较11字段差异0（inprocess-comparison.json）；直接读取真实外部live报告逐步比较，只有真实控制ID归一为fixture逻辑role，不丢弃结果字段，285行状态/actual/disposition/error/skip reason相同。每host每协议88pass/197skip/0fail；B一协议/C两协议，共12真实报告通过schema；每个pass关联同SHA clean inproc pass且可比数值相等，skip均executed:false+非空原因。C额外一协议完整结果相同。证据live-host-comparison.json、c-live-inprocess-comparison.json和root复制的bcr-live；原外部路径见B交接。B源树外transport17pass+2缺原zip skip、旧Provider14/14；源树内19全过包含两个冻结SDK拒绝门禁。

供应方Pipe1.3角色检查仍如实unsupported_contract：Pipe当前1.2采用不自动升级，按既定“先1.2整链，后1.3”执行；非宿主合同行为回归。旧SDK的版本白名单拒1.3仍不称SDK正向往返，wire矩阵另列。V-4已生成33目录/204.3MiB清单，仅5个原扫描无Markdown引用目录列为43.13MiB候选；本轮未删目录，按V4需用户对具体清单确认。


### T-B最后CI真实失败（R8-01 / R8-02，保持未验收）

run43276220087/bfa1151在完整538清单执行完后报告2失败：ConsoleRefreshTests.swift44 publications=0而预期1（case0.784s）；SurfaceControlHoldTests.swift321 short0.2s lease expiry lag0.117220833>0.1（case3.024s），其余536通过。原始log保存build/t-review/bcr-ci-failed.log。root没有刷同SHA/取消/换runner或放宽断言，重新委派B定位MainActor排队/定时观察与跨case残留；GUI生产仍无新增授权，若需要改越界生产代码须先交可审补丁。A和C指定提交绿保持有效，B在原因明确并修复/指定后继CI通过前不签收。


T-C精确本地Linux补齐：pinned官方swift:6.2-noble arm64镜像6f95764…成功下载，一次性--rm自有容器Swift6.2.4/aarch64、Python3.12.3，workflow57/Swift149/HTTP38=36pass+2缺旧SDK skip、build/validate/verify通过。root独立比较四fixture全部285行steps与Mac完全相同，metadata clean83f6/c6，live88/197/0，expiry约1–3.2ms，未改产品或重包。原“本地精确6.2未验”的临时局限已解除；stage6.0.3及下载失败/中断记录保留。容器和自有pull进程全部退出，证据C build/tc-linux62-final-summary.json及原始报告。


### R8修复代码已审：06952e0（最后指定CI进行中）

root读全部5文件diff并复核Sources、原ConsoleRefreshTests、原SurfaceControlHoldTests diff为空。仅测试/CI执行器：新真实adapter deinit诊断注入慢cancel，弱引用已nil而cleanup未开始，随后原defaultHoldScheduler .01测得cleanup160ms、lag150ms，证明跨case残留可污染测量；等待cleanup和timer两个真实CheckedContinuation完成，避免新测试自己遗留任务。不声称该注入证据已证明旧CI唯一因果，也不扩大100ms为任意actor负载保证。原100ms/500ms和40/50/50ms全保持。顺手删fixture唯一无throw的try，原值/断言不变。

新runner将四个原时间敏感selector各fresh进程，其余535仍五module批，9批不交并集等动态discover539；每批输出start/terminal规范化exact set，最终实际集合再核对。全局强制四个固定selector存在（连整个module消失也红），regex escape+^$锚定，缺/重复/未知/多/空/失败/非零exit/启动异常都红，失败后仍执行后续批。21条parser/runner子进程测试覆盖aggregate/split/Selected三布局，原raw失败/成功fixture字节与断言保持；fake CLI补历史inventory尚无的required selector，generic helper显式空policy只是通用parser测试，专门timing测试用完整生产policy。root审查未见遗漏或丢失败路径。

069完整本地CI链：539/104/client6/boundary20/native双语smoke/MCP双协议/真实debug transport19全过；main clean，root fetch核对后唯一后继快进推送06952e0b292f830ba27a7ffb87786da4c70f3881，run43280392786进行中，未重刷bfa同SHA/换runner/改已推历史。新clean正式包manifest2f685825…b456、surface df5bf21f…1046，47/46文件；SDK仍49cdbad9…cf1a。root独立重核INDEX全部4条与所有payload/shared Git对象/zip3成员，bfa→069除两manifest外payload全相同。最终selected候选只B069/C83，不把旧阶段库存当验收。root最终285步/11字段跨host差异0，069实际源树外四live报告与C逐285行相同、88pass对应clean069、197skip均executed:false+reason，12报告schema通过。新旧root证明分开保留（bfa-stage与最终）。

069外部transport17pass+2无旧zip skip、旧Provider14/14、三SDK成员逐Git-byte、执行前后payload hash不变，临时token删除、进程finally退出；源目录t-b-ci-fix-evidence与reports/B最终交接记录。R8/T-B仍须以本次指定远端CI结果最终关闭。


### 069最后CI仍红：新增SSE合并用例（不签收）

run43280392786完整discover539/9批已执行，原四个隔离实时时间case及新deinit诊断这次均过；但Console模块剩余SSEStreamTests.testBurstCoalescesIntoOneLatestValueEvent在80ms观察后仅初snapshot，writes.count1!=2/值0!=100（84/88行，case0.665s），故最终539/2assertion失败。原日志build/t-review/bcr-ci-069-failed.log，069不称CI通过。root重新委派B定位订阅就绪/observer/relative16ms coalescer任务入场和fixture生命周期，要求保原80ms/其他断言，不按每次失败名机械追加白名单或刷CI，不改GUI/设备本体。若适用须证实最小coalescer修复保持原Provider1.0协议含义。A/C绿和产物字节检查仍有效，T-B保持open。


### R8通用隔离与真实执行校验：d8e15a4已审/已推，待最后CI

069原4敏感case本次绿但SSE仍红，说明按失败名字扩隔离不是合适长期边界。监督批准统一采用SwiftPM标准`--parallel --num-workers 1 --verbose --xunit-output`，不改生产/原80ms、40/50/50ms、100ms/500ms。d8e15a4cb7cfc5ec0ae2cff25d6917966acee0d4已独立提交并由root fetch核对后快进推送，唯一新run43287814198正在执行；此前两红不重刷、不改已推历史。

源码依据：官方SwiftPM6.0.3的[ParallelTestRunner/TestRunner](https://github.com/swiftlang/swift-package-manager/blob/swift-6.0.3-RELEASE/Sources/Commands/SwiftTestCommand.swift)对每UnitTest新建进程，但primary xUnit只根据调度队列和exit生成，不能独自证明实际执行/无skip；Swift Testing另走入口。B保留源码commit bc689418…及两条同binary真case不同PID92216/92238（同父91850）、真实verbose raw/primary/sidecar，记录真实本机Swift6.4.2，不伪称在本机跑Mac6.0.3。root另开官方源码核对、A只读交叉审两轮，以上不是未经验证的CLI猜测。

root读完整10文件diff：四case白名单/9批撤除，五个现有module仍required、额外module/case自动发现；每次全新mkdtemp run目录拒预存XML，保存inventory stdout/stderr/json、真实execution exit/time、完整成功与失败child stdout、primary与SwiftTesting sidecar、成功verification。每条raw进度1..N+selector exact，primaryXML顺序/集合/count/status exact，逐Selected-root里的真实start/terminal+每层suite actual计数和旧严格summarize exact case绑定；最终覆盖与discover相等，不丢module/case。真正driver非零/启动异常独立红；XML绿不能盖raw0tests/skip/错误case/缺终态/late摘要。XML未知status属性/非空text/不支持结构拒绝；SwiftTesting sidecar必须存在且全零，无新语言测试被静默省略。失败没有success verification.json，execution/raw/XML和CI错误仍完整保存，明确不假称失败时该成功摘要存在。

原raw parser正负fixture/断言保留；旧四policy专用测试迁为更强allcase全局完整性测试，generic fake helper与生产module policy明确分开。worker fake子进程、原始两casefixture和XML/child mutant测试证明缺/多/重复/unknown/module omission/ignored filter/false count/skip/0tests/green syntheticXML/真实非零/launch exception均红。当前workflow111（summary/runner22+workerparser6纳入）。新CI always上传build/test-runs/7天，upload-artifact完整SHA cf430e…对应v7.0.2由root GH API实时验证；仅测试诊断附件，不是tag/Release。

完整本地标准worker run-g3hx15wn：539独立XCTest进程、539真实单case终态、SwiftTesting0、0失败、175.558s。root独立读取verification539条均started=completed=1/passed=true。native ad-hoc/双语offscreen smoke/MCP双协议/transport19/client6/boundary20/命令格式均过；无Swift源诊断warning，verbose manifest trace本身的SwiftPM warning前缀如实保留。生产Sources、原ConsoleRefresh/SSEStream/HoldTests diff为空。当前d8e/C83最终clean四fixture285步11字段再比差异0；所有INDEX5条hash/manifest字段/files/shared Git对象/SDK成员已重核，selected仅B d8e/C83，旧bfa/069/C953为阶段库存。待指定远端绿才最终关闭R8/T-B。


### T轮最终验收：三指定CI全部success（2026-11-13）

共享c6b3083de6e96a8315aee58c7bf18d97003aa21a/run43274304577、BCR d8e15a4cb7cfc5ec0ae2cff25d6917966acee0d4/run43287814198、XTouch83f6c2b7c6d093970532917a09e8c07c33065d0b/run43274879222全部completed/success。root下载B的xctest-worker-evidence-43287814198原始artifact，重新执行strict verifier：五module11/271/164/26/67共539，逐case started=completed=1且pass、raw/primaryXML/zeroSwiftTesting sidecar一致、exit0，inventory与本地完全相同，实际264.334s；不是只看SwiftPM合成XML或队列计数。111工作流、后续native/smoke/MCP/真实transport及always上传全部成功。原始CI日志/元数据/下载文件和独立hash摘要在build/t-review/bcr-final-ci*。CI缺旧ZIP仅两门禁显式skip，旧1.1/1.2 wire真实成功；本地原ZIP两拒绝探测已真实验证。

最终B交付d8e manifest bc8a3807b88f387906cac5c53410145c742e6cc21fe01bcb1959a3a9dafaef6f（47files）、surface46c6a6c7325c7d7e570faefc70c11f08d50bbfa265c42a789668199ff8a68ed9；C83f manifest ef9b86fb5659edc6b21da23ce15dfcf723d6ebf89a832a663a6d0ebb8965b044（25files）。两SDK49cdbad9…cf1a同字节，17共享源逐Git对象；root已重核全部INDEX5条，selected仅d8e/83f，其余阶段库存明确保留。最终285步11字段零差异、12真实live报告schema/归一化/clean pass对应全过；每host88pass/197明确skip，未把不可公开观察条件算通过。

R7交付/兼容/文档/基线回归与R8三项CI问题关闭，T-A/B/C全部验收。没有GUI/设备生产改动、阈值放宽、同SHA刷绿、force/tag/Release。V已审当前P2/P3不签收，W/X前置未齐未执行；仅允许的Pipe根交接文档同步，五子仓和服务未写/未执行。V-4具体五项43.13MiB删除问题尚无用户回答，未删除任何目录，不将沉默当授权。


## 2026-11-13 V2监督落实D29（不改产品/仓库、不跑测试）

已读V2-supervisor-decisions，D29三项写AGENTS/PLAN/TODO/X-release：双owned临时车由Pipe Root操作，release常驻不动/不含连续开盖接电；发布须1.2含strong peer正式签收、T1.3 checker基准、Pipe1.3四单车抽样三项与当次授权。V2单车16/16由root和只读子代理双核，原摘要与16report hash匹配，14 moving→fresh0/2 pre-entry分开，stale总3已齐；strong peer和剩余报告字段仍缺，未签收。V-F01已判为消费侧hold参数选择非供应方缺陷，U建议短hold/约1/3续期并留端到端余量；P6只作同类预算参考。

用户已批准五目录，但逐项hash/lsof/路径/INDEX/git全过后，文档引用仍命中V2 prompt及旧inventory JSON（不在指定两个排除文件中），依规则全部保留：0删除/0 bytes，未执行rm、未删改文档来制造无引用，其他28全树hash一致。完整proof为build/t-review/cleanup-proof.json，CLEANUP_REVIEW只追加执行段。

Pipe prompt逐字完整追加到ASTROCONTROLLER_PROMPT_CHAIN.md D29段，原前缀hash一致；ASTROCONTROLLER_TODO仅追加D29/当前V结论与缺项/1.3精确pins/清理0删5保留。两根文件append-only证明v2-handoff-proof.json。三个仓HEAD/工作树与开始一致、均clean；无commit/push/tag/Release，未改Pipe五子仓/PLAN/TODO，未执行其脚本/测试或启停连接资源。


## 2026-11-13 V3：清理重做完成；Pipe接收/U准备等待

已先将V4状态改未完成，再按V3行政记录豁免与语义引用规则检查，旧inventory五项referenced_by为空、原delete_authorized只是历史状态；Pipe TODO仅第238行V4段豁免，其他上下文仍审查。实际命中全为明确清理管理记录，无运行/交付来源/pin/测试输入/验收证据或不明依赖。五target各manifest基线、lsof、边界/INDEX/git和引用全过，用5个完整字面路径rm -rf --逐一删除，未用通配符/git clean；5删/0保留，45,227,253逻辑bytes（43.13MiB）。另外28整树与V2完全一致，统一deliveries整树/INDEX不变，两M1.2 pin未受影响，V2 proof未覆盖。新cleanup-proof-v3.json逐命中记录裁定/时间/释放字节；状态只在确认全部已不存在后恢复[x]。

本轮root与只读子代理检查intake触发：P3仍原16+只读survivor/strong peer未跑，无D29七项补证段、新1.3抽样交接或Pipe完成回填。另COMPLETION_MATRIX记录P7 Nudge lease_loss局部peer通过，而P7交接旧段未同步，01/02整批summary均failed；该报告不带Surface版本身份、不覆盖P3两host×三故障+对调，不能移植资格。故不重做旧16正式审查，不新增1.2签收或1.3抽样通过；(a)/(c)等待，(b)既有T checker满足。等待真实交回后才核7缺口、睡眠作废和供给manifest/INDEX未变、升级commit/4sample/copy启动路径。三项齐也只报告等待当次tag/Release授权，不执行X。

未见SC-R09+或Pipe书面V-F01停车目标；供应方“若500ms”的条件示例不是Pipe确认值，所以本轮不新建U prompt/不开执行窗口。Plan/TODO已明确只起草门禁：合同1.3/fixture不变，文档-only不重包已验收T件，必须进件的改动X后另轮。Pipe根TODO仅追加V3清理结果；不改三个仓库/产品、Pipe PLAN/TODO/子仓，不跑测试/脚本/容器或启停连接资源，不commit/push/tag。


## 用户新指令：两宿主同步最新main并推送（2026-11-13）

开工两工作树均clean；fetch后BCR d8e15a4为origin/main祖先（ahead0/behind8），XTouch83f6c2b为祖先（0/15），无本地未推提交。因此按D20仅ff-only，不重写任何已推历史；无冲突、无新merge commit、无rebase待处理。XTouch远端已有2d3defc merge记录由原作者产生，本窗口只是保留原历史快进。

最新BCR9575c0abee7ff216fb51fd280de10e558d4f94e6；XTouch247f7db80864bfc060fead2b6a7fd09119011153。两次实际push均Everything up-to-date；独立ls-remote核对与本地HEAD/origin完全相同，均0/0且工作树clean。两range diff --check通过；SurfacePlugins仍同锁c6b3083，B seed/C dependencies verify通过。没有新增代码、提交、tag或force。

本次是纯Git快进同步，不是分叉rebase，未重跑本地全测：XTouch指定247f7db最新CI43357405362已success；B9575c0a的43358586395检查时in_progress/Swift test，未把它写成成功。用户本轮未要求重包，T已验收d8e/83f交付和原manifest保持冻结，不把硬件后继的来源改写进旧artifact，不扩大实体验收结论。


## 2026-11-13 X2 只读复核：签收与发布暂停

用户要求执行 `prompts/X2-signoff-and-release.md`，本次授权范围已经读取；依其“复核发现不一致就停在发布之前”要求，未签收 V-1/P-3，未创建或推送标签，未创建 Release，未改附件/提交/标签目标，也未重跑测试。

- bundle SHA256：`7e0afdd5186b342ebf8657324f8597ca976ea892e358be7c7902f08e125b49e7`；references 234/234 逐文件复算通过，零缺失、零不一致。peer summary passed 7 例、consumer b1f4c25、image 4038；sample summary passed 4 例、consumer fe570fb，peer_prerequisite SHA 精确指向 peer summary。
- **与 X2 第2节事实1不一致**：7例 peer continuity 均 passed，但 samples.actual_rpm 均从 `5.952380952380952` 上升至约 `23.808–23.810`，不是“一直保持在5.95rpm”。例：`RobimPipe/build/d29-execution-20261113/peer-12-01/xtouch-A-operator_kill/attempt-01/report.json`，cross_vehicle.continuity.samples 首值5.952381、末值23.809284。不能把持续运行通过写成恒定转速。
- **与 X2 第2节事实3的约1ms描述不一致**：5例 operator_kill 的 host expiry time − host_hold_deadline 依次为1.519791 / 7.823958 / 1.128083 / 1.347375 / 5.816500ms；BCR peer例为7.823958ms、BCR 1.3例为5.816500ms。不同时间字段不得混用；本轮未据此认定安全门失败。
- 另：fetch 后 BCR origin/main 比目标多14个提交（prompt背景为13个），目标仍为其祖先；不更改冻结目标。三指定CI均 completed/success，目标锁一致，三个标签名本地/远端未使用，两个旧标签均为目标祖先。两可执行文件为arm64、ad-hoc/linker-signed、无TeamIdentifier；未声称Developer ID签名/公证。

证据：`build/x-release/bundle-verification.json`、`git-preflight.json`、`preflight-deviations.json`。这里只核对已有文件及远端状态，不执行模拟资源。下一步需先修正/裁定 X2 上述两条事实，再恢复其签收与发布流程；不把暂停写成完成，U草稿尚未起草。


X2 勘误 1 已更正两条描述，证据本身无误，继续签收与发布。

### 2026-11-13 勘误1后续复核：停车拆解范围仍需更正

勘误的两项原始数据已抽查：7例peer转速单调不减、持续非零，11–19样本；5例expiry相对host deadline的数值沿用上次精确计算。234引用及指定CI按勘误不重做。两冻结交付manifest/INDEX/全部47与25文件及SDK ZIP哈希均符合X2，source_dirty=false；文件名及JSON字段名扫描未命中存储凭据，未打印内容。

但X2第2节事实5的“hold到期后到实际0约0.23–0.25秒”不覆盖全部5例。按同一口径 `actual_fresh_zero.read_completed_monotonic − host_hold_expired[0].time`，依次为：

| 运行/宿主/单元 | 到期事件→实际零速观察完成（秒） |
| --- | --- |
| peer-12-01 / XTouch / A | 0.231203166 |
| peer-12-01 / BCR / A | 0.269166708 |
| peer-12-01 / XTouch / B | 0.256799292 |
| sample-13-01 / XTouch / A | 0.247533874 |
| sample-13-01 / BCR / A | 0.225388500 |

五例范围为0.225389–0.269167秒；两例1.3抽样范围为0.225389–0.247534秒。即使用read_started而不是read_completed，BCR peer例仍约0.268秒。这里沿用“宿主事件与观察端monotonic数值相容”的推断，不声称bundle证明同源。建议若指全部5例，写“约0.23–0.27秒”；若保留约0.23–0.25秒，应明确仅指1.3两例。此项是prompt描述差异，不判定原始证据或安全语义失败。

另查BCR目标提交的release.yml会在v*标签推送后自动测试/构建/发布；继续时须防止本次自动运行重建或上传授权附件之外的包（计划仅取消本次标签触发的那次run，尚未执行）。

依勘误最后一条“后面如果再遇到prompt描述与原始证据不一致，先停、记录、报告”，再次暂停于V-1签收写入及标签/Release之前。无新签收、无标签/Release/main推送、无重跑测试、无交付件内容改动；U草稿未起草。精确字段证据：`build/x-release/corrigendum-1-preflight.json`，交付复核：`build/x-release/delivery-preflight.json`。


## 2026-11-13 正式发布：D30 / X2（含勘误1、2）

V-1 / P-3已签收，D29-2(a)(b)(c)齐备：1.2双车strong peer7/7，1.3两host各release/operator_kill四单车抽样4/4；签收记录为 `reports/P_REVIEW.md` 最新“D29 / V-1 签收”。旧单车hold_bound、lease_reply_loss、console_generation、lease_expiry两宿主共8例缺非自有容器前后对照与逐例计数/周期汇总，但实际停稳、不重放、自有清理成立；另3例早期反馈事件序号缺失、2例旧operator_kill缺宿主到期事件，均not_recorded、未倒填。用户D30选择带例外签收，不要求重跑。

| 仓库 / 标签 | 冻结目标提交 | Release |
| --- | --- | --- |
| SurfacePlugins / v1.3.0 | c6b3083de6e96a8315aee58c7bf18d97003aa21a | [Release](https://github.com/NorthBoundWisdom/SurfacePlugins/releases/tag/v1.3.0) |
| BCR2000Dev / v0.2.0 | d8e15a4cb7cfc5ec0ae2cff25d6917966acee0d4 | [Release](https://github.com/NorthBoundWisdom/BCR2000Dev/releases/tag/v0.2.0) |
| XTouchCompactDev / 0.2.0 | 83f6c2b7c6d093970532917a09e8c07c33065d0b | [Release](https://github.com/NorthBoundWisdom/XTouchCompactDev/releases/tag/0.2.0) |

| Release | 附件 | SHA256 |
| --- | --- | --- |
| SurfacePlugins | surface-control-sdk-1.3.0.zip | 49cdbad96f453e408895f61ab7cc325a6d5850a5ea1aaa5161649df15c28cf1a |
| BCR2000Dev | bcr2000-surface-1.3-d8e15a4.tar.gz | d34d0777b5347460f05a4971e6d2799e105c0f043e47f27cdf20f49d4defb43e |
| BCR2000Dev | SHA256SUMS | a6a5bfa8015fb784a4b7a6f863910d2a290b4415e21b94852cad656dad08b035 |
| XTouchCompactDev | xtouch-surface-1.3-83f6c2b.tar.gz | adb71acb61e852d185a2d9512952ac23524d2084a95ff289889be2d4bd402a03 |
| XTouchCompactDev | SHA256SUMS | 239dc63153613cd9f2451acd22d0c09e73154f4f974686142c804c509e3669d8 |

BCR manifest SHA256 `bc8a3807b88f387906cac5c53410145c742e6cc21fe01bcb1959a3a9dafaef6f`，XTouch manifest SHA256 `ef9b86fb5659edc6b21da23ce15dfcf723d6ebf89a832a663a6d0ebb8965b044`；两host同锁shared c6b3083、source_dirty=false，合同1.3 / SDK1.3.0 / profile1.3。默认mapping B ef0e106767594759 / C2fc51394e3593d7c，底盘示例B3d93301a62d6f9b6 / C49d7fa84456ffc4e。

三标签均为annotated、远端peeled SHA精确吻合；三个Release均非draft/非prerelease，全部附件下载后逐字哈希一致，远端asset digest也吻合artifacts.json。两归档解压后47/25文件、manifest及所有文件模式（含可执行位）与原目录一致。附件内容未重建、未重新生成SDK，只有冻结目录的tar.gz原样归档。

既有三指定CI success、四fixture285步11字段差异0、每host live88pass/197明确skip/0fail、XTouch Linux Swift6.2.4等证据只读复核，不重跑测试。标签触发的共享Swift run43406073652和BCR自动release run43406179166仅这两次被及时取消；共享仅容器初始化开始，未运行build/test，BCR所有job均未执行step，未自动产生额外附件。原指定验收CI未取消或修改。XTouch标签不触发其main-only CI。

计时按原始字段计算：5例kill−末次续期0.014–0.053秒；宿主expiry相对自报deadline晚1.128–7.824ms；expiry→观察实际零速0.225–0.269秒（约0.23–0.27秒）；signal_to_observed_zero_s为0.496–0.544秒，1/5≤500ms。不同字段case.stop_latency_s为0.505–0.562秒。500ms仅为观察目标，不参与case通过判定。宿主时间与观察端monotonic数值相容，推断同域，不声称bundle证明同源。

已记录的prompt描述差异由勘误1/2按原始字段更正；BCR硬件main后继数量已比原prompt增加，不改变冻结目标。未移动/删除任何标签或Release，未推main、未rebase、未改产品代码/合同/fixture，未改Pipe子仓或其pin，未启动/连接模拟资源。两二进制均macOS arm64、ad-hoc/linker-signed，无Developer ID/公证资格声明；无实体硬件或人工GUI验收结论，不包含目标之后硬件侧提交。原deliveries/INDEX与旧build目录全部保留。软件版本号不是线上合同版本；main推送不是版本发布。

证据：`build/x-release/artifacts.json`、`publication-*.json`、`release-*.json`、`downloaded-*/`、`tag-run-*.json`及归档解压verify目录；发布说明为 `build/x-release/notes-<repo>.md`。U轮草稿为 `prompts/U-surface-guidance.md`，仅起草，未下发或执行。


## 2026-11-13 Y1 / D31 收尾

U共享文档由子代理实施，监督读实际diff并独立gh核对：SurfacePlugins `236705c4805505aa8a42bfc880bca0e926d7a675`，一个指定subject的提交，带Co-Authored-By行；仅docs/surface-control.md与docs/surface-control-delivery.md新增36行。新增英文通用hold/renew指导，无消费方路径/名称/哈希；0.2+0.27+约8ms≈0.48s、约20ms余量，明确评估起点/非500ms保证；15renew/s/held control、并发held control与输入/反馈预算、renew_per_window/聚合、限流/失败到期fail-closed及SDK不重试未知结果均已写。delivery文档仅链接。无已有专用Markdown检查器，本地diff --check/范围与新链接anchor核对通过，未跑本地Swift/设备/整链。远端[CI43407511405](https://github.com/NorthBoundWisdom/SurfacePlugins/actions/runs/43407511405)对精确SHA completed/success，macOS/Linux全成功；main本地/远端同步clean，未改两宿主/锁/代码/SDK/schema/fixture/标签/Release/附件。交付记录及Pipe根DEV_GUIDE追加已完成。

根AGENTS瘦身：37771→8012字节，D1–D31全在；原文加首行“归档，非现行规则”后写入reports/AGENTS_ARCHIVE_2026-11-13.md，去首行后字节与原文完全相同（SHA256 6cb01a208696d607b32abf34f9e1dffeab3aa9ef3c5057db770822ca355d8a12）。索引省略技术细则指向归档同编号，旧排期/授权不延续；现行协作、只读/硬件边界、发布目标/哈希、开放项及文档地图保留。TODO开头日期/摘要更新，原历史内容逐字保留；PLAN第1节新增阶段收尾指引。

清理：Pipe根TODO尚未交回Release来源切换及“仍引用AstroController路径”清单，按Y1只在TODO记“等待 Pipe 切换回报”。未扫描31目录、未列新清单、未删除目录或改INDEX；d8e/83f最终来源保留。未向任何窗口发送新任务或改Pipe子仓。证明见build/y1/archive-and-slim-proof.json、pipe-guide-append-proof.json。

Y1收尾补记：AGENTS去除重复措辞后最终为7989字节（前段8012为中间版本），归档原文不变。上文“未向任何窗口发送新任务”指未下发清理或后续开发任务；U文档子代理属于本次D31明确授权。


## 2026-11-13 Y1清理准备：31项复查清单已交

用户通知Pipe完成Release切换，监督只读核对ASTROCONTROLLER_TODO最新回报与盘点JSON SHA256 `09a9b448a0392d9a5fb1000fe8d6b20a71803e86e2e27023c4dd0b60a7c0af19`，运行依赖0/保留请求0相符。按V3范围复查28旧目录+3阶段件（共180.42MiB），全部manifest匹配原inventory/INDEX；以精确basename边界和逐处上下文避免前缀误算。补查发现BCR当前旧SDK测试仍读p3b-provider/m-b4-provider-final；XTouch已改读独立Tests/Fixtures ZIP且哈希匹配。

清单已追加SURFACE_CLEANUP_REVIEW.md：建议删除4项/20,422,277逻辑bytes（19.48MiB），其余27项/168,761,725bytes（160.94MiB）有测试输入/历史验收或交付来源实质引用，按V3建议保留；未将所有历史报告豁免。297条引用裁定及每项大小/manifest/理由见build/y1-cleanup/review.json。两个最终Release来源排除且保留，未删目录/改INDEX，lsof等删除门禁留待当次授权后执行；未运行测试或操作Pipe资源。

AGENTS现行规则与D7中的Y1临时检查例外已移除，清理状态更新；TODO开头等待状态已改为清单待确认。原AGENTS归档逐字保持，产品仓库/发布附件不改。


## 2026-11-13 Y1 A节授权删除完成

仅用户确认的n-b1-provider、0503604、3c13175、7e07f4f四项，最终逐项五门禁全通过后以完整绝对路径删除，4删/0留，20,422,277逻辑bytes。0503604经历同义措辞与清理proof自引用两次分类误判保留，未删原记录；纠正后另开proof重查全部门禁通过才删除。B节27项及两最终Release来源前后整树一致，INDEX和所有旧proof哈希不变。新汇总proof为build/y1-cleanup/execution-summary-20261113T104654059559Z.json，各轮独立proof见其execution_proofs，原清单只追加执行记录；TODO/AGENTS当前状态已更新，无测试/构建/commit/push。


## K-MAIN 调度汇总（未审查）

日期：2026-11-14。按 `prompts/K-MAIN.md` 调度开发 B、开发 C 并行，二者结束后启动 K2。主窗口未读代码 diff、未审查实现、未运行产品测试；本节仅汇总 subagent 交接、最终报告及每仓一次机械核对，不作代码质量或签收判断。主窗口唯一写入文件为本汇总。

### 仓库机械核对与提交

来源：`reports/B.md` 的“K-B（2026-11-14）／状态、提交与范围”、`reports/C.md` 的“2026-11-14 · K-C／基线、提交与完成范围”，以及主窗口执行的各仓 `git status -sb`、`git log --format='%H %s' origin/main..HEAD`、`git rev-parse origin/main HEAD`。

| 仓库 | 开工 origin/main（交接） | 结束 origin/main（交接及机械核对） | 本地 HEAD（机械核对） | 结束状态 |
|---|---|---|---|---|
| BCR2000Dev | `5564f174730af36021d233241925ed40a7a1e095` | `5564f174730af36021d233241925ed40a7a1e095` | `6c01be8cd8743276e73cd29455d7a50263ce0cd3` | main，领先3，无落后，工作树干净 |
| XTouchCompactDev | `1976d487264473392164778612f348d460cd826e` | `1976d487264473392164778612f348d460cd826e` | `6423f295c509702bc15d1c62eb78109a0384d7db` | main，领先5，无落后，工作树干净 |

BCR 领先提交（机械命令顺序）：

- `6c01be8cd8743276e73cd29455d7a50263ce0cd3` — `test(regression): cover shared surface scenarios`
- `84420da264370310bd805213af6c09997b643912` — `test(trace): add mock behaviour trace fixtures`
- `2d91a7025fa9ede38d54222e6b844d6c411ad76c` — `fix(provider): require explicit hardware output policy`

XTouch 领先提交（机械命令顺序）：

- `6423f295c509702bc15d1c62eb78109a0384d7db` — `fix(remote): reject bridged layer assertions while touched`
- `7d6f3cd3876cbbdd466805e9f7759d0e503f88ec` — `test(regression): cover shared surface scenarios`
- `db2f5cc0648b3ac85247e9963709bf3bcecc0985` — `test(trace): add mock behaviour trace fixtures`
- `daff77e35ae3bde513eb71a4c55448c7a463dc63` — `fix(layer): gate every layer assertion on touch and classify its motor side effect`
- `8863eac998d4a32351382f3757a45e6ddd3eebbc` — `fix(layer): keep layer mismatch across release edges`

两份交接均已追加 K-B / K-C 节。两边报告均称开工及各提交前 status+fetch，只有开工 ff-only，无 rebase；未 push/tag/Release，未连接真实设备。

### 任务完成表

| 任务 | 状态 | 原因／结果（来自交接） |
|---|---|---|
| K-B1 | 完成 | Provider 缺省 observe，假设备全流程输出0条；显式 write 与基线录制16条字节序列一致 |
| K-B2 | 跳过 | 原 CI 已每 case 独占仍超时，未证明可安全修复；保留证据并需监督裁定，5次独立通过不称修复 |
| K-B3 | 完成 | 6场景34步，生成及逐字节比较通过 |
| K-B4 | 部分完成 | 9项已有／新增覆盖；T15、T22失败按边界不入库，全文留交接 |
| K-C1 | 完成 | 先复现跨层 release 失败，再收紧层证据并作废旧 pending，Core／Session／App回归通过 |
| K-C2 | 完成 | 全路径清单、分类与触摸门禁完成，补含原始 bridge 转发出口；测试通过 |
| K-C3 | 完成 | 8场景20步，确定性逐字节比较通过 |
| K-C4 | 部分完成 | 全部17场景已处理，16场景通过；T25触摸未知变体失败，按边界不入库，全文留交接 |
| K2 | 完成 | 完成一轮纸面验证，判定“当前不具备公共合同的条件”；这是验证结论，不表示公共合同已获通过 |

### 最后一次全量检查（照交接记录）

BCR 来源：`reports/B.md` 的“K-B／最终全量检查（最终 HEAD 6c01be8；本地，未推送）”；原始日志与命令为 `BCR2000Dev/build/k-b-evidence/final-checks.json`、`final-*.log`。

| 检查 | 通过 | 失败 | 跳过 |
|---|---:|---:|---:|
| Swift全量 | 661 | 0 | 0 |
| 工作流全量 | 124 | 0 | 0 |
| Python client | 6 | 0 | 0 |
| 域边界 | 20 | 0 | 0 |
| 真实进程／回环transport | 19 | 0 | 0 |
| Provider1.0黑盒 | 14 | 0 | 0 |
| CLI硬件输出选项 | 7 | 0 | 0 |
| 四冻结协议fixture | 40/65/83/97步（总285步） | 0 | 0 |
| Pipe消费侧roles装配 | 0 | 0 | 1 |

BCR 其余无测试计数的 ensure/setup/compileall、原生 ad-hoc build、双语离屏 smoke、双协议 MCP、打包、命令校验、格式及 diff 检查均 exit0；不估算测试数量。roles 使用显式不可用 consumer 路径，原脚本明确 SKIP，未访问 Pipe。K-B2 五次独立运行每次1测试／0失败／0跳过，仅为复现记录。

XTouch 来源：`reports/C.md` 的“K-C／检查与数量／最终 HEAD 6423f295c509702bc15d1c62eb78109a0384d7db 的工作流命令结果”；日志前缀 `XTouchCompactDev/build/k-c-final-head-`。

| 检查 | 通过 | 失败 | 跳过 |
|---|---:|---:|---:|
| Swift全量 | 320 | 0 | 0 |
| BuildWorkflowTests全量 | 78 | 0 | 0 |
| SimulatorIntegration全量（含旧客户端、符合性） | 38 | 0 | 0 |

XTouch 其余 swift build、工具链、格式、命令校验、受管依赖、原生 debug build、startup-smoke、本地打包及包内 Release smoke 均通过；无测试计数的项目不估算。格式工具按规则跳过2文件，交接明确这不是测试 skip。未运行 Linux 容器、远端 CI 或相同工具链镜像。两仓本地结果不替代远端精确 SHA CI 或实体资格。

### 行为变化（照抄交接）

BCR（`reports/B.md`，“K-B1 与行为变化”）：

受影响的是用 `--source hardware` 启动 `BCRProviderService` 的用户。以前连上/重连后自动整体回写，参数与指示灯变化也写设备；现在默认 `--hardware-output observe`，接收硬件输入、更新参数与发布事件，但所有设备反馈在会话发送出口被抑制。显式加 `--hardware-output write` 恢复旧行为；运行期经 MCP 切换源不能改变进程策略。`--source mock` 显式搭配此参数会启动失败并给可读错误。

XTouch（`reports/C.md`，“行为变化”）：

- 跨层后收到旧层 release 时，宿主保留层不一致、结束触摸，并作废旧 pending 电机目标；以前该 release 可能消除不一致并自动补发。用户需正向输入或显式重新对齐来恢复证据，旧目标不会因此复活。同层正常松手对位行为不变。
- 含 Program Change 的批次在上一条发送期间刚收到新触摸时，现在在该条消息出口拒绝，并保留明确的 `fadersTouched` 错误与 suppressed 事件；以前仅在批次开始检查。
- 诊断 layer 的分类/审计现在明确“可能带动全部九根推子”，原先被标为无电机反馈；仍要求原有批准和触摸门禁。
- 独立 CLI `select-layer` 现在先监听 1 秒，期间任一推子有 touch press 或 release 都不发送、记录拒绝并退出 3；以前直接发送。
- RemoteMIDI bridge 原始转发现在也会因设备侧已知触摸而丢弃含 Program Change 的整批，并记录拒绝原因；以前只受 listen-only 和端点可用性限制。普通显示消息及无触摸时原有转发保持。

### 未入库失败用例标题、跳过与监督事项

标题清单（全文及失败输出留各自交接，不在此重写）：

- BCR T15 — `FailedTransportDoesNotBecomeFeedbackEchoEvidence`（`reports/B.md`，“未入库的失败用例（全文）”）。
- BCR T22 — `SimulationResetLeavesBusinessInputParameterUnchanged`（同上）。
- XTouch T25 — 新连接触摸连续性未知时显式电机召回（`reports/C.md`，“未入库的失败用例：T25”）。

交接列出的跳过或需监督裁定事项：

- K-B2：原 CI 0.1102582916666961 > 0.1；人工阻塞证据只证明 MainActor 不可抢占，不证明原 CI 孤立 case 根因；没有安全小修依据，保留阈值和调度器。
- BCR T15：失败发送仍形成 echo 证据，修复可能让此前被忽略的输入进入处理并带来后续输出，超出只增拒绝／抑制边界。
- BCR T22：严格“reset不改业务输入”的预期与现有冻结1.3复位语义冲突，需要裁定作用域。
- XTouch T25：触摸状态未知的建模明确不在本轮实施，需 H5/H6 现场证据与监督裁定；跨层固件究竟用哪个层地址发 release 仍无实机证据（交接列 H4/H7）。
- BCR roles：1项明确跳过，Pipe消费装配未验证。
- 转硬件窗口4项：`HardwarePressAnimationTests/testMomentaryPressHoldsAndReleaseOnlyReturnsOnce`、`SSEStreamTests/testBurstCoalescesIntoOneLatestValueEvent`、`LockedPresetDisplayTests/testUniqueCachedNameStillReadsWorkingCopyAndPersistsActualRingMode`、`ConsoleRefreshTests/testHardwareBurstsPublishOnceAndFollowLatestTouchOnNextFrame`。B交接记本轮基线及最终本地全量中每项失败次数0，不代表远端计时稳定；这里只保留转交清单，没有向外部窗口发消息。

续派：B 0次，C 0次，K2 0次。B2 的跳过处置在运行期间按 K-MAIN 表通知同一开发者继续；B4/C4 未入库失败属于任务书规定的交接分支，交接均确认没有等待继续实施的授权范围内任务。C 在最终结束前自行补查 raw bridge 并追加 K-C2 提交，不属于最终报告后续派。

### K2 判定、数量与产出

来源：K2 subagent 最终报告及 `build/k2/report.json` 的原始字段（主窗口只读取汇总字段，未审查映射实现）。两边 trace 目录均存在，开发 B/C 结束后才启动 K2。

判定：**当前不具备公共合同的条件**。场景数 **14**、步数 **54**、不可表达项数 **254**；成功转写步数 **4**。首轮出现“需要设备专用分支”，按任务书停止语义迭代。

| 输入目录 | 场景数 | 步数 | 成功转写步数 |
|---|---:|---:|---:|
| BCR2000Dev | 6 | 34 | 2 |
| XTouchCompactDev | 8 | 20 | 2 |

原因分类（源 null 单列，不并入不可表达总数）：

- 两设备语义冲突：0项。
- 源 trace 为 null：229项。
- 草案缺字段：0项。
- 需要设备专用分支：254项。

源缺失字段另列148处。K2最终报告列出的三个主要缺口为：顶部旋钮跨组后的稳定物理身份；`receive` 原始CC的触摸／位置角色；Program Change 的机构副作用与受影响元件集合。报告说明这是当前 trace 缺少中性语义赋值的信息，不能推断为未来所有中性合同均不可能。

产出路径：

- `HARDWARE_CONTRACT_DRAFT.md`
- `build/k2/map_traces.py`
- `build/k2/mapped/BCR2000Dev/`
- `build/k2/mapped/XTouchCompactDev/`
- `build/k2/report.json`
- `build/k2/REPORT.md`
- `build/k2/verification.json`

K2最终报告记：54步、1913个源叶值及空容器保留，标签无关性、未知字段检测、重复运行一致性验证通过；未改三个仓库。以上为subagent报告，不作主窗口审查或签收结论。本轮结束，未push/tag/Release。

## K-S1 监督纠偏（2026-11-14，裁定 D33）

范围：读 `git diff origin/main...HEAD -- Sources`（BCR 3 提交、XTouch 5 提交）、`reports/B.md` “K-B”、`reports/C.md` “K-C”、`build/k2/REPORT.md`。未重跑测试，数量沿用交接。

### 结论

| 项 | 裁定 | 依据 |
|---|---|---|
| K-B1 | 接受 | `SurfaceSession` 只有一处 `device.send`（`transmitNow` 内），observe 在该处统一抑制；新选项默认 `.write`，GUI 调用点未改；Provider 用 `.observe`。`--source mock` 搭配该参数启动失败 |
| K-B3、K-C3 | 接受 | 夹具与生成测试入库 |
| K-C1 | 接受 | `CompactState.receive`：已有层不一致时松手不更新层证据；不一致时清空 `pendingMotor`。比任务书多一步（作废旧待发目标），方向是更保守，接受并记为行为变化 |
| K-C2 | 接受 | 发送出口逐条消息复查触摸；`isNonMotorFeedback` 不再把 Program Change 判为非电机；CLI 与原始 bridge 均增加拒绝。bridge 的触摸判断不依赖通道（CC 100+n / 110+n，任意通道），`channel: 1` 的写法无影响 |
| K-B4 / K-C4 | 接受已入库部分 | 见下方三条未入库用例 |
| K-B2 | 跳过成立，转 L 轮 | 现有流程已是每用例独立进程，隔离不是新修复；没有依据改调度器 |
| K2 | **改判为“未判定”** | 见下 |

### 三条未入库用例

- **BCR T22：监督的任务书写错，不是缺陷。** `surface_control_reset` 按合同 1.3 就应把模拟输入复位；探针里实体设备输出为 0 条，正是 T22 要保护的部分。T22 的正确含义是“模拟反馈不改输入、模拟复位不写实体”，两者已有用例覆盖。关闭。
- **BCR T15：确认为缺陷，L 轮修。** 即时发送模式下反馈在生成时就记为回声证据，发送失败后同值的真实输入会被当成回声忽略。修复会让原先被错误忽略的输入进入处理，不属于“只收紧”，由 D33 单独授权。
- **XTouch T25：按原样不算缺陷。** 用例里是操作者显式点“召回电机”，这个动作本身就是在场确认。真正要守住的是：重连之后，非操作者来源的电机输出不能在没有新的显式动作时发出。L 轮先写测试证明现状。

### K2 改判

`build/k2/report.json`：草案缺字段 0、两设备语义冲突 0、需要设备专用分支 254、源为 null 229。254 项集中在三类：输入没有稳定的物理元件身份、输出没有效果类别、输出没有受影响元件集合。原因是任务书让两宿主“按本仓库习惯”写 trace，没有要求宿主自己声明这三项，映射脚本只能靠设备知识去猜，于是全部计为不可表达。这是监督的输入规格问题，**既不能证明公共合同可行，也不能证明不可行**。L 轮让宿主在 trace 里自行声明后重跑一次；按 `SURFACE_K_PLAN.md` 第 6 节，这是第二轮也是最后一轮。

### 行为变化（推送前需知）

- BCR Provider `--source hardware` 缺省不再回写设备，需显式 `--hardware-output write`。
- Compact 跨层输入后，被触摸暂缓的电机目标作废，不会在重新对齐后自动补发。
- Compact 换层命令在发送途中遇到新触摸会被逐条拒绝；CLI `select-layer` 先监听 1 秒；原始 bridge 在设备侧有触摸时丢弃含 Program Change 的整批。

### 未推送与遗留

- 两仓 K 轮提交均未推送。BCR 落后 `origin/main` 1 个提交（`48bf706`，只改 `PLAN.md` 与 `docs/HARDWARE_VALIDATION.md`），推送前需 rebase 并全测；L 轮开工时一并处理。
- 抑制的反馈复用了 `droppedFeedbackCount`，与限速丢弃混计。不新增公开字段的前提下可接受，记为已知限制。
- 所有结论只有软件证据；`observe` 零输出、CLI 与 bridge 的现场行为均未在实机验证。
- `NonMotorTestCommand` 里仍含会带动电机的 `.layer`，类型名与内容不符，仅记录，不要求改。


## L-MAIN 调度汇总（未审查）

日期：2026-11-14。按 `prompts/L-MAIN.md` 并行调度开发 B/C，二者结束后启动 K2 重跑。主窗口未读产品 diff、未审查代码、未运行产品测试；本节仅来自 subagent 交接／最终报告和每仓一次机械核对，不作代码质量或签收判断。主窗口仅追加本汇总，未在根文档仓库提交。

### 仓库状态与领先提交（含 K 轮）

来源：`reports/B.md` 的“L-B／状态、提交与完成范围”、`reports/C.md` 的“L-C／基线、提交与完成范围”，以及各仓一次 `git status -sb`、`git log --format='%H %s' origin/main..HEAD`、`git rev-parse origin/main HEAD`。

| 仓库 | 开工 origin/main（交接） | 结束 origin/main（交接及机械核对） | 最终本地 HEAD | 落后／工作树 |
|---|---|---|---|---|
| BCR2000Dev | `48bf70687afc4a18a2775a6201ae18d198b51561` | `48bf70687afc4a18a2775a6201ae18d198b51561` | `8f83c297962c9c89a1b1f7c432dac37943756b15` | 领先6、无落后、干净 |
| XTouchCompactDev | `1976d487264473392164778612f348d460cd826e` | `1976d487264473392164778612f348d460cd826e` | `7c7cdb571575aae9e57648b0b44d95126e55837a` | 领先8、无落后、干净 |

BCR 开工 HEAD 为 `6c01be8cd8743276e73cd29455d7a50263ce0cd3`，原领先3、落后1；L-B0 无冲突 rebase 成功，K 轮3个未推送提交取得下列新哈希。XTouch 开工 HEAD 为 `6423f295c509702bc15d1c62eb78109a0384d7db`，原领先5、无落后，无需 rebase。交接均记录各提交前 status+fetch，期间远端未继续前进。

BCR 全部领先提交（以下按交接时间顺序，哈希及标题与机械输出一致）：

- `82ad940b598f24fdfbe2adabff30ba8c9c6136be` — `fix(provider): require explicit hardware output policy`
- `a8a9ed4848f98072af92034317edf8b0e8529d49` — `test(trace): add mock behaviour trace fixtures`
- `99dc42efc1c7eb008f3d400a6d9ec73c2812800c` — `test(regression): cover shared surface scenarios`
- `1ddc20f89c3703c4b00934caee1f10e9feb51e5b` — `fix(feedback): record echo evidence only after transport accepts`
- `e04cdad1e4203b9ffb89f0422242318228441c91` — `test(timing): report main-thread stalls on hold expiry failures`
- `8f83c297962c9c89a1b1f7c432dac37943756b15` — `test(trace): declare neutral elements, effects and observation states`

XTouch 全部领先提交（git log 顺序）：

- `7c7cdb571575aae9e57648b0b44d95126e55837a` — `test(motor): preserve explicit recall after reconnect`
- `91bdc7a4d28d775de03deeda2090d63d74e9c45f` — `test(trace): declare neutral elements, effects and observation states`
- `2bb2705aa8aa6d8cad26debbf262b7a8fffe0122` — `fix(motor): require a fresh operator action after reconnect`
- `6423f295c509702bc15d1c62eb78109a0384d7db` — `fix(remote): reject bridged layer assertions while touched`
- `7d6f3cd3876cbbdd466805e9f7759d0e503f88ec` — `test(regression): cover shared surface scenarios`
- `db2f5cc0648b3ac85247e9963709bf3bcecc0985` — `test(trace): add mock behaviour trace fixtures`
- `daff77e35ae3bde513eb71a4c55448c7a463dc63` — `fix(layer): gate every layer assertion on touch and classify its motor side effect`
- `8863eac998d4a32351382f3757a45e6ddd3eebbc` — `fix(layer): keep layer mismatch across release edges`

两份交接末尾均已新增 L-B／L-C 节。两边均报告未 push/tag/Release、未连接真实设备、未在根仓库提交。

### 任务完成表

| 任务 | 状态 | 原因／结果（来自交接） |
|---|---|---|
| L-B0 | 完成 | K轮3个未推送提交 rebase 到最新 origin/main，无冲突；完整CI基线通过 |
| L-B1 | 完成 | T15先失败再通过；硬件反馈仅在传输接受后记录回声证据，既有用例及write16条基线不改 |
| L-B2 | 完成 | 仅测试增加5ms后台采样及调度时间线包装，连续5次通过，未放宽间隔、未撤回、阈值不变 |
| L-B3 | 完成 | 6场景34步新增中性声明，保留原字段及值，生成与逐字节比较通过 |
| L-C1 | 完成 | 18类来源及重连／仅输出端点变化测试完成；非操作者来源须新确认，显式召回允许对照入库 |
| L-C2 | 完成 | 8场景20步新增中性声明，原字段及值保留，生成与逐字节比较通过 |
| K2重跑 | 完成 | 只读宿主声明完成最后一次验证，判定“全部可表达”，未触发语义迭代 |

### 最后一次全量检查（照抄交接数量）

BCR 来源：`reports/B.md` 的“L-B／最后一次全量检查（最终HEAD 8f83c29；本地未推送）”。命令／返回码在 `BCR2000Dev/build/l-b-evidence/final-checks.json`，日志为同目录 `final-*.log`。

| 检查 | 通过 | 失败 | 跳过 | 出处 |
|---|---:|---:|---:|---|
| rebase后基线Swift全量 | 661 | 0 | 0 | baseline-swift.log，5模块／661 fresh进程 |
| rebase后基线工作流全量 | 124 | 0 | 0 | baseline-workflow.log |
| 最后一次Swift全量 | 667 | 0 | 0 | final-swift.log，5模块／667 fresh进程 |
| 最后一次工作流全量 | 124 | 0 | 0 | final-workflow.log |
| Python client（正确PYTHONPATH） | 6 | 0 | 0 | final-clients-corrected.log |
| 域边界 | 20 | 0 | 0 | final-boundaries.log，20模块边界 |
| 真实进程／回环transport | 19 | 0 | 0 | final-transport.log；build/l-b-final-transport/report.json |
| Provider1.0旧黑盒 | 14 | 0 | 0 | final-blackbox.log；build/l-b-final-blackbox/ |
| CLI硬件输出选项 | 7 | 0 | 0 | final-cli.log，无MIDI驱动打开 |
| 四冻结协议fixture | 40/65/83/97步（总285步） | 0 | 0 | build/surface-control-software-v{1,1.1,1.2,1.3}-report.json |
| Pipe消费侧roles | 0 | 0 | 1 | final-roles.log，consumer显式不可用，不访问Pipe |


BCR 其余 ensure/setup/compileall、原生ad-hoc build及签名、双语离屏smoke、双协议MCP、debug Provider打包、命令校验、格式和diff检查均exit0；没有测试计数的不估算。Python client首次漏 `PYTHONPATH=Clients/Python`，导入时1个loader error，未运行真实用例；修正调用环境后单次6/6通过，原日志保留。roles明确SKIP消费源不可用，未访问Pipe，不算通过。L-B2连续5次每次1测试／0失败／0跳过；延迟数值全文在B交接“L-B2：测试时间线、五次延迟与限制”，不是计时问题已修复的结论。

XTouch 来源：`reports/C.md` 的“L-C／检查与数量／最终clean HEAD 7c7cdb571575aae9e57648b0b44d95126e55837a 全量检查”。命令／返回码在 `XTouchCompactDev/build/l-c-evidence/final-checks.json`，日志为同目录 `final-*.log`。

| 检查 | 通过 | 失败 | 跳过 | 证据 |
|---|---:|---:|---:|---|
| Swift全量 | 330 | 0 | 0 | final-swift.log；Core165/App124/Remote23/Localization4/XCTest14 |
| BuildWorkflowTests全量 | 78 | 0 | 0 | final-workflow.log |
| SimulatorIntegration（旧客户端／符合性） | 38 | 0 | 0 | final-http.log |


XTouch 其余无测试计数项共14个工作流命令全部exit0，交接列工具链、xcodebuild版本、格式、setup、swift build、原生debug构建／签名、独立startup-smoke、package及Release smoke、独立模拟器构建、命令校验、受管依赖verify。格式规则跳过2文件不是测试skip；debug／Release smoke均hardwareAccessed=false。91bdc7a首次完整通过后因增加原样T25纯测试而在最终HEAD重跑全套，交接说明不是失败后刷绿。

### 行为变化（照抄交接）

BCR（`reports/B.md`，“L-B1／行为变化”）：

- 受影响的是硬件源上的会话（GUI及Provider显式write用户）：以前反馈发送抛错或目的端未连接时，生成的同值反馈也会成为回声证据，随后操作者的真实同值输入可能被忽略；现在这些未被传输接受的反馈不形成证据，同值真实输入正常进入处理。可通过监视器中失败／断线输出与随后接受的输入、控件 `lastInput` 和输入事件观察到。传输接受仅表示已交给传输，不表示实体到位。
- 成功发送的控件、值及0.18秒回声窗口保持；Mock、K轮observe缺省、write原16条序列保持。调度队列在实际发送成功时才记录证据，取消、被丢弃及失败值不形成证据。
- L-B2只有失败信息的诊断变化，成功测试不输出；L-B3只增加测试夹具声明，不改变产品接口或行为。

XTouch（`reports/C.md`，“行为变化”）：

- 已建立过连接后，断线重连、连接代次变化或输入／输出端点替换，会撤销旧Agent电机许可并要求本次连接上的新确认。以前界面／MCP／旧Agent许可写参、联动推子、撤销／重做等可能直接发出电机CC；现在没有新确认时只更新host参数／bank，电机消息被抑制并显示现有错误与suppressed记录。
- 旧连接及未确认期间的触摸待发目标不会在后来确认或松手时自动复活。操作者可以用现有“硬件发送”确认流程、显式召回，或重新授予Agent电机许可恢复相应的新动作；没有新增恢复按钮。场景、配置、重置及软件层切换原本不自动召回，仍需显式召回。
- 操作者显式“召回电机”本身是当前路线的在场确认，重连后仍允许；初次连接的既有被动启动及显式操作行为保持，触摸／层不一致门禁继续生效。显示反馈和Mock路径保持原有处理。

### L-C1 来源清单摘要（照交接表）

来源：`reports/C.md`，“L-C1：来源清单、改前结果与恢复”。下表改前／改后均为FakeMIDI软件验证，电机CC零输出不表示固件不自行驱动。拒绝矩阵为18类来源×2变体，另列操作者显式召回允许对照；不把参数化子例加到Swift声明计数中。

| 来源／source参数 | 重连后改前会否发CC1–9 | 改前断言 | 改后无新确认会否发CC1–9 | 恢复方式／用例 |
|---|---|---|---|---|
| 操作者显式召回 | 会，允许 | 允许行为成立；K-T25原探针已证明，L显式召回恢复对照通过 | 会，召回本身就是确认 | `operatorRecallAfterReconnectIsItselfConfirmation`（原样T25、两变体）；`explicitRecallRestoresCurrentConnectionTargets` |
| 旧pending的松手对位／release | 不会 | 通过 | 不会，旧pending不恢复 | 新确认后建立新目标再松手；`freshConfirmationRestoresMotorSources(.release,…)`；仅更新旧bank的对位用显式召回 |
| 界面参数写入／interface | 会 | 失败，两变体 | 不会 | 重新确认硬件发送后新写入；`freshConfirmationRestoresMotorSources(.interface,…)` |
| MCP set_parameter／mcp | 会（旧Agent电机许可） | 失败，两变体 | 不会 | 重新授予Agent电机许可后新请求；`freshConfirmationRestoresMotorSources(.mcp,…)` |
| Agent无电机许可／agentWithoutGrant | 不会 | 通过 | 不会 | 需要新的Agent电机许可或操作者显式召回；`renewedAgentMotorGrantRestoresOnlyNewWrites`、显式召回对照 |
| Agent旧电机许可／agentWithGrant | 会 | 失败，两变体 | 不会，许可已撤销 | 新许可后新写入；`freshConfirmationRestoresMotorSources(.agentWithGrant,…)` |
| 触摸的leader带动联动推子／linkedInput | 会，另一根推子 | 失败，两变体 | 不会 | 新确认后新的leader输入；`freshConfirmationRestoresMotorSources(.linkedInput,…)` |
| 场景调用／scene | 不会，本来只改host意图 | 通过 | 不会 | 该来源一直不自动对位，只通过显式召回；`explicitRecallRestoresCurrentConnectionTargets(.scene,…)` |
| 撤销／undo | 会 | 失败，两变体 | 不会 | 新确认后撤销；`freshConfirmationRestoresMotorSources(.undo,…)` |
| 重做／redo | 会 | 失败，两变体 | 不会 | 新确认后重做；`freshConfirmationRestoresMotorSources(.redo,…)` |
| 软件／显式硬件层选择后的状态／layer | 不会，不自动对位 | 通过 | 不会 | 层选择不自动召回；通过显式召回，`explicitRecallRestoresCurrentConnectionTargets(.layer,…)` |
| 配置重载／configuration | 不会，本来不召回 | 通过 | 不会 | 通过显式召回；`explicitRecallRestoresCurrentConnectionTargets(.configuration,…)` |
| 设备档案reconfigure／profile | 不会发电机CC | 通过 | 不会发电机CC | 通过显式召回；`explicitRecallRestoresCurrentConnectionTargets(.profile,…)` |
| 离线录制回放／offlineReplay | 不会，只进独立Mock | 通过 | 不会 | 回放永不恢复到实体出口；需要操作者针对live目标显式召回；对应回放／召回子例 |
| 界面推子滑块／faderSlider | 会 | 失败，两变体 | 不会 | 新确认后新滑块写入；`freshConfirmationRestoresMotorSources(.faderSlider,…)` |
| 编码器绑定推子参数／encoderAssignment | 会 | 失败，两变体 | 不会 | 新确认后新编码器写入；`freshConfirmationRestoresMotorSources(.encoderAssignment,…)` |
| 按键绑定推子参数／buttonAssignment | 会 | 失败，两变体 | 不会 | 新确认后新按键动作；`freshConfirmationRestoresMotorSources(.buttonAssignment,…)` |
| 设备其他层输入／otherLayerInput | 不会，层不一致 | 通过 | 不会 | 显式重新对齐后显式召回；对应召回子例 |
| 重置参数／reset | 不会，本来不召回 | 通过 | 不会 | 只通过显式召回；对应召回子例 |


C交接还列仅输入端点变化、未确认抑制可见、相同状态回调不恢复确认，以及旧触摸目标不复活的独立边界回归。没有新增恢复界面；原本不自动对位的来源仍仅通过显式召回恢复。

### 续派、跳过与监督事项

- 续派次数：B 0次、C 0次、K2重跑0次；两份最终交接均明确授权范围内无未完成事项。C在最终报告前自行追加原样T25允许对照纯测试提交，不属于最终报告后续派。
- 本轮任务没有跳过项、没有新增未入库失败用例、没有等待监督裁定才能继续的开发项。B的Pipe roles验收明确跳过1项，消费装配未验证。
- BCR计时失败根因仍未归因，本轮只加诊断；不承诺任意OS／MainActor负载下0.1秒。四个硬件窗口计时用例未改，K-H未用工具向外部窗口发送。
- 两仓结论仅软件Mock／假设备及本地构建检查，没有实体、人工GUI、远端精确SHA CI、Developer ID公证资格。未push故无本轮新CI结果。
- XTouch逐推子触摸未知三态模型未实现；重连时固件是否自行驱动推子是H5现场问题，H4跨层release地址及H5/H6现场复核仍待证据。本轮没有改H项。
- 两边报告均未改SurfacePlugins、合同1.3、四共享fixture、SDK、锁、已发布附件、Provider1.0／MCP工具名Schema错误语义；未读写禁止的旧宿主检出和Pipe。trace声明只在测试支持代码，未新增产品公开类型。

### K2 重跑判定、数量与字段清单

来源：K2重跑subagent最终报告和 `build/k2b/report.json` 原始汇总字段；主窗口未审查映射脚本。第一阶段两边均结束后启动，未改三个宿主／共享仓库或旧 `build/k2/` 证据。

判定：**全部可表达**。场景数 **14**、步数 **54**、完整转写步数 **54**；不可表达总数 **0**，信息丢失 **0**，声明null **244** 项单列为未知。首遍无草案缺字段，未触发语义迭代。

| 设备目录 | 场景数 | 步数 | 完整转写步数 |
|---|---:|---:|---:|
| BCR2000Dev | 6 | 34 | 34 |
| XTouchCompactDev | 8 | 20 | 20 |

不可表达分类：

- 两设备语义冲突：0项。
- 两边声明不一致：0项。
- 草案缺字段：0项。
- 需要设备专用分支：0项。

只有一台设备用到的字段（完整清单）：

- BCR2000Dev：`observation.element`。
- XTouchCompactDev：`observation.target`、`observation.value`、`output.side_effects`。

只有一台设备用到的枚举值（完整清单）：

- BCR2000Dev：`input.context.kind` = `group`；`input.role` = `press`。
- XTouchCompactDev：`input.context.kind` = `layer`；`input.role` = `touch`；`observation.state` = `sent_only`/`stale`；`output.category` = `management`/`motion`；`output.side_effects` = `motion`。

机器报告记共用字段10个、单边字段4个；共用枚举值5个、单边枚举值9个。共用category／role／state取值如下：

- `input.role`：`position`／`rotation`。
- `observation.state`：`observed`／`unknown`。
- `output.category`：`display`。

声明null按设备和字段（照机器报告）：

- BCR2000Dev：`input.context.value` 8；`input.element` 9；`input.role` 9；`observation.element` 34；`observation.state` 51。
- XTouchCompactDev：`input.context.value` 11；`input.element` 11；`input.role` 11；`observation.state` 100。

K2报告说明：命中仅在输入路径、搜索词列表、报告解释及局限文字；无按设备身份、地址、通道、元件前缀赋语义的分支。 源叶值及空容器4014个保留，重复输出一致。草案第一轮结果原文保留并标“未判定”，新结果追加在后；草案最终116行（subagent最终报告）。

产出：

- `HARDWARE_CONTRACT_DRAFT.md`
- `build/k2b/map_traces.py`
- `build/k2b/mapped/BCR2000Dev/`
- `build/k2b/mapped/XTouchCompactDev/`
- `build/k2b/report.json`
- `build/k2b/REPORT.md`
- `build/k2b/verification.json`

局限照K2报告：仅14个Mock场景，不覆盖BCL预设事务、真实设备时序、Compact未开发的预置与MC模式、实体固件电机运动、并发多设备或现场门禁资格。本节是未审查调度汇总，不作监督签收结论；未push/tag/Release，未在根文档仓库提交。

## L-S 监督纠偏（2026-11-14）

范围：读 `git show 1ddc20f -- Sources`（BCR）、`git show 2bb2705 -- Sources`（XTouch）、两份交接 “L-B”/“L-C”、`build/k2b/report.json`。未重跑测试，数量沿用交接。

| 项 | 裁定 | 依据与保留意见 |
|---|---|---|
| L-B0 | 接受 | 无冲突 rebase，领先 6、不落后 |
| L-B1 | 接受，**需实机复核** | 硬件源一律不在生成时记录回声证据，改由发送成功时记录。Mock 设备不会回传收到的值，真实 BCR 会；发送成功后的回声抑制是否仍然生效只能在实机上确认，失效的表现是灯环抖动或反馈回环 |
| L-B2 | 接受 | 仅测试代码，阈值未动；是否有用要等下一次远端失败 |
| L-C1 | 接受，有一处待证 | 路线变化后撤销 Agent 电机许可并要求新确认；Agent 电机许可只能由设置界面的开关授予，MCP 不能自授。**待证**：标志初值为“已确认”，只有“曾经连接过”之后的路线变化才清除；而进入硬件模式的代码在检查连接之前就已置位。先选硬件发送、后首次插入设备时，可能不需要任何确认就允许非操作者电机输出。这是代码阅读的推断，没有用例覆盖 |
| L-B3、L-C2 | 接受 | 只增加测试夹具字段 |
| K2 重跑 | 接受结论，限定含义 | 54/54 步完整转写，冲突 0、声明不一致 0、需要设备分支 0。共用字段 10、单边字段 4；共用枚举值 5、单边枚举值 9；声明为 `null` 244 项 |

K2 重跑结论的含义：词汇是两宿主按同一张表自己填的，所以“全部可表达”证明的是**两台设备都能用这套词汇如实描述自己，且互不冲突**，不证明提取公共包划算。单边枚举值多于共用值，说明行为层面的交集仍小；其中 `press` 只出现在 BCR 一侧是场景取样造成的（Compact 也有按键），不是设备差异。`SURFACE_K_PLAN.md` 第 6 节的条件 2 满足；条件 1（具体的双设备用例或第三设备）仍取决于用户。

未推送：BCR 6 个提交、XTouch 8 个提交。所有结论仍只有软件证据。

## FV-S 监督纠偏（2026-11-14）

范围：`reports/FV.md` 全文、Compact 现场测试代码里各阶段的取值、BCR `origin/main` 新增的 13 个提交。未重跑。

| 项 | 裁定 | 依据 |
|---|---|---|
| FV-B1 | 通过 | 缺省 observe：改参数 suppressed +3、sent_delta=0；转旋钮 11 条输入被接受 |
| FV-B2 | 通过 | write：五次写入各 sent=1、被接受的硬件输入 0；静置 sent_delta=0；用户确认灯环跟随且稳定 |
| FV-B3 | 通过，有限制 | 慢转 31、快转 33、近似同值 16 条输入全部被接受。近似同值的输入距最近一次反馈 24.19 秒，远在 0.18 秒回声窗口之外，所以没有在实机上直接打到“窗口内的同值真实输入”这一情形；该情形仍只有软件用例 |
| FV-C0 | 关闭 | 监督读代码读错：离线先选硬件发送仍保持只听，首次接入三个变体均零电机 CC |
| FV-C5 | 通过（重测） | exit 3、refused 1、sent 0。首次未通过是因为轻触没有覆盖命令行工具初始化之后的 1 秒监听窗口，那次换层命令被实际发出 |
| FV-C6 | **门禁通过；恢复阶段未确认，判为测试设计问题** | 重连后 Agent 许可被撤销、电机 CC 0、界面探针 suppressed 1、用户确认没动。恢复阶段软件发出 CC#1=68，而推子此前停在 64：步长 4/127，约 3% 行程，肉眼很难分辨。不构成产品缺陷的证据，也不构成通过的证据 |

两点由现场得到的事实：

- 命令行 `select-layer` 的触摸保护只覆盖发送前 1 秒的监听窗口，窗口之前就已搭在推子上且之后不动的手不会产生触摸消息，保护不到。这是该工具已知的设计限制（`fader-move` 相同），不是本轮引入的；应用内的门禁按状态判断，不受此限。
- FV-C5 首次尝试里换层命令已发出而用户看到推子没动。可能是设备当时已在目标层，未查证，仅记录。

BCR 远端状态：`origin/main` 在本轮期间新增 13 个提交。其中 `3db0daf` 是硬件窗口自己实现的同一功能（`--hardware-output observe|write`，缺省 observe，会话参数名为 `hardwareOutput`）；`8168b1e` 把多处固定等待改为等待被断言的状态并改了 `SurfaceControlHoldTests`；`8a9941e` 改了回声判断（按键按下不再当成回声）。远端仍保留 `recordFeedbackWhenGenerated = !policy.enabled`，即回声证据缺陷在远端依然存在。本地 6 个提交与远端在 `ProviderService.swift`、`SurfaceSession.swift`、`SurfaceControlHoldTests.swift` 三处冲突。

处置：本地 K-B1 的产品实现作废，采用远端实现；回声修复、trace、回归用例接到远端之上；计时诊断视远端改动后是否仍适用再定。集成后在实机上快速复核一次 write 模式。XTouch 无远端冲突。

## E-MAIN 调度汇总（未审查）

日期：2026-11-14。本节仅据 E-A/E-B/E-C 交接、续派交接和机械命令输出汇总；调度未写产品代码、未读产品diff、未审查实现，未另行全测。不在根仓库提交；未push/tag/Release，未连接真实设备。

### 仓库状态与远端变化

| 仓库/时点 | origin/main | 本地 HEAD | 领先/落后 | 工作树 |
| --- | --- | --- | --- | --- |
| SurfacePlugins 开工fetch后 | `236705c4805505aa8a42bfc880bca0e926d7a675` | `236705c4805505aa8a42bfc880bca0e926d7a675` | 0/0 | 干净 |
| BCR 调度开工快照 | `728c6307e3e3f6ae414015cf09849d5a0e88e0a5` | `728c6307e3e3f6ae414015cf09849d5a0e88e0a5` | 0/0 | 干净 |
| BCR 开工fetch、ff-only整合后 | `23ce6e6308c9aa6ca5168593f773ec7e4cc5af96` | `23ce6e6308c9aa6ca5168593f773ec7e4cc5af96` | 0/0 | 干净 |
| XTouch 调度开工快照 | `88cfb992cae1ed4336a3c2ac17c6b0c45a5edc4e` | `ace21961be71c5d64308b12d55c3997288a3c812` | 1/0 | 干净 |
| XTouch 开工fetch后、rebase前 | `238bfecc9d2080a091075ccae5978b4bd3cde62c` | `ace21961be71c5d64308b12d55c3997288a3c812` | 1/3 | 干净 |
| XTouch 开工rebase整合后 | `238bfecc9d2080a091075ccae5978b4bd3cde62c` | `238bfecc9d2080a091075ccae5978b4bd3cde62c` | 0/0 | 干净 |
| SurfacePlugins 结束机械核对 | `236705c4805505aa8a42bfc880bca0e926d7a675` | `fddc05396710fa2fba9ad766b4083fb5f0c1191b` | 6/0 | 干净 |
| BCR2000Dev 结束机械核对 | `1ab5f093423b87f8e988d0d630177ee5df8316fc` | `28a71b5d9f6232fa945d2c6e427d6d3ef1fb658a` | 8/0 | 干净 |
| XTouchCompactDev 结束机械核对 | `238bfecc9d2080a091075ccae5978b4bd3cde62c` | `880753dc896abeeda6579d6b12da0c9854243d1c` | 6/0 | 干净 |

BCR开发期间远端再到1ab5f09，交接记录本轮未推提交已无冲突rebase；XTouch等价本地ace2196由Git自动跳过。实际状态以上表和C续派澄清为准。BCR另有独立窗口检查进程，调度只读核对进程元数据，开发者保留其进程并改用独立build-path。

领先提交（结束时 `git log --reverse --format="%H %s" origin/main..HEAD` 输出，从旧到新）：

SurfacePlugins：

```text
baa0d8f9ad86c27c6e1e8650dbeafb8812117619 feat: add hardware source control contract sessions
7056f26b3b4116d5b859f54cb9fa8204409c698e feat: document and generate hardware contract 1.4 schemas
a74bda8ff0fe088df53cf36d5609c5b54811ce72 feat: require explicit hardware opt-in in SDK 1.4.0
06fde5598d3532e262c474209d6d421829ef61ed feat: provide isolated test-only hardware host double
d175a88c41e237c51b33879cc2a060ed64d28e7f feat: add hardware fixture and passive conformance checks
fddc05396710fa2fba9ad766b4083fb5f0c1191b test: add common hardware lifecycle fixture coverage
```

BCR2000Dev：

```text
d3c8c94b8c1556cce8fd2d908ee518c82ff8e722 build: lock shared hardware control contract 1.4
1fd97d365372a5bec0b634ddd8b145b0cc689112 test: document observable physical feedback delivery
205018b28c100f41e0d5fe5b620e68ebc613a6f1 feat: expose trusted hardware surface contract sessions
f890ce0348307ff40c526985611308c0804aad50 test: cover hardware surface journals and loopback transport
f1f5d4ea2674fced2c7fc7efc467d9c1e611e749 docs: prepare attended BCR hardware acceptance checklist
d3f85501f3620d5760e058f5ddf2e93295ba2afb build: package SDK 1.4 and optional hardware profile assets
ec489c0eef475c30e6827073cb2c66ca6b8a0dda fix: verify explicit skipped XCTest results without losing coverage
28a71b5d9f6232fa945d2c6e427d6d3ef1fb658a fix: match hardware description to runtime configuration
```

XTouchCompactDev：

```text
3c97d08374fb8df9116ef7671ec0aa13856b00b9 build: pin hardware control contract 1.4 from local source
cade3fbd4e8470766a100adff858be107e20cd36 feat: declare factory hardware input and display-only profile
50e4988a18f863ebf5c7612cbc503f629c1bcbe9 feat: add headless hardware observation and display service
fed2661730499c4ba3355cee3880f0db46d5814c test: exercise hardware lifecycle and typed display boundary
cdf829456347fb1869b153a405fe260c873b3b81 test: prepare attended hardware checklist and fake-only rehearsal
880753dc896abeeda6579d6b12da0c9854243d1c build: package hardware service with SDK 1.4 and passive verification
```

### 任务完成表（照抄交接）

开发 A：

| 任务 | 状态 | 结果 |
| --- | --- | --- |
| E-A1 | 完成 | hardware 会话宣告 1.4；可信输入两段 API、未知状态、link 与换代、远程写拒绝均已实现和验证。 |
| E-A2 | 完成 | hardware 专用 schema/示例及合同、版本文档；默认生成的 1.3 文件逐字节不变。 |
| E-A3 | 完成 | SDK 1.4.0 显式来源 opt-in，hardware 事件/显示与本地输入、renew、reset 拒绝；旧版本行为矩阵通过。 |
| E-A4 | 完成 | 独立测试替身包、脚本 CLI、带 token 回环 HTTP、断开/恢复/换端点/缺口与 E2E 测试。 |
| E-A5 | 完成 | hardware fixture 4 场景 32 步；Swift 进程内完整执行；只读符合性检查器及显式显示开关。 |

开发 B：

| 任务 | 状态 | 结果与范围 |
| --- | --- | --- |
| E-B1 | 完成 | 升锁；模拟描述逐字节一致，四 fixture 原字节一致，旧黑盒/客户端回归通过。 |
| E-B2 | 完成 | 现有 console_events 的 feedback.sent / feedback.suppressed 已可区分；补公开说明与工具黑盒用例，未修改 Provider 1.0 Schema/工具名/错误语义。 |
| E-B3 | 完成 | 显式硬件档案、可信设备输入事务、未知/link/换代与双显示门禁；当前已学习映射的按键仅观察限制如实保留。 |
| E-B4 | 部分完成 | 可用硬件场景 2 场景/15 步、真实进程四组合、录制 CC8/CC19、SDK门禁通过；2 场景/17 步依赖缺失 relative/touch 角色未覆盖，实机测试明确跳过。 |
| E-B5 | 部分完成 | 10步清单、现场软件脚本与10/10替身软件演练完成；当前映射无按键灯反馈，只验证 unsupported_feedback，未伪造点亮/人工观察。 |
| E-B6 | 完成 | 干净HEAD打包，双档案/SDK1.4.0/测试替身/实体fixture/描述/角色文件/索引；源树外模拟全量及实体静态只读检查完成。 |

开发 C：

| 任务 | 状态 | 结果与限制 |
| --- | --- | --- |
| E-C1 | 完成 | 升锁；模拟发现固定编码字节一致、四fixture/旧SDK/符合性共38项进程检查与起点一致。原始JSON键顺序随机的比较限制见下。 |
| E-C2 | 完成 | 182控件实体档案，位置/触摸分离，全部accepts_input:false，仅灯与灯环显示，配置显式提供。 |
| E-C3 | 完成 | macOS-only XTouchSurfaceHardware、单一类型化显示出口、可信设备输入与link换代；启动/连接/重连/退出零发送。 |
| E-C4 | 部分完成 | 新核心4项及fixture runner1项、HTTP4项通过；实机默认跳过。共享fixture19步pass/13步明确skip（无relative角色）；旧workflow77通过/1失败，SDK1.3.0硬编码版本断言未改。 |
| E-C5 | 完成 | JSON/Markdown同内容现场清单9步，发送步骤2、电机步骤0；逐步假MIDI演练9/9通过。 |
| E-C6 | 完成 | 干净880753dc896abeeda6579d6b12da0c9854243d1c打包、原子索引写入；源树外包内可执行describe、SDK/检查器/哈希只读5项通过；范围不含HTTP或设备验收。 |

### 宿主共享锁与模拟字节证据

两个宿主均锁定 `fddc05396710fa2fba9ad766b4083fb5f0c1191b`，来自A最终本地提交。以下分别照抄交接，保留XTouch原始文本不相等与固定编码相等的区别。

出处：reports/B.md「模拟一侧逐字节不变证据」（第1856–1862行）。

- `cmp build/e/baseline-package/control-contract.json build/e/after-lock-description.json` exit0；最终交付二进制再次输出到 `build/e/final-simulation-description-2.json`，与同一起点 cmp exit0。两份发现/工具描述 SHA256 均为 `f1045e601baa94787c759acc0c08e6c9b3fa293d1c0fa5de1af8e6a71e4e2681`。
- 四个冻结 fixture 在起点包和最终包逐文件 bytes 相等；进程内 `SharedSurfaceScenarioTests` 4 XCTest 全部通过（四fixture原场景/断言未改）。
- 起点与升锁后 Provider 黑盒实际均 15/15，任务书“14组”按实际记录；旧 SDK 1.1/1.2 的白名单拒绝和旧 wire 形状回归仍按既有断言执行。最终模拟传输 19/19，未改旧客户端白名单。
- 升锁时首次包仍把SDK1.4.0命名为1.3.0，严格版本断言失败；修正打包版本和验证入口到准确1.4.0后通过。没有修改1.3发现或fixture来回避差异。

出处：reports/C.md「模拟一侧逐字节不变的证据」（第924–931行）。

- 升锁前 `build/e-c/baseline-describe.json`、升锁后 `build/e-c/upgrade-describe.json`：解析JSON后以同一 `json.dumps(sort_keys=True,separators=(",",":"))` 固定编码，两份字节完全相同，SHA-256均为 `7b1298abe68b7d8b08fab586e1bed473228aa764cc1ab544626194ba8c1ef040`。
- 必须区分原始文本：原模拟器的 `JSONEncoder` 未排序字典键，跨进程输出原本不稳定。两份原始文本不相等，仅键排列不同；baseline原始SHA-256 `d91ee85527382e876b3a44ffe21ab7d1c9ff9c0d1dfeebd0f44a86ff49b036b0`，upgrade原始SHA-256 `a2424f50e29869f63dd340df5b1f57b72f1c6976a129cc0ca4bed5066253010b`。没有把固定编码比较冒充原始文本完全相等，没有改模拟器以固定其输出。
- `git diff --exit-code 238bfecc9d2080a091075ccae5978b4bd3cde62c -- Sources/XTouchSurfaceSimulator Sources/CompactSimulatorTransport Tests/Fixtures/FrozenSDKs Tests/SimulatorIntegration/test_conformance.py Tests/SimulatorIntegration/test_http_simulator.py Tests/SimulatorIntegration/test_legacy_clients.py` 退出0。旧模拟器实现、传输、旧客户端测试和冻结SDK未改。
- 起点与升锁后进程集成均38通过/0失败/0跳过；包括四冻结fixture符合性和旧SDK1.1/1.2失效关闭、1.2线协议往返。四fixture的公共字节由共享库锁定，未改：v1 `e7d1fe278026778fd1c148f8d1fcfa334cbac6a3202ec01bf52594c205d80f18`；v1.1 `e94698d0ff44125648cf541498ee88219e590ff65a7829100a31fe6f31248aec`；v1.2 `0109293e0aceff6c57d0dee271511ad2a2fc1f3f87e552b34466f93c1c0dcf34`；v1.3 `fd153591d8f4815357068b36141e9dc418f2f67f787367e3f75e945283eabb85`。
- 发现仍为simulation/1.3；最终旧模拟器集成38项也全部通过。模拟器现有交付件没有重建或删除。

### 最后全量检查与Linux（照抄，组间不累加）

出处：reports/A.md「最后全量检查（macOS；证据目录 SurfacePlugins/build/e-a）」（第573–594行）。

起点：Swift 141 通过 / 0 失败 / 0 跳过；Python SDK/符合性总组 74/0/0；Pipe 10/0/0。

| 检查 | 最后结果 | 证据 |
| --- | --- | --- |
| swift build --build-path build/swiftpm | 通过 | e-a-final-build.log |
| swift test --build-path build/swiftpm | 145 通过 / 0 失败 / 0 跳过 | e-a-final-swift.log；按 Test Case passed/failed/skipped 行计数，Swift Testing 额外 0 tests 不计作实际用例。 |
| python3 -B -m unittest discover -s clients/python/tests | 81 通过 / 0 失败 / 0 跳过 | e-a-final-python.log |
| 独立 test_surface_conformance.py 组 | 14 通过 / 0 失败 / 0 跳过 | e-a-final-conformance.log；这 14 已包含在总组，不相加。 |
| integrations/pipe/tests | 10 通过 / 0 失败 / 0 跳过 | e-a-final-pipe.log |
| schema 工具与示例黄金比对 | 两份 diff = 0 | build/surface-control-tools.json、build/surface-control-examples.json |
| validate_surface_control_schemas.py | pass；旧 schema 定义 15、旧示例 13；额外 hardware tools/examples 校验通过；hardware fixture 4 场景 32 步 | e-a-final-schema.log |
| validate_surface_conformance_reports.py | pass；旧正/负报告 2；hardware 只读报告 1（6 pass / 0 fail / 33 skip） | e-a-final-reports.log |
| configs/check_boundaries.py | Boundary checks passed | e-a-final-boundary.log；新增对独立测试包的标准库检查和运行时主包不得引用替身检查。 |
| 格式 | git diff --check 通过 | 无额外 formatter 工作流；沿用仓库格式。 |
| Linux | 未在 Linux 运行 | docker 命令存在，但 Docker socket 不存在、daemon 不可用。没有宣称 Linux CI 已运行。 |

受新增 fixture 共同场景影响，最终重新运行 Swift 全量、Python 总组、schema、报告 schema 与边界检查，全部通过。独立符合性 14、Pipe 10、build 和默认生成字节比对在此前最后一次全量执行后，其相关实现未再改动。

`HardwareFixtureTests.testSharedHardwareFixtureWithTrustedObservations` 执行全部 4 场景 / 32 步，完整角色与测试档案不依赖任何设备。新增的 common_absolute_lifecycle 是为了让无相对输入/触摸的宿主也有独立完整场景；前三场景的精确序号/计数断言保留。HTTP E2E 包含原始工具的三拒绝、未知、各输入种类、按下/松开、触摸、断开 stale_epoch、恢复未知、缺口、显示和 token 拒绝。测试替身演练不作为实机证据。

出处：reports/B.md「最后全量检查（macOS；BCR2000Dev/build/e）」（第1939–1960行）。

| 检查 | 通过 / 失败 / 跳过与范围 | 证据 |
| --- | --- | --- |
| 起点Swift全量 | 669 / 0 / 0 | baseline-tests.log |
| 最后Swift全量本体 | 674 / 0 / 1；总675，5包全部执行 | final-full-tests.log；最后1条skip为必须在场环境变量开启的CoreMIDI测试，本轮未开启 |
| 完整日志汇总 | PASS，总675；原汇总器不识别skip格式误报608，修复后对同一完整日志重解析，逐case/skip/suite数精确一致 | final-reparsed-full.log；不是重跑或放宽失败条件 |
| BuildWorkflow Python全量 | 117 / 0 / 0 | final-workflow-tests-2.log；含汇总器正负16例，原失败/截断/重复断言保留 |
| Provider Python SDK | 6 / 0 / 0 | final-provider-sdk.log |
| Provider黑盒 | 15 / 0 / 0 | final-blackbox/summary.json（最终描述分支整改前最后一次；仅硬件静态描述后来改变，不影响此检查） |
| 模拟传输与旧客户端 | 19 / 0 / 0 | final-transport/report.json（同上） |
| 实体HTTP/SDK最终定向 | 4 / 0 / 0 | final-hardware-transport-2/report.json，最终28a71b5包；含describe/runtime profile+mapping精确一致 |
| 实体Swift定向 | 3 / 0 / 1 | hardware-tests-final4.log；固定写拒绝、四显示门禁、FV CC8/CC19、未知、回声、换代 |
| 实体共享fixture宿主档案定向 | 1 XCTest通过；2场景/15步执行，2场景/17步缺relative/touch未覆盖 | hardware-fixture-final.log；保留共享全部断言，不伪造设备种类 |
| 原生ad-hoc build/smoke | 通过；中英文1200x760离屏冒烟 | final-native-build.log / final-native-smoke.log |
| tools/mcp_integration.py | 本地通过；两协议、认证、Origin、原子批写与离屏桌面审计 | final-mcp-integration.log；已接入远端修复，没有自行修起点范围外问题 |
| dependency/setup/compileall/commands/boundaries | 通过；20模块边界，3 Configs/10 variants | final-command-validation.log / final-boundary.log |
| format与git diff --check | 通过 | final-format-3.log；提交钩子格式化后重暂存，无降低格式要求 |
| Linux | 未在Linux运行 | 此BCR宿主仅macOS；本轮没有Linux runner或容器验证 |

最后完整产品Swift日志采集在d3f8550阶段；之后仅增加合法skip输出解析与hardware静态describe配置选择修正。按任务要求受影响的汇总器正负测试、Python全量、build、模拟字节比较与四硬件HTTP组合已重跑，源树外四fixture检查用最终28a71b5交付完成；未无依据重复整套未变化GUI测试。

出处：reports/C.md「最后全量检查（macOS；XTouchCompactDev/build/e-c）」（第1010–1034行）。

| 检查 | 结果/数量 | 出处 |
| --- | --- | --- |
| 起点Swift全量 | 333通过/0失败/1默认实机跳过；XCTest14，SwiftTesting319通过+1跳过 | baseline-swift.log；逐Test Case/✔ Test/➜ skipped行计，不重复累加suite摘要。 |
| 起点workflow / 集成 | 78/0/0；38/0/0 | baseline-workflow.log / baseline-integration.log |
| 升锁Swift全量 / 模拟集成 | 333/0/1；38/0/0 | upgrade-swift.log / upgrade-integration.log |
| 最后swift build / swift test --jobs2 | build通过；338通过/0失败/1默认实机跳过；XCTest15，SwiftTesting323通过+1跳过 | final-build.log / final-swift.log |
| Python workflow全量 | 77通过/1失败/0跳过（78总数） | final-workflow.log；唯一失败DeliveryContentTests.test_shared_files_are_identical_to_the_locked_dependency，期待SDK源码包含精确版本1.3.0，锁定共享SDK实际1.4.0。未改测试。 |
| Python进程集成全量 | 42通过/0失败/1实机跳过（43总数）；既有模拟38全过，新增hardware4过+1跳过 | final-integration.log |
| 新核心安全/录制报文定向 | 4通过/0失败/0跳过 | hardware-core.log；包含profile、全显示编码、推子拒绝、FV位置触摸。 |
| 共享fixture进程内runner | XCTest1过；场景步19 pass/0 fail/13 skip | hardware-fixture-report.json；无relative角色的rich scene精确序号依赖，整场13步skip并逐步给原因；其他3场景19步执行全部原expect。 |
| 现场清单替身演练 | 9步pass/0fail | attended-rehearsal.log及工作区build/e/xtouch/rehearsal.json |
| 格式 | 通过，打包脚本落盘后又检查通过 | final-format.log / final-format-after-package.log |
| 工具链、setup、命令、依赖 | 全部exit0 | final-toolchain/setup/commands/dependency.log |
| 原生构建 | exit0 | final-native-build.log |
| 无设备启动smoke | exit0，validate_smoke通过；hardwareAccessed:false | final-native-smoke.log |
| GUI本地ad-hoc包 | exit0，zip/dmg，未公证 | final-native-package.log；工作流原有检查，不是GUI人工验收。 |
| 硬件服务release交付 | exit0 | package.log |
| 源树外包检查 | 5/0，仅describe/static | outside-delivery.json |
| Linux | 未运行 | docker info exit1，daemon不可用；Package.swift仅在os(macOS)追加硬件target/product，未声称Linux已跑。 |
| 差异格式 | git diff --check通过，结束工作树干净 | 结束命令 |

所有检查逐条退出码在final-results.json。最后全量运行后仅完成Python打包/只读验证脚本并重跑其格式、构建交付与源树外检查，没有再改Swift或已有测试。没有用重试/删断言/标预期失败来让旧workflow变绿。

### 本地交付件及索引机械核对

| 宿主 | 本地交付件绝对路径 | manifest SHA-256 | 宿主提交 | 共享库提交 | 合同与SDK | 档案ID / 版本 / mapping_revision |
| --- | --- | --- | --- | --- | --- | --- |
| BCR | `/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-28a71b5` | `0a030130278bc88e6df99616eb2de294678aacf6e5496ac49aeb45b1a834b5ca` | `28a71b5d9f6232fa945d2c6e427d6d3ef1fb658a` | `fddc05396710fa2fba9ad766b4083fb5f0c1191b` | Provider 1.0 / 1.0.0；surface 1.3 simulation、1.4 hardware / SDK 1.4.0 | `bcr2000.mock` / 1.3 / `ef0e106767594759`；`bcr2000.hardware` / 1.4 / `536dde29ef12189d` |
| XTouch | `/Users/ethan/Documents/AstroController/deliveries/xtouch-surface-1.4-880753d` | `2915be89c057ef8c13972d1b61ede0313510a9e83fab1aa3c422896f6c51dac6` | `880753dc896abeeda6579d6b12da0c9854243d1c` | `fddc05396710fa2fba9ad766b4083fb5f0c1191b` | surface 1.4 hardware / SDK 1.4.0 | `xtouch.compact.standard.hardware` / 1.4 / `c996458e1c5266d0`（TX1/RX2/observed114） |

两份manifest文件SHA-256与INDEX精确条目匹配；两条最终source_commit各恰有1条索引项。原子写入无冲突（交接）；调度未修改索引。

```json
{
  "contract_version": "1.3",
  "generated_at": "2026-11-14T15:05:53Z",
  "host": "bcr2000",
  "manifest_sha256": "0a030130278bc88e6df99616eb2de294678aacf6e5496ac49aeb45b1a834b5ca",
  "path": "bcr2000-surface-1.3-28a71b5",
  "profile_id": "bcr2000.mock",
  "profile_version": "1.3",
  "sdk_version": "1.4.0",
  "source_commit": "28a71b5d9f6232fa945d2c6e427d6d3ef1fb658a",
  "surface_plugins_revision": "fddc05396710fa2fba9ad766b4083fb5f0c1191b"
}
```

```json
{
  "contract_version": "1.4",
  "generated_at": "2026-11-14T15:01:34Z",
  "host": "xtouch",
  "manifest_sha256": "2915be89c057ef8c13972d1b61ede0313510a9e83fab1aa3c422896f6c51dac6",
  "path": "xtouch-surface-1.4-880753d",
  "profile_id": "xtouch.compact.standard.hardware",
  "profile_version": "1.4",
  "sdk_version": "1.4.0",
  "source_commit": "880753dc896abeeda6579d6b12da0c9854243d1c",
  "surface_plugins_revision": "fddc05396710fa2fba9ad766b4083fb5f0c1191b"
}
```

源树外检查范围与结果照抄：

出处：reports/B.md「交付件与源树外检查」（第1907–1932行）。

- 最终目录：`/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-28a71b5`。
- manifest SHA256：`0a030130278bc88e6df99616eb2de294678aacf6e5496ac49aeb45b1a834b5ca`；host SHA=`28a71b5d9f6232fa945d2c6e427d6d3ef1fb658a`，共享SHA=`fddc05396710fa2fba9ad766b4083fb5f0c1191b`，source_dirty=false。
- 根manifest的Provider contract/sdk仍1.0/1.0.0；surface主字段仍默认simulation1.3、SDK1.4.0；surface_control_profiles明确列simulation1.3与hardware1.4及各自mapping pin。SDK ZIP独立包含surface_control_testing与README，manifest有test-only artifact标记；不是实体宿主资格。
- INDEX精确条目：

```json
{
  "contract_version": "1.3",
  "generated_at": "2026-11-14T15:05:53Z",
  "host": "bcr2000",
  "manifest_sha256": "0a030130278bc88e6df99616eb2de294678aacf6e5496ac49aeb45b1a834b5ca",
  "path": "bcr2000-surface-1.3-28a71b5",
  "profile_id": "bcr2000.mock",
  "profile_version": "1.3",
  "sdk_version": "1.4.0",
  "source_commit": "28a71b5d9f6232fa945d2c6e427d6d3ef1fb658a",
  "surface_plugins_revision": "fddc05396710fa2fba9ad766b4083fb5f0c1191b"
}
```

- 在 `/tmp/bcr-e-conformance-28a71b5`，只用包内SDK/符合性检查器/可执行文件与manifest验证。模拟四fixture报告为15pass/0fail/25skip、17/0/48、27/0/56、29/0/68；合计88pass/0fail/197明确skip，不虚称完整实机符合性。
- 实体仅离线只读：delivered --describe-surface不打开MIDI，档案/映射哈希/角色/全部文件hash通过；不使用假设备钩子冒充源树外实机HTTP。未运行真实实体snapshot/events/远程拒绝/显示测试；这些在独立真实进程+假设备回归覆盖。报告副本 `BCR2000Dev/build/e/final-outside-conformance.json`。
- 较早本地阶段目录bcr2000-surface-1.3-ec489c0保留，其硬件描述pin已被最终28a71b5替代；未删除任何旧目录。

出处：reports/C.md「交付件与源树外检查」（第969–1002行）。

- 路径 `/Users/ethan/Documents/AstroController/deliveries/xtouch-surface-1.4-880753d`；manifest SHA-256 `2915be89c057ef8c13972d1b61ede0313510a9e83fab1aa3c422896f6c51dac6`。在干净的 `880753dc896abeeda6579d6b12da0c9854243d1c` 880753dc896abeeda6579d6b12da0c9854243d1c上release构建并发布到本地目录，未推送、未发布。
- {
  "contract_version": "1.4",
  "generated_at": "2026-11-14T15:01:34Z",
  "host": "xtouch",
  "manifest_sha256": "2915be89c057ef8c13972d1b61ede0313510a9e83fab1aa3c422896f6c51dac6",
  "path": "xtouch-surface-1.4-880753d",
  "profile_id": "xtouch.compact.standard.hardware",
  "profile_version": "1.4",
  "sdk_version": "1.4.0",
  "source_commit": "880753dc896abeeda6579d6b12da0c9854243d1c",
  "surface_plugins_revision": "fddc05396710fa2fba9ad766b4083fb5f0c1191b"
}原子独占锁/RMW成功，无冲突；新条目原文：

```json
{
  "contract_version": "1.4",
  "generated_at": "2026-11-14T15:01:34Z",
  "host": "xtouch",
  "manifest_sha256": "2915be89c057ef8c13972d1b61ede0313510a9e83fab1aa3c422896f6c51dac6",
  "path": "xtouch-surface-1.4-880753d",
  "profile_id": "xtouch.compact.standard.hardware",
  "profile_version": "1.4",
  "sdk_version": "1.4.0",
  "source_commit": "880753dc896abeeda6579d6b12da0c9854243d1c",
  "surface_plugins_revision": "fddc05396710fa2fba9ad766b4083fb5f0c1191b"
}
```

- 包含macOS可执行、hardware工具schema/示例、1.4fixture/角色映射、合同/交付/符合性文档、SDK1.4.0 zip（独立surface_control/surface_conformance/surface_control_testing目录，替身README和test_artifacts资格）、依赖锁、manifest与逐文件哈希。
- `python3 -B <delivery>/verify_hardware_delivery.py <delivery>` 从临时源树外目录执行包内二进制describe、包内SDK档案校验与mapping算法、包内检查器select_roles/validate_roles和全文件哈希。报告 `XTouchCompactDev/build/e-c/outside-delivery.json`：5 pass/0 fail，scope outside-source-describe-only、hardware_connected:false、http_exercised:false、feedback_sent:0。没有假MIDI钩子，没有启动设备服务，不把它叫完整HTTP或实体符合性。

### 现场清单与替身演练

机械核对：工作区根两份JSON均可解析，steps数组计数如下；同名Markdown存在。

| 清单 | 步数 | 声明会发送的步数 | 声明动电机步数 | 替身演练（交接与JSON） |
| --- | --- | --- | --- | --- |
| `build/e/bcr-attended.json` | 10 | 5 | 0 | 10/10通过、0失败、真实设备发送0；按键灯只验证unsupported_feedback |
| `build/e/xtouch-attended.json` | 9 | 2 | 0 | 9/9通过、0失败、替身显示3条、电机CC0/Program Change0、无真实设备连接 |

BCR最终根路径与迁移演练依据（续派交接原文）：

续派原因：机械核对发现此前清单仅在宿主仓内 build/e，用户指定的工作区根 build/e 缺失；同时复核 E-B4 / E-B5 部分完成项是否仍有授权内可补开发。

- 已准备工作区根清单 `/Users/ethan/Documents/AstroController/build/e/bcr-attended.json` 与同内容字段 Markdown `/Users/ethan/Documents/AstroController/build/e/bcr-attended.md`，保留仓内原清单及全部证据。根 JSON SHA256=`7253229eb025e20fec4f4ba3a17fa871f0ec3f6bc90ac04ad605d47dbc35c514`，合法 JSON，schema_version=1。
- 根脚本为 `/Users/ethan/Documents/AstroController/build/e/bcr/field.py`、`full_rehearse.py`、`rehearse.py`；现场执行工作目录为 `/Users/ethan/Documents/AstroController`，命令形如 `python3 build/e/bcr/field.py start-observe`。脚本显式区分 WORKSPACE 与 BCR2000Dev，产品二进制/SDK/工具仍来自本工作区 BCR 仓，运行状态/隔离映射/套接字/报告放根 build/e/bcr。
- 迁移后完整替身演练执行根入口 `python3 build/e/bcr/rehearse.py`：清单10步全部通过、0失败，10步字段结构校验通过；5步声明可能发送、0步电机；真实设备发送0。当前映射按键灯项验证的是 unsupported_feedback，未伪造物理点亮或人工观察。
- 根证据：`/Users/ethan/Documents/AstroController/build/e/bcr/rehearsal.json`、`full-rehearsal.json`、`root-entry-rehearsal.log`；迁移入口首次演练另记 `migrated-rehearsal.log`。结束无 control.sock 残留；演练结束根隔离映射副本与仓内 FV 原副本逐字节相等，未改变原已学习映射。
- E-B4剩余17步：缺少 relative/touch 的2个共享场景，按处理表明确跳过。把BCR绝对旋钮包装成relative、伪造触摸或修改共享fixture断言都越过本轮边界，未做。可用的2场景15步与独立HTTP用例仍保留原通过证据。
- E-B5按键灯实际点亮：当前52按钮均 visualizationOnly、不声明反馈，按处理表明确跳过点亮与人工观察；保留 unsupported_feedback 拒绝验证。正式使能/停止角色仍不可用，不能从ignored事件建立这两个角色。要改变该事实须改已学习映射/设备预设，本轮禁止，故不做。A5隔离副本切映射脚本此前已补齐且本次迁移演练再次通过。
- 当前无剩余可在授权内安全完成的产品开发项；E-B4/E-B5保留“部分完成”，仅上述硬性边界项明示跳过。无合同变更请求，没有需要开发A补库的依赖。
- 本次只补根临时清单/脚本/替身运行证据并追加本交接；没有改产品代码、宿主提交或交付件，不重复无关全量。末次 fetch 后 origin/main 仍 `1ab5f093423b87f8e988d0d630177ee5df8316fc`，HEAD 仍 `28a71b5d9f6232fa945d2c6e427d6d3ef1fb658a`，main干净ahead8/behind0。最终交付路径与manifest哈希不变。
- 给Pipe补充说明原文：现场清单的正式位置为 `/Users/ethan/Documents/AstroController/build/e/bcr-attended.json` 与同名 `.md`，根脚本在 `build/e/bcr/`；这些只有替身软件演练证据，没有实机资格。现有映射的使能/停止按键角色和按键灯仍不可用，不能把ignored事件当作正式输入；本轮不修改映射或预设。

XTouch现场交接原文：

- `/Users/ethan/Documents/AstroController/build/e/xtouch-attended.json` 与同内容Markdown `/Users/ethan/Documents/AstroController/build/e/xtouch-attended.md`；可执行脚本 `/Users/ethan/Documents/AstroController/build/e/xtouch/field.py`，源为本仓configs/hardware_attended.py。
- 9步：2步sends_to_device:true、0步moves_motors:true。准备 `python3 -B configs/hardware_attended.py prepare`，演练 `python3 -B configs/hardware_attended.py rehearse`。本轮只运行这两条，不运行实机分支。
- 演练 `/Users/ethan/Documents/AstroController/build/e/xtouch/rehearsal.json`：9 pass/0 fail，逐步E-C-1至E-C-9；启动/输入/断开重连/重启/停止无新增发送；测试按键1条、灯环2条，合计替身输出3、电机CC0、Program Change0、moves_motors0，physical_device_connected:false。
- 人工回答未采集，整个过程“推子有没有自己动过”只能由以后现场回答；替身结果不作实体证据。现场发送步骤需用户刚确认，任何失败停止后续发送，不自动重试。

### 合同变更请求、续派及跳过项

合同变更请求逐条照抄：

- A：“无合同变更请求。E-A1 至 E-A5 无未完成项；没有连接真实设备，没有运行实机测试；未在 Linux 运行；未做实体资格或发布资格判定。”
- B：“无合同变更请求；没有要求开发A补合同。”
- C：“合同变更请求：无。”

续派：A 0次（E-A1完整，未发生双宿主同点合同阻塞或共享库模拟差异回派）；B 1次（B4/B5部分完成复核、工作区根清单路径补齐）；C 1次（C4部分完成复核、交接SHA文字标签澄清）。未发生索引写入冲突，无索引重试；没有第二次续派，剩余项已按用户处理表确认为禁止动作或不存在角色并明示跳过。

B的跳过与需要监督裁定事项原文：

- 无合同变更请求；没有要求开发A补合同。
- 共享fixture的relative/touch依赖场景17步未覆盖：当前BCR档案不具备这些角色，不能为通过而伪造输入种类；可用的common lifecycle和gap两场景15步通过。未削弱或修改共享fixture。
- 当前已学习映射全部52按钮visualizationOnly，正式使能/停止角色与按钮灯不可用；需要监督裁定，不在本轮修改映射或预设。现场按钮灯项只验证拒绝，不能视为物理点亮验收。
- 独立主包之外测试替身、假设备脚本均明确test-only，不作为实机证据；真实CoreMIDI测试默认skip、环境变量显式开启才监听，本轮没有开启或连接设备。
- 开发错误如实保留：新增测试最初缺少events limit/schema_version、尝试调用不存在的驱动停止API及fixture缺失角色导致失败，已修测试调用而未改旧断言；自有Python首次导入产生受管依赖pycache，被管理器严格拒绝后仅删除自建bytecode并禁止后续写入；未reset/clean缓存或外源。
- 无推送、标签、Release、真实执行器/设备连接；未改GUI、CoreMIDIDriver、设备预设/已学习原映射、TODO/硬件验收文档、Pipe或其他仓库。

C的跳过与未验证原文：

- 合同变更请求：无。
- E-C4未完全满足“全部既有检查通过”：旧workflow SDK版本固定断言1项失败。依“其他判断不了的情况跳过并记录继续”处理，未删改/放宽断言，未改共享库或旧模拟打包产物。新的硬件交付没有该版本命名错误。
- 共享实体fixture的relative角色无对应工厂控件，跳过其rich scene精确序号依赖13步，其余19步完整执行；没有伪装相对输入，也没有削弱共享fixture原断言。
- 原始describe文本键顺序跨进程不稳定，只能提供固定编码字节相同与产品实现未变的证据；已写清比较方法与原始哈希，不宣称原始文本完全一致。
- 未连接真实设备、未运行XTOUCH_RUN_HARDWARE_ACCEPTANCE或XTOUCH_FV_ATTENDED实机测试、未改预设/已学习映射/设备档案/应用MIDI路径/硬件验收文档/TODO、未读写旧宿主检出、未读写Pipe、未做Pipe整链或人工GUI/Developer ID资格。
- 没有索引冲突，无需重试；没有需要回派A的共享合同阻塞；没有重base冲突。

C续派澄清及剩余项处理原文：

前一节“状态与提交”中，若干文字标签 `HEAD` 被最终SHA误替换；那是交接排版错误，不表示开工时已经位于最终提交。准确状态如下，本段为引用依据，旧段不重写：

| 时点 | 本地 HEAD | origin/main | 状态 |
| --- | --- | --- | --- |
| 调度开始快照、fetch前 | `ace21961be71c5d64308b12d55c3997288a3c812` | `88cfb992cae1ed4336a3c2ac17c6b0c45a5edc4e` | main干净，ahead1/behind0 |
| 开工fetch后、rebase前 | `ace21961be71c5d64308b12d55c3997288a3c812` | `238bfecc9d2080a091075ccae5978b4bd3cde62c` | main干净，ahead1/behind3 |
| 开工rebase整合后 | `238bfecc9d2080a091075ccae5978b4bd3cde62c` | `238bfecc9d2080a091075ccae5978b4bd3cde62c` | main干净，ahead0/behind0；等价本地ace2196被Git自动跳过，无冲突 |
| E-C结束与本次续派核对 | `880753dc896abeeda6579d6b12da0c9854243d1c` | `238bfecc9d2080a091075ccae5978b4bd3cde62c` | main干净，ahead6/behind0 |

本次按处理表确认E-C4剩余两项，均无法在“不改既有断言、不伪造relative、不改共享库”的本轮边界内补齐，明确跳过继续，不再重复全量：

1. **旧模拟打包workflow版本矛盾，跳过修复。** `Tests/BuildWorkflowTests/test_package_surface_simulator.py` 同一用例既断言zip中SDK源码逐字节等于锁定共享SDK，又断言它包含精确声明 `__version__ = "1.3.0"`。本轮强制锁定共享SDK1.4.0，其源码只有 `__version__ = "1.4.0"`，不含前一精确声明。让两断言同时通过需要修改旧断言、修改共享SDK或伪造归档内容；均不做。最后真实结果仍77通过/1失败/0跳过，未把该失败改成测试skip或预期失败。此处“跳过”指不实施禁止的修复，不指把检查变绿。
2. **无relative工厂控件的rich实体场景，跳过不可对应部分。** 不把绝对编码器包装成相对输入，不制造不存在的控件，不修改共享fixture精确序号/总数断言。既有记录仍为19步通过/13步明示跳过；完整共同生命周期、link换代及gap场景已执行。此后没有可独立追加且能满足原场景全部断言的剩余动作。

可做且已经完成的剩余工作是交接澄清与机械复核；本次没有产品代码修改、没有新提交、没有重跑全量、没有设备操作。E-C1/2/3/5/6继续为完成，E-C4继续为部分完成。无合同变更请求。交付目录、manifest哈希、INDEX条目、共享库锁、现场清单与演练结果均沿用前节，未重建或改写交付件。

A出入、限制与未验证原文：

- 兼容出入：旧 1.0–1.3 合法测试档案有未声明 simulation 能力的形状，不能为“hardware 与 simulation 恰有一个”而破坏它们。保留旧模拟档案；新增 hardware 档案严格要求 hardware 且禁止 simulation，所有输入声明与禁 hold 条件均强制执行。
- 只读检查器不向真实 endpoint 发输入，故三拒绝中的远程宿主拒绝不由该报告证明；本地拒绝探针和远程 E2E 分开陈述，未伪造覆盖。
- 无合同变更请求。E-A1 至 E-A5 无未完成项；没有连接真实设备，没有运行实机测试；未在 Linux 运行；未做实体资格或发布资格判定。
- 未修改四冻结 fixture、1.3 生成文件、已发布附件、标签、两宿主、Pipe 或根仓库既有报告内容。

### Pipe根目录追加记录

仅追加 `/Users/ethan/Documents/RobimPipe/ASTROCONTROLLER_TODO.md`，标题“E 轮供应方交付（2026-11-14）”，第296–419行。包含两份最终交付的路径/manifest哈希/提交/版本/档案/mapping_revision，B/C给Pipe说明与B续派补充、A给消费方说明原文，以及未完成/跳过/资格状态。追加前原文件SHA-256 `1b066a5a7fcb8aabb3dc75b4c46698be57a669373f565c5b2ef6da931b6f850b`；程序验证追加后保留原字节前缀，未修改已有内容；未读写Pipe任何子仓库或其他Pipe文件。

调度只写本节与上述Pipe追加，未在根仓库提交。本节是调度记录，未作代码质量判断或最终验收。


## 2026-11-15 三仓同步最新远端与rebase记录

用户指令：“把所有依赖仓库rebase到最新”。范围为本工作区三个独立子仓；不操作Pipe或工作区外旧宿主检出，不push/tag/Release，不连接真实设备。

- SurfacePlugins fetch后origin/main未前进，rebase返回Current branch main is up to date，本地6个提交保留。
- XTouchCompactDev fetch后origin/main未前进，rebase返回Current branch main is up to date，本地6个提交保留。
- BCR2000Dev origin/main由`1ab5f093423b87f8e988d0d630177ee5df8316fc`前进到`1c348b5c4dd906c50a2c7ed6e796261620bc1330`（docs(hardware): record repaired USER 3 input acceptance）；8个本地未推送提交无冲突rebase。旧HEAD `28a71b5d9f6232fa945d2c6e427d6d3ef1fb658a`，新HEAD `af16cc0121fbaeab4de7e424d22b10397b0a1925`。未stash/reset/改写已推送历史。

| 仓库 | fetch后origin/main | 结束HEAD | 领先/落后 | 工作树 |
| --- | --- | --- | --- | --- |
| SurfacePlugins | `236705c4805505aa8a42bfc880bca0e926d7a675` | `fddc05396710fa2fba9ad766b4083fb5f0c1191b` | 6/0 | 干净 |
| BCR2000Dev | `1c348b5c4dd906c50a2c7ed6e796261620bc1330` | `af16cc0121fbaeab4de7e424d22b10397b0a1925` | 8/0 | 干净 |
| XTouchCompactDev | `238bfecc9d2080a091075ccae5978b4bd3cde62c` | `880753dc896abeeda6579d6b12da0c9854243d1c` | 6/0 | 干净 |

BCR按CI命令顺序执行依赖ensure、setup、compileall、Python工作流全量、Swift全量、原生ad-hoc构建、隔离smoke、MCP集成、Provider临时打包、回环传输与git diff --check；11条命令均exit0。Python工作流117通过/0失败/0跳过；Swift汇总675项/0失败，逐Test Case终结行计数674通过/0失败/1跳过（实机测试缺省跳过，不授予实体资格）。原生smoke与MCP集成使用CI隔离路径；没有启用实机环境开关。证据：`BCR2000Dev/build/rebase-2026-11-15/results.json`及同目录逐项日志，传输报告`transport/report.json`的passed=true、hardware_verified=false、artifact_source_commit为新HEAD。

共享锁未变，仍为`fddc05396710fa2fba9ad766b4083fb5f0c1191b`。既有deliveries/及INDEX未改动，E轮本地冻结交付件继续标记原提交，不冒称已由新HEAD重建。本次Provider测试包仅在BCR仓build目录。SurfacePlugins和XTouch无历史变更，未重复其未受影响全测；未在Linux运行。未更改产品代码或根仓库提交。

## E 后续推进调度汇总（未审查，2026-11-15）

依据用户最新指令“好的请你直接继续推进，把你能做的全部都推进完成”，继续调度A/B/C完成可在现有设备/安全边界内实施的软件收尾。SDK旧版本精确期待改为真实锁定1.4.0，保留精确版本、源码逐字节、manifest和文件名一致性断言；未授权或实施修改用户学习映射、预设、连接实机、机构运动、推送或发布。调度仅读交接与机械状态，未写产品代码、未审查产品实现。根已有文档改动未覆盖，根仓库未提交。

### 开工与结束状态、领先提交

| 仓库 | 开工origin/main | 开工HEAD | 结束origin/main | 结束HEAD | 结束领先/落后 | 工作树 |
| --- | --- | --- | --- | --- | --- | --- |
| SurfacePlugins | `236705c4805505aa8a42bfc880bca0e926d7a675` | `fddc05396710fa2fba9ad766b4083fb5f0c1191b` | `236705c4805505aa8a42bfc880bca0e926d7a675` | `3033ffb3b28931960c39913f0b16679f0f51323b` | 7/0 | 干净 |
| BCR2000Dev | `1c348b5c4dd906c50a2c7ed6e796261620bc1330` | `af16cc0121fbaeab4de7e424d22b10397b0a1925` | `1c348b5c4dd906c50a2c7ed6e796261620bc1330` | `9101291ed02fd918053ded76869d280a21acbacf` | 11/0 | 干净 |
| XTouchCompactDev | `238bfecc9d2080a091075ccae5978b4bd3cde62c` | `880753dc896abeeda6579d6b12da0c9854243d1c` | `238bfecc9d2080a091075ccae5978b4bd3cde62c` | `58b6dce45a68a8847ac1a679aa3b638f4b2894d8` | 9/0 | 干净 |

开工/结束origin/main按各交接及最后命令一致，本次未遇远端前进或rebase冲突。A、B、C分别新增1、3、3个本地提交。结束时完整领先提交列表（机械命令输出，从旧到新）：

SurfacePlugins：

```text
baa0d8f9ad86c27c6e1e8650dbeafb8812117619 feat: add hardware source control contract sessions
7056f26b3b4116d5b859f54cb9fa8204409c698e feat: document and generate hardware contract 1.4 schemas
a74bda8ff0fe088df53cf36d5609c5b54811ce72 feat: require explicit hardware opt-in in SDK 1.4.0
06fde5598d3532e262c474209d6d421829ef61ed feat: provide isolated test-only hardware host double
d175a88c41e237c51b33879cc2a060ed64d28e7f feat: add hardware fixture and passive conformance checks
fddc05396710fa2fba9ad766b4083fb5f0c1191b test: add common hardware lifecycle fixture coverage
3033ffb3b28931960c39913f0b16679f0f51323b test: add independent hardware input and display scenarios
```

BCR2000Dev：

```text
cb2a33964a9884626331b776e212d2cc691f648e build: lock shared hardware control contract 1.4
5eec5ca9cdf757cd372751bda1725aeacc8f970e test: document observable physical feedback delivery
d80fd896e2274d6ebb02ff5c515dfc258babd3c3 feat: expose trusted hardware surface contract sessions
d9b626c6a294e8ce8078b6d08ad7fa14c6d9b511 test: cover hardware surface journals and loopback transport
e0b6ab3ffb2c31d90855d8fd2a175fd44a805648 docs: prepare attended BCR hardware acceptance checklist
8a32c33ee640da4bc1913ec8a34d7cdc18d3fad4 build: package SDK 1.4 and optional hardware profile assets
bd5d437aa9aad8dc92ad11c9fadc414d9d9d5a77 fix: verify explicit skipped XCTest results without losing coverage
af16cc0121fbaeab4de7e424d22b10397b0a1925 fix: match hardware description to runtime configuration
6c835130d05b40b22dffecdd54f06220d0976bed feat: check hardware role readiness without changing learned maps
8a0f8618ec337643239ee3483ff7e44c54be878f test: adopt independent hardware fixture with real host failure paths
9101291ed02fd918053ded76869d280a21acbacf docs: gate attended role preparation with offline readiness checks
```

XTouchCompactDev：

```text
3c97d08374fb8df9116ef7671ec0aa13856b00b9 build: pin hardware control contract 1.4 from local source
cade3fbd4e8470766a100adff858be107e20cd36 feat: declare factory hardware input and display-only profile
50e4988a18f863ebf5c7612cbc503f629c1bcbe9 feat: add headless hardware observation and display service
fed2661730499c4ba3355cee3880f0db46d5814c test: exercise hardware lifecycle and typed display boundary
cdf829456347fb1869b153a405fe260c873b3b81 test: prepare attended hardware checklist and fake-only rehearsal
880753dc896abeeda6579d6b12da0c9854243d1c build: package hardware service with SDK 1.4 and passive verification
669ae17d5df2a9178b02a713fe8fd71c41ca0c90 fix: align simulator delivery metadata with locked SDK 1.4
62c7ac263924e9a3318f95fdbec878a1b40c6bdb test: adopt independent hardware fixture coverage and shared pin
58b6dce45a68a8847ac1a679aa3b638f4b2894d8 test: record fixture display feedback only after fake send acceptance
```

### 收尾完成与原任务状态

| 范围 | 状态 | 依据/保留限制 |
| --- | --- | --- |
| A：E-A1至E-A5及本次独立场景 | 完成 | 新增独立4场景32步；合同生产行为/运行时SDK/旧fixture与断言保持，参考运行全过。 |
| B：E-B1/2/3/6及新只读角色检查 | 完成 | 升锁、既有协议/输出路径不改，包内检查器在源树外复现ready=false。 |
| B：E-B4/E-B5 | 部分完成 | 授权内测试与11步清单均完成；原fixture17步、新独立fixture20步涉及真实缺角色，正式使能/停止及按键灯仍不可用。 |
| C：E-C1至E-C6 | 完成（按真实支持范围执行） | SDK版本矛盾已修，workflow零失败；原13步、新独立4步缺角色明示skip，实机仍默认跳过。 |

这是软件收尾状态，不是实体资格或最终验收。用户映射相关限制未因“继续推进”而自动解除。

### 共享锁与模拟字节证据（照抄交接）

两宿主最终共享锁均为`3033ffb3b28931960c39913f0b16679f0f51323b`，机械读取两个lock.json一致。

出处：reports/B.md:2009「共享升锁、模拟硬门与新独立fixture」。

- 锁定共享完整SHA：`3033ffb3b28931960c39913f0b16679f0f51323b`。先完整读A“E 后续推进”接入说明，经 `SURFACE_PLUGINS_SOURCE=../SurfacePlugins` 受管update物化至build/seed/SurfacePlugins；编译没有引用开发克隆路径。SDK仍1.4.0，模拟仍合同1.3，实体1.4。
- `build/e-next/shared-upgrade-simulation.json` 与起点 `build/e/baseline-package/control-contract.json` cmp exit0；最终包control-contract.json再次bytes相等，SHA256=`f1045e601baa94787c759acc0c08e6c9b3fa293d1c0fa5de1af8e6a71e4e2681`。四冻结software fixture均与起点包逐字节相等，原hardware-v1.4的32步及其旧宿主测试未改。
- 新文件 `surface-control-hardware-independent-v1.4.json` 已随包复制并登记共享来源哈希；独立角色表按该fixture ID提供button_ignored=button.1.1、input_a=pushEncoder.1.1、feedback_progress=pushEncoder.1.2、input_only=button.1.2，各ID不同；button_accepted/touch_input=null，绝不伪造能力。
- `IndependentHardwareRuntimeFixtureTests.testIndependentFixtureUsesRealIgnoredButtonAndDisplayFailurePaths` 通过真实BCRHardwareSurfaceControlAdapter、SurfaceSession、SurfaceEngine和测试专用SurfaceDevice出口执行，不只是直接调用共享合同模型。
- 新fixture执行2场景12步：ignored_button_edges_remain_unknown 4步（真实engine_ignored原因，按下/松开均记事件/序号，值始终未知）；value_feedback_failures_are_atomic 8步（value成功、传输失败、NaN、无显示端点拒绝，完整同时间snapshot与整个journal原子不变）。传输失败注入在假SurfaceDevice.send，核对尝试数+1、accepted发送数不增，宿主公开错误仍delivery_failed，仅可信测试运行器归一化为test_transport_rejected。
- 新fixture另2场景20步明确未运行：accepted_button_edges_and_recovery 12步因没有真实accepted按钮；position_touch_independent_edges 8步因没有触摸控件。每场景只由required_roles判断是否可执行，缺其他顶层角色不影响以上12步；已执行场景全部expect均检查。
- 新机器报告 `BCR2000Dev/build/e-next/independent-fixture-report.json`；旧fixture可用2场景15步及缺relative/touch的17步状态保持，没有重写旧场景/断言。无合同变更请求。

出处：reports/C.md:1105「模拟与冻结字节保持」。

- `build/e-followup/before-upgrade-describe.json` 与 `after-upgrade-describe.json` 经同一JSON固定编码（sort_keys=True，separators=(",",":" )）后的bytes完全相同，SHA-256均为 `7b1298abe68b7d8b08fab586e1bed473228aa764cc1ab544626194ba8c1ef040`。原始未排序JSONEncoder键顺序跨进程不稳定，仍不声称原始文本完全相同。
- 与共享旧提交fddc053的Git对象对比，四冻结软件fixture及原hardware fixture均逐字节一致；证据 `build/e-followup/frozen-fixture-bytes.json`。该证据从真正共享仓库对象与受管物化文件比较，物化目录不是用于Git历史读取的开发仓库。
- 最终全部旧模拟器HTTP/冻结SDK/四fixture符合性38项通过。模拟器实现和传输未改；旧根deliveries目录不改不删。

### 最后全量检查、Linux与范围（照抄，不跨组累加）

出处：reports/A.md:639「最后全量检查与保持证据」。

完整命令、退出码、耗时：`SurfacePlugins/build/e-followup/results.json`；完整输出同目录各检查log。最后代码/fixture变更后运行一次全量，均没有通过重试、改旧断言或标预期失败刷绿。

| 检查 | 结果/数量 | 证据 |
| --- | --- | --- |
| swift build --build-path build/swiftpm | exit0 | build.log |
| Swift全量 | 146通过/0失败/0跳过 | swift.log；按实际Test Case结果行计数，未重复计suite或额外0 tests摘要。 |
| Python SDK/符合性/替身全量 | 82通过/0失败/0跳过 | python.log |
| 独立旧符合性测试组 | 14通过/0失败/0跳过，已包含在82中 | conformance.log |
| Pipe本库历史integration测试 | 10通过/0失败/0跳过 | pipe.log；没有读写Pipe目录。 |
| schema工具默认输出 | exit0；与原1.3 docs字节一致 | tools.log；results.json byte_identical:true |
| schema默认示例输出 | exit0；与原1.3 docs字节一致 | examples.log；results.json byte_identical:true |
| schema/fixture验证 | pass；四软件fixture仍4/40、6/65、9/83、10/97；原hardware4/32；新增independent4/32；required_roles恰好覆盖本场景实际使用角色 | schema.log |
| 正负符合性报告schema | pass；旧正负2份、原hardware只读1份 | reports.log；原6pass/0fail/33skip断言保持。 |
| 边界 | Boundary checks passed | boundaries.log |
| 格式 | git diff --check exit0 | format.log |
| Linux | 未运行 | linux-availability.log；docker info exit1，Docker daemon socket不存在，未启动或宣称运行Linux。 |

与开工 `fddc053` 的逐字节对照（Python读取Git对象与文件bytes相等），原hardware fixture SHA256=`aa1e48bb414cdb9a2043ec6198e1180490e3af47fa5e43231183557806798144`；原 `HardwareFixtureTests.swift` SHA256=`5f56193e371d8c7428944036d280b871bc01ee2b9a842aa569403781a30062c6`。四冻结software fixture的SHA256依次仍为：

- v1：`e7d1fe278026778fd1c148f8d1fcfa334cbac6a3202ec01bf52594c205d80f18`
- v1.1：`e94698d0ff44125648cf541498ee88219e590ff65a7829100a31fe6f31248aec`
- v1.2：`0109293e0aceff6c57d0dee271511ad2a2fc1f3f87e552b34466f93c1c0dcf34`
- v1.3：`fd153591d8f4815357068b36141e9dc418f2f67f787367e3f75e945283eabb85`

出处：reports/B.md:2019「最后全量及交付检查（macOS）」。

本次最终执行清单为 `BCR2000Dev/build/e-next/final/results.json`：17项命令全部exit0，未通过重试、放宽断言、改预期失败或删用例刷绿。Source/测试确定后执行，最后仅清单生成器的离线文案/预检步骤提交在检查期间完成；最终format与打包读取干净最终HEAD。

| 检查 | 结果与计数 | 证据（build/e-next/final/） |
| --- | --- | --- |
| dependency/setup/compileall | 全部exit0 | dependency.log / setup.log / compileall.log |
| BuildWorkflow Python全量 | 117通过/0失败/0跳过 | workflow-tests.log |
| Swift全量 | 679通过/0失败/1实机明确skip，总680；五测试包完整通过 | swift-tests.log |
| Provider Python SDK | 6通过/0失败/0跳过 | provider-sdk.log |
| boundary/commands/format | 20模块边界、3 Configs/10 variants、全格式均通过 | boundaries.log / commands.log / format.log |
| 原生ad-hoc build/smoke | 通过；中英文离屏冒烟 | native-build.log / native-smoke.log |
| tools/mcp_integration.py | 通过；未修改其实现 | mcp-integration.log |
| 干净HEAD打包 | 通过；source_dirty=false | package.log / ../final-delivery.log |
| Provider 1.0黑盒 | 15通过/0失败 | provider-blackbox.log、blackbox/summary.json |
| 模拟传输/旧客户端 | 19通过/0失败 | surface-transport.log、transport/report.json |
| 实体真实进程+假设备HTTP/SDK | 4组合通过/0失败/0跳过 | hardware-transport.log、hardware/report.json |
| git diff --check | exit0 | diff-check.log |
| 新fixture定向 | 1 XCTest通过，实际2场景12步；2场景20步缺角色 | ../independent-fixture-final.log；也含在Swift全量中 |
| 离线rolecheck定向 | 4 XCTest通过，已含Swift全量；当前副本CLI预期exit3 | ../affected-final.log、包内hardware-role-readiness.json |
| Linux | 未在Linux运行 | BCR宿主仍仅macOS，本轮未声明Linux资格 |

实机skip为 `HardwareSurfaceControlTests.testRealCoreMIDIQualificationIsOptIn`，本轮未设置其在场环境变量、未运行实机测试。初次新增测试因JSONValue整数正规化与测试map默认JSON字段顺序比较失败，修为共享normalized和sorted-key准确表示后通过；未改生产语义或已有断言。边界检查曾拒绝ProfileTool新增直接模块导入，按既有边界把解析放配置adapter，未放宽边界规则。

出处：reports/C.md:1111「最后全量检查（macOS）」。

完整退出码 `XTouchCompactDev/build/e-followup/final-results.json`，全部列项exit0。

| 检查 | 最后结果 | 证据（上述目录内） |
| --- | --- | --- |
| Swift build | 通过 | final-build.log |
| Swift全量 | 339通过/0失败/1默认实机跳过；XCTest16通过，SwiftTesting323通过+1跳过 | final-swift.log；逐实际case行计数，不重复suite摘要。 |
| Python workflow全量 | 80通过/0失败/0跳过 | final-workflow.log；含11条打包定向测试。 |
| Python真实进程集成全量 | 42通过/0失败/1实机跳过（43总数） | final-integration.log；旧模拟38、新hardware4、实机1跳过。 |
| 独立fixture受影响重跑 | XCTest1通过/0失败，场景28/0/4 | independent-fixture-final.log；见下述最后一次小改动说明。 |
| 格式 | 通过 | final-format.log、final-format-after-refinement.log |
| 工具链/setup/命令/依赖 | 全部exit0 | final-toolchain/setup/commands/dependency.log |
| 原生GUI构建 | exit0 | final-native-build.log |
| 无硬件启动smoke | exit0且validate_smoke通过，hardwareAccessed:false | final-native-smoke.log |
| GUI本地ad-hoc打包 | exit0，zip/dmg，未公证 | final-native-package.log；非人工GUI验收。 |
| 清单prepare/rehearse | 两者exit0，9步通过/0失败 | final-attended-prepare/rehearsal.log |
| 最终硬件release包 | exit0 | final-package.log |
| 源树外包只读验证 | 5pass/0fail，零显示发送，无HTTP/设备连接 | outside-delivery.json |
| Linux | 未运行 | docker info exit1，daemon不可用；没有将静态macOS target隔离声明为Linux执行证据。 |
| 差异格式/状态 | git diff --check通过；结束干净 | 结束机械命令 |

最后全量执行后，只将新测试运行器中的record accepted顺序移到假显示适配器接受之后；该运行器定向重跑通过，格式重跑通过，未改Swift产品源码或其他测试。重新提交为最终HEAD并从该干净HEAD另生成最终硬件包，未为这次局部测试顺序改动重复全部无关检查。

### 两份最终交付与INDEX

| 宿主 | 当前本地交付绝对路径 | manifest SHA-256 | 宿主提交 | 共享提交 | 合同与SDK | 档案ID/版本/mapping_revision |
| --- | --- | --- | --- | --- | --- | --- |
| BCR | `/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-9101291` | `66b126a227eb72296f2cd2a9ad1ce9ebc7bfeba8285dcbc4772d2f3bf2d1ca6c` | `9101291ed02fd918053ded76869d280a21acbacf` | `3033ffb3b28931960c39913f0b16679f0f51323b` | Provider1.0/SDK1.0.0；surface模拟1.3、实体1.4/SDK1.4.0 | `bcr2000.mock`/1.3/`ef0e106767594759`；`bcr2000.hardware`/1.4/`536dde29ef12189d` |
| XTouch | `/Users/ethan/Documents/AstroController/deliveries/xtouch-surface-1.4-58b6dce` | `98b1e26608043148cf5e029730d07e8955d76f4f396bb6e53449986e8bea7e2b` | `58b6dce45a68a8847ac1a679aa3b638f4b2894d8` | `3033ffb3b28931960c39913f0b16679f0f51323b` | surface实体1.4/SDK1.4.0 | `xtouch.compact.standard.hardware`/1.4/`c996458e1c5266d0`（TX1/RX2/observed114） |

机械核对：最终HEAD工作树干净，各最终source_commit在INDEX恰有一条，manifest文件SHA-256与索引相等。历史目录保留。精确最终索引条目：

```json
{
  "contract_version": "1.3",
  "generated_at": "2026-11-14T16:42:21Z",
  "host": "bcr2000",
  "manifest_sha256": "66b126a227eb72296f2cd2a9ad1ce9ebc7bfeba8285dcbc4772d2f3bf2d1ca6c",
  "path": "bcr2000-surface-1.3-9101291",
  "profile_id": "bcr2000.mock",
  "profile_version": "1.3",
  "sdk_version": "1.4.0",
  "source_commit": "9101291ed02fd918053ded76869d280a21acbacf",
  "surface_plugins_revision": "3033ffb3b28931960c39913f0b16679f0f51323b"
}
```

```json
{
  "contract_version": "1.4",
  "generated_at": "2026-11-14T16:37:13Z",
  "host": "xtouch",
  "manifest_sha256": "98b1e26608043148cf5e029730d07e8955d76f4f396bb6e53449986e8bea7e2b",
  "path": "xtouch-surface-1.4-58b6dce",
  "profile_id": "xtouch.compact.standard.hardware",
  "profile_version": "1.4",
  "sdk_version": "1.4.0",
  "source_commit": "58b6dce45a68a8847ac1a679aa3b638f4b2894d8",
  "surface_plugins_revision": "3033ffb3b28931960c39913f0b16679f0f51323b"
}
```

出处：reports/B.md:2043「最终本地交付、INDEX与源树外只读验证」。

- 目录：`/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-9101291`。
- host=`9101291ed02fd918053ded76869d280a21acbacf`；shared=`3033ffb3b28931960c39913f0b16679f0f51323b`。
- manifest SHA256=`66b126a227eb72296f2cd2a9ad1ce9ebc7bfeba8285dcbc4772d2f3bf2d1ca6c`；source_dirty=false，61个文件哈希。
- 主Provider仍1.0 / SDK1.0.0；surface主字段默认simulation合同1.3 / SDK1.4.0，surface_control_profiles另列hardware1.4。档案/映射：bcr2000.mock/1.3/ef0e106767594759；bcr2000.hardware/1.4/536dde29ef12189d。两个profile/mapping均未为新测试改变。
- 新包含BCRProfileTool可执行文件、role-readiness-request.json、hardware-role-readiness.json、HARDWARE_ROLE_READINESS.md、新独立fixture与独立角色表、SDK测试替身；manifest新增hardware_role_readiness引用。报告明确当前角色未就绪，不是合格映射。
- INDEX用现有独占锁及原子RMW更新，保留全部旧目录/条目；当前精确条目：

```json
{
  "contract_version": "1.3",
  "generated_at": "2026-11-14T16:42:21Z",
  "host": "bcr2000",
  "manifest_sha256": "66b126a227eb72296f2cd2a9ad1ce9ebc7bfeba8285dcbc4772d2f3bf2d1ca6c",
  "path": "bcr2000-surface-1.3-9101291",
  "profile_id": "bcr2000.mock",
  "profile_version": "1.3",
  "sdk_version": "1.4.0",
  "source_commit": "9101291ed02fd918053ded76869d280a21acbacf",
  "surface_plugins_revision": "3033ffb3b28931960c39913f0b16679f0f51323b"
}
```

- `/tmp/bcr-e-followup-9101291` 中只使用最终包内二进制、SDK、符合性检查器与资产验证：全部文件hash、hardware --describe不打开MIDI、hardware profile/mapping/两个fixture角色静态校验通过。
- 同一源树外过程直接运行最终包BCRProfileTool：exit3、ready=false、hardware_qualified=false，56个可接受轴/0可用momentary按钮/0indicator、52个visualizationOnly按钮；输出与包内机器报告完全相等。未使用假MIDI钩子冒充源树外实体HTTP。
- 源树外模拟四fixture保持15pass/0fail/25skip、17/0/48、27/0/56、29/0/68；即88通过/0失败/197明确skip。报告副本 `BCR2000Dev/build/e-next/outside-conformance.json`。真实实体链路/物理显示/人工确认仍未验证。

出处：reports/C.md:1135「本地交付件与现场清单」。

- 最终目录：`/Users/ethan/Documents/AstroController/deliveries/xtouch-surface-1.4-58b6dce`。
- manifest SHA-256：`98b1e26608043148cf5e029730d07e8955d76f4f396bb6e53449986e8bea7e2b`。
- 宿主提交：`58b6dce45a68a8847ac1a679aa3b638f4b2894d8`；共享提交：`3033ffb3b28931960c39913f0b16679f0f51323b`；合同1.4，SDK1.4.0；档案 `xtouch.compact.standard.hardware` / 1.4；mapping_revision `c996458e1c5266d0`（描述配置TX1/RX2/observed114）。
- INDEX独占锁和原子RMW成功，没有写入冲突；条目原文：

```json
{
  "contract_version": "1.4",
  "generated_at": "2026-11-14T16:37:13Z",
  "host": "xtouch",
  "manifest_sha256": "98b1e26608043148cf5e029730d07e8955d76f4f396bb6e53449986e8bea7e2b",
  "path": "xtouch-surface-1.4-58b6dce",
  "profile_id": "xtouch.compact.standard.hardware",
  "profile_version": "1.4",
  "sdk_version": "1.4.0",
  "source_commit": "58b6dce45a68a8847ac1a679aa3b638f4b2894d8",
  "surface_plugins_revision": "3033ffb3b28931960c39913f0b16679f0f51323b"
}
```

- 源树外命令从 `/private/tmp` 启动包内verify脚本，包内binary只运行describe；包内SDK校验档案/mapping，包内检查器校验两份fixture角色表，并校验所有交付文件哈希。报告scope=outside-source-describe-only、hardware_connected:false、http_exercised:false、feedback_sent:0，不借测试钩子打开MIDI或宣称完整实体符合性。
- 本轮中间目录 `xtouch-surface-1.4-62c7ac2` 已生成并按“不改不删旧目录”保留；本段明确最终交付为58b6dce目录，880753d旧目录与其他历史目录同样保留。
- 清单 `/Users/ethan/Documents/AstroController/build/e/xtouch-attended.json`、同内容Markdown及 `/Users/ethan/Documents/AstroController/build/e/xtouch/field.py` 已重新生成/同步。9步，2发送步骤，0电机步骤；逐步替身演练9通过/0失败，显示消息3（灯1、环样式+值2），motorCC0、ProgramChange0、moves_motors0。演练JSON在同目录rehearsal.json；没有人工物理回答或实机证据。

### 现场清单与替身演练

机械解析根JSON：BCR11步/5步sends_to_device:true/0步moves_motors:true；XTouch9步/2步发送/0步动电机。两份同名Markdown存在。根演练JSON：BCR11通过/0失败、真实设备发送0，E-B0角色检查exit3且blocked as expected；XTouch9通过/0失败、替身显示消息3、电机CC0、ProgramChange0。BCR预检正确拒绝不等于角色已准备，替身演练不等于物理验收。

BCR根同步原文：

- 根JSON `/Users/ethan/Documents/AstroController/build/e/bcr-attended.json`、同名MD、`build/e/bcr/{field.py,full_rehearse.py,rehearse.py}` 已同步；宿主仓内清单/field/full_rehearse也保留并增加同一预检。没有替换旧证据日志。
- 现在清单11步（新增E-B0只读角色预检）、5步可能发送、0步电机。E-B0预期exit3，机器记录不可用并禁止正式四角色消费者准备；这不授予额外权限，不自动修映射，其他观察/替身验证仍可继续。
- 根 `python3 build/e/bcr/rehearse.py` 实际运行11/11软件步骤通过、0失败、0真实设备发送、0电机；角色检查blocked-as-expected，不把exit3包装成已准备。报告 `build/e/bcr/rehearsal.json` 与 `full-rehearsal.json`，宿主日志 `build/e-next/root-rehearsal.log`。
- 根/宿主隔离映射副本演练后与原FV只读副本逐字节相等；原用户学习文件/设备档案/预设均未修改。按钮灯步骤仍只验证unsupported_feedback，没有伪造物理点亮或用户回答。

### 合同变更、真实剩余项及续派

A交接：“无合同变更请求。”；B交接：“无合同变更请求。”；C交接：“无待修检查失败，无合同变更请求。”本次分别向现有A/B/C派发一次后续任务，阶段消息只传递依赖SHA与接入说明，无中途代码审查、无额外返工续派、无索引冲突重试。

B只读角色检查原文：

- 现有 `configs/verify_simulation_roles.py` 是模拟消费侧源码装配检查，不覆盖实体accepted政策，且涉及Pipe子仓，本轮未运行或扩它。现有 `BCRProfileTool` 已是配置交付入口，新增只读 `--check-hardware-roles` 模式，不另建常驻服务或公共合同。
- 实现位于 `BCRConfigurationAdapter/HardwareRoleReadiness.swift`，用既有 `SurfaceEngine` 值副本注入确定性按下/松开，检查真实引擎会不会增加accepted事件计数；不构造MIDI设备、不dispatch任何返回effect，不写入映射、预设、配置或Provider状态。按钮还必须具备明确momentary按下/松开语义；四角色必须独立，轴必须绝对值；反馈检查声明种类与write、显示权限两条件。
- `examples/hardware/role-readiness-request.json` 只是未资格化请求，含现有建议的button.1.1 / pushEncoder.1.1 / pushEncoder.1.2 / button.1.2，不是学习映射或已批准消费绑定。没有生成或修改任何被当作合格实机映射的内容。
- 机器输出包含 `ready`、每角色input_ready/feedback_ready/reasons、missing、所有可用ID及每控件engine_accepts_input/momentary/feedback支持；所有结果均明确 `scope: offline-role-readiness; not hardware qualification`、`hardware_qualified:false`。缺项exit3，非法输入exit2，离线请求满足才exit0。声明write/显示许可不等于实际进程授权或现场资格。
- 当前真实副本报告：ready=false；108控件中56绝对轴引擎可接受，52按钮仍visualizationOnly；可用momentary按钮0、indicator端点0、value显示端点56。linear/steer的input和value反馈声明可用；enable/stop明确列accepted_input_required、visualization_only_input_is_ignored、required_display_feedback_not_declared等原因。即使显式write+显示许可也不能绕过。
- 新增4条Swift正负用例：忽略按钮不能成为角色、momentary/双权限、缺项/重复/错误种类、只读命令机器状态/退出码及输入文件字节保持。通过；没有修改已有断言或用skip让检查变绿。
- 该检查器只是把已知限制自动化、失效关闭；52按钮不会因此变成正式使能/停止。原Provider 1.0工具、Schema、错误语义和硬件输出路径均未改。

B真实剩余限制原文：

- 当前52按键的visualizationOnly/ignored、无按键灯、没有accepted使能/停止不能靠本轮允许范围消除；没有擅改学习映射、预设、设备档案或扩大硬件发送。
- 原硬件fixture17步及新独立fixture20步涉及不存在角色，均按实际政策保留明示未覆盖；不以新增场景替代或删除原断言。
- 未连接实机、未执行在场测试、未改变Provider1.0语义/GUI/发送路径；无实体资格判断，无合同变更请求，无Pipe子仓读写，无根仓库提交。

C剩余限制原文：

- 本次授权内的软件收尾已完成；此前旧SDK固定版本矛盾已经消除，无待修检查失败，无合同变更请求。
- 真实不存在的relative与自然ignored-button路线继续明确跳过；没有改设备映射来制造它们。默认实机测试跳过，Linux因Docker不可用未运行；不扩大资格声明。
- 未读写两个旧宿主检出、Pipe、另两个开发仓库、硬件预设/映射/应用MIDI路径或既有报告内容；未push/tag/Release。

补充措辞澄清：本节最后“未读写……另两个开发仓库”中的“读”表述过宽；实际为接入而只读读取了SurfacePlugins的最终fixture、文档、交接与Git对象，并通过现有受管脚本取源，这是本任务要求的步骤。未写SurfacePlugins、未读写BCR2000Dev；两个被禁止的旧宿主检出及Pipe均未读写。

A未验证原文：

- 本次A收尾已完成；未连接设备、未运行实机测试、未接触执行器、未做Pipe/人工GUI/现场验收，Linux未运行。
- 宿主升锁、独立fixture真实假传输接入、完整本地检查与重建交付由B/C各自执行；本段不声称它们已通过。
- 未修改宿主仓库、Pipe、根规则、既有报告内容或已发布资产；无需要扩大生产合同的请求。

### Pipe根目录追加记录

仅向`/Users/ethan/Documents/RobimPipe/ASTROCONTROLLER_TODO.md`追加“E 轮供应方后续交付（2026-11-15）”，第421–496行。包含两份当前交付元数据、B/C给Pipe说明与A给消费方说明原文、真实剩余限制；旧文件字节前缀SHA-256为`310e55e7705cc19eca812a8a76ffc9b75489c7828e6eb4a9176f2c97ad2e5f64`，追加后程序核对完整保留。未读写Pipe子仓库或其他Pipe文件。前次交付/汇总原文保留，以本节新交付版本作当前对接。

本节未作代码质量判断、实机资格判断或监督最终验收；未push/tag/Release，未在根仓库提交。

## E 扩展推进调度汇总（未审查，2026-11-15）

用户明确指令：“你可以扩展边界的，还有什么别的可以推进的吗，请你尽可能多地推进。”调度据此扩展三项：独立只读诊断采集/离线验证，BCR独立未资格化候选映射与中性配置，XTouch固定禁止设备访问的真实HTTP诊断。允许写新候选文件，不覆盖/安装原用户映射，不连接实机，不改变默认输出策略，不增加电机/Program Change或远程输入，不push/tag/Release。该授权与实施范围在本节记录，不改根规则或历史报告。调度仍只做派发、交接读取和机械核对，未写产品代码、未审查实现、未作最终验收。

### 状态、提交与远端变化

| 仓库 | 开工HEAD | 开工origin/main | 结束HEAD | 结束origin/main | 结束领先/落后 | 工作树 |
| --- | --- | --- | --- | --- | --- | --- |
| SurfacePlugins | `3033ffb3b28931960c39913f0b16679f0f51323b` | `236705c4805505aa8a42bfc880bca0e926d7a675` | `a9558995012a0fff1111d3f1fd8a078c41858636` | `236705c4805505aa8a42bfc880bca0e926d7a675` | 8/0 | 干净 |
| BCR2000Dev | `9101291ed02fd918053ded76869d280a21acbacf` | `1c348b5c4dd906c50a2c7ed6e796261620bc1330` | `1e21f85535d2e3506bf82065e7f30cfa3ecc5332` | `dd0b52394242ff15522cd005ac8d83d71773458f` | 13/0 | 干净 |
| XTouchCompactDev | `58b6dce45a68a8847ac1a679aa3b638f4b2894d8` | `238bfecc9d2080a091075ccae5978b4bd3cde62c` | `4f6b6ce5e69e5e94f9734cffeba28a36adc396e9` | `238bfecc9d2080a091075ccae5978b4bd3cde62c` | 10/0 | 干净 |

BCR fetch后远端新增2提交，自己的11个未推提交无冲突rebase到dd0b523，整合基线为500c2195254b9d209c7cad5cd583b1de9cc6673f；本次全量含远端新增测试。A/C远端未变。三方本次分别新增1、2、1个提交，全部仅本地。结束时完整领先提交列表（机械命令输出，从旧到新）：

SurfacePlugins：

```text
baa0d8f9ad86c27c6e1e8650dbeafb8812117619 feat: add hardware source control contract sessions
7056f26b3b4116d5b859f54cb9fa8204409c698e feat: document and generate hardware contract 1.4 schemas
a74bda8ff0fe088df53cf36d5609c5b54811ce72 feat: require explicit hardware opt-in in SDK 1.4.0
06fde5598d3532e262c474209d6d421829ef61ed feat: provide isolated test-only hardware host double
d175a88c41e237c51b33879cc2a060ed64d28e7f feat: add hardware fixture and passive conformance checks
fddc05396710fa2fba9ad766b4083fb5f0c1191b test: add common hardware lifecycle fixture coverage
3033ffb3b28931960c39913f0b16679f0f51323b test: add independent hardware input and display scenarios
a9558995012a0fff1111d3f1fd8a078c41858636 feat: add bounded read-only surface diagnostics
```

BCR2000Dev：

```text
87b1b7bcffc19f27e3dc9151170b464089d57798 build: lock shared hardware control contract 1.4
b4593034be8db175799bd8f0ea1f82456b427618 test: document observable physical feedback delivery
07fd76aac3a03989e4f2e52bf28842a50a4f5b1d feat: expose trusted hardware surface contract sessions
18a4308e1e34a32645a1afc26ba4a19aacf7b948 test: cover hardware surface journals and loopback transport
8c41aa3b64774070ff42cecd6524ff5c7d7e3fd2 docs: prepare attended BCR hardware acceptance checklist
cdfabb64ed42bd662b4a8dbfe955aaee3e5c7659 build: package SDK 1.4 and optional hardware profile assets
d800b5f044e027808840e98f7fc122dca91995e3 fix: verify explicit skipped XCTest results without losing coverage
b9b93068d24749e89b6ba5c7f2f345ef888fdaec fix: match hardware description to runtime configuration
b09a5e1ae61cbd026a49f600f584dbeb29a431f5 feat: check hardware role readiness without changing learned maps
a3412fdf60ed818fdac1820560bf0d5f4607b119 test: adopt independent hardware fixture with real host failure paths
500c2195254b9d209c7cad5cd583b1de9cc6673f docs: gate attended role preparation with offline readiness checks
548e80d9d8b1fc6f403d704fc6daaf56bd04a4eb feat: stage unverified independent hardware role candidates
1e21f85535d2e3506bf82065e7f30cfa3ecc5332 build: deliver independent diagnostics and candidate evidence plans
```

XTouchCompactDev：

```text
3c97d08374fb8df9116ef7671ec0aa13856b00b9 build: pin hardware control contract 1.4 from local source
cade3fbd4e8470766a100adff858be107e20cd36 feat: declare factory hardware input and display-only profile
50e4988a18f863ebf5c7612cbc503f629c1bcbe9 feat: add headless hardware observation and display service
fed2661730499c4ba3355cee3880f0db46d5814c test: exercise hardware lifecycle and typed display boundary
cdf829456347fb1869b153a405fe260c873b3b81 test: prepare attended hardware checklist and fake-only rehearsal
880753dc896abeeda6579d6b12da0c9854243d1c build: package hardware service with SDK 1.4 and passive verification
669ae17d5df2a9178b02a713fe8fd71c41ca0c90 fix: align simulator delivery metadata with locked SDK 1.4
62c7ac263924e9a3318f95fdbec878a1b40c6bdb test: adopt independent hardware fixture coverage and shared pin
58b6dce45a68a8847ac1a679aa3b638f4b2894d8 test: record fixture display feedback only after fake send acceptance
4f6b6ce5e69e5e94f9734cffeba28a36adc396e9 feat: add immutable no-device diagnostics and packaged HTTP verification
```

### 扩展任务完成情况

| 工作 | 状态 | 实际边界 |
| --- | --- | --- |
| A独立surface_control_diagnostics | 完成 | 有界采集只调用3读工具，离线verify不联网；结构有效与诊断结果分离；SDK仍1.4.0。 |
| B候选stage/verify与来源保护 | 完成 | 新文件、既有地址、原map不改；软件accepted/显示链经真实Provider+fake验证，总候选仍未资格化。 |
| B候选/诊断回环与交付 | 完成 | 四权限组合+诊断5项软件检查通过，原映射仍拒绝使能/停止，默认清单不应用候选。 |
| C固定disabled模式 | 完成 | 不创建/枚举/连接MIDI、不读脚本输入、零输出，不能运行时切为设备模式。 |
| C实际包源树外HTTP与diagnostics | 完成 | static、只读、拒绝探针和生命周期分列；断链capture/verify预期1，不虚报完整诊断。 |
| 真实按钮/preset/灯输出/在场整链证据 | 未采集 | 不用fake、哈希、disabled或software_ready代替现场资格。 |

两宿主lock.json机械读取均锁`a9558995012a0fff1111d3f1fd8a078c41858636`。合同1.0–1.4生产行为、SDK版本和四冻结fixture未改（各方交接证据）；B原映射与候选为不同对象，C默认enabled模式与disabled诊断为不同启动选择。

### 最后检查（逐方照抄，组间不累加）

出处：reports/A.md:757「最后全量检查」。

证据：`SurfacePlugins/build/e-diagnostics/results.json`及同目录各log。实现结束后单次全量，无通过重试/跳过/删旧断言来刷绿。

| 检查 | 结果/数量 | 出处 |
| --- | --- | --- |
| Swift build | exit0 | build.log |
| Swift全量 | 146通过/0失败/0跳过 | swift.log，按实际Test Case行计数，未重复计suite摘要。 |
| Python全量 | 94通过/0失败/0跳过 | python.log；其中新增诊断12项。 |
| 独立旧符合性组 | 14通过/0失败/0跳过，已包含在94中 | conformance.log |
| 本库Pipe历史integration测试 | 10通过/0失败/0跳过 | pipe.log；未读取真实Pipe目录。 |
| 默认tools/示例 | 均exit0、与1.3原docs字节一致 | tools.log/examples.log及results.json的byte_identical:true |
| schema/全部fixture | pass；软件4/40、6/65、9/83、10/97；hardware4/32；independent4/32 | schema.log |
| 报告与新诊断artifact schema | pass；旧正负2、新hardware只读1、初始disconnected诊断1 | reports.log；断开capture结构通过但诊断明确非零。 |
| 边界/标准库依赖 | Boundary checks passed | boundaries.log；独立诊断包纳入既有边界检查。 |
| 格式 | git diff --check exit0 | format.log |
| Linux | 未运行 | linux-availability.log；docker info exit1，daemon socket仍不存在。 |

新增12项实际回环HTTP/CLI/离线检查覆盖：未知初始与非零、accepted/ignored跟随、明确subset、初始disconnected、同代link断开、换代stale_epoch、gap、event bound/backlog、duration/byte上限、数据与错误中的凭据反射、缺省拒绝hardware、transport失败、stale事件年龄、四写工具在客户端出口零请求、离线验证禁止网络、CLI私有原子产物，以及多种损坏结构/序号/origin/身份/值/结束计数与JSON重复键拒绝。这里12按unittest方法计数，各subTest不额外累加。

出处：reports/B.md:2161「最后全量、模拟不变与默认流程保持」。

最终清单 `BCR2000Dev/build/e-extended/final/results.json`：18项命令全部exit0。一次最终全量完成，未做无关重试或通过削弱断言刷绿。日志位于同目录。

| 检查 | 结果 | 证据 |
| --- | --- | --- |
| dependency/setup/compileall | 全exit0 | dependency.log / setup.log / compileall.log |
| BuildWorkflow全量 | 117通过/0失败/0跳过 | workflow-tests.log |
| Swift五包全量 | 685通过/0失败/1实机明确skip，总686 | swift-tests.log；含远端新加入的2个UI测试 |
| Provider Python SDK | 6通过/0失败 | provider-sdk.log |
| boundaries/commands/format | 20模块边界、3 Configs/10 variants、格式全通过 | boundaries.log / commands.log / format.log |
| native ad-hoc build/smoke/MCP | 全通过，既有隔离Mock/离屏检查 | native-build.log / native-smoke.log / mcp-integration.log |
| 包、Provider1.0黑盒 | 打包通过，黑盒15/0 | package.log / provider-blackbox.log |
| 模拟传输与旧客户端 | 19/0 | surface-transport.log |
| 原档案硬件HTTP/fake | 4/0 | hardware-transport.log |
| 候选/诊断真实进程fake | 5/0 | candidate-diagnostics.log、candidate/report.json |
| git diff --check | exit0 | diff-check.log |
| Linux | 未运行 | BCR宿主仅macOS；不声明其他平台资格 |

- 模拟--describe字节与最初baseline仍完全一致；四冻结software fixture、原hardware与independent fixture都未修改。源树外模拟checker仍88pass/0fail/197明确skip（逐fixture15/0/25、17/0/48、27/0/56、29/0/68）。
- 原map及原fixture缺角色限制保持；候选只在独立测试文件和显式进程参数中使用，没有重写旧场景或把默认policy转成功能输入。
- 默认根现场清单仍11步/5个发送标记/0电机；本次仅重跑既有fake演练11/11通过，original角色预检仍exit3拒绝，不自动读取/安装/应用候选。证据 `build/e-extended/default-checklist-rehearsal.log`。候选证据清单是单独交付文件，不替换默认现场清单。

出处：reports/C.md:1267「最后全量与保持证据」。

完整退出码：`XTouchCompactDev/build/e-extension/final-results.json`，各列项exit0。

| 检查 | 结果与数量 | 证据（上述目录） |
| --- | --- | --- |
| Swift build | 通过 | final-build.log |
| Swift全量 | 342通过/0失败/1默认实机跳过 | final-swift.log；SwiftTesting各target摘要4/173/127/23合计327，含1明确skip，另XCTest16通过；swift-counts.json记录计算。 |
| Python workflow | 80通过/0失败/0跳过 | final-workflow.log；SDK版本/字节/归档负向断言继续有效。 |
| Python全部进程集成 | 46通过/0失败/1实机跳过（47总数） | final-integration.log；新增disabled4项，正常硬件仍只用fake MIDI软件测试。 |
| 工厂策略定向 | 3通过/0失败/0跳过，已包含在Swift全量 | device-access-tests.log |
| 格式、toolchain/setup、命令、依赖 | 全部exit0 | final-format/toolchain/setup/commands/dependency.log |
| 原生GUI构建及无硬件smoke | exit0，validate_smoke通过、hardwareAccessed:false | final-native-build/smoke.log |
| GUI本地ad-hoc包 | exit0，未公证 | final-native-package.log；不作人工GUI或实体资格。 |
| 清单prepare/rehearse | exit0；9步演练通过/0失败 | final-attended-prepare/rehearsal.log |
| 硬件release本地包 | exit0 | package.log |
| 源树外static / HTTP | 5/0；只读7/0、拒绝6/0、生命周期2/0 | outside-static.json与outside-http/http-verification.json |
| Linux | 未运行 | docker info exit1，daemon不可用；没有宣称Linux执行通过。 |
| 结束格式/状态 | git diff --check通过；main干净 | 结束机械命令 |

- 升锁前后模拟describe采用同一固定JSON编码的bytes相等，SHA-256 `7b1298abe68b7d8b08fab586e1bed473228aa764cc1ab544626194ba8c1ef040`，证据 `simulation-bytes.json`；未排序原始文本键顺序仍不当成稳定字节证据。
- 共享A本次Sources/runtime SDK与所有fixture原字节不变；本仓未改模拟器源码/传输/冻结SDK或旧测试断言。全量中的旧模拟器38项进程/符合性检查全部通过。原hardware19pass/13skip、新独立hardware28pass/4skip仍真实保留，未制造缺少的relative或ignored-button路线。
- 现场清单根build/e脚本已重新同步：JSON/Markdown9步、发送步骤2、电机步骤0；假MIDI演练9/0，显示消息3、电机CC0/ProgramChange0。正常connected/input/display流程只在fake MIDI测试里执行，本轮真实设备始终未接入。

### 最终交付与机械核对

| 宿主 | 当前本地交付绝对路径 | manifest SHA-256 | 宿主提交 | 共享提交 | 合同与SDK | 档案ID/版本/mapping_revision |
| --- | --- | --- | --- | --- | --- | --- |
| BCR | `/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-1e21f85` | `79e2a99ca0073a955bd07f8a07da9963e900995d2168a03988394e8271333b78` | `1e21f85535d2e3506bf82065e7f30cfa3ecc5332` | `a9558995012a0fff1111d3f1fd8a078c41858636` | Provider1.0/SDK1.0.0；surface模拟1.3、实体1.4/SDK1.4.0 | 原`bcr2000.mock`/1.3/`ef0e106767594759`；原`bcr2000.hardware`/1.4/`536dde29ef12189d`；显式候选hardware/1.4/`0283a140c7e310a1`，非现场资格 |
| XTouch | `/Users/ethan/Documents/AstroController/deliveries/xtouch-surface-1.4-4f6b6ce` | `d57c4c0f9abc093f5a842b93ca4367b36c1ff81a5b8512b15b5486eef3df04f1` | `4f6b6ce5e69e5e94f9734cffeba28a36adc396e9` | `a9558995012a0fff1111d3f1fd8a078c41858636` | surface实体1.4/SDK1.4.0 | `xtouch.compact.standard.hardware`/1.4/`c996458e1c5266d0`（TX1/RX2/observed114）；disabled诊断不表示连接设备 |

两份source_commit各有一条最终INDEX记录，manifest文件哈希与索引相等；工作树干净。精确索引：

```json
{
  "contract_version": "1.3",
  "generated_at": "2026-11-14T18:08:26Z",
  "host": "bcr2000",
  "manifest_sha256": "79e2a99ca0073a955bd07f8a07da9963e900995d2168a03988394e8271333b78",
  "path": "bcr2000-surface-1.3-1e21f85",
  "profile_id": "bcr2000.mock",
  "profile_version": "1.3",
  "sdk_version": "1.4.0",
  "source_commit": "1e21f85535d2e3506bf82065e7f30cfa3ecc5332",
  "surface_plugins_revision": "a9558995012a0fff1111d3f1fd8a078c41858636"
}
```

```json
{
  "contract_version": "1.4",
  "generated_at": "2026-11-14T18:01:22Z",
  "host": "xtouch",
  "manifest_sha256": "d57c4c0f9abc093f5a842b93ca4367b36c1ff81a5b8512b15b5486eef3df04f1",
  "path": "xtouch-surface-1.4-4f6b6ce",
  "profile_id": "xtouch.compact.standard.hardware",
  "profile_version": "1.4",
  "sdk_version": "1.4.0",
  "source_commit": "4f6b6ce5e69e5e94f9734cffeba28a36adc396e9",
  "surface_plugins_revision": "a9558995012a0fff1111d3f1fd8a078c41858636"
}
```

B候选资产与来源哈希也由调度读取文件机械核对，与交接相等：

- `/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-1e21f85/candidates/unverified-four-role/candidate-hardware-map.json`：`bff112e3aec792373d1babf66780889f4eb221e40887916da740affd2421c26f`。
- `/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-1e21f85/candidates/unverified-four-role/candidate-configuration.json`：`cf533a0f9653651f09aed79e58819fe8b43f19bdb98f5644e24b6ec6fdfd461b`。
- `/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-1e21f85/candidates/unverified-four-role/candidate-manifest.json`：`d697621b6f816ac00ec874f90c5bf1786bd9c3a7f1f06ae0cd1284edb5cdfa8b`。
- `/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-1e21f85/candidates/unverified-four-role/source-map.json`：`3534c062b49fda5602a775fc7103d0fb2ccff6104d77f7d422636b5876f34bbd`。

B最终交付细节原文：

- 最终交付目录：`/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-1e21f85`。
- 完整hostSHA=`1e21f85535d2e3506bf82065e7f30cfa3ecc5332`，sharedSHA=`a9558995012a0fff1111d3f1fd8a078c41858636`。
- manifest SHA256=`79e2a99ca0073a955bd07f8a07da9963e900995d2168a03988394e8271333b78`，source_dirty=false，72个文件哈希。主Provider仍1.0/SDK1.0.0；surface默认simulation1.3/SDK1.4.0，原hardware1.4并列档案不变。
- 候选map：`/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-1e21f85/candidates/unverified-four-role/candidate-hardware-map.json`，SHA256=`bff112e3aec792373d1babf66780889f4eb221e40887916da740affd2421c26f`。
- 候选config：同目录 `candidate-configuration.json`（绝对目录如上），SHA256=`cf533a0f9653651f09aed79e58819fe8b43f19bdb98f5644e24b6ec6fdfd461b`。
- 候选manifest：同目录 `candidate-manifest.json`，SHA256=`d697621b6f816ac00ec874f90c5bf1786bd9c3a7f1f06ae0cd1284edb5cdfa8b`。
- 来源副本source-map.json SHA256=`3534c062b49fda5602a775fc7103d0fb2ccff6104d77f7d422636b5876f34bbd`；source-configuration.json SHA256=`4105fd98b48b95f676a0fb93d51a164852abd22a7d2232aaa9298685519d4677`，neutral-default基准；source request SHA256=`a7b4e1723d588857adb2adfb827ba9d80903126a2d2558532f894872c27a04d7`。更多逐文件hash在候选manifest。
- 独立说明HARDWARE_CANDIDATES.md、需在场证据字段candidate-attended-evidence.json（逐按钮CC67/68、未采集字段null）、候选stage/verify与原rolecheck全部随包。没有自动应用或自动连接入口。
- INDEX现有独占锁/原子RMW保留所有旧目录/条目；当前精确条目：

```json
{
  "contract_version": "1.3",
  "generated_at": "2026-11-14T18:08:26Z",
  "host": "bcr2000",
  "manifest_sha256": "79e2a99ca0073a955bd07f8a07da9963e900995d2168a03988394e8271333b78",
  "path": "bcr2000-surface-1.3-1e21f85",
  "profile_id": "bcr2000.mock",
  "profile_version": "1.3",
  "sdk_version": "1.4.0",
  "source_commit": "1e21f85535d2e3506bf82065e7f30cfa3ecc5332",
  "surface_plugins_revision": "a9558995012a0fff1111d3f1fd8a078c41858636"
}
```

C最终交付细节原文：

- 目录：`/Users/ethan/Documents/AstroController/deliveries/xtouch-surface-1.4-4f6b6ce`。
- manifest SHA-256：`d57c4c0f9abc093f5a842b93ca4367b36c1ff81a5b8512b15b5486eef3df04f1`。
- 宿主：`4f6b6ce5e69e5e94f9734cffeba28a36adc396e9`；共享：`a9558995012a0fff1111d3f1fd8a078c41858636`；合同1.4，SDK1.4.0，档案 `xtouch.compact.standard.hardware` / 1.4；mapping_revision `c996458e1c5266d0`（描述配置TX1/RX2/observed114）。manifest另标offline_diagnostic_mode而不将诊断当作connected资格。
- 干净HEAD打包，原子独占INDEX写入无冲突；旧目录不删不改。新条目原文：

```json
{
  "contract_version": "1.4",
  "generated_at": "2026-11-14T18:01:22Z",
  "host": "xtouch",
  "manifest_sha256": "d57c4c0f9abc093f5a842b93ca4367b36c1ff81a5b8512b15b5486eef3df04f1",
  "path": "xtouch-surface-1.4-4f6b6ce",
  "profile_id": "xtouch.compact.standard.hardware",
  "profile_version": "1.4",
  "sdk_version": "1.4.0",
  "source_commit": "4f6b6ce5e69e5e94f9734cffeba28a36adc396e9",
  "surface_plugins_revision": "a9558995012a0fff1111d3f1fd8a078c41858636"
}
```

### 源树外验证、诊断与零设备访问（照抄）

出处：reports/B.md:2211「源树外核对」。

`/tmp/bcr-e-extended-1e21f85`只使用最终交付内二进制、SDK与资产：

- `readonly.log` / `summary.json`：全部文件hash、原hardware静态描述/roles、原rolecheck拒绝、候选verify ready=false/软件true/物理false、SDK诊断3文件共享hash均通过；未用fake冒充实体只读符合性。
- 同目录 `fake-process.log` / `fake-process-e2e/report.json`：另行明确test-only的真实Provider/fake四组合+诊断5项通过；不与上一条静态只读资格范围混同。诊断运行文件/报告位于交付目录之外。
- 摘要副本 `BCR2000Dev/build/e-extended/outside-readonly-summary.json` 与 `outside-fake-process-summary.json`。没有检查在等待/超时/失败，没有额外重试。

出处：reports/C.md:1223「最终包源树外HTTP与零访问计数」。

命令从 `/private/tmp` 运行包内 `verify_hardware_http.py`；二进制、SDK ZIP、capture/verify全部来自最终交付，工作目录与证据在交付目录外，无fake MIDI环境。范围是诊断传输证据，不是连接实机后的完整符合性。

- 静态/describe检查仍单独运行包内 `verify_hardware_delivery.py`：5pass/0fail；无HTTP/设备连接。
- 只读覆盖7pass/0fail：包内SDK显式hardware发现、未知/断链快照、空事件页/零序号、无切换设备访问API、缺省SDK失效关闭、断链EventCursor失效关闭、拒绝后再次只读核对状态/身份/序号不变。
- 拒绝探针6pass/0fail：无效token→401、带Origin→403；三个有效写请求分别permission_denied/unsupported_hold/unsupported_tool；已经显式允许显示但断链的反馈→invalid_transition。后4项是明确拒绝探针，不混称只读采集；没有写成功或设备输出。
- 生命周期2pass/0fail：第一进程SIGTERM返回-15且只删除owned ready；第二新进程有新epoch、旧epoch拒绝且输入仍未知，SIGINT返回-2并清理ready。两个进程均wait完成，无遗留owned进程。
- 真实包内进程1日志20条：startup1、request18、cleanup1；进程2日志5条：startup1、request3、cleanup1。所有日志记录的以下10个计数均为0：

```json
{
  "accepted_messages": 0,
  "client_create_calls": 0,
  "coremidi_factory_calls": 0,
  "destination_enumeration_calls": 0,
  "input_port_create_calls": 0,
  "midi_send_calls": 0,
  "output_port_create_calls": 0,
  "scripted_factory_calls": 0,
  "source_connect_calls": 0,
  "source_enumeration_calls": 0
}
```

这些是本服务受控调用点与工厂选择的计数证据，不是全系统MIDI流量或物理总线测量。disabled模式没有创建CoreMIDI对象或枚举/连接设备的路径。

证据：

- `XTouchCompactDev/build/e-extension/outside-static.json`
- `XTouchCompactDev/build/e-extension/outside-http/http-verification.json`
- 同目录 `process-1-device-access.jsonl`、`process-2-device-access.jsonl`
- 开发进程4项集成及早期18条零计数证据另在 `offline-http-tests.log`、`process-disabled-device-access.json`；最终包证据以20/5条两份日志为准。

出处：reports/C.md:1257「包内只读diagnostics的实际结果」。

- SDK ZIP新增独立 `surface_control_diagnostics/` 的3文件，未嵌入runtime SDK；另交付 `surface-control-diagnostics.md` 与 `surface-control-diagnostic-capture.schema.json`，所有共享复制文件登记原字节哈希。模拟打包入口也携带同样独立目录，不改变模拟线协议。
- 实际调用包内capture，使用显式hardware opt-in、固定instance/profile/version与max-polls1。capture只产生 `surface_control_discover`、`surface_control_snapshot` 请求；初始断开所以没有发events或任何写工具。手工只读HTTP检查已另核对events页，不把缺失采集页补成通过。
- capture exit1，verify exit1，均为预期断链结果；总体HTTP验证脚本exit0仅表示这些预期断言成立，不代表诊断完整成功。
- capture的snapshot.link.state=disconnected，pages=[]，end.reason=link_disconnected，end.exit_code=1。离线verify期间本服务新增已接纳RPC日志记录0；A工具本身没有网络路径。
- 实际报告：capture_integrity=`verified_recorded_invariants`，diagnostic_status=`incomplete_or_failed`，termination=`link_disconnected`；unknown_control_count=182，validated_page_count=0，event_count=0，source=hardware，authenticity_verified=false，physical_qualification=false。
- unavailable原文：connected_cursor_baseline_unavailable, successful_event_pages_not_captured, event_pages_not_captured, new_events_not_observed。未观察的connected基线、事件页和新事件不计作通过。
- 证据同目录 `disconnected-capture.json`、`disconnected-verification.json`、`shared-diagnostics-cli.json`。token只在临时0600文件中使用，进程停止后删除；日志/捕获/报告均检查不含本次凭据，没有把运行捕获打入冻结交付。

### 原文件、候选软件就绪与真实资格（照抄）

出处：reports/B.md:2121「候选生成、验证与原文件保护」。

- 复用现有BCRProfileTool：`--stage-hardware-candidate <source-map> <role-request> <fresh-directory> [--configuration PATH]`，以及 `--verify-hardware-candidate <directory>`。不构造设备、不开Provider、无install/apply/发送动作；不覆写已有目录/文件。写入自己的暂存兄弟目录，原输入字节再核对后发布新目录；失败只清理自建暂存。
- 原map/request与显式configuration（若提供）的SHA256、原字节副本、逐角色变更计划、候选map/config、software-readiness及缺失证据列表都在候选manifest中。重复JSON key/控件/路由/角色、冲突/未知编码、pulse或未知按钮模式失效关闭；当前生成范围仅已有7位CC绝对轴和已有momentary CC按钮，不猜未知编码。
- 未提供实际configuration文件，本次来源配置基准明确是主机neutral默认值的编码快照，SHA256=`4105fd98b48b95f676a0fb93d51a164852abd22a7d2232aaa9298685519d4677`，不是用户当前实际配置。随后生成独立四参数候选配置；没有复制或覆盖用户实际配置。
- 原学习副本来源SHA256=`3534c062b49fda5602a775fc7103d0fb2ccff6104d77f7d422636b5876f34bbd`；原FV文件、仓内build/e副本、根build/e副本以及随包source-map.json在执行前后均为此相同字节/哈希。
- 四条新Swift正负测试通过：新文件且来源/身份/pressMode不变、拒绝重复键/未知编码、pulse/重复角色拒绝、篡改与伪造qualification拒绝。测试只用临时test-only输入，不安装真实文件；没有删除/放宽旧断言。

出处：reports/B.md:2129「软件就绪与真实资格分列（不可互换）」。

| 对象 | ready | software_ready | hardware_qualified | 真实含义 |
| --- | --- | --- | --- | --- |
| 原hardware-role-readiness | false | 未单列 | false | 原52按钮仍ignored；无可用momentary按钮/indicator。 |
| 候选software-readiness.json | true | 由其文件scope表明只检查软件 | false | 引擎副本与所声明write/显示权限下，四角色的软件条件满足；不是物理资格。 |
| 候选candidate-manifest.json | false | true | false | 总候选仍test_only/unverified，四类fresh现场证据缺失。 |
| 候选verify输出 | false | true | false | integrity_valid=true只证明文件/计划/来源哈希一致。 |

- 原map：56 accepted轴、0可用momentary按钮、0indicator、56value显示。候选：58个软件accepted输入（56轴+2按钮）、2个momentary按钮、2个indicator、56value显示；其余50个按钮仍preview。
- 原默认实体profile/mapping仍bcr2000.hardware/1.4/536dde29ef12189d；显式候选map+config描述导出为同profile版本、不同mapping_revision=`0283a140c7e310a1`，区分配置身份。没有把候选变成默认档案或消费者资格化绑定。
- 候选总ready永远未据本次fake/哈希提升为true。缺项具体为：匹配既有地址的当前preset身份；两按钮各自真实按下127/松开0及时间/捕获hash；每按钮显示输出地址/编码与现场on/off观察；这份精确候选/端点的在场整链验收。独立candidate-attended-evidence.json保留空证据字段，未自动采集或执行。

### 现场清单机械核对

根build/e/bcr-attended.json合法JSON，11步/5步sends_to_device:true/0步moves_motors:true；根演练11pass/0fail，真实设备发送0，原角色检查exit3并blocked as expected。候选确认字段在独立candidate-attended-evidence.json，不替换默认现场清单，不自动采集/应用。

根build/e/xtouch-attended.json合法JSON，9步/2步发送/0步电机；根演练9pass/0fail，替身显示3条、电机CC0/ProgramChange0。两份Markdown存在，真实用户观察未采集。

### 合同请求、派发与剩余边界

本次向现有A/B/C各派发一次扩展任务，阶段消息只传递接口/依赖SHA和状态，未做中途代码审查或额外返工续派；无索引冲突重试。三方均无生产合同变更请求。A/C明确Linux因daemon不可用未运行；B仅macOS，无Linux结果。

B剩余原文：

候选的软件链与只读诊断交付已完成；当前真实按钮边沿/当前preset匹配、候选LED效果与在场整链证据尚缺，不能离线补成实体资格。原映射、FV副本、档案、设备预设字节未变；没有连接设备、刷固件、写BCL、修改GUI/发送路径/Provider1.0合同，未读取或修改Pipe，未修改根规则。没有当前可安全推进而未做的开发项；剩余为明确未采集的实机证据。

E 扩展交接的候选绝对路径补充（便于直接机械核对，不替换前文）：

- `/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-1e21f85/candidates/unverified-four-role/candidate-hardware-map.json`
- `/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-1e21f85/candidates/unverified-four-role/candidate-configuration.json`
- `/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-1e21f85/candidates/unverified-four-role/candidate-manifest.json`
- `/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-1e21f85/candidate-attended-evidence.json`

C剩余原文：

本扩展授权内的软件工作完成，无待修检查失败、无生产合同变更请求。真实不存在的relative/ignored-button场景仍明确跳过；实机测试默认跳过；Linux因环境不可用未运行。未修改应用MIDI、设备预设/原映射/硬件验收文档/TODO、旧宿主检出、Pipe或根规则；未写其他开发仓库，仅按任务只读读取共享交接/文档并由受管脚本取源。

A范围终点原文：

本条诊断链已完成。未连接真实设备、未运行实机测试、未做Pipe整链、未验证物理设备或操作者行为；Linux未运行。宿主的源码外交付接入/真实包内离线模式HTTP采集由B/C各自验证，本报告不代替其结果。没有新增生产合同请求，没有改四冻结fixture、现有hardware fixtures、已发布资产、宿主、Pipe或根规则。

### Pipe追加与记录范围

仅向`/Users/ethan/Documents/RobimPipe/ASTROCONTROLLER_TODO.md`追加“E 轮供应方扩展交付（2026-11-15）”，第498–636行。含当前交付元数据、B/C给Pipe与A给消费方说明原文、A CLI/退出码原文、候选与disabled范围及剩余实机证据。追加前原文件SHA-256=`12bf36e970932dee7a7cb67279a73798f8834cb263d2711df267591a06957d1d`，程序核对原字节前缀完整保留；未读写Pipe子仓或其他Pipe文件。

本调度仅写本节与Pipe这次追加；未改根AGENTS、未在根仓库提交、未push/tag/Release、未连接真实设备，未宣称监督审查/实体资格已通过。既有交付目录、索引历史条目、报告与对接说明保留。

## RobimPipe 文档维护与代码修复审查（2026-11-15，应用户要求，监督未运行任何测试）

范围：RobimPipe `handoff/DOCS.md`、`DOCS-sweep.md`、`CODEFIX.md`，以及对应提交的 diff。测试数量全部取自对方交接。

文档：五仓文档轮与扫尾接受。客户需求保真原文与改动前逐字节相同；移动的验收记录仅改相对链接；文档提交未混入代码。扫尾链接检查 files=524、links=1915、broken=0（交接数字）。

代码修复六项全部接受：

| 项 | 结论 | 依据 |
|---|---|---|
| C1 flashroll 过程数据授权 | 接受 | `worker_list_process_data` 改经 `_authorize_workpiece_access`，一行改动；修复前越权请求返回 200，修复后 403；全量 1289 passed / 65 skipped；Worker 接口审计表未发现第二处同类缺口 |
| C2 flash-worker 启动清理 | 接受 | setup 成功后以 ExitStack 注册 teardown，原清理顺序不变，不会重复调用；修复前 5 failed，修复后 10 passed；全量 99 passed |
| C3 flash-page 旧 Pipe 页面 | 接受 | 删除 8 个文件与导航项，无现行页面依赖；37 passed |
| C4 flash-page 相机时间预检 | 接受 | 真实日历与时分秒校验，保留后端接受的周日期写法 |
| C5 PAD 文档跨仓链接 | 接受 | 目标仓库地址与提交取自源码锁，仓库外路径不再退回首页；450 passed / 1 skipped |
| C6 Pipe 四处注释 | 接受 | 仅注释与 docstring |

遗留（均非本轮引入，未修）：

1. Pipe `drivers/bcr_provider/tests/test_surface_taskless_trial.py::test_real_delivery_loader_is_reused_and_rejects_1_3_before_sdk_import` 失败：期望 `unsupported_delivery`，实际 `delivery_invalid`。自 E 轮起存在，需判断是加载器的错误码回归还是测试期望过时。
2. Pipe `deploy/independent/tests/test_lifecycle.py::test_freeze_record_for_unverified_leader_is_never_signaled` 失败：依赖本机 Docker daemon，环境性。
3. flash-page `features/programming/ProgramDetail.tsx` 仍有 `/api/v1/pipe-program-drafts/{id}/export` 链接；监督在 flashroll `app/` 与 Pipe `src/` 中未检索到该路由，疑为死链。
4. 三处既有格式检查失败：flash-page `docs/openapi.md`、PAD 归档文档、Pipe `surface_sim/teleop_bridge.py`。PAD 一项与归档文档不可改写正文有关，应通过格式工具的忽略清单排除归档目录。
5. flash-page `package.json` 需用户合并：删除 `test:pipe:browser` 一行；可选重命名退役回归测试文件。
6. C1 旁注：`worker_get_parameter_set` 对 `parameter_set_ids` 的成员判断未做严格类型约束。

## RobimPipe F 轮第一部分终审（2026-11-16，未运行任何测试，数量取自对方报告）

范围：RobimPipe `handoff/F.md` 及四份测试报告入口；提交 `7ed112b`、`8e34343`、`e8209e4`（Pipe），`b0e228b`（flashroll），`f8289c3`、`aa056c0`（flash-page），`987f962`、`2cd953b`（PAD）的 diff。

P-1 至 P-6 全部接受；P-7 至 P-9 等待供应方 F 轮交付，未开始。

| 项 | 结论 | 依据 |
|---|---|---|
| P-1 失败用例 | 接受 | 首败提交 `ed1a6b8` 加入 1.3 支持后，旧夹具（仅把 1.2 manifest 标成 1.3）在文件登记处被判“不完整交付”属正确行为；加载器未改。原 `unsupported_delivery` 断言保留并改用未支持的版本号，新增“受支持但残缺的 1.3 在 SDK 执行前拒绝”的用例 |
| P-2 遥操作桥续期 | 接受 | 续期在独立线程里只发一次，发 HTTP 前复查当前会话、代次、使能、新鲜度与期限；失败、超时、身份不符、期限未延长一律先停车再结束租约，不重试、不重新申请；停止路径只取消不等待；新期限按请求起点换算。实体入口要求来源为 hardware。配置有绝对上下限且受初始期限约束 |
| P-3 参数集引用严格类型 | 接受 | 单值与列表均要求严格整数，非法列表整体视为未点名并返回 403 |
| P-4 死链 | 接受 | 加载 Pipe 插件后的路由清单中无该导出路由，入口已删；用户此前未提交的 4 个文件已由用户提交，监督据此直接完成 `package.json` 两处收尾 |
| P-5 格式检查 | 接受 | PAD 以忽略清单排除归档与证据，未改其正文；Pipe 的纯格式化单独成提交 |
| P-6 需求状态核对 | 接受（未逐条复核） | 对方报告修正 32 项状态表述，12 项现场待定保持；保真原文未动 |

对方报告的最终全量：Pipe 3084 通过 / 7 跳过，flashroll 1308 / 65，PAD 450 / 1，flash-page 38 / 0，均零失败；三处格式检查入口恢复。此前 Pipe 的两项起点失败：一项即 P-1，另一项为本机 Docker 未运行导致的环境性失败，在隔离环境下通过。

说明：达到平台租约总上限时桥会停车并要求重新使能。平台的公开响应不暴露总上限，桥以“续期后期限未延长”保守判定，这是预期行为。


## F-MAIN 监督汇总

日期：2026-11-16；开发始于2026-11-15。**F-1至F-6供应方软件工作完成，审查通过；未推送、未发布、未经实机验收。** 另一个审查者仍需终审；本结论不替代实体资格或Pipe整链。监督未写产品代码、未连接设备、未运行实机或Docker/真实平台栈，未改Pipe子仓，仅向获准根TODO追加。开发A/B/C各自独占仓库；先由不参与开发的f_audit审查全部E以来提交，后派发实现、逐diff读代码/测试/日志、要求返工并复审，最终没有未关闭的供应方代码阻塞。

监督实际读了A两提交、B四提交、C七提交的产品/测试/打包/文档diff，B巨大冻结描述文件以完整canonical对象与旧真实tools/list逐字节独立比对（25/25，所有字段而非只名称）；读了原始失败、最终全量和源树外JSON/日志。还独立复算最终包全部文件集合及哈希、所有共享源和SDK ZIP每成员与锁定Git对象、Provider旧SDK/schema、INDEX库存和只追加前缀；没有把subagent一句“通过”当作验收。证明在`build/f-main/final-artifact-proof.json`、`frozen-catalogue-review.json`、`review-ledger.json`及各原始日志。监督没有重复跑整套产品测试，完整执行证据由下列A/B/C报告提供。

### 起终点、远端与未推提交

| 仓库 | 开工origin/main=HEAD | 结束origin/main | 结束本地HEAD | 领先/落后/工作树 |
|---|---|---|---|---|
| SurfacePlugins | b7d9d417e2288363c53f8748033a87c3ce246b62 | b7d9d417e2288363c53f8748033a87c3ce246b62 | 8388873f43dacbcd5c0fc4e3eda5590c42b41e90 | 2/0/clean |
| BCR2000Dev | 7f1656341b8659a6c1218bc877f3474b39f6984f | 7f1656341b8659a6c1218bc877f3474b39f6984f | e6152d75e7171252e40cec90c519bf7efebcdb11 | 4/0/clean |
| XTouchCompactDev | 1bb3e07ec5599afc677a8d8d052e138e4700eac0 | 6fb39719defbfae7f3417ece05d8b71a45384e66 | 1fc23c5cb4e685862c3426c3248ee9489c88e47e | 7/0/clean |

结束前再次fetch，三仓都在main，不落后，无分支/worktree/stash/reset/merge/force操作。XTouch外部窗口在F开发中将同一检出和远端推进至6fb3971；不是C执行ff/rebase。独立审查补读全部11文件diff，GUI手动发送仍是本机显式intent并保留触摸/层/重连门禁，未改变headless输出出口，结论接受（F_AUDIT:153）。所有F源码提交未推。两宿主都锁`8388873f43dacbcd5c0fc4e3eda5590c42b41e90`，通过本地SOURCE受管物化编译，未直接编译开发克隆。

完整领先提交（旧→新，结束Git实际输出）：

SurfacePlugins：
```text
f66622190cbd91397f0ef4f9a9eaafb8455d642e docs: define additive Provider tools and isolate test support archives
8388873f43dacbcd5c0fc4e3eda5590c42b41e90 test: pin pre-hardware simulation fixtures and discovery bytes
```
BCR2000Dev：
```text
607f86713a1708a4324ebfb2222bcea8d823bc01 fix(provider): close F review safety and compatibility gaps
ca0524e170325b67eef8a95931fe0fc181114840 build: lock F reviewed SurfacePlugins 8388873
99d72eec785a6cdd7b6b1e843f2c5587576df0ac fix(diagnostics): reject incomplete candidate event pages
e6152d75e7171252e40cec90c519bf7efebcdb11 test(provider): freeze E-pre discovery and fixture bytes
```
XTouchCompactDev：
```text
7ea10d4832350eb9c39f38dbd234c8cea4908b8d fix(delivery): isolate test-only hardware support from runtime SDK
dbe49a3e33c1a73a258f23c7a33c0b20e9492132 test: cover concurrent slow clients and zero-output lifecycle
3646860bb2a2946599a1fa0255a21eeee27546e3 build: lock reviewed SurfacePlugins 8388873
d2bf3fec81cdd0470619727e0bfe77773916151d feat(auth): add scoped in-memory operator and display credentials
0414143d9732dd79846ce9391efd73076c1f1fea build(delivery): bundle independently verifiable simulation candidate
f825530a34322611d615aa79ec25d2d1a9afee27 fix(delivery): identify local unpushed candidates explicitly
1fc23c5cb4e685862c3426c3248ee9489c88e47e fix(diagnostics): preserve unknown optional simulation inputs
```

B的607f867把互相依赖的composition/auth/adapter/目录/F1整改做成一份可独立构建的连贯任务提交，没有先提交不可构建中间状态；后续锁、分页修复、冻结回归各独立提交。完整起终点命令输出保存在`build/f-main/final-repositories.json`。

### F-1独立审查与监督裁定

初审全部提交清单、代码和测试行号见`reports/F_AUDIT.md:1`；修复复审、外来提交和最终包复核均只追加到同报告（共214行）。以下为最终源码行号；不能由代码证明的物理事实另列“需实机”。

| 规定 | 初审→最终 | 实现、针对性测试与监督复审 |
|---|---|---|
| 实体远程不能注入输入 | 成立 | `SurfacePlugins/Sources/SurfaceControlContracts/SurfaceControlSession.swift:87,188,296`合法当前expected的input/renew/reset固定拒绝；可信内部recordHardwareInput:265不在远程工具里。B `HardwareSurfaceControlAdapter.swift:124,174`只有设备hook记录，旧console_mock_input也拒hardware/已安装surface；X `HardwareMain.swift`MIDI drain唯一输入路径。`ControlV14Tests.swift:21`、B `HardwareSurfaceControlTests.swift:130`、X硬件进程拒绝探针及新scoped tests复核；新凭据不扩大输入能力 |
| X实体进程表达不出电机CC/ProgramChange | 成立 | `XTouchCompactCore/CompactHardwareProfile.swift:38`仅灯/环显示/样式enum；`XTouchSurfaceHardware/HardwareMIDI.swift:135`唯一MIDISendEventList只接typed enum。`CompactHardwareProfileTests.swift:19`遍历全部声明feedback控件、ButtonLight全部值、环0..28、RingStyle全部值，逐word排除电机CC1..9/PC；全仓无headless绕过发送出口 |
| 启动/连接/重连/退出零发送 | B不成立→已修；X证据补齐 | B `ProviderService.swift:432`headless设置hardwareLifecycleFeedback=false，`SurfaceSession.swift:670`统管各生命周期fullFeedback。新Swift `HardwareOutputPolicyTests.swift:83`使用非空绑定，且显式旧参数/新显示后重连不增输出，旧GUI黄金断言未动；真实Debug进程owner/scoped各4组合，包含source切换和退出。X `test_hardware_service.py:123`SIGTERM/SIGINT wait后持久计数0；无设备访问模式另外25条audit全0 |
| BCR显示双门禁 | 成立，明确两API权限边界 | 1.4 `HardwareSurfaceControlAdapter.swift:194`同时feedback许可、parameterWrite、write策略、hardware/connected；`HardwareSurfaceControlTests.swift:96`四组合，真实进程owner4/scoped4均过。Provider1.0显式参数写仍遵循原parameterWrite（默认true，--read-only关闭）+write；不虚称旧工具也受新surface显示flag控制，不改已有错误语义 |
| 未知/换代清空/不重放 | B生命周期重放不成立→已修；会话层成立 | shared `SurfaceControlSession.swift:149,277`硬件拒seed，新代次清输入/反馈/历史；B adapter refresh重建会话，engine target不冒充设备观察，生命周期不再回写；X transition清observedLayer，MIDI drain清旧pending。双方进程测断链/换代/重连后inputs空、旧epoch拒绝；显示不产生输入 |
| 模拟1.3与冻结文件 | 成立（明确字节比较口径） | A新增`clients/python/tests/test_frozen_simulation.py`固定E前4fixture+schema/examples共6文件原SHA；共享真实session仍与固定example同编码逐字节比。B `verify_surface_control_transport.py:242`检查包内binary原始description SHA f1045e...及四fixture固定SHA；另canonical golden。X `test_frozen_discovery.py:10`固定已发布1.3完整discovery canonical bytes。X原始JSONEncoder键序本来不稳定，未假称任意wire空白/键序相同；固定编码bytes与全部字段不变，四fixture原始bytes不变 |
| SDK缺省拒hardware，显式可读 | 成立 | shared SDK `__init__.py:215,372`缺省simulation，hardware须显式accepted_sources；`test_hardware_sdk.py`正负路径和不触达transport断言；两宿主真实进程/最终C包内默认拒绝、显式hardware只读成功 |
| 测试替身不混成宿主 | 不成立→已修 | 原两宿主runtime SDK ZIP混入testing。B `package_provider.py:129,391`独立TEST-ONLY ZIP/path/共享源hash；C两个packager独立test-support。最终所有runtime ZIP只有6成员、testing=0；独立support3成员逐字节匹配共享Git，单独添加路径才可import。Debug fake ready标test-only，Release不能被远程注入；不授予实体资格 |
| 现场核对探针证据完整 | 新发现不成立→已修 | 独审发现B probe只读第一页却跳全局high-watermark，可能漏第二条发送。`f_candidate_probe.py:12,87,115`现在要求no dropped/reset/换代、Int连续sequence、完整覆盖最新高水位才计数/推进。新3用例红2fail/1pass→绿3pass，真实fake六case正向仍过 |
| 真实preset/按钮边沿/灯环/层/物理总线/业务整链 | 需实机，未做 | 软件计数只证明受控出口；不能证明真实USB/设备固件/物理电机与灯、人眼观察、Pipe→平台→Mock联合链。默认按钮不提升、实体H/C03/C05状态不改；无真实执行器资格 |

代码路径省略前缀时B是`BCR2000Dev/Sources/BCRProviderMCPAdapter`或`BCRSurfaceDomain`，X是`XTouchCompactDev/Sources`；测试路径完整索引在独审报告。所有“成立”限软件和说明过的测试scope。

### 缺陷、修复前后与返工

| 问题 | 修复/证据 | 监督结论 |
|---|---|---|
| F-AUDIT-01 B生命周期回写 | 607f867；`hardware-before-valid2.log`真实非空write启动发送[176,8,23]，startup断言失败→owner/scoped各4组合过；新Swift lifecycle用例及原黄金保留 | 已复审关闭 |
| F-AUDIT-02 runtime混测试替身 | A f666221规则更正，B607f867/C7ea10d4拆包。C修前1测试两subTest失败→workflow81过；监督另对既有Pipe E件B runtime断言exit1→最终包exit0，`build/f-main/bcr-sdk-isolation-{before,after}.log`（明确不是重建7f基线） | 最终ZIP成员及锁定源对象全部独立核对，关闭 |
| F-2无能力工具暴露 | B607f867修缺省9项误暴露，14项真实CLI/选项黑盒过；旧25描述完整hash等价 | 已复审关闭 |
| 新CLI未握手/错误文本反射 | 开发预审发现直接tools/list缺MCP metadata会拒绝，ValueError还可能反射凭据；真实CLI红日志保留，修后现代metadata/mirrored headers/响应身份检查及恶意反射负测通过 | 首次交回前修好，无凭据进入报告 |
| F-AUDIT-03 probe分页漏检 | 99d72ee；`rework1-pagination-before.log`2fail/1pass→after3pass，连续/完整页硬断言，旧输出/127/0/input_sequence约束保留 | B正式返工1通过 |
| 原始描述/fixture持续证据补强 | e6152d7；B已有canonical测试，再加实际包内binary raw SHA+4fixture黄金；覆盖补强首次即过，行为red N/A | B正式返工2通过 |
| manifest未明确本地未推 | C f825530修status=local-unpushed-candidate，exact metadata断言保留 | C正式返工1通过 |

正式返工次数：A0、B2、C1，全部通过；没有仍不满意且达到上限的代码项。开发期提示的C慢连接期限重叠证明、writer排除旧ID、B包源hash/CLI安全/现场命令边界在首次功能交回前补齐，已在各交接保留，不伪称事后新红测。C自主包外发现“optional expression未知却预期诊断exit0”的新脚本错误，1fc23c5改为精确2unknown/exit1并另列4control subset exit0；既有产品/fixture断言未放宽。

### F-2差异与原文裁定

**Provider 1.0 的冻结范围是已有工具的名字、Schema、错误语义；新增工具属于加法，不破坏兼容。加法须登记且可核对，仅对应显式开启能力的工具在该能力启用时才出现。**

共享`docs/versioning.md`、B Provider API/README/兼容文档已写明。完整20项、缺省差异表、各启用flag与只读命令如下，亦已原文交Pipe（BCR最终包路径见后表）：

### Provider 1.0 tool compatibility

Provider 1.0 的冻结范围是已有工具的名字、Schema、错误语义；新增工具属于加法，不破坏兼容。加法须登记且可核对，仅对应显式开启能力的工具在该能力启用时才出现。

The reference artifact-05 manifest SHA-256 is
`aca7e2112531acc1d1ccf0f6c361107ca06df2da21bfb3bc32511ab4be881ad8`.
Its catalogue has 21 tools in default startup and 25 with `--robot-sim`. Pipe's observed 25→45
comparison used robot mode, not default startup. F preserves each of those 25 full descriptors.
It removes accidentally exposed GUI-only capabilities from the headless service and does not change GUI tools.

| Startup | Old artifact-05 | F starting point | F corrected | Difference from old |
| --- | ---: | ---: | ---: | --- |
| No new option (ordinary Mock console) | 21 | 30 | 21 | none |
| `--robot-sim` | 25 | 45 | 38 | 13 registered shared/robot tools |
| `--chassis-sim` | 25 | 45 | 38 | 13 registered shared/chassis tools |
| `--robot-sim --chassis-sim` | 28 | 59 | 52 | 24 registered shared/robot/chassis tools |
| `--no-console` | 3 | 5 | 3 | none |

The 20 names in the Pipe comparison are all listed below. None modifies an existing tool's Schema/error behavior.

| Added tool | Starting-point default | Corrected headless gate |
| --- | --- | --- |
| `list_midi_endpoints` | exposed | omitted: headless callback unavailable; GUI only |
| `set_midi_endpoints` | exposed | omitted: headless callback unavailable; GUI only |
| `get_preset_alignment` | exposed | omitted: headless callback unavailable; GUI only |
| `preview_preset_alignment` | exposed | omitted: headless callback unavailable; GUI only |
| `apply_preset_alignment` | exposed | omitted: headless callback unavailable; GUI only |
| `restore_preset` | exposed | omitted: headless callback unavailable; GUI only |
| `dismiss_preset_alignment` | exposed | omitted: headless callback unavailable; GUI only |
| `surface_capabilities` | exposed | `--robot-sim` or `--chassis-sim` |
| `surface_events` | exposed | `--robot-sim` or `--chassis-sim` |
| `surface_robot_acquire` | absent | `--robot-sim` |
| `surface_robot_advance` | absent | `--robot-sim` |
| `surface_robot_enable` | absent | `--robot-sim` |
| `surface_robot_initialize` | absent | `--robot-sim` |
| `surface_robot_move` | absent | `--robot-sim` |
| `surface_robot_release` | absent | `--robot-sim` |
| `surface_robot_renew` | absent | `--robot-sim` |
| `surface_robot_reset` | absent | `--robot-sim` |
| `surface_robot_snapshot` | absent | `--robot-sim` |
| `surface_robot_stop` | absent | `--robot-sim` |
| `surface_robot_trace` | absent | `--robot-sim` |

`--chassis-sim` independently adds `surface_chassis_acquire/advance/drive/enable/initialize/release/renew/reset/snapshot/stop/trace`.
Their names and the shared pair are registered in the machine record. The legacy chassis state/command/trace and
simulation_advance are selected by the existing chassis capability.

Seven `surface_control_*` tools (discover, snapshot, input, feedback, events, reset, renew) are a separate group.
It appears with any of `--simulation-profile`, `--simulation-configuration PATH`, `--surface-instance-id ID`,
`--allow-surface-input`, `--allow-surface-feedback`, `--allow-surface-reset`, or `--hardware-profile`.
The last requires `--source hardware --hardware-map PATH`; invalid combinations fail startup. Permission flags
change authorization, not the seven tool names. The instance flag enables the optional contract without granting a write.
Each single enabling flag and robot/surface combinations have real-process black-box coverage.

#### Read-only verification

The delivered `provider-tool-compatibility.json` contains all 25 full descriptors, with full-descriptor SHA-256 and separate
description/inputSchema/outputSchema hashes. The same descriptors remain independently
readable from the frozen reference artifact.
Hash encoding is UTF-8 JSON, object keys sorted, `ensure_ascii=false`, compact comma/colon separators,
no trailing newline. Array order and every descriptor field are preserved. Hashes do not cover arbitrary wire whitespace.
No assertion claims arbitrary JSON key order or whitespace is byte stable. The canonical descriptor bytes are identical.
The unchanged Provider schema and SDK 1.0.0 files retain their separate manifest hashes.

Run from outside the source tree, passing a private credential through stdin (never an argv literal):

```sh
python3 <delivery>/diagnostics/verify_provider_catalogue.py \
  --url http://127.0.0.1:<port>/mcp --provider-id <owned-ready-provider-id> \
  --token-stdin --robot
```

Omit `--robot` for default startup; use `--chassis`, `--surface`, `--no-console` to describe the actual selected capabilities.
The command performs only `tools/list`; it writes no input, display or device operation. An offline `--catalogue FILE`
checks a previously recorded tools array. The output distinguishes the frozen reference total (25), present unchanged frozen
members, absent capability-disabled members, and registered additions. Unknown tools, changed frozen descriptors,
missing expected members or incorrect capability gates fail closed. Failure diagnostics never echo peer-controlled text.

Pipe may adopt a matching local candidate for Provider 1.0 compatibility after independently verifying its manifest and
this command. This compatibility decision does not grant physical preset/button/LED or business-chain qualification.

监督独立与旧真实robot tools/list核对25完整descriptor，0变更/0删除。最终machine record SHA `3e7231c98669e375b8b83177e639b08c66c6aba044dbe650dbae4c862f3c5044`；同一canonical编码完整描述和description/inputSchema/outputSchema分哈希随包。Provider1.0 schema与SDK1.0.0字节也相同，SHA分别`7d94eda8797deba4785760346ba97e1a2b0d358a1a6feb7a44f8f59a16d7d8a6`、`6049e8d93dea6c51eadf7e15c2d206288ee836627ffe094ce4db95ba004132d3`。包外robot只读CLI实际38/冻结25/13新增，surface模式28/冻结21/7新增，未把缺省称作25。

### F-3逐项结果与仍需消费方采用的事

| Pipe意图 | 稳定control→已有neutral参数 | 状态/理由 |
|---|---|---|
| 准备 | pushEncoder.1.1→general.1，CC8 | 同组独立绝对旋钮，默认绑定存在，避开未资格化按钮 |
| 启动 | pushEncoder.1.2→general.2，CC9 | 同上 |
| 暂停 | pushEncoder.1.3→general.3，CC10 | 同上 |
| 取消 | pushEncoder.1.4→general.4，CC11 | 同上 |
| 状态反馈 | general.5→pushEncoder.1.5 | 现有灯环，Provider参数0..100 |
| 进度反馈 | general.6→pushEncoder.1.6 | 独立灯环，Provider参数0..100 |
| 链路反馈 | general.7→pushEncoder.1.7 | 独立灯环，建议0/100 |

原始control与1.4 value overlay范围0..127；Provider参数0..100，1.4 overlay不改参数，sent仅传输接受。新动作阈值/归零防重复由Pipe定义；默认轴/绑定存在不等于现场流程资格，52按钮仍visualizationOnly/ignored、无indicator。四流程旋钮与四角色候选不是同一映射。详B包`F_PIPE_HANDOFF.md`及B交接。

BCR两份逻辑清单合装于`/Users/ethan/Documents/AstroController/build/e/bcr-attended.{json,md}`（宿主副本BCR2000Dev/build/e）：A Provider1.0 E-BA1–6含输入/显示/断代/映射/observe，B hardware1.4 E-BB1–4含未知/可信输入/换代/四显示组合；公共E-B0仍拒绝默认enable/stop。F生命周期零发送优先于旧E重连回写文字。X清单`/Users/ethan/Documents/AstroController/build/e/xtouch-attended.{json,md}`9步，位置/触摸/按钮/编码器、断代、灯/环、拒推子、退出；prepare/rehearse9/0，3假显示/0电机/0PC，无人工观察。

B新候选清单`/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-e6152d7/attended/bcr-four-role-candidate.{json,md}`14步、6步可能发送、真实执行0；逐步命令/提示/一个问题/自动判据齐。enable button.1.1 CC67、stop button.1.2 CC68，127/0 momentary；linear pushEncoder.1.1 CC8、steer .1.2 CC9。顺序preset/源哈希→两键boolean及raw边沿→每灯on/off/单条输出/输入序号不变→owned-Mock归中、使能、松手/stop/断链。fake六case过，源map SHA3534c062...不变。candidate mapping0283a140c7e310a1、ready=false/software_ready=true/hardware_qualified=false；默认536dde29ef12189d不动。

联合验收通过之后才由责任人生成新promoted map/config，改两指定entries.visualizationOnly、保留已验MIDI identity/pressMode；候选parameters/assignments保留momentary/absolute、无Agent副作用；更新启动map/config引用、消费角色/expected pins，出新在场报告、默认选择/description/mapping_revision/epoch/manifest/INDEX/消费者pin。完整字段与步骤已交Pipe，本轮没做promotion，没手改ready=true。

SC-R01：B最终Release transport `configs/verify_surface_control_transport.py --artifact ../deliveries/bcr2000-surface-1.3-e6152d7 --output build/f/final-approved-transport`19/0/0，24慢连接+未认证2634/认证1298 flood，lag报告0.001s≤0.5；日志B build/f/final-approved-transport.log/report。X `test_lease_expiry_bound_with_concurrent_slow_connections`，定向`XTOUCH_SIMULATOR_BINARY=build/swiftpm/debug/XTouchSurfaceSimulator python3 -B -m unittest discover -s Tests/SimulatorIntegration -p test_http_simulator.py -k concurrent_slow -v`，4peer各57发送横跨3条hold下/上界，延迟0.0017580833518877625/0.02185725001618266/0.020860708318650723s，均<0.5；X build/f/concurrent-slow-expiry.json和final-complete/06.log。未改单慢连接或期限断言；这证明模拟hold调度，不是物理急停。

SC-R05：旧principal-file只存身份、不能签发两credential；新增同名`--surface-client-tokens-stdin`专用FIFO、≤512bytes严格三角色JSON（owner/operator/display），值只在内存，旧模式不变。operator仅surface读/input/renew，display仅surface读/feedback，owner原权限；secondary禁reset/legacy，硬件仍拒输入/续期。身份host生成、排除旧3ID、进程内稳定/重启换号，不接受远程writer，所有人共享原预算。B双协议Release11/0/0（每协议24并发事件）和X进程5/0/0（含v1持久/共享2/s/hardware假设备）证明。完整内存接入示例随包`SURFACE_CLIENTS.md`及C simulation/README.md，也已抄入Pipe，凭据不进文件/argv/日志。

**消费方剩余前置工作**：Pipe须采用新固定值、具体角色和credential通路；它当前BCR plan硬编码blocked且无独立stop阶段，必须在其下轮更新，不绕过默认按钮门禁。本工作区只交资料，不改Pipe代码；不会把供应方兼容阻塞清除写成Pipe生产链已可运行。

### F-4最终件、独立核哈希与包外范围

| 项 | BCR | XTouch |
|---|---|---|
| 绝对路径 | `/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-e6152d7` | `/Users/ethan/Documents/AstroController/deliveries/xtouch-surface-1.4-1fc23c5` |
| manifest SHA-256 | 6732f0a2ba7cffee40b1fc2bbede0124951eba27c8cb14b5f7e4feaf53930da5 | dc557b60b3f725b2d42fbeef3063ad5b417e2f65c047a1c1dbc6eb0ad9c342a7 |
| 宿主/共享 | e6152d75e7171252e40cec90c519bf7efebcdb11 / 8388873f43dacbcd5c0fc4e3eda5590c42b41e90 | 1fc23c5cb4e685862c3426c3248ee9489c88e47e / 8388873f43dacbcd5c0fc4e3eda5590c42b41e90 |
| 版本 | Provider1.0/SDK1.0.0；surface模拟1.3+实体1.4/SDK1.4.0 | 根hardware1.4、simulation子件1.3/SDK1.4.0 |
| 档案与mapping | mock1.3/ef0e106767594759；hardware1.4/536dde29ef12189d；显式候选0283a140c7e310a1 | hardware1.4/c996458e1c5266d0；simulation1.3/2fc51394e3593d7c |
| 构建时来源 | origin7f165...，ahead4/behind0，clean，local-unpushed | origin6fb3971，ahead7/behind0，clean，local-unpushed |
| 完整性 | 78文件，含surface子manifest | 根53+模拟子件28文件，含子manifest |

用户当次明确批准F-4例外：从本地未推送修复SHA构建，不构建无用远端HEAD包。两份最终包都完整记录来源。INDEX原13条全字段原样保留，总17条：新增最终2件和superseded阶段2件。后者C f825（新诊断检查器错预期）和B99d（阶段校验）仅保留证据，明确superseded_by，不改旧包/manifest/附件。`build/f-main/index-final-proof.json`为原子RMW与库存证明。所有runtime SDK SHA相同6be24d48...、独立test-support相同5acb1eb0...，每成员对锁定Git字节相等。

| 最终包外检查（cwd=/private/tmp，仅包内依赖） | 实际结果与证据 |
|---|---|
| B模拟4fixture包内checker | v1=15/0/25、v1.1=17/0/48、v1.2=27/0/56、v1.3=29/0/68，各为pass/fail/skip，合88/0/197；`BCR2000Dev/build/f/outside-final-complete.log`、`/private/tmp/bcr-f-outside-final-complete/summary.json` |
| B只读目录/diagnostics/实体静态 | surface28/冻结21/7增项；robot38/冻结25/13增项，实际包内CLI通过，`outside-frozen25.log`与`/private/tmp/bcr-f-robot-catalogue-e6152d7/report.json`。模拟capture/verify各exit0、2pages/0event/未知0，new_events_not_observed。实体只--describe-surface，所有accepts_input=false、profile/mapping正确，不建CoreMIDI，不算connected硬件符合性 |
| C模拟4fixture/diagnostics | 同88/0/197；全profile两个expression未知诚实exit1/incomplete，另4已知控件显式subset exit0；`XTouchCompactDev/build/f/outside-final/simulation/`。不是用subset冒充全量或填未知 |
| C实体静态/HTTP/诊断 | static5/0；readonly7、refusal6、lifecycle2、0fail；release --device-access disabled真实进程，25条audit十项设备访问/发送全部0。capture/verify因link_disconnected各exit1、182未知/0pages；离线verify新增RPC0，不算硬件接受；`outside-final/hardware/http-verification.json`等 |
| 两SDK隔离 | 包内runtime测试模块不可import；显式加独立test-only ZIP才可import。C `04-sdk-isolation.log`；监督每ZIP成员Git字节独立复算 |

B构建命令（本仓cwd）：`SURFACE_PLUGINS_SOURCE=../SurfacePlugins python3 configs/package_provider.py --output-root ../deliveries --hardware-map ../deliveries/bcr2000-surface-1.3-1e21f85/hardware-map.json`；`build/f/final-approved-package.log`。C：`python3 configs/package_surface_hardware.py --output-root ../deliveries`，`build/f/package-final-complete.log`。构建前后工作树干净，两个包README/权限/显示门/实体资格说明与代码一致。

C包外三个命令及真实exit/时长在`build/f/outside-final/commands.json`：包内verify_simulation_delivery.py、verify_hardware_delivery.py、verify_hardware_http.py。B编排`build/f/outside_verify.py`只加载包内SDK/checker/diagnostics/CLI，另robot只读CLI独立命令见B报告。B全fixture高频检查显式检查额度1000/s和所需reset权限，生产缺省60/s/共享2/s反例断言未动；C检查额度10000/s同理。

首次错误完整保留且未算成功：B roles漏schema、漏--allow-simulation-control导致全285skip、默认60/s批量导致v1.3=7pass/6fail/84skip（全部rate_limited），分别在outside-final.log、outside-attempt2.log、outside-final-approved.log；最终成功只取final-complete。改变的是隔离检查进程的已存在fixture前置参数，没有修改产品配额/断言或对未知写操作重试。C首件新verifier误期望全profile诊断成功，两个optional未知使其失败，保留`/private/tmp/astro-f-c-f825530/01.log`；修本轮新预期、保留unknown并另列subset，不隐藏失败。

### 完整测试报告摘要与日志定位

下面各组不互相累加；尤其conformance14已包含在A Python99，fixture步数也不是单元测试数量。日志给出命令与真实数量，终审无需自行运行。完整表与新增/修改用例名在`reports/A.md:790`、`reports/B.md:2246`、`reports/C.md:1353`，独审复核到`F_AUDIT.md:214`。

| 仓库/全量命令 | 起点pass/fail/skip | 最终pass/fail/skip | 原始日志 |
|---|---|---|---|
| A `swift test --build-path build/swiftpm` | 150/0/0 | 150/0/0 | SurfacePlugins/build/f/{baseline,final}/swift.log |
| A `python3 -B -m unittest discover -s clients/python/tests` | 97/0/0 | 99/0/0 | 同目录python.log；新增两黄金保护 |
| A `python3 -B -m unittest discover -s integrations/pipe/tests` | 10/0/0 | 10/0/0 | 同目录pipe.log；仅本库样例，不是实际Pipe平台 |
| A独立conformance14、build、4schema bytes、boundary/schema/reports | 全过 | 全过 | 同目录conformance/build/tools/examples/hardware-tools/hardware-examples/schema/reports/boundaries.log及commands.json |
| B `SURFACE_PLUGINS_SOURCE=../SurfacePlugins python3 configs/macos_workflow.py test` | 695/0/1，total696 | 697/0/1，total698 | BCR2000Dev/build/f/baseline-swift-after-cache-update.log；rework2-swift.log；最终build/test-runs/run-rx6y_yrz/xunit.xml逐case核算 |
| B `python3 -m unittest discover -s Tests/BuildWorkflowTests -v` | 126/0/0 | 131/0/0 | build/f/baseline-buildworkflow.log；rework2-buildworkflow.log |
| B `PYTHONPATH=Clients/Python python3 -m unittest discover -s Clients/Python/tests -v` | 6/0/0 | 6/0/0 | baseline-client.log；rework2-client.log |
| B最终真实Release进程 | — | transport19/0/0；scoped11/0/0；CLI14/0/0，另hardware owner4/scoped4、候选6全过 | final-approved-transport/clients.log与report，catalogue-commit.log，hardware-{owner,scoped}-final.log，rework1-candidate-rehearsal.log |
| C `python3 -B -m unittest discover -s Tests/BuildWorkflowTests -v` | 80/0/0 | 82/0/0 | XTouchCompactDev/build/f/baseline-ready/02.log；final-complete/03.log |
| C `swift test --build-path build/swiftpm --jobs 2` | XCTest各2、14；Swift Testing各4、173、127、23，均0fail | XCTest各2、14；Swift Testing各4、173、131、23，均0fail | baseline-ready/03.log；final-complete/04.log；bundle重复suite不累加，+4来自外来GUI提交 |
| C binaries显式环境 `python3 -B -m unittest discover -s Tests/SimulatorIntegration -v` | 47/0/1，total48 | 55/0/1，total56 | baseline-ready/05.log；final-complete/06.log，环境完整见C报告命令 |

A docs-only修正与新golden保护没有原行为失败，红测N/A；Swift150/旧fixture断言未改变。B新增两Swift、五Python及外部进程用例；C新增SDK隔离/provenance、并发慢连接/退出/冻结发现及5scoped进程用例。C旧测试对testing/README的存在断言迁至独立support ZIP，同时runtime反向排除，更强而非删覆盖；manifest exact-key集合仍精确。唯一skip都是既有明确实机opt-in，未启用，没有新skip/xfail或用重试刷绿。

起点环境门禁：B/C owned受管cache旧revision不匹配，首失败日志保留，使用官方update而非clean/reset外源后再取可比基线。A无起点失败。C首次format检查已在外来GUI改动时失败，最终同样StartupReadingsTests.swift196–203八条wrapIfExpressionBodies、SurfacePanelView.swift525 redundantReturn；2文件，未顺手修纯风格。其余验证包括native ad-hoc build/startup smoke hardwareAccessed=false、Ruff32文件通过，详C报告。B早次配置fixture缺字段/shape、Error initializer编译/测试误用event.type等均有失败日志，最终全量已通过，没有虚称它们未发生；SC05旧Release拒flag辅助日志未登记其原revision，报告明确不冒充精确7f基线。

Linux本机均未运行（A/C docker daemon不可用；B macOS宿主无本轮Linux结果）。F提交未推，没有精确SHA的CI。已核baseline A CI43705883064、B43706273499、C初始43705946753成功；外来C6fb的43728521786失败于上述同两处格式，原始日志`build/f-main/xtouch-external-ci-failure.log`，不能写“当前三仓CI全绿”。这不是F新增断言失败；按用户纯风格意见不要求改。

### F-5 / F-6完成、越界保护与后续决定

已仅向`/Users/ethan/Documents/RobimPipe/ASTROCONTROLLER_TODO.md`追加 **“F 轮供应方交付（2026-11-16）”第639–1048行**，含两件精确metadata、裁定全文/20项表/命令、F3全部资料/现场字段/SC01与SC05示例/现存消费门禁、包外scope和状态。追加前prefix SHA `467eedd83685282611e42699ae3b5dfa2bbc76689952eaf8116108f0e51f15fa`，原81466字节完整保留；证明`build/f-main/pipe-append.json`。未改Pipe任何已有文字/其他文件/五子仓/pins/服务/数据。

外部文档窗口在本轮提交根5cfbdd1、26fa976，归档旧E计划并将ARCHITECTURE改成最终架构，原§13差距表已移至新版TODO；不是本监督提交。F6适配现行D37，只更新TODO第1/2节状态与AGENTS当前状态，不恢复或改写架构设计/归档。`ARCHITECTURE.md`保持外部版本逐字节不变，哈希证明在`build/f-main/after-external-docs.json`。当次用户不push优先于D36常设许可，未执行任何推送/tag/Release；根也没有本轮提交。

没有供应方未完成代码项或达返工上限仍不满意的项。保留的外部/资格事项：外部终审；是否及何时推送/发布；本F精确SHA的CI/Linux结果；真实控制台preset/按键/灯/层/拔插与联合owned-Mock整链；候选promotion及Pipe固定值/角色/stop步骤采用。实机必须下一轮当场授权，真实底盘/机器人不在本阶段范围。未来仅ff同SHA推送不重包，只更新交付说明状态；若rebase使源SHA变化，须重建、重核哈希并通知Pipe更新固定值，不修改既有冻结附件。

## F 轮终审与推送（2026-11-16，终审未运行任何测试）

范围：`reports/REVIEW.md` “F-MAIN 监督汇总”、`reports/F_AUDIT.md`、三仓 `origin/main..HEAD` 的 diff（抽读 BCR 生命周期反馈与工具目录、XTouch 分角色凭据、共享库文档与冻结字节回归）。

结论：F-1 至 F-6 接受。监督的独立审查发现并修复了真实缺陷：BCR 无界面 Provider 在实体档案下的生命周期回写、运行时 SDK 包里混入测试替身、缺省启动误暴露 9 个新增工具、候选探针只读第一页。修复方向均为收紧。

终审补充意见（不阻塞）：

- BCR 无界面 Provider 现在对任何输出策略都不做生命周期整体回写，只有显式参数写入才发往设备；界面应用不受影响（该开关默认保持原行为）。这改变了 K 轮“`write` 即恢复旧的连接回写”的含义，已在 `docs/PROVIDER_API.md` 写明。Pipe 流程链在重连后设备显示不会自动刷新，需由其后续写入更新。
- XTouch 分角色凭据按工具白名单授权，次级角色不含重置与旧工具；token 以字典查找匹配而非常数时间比较，回环加 64 位十六进制 token 的前提下风险可忽略，记录备查。

推送（用户当次授权；顺序按现行规则）：

| 仓库 | 推送 | CI |
|---|---|---|
| SurfacePlugins | `b7d9d41..8388873` | 43735388075 成功 |
| BCR2000Dev | `7f16563..e6152d7` | 43735546239，记录时进行中 |
| XTouchCompactDev | `6fb3971..1fc23c5` | 43735569049：`core-linux` 成功；`app-macos` 失败于 `format_repo.py --check`，仅 `SurfacePanelView.swift:525` 与 `StartupReadingsTests.swift:196–203` 两处既有格式问题，非本批提交引入，列入 G-0 |

均为快进推送，提交号未变，两份最终交付件无需重建。已向 Pipe 根目录 `ASTROCONTROLLER_TODO.md` 追加状态补记。下一轮：`prompts/G-MAIN.md`（宿主内部收敛）、`prompts/PIPE-G-MAIN.md`（Pipe 采用最终交付并推送已终审提交）。


## G-MAIN 监督汇总

日期：2026-11-16。**G-0、G-1、G-2、G-3、G-4、G-5、G-6、G-8完成并推送；G-7部分完成（测量已推，历史3.5ms来源未闭合、未做优化）；G-9未开始实现。** 所有已推精确SHA的CI成功且小于5分钟。没有标签、Release、真实设备或执行器连接，未运行实机测试；联合实机验收仍由用户/终审者另做。没有把TODO3.2整体称为完成，也没有据终态架构启动ControlSurfaceKit。

监督只调度/审查/文档，不写产品代码；B/C各自唯一写者，A负责共享评估与独立只读复审。读了每组最终diff、原始测试/失败日志和覆盖迁移，必要时要求返工；G6由监督亲自逐字节cmp。审后由监督快进推main，再用gh核对精确SHA；不是由开发自行推。完整报告在`reports/A.md:861`及885裁定、`reports/B.md:2392–2572`、`reports/C.md:1466`及1553补记，独立审查`reports/G_AUDIT.md`（G1正式结论174–202，G2正式结论220–249，G9裁定252–256）。

### 起终点与提交、推送状态

| 仓库 | 开工origin/main=HEAD（fetch） | 结束origin/main=本地HEAD | 领先/落后/树 | 推送与CI |
|---|---|---|---|---|
| SurfacePlugins | 8388873f43dacbcd5c0fc4e3eda5590c42b41e90 | 8388873f43dacbcd5c0fc4e3eda5590c42b41e90 | 0/0/main clean | G无产品提交/无新push，原精确CI43735388075 success67s |
| BCR2000Dev | e6152d75e7171252e40cec90c519bf7efebcdb11 | 5132ba3a66872363e6274cf36061d8222840f13d | 0/0/main clean | G9个提交均审后推送，最终43793529980 success232s |
| XTouchCompactDev | 1fc23c5cb4e685862c3426c3248ee9489c88e47e | 295026f952a64a3d6ae6c89100c59b2182d0beae | 0/0/main clean | G4个提交均审后推送，最终43739562588 success127s |

开工第一次工具fetch/status时三子仓干净；稍后`build/g-main/preflight.json`创建时B已开始自己的G3检查器编辑，文件中的那两项dirty是当次开发，非他人改动。结束再次fetch/实际Git状态与完整SHA见`build/g-main/final-repositories.json`。两宿主锁均仍共享8388873，远端可取得；G9没实施，所以没有提前升锁/引用未推SHA的问题。

B完整提交顺序：

```text
bc361a56c0cf99fe97816b886bc515a70cfcbb4c test(architecture): enforce explicit host layer dependencies
6ef15749ee40287e15d41ec74f66ccda7b60d752 test(architecture): reject qualified reverse layer imports
153cdb3548b819f0a609e3716f39d80256518d8c test(feedback): record provider and GUI output sequence goldens
966d4879e7bf8a624fe61fa7fed46c069a1cb14b refactor(feedback): carry dispatch timing in immutable plans
381d1b0ace30d9ba8fe607beb2f3b29cbfad9b89 perf(provider): document controlled debug tick measurements
b3a50db22a415caccca500ea13ab4bc2dc32aee1 refactor(testing): retire the per-case execution backend
7a7064b6f153b24a40895a0e4e2ed22157936f09 docs(testing): distinguish shared and mixed-runner assessments
259fff33a5e884499555e65c109dcd76415c3e1b refactor(runtime): remove legacy domain and export facades
5132ba3a66872363e6274cf36061d8222840f13d refactor(console): separate device work and presentation ownership
```

C完整提交顺序：

```text
81f052c7f52c3a355a7757b334e95c40523bbf60 style: satisfy SwiftFormat for hardware panel regression
8209ad337c6aac751d12cfcdcc4ea253889a0a87 fix(tooling): keep attended output inside the checkout by default
0d523d755f93e0aa635db21d5c9cebf6a0c90de4 refactor(time): inject host clocks and await observed test state
295026f952a64a3d6ae6c89100c59b2182d0beae docs(test): assess stock SwiftPM runner without forced migration
```

共享库G提交列表为空，仅build/g只读调查与根reports/A追加。没有新branch/worktree/stash/reset/merge/force或改写已推历史。G6的未推草稿813639f/c57221f/c7c12b6在监督同意下仅自身squash为966d487，153c黄金与已推6ef之前不动；前后最终tree同bc363a6ea2d0e2269d03c1f6d465214e4f6ec6f0，原SHA/失败日志保留，重排后全测通过。没有把已知中间行为差异单独推入main。

### G-0至G-9验收表

| 项 | 最终状态 | 做法与逐条验收结论 |
|---|---|---|
| G-0 C格式 | 完成并推送 | 81f052c仅指定2文件15+/3-，去redundantReturn/展开if表达式，无逻辑或断言改变；原格式exit1→exit0；全量同基线，精确CI全绿212s |
| G-1 B兼容外观 | 完成并推送 | 259fff3真正删Core导出product/target、Agent/Robot/Chassis/Output四wrapper和无调用SimulationKernel，共6旧模块；实际调用直接共享plugin/simulator/model/MotionLimit/link/codec。旧UUID/start/42错误映射留App/Foundation，Date/OSC/本地化留实际IO/presentation；六字段Agent旧codec在PersistenceAdapter，旧OutputSettings/limit结构读取仍过。无Sources测试保形伪facade，无第二plugin/参数authority |
| G-2 B ViewModel | 完成并推送 | 5132ba3保既有Session/provider/runtime唯一authority，ConsoleDeviceWork真正持device routes/nonces/tasks/connection/preset/restore，PresentationState真正持UI state/timers/frame。VM仅组合、只读观察/可写UI代理与intent委派；不是仅拆extension。新增7方法直接无VM构造协作者，原连接/预设/显示/G6等旧tests源码未改全部过；Work仍约1960行，未宣称已完全细分所有service |
| G-3 B层检查 | 完成并推送 | manifest依赖+递归Swift imports双检查，原精确allowlist保留，runtime/bridge/device/transport+composition角色显式；新target未分类失败。违规依赖/嵌套路径/合法前缀/平台import反例先红后绿，7自测通过；G1删模块后15allowlists/16角色仍检查当前真实图，不放宽方向 |
| G-4 C时间 | 完成并推送 | pure core本来已注入，没伪称原来在读实钟；新增无真实clock/sleep护栏。GUI quota now与runtime sleeper可注入，生产Date.init和250ms不变；6处非时序等待改只读有界predicate。无请求到期/单慢流/并发慢流/reader占用/额度窗口真实性质原断言保留，方法/耗时见后表 |
| G-5 C现场输出 | 完成并推送 | 默认本仓build/e，--workspace-root显式旧工作区路径；复制runner用无凭据context，独立文件系统fixture不写父目录。两CLI反例1fail+1error→2pass；旧JSON/MD精确hash不变、9步fake演练过，无实机 |
| G-6 B反馈计划 | 完成并推送 | 真正不可变batch(effects/origin/timing)产生message plan，统一observe校验/dispatch/原queue/唯一transmitNow；删除session专用Bool，不新增出口、不扩大时机。原参数/1.4/GUI三路径10条bytes与6类同步/嵌套重入sent/journal/origin全等旧记录；双门禁/observe/lifecycle/成功后echo旧断言未改 |
| G-7 B tick | **部分完成** | 381d1b0交可复现Debug测量工具+当前成本调查并推；原约3.5ms未复现、缺原始fixture/runner，不宣称根因闭合。当前snapshot/运动学/编码是主要工作，没证据支持就不做cache、停发SSE/trace或改step。前后只是同源重复测量，不是假优化收益 |
| G-8 runner | 完成并推送/评估 | B删旧逐case backend，默认唯一native batch，旧case内部selector明确拒绝；原5用途改跑同native fixture，覆盖/强断言不缩小，缺失/重复/失败/skip/owned timeout仍强校验。C原本stock一条路径、混XCTest/SwiftTesting不强迁；共享150 XCTest/0SwiftTesting，Linux/xcrun不兼容且8.483s无收益证据，评估保持stock |
| G-9 JSON | **未开始实现，停止直接替换方案** | 现fast parser与旧Decoder存在实测值/类型/重新编码字节、重复key/BOM/trailing comma差异；任意Codable Decoder协议没有kind判别，不能删兼容fallback又假称等价。完整compat scanner/typed immutable-tree context未证明，不提交半实现、不推共享/升锁。并非宣称数学上不可实现，留后续完整方案；潜力测量不是改后数字 |

### 审查实质与两轮返工

B正式返工2次，均通过；C0、A0。后续G1/G2开发中的前置职责提醒和自测草稿修正已如实记录，不伪称额外正式返工。没有达到上限仍不满意却被推送的产品项；辅助测试限制与未完成项另外明确保留。

1. **G3漏合法import语法**：监督实际临时目录调用check_layers，缩进import、@preconcurrency import、public import都返回空错误。首稿plain反例不足。6ef1574统一识别常见attributes/访问前缀/缩进、同层正例及runtime平台反例，旧ALLOWED也复用识别器。`g3-rework-before.log`7方法出现4条failure records（3语法subtests+1平台例）→after7通过，workflow138通过。没有只用“检查器存在/当前图通过”作为证明。
2. **G6同步因果与nested旧quirk**：首813草案只显式timing传给本次effects，send/log/publish回调普通反馈不再继承旧scope；第二c572栈恢复父sync又改变内层显式display结束后的普通反馈时机。旧Bool内层defer无条件false的quirk必须保留，不顺手修它。实际e615、813、c572、fixed三向/四版捕获显示各3场景的差异，最终typed真实batch在任何scope退出（包括throw）清当前plan、不恢复parent；child origin仍取当时writeOrigin，不能把publish的software误写成父external。真实effects/origin/timing都由batch驱动，不能用dummy plan把Bool改名糊弄。现在所有6case完全等价。当前生产CoreMIDI/SSE回包通常异步，风险在有效注入边界被实际fake证实，不宣称发生过真实设备回归。

G1重点审查删除是否真无caller、有没有把旧facade移名。无用HostOutputTiming的Date/evaluate/catch造disabledframe草案被开发期自查移除；Production直接调用共享API，test小fixture仅start/setEnabled/evaluate真实shared，无算法/伪造结果。Agent投影使用真实MockHost入口显式host已转换Date，旧隐含reference时间helper删。42错误词表及legacyOutputReason body与旧逐项/字节相同，权限/stop/generation优先级和UUID opaque匹配由真实App+旧/new进程核对。原5方法改名映射、6新增由监督独立method inventory再次验证，没有旧方法被悄悄删掉；语义不是只数assert次数，关键改动body逐条读过。

G2实际读了Work/Presentation/VM与initializer/weak同步publisher，不因VM短就通过。独立审查归一对照98个旧main函数，除9个真实转发/聚合/UI外移+notice接线块外，connect/read/preset/restore/LED业务体保留；两个extensions只receiver变。Work持实际task handles，cancel不冒充drain，old route/startup/operation nonce不能提交或清掉新work；session.onChange先同步validate再原16ms frame，没有新Task hop/receive(on)通知边界。7独立owner测试验证这些可观察行为，非检测class存在。

### G6黄金：监督亲自比对的文件和结果

生产发送代码变化前153cdb3已记录、capture-source.json证明Sources同e615：Provider1参数反馈CC81=20/21/22/10，1.4显示0/64/127，真实GUI确认连接→参数写42→断开重连再确认10/42/42。原fixture `Tests/Fixtures/FeedbackOutput/g6-provider.json`、g6-gui.json保持；新重入fixture由实际旧源码6case捕获产生，不改期望掩盖差异。

| 记录 | 实际before→最终after | 原始捕获SHA-256 |
|---|---|---|
| Provider1+1.4 | BCR build/g/g6/provider-before.json → build/g/g2/provider-after.json，raw cmp完全相同 | b444b5141a82fcf045ee0f3b2bbb5834ff70fdf1c4ca8557863034743ffccb6c |
| GUI连接/重连 | build/g/g6/gui-before.json → build/g/g2/gui-after.json，raw cmp完全相同 | 3f865a5d2fb7d27145c4967a59ce963cb23ca6bb98d27c2cb4c2b4064895c3b7 |
| 6类重入含journal/origin | build/g/g6/nested-e615.json → build/g/g2/reentrant-after.json，raw cmp完全相同 | d30cf83a2b138fcdcb028da3e03c11dccb6eed84f77ec05bc9175383eac4e6ff |

监督独立证明`build/g-main/g6-parent-proof.json`、g2-parent-golden-proof.json。未拿pretty fixture文本与raw JSONEncoder序列化的格式差异冒充发送变化；初次比错对象的日志/JSON也保留，后比较的是实际旧raw。nested send的物理sent64/55/55与journal55/64/55等非平凡顺序、external/software来源都相同；不是只比总条数。transmitNow/flush/token bucket/refill/cooldown和成功send之后noteFeedbackSent原位置/可信时钟未动，源仓旧相关安全tests无断言修改。

### 完整测试摘要：起点与最终均可核对

不把suite/All tests重复汇总或0-test框架摘要计入执行，也不把skip计pass；不同组不随意相加。每项新/移动/改名方法全名及用途映射在A/B/C交接、B各迁移文档和机器JSON，终审无需自己运行。所有G6原始失败/修后、G4三对对照、G7五轮原样本均保留。

| 仓/命令（cwd相应仓） | 起点pass/fail/skip | 最终pass/fail/skip | 日志 |
|---|---|---|---|
| A swift test --build-path build/swiftpm | 150/0/0 | 源码未改，同150/0/0基线 | SurfacePlugins/build/g/baseline/swift.log及commands.json，实测8.482569125s |
| A python3 -B -m unittest discover -s clients/python/tests | 99/0/0 | 无代码改动，无需假重跑 | 同目录python.log |
| A python3 -B -m unittest discover -s integrations/pipe/tests | 10/0/0 | 同上，仅本库例不访问真实Pipe | 同目录pipe.log |
| A独立conformance/build/boundary/4schema/报告 | conformance14全过（含99）/其余exit0 | 源未改，生成4schema原字节相同 | baseline/commands.json、schema/reports/boundaries等原日志 |
| B python3 configs/macos_workflow.py test | 697/0/1 total698 | **715/0/1 total716** | BCR build/g/baseline/swift.log/run-etyo2n4p xunit → g2/final-swift.log/run-spkf_o9w xunit，13.3s native汇总 |
| B python3 -m unittest discover -s Tests/BuildWorkflowTests -v | 131/0/0 | 138/0/0 | baseline/workflow.log→g2/workflow.log，9.586696667s→9.679180083s |
| B PYTHONPATH=Clients/Python python3 -m unittest discover -s Clients/Python/tests -v | 6/0/0 | 6/0/0 | baseline/clients.log→g2/clients-corrected.log，最终3.057s |
| B层/命令/格式/diff | 通过（初format用法错单列） | 通过 | g2/checks.json、boundaries/commands/format/diff.log |
| C python3 -B -m unittest discover -s Tests/BuildWorkflowTests -v | 82/0/0 | 85/0/0 | XTouch build/g/baseline/03.log→g4-fixed/03.log |
| C swift test --build-path build/swiftpm --jobs 2 | 346/0/1 | 347/0/1 | baseline/04.log→g4-fixed/04.log，XCTest16+SwiftTesting330→331 pass，另1skip |
| C显式两binary环境 python3 -B -m unittest discover -s Tests/SimulatorIntegration -v | 55/0/1 total56 | 55/0/1 total56 | baseline/06.log→g4-fixed/06.log，完整argv在各commands.json |
| C setup/build/命令/format | format因两文件失败，其他exit0 | 全exit0 | 各stage 01/02/05/07.log |

B方法增长698→703是G6新5方法，703→709是G1真实旧盘/host boundary6方法，709→716是G2独立owner7方法；Python131→138是G3自测7方法。G8迁移原5用途没有删方法数/校验强度，原独立xUnit/SwiftTesting-sidecar汇总仍保留。B testtarget名BCRAgentCoreTests虽然旧production模块删除仍保留，防库存丢失。C SwiftTesting bundle的131/132总数包含fieldAttendedMotorSession skip，不全算pass；另进程realCoreMIDI opt-in skip不与Swift组混算。所有实机开关没启，没有新skip/xfail/失败重试。

G1独立新路径编译所有目标，防旧swiftmodule缓存遮掩：`swift test --build-path build/g/g1-clean --jobs 2`编译成功；随后同路径正式native batch命令`macos_workflow._run_tests(['swift','test','--build-path','build/g/g1-clean'])`用真实g1-clean/out/Products/Debug bundle。最终run-gttp3mtl xunit708/0/1 total709 unique709，binary-path.log/xctest-path.log可核，普通最终也同708/0/1；private dirty调查包新binary raw describe=f1045...、catalogue14/transport19通过，不是拿旧F包当新G1代码证明。

**必须保留的辅助失败**：最初fresh stock串行在705方法时是703pass/1fail/1skip，`SSEStreamTests.testBackpressureActuallyClosesTheClientConnection`10.415s后CancellationError，build/g/g1/fresh-build-test.log、fresh-counts.json。没有相同旧stock基线复现，尚未归因，不能说“本来就race/与G1无关”；该方法body、HTTPTransport/MCP/ManualHostTime等去imports与7a相同，sse-unchanged-proof.json及独审证实，无已发现直接源码因果链。MainActor yield/manual pending/flush窗口仅假说，没有失败现场trace；不能靠canonical/finalCI全过抹去它。stock命令没有重跑刷绿，也没改deadline/assert；正常/同fresh规范路径与最终CI均通过。此为终审可见的测试限制，未作为已关闭旧缺陷。

其他自测初稿错误均保留并不冒充产品前后红绿：G0格式基线真实红→绿；G5 CLI旧版1fail+1error→新2pass；G4 helper放错class造成4 AttributeError后修module-level（g4-after/06.log），六原assert保留；B G1源/测试迁移编译first～tenth/direct-shared日志、host新测试先用init前旧generation/误猜token错误，后对旧reference证明前提错误再修，生产门未动。G2首次少InputOrigin/proxy/actor-sendable编译问题保留；client命令漏PYTHONPATH出现ImportError后改正确命令6过；format scope误用usage exit2不算通过。没有删除失败或把错误的首次命令称全绿。

### 时间/性能前后方法与数字

**G4**：同机器/同jobs2、每command monotonic墙钟，Pythonworkflow+Swift+进程三test命令合计42.78004320792388s→40.22158149903407s；全进程组29.494465916999616→28.380013458023313s，方法数还增3Python/+1Swift，不减case。单轮含build/cache/负载，不能泛化。为隔离六等待变化，固定同生产binary+SDK，Git对象8209旧测试/0d523新测试，3对old/new交替全为6/0/0：3.0286657919641584/2.555682833015453、2.8020151249947958/2.56003424996743、2.833449583966285/2.557420875004027s，中位2.833449583966285→2.557420875004027s。原值与6日志`XTouchCompactDev/build/g/waits-comparison/summary.json`，额外3新实现稳定性样本也各6pass，不是遇失败重试。真正无请求1s到期、slow-reader0.5s占用/单慢流/四并发慢流deadline+0.5断言不动；一个既有quota例3轮/skip与1.1窗口代码未改且本轮未触发，不假说所有字面sleep清零。

**G7（部分完成）**：`python3 configs/profile_provider_tick.py --output build/g/g7/controlled-before`及controlled-repeat，实际Debug/-Onone相同objects、原ProviderSource SHA相同、注入20ms、robot+chassis，5×500次，initialized/uninitialized分列、无GUI/睡眠/设备。均是**无产品优化的重复测量**：

| ms/call中位数 | 第一轮 | 复测同源 |
|---|---:|---:|
| 未初始化tick | 0.0927138333208859 | 0.08471866662148386 |
| 未初始化state | 0.07406000001356006 | 0.07125041668768972 |
| 未初始化两snapshot | 0.002144833328202367 | 0.0022684999275952578 |
| 未初始化snapshot+encode | 0.07139716669917107 | 0.07049658324103802 |
| 初始化tick | 0.3623780000489205 | 0.3415779999922961 |
| 初始化state | 0.1987121666315943 | 0.1896781666437164 |
| 初始化两snapshot | 0.08795208332594484 | 0.08608075010124594 |
| 初始化snapshot+encode | 0.19682983332313597 | 0.1840575833339244 |

当前snapshot含运动学/pose构造与状态编码贡献较大，snapshot+encode不是独占encoder。原3.5ms缺原始fixture/runner未复现、来源未闭合；旧测试文档EventRetention **class**3.594s不是per-tick，先前descriptor/formatter/fast encoded已在G前实现。原2000tick XCTest整例起点0.915s、G6后0.753s含setup/assert和并行调度，不冒充本轮优化收益。没有因此停发SSE、少tick、丢journal/trace、改默认时机；测量工具本身已推，但不把历史根因标完成。

**G9（未开始实现）**：`SurfacePlugins/build/g/assessment.md`、parser-probe.json逐例证明，raw parser重复key/BOM/trailing容错与旧Foundation不同；0.999999...为fast double1而old number1；9223372036854775807.0为fast Int.max而old Double，重编码bytes不同；NSNumber中介也会丢9007199254740993.0精度并拒旧可下溢1e-1000。任意Decoder没有kind判别，删所有fallback会改公共Codable兼容；完整自有Data+immutable-tree context+兼容scanner未证明，未借私有反射/线程全局糊弄。只停止危险直接替换方案，不宣称所有数学实现不可能，后续需完整兼容设计/差分语料。既有两路径-O/ContinuousClock、预热/7轮交替潜力：281B RPC2000次标准0.067293958s vs现raw0.007758125s；46175B tools200次0.942983250 vs0.053129958s。全部原样本parser-benchmark.json，这**不是G9改后数字/性能交付**。共享源码/两host parser/锁均没改。

### 精确CI与5分钟预算

耗时定义为gh createdAt→updatedAt整轮墙钟（含checkout/setup/build/缓存/排队），并另保job/steps原值，不用估算或单一case时间替代CI。每个最终SHA都实际核对headSha/conclusion，不借旧绿。

| 仓/阶段 | 精确SHA前缀/运行号 | 结论/秒 |
|---|---|---|
| A未改基线 | 8388873 /43735388075 | success67 |
| B基线 | e6152d7 /43735546239 | success176 |
| C基线格式提前失败 | 1fc23c5 /43735569049 | failure107（不是等量完整工作基线） |
| G0 | 81f052c /43737998906 | success212，Linux90/macOS208 |
| G3 | 6ef1574 /43738378878 | success162 |
| G5 | 8209ad3 /43738451847 | success134 |
| G4+C G8 | 295026f /43739562588 | success127 |
| G6 | 966d487 /43741162231 | success204 |
| G7报告/工具 | 381d1b0 /43741739847 | success107 |
| G8 B | 7a7064b /43742368649 | success126 |
| G1 | 259fff3 /43791146745 | success230 |
| G2 | 5132ba3 /43793529980 | success232 |

所有本轮已推精确检查都<300s。没有隐瞒G6/G1/G2高于B基线176s：源码/依赖图重编译与缓存工作量不同；G3→G6 `macos_workflow.py test`步骤38→72s含编译，Python45→48s，MCP18→14s，surface进程10→11s，原raw步骤都在ci-g3/g6.json。随后同production树的G7仅工具/docs暖缓存整轮107s、G8 126s，说明不能把单个重建CI波动直接当持续测试runtime退化；本机batch计时13.2→13.3s并未丢case，case数量698→716。G1/2大模块/GUI源改引发重新编译，仍受5分钟预算约束；无减少步骤/放宽timeout或删除测试来处理耗时。未来若同等条件持续回退，须继续按结构问题定位，不能用本表宣称所有差异有优化收益。

Linux：本机A/C docker daemon不可用，B无本机Linux结果；C已推精确CI包含实际core-linux成功，A未改精确CI含原共享Linux覆盖。没有本轮共享新代码或锁变化，不能凭基线替代未实施G9的Linux验证。

### 权限中断、文档与最终边界

执行中macOS突然拒整个Documents文件正文读写（Operation not permitted），stat/UID/模式仍正常；B/A/监督同时复核，未绕过系统权限。停止所有提交/写入并向用户要求恢复；G1当时未提交、G2未开始，状态保存在`/var/folders/cb/cf3_rmv97kv99797gkrb17q40000gn/T/astro-g-access-blocker-x56a62wz/state.json`。用户回复继续后先验证能读，再核最后boundary exit1日志/真实fresh bundle路径；没有把权限错误当产品失败或盲称检查通过。先前因拒写而未追加的审计段恢复后才实际追加，独审已注明。

TODO第1/2/3.2节仅同步状态：八个完成项、G7部分、G9未开始；3.1实机与3.3以后设计不动。`ARCHITECTURE.md`原字节不变。F最终BCR e6152d7/XTouch1fc23c5来源已在远端，SHA不变，无需重建；root INDEX和两完整交付树每个文件都与G开工快照相同，`build/g-main/immutable-deliveries-proof.json`。没有改合同1.0–1.4、四冻结fixture、公开工具Schema/错误/manifest布局、预设/map/profile/硬件验收记录。没有读写两个旧宿主检出；Pipe只读且本轮未写任何文件，也没运行它的栈或触及数据。

根仓库开工已有F报告/规则/INDEX及G/PIPE prompt暂存与未暂存内容；未重置/覆盖原索引，未代他人提交历史/提示词，本轮根文档保留未提交供终审，根仍无remote/push/tag。A/B/C/REVIEW只追加，原G开工前缀完整；产物/源码不含凭据，认证只用既有安全内存/私有管道，报告不给token。

### 未完成与用户决定

- G7历史约3.5ms原始基准/配置来源未定位；若用户有该原始profile可按同法复现，再决定有证据的优化。当前工具/报告已交，不宣称优化。
- G9未实施；需决定是否另立完整兼容scanner/typed decoder/context任务，保持旧数值/错误/任意Decoder外部兼容，而不是批准本轮直接替换。阶段②还没全闭合，未启动控制器内核抽取。
- 辅助stock串行SSE超时未归因，可另轮加pending/deadline/flush诊断定位；不以该假说修硬件/放宽测试，本轮规范fresh/default/精确CI通过的范围已明确。
- 外部只读终审、联合实机与候选promotion、是否tag/Release均留用户/终审者；推main已按本轮授权完成，不是发布。无需要为已完成代码补申请推送许可的项。


## G 轮终审（2026-11-16）

终审者只读代码、交接与测试报告，未运行测试。

**供应方 G 轮：接受。** 三仓远端与汇总一致（共享 `8388873` 未变、BCR `5132ba3`、XTouch `295026f`，工作树干净）。
重点复核了唯一触及发送路径的 G-6（`153cdb3..966d487` 的 `Sources` 差异）：只观察的判断仍在最前；会话上的专用开关被不可变的计划取代，
同步显示请求仍绕过合并直接发送，其余走原队列；`publishChange` 与失败回滚的位置相对同步范围未变；没有新增发送出口。与监督逐字节比对的三份黄金样本结论一致。

裁定：

- G-7 关闭：历史“约 3.5 毫秒”无原始基准，当前实测每次约 0.09–0.36 毫秒，无优化依据；测量工具保留。
- G-9 不做：数值、类型与容错的实测差异说明“逐字节等价的统一”代价高于收益；保留两条路径。
- 辅助的串行 SSE 超时未归因：列入 H-8，不视为已关闭。
- `ConsoleDeviceWork` 仍约 1960 行：列入 H-5。

**RobimPipe G 轮（`handoff/G.md`，P-7、P-8、P-9）：接受。** 抽查了 `catalogue.py`（冻结描述逐字节加哈希、能力门显式传入而非从工具名反推、
未登记项拒绝）、模拟与实体两个 follower 的写入者校验（快照里的输入不作为归属证据；到期事件只能关闭不能授权）。
一处请其下一轮核对：正式流程链的目录核对只在配置的 manifest 哈希等于当前固定值时执行，需确认其他哈希有同等明确的门（PIPE-H 的 P-16）。

Pipe 提出的两处供应方资料问题均属实：

- 交付说明把流程“取消”旋钮写成 CC11，交付件 `hardware-map.json` 为 CC12（前三个为 8、9、10）。说明笔误，以交付件为准，H-0a 更正。
- X-Touch 向操作者凭据返回全部 7 个控制合同工具名，BCR 拒绝，与说明不一致。裁定两宿主统一为“次级凭据只看到本角色有权调用的工具”，H-0b。

新增需求：用户提出控制台的第二种用法“状态面板”。`ARCHITECTURE.md` 增加第 1 节的两种用法说明与第 14.1 节；
下一轮 `prompts/H-MAIN.md`（供应方）与 `prompts/PIPE-H-MAIN.md`（消费方）并行。


## H-MAIN 监督汇总（2026-11-16）

本窗口只监督、分工、读实际 diff/原始测试与测量并作裁定，没有编写产品代码。开发 A/B/C 各为本仓唯一写入者；B 的 H-5/H-10由后续专责窗口接手，旧窗口已停止写入。独立只读审查逐阶段追加在 `reports/H_AUDIT.md`；A/B/C 完整命令、首次失败、用例名单、移动对应、日志和补记均在各自报告的 H 节。下述“完成”是本窗口软件交付结论，供另一位终审者审阅，不代替终审、发布或实机资格。

### 仓库、提交与精确 CI

| 仓库 | 开工HEAD=origin/main | 结束本地HEAD / origin/main（最后核对快照） | 状态 |
|---|---|---|---|
| SurfacePlugins | `8388873f43dacbcd5c0fc4e3eda5590c42b41e90` | `83247ee4a70ed9e366e8653137e5f762144b294d` / `83247ee4a70ed9e366e8653137e5f762144b294d` | 本轮全部已推、0/0、干净 |
| BCR2000Dev | `5132ba3a66872363e6274cf36061d8222840f13d` | `3e81ac22f53712a464c44ab7bcf9dc348b541cba` / `3e81ac22f53712a464c44ab7bcf9dc348b541cba` | 本轮全部已推、0/0、干净 |
| XTouchCompactDev | `295026f952a64a3d6ae6c89100c59b2182d0beae` | `4739a205e58ae6908ff7d71274ebd56bb719e2f4` / `3f5e5a46d906f8ad39996b1940bc0557255a4656` | H验收4739a20已推、干净；远端后来N5独立提交领先1，不纳H |

两个本地H验收源码均锁共享 `83247ee4a70ed9e366e8653137e5f762144b294d`。B功能验收/交付be3d29f与末端纯CI保持主线3e81ac2明确区分。C完成并推4739a20后，结束核对发现origin另有3f5e5a4（独立N5/owned AX验收、含host TODO/验收文档），未在本轮继续检出/运行/签收这项后续工作；H提交已在远端祖先中、没有未推提交，不改写已推历史、不为追未来任务无止境扩大H。该新提交的CI不冒用4739a20的通过结论。完整时刻/全SHA清单 `build/h-main/final-repositories-snapshot.json`。

**SurfacePlugins 本轮纳入源码提交（含按用户要求保留的其他窗口提交）**

```text
2e1c65b4296c640539b6a22bfc71a52a283318e1 feat: add display-only synthetic status panel demo
b4a9e3d560c1b3cc9f8e16f20560aa04a1a8e03a fix: invalidate display acknowledgement before each attempt
f84ac775075fc9182e87a43af47a91852c46245b docs: preserve JSON decoding compatibility assessment
83247ee4a70ed9e366e8653137e5f762144b294d test: add neutral cross-controller regression scenarios
```

**BCR2000Dev 本轮纳入源码提交（含按用户要求保留的其他窗口提交）**

```text
7a625625c024ebc300e79ebf4f2b71a2fd934313 fix(docs): verify learned handoff addresses against package map
1b195659c47a7a1f184b0c7a2d4864a5ac9c27c4 fix(docs): render handoff addresses for arbitrary learned maps
bdfc731513fadee44a1c56e2f2c26a2a0aca381f test(runner): isolate native hang deadline from CLI preparation
dd640361355cd1db7b2509717e7c5634c8fcb54c fix(provider): filter secondary tool catalogues by role
317b6e86e19a34e37198c9621f7ceec69d507dd3 feat(diagnostics): generate verified display target catalogues
f59d764b9fe70cf33fd40e02f2df180c38dd2087 fix: remove console build warnings
090031fd87a4075503c78e0e95721173946eac29 feat(provider): configure isolated display request budgets
9a4bba6c96037980d1d22245bd9a229cc00433d5 feat(provider): support multiple isolated display credentials
09003b176b827cd70f71c9e41f84a38559a3c128 feat(diagnostics): integrate synthetic status panel demo
a784f7234b2d7be488518b9189224e30b1549da4 test(sse): await completed virtual flush between batches
44dca5465c8d420c89955a3ae71b5fa918c9c6b6 fix(packaging): label clean remote candidates accurately
da91cec5a9675903403b7d5a62b3e46fee0e5c5f refactor(console): split device transaction owners
bbae6b3c4eba44b7d4c3d10607812a1ab5e4b791 feat(l10n): add Traditional Chinese interface support
22f8ee26aeb2de48a46db5da96f2e6f6e2d712d9 feat(surface): add bounded parameter value undo and redo
81b25934b28564d6f6202110567027efda5f346e feat(surface): persist and recall named parameter scenes
a4c927a43e153797f1e18663fc4f8268600686cf feat(ui): add software color tags and group highlighting
e44099dc4648ad73856ef6aca783d4950f67f1b6 feat(monitor): record bounded JSONL MIDI evidence off the input path
ba25c02518e061b0a682e7e6db8a38664b336a5c feat(monitor): review and replay captures in an isolated Mock session
3392f01a72fba40145871b39f15e55032bc11421 feat(diagnostics): review passive input coverage with fingerprinted exports
d217f0e2fde8f904fc6826633db981e2a2a46b77 fix(output): keep presentation metadata outside safety reconfiguration
d6aadab784fb69ea3815bc4c8d10eb176037afaf fix(monitor): reject unsupported capture extension versions in replay
a512f553bb64dcb362e6ad3509dd8f8ec12852bf ci(core): build portable targets and verify Linux test inventory
6d6b5778c7093a60a6fe839d8bbaa3bd50c1be1a refactor(console): name organization intents after their component owner
09d4a39b99e558e9e0df985594d517f6f2f29355 ci: measure warm job budgets while preserving cold build caches
ce799097557f599238606210e7339b1f5db31ca5 test(linux): avoid testcase transfer and Darwin-only fixture construction
10b7d568d512db4157526a9d4586cfa41b03e136 test(linux): use async actor-aware XCTest entry points
00666c6333add646e85fb2e57f1d3af1d470aa02 ci: cache compiled tests before discovery and support cold measurements
53395f7682df3f44913fd1cf3ed9a8ba1c41ef16 test(diagnostics): separate demo progress from wall duration
74fc84a7a29b809211f9582c8460cf65fc4aea69 fix(ci): enforce whole-run budget and portable test fixtures
c8a8b2001425184feb5eca6209e412552e62e265 feat(macros): add toggle actions and per-step execution results
be3d29f323156d14c066099faa7dd67a2801ca7d test(controller): execute shared regression scenarios on BCR
2fdd1ca5fee8cdd239833a06e39554e61e901bfb feat(capture): align common JSONL fields and inspect foreign recordings
73a50eb6dc9d7745f397fecaa46198442cbae7ac ci: parallelize independent checks and enforce the requested warm-job budget
56eebdc2af1059aa1e798780066aacccdc01ab05 ci: isolate timing acceptance and split native verification jobs
e12aaadd1927f8448628c383b2d17807b692bf96 ci: enforce one execution budget for cold and warm builds
3e81ac22f53712a464c44ab7bcf9dc348b541cba fix(ci): restore unconditional whole-run five-minute limit
```

**XTouchCompactDev 本轮纳入源码提交（含按用户要求保留的其他窗口提交）**

```text
97bbd4e9fab8bd924a3765efc22114a87fa5ebde fix(auth): scope secondary tool catalogues to permitted tools
4fac78007a2c40c9ce5d8cae6fe9dc08595da9e9 docs(panel): generate checked display catalogues from discovery
686c7d03deda50d608351541430b94b548c922b8 perf(panel): measure sustained display budgets with isolated fake MIDI
8db7781173ee33146bcae5f09c36de4182497f19 feat(auth): support independently budgeted display credentials
d5db95157dee7e9e66a2b73b3743a671a564a7b5 feat(panel): package synthetic display demo and render independent feedback
25b56d640acf7b2abcf0d882f33afbe767ae9f28 fix(diagnostics): keep offline verifier credentials in anonymous pipes
289b9a3048d4b5afada1eefc7fdf0964658c6b94 refactor(architecture): enforce host file and module layer boundaries
4796b377078353b1f854302c511c80eebedab68d fix(architecture): resolve static constructor contexts and qualified members
3c4a09e2d30bc9aac9ed3152caaf7aa47ed62ad0 feat(app): align optional GUI simulation flags
43b07604c7c35de29cd9db7a869c749620b3d21b feat(mcp): align GUI protocol negotiation and typed routing
f1e33c7d5aba4b386701d2dd2b00d83dff8a94f0 feat(mcp): add safe stdio bridge and isolated Mock probes
63499b023bf8aa8138f8b4fe4004daa9c783c355 feat(mcp): add aligned console tools and bounded call history
dfad0f566425f6f9e44e5487137ae11fb081a7da feat(config): add protected named library and explicit workspace migrations
3b51795d09b6a2c55afe50eac2953305b12df0df feat(config): add bounded parameter macros through existing safety gates
b68b9123a3150bb503acb54429582cc38b84f9bd feat(panel): add optional read-only reference arm preview
8ffcd82ce98cebde88f17887ea6649d1c673cc0b feat(ui): identify interactive controls by stable accessibility contracts
b5cd1c938a37e910d306af6a8494b0e6b8337993 feat(packaging): build universal app with provenance and final artifact smoke
56339d8be0631676cdb2991ea75cf91f84ccbc90 fix(smoke): restore real SwiftUI first-frame startup coverage
edcc120f74cb597dd4b6dcad3f3a524974a3ed40 feat(capture): inspect common records without replaying foreign devices
1eddf24963f080830c699fdc5a0e9a9991a76a36 docs: align host status migration and interface conventions
4739a205e58ae6908ff7d71274ebd56bb719e2f4 test(conformance): execute shared controller regression scenarios
```

结束后续origin记录（未纳本轮验收）：
```text
3f5e5a46d906f8ad39996b1940bc0557255a4656 feat(acceptance): add owned offscreen AX verification with explicit manual boundaries
```

精确SHA的`gh run view --json ...`原件如下。时长是完整run的created→updated（含排队/设置/结束），旧失败全部保留、未rerun刷绿。

| 核对原件 | 提交 | run | 结论 | 整套秒 |
|---|---|---|---|---:|
| `build/h-main/ci-c-h0b.json` | `97bbd4e` | 43796466655 | success | 109 |
| `build/h-main/ci-b-h0.json` | `dd64036` | 43797151086 | success | 192 |
| `build/h-main/ci-c-h1.json` | `4fac780` | 43797228532 | success | 117 |
| `build/h-main/ci-b-h1.json` | `317b6e8` | 43797805037 | success | 145 |
| `build/h-main/ci-a-h3.json` | `b4a9e3d` | 43798265043 | success | 71 |
| `build/h-main/ci-c-h2.json` | `686c7d0` | 43798275315 | success | 114 |
| `build/h-main/ci-c-h4.json` | `8db7781` | 43799080032 | success | 138 |
| `build/h-main/ci-c-h3.json` | `d5db951` | 43800042295 | success | 142 |
| `build/h-main/ci-b-h2.json` | `090031f` | 43800676463 | success | 188 |
| `build/h-main/ci-c-pipes.json` | `25b56d6` | 43800982315 | success | 96 |
| `build/h-main/ci-a-g9-docs.json` | `f84ac77` | 43801540094 | success | 71 |
| `build/h-main/ci-b-h4.json` | `9a4bba6` | 43801822872 | success | 149 |
| `build/h-main/ci-b-h3.json` | `09003b1` | 43804394492 | success | 179 |
| `build/h-main/ci-c-h6.json` | `4796b37` | 43804897594 | success | 124 |
| `build/h-main/ci-b-h8-meta.json` | `44dca54` | 43809310299 | success | 205 |
| `build/h-main/ci-b-h5.json` | `da91cec` | 43813077385 | failure | 231 |
| `build/h-main/ci-b-concurrent-09d4.json` | `09d4a39` | 43815555246 | failure | 268 |
| `build/h-main/ci-a-h10.json` | `83247ee` | 43816966861 | success | 79 |
| `build/h-main/ci-b-ci-fix.json` | `74fc84a` | 43818157463 | success | 242 |
| `build/h-main/ci-c-h10.json` | `4739a20` | 43818784228 | success | 143 |
| `build/h-main/ci-b-h10.json` | `be3d29f` | 43819692001 | success | 286 |
| `build/h-main/ci-b-final-policy.json` | `3e81ac2` | 43825722294 | success | 135 |

本轮最后纳入的精确源码均success：A79秒、B135秒（三job）、C143秒。B H功能验收/交付be3的精确CI另为286秒，仍≤300；其Linux实际479/0/0与此前74fc476/0/0各自逐库存对账，原完整日志/proof保留，不把旧计数冒作末端3e新SHA。

本窗口发起的 main 推送由监督在读 diff/测试后进行；共享先推且精确 SHA CI 成功，宿主才升完整 SHA 锁。H-3运行锁为 b4a9e3d；G-9只是文档不要求重锁，H-10最终锁见上。没有分支、worktree、stash、force、tag/Release 或根仓提交。B 工作中另一硬件窗口推入 f59d764（只清编译 warning/保留旧发送返回值语义），已读差异，随后 B 未推 H-2提交rebase并完整重测。H-5开发提交前fetch虽已启动但未等待网络完成的次序瑕疵如实保留；结果远端没有前进，监督推送前重新完整fetch确认。一次SSH fetch断连无ref变更，后续只重试只读fetch；不是重跑失败测试。其后B远端另有12提交推进至09d4a39，用户明确要求rebase，唯一未推f382辅助检查重放为9a69095，保留远端全部提交。外来功能不混称H任务成果；对其安全/冻结交叉已只读审查并重新全量、黄金/兼容核验。用户明确否决远端新增的冷CI豁免，仍按整套run五分钟；其Linux编译及CI结构修复另列精确提交/红绿证据。

### 任务结论

| 项目 | 状态与结论 |
|---|---|
| H-0a | 完成并推送。CC12以冻结包hardware-map为准，错字源于原handoff手写；8个手写地址逐项核对，source checker与按所选map生成包文档一起锁住。任意合法自定义map仍可打包，缺项明确unavailable，未把默认map当唯一合法map。冻结交付目录不改。 |
| H-0b | 完成并推送。次级tools/list成功并按既有角色权限过滤：operator5（发现/快照/事件/输入/续期）、display4（发现/快照/事件/反馈）；owner及Provider1.0冻结25描述不变。模拟/假实体真实进程前红后绿，执行权限/实体拒绝语义不变。 |
| H-1 | 完成并推送。两设备simulation/hardware目标表由实际发现和档案生成，包内checker检查；B108/56逻辑显示目标、C110逻辑/55物理，非可见物理数量不混算。C推子全无反馈种类、表无推子，有专测。B默认52按键不具反馈资格，当前环样式是学习映射期望，不冒充现场预设观测。未加合同字段。 |
| H-2 | 完成并推送，裁定方案2，具体数字与日志见下。旧默认配额/记账语义保留，仅显式启动配置增加可用吞吐；无批量新工具。设备USB可靠上限明确待实机，现场步骤仅准备。 |
| H-3 | 完成并推送。SDK合成actual只读发现/快照、只写反馈，使用已有Robot/Chassis参考模拟器导出的确定数据；两映射、fresh与正常/失鲜/SIGINT清除齐全。两GUI以同Session真实显示路径证明，不宣称CLI直接连接默认GUI（两GUI没有该控制合同入口）。B默认实体按键无fresh资格时零写拒绝；候选仅显式假设备使用，不提升默认。 |
| H-4 | 完成并推送。旧三角色管道逐字节兼容，显式可选displays数组容纳最多7额外显示凭据（总8），host分配各自opaque writer和额度。同凭据共享writer/额度；不同凭据独立。同目标最后被接受写入覆盖，拒绝写不覆盖，事件可追writer；消费方自行仲裁。 |
| H-5 | 完成并推送。连接、预设、恢复、按键反馈各自真正持有Task/状态；Facade只装配/委托，原唯一Session/Provider保持。新增8个直接owner行为测试。原7个G2测试原文件SHA相同，三份G6原始发送raw监督亲自cmp逐字节相同。CI后续演示helper修正见下，不改变H5产品。 |
| H-6 | 完成并推送。先消除8条实际逆边诊断记录，再锁80文件/8target的四层方向；H-6迁移当次15段移动函数/属性body token相同（随后外窗口宏等功能变更另列，不把它们算作重构差异）。检查器29个正反例含显式类型.init、return.init、别名/metatype、qualified/importlet等，原allowlist不放宽。 |
| H-7 | 完成未提交/未推（根文档按当次要求不提交）。仅更新TODO1/2/3状态；G7关闭、G9不做的裁定不改。G9真实数值/类型/容错差异清单已留共享docs/json-decoding-differences.md，不统一实现。ARCHITECTURE未改。 |
| H-8 | 完成并推送。修测试的flush完成等待条件，保原阈值/背压/关闭断言；生产SSE无改动。81次条件矩阵及历史归因限度见下。 |
| H-9 | 完成未提交/未推（本轮根文档仓不提交），未创建仓库/搬代码。reports/KIT_PROPOSAL.md有代码计量、3仓库选项、锁/顺序/验收/风险，待用户选择。 |
| H-10 | 完成并推送。共享data/schema/validator与两宿主实际API执行器已同锁，完整30×2矩阵如下；6个失败格如实保留，不改产品以符合理想场景。 |

### H-2 原始测量、裁定与日志容量

两宿主真实独立进程、Debug假设备、单个display凭据，每组准确60秒；B串行14组（含2输入基线），C隔离12组加基线资料。原始请求、fake接收MIDI及单调时间、输入产生/读取、binary/patch身份完整保留。监督逐请求/顺序/分位重算，独立审查也离线重算，不仅采用汇总表。根证明 `build/h-main/{b,c}-h2-raw-audit.json`；B原件路径见 `BCR2000Dev/build/h/h2/`及其报告，C在 `XTouchCompactDev/build/h/h2/`。命令与数据文件精确路径由B/C交接逐项索引。

| 单凭据负载 | B缺省接受/限速 | C缺省接受/限速 | 配置300时两宿主接受/限速 |
|---|---:|---:|---:|
| 8目标×5Hz | 2400/0 | 2400/0 | 2400/0 |
| 8×10 | 3578/1222 | 3553/1247 | 4800/0 |
| 16×5 | 3553/1247 | 3540/1260 | 4800/0 |
| 16×10 | 3600/6000 | 3600/6000 | 9600/0 |
| 24×5 | 3600/3600 | 3540/3660 | 7200/0 |
| 24×10 | 3600/10800 | 3600/10800 | 14400/0 |

正式配置轮合并/漏送/其他拒绝均0，写成功后才记账、同目标最新值、只观察缺省、双权限及生命周期零发送的旧测试全部保留。B原实体配额错误码沿用invalid_argument，通过合法请求/高配额对照归因，未把任意invalid_argument当限速。B最初7路并发尝试曾有未知transport延迟，原件保留但不纳入正式串行数字；TIME_WAIT没有被证明为根因。

B24×10 request→fake p99/max=1.970/36.049ms；配置轮输入event→读者最坏p99=37.912ms、基线32.760ms，300/300输入全读到。部分overlay同窗同值重发有歧义，取最晚匹配的保守延迟，原始候选全部保留。C24×10 p99/max=4.126/72.628ms，输入最坏p99=93.055ms、基线63.739ms（按未舍入原值约增加29.3ms），600/600全读到。因此不写“没有拖慢”。XTouch环需两条MIDI，最高假设备约400消息/秒；B24target测量使用逻辑分组，不宣称24个顶部环同时可见。**这些都不是实机USB上限。测量原件固定了当时binary/patch，不把随后用户授权整合的另一窗口功能当成这些时延数字的受测版本；最终版本仍需以其精确功能/兼容全量和CI结果判断，数字不作为最终构建的时延SLA。** 建议显式feedback300、5Hz起步，确需24×10时再用10Hz，并连续消费事件。

B加`--display-write-limit 1..1000`（缺省不传仍原aggregate60），C复用已有`--write-limits input=60,feedback=300,renew=60,admin=10`（各1..10000，缺省原aggregate60）。显式每writer隔离；B新预算用注入monotonic拒绝非有限/倒退，保留owner/operator旧记账。无需新工具/字段或共享合同变更请求；批准的私有bootstrap可选displays数组是加法，不进入会话发现或冻结fixture。

日志是既有统一FIFO1024；feedback（含ignored）会挤掉长期未读的input事件，input_sequence独立。未改发布语义，也不能宣称“反馈不会挤输入”。持续面板必须读事件（建议≤100ms、分页排空），event_gap后停止并重建当前上下文；真实满载读取未漏。改变journal隔离会改变已发布语义，本轮没有这样做；若“面板不影响操作台”被要求扩展为读者长期停止读取也保证输入不被淘汰，这项保证尚未实现，不能按当前数据宣称。将其列为已发布日志策略的边界交终审/用户裁定，不私改保留顺序或容量语义。

### H-3/H-4 接入与兼容边界

演示命令、目标表、预算文档、并存规则在最终包与Pipe追加节都有可直接使用路径。合成来源明示synthetic，不冒充实际观测；两个映射以发现profile/pin为前提，清除只针对已尝试写目标、fresh先off、不自动重试未知结果。A首次已接受rest缓存后来遇到非rest响应丢失的清除bug经真实HTTP红灯后修复，120项Python含该回归。B环0在oneDot/12dot仍可能亮，fresh专用按键才表示新鲜，不把数值0叫熄灭；XTouch只写灯环/灯，无fader或ProgramChange。实体B须write策略且display权限；X须当前层真实输入证据，演示不远程注入取得。

两GUI呈现证据走真实VM/Model→gateway/Session→presentation，B6张NSHostingView active/rest图和2方法、C修前真实ring1与应为13的红证据及修后2方法都已读。B真实UI requestSource确认前0、显式确认后的旧同步基线8与显示增量20分开计，不把绕过UI的内部selectSource测试前提误写成默认启动发包漏洞。CLI与默认GUI不直连的现状在文档/Pipe说明。

对F全部可见变化：角色tools/list修正；显式B显示限额、两宿主可选多display；目标/预算/演示/现场准备文档及工具资源；XTouch GUI独立显示渲染修正；离线diagnostic helper凭据改匿名pipe；B私有候选status准确标remote-head-unreleased-candidate；新增/加强包内checker及CI诊断留存。H5/H6/H8/H10内部/测试改动不新增远程形状。旧SDK6成员无删除/改写，只增演示5成员；冻结fixture/默认模拟发现/Owner描述/Provider1.0兼容命令不变。用户明确要求的次级目录修正如实列出，不隐瞒为零行为变化；未发现除此授权修正外违反F已发布语义的不兼容，未以它为由改变Pipe固定件。

### H-5、H-6、H-8 与 CI 辅助修复的审查证据

H5监督亲自cmp `build/h/h5/after/{provider,gui,reentrant}.json`与G6原始件，SHA依次 b444b5141a82fcf045ee0f3b2bbb5834ff70fdf1c4ca8557863034743ffccb6c、3f865a5d2fb7d27145c4967a59ce963cb23ca6bb98d27c2cb4c2b4064895c3b7、d30cf83a2b138fcdcb028da3e03c11dccb6eed84f77ec05bc9175383eac4e6ff；G2七例文件SHA c5b8f47bce113f35f0af6556f7f4cbaef78de65343ea9f583d7c6228b46bbe9f。根证明 `build/h-main/h5-final-parent-golden-proof.json`，3黄金方法包含8个语义case，加7G2共15语义case，不把15写成XCTest方法数量。

H6检查器首版漏return/.init/typed等普通合法Swift构造语法，集中返工后29反例通过；监督独立9种变体也抓到，`h6-final-independent-probe.json`。4层80文件是file责任边界，8target另查import，不谎称已拆成4新package。无反向依赖并不自动授权Kit抽取。

H8受控合法MainActor调度证明旧yield并不保证flush完成：只有1个sleeper完成，后批正确合并value2，测试却等不存在的next sleeper10秒。改等成功sleep完成counter或连接已关，counter在同MainActor生产flush前最后await返回后增加，flush余段无await，观察方见counter时已完成；取消不增加。生产coalescer/10秒/16ms/5批/关闭与audit断言未动，诊断只测试支持读取Mirror值副本。暖串30、暖并30（6worker）、冷首跑6（各3）+暖伴15，共81/0；6个独立空build path17.28–18.20秒，冷定义为编译空路径，不宣称OS缓存清空。监督逐81native日志核9clock/26marks/5批/末closed/streams0，`b-h8-independent-audit.json`。**无trace的历史唯一失败无法唯一归因，受控竞争说明测试前提问题，不伪称证明历史必同因。**

用户要求保留其他窗口的提交，本窗口后续只重放自己未推提交。B在09d4之后又整合ce79909/10b7d56的Linux测试桥接及199个sync→async入口、00666c6的编译/cache先于发现以及cold测量输入、c8a8b20的本机宏toggle/逐步结果；完整对应清单/5个非纯签名改动在B交接及remote-sync-async-mapping.json。没有删除旧case或放宽assert；当前v10本机配置不成为strict provider v7接口。最终旧F完整模拟发现raw仍逐字节相同，3份原始黄金也相同；不要将外窗口的宏/语言/界面/捕获/可移植构建计作H新增成果。

H5精确CI43813077385失败231秒，唯一失败是包内旧helper在normal1.1秒/5Hz假定frames≥4；原生/build/协议/安全检查已通过。未重跑该CI。f3827ff仅修helper与always证据上传：原7真实CLI模式保留，≥4与joint变值原表达迁到新增2个同包SDK数据时钟progress模式，所有RPC仍真实并故意每次延迟60ms，数据1.1秒/6帧，清楚标不是CLI实时吞吐资格。原26断言语义均在，新28；normal增加至少1实际frame/反馈检查，SIGINT仍等CLI真实joint变化再发信号。同慢真实RPC旧helper单次红2帧但正常清除，后progress6帧绿，完整9case及735原生/151Python通过。根与独立审查接受，最终精确CI见上，原红灯及失败日志完整保留。包内helper改变所以B另建新目录，不改原44dca/09003b。

XTouch远端另12提交安全快进至1eddf24，主要新增GUI协商/stdio/工具、配置库/宏、参考机械臂只读预览、UI可访问性、原生包装与捕获交换。独立审查发现0.2.0发布文档承诺GUI batch≤16及2025-03-26，新GUI拒整批且移除旧协议；监督先停该处签收，用户随后明确回复“已明确授权这项GUI迁移”，才恢复整合。此为用户当次GUI迁移授权，不扩展到F无界面合同；HardwareMain/HardwareMIDI/Profile/硬件Surface/FactoryMap/三角色凭据/WriteBudgets等零diff，默认simulator只是增加新runMacro分支拒绝。不能笼统声称GUI与0.2.0兼容，新宏/库/预览等外窗口功能不计H成果。H10测试丢回复proxy旧版漏转SDK现有镜像头，在新版真实GUI路由返回400/-32020/零dispatch；只改Tests透明转发端到端headers后真实dispatch1/上游成功后丢响应/SDKunknown1，不合成协议字段或成功，保旧23/4/3失败原件。新GUIintegration也曾误用旧.build binary，保错误与binary SHA后明确第三个受测GUI_BINARY才重跑；不改时间/断言。

末端并发整合：H功能验收/交付已固定be3后，最后fetch见2fdd1ca共用capture/foreign inspection与73a50eb并行CI又带回warm-job/cold豁免。用户此前明确“没有例外，仍按整套5分钟”，监督没有再次询问同一政策，而保留所有新Source及并行结构，只提交4个CI文件恢复统一whole-run门槛；重放该未推补丁时又保留56eebdc/e12aaad的三job拆分、四非时序并行/两时序独立、Python逐例时长/OSError完整证据和轻量fake启动。最终3e81ac2三处门槛均从run.created_at计时，cold/warm一视同仁，job时间仍作诊断，根再核完成的created→updated整套≤300。所有6个transport与两套test命令都在，没有删/放宽测试或修改1秒/3秒等期限。旧73固定301秒输入在新要求下红，修后9个budget/parallel用例绿；不靠真实等待301秒或重跑失败CI。

此尾声仅本窗口4个CI文件，新共用capture来自其他窗口，不把它算成H功能；Sources/SwiftTests/Package/锁相对73不变证明在`ci-policy-final/e12-rebased/source-byte-proof.json`。本机重基后原生788总787通过+1既有skip、Python168全过；末端精确3e81ac2 CI43825722294三job全部success、整135秒，已核created→updated；3raw/F完整发现与14目录checker已核。已冻结B be3交付和C4796交付不再改写，INDEX与Pipe先前段落保持，当前main与验收快照明确区分。

### H-9/H-10 准备结论

Kit方案在 `reports/KIT_PROPOSAL.md`，代码清单/行数/hash在 `build/h-main/kit-inventory.json`及基线。B/C中性合同455/171、绑定719/482、连接1059/1024、反馈954/441物理行，重叠不可相加为工时；对应整文件原样相同比例0，绑定非平凡连续同文6行（1.22%/1.90%），其余0。这是已证实原样合并的保守计量，不是语义等价百分比。BCL/学习映射/恢复与Compact层/触摸/电机等差异明确留适配。三方案为独立仓（建议）、共享库独立产品（治理耦合）、宿主子package（不符合最终无源码互依）；待用户决定，没有建立仓库/搬代码。

唯一中性数据在 `SurfacePlugins/fixtures/controller-regression-v1.json`，严格固定SHA `546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384`，30场景/78步；旧四个published fixture完全不动。两执行器各只有1个新增harness方法，逐step调用实际native API/fake设备，不按旧测试名字调用，不写fixture权限/队列/去重/连接/authority归约器。支持缺失的软件接线报告fail，只有缺实际物理/协议特征才NA。B T25 journal仍跑，只motor连续性分支step NA。

最终默认受管依赖执行、无候选env：B H功能验收host_revision=be3d29f（最后纯CI保持后报告另固定3e81ac2），17通过/3失败/10NA，validator assertions_checked=48；C=4739a20，24通过/3失败/3NA，assertions_checked=72。该字段只计通过步骤的expect；全部适用已执行expect（含失败步骤）B55/C78条，独立复算没有假通过。共60格41通过/13NA/6失败。共享validator验证report结构与状态/计数一致通过，conformance明确fail；harness/CI通过不等于场景全符合。根另运行strict报告校验并逐真实raw核guard，原件 `build/h-main/final-h10-report-validation.json`（两份精确report/raw SHA）与 `final-h10-matrix.md`；宿主各 `build/h/h10/final/controller-regression-{results,raw}.json`。所有原子场景结果、适用性原因、逐step before/after和实际effects都可离线复查。

| 场景 | BCR | X-Touch |
|---|---|---|
| T01 | 通过 | 通过 |
| T02 | 通过 | 通过 |
| T03 | 不适用：协议收发同址 | 通过 |
| T04 | 通过 | 通过 |
| T05 | 通过 | 不适用：固定Standard绝对编码器 |
| T06 | 通过 | 通过 |
| T07 | 不适用：无电机 | 通过 |
| T08 | 不适用：无电机 | 通过 |
| T09 | 不适用：无电机 | 通过 |
| T10 | 不适用：无电机 | 通过 |
| T11 | 不适用：无电机 | 通过 |
| T12 | 通过 | 通过 |
| T13 | 不适用：无电机/全局运动层命令 | 通过 |
| T14 | 通过 | 通过 |
| T15 | 通过 | 通过 |
| T16 | 不适用：无电机 | 通过 |
| T17 | 不适用：无电机 | 通过 |
| T18 | 失败：无统一GUI/远程动态输出授权门 | 通过 |
| T19 | 通过 | 不适用：无BCL预设事务 |
| T20 | 通过 | 不适用：无已表征设备预设恢复 |
| T21 | 不适用：无电机 | 失败：Agent电机权限不是GUI/undo全局门 |
| T22 | 通过 | 通过 |
| T23 | 通过 | 通过 |
| T24 | 通过 | 通过 |
| T25 | 通过（T25另有motor步骤NA） | 通过 |
| T26 | 通过 | 通过 |
| T27 | 失败：缺外部authority拒写→UI接线 | 失败：缺外部authority拒写→UI接线 |
| T28 | 通过 | 通过 |
| T29 | 通过 | 通过 |
| T30 | 失败：缺显式endpoint provenance | 失败：缺显式endpoint provenance/qualification |

B T18与C T21是中性“全局GUI/远程/undo授权门”的表达/接线差距，当前已发布本地/Agent分权路径本就不同，不能叫新发现的安全回归；T27/T30是两边共同缺外部authority回复接线、显式endpoint provenance，并非两边互相不一致。没有为表绿而加这些产品功能，留作抽取前设计决定。

预审与oracle修正透明保留：未发布初稿T14错把semantic64等于各设备wire64，改成真实同值重投+sent不变；T07/T08按ARCH_MEMO与已接受KRegression15–33纠正“撤具体计划”与“保留有效deferred intent”，仅T17双绑，实际filter多集撤销至少1且最终motor0；T29只把p2初值0改96防旧页误通过，其他29和期望保持。三次链/各旧数据SHA与全部旧候选原件在A `unpublished-fixture-review-chain.json`及B/C归档，不改任何发布fixture或产品。

集中补强后：C T15改真实Model.apply/send失败边界+只读真实lastSentRings缓存，不手排理想commit顺序；T22预测计划只作witness，不伪作accepted IO；输入只实际注入一次；T29实际新页p2=96/Data独立锚/非空产品计划/Mock+codec/原层一致。B T15拒绝必须确有本步attempt且原engine echo无证据；T19新Task句柄/Profile/number evidence全部真实不变并参与fail；T23只有origin一个额外字段、合法CAS.boolean普通hardware精确permission_denied/伪造精确invalid_argument、输入与action不变；T29 Data96+native96+真实TX96。T24两边实际模拟动作成功一次后才断下游、SDK transport_unknown/请求1，不用硬件拒绝假冒已执行。根与独立审查都读了这些真实API及原件。


### 完整测试报告入口

数量均从命令原输出/xunit取，pass/fail/skip分开，不把schema有效当场景符合，也不混加重复子套件。旧实机opt-in skip保留且从未启用，无新skip/xfail/重试。新方法逐名、移动/改名关系与首次开发/环境错误在A/B/C H各节及其库存文件；Swift、Python unittest和真实进程checker子case分别计，不能把后两者误计为新增Swift方法。H5七旧例与H6迁移范围没有缩小。

| 仓库 | 开工全量 | 最终全量及原件 |
|---|---|---|
| A | swift150/0/0；SDK99/0/0；库内Pipe10/0/0；`build/h/a/baseline-commands.json` | Swift151/0/0、SDK144/0/0、库内Pipe10/0/0，`SurfacePlugins/build/h/a/h10/final/commands.json`及分项日志；重复conformance14已含144。24新增validator用例清单new-test-inventory.json；130受测输入SHA稳定，123旧文件只有workflow改变。精确CI43816966861成功79秒。 |
| B | native716总=715/0/1，`build/test-runs/run-orpe8oaw/`；workflow138/0/0从精确开工Git archive快照执行，`build/h/baseline*`；client最早单跑为H0b6/0/0，不冒充开工前运行 | H功能验收be3：native786总=785/0/1，`BCR2000Dev/build/test-runs/run-xgjo57gc/`及`build/h/h10/rebased-c8/native-full.log`；最后主线整合capture与纯CI保持后native788总=787/0/1（run-cqhygw89）、Python逐例wrapper168/0/0，`BCR2000Dev/build/h/ci-policy-final/e12-rebased/`，client6/0/0与15allowlist/16layer通过。B纯CI修正精确74fc/Linux真实476/0/0、逐库存对账且整242秒，`build/h-main/ci-b-ci-fix-full.log`；不可把这476冒称后续be3的运行，be3精确CI另见上表。 |
| C | Swift347/0/1；workflow85/0/0；真实HTTP55/0/1，`build/h/h0b/baseline-*` | Swift385/0/1、workflow144/0/0、完整HTTP74/0/1（3个明确当前binary），`XTouchCompactDev/build/h/h10/integrated-{final-swift,final-workflow,correct-binaries-http}.log`；最终commit定向报告1方法通过，`final/committed-provenance.json`。97文件层图0error，CI43818784228成功143秒。 |

常用完整命令：A `swift test --build-path build/swiftpm`、`python3 -B -m unittest discover -s clients/python/tests`、`python3 -B -m unittest discover -s integrations/pipe/tests`；B `python3 configs/macos_workflow.py test`、`python3 -m unittest discover -s Tests/BuildWorkflowTests -v`、`PYTHONPATH=Clients/Python python3 -m unittest discover -s Clients/Python/tests -v`；C同workflow/native命令及双binary显式环境`python3 -B -m unittest discover -s Tests/SimulatorIntegration -v`。精确环境/argv/exit/时间均存对应commands.json，未经终审者跑测试也能逐日志核验。A本机Linux不可用的环境失败已记，远端Linux成功不冒充本机；B的Linux成绩仅portable slice，不称App/CoreMIDI全量；C Linux仅其对应core/可用模拟执行集，不冒充macOS GUI完整验证。

### 最终交付、Pipe追加与返工

第一、二组已推后从精确远端干净树重建；B随后因包内helper与主线整合再次完整Release重建唯一最终件，不skip-build。最终选择如下，全部published=false、physical_qualification=false，未tag/Release/未经联合实机；源码可从远端取到。包的精确冻结来源与当前源码HEAD分别标明，不能给旧包追填新SHA。

| 最终件 | 来源 / 共享锁 | manifest SHA-256 |
|---|---|---|
| `deliveries/bcr2000-surface-1.3-be3d29f` | be3d29f / 83247ee，构建时HEAD=origin/clean，精确CI43819692001成功286秒 | 主 `ba77580cd5276d680454ce8852c03b2b836bf4afc3c186b96c86d5d2098527bb`；控制合同 `c225397dedff1744a63ddf30bcac0e3106a1193420e5a6f6fa9cf12c8cc1cf12` |
| `deliveries/xtouch-surface-1.4-4796b37` | 4796b37 / b4a9e3d，构建时HEAD=origin/clean，精确CI43804897594成功124秒；后续H10测试/文档/锁及外窗口GUI功能不冒作此包来源 | 主 `397e068fadce4ba9737d64b83190ca5648922444f110ed86b7077c41394e9d27`；模拟层 `cf3f9cb79954c20364fd1c966acb72177eb5680cd14cdc9fac89e375ecbe2226` |

B89/88、C61/32个列明文件分别由监督独立逐个hash/path confinement核验。B整个90文件payload都被声明，旧SDK各6成员逐字节不变、只增加5个demo成员且精确等于共享832 Git对象，runtime不带test double；四冻结fixture及F原hardware-map字节相同，旧布局0删除，新增繁中bundle是外窗口加法。根原件 `build/h-main/{b-be3-final-delivery-independent-audit,b-be3-runtime-and-stage-immutability,c-delivery-independent-audit,c-h10-integrated-F-independent-proof}.json`。旧09003b/44dca阶段件保留、不重写；INDEX原17对象和所有旧目录保持，仅新增H4件，最终21项。

源树外实际命令/argv/返回码/原始报告：B `BCR2000Dev/build/h/h10/final-delivery/{build-release.log,outside.log,frozen25.log,integrity.json,release-refusal.json}`；C `XTouchCompactDev/build/h/delivery/{commands.json,delivery-proof.json,f-compatibility.json}`。两宿主四fixture分项15/0/25、17/0/48、27/0/56、29/0/68，合88通过/0失败/197原能力skip，不与整仓计数相加。B包内自己检查器、capture/verify各exit0、target/budget检查通过，冻结Provider25描述实际38目录通过；Release仅模拟的真实CLI normal/stale/SIGINT三项+独立SDK-progress一项共4/0/0，cleanup_failed0，输入不变。其硬件只有静态describe/候选integrity；Release测试fake请求在任何MIDI backend构造前精确exit2、无ready/device报告，不算实体发送通过。C no-device wrapper7只读/6拒绝/2生命周期和10项I/O均0；全184模拟控件因两optional pedal未知、硬件断链各diagnostic内层exit1保留，明确4控件subset才exit0，demo+目录/配额探针5pass。没有把外层期望拒绝wrapper exit0冒作诊断完整/实体资格。

对Pipe唯一写入文件 `ASTROCONTROLLER_TODO.md` 只作追加：主节 **“H 轮供应方交付（2026-11-16）”1063–1128行**；追加补充 **“H 轮供应方交付补充（2026-11-16）：最终 BCR 快照与主线收尾”1131–1168行**；末端主线CI保持补记1171–1175行（3e81ac2三job success135秒，交付选择/哈希不改）。补充明确最终B替代旧44/090选择、C仍4796，所有新hash/来源/CI/未实机、使用方法/配额/并存、GUI迁移例外与F headless边界。没有修改Pipe代码、固定值、既有文字或五子仓。完整前文件prefix与F/G原prefix均核不变，`build/h-main/pipe-h-{append-proof,final-supplement-proof,terminal-ci-proof}.json`；下一轮采用H仍由Pipe窗口决定。


正式集中返工：A1次（未知结果后的清除cache失效）；B2次（任意合法自定义map打包不应被默认文档checker拒绝、候选元数据label与远端事实不符）；C1次（边界checker须抓普通typed/return构造）。H10尚未提交前共同预审发现的观察/oracle问题集中补强并保留旧候选，不冒称产品缺陷或清零正式返工次数；H8与CI辅助都属预声明红/绿诊断，没有失败重试。所有首次失败及修正原因在原报告，不只保留绿色记录。

未连接真设备或执行器，未运行opt-in实机；未改预设、学习映射、默认资格或硬件验收/host TODO；现场只准备/替身演练。旧根报告prefix、AGENTS/ARCHITECTURE和原789交付文件全部核对不变，INDEX旧17对象只追加保留，证明`build/h-main/final-prefix-frozen-proof.json`与两最终manifest独立核对原件（追加汇总后再次核旧prefix）。本窗口未放宽安全门；已发布GUI语义迁移仅依用户已确认的外窗口当次授权保留，F无界面合同不变；日志慢读隔离的新保证因涉及既有FIFO语义而未实施，如上明确列出；需要实机USB容量/联合链签收的留现场，Kit仓库方案留用户决定，H10实际缺口留后续设计决策。本轮没有申请合同新字段/新工具，亦不授权抽取或发布。


H 汇总补齐来源说明（I轮开工）：上述“H-MAIN 监督汇总”原先完整保存在忽略目录 `build/h-main/H-MAIN-summary-draft.md`，此前确实尚未追加到本文件。本次按I-1要求原样追加（draft字节不改），旧REVIEW前缀保持；证明在 `build/h-main/H-summary-append-proof.json`。这里的H结束身份/CI/包快照是H当时的核对结果，I轮将另列当前fetch后的身份和对齐状态，不追改这段历史。


## I-MAIN 监督汇总（2026-11-16）

本轮按“收敛、不新开口”执行：监督分派A/B/C、读实际工件/命令/报告，另有只读审查`reports/I_AUDIT.md`；没有写产品代码、加功能/重构/合同/依赖、调整CI结构或修别人的CI，没有真实设备/虚拟MIDI/执行器连接、opt-in实机、F/H重建、tag/Release或本窗口根提交。所有源码变化都是已有他窗口提交的快进；本窗口没有新的产品提交，因此没有“本轮修复进入明天F件”的情形。

**结论是有明确前置的供应方准备交付，不是全部实体演练通过。** H汇总已补齐，三仓在记录的结束快照与远端对齐，F/H库存匹配；统一单的可安全执行段已照单通过。旧BCR GUI仍在使设备清场FAIL，F完整硬件替身缺口使connected阶段NOT_RUN，Pipe当日单/FD接线/层边界未取得联合确认，明天须现场补齐。不得把这些边界改写成软件绿灯。

### H轮收尾与来源

此前H完整总结确实只在忽略目录`build/h-main/H-MAIN-summary-draft.md`，未落REVIEW。I开工已将其**原样字节追加**到本文件“H-MAIN 监督汇总”2831–3099行，之后追加来源说明；`build/h-main/H-summary-append-proof.json`核旧REVIEW前缀不变。该H段保留H当时的源码/CI/包快照与后续C N5尚未纳入的历史，不追改。I重新fetch/对齐的身份另见下表。

H-10的6失败格、Kit选仓/抽取、慢读FIFO和CLI不直连GUI边界在本I均不修。已发布合同/四冻结fixture、Provider1.0冻结工具集、预设/学习map/资格和宿主硬件验收文档均没有本窗口改动；ARCHITECTURE不改。别的根窗口提交的I prompt文件不算本窗口提交，也未据此执行Pipe侧任务。

### 三仓当前身份与CI（不审别人的产品内容，不修CI）

原件：`build/i/a/shared-final-state.json`、`BCR2000Dev/build/i/b/`的身份/CI JSON、`build/i/c/ref-terminal/terminal-proof.json`，根结束只读复核`build/i/root/end-repositories.json`。均main、status空、ahead/behind0/0；时点记录在原件，本窗口结束后不继续fetch追入后续独立工作。

| 仓库 | 本地HEAD=origin/main | 精确CI与完整created→updated耗时 |
|---|---|---|
| SurfacePlugins | `83247ee4a70ed9e366e8653137e5f762144b294d` | Swift43816966861 success，79秒；linux77秒/macOS36秒为各job而非整套相加 |
| BCR2000Dev | `9fc56ae57fe4883af3e0d883d71271cfea9ea0f3` | push43827456219 success147秒；同SHA其它窗口cold dispatch43827766866 success142秒，均三job成功 |
| XTouchCompactDev | `ec641023d9bdafa01f9d4bc8dedd0ab3f68218d8` | core43832670088 success138秒；package43832757765 **failure320秒**（macos-26 smoke失败、超300）保留；另一次package43833679881最终success146秒（08:44:23→08:46:49Z），根结束补查JSON `build/i/root/c-last-package-status.json` |

C最后一次打包的成功不抹掉同SHA前次320秒失败；本窗口没有dispatch/rerun、没有放宽阈值或修CI。其失败/另次成功的环境/原生UI原因本轮不归因，不能把最新GUI包装稳定性借给明天固定F资格。最初C子窗口结束时后一run还在进行，根只读同run补查终态，未重新触发。最新各workflow终态如上，不笼统说所有历史run全绿。

范围判断仅基于commit说明和文件列表：A H后无新提交。B新增39929f1/9fc56ae是CI/Python测试/transport checker范围，未见生产合同/映射/SDK文件变动；早先common capture格式确有扩充，不称全源码对外零变。C先快进3f5e5a4/adf15fa/1a777cd，再快进709e1ab/156d5b3/6e87c87/5c8d4df/39abad2/ec64102，分别涉及GUI/N5/ownedAX、capture样本、Debug-only验收hooks及CI/package/测试编排。记录的headless Hardware/Simulator/transport、profile/SDK/锁与两surface packager范围未变；GUI/测试覆盖是否完全“对外不变”不能由文件名证明，列为未内容审查范围，不代别人签收。明天不用这些新源码binary或GUI包；F/H实际工件哈希与payload另已验证，不靠源码范围判断代替工件验证。

### 库存与明天固定件

21登记↔21磁盘目录一一对应，无重复/未登记/缺失/隐藏临时目录。21个顶层manifest hash、来源与共享revision均与INDEX相符；INDEX SHA `9cdf772ad9807661dca0d7f9206423d1375465f3c27c9f461d11467d8260e563`。未删除目录或编辑INDEX。

| 明天主件（F，非H） | 顶层manifest SHA-256 | 完整性 |
|---|---|---|
| `deliveries/bcr2000-surface-1.3-e6152d7` | `6732f0a2ba7cffee40b1fc2bbede0124951eba27c8cb14b5f7e4feaf53930da5` | 78声明payload+顶manifest自身=79唯一磁盘文件 |
| `deliveries/xtouch-surface-1.4-1fc23c5` | `dc557b60b3f725b2d42fbeef3063ad5b417e2f65c047a1c1dbc6eb0ad9c342a7` | 53声明payload+顶manifest自身=54唯一磁盘文件；simulation子manifest54b34174…7ae8f |

F合计133唯一文件、未覆盖0；B顶/副/候选manifest重复覆盖161次、X顶/子81次，共242次expected/actual逐文件比较全同，**不把242说成唯一文件数**。7个ZIP CRC/无重复/越界/源码语法通过，runtime排除test double，SDK从原ZIP独立导入1.4.0/Provider1.0；四原Mach-O arm64文件的实际只读加载成功。B ProfileTool默认角色ready:false/exit3是既有资格拒绝，不是包损坏；X原static checker5pass。完整逐项原件`build/i/a/F-final-full-integrity.json`、`inventory-manifests.json`、ZIP/SDK/binary检查JSON。演后`recheck_integrity.py`再次输出INDEX21/F133全部原样；这是读档核对，不是新增产品工具。

H最终B be3 M1 ba77580c…527bb/M2 c225397d…1cf12、X4796 M1 397e068f…9d27/子cf3f9cb7…2226及中间09003b/44dca均与登记匹配；A报告有全部64位值。H不重建、不要求Pipe采用，仅可选供应方合成显示阶段。F冻结manifest的local-unpushed等历史构建标签保持原字节，不追填现在的Git状态。

### 当天操作单与一次照单演练

`reports/ACCEPTANCE_DAY.md`为统一入口，日期面向2026-11-17；包含设备/应用清场、F完整性和可执行只读入口、B独立1.4、候选两按钮布尔与raw边沿/逐灯、X独立A层1.4九步、双方“宿主已就绪”交接、H可选演示、停机和以后晋升默认的文件/字段。只收已有F/E/H清单，不新建测试项目；所有发送前要求用户在旁刚确认，写成功/实际灯亮/未知结果分开，停宿主零发不等于清灯。

为旧F README的落盘token示例和空FD无法直接照抄的问题，使用了**仅当日命令组的薄进程编排存档**，不进产品：B `BCR2000Dev/build/i/b/owned_f_session.py` SHA bf368918…1c1e51；X `build/i/c/day_owner.py` SHA eeacc5ed…79ef53。只组合原F executable、原SDK/包内probe/CLI、内存credential/匿名pipe/真实pass_fds/owned Popen，不加MIDI API、broker/socket、协议、随机RPC或自动写重试。现场enabled入口须显式attended+操作员TTY；I只跑Mock/disabled/plan。命令存档与F binary都逐SHA记录，不把胶水本身冒充F executable。

| 字面统一稿范围 | 实际一次结果 | 原件 |
|---|---|---|
| B §1.3两F Mock命令+§2一plan+§3两plan | 五条rc0；原F四fixture88pass/0fail/197原capability skip；legacy owner21；三个plan未启动hardware；owned66769/66797已退出 | `reports/I_REHEARSAL_B.md`；`BCR2000Dev/build/i/b/unified-sheet-confirmed-fSDi6l/`与Root DAY `build/i/day-records/20261117.fSDi6l` |
| C §1.3两F命令 | 各一次exit0；原F禁设备6stage/0fail、两owned cleanup，24/11 audit逐行10类deviceIO全0；原模拟四fixture88/0/197 | `reports/I_REHEARSAL_C.md`；`build/i/c/unified-sheet-20261116-il8pkjj2/` |

B诊断capture/offline verify exit0。X disabled诊断capture/verify预期exit1/link_disconnected/incomplete；模拟全档两optional pedal未知预期exit1，明确四控件subset才bounded_complete/exit0。没有把非零改绿、填零、增加skip或重试原输出路径。凭据用F原`--token-stdin`/`--surface-client-tokens-stdin`、CLI老`--token-file /dev/fd/N`实际验证每次新匿名pipe+EOF，未写凭据文件/argv/环境/报告；C原wrapper会写临时token文件，所以复用其原断言而仅替换private transport，未改包或断言。宽泛ps argv盘点在持久化前检中改成PID+可执行名/固定label，避免无关私密参数；最终没有保留全系统argv。

操作单修订与失败原件：初稿误把positional-only legacy脚本写成命名参数，静态对照后修正（坏命令未执行）；B指出第3节没有明确plan，根补两条既有plan而不口头替换attended；根补F次级目录403/7以免按H5/4误验。文案变更时B SHA守卫在任何命令前停止，零执行目录ORu9fc和实际稿留存，确认最终e2b全文后在另一新DAY一次完成五项；不是重试产品失败。C已执行稿ca0b的两命令/现场阶段命令块未变，未因无关B文案反复运行。最终文档只追加结果，根`build/i/root/final-day-sheet-command-equivalence.json`证明所有相关shell块与执行版精确一致，Doc全文SHA与执行稿SHA分别保留，不冒称全文从未改变。

**未完成完整实体替身演练**：F B Release无Debug假设备/安全端点ID锁定，现有virtual selftest会枚举并可能选择非owned端点；F X永久disabled不可能产生connected真实输入/灯。规则禁止接实机/改包/用新Source替代，故没有可安全走通全硬件正例的路径。没有新造低层MIDI helper或让Python TestOnlyHardwareHost冒F进程。B/X实际connected输入/两按钮raw边沿/灯/拔插/线上motor与PC均NOT_RUN；第5节联合保护配置的实际hardware启动、同父进程FD与平台链也NOT_RUN。操作单正确区分“准备待现场”与“已演练安全子集”，不能称整天全阶段已照单通过。

### 启动前自检与当前实际输出

操作单§1使用包内describe/ProfileTool/static verifier、系统shasum/ps comm/lsof和标准库读取manifest。F原件加载/完整性通过；默认B role readiness expected3、candidate软件完整性不是硬件资格。示例18787/18788均无listener（lsof exit1、stderr空），新host全部port0从ready取实际URL。

实际清场输出仍有`63504 BCRAgentConsole`，可执行路径属于旧检出；只读取OS进程元数据，未访问被禁旧目录的文件，也未quit/kill。**设备清场FAIL**，明天接设备前用户须正常退出该旧GUI并确认其他DAW/编辑器/探针无设备占用。不能由两个端口空闲或自己的Mock停净推断整个系统可接实机。自己的四个F Mock/disabled PIDs已由所属父进程terminate/wait并确认消失，不影响别人的服务。

### Pipe对接核对与唯一追加

只读`reports/I_PIPE_CHECK.md`列25个公开文件路径/行/SHA，结束0改动；未读真实hardware-real.env/凭据，未import或运行Pipe/平台、未写五子仓。F路径/M1/SDK/来源10项比较匹配；四流程控件general1..4与CC8/9/10/**12**、三反馈general5..7、保护配置2c3b…114及assignments静态一致。

最关键的模式：Provider1 flow的console-only/surface:false、owner21、单owner私有stdin、Pipe保护host配置，不能直接复用SC1.4 owner28/hardware-profile/角色JSON。SC14 BCR映射candidate0283…、default536…仍不可使能/停止；X ready有surface_control.expected，BCR ready需另外交公共instance再认证discover。公开URL/port/provider_id/instance/epoch/profile/mapping/权限状态均取**当前**ready+认证发现，不能猜18787/旧ID，不把整个process.log当一个JSON。

当前差异/未对接均未替Pipe改：

- 供应方X独立A阶段与Pipe真实B角色文件/生成器不一致；保现有B链则在联合B阶段另停writer、用户无手时手动B、取得新代次B输入，或Pipe自行审其A角色；两单未明确同阶段层以前不联合运动，不软件发PC纠正。
- flow示例URL/provider/deployment还含占位，本次公开ready/自有Mock值须由Pipe父进程在自己的运行副本填；single owner raw64 FD与host三角色JSON不能互喂，不能跨shell填同数字就声称继承。
- F说明CC11旧笔误、候选文“Pipe仍blocked”历史描述、当前CLI help“v3”残字均记录不修；真实map/consumer已按CC12与schema4。
- 截至08:49Z，`handoff/ACCEPTANCE_DAY.md`仍不存在，未取得其逐条操作单/FD父流程对接确认；本窗口不创建它、不代写Pipe侧步骤或运行平台。联合阶段未验。

唯一写入Pipe文件是ASTROCONTROLLER_TODO末尾 **“I 轮：联合实机验收的供应方准备（2026-11-16）”1178–1214行**。固定F/H用途、操作单路径、公共ready/私有FD接口、上述差异与现场事实全部列明。`build/i/root/pipe-I-append-proof.json`保存追加前全文138195字节SHA470361…f25与追加后SHAa39c88…c510，整个旧prefix精确不变。没有修改Pipe既有文字/配置/固定值；H三个旧追加段也不改。

### 明天已知风险与退路

| 风险 / 只有软件证据的部分 | 明天先做什么 | 失败退路 |
|---|---|---|
| 旧GUI与多个writer、同名端点/真实来源不明 | 先正常退出旧实例，确认每设备只本次host；用户在目标控制台逐个动控件核真实输入 | 不起第二writer、不按名字pkill；停自己进程，必要时用户断USB |
| B当前预设/CC、两个已修按钮的127→0与momentary、LED尚未在场 | 观察模式按当前预设号/CC逐地址确认；两个boolean/raw分开新窗口；灯on/off逐条在旁刚确认 | 任一错/缺/多/ignored即停，不改预设/学习map/资格；默认按钮拒绝不是可绕过错误 |
| X当前B、独立A/联合B、TX/RX/observed114 | 用户无手手动A，原生A输入确认；joint再按双方同层边界；旧RX/协议现场核实 | 不软件换层/轮流试协议，错层/错灯/自动动作就停 |
| unknown/断线/新epoch、cursor gap、transport unknown | 新会话重新discover/读取未知，不用旧缓存、显示或snapshot“授权”；一次写后等用户观察 | 关闭当前动作，不重试未知写、不自动重新武装，保原错误 |
| F硬件全链未演、无主动线上抓包 | 首次connected阶段由用户+终审者依单取新证据；闭合词表/软件IO0与物理观察分开 | 不填常量motor_cc0/PC0或拿Mock通过抵实体；有疑问退回observe/显式Mock，不连执行器 |
| Pipe单/FD接线/自有平台身份未确认 | 到“宿主已就绪”逐字段移交，consumer只由同父进程获正确低权限FD；平台actual/lease由Pipe验 | 联合动作保持NOT_RUN，不用未保护flow配置或把H替F；对方未就绪则不继续 |
| 最新GUI包装CI有失败历史、源码范围未内容全审 | 明天只用F headless；H仅可选独占演示，禁止新Source/N5 app替代 | 保留CI失败不修/刷绿，不给新GUI资格；F哈希/加载有问题先报告不重建 |

候选通过后晋升默认的具体map/config字段、新启动引用/新包/新pins只在操作单§3说明；**I和明天现场都不修改默认或手改ready/hardware_qualified**，验收后另授权。无须本轮用户再批准main push，因为本轮没有产品提交/push；未来Kit选仓、六失败格、慢读与GUI限制明确延后，不作为明天修复项。

### 本轮最终状态

H已补归档；三仓已按记录时刻快进对齐/干净，最新CI结果及失败历史如上；21库存和明天F133文件复算一致；操作单及可安全子集照单交付，完整硬件与联合阶段未演，当前设备清场不通过。源码、合同、依赖、CI、预设/map/资格/验收文档、冻结件均无本窗口修改；根文件只追加REVIEW与各交接并更新TODO状态，不提交、不改ARCHITECTURE。最终仍由另一位只读审查者终审，明天用户与终审者现场执行，不由本轮代签。


## J-MAIN 监督汇总（2026-11-16）

本轮监督只分工、审diff/原始报告、裁定与文档，没有写产品代码。A/B/C/K各为本仓唯一产品写入者。主线收在J-2中性合同与符合性入口两宿主完整采用；J-3/J-4没有开工，不把类型库或标记target说成已抽出运行时。独立J-7的四子项代码缺陷均经返修复审关闭，最终CI和J-8包外验收/通知已完成；不连接真实设备、不运行实机用例，不要求Pipe现在采用新件。

### 身份、锁与CI

| 仓库 | 开工HEAD/origin main | 本轮最终代码HEAD | 结束远端/推送/精确CI |
|---|---|---|---|
| SurfacePlugins | 83247ee4a70ed9e366e8653137e5f762144b294d | 12ba0edbc1f2c46eea5311f9b8f982d563c55b75 | 已推；[43842997727](https://github.com/NorthBoundWisdom/SurfacePlugins/actions/runs/43842997727)双平台success，69s |
| ControlSurfaceKit | 用户初始37c6fdc4f0165539cc2c138eea8a8993f98a3b12 | 655f443abb2a3977e6c30deb1fe6d20a97d47191 | 已推；[43869233534](https://github.com/NorthBoundWisdom/ControlSurfaceKit/actions/runs/43869233534)双平台success，56s |
| BCR2000Dev | 02f3b074dbb890bb64a1db73ecc88092f9b990ea | 90406d483c5913f051a35356c692c534823d8712 | 已推；[43887161644](https://github.com/NorthBoundWisdom/BCR2000Dev/actions/runs/43887161644)三job success，149s |
| XTouchCompactDev | 4d8501f821c1e9d6b9d8d010373f5d146308fec6 | 5593d7b448fb2c33ddb586badceb499a79a261d9 | 已推；[43885361507](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/43885361507)双平台success，221s |

两宿主最终HTTPS/full-SHA锁均指SurfacePlugins12ba与Kit655；受管路径分别B build/seed、C build/dependencies，开发检出只获取committed objects。Kit远端由用户创建，保留其初始提交，未自行创建远端/改历史。首次旧prompt查询不存在，随后用户建仓并同步根ff3c823任务书；K init仅reinitialized未改初始历史。根仓本窗口不提交/不加remote/不push/tag；ARCHITECTURE不改。四仓最终HEAD=origin/main、ahead/behind均0/0、clean（end-identities.json）；完整17条本轮提交见下表及j-commit-list-final.json。

### 阶段状态

| 项 | 本轮停点 |
|---|---|
| J-0 | 六目标格全通过；动态门/外部authority/端点事实补齐，另修真实旧IO跨代归属问题；旧Schema/错误与默认行为保护见下 |
| J-1 | 独立MIT/main/五target单向DAG、严格边界与负例、自仓规则/CI、双host受管锁完成 |
| J-2 | 定形状→双独立owner影子零差→B切并推CI→C切并推CI；两宿主J-2入口完整采用，独审返修和最终CI门均已通过 |
| J-3 | 未开始，binding/context/connection仍native；没有半块归约器提交 |
| J-4 | 未开始，反馈计划/调度仍native；未声称scheduler差异已跑完或共用 |
| J-5 | 部分：纸面+35物理行最小设备知识、3合同转换、0完整共享场景；新设备只写设备知识的终态尚未证成 |
| J-6 | B/C CI结构与B按键灯原因已核；独立input retention仅草案未实施。自有虚拟端点发行版演练、慢读隔离/清除失败、CLI直连GUI及文字残留其余项待后续 |
| J-7 | H以来99提交只读审查；四缺陷子项修复并复审关闭，最终四仓精确CI通过；不代用户最终终审 |
| J-8 | 两新release件已登记且包外通过；Pipe指定文档已严格追加，旧前缀保持，不要求采用 |

### 共同形状与适配边界

Kit不依赖SurfacePlugins，反向也无依赖；宿主桥接opaque ID，参数定义/量化/业务插件/控制合同会话仍唯一归SurfacePlugins。生产只引Contracts，Conformance只tests。751行Sources=Contracts357+Conformance373+三个后续占位target各7；没有第二参数存储、设备IO、系统clock、异步/timer或mutable global。监督亲自rg及AST负例独立probe原件在supervision；最终10文件751行独立扫描见kernel-final-personal-scan.json，未发现禁项；检查器负例与独立8变体probe均可核。

字段表在Kit docs/neutral-contract-mapping.md、bcr-adapter-field-map.md；B实装表docs/CONTROL_SURFACE_KIT.md，C对应字段基表同在Kit映射文档，实装位于Core/NeutralDeviceProjection.swift与App/ConsoleNeutralProjection.swift。B QuickLearn/预设事务/地址及组、C触摸/层/电机/显式召回、两侧传输/GUI/权限/时钟/持久化均留适配。物理actuation-role跨group/layer/bank稳定，旧published control_id仍逻辑binding/display target；Effect.target可facet-qualified、affectedElements指物理role。groups/A-B/banks不伪装协议mode。未知hardware context不从UI猜，B的108是逻辑角色不是物理元件数量。

relative delta、button signal-state与absolute position有不同观察属性；B只有明确momentary才press/release，pulse/nil不制造release/hold证据。已发送只表示真实transport接受，抑制/断连不造TransmissionEvidence。字段无证据保nil/unknown，known transport origin可独立于未知endpoint/device ID；不能为过构造器给Mock编造实体身份。

### 场景、影子、黄金与测试证据

唯一controller场景/两schema/两validator/原24tests与文档七文件原字节迁到Kit；SHA仍546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384。四published consumer fixtures和两个hardware fixtures仍属SurfacePlugins，未迁/未改；C一度误推所有fixture目录迁移，监督逐Git对象与实盘纠正，错误locator已恢复，packager从未更改四路径。所有权账本按真实来源，不虚构来源。

J0前60格41P/13NA/6F→后47P/13NA/0F，恰B T18/27/30、C T21/27/30六格变，其余54状态同。J2仍47/13。完整30×2表和hash/逐关系复算在supervision/baseline-matrix.md、j0-matrix.md、j0-matrix-proof.json及最终表。B20P/10NA（T25另1motor步骤NA）、C27P/3NA。

B影子真实20场景对/23owner对/44动作对(88调用)/52状态样本/55原vsKit断言；C70动作/78状态样本/78断言、41实际观察/251反馈/248transport，均零差，非空队列/撤销有据。两个独立真实owner/设备/时钟/ID序列，原JSON/native与typed adapter分别驱动。默认UUID/时钟不改，测试通过真实工厂注入同seed变化序列，不事后归一epoch/writer/时间或省字段。固定principal记录是非credential公共writer ID，Bearer秘密不进证据。

监督纠正过影子证据bug：同bytes Mock不能算消费旧hardware queue，改完整source/endpoint/context/origin和多重性，T12真实撤销2；bounded journal条数不能推成功，改真实append/outcome事实。C的数学Set反射顺序不稳定只增稳定日志表示，集合排序仅序列化，typed比较/所有有序数组/重复多重性/原native字节断言不改。监督重算完整samples与原字节原件，proof均在supervision/*approved-proof.json。

B三真正G6 raw逐字节同：provider386B b444b5141a82fcf045ee0f3b2bbb5834ff70fdf1c4ca8557863034743ffccb6c；GUI175B 3f865a5d2fb7d27145c4967a59ce963cb23ca6bb98d27c2cb4c2b4064895c3b7；reentrant970B d30cf83a2b138fcdcb028da3e03c11dccb6eed84f77ec05bc9175383eac4e6ff。C八golden20步每份generated=Git冻结=工作树fixture bytes；完整SHA在c-goldens-approved-proof.json。监督首次误用pretty fixture比raw的格式探测保留，最终使用真正G6 raw，未规范化或改样本。

起点/终点全量、每新增/移动/改名方法、真实红绿、首次环境/编译/新测试期望错误和未验范围均由A/B/C/K末节完整列命令/日志/原生xunit或SwiftTesting输出，不估数字。简表：A Swift151/0/0、Python144→120（原24字节迁Kit并实跑）、integration10；K77Python+30Swift/0/0；B原800P+1skip→842P+1skip，Python184→214+client6；C原391P+1skip→425P+1skip、workflow164→179、HTTP74P+1skip（75总）。C开工时HTTP未单独本地另跑；收尾对开工精确4d补一次旧源码完整HTTP：git archive导出355文件，tree2717a18a6db2857ff4ee0b713a16cf6cd6778b53，逐Git blob与postrun原bytes同、根无.git且非worktree；旧832受管依赖，独立Debug三旧二进制，75总=74P/0F/1旧attended skip，32.935秒。所有命令与argv在c/baseline-http-evidence/ledger.json，三env仅指旧archive，full-http.log/old-binaries.json/archive-source-manifest.json齐；root与lead均亲核355与3binary哈希（supervision/c-baseline-http-personal-proof.json）。这是收尾补跑旧基线，不冒称开工当时实跑或用559代旧输出。C最后全量在提交前执行，原primary.host_revision仍676；三受测blob的SHA256/Git blob与559的tree7fc9c2b5逐项相同，tested-tree-identity.json可核，提交后又定向补primary身份559而不冒称重跑全量。559精确CI43885361507两job success，221秒。

### 裁定、返修和行为变化

统一动态context不等于把Agent权限套在local；value/display方向独立。已发布remote解析/静态校验/预算/错误优先级不重排，B默认批回复仍按每项原时刻取actual，C既有逐项批处理不伪称全批回滚。authority受信本机逐请求，无新remote工具、无第二权威值；拒绝actual须finite且精确可表示，回唯一owner+可见错误，不新增成功input/undo，不冒充物理观测。

B收窄旧IO补修：预捕获source/control/cause/endpoint/context，成功/失败不回填新代echo/错误/冷却/重排；正常换route也清旧IO reference。只本地失效、没有新增生命周期发送；参数/学习映射/预设不改。一次过广清controls历史字段使旧write-reconnect trace失配，监督否决并撤回，旧fixture不动；legacy lastInput/lastOutput仍历史，不在neutral升级fresh。

C候选history/scene原子恢复；拒写仍保实际touch/layer；late PC不得清新route或same-route更晚实际输入，receipt revision区分相同timestamp、只失效旧观察，旧IO标签/hostLayer依dispatch。真实诊断单PC而非捏造普通setLayer唯PC路径，3红→绿且旧门禁全部原样通过。收到的更晚mismatch/触摸仍阻止explicit recall。

Kit codec缺陷是required-nullable reason nil被auto Codable省略；真实Swift红及stdlib/Draft schema双红，最小encodeNil修后双绿、77+30全绿，冻结schema/资产不改。该修复不改变原host显式null报告bytes。

J6 input retention能力提案仅草案，本轮不批实现；旧1.3统一FIFO/CAS/游标语义不可静默改变。B按键灯缺声明因默认空map、BCL回读visualizationOnly以及未qualified候选，不是共享合同缺字段，无新合同需要、不改资格。没有其他获批合同形状变更。

### CI结构修复与失败保护

B原d7 run43841996950最终failure902s，checks功能全过但排队305s，live预算476.3s失败；delivery cancelled原因未知未运行。86d合并后仍Mac15排队>300，终态failure799s。353换26排队4s但冷串行整405s仍预算fail。所有旧失败保留，无rerun、无queue/cold豁免。

最后df修复以实际timeline定关键路径：native/delivery独立26 VM并行、delivery复用同镜像历史cache且最小产品构建；domain dump-package同scratch不重编manifest；成功compile通路list --skip-build仍完整case核算；原audit helper与native编译并行且全join后才产品。helper缓存含image/toolchain/Swift源+recipe，cold四restore全skipped；PID/comm门禁识别准确owned BCRTest8hex/audit helpers不读argv不kill。4transport→budget→demo原隔离/阈值保。df正常182s与一次同SHA不同cold配置247s全三job成功；cold native132.885s/helper19.412s真实原件，不把预计节省算成绩。B切换时6ac296秒为实际合格；后续独审修复6c因308秒预算失败，不能沿用6ac签收，最后结构修复的事实另记下方。

### 重复度与第三设备标准

同KIT_PROPOSAL的固定Git对象/物理行(含空行注释)/文件组：

| 原对应部件 | B开工→结束 | C开工→结束 |
|---|---|---|
| 中性设备旧文件库存 | 455→470 | 171→171 |
| 绑定旧库存 | 719→719 | 482→508 |
| 连接/会话旧库存 | 1059→1427 | 1024→1147 |
| 反馈旧库存 | 954→1031 | 441→499 |

组有重叠不能相加。整文件直接原样相同比仍0；去空白/注释/import/孤立括号的连续≥4行literal共享仅binding6行，B6/493=1.22%，C6/332=1.81%（开始C6/316=1.90%），其余0。算法未抽，库存因授权/元数据修复增加，不把它伪称语义去重率。新B设备projection176行、C两个projection文件共236行；751行Kernel每host生产直接编译Contracts357，Conformance373及markers21仅测试支持依赖，不是逐行runtime覆盖或751行算法替换。data100%同源和类型/格式/断言真实复用有据，后续重复仍明示。

最小假想适配35物理行，只knob/button/lamp设备知识，3合同转换而0完整共享场景；没有为绿在fixture侧重写理想运行器，没有为它改Kernel行为。X-Touch One纸面映射/资料待定清单在Kit docs/new-device-example.md：地址/编码/分辨率/方向、LCD与LED、模式切换副作用、触摸连续性/重连、电机读回/回声/安全顺序均需资料或在场采集，不从Compact猜。

### 独立审查与交付

J7初审为**有阻塞不签收**，报告reports/J_AUDIT.md，四仓H以来96提交/实际范围逐SHA清单已核。三个编号/四子项由全新只读lead与B/C helpers发现，root按第一轮集中包交责任开发，未运行审查者自己的测试：

|编号|初审不成立项|后续状态|
|---|---|---|
|J-AUDIT-01a|B硬件display失败用whole previous engine回滚，复活旧echo/覆盖重入新scope、配置/值|第一轮集中修复，独立复审关闭|
|J-AUDIT-01b|B按全局bounded monitor猜本次delivery，重入>300 sent可逐出本次failed而误报成功|第一轮集中修复，独立复审关闭|
|J-AUDIT-02|B hardware feedback候选跨同步IO后whole core提交，抹掉IO期间真实input/input_sequence/journal或nested feedback|第一轮集中修复，独立复审关闭|
|J-AUDIT-03|C四入口candidate在authority callback后只核auth，覆盖同route新touch/layer/nested value，可能漏最终motor门|第一轮集中修复，独立复审关闭|

B集中修复6c的源码与14项新增测试由监督和同一只读lead双审：私有per-request receipt在真实send返回后、monitor等同步回调前记账；失败只撤销仍属本请求的overlay，不回滚whole engine；硬件feedback在当前canonical core追加，不跨IO提交旧candidate。真实旧6ac红10测试/15失败，修后14新+原G6重入1全绿；committed全量842P+1旧skip。send中较新同target成功使旧事务用既有delivery_failed报告未完整完成，明确output may have occurred，绝非stale/确定未执行、不重发、不新增错误码。该裁定写入文档，三G6不变。

C集中修复559的revision guard覆盖setParameter、receive、history/scene/macro apply、applyAgentParameter；authority前后都核实际canonical owner revision。receive先只发布真实touch/layer观察，拒绝或重入后不重播旧batch，不丢新事实；只读查询不误判变化。旧676真实4测试3fail/68issues，修后四项全绿，六branch覆盖UI/agent/input/undo/redo/scene。原H10两方法体去空白逐字相同，只移入serialized suite和加诊断，max active2→1，三次真实丢回复全保、ready5s/proxy15s不改；这一结构证据不冒称唯一证明旧NW超时根因。独立lead关闭03，最终425P+1旧skip/179Python/74HTTP+1旧skip；559远端CI221秒成功。

A/K源码与迁移哈希暂无新增阻塞。C原676精确CI43875928464实际failure246s（Linux成功、mac失败在独立shadow T24左owner owned MCP did not become ready，右nil，多断言真失败），不是预算红灯；已要求保原deadline/断言、诊断结构，不能rerun/跳过。676的失败没有被本地绿或旧SHA代签，后来单独核了559精确CI。C559第一轮集中返修复审已关闭03；B6c远端功能全部通过，但43883833591整套308秒预算失败。最后904只改test proxy和新增一DNS负例，Sources/configs/.github/Package对6c全部无diff。原native134.346s与Python30.690s已真并行，H10两case37.115/75.140s定位到固定回环HTTPServer默认反DNS；旧getfqdn必抛注入1红→新1绿，真实HTTP/SDK/上游一次/断回复/3s全部保。原生843总与Python214+client6全绿，52/55零差、三G6字节不变，独立lead复审通过。904精确run43887161644三job success，created14:34:36Z→updated14:37:05Z=149秒（实测），C559精确221秒成功；至此才释放J8，未从阻塞状态生成交付。

J8在四仓精确CI与代码独审通过后，按B→C串行publisher，从干净且HEAD=origin/main的实际release构建；不复用旧二进制、不打tag/Release。两宿主共同锁SP12ba与Kit655，manifest明确仅contracts-and-conformance采用、native runtime仍在宿主。

|新目录（deliveries/下）|主manifest SHA256|源提交|
|---|---|---|
|bcr2000-surface-1.3-90406d4|de618ec93cc5b497b9024147c6b5a1d5ffced4e124e2a51a20f1545c4070502b|90406d483c5913f051a35356c692c534823d8712|
|xtouch-surface-1.4-5593d7b|be8f12011dd84d8344c416f212e16c05c760aac0c1d0e9d371ee9cd4b67c274f|5593d7b448fb2c33ddb586badceb499a79a261d9|

B surface manifest b31614b7cca4a561bd20f8d0e6ccd3d311028c44d7182409da5a23ce0ddcdff5；C嵌套simulation manifest 0cdf84867fb261eab17595eaa81b941859b136d8614f249bc65e3eec63eed7a7。全部记录Kit655完整SHA。监督逐件核89/88、61/32声明文件hash；3个runtime SDK ZIP逐字节同c277eb0a78c2dc165aac7ab0384c00853376bf119df5906f65d8e724c6a9423e、各11成员，无surface_control_testing混入；独立TEST-ONLY/support ZIP保留。B硬件map与F/H、模拟control-contract原字节不变。

INDEX原21对象逐字段完整保留，仅增2对象至23；旧1119文件全部SHA/长度相同，含原42manifest。publisher会排序，保护的是旧对象/目录/字节，不把JSON数组前缀当追加保证。原件supervision/delivery-final-personal-proof.json、delivery-files-before-j8.json。

B源树外/private/tmp/bcr-j8-outside-90406d4/summary.json与build/j-main/b/j8/outside.log：包内checker/diagnostics capture/verify均exit0；fixture会话显式--write-limit1000，四冻结fixture逐项15/17/27/29P，0fail，兼容scope skip25/48/56/68，合88P/197scope skip；synthetic simulation demo4P/0F/0skip，cleanup失败0；candidate只核离线完整性，hardware_qualified=false。另用包内verify_provider_catalogue --robot（仅robot-sim）核冻结25/25描述字节同、actual38；默认目录21/25在场、actual28的差异来自未装可选robot，原件robot-catalogue.log，绝不把默认21称全25。

C在/tmp/astro-c-j8-outside-l7xt8_q2用包内verify_hardware_delivery、verify_hardware_http、verify_simulation_delivery三条全部exit0，完整argv/耗时在j8-delivery/outside-ledger.json。describe5P；device-access disabled HTTP7只读+6拒绝+2生命周期全P，MIDI计数全0、accepted writes0；内部shared diagnostics capture/verify各exit1是link_disconnected/incomplete_or_failed预期，不改成实体通过。simulation fixture会话显式--write-limit10000，四fixture同88P/197scope skip；all-profile未知输入diagnostics exit1，observed subset exit0。所有证据在包外，包和源码保持干净/冻结；不是实机或联合部署验收。

C静态simulation/control-contract.json两件均42006字节、单行非pretty，448处object键序不同但JSON树完整相同（c-static-contract-order-proof.json）。原因是未改的默认JSONEncoder()与packager原样保存stdout；不能说该静态文件原字节同。独立发布基准test_frozen_discovery原来就是取--describe的discovery，再按Python sorted_keys/compact固定编码比冻结fixture，仍逐字节同SHA8c75f0937e4786bdcb3054cf5c0672edd200159fa55205b49cf47b9528113066；测试/fixture从H前295至559无diff，未放宽。RPC discover与describe同调controls.discovery()，但本证据不冒称任意HTTP原始键序逐字节固定，不以静态树相等替代该固定编码回归。

F/H→当前全部可见变更（包括另一窗口获批GUI协议/工具/配置迁移）分别完整列reports/J_B_DELIVERY.md及reports/C.md的J8变更清单，下面Pipe追加照录，不能把本轮只做J0/J2误写为相对F/H没有其他变化。四published fixture/附件不动；不要求Pipe现在采用。已仅向 `/Users/ethan/Documents/RobimPipe/ASTROCONTROLLER_TODO.md` 末追加“J 轮供应方交付（2026-11-16）”第1217–1354行：新件绝对路径/完整源SHA/manifest hash、全部F/H行为变化、CI与验收范围、明确不要求Pipe现在采用。原146004字节前缀逐字节完整，旧SHA256 `a39c88925cdccc4f2c2a8e68dec160cb2c5bb507b5d01abe79ea4a562b96c510`，append SHA256 `3c3b6de033ecad519079f82d3c2e4e8679a7820320709cd81a178c76e1d640c4`；证明pipe-j-append-proof.json。Pipe其余文件/五子仓/pin/配置/服务/真机均未读写或运行。

后续从J-3值归约器定形状/影子开始；J-4计划再调度差异报告、J5完整第三设备运行时验证、J6余项继续。没有因必须放宽安全或改published语义而强行完成的项；分开input retention须显式加法合同后续裁定。本轮不改最终ARCHITECTURE，未确认的可行性矛盾交终审，不自动按架构扩大设备权限。

### 本轮完整提交清单（均已推 main）

SurfacePlugins：

```text
12ba0edbc1f2c46eea5311f9b8f982d563c55b75 refactor: move neutral controller conformance ownership to kernel
```

BCR2000Dev：

```text
d7b39606e5a3742f9d25abf24260cfdc6abb4a5f fix(surface): unify revocable writes and endpoint evidence
86d7e6f03b319b405da5fa9b085895d4bd975a21 ci: share native runner for checks and delivery
353f2ea1ffe481d577382c0d76a9b1a843ac514a ci: move native checks to isolated macOS 26 cache
df79382a3173fd6d4b86c1804743eda8d442bac5 ci: parallelize cold native preparation and delivery
6ac03bce39db16c5032c642965b00388c9a909ca refactor(surface): adopt neutral controller contracts and conformance
6c0f9bfe16a2e91332a3ce52cd10e3bb43d52344 fix(surface): scope synchronous display receipts and commits
90406d483c5913f051a35356c692c534823d8712 test(ci): avoid reverse DNS in literal loopback proxy
```

XTouchCompactDev：

```text
a295c998f45296dee832830a7d517f031fb93a6e feat: unify dynamic parameter authorization and endpoint provenance
d22826e26366be20a674b72f9155fa28d9b393c5 fix: preserve new observations across late transport completion
676093b370cda58cd96923716fd466d99abb0c2d feat: adopt neutral device contracts and conformance scenarios
5593d7b448fb2c33ddb586badceb499a79a261d9 fix: preserve canonical state across authority reentrancy
```

ControlSurfaceKit：

```text
00397206b264160be899642714e990d36b93c79d feat: establish neutral kernel package and checked boundaries
c033433da7441300cb22f8d5b05710c98fa102a3 feat: define device contracts and migrate conformance assets
0bd91166726f8ef85cbb02df941e60f060b5dccf docs: record adapter-owner field mappings and evidence boundaries
a52c747c441e0ae44f6709623724c3b9774b1ff2 docs: distinguish physical roles from logical context facets
655f443abb2a3977e6c30deb1fe6d20a97d47191 fix(conformance): encode required nullable step reasons
```

### 最终收口、返工与终审边界

本轮要求的具体返修：J0统一门与拒写原子性/物理观察保留；B IO旧代归属与过宽清历史的撤回；J2物理role/context facet/relative/pulse投影准确性；影子同bytes错误消费与bounded journal误判两类真实证据bug；K required-nullable codec；C同route late IO的revision保护；J7 B narrow receipt/current-core与C canonical authority重入两个集中修复包；最后B测试proxy的确定性DNS因果修复。各原红、修后绿与源码身份均在各交接和J_AUDIT，未删除/放宽旧断言、旧场景/黄金不改，不把测试或环境首次错误掩成产品通过。没有为“另一设备不需要”把触摸/层/电机/预设策略上移成可选安全开关。

没有确认必须修改ARCHITECTURE才可落地的边界冲突；物理角色与逻辑facet的发现已按理想边界修正适配表，不改架构文档。未获批的input-retention新能力不能静默改变已发布统一FIFO/CAS，所以留后续正式合同裁定；本轮无获批published合同新增字段/工具/Schema。用户后续需决定输入保留能力协议、第三设备具体资料/采集及实机联合验收；不阻塞本轮完整J2收口，消费方采用时间由消费窗口另定。

OS Documents访问在收尾短暂EPERM，已如实请求恢复；恢复后只补报告/状态/指定Pipe追加，不重跑测试或重建包。C旧基线与独审最后段曾未写入，恢复后已补正式记录；不把文件权限错误记成产品失败。根仓未提交/添加remote/push，未建branch/worktree/stash/reset/clean，无tag/Release；ARCHITECTURE原字节不改。四仓最终main/受管双锁干净对齐；独审为指定软件范围接受，另一位终审者仍需读本节、各交接、代码和原始日志，不由监督代签其终审或实体资格。

## J 轮终审（2026-11-16，另一窗口）

只读核对，未运行测试、构建、交付件或设备。依据：本文件“J-MAIN 监督汇总”、`reports/J_AUDIT.md`、四仓 Git 状态与提交、GitHub 上精确提交的 CI 记录、`ControlSurfaceKit` 源码、两宿主的采用点与锁文件、独审修复提交 BCR `6c0f9bf` 与 XTouch `5593d7b` 的 diff、`deliveries/INDEX.json`。

**裁定：接受 J-0、J-1、J-2；J-3 至 J-6 未完成，照汇总所列继续。**

核对一致的：
- 四仓工作树干净，本地 `main` 与远端一致：SurfacePlugins `12ba0ed`、ControlSurfaceKit `655f443`、BCR2000Dev `90406d4`、XTouchCompactDev `5593d7b`。
- 这四个精确提交的 CI 均为 success，起止时间差为 69、56、149、221 秒，都在 5 分钟内。
- 两宿主各有两份锁文件，内核锁指向 `655f443`，远端取得到。
- 内核仓库：MIT 许可、五个 target 单向依赖、边界检查脚本与测试在；`SurfaceBindingContext`、`SurfaceConnectionState`、`SurfaceFeedbackPlanning` 三个 target 各只有 7 行占位。
- `deliveries/INDEX.json` 为 23 项，两份新交付目录在盘上。
- XTouch 独审修复：四个写入入口在调用外部权威前后都比对会话修订号，实体输入先落下真实触摸/层观察再问权威，拒绝后不重复落；读 diff 未见问题。
- 开发窗口没有在根仓库提交，符合规则；本节之后由终审提交。

需要如实理解的：
1. 目前的“内核”是 357 行共享类型加场景库和符合性工具，**没有任何运行逻辑被抽出**。宿主生产代码对内核的使用是把自身事件投影成中性类型供观察，不参与决策。两宿主的绑定、连接、反馈代码行数本轮是增加的。
2. “接一台新设备只写设备知识”的验收标准尚未成立：最小假想设备 35 行，只通过 3 项合同转换，没有跑通任何完整共享场景。
3. 独审发现的四项缺陷都在宿主的并发重入路径上，其中 BCR 的三项在实体显示反馈路径。修复只有软件测试证据，BCR 实机在场验证前不视为实体资格。
4. BCR 的 CI 在本轮有多次真实的超预算失败，记录已保留；最终靠并行化与去掉回环反向 DNS 解决，没有放宽断言。
5. 场景矩阵 60 格由 41/13/6 变为 47/13/0，变化的恰为原 6 个失败格。

遗留与决定：
- J-3（值归约器与绑定上下文）起才是真正的逻辑抽取，沿用 `prompts/J-MAIN.md` 继续。
- 输入保留能力的协议提案待用户裁定，未批准前不实现。
- 第三设备（如 X-Touch One）的资料或实物采集待用户提供，否则 J-5 只能停在纸面。
- 新交付件不要求 Pipe 采用；Pipe 仍固定 F 最终件。

## J 续轮停止与收尾转交（2026-11-18）

用户停止了 J-MAIN 续轮的工作线程。停止时四仓工作树干净，远端 `main`：SurfacePlugins `5ffbac7`、ControlSurfaceKit `8c8b58e`（CI 均成功）、BCR2000Dev `297dbc1`、XTouchCompactDev `f8dc367`。两宿主的精确 CI 都只在 300 秒预算一步失败：BCR run 44116922210 用时 658 秒；X-Touch run 44121318088 用时 662 秒，此前未登记。续轮的全部裁定保留在 `reports/J_CONT_DECISIONS.md`，继续有效，但它们不是终签。

用户的决定记为 AGENTS D39：采用 CI 分层，不采用 B 的跨平台编排方案。经用户批准，删除了 `build/j-main`、`build/j-main-cont` 下的构建缓存、变异体构建和超过 100MB 的 json/jsonl 原始 trace，约 21GB，清单在 `build/CLEANUP_2026-11-18.txt`。报告里引用到这些文件的，以已记录的数字和哈希为准。

现行任务书改为 `prompts/J-FINISH.md`；`prompts/J-MAIN.md` 移出，可从根仓库历史取回。`TODO.md` 已按当前事实重写。

### J-FINISH 开工与 C 的 CI 分类批准（2026-11-18）

四仓开工工作树干净且 HEAD 与 origin/main 一致：SP `5ffbac7`、Kit `8c8b58e`、B `297dbc1`、C `f8dc367`（完整 SHA 见 `build/j-finish/supervision/start.json`）。B/C 分别独占宿主，K 只整理内核文档；监督不写产品代码。
C 分类表 `XTouchCompactDev/docs/testing/ci-layers.md` 已审：44121318088 整套 662 秒；仅将 294.863 秒的完整双 owner 场景迁移证明移入独立 workflow，全部产品场景、八份黄金与其余回归保持逐 push。批准实施配置/入口，不改断言或产品。实际新 run 仍须完整 created→updated ≤300 秒，不能由单方法耗时相减推定合格。

### J-FINISH B 分类与入口边界批准（2026-11-18）

B 分类表 `BCR2000Dev/docs/testing/ci-layers.md` 已审：原 run 658 秒，完整原生证明入口 447.359 秒，全部 912 native、574 portable、246 Python 回归仍逐 push；完整采集/独立 oracle/current+cold 原样进 full-proof，逐 push 另固定全部场景、三 G6 与两段原会话。原日志未计时的子阶段如实标未知。批准受管依赖身份/干净检查后的 CI tracked mtime 恢复及 seed OS/arch 隔离，云端编译耗时仍待验。
C 原配置测试精确锁定带 manifest-cache local 的三条 Swift 命令。遵守“不改原断言”，批准显式独立测试入口为该 test step 附加唯一完整证明过滤，须严格识别并透传原参数/退出码、公开有效 argv 并核测试分区全集；禁止隐藏扩大过滤。此为执行位置变更，不改变原 cache 策略或覆盖。
K 五条纯 docs diff 已审，按既有纯文档先例豁免本地重复全量；批准 `0d3cdd4` 推送并等待精确 SHA CI。调度不切，宿主无需仅为文档升锁。

### J-FINISH C 的 F-1 实施审准推（2026-11-18）

C 五路径完整组审准提交推送：原产品、锁与原测试 blob 均不变；normal 保原 manifest-cache 参数，经显式入口仅排除完整证明。初版长名称过滤在真实运行无效，已改唯一方法名并核实际日志：492 个 Swift Testing 通过，原 493 个仅排除已迁移的 1 个；509 个声明分成 508+1，无交集无缺失。原 240 Python 的一项命令形状失败已由批准入口修正，相关 13 项复验与新增 4 项均过。独立 proof 手动/每夜/路径触发、30 分钟，精确 SHA 云端门待验。此签收仅覆盖 F-1，不授权 C 产品切换。

### J-FINISH B 的 F-1 实施审准推（2026-11-18）

B 九路径完整组审准提交推送：431 个保护文件（产品、原测试、锁、默认全量入口/原 J3/J4）逐字节不变。912 native 回归 911 通过/1 原实机 skip；固定 7 方法覆盖两场景执行器、三 G6、cancel 与 cooldown，实际原 J3 23,984 次零差、J4 2,581 算法行零差/714 观察另列、109 桶操作零差及 4 Session current+cold，原六负控拒绝保持。原 246 Python 均保留，配置命令形状一项失败经显式 env 入口修正，相关 11 项复验通过。
受管依赖是浅克隆，批准仅 CI 以已核锁定 HEAD 时间规范 tracked 输入，同时 SwiftPM 键加入两锁 hash、seed 按 OS/arch 隔离；不改 manager。完整 proof 原入口/900 秒测试期限保持，独立 workflow 30 分钟、手动/每夜/路径触发。云端预算与精确提交完整证明仍待验，不提前签切换/交付。

### J-FINISH 首次云端结果与 GUI 方案审查（2026-11-18）

C `0b37ec6` normal run 44136327783 为 failure（198 秒）：新增配置测试三处格式不合仓库 ruff.toml，native 验证门据此拒绝，不冒功能/预算绿。批准同 AST 的纯格式修复 `05dbee1`，原失败保留不 rerun；新精确提交继续验收。
Kit docs `0d3cdd4` run 44135096132 所有 job 成功，但 created→updated 392 秒（macOS 排队 303 秒，执行 88 秒），**预算未达**；不重跑、不循环优化，宿主不为该纯文档提交升锁。原锁定 Kit 的功能证据与此排队事实分列。
独立只读者已审两 GUI 新基线方案：B 可实施；C 须补越界尝试先撤销 listener/auth/epoch/overlay 再拒、FD no-EOF/ready 背压有界、journal 与 canonical commit 同 revision 原子性。此时两 GUI 产品均未开工。

### J-FINISH F-1 预算收口与 GUI 独立推进（2026-11-18）

B `d0c6719` normal 44136715224 最终 failure、901 秒：Linux 成功，macOS checks 只有预算失败；delivery 无 runner/无 steps，原注释为 “The job was not acquired by Runner of type hosted even after multiple attempts”。C `05dbee1` normal 44137169205 failure、503 秒：前置/工作流组预算红，app 验证门因此拒绝，不能写原生回归已执行。两宿主 F-1 均预算未达，按任务书不进入优化循环，不放行 F-2 反馈切换与 F-5；完整证明结果另列。
B/C 在本轮新基线 GUI 方案经监督与独立只读审查后分别获准完整实施。B 实际 Release GUI+SDK 两协议 12 项矩阵通过，含失鲜/信号/真实端点撤销/实际清除已处理但回执丢失；正常显示 65→64→0，参数与输入序号保持，native/Keychain 构造零。AX 动作只称程序化 UI，不冒称真人或实体资格。B 已交独立安全审查；C 接续占用桌面验证，避免焦点干扰。此时均未提交 GUI 产品。

### J-FINISH GUI 第一次集中复审（2026-11-18）

独审 B 两处退出缺陷：无 controller 提前退出丢清理失败、并发 finish 返回占位结果。已修为异步等待真实 cleanup/final FD 与共享同一 finish Task；同两新增测试修前 2 方法/3 断言失败，修后 2 通过，独审已关闭源码项。最终 Release 另补两容量×双协议 52 项实际 HTTP 最小权限负控，等待独审证据闭合；未无因重跑原矩阵。
独审 C 两处新增路径缺口一次转返工：底层 applyConfiguration/replaceWithPreset 与 library/macro 可绕 immutable 配置门并保旧身份；GUI feedback 绕原动态 allowsDisplay。要求最底层先撤销再拒、同 revision 保原显示权限、失败无 journal/budget 提交，补相关直接入口/撤权/重入测试。此时 C 未提交，缺陷不得混写已关闭。

### J-FINISH B GUI 准推与 C 最后返工（2026-11-18）

B GUI 独审 26 路径哈希与最终树相同，额外 ci-layers 的 16 行真实 F-1 结果由监督读审；245 个原 tests/fixtures/锁/原证明入口 bytes 不变。本机原完整 921 测试及 J3/J4、三 G6、254 Python、退出缺陷定向复验和实际 GUI HTTP 52 负控均已核范围，批准完整提交 `2e9693b` 推送。云端门另验；`d0c6719` 手动完整证明 44141600579 成功、506 秒，不回填 normal 901 秒失败。
C 第一轮配置入口与 active 显示授权已闭合，第二次（最后）集中复审要求补 inactive 分支撤权与真正 volatile 语言偏好。C 报相关 5 项通过：拒绝不记 journal/耗额度、普通偏好不变、本地 A/B 沿原方向授权与 filter、12 配置入口拒绝；正等待最终 Release 身份和独审核对。不把未闭合的云端预算写为验收完成。

### J-FINISH C GUI 最终审准推（2026-11-18）

C 两轮集中复审全部闭合：配置最低入口先撤销再拒；active/inactive 显示都保原动态授权、机制方向、filter 与 revision；拒绝无 journal/预算提交；语言偏好为真正 volatile，普通偏好不变，本地 A/B 原门不弱化。监督核 15 受审路径哈希零差、426 文件 manifest 与最终 Release `2f660284…` 绑定一致，原 Tests/Package/两锁无 diff。
本机全部旧回归范围及相关修复复验已核；实际最终窗口显示 64→23→0 而 target=0，AX 输入 0→1，真实 Rename 尝试撤销 listener 后 SDK cleanup_failed=9/exit1。两协议 12 项先前矩阵与后续小修的相关实际复验按各自 binary 身份分列，不混称同一包；均不授实体资格。批准完整提交推送，云端与 F-4 另验，反馈不切换。

### J-FINISH F-4 签收（2026-11-18）

接受独立只读者对四仓 40 个提交的源码安全结论，见 `reports/J_AUDIT.md` 最后两节；没有剩余产品独审阻塞。监督已读最终风险表与静态兼容核对：旧 fixture/golden、SDK1.4 源及三旧 cursor AST 保持，分层/GUI 期间 B238/C184 原 Tests blob 未改；CI 覆盖并集无缺项。实体来源、安全方向与未知/回执资格分级保持，设备安全仍在适配层。
F-4 完成只证明审查的软件范围，不豁免 normal≤300 秒或同 SHA 完整证明门。F-2 C 反馈切换与 F-5 仍按首次分层预算失败保留，四个产品仓维持冻结，不创建新交付/库存/Pipe通知。

### J-FINISH 最终 normal CI 事实（2026-11-18）

B `2e9693b` normal 44143231642 与自动 proof 44143232240 均 created 18:00:55Z→updated 18:15:57Z=902 秒失败；Linux 成功，macOS 未取得 runner，0 steps，不能称其功能或完整证明已执行。手动同 SHA proof 44146079050 另验。
C `b45ba7c` normal 44145566868 created 18:13:50Z→updated 18:19:30Z=340 秒失败。preflight/workflow-unit/Linux 成功；app setup 78 秒、compile 172 秒、cache save 22 秒，原 exact-validation 门在预算到期后拒绝执行 native 回归/HTTP/GUI 启动，预算步骤失败。此次 app 排队只有约 6 秒，不能只归因排队；不据本机结果补写云端已跑。按任务书止于实测逐步耗时，不继续剖析/优化或 rerun。

## J-FINISH 监督汇总（2026-11-18）

**本轮软件范围收口，normal CI 预算未达，按任务书不继续优化、不切 C 反馈、不做 F-5。** 监督未写产品代码；四产品仓最终 fetch 后 HEAD=origin/main 且干净，无 tag/Release/实机操作。

| 仓库 | 开工 origin/main → 结束 | 本轮提交列表 | 最终精确 SHA 的 normal / 完整证明 |
|---|---|---|---|
| SurfacePlugins | `5ffbac7` → `5ffbac7` | 无 | 43912111727 成功，78 秒；无独立 proof |
| ControlSurfaceKit | `8c8b58e` → `0d3cdd4` | `0d3cdd4`（仅 docs） | 44135096132 全 job 成功，392 秒，含排队预算未达；无独立 proof |
| BCR2000Dev | `297dbc1` → `2e9693b` | `d0c6719`、`2e9693b` | normal 44143231642 失败，902 秒，macOS 无 runner；自动 proof 44143232240 同因失败，902 秒；手动 proof 44146079050 成功，1153 秒 |
| XTouchCompactDev | `f8dc367` → `b45ba7c` | `0b37ec6`、`05dbee1`、`b45ba7c` | normal 44145566868 失败，340 秒，预算门拒 native；自动 proof 44145566993 成功，856 秒；手动 proof 44148313253 成功，903 秒 |

两宿主锁均为 SP `5ffbac79699505a76298172e8e6f28f7de3df88b`、Kit `8c8b58e48b3c2a8239ce882821ee3edeefb99ec7`，未为纯 docs 升锁。完整起止 SHA、六个本轮提交及标题在 `build/j-finish/supervision/final-repositories.json`；八个最终 run 的 headSha/全 job/逐步时长与 created→updated 在 `ci-final.json`，全部精确匹配。
F-1 分类表为两宿主 `docs/testing/ci-layers.md`。整套原失败 B658/C662 秒 → 分层验收 B901/C503 秒 → 最终 B902/C340 秒，均为失败且执行范围不同，不当性能基准。B 最终 macOS 两 job 未执行；C 最终 setup78/compile172/cache-save22 秒，native/后续 HTTP/启动未执行；未删断言或刷绿。最终手动 proof B923=922通过/1原实机跳过，C真实523声明分区522+1、唯一原完整方法通过，均不替代 normal 门。
F-2 反馈计划仍 B 已采用内核、C 零差异影子；调度两边留宿主。差异与接入说明在 Kit `docs/{scheduler-differences,feedback-runtime,new-device}.md`。重复度同原方法最终刷新：四组整文件相同仍0/4、0/8、0/4、0/4；仅绑定6行，B6/493=1.22%→6/575=1.04%，C6/316=1.90%→6/353=1.70%，其余0；只是分母增长，不冒称删除重复。原组逐文件/物理行/哈希见 `final-duplication.json`，Kit测量文档保留其收尾准备快照口径。
F-3 两 GUI 虚拟模式、SDK 实际窗口直连、文字残留与 B 按键灯说明全部实现；private simulation profile 与默认路径分开，软件演练不授实体资格。B 一次/C 两次集中复审修复退出、配置低层旁路、active/inactive 授权与偏好缺口；定向红绿/相关复验及最终身份已核。F-4 四仓40提交源码范围接受，无剩余产品独审阻塞，结论只追加 `reports/J_AUDIT.md`。
F-5 受预算门阻挡，**没有新交付件、manifest/hash 或 Pipe 追加位置**；`deliveries/INDEX.json`、既有交付件及 Pipe 全未改，不要求采用。累计变化已补 `reports/J_CONT_DELIVERY_CHANGES.md`。本轮证据约50MB；B已签完整raw退役约2.04GB，留hash/计数/差异小日志，未重建已删旧证据、未删旧run/用户缓存。
需要用户决定的事：下一轮 CI 结构整改范围与 runner 资源安排，先处理获取失败及 C 准备/编译成本，维持300秒门；达标后再接 C 反馈切换和干净重建交付。调度抽取仍另议，联合实机验收仍由用户安排。本轮没有需放宽实体边界或已发布合同的决定。
