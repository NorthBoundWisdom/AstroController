# H 轮独立只读审查

## 第一阶段（2026-11-16）

审查范围：SurfacePlugins `8388873..b4a9e3d`；BCR `5132ba3..317b6e8`；X-Touch `295026f..686c7d0`。只读代码、Git diff、交接与原始证据；没有执行产品测试、全量测试、实体设备访问、提交或推送。本文不是整轮终审，H-4及宿主H-3接入、最终交付重建仍须另审。

**上述已完成范围未发现新的阻塞缺陷。** 不依赖“测试全绿”作判断，实质核对如下。

- **H-0a**：取消地址文本由CC11更为CC12。专用比对器核对每文档完整且唯一的稳定ID集合、kind/channel/number并拒表外裸地址；所选map打包走渲染，不再把任意合法学习映射强制等同于F参考映射。原冻结交付目录未被修改。既有协议常量与Mock预设地址没有被误当实体学习地址。
- **H-0b**：BCR把已认证角色的允许集合传给router，仅过滤`tools/list`；X-Touch在原描述数组上调用既有`permits`。owner不受过滤，原执行权限分支不变；实体仍拒远程输入/续期。真实进程角色目录测试核对完整描述及顺序，而非仅检查数量。
- **H-1**：表由实际发现/映射生成，包内可离线检查；BCR明确配置期望不等于设备读回，1dot/12dot的0不叫熄灭，blink不伪称闪烁。X-Touch区分110个跨层逻辑目标与55个物理身份，明确已有single样式重申的实现差距。硬件fader有任何feedback声明时生成器拒绝，而非悄悄藏掉这一变化。没有改变设备资格。
- **H-2（仅X-Touch）**：新增发送接线限于已有`#if DEBUG`脚本设备，Release仍拒替身；真实设备发送词汇未扩大。12个真实60秒条件的请求与接收原件保留。审查者离线独立重算全部12条件的accepted计数、每条MIDI word/顺序/send_index及request→fake p99，与报告一致；独立核对保存的测量binary、补丁及两Swift源文件SHA与`686c7d0`对象相符。没有运行测量或设备。文档如实写输入p99从63.739ms升至最高93.055ms及并发/观测I/O限制，没有把假设备当USB可靠上限。统一FIFO仍会挤掉旧输入，文档要求持续追读和event_gap关闭，没有私改已发布分页/保留语义。
- **H-3（共享）**：Swift测试从既有Robot/Chassis模拟器的actual生成JSON recording，不把目标冒充actual；运行示例仅stdlib Python，不引入Swift运行时。DisplayClient的正常工具调用口只允许discover/snapshot/feedback，整个映射/一帧先验证后发送，数据年龄使用单调时间。fresh必须indicator/off，BCR默认实体按钮无feedback时预检零写拒绝；既有候选仍须显式使用。BCR顶排八环同属group1，phase位于常驻下排，没有远程换组/换层路径。
- **H-3返工**：`b4a9e3d`在每次发送前撤销旧ack缓存，修复“先ack rest，后非rest已执行但响应丢失，cleanup误信旧rest”的缺口。新增真实HTTP负例在旧代码精确少最后axis=0，在修后核对fresh先off、原非rest仅一次、随后rest、discover仅一次；其余20例保留。清除始终用原pin，换代/断线/权限错误报告失败，不重发现新会话后清别人的显示。
- **辅助runner测试**：只把测hang用例的三个准备命令改为显式fixture；原1秒、missing case、异常与日志断言保留，并新增真实native进程确实启动且被SIGKILL的断言。产品runner/时钟未改，不将它与SSE超时归因混同。

共享`Sources`、已发布Schema与四冻结fixture不在本次改动路径内；两宿主发现生成代码没有因H-0/H-1/H-2改变。新增测试没有通过删旧断言、重试、skip或xfail获得通过。A/B/C报告分别区分基线、最终、修前失败、环境失败、原有实机skip与未做范围，B原生716总项明确为715pass+1skip。

H-9方案覆盖五类候选范围、对应文件物理行、三种仓库方案/代价、SHA锁顺序、适配差异、分步验收与风险。0%指标明确仅为“整文件字节相同”的保守下界，没有把它当函数语义复用率；尚无函数差分证明，不能据此直接抽取。提出一处文案勘正：称所有路径在Sources下的句子应区分符合性行的Tests文件。没有新建仓库或移动代码。

证据索引：`reports/A.md`、`B.md`、`C.md`的H章节；`SurfacePlugins/build/h/a/rework1-{before,after}.log`及`rework1-complete-*`；`BCR2000Dev/build/h/{h0a,h0b,h1,test-runner}/`；`XTouchCompactDev/build/h/{h0b,h1,h2}/`；测量身份`XTouchCompactDev/build/h/h2/measurement-provenance.json`。监督另有独立逐原件审计`build/h-main/c-h2-raw-audit.json`，本审查没有拿该汇总替代实际raw重算。

## 第二阶段：X-Touch H-4（2026-11-16）

独立续审 `686c7d0..8db7781173ee33146bcae5f09c36de4182497f19` 全部10文件diff、完整新测试与`build/h/h4/`实际日志；未运行测试或设备。**接受这一提交的审查范围，未发现阻塞缺陷。** 是否推送/精确CI由监督另记，此段不代替整轮签收。

- 扩展仅由私有启动JSON显式增加非空`displays`启用；原三字段记录仍受512B限制，扩展记录2048B、额外1..7项且总display最多8。必填类型/固定64小写hex/token跨角色去重、unknown/duplicate key及数组形状边界均 fail closed。数据仅在专用pipe和内存，不把凭据放入新文件、argv或public ready。旧无扩展模式返回空独立writer集合，构造器的空集合/nil默认值继续走旧aggregate/category路径。
- writer由宿主生成，保留与持久化owner/interface/system的碰撞检查；身份集合是在`reservingWriterIDs`之后取得，预算与实际认证client使用同一批最终writer。remote参数没有选择writer或角色的新入口。operator不在独立feedback集合，越权仍先拒绝。
- 独立额度仅对扩展模式的display feedback生效；每个桶分开提交，限额失败不消耗别人的额度。默认每display60/s，旧`--write-limit`只调整owner/operator原aggregate；显式category配置使用原feedback值。旧三角色aggregate共享用例及新增同凭据两客户端共享writer/额度、512B边界用例均保留，文档说明没有把同凭据连接误当多个身份。
- 硬件执行顺序仍是验证plan→在candidate记录→花本writer预算→实际逐条send→所有send成功后才提交candidate；此次只新增预算调用的受信writer参数。限额失败不覆盖值/不提交事件，失败send仍按旧规则扣预算但不提交事件。无新输出类型、输入注入、层选择或生命周期发送。
- 两来源新真实进程测试均检查同目标值1/2后第一writer限速，第二writer值3成功覆盖，事件完整保留对应writer/value顺序，owner第三身份不受display桶消耗；非法input仍permission_denied。8凭据边界、大小/坏形状/重复token/重复key拒绝均覆盖。平台不作仲裁，消费方必须拒绝映射交集的规则已写清。

实际日志：新功能修前`before.log` Ran5/4fail（扩展启动拒绝），修后`after.log` Ran12/0fail；最终`final-workflow.log`94/0/0，`final-http.log`68总=67pass+1既有实机skip，`final-swift.log`XCTest16加SwiftTesting334总（含1旧skip），即349pass+1skip。新增2个纯值用例与6个真实进程方法，旧ScopedHost只扩测试支持record/clients展开，旧断言未删。`first-swift-compile.log`中新测试宏接收者编译错误保留，修复没有移动产品门禁或旧断言。格式、build、命令/diff检查日志均通过。H-2测量仍归属保存的旧binary/patch原件，没有用H-4新binary冒充重测。

## 第三阶段：宿主接入与BCR预算/多显示凭据（2026-11-16）

续审范围：X-Touch `8db7781..d5db951`及`25b56d6`；BCR `f59d764..090031f`、`090031f..9a4bba6`；共享纯文档`b4a9e3d..f84ac77`。只读diff、测试代码、实际日志及离线raw重算，未运行产品测试或连接设备。**接受上述范围，未发现新的阻塞缺陷。** 最终交付件/整轮状态仍由监督独立核对，不据此声称整轮或实体签收。

### X-Touch H-3与离线诊断补修

- SDK archive只新增独立opt-in演示包与JSON资源，测试支持仍分包。两来源打包器从锁定的受管共享源码逐成员复制，示例文档随包；外部临时目录只用zip即可加载reference source与mapping，不要求Swift运行时或开发克隆。
- 四个真实进程CLI方法分别检验模拟正常、SIGINT、失鲜、假实体正常：匿名FD传显示凭据，整个事件窗口新增只有feedback且同一display writer；输入/hold/expected保持，fresh先off、最终值rest。fake接收word只在现有灯/环词汇，推子与Program Change不出现。失鲜exit1是预期有诊断的关闭，不是重试后刷绿。
- GUI修复保持`state`为唯一显示值权威，只加`displayOnlyRingIntents`呈现来源集合。`setDisplayRing`在原`state.setRing`成功后置来源；普通操作者写、参数同步、换层重画仍调用原`state.setRing`参数与输出，再清来源。没有改变MIDI消息或安全门。真实`ConsoleModel→PanelSnapshot→RingLEDs.lit`修前可见LED1、期望LED13的红灯与修后两个GUI方法输出均已读；旧操作者bipolar外观恢复用例有效。
- 入口限制如实保留：CLI连standalone服务，GUI现有legacy MCP未注册surface_control，不能直接用该CLI驱动GUI窗口。GUI显示API正确不等于CLI→GUI整链已成立；文档与交接明确这一差距，没有扩展GUI网络入口或冒称可见整链。
- `25b56d6`取消离线helper的临时token文件：宿主stdin pipe与每次capture的fresh匿名pipe独立，`--token-file /dev/fd/N`仅是现有共享CLI读取公开FD路径，不落盘、不改原CLI/产品参数。FD均finally关闭，capture在永久disconnected状态仍明确exit1。新增检测无token文件/无argv值/无常规文件凭据与真实CLI消费匿名FD的用例；旧legacy文件安全专测保留。
- 最终实际诊断补修日志`build/h/diagnostic-pipes/`为workflow97pass、Swift351pass+1旧skip、HTTP74总=73pass+1旧skip；`build/h/h3/gui-before.log`1fail、`gui-after.log`2pass；H-3四CLI输出cleanup_failed均0、最后fresh=off，硬件正常47条fake MIDI、无实体资格。发现原件canonical SHA与H1相同，生产发现/fixture不在本次改动路径中。

### BCR H-2

新`--display-write-limit`只有显式私有角色供给才可选，1..1000且重复/非法参数拒绝；未传时保留旧aggregate与Date路径。authenticated display context才选择独立按writer桶；operator/owner原路径不受其消耗。新桶用独立注入单调秒，非有限/回退拒绝；嵌套或抛错的认证上下文在defer恢复旧writer及limit。模拟feedback分支转到该桶，但没有修改其它类别/旧默认发现。生命周期只清额度，不发送设备消息。既有实体显示双门、发送后commit及错误映射相对位置不动。

独立离线核对两份保存的测量binary和patch SHA；逐一重算正式`default-serial-60s`与`configured300-serial-60s`全部14个case、共86400 raw requests：accepted/拒绝数、每组300输入序号1..300、每成功请求的完整时间窗匹配候选、保守末候选request→fake p99、input event→reader p99均与summary相同。没有重新跑测量。配置24×10Hz接受14400/14400；默认接受3600/14400，raw额度耗尽码仍为旧hardware `invalid_argument`，不把任意invalid_argument都当额度。显示请求窗口内与输入overlay重发相同的多候选如实保留，使用末时间而非最有利值；数据不冒充24个顶部环同时可见或真实USB带宽。

七host并行首测约39秒出现transport_unknown的原件保留且未归因；正式串行是明确不同的隔离测量条件，不能给七host并发或多客户端物理总吞吐授资格。文档没有声称TIME_WAIT根因已证明。FIFO仍1024、会挤历史input；持续读均全到并无gap，与离线保留保证明确区分。USB可靠上限仍需要实机，现场仅准备。

5个新预算用例保留新接口受控wall-clock变体6断言失败与修后输出，未把受控变体当F旧产品缺陷；最终H2原生721总=720pass+1旧skip，旧断言未删。测试支持JSONL限Debug fake设备，Release拒替身，原fake报表模式保留。

### BCR H-4

- 严格私有JSON扩展：旧三角色512B边界不动；可选非空`displays`额外1..7、2048B上限，必填字符串64小写hex，全部角色token去重、unknown/重复key含escaped spelling、坏数组/type/size均拒绝。新增身份不写持久化v1记录。
- 宿主生成operator及各display的opaque writer并逐个排除已加载principals与本次其它身份；HTTP完整遍历已签发display credential做认证，选中的writer通过受信上下文传入，remote参数没有自报writer/角色的新入口。身份碰撞重签不改变token值。
- 仅扩展模式无flag时选择每display60/s；显式H2参数可改每桶共同上限，计数独立；旧无扩展且无flag继续共享旧aggregate。同token两个SDK客户端仍同writer/同桶。原权限、owner目录与硬件input拒绝保持。
- 同target写入按最后被接受值覆盖；quota失败/拒绝不覆盖，accepted/ignored事件保持旧记账语义，writer可见但平台不做业务仲裁。消费者需拒绝目标交集并核对顶排可见group，不能仅凭逻辑ID无交集认定物理同时可见。
- 已读4个Swift parser/边界/碰撞新用例和23项真实进程checker：两来源授权、额度、writer/同值目标、owner/operator旧桶、同token共享、8display/2048及legacy512、15坏形状拒绝。两个独立SDK客户端线程RPC区间确有重叠、32事件与fake MIDI按journal顺序比较；报告明确是线程，没有冒称两个客户端OS进程。
- 实际`build/h/h4-final-full.log`725总=724pass+1原实机skip，Python149pass，`build/h/h4/final-process/report.json`23pass/0fail/0skip；原角色15、额度9、fake硬件12与冻结14的回归原件有定位。生产发送/commit顺序未因H4改变，不以真实进程替身测试授予实体资格。

共享`f84ac77`只增README4行与G-9差异文档68行。它区分已观察的平台容错与标准要求、两条既有解析路径性能与未实施统一；没有parser/SDK/fixture产品改动，也未把数值/容错兼容差异抹掉。

## 第四阶段：X-Touch H-6 初审（2026-11-16，检查器需返工）

范围`25b56d6..289b9a3`。只读全部产品拆分diff、检查器/角色清单/13个自测代码、构造边界测试与实际日志；未运行测试。**产品机械拆分暂未发现行为变化，但此提交的检查器完成声明暂不接受，已交监督同一轮返工。**

迁移证明原件列9个body，不能把9项当所有迁移函数。审查者另外从`25b56d6` Git对象与新源码独立比较15个函数/属性body的token序列，保留字符串literal：engine的definition/normalizedPosition/propagateLink/assignment/set/receive，neutral/audioExample/errorDescription，validate/validateLinksAndScenes，以及agentAction/agentActions/agentIndicators/light，全部相同。初始化器由public bridge先按原顺序validate，再把纯配置值交internal runtime构造；原存储/归一化表达式不变。Agent factory改为等价内部setter；连接数据、remoteBridgeHost与LocalizedMessage跨文件移位的类型/成员不变；Mock和Session共同调用同一ring算式。现有测试文件没有修改，新增两构造边界用例分别检查错误优先顺序与默认/显式action binding。

角色清单确实逐文件覆盖80个生产Swift文件，Core/Localization混合target未被整体冒充runtime/values，没有反向边allowlist；CI两平台新增checker。分析器会去注释/字符串并保留插值，记录host类型/extension成员/带类型标注的receiver及imports。迁移前真实图8错、迁移后0错有原件，实际全量日志为workflow110pass、Swift353pass+1原skip、HTTP73pass+1原skip；这些过绿不能覆盖下述正常语法漏检。

检查器缺口（静态读代码确认，监督另独立probe复现）：`validated_runtime_constructors`只匹配显式`ParameterEngine(...)`或`ParameterEngine.init(...)`，而inferred成员分支明确排除`init`。因此`let engine: ParameterEngine = .init()`、带configuration的同类调用、明确返回ParameterEngine的函数内`return .init()`均可能调用bridge convenience initializer却不报错；普通`typealias Engine = ParameterEngine; Engine()`与`ParameterEngine.self.init(...)`也没有别名/元类型追踪。直接module-qualified`XTouchCompactCore.ParameterEngine(...)`本来会命中显式正则，不在漏检项内。已要求同轮补正常构造形式反例与修复，保validated入口正例及旧断言。

另有泛化的qualified外部同名成员风险：类型引用分支跳过已import外部模块前缀，静态成员分支却未复用该排除，可在隔离fixture里把`External.SurfaceConfiguration.neutral`误记为host bridge成员；未发现当前生产树因它形成误报。它不等于当前产品行为缺陷，但文档“外部同名不混淆”的保证需对应正例或收窄。复杂反射/动态/generic派发已明确在模型外，本轮不要求把checker扩成Swift编译器。

监督已在`build/h-main/h6-inferred-init-before.json`保存errors=[]反例并下发返工；本段等待修复后的普通构造正反例与最终全量，不以此处的迁移审查替代检查器验收。

### H-6返工1中间态静态补查（未作最终验收）

监督确认初版typed `.init`漏检后，同轮要求支持普通显式/typed/return构造、普通typealias及元类型、外部qualified成员正例。返工未提交时的构造fixtures最初未标`throws`，所以未覆盖实际ParameterEngine的`try`前缀；监督独立三个`try .init()`反例仍得errors=[]，原件`build/h-main/h6-throwing-inferred-init-before.json`。已要求同一轮统一处理try/try?/try!及括号表达式前缀、保原断言及validated正例，不能把中间态19项通过当最终充分证明。

独立静态补查另列普通已知struct词法上下文中的`Self(...)`、`return .init()`且返回`Self`、delegating`self.init(...)`，以及合法`import let Foundation.NSNotFound`的import-kind识别。前者不需要动态元类型或generic推断；若检查器不支持，文档须明确限制而非声称所有普通静态构造已守住。此处未再运行任何测试或修改产品，全部作为同一轮返工反馈；复杂动态/generic/任意参数上下文推断不继续扩张。

## 第五阶段：BCR H-3 接入（2026-11-16）

独立续审`9a4bba6..09003b176b827cd70f71c9e41f84a38559a3c128`全部10文件diff、361行包内helper、两个真实VM呈现测试、实际Debug7项/Release限定3项证据及全量日志。**接受该范围，未发现新增阻塞缺陷。** 未运行测试或设备；当前H-6检查器返工结论仍待另审。

- 本提交不改产品`Sources`，共享锁在共享精确SHA/CI通过后升至`b4a9e3d`，编译/打包使用受管缓存。SDK增加opt-in演示包全部Python/JSON资源，测试支持保持单独zip；共享脚本/参考actual数据未在宿主另复制实现。新布局均为加法，不改原文件名或工具Schema。
- `verify_status_panel_demo.py`先启动simulation，或同时具Debug环境、test-only脚本路径和ready标记的假实体进程；没有fallback CoreMIDI。`--simulation-only`限定三种模拟终止路径，可在Release运行。缺hardware map的诊断包仅在新输出目录用离线ProfileTool生成清楚标记的TEST-ONLY map/candidate，不改artifact或真实映射/资格。默认实体map因不能熄灭fresh按钮在映射预检零写拒绝；显式既有候选才可演练。
- CLI子进程从zip运行、cwd为`/tmp`，独立匿名FD只给display token；owner只用于核对，代理只记方法/工具名而非headers。normal/source_stale/SIGINT都校验输入序号0、inputs不变、journal仅feedback/origin remote/单一writer、fresh先off和最后rest。fake逐MIDI字节按所选map与journal逐条比对，启动/停止没有额外发送；失鲜exit1有完成清除，不冒充运行错误后重试。`final-rehearsal/report.json`及`rehearsal-final-typed/report.json`各7pass/0fail/0skip，三种模拟、三种候选假实体cleanup_failed均0，默认实体零写拒绝；Release限定3项另有原件。
- GUI测试确实使用实际ConsoleViewModel唯一SurfaceSession及真实ControlPresentation，检查八顶环/固定phase/fresh的值与LED集合、参数/Agent/input_sequence不变，off后环仍是静止零位而非全灭。fake硬件测试走真实`requestSource→等待确认→确认前零输出→connectHardware(.write)`，确认后已有本机同步baseline8，再核显示增量20。初稿绕过真实UI调用内部selectSource的失败是测试前提错误，不能据此指称GUI生命周期漏洞；产品与原G6黄金未为它改变。
- 两个GUI方法最终真实确认路径通过，六张before/active/rest PNG存在于`build/h/h3/gui-render/`。自动断言为View的真实渲染输入，不是像素golden；监督另查看图像。本审查不把它写成自动像素计数。默认GUI未注册控制合同endpoint，CLI不能直连GUI；文档与交接将headless CLI证据和GUI呈现证据分开，没有偷增GUI工具或扩大硬件授权。
- 现场文档/候选计划仅追加准备阶段：本地选组1、人在场刚确认、候选哈希/资格不变、write+显示权限、15秒合成展示、另次确认中断/失鲜。自动归静止、fresh必须真off、清除未知/USB断开/SIGKILL限制均写清；本轮实机执行0。

最终实际原件：`build/h/h3-final-full.log`727总=726pass+1原实机skip，原生run-kf7gdln3；`h3-final-python-full.log`149pass/0fail/0skip；两个真实GUI方法在`h3-panel-tests-confirmed-gui.log`均pass，冻结14、多display23及客户端/边界/格式等回归有报告定位。无旧方法移动/删除/改名或减弱断言，未把helper的开发前提失败冒充产品红绿。

### H-6返工1最终集中复审（接受；覆盖此前暂不接受状态）

复审对象为`289b9a3`之后冻结待提交的三文件diff：checker、追加的自测、HOST_LAYERS说明，共403新增/20删除，产品Sources没有变更。**本次返工接受，可由监督在其独立反例复核后提交/推送；不把早期19项过绿当最终证明。** 未运行测试。

完整静态阅读确认：统一`expression_context_prefix`处理try/try!/try?、await和多层括号，typed binding/赋值/计算属性/显式return上下文共享推断入口；plain alias递归解析和直接module qualification/显式metatype一起走相同validated标签校验。普通词法nominal/extension的Self/self.init解析当前声明类型，嵌套Other保持Other，不把外层ParameterEngine策略误施给它。外部qualified type/member及annotated receiver一致排除，内部qualified receiver仍查真实extension角色。import let正确识别实际module而不扩大任何生产allow模块集合。此前报告的正常构造/导入问题均已处理，没有按文件或具体反例字符串放行。

新增独立throwing fixture带真实throws/try签名，保留原nonthrowing19方法；针对同样语法同时检验非法bridge便利构造报错与合法validated构造无错，包含typed/return/single expression、强制/可选try、括号、alias、metatype、Self及delegating self.init。原13、返工中已要求保留的21方法AST body不变，有`retained-tests-proof.json/.log`，最终29方法。新逻辑不试图处理动态metatype变量、反射或任意generic dispatch，文档明确限度，本次没有继续扩成完整Swift语义分析器。

实际最终原件位于`XTouchCompactDev/build/h/h6-rework1/`：`after-all-tests.log`29pass/0fail；`final/workflow.log`126pass/0fail/0skip；`final/swift.log`353pass+1原实机skip；`final/http.log`74总=73pass+1原实机skip；`final/graph.json`80文件、values4/runtime4/device14/bridge10/transport15/composition33、errors=[]。格式/命令/diff日志均通过。原Sources、Package、发现/fixture和十五个独立核对的迁移body未再改动，先前完整迁移/原生smoke证据仍适用。本段只接受H-6软件边界与已声明静态模型，不授实体资格，也不替代最终远端CI核对。

## 第六阶段：正式H交付件只读复核（2026-11-16，接受软件交付范围）

范围为正式Release包`deliveries/bcr2000-surface-1.3-09003b1`和`deliveries/xtouch-surface-1.4-4796b37`（含simulation子层）。只读manifest/INDEX/包内容、实际包外报告与所用driver源码，并独立离线计算hash/比较zip成员；没有启动包内工具/宿主，没有运行测试或连接设备。**接受这两份包的软件交付范围，未发现新的F兼容、SDK隔离、身份或资格阻塞。** 这不是实体或整条Pipe链验收。

| 层 | 独立重算manifest SHA256 | 全部files_sha256重算 |
|---|---|---:|
| BCR主manifest | `5a5640827a3d2f77fa5aaa590b2958e17433f0edca6df78c49075b55a51e67b3` | 88/88 |
| BCR surface manifest | `acede61c1dcfb84ef16fbf43d712e653fb3e6626fc7bc18d57831d8df8abc7b9` | 87/87 |
| X-Touch hardware根 | `397e068fadce4ba9737d64b83190ca5648922444f110ed86b7077c41394e9d27` | 61/61 |
| X-Touch simulation子层 | `cf3f9cb79954c20364fd1c966acb72177eb5680cd14cdc9fac89e375ecbe2226` | 32/32 |

精确来源分别是B `09003b176b827cd70f71c9e41f84a38559a3c128`、C `4796b377078353b1f854302c511c80eebedab68d`，共享锁与物化为`b4a9e3d560c1b3cc9f8e16f20560aa04a1a8e03a`；source_dirty=false、origin/source相同、ahead/behind0，Release且physical_qualification=false。BCR主/surface manifest仍有既有静态`status: local-unpushed-candidate`字样，与精确`source_unpushed=false`和实际已推状态应区分；已提示监督在汇总中说明，不据该历史标签把本包说成未推送。未修改冻结包来重写标签。

独立核对INDEX原17项逐项不变、只新增这两项，manifest hash/source/shared均匹配；H开工790个旧交付文件条目仅INDEX按授权改变，原交付目录文件不变。两个新包相对F的旧布局无删除。B四通用fixture、C九冻结合同/fixture/描述文件与F逐字节相同，B hardware-map和Provider工具兼容文件也同。三个runtime SDK层（B、C hardware、C simulation）各原6成员内容逐字节不变，只新增`surface_panel_demo`两.py、两mapping JSON与reference_actual JSON，共5成员，全部内容与b4a Git对象相同。runtime zip不存在surface_control_testing成员，逐Python AST也没有测试支持import；测试双包仍在独立显式TEST-ONLY归档。清楚标记的候选未提升默认或实体资格。

实际源树外报告与边界已读：

- **BCR**：`build/h/h3/final-outside-evidence/bcr-h-outside-09003b1/summary.json`四fixture分别15/0/25、17/0/48、27/0/56、29/0/68，合88pass/0fail/197兼容分支skip，不与整仓数量混加。Provider模拟目录冻结21项、robot目录冻结25项均通过，完整描述hash与原件一致。包内diagnostic capture/verify各exit0，目标/预算checker通过，Release限定模拟演示normal/stale/SIGINT三项全cleanup_failed0、fresh先off、输入不变。硬件只静态describe与候选离线verify；Release fake开关反例在native构造前明确exit2，不能因此声称做过Release实体发送。
- **X-Touch**：`build/h/delivery/`静态5pass，四fixture分项同上。硬件禁设备访问wrapper为read-only7/refusal6/lifecycle2、fail0、accepted_writes0，两进程十项device_io均0。其diagnostic capture/verify各inner exit1、termination=link_disconnected；wrapper exit0只说明预期拒绝和零访问检查成功。模拟全184控件diagnostic保留2个可选踏板未知、inner exit1/unknown_inputs/incomplete_or_failed；只有明确4控件explicit_subset诊断bounded_complete/exit0，未把subset冒称全档完整。两种诊断physical_qualification=false、authenticity_verified=false。包内三种演示加legacy/extended目录额度短探针共5pass，失鲜demo的exit1是清除成功后的预期状态；短探针不替代12组60秒预算原件。

包外driver源码与记录的argv仅使用独立匿名stdin pipe、每次fresh继承FD或`/dev/fd/N`公开FD路径；未将token写入普通文件/argv。B driver另实际逐证据文件检查token未出现；C诊断helper补修与专测如前阶段。报告如实保留首次driver路径错误、全档未知/断链以及“不运行实体fixture”的资格边界，没有用任意失败替代权限拒绝或用默认零冒充观测。

相对F的可见变化是任务明确要求的角色目录修正，以及显式启动选项/多display扩展、新表/预算/演示资源、GUI独立显示呈现修正和离线helper pipe；owner/执行权限/旧三角色默认/已发布工具Schema与语义没有额外已知不兼容。Pipe仍应在下一轮明确采用H，当前没有替换它的固定件。两宿主默认GUI不直接提供本CLI控制合同入口的限制仍真实存在，不能把分开验证的GUI呈现与headless演示写成直连整链。

## 第七阶段：BCR H-8与候选元数据补修（2026-11-16）

独立续审`a784f7234b2d7be488518b9189224e30b1549da4`三份测试/测试支持diff，以及`44dca5465c8d420c89955a3ae71b5fa918c9c6b6`的builder私有status与两项Python测试。**接受这两项软件改动范围，未发现新增阻塞。** 未执行测试或启动设备。新44dca Release目录仍在重建，其最终hash/INDEX须另核；此前09003b包作为历史保留，不重写。

H-8因果判断依据实际生产coalescer：只有eventTask为空才注册一个16ms sleeper，多个参数批次可在它flush前正确合并最新值。旧测试用Task.yield并不能要求别的任务已完成flush；受控合法同MainActor调度让第2批先发布，原trace只有1个registered/resumed/completed，末pending0、streams1、peer未关，真实buffer副本delta25566且参数payload最新值2，随后等新sleeper10秒超时。这个witness证明了测试等待条件不充分，**不证明无trace的历史原样单次必定同因**；报告已明确区分原诊断版自然1次pass、受控调度失败和修后重复矩阵，没有把历史唯一归因伪造出来。

修复仍保留50个500字符ID参数、5批输入、每批30ms虚拟推进、生产16ms合并、原10秒等待、最终真实peer关闭/stream0/audit断言。只把yield换成“成功sleep完成数增加或peer已关”的屏障：counter在同MainActor sleeper成功返回尾部增加，取消不增加；从它返回经HostTime closure回到生产Task后，eventTask=nil、take和send没有新await，因此另一个MainActor谓词观察完成数时该次同步flush已结束。它不是在continuation刚resume时提前声称完成。时钟既有取消/截止断言保留，另增3条counter边界断言。

诊断仅测试代码：Mirror读取SSEOutboundBuffer值副本，complete/next操作局部struct与COW数组，未写回服务器或增加产品回调/定时器/发送路径。日志记录pending/deadline、虚拟/真实时刻、实际buffer字节/值；只在失败或显式BCR_SSE_TRACE时逐小条JSONL写stderr，避免与XCTest stdout交织。早期漏trace字段/两种日志编排格式错误原件保留，不计入最终通过矩阵。

独立离线读取最终81份原生目标日志，逐份验证恰好1 started/1 passed、clock顺序registered/resumed/completed重复3次（9条）、26 marks涵盖5批start/published/sleeper/advanced/after_flush及test_exit、最后first_value5/completed3/closed=true/streams0；保存patch SHA与matrix-identity相符。矩阵为暖串30、暖并30（6worker）、6个冷首跑（串3/并3）与15个暖陪跑，81/0，没有矩阵项重试。执行器对冷路径存在即拒绝，实际6个新build-path的--build-tests均17.28–18.20秒exit0；“冷”明确定义为空编译路径，不冒称清空OS页缓存。pilot与早期格式失败不计81。

另独立重算三个xunit（run-xhjv4y54、run-ywqejsto、run-5pkhgyqa）均727总/1skip/0failure/0error，即726pass；前两分别默认并行与串行完整产品全量，第三为随后元数据补修完整全量。H-8 Python149pass，元数据追加两项测试后数量由对应最终报告给出，不把新测试提前计入旧149。产品Sources、协议、错误与冻结件未因H-8改变。

元数据补修回应此前B status旧标签提示：candidate_status只改变host-private未发布工件label；dirty或source_unpushed仍保旧local-unpushed-candidate，清洁且source已在远端时标remote-head-unreleased-candidate。当前正式重建前提为source=origin/ahead0/behind0/dirtyfalse，故新标签与事实一致；published=false、physical_qualification=false、精确source/origin字段不动，不授发布或实机资格。该label未属于冻结工具/schema enum，新两项测试覆盖清洁远端和dirty/unpushed组合，不改旧测试。新44dca包将独立登记新目录；不改旧09003b历史manifest/INDEX记录。

## 第八阶段：BCR H-5完整拆分与新元数据包（2026-11-16）

独立续审`44dca54..da91cec5a9675903403b7d5a62b3e46fee0e5c5f`全部产品/测试/文档改动。**接受这一完整本地H-5候选的软件审查范围，未发现需要新增返工的具体行为、安全或所有权缺陷。** 未运行测试/设备；候选推送前仍由监督完成fetch与精确CI核对，本段不提前声称已推/CI成功。

实质所有权：Connection真实持MIDI启动/offer/连接Task和nonce/route；Preset真实持display/alignment Task、预设读/evidence/preview唯一phase；Recovery真实持restore Task/nonce/确认上下文，经同一Preset读口取数据；ButtonFeedback真实持blink Task/语义缓存/Mock后端。Context只有原session/midi/presentation/timing/file不可变引用，Gate只有原BCL id/route，无第二值/Task/调度；RecoveryStore复用原持久restore历史/backup校验，SurfaceIntents无Task。Facade原API保持，仅装配/同步代理/一次事件分派，没有把同一类改成四个只有名字的extension。

独立从`44dca54` Git对象对照主迁移目标选取80个原方法body，使用保留字符串literal的token序列比较：75个完全相同；5个差异逐路审阅为`selectSource`转发原清理、`connectHardware`把旧复用alignment句柄分成Preset alignment与Recovery restore两个真实句柄并均await、两个restore入口存入实际restoreTask、performRestore使用自身取消句柄及Preset读口委托。共享取消/nonce/Gate与构造/事件派发另人工逐分支核对，不把token比较代替所有权审查。

关键时序保持：confirmed write在display/alignment/restore全nil时仍同步、不创建Task；有旧句柄则取消旧display并等待真实三个句柄再继续。各owner以自身nonce清句柄，Gate仅同id清，不让旧任务defer抹掉新任务；source/route/learning变化仍同步使相关Task失效，再安排原16ms frame。Recovery直接投影Preset唯一phase，备份路径/digest/设备/定义核对仍原算法，确认变更拒绝、发送/回读/持久化/同步顺序未放宽。MCP来源/权限/本地确认和Codex实物批准边界保持，不增发送出口、重试、超时或deinit行为。

引用图未见新增retain cycle：Preset弱持Recovery，Recovery强持的是同一Preset读口；Connection持两个任务口，Preset/Recovery反查连接状态及SurfaceIntents意图闭包均weak。Facade的Session/MIDI/backend/Presentation回调和Combine subscriptions也weak。原唯一SurfaceSession/Provider/runtime/Presentation继续被装配共享，没有复制业务权威或设备状态。每个周期/事务Task的weak capture与运行期间strong self形状保留；没有用新取消策略改变生命周期。

测试证据并非仅“全绿”：8个新增方法直接构造owner与假设备/真实Session/注入时钟，不构造ViewModel/Work/MCP/Provider，分别检验旧prompt拒绝、同步write、三个真实句柄drain、取消display句柄等待、旧read不清替代Task、alignment与恢复证据持久化、确认上下文变更零写、route loss实际Task取消与恢复点保留、blink准确边界/steady不发。其中三个Connection方法加上Preset2、Recovery2、Button1共8，未移动/改名/删旧case。

独立重算旧G2七例所在`ConsoleOwnerTests.swift`与基点Git对象字节完全相同，SHA `c5b8f47bce113f35f0af6556f7f4cbaef78de65343ea9f583d7c6228b46bbe9f`。最终`build/h/h5/after/{provider,gui,reentrant}.json`与原G6 raw三份各逐字节相同，SHA依次`b444b5141a82fcf045ee0f3b2bbb5834ff70fdf1c4ca8557863034743ffccb6c`、`3f865a5d2fb7d27145c4967a59ce963cb23ca6bb98d27c2cb4c2b4064895c3b7`、`d30cf83a2b138fcdcb028da3e03c11dccb6eed84f77ec05bc9175383eac4e6ff`。没有用pretty fixture或条数冒充raw字节比较。

实际最终xunit `run-o933ctc7`735总=734pass+1原skip、0failure/0error；Python151pass/0fail；客户端6通过，native/App离屏smoke及两MCP协议有原件。边界检查实际输出是**15 module allowlists、16 layer boundaries**，此前交接“20模块边界”是历史转录口径，最终汇总须用本次命令真实输出。提交前fetch已启动但未等待网络完成就commit的次序瑕疵已报告；随后完成且远端无前进，不被隐瞒为完整先fetch，此次推送前仍须监督完整fetch确认。

另只读复核正式新B元数据包`deliveries/bcr2000-surface-1.3-44dca54`：主manifest SHA `3816c660a67c3138178cb765ba512433648d2be89c71cd17c79c8b1de3a813cc`、surface manifest `dce0933c258f6871dcdb56e2c273c926033b8ff8553fe1b2cf1042bb28807288`，88/87个列明文件全部独立重算匹配；status为remote-head-unreleased-candidate，source/origin精确44dca，dirty/unpushed/published/physical_qualification均false，共享b4a。此前09003b目录作为历史保留，其旧标签提示不适用于此最终包。H-5不改变该冻结交付目录，未把它重标为H-5源码产物。

## 第九阶段：H-10预集成只读审查（2026-11-16，尚未验收）

对象为三仓尚未提交的候选：共享唯一fixture SHA `7a59a0a499441a9807fbcb4d405ac154e65fba490478ed82e6c619fd6b54bccd`（30场景/78步）、B/C两个原生executor和response_drop辅助。只读代码、fixture及实际raw/result；未运行测试，不修改代码。候选的报告schema有效不等于conformance全过，已有T18/T21/T27/T30等真实差距必须保留fail，不改产品使表变绿。**本阶段不作H-10最终接受，集中反馈以下需补强的观测/oracle。**

已确认的正向范围：两边引用同一数据SHA并拒未协调变更；物理/协议不适用有明确feature原因，缺软件authority/provenance不伪称NA。原生Fake记录由真实send入口产生，配置/输入/Task/恢复/journal等主要步骤调用既有API；B T25是同一Session上的live硬件contract journal，C计划撤销计数来自真实filter结果的多集差而非复制判断条件。T14通过真实样式/同值投影发送数及未改值核验。C T17 raw确有两根已发送motor80后两个真实input echo且无后续motor replay，不是无前置运动的空通过。T24两边都用真实现有Mock Agent工具上游成功后仅丢下游响应，SDK返回transport_unknown，真实dispatch和proxy request均1；不传真实设备输入、不写凭据文件。

集中观察：

1. **C T15** executor自己顺序调用hardware.displayPlan、fake send、recordFeedback，已经把“成功后才commit”理想顺序写进执行器，不能检验生产HardwareMain是否真正保持该顺序。应使用现有Model.apply/send故障边界或真实Debug进程，再观察其实际cache/journal，不复刻controller策略。
2. **C T22** 将copy-preview得到的native计划逐条append为accepted=true effect；真实simulator在该步只提供实际Mock状态。预测计划可作为raw witness，但不能冒充已经发生的observable transport。此场景主要断言primary隔离，应只读真实Mock/状态与真实副作用。
3. **C input/session路径** applyCapturedInput在公共入口和session分支各执行一次，存在无意重复注入，应只执行一次真实输入。
4. **C T29** 从任意copy调用setDisplayRing(1,0)后只做codec roundtrip/allSatisfy，既不检验新页绑定/参数，也潜在允许空计划真值；不能据此称新页显示计划正确。**B T29**使用真实fullFeedback非空计划，比codec-only更强，但只查endpoint已映射，未核新页的实际投影值；fixture的p1/p2同初值0也不能区分旧页错投。可协调A用可辨识的不同新页初值，并对实际page/config API产生的Mock/计划/IO及新绑定值核对，不能自己生成理想显示来使它绿。
5. **B T23** 当前forged-input还使用kind/button而不是encoding/boolean，并无CAS序号，移除origin仍是坏形状。需otherwise-valid ControlInput后只添加origin，并与普通hardware input精确permission_denied对照，不能把任意isError当伪造来源边界通过。C已真实编码ControlInput、只加origin并分开查strict parser和hardware permission，方向更好。
6. **B T15**真实Session.flush/fake失败是正确路径，但sent_value只从.sent日志取值，不能发现内部echo evidence被过早记录而事件仍failed。既有公开engine.isFeedbackEcho是原T15证据API，可读取实际失败计划的缓存证据，避免由日志失败反推缓存必空，无需改Source或新造cache。
7. **B T19**真实held reply/cancel路径存在，但transaction_progress用“有displayReadTask即0”遮住新Task期间若旧reply错误推进displayProfile的情况。raw已有new_handle_preserved却未参与pass/fail；建议reply步核实际新句柄和profile/number evidence未被旧reply改变，作为实际不变量，不另实现事务状态机。

以上作为一次预集成集中补强反馈，不把旧候选result计作最终表；其原件应保留且新结果重新给fixture/源码/命令身份。复杂抽象统一授权、authority回写或provenance机制不在本轮executor补强中实现，缺口继续真实fail。最终共享先提交推CI、宿主再锁定同SHA，之后还须完整原生/报告验证与两设备30行结果表。

## 第十阶段：BCR CI演示帧数辅助修正（2026-11-16，接受）

只读审查`f3827ffc221f03bd7ca490ba1f3f589c2ca5874b`两文件diff（包内diagnostic helper与CI证据upload）、`build/h/ci-frame/`受控前后/完整9项原件及全量日志。**接受这一测试/诊断修正范围，不是用SDK直测替代CLI运行声明。** 未运行测试。

H-5精确CI `43813077385`在231秒原样失败，未重跑同一旧提交。旧helper以1.1秒墙钟、10个目标同步真实HTTP、5Hz指定间隔推断至少4帧，忽略每个RPC耗时；给真实代理固定0.06秒延迟后旧helper明确在原frames>=4断言失败、实际2帧，证明该计数不是稳定合同。产品Sources和SDK逻辑不为此改变。

修正保留原7个真实CLI场景：两来源normal/source_stale/SIGINT加默认硬件拒绝，仍从包内zip启动CLI subprocess，验证实际有数据帧、正常退出、输入不变、单writer/只display工具、fresh先off/所有rest、假MIDI逐字节/生命周期零发送。SIGINT路径还会等待CLI的真实joint值变化后才中断。normal不再宣称1.1真实秒必有4帧，而保真实时长结束、至少1个实际frame和写入。

原frames>=4、active joint变值两条表达式原样移到新增两来源`sdk-progress`：使用包内zip的既有`run(clock/sleep DI)`，只控制数据时间，所有discover/snapshot/feedback继续经真实0.06秒代理、真实宿主与假设备IO。`execution.json`明确标SDK run/注入data clock，不能称CLI subprocess或实时Hz资格；data-clock原件显示1.1数据秒、6帧及五次0.2秒+末0.1秒sleep，run.__code__.co_filename确在交付zip。没有自己重写source/投影算法，也未虚拟RPC或设备。

逐diff确认原26个断言的功能均保留（仅demo.returncode与raw stderr本地变量重命名），新增后28个；原帧/变值覆盖在适当的数据时间边界验证，CLI中断/失鲜/IO/权限覆盖没有缩小。stdout/stderr在sanitization前仍由原始内存内容检漏，保存/上传证据做脱敏不会把实际credential leak断言变绿。CI仅新增`build/ci-status-panel-demo/`上传，保留失败证据，而非删失败用例/重试旧CI。

实际原件：`controlled-slow-before.log`在旧原表达式RED；`controlled-slow-after.log`同真实慢RPC通过SDK 6帧。`final-package-check/report.json`9pass/0fail/0skip，原7CLI场景加2SDK场景，所有正路径cleanup_failed0；normal实际6帧不是事先硬写计数。`final-native-full.log`735总=734pass+1原skip，`final-python-full.log`151pass/0fail，产品/锁/旧断言无修改。新报告必须持续把CLI与data-clock SDK分开，不得据本修正声称硬件或CLI实时刷新速率保证。

### H-10 B预审补强子集（仍待双方最终验收）

只读`build/h/h10/hold/`B候选与`preaudit-546f/`原件，fixture已协调为`546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384`。此前B四项观测问题已实质补齐：T15实际Session.flush失败并读公开engine.isFeedbackEcho（原件1条拒绝、证据false）；T19旧reply后实际新handle/profile/number evidence不变并参与failure返回；T23真实有效encoding/boolean/current CAS请求与仅增origin的请求，分别精确permission_denied/invalid_argument，inputs/actions不变；T29新页实际绑定p2=96，真实selectPage输出96、同原生plan匹配，不再只检查codec/端点。建议T15再要求拒绝试验确有至少一条被拒发送，防未来未发送的空通过；当前原件确有真实拒绝。此处仅接受该子集的补强方向，C预审四点及H-10最终同SHA/全量/30×2表仍未在本段验收。

## 第十一阶段：并发远端接入边界与C H-10补强收口（2026-11-16）

并发远端B `da91cec..09d4a39`新增12提交/133文件，不由本窗口覆盖或重写。独立静态重点核了SurfaceSession历史/scene/monitor、配置/冻结参数投影、硬件SysEx观察、Output metadata比较、隔离replay和H5组件委托兼容：未见必须阻止“只重放自己f382”的具体硬件或冻结语义冲突。replay只构造新Mock及不可连接device、跳过OUT、无live/Provider/输出端；scene/undo先整批查当前保护再走既有setParameter发送门，color/scenes元数据不生成反馈；functional比较仍包含所有非color/scenes字段；SysEx仅被动观察。MCP冻结parameterInfo剥离local color，strict simulation decoder保持v7子集。此为集成风险范围静态结论，**不是133文件新功能整体验收**，仍须rebase后实际全量/原黄金/冻结与精确CI。

09d4a39的CI脚本原只强制warm-cache job300秒、cold豁免且计时排除排队/收尾，不符合本轮整套CI五分钟要求；已立即停报。用户随后明确“无冷构建例外、仍整套五分钟”及“允许rebase另一窗口改动”，监督按此授权只重放自有helper、保12远端提交；CI/Linux错误由开发另提案修复，不能用豁免的绿证明预算。另提示H-10 hold含旧完整Package.swift，只能恢复其H-10小diff，禁止覆盖远端新portable slice。未运行任何测试/设备或自行rebase。

C H-10最终补强静态复审对象为当前唯一fixture SHA `546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384`与`build/h/h10/final-546f/`对应executor。**接受此前四项观测补强，不再将旧7a59候选作为最终证据。**

- T15选择真实GUI Model.apply/send故障边界；预条件要求真实cache不匹配、实际非空数值计划，flush后实际failed attempt非空/失败日志非空/无accepted transport/真实lastSentRings nil均参与失败判断。Mirror只读实际CompactState缓存，字段不可读会明确失败，不以空fallback放行；没有再由executor自己规定ack-before-commit顺序。
- T22的copy计划仅留raw projection witness，明确is_not_IO；真实simulator.feedback事件/Mock ring是观测来源，不再把预测native消息append accepted effect。primary隔离仍从真实两实例状态与effects检验。
- applyCapturedInput公共入口仅一处，session分支不再重复注入。
- T29调用实际loadConfiguration(resetValues:false)取得真实plan并送真实Fake，独立从数据页绑定/参数初值96取oracle，核实际binding/值、非空数值plan、codec实际投影、Mock从position1到10及原observed层不变，不用任意copy.setRing(0)或空allSatisfy作为正确性。

最终raw/result为24pass、3真实fail（T21/27/30）、3协议NA；schema有效与conformance失败仍明确分开。监督另独立复算`build/h-main/c-h10-final-546f-independent.json`；完整workflow126pass、Swift354pass+1旧skip、HTTP73pass+1旧skip的最终命令/provenance在同目录，未把旧开发结果冒充最终。产品Sources/旧断言无改，缺抽象权限/authority/provenance不为表新增理想reducer。共享最终全量提交/推CI、宿主同SHA锁定后的最终路径验收仍须监督收尾；本段不是提前声明H-10已推或整轮签收。

## 第十二阶段：最终CI重基补修与C并发远端接口停报（2026-11-16）

### B CI纯测试/预算集成（静态范围接受，实际CI另核）

只读比较`09d4a39..ce79909..10b7d56`远端两项Linux测试修复及`10b7d56..ceec08871292846cebabba3a2e34f529a12c26cc`自有重放两提交。远端修复只动Tests，无Source差异；41文件主要把MainActor同步XCTest入口改成async，断言未删除。stdio从实例fulfillment换静态waiter再到SendableCounter，仍实际启动/bin/cat、发送hello、真实readLine等值、原3秒单调deadline、恰好1次完成；没有替代真实stdio或延长阈值。Darwin-only fixture改静态makeFixture，原实例委托保留，避免Linux XCTestCase转移/初始化问题，没有重复再加等价fixture补丁。

自有helper重放`5cbd0e0`保此前f382功能；`ceec088`完全移除cold例外。ci_job_budget按实际run.created_at到当前live check计时，包含排队/setup/cache与其它job已耗时间，冷暖统一elapsed>300失败；cache-key只作诊断。明确post-job/其它job可能尚未结束，最后由监督对完整精确SHA run的created_at→updated_at再核300秒，不能以本step提前代签完整run预算。新增队列/其它job晚启动及冷精确边界测试、文档相应更正，生产允许模块/Source/工具Schema未改。**该静态修正范围接受**，不提前称重基后全量或远端CI已过，原失败CI仍保留，不rerun刷绿。

### C并发远端（F/headless安全范围未见新增阻塞；已发布GUI语义需停报）

只读`4796b37..1eddf24963f080830c699fdc5a0e9a9991a76a36`12提交/92文件的集成重点，不代验所有新GUI功能。HardwareMain、HardwareMIDI、CompactSimulatorTransport、硬件profile/CompactHardwareSurface及两个headless入口未改；CompactSurfaceSimulator仅对新local runMacro action增加unsupported_mapping分支，原参数映射不变。Core宏复用既有setParameter/fromAgent/drivesMotors门，未新增motor/Program Change词汇或远程硬件输入入口；新的capture互读保持foreign device不replay、独立Mock隔离。H6清单为新增文件分类，没有放宽角色边集合或改checker。默认发现/冻结fixture仍须C实际canonical和完整回归佐证，不能只凭本静态范围宣称全GUI兼容。

**已确认并立即向监督停报一项已发布接口语义变化**：`0.2.0` tag的`docs/SOFTWARE_WORKFLOWS.md`119–127明确记录GUI支持最多16项JSON-RPC batch、批次预留额度、protocol2025-03-26；新43b0760/LocalMCPServer删除batch执行分支、明确拒整个array，并将旧HTTP/MCP测试改为新协商/拒batch。该行为确已出现在发布tag的文档/实现，不能笼统说只是未发布假设。F交付仅headless，故此项不破坏F Pipe headless路径，但在“已发布合同语义仍不改”边界下，单纯用户同意rebase并不自动授权破坏性GUI协议迁移；须监督核实是否另窗口有用户当次明确授权/迁移裁定并如实报告。此处不自行回滚/覆盖另一窗口提交，不修改Source，不据新测试绿消去发布语义差异。

## 最终限定接受（2026-11-16；独立只读收口，非终审）

本阶段只读最终提交/精确CI原件、H-10结果与raw、正式包/INDEX/Pipe追加证明及监督汇总草稿；离线重算hash/关系/guard，没有运行产品测试、包内工具或设备。**本轮软件工作及所列交付范围限定接受，未发现新增阻塞；终审仍由另一位只读审查者决定。**

### 最终主线、CI与H-10

精确CI JSON独立读取终态success并重算created→updated：共享`83247ee4a70ed9e366e8653137e5f762144b294d`/43816966861为79秒；B `be3d29f323156d14c066099faa7dd67a2801ca7d`/43819692001为286秒；C `4739a205e58ae6908ff7d71274ebd56bb719e2f4`/43818784228为143秒，均在300秒内，无冷例外。B Linux成绩是实际portable slice 479pass/0fail/0skip，不称App/CoreMIDI全量；此前476是另一精确SHA的成绩，不混算。早期CI失败和所有受控/开发失败保留，不rerun旧失败提交刷绿。

最终H-10两报告及raw的SHA与`build/h-main/final-h10-report-validation.json`相符，host_revision分别精确be3/473，fixture共同SHA `546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384`。独立逐关系重算所有已执行expect（含失败步骤）B55/C78条：pass步骤无假通过，scenario状态与真实step fail一致；共享validator的assertions_checked=48/72只计通过步骤，不能当全部expect总数。B17pass/3fail/10NA、另T25一个motor step NA；C24pass/3fail/3NA，60格共41pass/13NA/6fail。

最终重点guard已核：B T15非空本步真实拒绝attempt且原engine echo无证据，T19新Task/Profile/number evidence保留并影响step判定，T23 otherwise-valid CAS/boolean与origin唯一额外字段的精确拒绝对照，T29 Data p2=96与native plan/实际TX96；C T15真实Model.apply/send失败与实际lastSentRings nil，T22 effects无预测IO，输入只一次，T29真实配置API/非空计划/独立Data96/Mock位置变化及原层不变。response-loss为真实Mock动作已成功一次后才断下游、SDK未知且请求/dispatch一次，更新后的proxy只透明转发既有headers，不合成协商成功。没有为中性表绿新增权限/队列/去重/route/authority归约器或改产品。

6个失败仍如实保留：B T18、C T21为理想“统一GUI/远程/undo动态授权门”的表达接线差距；两边T27/T30分别共同缺外部authority拒写→UI、显式endpoint provenance。它们不等于新发现的已发布本地/Agent分权安全回归，也不等于两宿主在所有失败格互相不一致。schema/CI harness有效不代表场景全符合，Kit抽取仍须面对这些差距，不能据本轮有效报告直接抽取。

### 最终正式交付与历史保护

独立逐路径/文件hash核新B正式Release `deliveries/bcr2000-surface-1.3-be3d29f`：主manifest `ba77580cd5276d680454ce8852c03b2b836bf4afc3c186b96c86d5d2098527bb`、89列明文件全符；surface manifest `c225397dedff1744a63ddf30bcac0e3106a1193420e5a6f6fa9cf12c8cc1cf12`、88文件全符。source/origin精确be3、共享832、dirty/unpushed/published/physical_qualification均false，status准确为remote-head-unreleased-candidate。runtime SDK旧6成员逐字节同F，仅加demo5且与共享832 Git对象字节同；成员与AST均无test-support泄漏，四冻结fixture及hardware-map字节同F。此前09003b/44dca留作历史，不给旧包追填新SHA。

实际新包外outside.log JSON独立读取：四fixture15/0/25、17/0/48、27/0/56、29/0/68，合88pass/0fail/197原能力skip；capture/verify各exit0；Frozen25在实际38工具目录通过；Release模拟三种真实CLI加一个独立SDK-progress共4/0/0，fresh/清除/输入隔离保持。实体只静态describe/candidate verify，Release fake精确guard exit2且无backend，不算实机或实体fixture运行。H-2时延证据仍固定历史binary/patch，不冒称最后整合功能后的时延SLA。

C正式包继续冻结`deliveries/xtouch-surface-1.4-4796b37`，主`397e068fadce4ba9737d64b83190ca5648922444f110ed86b7077c41394e9d27`/61文件和simulation `cf3f9cb79954c20364fd1c966acb72177eb5680cd14cdc9fac89e375ecbe2226`/32文件独立重核仍exact；来源4796/共享b4a明确不同于最终源码473/832，不冒作新GUI功能包。其全档诊断未知两optional pedals/disabled断链的inner exit1保持，只有明确subset exit0；外层零访问wrapper成功不等于完整观测或实体资格。

Pipe唯一获准文件最终补充1131–1168行，独立重算整个此前文件prefix SHA与`pipe-h-final-supplement-proof.json`相同，并核开工原F/G前缀仍相同；1063–1128主H节及旧内容不改。INDEX/旧目录保护、正式包的精确来源与hash均有监督独立证明，未改消费方代码或固定件。

### GUI授权、汇总与剩余边界

此前C 0.2.0 GUI batch/2025-03迁移停报已取得用户明确“已明确授权这项GUI迁移”，`remote-concurrency-user-decision.json`保留当次scope；据此解除该项暂停，仅该GUI迁移，不声称GUI普遍向后兼容或扩大到F headless合同。另一窗口新增功能保持原提交且按用户要求整合，不代其功能整体验收或全部归为H成果。

监督草稿的主要结论/数字/限制已复核。建议措辞精确化：H6是“8条逆边诊断记录”而非8独立bug，15段是函数/属性body；validator48/72仅通过步骤，全部已执行55/78；“本窗口发起的main推送”与他窗口已推区分。最终proof占位由监督收尾，不在本独审代填。

本轮无真实设备/执行器连接、无opt-in实机测试、无tag/Release或根仓提交。连续显示仍共用有界FIFO，慢读/断链清除仍可能失败，默认CLI不直连两GUI；文档已明示这些现状。实际USB吞吐/当前预设/联合Pipe实体链仍待在场验收。KIT_PROPOSAL按最终be3/473重新计量、给3仓库方案/锁/顺序/风险，待用户选择，没有建立仓库或移动代码。**以上是有明确范围的软件限定接受，不是终审、发布、物理资格或未实现理想架构的通过证明。**


## H 轮最终 CI 政策补记（2026-11-16，只读窄范围）

只读核 B `3e81ac22f53712a464c44ab7bcf9dc348b541cba` 的四文件 CI 修正：workflow 三处 gate、预算脚本、其测试、Linux 检查说明。保留外窗口三 job 与既有检查结构；脚本统一从 run.created_at 计时，300 秒边界通过、301 秒失败，冷缓存和排队均无豁免。直接核 Git diff：相对 `73a50eb`，产品 Sources、所列原生 Swift 测试目录、Package.swift 与共享锁无变化。本次未运行测试或宿主。文档仍有一处“Both live gates”措辞，实际 workflow 是三处；这是非阻塞数量笔误，不影响三个 gate 的执行。

独立读取 `build/h-main/ci-b-final-policy.json`：精确 SHA 的运行 `43825722294` completed/success，delivery、core-linux、checks 三 job 均 success；created_at 07:42:44Z 至 updated_at 07:44:59Z，整套 **135 秒**。不把此前 be3 的 Linux 数量或耗时挪作本次结果。当前 B 验收源码为 3e，功能/正式冻结交付仍保留 be3 快照，正式 Bbe3/C479 包和 INDEX 不因本 CI 尾声重写。

最新 H10 两组 report/raw 哈希逐字节重核与 `final-h10-report-validation.json` 相符：B host3e 17pass/3fail/10NA，C host473 24pass/3fail/3NA；60 格仍 41pass/13NA/6fail。validator48/72仍只计通过步骤，全部已执行关系55/78的既有审查结论不变。C 本地 H 验收提交473已推且工作树干净；后来 origin/main 的独立 N5 `3f5e5a4` 不纳入 H，不检出、不运行，也不作其 CI/功能通过声明。不得将当前远端与本轮验收/冻结包三个快照混同。

Pipe 末尾1171–1175行补记的 `pipe-h-terminal-ci-proof.json` 已独立核对整个旧 prefix 与当前全文 SHA，旧内容未改。KIT 的 B Session 计量1059行反映3e快照，不代表已抽取。以上窄尾声无新增阻塞，延续前述限定接受；另一位终审者仍须作最终签收。
