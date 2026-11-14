# G轮独立只读审查协助

日期：2026-11-16。审查者g_a，未参与B/C产品开发；此前只对共享库作G9/G8只读评估，无产品提交。本文不替代监督裁定。只读B/C源码、diff、原始日志/JSON/XUnit，未跑产品测试、未连接设备、未改产品/旧报告/Pipe或推送。开发时文件仍可能变化；以下SHA与行号固定所审版本。

## G-1可行性审计（基于BCR 813639f时的旧包装）

结论：**未发现“必须改变远程wire或旧磁盘格式”才能删除这五个旧模块/导出外观的硬阻塞。** 工作量大不等于架构上不可做；必须把确实属于宿主的UUID、错误呈现、Date与界面projection保留在外层。这里不是让开发删掉这些职责。

| 对象 | 真实调用/边界 | 可行迁移；必须保留 |
|---|---|---|
| BCRAgentCore/Exports.swift | 11个@_exported import，没有自己的算法；app与tests大量import | 删product/target，调用文件显式import实际模块。BCRAgentCoreTests测试target名字可保留，不必为了删module同时改runner inventory；禁止靠删tests化简 |
| BCRRobotDomain/RobotSimulator.swift:7 | ProviderApplication:68把binding.plugin包装，107构造后又取.plugin，201存回，251+命令；ProviderMCPModule:287取model | Provider直接用RobotPlugin及其simulator；UUID instance/controlToken与.handle(.start,at:0)留Provider composition，withLegacySimulationErrors围住初始化/命令/advance边界。模型/actual/snapshot直接shared，无第二状态 |
| BCRChassisDomain/ChassisSimulator.swift:7 | ProviderApplication:72/111/216/296+同理；ProviderMCPModule:302 | 同上；保停止/刹车/过期时advance而非误加acceptsWrites门，原wrapper对stop/advance不requireWrites有安全含义 |
| 两份SimulationModelCompatibility.swift:12 | RobotModel八字段、AckermannModel八字段，shared也同名同类型同var/let，合成Codable形状同；Actual/Snapshot本已alias | 直接shared model，旧wire字段不必改。模型validation抛shared SimulationError时，不能让reasonKey直接流出旧Provider接口 |
| BCRSimulationKernel/LegacyErrors.swift | code+英文message的精确旧Provider映射；DeviceControl.swift是UUID/token facade | error映射是外层职责，可移到已依赖SimulationContracts的BCRFoundation或Provider边界。直接shared Control；若进一步删Kernel模块，保完整旧message词表和ProviderDomainError形状。不把它们移到共享库 |
| BCROutputDomain/MotionSafetyGate.swift:5/30/74 | OutputController:80/119/194/345/397/412使用wrapper；Settings.limits持久化 | MotionLimit与shared字段完全同形，ParameterID本来就是shared alias，可直接shared读取旧settings。Controller直接ParameterOutputPlugin；同一runtime仍唯一可变状态。LocalizedError与legacyOutputReason/parameterID插值留UI/传输边界 |
| Output Date/link/OSC | ParameterSample.receivedAt是Date；shared为Double。JSONParameterLink默认UUID session；OSC wrapper默认/bcr/param/和/bcr/state/ | 网络/Controller边界作Date↔Double和UUID注入，production已有MonotonicOutputTransport通道可直接shared samples。直接shared OSC调用必须显式传旧/bcr前缀，保旧错误翻译，不引入新时钟域或重连行为 |
| BCRAgentDomain/AgentModels.swift:72 old machine | 源码生产唯一构造是ConsoleViewModel:254初始化slots，Mock实际状态已经BCRMockAgentHost中的shared AgentPlugin；CodexAdapter import旧域却未用它的类型 | 删除旧machine算法，默认slots由shared初态经host projection生成；旧transition矩阵/拒绝覆盖映射到shared policy，旧source兼容不是保留要求 |
| AgentSlot:25、state display/LED | host slot有AgentSlotID/name/statusText/Date、Codable；shared slot是Int/statusKey/PluginTime且不是同一Codable。BCRMockAgentHost:19/48/117、CodexAgentController:19和ConsoleViewModel消费 | 保明确UI/旧Codable projection，可放现BCRConfigurationAdapter（PluginHost已依赖）；state直接shared AgentRunState，displayName/feedbackValue与statusKey→本地化仍host呈现。不能把旧磁盘name/statusText/lastUpdated改成shared字段 |

测试迁移口径：旧AgentCompatibilityFacadeTests里的Date/name/text/Codable字段断言应转向明确projection；旧StateMachineTests的每条状态/进度/非法transition断言转向shared policy及必要host错误边界，列旧→新映射，不删除。SharedSimulationCompatibilityTests的实例隔离、UUID token、精确code/message、自定义model字段、stop后安全advance覆盖仍需保留，直接shared值+outer factory/translator测试；SharedOutputCompatibilityTests的限位/心跳/重启/旧诊断文本/实例隔离不变。AgentPrimaryAction旧磁盘enum形状、AgentSlotID范围、SurfaceConfigurationCodec/AgentBindingTranslation不因本项删除。

上述建议已发监督及开发B（仅建议，没有直接派发缺陷返工）。最终迁移未交回，本文没有声称G-1完成。

## G-6已提交实现813639f的常规路径审查

前黄金提交153cdb3548b819f0a609e3716f39d80256518d8c；实现813639f9670b676c1af14a34a55291caf5e3c1fe。完整3文件diff已读，未改既有安全tests；只新增FeedbackPlanTests。FeedbackScheduler.swift新增不可变message/origin/timing计划及dispatch决策；SurfaceSession移除immediateDisplayFeedback，显式1.4显示把synchronous作为计划属性，其余默认coalesced。observe抑制、原guard、candidate校验/rollback、transmitNow发送出口与flushFeedback均仍原路径。

独立读取并比较build/g/g6/{provider,gui}-{before,after}.json，原始JSON字节分别完全相同：

- provider capture SHA b444b5141a82fcf045ee0f3b2bbb5834ff70fdf1c4ca8557863034743ffccb6c：Provider1参数输出[176,81,20]、[176,81,21]、[176,81,22]、[176,81,10]；1.4显示[176,81,0]、[176,81,64]、[176,81,127]。
- GUI capture SHA3f865a5d2fb7d27145c4967a59ce963cb23ca6bb98d27c2cb4c2b4064895c3b7：[176,81,10]、[176,81,42]、确认重连后[176,81,42]；未确认连接/重连之间0新增发送。
- 追踪的golden fixture含末尾换行，故文件SHA与无末尾换行capture不同；前后capture匹配不是只JSON等价。两个追踪fixture从153cdb3到813639f没有改。
- 原始golden-before.log按逐Test Case有2pass/0fail；golden-after.log有10pass/0fail，含两黄金、plan决策、三hardware policy与四hardware surface用例。
- full-after.log总701/0fail/1skip，build/test-runs/run-3amvvddq/xunit.xml逐项检查：原6条FeedbackTransportEvidenceTests都pass、原3条HardwareOutputPolicyTests都pass、hardware四组合/可信输入/三写拒绝等均pass，唯一实体opt-in仍skip。原这些tests文件diff为空。

常规同步路径静态结论：旧canCoalesce谓词中的!immediate变成plan.timing==coalesced，source/policy/destination条件一致；synchronous没有消耗token、没有取消旧pending，这与旧行为相同。计划捕获origin后withWriteOrigin执行并defer恢复；queue/enqueue/drain/cooldown/refill未改。echo仍只在device.send成功返回之后engine.noteFeedbackSent(message,at:now())记录，失败/断开/observe不产生发送证据。没有新增生产发送出口。

### 尚待监督裁定的边界风险（不是已证实产品回归）

旧immediateDisplayFeedback覆盖显式display整个同步调用栈；新timing只传直接perform/transmit。如果SurfaceDevice.send或同步journal observer重入session生成普通反馈，旧全局flag会让该反馈同步发送，新默认coalesced可能排队。MainActor串行不禁止同步重入，withWriteOrigin注释也明确支持nested calls。实际CoreMIDI回调通常异步，可能不存在生产可达路径，但现公共device/observer API及替身允许同步回调；现黄金没有这个场景，也没有普通pending值+同步显示+flush的混合顺序场景。已仅通知监督，建议用未改旧实现的定向黄金或证明生产不可达，再裁定是否需要补强。本文暂不替监督给G-6无条件最终签收。

## G-6生产可达性补查

补查当前实际adapter后，未找到生产同步重入触发上述差异：BCRCoreMIDIDriver/CoreMIDIService.swift:129/134/137把底层回包提交Task @MainActor；send:213直接交driver发送。当前inputEvents的订阅链在MCPHTTPServer作stream通知，没有发现同步调用session参数/反馈写入。故上述目前是可注入SurfaceDevice/公开observer边界风险，**不是已证明的真实生产回归**；按当前外部行为范围是否接收仍由监督裁定，不能把“可能重入”写成已发生缺陷。

## C G-4 / G-8评估复审

已读0d523d755f93e0aa635db21d5c9cebf6a0c90de4全部产品/test diff及295026f952a64a3d6ae6c89100c59b2182d0beae的runner评估，未发现放宽安全或实际对外行为变化。

- ConsoleModel runtimeSleep默认仍Task.sleep250ms，生产节奏不改；LocalMCPServer默认仍Date.init，只把时钟从内部读取变为注入，ConsoleModel传同一wallClock。新预算边界测试固定100→159.999→160，证明60次接受、第61次拒绝、59.999秒仍拒、60秒重新接受。
- wait_for_state只调用读函数，predicate满足返回，不吞异常、不到条件时硬超时，不重做mutation。六修改进程用例是结果可见性、hold页、原有轮询、预算窗口恢复、CAS到期与预算到期；所有原显式断言保留。
- 真正无请求自主expiry用例`test_lease_expires_on_the_process_clock_without_any_request`保留1秒无请求窗口及event.time-deadline<0.3硬断言；单slow-drip、四并发slow、reader占用时长与0.5延迟上限均未改。不是把自主到期测试偷偷改成请求驱动。
- 仍有必要reader占用sleep0.5以及原60/s“慢主机跨窗口”的sleep1.1+旧retry/skip分支，未改；不能把本项表述成所有字面sleep已消失。当前完整输出该quota测试通过，唯一skip仍既有实机用例。值core未增加系统时钟；新增静态guard扫描当前flat core文件，不声称它能防御所有可能未来时间API写法。
- Swift TestRuntimeSleeper手动唤醒，测试明确断言两个250ms scheduler请求和第一次tick后的阶段，stop之后显式cancel continuation，不再靠100次真实sleep轮询。

读了build/g/compare_waits.py及waits-comparison/summary.json和每条raw log：同一个production simulator binary与SDK，旧测试源取git8209ad3，after取当前0d523d7，正确设置module.__file__以继续使用同一资源/入口；每轮是独立六例，不重试失败。3对原始墙时秒：before3.0286657919641584/2.8020151249947958/2.833449583966285，after2.555682833015453/2.56003424996743/2.557420875004027；中位2.833449583966285→2.557420875004027。六次运行每次Ran6 tests且OK，没有拿失败后的重跑替换数据；只说明本机同条件样本，不证明普遍加速。

g4-fixed/commands.json全套实测：workflow4.538956833s、Swift7.302611208s、integration28.380013458s（55pass/0fail/1既有实机skip），全部exit0，其他build/format也过。与baseline完整命令总墙时42.780043208→40.221581499s的比较保留增项差异（workflow82→85，Swift346→347），不是等case纯runner开销断言。

G-8只作评估保持SwiftPM路径合理：X混合Swift Testing/XCTest，没有本地脚本按case起新native进程；Python真实进程隔离必须保留。B runner原生XCTest标识/xcrun不能直接替代X全套，未强行迁移。F起点CI格式早失败107秒不能拿来作同工作量baseline；C文档清楚用先全绿G0/G5 CI与最终CI对比，此处等待监督最终gh精确SHA结果，不提前宣称已推或CI通过。

## G-6普通同步重入已实证与c57221f复审（尚未最终签收）

补审c57221f332a1f8e357c9d8b060133c1e16ebed80完整生产/测试diff及`build/g/g6/reentrancy-comparison.json`、`reentrant-e615-final.json`、`reentrant-813-final.json`、`reentrant-fixed.json`。原先仅列风险的普通同步重入，现已由同一假设备test在e615与813源码快照实证差异，**它是可注入边界回归，不是实机已发生故障**。

三类callback(send、journal observer、publish)都先排队普通20，再显示64且回调普通参数33：e615即时64/64后flush旧20，共3条；813默认coalesced合并排队值，少一条。c572新增真实FeedbackBatchPlan(effects/origin/timing)及FeedbackPlanner批作用域，普通child从当前batch继承timing而保自己的origin；3类sent/journal/origins都恢复到e615，逐项JSON和原始bytes均相等。原Provider/GUI黄金仍相等，发送成功之后才echo的代码没有变。

**但c572当前用`batches.append`+`defer removeLast`恢复父plan，还有第二条尚未覆盖的legacy嵌套行为：** 旧Session Bool在每次显式display的defer中无条件false，而不是恢复parent。如果外层显示的同步回调内又做一次显式display，内层退出后的普通反馈在旧代码应coalesced；当前栈会恢复外层synchronous，可能扩大即时发送并保留原pending值。现3类golden只嵌套普通参数写，没有嵌套显式display，因此不能证明这条差异已关闭。已只通知监督，未直接派开发返工，待同一轮基线/修后真实捕获与实现裁定。

可保精确旧行为的设计建议是planner持有当前真实不可变batch plan（其effects/origin实际使用），进入替换当前plan，退出无条件清nil而非恢复parent；这样仍从plan产生child message，不回退Session专用Bool。此为建议，尚未实施/验证。不要“修好”旧quirk后再称对外行为完全不变。

## G-6最终嵌套修复c7c12b6：接受

正式复审`c7c12b6194e8c1bcb5c199b94b150af872ae2959`完整diff、6场景新旧原始capture、comparison及full log，接受。它保留真实`FeedbackBatchPlan(effects/origin/timing)`，planner从栈改为`activeBatch`：进入替换当前plan，退出（包括throw）无条件清nil，不恢复父plan，代码注释明确这是保持旧边界，不能“修正”它后称无行为变化。子消息仍携带当前write origin而不误继承batch origin。

`build/g/g6/nested-comparison.json`与原始三组数据已逐项核对：e615与fixed的6种callback场景原始JSON字节完全相等，SHA均`d30cf83a2b138fcdcb028da3e03c11dccb6eed84f77ec05bc9175383eac4e6ff`；813差异仅普通send/journal/publish三项，c572差异仅nested send/journal/publish三项。普通case保64/64/20；nested case保64/55/55。尤其nested_send journal顺序是55/64/55（与sent顺序不同），nested_journal和nested_publish的origin也不同，修后全部忠实保留，未仅靠相同条数判等。新golden扩展是把旧3项保留并加旧e615实录的3项，不删除或放宽原断言。

原始Provider/GUI两份before与`provider-nested-fixed.json`、`gui-nested-fixed.json`也再次逐字节比较相等，SHA仍b444b514...、3f865a5d...；旧153cdb3两golden没有修改。新planner不会消耗synchronous token，不变更先前pending、冷却、refill、flush及echo时间点；scope内publish回调也仍处于旧同步范围，inner scope结束后外层后续普通请求恢复coalesced的quirk已实测覆盖。

`nested-full-after.log`为703总数/0失败/1既有实机skip，原相关安全用例源码仍未改；targeted新旧golden与普通/嵌套重入全通过。当前未见G-6未修代码阻塞。这些回归和修复发生在允许注入的同步send/observer边界，不等同于已经出现真实设备故障；实际CoreMIDI异步路径的范围说明仍保留。最终推送和精确SHA CI由监督核对，不由本只读审查预先声明。

## G-1工作树预审（未提交、尚不作最终验收）

此节针对开发中的实际改动，不把早期编译错误或已经修改的草稿当作最终缺陷。正式SHA与全量交回后还需复核；未改B任何文件，所有问题仅交监督。

- ProviderApplication现直接持有binding里的RobotPlugin/ChassisPlugin值，UUID仍`UUID().uuidString`（无大小写规范化/解析重写）；makeRobot/makeChassis仍start at0。命令边界保先模块/权限检查，再各写命令requireStarted(acceptsWrites)，stop/disable/advance继续不加该门，故生命周期停止后的安全刹车路径仍可走。外层catch只把SimulationError译回ProviderDomainError；42条reasonKey→旧英文message逐项提取比对完全相同，未见错误优先级变化。实际state/snapshot/trace由共享simulator，不再包一层旧类型或复制算法。
- OutputController现直接ParameterOutputPlugin与共享MotionLimit/ParameterSample，保reference-Date→policyTime转换与独立monotonic receipt路径、Float32精确策略、stop安全timestamp和单一runtime所有者。OSC直接共享codec时显式传`/bcr/param/`、`/bcr/state/`；旧localized output reason函数体与原版本原字节一致。Presentation/Observation是名称/Date/错误文案投影，不持有第二个业务状态。
- AgentSlotArchive在PersistenceAdapter的私有Record逐项保id:AgentSlotID、name:String、state:共享AgentRunState、progress:Double、statusText:String、lastUpdated:Date六required字段；仍默认JSONDecoder/Codable，不给缺字段补default、不新拒unknown、不改变Date reference编码或AgentSlotID范围。live AgentSlotPresentation无Codable和状态机算法。get_agents改经Archive.json映射Record数组，编码字段与旧AgentSlot相同，不把UI新增形状直接暴露远程。
- 包与checker删六个旧target（含无额外业务价值的SimulationKernel），保历史测试target名，显式声明真实shared产品依赖。四层反向边、qualified import与未分类模块检查仍在；没有通过删负测或允许runtime→transport让迁移通过。
- 草稿中曾见共享allows函数自比，监督与开发已将其改为独立7×7旧策略期望集合；不列为最终未解问题。Agent projection曾把PluginTime默认当Date reference秒；当前改为显式lastUpdated Date传入，测试同时验证core.lastUpdated与投影Date，不再宣称一般单调时间可以猜成墙钟。
- 新HostOutputTiming helper的边界已交监督：真正用于生产的host构造/start与Date投影可以留下；不要只为旧tests复制无用旧API/决策分支到Sources冒充删除。当前仍在调整，按正式版本判断，不提前宣布G-1失败或完成。

## G-2拆分只读方案（不是实现或验收结论）

依据当前G1工作树的ConsoleViewModel.swift约2091行及Agents63行/Presets MCP106行。目的为给开发实施边界，未改产品。字段/方法行号会在G1格式化后移动，以方法名为准。

### 最小真实owner，不新建第二份运行状态

现有SurfaceSession已经唯一持有SurfaceEngine/参数/映射，ProviderApplication/BCRPluginRuntime已唯一持有业务plugin与时钟。不要为G2再造stored engine、参数字典或一套“view runtime”。可以沿用这些已存在runtime owner；若新建ConsoleRuntimeCoordinator，它必须实际接管组合/wiring/action-origin/indicator驱动，而不只是一个新名字的bag。

至少抽两个真正拥有状态与Task的`@MainActor`组件：`ConsoleDeviceWork`和`ConsolePresentationState`。ConsoleViewModel保composition、只读computed proxies和intent委派；不能只把原class方法拆到extension，私有状态仍全部留在它身上。

| 当前字段/方法 | 建议唯一owner | 注入/交互界面及必要不变量 |
|---|---|---|
| session、provider、mcp、output、feedbackSettings、codex、mockAgents，init内业务wiring(114–123/242–475) | 现有runtime对象；可实际协调的ConsoleRuntimeCoordinator | 同一个SurfaceSession给全部入口；同一个provider.runtime给output/mock/remote bindings，禁止复制参数状态。MCP只读slots仍Archive编码旧字段 |
| parameter/assignment/page/mock动作(926–1073)、Agents extension的interface/hardware/remote gate | runtime intent接口；VM只委派 | 保硬件origin不能批准真实Codex，UI approve才interface；不要把三种入口并成无origin的便利方法。UI选择不成为业务使能 |
| midi、canConfigureMIDI、endpointStore/selection/repair、midiInitializationTask/startingMIDI，startMIDIWithoutBlockingWindow、commitEndpointSelection | DeviceWork | 注入现MIDIService、同一Session、OutputController.stop回调、stores、ConsoleTiming.work；beginStartup原来立即发生，startWhenReady异步，不能多一次初始化或改变错误优先级 |
| connectionOfferTask、pending/declined prompt、startupTaskID/route、connecting/hardwareConnectionTask、observedHardwareGroup；offer/request/decline/connect/validateConnectionWork(1769–1923) | DeviceWork | prompt/token是存储值，不要在getter重建UUID。所有读写确认用同一route/nonce；300ms settle lane不变，MCP只能要求窗口确认方向 |
| displayReadTask/ID、verifiedDisplayNames、presetNumberEvidence/Memory、latestDisplayDump、displayProfile/store、pending number confirmation、selectedPresetNumber；refresh/resolve/confirm/syncRingModes(660–918) | DeviceWork（I/O观察与证据） | 接受真实dump、route与candidate证据，不把缓存/手输/session-only当uniqueness。输出给Presentation的是readonly观察/显示指令，不让它猜预设编号 |
| presetDump、preview route/map/config、presetOperationRoute/ID、pendingRestore、restorePoint/store、alignmentTask/supportDirectory；preview/apply/restore/backup/discard(1244–1768) | 同一个DeviceWork | 与displayRead/connection共用一个串行work owner，因为旧流程有cancel+await previous draining及跨任务nonce。preview map/config是不可变新鲜度证明，可保存；active map/config仍Session唯一权威 |
| configuration/hardware ProtectedJSONFile与migration flags/saveMigration、import/export | Persistence/Runtime边界；可留composition加载 | 旧文件codec/错误/backup策略不动。AppKit选文件窗口属UI入口，只返回URL或intent，业务install由Session。不要为了拆分新增磁盘格式 |
| selectedControl/followsTouch/visibleGroup、workspace panel preference、pendingTouchedControl/uiPublishTask、notice/dismiss、persistenceNotice | Presentation | 注入ConsoleTiming两lane与轻量store；visibleGroup最终仍调用Session.selectGroup，selection不覆盖learning。typed LocalizedMessage保留，不能提前本地化成字符串 |
| BCRDisplayModel/displayMarquee、displayRevert、deviceActivity/activityTask、hardwarePressedControls/pressTasks/started | Presentation（显示投影） | 120ms activity、80ms minimum press、180ms pulse、display transient等保持。activity on仍借Session帧合并，只有off独立发布；不可每输入多发objectWillChange |
| AgentSemantics/blinkLevels/blinkTask/blinkPreference、showAgentState/refreshBlink/updateBlinkTimer(2030+) | runtime/device indicator bridge，不是纯UI state | 它会Session.setIndicatorFeedback产生设备效果，应随业务状态变化运行而不随View渲染。可由runtime coordinator持有；一个blink任务、50ms cadence、steady无周期发送、旧7态/偏好不变 |
| PresetAlignmentState、HardwareConnectionPrompt等可见phase/进度 | DeviceWork的readonly state；VM computed | UI只渲染，MCP和窗口读同一对象，不复制两份phase。UI notice/touch/纯display仍Presentation，不让它反过来授权设备写 |
| waitForBackgroundWork/finishes | composition的work聚合接口 | 各owner暴露其真实Task handles，VM收集startup/offer/connection/display/alignment/frame；排除blink/notice/transient。不要返回新Task包装原Task，否则Set identity轮询永不稳定 |

### 关键交互顺序与不可改变的行为

1. composition先构建唯一Session/provider与已有controllers，再建两个owner，最后一次性wire callbacks并按旧顺序start。不要child init时自动连设备。所有MCP闭包保持weak可失效、原错误先后和立即返回+轮询phase语义，不改成等待整个设备事务完成。
2. Session.onChange必须先同步validateConnectionWork取消失效I/O，再原16ms frame coalescing发布UI。child ObservableObject转发不能造成每条MIDI双重发布，也不要保存第二份engine snapshot给MCP读旧值。
3. connectHardware的write fast path（没有previous display/alignment）原来同步selectSource，不能统一包进Task而改变调用后立即可见状态；read path需等取消的旧stream真正drain，再看route、param revision、config revision，晚到结果不能覆盖用户编辑。
4. displayRead、alignment、连接任务的cancel只是发取消，旧实现随后await旧任务以尊重设备还在发BCL；不要分成互不知情的owners同时开两条事务。完成清理只在operationID匹配时进行，旧任务不能清掉新任务。
5. withDisplayTransfer是token化重叠显示；begin/end的方向与counter必须保持，即使任务抛错/逆序完成。UI可拥有显示model，但写入门禁应来自DeviceWork busy/operation状态，不依赖一个可能滞后的UI副本。
6. preset preview的确认document/map/config不可变；write前保存restore intent，首ack必须持久、完整readback才install map；路由/配置/映射/learning任一变化失效关闭。旧内容比对/唯一性证据/手工确认资格不因抽class改变。
7. 不借拆分“顺手”新加deinit取消或自动重连；原strong-self/weak-self任务寿命与完成顺序需要保留。新callbacks避免形成runtime↔device↔presentation强引用环；不要用unowned替代原weak而引入失效时崩溃。

### 可独立测的最小新例与既有回归

- DeviceWork可用当前RecordingMIDIService、held snapshot/dump fake与相同SurfaceSession直接构造，无Window：request→pending零写；decline/换route失效；confirmed read遇param/config修订拒旧结果；confirmed write保同步fast path；preset preview零写、explicit apply原ack/readback流程。新增owner test只需证明独立构造与这些委派，原VM整合用例不能删改。
- Presentation可只给ManualHostTime、轻量preference stores及值型input上下文，无MIDI：info六秒边界/粘性error-action、最短press/pulse、display transient与transfer逆序完成、frame一批只发一次。现值类型BCRDisplayModel测试直接复用，勿复制其算法。
- runtime部分沿用现Provider/SurfaceSession/PluginHost/OutputController测试，再用现SurfaceAgentIntentTests证明硬件动作不能变Codex approval。若抽IndicatorDriver，直接fake Session/时钟验证50ms与steady无周期，而非由SwiftUI绘制驱动。

优先保留并复用的原测试（所有原断言不改）：

| 行为 | 现有测试位置/例 |
|---|---|
| 连接确认/远程不能写同步方向 | HardwareConnectionStatusTests三例；HardwareStartupTests.testWriteOptionEntersHardwareOnlyAfterConfirmation、testRemoteHardwareSwitchIsRefusedAndAsksTheUser、testNoticeActionAndPickerRequireConfirmationInsteadOfWriting |
| cancel/drain与晚到snapshot | HardwareStartupTests.testEveryConnectionModeWaitsForTheCancelledDisplayStream、testFailedStartupReadStaysInMockWithoutWritingDefaults、testUserEditDuringReadIsPreservedInsteadOfBeingOverwritten；PresetRestoreSafetyTests.testReconnectCannotRaceAnAlignmentReadThatIsStillDraining |
| 预览/写入/恢复与MCP同流 | PresetAlignmentFlowTests.testPreviewWritesNothingUntilConfirmedThenVerifiesAndInstallsMap、testMCPToolsRunTheSameAlignmentAndRestoreFlowAsTheWindow、testMCPAlignmentToolsWriteNothingWithoutPermission |
| 事务新鲜度/恢复安全 | PresetRestoreSafetyTests中source switch、pending confirmation、route change during preflight/restore、ack不替代readback、后续learning确认、configuration change、first ack durable、wrong deviceID/backup digest、preview后变化、失败不得bless同名dump等全部例 |
| 编号证据/锁定/缓存 | LEDDisplayTests中unknown不猜、duplicate重新解析、locked cache/手工确认不变unique、restart精确definition、memory candidate变化、read failure不恢复旧编号、corrupt files不产生number等全部例 |
| 输入frame合并/按钮/状态灯 | ConsoleRefreshTests.testHardwareBurstsPublishOnceAndFollowLatestTouchOnNextFrame；HardwarePressAnimationTests；AgentLEDBlinkTests的attention→steady/disabled原等级；ConsoleTimingTests |
| 设备全部输出等价 | G6 Provider/GUI和普通/嵌套重入goldens必须继续通过，不因换owner重录新期望掩盖差异 |

以上为可实施方案，不能据此将G-2标完成；正式源码仍需按所有权/Task/校验和发出时机逐条审查。


## G-1 fresh辅助串行SSE失败核查与访问恢复（阶段证据，未作G1最终验收）

此前读取fresh-counts.json和向本报告追加本节均被OS以Operation not permitted拒绝，没有写入，也没有绕过权限；监督向用户说明后，用户继续且文件访问恢复。本节此时才真正追加，原147行保留。

现已直接读取`BCR2000Dev/build/g/g1/fresh-counts.json`、`fresh-build-test.log`与`build/test-runs/run-43_gugkr/xunit.xml`：

| 执行方法/证据 | pass/fail/skip/total | 说明 |
|---|---|---|
| 辅助stock `swift test` fresh，fresh-counts.json | 703/1/1/705 | SSEStreamTests.testBackpressureActuallyClosesTheClientConnection失败，CancellationError，10.415秒；完整失败保留 |
| 同fresh对象的正式唯一native batch，run-43_gugkr | 704/0/1/705 | 逐case XML独立核算，该SSE方法0.036秒pass；不是复跑stock刷绿 |

binary-path.log实际路径是`/Users/ethan/Documents/AstroController/BCR2000Dev/build/g/g1-clean/out/Products/Debug`，不是常规build/swiftpm目录。上述都是阶段结果，后来新增的HostSimulationBoundaryTests还需另跑最终全量，不能用705的阶段数冒充新增之后的结果。

差异核查：G1相对7a7064b，SSEStreamTests.swift仅imports变化；private SSEDevice/SSEProbe、10秒等待、5轮更新、manual clock与backpressure断言原文未改，HTTPTransport整目录、BCRMCPAdapter、BCRSurfaceDomain、BCRExamples、Tests/Support/BCRTestSupport无G1 diff。新显式9 imports是旧Core11个reexports的子集，删掉的Agent/Output在本例未用。ParameterDefinition仍唯一来自SurfaceDomain，ManualHostTime仍TestSupport，MCPHTTPServer/MCPRouter未换nominal type；没有发现新增同名重载或初始化逻辑改变。因此未发现直接源码因果链，**不等于已经证明失败无关或“本来就race”**。

尚无失败现场pending/deadline/flush trace。代码允许一个待诊断窗口：advance后仅Task.yield，不保证已恢复eventTask先完成；下一轮若在旧eventTask完成前修改参数，broadcast只合并pending，manual waiter已移除但旧Task尚未flush清nil，随后predicate可能等不到新timer。不能把这个时序假说写成确定归因。heartbeat用真实Task.sleep10秒，不属于ManualHostTime.pendingCount，亦不能误称它抢了计数。错误行被映射到MCPHTTPServer.swift:406，不能仅凭该位置断定心跳取消导致case失败。

最终报告应并列保留aux串行未归因失败和canonical方法一致验证的真实通过，不扩大timeout/跳过/改断言，不默默消掉原失败。当前G1仍待正式提交、最终全量与wire证明/CI，不在这里提前验收。

## G-1新增HostSimulationBoundary前提核查

直接读取`host-boundaries.log`和新测试源码：一个UUID/grant方法在line17 acquire失败，XCTUnwrap与外层catch形成2条failure records，实际是1个test case失败；另一个permission/stopped优先级方法通过。新方法先缓存pre-initialize generation，再initialize，随后仍用原generation acquire；共享`SimulationContracts/DeviceControl.swift:32–36`在initialize明确nextGeneration，旧wrapper也走同一方法，故这是新用例前提过期的静态实证。应重新读初始化后generation或用grant.generation，不改变产品代次门，也不放宽旧断言。尚未把后续修后结果写作已通过。


## G-1正式提交259fff3最终复审：接受

正式对象`259fff33a5e884499555e65c109dcd76415c3e1b`，不是早期工作树。已读156文件改动中的全部关键生产块、六旧模块删除、Package/边界表，以及所有有实质test-body改动的差异；大批其余文件仅Core re-export改显式imports。无待修G1主代码问题，给监督接受意见；是否推送及精确SHA CI由监督执行/核对。

| 验收点 | 复审结论 |
|---|---|
| 真正移除wrapper | AgentCore/AgentDomain/RobotDomain/ChassisDomain/OutputDomain及已无用途SimulationKernel的Sources无Swift残留，Package相应product/target已删，未建替代export或model-alias层。Runtime实际用shared plugin/simulator/control，只有canonical binding一份可变状态 |
| UUID/代次/错误优先级 | Provider private构造保持UUID().uuidString/start0，acquire token仍opaque大小写敏感；原模块/权限→requireStarted→core校验顺序、stop/advance安全例外不变。42条Simulation错误映射与7a逐项相同。真实旧e615/new RPC比对确认initialize换代、stale_generation优先、大小写错误invalid_control/Control token does not own this device相同；e615与7a相关backend/Application/error/adapter源码也独立比对一致 |
| Output/时间/OSC | OutputController直接shared ParameterOutputPlugin/limits/samples，private factory保start/error；Date reference和monotonic分离、Float32保护不变。IO显式/bcr/param/与/bcr/state/。旧localized reason函数body逐字节不变。只保实际presentation/Observation/error翻译，初稿HostOutputTiming旧便利API没有进入提交 |
| Agent projection/旧盘 | 无旧状态机算法。live projection使用共享state，lastUpdated必须由真实host锚显式传Date，当前MockHost沿用Unix epoch转换；初稿推断时间域helper已去掉。Persistence AgentSlotArchive私有Record保六required字段、strict ID、Date reference形状、missing拒绝/unknown忽略；get_agents实际也通过该旧形状编码 |
| Output旧盘 | 直接shared MotionLimit同五字段，OutputSettings旧missing transport仍默认为osc，missing required limit key拒绝、unknown忽略；结构读取仍不提前做语义限位验证，explicit apply/start再验证，与旧一致 |
| 无test-only算法塞回Sources | DirectOutputFixture只在Tests，只有构造/start和真实setEnabled/evaluate两转发函数，不持状态机、不copy安全决策、不catch造command。Date与本地化实际投影仍调用生产边界，不能拿helper自证假算法 |
| 边界与旧安全例 | checker显式shared依赖代替旧模块，无runtime→transport放宽；原qualified/reverse-import负例保留。G6 golden/硬件门禁等仅imports随G1调整，body与期望未变 |

测试目的迁移不只按数量机械核：逐读AgentStateMachine三例仍保生命周期/进度/非法transition/interruption，类型改为真实shared错误完整code/index/from/to；旧state alias自比改为独立7×7旧host策略真值集合；旧Date/name/Codable完整字段转实际Archive+production projection initializer。原simulator轨迹/限速/target-vs-actual/stop断言保留，remote错误/isolation/lifecycle转真实ProviderApplication边界；MotionSafety所有心跳/fresh actual/off-on/Float32/越界/clock断言改为真实shared plugin，旧诊断字符串通过实际OutputDecisionPresentation验证。OSC原字节/畸形数据与JSON link重放/freshness/session/stop-frame断言均保留。

另外用Git对象编程核对全部原测试method inventory及每file XCTAssert/XCTUnwrap/XCTFail调用：按迁移JSON五个改名映射，无旧method遗漏、无每file断言调用数减少。此计数只作完整性辅助，实质语义已读如上。新增恰六methods：Agent archive2、Output archive2、真实Application UUID/优先级2，与迁移文档一致。无test被删/换成宽松subset/新skip。

最终原始证据独立核对：

- `build/test-runs/run-cez8rqxi/xunit.xml`及`build/g/g1/final-swift.log`：708pass/0fail/1skip/total709，unique709；真实默认native方法。
- `build/test-runs/run-gttp3mtl/xunit.xml`及`final-fresh-batch.log`：708/0/1/709，unique709；binary-path.log为`.../build/g/g1-clean/out/Products/Debug`，独立fresh路径没有退休模块可供链接。
- `full-workflow.log`输出Ran138 tests/OK，`final-clients.log`Ran6/OK；catalogue/report.json为14/0/0，transport/report.json为19case且passed=true。
- private-package/control-contract.json实际SHA仍`f1045e601baa94787c759acc0c08e6c9b3fa293d1c0fa5de1af8e6a71e4e2681`，canonical/bundled Provider schema字节相同；旧新进程token-boundary-comparison.json equal=true，不保存token值。
- private wire package manifest标7a+dirty，是提交前的本地调查包，未作为259 frozen交付、未登记INDEX或替换F包；最终代码SHA的CI仍须监督核。不要用调查包metadata伪称干净最终交付。

辅助stock串行的703/1/1 total705和SSE10.415秒未归因失败仍保留在先前节/原日志；正常及fresh canonical通过不消除这条历史，也不证明它“本来就race”。最新迁移文档明确记录它，未改SSE timeout/overflow/body以让它绿。新增边界用例先前cached generation与错误预期问题由旧代码/旧真实进程证实后修新用例前提，不修改产品代次/错误门；它不同于未归因SSE失败。

结论限软件重构与上述证据，未连接实机、未运行本审查的新产品测试，未写产品/推送；后续G2仍独立审。

## G-2实际工作树预审（尚未提交，不作最终验收）

已读当前ConsoleDeviceWork/PresentationState/PresentationTypes、约165行VM真实keypath/proxy与两个转移extension。不是仅把God VM重命名：PresentationState确实持有18个UI/Task状态并执行frame、notice、press、activity、display transient/transfer等逻辑；Work同名字段是computed代理，不存第二份。Session/provider/output/mockHost仍是已有唯一runtime authority，没有新engine/参数字典。Work仍约1933行，含大量设备/预设事务及composition/参数intent转发，不宣称它已经完全微型化；行数本身不是不成立证据。

当前静态关键不变量成立：

- Session.onChange先同步validateConnectionWork，再Presentation.scheduleFrame的16ms合帧。Presentation自身objectWillChange经Work再VM同步weak sink转发，没有receive(on)或新Task转发；frame结束真实发布，不依赖已经去掉的临时publishFrame草稿callback。
- UI@Published字段搬出后仍只有一份值，VM只有可见getters及原selectedControl/followsTouch setters。device phases/prompts/restorepoint由Work存储，MCP与窗口读同一state；UI state不持Session、MIDI或授权逻辑，selectGroup只发给Work的既有意图。
- connectHardware无旧display/alignment Task时write仍同步切source；read仍cancel、await旧stream真实排空，再检查route/source/param revision/config revision；所有nonce/startup ID清理guard保留。display/preset/connection没有被分成相互不知情的发送owners。
- waitForBackgroundWork读取Work实Task和UI真实frameTask句柄，排除blink/notice/transient，未创建新Task包装；原finishes timeout helper、3次idle yield方式未改。
- presentation定时器只做UI：80ms minimum press/180ms pulse、120ms activity、6s notice及transfer token保留。Agent LED blink仍在Work桥接Session产生效果，没有塞进纯UI state或由render触发。
- 目前没加新deinit取消；IO Task weak→guard strong的存活方式沿旧VM，额外Combine closures都weak，未见新owner强引用环。

本机纯Combine探针（不修改产品/不启动服务）核对无@Published的ObservableObject默认publisher：连续读取同一publisher、send被subscriber观察，故没有把VM无@Published就武断认定丢通知。最终仍需现有frame计数整合用例和可独立构造新owner的测试证明，而不能只用静态推理。本时点新组件独立tests尚未交回，暂不将G-2标完成；后续按正式SHA及全量/黄金再审。


## G-2正式提交复审（5132ba3，接受）

审查精确提交`5132ba3a66872363e6274cf36061d8222840f13d`，检查时B工作树干净、尚未推送。结论：接受本项软件重构，无待修交付阻塞；推送与精确SHA的CI由监督另核。本审查未改产品、未另跑整套产品测试、未连接设备。

### 真实职责与时序

- `ConsoleViewModel.swift:24`只持实际Work及Combine订阅；`:95`按原参数构造Work，`:102`同步weak转发通知，后续值全computed projection及intent委派，没有第二份engine/值/route/transaction。正式文件格式化后约219行，先前“约165行”是开发中快照，不作为职责成立依据。
- `ConsoleDeviceWork.swift:36`仍由原SurfaceSession持canonical surface，provider/runtime/output/mockHost构造与唯一引用保持；`:137`聚合原Task实际句柄，含presentation.uiPublishTask，不包装新Task。原3次idle yield与timeout race算法保留。
- `ConsoleDeviceWork.swift:365`的UI两个callback和`:367`的Combine订阅均weak；`:368`session.onChange仍先同步validateConnectionWork，再调用16ms frame。Presentation→Work→VM没有异步转发/receive(on)，不改变连接失效校验发生点。没有新deinit取消或循环引用，原IO Task weak后guard强持方式保留。
- `ConsoleDeviceWork.swift:1653`保原route/source/isLearning校验；`:1734`连接仍在无旧display/alignment时同步write，其他分支取消并await旧Task真实排空；startup ID、route、parameter/config revision与defer ID清理保持。Preset/read/restore事务仍同owner，不被拆成竞争的发送owners。
- `ConsolePresentationState.swift:10`真实持有UI字段/Task并执行frame、notice、press、activity、transient/transfer逻辑；Work的同名字段是computed代理，没有重复存储。此类不持Session/MIDI/permission，只有group intent callback；agent LED blink仍留设备桥以保持效果出口。
- 新Work仍1960行，职责包含设备/预设事务、host composition与参数intent转发；文档诚实称初次职责拆分，不据行数宣称已拆成全部微服务。可独立构造并验证的Presentation/Work加原有runtime owners，满足本项三部分分责。

用Git对象读取原VM与正式Work作method逐块辅助比较（归一空白）：原main有98个func；实际body差异只有waitForBackgroundWork、setWorkspacePanel、withDisplayTransfer、noteDeviceActivity、showDeviceInput、clearDisplayedValue、setDisplayPreset、clearHardwarePresses、handleSessionEvent九个聚合/转发/UI块，scheduleNoticeDismissal外移。逐读这些差异和init接线，旧业务决策未隐藏变更。两个extension只变receiver，归一receiver后逐字节相同；PresentationTypes值定义归一空白后相同。程序比较仅辅助定位，未替代人工语义审查。

### 测试与黄金证据

正式提交Tests diff仅新增`ConsoleOwnerTests.swift`；全部旧method/断言/fixture未修改。新增七例已逐读，不是“类存在”测试：Work独立验证旧route nonce、同步write fast path、held snapshot不覆盖用户edit、旧display取消真实drain、不同Task identity与旧Task不得清新连接；Presentation独立验证exact16ms/同frameTask、最新touch跟随、6s notice/sticky error与action、80ms press/120ms activity、逆序结束transfer token。

独立读取`build/test-runs/run-spkf_o9w/xunit.xml`：716 testcase、unique716、715pass/0fail/1skip；七个OwnerTests全部pass且无skip。`build/g/g2/final-swift.log`报告716total/0fail/1skip，真实native执行13.3s/18 workers。相对G1 canonical709仅增加七例，旧测试body未改；`owner-tests.log`单独记录3+4=7、0失败。workflow.log原输出138/OK，clients-corrected.log六例/OK，boundaries.log验证15module allowlists/16层边界，commands.log验证3Configs/10variants。第一次clients.log因缺少client模块搜索路径失败，保留原记录；corrected日志是按正确PYTHONPATH运行，未改断言。此次代码不变但证据更完整，不消除G1已记录的辅助stock串行SSE未归因失败。

亲自读取原G6 raw与G2 raw，直接bytes相等（不是只比JSON语义）：

|录制|字节数|原/新SHA-256|结论|
|---|---:|---|---|
|provider|386|b444b5141a82fcf045ee0f3b2bbb5834ff70fdf1c4ca8557863034743ffccb6c|e615原raw与g2/provider-after.json相同|
|gui|175|3f865a5d2fb7d27145c4967a59ce963cb23ca6bb98d27c2cb4c2b4064895c3b7|e615原raw与g2/gui-after.json相同|
|reentrant|970|d30cf83a2b138fcdcb028da3e03c11dccb6eed84f77ec05bc9175383eac4e6ff|e615 nested原raw与g2/reentrant-after.json相同|

`build/g/g2/golden-proof.json`的三项与上述独立计算一致；提交的Tests/Fixtures无diff。初次将格式化fixture直接比raw导致不等的记录保留在golden-proof-initial-format-mismatch.json，后按原raw比raw、fixture JSON比JSON纠正测量对象，没有修改golden让它通过。输出时序/来源/journal/发送成功后回声仍受原安全与黄金用例约束；本项无新增发送路径。


## G-9最终边界裁定（2026-11-16；未实施）

监督决定本轮G-9不实施：直接复用raw parser已有既有数值/容错/Decoder行为差异证据；完整scanner与typed/nested context兼容方案尚未证明，不交半实现。七轮性能测量是既有路径的潜力比较，不能登记为改后收益。此结论不声称完整兼容方案不可能；后续需要完整方案与等价证据再议。G-8共享runner评估已完成。

本机最后只读核对SurfacePlugins HEAD=origin/main=`8388873f43dacbcd5c0fc4e3eda5590c42b41e90`、工作树干净、无领先/落后；共享本轮无产品提交/推送/锁变更。既有共享CI `43735388075` success67秒由监督核对，没有新共享实现CI或本机Linux结果。详情与原反例/基线见reports/A.md的G-A两节及SurfacePlugins/build/g/assessment.md。
