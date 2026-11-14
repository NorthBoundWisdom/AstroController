# J续轮交付行为差异清单准备（2026-11-17，固定对象，只读）

**本稿不是J8签收/发布/采用通知。B800的精确CI仍失败，当前不可据此生成最终交付。** 固定对象是SP5ff、B800、Ceca；GUI新canonical endpoint两边都未完成，以下不猜未来行为。没有运行测试、构建、产品、GUI、MIDI或Pipe，没有改产品/锁/SDK/CI/INDEX/旧报告/ARCHITECTURE/TODO。本稿供最终审查者与J8通知合并复用；最终须再补真正完成的SHA、全绿CI、干净Release重建、manifest/hash与包外证据。

## 固定身份与当前门槛

|宿主/共享|F消费方最终固定件|H冻结交付基点|上次J2交付|本稿固定续轮对象/真实受管锁|
|---|---|---|---|---|
|B|e6152d75e7171252e40cec90c519bf7efebcdb11|be3d29f323156d14c066099faa7dd67a2801ca7d|90406d483c5913f051a35356c692c534823d8712|**800010bd0fbe023b27155d3d6ba151a9c2ee8c19**；SP5ff；Kit **49ad4a7b8aa1160b9369733f0c8681647a41cd51**|
|C|1fc23c5cb4e685862c3426c3248ee9489c88e47e|4796b377078353b1f854302c511c80eebedab68d|5593d7b448fb2c33ddb586badceb499a79a261d9|**eca6f3bb1f5c04018e319691b67640340d379345**；SP5ff；Kit **545ba46c3cb5298663c3dd12e53604a5a68da7a0**|
|共享|已发布合同/附件不重写|—|SP12ba0edbc1f2c46eea5311f9b8f982d563c55b75|**SP5ffbac79699505a76298172e8e6f28f7de3df88b**：de0b8a4加法+5ff独立Schema URI修复|

- SP5ff精确CI43912111727双平台success/78秒；Ceca精确CI43990334662四job+overall success/254秒。这些成绩不迁给B800。
- **B800精确CI44020678271为completed/failure，04:57:20Z→05:07:05Z=585秒**：delivery成功；core-linux在新MainActor同步XCTest discovery signal6，未执行产品断言；checks功能检查成功但整套预算失败。原run没有rerun/取消/删去。后续本地3329及性能块、Kit260/8c的支持检查不属于800对象，也不能替它签绿。C实际J4切换仍未获该远端门放行。
- B800已推的是J4 **plan/preflight/receipt**生产切换；**scheduler仍native**。Ceca生产只有J3绑定/连接/resource采用，J4是后续WIP，不在固定对象。不得把Kit后续J5/Conformance-only新提交说成两个宿主都已升锁/全runtime统一。

固定读取原件：`build/j-main-cont/a/delivery-changes/manifest.json`列40个Git blob/完整SHA/行数（B19/C16/SP5）；`read-commands.json`及每host `*-{F,H,J2}-to-target.log`/`*-continuation.log`保完整argv、祖先验证、每提交标题与路径。三比较基点均经`merge-base --is-ancestor`实查成立。续轮B **7**提交、C **13**提交，没有按作者/电脑来源过滤。先前文字/按键灯的另一组40静态blob见`text-profile-review/manifest.json`，两个范围不混计。

## 一、F/H→J2必须一并保留的既有变化

以下复用已签交接的完整范围，并以本次F/H/J2祖先与逐SHA/路径清单交叉。原出处为 `reports/J_B_DELIVERY.md` “F→最终新增、H已包含/H→最终新增”及 `reports/C.md:2275`起“J8正式准备”、REVIEW原J-MAIN汇总；不是把旧对象/附件重建为本稿。

|范围|F→H已增加（H→J2不重复算）|H→J2还增加（亦属F累计差异）|
|---|---|---|
|B角色/显示工具|secondary目录按role过滤；显式多display身份与独立display budget，旧三字段/默认aggregate60保持；由实际档案生成display target/预算、synthetic SDK CLI demo与GUI显示样例，显示不产input/动作。|默认MCP smoke只读；显式write/恢复需确认Mock并带同步source header，未知/硬件零写；普通GUI认证响应X-BCR-Source，Provider默认wire不借此改变。|
|B GUI/持久化与外窗口功能|三语含繁中；50层value-only Undo/Redo/合并；命名scene；软件颜色/组高亮；宏toggle与逐步结果、一个undo组；GUI配置v10旧版读入不自动写、headless strict配置v7不混用；DeviceWork/Presentation/事务owner与Swift模块API迁移。|工作区/库/录制文件symlink/大小/版本/原子写保护加强，损坏/未来版本与备份失败不覆盖；GUI AX稳定ID与真实bundle/通用ZIP/DMG来源、三语首帧/隔离startup检查。|
|B capture/离线工具|有界被动JSONL、只在隔离Mock重播、输入覆盖/指纹export；不重播输出到实机、不把覆盖当资格。|跨host共同capture envelope，NRPN拆canonical CC并保logical信息、外来录制可inspect但不构造BCR replay、SysEx只红摘要；候选/clean远端状态与按所选map生成地址更准确。|
|B授权/IO安全与J2|反馈golden、受管/分层检查及原设备策略保持；F/H已有的安全门不因GUI元数据重启会话。|GUI/remote/history/scene/macro统一可撤动态门，外部本地authority拒写可见且回唯一权威值，无remote actual；每IO捕获端点/代次，旧send不回填新代echo/error/cooldown；J7窄receipt/overlay undo/current-core修复保重入input与更晚反馈，不用bounded monitor猜请求结果；失败可能已IO，不返“确定未执行”stale。J2只用Kit中性类型/符合性，非当时runtime抽取；manifest诚实记录Kit。|
|C角色/显示/诊断|secondary目录只列可用scope；显式额外display与独立quota，旧三key与aggregate保持；独立ring/light intent渲染；由discovery生成display目录/预算、synthetic demo；离线诊断凭据转匿名pipe。|后续J0动态门与本地authority拒写、端点代次/late-IO/current-owner重入修复，保touch/layer新事实、无额外机构补偿或fake物理观测；J2中性类型/Conformance采用与manifest来源，未冒称完整runtime共享。|
|C外窗口GUI接口变化（**须特别告知消费者**）|F已有Undo/Redo/scenes，不能重复说续轮首次新增；F→H的时钟/边界/测试工具不改产品权限。|GUI可选启动名由`--*-plugin`迁到`--robot-sim/--chassis-sim/--output-sim`；GUI不再支持旧2025-03-26/无会话调用或JSON-RPC批数组，支持2026-07-28与2025-11-25握手；这是既有授权的**GUI不兼容迁移**，不是headless 1.3/1.4冻结协议改变。|
|C GUI工具/业务与文件|F/H显示与source边界仍明确，不把软件电机结果当实际到位。|安全stdio bridge/Mock限定write-restoration；新增aligned console工具及strict批写/预算/data envelope、独立默认off Agent task权限与100条无参调用历史；保护的命名配置库/显式workspace迁移；1…64步macro沿原门形成undo组；可选只读reference arm；大量参数导航/Return提交、AX ID；common capture仅外来inspect不外来replay；Debug offscreen是真窗口范围但Release拒绝。|
|C包/工程|F→H结构与测试支持不授USB/实体资格。|universal arm64+x86_64 ad-hoc ZIP/DMG、最低macOS14与最终payload来源/首帧检查；未notarize/tag/Release。后续compile/cache/runner/serialized响应丢失测试属于验证结构，不新增消费权限。|

外窗口遗漏检查：本次实际F→H标题逐项与上表对照，B的history/scenes/color/macros/capture均在e615→H提交链；C的GUI flags/protocol/tools/库/macros/arm/capture/packaging在H→559提交链。另从C F原Git对象实际确认`ConsoleModel.undo/redo`和`CompactSession`/`ParameterScene`已经存在（`c-existing-F-history-scenes.log`），不把B的新增照搬成C新增。Git不能独立证明提交产生于哪台电脑；本表按完整SHA范围覆盖，因此不以“另一窗口/另一电脑”漏掉已进入main的外显行为。

## 二、J2→固定续轮对象的新行为/内部迁移

### 2.1 前置安全修复与Core采用（不要混称全部零行为变化）

|对象|实际变化/消费影响|固定路径与证据定位|
|---|---|---|
|B36692f1，J3前置|同步connection observer重入时，未发布最新route的窗口不允许flush/display/send；notification revision与semantic scope revision分开，外层旧通知不得覆盖内层新连接，cosmetic通知不误撤同route工作；GUI lifecycle批次每effect前后核scope，旧批次停止。headless生命周期false仍零发送；只增加拒绝/抑制，不增加发送。|B800 `SurfaceSession.swift:71–75,518,888,1221–1262,1496,1672–1716`；原366 diff。真实旧红/修后全量及CI171秒：`build/j-main-cont/b/j3/publication-rework1/`与reports/B的366段。不能拿后面的抽取zero-diff抹掉这项真实修复。|
|Ca5324f7，J3前置|trusted最新transport receipt与Published GUI投影分开；有界notification/handover交接防旧Published覆盖新route，语义route与cosmetic通知分层，IO以最新canonical route为准；handover只保存有证据的touch/layer观察，不恢复旧参数/输入批次；旧IO不被新层/source误标，未知不补。|Ceca `ConsoleModel.swift:29–68,316–426,1233,1309–1371,1435`；a532固定diff。`build/j-main-cont/c/pin-recorder-quality/`旧559红/最终tree/ledger/CI172秒，后续shadow基线必须a532。|
|Bffd2d40、C5ee812d J3生产切换|原first-match绑定/context scope/resource invalidation/connection leaf真正改用Kit：B绑定index/Session资源与连接；C BindingContext/ContextResourceIndex/ConnectionState。pending/cache payload仍各host唯一owner，参数权威仍native，不新建第二引擎；设备触摸/层/电机/预设/最终transport门不移成可关闭选项。默认值、接受/拒绝、顺序与黄金要求不变；Swift开发接缝/第二受管依赖/manifest采用范围改变，不能称纯类型观察。|B800 `SurfaceConfiguration.swift:341`、`SurfaceSession.swift`及`docs/CONTROL_SURFACE_KIT.md`；Ceca `CompactContextRuntime.swift:1`、`CompactState.swift:14–17`、`ParameterEngine.swift`、`ConsoleModel.swift:29,377–407`。B`j3/final`/mandatory Tests旧366 replay；C`final-a532-545/`96,376影子、cut后88,756证据，详reports/B J3、reports/C2551起。Bffd精确CI273秒；C最终J3/CI结构d51精确227秒。|
|B800 J4 plan/preflight/receipt生产切换|Core真正决定plan的方向/stage/full preflight/receipt eligibility与nonempty summary；旧生产plan/dispatch/conjunction leaf删除。原stage权限、实际device safety、最终endpoint pin、同步batch/callback顺序、稀疏queued attribution、成功账→业务hook→monitor、窄undo与completionError仍native。**不切scheduler**，不采用candidate成功cache省略B既有同步确认发送；没有新远程工具/新默认发现。|B800 `FeedbackRuntime.swift:30–58,93–136`、`SurfaceSession.swift:1353–1404,1462–1615`、`FeedbackScheduler.swift`、`docs/CONTROL_SURFACE_KIT.md:245–269`。原final 61,810算法全字段0差/17,505观察另列，27,067完整cold步骤，实际2,507调度差保留；`build/j-main-cont/b/j4-cut/`与监督`b-800010-cut-personal-proof.json`。本地902总=901P/1旧skip不是远端签收；**800 CI585秒失败**。|
|C J4|固定eca对象未采用反馈Core-primary；后续J4 shadow/表示层修复都在WIP/另审范围。|本稿不把其122产品SHA功能证据、未来cut或B800J4结果移给Ceca；J8须补实际完成SHA。|

### 2.2 显式输入保留与SDK/包内容（两host已采用）

共享de0+5ff；B9f8c2c4+2915d6f；C08018a9及6b4的Tests-only保真/CI组：

- 新显式`--surface-input-event-capacity N`（1…65536，非法/重复拒绝）才加`events.input_retention`/独立输入序号能力、profile/contract1.5与新只读`surface_control_input_events`。默认无N仍simulation1.3/hardware1.4、旧七descriptor/解析/错误顺序/配额/CAS/旧mixed FIFO保持；旧events仍可能feedback挤掉input而gap，**没有静默改旧events或自动换cursor**。
- 独立bounded input历史与旧journal同append原子提交；accepted/ignored/hold-expiry全在输入区，feedback不占输入区；输入自己超N/未来cursor明确`input_event_gap`，换epoch重置未知与两区，silent renew/read不记条。read只复用认证/读权限，零write额度、不新增写权限。hardware远程input/renew/reset固定拒绝，typed显示词汇不扩机构。
- SDK1.5增加显式InputEventCursor，整页验证后提交，不被历史分页倒退当前CAS；失败终止、不自动恢复/重放/fallback。旧EventCursor/BinaryRoleCursor/CommandCursor实现及global superseded规则保持。SDK版本/ZIP与默认合同minor是两件事；旧SDK遇显式1.5可明确拒绝，不改写旧SDK字符串冒兼容。
- 新包升级SDK1.5/runtime四包（control/conformance/diagnostics/panel_demo）及显式schema/examples；旧diagnostic SDK1.4 schema保原URI/bytes，新1.5 schema用独立`urn:surface-control:diagnostic-capture:1:sdk:1.5.0`，双resource/交叉版本/故意碰撞负控已覆盖。测试用945行旧SDK或真实旧1.4 ZIP只在Tests，test double仍独立support ZIP，不能混入runtime。
- B291修正包内panel checker漏用SDK1.4路径的真实失败：按manifest/hash/安全路径/明确1.4与1.5 allowlist选真实ZIP，先验嵌入版本/sidecar，拒未知/错hash/symlink/tamper；不是删case或把旧预期改绿。C同时保旧SDK14原archive/旧版本断言，增当前1.5同等校验；旧/新包成员/来源版本必须一致。

固定定位：SP5ff `SurfaceControlSession.swift:24–40,239–279`、`SurfaceControlInputEventsTools.swift:1–60`、SDK`:781–880`；B800 `ProviderService.swift`参数/模块传递、`MCPHTTPServer.swift`cap条件read scope、`configs/package_provider.py:35–47,129–149`和Support SDK selector；Ceca两Main`:125/:146`参数与独立分派、`SurfaceClientCredentials.swift`cap-aware只读白名单，两个packager的新SDK/双schema列表。

真实证据：A`build/j-main-cont/a/`162Swift/137Python/10Pipe、四默认生成bytes与108原test方法迁移/旧三cursor AST、5ff双平台78秒；B`j6-retention/final/`与`rework1/`含真实FFD基线、20模拟/16硬件/14catalog、旧checker红/真SDK14与15包外、原28assert AST保留，291精确CI162秒；C`j6-final/`及`counts-and-frozen-proof/test-migration/complete-equivalence-proof`保真SDK14/当前15、四大raw和默认/golden证明，随后d51精确CI227秒。所有旧失败保留，**B9f8的902秒与漏SDK import不被291成绩回填**。

### 2.3 Release进程自有虚拟端点演练（两host已新增；不是实体）

|范围|已存在的显式行为及安全含义|固定源/实测原件索引|
|---|---|---|
|共同mode/发现|显式`--owned-virtual-rehearsal`、私有steps FD；独立profile B`bcr2000.owned-virtual-rehearsal`、C`xtouch.compact.owned-virtual-rehearsal`/1.5，`session.owned_virtual_rehearsal`，ready/discovery/audit明确`owned_virtual_rehearsal=true / physical_evidence=false`。合同source仍hardware以保远程写入禁令，真实来源为localVirtual；不能当physicalUSB/硬件资格/GUI simulation入口。retention独立选择。|B800 `ProviderService.swift:465–480,533–535,591–592`；Ceca `HardwareMain.swift:175–208,336`；两`docs/OWNED_VIRTUAL_REHEARSAL.md`。|
|结构性自有ref后端|新factory与普通原生枚举/Debug fake独立；只对本进程创建返回ref create/connect/publish/send/cleanup，零全局source/destination枚举，不用名字筛选；原普通hardware/disabled模式和Release拒Debug注入保持。私有步骤不是新RPC输入，外部调用不能选端点/原始输出。|B `OwnedVirtualMIDI.swift:11–42,146–186`/`SystemOwnedVirtualMIDIAPI.swift`；C `OwnedVirtualHardwareMIDI.swift:98–193`/`OwnedVirtualMIDISystem.swift`。公开virtual destination是审计接收面，**不是认证物理设备**，foreign流量不能变hardware input/own accepted证据。|
|bounded入口/新代失效|B3b对真实输入/peer/display/通知入口在queue前独立有界；计时从首次FD读到每命令再验，失鲜/overflow/错误可见。C有界ticket/完整packet、idle UID失效即撤销、cleanup终态不可再factory/reconnect/publish/send；同字foreign timestamp/word不认领own pending。|B3b57+90bc源，`OwnedVirtualIngress.swift:1–113`/`OwnedVirtualRehearsalDevice.swift`；C8d+eca源`:44–45,117–125,197–221,282–339`。B3b完整5-process Release矩阵与callback负控见`build/j-main-cont/b/j6-owned-virtual/`最终证据、reports/B组②；精确3b CI191秒，Release矩阵是本机证据，不能说云端跑了同5进程。|
|显示/receipt/cleanup|B write+display双门/原gateway gate不放宽；C输出仍只buttonLight/ringStyle/ringDisplay，不能表达motor/PC。start/reconnect/cleanup无display重放；display receipt不变输入/参数，不当物理到位。Ceca用单bounded queue保持matched与unknown真实callback到达次序，unknown ticket/accepted仍nil、不消费own ticket，保stamp/word/captured scope，不按foreign stamp排序。清理/丢回复/失鲜结果保可见，信号口径不伪称最终Swift deinit完成。|Ceca `OwnedVirtualHardwareMIDI.swift:85–88,282–339,407`；B原native receipt/双门沿用。C原8d混批顺序红→eca5新方法绿、Release49匹配send/receipt原值及四场景共5进程+CLI1原件在`j6-owned/rework2/{final,outside}/`（具体前缀见reports/C组②）；最终476P/1旧skip、224workflow、HTTP84P/1旧skip与Release4tests+额外CLI3检查；云端254秒只按其实际Debug/平台scope计，不冒Release。|
|包与CLI演练|包内SDK1.5、专用模式mapping由实际describe生成并显式传PATH，未扩大shared bundled allowlist；真实SDK CLI连接Release自有端点只写显示，正常清理/fresh最后off/inputs不变。测试/包均标非实体。|C`configs/generate_owned_virtual_mapping.py`实际脚本来源在完整续轮路径清单；B/C各ignored本机验收包及source外ledger。不是最终deliveries/INDEX条目，不能把dirty/precommit包或本机中间clean包当最终J8 remote-clean重建。|

## 三、保持项、未完成项与最终通知不可省略的限定

1. 四冻结consumer fixture/已发布1.0–1.3/Provider1.0原语义、default simulation1.3/hardware1.4、默认配额、remote不注入实体输入/不让机构运动、unknown不补/换代不沿用/不重连重放、B双门/C typed display闭合仍保持。当前按键灯静态判断无新字段/cap或资格变更；只按所选learned map与visualizationOnly声明，Mock渲染/协议可构造不授实体灯资格（`J6_TEXT_AND_PROFILE_REVIEW.md`）。
2. “默认发现不变”的原件口径要准确：C冻结8c75是`--describe.discovery`经固定Python编码的benchmark，不是任意HTTP原wire键序承诺；H/J2静态simulation/control-contract.json原raw曾因448处键序不同，JSON树/固定编码相同。原证据在`build/j-main/supervision/c-static-contract-order-proof.json`及C J8更正。新J8不能以semantic相等冒称所有静态文件raw全同。两边G6各自真正序列/旧fixture的bytes证明另列，不相互代替。
3. 旧J2包外四fixture88P及兼容scope skips是在显式write-limit B1000/C10000下跑，不是默认60/s吞吐验收；disabled硬件capture/verify预期link_disconnected exit1不是实体失败或成功。包内/源外/平台skip必须保持原scope，不拿宏观CI绿冒特定Release或物理通过。
4. **GUI B/C新canonical endpoint仍未完成**：本稿无新GUI实际SHA/Release窗口/最小凭据/source gate/真实CLI/cleanup签收可填。已批准的两个private profile声明只是方案边界，不是产品行为。最终补充应以实际完成SHA与原始GUI证据另追加，不能把独立headless simulator、自有hardware虚拟端点或纯SDK shape小测称GUI直连。
5. **B800阻塞未关闭**，C J4实际cut及后续B性能/SDK/GUI完整对象不在本稿固定范围；新J8必须等最终精确SHA全部job+overall≤300秒后再干净重建，重新核真实共享/Kit锁与采用范围/manifest/hash/包内SDK和源外工具，不复用本稿中间包/hash。不要求Pipe现在采用，Pipe仍固定F最终件；本稿未读写Pipe、库存或旧交付。

## 四、供最终审查者的证据总索引

- F/H→J2全部基线变化/旧交付哈希/源外口径：`reports/J_B_DELIVERY.md`、`reports/C.md:2275`起J8准备/交付及字节更正、`reports/REVIEW.md` J-MAIN原汇总；本次逐Git累计标题/路径见delivery-changes各log，不据commit数量猜无行为变化。
- J3安全与cut：B`j3/publication-rework1/`、J3 cut/mandatory旧366 replay与三G6；C`pin-recorder-quality/`、`final-a532-545/`、cut evidence，监督`b-j3* / c-j3*`个人核对；本稿没有重放这些测试，只引用已存真实原件/报告。
- retention/SDK与URI：A`build/j-main-cont/a/{final-native-ledger.json,final-v2-ledger.json,final-preservation-summary.json,schema-identity/,ci-5ffbac7.json}`；B`j6-retention/{final,rework1}/`；C`j6-final/`、`test-migration/complete-equivalence-proof`及reports/C精确数据索引。
- owned Release：B`j6-owned-virtual/`完整baseline/final/5-process/negative及3b handoff；C`j6-owned/rework1`旧问题与`rework2/{red-source,final,outside}`最终精确模型/真实Release、监督`c-eca6-personal-proof.json / c-eca6-exact-ci-proof.json / ci-c-eca6.json`。如果最终仓库报告的目录前缀有更名，以其完整ledger argv和manifest SHA为准，不凭简称重跑或复造证据。
- B J4及阻塞：`build/j-main-cont/b/j4-cut/` `ci-final.json/ci-linux-direct.log/ci-checks-live.log/ci-native-artifact/ci-performance-analysis.json`；监督`b-800010-cut-personal-proof.json`与`J_CONT_DECISIONS.md` “B800精确首次CI失败”。后续strict AST测试支持与本地fix的完整新对象另审，本清单不提前纳入。

这份固定清单只准备事实，不构成新产品方案或发布授权；最后J8由监督按最终已验对象追加真实收口及Pipe通知。

## J-FINISH 实际增量（2026-11-18，源已推送，交付门未过）

本节补充前文固定续轮对象之后的变化，不重写 F→H→上次 J 的累计清单。最终来源：SP `5ffbac79699505a76298172e8e6f28f7de3df88b`、Kit `0d3cdd421d424bb24274b973afb41064414865ca`、B `2e9693bcf06ea56dd387b14df1e2a0367502ba64`、C `b45ba7c7137e4eec41a680474b203a52f089ee96`；两宿主锁均为 SP5ff/Kit8c，Kit0d 仅文档，未为它升锁。

| 项目 | 这次实际变化与消费影响 |
|---|---|
| CI 与 J-4 | 全部原回归、断言及代表性场景/黄金保留逐 push；完整证明独立 workflow 手动/每夜/路径触发、30 分钟。预算未达，本轮不继续优化、不切 C 反馈、不做新交付。B 反馈已用内核、C 保持零差异影子，调度两边留原生；Kit docs 给出已裁定差异与新设备适配清单。 |
| B GUI | 新显式 `--gui-virtual-surface` 连接真正 GUI 的唯一 Session/Mock，private profile `bcr2000.gui.virtual`/1、cap `x.bcr.gui_virtual`、source simulation。独立 display-only FD 凭据/ready，永久 Mock-only，无 native/Keychain/外部输出工厂，不读普通配置/学习 map；owned 临时数据/偏好在退出清理，失败保 final 记录与非零结果。 |
| C GUI | 新显式同名模式引用真正 ConsoleModel.session/mock，private profile `xtouch.compact.gui.virtual`/1、cap `x.xtouch.gui_virtual`、source simulation。闭合 JSONL 能力 FD/ready 均有限期限，永久 NullMIDI/NullOSC，语言偏好真正 volatile；原配置/旧 MCP/端点逃逸先撤销身份再拒。新增独立 fader display position，保业务 target 另示；初版不公开后踏板输入。 |
| 两 GUI 共同范围 | 普通启动仍不开 shared GUI endpoint，旧独立 simulation1.3/hardware1.4 默认不变。新 private profile 无 N 为合同1.3、显式输入保留 N 才1.5；不声明 hold，display token 无 input/renew/reset/legacy/参数/管理权限。模式不可变，配置或来源越界撤销 listener/旧 expected/overlay；C active/inactive 显示均沿原动态授权、方向与 filter。 |
| SDK、映射与清除 | 实际 SDK1.5 CLI 经显式 mapping 直连实际窗口，两协议保留；映射按本次 discovery 的稳定 ID/能力产生，不扩共享 bundled allowlist。CLI 显示不改参数、不产生输入；失鲜、信号、撤销与真实 clear 回执丢失分别记录，清除未证实非零、不自动重放。窗口/AX 自动化只证明软件路径，不称真人手势或实体资格。 |
| 文字与按键灯 | B 两处 SDK ZIP/四 runtime package/独立 test support 说明更新，公开 learned map/visualization-only 决定按键灯声明的原因；C 澄清当前 SDK1.5 验默认 contract1.3。无错误 v3 help，不制造修改；候选、预设、map 与实体资格不变。 |

GUI 独审发现的 B 两处退出缺陷和 C 配置/动态权限/偏好缺口均已修复闭合；具体红绿、最终 Release 身份及实际窗口/调用方范围在 `reports/B.md`、`reports/C.md` 与 `build/j-finish/`。前文“GUI 未完成”的固定对象结论由本节补充，不能反向改成那些旧 SHA 已有 GUI。
本节不是交付 manifest：预算门未过，未生成新 `deliveries/`、未改库存、未向 Pipe 追加交付通知；Pipe 仍固定 F 最终件，不要求现在采用。冻结附件/默认 discovery 的 canonical 与任意 raw 键序差别沿前文限定，不因 GUI 演练抹掉。
