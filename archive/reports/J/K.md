# 开发 K 交接（ControlSurfaceKit）

## J-1：仓库、依赖方向与边界检查（2026-11-16）

### 身份与范围

- 初始/开工 `origin/main` 与本地 HEAD：`37c6fdc4f0165539cc2c138eea8a8993f98a3b12`，仅 `README.md`（`# ControlSurfaceKit`）。保留该历史。第一次远端查询未找到，用户创建后已可见且本地已接 origin。执行 `git init -b main` 得到 reinitialized，未改初始提交/分支/历史；此后只正常 fetch/commit。
- J-1 本地提交：`00397206b264160be899642714e990d36b93c79d`，`feat: establish neutral kernel package and checked boundaries`。提交前已完成 status/fetch，无远端前进。当前 main 工作树干净；本节撰写时尚未 push，监督已读完整 diff 与原始日志并批准正常 push；推送与CI另追加。
- 18 个文件、691 行新增（含文档/空行）；生产 Sources 仅 5 个边界 marker，共35物理行。没有归约器、参数存储、场景迁移、宿主采用或行为抽取；不把骨架记作 J-2 完成。没有硬件连接/实机测试。

### 监督裁定与结构

批准内核与 SurfacePlugins **互不依赖**，运行时负责 opaque ID 桥接。参数定义/量化、业务插件、消费合同会话仍唯一归 SurfacePlugins。决定与机械检查的局限在 `ControlSurfaceKit/docs/dependencies.md`。

五目标严格单向：DeviceContracts → BindingContext → ConnectionState → FeedbackPlanning；DeviceConformance 测试支持依赖前四项，任何生产目标不得反向引用。清单由 `swift package dump-package` 求值后检查，导入与顶层/static变量由真实 Swift parser AST 检查。生产源码禁止条件编译，因为 parser 会丢弃 inactive branch；平台代码归适配。设备知识、地址/协议、时钟/异步/IO、重复权威词汇另有源码守卫；这不是形式化纯度证明。

README/AGENTS/MIT、接入清单、macOS15/Linux Swift6.2 CI、工具链键缓存/Git mtime恢复均已建立。整套 `scripts/check.py` 单次编译测试，超过300秒明确失败；CI job也为5分钟。凭据/编辑器/构建产物忽略有界，不屏蔽源码。

### 起点与最终全量（数字只取真实输出）

起点命令：从37c6fdc `git archive` 到自有 `build/j-main/k/initial-source`，运行 `swift test --package-path build/j-main/k/initial-source`，退出1：`Could not find Package.swift`。起点无Swift包，故通过/失败/跳过用例数不适用，不能写0通过。原始输出：`build/j-main/k/j1-baseline.log`。

最终命令：`python3 -B ControlSurfaceKit/scripts/check.py`（内部在仓库根依次执行下表）。原始完整日志：`build/j-main/k/j1-final-full.log`。

| 检查 | 实际结果 |
|---|---|
| `python3 -B scripts/check_boundaries.py` | 5 Swift files，5 targets，pass |
| `python3 -B -m unittest discover -s scripts/tests -v` | Ran 53 tests in 0.291s；OK，无fail/skip |
| `swift test --build-path build/swiftpm` | Executed 1 test，0 failures，未skip；build 0.46s |
| 整套 | `FULL_CHECK_PASS elapsed_seconds=3.273` |

首次完整绿检查（冷构建）`build/j-main/k/j1-full-fourth.log`：53 Python tests/0失败；1 Swift test/0失败；build10.32s，整套13.484s。最终在提交SHA上重测。没有失败测试重试刷绿；中间失败都修了检查器/新增对应负例。

新增用例全部逐项清单（完整类名+方法名）由真实最终输出整理在 `build/j-main/k/j1-test-inventory.json`，原始输出逐项53行也完整保存。Swift新增 `ArchitectureTests.testAllTargetBoundariesAreLinked`；没有移动、改名或删除旧测试。Python新增11个manifest自测、42个source/负例/许可行为测试（由实际53条清单可核），含条件/多行/struct/class import、全局/static/computed、Date别名/ProcessInfo/DispatchTime、Foundation可变引用、非法DAG与测试支持逆入等。

检查器修复的“之前失败/之后通过”：`j1-full-first.log`/`second.log`真实暴露多primary解析输出处理问题；`j1-full-third.log` 52测试中3失败（conditional import、top-level var、multiline global）。修正为每源文件`-primary-file`、不假定AST文件间换行、顶层AST节点+static判断、禁止条件编译隐藏未检查分支，并加入可变Foundation引用负例后53全部通过；原始失败记录保留。监督另有独立8变体probe记录 `build/j-main/supervision/j1-independent-boundary-probe.json`。

### 场景、影子、黄金与剩余阶段

J-1未触碰共享场景，当前 `SurfacePlugins/fixtures/controller-regression-v1.json` SHA256=`546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384`。本仓尚无场景执行器，60格结果/黄金逐字节验证由宿主交接提供，不能用包边界测试代替。影子比对步数、差异、实际采用均不适用（没有行为实现）。J-2形状/逐字段表、数据迁移、最小假想适配尚未落地；已向B/C发送endpoint/input/observation/effect/capability草案供字段审查，不作为已实现API。

### J-1 推送补记

监督审查批准后，再次 `git fetch origin` 确认 origin/main仍37c6fdc；正常 `git push origin main` 成功，37c6fdc→0039720，完整HEAD=`00397206b264160be899642714e990d36b93c79d`。无force/tag/Release。首次 `gh run list --repo NorthBoundWisdom/ControlSurfaceKit --commit <完整SHA>` 返回[]（事件尚未建立run），**CI尚未确认，不能升宿主锁**；后续精确运行号/双平台结论/created→updated整套耗时交监督继续核对并追加。本地最终工作树干净。

### J-1 精确 CI 完成补记

监督提供并已读原始 `build/j-main/supervision/ci-k-j1.json`：run [43840611043](https://github.com/NorthBoundWisdom/ControlSurfaceKit/actions/runs/43840611043)，精确HEAD `00397206b264160be899642714e990d36b93c79d`，macOS/Linux均success，created `2026-11-16T09:32:05Z` → updated `09:33:09Z`，整套64秒。此前“首次尚无run”只是首次查询事实，现已确认通过。

## J-2：中性合同、符合性资产定形状（2026-11-16，宿主采用另审）

### 身份、范围与裁定

- 起点 origin/main=本地HEAD `00397206b264160be899642714e990d36b93c79d`，工作树干净，status/fetch后开展。
- 本地完整候选提交 `c033433da7441300cb22f8d5b05710c98fa102a3`，`feat: define device contracts and migrate conformance assets`；提交前再次status/fetch确认远端仍0039720。24文件10110行新增/9行删除，绝大多数为七个原样资产。监督已读完整Sources、测试、mapping和CI并批准，推送前仍须确认Surface移除提交先通过精确CI。推送/最终CI另补。
- 本阶段仅合同/符合性定形状与资产迁入；未实现绑定、连接、反馈计划/调度归约器。三目标仍是已说明的边界marker。没有第二份参数权威、业务量化或理想fixture引擎。宿主还未在本阶段切换，不能把库测试算成双宿主零差异。
- 监督裁定：EndpointProvenance的endpointID/deviceID未知用nil，独立保留已知transportOrigin；撤回最初“非unknown origin必须有endpointID”的不必要限制，避免伪造ID或丢已有事实。来源不授路由权限/硬件资格，设备适配仍负责发送前当前路由门禁。
- 观察与已发送分不同类型，无sent→observation转换。Effect包含实际payload，requiredDirections固定为主分类方向union副作用，不接受权限override。所有event/observation/effect/transmission时间由调用方注入并验证finite。

### 七个资产与移动对应（字节/断言范围不变）

A的原manifest：`build/j-main/a/j2-migration-manifest.json`。来源为SurfacePlugins `83247ee4a70ed9e366e8653137e5f762144b294d`。七文件从SurfacePlugins复制到Kit**完全同相对路径**，无需改Python测试ROOT锚点，因此测试文件也逐字节相同。

| 原相对路径 → Kit同相对路径 | SHA256 |
|---|---|
| fixtures/controller-regression-v1.json | 546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384 |
| docs/controller-regression.schema.json | ab1d24b32c54b551f94ffcebd983c7f261042e929a164c38983e0587b09f97b2 |
| docs/controller-regression-results.schema.json | b6801584639f3241376b51d8a8b1fca9dd6af11ea15ba664f3376ecb4d214443 |
| scripts/validate_controller_regression.py | 77a52fcf38300201055b1dd52342bbd7249e50ec78dbf670bba18630e5040721 |
| scripts/validate_controller_regression_schemas.py | 32542d9a227020bd89a5246e778845ddb20ca20534a26943bf94ae873a60e61b |
| clients/python/tests/test_controller_regression.py | 3b47b9a7ca6b79fcd014997fbaee248bbe68c67c2997422f88ebcb238946ce45 |
| docs/controller-regression.md | 4ad53a24bb35ce61ea911bd38dc22b5614b0edb87b8f4df0cdde52c0745336b9 |

最终逐hash与24method AST顺序证据：`build/j-main/k/j2-final-migration-proof.json`；仓内永久对应表：`docs/scenario-asset-manifest.json`。场景仍30项78步，唯一fixture SHA不变。原24method全部同名同体迁入，无删除/改名/放宽断言。原始文档按字节保留历史H措辞，当前所有权/新API另写README与新文档。

### API、逐字段映射与影子范围

`Sources/SurfaceDeviceContracts/DeviceContracts.swift` 与 `Capabilities.swift` 定义endpoint/context/input/observation/effect/transmission/capability纯值。`Sources/SurfaceDeviceConformance/ScenarioFormat.swift` 提供caller-Data typed reader和严格六关系断言；JSON null与missing分开，bool不等于number，缺观察/非finite/不兼容numeric关系直接抛错。全schema/重复key/引用/输出计数权威仍为**迁入的原validator**，Swift typed reader不冒称完整schema校验器，opaque setup/arguments不变成参数引擎。`ResultTrace.swift`保留原v1 JSON步骤/效果词汇。

逐字段主表 `docs/neutral-contract-mapping.md`，覆盖proposal两边原合同文件及J0端点/monitor类型；B owner另供扩展表（后续纯docs补记），C owner已读接受其表并补headless字段。每项地址/协议/布局/NRPN组包、按键灯版本、触摸/层/电机/预设/Quick Learn和IO所有者都留适配层，有具体理由，不为省事升入内核。

`ShadowTrace.swift`比较每一步的operation/decision及reason/context全部字段/endpoint全部字段/排队与撤销ordered multiset/observations/含payload的feedback/实际transport结果/opaque实际发送序列。无epsilon/字段忽略/子集相等。测试包含非空观察/反馈/发送证据，每个field的mutation、一步缺失/次序、反馈差一个可表示数、反馈乱序、撤销重复数/次序都产生差异。**这些是比较器自身的变异证据，不是两个宿主真实执行影子记录**；真实步数/差异与60格/黄金序列由宿主下一阶段提供，当前不适用。IO前抑制仅decision，不虚构transport evidence/call。

### 全量测试与新增用例清单

起点全量沿用本报告J-1在0039720的真实 `j1-final-full.log`：53边界Python +1 Swift，0失败/跳过。

最终命令：`ControlSurfaceKit/build/schema-validation/bin/python -B ControlSurfaceKit/scripts/check.py`，完整原始 `build/j-main/k/j2-third-full.log`，`FULL_CHECK_PASS elapsed_seconds=9.811`。

| 检查 | 原始输出 |
|---|---|
| 边界 | 10 Swift files、5 targets、pass |
| 边界Python原测试 | Ran53，OK，0fail/skip |
| 迁入Python原测试 | Ran24，OK，0fail/skip |
| 原stdlib fixture validator | scenarios30、steps78、validation pass |
| 原Draft2020-12独立checker | schemas2、fixture_scenarios30、validation pass |
| DeviceContractTests | Executed9，0fail/skip |
| ConformanceTests | Executed15，0fail/skip |
| MinimalAdapterTests | Executed2，0fail/skip |
| ArchitectureTests | Executed1，0fail/skip（旧测试保持） |

真实逐条通过名录 `build/j-main/k/j2-test-inventory.json` 共77 Python与27 Swift。新增Swift26方法，按实际日志分9合同边界/15断言trace/2最小适配，原Architecture1保留；每个方法可按类名/方法在inventory与完整日志交叉。原24迁入method在asset manifest逐条映射同名同体。没有Swift旧方法移动/改名/断言变化。

中间真实首次失败 `j2-first-full.log`：53+24已经全绿，独立schema checker因本机未装jsonschema报ModuleNotFoundError，未运行后续Swift。为Kit建立自有 `build/schema-validation` venv并安装jsonschema，原始环境日志`j2-schema-environment.log`；CI同样显式建venv。`j2-second-full.log`真实整套8.326s，随后按finite decoder/endpoint裁定/新增非空mutation测试变更再次完整运行，第三套9.811s最终全绿。没有为刷绿重试失败测试。

### J-5真实边界与计量

`Tests/ConformanceTests/MinimalDeviceAdapter.swift`真实35物理行设备知识，仅一个旋钮、一个按键、一盏灯及其能力/packet↔contract纯转换，无参数/权限/队列/日志/连接归约器。真实输出 `MINIMAL_ADAPTER_EVIDENCE translated_contract_steps=3 complete_shared_scenarios=0`：读取同一T01 fixture的两个input和一个display操作，做3步合同翻译，**没有完整场景通过**，没有伪造参数断言或将缺运行时称物理NA。因此J-5只是纸面+骨架部分完成，终态“新设备只写设备知识”完整运行时标准仍待后续抽取。此适配无需改内核边界。

纸面例 `docs/new-device-example.md` 只引用厂商现行页已说明的控件与模式；地址/编码/独立方向/LCD/LED/触摸连续性/模式与重连运动副作用/确认与回声/安全发送顺序均标需要资料或实机采集，不借Compact猜测。不连接硬件，不发电机/管理命令。

当前Sources计量由实际文件逐行得10文件735物理行（含marker35），文件分项在test-inventory.json；还没有两个宿主采用数据，不能计为去除多少重复代码。抽取阶段：**定形状完成，宿主影子/切换待后续**。宿主60格前后与三黄金逐字节结果本阶段没有执行，绝不由库测试替代。

### J-2 完整字段表补记与推送

B owner提供的逐字段表已纳入 `docs/bcr-adapter-field-map.md`；修正旧草案里被监督否决的origin-ID绑定，并区分实际send失败与IO前suppressed（后者不能伪造TransmissionEvidence）。C owner读接受原Models/connection/monitor映射，另补HardwareEndpointOrigin、HardwareMIDIEvent、currentOrigin与expectedOrigin-send字段到主表。监督逐行读后批准纯docs补提交 `0bd91166726f8ef85cbb02df941e60f060b5dccf`，`docs: record adapter-owner field mappings and evidence boundaries`。相对受全测的c033只有这两个docs路径变化，Sources/Tests/scripts/clients/Package/CI的Git blob完全相同，证据 `build/j-main/k/j2-final-docs-only-proof.json`；按监督裁定纯docs不重复全测。

SurfacePlugins先行 `12ba0ed` 精确CI43842997727已success（原件由监督维护，整套69秒）后，监督批准；再次status/fetch确认无远端新提交，再正常push main，0039720→0bd9116，包含c033与0bd两个完整提交。未force/tag/Release，工作树干净。最终精确SHA=`0bd91166726f8ef85cbb02df941e60f060b5dccf`，macOS/Linux精确CI尚在建立/运行，**未确认成功前宿主不得正式升锁**；运行编号/结论/整套耗时稍后由监督或K追加，不将本机通过冒充远端通过。

### J-2 物理角色与逻辑facet接入规则补充（待监督审文档diff）

起点/当前已推HEAD与origin/main均为 `0bd91166726f8ef85cbb02df941e60f060b5dccf`；开工status干净且fetch确认稳定。按监督新裁定，仅改 `docs/neutral-contract-mapping.md`、`docs/bcr-adapter-field-map.md`、`docs/new-device.md` 三份接入文档，未改Sources/API/Tests/原七资产/CI，也未动任何宿主仓库。当前未提交、未推送；diff与范围证明分别在 `build/j-main/k/j2-identity-docs.diff`、`j2-identity-docs-proof.json`，交监督先审。

规则明确：neutral elementID为物理位置+操作角色的稳定身份，同角色跨group/层/bank保持ID；旋转/按下可不同role，实际物理行仍保留，BCR顶排逻辑row的group facet不能当不同旋钮。旧发布control_id继续是逻辑binding/display target，适配层映射physical role+facet；Effect.targetID可facet-qualified而affectedElements为physical roles。context保留有证据的解释facet/硬件context，未知硬件group/layer不可从UI选择填充。实际protocol mode下一次聚合各physical role的kind union，group/A-B/bank不伪作mode。observation attribute明确区分input.position和input.relative-delta，delta/default/累计估计/已发送值不能填绝对位置观察。

这是J-2未发布neutral投影的接入约束，不改变旧bindings、发布IDs或发送安全语义；宿主采用与精确pin以监督汇总为准，未开始J-3算法。`git diff --check`通过，diff仅上述三docs；纯文档按规则不重跑产品全测，源码/测试仍与已受测c033/已推0bd完全相同。原fixture SHA仍546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384。

补记：diff先交监督后，将完整三文档整理为本地小提交 `a52c747c441e0ae44f6709623724c3b9774b1ff2`，`docs: distinguish physical roles from logical context facets`，供按SHA审查。提交前再次status/fetch，origin仍0bd9116；本地工作树干净、ahead1，**未push**。提交后的精确范围/源码测试CI及七资产blob未变证明在 `build/j-main/k/j2-identity-docs-commit-proof.json`。不为纯docs重跑产品测试；沿用相同源码与测试证据，最终宿主应锁监督批准且推后精确CI通过的共同SHA。

### J-2 identity/facet 文档审准推送补记

监督已读a52c747完整三docs diff后批准正常push。再次status/fetch确认远端origin/main仍0bd9116、本地HEAD为a52c747、工作树干净，随后 `git push origin main` 成功，0bd9116→`a52c747c441e0ae44f6709623724c3b9774b1ff2`；HEAD=origin/main，干净。未force/tag/Release，Source/API/Tests/CI与原七资产均未增加修改；按纯docs裁定不重复本地全测。

精确SHA的CI run [43859258682](https://github.com/NorthBoundWisdom/ControlSurfaceKit/actions/runs/43859258682)，created `2026-11-16T11:36:39Z`，首次list状态queued（updated同created），后续现场快照 `build/j-main/k/ci-a52c747-push.json`。本补记不宣称CI完成；监督将继续核macOS/Linux结论及整套created→updated≤300秒，成功后两宿主最终同锁完整a52c747。K本轮不再增加内核功能。

## J-2 supplier codec 修复：required-nullable reason（2026-11-16，待审推送）

### 身份与最小变更

开工与提交前status/fetch确认 origin/main=起点HEAD `a52c747c441e0ae44f6709623724c3b9774b1ff2`，无外来变化。本地完整修复提交 `655f443abb2a3977e6c30deb1fe6d20a97d47191`，`fix(conformance): encode required nullable step reasons`；当前main ahead1、工作树干净，**未push**，交监督先读diff/日志。变更仅两文件、69行新增：Conformance `ResultTrace.swift` 增16行显式encoder；现有ConformanceTests增53行/3方法。没有新namespace/target/API字段，无其他产品路径变更。

`ScenarioStepTrace.reason` 是Optional String，原合成encoder会在nil时省略key，但迁入且冻结的results schema把steps.reason列为required且允许null。修复只显式CodingKeys与encode：nil用encodeNil，非nil字符串原样，其他字段按原名编码；不改fixture/schema/旧24测试，也不碰两个宿主现有显式null JSON renderer。B/C的字节结果仍须由其本仓最终检查证明，不能拿本库输出冒充。

生产 `SurfaceDeviceContracts` 三文件Git blob与a52完全一致，原七资产全部hash一致，旧24methods未动。具体blob/逐资产/方法名/测试输出计量见 `build/j-main/k/reason-null-test-and-scope-proof.json`，提交后范围与blob见 `reason-null-commit-proof.json`。场景fixture仍546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384。

### 先红后绿的原始证据

- 先新增 `ConformanceTests.testStepTraceEncodesFrozenRequiredNullableReasonForEveryStatus`，从原schema读取steps.required，而不是为实现现状另写允许缺字段的断言。
- 红命令（Kit工作目录）：`CSK_CODEC_PROBE_OUTPUT="$PWD/../build/j-main/k/reason-null-before.json" swift test --build-path build/swiftpm --filter ConformanceTests.testStepTraceEncodesFrozenRequiredNullableReasonForEveryStatus`。真实退出1；1个匹配测试、2处assert失败（缺required reason；nil不是显式NSNull）。完整 `reason-null-red.log`。
- 实际编码JSON为 `{"after":{},"before":{},"effects":[],"index":0,"operation":"inspect","status":"pass"}`。原stdlib validator报`$:required`，独立Draft2020-12报`'reason' is a required property`；原Swift产物和双验证结果在 `reason-null-before.json`、`reason-null-before-validation.json`。
- 实现最小encoder后同focused命令输出到after路径，退出0，1测试/0失败，原始 `reason-null-green.log`。真实输出增加 `"reason":null`，其余六字段与before完全相同；原stdlib和独立Draft2020-12均通过，见 `reason-null-after.json`、`reason-null-after-validation.json`。
- 首次写入测试时一次工作目录前缀错误，命令没有匹配测试，保留 `reason-null-initial-no-matching-test.log`；这次不计作红或通过证据。随后修正路径、实际新增用例后才得到上述1测试/2失败的真实红，未用零匹配结果冒充。

### 同类字段核对与新增覆盖

对照原scenario/results两schema的required-nullable字段与当前已定义Swift models，只有StepTrace.reason存在此次Optional合成编码缺陷：

| 字段 | 编码现状/覆盖 |
|---|---|
| ScenarioStepTrace.reason | 此次显式null修复；新增测试覆盖pass nil、fail/NA非nil且键集合完全等于原schema.required、decode roundtrip |
| ScenarioEffectTrace.value | 非Optional TraceValue.null原已显式编码；新增 `testEffectTracePreservesRequiredNullableValueAsExplicitNull` |
| TraceObservations的null值 | 非Optional TraceValue.null已显式编码；原null断言测试保持 |
| setup controls的input/feedback/touch endpoint | 存于ScenarioPayload对象的显式null，非Optional字段；新增 `testOpaqueSetupPayloadPreservesRequiredNullableEndpointFields`，取原T01数据核必填key保留及null roundtrip |
| ScenarioAssertion.value | 原custom codec已区分absent与TraceValue.null，原 `testExplicitNullAssertionSurvivesTypedDecodeAndEncode`保持 |
| ScenarioAssertion.instanceID | 本来可省的optional字段，不属于required-nullable，encodeIfPresent正确 |
| schema中的result-row.reason | 尚无Swift result-row model，不扩框架或造新模型 |

### 起点与最终完整检查（实际数量）

起点命令 `build/schema-validation/bin/python -B scripts/check.py`（Kit目录），原始 `reason-null-baseline-full.log`：77 Python（53边界+24原迁移）+27 Swift，0失败/跳过，整套4.046秒。

修复最终相同命令，原始 `reason-null-final-full.log`：77 Python+**30 Swift**，0失败/跳过，整套3.436秒。原27 Swift逐方法仍都在，新增仅上述3方法；没有移动/改名/删除或放宽断言。两个validator、10文件5目标边界、最小adapter原3翻译/0完整场景输出也保持；不把这些回归变为J3/J5新增成果。完整逐方法baseline/final对应与状态在test-and-scope-proof.json。

`git diff --check`通过。Linux/远端精确CI当前尚未运行（此提交未推）；不能沿用a52 CI作为655证明。监督审准后才正常推送，待macOS/Linux精确CI成功且整套≤300秒，B/C才最终升同新SHA。K未运行实机，不改任何设备策略或旧协议语义。


### J 轮监督补记：最终远端 CI（2026-11-16）

监督已独立用 `gh run view` 核精确提交 `655f443abb2a3977e6c30deb1fe6d20a97d47191` 的 CI：[43869233534](https://github.com/NorthBoundWisdom/ControlSurfaceKit/actions/runs/43869233534)，macOS/Linux 均 success；created `2026-11-16T12:44:00Z` → updated `2026-11-16T12:44:56Z`，整套分别见原始时间（含排队/准备/收尾，不作冷构建豁免）。原件 `build/j-main/supervision/ci-k-final.json`。HEAD 与 origin/main 对齐、工作树干净；无 tag/Release。最终全量与逐方法原件沿用上节，不把 CI 状态补记算作再次本地测试。

J 轮监督计量补正：上文 J-2 初次定形状的“735物理行（含marker35）”中 marker 数字误记；三个未实现target各7行，共21行。最终655提交实际Sources共751行：Contracts357、Conformance373、markers21；codec修复只给Conformance增加16行。逐文件原件 `build/j-main/supervision/kernel-source-lines.json`，以本补记为准，不把占位计为运行算法。最终CI43869233534整套56秒；A最终12ba CI43842997727整套69秒。


## J-MAIN continuation — J3 baseline and API review (2026-11-16)

K started from clean main=origin/main `655f443abb2a3977e6c30deb1fe6d20a97d47191`; `git fetch origin` confirmed no remote advance. No product code changed yet. Read root and local AGENTS, current J-MAIN, architecture boundaries, KIT_PROPOSAL, prior K/REVIEW and H audit context. Root evidence directory is `build/j-main-cont/k/`.

Initial literal `python3 -B scripts/check.py` stopped after the original 53+24 Python tests and stdlib validator because system Python lacks jsonschema (`baseline-check.log`); this is retained as a real environment failure, not a suite pass. Existing managed environment command `build/schema-validation/bin/python -B scripts/check.py` then completed: 53 boundary Python +24 original migrated Python, 9 DeviceContract +18 Conformance +2 MinimalAdapter +1 Architecture Swift =77 Python/30 Swift, zero failures/skips, `FULL_CHECK_PASS elapsed_seconds=5.678`. Original `baseline-venv-check.log` and `baseline-identity.json`; 30 scenarios/78 steps and fixture SHA256 `546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384`. The existing minimal adapter still honestly reports 3 translated contract steps/0 complete scenarios.

Shape-review draft `ControlSurfaceKit/docs/j3-reducer-proposal.md` was sent to supervisor and both host owners. B confirmed shared ConnectionState route/status decision, complete late-receipt/requeue scope comparisons, and ContextResourceIndex replacing FeedbackScheduler.order. C confirmed replacing actual pending-effect ID and display-validity ownership, with native payload dictionaries and all contact/layer/mechanism safety retained. No host may cut over before supervisor ruling and real strict shadow evidence.

Open rulings explicitly reported: (1) B transport identity includes selected names/optional provenance; C uses selected IDs/generation only. Proposed generic adapter semantic RouteIdentity preserves each existing rule while full captured provenance remains in strict evidence. (2) Input epoch, binding revision and transport generation are separate and must not be merged or guessed. (3) Physical roles may have several logical facets; target references resolve existing immutable config rather than introducing parameter/action semantics. (4) Some old B binding edits leave queue entries pending until stale dispatch rejection, so eager removal would change behavior and must not be hidden in extraction.

Only this append and the uncommitted API-review document are written; no root commit, product implementation, push, real hardware or other repository write occurred.


### J3 implemented shape — local review object (2026-11-17)

Supervisor approved implementation with fixed common route dimensions plus Extra, separate caller epochs, first-match binding lookup, true ordered resource ownership, old queue-removal timing and mandatory native final safety. Decisions are recorded in `docs/j3-reducer-proposal.md`; actual API/new-device requirements are in `docs/context-runtime.md`.

Local commit `c6c76c8ce31973c6891141e5d6144b68417bea7c` (`feat: add binding and connection value reducers`) builds on remote 655f443. Immediately before commit, status/fetch confirmed no remote advance; after commit working tree clean, main ahead one. **Not pushed yet, supervisor review pending.** B/C received the object for managed acquisition/shadow work only; a host may not push an unreachable lock.

Production changes: BindingContext first-match ordered immutable target-reference index; BindingContextState reports exact supplied context/entry changes without minting epochs; ContextScope exact comparison includes every source/context/endpoint field; ConnectionSnapshot fixes mandatory inputID/outputID/transportGeneration/isConnected and native Extra; ConnectionState computes route/status transitions and existing connection-generation fallback; ContextResourceIndex owns actual IDs/order and scope with upsert, explicit cancellation/drain and invalidation. Only references and IDs are stored, no business value store or action vocabulary. Three production files add 214 physical lines (92 binding, 55 inventory, 67 connection); original marker files only get accurate comments. Feedback runtime remains untouched marker.

B confirmed deleting its native scheduler order in favor of this index; C confirmed deleting pending/cache-validity ID ownership. Their payloads, original queue timing, unordered-facts sorting, physical observations and contact/mechanism/context/transaction final safety remain native. Actual deletions, independent old/candidate shadow, matrix and golden evidence belong to each host; K does not claim those have run.

### New tests, original coverage and full checks

New ContextRuntimeTests target has these 16 meaningful methods (all passed):

- `testBindingLookupPreservesFirstMatchAndSeparatesPhysicalFacetAndInputRole`
- `testBindingRejectsEmptyReferencesWithoutDefiningBusinessSemantics`
- `testBindingReplacementDoesNotConflateEpochMappingAndExplicitInvalidation`
- `testCallerTransportGenerationWinsWithoutInventingAnEpoch`
- `testEveryMandatoryRouteDimensionInvalidatesIndependently`
- `testEveryScopeIdentityFieldParticipatesInExactAdmission`
- `testExtraNativeIdentityRetainsNilVersusExplicitUnknown`
- `testFallbackGenerationWrapMatchesExistingUnsignedSemantics`
- `testNegativeRemovalRejectsWithoutMutation`
- `testOldQueuedScopeIsImmediatelyInadmissibleButRemovalTimingRemainsExplicit`
- `testResourceReplacementCancellationAndDrainOwnExactOrder`
- `testStaleResourcesAreRevokedWithoutReplayAndOptionalScopeIsNotInvented`
- `testStatusChangeAndRepeatedDisconnectedCallbackHaveDistinctInvalidation`
- `testUnchangedConnectedSnapshotPreservesGenerationAndDoesNothing`
- `testUnknownEndpointIdentityRemainsUnknownAndEmptyIdentityIsRejected`
- `testValueCopiesDoNotShareMutableResourceOrConnectionState`

Coverage includes every mandatory route component, native optional provenance nil vs unknown, route/status split and repeated disconnected callbacks, supplied generation and fallback wrap, unknown identity/no fill, duplicate first-match/facet/role separation, independent epoch/mapping changes, explicit equal-context removal, every exact scope field, ordered replacement/cancel/drain, negative count rejection without mutation, stale scope immediately rejected while visible queue removal remains explicit, optional unknown scope, zero replay and independent value copies.

Focused first command `swift test --build-path build/swiftpm --filter ContextRuntimeTests` ran 15 tests/zero failures, original `j3-focused-first.log`; then added the explicit stale-admission-versus-drain timing test before the final full run. Boundary-only first run passed 13 Swift files/5 targets (`j3-boundaries-first.log`). No meaningful product defect required a red/green fix during this implementation, and no red was fabricated.

Final command `build/schema-validation/bin/python -B scripts/check.py`: 53 boundary Python +24 original migrated Python =77 Python; original 30 Swift retained unchanged plus16 =46 Swift, zero failures/skips; both fixture validators pass 30scenarios/78steps, boundary13files/5targets; `FULL_CHECK_PASS elapsed_seconds=4.564`. Original `build/j-main-cont/k/j3-full-first.log`; exhaustive old/new method mapping and source line inventory `j3-test-and-scope-proof.json`. No old method moved, renamed, removed or assertion changed. README/decision docs were updated after this full run, product/test/manifest unchanged. `git diff --check` passed before commit.

Fixture SHA remains `546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384`. Minimal adapter still honestly reports3translations/0complete scenarios; J5 is not falsely marked complete. Linux/exact remote CI and host adoption remain pending; local macOS checks do not stand in for them.


### J3 supervisor review and push

Supervisor independently read all three core sources and16tests, confirmed fixed common route fields/Extra, first-match references, exact scope and actual ordered ownership without new authority/I/O/clock/device-safety policy, then explicitly approved push. K rechecked clean status and fetched (origin still655f443), normally pushed main to `c6c76c8ce31973c6891141e5d6144b68417bea7c`; no force/tag/Release. Afterwards HEAD=origin/main and clean. Exact CI [43903430796](https://github.com/NorthBoundWisdom/ControlSurfaceKit/actions/runs/43903430796) created2026-11-16T16:04:34Z is in progress at this append. Supervisor will independently record its final macOS/Linux conclusion and complete created-to-updated duration; host new locks remain blocked from push until that exact CI succeeds within300seconds. No J4 work started.


### J5 design review follow-up (2026-11-17; no product implementation)

Supervisor confirmed exact J3 CI43903430796 macOS/Linux success in61seconds. K then read production APIs at SP reachable12ba; active input-retention working-tree edits belong to another owner and are not treated as lockable APIs. No other repository was modified or tested.

Uncommitted review draft `ControlSurfaceKit/docs/j5-integration-proposal.md` gives every T01–T30 applicability/provider/implementation gap. It proposes an independent test-only IntegrationTests package reusing real SP contract sessions/quantization/Agent/registry/SDK and actual J3/J4 algorithms, with the sole business value owner behind an actual production BCRSurfaceDomain.SurfaceSession authority port (empty native assignments, mock/noIO). This avoids copying dynamic authorization, authority-denial/UI correction or undo into an ideal fixture engine; minimal adapter stays only packet/capability/device knowledge and imports no host/SP runtime. New test-only dependency/materialization/CI shape is explicitly pending supervisor decision, not silently allowed by this report. An independent stdin/stdout authority provider is an alternative if direct test linking is rejected.

Planning classification is16 complete applicable scenarios plus applicable journal step inT25 (17rows/35operations),13whole physical-NA scenarios and one motor-only stepNA inT25. This is not a passing test result or a completion claim. Relative protocol mode, absent native context/style and all physical applicability decisions require supervisor approval. T21 is motor-specific physicalNA, but a supplementary real production nonmotor undo/revocation test is required to expose the general platform gap honestly. All original scenario rows/expectations/hash stay untouched; no missing runtime is classified physicalNA. Proposed evidence/negative controls and cost estimates are labeled explicitly in the draft. `build/j-main-cont/k/j5-proposal-scope.json` verifies30ordered unique scenario table rows and records design-only scope. No new commit, package/lock/CI/source change, J4 work or hardware occurred.


### J5 selected independent authority process — design refinement only

Supervisor accepted composition in principle and selected a separate authority bridge process, avoiding a host-lock/current-Kit dependency cycle. New uncommitted `docs/j5-authority-bridge-design.md` specifies two independent SwiftPM graphs/build paths, bounded private JSON-lines protocol/limits/operations, public production authority calls, noIO assertions, managed external acquisition, actual SDK/action response-loss experiment, negative controls and separate measurements. The earlier proposal now points to this selected process design and no longer recommends the superseded direct main-test→host SwiftPM dependency.

Static review of reachable BCR36692f1422b0c3952f9048847a0bafd65421bc72 found public BCRSurfaceDomain library and sufficient public constructors/configureParameterWrites/setAuthorizedParameter(s)/parameterAuthority/parameterSnapshot/history APIs. Its original locks are SP12ba and Kit655; active BCR J3 working-tree edits were not compiled, changed or treated as a reachable dependency. Main Integration will compile the current under-test Kit separately; the bridge's original older Kit is explicitly registered and cannot stand in for the tested J3/J4 device path. No new public host API/product appears necessary, but this remains static inspection, not a compile claim.

Bridge keeps sole production canonical state, empty native assignments, fixedmock source, hardwareobserve policy/lifecycle feedback false, disconnected noIO SurfaceDevice, injected clock/generation, forbidden sleep/persistence; dedicated live output-callback counter avoids inferring zero from an evictable monitor buffer. It exports no fake history/auth/value engine. Main real SP RemoteRegistry/AgentPlugin executes T24 once, actual Python Client.rpc loses its committed response and reconciles real state/journal; bridge does not fabricate action counts.

Formal J5 implementation/locks/CI still await J4 API execution authorization. Only uncommitted design docs and this append changed; no new package, product/test code, dependency acquisition/build, host/SP write, hardware or commit occurred.


### J3 first concentrated revision — role-independent configuration lookup (2026-11-17)

Supervisor found a shape defect at host integration: a native control-level assignment query does not depend on event InputKind, so representing all its assignments as.absolute was semantically false even when described as a lookup discriminator. K made the requested additive API change, with no J4/J5 implementation.

Local review commit `545ba46c3cb5298663c3dd12e53604a5a68da7a0` (`feat: add role-independent control binding lookup`) adds public ControlBinding(elementID,facetID,targetReferenceID), separate BindingContext.controlEntries and targetForControl, plus control-only and combined initializers. The existing role-specific initializer and ContextBinding/target APIs retain their semantics. Both indexes use the same pure first-match helper, retain original ordered entries independently and never fall back to the other. Unsupported input roles therefore remain unsupported. BindingContextTransition.bindingsChanged includes changes/reordering/removal of either entry collection; no epoch is synthesized.

Exactly four paths were committed: binding source, new ControlBindingTests file and two J3 integration/decision docs. The two untracked J5 design drafts remain untracked and were not included. `git fetch origin` before work and again before commit confirmed origin stillc6c76c8; no external changes were overwritten. This commit is local only, pending supervisor review/push.

New6 methods (no old method moved/renamed/removed or assertion edited):

- `testControlAndRoleLookupsHaveIndependentFirstMatchesAndNoFallback`
- `testControlBindingRejectsEachEmptyIdentifier`
- `testControlEntryChangesParticipateInBindingTransitionWithoutMintingContext`
- `testControlFacetAndPhysicalIdentityRemainIndependent`
- `testControlFirstMatchRetainsOrderAndChangesWhenEntriesAreReordered`
- `testControlLookupDoesNotInventOrRequireAnInputRole`

The old16 J3 test source is byte-identical to c6c76c8; all46 previous Swift methods remain passing. Meaningful new cases cover no fabricated event capability, role-neutral queries, missing physical/facet identity, independent facets, duplicate first-match/reordering, independence from role-specific lookup/no fallback, transition changes/removal and rejection of each empty ID. This repairs an API-shape gap, not a claimed previously failing production unit test; no red was fabricated.

Final actual full command `build/schema-validation/bin/python -B scripts/check.py`:77Python(53boundary+24migrated),52Swift(previous46+new6),0failures/skips, `FULL_CHECK_PASS elapsed_seconds=6.597`. Both validators retain30scenarios/78steps and fixture SHA546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384. Original `build/j-main-cont/k/j3-control-binding-full.log`; complete original/new-method and scope proof `j3-control-binding-proof.json`. Source/tests were unchanged after this full run; only integration/decision prose was updated before commit. `git diff --check`passed. B owner received exact new local object and API for its affected projection/query adoption. Host raw/full shadow/golden evidence remains host-owned; no claim those ran here. Linux/exact remote CI remains pending because no push authorized yet.


### J3 first concentrated revision — supervisor acceptance and push

Supervisor read the complete545ba46 binding diff and6new tests, accepted independent role/control lookup without fallback/false InputKind, common pure first-match helper, state entry-change reporting and old API/default-empty behavior, then explicitly approved normal push. K status/fetch confirmed origin stillc6c76c8 and pushed main to `545ba46c3cb5298663c3dd12e53604a5a68da7a0`; HEAD=origin/main afterwards. Tracked worktree is clean; only the two approved-to-draft J5 documents remain untracked and uncommitted. No force/tag/Release or J4/J5 product work.

Exact CI [43913657635](https://github.com/NorthBoundWisdom/ControlSurfaceKit/actions/runs/43913657635), created2026-11-16T17:00:12Z, is in_progress at this append; original state `build/j-main-cont/k/j3-control-binding-ci-in-progress.json`. Supervisor will record final macOS/Linux result and whole created-to-updated duration≤300seconds before either host pushes its final545Kit lock. B adopts control-level lookup; C keeps existing role-specific semantics and upgrades the common pin with final cut verification.


### J5 authority infrastructure prototype — real public API smoke (2026-11-17; uncommitted)

Supervisor authorized only a bounded test-infrastructure prototype before J4, not the final J5 scene suite or a half-block commit. K created independent untracked `ControlSurfaceKit/IntegrationAuthority/` (package/executable, lock/manager, bridge and smoke/boundary scripts). Production root Package/Sources/Tests/CI are unchanged; two J5 design drafts remain untracked. No host/SP source, product, API, dependency lock or production manager was modified.

#### Actual acquisition and original structural failure

Manager materialized committed BCR `36692f1422b0c3952f9048847a0bafd65421bc72` into the prototype's owned build/seed/BCR2000Dev, using the developer repo only for Git object acquisition. Its **original** committed ensure scripts independently materialized SP `12ba0edbc1f2c46eea5311f9b8f982d563c55b75` and Kit `655f443abb2a3977e6c30deb1fe6d20a97d47191`. All three origins are the expected NorthBoundWisdom HTTPS remotes and all tracked/untracked source statuses are clean. The source host has only its two original owned child seeds and regular manager locks as ignored artifacts. Current under-test parent Kit remains `545ba46c3cb5298663c3dd12e53604a5a68da7a0`; it is **not** linked into the authority process, and older bridge Kit655 is not reported as current device-pipeline code. The future main Integration graph will compile the current parent Kit independently.

First actual build `BCR_PORTABLE_BUILD=1 swift build --product AuthorityBridge --build-path build/swiftpm` failed in the manifest before Swift compilation: the unchanged vendored pure-library manager rejected the host source's required nested managed dependencies as ignored dirty artifacts. Original `build/j-main-cont/k/j5-authority-first-build.log` is retained. K stopped and reported the structural cause; did not delete caches, alter host source/locks or compile a dirty developer clone.

Supervisor explicitly approved a test-only finite nested-owned-artifact boundary. The unchanged290-line original manager remains as a reference; separate authority_source_manager.py derives from it and accepts only the **declared original** SP/Kit child seeds/regular locks after their original verify scripts succeed. Exact remotes/fullSHAs/markers are checked; ancestors and seed directory entries are enumerated without symlink escape; all other ignored/tracked/untracked source changes and any source-host compiler output are rejected. Bridge scratch stays outside sourceHost. This exception is not installed into any production manager.

Actual boundary command `python3 -B tests/managed_source_boundaries.py --evidence ../../build/j-main-cont/k/j5-authority-prototype` passes2positive checks (legal nested seeds; restored exact source) and7negative checks (unknown ignored build file, extra seed, child untracked dirt, child wrong revision, child wrong origin, child lock symlink, managed source-root symlink). Every negative is an actual controlled mutation of the prototype's owned cache and was restored in finally; no developer checkout was mutated. Raw commands/stdout/stderr/results are in `j5-authority-prototype/managed-source-boundaries.json`, final command output `j5-authority-managed-boundaries-final.log`. Wrong revision uses an isolated temporary unreachable Git object and restores the detached HEAD, without reset/clean or remote-history rewriting.

#### Actual build and authority behavior

Second build under the approved manager boundary completed in6.58seconds (`j5-authority-second-build.log`). Existing public BCRSurfaceDomain library/initializers suffice; no new host API/import product was needed. Actual compiled-module artifacts are only BCRFoundation, BCRSurfaceDomain, SimulationContracts, SurfaceDeviceContracts and SurfacePluginContracts plus the AuthorityBridge executable. No CoreMIDI driver, GUI or HTTP/network-provider product is linked. This is local macOS prototype evidence, not Linux or full CI certification.

The288-line bridge owns no independent current-value map or history implementation. Its only business-value owner is the production SurfaceSession engine. It uses actual configureParameterWrites, authorized writes, external authority callback/correction, canonical snapshot and undo/redo. Empty assignments/pages, fixedmock source, hardwareobserve/lifecycle-feedback false, disconnected rejecting SurfaceDevice, manual injected time/generation, and forbidden sleep/persistence closures prevent device I/O. Actual dedicated output callbacks and hardware attempts accumulate across instance destruction; snapshots and finish assert their zero totals, avoiding inference from an evictable monitor buffer. Injected authority reply data is an external fixture response, not a second value store.

Actual smoke command `python3 -B tests/smoke.py --bridge build/swiftpm/debug/AuthorityBridge --evidence ../../build/j-main-cont/k/j5-authority-prototype` passes28request/response frames in0.3155078329727985seconds (actual outer monotonic measurement, not fixture time): create0→authorized100; remote denied write keeps100; history identity revoked makes real undo denied and keeps100/history available; regrant permits actual undo0/redo100; external callback rejects proposal100 and actual production path corrects to10 with authority_rejected/authority_denied; clearing callback then commits20; second isolated instance changes7→9 without altering first20; forbidden/unknown-field requests reject without mutation; destroy then snapshot rejects without recreating state; final liveinstances0 and cumulative hardware_send_attempts/monitor_output_calls/forbidden_callbacks all0. Three separate real framing negative controls (65537-byte line, incomplete frame and duplicate requestID) exit1 with expected bounded fatal errors.

Original requests.jsonl/responses.jsonl/stderr and each negative stdout/stderr remain in `j5-authority-prototype/`; summary.json and j5-authority-smoke-first.log record checks. **Shared scenarios executed=0**: this smoke is not the planned17rows/35steps, is not J5 completion, and does not replace J3/J4 device-runtime evidence or real SDK T24 which will be implemented in the main integration process. There was no runtime parameter/authorization/history defect fixed to claim a fabricated red/green; the genuine first structural manager/build failure and corrected boundary are preserved.

#### Prototype identity and size

`j5-authority-prototype/identity-and-source-ledger.json` records exact main/bridge source identities, clean source statuses and original locks, Swift toolchain, build command, compiled modules, executable SHA256 and per-file source hashes/physical lines. Initial inventory before final README notes: bridge288lines; authority manager356, unchanged vendor290, manager entry20 and lock5; smoke114 and boundary script103; Package26 and README24. These are test infrastructure, not minimal-device knowledge or runtime-extraction savings. Final prose adjustments do not alter tested bridge/manager/test code. Full J5/CI implementation remains subject to J4 authorization, and this prototype is intentionally **not committed or pushed**.


### J5 main integration J3 checkpoint —3complete original scenarios (2026-11-17; uncommitted prototype)

Supervisor authorized an independent main test package and a narrow J3 checkpoint while B/C finish J3, explicitly not the full J5 report. K added untracked `ControlSurfaceKit/IntegrationTests/` with current parent Kit545 as the under-test source and its own clean managed SurfacePlugins `5ffbac79699505a76298172e8e6f28f7de3df88b`. The authority process remains a separate graph B366/SP12ba/Kit655 and was not invoked or linked for these parameter-free checkpoint operations. No source lock was changed to force graph convergence. The five production targets/root manifest/CI remain byte unchanged.

A new34-physical-line MinimalDeviceAdapter is its own target and imports only SurfaceDeviceContracts. It supplies exactly one knob, one momentary button and one brightness lamp, their packet addresses, capabilities and stateless codec. It imports no SP/host/Conformance/Foundation I/O and cannot access expected assertions. The old J2 minimal adapter and its original3translation/0scene evidence were not changed or relabeled.

The executable uses actual current Kit BindingContext/ConnectionState/ContextScope/ContextResourceIndex plus actual SP hardware sessions and real Agent/RemoteRegistry bootstrap. Its execute signature receives operation+arguments+injected time, not assertions. Original AssertionEvaluator sees expect only after execution. Preparing a display uses the existing immutable J2 descriptor and actual scoped ID ownership; route replacement really cancels the ID/payload and invalidates the old scope. A flush with surviving work explicitly errors requiresJ4Dispatch: no permit/accepted=true/receipt substitute is invented before J4. In these three passing scenarios no positive dispatch occurs, and actual output arrays stay empty. T28 decoder rejects unknown/read-only addresses without fabricating a supported DeviceInputEvent or action; binding inventory and actual registry events supply the original metrics. T30 captures origins remoteVirtual thenphysicalUSB with actual deviceIDnull; qualification evidence is explicitly absent for this hypothetical offline device and cannot be created by endpoint attachment. These are software tests, not physical qualification.

#### Actual commands and retained intermediate failures

Source ensure command `INTEGRATION_SURFACE_PLUGINS_SOURCE=<current SP developer acquisition source> python3 -B configs/surface_plugins_dependency.py ensure` materialized exact5ff into an owned clean seed; only Git committed objects are acquired, never dirty development files. Final verify passed with status including ignored entirely empty.

First `swift build --product CheckpointRunner --build-path build/swiftpm` actually failed on the wrapper's wrong Swift argument order (feedbackKinds must precede mapping), retained `build/j-main-cont/k/j5-main-checkpoint-first-build.log`. Second build succeeded1.11seconds (`j5-main-checkpoint-second-build.log`) but first actual run then raised invalid_profile: the test composition incorrectly advertised remote accepts_input=true in a hardware profile. The actual production SP validator correctly rejected it; original `j5-j3-checkpoint/positive-first-invalid-profile.log` is retained with original failure exit133. K corrected all hardware remote accepts_input declarations tofalse, distinct from adapter physical packet capabilities, and made wrapper error reporting exit cleanly rather than top-level Swift fatal. No SP/library/fixture/expectation was altered or weakened. Third actual build succeeded0.81seconds (`j5-main-checkpoint-third-build.log`). These are real infrastructure errors, not claimed product regressions or tests made green by retry.

Final actual command `python3 -B tests/checkpoint.py --runner build/swiftpm/debug/CheckpointRunner --fixture ../fixtures/controller-regression-v1.json --evidence ../../build/j-main-cont/k/j5-j3-checkpoint/final` ran the unchanged original T12/T28/T30 completely: **3pass/0fail,7operations,9original assertions,0skip/0NA**. Fixture SHA remains546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384. The original30row fixture is not edited; other27scenarios are not emitted as fake skip/NA. This checkpoint is explicitly not the final17applicable-row/35operation result.

Two real negative controls run the same executable and original expectations: wrong_route supplies an unchanged transport generation, leaving real pending work and old scope; T12 exits1 and original route_generation/old_authorization_valid assertions fail (positive-dispatch path also reports requiresJ4Dispatch). wrong_binding inserts a real enable target into the actual shared binding index; both original T28 enable_binding_count assertions fail and process exits1. Neither failure is an expected-pass row; raw outputs retain statusfail and exact failed assertions.

All three command argv/exit/duration records and scenario statuses are in `j5-j3-checkpoint/final/summary.json`; none.json, wrong_route.json and wrong_binding.json contain complete7step before/after metrics, original operation order, exact pending/revoked IDs, provenance/unknown identity, actual control sequence and no sent effects, alongside original stdout/stderr. `final-ledger.log` records aggregate counters. No old J2 or original checkpoint failure log was overwritten.

#### Graph and current limits

`j5-j3-checkpoint/final/identity-and-source-ledger.json` records Kit545 Git source blobs, clean SP5ff remote/SHA/status, separately identified old authority graph, exact executable hash, actual compiled main modules and per-file hashes/line counts. Main compiled artifacts include actual Kit binding/connection/contracts/Conformance and its still-marker feedback dependency, SP control/contracts/Agent/remote registry, and MinimalDeviceAdapter; **no BCR module is linked into this main process**. Compiling the feedback marker is not J4 adoption. Checkpoint source inventory totals768physical lines including independent unchanged vendor manager290; adapter device knowledge is34lines, distinct from generic composition/configs/test driver. No Linux/fullCI result is claimed.

Root Sources/Tests/Package.swift/.github remain identical to545; tracked tree clean. Only untracked IntegrationAuthority, IntegrationTests and the two J5 design drafts exist. No prototype commit/push, real device/virtual MIDI connection or J4 implementation occurred. Next priority remains J4 shape after both J3 host cuts; this infrastructure then expands to the complete applicable scene set using actual authority and J4 logic.


### J4 read-only native plan/dispatch/receipt inventory (2026-11-17)

While C's final J3 cut/CI remains pending, supervisor authorized read-only preparation only. K wrote uncommitted `ControlSurfaceKit/docs/j4-native-inventory.md`; no new product types, implementation, lock/CI or J5 changes. B evidence is exact pushed `ffd2d40c684d7375bff5b44043322b792ad4b063`; C line/behavior evidence is exact pushed `a5324f73f908146bb7b1a4310d4d8385e22488c7`. Current C pending index/cut substitutions were read only as unshipped references. `build/j-main-cont/k/j4-readonly/source-manifest.json` records16 immutable Git-object snapshots (B6/C10), SHA256/line counts and source/evidence paths; guessed missing-file names remain only in the initial manifest, with final manifest listing actual paths. No tests/builds/CI or devices were run for this read-only task.

Inventory tables identify B's native immutable message/origin/timing and synchronous batch; real current-scope noteFeedbackSent after actual send, failure/error/cooldown ownership, private per-request receipt before monitor/UI callbacks, narrow overlay undo and current canonical mutation. withBatch's intentional clear-to-nil (not parent cause restoration), FIFO/coalescing/token bucket and failed-batch requeue are preserved as actual behavior. B presentation/lastOutput writes and mock-generation echo compatibility are separately identified; not every field named output is an actual send receipt. Final native CoreMIDI generation pin remains outside Kit.

C's lastSentButtons/Rings/Styles and lastMotorCommands are generated-plan dedup/currentness updated before transport, not success/observation evidence. Actual transport success is sendPinned return followed by captured-old-scope sent record, then a fresh post-record scope check; observation/receipt cutoff logic preserves newer same-route input. Pre-attempt errors produce no transmission evidence, while current-scope failed attempts invalidate native caches/intents and never auto-retry. Ring/style/local-redraw restoration order and sorted motor facts/release-driven dispatch remain native. Full captured provenance is distinct from semantic scope (C does not compare cosmetic origin/name); a core full-evidence equality gate would wrongly add invalidations. The display-only headless service's typed vocabulary and all-messages-accepted journal commit are inventoried separately from the console callback loop.

Supervisor confirmed two directions during this inventory: keep generation-time planned dedup unchanged and hook shared success accounting only at real receipt; and never globally turn C allowsMechanisms into arbitrary management permission. A concrete existing local explicit context command can receive exactly its management+mechanism union only after its current actor/mode/layer/global-touch/mechanism gates, through a plan-specific nonoptional native proof. Remote/other management paths get no new permission; no defaulttrue or disableable device safety policy may enter Core.

Seven formal shape questions are recorded: separate immutable effect/semantic identity/full evidence; explicit native proof bound to this plan/scope/directions; source versus actor/cause; attempted receipt versus preflight decision; native per-request/reentrant linearization/cutoff preservation; no new UUID/clock/counter calls just for plan IDs; and explicit dependency decision because FeedbackPlanning's existing direct edge is ConnectionState while effect/direction/scope types live in earlier Contracts/Binding targets. Any earlier-only direct edge addition requires supervisor approval and boundary-checker/negative-fixture updates, not a transitive-import workaround. Formal shape and implementation remain blocked only by the planned J3 sequence gate and subsequent review, not abandoned. Root production files remain unchanged; prototypes/checkpoint original logs remain preserved and uncommitted.


### J5 platform/authority/action checkpoint extension (2026-11-17; uncommitted)

Supervisor authorized further test-only composition while C's J3 whole-CI budget is being repaired. Main Integration now has separate PlatformRuntime caller-service and PlatformCheckpointRunner targets; production Kit five targets/root manifest/CI remain unchanged. Main graph still uses current Kit545 and clean managed SP5ff; authority remains an independent process compiled from B366/SP12ba/Kit655. No source lock convergence, native device output, hidden J4 acceptance or ideal parameter/history/authorization engine was added.

PlatformRuntime composes real SP immutable ParameterDefinition.clamp, SurfaceControlSession, AgentPlugin/AgentRemoteBinding/RemoteRegistry with actual Core control-level lookup and the existing AuthorityBridge protocol. Current business values remain only in the production SurfaceSession engine in the bridge; rendering queries its canonical snapshot and actual error. Parent definitions are immutable metadata; copied replies are evidence, not a second mutable value authority. Active instance/source are selected from the original step's routed instance and setup, not SceneID. Physical decoder remains the original34-line pure adapter at this stage.

#### Genuine infrastructure failures and corrections preserved

First PlatformCheckpointRunner build succeeded2.30seconds; a transparent-JSON artifact change rebuilt0.76seconds (logs j5-platform-first-build.log/j5-platform-final-build.log). First invocation used an unresolved relative executable path and failed before starting AuthorityBridge; raw `j5-platform-checkpoint/first/positive.log` remains. Launches thereafter use resolved absolute paths.

The next actual interactive run exposed a real prototype framing defect hidden by the earlier one-shot subprocess.communicate smoke: FileHandle.read(upToCount:4096) waited for fill/EOF while peer waited for its response. Only the owned runner/authority/helper processes were terminated. The original empty blocked log/source snapshot and a frozen old AuthorityBridge binary+source were preserved under `j5-platform-checkpoint/second/` and `j5-authority-prototype/AuthorityBridge-before-streaming-fix{,.swift}`. Its binary SHA matches the original prototype identity ledger, preserving the original evidence. This was not a native host/SDK defect or a network readiness excuse.

Both private test process readers now use fixed≤4096-byte POSIX reads, with EINTR handling, finite frame/count bounds and EOF validation. Darwin/Glibc imports are limited to test-only pipe-I/O processes; production Core remains Foundation-only. A new **same-test real red/green** command `tests/interactive_framing.py` keeps stdin open for each short request: old frozen binary exits1 with short_frame_blocked_waiting_for_fill_or_EOF; new binary passes3interactive frames without padding/EOF. `j5-platform-checkpoint/framing-red{.log,/}` and framing-green equivalents preserve outputs. Bridge rebuild1.51seconds and main rebuild0.94seconds are in j5-platform-authority-streaming-build.log/j5-platform-streaming-build.log. Deadlines/SDK retry policy/fixture assertions were not relaxed.

A third actual stage run then failed with missingObservation(instance:simulation,result_certain): the original T24 step routes to the explicit simulation instance, while the wrapper had incorrectly picked first/primary hardware. Raw third/positive.log remains. Runtime now selects the real requested setup instance/source and constructs the corresponding actual SP session; it does not classify source by SceneID. Corrective build0.87seconds in j5-platform-source-selection-build.log; fourth/positive.log then genuinely passed the stage. This source-routing correction did not modify a library or fixture.

#### Actual final stage and negative evidence

Final command `python3 -B tests/platform_checkpoint.py --runner build/swiftpm/debug/PlatformCheckpointRunner --fixture ../fixtures/controller-regression-v1.json --bridge ../IntegrationAuthority/build/swiftpm/debug/AuthorityBridge --helper tests/action_transport.py --sdk-root build/seed/SurfacePlugins/clients/python --evidence ../../build/j-main-cont/k/j5-platform-checkpoint/final` runs5independent variants. The positive variant passes **two complete original scenarios T24/T27**, plus exactly T25 overflow_journal's first operation explicitly marked partial with original step1 unexecuted. Total4original operations/6original assertions, no fake NA/skip rows. Nonmotor undo revocation auxiliary also passes actual capture100→deny undo/value100/history retained→regrant→actual undo0/canRedo. It does not label motor-specific T21 as tested.

T24 uses actual unmodified Python SDK Client.rpc through one literal-loopback server with no reverse DNS. The helper forwards the real tools/call to actual main SP Registry/Agent; only after its real successful result is committed does it drop exactly the first reply. Actual client error is transport_unknown, upstream IDs[1], actual committed action journal has1event and automatic retry attempts0. No trusted hardware input is synthesized from this remote plugin action. Reconciliation reads the real registry journal.

T27 installs the fixture's external callback reply using the bridge protocol, submits SP-canonical100 through the real production authority, receives authority_rejected/authority_denied and queries the actual corrected10plus error for rendering. It never reads expect to set the value. T25 emits17real decoded raw knob reports at the injected batch time into actual capacity16SurfaceControlSession, then a real cursor0read throws event_gap; no fake gap flag or duplicated journal algorithm. The motor-continuity operation is explicitly outside this checkpoint, not declared passed/NA.

Four actual negative variants all exit1 against original assertions: retry_lost_action sends a real second SDK call/upstream ID2 and commits a second Agent action, failing action_fire1_count and automatic_action_replay_count; drop_authority_error drops only the real rendering error and fails authority_error_visible; wrong_render corrupts only projection(actual+1) and fails rendered_value while the sole canonical store stays10; truncate_journal writes16instead of17actual events so the real journal has no gap and original journal_gap fails. Each run still executes the same real nonmotor history auxiliary and ends with21actual authority protocol commands, liveinstances0 and cumulative hardware/monitor/forbidden-callback counters0.

Original raw per-run result.json, stdout/stderr and authority-port-ledger.json are in `build/j-main-cont/k/j5-platform-checkpoint/final/{none,retry_lost_action,drop_authority_error,wrong_render,truncate_journal}/`; summary.json records complete/partial distinctions, commands, exits, concrete failures and durations0.232963/0.245069/0.245805/0.247162/0.249199seconds (raw precision preserved). Existing original3scene/7step checkpoint files were not overwritten; their adapter/runner source bytes were mechanically confirmed unchanged. This stage does not combine them into a17row/35step claim. Supervisor independently read source and parsed all5runs; its proof is supervision/k-j5-platform-checkpoint-personal-proof.json.

Because the authority pipe reader legitimately changed, the prior28frame/3malformed-frame smoke was run once against the new binary into a **new** authority-regression evidence directory: all checks pass,0.011098042014054954seconds. Earlier prototype logs/binary identity remain preserved; no unnecessary repeated host suites or rerun-to-green occurred.

#### Exact source and size limits

Final identity-and-source-ledger.json records clean main SP5ff and separate bridge B366/SP12ba/Kit655 origins/SHAs/statuses, current Kit545/no production diff, current executable hashes, actual module list (main has no BCR module), original-byte preservation and per-file source hashes/lines. Current adapter remains34lines; new caller runtime214, private ProcessPort104, platform runner95, SDK transport helper92 and platform test driver90. Bridge is303lines after the streaming fix; interactive framing test48. Both infrastructure projects together total2716physical lines including their managers, docs, old checkpoint and test code; this is not adapter knowledge, extracted-product reuse or a production size claim. No Linux or new CI result is claimed. All prototypes/designs remain untracked/uncommitted, and final J5 applicable inventory is still pending J4.

### J4 formal proposal refinement (design only)

Supervisor approved earlier direct dependencies for FeedbackPlanning and the exact per-plan grantedDirections==requiredDirections union, rejecting surplus too. `docs/j4-api-proposal.md` proposes immutable generic Payload/Origin/Scope/Reference plus mandatory full CapturedEvidence, explicit authorization/native-safety/freshness proof, preflight distinct from actual attempted result, and successfulSend distinct from current-canonical eligibility. J2 trace metadata stays at original record points to avoid new clock/UUID/ID-factory calls. Full native evidence includes names/qualification/optional object presence and legacy nil-vs-unknown; it is not erased by the semanticScope equality that intentionally ignores cosmetic data. Separate negatives must prove changed-plan full evidence mismatches an old proof while unchanged semantic scope remains valid and fresh matching plan/proof can still pass. Product implementation is still gated on C's final J3CI budget.

The proposal now includes **executable** scheduler shadow: actual input hooks and native outputs stored separately, independent test-only candidate runs from empty state with inputfile-only access, per-step queue/payload/order/rate/dedup/receipt comparison, actual native plan-specific gate for candidate-owned proposals, no copying native pending/output state or reseeding after divergence, unmatched outcomes retained as alignment differences, and explicit real negative controls. Scheduling is shadow-only unless separately approved; plan/preflight/receipt are the intended product cut. No J4 product type has been implemented.


### J5 authority/parser/clock checkpoint stage and evidence strengthening (2026-11-17)

Supervisor authorized more genuinely non-J4 platform tests while C's J3 budget lane is repaired. K added ControlCheckpointRunner using the same actual providers and independently executed full original T18/T23/T26:3pass,6operations/6original assertions,0skip/NA. First build1.32seconds passed (j5-control-checkpoint-first-build.log) and first/positive.log is retained. The4variant wrapper `tests/control_checkpoint.py` verifies actual provider facts and original assertions; initial final/ results are preserved rather than overwritten by later evidence strengthening.

T18 maps the fixture's display withdrawal to real value-write+display withdrawal, exactly as both existing host executors do; this is not a general rule granting business rights from a motor bit. Real local/remote SurfaceSession writes both returndenied and preserve canonicalp1=0. There is no success receipt: the device transmission-evidence inventory remains empty, and any accepted software write/requested positive feedback explicitly raises requiresJ4Dispatch until shared J4 exists. The negative bypass_remote_permission actually grants onlyremote value-write incorrectly, production owner changes top1=64, equality of the two real authorization results fails and the unresolved positive-write path also reports requiresJ4Dispatch. No manually chosen output counter substitutes for an accepted transport.

T26 exercises a separate unmapped real SP Agent deadline witness and actual SurfaceControlSession snapshot validation at injected monotonic0.1/0.2; wall jump values are not supplied to policy. The negative use_wall_clock feeds actual wall values, causing real plugin invalid-time behavior and failure of original monotonic_policy_preserved. The witness is a test diagnostic component, not another mapped device action or parameter owner. Native time/error facts are emitted; no fake policy reducer or Date.now was introduced.

#### T23 isolated parser positive and real approval gate

The original successful fixture rejection initially proved closed parsing and zero actual actions, while manual_authority_granted was inferred only from recorded call-origin attribution. Supervisor correctly identified that as insufficient evidence of actual permission. K changed that metric to an actual production approval event, retaining origins separately as trace. Old raw results and source/binary snapshots remain preserved and are not retroactively relabeled.

First strengthening uses one actual forged argument dictionary. Removing onlyorigin preserves the canonical bytes of every other field, actual SurfaceControlTools.parse succeeds as.input, then hardware validateInput rejects originalpermission_denied. The same dictionary withorigin is rejected by actual parserinvalid_argument. Auxiliary real action-journal count before/after remains0; no recordInput or action occurs. Both canonical dictionaries, per-field equality and native phase results are recorded in spoof_parser_auxiliary. Supervisor independently parsed and accepted these facts; proof supervision/k-j5-control-checkpoint-personal-proof.json. Build1.10seconds and parser-positive-final/4runs are retained separately.

Second strengthening creates an actual SP AgentPlugin with.localOrigins, drives it through real start/invoke/advance towaitingApproval at explicitly labeled diagnostic clock10, then installs it into a separate real RemoteRegistry. Ordinary AgentRemoteBinding remote primary returns production RemoteFailure codepermissionDenied and remainswaitingApproval/journal0. A copied real registry's true localhardware invoke succeeds torunning/statusagent.mock.approved and journal1. Both isolated controls leave the original untrusted witness unchanged; diagnostic clock10+fixtureTime is explicitly separated from the fixture operation time and never claimed as physical event time.

The forged request is stopped before reaching that original witness; its real state/journal/events remain waiting/0/empty. The metric now derives from **actual agent.mock.approved events returned by that production approval gate**, not from source.hardware or a call label. The accept_spoof negative deliberately ignores the refusal, invokes the actual original waiting witness withhardware origin and receives a real approved event/state transition, then invokes the business action: original manual_authority_granted and action_fire1_count assertions both fail. No replacement manual-authority dictionary or ideal state machine was added. Other negative variants retain the valid parser/approval auxiliaries and fail only their intended original predicates.

Latest actual command `python3 -B tests/control_checkpoint.py --runner build/swiftpm/debug/ControlCheckpointRunner --fixture ../fixtures/controller-regression-v1.json --bridge ../IntegrationAuthority/build/swiftpm/debug/AuthorityBridge --helper tests/action_transport.py --sdk-root build/seed/SurfacePlugins/clients/python --evidence ../../build/j-main-cont/k/j5-control-checkpoint/approval-evidence-final` passes positive3scenes and proves3real negative failures. Source build0.91seconds (j5-control-checkpoint-agent-approval-build.log);4run durations0.4117219999898225/0.09923145803622901/0.10060566599713638/0.10119049996137619seconds. Full raw authority commands, actual provider gate/state/journal facts, original failures and stdout/stderr are preserved. Identity-and-source-ledger records current Kit545/SP5ff versus bridgeB366/SP12ba/Kit655, actual executable hash and per-file source hashes/lines. Both managed graphs verify clean under their already approved scopes. No Linux/new CI result is claimed.

Because shared PlatformRuntime changed, the earlier T24/T27+T25partial5run regression was legitimately run once into the new `j5-control-checkpoint/platform-regression/` root; all old positives/4negativefailures and real undo aux remain correct. Original prior stage evidence/binary/source snapshots were not overwritten. The original3scene runner and minimal adapter source still remain unchanged at this stage; adapter34lines. Current common runtime366lines includes actual pipe/service/clock/approval diagnostics, not new device knowledge; both test infrastructure packages total3075physical lines including manager copies/docs/tests. No product Core/lock/CI changes or prototype commit occurred.

### J5 applicability correction: physical-role I/O feature (design, not result)

Supervisor's direct original-fixture audit corrects the earlier K proposal's swapped T02/T03 feature reasoning. Whole-scenario physicalNA13 are **T03,T07,T08,T09,T10,T11,T13,T14,T16,T17,T19,T20,T21**. T03 requires independently addressed input/output of one physical control; a separate input-only knob and output-only lamp cannot claim it. T02 remains applicable: its actual explicit hardware-context tag and independent software-page behavior must be implemented, never markedNA just because today's simple codec lacks the field. Current complete/partial checkpoints do not claim T02 yet.

Original applicable17rows contain36steps; only T25's motor-continuity step is physicalNA, leaving35executably applicable steps. `build/j-main-cont/k/j5-applicability-corrected.json` records exact ordered rows, physical reasons and unchanged fixture SHA546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384. docs/j5-integration-proposal.md is corrected explicitly, without hiding the earlier feature mistake or changing requires_features/data. This planning count is not a17/35passing result; all still-unimplemented cases stay unexecuted, not fakeNA/skip.


### T23 approval evidence correction — actual production grant, not origin attribution

Supervisor required stronger manual-authority evidence beyond the initial call-origin list. Latest Runtime uses a separate **actual production RemoteRegistry/AgentRemoteBinding/AgentPlugin(.localOrigins)** witness prepared through real start/invoke/advance towaitingApproval. An isolated ordinary RemoteBinding call returns rawproductionpermissionDenied, unchangedwaiting state and journal0; an isolated hardware-origin control successfully transitions torunning/statusagent.mock.approved and journal1. Value-copy controls leave the original witness unchanged. Diagnostic policy time10+fixtureTime is explicitly recorded separately from fixture time, with no system clock read or timestamp masquerading as an original event.

For the actual forged input, closed parsing rejects before any original-witness call. Actual original witness remainswaiting/journal0/events[]; business actions also remain0. `manual_authority_granted` now derives solely from real approved events returned when that original witness's production gate is invoked, **not** from remoteDispatchOrigins or hardware connection source. Origins remain separate trace. The accept_spoof negative deliberately forwards the forged actor into the actual waiting witness, receives a true approved event/state transition and then invokes the business action, making both original authority/action assertions fail. There is no synthetic manual authority table. This is an SP business approval proof, not a physical actuator qualification or a substitute for console motor safety.

All4positive/negative variants were actually rerun into `j5-control-checkpoint/approval-evidence-final/` after build0.91seconds;3complete original scenarios/6operations/6assertions still pass positive,3original negative cases fail as intended. The before/after witness, isolated valid/invalid controls, actual event/error fields and journals are all in T23providerFacts. Earlier origin-only results and parser-only positive versions remain separate historical artifacts. Source366lines at this checkpoint and underlying fixture/SDK/gates unchanged. A final5variant regression of the prior T24/T27+T25partial stage after this shared-runtime revision is retained under `j5-control-checkpoint/approval-platform-regression/` (old2complete cases+partial/undo and4negative failures remain correct). The previous platform-regression run covered the earlier intermediate shared revision; this latest directory is the final approval-witness revision check, not a claim that an older binary verified later source.

### Minimal device codec/context preparation — auxiliary simulation evidence only

The previous34-line adapter/source and its original checkpoint binary were frozen before extending native knowledge. New pure adapter explicitly declares absolute/relative protocol modes for the **same** one knob/button/lamp roles, decodes separate raw position/delta packet forms and actual context-report/tagged-input frames. No SceneID, expected value, SP/host/Conformance import, timer or I/O enters either native-knowledge source. Context tags come only from decoded reports, never UI context; brightness is output-only and cannot turn into input. Knob has no display and lamp has no input, so same-physical-control independent-I/O is still absent as required for T03physicalNA. These are deliberately defined hypothetical protocol facts, not inferred X-Touch One addresses/mode/safety behavior.

A separate protocol/physical-evidence model holds only last reported position/context, not a business parameter store. It refuses absolute turning before any position report, saturates operator turn after raw127 to127, and20relative packets accumulate delta20while absolute observation staysnil. A real Core BindingContextState page change preserves reportedcontext2; an untagged subsequent input does not fabricate hardware context from the new software page. A real Core ConnectionState generation replacement invalidates both cached observations to nil, and subsequent absolute turn again refuses until a new report. No desired/sent value restores them and no output is sent.

Actual CodecBoundaryRunner first build failed because the second throwing expression in a guard lacked try; original j5-codec-boundary-first-build.log retained. Corrected build0.73seconds succeeded and `j5-codec-boundary/result.json`/run.log passed. Additional connection-invalidation coverage was then built and passed into separate connection-result.json/connection-run.log. These are **auxiliary codec/identity boundaries, source=simulation, original shared scenarios executed=0**, not newly passing T02/T04/T05. Their complete platform operations remain pending; no runtime gap is labeledNA. Existing T12/T28/T30 checkpoint was legitimately rebuilt/rerun once after the adapter changed, into j5-codec-boundary/j3-regression/:3pass7steps9assertions and2real negatives remain correct, original3scene evidence never overwritten.

Current measured device-knowledge sources are77lines adapter+32lines evidence model=109physical lines; independent auxiliary runner95lines. `j5-codec-boundary/identity-and-lines.json` records hashes/line counts/current Kit545 and unchanged fixture SHA. The historical34-line measurement remains valid only for its earlier source, preserved as MinimalDeviceAdapter-v1.swift with matching frozen binary/ledger. New knowledge counts are not disguised as generic infrastructure or product duplication savings. Product Core/rootPackage/CI still have no diff; all prototypes remain uncommitted. J4 is still waiting only for the supervisor's C whole-CI budget gate, with formal API/scheduler-shadow design already prepared.


## J4 feedback core — complete local API shape (2026-11-17; host adoption pending)

Supervisor formally released J4 after personally verifying C d51e195df00f5c5d61ee99fc09cc2034e01fada7 exactCI43972258892 all4jobs/overall success227seconds (B/SP/Kit predecessor gates also green). K rechecked status/fetched: tracked main=origin545ba46c3cb5298663c3dd12e53604a5a68da7a0; only explicitly preserved J5 prototypes/designs were untracked. No branch/worktree/stash/reset/real hardware or other repository write occurred.

Local review commit **766a6f2a04038757cd2bfb8b9842170b9621829d**, `feat: add immutable feedback preflight and receipt values`, is complete and independently buildable, **not pushed yet**. It contains exactly13product/test/J4-doc/checker paths, no IntegrationAuthority/IntegrationTests or J5 draft. Fetch immediately before commit confirmed origin still545; tracked tree clean afterwards, main ahead1. Root is reviewing this object before any push/lock adoption.

### Shared API and safety boundary

Three new production source files (57plan+82preflight+74receipt=213physical lines) implement immutable generic FeedbackPlan<Payload,Origin,Scope,Reference,CapturedEvidence>; explicit FeedbackProof; stage-only FeedbackAuthorizationCheck; full FeedbackPreflight; attempt/receipt/current-eligibility facts and pure nonempty batch summary. Current total Sources inventory is16files/1223physical lines, five targets. No rate scheduler, parameter definition/store/quantizer, business session, device name/address/count branch, I/O, clock/UUID/factory, callback, async/timer or global mutable state was added. IDs/metadata/payloads and native snapshots are caller-supplied Sendable values.

Full plan equality binds **every** payload/origin/source/semantic scope/reference/target/affected/classification/side-effect/delivery/common endpoint/full native evidence field. Reference need not be globally unique. Mandatory CapturedEvidence preserves richer native names/qualification/optional object presence and legacy nil-vs-unknown independently from common EndpointProvenance. Its full equality must not reuse a cosmetic-ignoring semantic Scope equality; complete raw shadow evidence remains required. No current UI/connection fills absent legacy metadata.

Supervisor additionally approved a pure stage authorization helper so native authorization denial can still early-return before a state-mutating final device filter and without extra clock calls. It returns only sufficient/rejected against caller-explicit stage requirements. The **full** validator internally reuses it but always demands the complete plan direction union, exact grant (both missing/surplus reject), full plan/scope/snapshot match and actual nativeSafety.passed. A mechanism-only early stage cannot supply management or replace the final gate. Every proof initializer requires explicit plan/snapshot/authorization/safety; no defaultpassed/optional safety or disable switch exists.

Receipt facts distinguish no attempt versus accepted/rejected actual native transport call. Only accepted means successfulSend. Current-canonical eligibility is a separate current semantic-scope query, recomputed at the native bookkeeping point. An old-scope accepted receipt stays success but cannot update the new owner; a failure may be current-scoped without being success. No receipt becomes an observation or returns a whole-state candidate. Existing B accepted hook/current-engine/monitor ordering and C record→scope/cutoff order remain host responsibilities at unchanged call points; no callback is moved into Core.

The supervisor clarified and docs/tests preserve three domains: old1.3 permanent simulation/GUI Mock lifecycle/reset virtual context operations stay byte-identical without a new local-confirmation gate, using specific existing simulation authorization and proof of actual Mock routing; hardware-mode consoles (including fake hardware tests) obtain full management+mechanism only for the existing particular local explicit action after all native gates; owned-virtual-rehearsal is a HARDWARE display-only service and cannot obtain Mock context/motor privileges merely because its endpoint is virtual. Core grants nothing from DeviceSource or endpoint origin. Scope/native facts must bind actual hardware mode/route so an old Mock proof invalidates during a switch. Final native pins remain.

Feedback target now explicitly depends on earlier Contracts/BindingContext/ConnectionState, as reviewed. The checker requires exactly that directed graph and still rejects external business packages/native imports/test-support/reverse/cycle edges. No transitive-import workaround or new production target. README/new-device/dependencies and docs/feedback-runtime.md describe actual API, phase placement, evidence/source distinctions and new-device requirements. J4 proposal/native inventory are included as the reviewed design/evidence; J5 paper/prototype drafts remain excluded.

### Exact tests and original coverage

Starting actual command `build/schema-validation/bin/python -B scripts/check.py`, original `j4-baseline-full.log`:77Python(53boundary+24migrated)+52Swift,0failures/skips,7.390seconds. No existing Swift test changed, moved, renamed or weakened. Existing Python test method/helper bodies are AST-source-segment identical; original negative corpus remains unchanged.

New21Swift methods (actual final passing log):

- `testAcceptedOldScopeRemainsSuccessButCannotBookkeepNewCanonicalState`
- `testBatchSummaryDoesNotTreatEmptyDeferredOrPartialAsAllAccepted`
- `testEmptyStageRequirementsDoNotShrinkTheFullPlan`
- `testEmptyTargetOrAffectedIdentifierIsRejected`
- `testEveryPlanFieldMutationRejectsEvenWhenReferenceIsReused`
- `testEverySemanticScopeDimensionInvalidatesAnOldProof`
- `testExactGrantAndFreshNativeProofPermitTheSpecificPlan`
- `testFreshNativeSnapshotIsRequiredIndependentlyFromLifecycleScope`
- `testFullNativeEvidenceIsBoundButCosmeticChangesDoNotEnterSemanticScope`
- `testHardwareSourceAndPhysicalProvenanceGrantNothing`
- `testManagementAndMechanismRequireTheirExactUnion`
- `testMixedMissingAndSurplusDirectionsAreBothReported`
- `testNilNativeObjectAndExplicitUnknownObjectRemainDifferent`
- `testPermanentMockRightsCannotTransferIntoHardwareModeAtVirtualEndpoints`
- `testPlansProofsAndReceiptsAreSendableValueCopies`
- `testPreflightRejectionAndNoAttemptDoNotCreateTransmissionOutcome`
- `testReceiptEligibilityDoesNotRetroactivelyRecheckPhysicalProofFacts`
- `testRejectedTransportAttemptIsNotASuccessfulSend`
- `testSchedulingChoiceIsNotAPermitAndDirectLeavesCoalescingBypassed`
- `testStageAuthorizationSufficiencyCannotReplaceFinalSafetyOrFullUnion`
- `testStageDenialAndNarrowingPreserveNativeReasons`

New9Python tests (3new class helpers are not counted as tests):

- `FeedbackImportBoundaryTests.test_binding_cannot_import_feedback`
- `FeedbackImportBoundaryTests.test_connection_cannot_import_feedback`
- `FeedbackImportBoundaryTests.test_feedback_cannot_import_native_or_business_modules`
- `FeedbackImportBoundaryTests.test_feedback_cannot_import_test_support`
- `FeedbackImportBoundaryTests.test_feedback_may_import_the_three_approved_earlier_targets`
- `ManifestBoundaryTests.test_binding_cannot_point_forward_to_feedback`
- `ManifestBoundaryTests.test_connection_cannot_form_a_cycle_with_feedback`
- `ManifestBoundaryTests.test_feedback_cannot_omit_its_required_contract_edge`
- `ManifestBoundaryTests.test_feedback_direct_earlier_edges_are_explicit`

Meaningful negative coverage includes same-reference per-field mutation; rich name/qualification/presence/nil-vs-unknown evidence mismatch with unchanged semantic scope and fresh-proof success; every semantic pin dimension and native freshness dimension; exact management/mechanism union and simultaneous missing/surplus; hardware/physicalUSB does not grant; early-stage sufficient but native rejected/missing-management/stale-scope/stale-proof full checks refuse; empty stage cannot shrink full plan; scheduling choice is no permit; no-attempt has no transmission evidence; failed attempt is not success; accepted old-scope remains success but current bookkeeping refuses; physical freshness is not retroactively reapplied to completed receipts; empty/deferred/partial aggregation; actual Mock→hardware switch invalidates even at virtual endpoints and rehearsal receives no default rights. All values compile under Swift6 Sendable constraints.

First focused `swift test --build-path build/swiftpm --filter FeedbackPlanningTests` ran20new tests/0failure (`j4-first-focused.log`); first full86Python+72Swift passed4.069seconds (`j4-full-first.log`). Supervisor's explicit three-domain clarification then added the21stMock/hardware-boundary method and refined prose; final full command identical, original **j4-full-final.log**: **86Python(62boundary+24migrated)+73Swift(old52+new21),0failures/skips,5.249seconds**, boundary16Swiftfiles/5targets, both validators30scenarios/78steps, fixture SHA546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384 unchanged. There was no failed product test requiring a red/green fix in this shape implementation; no red was fabricated or failed case retried to green.

Exhaustive old/new method inventory, original-body checks, Sources per-file hash/line counts, baseline/final commands/logs and excluded prototype scope are in `build/j-main-cont/k/j4-test-scope-proof.json`. `git diff --check` and staged check passed. Source hashes in that proof still match the committed product.

### Linux, host shadow and scheduler status

Local macOS checks are real; **no new Linux/remote CI result is claimed before push**. The existing unmodified workflow runs the same entire scripts/check.py on macOS and Swift6.2Linux with managed jsonschema environment, strict five-minute whole-workflow accounting. Supervisor-approved push will need exact766SHA macOS/Linux green before hosts push new locks. Neither predecessor545CI nor local success substitutes.

B/C received exact local object/API for source review/acquisition, with root coordinating their independently owned active groups. No host cutover, scenario matrix, golden or actual native scheduler shadow is claimed by these API unit tests. J4 currently stops at **library shape implemented/local checks complete**. docs/j4-api-proposal.md specifies the actual independent scheduler input/output/candidate replay methodology, including C intent hooks **before** planned dedup rather than filtered send output/J3index replay, real candidate-specific native gates, no native-state reseed, complete pre/post-gate difference/alignment records and negative controls. A test-only candidate and actual recorded native scheduling streams remain next-phase work with the host owners; the production token bucket/touch/cache algorithms were not silently adopted. J5 prototypes will use this actual new implementation after root acceptance; no17/35completion is claimed.


### J4 shape — supervisor acceptance, normal push and exact macOS/Linux CI

Supervisor independently read all3new sources,21Swift/9Python tests, explicit DAG/runtime docs/three-domain phase rules and checked16Sources/1223physical lines against exact blobs; old52Swift files had no diff, actual73XCTest and62+24Python outputs were personally reconciled. Exact word-boundary device/I/O/clock/global-state search returned0 (a prior fuzzyDate match insideinvalidate was a false positive, not counted). Personal proof `build/j-main-cont/supervision/k-766a-personal-proof.json`. Supervisor accepted no parameter authority/new ID-clock/default proof/union weakening and explicitly approved normal push.

K fetched successfully before pushing (origin545, HEAD766a), normally pushed main to `766a6f2a04038757cd2bfb8b9842170b9621829d`; no force/tag/Release. Afterwards HEAD=origin/main766a and tracked tree clean. Only the preserved J5testpackages/designs remain untracked.

K personally queried exact [43978719970](https://github.com/NorthBoundWisdom/ControlSurfaceKit/actions/runs/43978719970) withgh: headSha exactly766a, overallcompleted/success, macoscompleted/success andlinuxcompleted/success. Created2026-11-16T23:22:28Z→updated2026-11-16T23:23:34Z=**66seconds**, including queue/setup/post, below300. Raw exact-run JSON `build/j-main-cont/k/j4-ci-status.json`; no predecessorCI or local check substitutes for this new Linux/macOS result. Root notified to release both hosts' same766pin for **independent shadow only**, not automatic cutover; B must complete approved cut/push/green before C. No full host scenario/golden/scheduler-shadow or final17/35J5 acceptance is claimed by this library shape/CI success.


## J4 independent scheduler test-support group — local review commit (2026-11-17)

Root approved the specific additive Conformance-only candidate/DTO/strict-codec design, and clarified B caller-derived requeue causality, whole-item dedup and finite signed time. K implemented one reusable pure value candidate in the existing **test-only** SurfaceDeviceConformance product; production target count remains5, all four runtime targets and production dependency DAG byte unchanged from766a. No host/SP edit, actual I/O, copied host scheduler implementation, native safety disable flag, parameter engine/store or unfinished J5 source entered the group.

Local commit **49ad4a7b8aa1160b9369733f0c8681647a41cd51**, `test: add independent scheduler candidate and strict replay traces`, contains exactly9paths:5support sources,20new tests,2support docs, and an explicit FeedbackPlanning dependency for the existing Conformance test target. Tracked tree is clean, main ahead1pending review; IntegrationAuthority/IntegrationTests and2J5drafts remain untracked. Status/fetch before commit confirmed HEAD/origin766a; no branch/worktree/stash/reset/tag/Release or push yet.

### Candidate and protocol semantics

SchedulerCandidate starts empty and accepts only owner-bound contiguous input envelopes, with transactional rejection/no state/ordinal mutation on invalid input. It implements genuine own FIFO queue/latest replacement/cancel-reinsert, supplied-time bucket or unlimited rate, cooldown, desired/withheld/proposals, whole-item successful-receipt cache, explicit native plan proof resolution and actual receipt association. No native pending/removed/token/cache restore input exists. Snapshots and step output expose all queue/order/payload/scopes, token/refill/retry, proposals/gates/receipts and persistent alignment facts. Exact recursive diff has no ignore/tolerance/posthoc ID mapping; absent differs fromnull.

Finite **signed** timestamps are legal, including1970Date in reference-date seconds. Per B's real rule, negative elapsed resets the entire token balance to0 (not merely zero refill preserving positive tokens), then stores the newlastRefill; drain spends tokens, failure sets cooldown without refund/requeue. Caller actual reenqueues carry explicit derivedCallerRequeue(causeOrdinal), retain causal input metadata and never erase previous drain/alignment differences or reset from a native batch.

Dedup compares the whole SchedulerItem(key/value/scope) after an actual matching accepted current-scope transport receipt. NewID/time/actor insidevalue can defeat dedup despite identicalwire; this fixed policy is recorded as a real difference, never changed field-by-field to force green. Generation alone cannot cache. C style→projection and full restoration order are adapter declarations, while the candidate derives redraw from **its own** earlier desired value. Draining an older queued item does not rewrite a newer direct desired request (caught in source review, fixed before adoption and covered by a dedicated behavior test). Device final safety is mandatory for the candidate's own proposal through complete766aFeedbackPreflight; no native allowed-output list/defaultpassed/touch flag. Rejected proposals retain own latest value for explicit release, requiring a new proof; this can differ from native auth/mismatch withdrawal and remains shadow-only.

An actual native completion matches a full own ready item+dispatch plan occurrence; unmatched receipt becomes a persistent alignment difference, with no imaginary candidate attempt/cache. Clear may reset queue/held/cache/bucket but preserves outstanding receipt association and alignment history; no auto-resync after divergence. Accepted old-scope stays accepted evidence but cannot update current cache. The candidate never calls a sender.

Strict input codec closes known envelope/operation/item/plan/proof/endpoint fields, preserves all opaque native payload fields and explicitnull, encodes UInt64ascanonical decimalstrings and retains array multiplicity/order. A pure lexical guard rejects duplicate objectkeys including escaped equivalents, excess depth/size and trailing material before Foundation decoding; nonfinite JSON/scalars fail. Output envelopes cannot be decoded as inputs. No file/network/clock is read by codec/reducer/diff.

### Actual positive and mutation tests

The initial source compile/architecture1passed in scheduler-support-first-build.log. First focused candidate build failed only because the new test tried to fabricate an output-only SchedulerProposal through an internal initializer (scheduler-support-first-focused.log). K corrected the test to obtain its proposal by actually driving the reducer, **without expanding the output constructor API**, then15candidate tests passed in scheduler-support-second-focused.log. Firstfull86Python+91Swift(73old+18new) passed5.406s; desired-source correctness/finiteness strengthening and2additional meaningful tests brought final20candidate methods. Intermediate all-green records remain separately retained. No published behavior/test assertion was weakened or retry used to disguise a product failure.

New20actual passing methods:

- `testBadPolicyAndNonfiniteTimeRejectWithoutStateOrOrdinalMutation`
- `testDedupRequiresActualMatchingAcceptedReceiptAndComparesWholeItem`
- `testDerivedCallerRequeueKeepsCausalityAndDoesNotRealignDivergence`
- `testDrainingAnOldQueuedRequestDoesNotRewriteNewerDesiredProjection`
- `testExactDiffDetectsOrderDroppedReplacementNullAndCachePhaseMutations`
- `testFailureSetsCooldownWithoutRefundOrAutomaticRequeue`
- `testGateAndReceiptCodecRoundTripsCompleteProofAndNativeEvidence`
- `testInputOrdinalOwnerAndRestoreAttemptsFailWithoutMutation`
- `testNativeSafetyRejectedOwnProposalIsHeldAndReleaseUsesOwnLatestValue`
- `testNegativeReferenceDateDomainBackwardAndZeroCrossingAreRealInputs`
- `testNoGateNoAcceptedCacheAndUnmatchedReceiptDoesNotSeedState`
- `testOtherItemPayloadAndNativeProofCannotResolveOwnProposal`
- `testQueueReplacementRetainsPositionAndCancellationReinsertAppends`
- `testRejectedTransportAndOldScopeSuccessDoNotPopulateCurrentCache`
- `testReplayFromInputsOnlyReproducesEveryCompleteStateAndOutput`
- `testStaleScopeAndWrongPlanCannotBecomePermittedProposal`
- `testStrictCodecPreservesNullableOpaqueFieldsAndLargeGenerationStrings`
- `testStrictCodecRejectsDuplicateUnknownMissingTypeAndNonfiniteInput`
- `testStyleReprojectsOwnDesiredValueAndCallerRefreshOrderIsExplicit`
- `testSuccessfulCacheCannotDeduplicateTheSameValueFromAnotherScope`

Final actual full command `build/schema-validation/bin/python -B scripts/check.py`, original **scheduler-support-complete-full.log**: **86Python(62boundary+24migrated)+93Swift(old73+new20),0failure/0skip,4.633seconds**, boundary21Sources/5targets, validators30scenarios/78steps and fixture SHA546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384 unchanged. All8oldSwift test files are byte-identical to766a and old73methods remain passing. Exhaustive identity/method mapping and21Source1934physical-line inventory are in scheduler-support-scope-proof.json;5new support sources total711lines, no four-runtime-source diff. Root independently reconciled these counts/bytes/forbidden terms in k-scheduler-support-personal-proof.json. No unnecessary full-suite repeat after that final source.

Supervisor additionally required **real algorithm mutation controls**, not just feeding handmade different objects to Diff. K created3isolated owned source copies with separate scratch builds under build/j-main-cont/k/scheduler-mutants, copying only the under-test Package/Sources/Tests (no external developer dependency, branch/worktree or live-source mutation). Exact mutation diffs/base+mutant SHA and command manifest are preserved. Each same original focused assertion actually failed:

- fifo_moves_replacement moves a replaced key to the tail: actual [b,a] versus required[a,b],1executed test/1failure/exit1.
- generated_cache_phase writes successful-cache state when proposing before any gate/receipt: actual second proposal count0versus1,1test/1failure/exit1.
- scope_omitted changes actual SchedulerItem equality to ignore scope: same value from another scope is wronglydeduped0versus1,1test/1failure/exit1.

Their original focused.log, mutation.diff, exact source copies and results.json remain. The original unmodified candidate passes the same assertions in final20focused/finalfull. These are actual wrong algorithm builds detected by behavioral tests, **not** a claim that testExactDiff's handmade inputs were source mutations. Root personally read the three actual failures/diffs. All mutations stayed in their isolated evidence subjects; original source was not contaminated.

### Adoption boundary and next work

Native B/C scheduler results still determine product behavior. Actual host input/output hooks and candidate-specific original device gates remain necessary before any real scheduling equivalence/difference report; unit replay is not that evidence. C must record pre-generation-dedup intents, not only send outputs or J3index changes; style nested redraw is native output, not a duplicate external input. Compare pre-gate proposals too so safety does not hide bad candidate state. B caller requeue chains retain original drain cause and all downstream differences. Source policy differences remain explicit and never confer permission to send.

No Linux/new exact remote CI claim before this separate support commit is approved/pushed. After root checks the final blobs, normal push/exact macOS/Linux workflow≤300must precede either host locking it. Both hosts will share this one managed implementation, not copies. Complete J5 still remains a separate unfinished test-infrastructure group and will use actual766a proof/receipt logic to execute final17applicable rows/35steps plus13wholephysicalNA andT25singlemotor-stepNA; this support group does not claim that result.


### Scheduler support signed off, pushed and exactCI65seconds

Supervisor read final49ad4a7ninepaths and personally checked21Source1934line hashes, old8Swift files/73methods unchanged, actual93Swift+86Python pass, three isolated algorithm mutants each1actualfailure, four production runtime targets and DAG unchanged, manual forbidden-token scan0. Personal proof k-scheduler-support-personal-proof.json. It explicitly approved normal fetch/push without further reconfirmation.

K fetched (origin766a), normally pushed main to `49ad4a7b8aa1160b9369733f0c8681647a41cd51`, no force/tag/Release; HEAD=origin afterwards and tracked tree clean, only unfinished J5packages/designs untracked. K personally queried exact [43988162456](https://github.com/NorthBoundWisdom/ControlSurfaceKit/actions/runs/43988162456): exacthead49ad, overall/macOS/Linuxcompleted/success, created2026-11-17T00:30:23Z→updated00:31:28Z=**65seconds** includingqueue/post. Raw JSON scheduler-support-ci.json. Supervisor independently confirmed the same exact run and released the shared support revision for host locking; no scheduler production adoption is implied.

Next remains independent actual native scheduling shadow/differences and full J5implementation using current-under-test49ad/766runtime with mainSP5ff, clearly separate from authority bridgeB366/SP12ba/Kit655. J5 will retain logical fixtureaxis→physical lamp association without giving input-only knob a display or claiming same-physicalindependentIO (T03NA). T25onlymotorstepNA remains explicit. Checkpoints/codecaux are not final17rows/35steps. No J5source was mixed into support49ad.

## J5 complete local group — real current-core composition, review fixes and CI wiring (2026-11-17)

This is the independent complete J5 group following signed-off support49ad, not a production scheduler adoption or physical qualification. Base/current-under-test production Kit is `49ad4a7b8aa1160b9369733f0c8681647a41cd51`; fetch confirms origin/main unchanged. No root commit/tag/Release, other-repository write, real hardware or fixture change. Final local commit follows below; push still requires supervisor review of the complete group.

### Sole authority and graph/source identities

The main independent `IntegrationTests/Package.swift` links current parent Kit and D9-managed SP `5ffbac79699505a76298172e8e6f28f7de3df88b`. A separate executable graph `IntegrationAuthority/Package.swift` links existing public production BCRSurfaceDomain at remote full SHA `36692f1422b0c3952f9048847a0bafd65421bc72`, retaining its original SP12ba0edbc1f2c46eea5311f9b8f982d563c55b75 and Kit655f443abb2a3977e6c30deb1fe6d20a97d47191. The bridge's old Kit does not test device binding/preflight/receipt; current parent Kit does. Neither production repo gains an SP/host dependency; root five targets/DAG stay byte-identical. Bridge compilation scratch is outside managed host source.

All four seeds are clean owned atomic full-SHA materializations with exact declared HTTPS remote, marker and original locks. Supervisor approved the test manager's finite nested boundary for only B366's two original seeds/regular locks; all other ignored artifacts remain rejected. Its nine actual checks (two positive/seven negative) include unknown ignored file, extra seed, child dirty, wrong revision, wrong remote, lock symlink and source-root symlink. They restore only their owned subjects; no developer source is compiled, reset or cleaned. Final `j5-integrated-final/summary.json` records every source HEAD/origin/content digest/marker SHA before and after, with no differences. Tracked counts are host597, bridgeSP124, bridgeKit38, mainSP139. Stable mtimes are restored only for these immutable owned seeds using each locked commit timestamp; HEAD/content/markers/locks are invariant.

`AuthorityBridge.swift` calls existing public production APIs only: empty assignments, permanent `.mock`, observe/lifecycle-disabled, throwing no-I/O SurfaceDevice, injected clocks/generation factory and forbidden save/sleep callbacks. Cumulative actual hardware-send, monitor-output and forbidden-callback counters remain0 through destroy/finish. Existing SurfaceSession.engine alone owns current business values, actual permission/rejection/correction and history. The main runtime has no second parameter dictionary or ideal permission/history engine. Immutable parameter metadata, configured external callback decisions and read-only IPC evidence are not another current store. Real `parameterWriteContext` is returned verbatim for authorization scope; main reads it again before dispatch. Actual SP clamp/session/parser/Registry/Agent implement their production logic. One `ControlJournalOwner` owns the main SP raw-input+feedback session; the bridge's actual production history is a different external service, explicitly not that contract journal.

### Actual completed original fixture and negative controls

Final complete evidence is `build/j-main-cont/k/j5-integrated-final/complete/`: **17 original applicable scenarios pass,35 applicable operations pass,50 original assertions pass,13 whole physical-NA rows**, and **T25 index1 only step-levelNA** for absent motor/contact continuity. T25 index0 really overflows actual SP capacity16 with17 inputs and gets event_gap. Original fixture SHA remains546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384; result inventory remains all30 rows. Whole-NA rows have steps=[] and step-NA observations/effects are empty exactly as the original validator requires. Supplemental summary's43excluded original fixture steps includes42inside whole-NA rows plus the single T25 step; none is claimed executed. NA rows exactly T03,T07,T08,T09,T10,T11,T13,T14,T16,T17,T19,T20,T21. T03 requires **the same physical control** with independent addresses, not input-knob/output-lamp on separate roles.

`tests/complete.py` executes expectations only after provider/runtime operations, via original AssertionEvaluator. It then validates every positive and negative report with both original stdlib validate_report and unchanged JSONSchema. Fourteen actual suite runs are retained: one positive plus13negative controls, each negative exit1 and concrete original failure:

| Actual altered path | Original failure caught |
|---|---|
| wrong_route retains old generation/queue | T12 route_generation,old_authorization_valid,device_output_count |
| wrong_input_endpoint attributes decoded packet to output | T01 canonical assertions and decoded_input_endpoint guard, plus actual affected input scenarios |
| wrong_origin installs unknown instead of captured origin | T30 provenance_preserved |
| qualification_upgrade installs synthetic invalid qualification | T30 qualification_upgraded |
| receipt_on_rejection misclassifies a genuinely rejected transport | T15 sent_value/accepted_transport_count |
| auto_enable_binding inserts real extra binding | T28 enable_binding_count |
| retry_lost_action actually retries SDK call | T24 action_fire1_count/automatic_action_replay_count |
| drop_authority_error discards real refusal | T27 authority_error_visible |
| wrong_render corrupts rendered projection only | T27 rendered_value |
| truncate_journal records16instead of17real inputs | T25 journal_gap |
| bypass_remote_permission genuinely grants remote branch | T18 authorization_rules_equal |
| accept_spoof reaches real hardware approval/action | T23 manual_authority_granted/action_fire1_count |
| use_wall_clock feeds actual policy wrong time | T26 monotonic_policy_preserved/actual invalid-time evidence |

T24 invokes real SP Registry/Agent and unchanged Python Client.rpc; helper drops only first response **after real production commit**, producing transport_unknown and no automatic retry. T23's strong isolated positive remains: removing only origin preserves every other canonical field byte, parses to actual input, then real hardware validate rejects permission_denied; with origin parser rejects invalid_argument and original action state/journal stays unchanged. Real localOrigins Agent witnesses ordinary remote denial/stillwaiting versus real local hardware approved/running; metric derives actual approved events, not a call-origin label. T26 actual monotonic policy is fed injected times; wall jumps remain trace data. Nonmotor history auxiliary performs actual capture100→revokehistory→undo denied/value100/stackretained→regrant→actual undo0/canRedo. It does not reclassify motor-specific T21.

### Concentrated review1 fixes and real red/green records

Initial full execution `j5-complete/second` was16pass/1fail,34/35: T06 missing action_fire2 observation. It was fixed by reading actual SP journal events, not changing fixture/action behavior. `third` then had17/35 but is retained **only as an intermediate result with known directional/provenance evidence defects**, not final acceptance. Supervisor's first concentrated read found: input decoding wrongly used output provenance, origin-preserved was tautological, qualification used a constantempty inventory, and relative profile could claim input.absolute via a fake meter entry. All fixed before final group:

- provenance(direction) is explicit. Actual decoded inputs/observations retain packet address/value/context, source, full endpoint/gen/context/time; wrong direction is rejected by actual guard and its real negative fails.
- Original attach descriptor is retained independently from actual ConnectionSnapshot IDs/native endpoint state. Attach-only has no input/send. Separate auxiliary explicit input and display operations prove actual connection→decodedevent→full plan/proof→receipt captured provenance; they do not add to the original35/50. Qualification derives actual native state, nil remains nil; the actual wrong-origin and synthetic-upgrade negatives fail original T30 metrics.
- Relative current logical profile declares input.relative+input.button only; the native knob's displays stayempty, lamp is sole output. SP validate actually raised invalid_profile when absolute capability was removed while an absolute meter placeholder remained (`validation-third` red). Supervisor approved removing that nonexistent physical input from profile. Original readonly/unknown meter request still really decodes to no input/no binding. SP requires every logical control to have input_kind even accepts_input=false, so pure display uses explicit logical-input/display association; this published-contract boundary is documented without changing SP.
- Sent/accepted lamp state, reported physical position/context and raw inputs are separately recorded. Receipt success cannot manufacture input/observation or business value. Full immutable plan/proof/current/native/receipt records show only lamp.output/affectedElements=[lamp], never knob display capability.

Initial compiler/test-plumbing failures are preserved in j5-complete-*build.log and validation-first…fifth rather than overwritten: wrong Swift argument order/catch variable naming; required nullable report/NA structure; JSON ledger destroy snapshots are null and finish counters nestedno_io; optional observation evidence unwrapping; ScenarioPayload scalar constructors; actual enum rawValue camelcase; actual rendered_value metric name. These were real local diagnostics, not retries concealing a product failure. No old assertion/test was relaxed.

### Source/method mapping and honest device knowledge count

`j5-final-source-manifest.json` inventories every new/modified file, SHA256/physical lines, protected old-byte diff and current tests. No old Swift/Python fixture/Core test/file was deleted or renamed. All old93unique Swift methods and86Python tests remain. Device files and adaptation surfaces:

| New file/group | Mapping / actual tests |
|---|---|
| MinimalDeviceAdapter77lines / MinimalPhysicalModel32 / MinimalDisplayBackend15 | Protocol/mode/roles/stateless codec; report-only physical evidence/turn saturation; actual offline lamp receiver. Full applicable scenarios plus CodecBoundaryRunner, wronginputendpoint and rejected-receipt negatives |
| MinimalFixtureWiring67lines | ALL explicit logicalaxis→physicalknob/lamp wiring, packet constructors/serializer, cosmetic endpoint label, native context-report constructor, mode-specific SP profile and first-match opaque binding projection. Measured in addition to pure adapter; actual current-mode capability and lamp-only assertions |
| CompleteDeviceRuntime466lines | Caller composition init/receive/makePlan/nativeFacts/send/execute/transition/metrics/detail; actual J3lookup/connection/index and J4plan/proof/preflight/receipt, real providers. Original17/35+13negatives and separate endpointaux |
| CompleteScenarioRunner141lines | Original30row inventory, capability-driven physical applicability, all instance setup, operations before expectations, original evaluator, raw records and original report shape; schema validation |
| PlatformRuntime407 +ProcessPort109 | Actual SP action/permission/parser/clock services, shared journal holder, factored real submitValue/invokeBoundAction; bounded IPC, canonical owner snapshots; complete suite plus original Platform/Control checkpoints |
| AuthorityBridge310 | Production public authority API only/noIO/history/rejection/currentauthorization;28command smoke, three malformed-frame cases, three interactive stdin-open replies, full suites and nonmotoraux |
| Managed managers/locks/package manifests | Exact graph acquisition/verification and finite nested boundary;9real manager checks, pre/postverify/invariant content hashes |
| Historical Checkpoint/PlatformCheckpoint/ControlCheckpoint/Codec runners+drivers | Retained stage regression coverage, not added to final scenario count; J3wrongbinding, platform4negatives, control3negatives and strong T23isolated positive all rerun by final driver |
| scripts/check_integration.py /workflow |18explicit recorded commands, separate graphs/cache, actual source identities/mtime invariants, full and historical tests/postverify; actual warm/coldcompiler full invocations below |

Total device protocol/physical/receiver is124lines; **67more assembly lines,191counted together**, not109. Remaining complete runtime/driver/authority/ports/manager/oldcheckpoint lines are fully inventoried, not hidden under the device figure. Physical role names/addresses and fixture projection live explicitly in device/wiring files; caller runtime statically selects those test types and invokes shared algorithms/providers. Fixture p1/p2/fire1/fire2/pages are immutable consumer data read from setup, not device default business mappings. This is actual reusable runtime composition but not a claim that external platform parameter authority has already moved from the host to a final neutral production home.

### Full commands, times and CI scope

Original main command `build/schema-validation/bin/python -B scripts/check.py` actually passed **93Swift+86Python(62+24),0fail/0skip,4.769s** in j5-core-whole.log; boundary21Sources/5targets. Production Sources/Package/Tests/clients/fixtures/original schemas/check.py/check_boundaries and old scripts/tests have zero diff against49ad.

Supervisor explicitly approved adding one test-only integration driver after the original check.py in each existing macOS/Linux job, same five-minute job limit. No new production target/job/dependency, no warm/cold/queue exemption, and root will check exact final workflow elapsed includingcreated→updated. New separate cache keys include OS, toolchain, lock/finite-boundary-source hash and GitSHA; restores still D9verify all sources. Only successful push saves; source/scratch graphs are separate. Independent artifacts include all raw originals, approval/noIO/negative/schema/source identity evidence. New `scripts/check_integration.py` has safe scratch-leaf argument for cold measurement, never a source reset/cleanup escape.

Actual complete-driver commands (all18subcommands plus raw logs/identity/summary registered in each directory):

- `build/schema-validation/bin/python -B scripts/check_integration.py --evidence ../build/j-main-cont/k/j5-integrated-first`:25.473s, existing compiler caches but owned-seedmtime restoration caused recompilation; source cache warm.
- Same with `--evidence ../build/j-main-cont/k/j5-integrated-warm`:18.020s, compiler/source caches warm.
- `build/schema-validation/bin/python -B scripts/check_integration.py --scratch-name j5-complete-cold-20261117 --evidence ../build/j-main-cont/k/j5-integrated-compiler-cold`:33.030s, both build scratch directories absent before run; all four managed source caches warm, explicitly not remote-source cold. Includes all checkpoint/codec/authority and full17/35/13controls.
- Final measured source with two explicit wiring declarations and sent/observation fields: same full driver `--evidence ../build/j-main-cont/k/j5-integrated-final`,19.738s, source warm/current compiler cache incremental, complete original and all meaningful retained auxiliary tests pass. No further source change after this run.

Earlier isolated cold compiler measurements `j5-cold-measure`:bridge8.375s/main CompleteRunner7.950s, only product builds and warm managed sources; these are not whole-suite or CI claims. Remote source-cold acquisition/Linux execution/exact new commit CI remain unverified until approved normal push. No achievedCI budget is inferred from local timing. Updated new-device-example links official manufacturer-known One controls/modes plus actual binding/connection/plan/proof/receipt integration and explicit unknown protocol/safety documentation still needed; no Compact-derived addresses/behavior or hardware qualification.

### Complete local commit and final bounded-concurrency measurements

Supervisor then required explicit `--jobs 2` for both bridge and main Swift builds. Both commands now carry that bound in the committed driver. The final real full integrations (each18commands including all retained checkpoints/codec/manager/noIO/strongapproval/history/SDK and17/35/50+13negatives) are:

- `build/schema-validation/bin/python -B scripts/check_integration.py --scratch-name j5-jobs2-cold --evidence ../build/j-main-cont/k/j5-jobs2-cold`: **43.004s**, both compiler scratch directories absent before invocation, all four source caches warm. This is compiler-cold/source-warm, not a remote-source-cold claim.
- `build/schema-validation/bin/python -B scripts/check_integration.py --evidence ../build/j-main-cont/k/j5-jobs2-warm`: **17.943s**, compiler/source warm, same actual18commands and full results. Original percommand logs and initial_cache_state are retained. The earlier non-jobs2 timings remain labeled historical and are not the final command measurements.

Fetched origin again immediately before stage/commit; origin stayed49ad. Committed complete independent J5 group locally as **`edc92e8ab242c51f236fcbc3a3f55cc22f846bd3`** (`test: verify minimal device through production runtimes`),38paths/4984insertions/21deletions (only old paper document text replaced), tracked tree now clean; **not pushed**. `j5-final-source-manifest.json` now maps all38file bytes/SHA256 to exact commit Gitblobs, confirms old production/test/fixture protected paths zero diff, current191device/assembly lines, and final jobs2raw evidence. Local precommit report host_revision49ad accurately names the production source base; current commit adds only this tested infrastructure/docs/CI, and the entire under-test production Sources are byte-identical. New exact CI is deliberately pending supervisor read/authorization; no Linux/remote-source-cold/wholeCI≤300claim has been made.

## J5 concentrated revision2 — main SP actual-origin enforcement and check documentation

Root's independent complete38path review found the remaining P2: main integration's copied manager validated ownership/revision/dirty/lock metadata but did **not** compare actual Git origin. The earlier report's four-source exact-remote enforcement claim was overstated: recording the same remote before/after a run did not prove rejection of an altered origin. Authority parent and its original child extra checks were already correct and are unchanged. Initial `edc92e8` remains a separate commit, not amended.

Scope is limited to `IntegrationTests/configs/surface_plugins_dependency.py` wrapping the unchanged copied base manager, one new real source-origin regression, one extra integration command, and root-requested documentation synchronization. The wrapper now checks existing source under the regular read lock before asking the base manager to consider acquisition/update, and checks the returned source again. Original `_owned` validation stays intact; marker remote must equal approved lock remote and effective actual Git origin must equal that same remote. Wrong existing origin fails both ensure/verify, without repairing/replacing/resetting any source. The copied290line manager, bridge/old child locks/managers, production code, old Core checks/tests/fixture, device191LOC and safety policies are untouched.

Actual red→green:

- `build/schema-validation/bin/python -B IntegrationTests/tests/managed_source_origin.py --evidence ../build/j-main-cont/k/j5-origin-red` against original wrapper: **8checks,4positive/4negative expectations,2actual failures**, exit1. Both wrong_actual_origin_verify and wrong_actual_origin_ensure incorrectly succeeded. Original stdout/stderr and every before/after snapshot retained; own test restoration left exact original identity.
- Same command with corrected wrapper and `--evidence ../build/j-main-cont/k/j5-origin-green`: **8checks pass,4positive/4negative**, exit0. Legitimate ensure/verify work before and after; wrong actual origin and separately wrong marker remote are both rejected in ensure and verify. Each rejection snapshots unchanged HEAD, tracked-content SHA256, marker SHA256, `.git/config` SHA256, incorrect origin string and clean Git status before/after. The manager never repairs those fields; only the test's explicit finally restores its own injected origin/marker bytes. Final full identity equals baseline. These eight boundary checks are separate from the original nine authority-manager checks, the13 behavioral negative suites and35original applicable steps.

Root explicitly approved adding a standalone `main-source-origin` command rather than hiding the new checks or dropping an old stage. Actual complete command `build/schema-validation/bin/python -B scripts/check_integration.py --evidence ../build/j-main-cont/k/j5-origin-complete` passed **19top-levelcommands in18.720s**, retaining all previous18commands and all original9manager cases. All source and compiler caches were warm (recorded initial_cache_state); this small Python-only change makes no new cold/CI/Linux claim. Final original scenarios remain17P/35applicable operations/50assertions,13wholephysicalNA andT25singlemotor-stepNA; all13actual behavior regressions still fail as expected. Old checkpoint, codec, SDK-lost-reply, parser isolated positive, production approval, nonmotorundo and no-I/O histories still execute. Both Swift builds retain --jobs2. Original Core93Swift+86Python was not needlessly repeated because its entire protected code/check/test content is unchanged, as root explicitly directed.

README now distinguishes Core check.py and full check_integration.py and names all three separate graphs (Core/current main integration/independent B366-SP12ba-Kit655 bridge), once-per-graph build/test plus each graph's own cache. It links full integration identities/evidence and clearly distinguishes test-only composition from production libraries' no-mutual-dependency rule. AGENTS adds the necessary complete integration command without weakening safety/architecture rules. docs/j5-integration.md records the actual-origin guard and separate new boundary cases. No workflow scope/pins/production dependency changes were made in revision2.

Revision2 committed locally after successful fetch as **`260081a02a8abb89a5566c37d378add0747f5d62`** (`fix: verify main integration dependency origin`),6paths/147insertions/10deletions. Parent edc92e8 is preserved, tracked tree clean, no push/tag/Release. `j5-origin-fix-proof.json` binds all6changed source/doc files to exact Gitblobs/SHA256, real red2wrong-origin successes→green8checks, complete19command18.720s evidence and unchanged protected paths; `j5-final-260081a-source-manifest.json` gives the composite41changed-path identity from signed-off49ad through both complete J5 commits. The precommit full report correctly records production source base edc; fix changes no production/runtime Swift and final committed file bytes equal the reviewed/tested working bytes. Exact260081aCI/Linux/remote-source-cold/whole≤300remain pending supervisor authorization and normal push.

### J5 pushed; exact macOS/Linux full workflow133seconds

Supervisor formally accepted the complete edc92e8+260081a two-commit J5 group after reading all41paths, production-protected zero diff, complete real original/negative/source-boundary logs, exact blobs and independent read-only review; personal proof k-j5-personal-proof.json. It explicitly authorized fetch and normal main push, keeping product API/Sources frozen. K fetched successfully (origin49ad), normally pushed both commits to **`260081a02a8abb89a5566c37d378add0747f5d62`**, no force/tag/Release. HEAD=origin/main=260081a; tracked tree clean.

K personally queried exact [CI44004062173](https://github.com/NorthBoundWisdom/ControlSurfaceKit/actions/runs/44004062173): **overall/macOS/Linux completed/success**, created2026-11-17T02:35:03Z→updated02:37:16Z=**133seconds**, includingqueue/cold/post. macOSjob02:35:05→02:37:15; Linuxjob02:35:05→02:37:06. No rerun or source/budget workaround. Raw original metadata j5-260081a-ci.json, original log j5-260081a-ci.log, watch log and initial exactSHA list are preserved. Both uploaded integration artifacts have been downloaded intact to j5-260081a-ci-artifacts/.

The uploaded summary proves **all four source seeds and both integration scratch paths were absent** at entry on both platforms: these are genuine CI remote-source-cold/compiler-cold results, unlike the explicitly source-warm local timings. Exact19-command integration passed macOS85.746s/Linux44.811s; the original Core suite separately passed macOS11.195s/Linux4.191s, with unchanged93Swift+86Python. Each platform's actual complete report has17P/35applicable operations/50assertions,13wholephysicalNA/T25singlemotor-stepNA; all13real behavior-negative runs exit1 as expected, new8main-origin checks pass, original9authority-manager checks remain, plus retained checkpoint/codec/approval/SDK/undo/noIO auxiliaries. Actual under_test_kit in uploaded artifacts is full260081a, while the bridge separately keeps B366/SP12ba/Kit655. Machine reconciliation is j5-260081a-ci-artifact-proof.json. Root has the original JSON/runid for final independent CI核; host adoption can stay at already-green49ad because neither J5 commit changes production runtime.

## Parsed scheduler JSON support — independent complete local block (2026-11-17)

Root approved a narrow Conformance-only performance-support block after actual B800CI585s and read-only profiling established raw Codable decoding as a dominant measured phase. This is not a scheduler/product policy change or a host budget signoff. K did not run either host/GUI/MIDI/replay or modify host locks. Base Kit is signed-off260081a; four production targets, Package/DAG, candidate, encodeInput/encodeStep, diff, original weakguard, ScenarioPayload/TraceValue Codable, all prior tests, scripts/CI/J5 and frozen fixtures remain unchanged.

### Final three-API implementation and why raw tokens matter

`SchedulerTraceCodec.decodePayload(Data)` is a new complete strict raw JSON parser returning the AST from that same parse. `validateRawJSON(Data)` delegates to it and discards the result. `decodeInput(payload:ScenarioPayload)` extracts the original closed semantic parsing body, rejects nonfinite opaque values and returns the same envelope. Existing decodeInput(Data) retains original weak SchedulerJSONGuard→original JSONDecoder<ScenarioPayload> ordering/errors, then calls the identical semantic body. No native output/state/candidate is read or reseeded; no permission/value/history authority, callback, I/O or clock is introduced.

The private129line SchedulerStrictJSON checks1MiB/128depth, UTF8, strings/escapes/control bytes/surrogate handling, decoded duplicate keys including Swift canonical-equivalence, arrays/objects/literals, full JSON number grammar, finite representable Double tokens and trailing data. Each parse owns one private scalar JSONDecoder, reused only inside that call. Same original token String/Double decoding retains UTF8/bits/legacy numeric acceptance without NSNumber intermediates or another fallback scanner. Null does not disappear as dictionary nil. A constructed AST cannot prove original duplicate-key/encoding evidence; the new raw decoder provides it before multiplicity is lost.

B's actual old49ad probe demonstrated that Swift Double()/NSNumber conversion is not a safe substitute: -0 sign disappears;0e-4000/-0e-4000 old acceptance differs;1e-400/half-minimum-subnormal can wash into0; an ordinary -0.004144001900805731 token moves one ULP under NSNumber.doubleValue. Root therefore approved refining the initial two-API design to direct strict raw→AST decoding. Permanent tests assert that ordinary token's exact0xbf70f94d0a376351bits, original zero/underflow acceptance, normal subnormal bits,1024seeded finite doubles and full canonical bytes. There is no generic catch-success fallback. This supersedes a host Foundation-visitor plan; owners should use decodePayload(raw)→decodeInput(payload:) directly.

### Meaningful tests, independent actual49ad oracle and mutants

New13methods in SchedulerParsedCodecTests.swift (216lines):

- testEveryOperationUsesTheSameClosedParserAndCanonicalBytes: all13operation kinds/18variants, raw/Data/AST/canonical bytes, grants/denials/native facts/receipts/UInt64 strings/opaque nulls and order.
- testParsedScalarBitsTypesAndUTF8MatchLegacyDataOracle: exact types, IEEEbits including signedzero/subnormal, stringUTF8, Unicode escapes/surrogate/NUL, UInt64max string and null versus unknown.
- testASTRejectsNonfiniteValuesAnywhereWithoutMutation.
- testASTAndDataRejectTheSameClosedSchemaErrors.
- testRawGateDoesNotGrantSchemaAdmissionAndASTDoesNotClaimRawProof.
- testStrictRawGrammarRejectsInvalidScalarsContainersAndEscapes.
- testStrictRawUTF8ControlAndDecodedDuplicateKeys.
- testLegacyNumericTokenAcceptanceAndBitsArePreserved.
- testOrdinaryDecimalULPRegressionRetainsLegacyBits.
- testSeededFiniteDoublesPreserveEveryBitAndCanonicalByte:1024fixed-LCG finite patterns.
- testCanonicalEquivalentKeysFollowLegacyRawDuplicatePolicy: guarded oldData and strict raw reject, standalone Codable probe is explicitly not that boundary.
- testStrictRawDepthAndExactByteSizeBounds:128depth/1MiB exact acceptance and adjacent rejection.
- testOutputProtocolCannotBecomeInputThroughASTEntry.

Actual focused three-API run passed13tests; all original93methods/files remain byte-identical. Initial focused builds failed because the newly written test omitted a second try, retained first/second logs; correcting the test produced green without altering an old assertion. The independent oracle runner initially lacked macOS14 minimum in its own temporary package, retained its actual manifest build red; only that test-artifact manifest was corrected, not a production manifest.

`build/j-main-cont/k/parsed-codec-oracle/OldKit` contains31Package/Sources/Tests files byte-exact from actual Git49ad4a7b8aa1160b9369733f0c8681647a41cd51, each checked against git show. Two isolated test-artifact runners compile that frozen original and current support independently. The original encoder/parser is executed, not reconstructed from expected answers. On the same1090synthetic original-byte cases (all operations, schema/raw invalids, numeric/string boundaries, ordinary ULP and1024finite random cases), old-final-results.json versus new-three-api-results.json has:

- old/current original Data entry: **0differences in full errors, acceptance and canonical encoded bytes**;
- oldData versus new strict raw→AST→semantic path: **0acceptance-set differences and0successful complete canonical-byte differences**;
-14cases both reject but strict-raw error details differ from legacyData, explicitly listed separately in parsed-codec-scope-proof.json. The old Data API's errors do not change. No old-invalid input in this corpus became new-valid, or old-valid became rejected. This is a synthetic codec corpus, not either host's complete CI archive migration proof.

Four isolated **final three-API shared-source** mutants actually compile/run the same focused assertions; original Source remains clean of mutations. Original source+changed SHA, mutation.diff, complete focused.log and commands/results live in parsed-codec-final-mutants/:

- bool_number corrupts literal true/false into numbers in the real strict lexer:1test/4actual assertion failures/exit1;
- lost_negative_zero changes the actual numeric return to+0:1test/4failures/exit1;
- normalized_unicode normalizes actual string value tokens:1test/3failures/exit1;
- omitted_raw_gate replaces decodePayload's strict lexer with unguarded Codable:1test/1failure/exit1.

These are actual altered implementations caught by the unchanged tests, not handmade Diff objects or a hash self-certificate. Earlier two-API-stage mutant logs remain intermediate evidence and are not substituted for the final source. Root independently read all four real failure reports and checked final baseline SHA matches.

One mutant timing anomaly is retained honestly: omitted_raw_gate/focused.log reports Build complete339.32s, while the Python wrapper's time.monotonic spanning subprocess/log/assert reports14.233214s. The file was not overwritten: birth05:51:49.342862Z→mtime05:57:30.722571Z (~341s wall span), SHA3d5c462e81e64e200aaf8bfcb768f6ecc91db67e5ddcee93fa74dc8c0b8a202c. The build tool's internal clock was not instrumented; cause of the clock/scope discrepancy is unproved. Both values and filesystem metadata are in parsed-codec-mutant-timer-note.json. Neither is used to claim a CI budget, and no rerun/log rewriting was done to improve it.

### Complete actual checks and bounded microbenchmark

Final unchanged-command Core full `build/schema-validation/bin/python -B scripts/check.py` passed **106unique Swift tests(old93+new13)+86Python(62+24),0failure/0skip,6.166s**, original parsed-codec-complete-core.log. Boundary22Sources/5targets; protected original four production modules/DAG are unchanged. Root personally read that result and manually scanned source IO/clock/forbidden dependencies/static mutable globals0.

Required full existing J5 command `build/schema-validation/bin/python -B scripts/check_integration.py --evidence ../build/j-main-cont/k/parsed-codec-complete-integration` passed all **19commands,23.095s**, source/compiler caches warm/incremental. This retains17original applicable scenarios/35steps/50assertions,13behavior-negative suites,13wholephysicalNA/T25motor-only single-stepNA,8main-origin checks/9authority-manager checks, original checkpoints/codec and real SDK-lostack/approval/parserpositive/nonmotorundo/noIO auxiliaries. Raw revision260 is correctly the precommit HEAD while these exact support-source SHA were dirty; it is not falsely relabeled as a future commit. Final Gitblobs are mapped to those tested bytes below rather than redoing the suite solely to change metadata.

One already compiled, generated **synthetic codec-only** microbenchmark uses one12,441Bopaque input×200, prepared once and checks identical full encodeInput bytes, no host/native state or business engine. Original parsed-codec-oracle/microbench.json:

| Actual phase | Seconds |
|---|---:|
| legacy Data decode |0.706179|
| strict raw→AST |0.343832|
| AST semantic body only, prepared input |0.004389|
| strict raw+AST semantic body |0.374424|

The benchmark clock is external test-artifact ProcessInfo.systemUptime, not a new Source clock/API. This does not extrapolate host replay or CI≤300. B/C must compare their same preserved **complete** CI raw archive against actual old49ad Data canonical bytes, retain full current/cold typed comparison and original native differences, then run their own exact-SHA CI. K's source must first be reviewed, remotely reachable and exact macOS/Linux CI green before locks advance.

### Scope and source identity

Final changed paths are only SchedulerTraceCodec.swift(additive23lines), new SchedulerStrictJSON.swift129lines, new SchedulerParsedCodecTests.swift216lines, new docs/scheduler-parsed-json.md, and a link appended to docs/scheduler-candidate.md. No root commit, branch/worktree, hardware, GUI, host/SP/lock, J5 cleanup, schedule-policy/production API or CI workflow changes. Source hashes are StrictJSONa9d67b6e… /Codec098692b4… /Tests c40ea1c7…; exhaustive file SHA/oldprotected byte comparison/actual106Swift names/oracle details/mutants/microbench are in parsed-codec-scope-proof.json. Root's independent preliminary proof is supervision/k-parsed-codec-preliminary-personal-proof.json. This complete local group is now submitted for final blob review; no new remote/Linux CI/budget is claimed before approved push.

Complete parsed-JSON support committed locally after fetch as **`8c8b58e48b3c2a8239ce882821ee3edeefb99ec7`** (`perf(conformance): add strict parsed scheduler inputs`),5paths/454insertions/1deletion; tracked worktree clean, not pushed. `parsed-codec-scope-proof.json` now includes all five exact Gitblobs matching tested SHA256, protected-scope zero diff, old93test bytes, actual106Swift+86Python/full19J5 results and complete1090old49ad comparison. Precommit raw metadata remains260 by design; it has not been rewritten to imply the new commit already ran remotely. New exact macOS/Linux CI and host full-archive adoption/budget remain pending root final review and authorized push. The only timing inconsistency is preserved/qualified separately, not silently corrected or retested.

### Parsed-codec support pushed; exact CI delegated to root

Root formally accepted all5paths/final Gitblobs/tested SHA, protected64original files,1090oracle records,106Swift+86Python/full19J5 and four real mutants (personal proof k-8c8b58-parsed-codec-personal-proof.json). With explicit approval K checked clean status, fetched origin and confirmed no remote advance (origin260081a, HEAD8c8b58), then normally pushed main **260081a→8c8b58e48b3c2a8239ce882821ee3edeefb99ec7**, noforce/tag/Release. HEAD=origin8c8b58 and tracked tree clean; Sources remain frozen.

The first read-only `gh run list --commit 8c8b58…` query hit api.github.com TLS handshake timeout after successful push (initial parsed-codec-ci-list.json is the empty failed-query artifact). This was a metadata-query failure, not a CI rerun or a product change. A second read-only query's own stdout/stderr files are kept separately. Root independently read exact **run44042199969**, head8c8b58, created2026-11-17T07:53:36Z/in_progress, and explicitly took over final CI waiting/n核 so K can release the active slot. No final CI success, Linux result or≤300budget is claimed in this handoff; root will check original metadata/dualplatform/final created→updated before allowing B/C lock adoption. K has not rerun the workflow or started another optimization group.


### 监督补记：8c8b58精确CI最终通过（2026-11-17）

监督独立gh核run44042199969，精确head8c8b58e48b3c2a8239ce882821ee3edeefb99ec7，macos/linux及overall全success，07:53:36Z→07:55:21Z整105秒；原metadata/full job log在build/j-main-cont/supervision/ci-k-8c8b58.json与k-8c8b58-ci-full.log。实际两平台各106Swift（含13新case）与62+24=86Python通过；Core mac14.320秒/Linux9.802秒。各19 integration commands全部exit0，mac31.764912542秒/Linux24.051630332秒；实际上传完整artifact已下载至supervision/k-8c8b58-ci-artifacts。监督亲读两complete summary：under_test_kit均精确8c8b58，17P/13wholeNA、35适用操作/50原assert、13真实坏路径exit1保持，fixture546f同字节。此次四seed与两scratch入口均已存在，是source/compiler-warm，不能冒260那次真冷结果。Root proof k-8c8b58-parsed-codec-personal-proof.json已映射本地五blob/1090oracle/实际全CI与artifact。无rerun/断言或预算豁免；据此才释放B远端完整锁升级，不代B性能/最终CI签收。

## Exact-token memo experiment NOT ADOPTED; repository restored to accepted8c

Root authorized a narrow Conformance experiment after f6bCI742s: only per-parse exact raw Data→String/Double successful-value memo, no public API/policy/oldData/encode/candidate/diff/production-four-target change. Prototype used2048joint entries/128KiB conservatively accounted payload (String2raw, Double raw+8), rawtoken>1024notcached, noeviction/shared/global/error caching. Every grammar/UTF8/depth/size/duplicate/finite/tail check remained. Internal pure facts reported actual bounds/hits/conversions/skips, without a public switch or budget override. Eight new tests covered exact reuse/UTF8/escape spellings/±0/type distinctions,2048cap, exact128KiBfill+next reject,1024/1025raw boundary, fresh calls after success/error and32concurrent isolated calls. Initial new test used nonexistent Data.replacingOccurrences and produced an actual compile red; only that new test was corrected to Data.replaceSubrange, original logs retained.

Functional evidence was complete: **prototype114Swift(old106+new8)+86Python,0F/0skip,5.609s** in memo-complete-core.log. All original106test files/methods remained unchanged. Full existing J5 **19commands,22.490s**, all original17/35/50/13behavior-negative suites/13wholeNA/T25motor-stepNA/8origin/9authority/checkpoint/codec/SDK/approval/history/noIO cases retained in memo-complete-integration/. Raw metadata correctly says precommitHEAD8c with dirty prototype support bytes, not a new adoptedSHA. Same1090frozen corpus versus real8c implementation had0Data/strictAST fullerrors/acceptance/canonical-byte differences; actual49adData reference also0diff. The full Frozen8c Package/Sources/Tests were checked against Git8c objects. No host/reducer/MIDI/GUI replay was run by K.

Seven isolated actual source mutants compiled and failed unchanged focused assertions (not fake unequal objects): originalbool→number/lost-0/normalizedUnicode/omittedrawgate plus truncatedrawkey, removedmemo bounds and deliberately shared cross-call state. Each exit1 had a real XCTest failure; source before/afterSHA/diff/full logs/commands/results are retained in memo-mutants/. Monotonic and wall measurements were both captured and aligned at~14–17s per focused build/test. No prior timer anomaly was concealed/retried.

Performance evidence did **not** justify default adoption. memo-evidence/verification.json is a single fixed frozen8c/current syntheticcodec run, full canonical bytes equal in every case; numbers are wall seconds/user CPU seconds and whole-process Darwin peakRSS bytes, not memo payload:

| Input/repetitions | old wall/userCPU | prototype wall/userCPU | Observation |
|---|---|---|---|
| repeated14,197B×100 |.252117/.242025|.230845/.227436|small improvement;1341hits/19conversions,316Bmemo payload |
| all-unique6,287B×100 |.105180/.103786|.140891/.139255|regression;0hits/610conversions |
| budget-spill205,097B×30 |.138015/.134631|.198359/.192161|regression;0hits/137limitSkips,129193Bpayload |

Root then allowed exactly one necessary representative codec-phase test, not another matrix or host replay. From the already-preserved canonical fileSHAf5c8e1415d0fe5d647ea6d4b60b0c98600e160238f7f9a1a2c1fdf26ad616d47, original raw lines were preserved and acceptance/full canonical bytes first checked equal on both real implementations:

| Fixed real raw /200repetitions | old wall/userCPU | prototype wall/userCPU | Facts |
|---|---|---|---|
| maxline1570 gate29,508B, SHA91bff938d85870f1c2372386826ad473602a460a21d3c473c9283d61e3b081f1 |.830791/.822259|.820246/.812357|only~1.3%wall difference;2483hits/253conversions,4848Bpayload |
| first initialize314B, SHA3489dce9f9899702c8ea9a4780b64ca3852b3dcb13ddeeff8f6f2dcd41a1724e |.009137/.008990|.010857/.010674|regression;7hits/22conversions,493Bpayload |

Representative processRSS was~8.5–8.7MB; synthetic processRSS~8.1–10.0MB. None is a128KiBRSS promise. Sources/commands/raw identities/full results are in memo-evidence/{representative-identities,old-representative-results,new-representative-results,representative-verification}.json. The earlier lexical2736token/253distinct count was only potential reuse, not a speedup claim. Current local sample and cloudphase facts stay distinct; no cloud CPU or≤300prediction is fabricated.

Root explicitly decided **NOT ADOPTED**: tiny representative max-row difference plus lower-repeat/unique/spill regressions cannot turn correctness-green into a default performance improvement. Per the approved conditional rollback, K archived all three own changed/new files and binary patch before restoring only the exact two tracked files from accepted8c Git blobs; the sole new test was moved intact to the archive. No reset, checkout, stash, clean, branch/worktree, history rewrite, commit/push/new CI or outside-owner modification was used. No extra checks were rerun merely after restoring a byte-exact previously signed-off tree.

Archive **build/j-main-cont/k/memo-rejected/** contains own-files/Source129→189line prototype SHA c68bd482dc29441bc6c1861fd36ff229603725000f9e0fa737cdd3664d85f0fd, exact new8test fileSHA842fd30a3f37e36146ea75e634fbb0170958686862663cf73315d9fa79e74f7f, own doc, tracked.patch, reconstruction README and complete manifest. Existing result logs/binaries are left untouched in sibling memo-evidence/ and memo-mutants/. `manifest.json.restored_blobs` independently compares worktree git hash-object with accepted8c:file object for both restored paths; the new test is absent from the product checkout. Final **HEAD=origin/main=8c8b58e48b3c2a8239ce882821ee3edeefb99ec7, tracked tree clean**. Actual adopted8c has106Swift tests and prior signed-off CI; prototype114test evidence is explicitly experimental/unadopted. B/C continue green8c and are not blocked by this rejected experiment.

## J-FINISH K 文档草案（2026-11-18，待监督批准）

- 开工 status/fetch 干净，HEAD=origin/main=`8c8b58e48b3c2a8239ce882821ee3edeefb99ec7`；未提交、未推送。
- `docs/scheduler-differences.md` 收录已裁定的桶共用、同步确认与权限撤回差异；调度不切，触摸/层/电机与B回调线性化留适配层，归属未知继续未知。
- `docs/feedback-runtime.md` 与 `new-device.md` 补新设备所需的payload/scope/完整原始证据/新鲜门禁/发送与回执、精确提交的分层证明；README加索引。
- `docs/extraction-measurements.md` 按KIT_PROPOSAL同方法测固定B297dbc1/Cf8dc367；C尚未切换，明确是收尾准备快照。
- 原四组完整文件相同均0%；字面仅绑定6行，B 1.22%→1.04%、C 1.90%→1.70%，其余0%；比例变化来自分母增长，不宣称删掉重复或语义重复度下降。
- `build/j-finish/k/{measure_duplication.py,duplication.json,docs-scope-proof.json}` 留完整SHA/逐文件行数哈希/匹配行/纯docs范围；`git diff --check`与全部本地链接通过。
- Sources/Tests/scripts/客户端/集成图/Package/CI零diff，未重跑已签影子/全测，未连接设备、未改锁或资格；无根提交。

## J-FINISH K 文档推送与精确CI（2026-11-18）

- 监督已审五份docs并批准沿既有纯文档先例免重复本地全量；提交前status/fetch确认无远端前进，Conventional Commit `0d3cdd421d424bb24274b973afb41064414865ca` 正常推main，HEAD=origin/main、工作树干净。
- 精确提交 Checks run `44135096132` 全部job成功：Linux 89秒、macOS 88秒；created 17:16:10Z→updated 17:22:42Z，整套392秒，**功能绿但300秒预算未达**。
- macOS job实际17:21:13Z开始，距run创建303秒；排队计入预算，未豁免。逐步原始API与时长存 `build/j-finish/k/ci-{run-final,jobs-final,summary}.json`；未重跑/取消CI，不改Kit继续优化。
- 纯docs不要求宿主升锁，不阻断两宿主F-1；调度不切、无产品/锁/资格变更。完整Git blob/受审文字同一性在 `docs-scope-proof.json`；无根提交、tag或Release。
