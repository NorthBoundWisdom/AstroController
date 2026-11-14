# J-7 独立只读审查（2026-11-16）

审查 lead `/root/j_audit`，B/C 协助者 `/root/j_audit/audit_b`、`/root/j_audit/audit_c`，均未参与产品开发。只读实际 Git 对象、累计 diff、最终源码、测试源码与已有原始日志；离线使用标准库读 JSON、复算 hash/字节/结果关系。**未运行测试、构建、产品、包内工具、设备、Pipe；未 fetch/commit/push，未修改产品。** 唯一正式写入是本报告；协助者仅写 `build/j-main/audit/{b,c}-notes.md`。

已读根/相关子仓规则、J-MAIN、ARCHITECTURE 指定边界、KIT_PROPOSAL、F/H/I_AUDIT、H/I REVIEW 与 ARCH_MEMO 的概念/场景；监督 audit-brief/review-decisions 只作定位，不替代源码与原件。本文区分软件代码结论和现场资格；本轮共同来源仍为 simulation/hardware 显式分离，F 固定交付件不被本轮 main 自动替换。

## 第一轮审查状态：存在阻塞，等待责任开发修复及复审

主线在 J-2 两宿主合同/入口采用处停下；**不签收以下旧 HEAD 的重入/换代安全路径，不批准据它们打包交付**。发现立即报监督，B 三个相邻问题合为第一轮集中包，C 四个提交点合为第一轮集中包。以下是实际代码缺陷，不以 J-3/J-4 未抽取为由提出新要求。修复后的结论应在本文追加，不追改这段初审事实。

|编号|不成立的边界与原始代码位置|触发与影响|
|---|---|---|
|J-AUDIT-01a|BCR `Sources/BCRSurfaceDomain/SurfaceSession.swift:820,832` 整个旧 engine 回滚|先已有 accepted feedback/echo，下一次显式硬件 display 的同步 send 回调换 route/source/config/value 后失败。`handleConnection:1264–1268` 刚调用 `SurfaceEngine.invalidateTransportEvidence:108–112` 清旧 echo/absolute-input 等，外层 `engine=previous` 又全量恢复。旧 echo 可进入新 epoch，或覆盖较新配置/值。`transmitNow:1227–1241` 自身的代次校验不能防住外层恢复。|
|J-AUDIT-01b|BCR 同函数 `SurfaceSession.swift:824,829–832` 用全局有界 monitor 推断本次发送成功|`log:1303–1322` 先追加、同步调用 monitor observer、最后截到300。原 failed 事件的 observer 内同步产生超过300个成功嵌套输出，可逐出本次 failed，使外层只看到 sent 而错误成功；少量 unrelated sent 也会阻止本次未接受 display 的回滚。必须用本次实际 delivery/独立作用域结果，不能将保留窗口当执行回执。|
|J-AUDIT-02|BCR `Sources/BCRProviderMCPAdapter/HardwareSurfaceControlAdapter.swift:212–221` 旧 core 候选覆盖已提交事实|外层先 copy core/recordFeedback，再同步 send，最后 `core=next`。send 回调真实 device input 经 `hardwareInputCommit:108–110`、`commit:145–159` 已提交 input/input_sequence/journal；外层旧 candidate 把它抹去。same-route 无 refresh 可救回；同步嵌套成功 feedback 同理。违反真实输入与日志原子性/单一权威。|
|J-AUDIT-03|C `Sources/XTouchCompactApp/ConsoleModel.swift:773–782,1132–1145,1166–1179,1444–1451` 的 whole-session candidate 提交|setParameter、receive、apply（history/scene/macro）和 agent 都先 copy session，再调用 trusted authority。`validateParameterAuthority:715–719` 只比 writeAuthorization。authority 回调在同 route 同 binding 同步交付真实 touch CC101=127（或 B 层新输入），`receive:1112–1114`/`CompactState.receive:145–165` 已保存 touch/layer，但不改 authorization，外层提交旧 candidate 将其覆盖；`send:1312` 因看不到新 touch 而可能放行电机 CC1。嵌套同 scope mutation 也可能被覆盖。必须保留较新真实安全证据及 owner 状态，并验证 GUI/remote/history/scene/macro/receive 相关入口。|

上述均由协助者发现、lead 逐段亲核最终控制流后交监督。未用 reviewer 自行运行的用例声称复现。B 原有 `TransportEpochEvidenceTests` 覆盖参数发送/queue flush，C 原有 dynamic-context 用例覆盖撤权/换 route；它们未覆盖上述 display 回滚与 authority 同授权新物理证据的关键交错。责任开发须给实际修前失败/修后通过与最终全量，审查者只读复审。

## 精确范围与提交清单

起点均不含，结束均含；首轮四仓工作树均 clean。实际 `git log --reverse --format='%H %s' <base>..<head>` 与 `build/j-main/supervision/end-identities.json` 的逐项清单核对，含另一电脑窗口的 GUI、宏、捕获、持久化、CI，不只 J diff。B 累计281文件，协助者深审 runtime/device/transport/auth/owner/projection，测试/文档通过完整清单和选定原测试核对；不冒称逐行认证全部281文件。

|仓库|H 起点（不含）|第一轮结束 HEAD|提交数|
|---|---|---|---|
|SurfacePlugins|8388873f43dacbcd5c0fc4e3eda5590c42b41e90|12ba0edbc1f2c46eea5311f9b8f982d563c55b75|5|
|BCR2000Dev|5132ba3a66872363e6274cf36061d8222840f13d|6ac03bce39db16c5032c642965b00388c9a909ca|50|
|XTouchCompactDev|295026f952a64a3d6ae6c89100c59b2182d0beae|676093b370cda58cd96923716fd466d99abb0c2d|36|
|ControlSurfaceKit|37c6fdc4f0165539cc2c138eea8a8993f98a3b12|655f443abb2a3977e6c30deb1fe6d20a97d47191|5|

完整实际提交清单附在本文末；`end-identities.json` 为监督收口索引，其 C origin 字段初次记录仍 d228，不能由该旧快照推断最终未推/CI绿。后续修复提交和精确远端/CI需在复审补记追加。已获当次授权的旧0.2.0 GUI batch/协议迁移是一项真实对外变化，不应笼统称“全部GUI兼容”，也不豁免 F headless 合同。

## F 表与抽取边界：第一轮代码结论

|要求|结论|当前代码与依据|
|---|---|---|
|实体来源远程不可注入输入|成立|Shared `SurfaceControlSession.swift:85–98,186–188,254–285,294–296` 拒远程 input/renew/reset，trusted hardware 记录是独立 API。B adapter `177–189` 拒远程、`108–110,127–159` 仅本机真实hook；旧 `ProviderMCPModule:149–166` 拒实体 mock-input。neutral observer只输出facts，不加硬件输入RPC。C对应证据见协助者笔记及复审表补记。|
|B headless 生命周期零发送|实现成立；现场无法代码确认|`ProviderService.swift:439–449` 固定 `hardwareLifecycleFeedback:false`；`SurfaceSession.performLifecycleFeedback:1128–1133` 阻 lifecycle 输出；`1264–1279` 清队列且不重放。GUI原默认策略独立；不能称真实USB启动/退出计数实测。|
|B SC1.4 显示 write + display 权限|权限门成立；执行原子性不成立|`HardwareSurfaceControlAdapter.swift:197–199` 同时检查feedback权限、gateway.parameterWrite、hardwareOutput.write、hardware+connected；实际结果仍被J-AUDIT-01/02阻塞。Provider1旧参数路径按其独立既有策略，不能扩称SC1.4双条件覆盖全部Provider1写。|
|未知不补值、换代不沿用、重连不重放、旧echo不跨代|Shared成立；B显示失败重入不成立；C authority重入不成立|Shared hardware无seed且transition建全新session `SurfaceControlSession:277–285`。B传输本体捕获旧source/control/cause/endpoint/context `SurfaceSession:1193–1248`，但display wrapper恢复旧owner破坏它；C新物理状态可被authority后旧candidate覆盖。|
|发送不是观察|中性类型成立；宿主路径的上述缺陷另列|Kit `DeviceContracts.swift:138–176` ObservationEvidence无sent，unknown要求nil；`:246–270` TransmissionEvidence独立。B `NeutralSurfaceProjection.swift:90–106,121–134` 真实accepted input→observation、sent→transport；无sent造position。|
|内核无第二业务权威、量化、控制合同会话|成立（J2范围）|完整读Kit所有10份Sources：只有immutable contract/fact、typed场景数据、严格断言/全字段比较器，三运行目标仍各7行marker。`Package.swift:16–20` DAG且无外部依赖；业务参数/量化/会话仍在SurfacePlugins。不能将这说成完整runtime抽取。|
|Foundation/Linux/Sendable/注入时间/无IO与clock/global mutable|成立（现有源码）|Kit `DeviceContracts.swift:109–129,154–175,217–238,256–269` 时间caller传入且finite；所有公开值Sendable，Sources仅Foundation/前置targets。lead自己搜索设备/MIDI/clock/IO/static var无实码命中并逐读源码。checker `scripts/check_boundaries.py:24–62,117–150` 求值DAG+Swift解析AST+词汇检查，53个负例/manifest自测；不是形式化纯度证明。|
|触摸/旧层release/全局运动策略留适配|分层成立；C重入状态保留不成立|Kit无安全开关/触摸/层算法；CompactState `145–156` release不能恢复mismatch，`244–265` 最终motor过滤保留，ConsoleModel `1265–1315` 每消息重新校验；J-AUDIT-03可先覆盖其输入证据，故不能据这些正确门禁宽泛签收。|
|同步/重入发送次序|既有黄金范围成立；新增交错不成立|三G6 raw逐字节相同仅证明既有provider/gui/nested轨迹；不覆盖本报告新发现的同步display与authority交错。|
|SDK显式hardware与test-support隔离|成立（代码/固定资产范围）|Python `surface_control/__init__.py:215,246–250,369–380,514–517` 默认simulation，实体需显式opt-in且不能mutate input；该旧SDK与Shared Sources在H累计diff无变。B `configs/package_provider.py:138–154` 排除testing。新demo `surface_panel_demo/__init__.py:17–22` 仅discover/snapshot/feedback；`:158–167,214–229` 每次发前撤旧ack，cleanup用原pin，错误可见。|

## 原始证据、迁移和字节边界

lead独立从Git读取 `SurfacePlugins@83247ee` 与最终Kit文件逐字节比较：场景、两schema、两个validator及24方法测试文件共六项完全相同；测试路径保持同相对位置，ROOT不需改，24方法没有删断言。第七原说明文档的原样迁移以 `docs/scenario-asset-manifest.json` 和原始迁移证明定位。场景文件仍30项78步，SHA `546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384`；schema SHA分别 `ab1d24b32c54b551f94ffcebd983c7f261042e929a164c38983e0587b09f97b2`、`b6801584639f3241376b51d8a8b1fca9dd6af11ea15ba664f3376ecb4d214443`；validator `77a52fcf38300201055b1dd52342bbd7249e50ec78dbf670bba18630e5040721`；24方法原文件 `3b47b9a7ca6b79fcd014997fbaee248bbe68c67c2997422f88ebcb238946ce45`。

场景原件 `build/j-main/b/baseline-scenarios/controller-regression-results.json` 与 `b/final-scenarios/...`、`c/baseline-controller-regression-results.json` 与 `c/j0-final/...` 经lead离线重算：B17P/10NA/3F→20P/10NA/0F（仅T18/T27/T30）；C24P/3NA/3F→27P/3NA/0F（仅T21/T27/T30）。共41P/13NA/6F→47P/13NA/0F，其他54格状态原样。当前既有场景过表不能掩盖新增重入缺陷。

B committed shadow 原件 `build/j-main/b/j2/committed-shadow/j2-independent-shadow.json` SHA `65ec09c593430340a72cb22862cca217ced1b7ea40558eeb95b78cb14a8ce5e9`：20适用scene pair、23独立owner pair、44动作pair/88实际执行、52状态样本、55expect，所有native/typed及before/after完整字段相等。执行器 `Tests/BCRAgentConsoleTests/ControllerRegressionExecutorTests.swift:1185–1543` 使用独立owner/相同注入clock、epoch、ID，原JSON与typed action分别驱动；queue含source/endpoint/context/cause，成功commit靠append观察而非bounded journal条数。

B真实G6 raw为 `BCR2000Dev/build/g/g6/{provider-before,gui-before,nested-e615}.json`；与committed生成的三序列逐字节相等（非pretty fixture）。386/175/970B，SHA依次 `b444b5141a82fcf045ee0f3b2bbb5834ff70fdf1c4ca8557863034743ffccb6c`、`3f865a5d2fb7d27145c4967a59ce963cb23ca6bb98d27c2cb4c2b4064895c3b7`、`d30cf83a2b138fcdcb028da3e03c11dccb6eed84f77ec05bc9175383eac4e6ff`。C70动作/78状态/78expect与8golden20步的原件证据在 `build/j-main/c/j2-shadow/`、`XTouchCompactDev/build/j/j2-shadow/`，完整C独立复核另补。

Shared四个published fixture另由lead直接对E前 `236705c` Git对象比较最终文件，全部相等：v1 `e7d1fe278026778fd1c148f8d1fcfa334cbac6a3202ec01bf52594c205d80f18`；v1.1 `e94698d0ff44125648cf541498ee88219e590ff65a7829100a31fe6f31248aec`；v1.2 `0109293e0aceff6c57d0dee271511ad2a2fc1f3f87e552b34466f93c1c0dcf34`；v1.3 `fd153591d8f4815357068b36141e9dc418f2f67f787367e3f75e945283eabb85`。发现结果bytes仅能在固定编码下比较，不能称HTTP任意键序原始wire固定；具体双宿主回归原件以各交接最终路径为准。

Kit supplier `655f443` 修required-nullable reason：`ResultTrace.swift:61–70` nil明确encodeNil，非nil原文，其他字段不变；原冻结schema没有改。已读 `build/j-main/k/reason-null-red.log` 实际1测试/2断言失败（缺reason），green实际1测试/0fail，非其他bundle打印0测试的误计；最终 `reason-null-final-full.log` 53边界Python+24原迁移Python+30 Swift，0fail/skip，FULL_CHECK_PASS3.436s。完整schema/重复key/reference/count仍归原Python validator，`ScenarioCatalog.decode`明确只读caller已验证bytes，未重造fixture引擎。

Shared最终 `final-swift-test.log` 各bundle共151/0fail，Python clients120、conformance14、integration10均OK（从原log/count交叉，不把每bundle All tests重复累加）。B repair前 committed-full discovered829/total829=828pass+1旧实机skip、0fail；Python workflow213、client6。测试由开发运行，本审查者不重新执行；修后必须刷新精确身份与结果。

精确已存CI原件：A `12ba0ed` run43842997727 success/69s；K `655f443` run43869233534 双平台success/56s；B repair前 `6ac03bc` run43870735261 三job success/296s。耗时由created→updated复算，不能以step计时豁免queue/cold。B旧三失败原件保留，df暖182s/独立cold配置247s不是rerun或冷构建豁免。C `676093b` run43875928464此阶段pending，不能预写成功。所有修复仍需自己的精确CI。

## 未完成与无法从代码确认

J-3连接/上下文归约器、J-4计划/调度没有实施；Kit相关三目标仍marker，不作为缺陷，也不当已通过。J-5 `MinimalDeviceAdapter.swift` 正好35行设备知识，三个合同转换/零完整共享场景；`docs/new-device-example.md`如实列资料未知项。它证明词汇可表达，尚未证明“新设备只写设备知识即可跑完整runtime”的终态标准。不得补造理想fixture runtime来把这一项改绿。

J-6现场替身Release入口、面板输入保留/清除等各遗留应按TODO/监督汇总列实际状态，不能因J2停止而称全部完成。J-8尚未签收，当前报告不验未生成的交付件。真实设备press模式/LED/USB可靠性、现场实际零发送、操作者在场、资格晋升、Pipe联合链都**无法从代码确认**；既有loopback/Mock及保存的软件测量不赋实体资格。

## 附：第一轮实际完整提交列表

### SurfacePlugins

```text
2e1c65b4296c640539b6a22bfc71a52a283318e1 feat: add display-only synthetic status panel demo
b4a9e3d560c1b3cc9f8e16f20560aa04a1a8e03a fix: invalidate display acknowledgement before each attempt
f84ac775075fc9182e87a43af47a91852c46245b docs: preserve JSON decoding compatibility assessment
83247ee4a70ed9e366e8653137e5f762144b294d test: add neutral cross-controller regression scenarios
12ba0edbc1f2c46eea5311f9b8f982d563c55b75 refactor: move neutral controller conformance ownership to kernel
```

### BCR2000Dev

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
39929f1ce73bcf7731bfef97f25e9b0232a02cbd fix(ci): avoid setup writes racing scheduled hold expiry
9fc56ae57fe4883af3e0d883d71271cfea9ea0f3 test(ci): remove DNS lookup from loopback HTTP fixture
5553413180e4dad1b2b53c5f948832a6ad41dfb7 feat(accessibility): check stable control identifiers in CI
47f96607a4552b585ab17e211cd951052483f3bc docs: align feature status and configuration version history
3e693bc7291fc706cdd14ee6562c2679f814173d fix(mcp): default smoke probes to guarded read-only access
f262eb2499fe67a74df3752e519ba8f0ed4a7124 fix(persistence): preserve protected local files before replacement
8b81cac3f8d1949dff242634c556767ab04df7e0 fix(packaging): verify both startup modes and source provenance
6c53862bb97d6ec991119c5cded72d2a82352f4e docs(capture): record the frozen XTouch sample fingerprint
02f3b074dbb890bb64a1db73ecc88092f9b990ea ci: remove Intel runner from package verification
d7b39606e5a3742f9d25abf24260cfdc6abb4a5f fix(surface): unify revocable writes and endpoint evidence
86d7e6f03b319b405da5fa9b085895d4bd975a21 ci: share native runner for checks and delivery
353f2ea1ffe481d577382c0d76a9b1a843ac514a ci: move native checks to isolated macOS 26 cache
df79382a3173fd6d4b86c1804743eda8d442bac5 ci: parallelize cold native preparation and delivery
6ac03bce39db16c5032c642965b00388c9a909ca refactor(surface): adopt neutral controller contracts and conformance
```

### XTouchCompactDev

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
3f5e5a46d906f8ad39996b1940bc0557255a4656 feat(acceptance): add owned offscreen AX verification with explicit manual boundaries
adf15fac1e7b7a36c852aa1dba99199a6d88b0a4 test(capture): replace placeholder with committed BCR recorder evidence
1a777cd02beb04f3d8a801008fe14658860075b1 ci: report job wall time and preserve successful compile caches
709e1abb431658fb8106de6322bdb3dc7d6bb493 ci: enforce whole-run 300s budget for cold and warm builds
156d5b3b7032a78eb24fe4bdbb976c2f80485d45 ci: compile release architectures in parallel before packaging
6e87c87bfa2ea1f66d53e3528b98f0bf0f4ccf22 test: report Python case timings and share read-only simulator fixtures
5c8d4dfa199ed50ea2719e48671396b1b2821817 fix: compile native acceptance hooks only in Debug builds
39abad22f4d7c18dc489bff154099aec2294b7e3 ci: overlap package preparation and smoke runner setup with compilation
ec641023d9bdafa01f9d4bc8dedd0ab3f68218d8 ci: assemble universal packages on the prepared ARM producer
c84c7a3d936496f8e56554bc1a3bd1cff46883ea ci: overlap smoke preparation after the Intel producer and check assets in parallel
43f36a8fb42442e1cd734dd18337b19165a2a2e7 fix: keep parameter navigation responsive and submit library names on Return
4d8501f821c1e9d6b9d8d010373f5d146308fec6 docs: record completed whole-run budget measurements
a295c998f45296dee832830a7d517f031fb93a6e feat: unify dynamic parameter authorization and endpoint provenance
d22826e26366be20a674b72f9155fa28d9b393c5 fix: preserve new observations across late transport completion
676093b370cda58cd96923716fd466d99abb0c2d feat: adopt neutral device contracts and conformance scenarios
```

### ControlSurfaceKit

```text
00397206b264160be899642714e990d36b93c79d feat: establish neutral kernel package and checked boundaries
c033433da7441300cb22f8d5b05710c98fa102a3 feat: define device contracts and migrate conformance assets
0bd91166726f8ef85cbb02df941e60f060b5dccf docs: record adapter-owner field mappings and evidence boundaries
a52c747c441e0ae44f6709623724c3b9774b1ff2 docs: distinguish physical roles from logical context facets
655f443abb2a3977e6c30deb1fe6d20a97d47191 fix(conformance): encode required nullable step reasons
```

## C 第一轮补齐：实体表、原始字节与范围（仍受 J-AUDIT-03 阻塞）

lead已读协助者完整笔记并亲核下列安全源码。C累计189路径/36提交全部纳入清单；深入覆盖headless/credentials/budget、GUI参数owner/MCP、CoreMIDI来源、CompactState/Session、新中性入口、replay、shadow/golden；广泛布局/本地化/打包工具以inventory和相关断言核对，不冒称每个UI像素/全部189文件逐行认证。

|F要求/新风险|结论|676093b最终文件行号|
|---|---|---|
|实体远程无输入注入|成立|`HardwareMain.swift:327–339,353–361` 权限后解析再固定拒input/renew/reset；仅`:242–255`的MIDI drain能喂真实input。|
|headless封闭输出不能表达motor/PC|成立|`CompactHardwareProfile.swift:38–56` enum只有buttonLight/ringDisplay/ringStyle，编码仅Note0–38/CC10–41；`HardwareMIDI.swift:20–26,156–167`只接受此enum并固定expectedOrigin。新neutral不接入远程hardware输入或运动RPC。|
|服务生命周期零发送|代码成立；实体事实无法代码确认|`CompactHardwareSurface.swift:31–34`换代清observedLayer不send；HardwareMain的唯一发送在`:340–351`feedback分支，构建/退出/重连无发送口。保存的Debug/disabled过程计数不能赋USB物理资格。|
|来源/换代/unknown不补值、重连不重放|headless成立；GUI authority重入有J-AUDIT-03|`HardwareMIDI.swift:63–81,129–152`保原generation/tag并清旧pending；`HardwareMain:245–250`核active origin，`:347–349`固定send pin；GUI `CoreMIDIService:123–136`保存receipt时间/代次、`ConsoleModel:1089–1098`拒旧来源。hardware device-layer未知不从UI补。|
|late PC完成不抹较新观察|该已修范围成立|`ConsoleModel.swift:1329–1351`捕获observation/receipt revision且完成后核完整scope，再仅清cutoff前观察；`CompactState.swift:124–135`保留更新revision。与J-AUDIT-03的authority前拷贝后提交是两条不同路径，不能互相替代证明。|
|旧层release/触摸/全局运动门|策略代码成立；owner新证据保留待修|`CompactState:145–168,244–266`旧层release不能恢复mismatch，motor最终校验desired/touch/mismatch；`ConsoleModel:1265–1315`全批/逐消息层断言和最终过滤仍在适配；上述外层candidate覆盖仍阻塞。|
|neutral身份/观察/副作用|成立（投影范围）|`NeutralDeviceProjection.swift:48–77,80–118,121–150`物理role跨A/B稳定，logical target带facet；context分host-bank/input-facet/device-layer unknown；PC标management+mechanism并影响全部真实fader role；`ConsoleNeutralProjection.swift`只将actual transport accepted转TransmissionEvidence，不造position。|
|foreign capture只读/Mock replay隔离|成立|`RecordedCaptureReplay.swift:33–35`先requireCompactDevice；replay只持新session/mock、跳过录制output，不持live transport。GUI旧batch/protocol真实退役须保留用户授权/迁移说明，不称0.2.0全兼容。|

lead独立重算 `build/j-main/c/j2-final/shadow/independent-shadow.json` SHA `3a75151e494bab592d13d47eb74d2a7009cce41fd6fa223af3cfb5cfd5339029`，78原始reference/candidate字符串pair逐项相等、differences空；原件记录70实际动作、41observations、251feedback、248transmissions。执行器 `ControllerRegressionExecutorTests.swift:1260–1337`两独立owner，同注入time/IDs，nativeAction与typedAction分别驱动，不以一owner自比；native h10Assertion和typed AssertionEvaluator同时存在。最终primary27P/0F/3NA，fixture仍546f。

lead另外从H前 `295026f` Git对象逐一读取8个BehaviorTraces JSON，与最终worktree及 `XTouchCompactDev/build/j/j2-shadow/native-golden-bytes/*.generated.json` 三方逐字节相等。完整8项SHA在 `supervision/c-goldens-approved-proof.json`、协助者笔记，范围包括touch、release、cross-layer release、touched-layer refusal、layer invalidation、send-failure cache、ring-style redraw、shared-parameter touch。`BehaviorTraceTests.swift:375–431`稳定日志只排序数学Set，pending/revoked/observations/feedback/transmissions/transport等有序数组和重复数未排序/删除；typed精确比较及原native byte断言均保留。8golden/20steps证据不等于新authority交错已被覆盖。

C `j2-final/swift.log`为XCTest2+14、SwiftTesting4+214+165+23，165组保留旧attended skip1；workflow179/OK，HTTP75/OK且skip1。没有把各bundle/framework的summary重复累加，也没有把skip说成pass。六consumer/hardware fixture仍由SurfacePlugins拥有，Kit仅接管neutral场景。固定编码simulation discovery SHA `8c75f0937e4786bdcb3054cf5c0672edd200159fa55205b49cf47b9528113066`，源测试固定expected而不是用当次新输出来造oracle；本审查不重新启动服务。

Kit最终Sources当前751物理行（contracts357、conformance373、三个marker21），不是旧735快照；其中ResultTrace required-nullable修复新增16行。`kernel-source-lines.json`初读仍旧阶段值，已告监督收口更新。该计量不等于算法去重或runtime完成率。

## C 精确 CI 后续事实（2026-11-16，返修前）

初审时pending的 `676093b` run43875928464现已完成 **failure**。独立读 `build/j-main/supervision/ci-c-j2-before-audit-fix.json`：created13:27:27Z→updated13:31:33Z=246秒，Linux success，app-macos 的 `swift test --skip-build` failure。原日志 `c-j2-before-audit-fix-failed.log` 中独立shadow T24的left owner未在原deadline前ready（owned MCP did not become ready）、right=nil，是实际断言失败，不能用另一平台绿/预算内/重跑遮蔽。监督已将保原deadline、不skip/不rerun的结构诊断加入责任C同一集中返修包；676不具最终CI通过资格。J-8继续暂停。

## B 第一轮集中返修复审（6c0f9bfe，2026-11-16）

复审精确提交 `6c0f9bfe16a2e91332a3ce52cd10e3bb43d52344`，parent为初审 `6ac03bce39db16c5032c642965b00388c9a909ca`；6文件479增29删，工作树clean，**本节时尚未push/没有此SHA的远端CI结论**。lead未再派helper，亲读完整产品/文档/新增测试diff与既有原始日志，仍未运行测试/构建/产品/设备。

**J-AUDIT-01a、01b、02在这一提交的代码及指定软件验证范围关闭。** 没有把新receipt/ownership叫Kit运行算法抽取；它们仍在B adapter/runtime，Shared/Kit锁和发布合同未变。修复没有恢复整个engine/core、没有从全局monitor倒推发送是否成功，也未用重发或补偿输出“修复”状态。

- `FeedbackScheduler.swift:73–87` 的每调用私有 `FeedbackReceipt` 只显式传给这次planned sends；`SurfaceSession.swift:835–859,1173–1210,1277–1280` 直接记录实际delivery，在send返回后、monitor/journal/UI同步回调前运行accepted hook。嵌套调用有自己的collector，310条monitor输出无法逐出调用receipt。queue/suppressed不冒充accepted。
- `SurfaceEngine.swift:354–373` undo只处理仍由此request ownership持有的display overlay；同scope才能恢复旧overlay，controls也仅在仍等于该请求生成状态时恢复。跨scope只撤自己的overlay，不恢复旧echo/input references/参数/配置。`:348–350,376–379` 独立owner递增/清理使重复同值嵌套也有新ownership；不回退计数，不用value相等判断owner。
- `HardwareSurfaceControlAdapter.swift:216–239` 在admission验证旧CAS/权限和预算，captured writer不从回调当前gateway反取；不持旧core候选跨IO。receipt点refresh/核原epoch，然后在**当前core**用trusted completion time追加反馈，因此同步已提交的真实input/input_sequence/journal及其它target反馈均保留。每control/kind成功ordinal只记录成功先后，不存第二份值权威。monitor中嵌套是outer64先commit、nested55后commit，两个event有序保留；send内部同target newer55先成功时，旧completion报既有delivery_failed且保55，旧sent事实仍可见；newer55失败不阻旧64成功。该策略不返回stale、不承诺无IO、不重发，和监督当次裁定一致。
- `SurfaceSession.swift:840–858` route/source/binding/endpoint变化及completion失败均报告既有delivery_failed，文字明确output may have occurred。最终publish同步回调后再核scope。未加RPC工具/Schema/错误码或自动重试；不能把这一错误解释成确定未执行。

实际14个新增方法位于 `Tests/BCRProviderAdapterTests/DisplayTransactionReentrancyTests.swift`（完整317行已读），覆盖同scope失败、route/source/config/value重入、其它target成功不能污染本次失败、310条monitor淘汰、同target新值/同值ownership、真实input保留、monitor嵌套两事件有序、send内部其它target/same-target新成功与新失败、accepted旧epoch不得写新反馈。不是仅镜像collector实现的单元测试，均驱动真实SurfaceSession及adapter，假设备只替IO。旧G6重入方法未改。

原件根 `build/j-main/b/j7/`：`old-6ac-red.log` 实际10测试/15断言失败（其他bundle的0测试不计），`scoped-edge-green2.log` 为14新+1旧G6重入共15测试/0fail。新增后多4个边界测试并未伪报为全有before红。`committed-full.log` run-xq368e6g为843总=842pass+1既有实机skip、0fail；五包12/383/314/38/96总数交叉相符。`committed-python.log`213/OK，client6/OK；`catalogues/report.json`14P/0F/0skip。

lead离线独立复核committed原件：`committed-scenarios/controller-regression-results.json` host_revision精确6c0f9bfe、20P/10NA；`committed-shadow/j2-independent-shadow.json` 63record含11NA记录与52真实paired samples，52个native==typed且before/after全部相等，20scene/23owners/44actions/88owner执行/55expect/0diff。三份 `committed-{provider,gui,reentrant}.json` 对G6真正raw逐字节相等，仍386/175/970B及原b444/3f86/d30c完整SHA；非pretty fixture。`commit-identity.json`列明六文件SHA由lead逐件重算全符。

本节接受的是B修复源码与保存的本机结果，允许监督继续其正常审推流程；**精确6c0f9bfe远端CI、最终远端clean身份及后续交付仍待核，C缺陷/CI也仍未闭合，J-8不得由此单独签收。**

## C 第一轮集中返修复审（5593d7b，2026-11-16）

精确提交 `5593d7b448fb2c33ddb586badceb499a79a261d9`，parent676093b，tree `7fc9c2b5d35683ebe823008dc059290bb8daec24`；仅ConsoleModel及两份测试3文件373增148删，工作树clean，**本节时未push/没有新SHA远端CI终态**。lead亲读全部产品24行diff、174行新测试、H10实际移动/诊断diff与原红绿/全量/raw，不再派helper、仍未执行任何测试/产品/设备。

**J-AUDIT-03在5593d7b代码与指定软件范围关闭。** 没有把真正较新的触摸/层/业务值合并到旧candidate，也没有用重放旧input试图恢复状态；旧candidate失效即报原有staleContext，canonical较新事实保留。

- `ConsoleModel.swift:172–180` 私有canonicalSessionRevision随canonical session mutating写入口递增；它不是第二份业务/设备值存储。`:718–723` 在每次trusted authority callback前后比较owner revision及原authorization，callback同route写入也能失效旧提案。只读session/state/bank/panel查询不触发mutating写入口，保留readonly正例。
- 四candidate入口分别在 `:776,787`（GUI setParameter）、`:1138–1160`（真实receive）、`:1180,1186,1196`（通用apply，覆盖history/scene/macro）、`:1461,1470`（agent）保存copy-base并在commit前再校验。callback合法nested值33、touch或B层观察使外层拒绝，不把旧值/触摸/层覆盖回来；最终send门继续使用当前canonical安全状态。
- receive在`:1147`调用原 `CompactSession.observeInputs:155–158`，只对canonical推进真实state.receive物理事实，不执行assignment、parameter set、feedback或Agent action；业务仍只在原candidate.receive一次执行。正常路径canonical物理副本和candidate同序处理同一批，最终candidate覆盖等价副本，revision/观察不双重累积；若authority期间有更晚事实，`:1152`拒提交，catch `:1155–1157`只在尚未发布且owner仍旧时记录原物理事实，不再把旧batch重放到较新状态。没有新增输入RPC或发送口。

新 `AuthorityReentrancyAuditTests.swift` 4方法，每个都运行gui/agent/input/undo/redo/scene六分支，覆盖所有四candidate提交点，apply共用保护同时覆盖macro调用机制。touch测试核新touch仍在、proposal stale、直接/recall/换层零受触电机；layer测试核B层mismatch且旧A release不能消除，recall不发；nested mutation测试核33保留、旧提案拒绝且后续recall不重放旧input；readonly查询保持正向成功。Fake routed input走原receive入口，motor权限显式允许，startsMIDI=false；没有靠禁motor让断言空通过。

原始 `build/j-main/c/j7-rework1/red-identity.json` 的ConsoleModel SHA与676源码一致，测试副本和argv齐全；`676-red.log`实际4测试中3失败/68issues、readonly1通过。`authority-green.log`同4测试全通过。起初新测试闭包类型编译错误未当语义红，实际红保留。`final/source-manifest.json`三文件SHA由lead同时对worktree和5593d7b Git blob逐件重算全符，`commit.json`树/parent/路径相符；**final主场景报告的host_revision仍676，因全套在commit前运行，不冒称该报告自己记录559。受测字节与559提交一致由manifest/Git tree证明。**

T24结构修复限定接受：`ControllerRegressionExecutorTests.swift:1211`仅将原两H10 test移到同名serialized suite。lead从676 Git对象独立提取两方法体去空白比较，与最终方法体完全相同；全部strict assertions、两独立owner、原expected/NA、三次真实丢回复不变。原owned ready仍5秒（`:933–939`），subprocess仍15秒（`:528,542–547`）。新增诊断仅打印phase/active/单调时刻与redacted字段，无token。`t24-layout-before.log`实际3enter/3ready/3proxy-complete、maxactive2；after同3/3/3、maxactive1，其他全套仍并行。该对照证明去掉此处harness重叠，**不证明唯一找到了676旧CI的NW内部根因**；旧failure/246秒记录保留，不rerun、不skip、不增deadline。

`final/ledger.json`十项exit0并保精确argv/单调墙钟。实际swift.log：XCTest2+14，SwiftTesting4+214+169+23，其中169保留旧实机skip1，共425pass+1skip/0fail；workflow179/OK，HTTP75total=74pass+1旧skip/0fail。primary27P/3NA、78expect；shadow原件78个reference/candidate pair由lead重新解析全相等，70动作/41观察/251feedback/248transport、0diff。20个本仓fixture逐件对676 Git blob原字节相同；8golden20步generated/frozen SHA相同，固定编码发现仍8c75f0937e4786bdcb3054cf5c0672edd200159fa55205b49cf47b9528113066。未改冻结fixture/合同/schema/原期限/旧断言，Shared12ba和Kit655锁不变。

至此本次独审发现的B J-AUDIT-01a/01b/02与C J-AUDIT-03均完成**一轮集中返修并代码复审关闭**，没有需要第二轮的产品阻塞。该结论只允许监督继续正常审推，**不提前确认559远端CI成功或J-8包通过**。B6c已推的精确CI43883833591此阶段也仍运行中；最终CI/远端身份/交付收口另追加。J3/J4未做、J5零完整场景和物理资格未验证的限制不变。

## B 修复提交精确 CI 后续事实（6c0f9bfe，2026-11-16）

独立读取 `build/j-main/supervision/ci-b-audit-fix-before-structure.json`：run43883833591，head精确6c0f9bfe，created14:15:30Z→updated14:20:38Z，**308秒，failure**。功能检查通过不能覆盖完整run预算失败，不能把此前6ac的296秒移给此提交或豁免冷/queue；B代码缺陷已关闭与最终CI结构阻塞是两件事。监督已交责任B做限定CI结构修复，不动已审产品/旧断言/300秒门/真实时间隔离，不rerun旧失败。新提交及其精确CI待审，J-8继续暂停。

## B 测试基础设施修复复审（90406d48，2026-11-16）

精确 `90406d483c5913f051a35356c692c534823d8712`（parent6c0f9bfe），2文件86增1删，main工作树clean，本节时未push/新SHA CI未知。lead先预读唯一B写入者工作树，再读完整已提交对象/原红绿/全量；无测试执行。**限定接受该测试基础设施修复，无新增阻塞。** 实际Git changed-path仅 `Tests/H10Support/response_drop.py` 和新增 `Tests/BuildWorkflowTests/test_response_drop_loopback.py`；Sources、configs、.github、Package.swift对6c完全无diff，所有原测试断言/真实时间隔离/300秒预算不改。

原失败run43883833591的artifact显示native-suites134.346秒，其中两H10用例37.115/75.140秒（primary一次+shadow两次真实proxy），不是将这段误归为编译。该固定127.0.0.1 helper原用stdlib HTTPServer.server_bind，内部读socket.getfqdn。修复只让test-only LoopbackHTTPServer显式调用TCPServer.server_bind并填相同HTTP元数据；原实际HTTP/SDK/转发headers/3秒upstream及SDK期限/真实成功后断下游/请求计数断言不变，没有新sleep/重试/skip。

新增77行测试在**独立子进程**patch socket.getfqdn必抛，仍运行真正helper和受管SDK，对真实本机upstream断言tools/call start_agent(slot1)、Bearer匹配、上游成功1/proxy1/SDK请求1、client transport_unknown和凭据不输出。`build/j-main/b/j7-ci/dns-forbidden-old-red.log`1测试1失败，trace精确到stdlib http/server.py的server_bind→getfqdn；new-green同1测试通过。确定性负例证明不再依赖DNS，不靠耗时阈值碰运气；本节不将预期节省当远端实测。

该目录full.log实际843总=842pass+1既有实机skip、0fail（native本机12.5秒）；python.log214/OK，新比213增此一项，client6保留。lead再次独立解析shadow52真实pair，native/typed及全部before/after相等、55expect/0diff；场景20P/10NA，fixture546f不变。provider/gui/reentrant三G6真实raw再次逐字节相等，386/175/970B及原完整SHA不变。`local-after-proof.json`和`commit-identity.json`列源码无diff/parent/两文件SHA，实际Git对象相符。

904允许监督正常审推，但**新提交的精确远端CI须独立核完整run300秒，旧6c的308秒failure仍保留**；不能以本机12.5秒、旧6ac绿或预计消除三次DNS就提前签CI/J-8。产品独审关闭状态维持，不增加硬件资格。

## J-7 最终软件审查关闭（2026-11-16，交付核对另行）

**最终指定源码的J-7安全边界与J-2抽取软件审查限定接受；本次独审产品阻塞全部关闭，四仓精确CI均已成功且整套低于300秒。** 初审及两次实际CI失败仍按阶段原样保留，上述pending/不签收不再代表这里的最终软件状态。J-AUDIT-01a/01b/02由B6c的一轮集中返修关闭，J-AUDIT-03由C559的一轮集中返修关闭；B904另解决测试固定回环DNS依赖，没有第二轮产品返修。没有rerun旧失败或用删断言/延阈值/冷暖豁免换绿。

lead只读核四仓当前main、完整HEAD=origin/main、porcelain空，双宿主SP/Kit锁分别精确12ba/655的HTTPS完整SHA。保存API JSON逐份核headSha、status=completed、结论及全部job success，并由createdAt→updatedAt独立计算：

|仓库/最终完整SHA|CI原件与run|整套时间|结论|
|---|---|---:|---|
|SurfacePlugins `12ba0edbc1f2c46eea5311f9b8f982d563c55b75`|supervision/ci-a-j2.json；43842997727|69秒|macOS/Linux success|
|ControlSurfaceKit `655f443abb2a3977e6c30deb1fe6d20a97d47191`|supervision/ci-k-final.json；43869233534|56秒|macOS/Linux success|
|BCR `90406d483c5913f051a35356c692c534823d8712`|supervision/ci-b-final.json；43887161644|149秒（14:34:36Z→14:37:05Z）|delivery/checks/core-linux success|
|XTouch `5593d7b448fb2c33ddb586badceb499a79a261d9`|supervision/ci-c-audit-fix.json；43885361507|221秒|app-macos/core-linux success|

按实际git计数，H基线以来SP5+Kit5+B52+C37=**99提交**，等于初审96加B6c/B904/C559三项。J本轮开工SP832/B02f/C4d850/Kit37c→上述最终HEAD则是**17提交**（1+5+7+4）；完整新增/既有范围没有漏掉另一电脑窗口提交。下面列实际本轮清单，初审96项全清单在前附录，三修复也有逐项复审。当前无产品代码待修独审项。

已接受停点是J-0六格修复、J-1包边界建立、J-2合同/场景/正式入口双宿主完整采用，矩阵仍47P/13NA/0F且冻结场景/旧fixture与发送黄金字节不变。**这不是完整控制器运行时抽取验收**：J-3/J-4未实施、J-5仅35行设备知识/3转换/0完整共享场景，终态“新设备只写设备知识”尚未证实；J-6未完成项仍按TODO保留。物理控制台/USB/操作者现场/硬件资格/真实执行端与Pipe联合链均无法由代码及这些软件日志确认，不予资格结论。

J-8的新远端clean重建、manifest内Kernel来源、包外运行/诊断、INDEX与唯一Pipe文档追加此刻尚未完成，不能因J-7接受而称交付已通过。lead不运行包或测试；若后续只读核manifest则仅记录metadata/哈希范围，不重开已冻结产品审计、不代签未执行现场。

### J 本轮实际17提交

**SurfacePlugins**

```text
12ba0edbc1f2c46eea5311f9b8f982d563c55b75 refactor: move neutral controller conformance ownership to kernel
```

**ControlSurfaceKit**

```text
00397206b264160be899642714e990d36b93c79d feat: establish neutral kernel package and checked boundaries
c033433da7441300cb22f8d5b05710c98fa102a3 feat: define device contracts and migrate conformance assets
0bd91166726f8ef85cbb02df941e60f060b5dccf docs: record adapter-owner field mappings and evidence boundaries
a52c747c441e0ae44f6709623724c3b9774b1ff2 docs: distinguish physical roles from logical context facets
655f443abb2a3977e6c30deb1fe6d20a97d47191 fix(conformance): encode required nullable step reasons
```

**BCR2000Dev**

```text
d7b39606e5a3742f9d25abf24260cfdc6abb4a5f fix(surface): unify revocable writes and endpoint evidence
86d7e6f03b319b405da5fa9b085895d4bd975a21 ci: share native runner for checks and delivery
353f2ea1ffe481d577382c0d76a9b1a843ac514a ci: move native checks to isolated macOS 26 cache
df79382a3173fd6d4b86c1804743eda8d442bac5 ci: parallelize cold native preparation and delivery
6ac03bce39db16c5032c642965b00388c9a909ca refactor(surface): adopt neutral controller contracts and conformance
6c0f9bfe16a2e91332a3ce52cd10e3bb43d52344 fix(surface): scope synchronous display receipts and commits
90406d483c5913f051a35356c692c534823d8712 test(ci): avoid reverse DNS in literal loopback proxy
```

**XTouchCompactDev**

```text
a295c998f45296dee832830a7d517f031fb93a6e feat: unify dynamic parameter authorization and endpoint provenance
d22826e26366be20a674b72f9155fa28d9b393c5 fix: preserve new observations across late transport completion
676093b370cda58cd96923716fd466d99abb0c2d feat: adopt neutral device contracts and conformance scenarios
5593d7b448fb2c33ddb586badceb499a79a261d9 fix: preserve canonical state across authority reentrancy
```

## J-8 交付 metadata/哈希只读核对（2026-11-16，包外执行另审）

lead未运行包或checker，仅读新目录manifest/ZIP目录、Git来源对象和历史snapshot并复算hash。**此静态交付范围接受；本节尚不提前签包外执行。** 两新件source=已绿远端精确HEAD、origin同SHA、ahead/behind0、dirty=false、release，Kit655/SP12ba归属正确；Kit采用只标contracts-and-conformance、runtime仍native-host，不将J2写成完整算法迁移。

|目录内manifest|独立SHA256|列明payload全部hash相符|
|---|---|---:|
|bcr2000-surface-1.3-90406d4/manifest.json|de618ec93cc5b497b9024147c6b5a1d5ffced4e124e2a51a20f1545c4070502b|89|
|同目录surface-control-manifest.json|b31614b7cca4a561bd20f8d0e6ccd3d311028c44d7182409da5a23ce0ddcdff5|88|
|xtouch-surface-1.4-5593d7b/manifest.json|be8f12011dd84d8344c416f212e16c05c760aac0c1d0e9d371ee9cd4b67c274f|61|
|同目录simulation/manifest.json|0cdf84867fb261eab17595eaa81b941859b136d8614f249bc65e3eec63eed7a7|32|

三个runtime SDK ZIP原字节同SHA `c277eb0a78c2dc165aac7ab0384c00853376bf119df5906f65d8e724c6a9423e`，11成员，无surface_control_testing；三个独立support ZIP仅testing的README/init/main三成员，manifest明确test-only。B SP来源35文件、C hardware28/simulation31文件账本由lead对SurfacePlugins@12ba Git对象逐项hash全符；C两个Kit五文件账本对ControlSurfaceKit@655全符。B manifest以Kit remote/revision/managed_clean与native-host所有权记录，不虚称有相同的per-file账本。

对F/H/J静态配置核对：B hardware-map、software/hardware control-contract与两roles文件原字节完全相同，map SHA仍3534c062b49fda5602a775fc7103d0fb2ccff6104d77f7d422636b5876f34bbd，profile/mapping均保持。C hardware contract/roles原字节同F/H；TX1/RX2/observed114及requires attended per-unit acceptance保持，simulation roles同旧，simulation control-contract仅JSON序列化字节不同、逐字段语义同H。不同字节不能冒称raw文件相同；冻结发现由前述固定编码回归证明。source=hardware是来源声明，不赋实体资格。B明确published/physical_qualification=false；C沿旧manifest shape没有这两个布尔字段，仍用remote-head-unreleased-candidate和device qualification待现场表达，不在报告虚填字段。

lead另用 `supervision/delivery-files-before-j8.json` **独立重算全部1119个旧文件**的长度/SHA均相同；用开工inventory核INDEX原21对象逐项完整相同、现23条，只增两新目录。未修改旧F/H目录或索引对象。监督同范围proof为delivery-final-personal-proof.json，可交叉核对；本结论来自lead实际复算而非照抄摘要。包外命令/诊断原件待开发完成后另记，未在此宣称它们已通过。

## J-8 包外原始结果与静态编码澄清（2026-11-16）

lead继续只读实际包外raw JSON/ledger/log，不运行checker/SDK/包。**两新件所列包外软件范围接受，无新增产品阻塞；实体和完整现场仍未验证。** metadata/hash结论与前节一致，未因包外报告改写旧交付件。

C静态 `simulation/control-contract.json` 差异明确为**对象键序**：H件4796b37与J件5593d7b均42006字节、都是单行紧凑JSON，原字节不同但JSON树相同；448处对象key排列变化，例如`/tools/0`旧`isMutation,outputSchema,inputSchema,name`、新`name,isMutation,outputSchema,inputSchema`。原未修改的 `SimulatorMain.swift:160–164` 默认JSONEncoder没有sortedKeys；`configs/package_surface_simulator.py:292–294`只把`--describe` stdout原样保存，因此该artifact文件不承诺随机嵌套key顺序稳定。不能将两树相同写成这两个静态文件原字节相同。

这与**独立发布基准下的固定编码discovery回归**是不同证据。lead亲读 `Tests/SimulatorIntegration/test_frozen_discovery.py:12–16`：固定fixture SHA8c75，实际调用`--describe`取discovery后按Python sort_keys+compact encoding与原bytes精确相等；测试与fixture自H前295到559无diff，没有放宽。真实RPC discover `SimulatorMain:253`和describe `:162`都调同一个`simulator.controls.discovery()`，Shared Sources未改。此证据不能被夸大为“抓取任意实际HTTP原始JSON键序逐字节固定”；也不能用包内静态JSON树相同代替冻结回归。四published fixture原bytes、20个本仓fixture原bytes及该固定编码断言分别保持。

B包外原件 `/private/tmp/bcr-j8-outside-90406d4/summary.json`、`build/j-main/b/j8/outside.log`、robot-catalogue.log：实际目录为新Release包，manifest SHA精确de618e...；四fixture pass/skip/fail为15/25/0、17/48/0、27/56/0、29/68/0，合88P/0F/197能力skip。真实包内目录CLI缺省实际28工具，冻结25中21在场、四个robot/simulation工具按模式缺席；补充robot模式实际38、25/25完整在场且全部冻结descriptor hash未变。不能把缺省21说成25全存在，也不把新增工具算成冻结集变更。

B包内diagnostic capture/verify原件各exit0，108控件全档、2有效页、0新事件、physical_qualification=false；0事件不叫操作者输入验证。硬件仅静态describe，无native设备对象/连接；candidate只integrity，不晋升qualified。演示4case软件正向/陈旧/中断/SDK progress均按各自exit预期通过，stale case inner exit1保持，cleanup_failed0，全部synthetic-display-demo-only。display target/budget checker通过不构成USB时延或物理灯资格。

C `build/j-main/c/j8-delivery/outside-ledger.json`三条包内脚本的真实argv/cwd均在源树外`/tmp/astro-c-j8-outside-*`，退出0：静态describe5pass/0fail/feedback_sent0；disabled真实loopback HTTP7只读+6拒绝+2 lifecycle通过、accepted_writes0；simulation四fixture同88P/0F/197scope skip。`hardware-http/http-verification.json`和两个device-access JSONL共20/5条由lead逐行核10个device_io字段全0（含startup、请求、cleanup），SIGTERM/SIGINT退出及新进程epoch隔离有实际断言，不把这当USB实测。

C shared-diagnostics-cli.json capture/verify **各exit1是预期disconnected/incomplete**，termination=link_disconnected、capture_integrity=verified_recorded_invariants；实际采集工具仅discover/snapshot，离线verify新RPC0。不能因外层checker exit0把inner诊断或实体资格改成通过。simulation全184控件报告仍unknown2、1页/0事件、exit1/incomplete；另明确4控件subset exit0/bounded_complete，也保持0事件/physical=false。这两种scope分列，不缩窄全档来冒充完整。

以上包外执行由开发/监督完成，审查者只读核已有结果；此报告没有运行任何包、测试、设备或Pipe。C补齐开工旧HTTP baseline证据及监督最终文档/唯一Pipe追加属于报告收尾，不能据上述软件范围赋现场资格或要求消费方立即采用。

B包外额度补记：lead另亲读实际ignored driver `BCR2000Dev/build/h/ci-frame/outside_verify.py:32`，四fixture服务显式 `--write-limit 1000`，凭据匿名stdin/FD，所有子命令cwd源树外且SDK/脚本取包内。该检查配置与以往F/H批量符合性范围一致，不改变缺省60/s，不称缺省额度下高频全套已通过；已有额度/真实时间隔离断言未改。robot目录补验只读，不发实体包。

## 旧HTTP基线补齐与最终限定接受（2026-11-16，访问恢复后补记）

本节补写lead在访问中断前已亲核、但首次因操作系统EPERM未能落盘的事实；未重跑测试/产品/构建。此前报告全部字节作为前缀保留。

C此前遗漏的J开工HTTP基线已补齐，这是**收尾时对旧版本的一次补跑**，不是开工当时已执行，也不是559结果。lead只读核 `build/j-main/c/baseline-http-evidence/{ledger.json,archive-source-manifest.json,old-binaries.json,full-http.log}`，并独立从Git blob比对archive全部355文件：精确源 `4d8501f821c1e9d6b9d8d010373f5d146308fec6`、tree `2717a18a6db2857ff4ee0b713a16cf6cd6778b53`，全部原字节相同；source root无.git，是git archive，非worktree、未init新仓。旧锁仍SurfacePlugins `83247ee4a70ed9e366e8653137e5f762144b294d`。三独立Debug旧binary路径/尺寸/SHA已由lead逐件复算全符，不借当前559二进制。

四项ledger全exit0；full-http.log实际Ran75/32.935秒，74pass/0fail/1既有attended skip，SHA `1c64d68b7632d3cac4b222a94d2b2bd4c65878a9e3cf509aefffe16e81343ff8`。监督proof为c-baseline-http-personal-proof.json，与lead自己的355blob/3binary核对一致；当次确认两个宿主工作树仍clean，无产品/包修改。

包外检查配额最终明确：B模拟批量符合性显式write-limit1000；C包内 `verify_simulation_delivery.py:54–55`显式write-limit10000。二者仅为simulation批量checker启动配额，不改变产品默认60/s，也不证明默认额度下高频全套已通过；原额度、真实时间隔离及拒绝断言未放宽。C disabled硬件HTTP/diagnostics仍无写许可、无MIDI访问，与高配额simulation是不同对象。

**本报告最终限定接受H以来99提交所列安全/抽取软件范围、J-0/J-1/J-2停点、四仓精确CI（69/56/149/221秒）及两份J-8新件的metadata/hash/来源/SDK隔离和指定源树外软件验证。所有本次产品独审缺陷已集中修复并关闭，无待修独审阻塞。** 旧CI真实失败、补测时间点、静态键序差异、inner diagnostic预期exit1、197能力skip及实体未验证均保留。监督后续REVIEW/TODO和唯一Pipe根文档追加属于交接收尾，消费方不被要求立即采用；lead不自行写Pipe。

限制不变：J-3/J-4尚未抽取，J-5只有35行设备知识、3转换、0完整共享场景，不能宣称完整控制器runtime或“新设备只写设备知识”已验收；J-6剩余项按TODO保留。真实USB、操作者行为、设备资格、Pipe与真实执行端整链仍无法由代码/软件原件确认。审查全程未运行测试、构建、产品、包内checker、设备或Pipe，未改产品、提交或推送。


## J-FINISH F-4 四仓最终独立只读审查（2026-11-18）

**源码安全范围接受，未发现剩余独审阻塞；这不代替 CI、交付或实体资格验收。** 固定范围共40提交（SP2/Kit8/B12/C18）：
- `SurfacePlugins`：`12ba0edbc1f2c46eea5311f9b8f982d563c55b75` → `5ffbac79699505a76298172e8e6f28f7de3df88b`。
- `ControlSurfaceKit`：`655f443abb2a3977e6c30deb1fe6d20a97d47191` → `0d3cdd421d424bb24274b973afb41064414865ca`。
- `BCR2000Dev`：`90406d483c5913f051a35356c692c534823d8712` → `2e9693bcf06ea56dd387b14df1e2a0367502ba64`。
- `XTouchCompactDev`：`5593d7b448fb2c33ddb586badceb499a79a261d9` → `b45ba7c7137e4eec41a680474b203a52f089ee96`。

| 核对项 | 最终结论与主要接点 |
|---|---|
| 实体远程输入/机构词汇 | SP `SurfaceControlSession.swift:92/154/193/323` 的硬件 input/seed/renew/reset拒绝保持；B hardware adapter与C HardwareMain只接可信设备输入。C `HardwareMIDI.send`仍只收HardwareDisplayMessage，硬件profile无fader反馈、无motor/Program Change输出词汇。 |
| 生命周期/B显示双门 | B ProviderService:521仍hardwareLifecycleFeedback=false，adapter反馈仍需display许可+parameterWrite+hardwareOutput.write+hardware/connected。C transition只换代清观察，显示仅显式请求、typed输出；启动/连接/重连/退出不生成实体显示。 |
| 未知/换代/回执 | SP transitionHardware清两journal/观察；C observedLayer重置nil，B connection发布/旧代回执按scope拒绝。owned演练只用自有refs、代次与有界回调/receipt；标明localVirtual及physical_evidence=false，未知外来receipt不填own ticket，不把send/receipt当物理观察。 |
| 内核状态与设备策略 | BindingContext只含opaque引用，ResourceIndex只含身份/顺序，ConnectionState只归约路由；FeedbackPlan/Proof/Receipt无参数权威、IO或时钟。触摸/层/电机/端点/回调线性化仍在宿主；native安全证明为显式输入，无默认通过/可关闭设备安全门。B反馈计划已采用，C仍影子，调度两边仍native，已裁定的调度差/未知归属不改称通过。 |
| 模拟与冻结字节 | 既有fixture/golden静态资产按Git blob核对：SP7/Kit1/B12/C14无改；C test_frozen_discovery原固定编码断言未变，不能声称任意JSON键序raw恒同。既有G6/默认发现采用已签字节证据；新GUI为显式private simulation profile。SDK1.4完整fixture与旧源bytes同，旧EventCursor/BinaryRoleCursor/CommandCursor的AST不变。 |
| CI覆盖并集 | 分类表在两宿主docs/testing/ci-layers.md。B正常入口全发现回归+固定7代表，full-proof仍原macos_workflow test/J3/J4；C仅精确移一个完整方法，normal与proof先核真实inventory分区。分层与GUI期间B238/C184既有Tests文件逐blob均未改；未见任何原检查从所有workflow消失，两个proof均手动/每夜/路径触发、30分钟。 |

覆盖与小证据：`build/j-finish/audit/f4-inventory.json`列全部40提交/变更路径，`f4-static-compatibility.json`保fixture/旧SDK/原cursor/测试blob核对；读风险diff、既有续轮签收与小日志，不复建已删大trace。

### J-FINISH 已修缺陷与资格限制

B GUI两缺陷（提前退出吞清理失败、并发finish返回占位）由相同两测试真实红→绿关闭，另补四组52项实际HTTP权限负控；C GUI配置低层旁路、active/inactive显示撤权旁路、持久suite残留已按两次集中返工关闭，A/B层保原授权/filter。最终源码与受审hash一致，B/C详细只读记录及身份见 `build/j-finish/audit/{b,c}-gui-first.md` 和对应final-reviewed-hashes；没有剩余产品独审缺陷。
F-1 normal已知B d0为901秒失败、C05dbee为503秒失败（含排队/冷缓存，不豁免）；完整证明和本机检查不能替代300秒正常CI门，最终精确run由监督汇总，F-2切换/F-5交付不可据源码审通过而放行。
本审查不执行构建、测试、GUI、包内工具、USB/实体设备或Pipe，只读Git对象/源码/日志/JSON/截图并做静态哈希/AST核对；未改产品或资格、未提交/推送。所有GUI与owned虚拟端点证据只证明软件路径，不证明人手/真实灯电机/真实执行端或Pipe整链。无新交付件签收结论。
