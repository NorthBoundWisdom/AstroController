# J6 两宿主接入设计清单（只读，2026-11-17）

状态：A的设计建议，供监督/B/C在主线完整切换后拆任务；**本稿没有实现宿主、没有更改任何产品/锁、没有运行GUI/服务/测试/MIDI**。共享已固定 `5ffbac79699505a76298172e8e6f28f7de3df88b`、精确CI78秒通过。J3继续SP12ba，不把下面工作混入影子对比。

所有以下 **B:** 行号取自已推Git对象 `BCR2000Dev@36692f1422b0c3952f9048847a0bafd65421bc72`；**C:** 取自 `XTouchCompactDev@5593d7b448fb2c33ddb586badceb499a79a261d9`。两工作树都有J3未提交改动，**未把其WIP作为事实依据**。只读导出与逐文件SHA/行数在 `build/j-main-cont/a/host-design/{BCR2000Dev,XTouchCompactDev}/` 和 `manifest.json`；实施时须在完成J3后的已推新基线重新定位这些接缝，不覆盖WIP。

## 1. 先分清三个模式

|模式|开关建议（均是建议，未实现）|来源/能力/默认保护|
|---|---|---|
|发行版实体服务的自有虚拟端点演练|两host统一 `--owned-virtual-rehearsal`，启动不可变；与真实端点选择/禁设备诊断/Debug注入互斥|仍走hardware安全合同，专用不同profileID，contract1.5 + `session.owned_virtual_rehearsal`；不依赖retention。发现cap与持续log/ready `owned_virtual_rehearsal=true / physical_evidence=false`。不是physicalUSB/实体资格；拒remote input/renew/reset，禁止生命周期发包。|
|独立输入保留|两headless及显式GUI endpoint用 `--surface-input-event-capacity N`，1…65536、重复/非法拒绝|只开时加 `events.input_retention`+`input.independent_sequence`、host显式profile升版/epoch、contract1.5、一只读工具。不开保持simulation1.3/hardware1.4旧发现/七descriptor/schema/error/默认目录bytes。|
|GUI内虚拟控制台给CLI显示|建议 `--gui-virtual-surface` + 新专用凭据FD/ready选项，默认关；与任何hardware launch选项互斥|**source simulation**，不是hardware演练cap；实例必须永久Mock-only、零原生MIDI工厂。独立display-scope listener或明确独立凭据scope，不能把GUI既有全权Keychain bearer给CLI。只读/反馈，无参数/输入/renew/reset/设备管理/电机工具权限。GUI canonical参数owner唯一。|

不能把“首次连物理后再筛选”“名字是Virtual”“本机环回”或上面的cap当作端点所有权证明。生成虚拟端点后只保留创建API返回的ref，连接/发送/重连/清理都只用这些ref；任何时候不调用全局endpoint枚举或按名字匹配，也不允许运行中退回普通factory。虚拟显示destination回调只计receipt，不回灌输入；输入peer由同一进程私有脚本/继承FD驱动，绝不新增远程hardware-input工具、可写脚本RPC或公开MIDI目标。

## 2. Release owned-virtual：具体工厂与安全接缝

### BCR

- **入口改点**：`Sources/BCRProviderService/ProviderService.swift:18` Options；`:58` source、`:130` hardware-profile约束、`:156` output策略、`:254` help、`:398–438` factory。目前hardware普通分支 `:429` 直接`CoreMIDIService.start`，Debug脚本分支`:406–427`明确Release拒绝；不能把该Debug env开关放宽到Release，也不能先创建普通driver再改selection。
- **不能复用原生枚举后端**：`Sources/BCRCoreMIDIDriver/CoreMIDIService.swift:127` makeTransport，`:553–612`建立ports并reconnect，`:691–762` reconnect会`MIDIGetNumberOfSources/Destinations`/resolve/连接；`sendBytes`也走原route。为演练新增独立 `OwnedVirtualRehearsalSurfaceDevice: SurfaceDevice`（命名建议），factory在`:404`之前按不可变模式选择；不需要BCL/预设读写/管理API，不初始化CoreMIDIService。只创建自身client/source/destination/ports，以返回的source ref接input port，以返回的destination ref接typed显示，销毁只dispose本实例refs。
- **保原业务/安全链**：仍组合原 `SurfaceSession` (`ProviderService:439–449`)，`hardwareLifecycleFeedback:false`原样保留`:443`；新factory不生成伪初值，不种hardware inputs，connected后未知仍未知。私有peer给普通设备输入后，经原接收/parameter owner/HardwareSurfaceControlAdapter记账。BCR `--hardware-output write` **且** `--allow-surface-feedback`+gateway permission才允许显示；`HardwareSurfaceControlAdapter.swift:194–239` 的current canonical core/per-request receipt/J7重入保护不复制绕过。
- **模式不可逃逸**：现`gateway.onSelectSource` `ProviderService:452–459`在native不存在时有守门，但演练新factory必须单独永久锁source；不要把`usesTestDouble=true`借作放行hardware的条件。演练中所有source/endpoint/preset/config权限仍按旧最小集合关闭，若发生解释变化换epoch/撤销显示，不重连真实端点。`includeDeviceAdministration:false` (`:450–451`) 保持。脚本不能调用CoreMIDI枚举、BCL、预设或任意原始目的端口输出。
- **声明**：`HardwareSurfaceControlAdapter.swift:40–76` profile为`bcr2000.hardware/1.4`；保缺省原样，新mode显式给如`bcr2000.owned-virtual-rehearsal/1.5`，cap及capacity注入session所有重建点；不能把普通实体profile改名/升级或把candidate资格升为合格。

### XTouch Compact

- **入口改点**：`Sources/XTouchSurfaceHardware/HardwareMain.swift:109–180`参数/互斥、`:182–187` describe、`:211–231` factory、`:263–282` startup/ready、`:287` maintenance。`--device-access disabled`是永久零设备诊断，保持不变；新增演练应与显式enabled/disabled选择及`XTOUCH_HARDWARE_TEST_*`互斥，Release仍拒Debug脚本，不用环境变量伪装这项正式模式。
- **不能复用`CoreHardwareMIDI`**：`HardwareMIDI.swift:55`创建client，`:102–118`按名字全局枚举，`:125–159` drain和每次send都会再次枚举。即使配置唯一自有名字也不满足零枚举。新增`OwnedVirtualHardwareMIDI: HardwareMIDI`，不经过`CoreHardwareMIDI`；factory须在调用`deviceAccess.make`的enabled closure前/内部明确独立分支，证明普通factory counter=0。可复用`HardwareMIDI`协议`:20–27`与纯codec，**输出签名继续只接受`HardwareDisplayMessage`**，不添加raw MIDI/PC/motor方法。
- **保原display边界**：`CompactHardwareSurface.swift:15–32`初始化/transition、`:36–57`可信receive；`:62–83` displayPlan只产buttonLight/ringStyle/ringDisplay。保持observed layer来自input、层未知拒display，不能让演练脚本或MCP feedback声称层已知。`HardwareMain:337–361`远程input/renew/reset固定拒绝；仅peer入站通过receive。`:340–351`预算花费/发送/commit规则和origin pin保留，连接/重连/退出无新display。
- **复用结构证据**：`HardwareDeviceAccess`与`DeviceAccessAudit`现用于disabled模式，建议audit给演练另明确mode，计virtual create/connect/sends与source/destination enumeration次数；不要把正常虚拟创建计成“零CoreMIDI创建”。必须断言`physical_factory_calls=0/global enumeration=0`，启动ready前/重连/cleanup的send均0；输入脚本在ready与显式私有步骤后才生成输入。`HardwareMain:24–47,85–106` ready文件inode所有权/退出清理原样保留，不能无条件删别人的文件。

**Release验收要求**：真正release binary+显式flag，与普通Release默认分别黑盒。对factory shim的任何普通factory/全局枚举调用设会失败的负控；自有refs泄漏/endpoint被替换须失败，不按名字找替代。证明可把实体服务完整现场清单的只读/拒写/显示/断开步骤在演练上跑完，但报告始终physical_qualification=false。此稿没有运行上述验证。

## 3. retention：每个host要补的完整通路

共享API已存在，host不要复制FIFO或把旧events过滤成输入流：

1. parser在旧工具之外分派`SurfaceControlInputEventsTools.parse`；认证/读权限在前，调用`core.inputEvents(expected:afterInputSequence:limit:at:)`；新read不consume任何输入/feedback/renew/admin额度。旧七switch与错误优先级不要插入新gate。仅cap启用时注册一个`readOnlyHint=true`的新工具；cap关闭时不列出、不变旧catalog字节。
2. **B**：`BCRSurfaceControlAdapter.swift:94–120` init和`:230–257` refresh/reset；`HardwareSurfaceControlAdapter.swift:94` init、`:118` context rebuild；`SurfaceControlMCPModule.swift:11–47,51–74`注册两模式；`ProviderMCPModule`仅传options；`MCPHTTPServer.swift:380–399`非owner reads白名单/visibleTools必须**按本次会话cap**接受新read。当前display list为3reads+feedback，启用后仅+1；operator旧3reads+input/renew亦仅+1。不能为了scope方便给display owner/parameter工具。
3. **C**：`CompactSurfaceSimulator.swift:50–68` init、`:304–328` reset/selectLayer重建要带capacity+profile选择，别在换层静默丢独立区配置；`CompactHardwareSurface.swift:15–32`初始化/transition同样。`SimulatorMain.swift:189,248–282`模拟分派与`HardwareMain.swift:316–361`实体分派各显式加旁路；`CompactSimulatorTransport/SurfaceClientCredentials.swift:8–16` scope.read白名单新增read仅在注册能力可用时；transport/调用者不能选writer_id。
4. 回归必须同时证明旧events仍会因feedback得到原`event_gap`、新read不丢accepted/ignored/expiry；输入自己超过N仍`input_event_gap`；silent renew不多事件；分页中CAS高水位不倒退；换epoch清两区/未知不复活；默认catalog不增、开启精确+1、hardware远程零注入/零机构输出。不要把换成InputEventCursor当SDK默认行为，消费方显式选择。

## 4. GUI接入：B可复用adapter，C须canonical port

### B：直接引用当前GUI参数owner，不另建session

- GUI现在已有唯一`SurfaceSession`：`ConsoleDeviceWork.swift:250–265`将同session交给MCPController；`MCPController.swift:115–130`创建AgentControlService/server；`:296` ProviderMCPModule默认调用**没有enableSurfaceControl**。`BCRSurfaceControlAdapter.swift:94–120`只持该surface引用加control journal/observer，`:523–553`反馈走`surface.setSimulationDisplayFeedback`而不写参数；这条生产adapter适合复用。不要另起headless ProviderApplication/SurfaceSession/MockSurfaceDevice服务“镜像GUI”。
- 建议单独GUI virtual display endpoint：显式launch mode提前选择memory-only stores、无设备MIDIService、`startsMIDI:false`，把已有session传adapter，权限`.input=false/.feedback=true/.reset=false`、gateway不开device admin/业务工具。已有HTTP display-role限制`:380–399`与`SurfaceClientCredentials`可复用，CLI只拿display token，owner/operator不暴露。既有GUI Keychain bearer、设置与普通端口/catalog不变。
- **只设startsMIDI=false仍不够作永久安全证明**：`ConsoleDeviceWork:250`仍创建普通CoreMIDIService对象；`ConsoleConnectionWork.swift:119–127`直接commitEndpointSelection会保存并start，`:131–147`selectSource可直达session，不全经canConfigureMIDI检查。新模式注入无原生factory的Null/Mock-only MIDIService，关闭endpoint/preset/source操作并在真正send/source commit处再核不可变mode；任何UI/旧MCP/直接方法试图切hardware先撤销新listener、rotate context/清overlays并拒绝，不能只灰按钮。
- 原`--mcp-token-stdin` (`BCRAgentConsoleApp.swift:159–170`)只是单个64hex全权GUItoken，不是display scope。新GUI模式用单独角色凭据FD（可复用owner/operator/display记录，但只交display给CLI），与旧stdin选项互斥；不读Keychain/剪贴板、不保存secret。`ConsoleDeviceWork:429–430`不启动connectionWork；不要通过Debug integration fixture做Release功能。

### C：不能把standalone simulator挂到GUI旁边

- **事实**：`ConsoleModel.swift:173–184`的session/mock是GUI权威，`:186–218`初始化/输入callback；`CompactSurfaceSimulator.swift:10–12,50–67`却**自己新建session和mock并load/reset配置**。把它另起HTTP服务会有第二份参数和屏幕，哪怕定时copy/snapshot也不成立。可复用profile/地址解析/纯display编码形状，不能复用整个持值composition。
- **额外语义差异**：simulator `:174–182`专为standalone实现momentary parameter-touch，`:204–234`expiry也走该特殊行为；静态profile `:28–35,70–99`会宣告touchHold。GUI没有证明同样的lease-rest业务语义，不能直接照抄hold声明或让它改GUI参数。建议新`CompactGUIVirtualSurfacePort`仅读/改ConsoleModel已有session/mock，另持SurfaceControlSession的日志/显示意图（不是parameter store）；GUI自有simulation profile（例如`xtouch.compact.gui.simulation`），从当前canonical配置派生mapping，去掉未证明hold/holdcap，独立ID/version防混同standalone。host生成/携带该GUI专用`--mapping PATH`，不要偷偷扩大shared bundled map allowlist。
- **接点**：新port `readContext/snapshot/applyDisplay/observeCommittedInput`只在MainActor。UI虚拟手势已经经`performMockGesture` (`ConsoleModel:1041–1044`)和`:1136–1161` canonical receive/revision guard处理，journal应在那里按真实accepted/ignored结果记`source simulation/origin interface`，不能把任意parameter change或`observeMutation`映成物理/输入事件。feedback在`:287–299`同类`session.setDisplayRing/Button/Fader`的**当前GUI session候选**上应用、只喂当前mock；用`:172–180` canonicalSessionRevision防重入，整页/权限/源检查后原子提交。不调用setParameter、不调用session.receive、不更改业务值；调用后从GUI实际render数据验证灯/环，而不是只核HTTP返回。
- **路由/最小scope**：现`ExternalServices.swift:56–95`tools/list只有旧console/业务plugin工具，没有surface_control；`:110`旧set_parameter权限不是display权限。`LocalMCPServer.swift:49–85`可复用loopback/ready，但`:105–108`仅单token认证，不能把新的display token送进旧`routeMCPRequest`全权dispatcher。建议单独LocalMCPServer实例+只读/feedback dispatcher/凭据scope，独立port、所有callback落同canonical port；不要在MainActor调用阻塞式`LoopbackHTTPServer.runAuthenticated` (`CompactSimulatorTransport:99–114`)。
- **永久Mock-only**：`ConsoleModel:203`普通CoreMIDIService惰性对象，`:308–312`startsMIDI false时select当前是no-op (`CoreMIDIService:74–75`)，但这只是启动行为；`useHardware` `:315–338`、endpoint/select/observation/恢复/后续start路径须受不可变virtual-only gate保护，拒绝前撤销listener/轮换身份，注入永不触及CoreMIDI的服务，避免未来启动路径旁漏。`XTouchCompactApp.swift:38–65`必须在构建model前验证新flag与hardware-observe/control冲突，并用临时/内存store；现`:23` Debug MCPIntegrationCommand/`:16–29`no-AppKit server不能当真正Release GUI直连证据。

**两GUI的验收重点**：实际Release GUI窗口下启动显式endpoint，真实SDK ZIP CLI直连该URL+instance，真实canonical GUI参数/输入事件与显示投影同源，反馈前后parameter字典/accepted inputs不变，source切换尝试不会创建MIDI client/枚举/连接/发包，默认启动catalog bytes保持。CLI正常/失鲜/信号清理与服务拒绝/真实丢TCP回复都要有caller JSON非零，不把“GUI截图/离屏Core测试/另起headless fake”当CLI直连通过。shared已有真实caller清除失败回归可复用思路，不能因此省略host actual端点。

## 5. 协议、身份与FD/ready的真实现状

|入口|实际代码/可复用值|接入注意|
|---|---|---|
|B两server|`BCRMCPAdapter/MCPModels.swift:6–8`：legacy2025-11-25/current2026-07-28；`MCPHTTPServer.swift:340–341,575–576`：`BCR-Provider-Id`、`Mcp-Session-Id`；GUI另`X-BCR-Source`及`x-bcr-require-source` (`:330–334,572–575`)|shared CLI已支持`--protocol`与`--provider-id ID --provider-header BCR-Provider-Id`；ID应取本实例ready.provider_id，不是固定host名。旧GUIsource header是mock/hardware，不是shared source simulation/hardware，不能当provider身份。|
|B headless ready|`ProviderService:490–501` stdout JSON有provider_id/url/pid/source/hardware_output，**顶层contract_version1.0是Provider版本**，不是surface版本|新GUI/演练ready只在显式mode追加`surface_control.expected`/实际contract版本、profile、mode marker，或另读discover取得完整identity；不把Provider1.0改成1.5。原默认ready bytes不改。B旧GUI只有endpoint属性`MCPController:170`，需要显式GUI ready通知/私有ready FD/owned文件。|
|C headless|`HardwareMain:273–282`、`SimulatorMain:193–202` ready含surface_control.expected/url/port；ready文件O_EXCL/inode owner；`LoopbackHTTPServer:135–145`接受两protocol但无provider身份header/Mcp-Session-Id response|shared SDK legacy握手没有session header也可工作；不要给CLI猜provider-header。pin完整instance/expected。若新GUI将来加provider ID header，这是显式新endpoint行为，不把`XTouch-Source`当provider ID。|
|C GUI|`LocalMCPServer:38–42,71–78` boundPort/onReady；`:64`发`XTouch-Source`，`:107`接`xtouch-require-source`；`:198–200`Mcp-Session-Id。现Keychain入口`LocalMCPServer:216`，Debug integration token env见`MCPIntegrationCommand:9`|新Release virtual模式自己有专用匿名凭据FD与ready，不能复用Debug env token；URL就绪必须等onReady，不能拿设置端口当绑定完成。新增expected/profile/source取canonical adapter。|
|私有凭据|B角色JSON `BCRHTTPTransport/SurfaceClientCredentials.swift:37–68`；C `CompactSimulatorTransport/SurfaceClientCredentials.swift:62–103` pipe读取/64hex唯一性。sharedCLI `--token-fd N`只接**单个display token**|launcher把角色record留服务私有FD，把display一项放另匿名pipe给CLI；绝不把整JSON传CLI，不把token写argv/ready/log/截图。新专用GUI mode与旧stdin/Keychain行为分离；若新增--surface-client-tokens-fd为inherit FD，需严格FIFO/有界读取与关闭，未由本设计实施。|

## 6. 打包/校验器/版本断言的具体迁移面

- **B** `configs/package_provider.py:31–58`的`SURFACE_SDK="1.4.0"`、SURFACE_FILES，`:123–150`的runtime/test-only ZIP命名要在J6采用共享5ff后升SDK1.5.0；**SURFACE_CONTRACT缺省1.3仍不变**，实体default1.4仍不变。同目录`verify_surface_control_transport.py:236,253,259`硬编码SDK1.4需明确旧/当前版本测试scope；`prepare_f_candidate_attended.py:10,111`新生成清单应按本次artifact SDK元数据定位，不回写已有F清单。`package_provider`原固定UTC1980、0644、排序/deflate规则原样，保跨host ZIP字节一致。
- **C** `configs/package_surface_simulator.py:35–38,124–156`常量+AST单版本检查、`:201–236`manifest；`package_surface_hardware.py:47–68,184–195`SDK ZIP/manifest及default hardware1.4固定断言；`verify_hardware_delivery.py:28`、`verify_hardware_http.py:150,161`、`verify_simulation_delivery.py:37–41`均硬编码1.4，需要有明确allowlist/选择，不能简单读任意manifest版本就接受。default describe仍保持1.3/1.4，不因支持显式cap把默认manifest伪报1.5。显式mode的说明/采集与工具catalog可放独立已hash的optional-capability文件，若必须改manifest shape先提具体加法，别擅改旧manifest Schema。
- 新artifact应同时带旧`surface-control-diagnostic-capture.schema.json` **原URI/bytes**及新`surface-control-diagnostic-capture-v1.5.schema.json` **独立URI `urn:surface-control:diagnostic-capture:1:sdk:1.5.0`**；带四个`surface-control-input-retention[-hardware]-{tools,examples}.json`原bytes、当前SDK1.5/runtime四包（surface_control/conformance/diagnostics/panel_demo）及map数据、合同/版本说明；旧四fixture与所有旧tool schema原bytes。新rehearsal profile只能在显式describe/运行发现里，默认静态control-contract不得换成演练档案。
- RuntimeZIP仍只列上述四生产package，**不加`clients/python/tests/fixtures/sdk_1_4_0.py`**、tests/integrations、surface_control_testing或Kernel conformance。B旧`TEST-ONLY-surface-control-testing-*`、C旧`surface-control-test-support-*`都保持与runtime分离；主/嵌套simulation包SDK版本/ZIP源bytes及manifest一致，包外自检不偷import开发目录。
- C明确版本断言集中在 `Tests/BuildWorkflowTests/test_package_surface_simulator.py:101–111,140,166,266,309–339`；还有`test_panel_demo_packaging.py:32,53`、`test_runtime_sdk_isolation.py:20–24`。保原“ZIP名/嵌入版本/源bytes一致”“改ZIP名拒绝”“嵌入旧version伪造拒绝”“跨host字节相同”断言。建议将**精确1.4历史覆盖**移到真实冻结1.4 SDK/旧artifact受控fixture作用域（原方法体/AST映射和原ZIP hash），新1.5当前packager另加同等成功与tamper负例；不要只把断言中的1.4改1.5或让test读取同一新常量自证。冻结fixture要CI可读，不能依赖ignored旧delivery或改写oldSDK版本字符串。
- B本次Git扫描`Tests/BuildWorkflowTests`没有精确SDK1.4断言，delivery-index synthetic metadata还用1.3.0，这不是产品SDK版本依据，勿顺手改旧历史条目；真正活跃hardcode在上面的transport verifier与packager。所有原published附件/旧delivery目录不动；INDEX只在J8增新目录。

## 7. 文字与实施包的收口建议

本次固定已推对象的source/docs/config文本扫描：B的`v3`只见HardwareMap迁移注释、CONTROL_MAP历史版本与归档；C没有活跃`v3`字样。两headless help没有v3。**不能按旧任务描述假定仍有一条错help再制造修改**；J6实施后再对实际新SHA帮助文本核对，只修确认的活跃残留，历史迁移/归档/硬件验收文档不改。

B候选现有`unverified-four-role` staging明确ready=false（`package_provider.py:207–231`），`F_CANDIDATE_ATTENDED.md:31–38`仍是未资格的候选/固定profile1.4，不能因虚拟演练/SDK升版改“已验”或升级资格。新演练用独立profileID/实例，不复用candidate manifest当physical证据。已知手写地址问题B在H轮已有selected-map生成/check_handoff_addresses流程（`package_provider.py:21,321`），新说明继续用稳定controlID/本次所选map，不重新复制CC常量；C的MIDI_PROTOCOL是设备协议知识，不能把协议地址表全部当残留删除。确有新活跃说明改动由各host按本次代码/所选map生成并留diff，原fixture/硬件档案/学习map不动。

建议两host任务各自分三完整可编译提交组：①共享锁/SDK包/schema与显式retention全路由（保默认bytes）；②Release owned-virtual factory/immutable mode/日志与真实Release演练证据；③GUI canonical bridge+最小display endpoint+实际SDK CLI/caller证据和文档。先交具体接口/同一参数owner证明再实现GUI，不拆成一半影子一半切换。每组保真实旧红→新绿、默认catalog/四fixture/G6原bytes、全量/CI≤300s；A的只读稿不代替B/C测试或监督签收，切换/推送次序仍由监督调度。
