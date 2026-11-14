
## 2026-11-12 C0 — 盘点、基线与行为锁定

- 提交：`72e19f9`。本轮基线 `6cf23c1`，工作区干净，`1611be8` nonmotor workbench 已在本检出；按用户新授权解除 U2 与暂停，不访问旧检出。
- 符号盘点（路径均本仓）：Core `Agents.swift:3–40` 定义 AgentPhase/AgentSlot/MockAgents 与 agentFeedback；`Parameters.swift:24–35` normalized/midiValue/isSwitch，`:81,155` .agent校验/输入翻译；`CompactSession.swift:93,105,145,286` updateAgentLights、归一化、设备投影、Agent绑定灯光。App `ConsoleModel.swift:54,335–360,470,545` MockAgents、agentPrimary、advanceAgents及硬件/Mock入口；`ExternalServices.swift:33–66` MCP agent_primary；`PanelPresentation.swift:301,361` AgentSlot/意图，`ConsoleModel+Panel.swift:49,198` 状态/意图映射，`WorkspaceTabsView.swift:58–63` Agent显示，`ParameterWorkspace.swift:66` isSwitch编辑。
- 既有锁定：Core `mockAgentsRequireApprovalAndEncodeBothLEDModes`、`actionLEDsNeverLatchAndAgentLightsSurviveBoundaries`，App `agentCannotApproveItselfAndStateExposesDeferredMotors`，`idleTicksDoNotPublishAndModelOwnsScheduler`；Core `parameterMappingSynchronizesSharedBindingsAndHonorsTouch` 已确认触摸写入不发送、松手恰好一条对位。新增自定义两层绑定映射/移除覆盖，并为换层、重连、配置、档案重设的 Agent灯恢复补上显式无电机断言。
- 基线 Swift 121（Core62/App56/Localization3）；最终 Swift 122（Core63/App56/Localization3）全过；swift build、命令校验、14个Python工作流测试、diff check通过。日志在忽略的 build/build-c0-*.log。Linux和实机未验证；硬件清单未改。
- D3 差异：旧minimum锚点：范围1…10 step3、raw4旧4新3；端点：同范围raw9.8旧10新10（最大端点仍参与）；中点：0…10 step2 raw3旧4新2，负数raw-3旧-2新-4（较低候选）；无步长旧step0翻译为nil，raw0.37两边保持0.37；isSwitch翻译为toggle，中点相等归最大（保持）；宿主构造缺省default0与共享必须显式default不同，保留宿主文件字段并显式传值，不偷偷改磁盘默认；共享中点计算避免minimum+maximum溢出。
- 内置neutral全部0…127 step1、audioExample全部-60…6 step0.5网格一致，预置默认值不变；位于网格平分的写入改下取（neutral 12.5旧13新12，audio -12.25旧-12新-12.5）。测试夹具gain -60…6 step0.5的现有-12.3结果不变；p 0…10 step2的cycle[1,3]由[2,4]变[0,2]，C1更新数值期望且保留同样的循环断言。其他测试参数为默认范围/整步或toggle无数值差异。
- 有意行为变化：本任务无。请求：无合同缺口。

## 2026-11-12 C1 — 共享参数规则与锁定获取

- 提交见下方完成补记。ParameterDefinition.normalized改用共享clamp；保留版本1磁盘字段isSwitch/数值step/defaultValue，step0仅在适配边界翻译nil。7位投影和13段灯环仍在宿主。
- 有意变化：以0为锚点（range1…10 step3 raw4从4变3）；所有平分取较低值；neutral12.5从13变12，audio-12.25从-12变-12.5；既有p夹具step2从2加3，5从6变4；cycle[1,3]从[2,4]变[0,2]。原有其余断言不变；新增端点、负数平分、无step、toggle、巨大正范围安全中点、预置默认不变和旧磁盘shape roundtrip测试。宿主缺省default0保留并显式传给共享定义。
- D2按用户新授权改为完整SHA锁与stdlib+Git获取：Package仅依赖build/dependencies/SurfacePlugins；setup/build/test/package读取本地环境后ensure；直接Swift先只读verify，拒dirty/错SHA而不拉网。SURFACE_PLUGINS_SOURCE与legacy PATH都只从Git取锁定的已提交SHA，绝不直接编译相邻工作文件。Canonical helper/真实Git测试由B实现后复制；锁暂为58f69af，M2/M3结尾会统一A最终SHA。
- Swift124（Core65/App56/Localization3）全过；swift build、命令校验、24 Python工作流测试（含10真实Gitmanager测试）与全仓格式检查通过。无Linux/实机结论，硬件清单未改。
- C1完成提交：`e18afc3`。C0测试文件另有仅SwiftFormat排版修改，无断言删除。
- 测试计数补正：上述Swift 121/122/124是Swift Testing三目标合计，另有9个XCTest（PanelPresentationTests）一直运行且通过。因此总基线130、C0=131、C1=133；没有减少任何既有测试。

## 2026-11-12 C2 — 七态Agent、事务注册、中性动作与反馈

- 提交：`ec131f6`。依赖升级固定`2003f8b`，manifest只读guard通过，canonical helper SHA256 `a1ed748932ebf61ec2833466bdece524017007478d4f8b032da708a763e04fa0`，共同manager测试同步到11项。
- 用共享AgentPlugin与唯一RemoteRegistry替换MockAgents；GUI、时钟和旧MCP操作同一个binding里的plugin值。宿主保留只读AgentSlot展示映射（phase为共享AgentRunState alias、增加progress/statusKey）；primaryActionLabelKey由展示适配计算，视图不新增业务判断。三语新增queued/error。
- 输入来源：实际硬件hardware、Mock面板/界面interface、远程remote。共享localOrigins策略保留起点硬件和界面可批准、远程不可批准；不再依靠宿主phase旁路guard。旧MCP返回phase/权限错误语义保留。
- 会话仅按IndicatorID缓存语义状态，配置适配器翻译旧.agent(Int)到ActionReference/IndicatorID；running=on/waiting=blink/其余off。所有启动/层/重连/载入/更新路径不获电机召回权限；最终触摸发送保护未改。
- 事务注册：候选整批命名/版本/全局namespace冲突校验后才start；失败不留残留。不同插件嵌套namespace冲突拒绝；同插件多instance仅相同完整descriptor可共存，state/parameters按instance隔离。设备反馈仅绑定默认agent实例，其他实例不会串灯。
- 必修R2-03闭环：新增嵌套动作/指示冲突、空localName、空白/空段坏名、先校验再start、失败保留既有registry与双Agent互不串状态/灯光测试。通用registry为RemoteRegistry适配，后续M3不创建shadow mock。
- 有意变化：启动queued/off，+0.45秒running/on，+2.65秒waiting/blink；批准后+2.25秒completed/off，取代原先直接running与2秒阶段。更新旧测试只改相应时间/数值/七态表示，触摸/召回/重连/NonMotor断言不减。queued可Interrupt，error显示且映射off。
- 验证：137 Swift（Core69 + App Swift Testing56 + App XCTest9 + 本地化3）、25 Python workflow全过；build、命令校验、SwiftFormat/Ruff/diff check通过。日志build/c2-*.log。Linux由监督另跑；实机未验证，硬件清单不改。
- 后续：A正在按R2-05补typed replace的事件追踪，M2/M3使用有时间/事件的新API。

## 2026-11-12 C3 — 架构与用户/开发文档

- 提交：`2f6e9d4`。更新TODO、AGENTS、CONTRIBUTING、FreeCM/软件工作流/共享包说明，记录七态时间线、localOrigins审批、旧配置数值规则与Git锁定获取。明确两个宿主无源码依赖，跨宿主验收归监督汇总。
- 用户已明确授权本轮同一线程维护必要的展示契约/视图，TODO记录例外；视图仍只读快照/发意图。硬件检查表/实机结论未动。
- 检查：命令校验、diff check通过；无产品代码变化，沿用C2的137 Swift/25 workflow/build/format结果，无额外重复完整构建。行为变化无；开始M2/M3。

## 2026-11-12 M2-C — 可选业务插件、共享输出与保护配置

- 提交：`a3c01fa`。显式`--robot-plugin`/`--chassis-plugin`/`--output-plugin`分别或组合装配，默认仍只Agent；全部在同一个RemoteRegistry，模拟器各有host UUID lifetime；不加控制器分配、不触发电机召回。Agents工作区的新增只读`PanelSnapshot.businessPlugins`显示模拟/输出状态，适配器映射，视图只渲染。`--reference-arm-example`显式加载无设备分配的参考参数。
- 宿主注册删除自建较宽松namespace验证，先调用共享整批install完成完整验证，再逐实例handle(.start)与accept，一次提交；R2-03统一到共享规则。
- 参数独立`externallyProtected`可选字段保留到共享定义，远程写同时要求agentWritable且非externallyProtected。按D12加v2 fence：普通neutral/audio/旧v1原shape原样往返不新增字段；任何v1携带保护字段（即false）均拒；受保护示例显式v2，新App支持v1/v2，旧App的version==1检查拒v2。测试保标记、旧shape、伪装v1拒绝且当前会话不变。
- 有意收紧：原scalar安全业务核心和OSC编码改为共享模块（旧scalar API仅转发），OSC要求可信actual与独立heartbeat，0.3秒超时、0.1单周期上限、0.25/s限速和float32范围内量化。生产未实现可信遥测receiver，普通启用保持关闭并显示原因；不把目标/发送值当actual、不再让250ms调度自喂心跳。内部可信adapter入口仅供真实接收端/显式fixture，不暴露给remote；默认拒远程output enable。runtime生产时钟改systemUptime，原now注入测试保持兼容。
- OSC旧发送断言保留：明确独立可信telemetry fixture仍验41包、60包和精确限速值；另测缺actual/缺heartbeat、实际值fresh但heartbeat超时、请求不能制造观测、ASCII地址、显式rearm等。测试时间统一model.runtimeTime并断言两个age，隔离失败原因。
- R2-08闭环：发布比较包含真实businessPresentations，连续active chassis模拟中generic语义不变而actual/detail改变仍触发UI刷新；已ready后非有限actual/heartbeat时间立即关闭并通知，后续tick无新发送。最终触摸发送、只听、观察、nonmotor工作台与实机清单均未改。
- 验证：145 Swift（Core73/App Swift Testing60/App XCTest9/本地化3）、25 Python、build/commands/format/diff全过。日志build/m2-*.log。stage锁`be63ff6`已实际Git获取编译；M3会同步A诊断字段后继最终SHA。Linux由监督汇总，实机未验证。

## 2026-11-12 M3-C — 共享远程工具与最终锁

- 提交：`72c4405`。最终共享锁`abc51e8db3cda36288954603679fa48b075298e3`已通过manager显式update并从build/dependencies实际编译；含R2-09 trace对象与MotionSafetyDecision.parameterID诊断后继，与B共同锁对齐。
- 既有认证loopback MCP挂共享surface_ descriptors：inputSchema/outputSchema逐项原样转发，registry按严格共享parser执行。旧get_state/set_parameter/agent_primary仍原分支/schema/envelope/error；新成功raw共享JSON text+同值structuredContent，新失败稳定RemoteFailure{code,fields}+isErrortrue。mutation检查既有宿主写权限，context使用同一host uptime与新UUID grant，默认禁止output enable；没有origin/actual/heartbeat伪造入口。
- GUI/时钟/legacy与新工具共享唯一plugin值/registry/epoch。capabilities列实际安装实例；events有256条有界journal，旧epoch/过慢/未来cursor报gap，纯读无状态/事件副作用，失败不提交state或journal。新工具为有意新增行为，旧工具已有返回phase的queued时间线变化见C2。
- R2-09闭环：所有new outputSchema均object root；两trace工具raw结果统一{samples:[...]}，适配既有2025-03-26协议，不改旧transport协商。所有新返回都有structuredContent，不再存在trace顶层array。
- 验证149 Swift（Core75 + App Swift Testing62 + App XCTest9 + 本地化3）、25 Python、build/commands/format/diff全过。Core对照独立shared Registry的精确schemas/同Agent序列payload，测epoch/gap/256容量/失败原子与纯读；App验旧新工具同Agent、来源伪装/自批拒、可选output策略/未制造telemetry。真实loopback传输检验成功、失败、trace对象的text和structuredContent一致，并保留Origin拒绝。日志build/m3-*.log。
- 有意变化仅新surface_工具及既已列明的共享迁移行为。Linux由监督统一验证，实机未验证，硬件清单未改；clean提交后的原生artifact/启动结果另补。

### M3-C 原生最终产物验证（clean `72c4405`）

- Debug app构建、ad-hoc签名与strict codesign验证通过；带全部`--robot-plugin --chassis-plugin --output-plugin`的隔离`--startup-smoke`通过，返回`hardwareAccessed:false`。
- Release构建、ad-hoc签名、ZIP/DMG与SHA-256 sidecars生成成功，Release隔离启动通过同样marker。产物在忽略的`build/package/`，日志`build/final-native-debug.log`、`build/final-native-smoke.log`、`build/final-native-package.log`。Debug Info.plist来源提交`72c44056897965df39adbba12ab3430464f8319e`、dirty=false。
- 以上是软件/原生启动验证，不是鼠标目视验收、MIDI硬件或执行器验证。无推送/标签/远端创建，工作区干净。

## 2026-11-12 C-final — 兼容说明与示例本地化收敛

- 提交：`3e59bea`。按监督批准补C1 metadata严格验证说明：纯空白ID/name、range/step商不可有限表示的极小step会拒绝；这是C1已引入的有意收紧，现明确写入提交与兼容文档。新增失败原子测试保留当前configuration和值，neutral/audio仍可用。
- 按审查建议把reference-arm默认name/group恢复为Core稳定键；App仅在显式创建示例时按已选语言翻译为英/简中/繁中，用户修改/导入字段始终作为数据保留，不随显示语言变化自动重译。此为M2英文默认名的小范围有意修正。
- 验证按监督要求限定相关范围：5项Swift定向全过（含新增2项）；全仓格式、命令校验、diff check通过。当前共定义151项（Core76/App Swift Testing63/App XCTest9/本地化3），未把定向运行写成全量151通过；最近全量仍是clean72c4405的149项与25 Python。
- Debug/Release/ZIP/DMG原生证据如上来源仍明确`72c4405`，没有为此小收敛重跑相同Release流程。最终共享锁仍`abc51e8db3cda36288954603679fa48b075298e3`，manager和11项共同fixtures与B逐字一致；仓库干净。实机、鼠标验收仍未验证。

### C-final 产品代码最终验证（clean `3e59bea`）

- 按监督要求，示例本地化涉及产品代码，因此在clean `3e59bea4a32cb80c6fbeb3db4d7e7bcd1439261b`重新跑完整151 Swift（Core76/App Swift Testing63/App XCTest9/本地化3）全过。
- Debug构建、ad-hoc签名、strict验证、全optional plugins加reference-arm-example的隔离startup全过；Release构建/签名/ZIP/DMG/隔离startup全过。Debug与Release Info.plist均嵌同一`3e59bea4a32cb80c6fbeb3db4d7e7bcd1439261b`且dirty=false；ZIP/DMG sidecar复算SHA256一致。startup marker均hardwareAccessed:false。
- 最新产品产物日志：`build/final-all-tests.log`、`build/final-head-native-debug.log`、`build/final-head-native-smoke.log`、`build/final-head-native-package.log`。产品代码至此冻结。后续R2-10仅文档/分页测试，不改产品与共享锁，也不重复Release。

## 2026-11-12 R2-10 — 有界事件分页文档与回归

- 提交：`9cc69b5`，仅文档/测试，产品代码与共享锁不变。修复SHARED_REMOTE错误cursor指导：正常分页用最后返回event.sequence，latestSequence只是高水位；gap先refetch snapshots再重锚，不能把未返回事件视作已消费。
- 新增limit2/capacity256分页测试，分页期间追加writer事件，最终精确得到1…7全部sequence且不重不漏。定向1项通过，格式/命令/diff通过。当前定义152（Core77/App Swift Testing63/App XCTest9/本地化3）；最近完整151在产品代码最终`3e59bea`全过。
- 最终HEAD为`9cc69b5`（doc/test后继），Debug/Release/ZIP/DMG产物source明确仍clean `3e59bea4a32cb80c6fbeb3db4d7e7bcd1439261b`；按监督要求不为纯doc/test重跑Release。所有产物/源码保留本地，未push/tag/remote creation。C仓与共享依赖cache干净，硬件/鼠标验收未验证。

## 2026-11-12 R2-12 — Float32初始实际值精度安全边界

- 提交：`0b40a25`。共享锁升级为`649a7066d372c6f2a978f9126f3ed175858bf3f7`，manager实际Git获取、从build/dependencies编译；B/C仍用逐字相同canonical helper与11项fixtures。
- 真实漏洞修复由共享gate实现：Float32初次/重武装seed时，任意Double actual若不能精确表示到OSC Float，返回invalidActual/parameterID与`output.actual_not_float32_representable`，不写outputs/baseline并撤武装，后续需要显式off/on。Double输出不变。宿主不复制数值检查，只按共享reason映射英/简中/繁中“实际反馈精度不能安全用于OSC，请检查可信反馈源”提示。
- 新增App typed actualDouble0.1+setOSCEnabled拒绝且无包；真实Float0.25实际观测允许，并产生精确0.1875包。新增scalar适配器max0.1/actual0.1拒发，改新鲜可表示值仍需off/on；既有41包、60包及所有安全断言保留。
- 有意变化：Float32不安全初始/重武装Double观测将保持关闭；不通过host舍入制造观测。有效真实Float、Double输出、已ready路径、协议/旧工具/设备映射与触摸保护不扩大改变。
- 全量154 Swift（Core78/App Swift Testing64/App XCTest9/本地化3）、25 Python、格式/命令/diff通过。日志`build/r2-12-tests.log`、`build/r2-12-workflow.log`。
- clean `0b40a25`最终产品原生验证：Debug/Release构建、ad-hoc签名与strict验证、ZIP/DMG通过；Debug全optional+reference例子startup与Release startup均返回hardwareAccessed:false。双Info.plist source精确匹配当前HEAD且dirty=false；ZIP/DMG SHA256 sidecars复算一致。日志`build/r2-12-native-debug.log`、`build/r2-12-native-smoke.log`、`build/r2-12-native-package.log`。新产物替代旧3e59产物。
- 最终仓库与dependency cache干净；未push/tag/remote creation。Linux由监督另汇总，实机和鼠标验收未验证。除审查必修/跨宿主fixture响应外不再扩大产品。

## 2026-11-12 TODO_REVIEW C — P1/P2/P3-6 收敛

- 最终提交：`42a843aab1d7de1c2dbc106c6ba8c2d69299a0b6`。共享锁/实际cache均`add3c2404e4d2dbe3f9d0861bbda01c013018669`，通过manager显式获取并从build编译；canonical helper与11项共同Git fixtures继续与B逐字一致。
- P1有意事件语义变化：可信HB/actual以显式event:nil提交，仍校验共享独立write clock；tickOSC仅status/reason/parameterID/limited变化写output.evaluated，commands/fault保留；每步canonical值始终提交，oscOutput变化仍发布UI。仿真idle静默、连续motion最多4Hz、critical即时，使用共享policy而非本地副本；journal默认1024，旧慢cursor测试改成1028次mutation后真实溢出，gap断言保留。
- P1证据：3000次steady迭代（双sim idle加OSC actual/HB/evaluate）保留早期Agent/command/fault、无gap且总事件少于40；steady决策不追加事件但canonical输出与UI确实更新；运动100小步事件节流、critical stop即时。
- P2-1有意授权收紧仅用于new surface工具：独立60次/1秒fixed-window预算，拒绝字段reason=writeRate；reset需原writes加新默认关闭的simulation administration；realtime宿主始终拒robot/chassis advance，即使admin开启（reason=realtimeClock）。新PanelSnapshot/Intents权限字段由模型填充，视图只渲染/发意图。legacy get_state/set_parameter/agent_primary的权限/schema/envelope/errors原路径不改；预算耗尽后legacy仍按旧策略工作测试保留。
- P2-2：两sim显式maxCatchUpGap=2，与共享/B相同。测试active与未初始化大gap不追帧、位姿冻结、fault/撤权/generation更新；恢复小步不清fault/不自动重启。未初始化actual保持nil，不能宣称stopped=true；新测试中初次写错该期望已按实际事实修正，未放宽旧154项安全断言。
- P2-3有意发布前ID统一：默认用共享constants agent.mock/robot.reference/chassis.reference/output.parameters，不留short-ID alias；只有instance字段/引用变化，manifest插件ID、action/indicator namespace、旧.agent配置与ParameterWorkspace动作种类字符串不变。文档继续推荐surface_capabilities发现。
- P3-6：OSC区顶部持续显示三语可信destination actual和独立heartbeat要求，明确本版本无内建可信回传receiver配置，点击enable不能自行就绪；原错误1秒帮助改实际0.3秒。没有加receiver/假actual/新scope。三语settings离屏预览已生成并目视确认帮助完整可见，图与日志在`build/review2-ui/`；不是鼠标/硬件验收。
- 本窗口检查：161 Swift（Core81/App Swift Testing68/App XCTest9/本地化3）全过，25 Python（含manager11）、format/commands/diff全过，保留旧154全部安全断言。日志`build/review2-tests.log`、`build/review2-workflow.log`、`build/review2-format-check.log`。
- 最终clean HEAD原生验证：Debug/Release构建、ad-hoc签名/strict验证、ZIP/DMG通过；Debug全optional+reference例子startup及Release startup均hardwareAccessed:false。两Info.plist source精确`42a843aab1d7de1c2dbc106c6ba8c2d69299a0b6`且dirty=false，ZIP/DMG sidecar复算SHA256一致。日志`build/review2-native-debug.log`、`build/review2-native-smoke.log`、`build/review2-native-package.log`。
- 监督窗口另行报告此clean HEAD在官方Linux隔离环境Core81+本地化3=84、manager真实Git11通过（非本窗口自行运行），证据由root REVIEW维护。
- 最终C仓与dependency cache干净，未push/tag/remote creation。真实硬件、鼠标验收与旧checklists状态不变；U1发布暂停由监督维护。除必须review/跨宿主fixture请求外不继续改产品或重复打包。

## 2026-11-12 · S1/S2/S3 XTouch 软件 Surface Provider（首轮实现）

- 提交：`fb6933b20b774b16fba9eed2b945d0c9be96fc8a`（main，本地，未 push/tag）。保留原 `da4f479`/`19bc0c4` 面板/实体读数后继；共享最终锁定并通过受管 manager 从已提交对象实际物化 `53f20869d64491d841b50213452e93cd6c1eccb4` 到 `build/dependencies/SurfacePlugins`。151 的产品树与 53 相同，但不称 151 boundary 通过；53 为 A 的精确边界白名单后继。
- 新增 `CompactSurfaceSimulator`：复用真实 `CompactSession` 与 `MockXTouchCompact` 作为唯一交互状态，178 个按实际 A/B 层区分的稳定控件；Standard MIDI encoder 只声明 absolute 0…127，未声称 relative 实体资格。所有新输入明确 simulation/remote，CAS+instance/epoch/mapping/profile/time 全校验，clone 后 engine/Mock/journal 原子提交；无 source/hardware 远程伪造入口。先检查参数 agentWritable/externallyProtected，再返回同值 `ignored/no_change`；非活动层 ignored。未声明的业务动作赋值明确拒绝。
- 反馈新增独立 display primitives：只更新 ring/button/motor desire，不写参数、不生成 input、不制造硬件观测；触摸时 motor desire 仍延迟，release 才可协调。示例为真实七参数/七 assignments，四普通输入及三反馈角色均从真实配置发现，无手填虚构 parameter mapping。无自动 recall，无设备预设/映射/用户存储修改。
- 新 executable `XTouchSurfaceSimulator`：不初始化 CoreMIDI/GUI/Keychain/OSC，loopback-only+token，input/feedback/reset 三权限默认关闭；默认新随机 instance+epoch，显式 instance 仅测试覆盖；可随机 port0，compact ready metadata 不含凭据。支持 MCP2025-11-25/2026-07-28，notifications 返回空202且不执行 mutation；HTTP 接收以总请求绝对 monotonic3s budget 防 slow drip 占住串行 listener，另保大小/Origin/重复 header/TE 等拒绝。
- 独立交付脚本、共享 schema/fixture、stdlib 最小消费者、B 同版通用 Python SDK/可选 Pipe taskless 演练例程已加入；manifest 记录 source/shared SHA、能力版本及全部文件 hash，附 LICENSE。Pipe 工作树/服务未由本窗口修改或启动，正式生产 operator bridge 仍不得消费 Mock。
- 当前检查（clean HEAD、共享53）：Swift187通过（Swift Testing173：Core95/App75/L10n3，加 XCTest14；原175+12），共享 versioned fixture 4场景40步骤全部由真实 Mock/session+注入时钟运行通过；报告 `build/surface-scenario-report.json` 明确 host_dirty=false。25工作流及 repo command validator 通过；新 SDK11单元通过。
- 实际网络/进程：debug与Release均7 HTTP测试通过，含身份/坏编码/来源伪造拒绝、两协议同通用SDK、丢响应后旧CAS不重放、真正默认CLI同port重启instance变化、reset、A/B隔离、read-only权限及持续0.2s slow drip在固定预算截止后正常请求恢复。旧原生 GUI `--startup-smoke` exit0、hardwareAccessed:false。
- Release交付：`build/deliveries/xtouch-simulation-fb6933b`；复制到源树外目录，验证10文件hash，仅从artifact zip导入SDK，两协议SDK和minimal_consumer --exercise通过。证明 `build/simulation-artifact-proof.json`，manifest SHA256 `42ce5eceef1137e48509c858f63e91e711f5ddbef3b9c8fe1993922f0d7ee3a0`。
- 有意行为变化仅新增隔离可选合同与headless入口；现App旧3工具/旧共享业务工具和硬件保护不变。未验证实体控制台/执行器、未跑真实焊接Worker/任务链。B正在最后修订通用SDK/例程，本提交所含是前一轮11测试版；最终需与B已提交对象再字节同步、后继提交并重打包，不将当前artifact算最后跨宿主SDK冻结。

## 2026-11-12 · S3 公开SDK冻结与最终候选交付复核

- 后继提交：`83422789169e6f1a5d0111b81d517037861db8a1` 固定B已提交 `fda22cebd28d8b70b4fab46e99419c1cb4964292` 的通用SDK/示例/测试；`7cfcbb13e1b2ab25e30481cbd38987e4a1c42067` 再同步B `c027618daab5550af4de48514641dd1eeba0f53a` 的单例程命名隔离修正。当前main干净，依然锁共享 `53f20869d64491d841b50213452e93cd6c1eccb4`，未push/tag。
- 通用SDK核心及generic roundtrip例程来自fda22ce精确commit对象；Pipe例程来自c027618精确对象。`Clients/Python/SOURCE.json` / 交付内 `surface-control-sdk-source.json` 记录每文件SHA256与各自commit，未声称跨文件全部来自单一后继。SDK保持1.0.0，新增cursor永久撤销/clock与sequence水位校验已从B同版同步；生产hardware bridge未改。Pipe例程先exclusive保留输出目录再进行mutation，并按独立output路径hash生成taskless名称，避免多次fresh演练名称相撞。
- SDK/example本仓12单元通过（B另有6个legacy客户端测试不复制计数）；同SDK对XTouch真正loopback两MCP版本initialize+initialized+输入/反馈/reset/cursor失效已过。共享fixture最终40/40在clean `7cfcbb1` 上再通过，`build/surface-scenario-report.json` 的host_dirty=false、shared53及role映射均明确。完整187 Swift于clean834通过，7cfc与834的Swift产品源码未变；最终两个Release交付内二进制逐字一致，SHA256 `85706f2e2c47c58150b23066518b71b959f1b8296f7d5cf691c122d765acfab1`。25工作流及repo command validator最终通过。
- 最终候选交付件：`XTouchCompactDev/build/deliveries/xtouch-simulation-sdk-c027618`，manifest SHA256 `cb3a7d3831a6aef62290a8a01002bb14dea80f1d68d91160c344c6cc4e7253fa`，source_commit `7cfcbb13e1b2ab25e30481cbd38987e4a1c42067`，shared53。binary、LICENSE、公开tool schemas/实际profile、相同versioned fixture、SDKzip、generic/可选Pipe例程、最小消费者及来源文档共12文件均有hash。
- 独立验证：整个候选拷到源树外临时目录，验12文件hash，从artifact zip导入SDK而不读host源码，artifact generic surface_roundtrip/minimal_consumer --exercise均过，两MCP协议SDK路径均过。证明 `build/simulation-final-artifact-proof.json`；Release7项真实HTTP证据在 `build/simulation-final-http-test.log`（与本候选逐字相同二进制）。慢滴流3秒总预算、默认CLI同port重启实例pin失效、丢响应不补放、跨实例隔离均为实际socket/process测试，不是fixture或fake engine证明。
- 未验证：本窗口未启动/修改RobimPipe服务/源码/数据库，实际Pipe软件闭环由root在其新建的隔离环境验收；本交付仅提供显式simulation普通输入与权威反馈边界，不声明已完成真实Worker焊接或任何实体资格。此前fb/834交付件保留为审计中间产物，当前消费应使用上述7cfc候选及其manifest pin。

## 2026-11-12 · P1-C XTouch 宿主 R4 整改（R4-19..R4-23、R4-27）

- 起点：fetch 后本地 `17bfb14` = origin/main，干净。工作中 origin 新增硬件侧 `a4b186a`（仅 `SurfacePanelView.swift`），当时本地没有提交，按 D20 只做 `merge --ff-only`。提交前再次 fetch，状态为 ahead 3，没有分叉。共享锁保持 `53f20869d64491d841b50213452e93cd6c1eccb4`，受管依赖 `verify` 通过，没有改锁。未 push、未打 tag。
- 提交（main，本地）：
  - `53b99e6` feat(simulator): expose layer keys and pedals in surface profile 1.1（R4-19、R4-20、R4-27 测试）
  - `74dbfbf` fix(simulator): align credentials with BCR, charge budget after validation（R4-21、R4-22）
  - `0b71713` fix(simulator): name deliveries after this repository's HEAD（R4-23）
- 改动范围仅限 `CompactSurfaceSimulator.swift`、`SimulatorMain.swift`、`docs/SURFACE_SIMULATOR.md`、`examples/surface_simulator/minimal_consumer.py`、`configs/package_surface_simulator.py` 和相关测试。`CompactSession`、`MockXTouchCompact`、MIDI、硬件映射、App、`Clients/Python`、TODO 和硬件文档均未改，也没有新增 session/Mock API。

### R4-27 新基线结论
- 基线 `17bfb14` 在任何改动前全量通过：Swift Testing Core103/App77/L10n3 加 XCTest14，SimulatorIntegration 7，Clients/Python 12（需 `PYTHONPATH=Clients/Python`，与其 README 一致），工作流 25。共享 fixture 40 步全部通过。
- 模拟器不调用 `setParameter`，输入只经 `mock.*` 手势进入 `session.receive`。`4d91cec` 的 `drivesMotors` 门只由 App 的 Agent 写路径（`ConsoleModel`/`ExternalServices`）使用，`receive` 只多了 `.expression/.footswitch` 分支。因此模拟输入不受 Agent 电机门影响，与本地手动操作一致：同参数绑定的其他推子会跟随，被触摸的推子延迟到释放。新测试 `simulatedInputIsNotSubjectToTheAgentMotorGate` 锁定了这一点。参数持久化 `restoreParameterValues` 只在 App 使用，模拟器每次启动或 reset 都从全新配置开始，不读用户存储。

### 处理结论
- **R4-19**：profile 升为 `1.1`，控件从 178 增加到 184，属加法变更。`global.layer.a`/`global.layer.b` 是不分层的 button。按下（true）是普通 accepted input，`mapped_value` 为 "a" 或 "b"，经 `mock.selectPhysicalLayer` 和既有 `session.selectLayer` 同步切层，instance、epoch、mapping_revision 都不变。切层后原非活动层可以输入，原活动层变为 `inactive_layer`。释放、或按下当前已激活的层键，都记为 accepted 但不产生变化；同值重复为 `no_change`。进程内 `selectLayer(_:epoch:)` 保持原样，仍换代。踏板 `a|b.expression.1`（absolute 0..127）和 `a|b.footswitch.1`（button）使用 4d91cec 的 Mock 手势。它们没有反馈地址，所以不声明 feedback_kinds，只有参数绑定会公开 mapping。动作绑定（如 footswitch `set`）返回 `unsupported_mapping`，没有副作用。expression 没有初始读数，首次输入前不进入 seed。capabilities 未改，词表留到 P2。fixture 只按映射角色寻址，40 步不受影响。
- **R4-20**：规则是"推子显示覆盖是一次性的电机意图"。该推子收到 accepted input，或按下任一层键后，这个覆盖就不再驱动电机，之后的重绘不会把手放的位置拉回去。新的 feedback 请求会重新武装它。ring 和指示灯覆盖仍在每次 accepted input 后重放，包括被输入的那个控件，因为它们不移动实体部件。snapshot 仍报告最后的显示意图。已有测试和文档覆盖。
- **R4-21**：instance ID 规则与 BCR 相同：1..128 字节，可见 ASCII 33..126。token 必须恰好是 64 位小写 hex。`--token-file` 用 O_NOFOLLOW 打开，在已打开的 fd 上用 fstat 检查：普通文件、属主为 getuid、`mode & 0o077 == 0`、不超过 4096 字节。符号链接、FIFO、目录和组/其他可读的文件都被拒绝。也可以用 `--token-stdin`，但未像 BCR 那样强制 stdin 必须是 FIFO，文档示例用文件重定向。文档和集成测试改为 `secrets.token_hex(32)`。
- **R4-22**：input/feedback/reset 都在 simulator 值副本上执行，全部成功后才扣预算并提交。失败不扣预算；`rate_limited` 不改变任何状态。JSON-RPC 错误码：-32700 解析失败，-32600 无效请求（非 2.0 对象、非法 id、params 不是对象或数组），-32601 未知方法，-32602 参数无效（`tools/call` 缺 name）。未知工具名仍是 tool 结果 `unsupported_tool`。ready 文件用 O_CREAT|O_EXCL|O_NOFOLLOW 独占创建，并记录 dev/inode。启动失败、SIGTERM、SIGINT 时只删除自己创建的那个 inode，然后重新发出该信号。`server.run` 不会正常返回，所以"正常退出"只有启动失败和信号这两条路径。SIGKILL 或崩溃无法清理。
- **R4-23**：打包脚本默认输出到 `build/deliveries/xtouch-surface-simulator-<本仓HEAD短SHA>`，`--output` 仍可用。manifest 增加 `profile_id`/`profile_version 1.1`，合同仍为 1.0。新增工作流测试，在临时 Git 仓库和本检出中分别核对命名，不构建也不打包。

### 检查与结果（clean HEAD `0b71713`）
- `swift test --jobs 2`：Swift Testing Core109（+6）/App77/L10n3，加 XCTest14，全部通过，共 203 项（基线 197）。共享 fixture 40/40；`build/surface-scenario-report.json` 中 pass=true、profile_version 1.1、host_revision 0b71713、host_dirty=false、shared 53f2086。`swift build` 全产品通过。
- `Tests/SimulatorIntegration`：真实 HTTP/进程测试 18 项，17 通过、1 跳过（见下）。新增覆盖：两协议的 input/feedback/no_change/reset、层键与踏板、JSON-RPC 错误码、预算顺序（61 次失败加 60 次成功在同一窗口内，第 61 次成功写入才被限流且 journal 不变）、instance/token 规则、私有 token 文件（各种权限位、symlink、目录、FIFO、弱 token）、ready 文件独占与 SIGTERM/SIGINT 清理、不删除他人替换的文件，以及 `minimal_consumer.py --exercise` 实跑。
- `PYTHONPATH=Clients/Python python3 -m unittest discover -s Clients/Python/tests`：12 项通过。工作流测试 27 项通过（基线 25，加 2），`validate_repo_commands` 通过。改动的 Python 文件 ruff check/format 通过。

### 有意行为变化
- profile 1.1 与 184 个控件；层键切层不换 epoch；推子覆盖在该推子输入或切层后不再重驱电机。
- 启动收紧：非 64 位小写 hex 的 token、非私有 token 文件、非法 instance ID 一律拒绝。失败写入不再扣预算。JSON-RPC 使用标准错误码。退出时清理 ready 文件。
- 默认交付目录名改为本仓 HEAD。

### 未验证与遗留
- **固定的 SDK 1.0.0 副本不能消费 profile 1.1**：它只接受 profile 1.0，现在 fail closed 返回 `unsupported_profile`。原 `test_same_public_sdk_consumes_both_supported_protocols` 原样保留，用 `@unittest.skip` 标注"P2 由共享 SDK 1.1 替换后恢复"，并新增测试断言 fail closed 且无副作用。同理，交付件里的 `examples/surface_roundtrip.py` 和 `pipe_surface_trial.py` 在 P2 之前对 XTouch 1.1 不可用；`minimal_consumer.py`（原始 JSON-RPC）可用。请监督确认这个过渡是否可接受；否则 P2 之前需要让共享 SDK 或 profile 白名单接受 1.1。
- 本轮没有重新打交付件，旧交付目录未动，SURFACE_SIMULATION_DELIVERY 中的 `c027618` 名称仍是旧的。P2 锁新共享 SHA 后重建。
- 模拟器文件此前就不满足 SwiftFormat lint，本轮没有整文件重排。没有跑 Linux、Release 交付和实体硬件。
- 请求：P2 共享 SDK 1.1 需接受 XTouch profile `1.1`，并支持不分层的层键（`global.layer.*`）和没有反馈的踏板控件。capabilities 词表中需要 XTouch 的私有前缀能力（例如 `x.xtouch.touch_protection`），由监督裁定。

## 2026-11-12 · P1-C rebase 到最新 origin/main（D20 补充授权）

- rebase 前：本地 HEAD `0b71713`（P1-C 三个提交在 `a4b186a` 之上），fetch 后为 ahead 3 / behind 3。origin 新增 `73ad57c`（远程 MIDI）、`517a99e`（模拟器源码/测试/打包脚本整文件格式化）、`4f3def4`（远程 MIDI 帧编解码，CI 类型检查限制）。
- rebase 后：本地 HEAD `f847396`，基于 `origin/main` = `4f3def4`，ahead 3 / behind 0，无分叉。未 merge、未 push、未打 tag，没有改写已推送提交。共享锁仍是 `53f2086`。
- 新提交列表：
  - `3d1fd1f` feat(simulator): expose layer keys and pedals in surface profile 1.1（原 `53b99e6`）
  - `eb8c6c5` fix(simulator): align credentials with BCR, charge budget after validation（原 `74dbfbf`）
  - `f847396` fix(simulator): name deliveries after this repository's HEAD（原 `0b71713`）

### 冲突文件与处理
- 三处冲突都只是格式化冲突，没有与 `73ad57c`/`4f3def4` 远程 MIDI 代码重叠。远程 MIDI 文件一个都没碰，`git diff origin/main HEAD` 只包含 P1-C 原有的 8 个文件。
  - `Sources/XTouchCompactCore/CompactSurfaceSimulator.swift`（第 1 个提交）
  - `Sources/XTouchSurfaceSimulator/SimulatorMain.swift`（第 2 个提交）
  - `configs/package_surface_simulator.py`（第 3 个提交）
- 处理方式：每个文件先取我原提交里的版本，再用仓库格式器重排（Swift 用 `swiftformat --config configs/.swiftformat`，Python 用 `ruff check --fix` 加 `ruff format`，`configs/ruff.toml`）。另外把第 1 个提交里没有冲突、但同样需要格式化的 `CompactSurfaceSimulatorTests.swift` 一并重排。
- 确认 517a99e 的格式与格式器输出一致：对 rebase 前的基线 `17bfb14` 运行同一格式器，三个文件都与 `517a99e` 的版本逐字相同，说明格式器能精确复现上游格式。
- 确认没有语义变化：把我 rebase 前 `0b71713` 的各文件跑同一格式器后，与 rebase 后 HEAD 逐字相同（三个 Swift 文件加打包脚本）。其余 P1-C 文件（集成测试、文档、示例、新工作流测试）与 rebase 前逐字相同。
- 第 3 个提交说明删掉了"Ruff sorted the import block it flagged"一句，因为 `517a99e` 已经排好了导入，这句话不再成立。其余提交说明未改。

### rebase 后检查（HEAD `f847396`）
- `python3 configs/format_repo.py --check`（CI 格式检查）：通过。SwiftFormat 0/96 需要格式化，ruff check 通过，ruff format 18 文件已格式化。
- `swift test --jobs 2`：全部通过，Core109、App78（上游 `73ad57c` 加 1）、远程 MIDI 7（上游新 suite）、L10n3，加 XCTest14。共享 fixture 40/40；`build/surface-scenario-report.json` 中 pass=true、profile 1.1、host_revision f847396、host_dirty=false、shared 53f2086。`swift build` 全产品及 `XTouchSurfaceSimulator` 通过。
- `Tests/SimulatorIntegration`：18 项，17 通过，1 项按 P1-C 说明跳过（SDK 1.0 往返，P2 必须恢复）。
- 工作流测试 27 通过，`validate_repo_commands` 通过，`Clients/Python/tests` 12 通过。提交后再次 fetch：ahead 3，无分叉，工作区干净。

## 2026-11-12 · P2-C XTouch 采用合同 1.1（锁共享 68b7a5c）

- 开工：本地为 P1-C 三个未推送提交（`3d1fd1f`/`eb8c6c5`/`f847396`），fetch 后 ahead 3、无分叉。工作中 origin 前进到 `c363443`（硬件侧 fader 组织/场景/撤销，涉及 `CompactSession`/`Parameters`/App）。按用户授权与 D20，把本工作区 7 个未推送提交 rebase 到 `c363443`，无冲突，硬件语义未改；rebase 后全量复测。最终 HEAD `31461f2`，ahead 7 / behind 0，工作区干净。未 push、未打 tag，推送由监督统一执行。
- 共享锁：`configs/surface_plugins.lock.json` 改为 `68b7a5cd487f809a9715c4ab607d35c4e67ea332`，remote 保持原 HTTPS URL。开发时用 `SURFACE_PLUGINS_SOURCE` 从本地 Git 的已提交对象执行 `update`，物化到 `build/dependencies/SurfacePlugins`；监督告知后该 SHA 已在远端。`verify` 通过，cache 干净。
- 当前提交（rebase 后哈希，从旧到新）：
  - `ae9e0c7` P1-C R4-19/20（原 `3d1fd1f`）
  - `f52ab5a` P1-C R4-21/22（原 `eb8c6c5`）
  - `ef1530b` P1-C R4-23（原 `f847396`）
  - `e6433fb` feat(simulator): adopt surface control contract 1.1 with touch leases
  - `4e8c00f` fix(simulator): require a dedicated pipe for --token-stdin
  - `d734825` feat(simulator): package shared SDK 1.1 and fixtures from the managed dependency
  - `31461f2` test(simulator): keep the managed SurfacePlugins cache free of bytecode

### 改动
1. **能力词表**：`simulation, controls.stable_ids, controls.layered, input.absolute, input.button, input.hold, feedback.value, feedback.indicator, x.xtouch.touch_protection`。与锁定共享 SHA 在同一提交内完成，因为新的 `validate()` 会拒绝旧名称。
2. **会话**：改用 `SurfaceControlSession(instanceID:epoch:profile:)` 和 `reset(...epoch:at:)` 重载，删除常量 `"1"` 和 init 上的 `mappingRevision:` 参数。演示配置的 mapping_revision 为 `7bfb0ee61f447bfc`，各实例和重启之间一致，只在映射内容变化时改变；reset、层键都不改变它。no_change 改用 `controls.isUnchanged`。已触摸的推子再带 `hold_s` 输入时，只记录租约，不重复手势。
3. **input.hold**：声明在 18 个推子触摸控件上（`a|b.touch.1..9`），`hold {rest_value:false, max_hold_s:10}`。理由：touch 是压住电机反馈的"手"，掉线客户端不能让推子一直处于触摸状态。参数按钮是按下翻转，给它们加租约到期也恢复不了任何东西，所以不声明。fixture 的 `hold_input` 映射为 `a.touch.1`。
   - `processHoldExpiries(at:)` 用真实 Mock 的 touch-release 手势加 `session.receive` 回到静止值。touch 状态按推子计、不分层，所以在当前活动层释放；被压住的电机意图会像真实松手一样协调。然后 `recordHoldExpiry`，再重放显示覆盖，整个过程全有或全无。
   - executable：accept 循环以 `nextHoldDeadline` 为超时 poll，空闲到期时处理；每个请求在处理前先按自己的时刻处理到期。传输层新增 `LoopbackHTTPServer.run(nextDeadline:maintenance:handler:)`，纯加法，保留原 `run(handler:)`。
   - `surface_control_renew`：需要 input 许可，成功才计入写预算，不消耗 sequence、不写事件。`unsupported_hold`/`hold_expired`/`hold_expiry_pending` 作为 tool 码原样透传。
4. **SDK/schema/fixture 唯一来源**：
   - 删除 `Clients/Python/surface_control`、`SOURCE.json`、`examples/pipe_surface_trial.py`、`Clients/Python/tests`。
   - 打包脚本从受管依赖逐字节复制 SDK（打成可复现的 `surface-control-sdk-1.1.0.zip`）、tools/scenario schema、两份 fixture 和两份合同文档；不打包 `integrations/`、`clients/python/tests`。
   - manifest 记录 contract 1.1、sdk 1.1.0、共享 revision、共享源文件 hash 和全部交付文件 hash。
   - `surface_roundtrip.py` 改为自包含，不再导入 Pipe 脚本，只从交付 zip 导入 SDK。README 改为指向共享 SDK。
   - 集成测试从 `build/dependencies/SurfacePlugins/clients/python` 导入 SDK，并设置 `dont_write_bytecode`，因为 `__pycache__` 会让 manager 判定 cache 为 dirty，进而使打包失败。
   - **P1-C 跳过的 SDK 往返测试已原样恢复并通过**。旧 1.0 副本的 fail-closed 测试换成 1.1 pin 测试。
5. **C-n1**：`--token-stdin` 与 BCR 对齐，用 fstat 要求 stdin 是 FIFO。重定向的普通文件会绕过 `--token-file` 的私有文件检查，终端会回显 token，两者都拒绝。文档示例改为 `cat token | ...`，并新增测试。

### 检查（rebase 后 HEAD；最后一个提交只改测试导入和 README，之后重跑了集成测试）
- `configs/format_repo.py --check`：通过（SwiftFormat 0/99，ruff 通过）。
- `swift test --jobs 2`：全部通过。Core 124（含上游 c363443 新增）、App 83、远程 MIDI 7、L10n 3，加 XCTest 14。`swift build` 全产品通过。
- 两个 fixture：v1 共 40 步全部 pass，v1.1 共 65 步全部 pass（fail 0）。报告 `build/surface-scenario-report.json` 与 `build/surface-scenario-report-v1.1.json`：host_dirty=false，shared 68b7a5c，mapping_revision `7bfb0ee61f447bfc`，hold_input=`a.touch.1`。逐步结果都在报告的 `steps` 中。v1.1 覆盖 round_trip/bounded_gap/invalid/isolation 以及 hold_lease_lifecycle（获得、续期、到期回 rest、到期后续期被拒、rest 输入清租约、reset 清租约）和 hold_expiry_pending_fail_closed（snapshot/events/input/feedback/renew/reset 在到期未处理时全部 `hold_expiry_pending` 且原子）。
- `Tests/SimulatorIntegration` 真实 HTTP：22 项全过，无跳过。含两个协议的 SDK 1.1 往返（恢复项）、mapping pin、renew 的静默/许可/预算，以及真实时钟下无请求时到期：0.3s 租约在截止后不到 0.3s 内由空闲循环处理。
- 工作流测试 31 项（新增 4 项交付内容测试），`validate_repo_commands` 通过。共享 SDK 单测 24 项通过（只读运行，运行后已清理 bytecode）。

### 交付件
- 目录：`XTouchCompactDev/build/deliveries/xtouch-surface-simulator-31461f2`，Release，source_commit 为 `31461f2…`，dirty=false，共 15 个文件（manifest 列 14 个）。
- manifest SHA256：`43f569b758ce855ab953df845ec5106d15e7f8dbf9318fa1b0a470fb1cd0a47f`。
- 源树外复核：复制到 `/tmp`，14 个文件 hash 和共享源 hash 全部一致，SDK zip 与 schema、fixture 与共享源逐字节相同。
  - `examples/surface_roundtrip.py` 只从 zip 导入 SDK，通过。
  - `minimal_consumer.py --exercise` 通过。它与 roundtrip 连的是同一实例，roundtrip 已把输入设到 127，所以这次输入按规则得到 `ignored/no_change`。
  - 交付内 SDK 在两个协议下完成租约获得、续期、无请求到期回 rest。SIGTERM 后 ready 文件被删除。
  - 证明文件：`build/p2c-delivery-proof.json`。

### 有意行为变化
- contract 1.1、能力名称、派生 mapping_revision（`stale_mapping` 变得可观测）。
- 推子 touch 可带租约，到期自动松开。新增 renew 工具。
- `--token-stdin` 必须来自管道。
- 交付件不再含 SDK 1.0.0 / source.json / Pipe 示例，新增 1.1 fixture、scenario schema 和合同文档。

### 未验证与遗留
- 未跑 Linux、实体硬件和 Pipe。
- 到期处理会被另一个连接的读取预算推迟，最长 3 秒，但请求总会先处理到期，所以不会观测到 pending 状态。如果 S5 deadman 需要更紧的上界，可以把串行 accept 改成并发读取，这需要额外设计。
- BCR 侧 P2-B 的同场景语义一致性由监督比对。

## 2026-11-12 · P3-C 租约到期延迟上界（R4-31）与 Pipe 验收项 SC-R01/R03/R06

- 开工：fetch 后本地已 ff 到 `83c7a85`（硬件侧踏板面板、fader 组织、远程 MIDI 等），工作区干净。提交前多次 fetch，远端未再前进；当前 ahead 3 / behind 0，无分叉，未 push、未打 tag。共享锁仍为 `68b7a5c`。
- 提交（main，本地）：
  - `7e07f4f` fix(simulator): bound lease expiry latency independent of client behavior
  - `c59f014` test(simulator): assert the 0.5 s expiry bound and unmapped control input
  - `adb8830` feat(simulator): add common delivery manifest fields artifact and mapping_revision

### 改动
1. **R4-31**（`LoopbackHTTPServer.swift`）：服务线程的所有等待（等连接、等请求字节、等慢读者收响应）都经过同一个 helper。它在宿主的下一个 deadline 到点时结束等待，在同一线程执行 maintenance，然后继续等。socket 改为非阻塞；响应写入改用自己的 3 秒总预算，取代 `SO_SNDTIMEO`。maintenance 清不掉到期时每 50ms 重试，不空转。保持不变：单线程、严格串行变更（maintenance 与 handler 不交错）、未认证连接的 3 秒总读取预算和大小限制、全部 HTTP 状态规则。没有改合同、工具或 profile。
2. **SC-R01**：真实进程测试 `test_lease_expires_within_bound_while_a_slow_drip_holds_the_reader`。一个慢滴流连接占住读取跨过 deadline（约 3 秒），三个 0.3s 租约的 `hold_expired` 事件 time 与 `hold_deadline` 之差以 0.5s 为硬上限断言，实测值写入 `build/surface-expiry-latency.json`。文档写明：保证上界 0.5s，设计目标和预期值远小于 100ms；进程被挂起（SIGSTOP、调试器、系统睡眠）或被宿主饿死 CPU 时不成立。
3. **SC-R03**：manifest 新增 `artifact`（`surface-control-simulator`）和 `mapping_revision`，原有字段没有改名或删除。`profile_id`/`profile_version`/`mapping_revision` 改为读交付二进制自己的 `--describe` 输出，不再是脚本常量；二进制报告的合同版本与打包版本不一致时打包失败。字段名与共享 `docs/surface-control-delivery.md` 一致。
4. **SC-R06**：文档和单测写明，没有 mapping 的推子/旋钮/按钮在活动层接受模拟输入：accepted、进 journal 和 snapshot、作用到 Mock 和层 bank，不改任何参数，事件没有 `mapped_value`。唯一例外是绑定到动作的控件（`unsupported_mapping`），演示配置里没有。

### 实测到期延迟（慢滴流占住读取期间，事件 time − hold_deadline）
- 五轮各三个样本：0.9/1.5/2.0 ms，1.5/1.1/0.8 ms，1.7/1.1/1.7 ms，0.6/1.6/1.6 ms，0.6/1.6/1.6 ms。范围 0.6–2.0 ms，硬上限 500 ms。修复前同一情形最多晚约 3 秒。

### 在最新硬件基线上的检查
- 硬件侧新提交与模拟器组合没有回归，模拟侧不需要为此修改，没有改硬件代码。
- `configs/format_repo.py --check`：通过（SwiftFormat 0/100，ruff 通过）。
- `swift test --jobs 2`：全部通过。Core 125、App 85、远程 MIDI 8、L10n 3，加 XCTest 14。`swift build` 全产品通过。
- 两个 fixture：v1 40/40，v1.1 65/65，fail 0。
- `Tests/SimulatorIntegration`：24 项全过，无跳过。工作流测试 43 项，`validate_repo_commands` 通过，依赖 `verify` 通过且 cache 干净。
- 全量 swift test 跑在拆分提交之前的完整工作树上；该工作树与 `adb8830` 内容相同。拆分后重跑了格式检查、工作流和相关集成测试。

### 交付件（过渡，仍锁 68b7a5c）
- 目录：`XTouchCompactDev/build/deliveries/xtouch-surface-simulator-adb8830`，Release，source_commit `adb8830e518e3b0dab765dd94fd438aef76521ea`，dirty=false，manifest 列 14 个文件。
- manifest SHA256：`141ab45018fd04754910e9da057a6086e3432354a202a953d84300f8521b5fff`。
- 源树外复核（`build/p3c-delivery-proof.json`）：14 个文件 hash 一致，共享文件逐字节相同；`surface_roundtrip.py` 只从交付 zip 导入 SDK 并通过；交付内 SDK 在两个 MCP 协议下完成租约获得、续期、无请求到期回 rest；SIGTERM 后 ready 文件被删除。`minimal_consumer --exercise` 因同一实例上输入已是 127 得到 `ignored/no_change`，属预期。
- 更早的 `xtouch-surface-simulator-7e07f4f`（manifest `b312bf3b…`）没有新 manifest 字段，已被上面这份取代。

### 未做与遗留
- **最终交付件未打**：按监督要求等新共享 SHA 的通知。本地 SurfacePlugins HEAD 已是 `e527bd0`，但没有收到通知，所以没有升锁。收到后需要升锁、全量复测、重建交付件。
- `run(nextDeadline:maintenance:handler:)` 的两个闭包参数改成了 `@escaping`，现有调用方不受影响。
- 未跑 Linux、实体硬件和 Pipe。上界数值只在本开发机上测过。

## 2026-11-12 · P3-C 收尾：锁共享 e527bd0，最终交付件

- 开工 fetch：本地 ahead 3、无分叉。升锁提交后再 fetch，origin 前进了 2 个硬件侧提交（`8cdfddd` 本地化、`3655752` 场景重命名/链接编辑，只改 App 和本地化）。把本地 4 个未推送提交 rebase 上去，无冲突，没有改硬件代码，rebase 后全量复测。最终 HEAD `4a001149d5adf90c81018ad21aa5417ea68318b2`，ahead 4 / behind 0，工作区干净。未 push、未打 tag。
- 最终提交（rebase 后哈希，从旧到新）：
  - `f8906af` fix(simulator): bound lease expiry latency independent of client behavior（原 `7e07f4f`）
  - `4943396` test(simulator): assert the 0.5 s expiry bound and unmapped control input（原 `c59f014`）
  - `b728dfd` feat(simulator): add common delivery manifest fields artifact and mapping_revision（原 `adb8830`）
  - `4a00114` chore(simulator): lock SurfacePlugins e527bd0 and check the delivery convention
- 升锁：`configs/surface_plugins.lock.json` 从 `68b7a5c` 升到 `e527bd0757d54377a50d46b8943c1a7ae5c73f98`。不带本地 source 覆盖，直接从已发布的远端物化（`ls-remote` 确认远端 main 即该 SHA）。在共享仓只读核对：`68b7a5c..e527bd0` 只改 README、`docs/surface-control.md`、新增 `docs/surface-control-delivery.md` 和 `integrations/pipe`；Swift 源码、SDK、fixture、schema 无差异，所以 mapping_revision 与 SDK zip 内容不变。
- manifest 与共享 `docs/surface-control-delivery.md` 的核对：新增工作流测试直接读锁定版本的约定文档。manifest 恰好含文档表格里的 13 个公共字段，其余只有文档列出的私有字段（product、platform、architecture、configuration、start/stop 说明）。`files_sha256` 含 SDK zip 和 `control-contract.json`、不含 `manifest.json`，路径相对且无 `..`。`surface_plugins_files_sha256` 按共享包内路径覆盖全部 8 个被复制的共享文件，每份副本（含 zip 成员）hash 相同。交付件新增 `surface-control-delivery.md` 本身。

### 复测（rebase 后 HEAD `4a00114`，共享 e527bd0）
- `configs/format_repo.py --check`：通过（SwiftFormat 0/100，ruff 通过）。
- `swift test --jobs 2`：全部通过。Core 125、App 86、远程 MIDI 8、L10n 4，加 XCTest 14（App 与 L10n 的增量来自上游新提交）。`swift build` 全产品通过。
- fixture：v1 40/40，v1.1 65/65，fail 0。报告 host_revision 4a00114、host_dirty=false、shared e527bd0、mapping_revision `7bfb0ee61f447bfc`。
- `Tests/SimulatorIntegration`：24 项全过，无跳过。工作流测试 44 项，`validate_repo_commands` 通过，依赖 `verify` 通过且 cache 干净。

### 最终交付件
- 目录：`/Users/ethan/Documents/AstroController/XTouchCompactDev/build/deliveries/xtouch-surface-simulator-4a00114`（Release，arm64 Darwin，source_commit `4a001149d5adf90c81018ad21aa5417ea68318b2`，dirty=false，16 个文件，manifest 列 15 个）。
- manifest SHA256：`59b9ba54420cbc8821715c9a635f67fa40067558ab9663e93ef2d56582959c33`
- SDK zip（`surface-control-sdk-1.1.0.zip`）SHA256：`1dcc3ce363c7d0b7db4a1c87d0c7827753987164e6c615b3306b00c51bcd7e85`
- 二进制 SHA256：`4bc2dddc00781e4d97e1a37ed6f6831bbcb5b855a443b8cd8c6391bbe74ab5fb`
- contract 1.1，SDK 1.1.0，profile `xtouch.compact.standard.simulation` 1.1，mapping_revision `7bfb0ee61f447bfc`，surface_plugins_revision `e527bd0757d54377a50d46b8943c1a7ae5c73f98`。
- 源树外复核（复制到 `/tmp`，证据 `build/p3c-final-delivery-proof.json`）：
  - 15 个文件 hash 一致；交付文件集合与 `files_sha256` 完全相同；13 个公共字段按交付内的约定文档核对通过。
  - 8 个共享文件的记录 hash 与锁定版本的共享检出逐字节一致，zip 成员 hash 等于共享 SDK 源文件的 hash。
  - `examples/surface_roundtrip.py` 只从交付 zip 导入 SDK，通过（contract 1.1，输入 accepted）。`minimal_consumer.py --exercise` 通过；它与 roundtrip 连同一实例，输入已是 127，按规则得到 `ignored/no_change`。
  - 交付内 SDK 在 MCP 2025-11-25 与 2026-07-28 下都完成租约获得、续期、无请求到期回 rest；发现的 mapping_revision 与 manifest 及 SDK 计算值一致。SIGTERM 后 ready 文件被删除。

### 到期延迟最新实测（慢滴流占住读取跨过 deadline，事件 time − hold_deadline）
- 交付内 Release 二进制（源树外）：1.9 / 3.1 / 2.2 ms。
- Debug 二进制（集成测试，`build/surface-expiry-latency.json`）：1.4 / 1.2 / 1.2 ms。
- 硬上限断言 500 ms。数值只在本开发机测过。

### 启动命令（供隔离 Pipe 平台 B 的 taskless 闭环）
```sh
D=/Users/ethan/Documents/AstroController/XTouchCompactDev/build/deliveries/xtouch-surface-simulator-4a00114
umask 077
printf '%s\n' '<64位小写hex token>' > /path/to/owned/token      # 例如 python3 -c 'import secrets;print(secrets.token_hex(32))'
cat /path/to/owned/token | "$D/XTouchSurfaceSimulator" \
  --token-stdin --surface-instance-id <实例ID> --port 0 \
  --ready-file /path/to/owned/ready.json \
  --allow-surface-input --allow-surface-feedback --allow-surface-reset
```
- 或用 `--token-file /path/to/owned/token` 代替 `cat … | … --token-stdin`（二选一）。token 文件须为当前用户拥有的普通文件、非符号链接、权限 0600。`--token-stdin` 必须来自管道，`< file` 重定向会被拒绝。
- 只绑定 `127.0.0.1`；`--port 0` 选空闲端口，实际 URL 在 stdout 首行和 ready 文件的 `url` 字段（`http://127.0.0.1:<port>/mcp`）。ready 文件路径必须不存在，进程收到 SIGTERM/SIGINT 时自行删除。
- `--surface-instance-id` 须为 1..128 字节可见 ASCII；省略则每次启动随机生成。
- 三个许可开关默认关闭：`--allow-surface-input`（输入与 renew）、`--allow-surface-feedback`、`--allow-surface-reset`。Pipe 演练脚本是实例 owner，会调用一次 reset，所以三个都要开。
- 停止：终止该进程。无持久状态，不访问 CoreMIDI、GUI、Keychain、用户存储。

### 未验证与遗留
- 过渡交付件 `xtouch-surface-simulator-7e07f4f`、`-adb8830` 已被最终件取代，目录保留未删。
- 未跑 Linux、实体硬件；没有连接 Pipe 平台，闭环由 BCR/监督侧执行。

## 2026-11-12 · N-C3 阶段：最新硬件基线复测

- 开工 `git fetch origin` 后，本地 main `97a6c285e489478cc161546f76b7b2ddbe7d1813` 与 origin/main 一致，工作区干净；包含硬件侧 `feat(remote): timed passive capture; record local attach and idle results`。共享锁仍为 `e527bd0757d54377a50d46b8943c1a7ae5c73f98`。未修改任何仓内文件，无新提交、未 push/tag。
- `swift test --jobs 2` 全过：Swift Testing Core125、App86、RemoteMIDI8、L10n4，另 XCTest14，合计237；无失败或跳过。`swift build --jobs 2` 全产品通过。
- `python3 configs/format_repo.py --check` 全过：SwiftFormat 0/100 待格式化，ruff check通过，19个Python文件已格式化。
- 工作流测试46项全过，`validate_repo_commands.py .` 通过（2 Configs、9 variants）；依赖 `verify` 在测试前后均通过，受管cache干净。
- `Tests/SimulatorIntegration` 真实进程/HTTP测试24项全过，无跳过。慢滴流跨过deadline的三个租约到期延迟为1.934/1.082/1.565ms（硬上限500ms），证据 `XTouchCompactDev/build/surface-expiry-latency.json`。
- fixture v1 40/40、v1.1 65/65，报告分别 `build/surface-scenario-report.json`、`build/surface-scenario-report-v1.1.json`，pass=true、host_revision=97a6c28、host_dirty=false、shared=e527bd0。
- 本轮硬件提交与模拟组合无回归，故按prompt不为C3制造产品提交。N-C3要求的 `accepts_input` 层语义文档随N-C1字段落地一起提交：它描述控件所在层活动时的输入资格；非活动层的 `ignored/inactive_layer` 属运行时状态。此安排避免在合同1.1文档里误称已提供1.2字段。
- 等监督给定审查后的共享1.2 SHA再执行N-C1/C2/C4。收到API预告：动作绑定的输入会从 `unsupported_mapping` 提前变为 `permission_denied`，将明确文档化并逐项说明相关断言变化。
- 已只读查看Pipe示例与resolver；1.2消费阻碍（仅1.1版本allowlist、缺新能力词表）将用真实未修改resolver验证并如实交接，不修改或猴补Pipe源码。
- 未验证Linux、实体硬件；未启动Pipe平台或触碰容器/数据卷。prompt中的Claude署名属于错误历史模板，本轮按监督指示省略，未虚假署名。

## 2026-11-12 · N-C1/C2/C4 完成：合同1.2、最终交付与Pipe映射探针

### 提交与边界

- main本地两个提交（均可编译/完整测试通过；未push/tag，交监督推送）：
  - `6d0834c` feat(simulator): adopt surface control contract 1.2
  - `4a1b88d6d80cf99a679fe88e434c6d73718a5e5a` docs(simulator): verify chassis role descriptors against the Pipe consumer
- 开工与两次提交前均fetch；origin始终为`97a6c285e489478cc161546f76b7b2ddbe7d1813`，无分叉、未rebase。最终ahead2/behind0、工作区干净。没有修改硬件路径、App、MIDI/电机/灯、设备预设、host TODO/硬件文档或另外两个仓库。
- 共享锁为监督通知并已推送的完整SHA `8a9f3b31f6fe2d5c3bde171da305dc7059060de0`。先`ensure`按设计拒绝锁不一致，再用显式`update`更新干净受管cache；测试后`verify`通过。未直接编译相邻共享源码。

### N-C1/N-C2源改（原子提交）

- profile升1.2，能力新增`feedback.unsequenced`、`controls.input_declared`；逐描述符声明`accepts_input`。未分配、可写且未保护参数绑定、全局层键为true，动作绑定/只读/受保护参数为false。默认演示184个控件全true，现有演示参数/映射没有改动。
- 输入资格由共享session先检查，false统一`permission_denied`，包含非活动层；true的非活动层仍`ignored/inactive_layer`。新增逐控件测试：专属配置两层各含动作、只读和保护绑定，逐184个控件在自身层活动时核对声明与真实Mock/session行为；另明确断言非活动层三种false绑定均拒绝且原子。
- `SimulatorMain`已经把共享parser/类型完整转发，所以不需要另写反馈无序号或events holds的宿主副本。共享1.2提供可选反馈CAS、事件页当前holds，原输入/reset仍带序号。
- 真实HTTP并发测试：一个SDK输入客户端、另一个显式省略expected_sequence的反馈客户端并行写入，共13个input及13个feedback均accepted；强制制造第一次stale_sequence并证明输入未执行，然后调用`refresh_sequence()`显式发新输入。最终26条事件/sequence26，反馈全接受，无隐藏重试未知响应。另加events acquire/renew/expiry的holds测试。
- fixture runner支持v1.2的omit_sequence、显式旧CAS、本地sequence刷新、事件页holds与deadline断言。v1.2新增blocked场景专用`a.button.39 -> set(simulation.arm,100)`，报告`scenario_mappings`明示test-only绑定及该场景mapping_revision；默认演示和其他场景不改。v1/v1.1 fixture文件始终只从共享受管版本读取，未复制或修改。
- SDK zip升1.2.0，打包增加v1.2 fixture。合同/打包版本/工作流版本断言在同一提交更新，避免中间提交不能测试。最小消费者保留1.1 profile支持并添加1.2。通用roundtrip从交付zip导入SDK1.2，支持1.0/1.1/1.2合同。
- 文档明确accepts_input与活动层的先后关系、stale_sequence确定未执行、传输失败结果未知、refresh只读不重发、反馈仍占序号、events当前holds。纠正旧Verification末尾把租约硬上限写成100ms的文档不一致，统一为500ms；同页既有硬上限/代码测试原本就是500ms，未放宽测试。

### 既有断言的必要变化（未删除/放宽）

- `CompactSurfaceSimulatorTests`：profile/expected.profile_version及contract_version由1.1改1.2；精确capabilities数组加两个能力；pedal action输入错误由unsupported_mapping改permission_denied，测试改名说明输入资格拒绝。
- `test_http_simulator.py`：discover的profile版本、SDK profile_version pin、contract_version断言由1.1改1.2；旧往返/租约/到期/权限/预算/双协议/未知响应的断言保持。新增2项测试。
- `test_package_surface_simulator.py`：SDK文件名/内容版本、manifest合同/SDK/profile固定断言升1.2/1.2.0，复制内容循环包含新增fixture；哈希、公共字段集合、失败关闭、可复现zip断言保持。
- 旧fixture步数断言40/65及原预期语义保持；新增v1.2固定83步断言。`minimum`仅为新增boolean blocked角色允许false，旧scalar角色仍取原range.minimum。

### 验收（最终clean HEAD 4a1b88d，shared8a9f3b3）

- `swift test --jobs 2`：239项全通过，Swift Testing Core127/App86/RemoteMIDI8/L10n4，另XCTest14；无失败/跳过。`swift build --jobs 2`全产品通过。日志`build/nc-clean-head-swift.log`、`build/nc-clean-head-build.log`。
- `format_repo.py --check`全通过：SwiftFormat0/100待格式化，ruff check通过，19个Python文件已格式化。`validate_repo_commands.py .`通过（2 Configs/9 variants）。工作流46项全通过，无跳过；依赖verify通过、cache干净。日志前缀`build/nc-clean-head-*`。
- fixture：v1=40/40、v1.1=65/65、v1.2=83/83；三个报告均pass=true、host_revision=最终完整HEAD、host_dirty=false、shared_revision=完整8a9f3b3。默认mapping_revision=`2fc51394e3593d7c`。文件为`build/surface-scenario-report{,-v1.1,-v1.2}.json`。
- Debug真实HTTP集成26项全通过，无跳过（`build/nc1-integration-rerun.log`）。源树外Release交付二进制再次跑完整真实HTTP26项全过、无跳过（`build/nc-release-outside-integration.log`）。Release慢滴流占住读取时到期延迟0.233/0.553/1.510ms，均低于500ms硬上限；`build/surface-expiry-latency.json`记录二进制实际源树外路径。
- 如实记录中途失败：第一次工作流46项中6项ERROR，原因是我在依赖update尚未完成时并发启动了打包内容测试，旧cache尚无v1.2 fixture；等update完成后重跑46项全过。第一次HTTP26项中1项ERROR，最小消费者的旧profile allowlist未加入1.2；修复后完整重跑26项全过。没有跳过或放宽失败断言。

### N-C2最终交付件与源树外复核

- 目录：`/Users/ethan/Documents/AstroController/XTouchCompactDev/build/deliveries/xtouch-surface-simulator-4a1b88d`，Release arm64 Darwin；source_commit=`4a1b88d6d80cf99a679fe88e434c6d73718a5e5a`，source_dirty=false，contract1.2、SDK1.2.0、profile1.2、shared完整8a9f3b3。
- manifest SHA256：`dcfd5aeb499a2a77387b949708ffae421e012ae648785663b8cd9160c95ba96d`
- SDK zip SHA256：`75edcfcb26560fd18fa6f91277d6a4d2cd6468f18b680a0421416bf8390c1bc1`
- 二进制 SHA256：`609d8f6de55179c24f65b0221cef56e135b573dcd2369f20801e4d77c17ef1f5`
- mapping_revision：`2fc51394e3593d7c`。
- 源树外副本（保留供监督复核）：`/var/folders/cb/cf3_rmv97kv99797gkrb17q40000gn/T/xtouch-n-c-delivery-qgx22o2g/xtouch-surface-simulator-4a1b88d`（实际系统规范化路径为`/private/var/...`）。全部16个交付文件hash、9个共享source provenance hash、SDK zip成员源码、schema/tools/三个fixture逐字节核对通过，文件集合与manifest完全一致。证据`build/nc-final-delivery-proof.json`。
- 从源树外副本启动，通用roundtrip只从交付zip导入SDK，最小消费者也从副本运行。两个MCP版本2025-11-25/2026-07-28均通过：roundtrip、minimal exercise、hold获得/静默续期/无请求到期、EventCursor当前holds（续期无事件也更新）、SDK默认无序号反馈、输入stale后显式refresh再成功；SIGTERM均删除ready文件。
- 过渡件`xtouch-surface-simulator-0503604`被上述最终件替代，保留未删。C4默认Pipe路径按监督建议改用Path.home()/Documents/...后amend为4a1b88d，未改写任何已推送提交。

### N-C4 Pipe只读装配与消费侧请求

- 新增`Tests/SimulatorIntegration/check_pipe_chassis_roles.py`，`python3 -B`只读导入Pipe和受管SDK，调用真实未修改的`resolve_chassis_roles`；只在内存中更新示例profile_version/mapping_revision，不猴补函数、常量或源码。默认目录为Path.home()/Documents/RobimPipe/robimweld_pipe；不存在时明确skipped，不算失败。
- 文档列出七控件的accepts_input/输入/反馈/hold：enable=`a.touch.1`（true/button/boolean、无反馈、hold rest=false max10s）；linear=`a.fader.1`、steer=`a.encoder.9`、speed_feedback=`a.encoder.10`、steer_feedback=`a.encoder.11`（均true/absolute/scalar0..127、value反馈、无hold）；stop=`a.button.3`、stopped_feedback=`a.button.4`（均true/button/boolean、indicator反馈、无hold）。七者均为未分配控件，消费侧拥有业务意义。
- 已用真实旧1.1二进制作基线，原Pipe示例resolver装配成功（4输入角色+3反馈），证据`build/nc3-pipe-baseline.json`。最终1.2七控件供应方检查通过，但真实Pipe resolver拒绝`unsupported_contract`；另仅把内存配置contract_versions设为1.2的独立探针拒绝`invalid_mapping_config: Unsupported contract version allowlist`。证据`build/nc4-pipe-proof.json`。**没有声称1.2真实装配成功。**
- 需Pipe窗口处理：`surface_sim/delivery.py:22`固定SDK_VERSION1.1.0，`:23`仅允许合同1.1；`roles.py`注册能力缺`controls.input_declared`/`feedback.unsequenced`；`chassis_roles.schema.json:14`版本enum仅1.1；示例需更新profile_version=1.2、mapping_revision=2fc51394e3593d7c及合同allowlist。供应方不改Pipe源码。

### 有意变化、偏离与未验证

- 有意变化：profile/合同1.2、新能力/字段带来mapping_revision变化；false输入优先于inactive_layer统一拒绝，动作绑定从unsupported_mapping变permission_denied；反馈可省序号且仍写事件，events带当前租约；交付SDK1.2.0和v1.2 fixture。
- N-C3的accepts_input层语义文档随C1落地；C1/C2源改按监督同意原子提交，C4单独提交，最终clean HEAD再打包。prompt Claude署名是错误模板，按监督指示省略。未引入运行时依赖。
- 未验证Linux、实体硬件、Pipe真实平台/Worker整链；本轮没有启动Pipe服务、没有碰他人容器/数据卷。Pipe1.2装配因消费侧允许列表/词表未更新而明确受阻，已按任务要求列出具体改法。

## 2026-11-12 · M-C1/C2/C3/C4 完成，独立Linux复验与P-1启动说明

### 提交与硬件并行边界

- 最终main为`54d2120688215cb87607be3c53b233f685d566c8`，工作树干净。本窗口未push/tag。
- 本轮5个提交：`29969dd` CI容器safe.directory；`7d97a51`严格模拟配置及七角色示例；`94e5840`可调共享写入额度及P-1说明；`a4be522`锁审查后的共享`6071354e454bf1c5584e4608aa4ecf022c58238a`；`54d2120`Linux真实复验发现的ready文件inode复用修复。
- 初始main/origin均为4a1b88d。开工和提交前fetch，最终fetch发现5个硬件提交至`d651dee6b9cb77ea05bf805d2242b2b992cd0002`（硬件输入记录/按钮灯sender/连接UI/模式条）；仅rebase本轮未推送的5个提交，无冲突，完整复测后重新交付。最后再次fetch，精确ahead5/behind0，未再前进。未改写已推送历史、未merge/reset/stash。
- 未修改硬件本体/远程MIDI/App代码、host TODO/硬件验收文档或其他仓库。本轮只修改模拟器、模拟配置/预算、相关测试/打包/说明及Linux工作流最小一步。

### M-C1：CI缺陷

- 读取最新远端run43226199447完整失败日志，唯一工作流失败为打包命名测试的git dubious ownership；其余45项通过，Swift因前一步失败未执行，无额外硬件失败可转交。原始日志`build/mc-ci-failures.log`。
- core-linux仅在checkout后增加`git config --global --add safe.directory "$GITHUB_WORKSPACE"`，不跳过测试，不改变其他硬件步骤。
- 本地按CI命令执行工作流46、Swift/原生构建/包/隔离启动。官方swift:6.2-noble拉取在本机无下载进展，按监督通知停止本轮自己的pull；独立Linux使用既有镜像，见下。远端本提交CI须由监督推送后核对，**本窗口不宣称尚未运行的远端CI通过**。

### M-C2：严格配置和momentary触摸

- 新增`--simulation-configuration <file>`，仅独立模拟器读取显式路径，复用SurfaceConfiguration v1/v2；`--describe`可与它组合，无需凭据且不监听。拒绝未知字段、重复绑定、不存在控件、动作绑定、只读或受保护参数；v1携带externallyProtected仍拒绝，v2显式false支持。
- 严格字段白名单与真实Codable编码键的漂移测试覆盖root/parameter/assignment/link/scene。嵌套control/action键也严格检查，真正配置合法性仍调用原validate，不复制宿主配置模型。
- 中性底盘配置`examples/surface_simulator/chassis.json`及`CHASSIS.md`进入通用交付`examples/`。七映射：a.touch.1→simulation.enable、a.fader.1→simulation.linear、a.encoder.9→simulation.steer、a.button.3→simulation.stop、a.encoder.10→simulation.speed_feedback、a.encoder.11→simulation.steer_feedback、a.button.4→simulation.stopped_feedback。该示例mapping_revision=`49d7fa84456ffc4e`。
- 默认profile1.2及mapping_revision=`2fc51394e3593d7c`保持，有固定回归；默认fixture不变。
- 监督批准的最小纯模拟适配：现有ParameterEngine的touch参数绑定为toggle，松开不能还原。仅CompactSurfaceSimulator在Mock/session处理触摸安全状态后，将绑定参数写为pressed=max、rest=min；release/expiry都还原，expiry按原layer绑定，不误写切换后的layer。复用权限/保护验证和session.setParameter，copy-validate-commit全有或全无；reset保留配置。硬件ParameterEngine/CompactSession默认toggle语义完全未改。反馈仍只显示，不触发input或伪造actual。
- hold只给可接受输入的touch；blocked/action/read-only/protected touch不带hold。新增press/release/expiry/切层/blocked/默认pin回归。

### M-C3与P-1：写入额度、整链启动说明

- `--write-limit N`范围1..10000，与BCR同义；默认60。所有客户端和input/feedback/renew/reset共用一个每进程固定1秒窗口；失败验证不扣额，限流不改状态。
- 新增真实进程小额度测试：input+feedback耗尽后四类写入均rate_limited且expected/sequence/inputs/feedback/holds完全不变，下一时间窗renew+input恢复；非法参数启动拒绝。
- P-1说明随交付README提供实例/ready/token隔离、显式许可、建议1s lease与0.25s renew、默认额度下三路反馈各4Hz（总12写/s）、停止和只清理自有文件的流程。taskless演练必须省略配置选项，使用默认arm/start/pause/cancel/state/progress/link参数集。

### Linux真实复验发现并修复的ready所有权缺陷

- 第一次独立Linux完整Swift143和workflow46通过，HTTP29中旧replacement保护测试失败：unlink旧ready后马上创建其他文件，Linux复用了刚释放的inode；原实现关闭ready FD，仅dev/inode比较会误删替换文件。
- `54d2120`保留ready创建FD至进程退出，阻止旧inode被复用。原“不删其他文件”断言保留，新增替换inode必须不同的确定性断言；文档解释。修复限于独立模拟器startup，不触碰硬件逻辑。
- 第一次新Swift回归3个mapped_value比较错误来自JSONValue规范化（double整数变number），改用finiteNumber断言；第一次新HTTPexpiry预期误写kind=hold_expired，修正为共享既有kind=input/reason=hold_expired。均为新增测试预期修正，旧断言未删除/放宽。完整重跑通过。

### 最终clean HEAD验收

- macOS：`swift test --jobs 2`247项全过：Core131/App89/RemoteMIDI9/L10n4，另XCTest14；`swift build --jobs 2`全产品通过。rebase前243→247仅因保留硬件后继新增测试。
- `format_repo.py --check`、workflow46、`validate_repo_commands.py .`（2 Configs/9 variants）、依赖verify均通过。日志前缀`build/mc-rebase-*`。
- 原生CI命令：macos_workflow build、debug --startup-smoke、macos_workflow package均通过，release包内startup-smoke明确hardwareAccessed=false。ZIP/DMG为本地ad-hoc，无公证声明。
- fixture v1/v1.1/v1.2为40/65/83步全过；三个报告host_revision均完整54d2120、host_dirty=false、shared完整6071354、默认mapping2fc51394e3593d7c。路径`build/surface-scenario-report{,-v1.1,-v1.2}.json`。
- Debug真实进程HTTP29项全过，无跳过（`build/mc-rebase-http.log`）。最终Release源树外副本HTTP29项再次全过，无跳过（`build/mc-final-outside-http.log`）。源树外慢滴流到期延迟0.808/1.272/1.637ms，硬上限500ms，证据`build/surface-expiry-latency.json`。
- 独立Linux：镜像`astrocontroller-swift-review:6.0.3-python`，ID`sha256:9dfb290c55042fccf2b836f51a608d731e212a16ba0e25125fdd8a450922609b`；冻结最终HEAD54d2120及锁定共享检出至本仓build/mc-linux-final，只容器内编译测试。Swift6.0.3 arm64 Linux144项（Core131/Remote9/L10n4）、workflow46、standalone build、真实HTTP29、依赖verify全部通过，无跳过；三fixture同样40/65/83、clean最终HEAD。日志`build/mc-linux-final.log`。容器--rm已清理，无数据卷，没有访问pipe-dev容器。
- R-2固定真实HTTP到CI尚需监督安排的独立提交；M-C1只修复已有CI工作流执行，不声称已固定HTTP lane。

### M-C4最终交付、哈希与源树外证明

- 目录`/Users/ethan/Documents/AstroController/XTouchCompactDev/build/deliveries/xtouch-surface-simulator-54d2120`，arm64 Darwin Release，source_commit=`54d2120688215cb87607be3c53b233f685d566c8`、source_dirty=false、合同/profile1.2、SDK1.2.0、shared6071354。
- manifest SHA256=`868e544027995cf864e1feeabedb6f2fb27d781bf903be715e7a9dbdd7beb110`
- 二进制 SHA256=`3e484acaf1e4a833f5a6f148e5c42d576ade80e7df2c94dc7b0cd957442a37f0`
- SDK zip SHA256=`75edcfcb26560fd18fa6f91277d6a4d2cd6468f18b680a0421416bf8390c1bc1`
- 源树外副本`/var/folders/cb/cf3_rmv97kv99797gkrb17q40000gn/T/xtouch-m-final-delivery-hrevjiu8/xtouch-surface-simulator-54d2120`；18文件及9共享来源hash全部复算，SDK zip成员与受管源码逐字相同，集合与manifest完全一致。证明`build/mc-final-delivery-proof.json`。
- 两个MCP版本2025-11-25/2026-07-28均从源树外启动、SDK只从交付zip导入，租约获得/renew/无请求expiry、交付内roundtrip、minimal_consumer --exercise及SIGTERM ready清理全过，日志`build/mc-final-zip-proof.log`。
- 过渡件46b5a15与3c13175保留但已由最终件取代，不用于最终taskless证据。

给M-B5的完整启动命令（token/ready应由调用方在自有隔离目录创建；token是64位小写hex、0600）：

```sh
D=/Users/ethan/Documents/AstroController/XTouchCompactDev/build/deliveries/xtouch-surface-simulator-54d2120
cat /path/to/private/token | "$D/XTouchSurfaceSimulator" \
  --token-stdin --surface-instance-id '<unique-instance-id>' --port 0 \
  --ready-file /path/to/owned/absent-ready.json \
  --allow-surface-input --allow-surface-feedback --allow-surface-reset --write-limit 60
```

必须省略`--simulation-configuration`；M-B5用默认演示参数。真实Pipe平台taskless证据由B窗口执行，本窗口未启动或触碰Pipe服务/源码/数据卷。实体硬件未验，远端当前HEAD CI待监督推送核对。Q已只读了解D24，未升1.3锁、未改Q代码，暂按监督要求保持M最终HEAD稳定。

### R-2固定Linux真实HTTP到CI（M交付后的独立提交）

- `322541da22209ef302ec0b660214ccb903edcf56`仅给core-linux增加standalone模拟器build及`python3 -B -m unittest discover -s Tests/SimulatorIntegration -v`，完整执行当前29及以后新增测试，不跳Linux，不改硬件步骤。本地工作流46通过；同命令在上述冻结Linux最终HEAD已通过。
- 监督已精确快进推送；本窗口只读`gh run list`核对M HEAD54d2120远端run43234496022已success。R2 run43235063542当前in_progress，最终由监督继续核对，不提前宣称通过。

## 2026-11-12 · Q-C阶段：合同1.3采用已提交，等R3共同最终锁

- Q产品提交`916dd5e775b22e39ae8e44b318a9d4d567316122`，基于已推送且CI通过的M+R2 `322541d`；未push/tag，工作树干净。开工/提交前fetch均确认origin322541d，无新硬件分叉。共享锁`face82c381aa7776d2f9c4d41b7870d2755284e6`由监督审查推送后采用，物化并verify，不直接编译相邻源码。
- profile/合同1.3、SDK1.3.0；新能力input.independent_sequence/events.writer_id，以及仅显式独立预算模式下的writes.independent_limits。默认和中性示例控制映射不变，默认mapping2fc51394e3593d7c仍由固定回归钉住。
- 输入/反馈在host引擎前以注入的可信remote writer验证，事件带同一principal；expiry独立system writer，且先在临时controls副本preflight所有due lease计数/身份，再执行Mock/session并记录真实mapped_value。复制提交/权限/时钟/hold边界保留，reset保留principal和预算描述。
- 单凭据的全部客户端/连接共享remote principal，不声称逐客户端识别。默认128位随机ID仅进程内；仅显式--surface-principal-file才load/create，描述分支不触碰文件，真实运行验证token后才处理。文件必须当前用户、regular非symlink、精确0600、严格schema/键（含重复键拒绝）、三不同32hex ID；stage+fsync+atomic create-only link，不覆盖竞争路径。记录不含凭据/指纹，不进入manifest。
- --write-limits要求input/feedback/renew/admin四项各1..10000，拒unknown/duplicate/missing/零及与显式旧--write-limit混用；旧默认aggregate60保留。分类额度跨客户端共享、不借额，失败不提交计数/状态，跨类别clock rollback不给额度，系统expiry绕过外部quota。
- 旧SDK并发反馈冲突case改为显式cas=global，保原stale_sequence断言；新增auto input CAS在反馈期间成功、input/expiry冲突stale_input_sequence、refresh_input_sequence、完整连续journal和writer/system归属。新增principal跨连接/重启/credential轮换稳定、安全文件/伪造四类写字段拒绝、分类预算隔离/rest/expiry测试。
- 交付升SDK1.3.0并包含第四fixture v1.3（97步）。runner解析expected_input_sequence、required_capabilities、新input highwater/writer kinds以及events数组；报告规范化writer_kind（event或expired.last，expiry=system）/input_sequence，不比较随机ID。旧fixture40/65/83保持。
- 当前完整本地验收：Mac249（Core133/App89/Remote9/L10n4/XCTest14）、HTTP33、workflow46、全产品build、format、命令validate、dependency verify均通过。首次编译只因新增#expect直接调用mutating函数的Swift宏限制失败，改为先收集返回值再断言后完整重跑；未删/放宽旧断言。
- clean HEAD916dd5e四fixture40/65/83/97、host_dirty=false全过。独立冻结Linux同HEAD/共享face82c，Swift146、workflow46、standalone build、HTTP33及verify全部通过；日志build/q-linux.log，--rm容器已清理，无数据卷。
- 初始Q交付build/deliveries/xtouch-surface-simulator-916dd5e及源树外副本已复核19文件+10共享来源/zip成员，Release源树外HTTP33通过（build/q-outside-http.log）。manifest e254488f23f95288f29f33f8b0f4c32e862c6e21712d721f51ba777206c2ba4b；SDK9c9ca8347a0b4e77cd5f866ec7ed14e1cf3f7ad9dec97acb9cdfa46abc1c7d10；binary8d7e6cc6ea97c2fe4c8bf4049147e8dcb158ba98fec2b02ce4acf624ec9399f1。等监督R3共同最终SHA后还要最终升锁/交付，不将此阶段件写为最终版本。
- 有意行为变化：1.3独立输入CAS、host-issued writer IDs及显式私有文件/分类额度；旧全局CAS和聚合额度语义仍可显式使用。Pipe1.3采用及Worker整链属消费侧，未改Pipe源码/服务/数据，不以供应方测试替代其证据。未连接硬件。

### Q-C最终：统一R共享锁、clean交付与Linux/源树外复核

- 最终HEAD `645b1aea72511c14e2f3d0fe7fe6a9f297ed60c3`，在Q产品916dd5e后新增单独锁提交645b1ae，固定监督最终推送的`cc37282cba55444849627aaa2e890d45b83635d4`。相对face82c只增加共享R3测试target/设备fixture/文档/CI报告环境，运行时与SDK字节未变。M607旧包及初始Q916包均保留，不覆盖。
- 645b1ae提交前fetch：origin仍322541da22209ef302ec0b660214ccb903edcf56，ahead1/behind0；无新硬件分叉、未rebase已推M/R2。最终ahead2/behind0、工作树干净。本窗口未push/tag。
- 最终锁下全量Mac249、HTTP33、workflow46、build、format、validate、verify全过，日志build/qr-{swift,build,format,workflow,validate,verify,http}.log。原生debug/release构建、debug隔离smoke、release package与包内smoke均通过，硬件访问标记false（build/qr-native-*）。仅本地ad-hoc包，无公证/硬件验收结论。
- clean四fixture40/65/83/97全过，报告均完整HEAD645b1ae、host_dirty=false、shared完整cc37282，默认mapping2fc51394e3593d7c。规范化writer_kind/input_sequence保留供跨host比对；场景测试中的静态simulation.remote/system是可信测试注入，并非生产principal。
- 最终独立Linux冻结`build/qr-linux-final`：同一6.0.3-python镜像ID9dfb290c...，Swift146、workflow46、standalone build、HTTP33与dependency verify全部通过，无跳过；`build/qr-linux-final.log`。四fixture同样clean最终HEAD。容器astrocontroller-qrc-linux-final-20261112以--rm清理，无数据卷，无Pipe/既有容器访问。
- 最终交付目录：`/Users/ethan/Documents/AstroController/XTouchCompactDev/build/deliveries/xtouch-surface-simulator-645b1ae`，source_dirty=false，合同/profile1.3、SDK1.3.0、sharedcc37282。
- manifest SHA256 `5a644018aabaeb7d870b763f00564f925c8335889728d92013e13f00fe270730`
- 二进制 SHA256 `8d7e6cc6ea97c2fe4c8bf4049147e8dcb158ba98fec2b02ce4acf624ec9399f1`
- SDK zip SHA256 `9c9ca8347a0b4e77cd5f866ec7ed14e1cf3f7ad9dec97acb9cdfa46abc1c7d10`
- 源树外副本：`/var/folders/cb/cf3_rmv97kv99797gkrb17q40000gn/T/xtouch-qr-final-delivery-ihnfgqqt/xtouch-surface-simulator-645b1ae`。19交付文件、10共享来源hash与zip成员源码全部复算一致，文件集合与manifest严格一致，没有principal私有记录。证明`build/qr-final-delivery-proof.json`。
- 源树外Release真实HTTP33全过（build/qr-final-outside-http.log），慢滴流到期延迟0.905/0.666/1.958ms；独立Linux3.549/1.509/1.295ms，均低于500ms硬上限。源树外延迟证据build/surface-expiry-latency.json，Linux在冻结目录同路径。
- 两个MCP协议下，SDK仅从最终交付zip导入，验证input独立CAS、反馈期间input成功、EventCursor不随mutation推进且连续读journal、可信remote/system归属、显式私有principal、分类预算发现、lease/renew/无请求expiry、交付roundtrip/minimal消费者及SIGTERM ready清理全过；日志build/qr-final-zip-proof.log。私有记录仅测试自有临时目录创建，随临时目录清理；不在公共交付内。
- 监督已通知916dd5e接线初审通过，peer只读交叉复核进行中；Q最后提交远端CI尚待监督推送核对，不提前宣称通过。M54d2120与R2 322541d的远端CI已核对success，旧记录有效。
- Q未重新运行Pipe平台；M合同1.2 taskless由B执行。1.3消费侧采用、真实Worker闭环与实体硬件均不由本窗口宣称完成。

### Q-C最终审查补修：全18触摸blocked时的能力声明（885e412）

- 监督指出D23边界并授权修复。确认程序化SurfaceConfiguration合法：全部18个touch绑定readonly/protected参数或set动作时，原configuration.validate通过，描述符均accepts_input=false且hold=nil，但静态input.hold使ControlProfile.validate报invalid_profile。先新增聚焦回归单跑，实际复现该失败，日志build/q-hold-red.log；CLI严格加载器拒绝这类输入不代表公共程序化API配置非法。
- 独立fix提交`885e4129f474aa9280317a0cb883af79223f7046`，不修改已推645历史。开工及提交前fetch：origin645b1ae、main645b1ae一致，无需rebase。最终main ahead1/behind0、工作树干净，未push/tag。
- 仅3文件：模拟profile在至少一个descriptor.hold存在时才保留input.hold，按原数组过滤保能力顺序；聚焦回归覆盖全部18触摸readonly/protected/action三配置族的合法性、无hold能力、输入permission_denied且原子、无Mock触摸/租约效果和reset；HTTP中性示例钉住mapping49d7fa84456ffc4e及能力顺序与默认相同。默认mapping2fc51394e3593d7c及现有明确cap数组回归保持。没有触碰硬件或共享包。
- 全量Mac250（Core134/App89/Remote9/L10n4/XCTest14）、全部产品build、workflow46、format、validate、verify、Debug HTTP33均通过；新增中性示例断言又单跑通过。clean四fixture40/65/83/97均pass、host_revision完整885e412、host_dirty=false、shared完整cc37282。
- 最终独立Linux冻结build/q-hold-linux-final：Swift147、workflow46、standalone build、HTTP33及verify全部通过，无跳过。--rm自有容器已清理，无数据卷。日志build/q-hold-linux-final.log。
- 新clean交付：`/Users/ethan/Documents/AstroController/XTouchCompactDev/build/deliveries/xtouch-surface-simulator-885e412`；source_dirty=false、合同/profile1.3、SDK1.3.0、sharedcc37282、默认mapping2fc。645b1ae包保留，最终发布候选以新包为准。
- manifest SHA256 `e5241d170c6d6885d2dcdadd6a3d3e32756a10ebf7ab77488ab1fbb90e7c1694`
- binary SHA256 `2e712f337d145b5f940d564c0f3824a611b95530e341d326eb3c083e76273f01`
- SDK zip SHA256保持 `9c9ca8347a0b4e77cd5f866ec7ed14e1cf3f7ad9dec97acb9cdfa46abc1c7d10`
- 源树外副本`/var/folders/cb/cf3_rmv97kv99797gkrb17q40000gn/T/xtouch-q-hold-final-delivery-3kmrpr9r/xtouch-surface-simulator-885e412`，19文件+10共享来源hash及zip成员逐字复核；证明build/q-hold-final-delivery-proof.json。源树外Release HTTP33完整通过（build/q-hold-final-outside-http.log），默认/中性profile映射及能力顺序均过。外置慢滴流到期1.921/1.261/1.422ms，Linux1.052/2.412/0.358ms，均≤500ms。
- 有意行为修正仅为原先因错误能力声明而无法构造的全blocked触摸程序化模拟配置恢复可用，仍拒绝其控件输入。不改变默认/中性配置或硬件语义。最后fix远端CI须监督推送后核对，本窗口不提前宣称通过。

## 2026-11-13 · T-C阶段：最新硬件后继回归、旧客户端事实与文档整理

- 基线：开工fetch后从885e412仅ff-only到硬件后继`72e4e644999131afdb62ca764eed1d72a29a62c5`；本轮产品提交`fd91f18`（T-C3）、`1ebbeebb4dd9d8a6e393d6d40782d5dcc3b2b69d`（T-C5）。每次提交前均fetch，origin保持72e4e64；main只领先两个自有提交，无分叉/无需rebase，工作树干净；未push/tag。硬件后继只读保留，无模拟回归，不改硬件/GUI/RemoteMIDI/bring-up。
- T-C3：新增4项真实HTTP测试。旧SDK1.1.0取自4a00114交付zip，SHA256=1dcc3ce363c7d0b7db4a1c87d0c7827753987164e6c615b3306b00c51bcd7e85；SDK1.2.0取自54d2120，SHA256=75edcfcb26560fd18fa6f91277d6a4d2cd6468f18b680a0421416bf8390c1bc1，均匹配冻结记录。分别在新解释器仅导入相应zip，不改SDK/版本白名单、不谎报host版本，真实discover均unsupported_contract，且无写入。这两SDK不能对1.3完成SDK往返，明确记入模拟文档；历史zip不存在时两项明确skip。
- 协议层兼容另有不依赖zip的1.1/1.2两条正例：当前真实1.3模拟器上的旧global expected_sequence输入、1.1有序反馈/1.2无序反馈、snapshot、连续events、held输入、silent renew、release、reset与旧epoch拒绝均通过；1.2验证event-page holds。请求不携带1.3 input cursor/writer。现有Linux CI unittest discover自动纳入该文件，因此wire矩阵在CI始终执行，不把旧SDK拒绝误报为SDK兼容成功。
- T-C5：只移动历史1.0/1.1/1.2过渡说明到文末History，保留其内容和现有pin；当前1.3说明集中，新增共享docs/versioning.md链接。合同/四fixture/默认mapping2fc51394e3593d7c未改。
- T-C1与阶段clean HEAD本地Mac：完整Swift252=Core134/App89/RemoteMIDI11/L10n4/XCTest14，build、format、workflow46、validate（2 Configs/9 variants）、dependency verify、HTTP37均全过，无skip。硬件后继使RemoteMIDI由9增至11，未减少旧断言。日志build/tc-stage-{swift,build,format,workflow,validate,verify,http}.log；基线旧HTTP33也完整通过（build/tc-http.log）。
- 原生CI命令macos_workflow build、debug startup-smoke、macos_workflow package及包内Release smoke均通过，hardwareAccessed=false。日志build/tc-native-{build,smoke,package}.log；仅本地ad-hoc ZIP/DMG，无公证/实机结论。
- 四进程内fixture在clean 1ebbeeb报告40/65/83/97步全部pass、host_dirty=false，shared cc37282，mapping2fc51394e3593d7c，build/surface-scenario-report*.json。
- Linux补充：冻结同一1ebbeeb至build/tc-linux-final，既有镜像astrocontroller-swift-review:6.0.3-python（9dfb290c5504）内全新/workspace复制源码，Swift149、workflow46、standalone build、HTTP37（35pass/2skip：旧SDK zip不在冻结源码；两wire正例pass）、verify全过。四fixture同样40/65/83/97 clean HEAD全pass；日志build/tc-linux-local.log及build/tc-linux-local-reports/。自有--rm容器已退出，无volume、未触碰Pipe。首轮bind目录编译遇SwiftShims同一路径重复定义/缺SwiftOverlayShims，保留build/tc-linux-fallback.log；换全新容器本地源码/缓存后成功，没有放宽测试。
- 精确CI镜像swift:6.2-noble仍在下载。已取官方manifest并按arm64 digest sha256:6f95764a17fb9b39136db9248f4f61051e72404db035a4147b74f0bd0997e68d拉取；尚不声称该版本Linux通过。T-C2/C4按监督要求等新共享SHA与索引/检查器约定，本阶段不构建新的统一出口交付。远端CI待监督推送后核对，不提前宣称通过。

### T-C2：统一出口/索引（阶段产品提交，待T-C4最终升锁）

- 提交`9530a46fd1b38cfbee0f1602bfd3c69554d8f29d`：新增--output-root（默认/--output旧fresh-only行为不变），按共享6b1feac约定输出`xtouch-surface-1.3-<sha7>`。完整stage只在共同`.index.lock`原子mkdir锁内发布；锁具备bounded wait、owner token与dev/inode释放校验，不自动删foreign/stale锁。INDEX严格拒malformed/duplicate JSON字段、重复key/path、异常版本/hash/timestamp/路径、symlink；保留其他host条目，按(host,fullSHA,contract)替换排序。不同fullSHA短名前缀碰撞拒绝；同commit完整目录先backup，再完整stage rename，锁内reread INDEX、flush/fsync、atomic replace，失败恢复目录并保留原INDEX。没有删除任何旧交付目录。
- 补修`5138feb`：index写失败且恢复backup自身I/O失败时，旧件保留在root下独立`.previous-*`并明确报出路径；外层仅清本次新stage，不能误删旧件。新增故障注入测试确认旧INDEX字节不变且backup内容保留。与B方案对齐。
- 新增10项有针对性workflow测试，含两个独立publisher进程并发、重打包去重/保其他host、首次/覆盖index失败rollback、rollback自身失败保backup、全SHA碰撞、malformed/重复字段/index、foreign lock/owner变更、symlink拒绝；完整workflow56全过，format/validate通过。提交前fetch均origin72e4e64，无rebase；5138feb clean、未push/tag。
- 在clean9530a46真实连续执行两次`package_surface_simulator.py --output-root ../deliveries`均成功，目录`/Users/ethan/Documents/AstroController/deliveries/xtouch-surface-1.3-9530a46`，索引该key只有一项，manifest SHA256=`787928c53d3481d427a88b7e1ea278d91759c74700ad7e94f034753e968899f7`。证据build/tc-c2-{package,repackage}.log。此为C2阶段件，shared仍cc37282；最终须等监督的新共享SHA，带检查器重建，不冒称此件已含T-C4。


## 2026-11-13 · T-C最终：共享c6b3083、clean83f6交付与符合性证据

- 最终产品提交`83f6c2b7c6d093970532917a09e8c07c33065d0b`（T-C4），共享锁`c6b3083de6e96a8315aee58c7bf18d97003aa21a`。从本地已提交Git source经显式update原子物化受管cache，verify通过；初次ensure按设计明确拒旧cache/新lock，未reset/clean源。提交前fetch origin仍72e4e64，无分叉/无需rebase。监督已审实际diff并快进推送，本窗口未push/tag；最终main/origin同步且clean。
- T-C2另一个完整性补修`fd44010`拒INDEX/旧manifest中的NaN/Infinity（包括unknown root字段），所有层duplicate JSON key已拒，写INDEX allow_nan=False；malformed矩阵验证原index/目录不变。与B同步规则；workflow56通过。监督另用B/C两个真实helper八进程并发发布证明无lost update，证据由监督维护。
- T-C4：交付zip含共享surface_control与surface_conformance全部.py，按完整相对成员名sort，1980固定时间/0644/DEFLATED，和B元数据/顺序一致；逐个共享源hash覆盖所有成员。带checker文档/schema、versioning、CHANGELOG、release-checklist以及host-owned conformance-roles.json。角色map按fixture各自subset；input_a..d对应a.encoder.1..4，feedback_state/button1、progress/encoder5、link/button2、hold/touch1。默认184控件all accepts_input=true，因此blocked_input=null，绝不伪造false；不打包writer_ids或私有principal记录。
- 打包测试仍精确校验所有SDK成员/字节与共享源、全部manifest字段及hash。旧manifest公共表13字段断言保持，仅明确限定文档首个manifest表，避免把新增INDEX字段表误当manifest字段。新增role map四fixture子集和control pin测试。真实HTTP测试调用checker对四fixture跑一遍，所有skip要求具体reason、fail=0/总数等于原fixture、不得输出credential；随现有Linux CI discover自动执行。
- clean83f6 Mac：完整Swift252（Core134/App89/RemoteMIDI11/L10n4/XCTest14）、build、format、workflow57、validate（2 Configs/9 variants）、verify、HTTP38全过，无skip。日志build/tc-final-{swift,build,format,workflow,http,validate,verify}.log。四fixture clean完整HEAD/shared/mapping2fc51394e3593d7c，40/65/83/97步全部pass，报告build/surface-scenario-report*.json。
- 最终原生macos_workflow build、debug smoke、macos_workflow package与包内Release smoke全过，hardwareAccessed=false。日志build/tc-final-native-{build,smoke,package}.log；本地ad-hoc ZIP/DMG，无公证/实体硬件声明。
- 单次最终Linux补充：冻结83f6与锁定c6至build/tc-linux-delivery-head，只在自有--rm容器/workspace本地副本全新编译。Swift6.0.3/Python3.12.3镜像9dfb290c5504：Swift149、workflow57、standalone build、HTTP38中36pass/2skip（仅两历史SDK zip缺失；两旧wire正例和新checker真实执行pass）、verify全部通过。四fixture40/65/83/97 clean同HEAD/shared全pass；checker计数与Mac相同。日志build/tc-linux-final.log，报告build/tc-linux-final-reports/；容器退出、无volume，未触碰Pipe。慢滴流expiry晚点5.457/5.606/2.711ms，均≤500ms硬断言。
- 精确CI镜像swift:6.2-noble本地尚未到位：官方arm64 manifest digest sha256:6f95764a17fb9b39136db9248f4f61051e72404db035a4147b74f0bd0997e68d，对应Swift6.2.4，前三层完成、最后1,024,498,303字节工具链层仍在拉，未报错。保留build/tc-linux-{manifest,platform-manifest}.json与image/image-pinned日志，不冒称本地6.2通过；监督推送后的远端core-linux使用6.2补精确工具链证据。

### 最终不可变交付、索引和源树外证据

- 统一出口`/Users/ethan/Documents/AstroController/deliveries/xtouch-surface-1.3-83f6c2b`，contract/profile1.3、SDK1.3.0、source_dirty=false、sharedc6b3083；clean同一HEAD两次打包均成功，索引同key只有一条，其他host/历史条目保留。没有删除任何旧build目录。日志build/tc-final-{package,repackage}.log。
- manifest SHA256=`ef9b86fb5659edc6b21da23ce15dfcf723d6ebf89a832a663a6d0ebb8965b044`
- binary SHA256=`2e712f337d145b5f940d564c0f3824a611b95530e341d326eb3c083e76273f01`
- SDK zip SHA256=`49cdbad96f453e408895f61ab7cc325a6d5850a5ea1aaa5161649df15c28cf1a`
- 源树外副本`/var/folders/cb/cf3_rmv97kv99797gkrb17q40000gn/T/xtouch-t-final-xglx70b_/xtouch-surface-1.3-83f6c2b`；25交付文件集合/每个hash、17共享源hash、zip所有成员集合/源码和INDEX manifest hash均复算匹配。证明build/tc-final-delivery-proof.json，日志build/tc-final-outside-proof.log。
- 只从源树外交付zip导入checker、源树外二进制真实启动，在两个MCP协议2025-11-25/2026-07-28下各跑四fixture，8报告均fail0。每协议v1=15pass/25skip、v1.1=17/48、v1.2=27/56、v1.3=29/68，总88pass/197skip。每个pass步骤均按(scenario,step)对照clean进程内报告pass；所有skip具有原因（时钟/进程/私有engine注入、journal容量、exact time、前置状态不足、无可信writer映射等），不算通过。默认缺blocked角色和静态writer不伪造。报告build/tc-final-outside-reports/<protocol>-surface-control-software-*.json；只写外部证据，不改immutable artifact。私有token文件仅临时创建并已删除，ready自有文件随SIGTERM退出清理通过。
- 源树外Release完整HTTP38再次全过，无skip（本机冻结SDK存在），build/tc-final-outside-http.log；包含所有lease≤0.5s/ready所有权断言，未删/放宽。本地Debug/Release结果与Linux结果在工具链/历史zip可用性上如实区分。
- SDK兼容结论保持：冻结1.1.0/1.2.0对真实1.3 discover明确unsupported_contract，不能完成SDK往返；协议1.1/1.2 wire矩阵真实input/feedback/events/snapshot/hold/renew/release/reset正例全通过。没有修改旧SDK或伪造host版本。默认运行行为不变；本轮有意变化仅新增交付出口/索引/检查器、测试与文档。
- 最终远端83f6的Mac/Linux CI由监督推送后核对；本节先记录本地结果，不提前宣称其success。共享c6b3083远端两线success已由监督通知。未连接硬件、未启动Pipe服务/容器、未改Pipe子仓库、未打标签/Release；发布与P整链仍受根D25门禁。

最终INDEX条目（当次复核）：

```json
{
  "contract_version": "1.3",
  "generated_at": "2026-11-12T17:56:50Z",
  "host": "xtouch",
  "manifest_sha256": "ef9b86fb5659edc6b21da23ce15dfcf723d6ebf89a832a663a6d0ebb8965b044",
  "path": "xtouch-surface-1.3-83f6c2b",
  "profile_id": "xtouch.compact.standard.simulation",
  "profile_version": "1.3",
  "sdk_version": "1.3.0",
  "source_commit": "83f6c2b7c6d093970532917a09e8c07c33065d0b",
  "surface_plugins_revision": "c6b3083de6e96a8315aee58c7bf18d97003aa21a"
}
```

### T-C最终补充：本地6.2下载有界诊断与清理

- 监督通知远端83f6c2b的core-linux（swift:6.2-noble）已success，app-macos当时仍在跑；本地精确6.2未验的局限仍保留，不把6.0.3替称为6.2。
- 检查本窗口自有pull：tag PID75586已运行26:24，pinned PID98225已运行21:42；image inspect仍No such image。旧pipe日志只显示已完成0c72064db247/bec5580165aa、a7d35e08267f已有，最后a3b13fd42038的1GB层没有字节进度输出，因此不能仅凭那份日志断言网络完全停滞。
- 核验cmdline后仅SIGINT上述两个自有PID，随后做一次PTY有界诊断/重试（exec session9965、child PID6755）。60.013s内最后层实际从332.4MB增至406.8MB，有71个不同进度值：下载慢但确有字节进展。达到60s上限后SIGINT退出130，不无限挂下载；ps确认三个自有pull均已退出，没有改Docker全局设置、没有碰其他容器/镜像/卷或他人进程。
- 完整镜像仍未物化，不再继续本地下载或重复已pass的6.0.3。证据build/tc-linux-image-bounded-retry.log（raw）、.txt（去ANSI）、.json（时间/进度事件），紧凑摘要build/tc-linux-image-diagnosis-summary.json。原始image/image-pinned日志与官方manifest保留。精确6.2由上述远端core-linux成功补证，最终Mac CI由监督继续核对。

### T-C最终补齐：与CI同源的swift:6.2-noble本地一次性验收通过

- 按监督追加要求，保留唯一pinned pull继续，总上限900s、PTY每60s记录字节进度；从缓存406.8MB续传，737.973s完成全部四层并退出0，未超15分钟。官方arm64摘要`sha256:6f95764a17fb9b39136db9248f4f61051e72404db035a4147b74f0bd0997e68d`，实际Swift6.2.4/aarch64-unknown-linux-gnu。这次结果**补齐并取代上文“本地精确6.2尚未验证”的临时局限**，旧诊断记录保留追溯。没有再起并发pull、没有改Docker全局设置。
- 原始stock镜像没有python3（CI通过setup-python提供），只在本轮自有--rm临时容器内用Ubuntu包安装Python3.12.3；不修改该镜像、不写宿主全局配置。冻结最终83f6/c6b3083源码复制到容器内全新/workspace，未复用6.0.3编译缓存。
- 一次完整精确镜像命令全部通过：setup、workflow57、全量Swift149、standalone XTouchSurfaceSimulator build、真实HTTP38（36pass/2skip，仅历史SDK zip缺失；两旧wire正例及checker全部实际执行）、validate（2 Configs/9 variants）、dependency verify。与CI的core-linux相同测试入口；Python -B保受管cache干净。没有产品代码修改、没有重包、83f6及最终artifact/hash保持。
- 四进程内fixture在`build/tc-linux62-final-reports/surface-scenario-report{,-v1.1,-v1.2,-v1.3}.json`，40/65/83/97共285步全部pass；host_revision完整83f6c2b7c6d093970532917a09e8c07c33065d0b、host_dirty=false、shared_revision完整c6b3083de6e96a8315aee58c7bf18d97003aa21a、profile/contract1.3、mapping2fc51394e3593d7c。四份steps对象逐步与最终Mac报告完全相同。
- 真实live checker报告`build/tc-linux62-final-reports/conformance-http/surface-control-software-v{1,1.1,1.2,1.3}.json`，profile xtouch.compact.standard.simulation/1.3、服务合同1.3及各自原fixture合同版本、默认mapping2fc51394e3593d7c；counts仍v1=15pass/25skip、v1.1=17/48、v1.2=27/56、v1.3=29/68，fail0，skip均有理由。默认缺blocked角色/可信writer静态身份仍诚实skip，未伪造。
- 慢滴流expiry晚点1.031/0.979/3.156ms，≤500ms原硬断言；证据`build/tc-linux62-final-reports/surface-expiry-latency.json`。日志`build/tc-linux62-final.log`，紧凑证明`build/tc-linux62-final-summary.json`（source/shared完整SHA、image digest、版本、fixture比较、checker计数、expiry）。pull原日志/每分钟进度/最终退出证明`build/tc-linux-image-final-{pull.log,progress.log,pull.json}`。
- 自有容器`astrocontroller-tc-linux62-final-20261113`已由--rm退出清理，docker ps -a精确名过滤为空；最终自有pull PID35425退出0，旧75586/98225/6755也已退出，无自有pull/容器残留，没有创建持久volume或触碰其他Docker资源。仓库main/origin83f6保持clean。本轮本地Mac与同CI镜像Linux要求现均已完成；远端CI最终状态仍由监督统一签收。

## 2026-11-14 · K-C：跨层松手、换层全路径门禁、Mock trace 与回归

### 基线、提交与完成范围

- 开工 fetch 的 `origin/main`：`1976d487264473392164778612f348d460cd826e`；原本地 `05ad8a9` 落后 1，无自有未推送提交，已仅 ff-only 到该基线。起点工作树干净。结束 fetch 的 `origin/main` 同上；最终 HEAD `6423f295c509702bc15d1c62eb78109a0384d7db`，main 领先 5、无落后、工作树干净。各提交前均 status + fetch，远端未前进，无分叉、无 rebase。未 push/tag/Release。
- `8863eac998d4a32351382f3757a45e6ddd3eebbc` — `fix(layer): keep layer mismatch across release edges`（K-C1）。
- `daff77e35ae3bde513eb71a4c55448c7a463dc63` — `fix(layer): gate every layer assertion on touch and classify its motor side effect`（K-C2）。
- `db2f5cc0648b3ac85247e9963709bf3bcecc0985` — `test(trace): add mock behaviour trace fixtures`（K-C3）。
- `7d6f3cd3876cbbdd466805e9f7759d0e503f88ec` — `test(regression): cover shared surface scenarios`（K-C4）。
- `6423f295c509702bc15d1c62eb78109a0384d7db` — `fix(remote): reject bridged layer assertions while touched`（K-C2 完整路径清单的补充）。
- K-C1、K-C2、K-C3 已完成。K-C4 已逐项处理全部 17 个指定场景：16 个有通过的既有/新增测试；T25 的“触摸连续性未知”变体失败，按任务书不入库，全文见后。没有等待继续实施的授权范围内任务。
- 未改 SurfacePlugins、合同 1.3、四个共享 fixture、SDK、锁、已发布附件、TODO/H 项或设备档案；未读取工作区之外的同名宿主检出或 Pipe。无实机连接。

### K-C1：先失败的证据与收紧

- `crossLayerReleasePreservesMismatch(releaseAddress:)`：改前 A 地址松手（101）失败，消除 mismatch 并释放 pending；B 地址松手（111）自身保留 mismatch，但随后 A 地址的按键 release 仍会消掉证据，恢复正向输入之后旧 pending 也可重放，因此加强序列仍失败。
- `sessionCrossLayerReleaseNeverReplaysMotor(releaseAddress:)`：改前 A 地址变体失败（产生电机反馈且 mismatch 消失）；B 地址变体通过。
- `crossLayerReleaseIsBlockedAtHardwareBoundary`：FakeMIDIService 的 A 地址变体改前失败，实际记录到电机 CC；B 地址变体通过。所有这些测试改后通过。
- 改前日志 `build/k-c-before.log`；改后全量 `build/k-c1-swift.log`，307 pass / 0 fail / 0 skip。
- `CompactState.receive` 只让正向输入恢复已经不一致的层证据；release 仍结束对应触摸。出现层不一致即作废 pending motor，使后续正向证据也不能重放旧目标。没有修改电机消息生成函数。
- 同层、无 B 输入的反向保护沿用未修改的 `noMotorDriveWhileUserTouchesFader`、`physicalInputAndTouchReconciliation`，均通过，松手后仍恰有原先预期的对位命令。按键 release 的额外保护在新 Core 序列中覆盖；编码器按压 release 经过同一 `isPressed == false` 证据规则。

### K-C2：完整路径清单

| 路径 | 能否到达实体设备 | 发送前的门禁 / 测试 |
|---|---|---|
| `FactoryStandardMap.selectLayer`、`CompactState.selectLayer/connect(assertLayer: true)`、`CompactSession.selectLayer/connect/reconfigure` | 纯值函数自身不发送；由下列消费者决定 | Mock 路径由既有 Session/State 测试覆盖；不在共享模拟路径新增拒绝，不改模拟合同 |
| `ConsoleModel.init` 恢复保存 profile 的 `session.reconfigure` | 不到设备，返回消息被丢弃；启动连接时仍为 Mock | `parameterValuesPersistAcrossLaunchWithoutMotorRecall`、`modeChangesNeverSendMIDIAndSendingNeedsAnExplicitSync` |
| `ConsoleModel.configure` 的另一处 `candidate.reconfigure` | 硬件发送模式可到设备 | 提交 candidate 前 `validateHardwareLayerAssertion`，统一 `send` 再检查；`refusedProfileApplicationDoesNotChangeMockReadingsOrSavedProfile`（改前已通过） |
| `useHardware(false)` 的 Session 层选择 | 只到 Mock | `hardwareSafetyLatchBlocksLayerAfterMockTransitionButMockLayerIsUnchanged`（改前已通过） |
| `setLayer`、`realignCurrentLayer`、Panel 的灯同步/重新对齐 | 硬件发送模式可到设备 | `apply` 预检查 + `send` 总出口检查；`touchedHardwareRejectsLayerSelectionRealignmentAndLightSyncWithoutQueueing`、`explicitRealignmentRefusesTouchThenRequiresRetryAfterRelease`（改前已通过） |
| 任何经 `apply/send` 的混合反馈批次 | 可到设备 | 新增每条消息发送前重检，阻止上一条发送的同步回调刚注入的新触摸；`layerAssertionRechecksTouchBetweenTransportCalls`（去掉本轮收紧重放改前策略时失败，收紧后通过） |
| `NonMotorTestCommand.layer` 的批准诊断路径 | 批准后可到设备 | 原 exact preview/grant/route/recording 校验 + 同一触摸门禁；既有 `approvedDiagnosticLayerAssertionStillRefusesAnyTouchedFader` 和新增 `diagnosticLayerAssertionRefusesEveryTouchedFader` 改前均通过；`layerTestDoesNotAcknowledgeLayerOrDriveAnyMotorOnInput` 继续通过 |
| CLI `NonMotorFeedbackCommand.selectLayer` → `sendOne` | 可到设备 | 新增同 `fader-move` 的 1 秒输入监听，任一推子两层地址的任一 touch 边沿均拒绝；日志 `select-layer-refused`，退出 3；`remoteLayerGuardRefusesEveryTouchEdgeOnBothLayers` 覆盖 18 个地址各 press/release（纯值测试，不运行真实 CoreMIDI） |
| Remote client 的原始 UMP → SSH bridge `fromClient` → CoreMIDI | 可到设备；透明转发也可携带 PC | 补查发现原路径只有 listen-only，无设备侧触摸门禁。新增 `RemoteLayerAssertionGate` 在 bridge 读取 device 输入触摸证据，任一已知触摸时含 PC 的整批拒绝；保留触摸直到对应 release，连接变化不自行清触摸；`rawBridgeLayerAssertionsUseDeviceSideTouchEvidence` 覆盖全部触摸地址、混合批次、多手、无关位置报告与 release。原无条件放行策略在新增纯值边界重放时 1 test / 55 issues；收紧后通过。拒绝沿既有 dropped 结果并新增 `layer-assertion-refused` 原因日志 |
| `RecordedCaptureReplay` 的 reconfigure、host layer、录制的 Program Change | 永不到实体设备；重配返回消息丢弃，录制 OUT 跳过 | `recordedMotorAndLayerOutputsAreSkippedRatherThanExecuted`、`replayMismatchReconnectAndProfileChangeCannotReplayOldTargets` |
| `CompactSurfaceSimulator.switchLayer/selectLayer`、场景 replay | 永远只到 Mock | `physicalLayerKeysSwitchMockAndSessionWithoutChangingIdentity`、`layerKeyNeverReassertsFaderOverlayOrRecallsMotors` 与四共享 fixture |
| CLI `button-light`、`ring-display`、`ring-style`、`fader-move`、只读 listener | 不产生 PC；仅列作出口排除项 | 消息构造测试与既有 fader guard 测试；本轮不改变这些原有发送时机 |

- Program Change 不再被 `isNonMotorFeedback` 判定为 true；`mayMoveAllFaders` 单独表示副作用，preview 与 exact grant 对 `.layer` 使用该分类，未扩大可发送的命令集合。诊断审计写 `motorSideEffect: may-cycle-all-nine-faders`。`layerAssertionsAreClassifiedAsMotorSideEffects` 改前失败、改后通过。
- 新增批内门禁证据：`build/k-c2-boundary-before.log` 1 test / 2 issues；`build/k-c2-boundary-after.log` 1 pass。bridge 的对照是从原始无条件转发策略在抽出的纯值门禁重放，**不是连接设备或运行旧实体 bridge**，日志 `build/k-c2-bridge-before.log` / `build/k-c2-bridge-after.log`。

### 行为变化

- 跨层后收到旧层 release 时，宿主保留层不一致、结束触摸，并作废旧 pending 电机目标；以前该 release 可能消除不一致并自动补发。用户需正向输入或显式重新对齐来恢复证据，旧目标不会因此复活。同层正常松手对位行为不变。
- 含 Program Change 的批次在上一条发送期间刚收到新触摸时，现在在该条消息出口拒绝，并保留明确的 `fadersTouched` 错误与 suppressed 事件；以前仅在批次开始检查。
- 诊断 layer 的分类/审计现在明确“可能带动全部九根推子”，原先被标为无电机反馈；仍要求原有批准和触摸门禁。
- 独立 CLI `select-layer` 现在先监听 1 秒，期间任一推子有 touch press 或 release 都不发送、记录拒绝并退出 3；以前直接发送。
- RemoteMIDI bridge 原始转发现在也会因设备侧已知触摸而丢弃含 Program Change 的整批，并记录拒绝原因；以前只受 listen-only 和端点可用性限制。普通显示消息及无触摸时原有转发保持。

### K-C3：trace 路径、字段与数量

- 测试：`Tests/XTouchCompactCoreTests/BehaviorTraceTests.swift` 的 `mockBehaviorTracesMatchCheckedInBytes`；夹具 `Tests/Fixtures/BehaviorTraces/`，字段说明同目录 `README.md`。只构造实际 Session/State 与 Mock 输出接收器，JSON sorted keys、pretty print、固定末尾换行；时标由 harness 按 row index / 10 注入，无真实时钟。
- 从 JSON 脚本读取：8 场景、20 步。`01-touch-defers-write` 2；`02-release-reconciles` 3；`03-cross-layer-release` 4；`04-touched-layer-refused` 2；`05-layer-invalidates-observation` 2；`06-send-failure-cache` 2；`07-ring-style-redraw` 3；`08-shared-parameter-touch` 2。
- 每步记录输入 raw bytes/层/时间，接受与原因、实际参数差异/动作数，送给 Mock/失败/暂缓/拒绝与取消原因，以及 host/observed layer、mismatch、观察 F1、触摸与 pending 集合。
- `fader_1_observation_current`、`last_sent_motor` 始终 `null`：私有缓存没有公开读 API，绝不根据已发送消息伪造观察。没有 F1 位置输入时 `fader_1_observed` 为 null；软件操作的 `hardware_context` 为 null；成功步骤没有拒绝理由时 `rejection_reason` 为 null。缺失的 freshness 是源模型可读性的限制。
- 场景 07 对真实 `CompactState` 副本调用样式操作，产生 style + 原值重发，再在同一副本请求相同值、结果为空（样式操作已重发该值）；Session 没有 style API，未为填字段修改产品。
- 生成、取消原因补充后正常比较均通过；`build/k-c3-cancel-{generate,compare}.log`。正常全量也执行逐字节比较，最终 clean HEAD 包含在下表 Swift 320 中。

### K-C4：逐场景结果

| 场景 | 结果与用例 |
|---|---|
| T02 | 已有通过：`factoryMapAAndB`、`mockGesturesUseEveryFactoryTXAddress`；`simulatedInactiveLayerInputCannotEditActiveBankOrInvokeActions` |
| T04 | 新增通过：`t04AbsoluteEncoderAtEndStopNeverBecomesAnUnboundedDelta` |
| T07 | 新增通过：`t07PreparedMotorPlanIsRevokedByALaterTouch`；既有 `motorBatchRechecksTouchesAndLayerEvidenceBetweenTransportCalls` |
| T08 | 新增通过：`t08ReleaseThenTouchInOneBatchUsesTheFinalSafetyState` |
| T09 | 已有通过：`agentMotorMovesNeedSeparateDefaultOffPermission`、`motorlessParameterWriteNeverQueuesOrReplaysAnOlderTarget` |
| T11 | 已有通过：`silentHardwareAttachmentDropsOldTargetsAndObservationsButPreservesTouches`、`inactiveHardwareTouchSurvivesModeSwitchAndReconnect` |
| T12 | 已有通过：`ordinaryOutputPinsBothEndpointsAndGenerationBeforeTheConnectionCallback`、`transportPinsDetectRouteAndEpochChangesBeforeUICallback` |
| T14 | 已有通过：`encoderRingLocalRedrawAndStyleChange`；trace 场景 07 精确断言 style + 同值重发 |
| T15 | 新增通过：`t15FailedMotorSendDoesNotRetainSentCacheOrClaimAnObservation`；既有 `transportErrorInvalidatesLastSentFeedback` |
| T16 | 已有通过：`stalePositionIsNotTreatedAsMotorAcknowledgement`、`deliveredDiagnosticLayerAssertionInvalidatesMotorPositionFreshness` |
| T17 | 已有通过：`sharedBindingsCannotBounceMotorReportsBackToTheOriginalFader` |
| T21 | 新增通过：`t21RestoreSceneAndUndoKeepExistingOutputPermissions`；既有 `scenesCaptureRecallAsOneUndoStepWithoutMotors`、`restoringParameterValuesClampsAndNeverCommandsMotors` |
| T22 | 已有通过：`publicFeedbackChangesOnlyDisplayAndNeverParameterOrInput`、`inactiveLayerAndEpochChangesCannotReplayInputsOrFeedback`、HTTP `test_both_protocols_carry_input_feedback_reset_semantics`；模拟器无实体 transport |
| T23 | 已有通过：HTTP `test_denials_and_bad_encoding_are_side_effect_free` 明确 source=hardware → invalid_argument，sequence 不动；无自授人工权限 |
| T25 | 日志 gap/overflow 已有通过：`captureParserRejectsMalformedSequenceTypesAndPartialLines`、`simulationInstancesAndBoundedJournalAreIndependent`、`failedAuditPreventsPermissionOrCommandAndLocksOutput`。新连接触摸连续性未知变体未入库，见下文 |
| T28 | 新增通过：`t28UnconfiguredPedalsNeverTriggerBusinessActions` |
| T29 | 新增通过：`t29SoftwareBankSelectionNeverEmitsProgramChange`（明确调用 host-only bank API）；既有 `hostOnlyLayerSelectionRetainsEvidenceUntilTransportAcceptance` |

### 未入库的失败用例：T25 — 新连接触摸连续性未知时显式电机召回

目的：断线重连后从未收到 touch 观察，不把“未知”当成“确定无人触摸”。现有模型只有 Bool/Set，本轮明确不实现未知状态，因此这个更强安全条件目前失败；自动重连零输出的既有不变量仍通过。修复需要状态模型和 H5/H6 现场证据，超出本轮授权范围，不改、不加 expected-failure、不跳过正式测试。

未提交的完整测试（临时加入后运行，随后移出测试目录；保留源码 `build/KContinuityFailureTests.swift`）：

```swift
#if os(macOS)
    import Testing
    @testable import XTouchCompactApp
    import XTouchCompactCore

    @Test @MainActor func t25UnknownTouchContinuityAfterReconnectMustRefuseMotorRecall() {
        let midi = FakeMIDIService()
        let model = ConsoleModel(startsMIDI: false, midi: midi, isolated: true)
        model.faderChanged(1, value: 80)
        midi.connect(); model.setConsoleMode(.hardwareSend)
        midi.onConnection?(CompactMIDIConnection()); midi.connect()
        // No touch input has been observed on the new connection.
        model.recallMotors()
        #expect(!midi.sent.contains { if case .controlChange(_, 1 ... 9, _) = $0 { true } else { false } })
    }
#endif
```

完整失败结果（编译日志见 `build/k-c4-t25-failure.log`）：

```text
◇ Test t25UnknownTouchContinuityAfterReconnectMustRefuseMotorRecall() started.
✘ Test t25UnknownTouchContinuityAfterReconnectMustRefuseMotorRecall() recorded an issue at KContinuityFailureTests.swift:14:9: Expectation failed: !midi.sent.contains { if case .controlChange(_, 1 ... 9, _) = $0 { true } else { false } }
↳ !midi.sent.contains { if case .controlChange(_, 1 ... 9, _) = $0 { true } else { false } } → <not evaluated>
↳   midi.sent.contains { if case .controlChange(_, 1 ... 9, _) = $0 { true } else { false } } → <not evaluated>
✘ Test t25UnknownTouchContinuityAfterReconnectMustRefuseMotorRecall() failed after 0.003 seconds with 1 issue.
✘ Test run with 1 test in 0 suites failed after 0.003 seconds with 1 issue.
Note: Some test targets reported failures:
  - XTouchCompactAppTests (Swift Testing)
```

### 检查与数量

- 基线使用 `build/k-c-baseline-clean-swift.log`：Swift 304 pass / 0 fail / 0 skip（Core154 / App111 / Remote21 / Localization4 / XCTest14）；workflow78、HTTP38 均全过无 skip；format/build/native debug build/smoke/package 全过，smoke `hardwareAccessed=false`。
- 首次基线构建期间加入新回归，`k-c-baseline-swift.log` 混入了预期失败的新用例，因此没有拿它充当 clean 基线；暂存本轮测试、恢复原测试内容后取得上述 clean baseline，再恢复自己的测试。未覆盖他人改动。一次并行 lint 同样捕获到尚未格式化的未入库 T25 临时文件，`k-c-final-format.log` 记录该失败；移出临时失败测试后的 clean format 及最终 HEAD format 均通过。没有改弱断言或忽略检查失败。

最终 HEAD `6423f295c509702bc15d1c62eb78109a0384d7db` 的工作流命令结果（均本地 Mac；日志前缀 `build/k-c-final-head-`）：

| 命令 | 结果 / 数量 | 日志后缀 |
|---|---|---|
| `swift test --jobs 2` | 320 pass / 0 fail / 0 test skip；Core164 / App115 / Remote23 / Localization4 / XCTest14 | `swift.log` |
| `swift build` | 通过 | `build.log` |
| BuildWorkflowTests unittest discover | 78 pass / 0 fail / 0 skip | `workflow.log` |
| SimulatorIntegration unittest discover（含旧客户端、符合性） | 38 pass / 0 fail / 0 skip | `http.log` |
| `check_swift_toolchain.py` | 通过；本机 Apple Swift 6.4.2 | `toolchain.log` |
| `format_repo.py --check` | 通过；0/120 Swift 文件需格式化，formatter 按规则跳过 2 文件；25 Python 文件已格式化。这不是测试 skip | `format.log` |
| `validate_repo_commands.py .` | 通过；2 Configs / 9 variants | `validate.log` |
| `surface_plugins_dependency.py verify` | 通过，受管依赖锁定 c6b3083 | `dependency.log` |
| `macos_workflow.py build` | 通过，debug app 本地签名验证 | `native-build.log` |
| 工作流 native startup-smoke | 通过，`hardwareAccessed=false` | `smoke.log` |
| `macos_workflow.py package`（含包内 Release smoke） | 通过，Release smoke `hardwareAccessed=false`；仅本地 ad-hoc ZIP/DMG | `package.log` |

- 此前每组提交也先编译和测试通过；K-C1 全量307、K-C2全量311、K-C3全量312、K-C4全量319，最终新增 raw bridge 回归后全量320。后续改动后重跑了最终工作流检查，未靠重试刷绿。
- 没有在本轮运行 Linux 容器、远端 CI 或与 CI 完全相同的工具链镜像；本地结果不冒称这些资格。未推送，故没有新 SHA 的远端 CI 结果。

### 未验证、遗留与偏离

- 没有实机证据说明跨层后固件究竟使用 A 还是 B 地址发 release（H4/H7）。本轮测试明确是构造的软件输入序列。
- 所有门禁仅经 Mock/FakeMIDI/纯值测试、原生编译验证。CLI/bridge 的实际 CoreMIDI 监听、退出码、现场拒绝日志没有连设备执行；代码与纯值策略覆盖不等于实体资格。
- “触摸状态未知”仍未建模；T25 失败说明该边界。刚连接没有 touch 消息不能证明无人触摸，需 H5/H6 现场证据与监督裁定。H1–H7 状态没有修改。
- K-C2 完整清单补查时发现 raw bridge，故在 K-C4 提交后追加一个 K-C2 收紧提交并重跑最终检查；它只增加拒绝，不增加发送。对照证据区分旧 HEAD 的实际失败测试和 bridge 原放行策略的纯值重放。
- trace 07 因 Session 无样式 API 使用真实 State 副本，原模型读不出的字段保持 null，详见 README；未为 trace 改产品状态接口。
- 无共享合同变更请求，无凭据/实体设备/其他仓库改动需求。T25 更强未知门禁的实现留给监督裁定；其他授权范围内事项已完成。


## L-C（2026-11-14）：重连后的电机输出与 trace 中性声明

### 基线、提交与完成范围

- 开工 fetch 的 `origin/main`：`1976d487264473392164778612f348d460cd826e`；HEAD `6423f295c509702bc15d1c62eb78109a0384d7db`，main领先5、无落后、工作树干净。结束fetch的origin同上，无需rebase。各提交前status+fetch，远端未前进。未push/tag/Release，不在根文档仓库提交。
- 最终HEAD `7c7cdb571575aae9e57648b0b44d95126e55837a`；main领先8、无落后、工作树干净。全部未推送提交（含K轮，git log顺序）：

- `7c7cdb571575aae9e57648b0b44d95126e55837a` — `test(motor): preserve explicit recall after reconnect`
- `91bdc7a4d28d775de03deeda2090d63d74e9c45f` — `test(trace): declare neutral elements, effects and observation states`
- `2bb2705aa8aa6d8cad26debbf262b7a8fffe0122` — `fix(motor): require a fresh operator action after reconnect`
- `6423f295c509702bc15d1c62eb78109a0384d7db` — `fix(remote): reject bridged layer assertions while touched`
- `7d6f3cd3876cbbdd466805e9f7759d0e503f88ec` — `test(regression): cover shared surface scenarios`
- `db2f5cc0648b3ac85247e9963709bf3bcecc0985` — `test(trace): add mock behaviour trace fixtures`
- `daff77e35ae3bde513eb71a4c55448c7a463dc63` — `fix(layer): gate every layer assertion on touch and classify its motor side effect`
- `8863eac998d4a32351382f3757a45e6ddd3eebbc` — `fix(layer): keep layer mismatch across release edges`

L-C1与L-C2均完成，无待实施的授权范围内任务、无未入库失败用例。L-C1主提交2bb2705后全量328通过；L-C2提交91bdc7a后全量329通过；补充原样T25允许对照的纯测试提交7c7cdb5后全量330通过。每组提交先编译／测试再提交；没有修改既有断言。

### L-C1：来源清单、改前结果与恢复

新的App测试文件 `Tests/XTouchCompactAppTests/ReconnectMotorTests.swift`。测试经FakeMIDIService进入硬件发送模式，逐来源建立旧授权／待发／联动／历史，再走两种变体：断开后新连接代次，或输入不变只换输出端点及代次。另有仅输入端点变化的独立回归。

改前完整证据为 `build/l-c-evidence/l-c1-all-before.log`：产品文件临时恢复为原HEAD6423f29的字节运行，随后完整恢复自己的修改；没有stash/reset/覆盖他人改动。`reconnectRequiresFreshMotorAction(source:outputOnly:)` 的36子例中，9类来源×2变体共18个失败；其余18个子例直接通过。该日志还记录36个显式召回恢复、20个新确认恢复、4个确认／授权对照均通过。改后所有这些用例均通过。下面“通过／失败”均针对改前“没有新确认则零电机CC”断言（操作者显式召回一行是允许对照）。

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

来源拒绝矩阵共用 `reconnectRequiresFreshMotorAction`（18来源×2变体）；逐来源召回对照共用 `explicitRecallRestoresCurrentConnectionTargets`（18×2）；有直接恢复路径的10类共用 `freshConfirmationRestoresMotorSources`（10×2）。其余来源原本不产生电机CC，未为了“恢复”添加发送路径。UI的moveFader/turnEncoder分别委派faderChanged/encoderChanged；硬件encoder/button/其他绑定手势也归同一Session及统一出口；插件指示灯更新只有显示输出，不生成电机CC。

独立边界回归：`suppressedReconnectMotionIsVisibleAndUnchangedStatusCannotConfirmIt`、`confirmationDoesNotResurrectTouchedWritesFromBeforeConfirmation`、`inputEndpointReplacementAlsoRevokesMotorConfirmation`。后者只变输入端点、保持输出和generation原值，仍先拒绝、再由显式召回允许。新增App共9个测试声明、101个参数化／单例执行；Swift测试汇总按声明计数，不把子例混加到330中。

产品修改集中在 `ConsoleModel.swift`：记录是否已有过完整路线；其后的断开、连接代次或任一端点变化撤销本次电机确认与旧Agent电机许可；保持既有静默connect与触摸。唯一发送出口逐消息拒绝尚未确认的电机CC，丢弃待发意图，沿现有suppressed事件与错误提示可见；连没有生成消息的触摸写入也不积存待发目标。只使用现有的确认硬件发送（含setListenOnly(false)）、显式召回、重新授予Agent电机许可来确认当前路线，确认本身不重放目标。没有引入逐推子未知状态模型、UI元素、公开字段或对外Schema。

### 行为变化

- 已建立过连接后，断线重连、连接代次变化或输入／输出端点替换，会撤销旧Agent电机许可并要求本次连接上的新确认。以前界面／MCP／旧Agent许可写参、联动推子、撤销／重做等可能直接发出电机CC；现在没有新确认时只更新host参数／bank，电机消息被抑制并显示现有错误与suppressed记录。
- 旧连接及未确认期间的触摸待发目标不会在后来确认或松手时自动复活。操作者可以用现有“硬件发送”确认流程、显式召回，或重新授予Agent电机许可恢复相应的新动作；没有新增恢复按钮。场景、配置、重置及软件层切换原本不自动召回，仍需显式召回。
- 操作者显式“召回电机”本身是当前路线的在场确认，重连后仍允许；初次连接的既有被动启动及显式操作行为保持，触摸／层不一致门禁继续生效。显示反馈和Mock路径保持原有处理。

### L-C2：中性声明、null与字段保留

- 8场景、20步，仍为2/3/4/2/2/2/3/2。测试支持代码在 `BehaviorTraceTests.swift` 的 `TraceDeclaration`；不增加产品公开类型。普通逐字节比较与生成均通过。
- `input.element/role/context` 直接增加；`output.declarations` 为每条实际发送、失败、被暂缓、被抑制或取消的输出增加声明，`source_field` 指回原JSON字段，避免把原字节数组替换成对象。`observation.declarations` 同样逐原观察值声明state，实际送给Mock的消息另标sent_only。
- 元件按FactoryStandardMap/CompactControl命名：fader.1…9、encoder.1…16、button.1…39，不随层变化；位置／触摸共享fader ID，旋转／按压共享encoder ID。端点分别为.motor/.ring/.ring.style/.light，Program Change为device.layer，management，affected全部九根推子，side_effects=[motion]。
- 旧JSON所有字段和原值机器逐叶核对保留，证据 `build/l-c-evidence/trace-declarations.json` 的preserved=true。旧拒绝换层记录内原始category=mechanism_motion保留为legacy raw字段；用于跨设备映射的明确中性声明则为management及motion副作用。README已区分，不要求映射做别名推断。
- 新输入字段null都是没有实际物理手势的software操作：element、role、context.value各11；context.kind始终layer（0个null）。不把软件请求猜成实际硬件输入。输出category、target、affected各0个null；side_effects只有额外副作用时出现，其出现值无null。
- observation.state共100个null：每步5个（host_layer/layer_mismatch/pending_motor是host意图或计算簿记，fader_1_observation_current/last_sent_motor为没有公开读API的私有状态）。输入层与触摸证据单独记录；F1数值观察未知就unknown，实际位置输入为observed，已知使位置失效的实际状态操作之后为stale，命令发送只是sent_only，不制造到位观察。原私有字段继续null。

| 场景 | 步数 | element null | role null | context.value null | category / target / affected null（各） | observation.state null |
|---|---:|---:|---:|---:|---:|---:|
| 01-touch-defers-write | 2 | 1 | 1 | 1 | 0 | 10 |
| 02-release-reconciles | 3 | 1 | 1 | 1 | 0 | 15 |
| 03-cross-layer-release | 4 | 1 | 1 | 1 | 0 | 20 |
| 04-touched-layer-refused | 2 | 1 | 1 | 1 | 0 | 10 |
| 05-layer-invalidates-observation | 2 | 1 | 1 | 1 | 0 | 10 |
| 06-send-failure-cache | 2 | 2 | 2 | 2 | 0 | 10 |
| 07-ring-style-redraw | 3 | 3 | 3 | 3 | 0 | 15 |
| 08-shared-parameter-touch | 2 | 1 | 1 | 1 | 0 | 10 |

### 检查与数量

开工clean HEAD6423f29按工作流本地检查：Swift320 pass/0 fail/0 skip（Core164/App115/Remote23/Localization4/XCTest14），BuildWorkflow78/0/0，HTTP38/0/0；setup、format、swift build、原生debug build、startup-smoke、本地package及包内Release smoke均exit0，hardwareAccessed=false。原始命令／返回码 `build/l-c-evidence/baseline-checks.json`，日志baseline-*.log。

最终clean HEAD `7c7cdb571575aae9e57648b0b44d95126e55837a` 全量检查（本地Mac，命令／返回码为 `build/l-c-evidence/final-checks.json`，执行脚本run-final.py，日志final-*.log）：

| 检查 | 通过 | 失败 | 跳过 | 证据 |
|---|---:|---:|---:|---|
| Swift全量 | 330 | 0 | 0 | final-swift.log；Core165/App124/Remote23/Localization4/XCTest14 |
| BuildWorkflowTests全量 | 78 | 0 | 0 | final-workflow.log |
| SimulatorIntegration（旧客户端／符合性） | 38 | 0 | 0 | final-http.log |

其余无测试计数项全部exit0：Apple Swift6.4.2工具链、xcodebuild版本、格式、setup、swift build、原生debug构建／签名验证、独立startup-smoke、package（含Release smoke）、独立模拟器构建、命令校验、受管依赖verify；共14个工作流命令，完整列表见final-checks.json。格式0/121文件需改，按规则跳过2个文件不是测试skip，25个Python文件格式通过。debug与Release smoke均hardwareAccessed=false；只本地ad-hoc包，不声称公证。

每次代码／测试变化后检查相应部分。91bdc7a的首次完整通过流水保留在build/l-c-evidence/head-91bdc7a/；因补上原样T25允许对照测试而在最终HEAD再跑全套，不是失败后刷绿。开发期首版拒绝曾使3条既有测试失败，原因是未把现有setListenOnly(false)算作显式确认且混淆初次连接与重连；修正这些边界后通过，既有测试和断言均未改。新测试初版有一次memberwise参数顺序编译错误；召回恢复最初误要求当前实际位置已等于目标的F1仍重发，改成验证未观察到位的F9目标，不改产品缓存或旧断言；最终纯T25对照另精确断言F1=80。

### 未验证、遗留与偏离

- 所有结论仅软件Mock/FakeMIDI与本地编译／启动检查。没有连接真实设备；重连时固件是否自行驱动推子属H5现场问题，不由“零CC”证明；Program Change既有固件副作用不等于本轮新增电机CC。本轮不改H1–H7、设备档案或硬件验收状态。H4跨层release地址、H5/H6现场触摸／重连仍待现场证据。
- 未运行Linux容器、远端CI或与CI完全相同的Xcode镜像；未push故无新SHA远端CI。不宣称实体、人工GUI、Developer ID公证资格。
- 没有新增界面元素或缺失恢复按钮；原本不自动对位的来源仍只用显式召回恢复。逐推子触摸未知三态模型仍未实现，本轮仅按连接确认。
- 没有改SurfacePlugins、合同1.3、四个共享fixture、SDK、锁、已发布附件、MCP工具名／Schema。没有读取或改动两个工作区之外同名宿主检出或Pipe。
- L-C2采用与B协调的additive declarations数组，以严格保留原字段值；字段名与枚举值按任务书一致，未知保持null。除L-C1主提交和L-C2提交外，补一条仅测试的L-C1提交保证原样T25允许对照单独可见。无需监督裁定的未完成开发事项。

## FV-C 准备（2026-11-14）

- 范围：仅 XTouchCompactDev，准备阶段对实机零输出；构建、假 MIDI 演练、被动监听。未运行任何实机发送命令或环境变量开启的实机测试，未 push/tag/Release，未在根仓库提交。
- 开工 HEAD：`7c7cdb571575aae9e57648b0b44d95126e55837a`；两次 `git fetch origin` 后 `origin/main` 都为 `1976d487264473392164778612f348d460cd826e`，起始 main 干净、领先8、不落后，无需 rebase。
- 本次提交：`88cfb992cae1ed4336a3c2ac17c6b0c45a5edc4e` `test(field): prepare attended motor route verification`。仅新增 `Tests/XTouchCompactAppTests/FirstAttachmentMotorTests.swift` 与 `FieldAttendedMotorTests.swift`，183行；无产品代码、共享合同、锁、TODO/H项或硬件验收文档改动；已有 ReconnectMotorTests 原样保留。结束 main 工作树干净、领先9、不落后。

### FV-C0

- 改前新增用例 `firstAttachmentAfterDisconnectedSendSelectionRequiresAction(source:)` 的3个变体（Agent有许可、Agent无许可、界面来源）均通过：离线先选硬件发送会保留 `listenOnly=true`，首次接入之后写入不产生电机CC、不留下待发目标；新选择硬件发送后普通写入仍生效。日志：`XTouchCompactDev/build/fv/xtouch/c0-before.log`。
- 该具体疑点未复现，不改产品代码，仅保留回归用例。没有产品修复，所以 C6 未新增“首次接入修复”的实机复核动作。

### 构建、隔离与被动基线

- 工具链输出：Xcode27.2（27B52），Apple Swift6.4.2，Python3.14.10；本地按CI命令验证，非GitHub CI结果，非Linux实跑。
- 可执行文件：`/Users/ethan/Documents/AstroController/XTouchCompactDev/.build/out/Products/Debug/XTouchRemoteMIDI`、同目录 `XTouchCompactApp`。原生bundle：`build/app/debug/XTouchCompactApp.app`；CI本地release打包：`build/package/XTouchCompactApp_v0.1.0_1_macOS_arm64_ad-hoc.zip` 及 `.dmg`，仅ad-hoc，未公证、未发布。
- 运行数据、证据、阶段信号及采集均在 `/Users/ethan/Documents/AstroController/XTouchCompactDev/build/fv/xtouch/`；实机会话运行时另建 `session-<uuid>/`。`ConsoleModel(isolated:true)` 不提供storageRoot，不使用用户工作区、已保存档案或Keychain。
- 设备端点：sources中 `X-TOUCH COMPACT [controller]`，destinations中同名端点；同时列出的BCR端点仅枚举，未连接或发送。输出：`build/fv/xtouch/evidence/devices.txt`。首次CoreMIDI client创建有约30秒等待，最后退出0；现场命令已设置有界等待，失败记录/跳过，不扫描其他接收通道。
- 接收通道固定2，发送通道按Standard表1，按键灯编码2。先单条按键1亮灯确认通道，不对就停止后续发送，不轮试。
- 内置listen被动基线：10秒窗口，`midi_packets=0`、`word_count=0`、`source_connected=1`、`source_gone=0`、`sent_count=0`，进程已退出。文件：`build/fv/xtouch/evidence/passive-start.json`、`passive-summary.json`、对应 `capture/preparation-1794656389435746000.jsonl`。只连接输入端口，代码路径没有发送。
- 内置listen抓包范围：原样保存MIDI1.0协议UMP words，包括SysEx和不能识别的消息；每packet最多64词（`RemoteFrame.maximumWords`），超出静默截断，没有溢出标记；无法从其输出判定上游丢包。不是“完整无损抓包”。
- 补充只读采集器：`build/fv/xtouch/raw_capture.swift` 编译为同目录 `raw_capture`。不创建输出端口，不含发送；保存每packet声明的全部词数、不过滤未知/SysEx，记录起止UTC、方向和范围。CoreMIDI上游是否丢包仍未知；没有本地有界缓冲区或声称无损。已实际只听启动/停止演练，0packet/0词、source_connected1，进程退出；`evidence/raw-rehearsal-{start,stop}.json`、`capture/raw-rehearsal-1794656545632936000.jsonl`。

### C6入口与现场清单

- 选择P3方式2：新增 `fieldAttendedMotorSession`，默认以 `.enabled(if:)` 明确跳过，仅 `XTOUCH_FV_ATTENDED=1` 且 `XTOUCH_FV_SESSION` 位于本仓 `build/fv/xtouch/` 下才运行。构造真实CoreMIDI服务及隔离ConsoleModel，以独立阶段文件等待主窗口确认后分别执行baseline、reconnected、restored。不新增产品开关，不改许可或触摸语义；准备阶段只运行FakeMIDI版本 `fieldMotorSessionMockRehearsal`。
- C6证据差异：Agent电机许可撤销后，核心 `drivesMotors=false` 已不生成电机消息，所以该Agent写入通常没有出口monitor的suppressed事件。现场分开记录 `agent_motor_grant=false`、`motor_cc_count=0`、`agent_suppressed_count`，再用独立界面来源写入探针核验出口路线门禁的 `interface_probe_motor_cc_count=0` 与 `interface_probe_suppressed_count>0`；不把界面探针事件归给Agent，也不为满足预设诊断改产品行为。主窗口已知此差异。
- 清单：`/Users/ethan/Documents/AstroController/XTouchCompactDev/build/fv/xtouch-attended.json` 和同目录 `xtouch-attended.md`，合法JSON，共31步，其中10步声明会发送、7步标注可能动电机、6步可选。每个发送步骤都有 `confirm_before`；电机动作保留九根无遮挡确认。监听先启动返回ready，用户动作之后单独取结果。C3新增纯监听读F1真实位置：只有末值60至68才发64，然后68，避免未知位置直接跳中点。
- C5为故意轻触的拒绝验证，`moves_motors=none` 表示预期零发送；提示用户在3秒延迟及1秒CLI监听窗口周围轻触数次约6秒，不按压。自动要求退出码3、refused>=1、sent=0；若异常接受或运动，停止该设备后续发送。它不能同时要求用户手离开F1。未冒称静默即可证明没手。
- C7提示原文包含夹手风险、轻搭随时松手、感觉发力即松手，可跳过；按下/松手从101/A、111/B地址解析。
- 可选MC采集使用只读完整packet采集器；仓库没有可靠模式切换按键组合，明确请用户按设备手册在硬件上切换，不猜组合。回Standard后要求轻触F1生成Standard触摸地址并由用户确认显示正常；仅观察到Standard表地址不代表完整出厂预设已被证明。
- 预置编辑器写入采集未准备执行步骤：本轮不改设备预设且用户只操作硬件，故列为跳过。若另有已授权的外部编辑器操作，只读工具也只能采设备发出方向，不能旁听编辑器发往设备方向。
- 操作脚本 `build/fv/xtouch/field.py`；清单生成脚本 `make_checklist.py`。Mock脚本演练7条sender命令分支均pass、实机发送0；真正参数解析由全量CompactRemoteMIDI测试覆盖，ConsoleModel阶段逻辑由FakeMIDI用例验证。日志：`script-rehearsal.json`、`harness-rehearsal.log`。未对真实sender作“dry run”，也未对实机运行C6测试。

### 检查与局限

- `python3 configs/setup_local_project.py`、`check_swift_toolchain.py`、`format_repo.py --check`、`swift build`、指定两产品构建、`swift test --jobs 2`、独立软件模拟器构建、`configs/macos_workflow.py build/package`、debug/release `--startup-smoke` 均退出0；两次startup输出 `hardwareAccessed:false`。
- Swift最终全量：各target汇总4+165+127+23=319项（Swift Testing按测试函数汇总，参数化案例另计），其中1个明确skip，因此318通过/1跳过/0失败。skip原因：实机测试需要 `XTOUCH_FV_ATTENDED=1` 和现场阶段文件，默认不打开该实机路径。既有ReconnectMotorTests未改、随全量通过。日志 `full-swift-test.log`。
- Python：BuildWorkflowTests78通过/0失败/0跳过；SimulatorIntegration38通过/0失败/0跳过；日志 `workflow-tests.log`、`simulator-tests.log`。格式检查0文件需改；`git diff --check`通过。新增两测试文件在提交前已格式化。
- 准备结束 `field.py cleanup` 输出 `stopped_owned_pids:[]`、`process_running:false`；两次监听均明确退出。没有仍运行的本轮现场进程。现有无关构建进程未操作。
- 尚无本轮实体发送或人工观察结果，所有现场项待主窗口逐条确认后执行；不宣称硬件验收资格。


## E-C（2026-11-14）：XTouch 实体服务本地开发交接

### 状态与提交

- 调度开始快照：880753dc896abeeda6579d6b12da0c9854243d1c `ace21961be71c5d64308b12d55c3997288a3c812`，origin/main `88cfb992cae1ed4336a3c2ac17c6b0c45a5edc4e`，干净 ahead 1。
- 开工 fetch 后 origin/main 前进到 `238bfecc9d2080a091075ccae5978b4bd3cde62c`，ahead 1 / behind 3。`git rebase origin/main` 自动跳过与远端等价的 ace2196；没有冲突，开工整合后 880753dc896abeeda6579d6b12da0c9854243d1c = origin/main = `238bfecc9d2080a091075ccae5978b4bd3cde62c`。
- 结束 fetch 后 origin/main = `238bfecc9d2080a091075ccae5978b4bd3cde62c`；最终 880753dc896abeeda6579d6b12da0c9854243d1c = `880753dc896abeeda6579d6b12da0c9854243d1c`；main 干净，ahead 6 / behind 0。未 push/tag/Release，未改写已推送历史，根文档仓库未提交。
- 锁定共享库 `fddc05396710fa2fba9ad766b4083fb5f0c1191b`，使用 `SURFACE_PLUGINS_SOURCE=../SurfacePlugins` 经受管脚本 update 物化；开发检出没有直接进入编译依赖。

- `3c97d08374fb8df9116ef7671ec0aa13856b00b9` build: pin hardware control contract 1.4 from local source
- `cade3fbd4e8470766a100adff858be107e20cd36` feat: declare factory hardware input and display-only profile
- `50e4988a18f863ebf5c7612cbc503f629c1bcbe9` feat: add headless hardware observation and display service
- `fed2661730499c4ba3355cee3880f0db46d5814c` test: exercise hardware lifecycle and typed display boundary
- `cdf829456347fb1869b153a405fe260c873b3b81` test: prepare attended hardware checklist and fake-only rehearsal
- `880753dc896abeeda6579d6b12da0c9854243d1c` build: package hardware service with SDK 1.4 and passive verification

| 任务 | 状态 | 结果与限制 |
| --- | --- | --- |
| E-C1 | 完成 | 升锁；模拟发现固定编码字节一致、四fixture/旧SDK/符合性共38项进程检查与起点一致。原始JSON键顺序随机的比较限制见下。 |
| E-C2 | 完成 | 182控件实体档案，位置/触摸分离，全部accepts_input:false，仅灯与灯环显示，配置显式提供。 |
| E-C3 | 完成 | macOS-only XTouchSurfaceHardware、单一类型化显示出口、可信设备输入与link换代；启动/连接/重连/退出零发送。 |
| E-C4 | 部分完成 | 新核心4项及fixture runner1项、HTTP4项通过；实机默认跳过。共享fixture19步pass/13步明确skip（无relative角色）；旧workflow77通过/1失败，SDK1.3.0硬编码版本断言未改。 |
| E-C5 | 完成 | JSON/Markdown同内容现场清单9步，发送步骤2、电机步骤0；逐步假MIDI演练9/9通过。 |
| E-C6 | 完成 | 干净880753dc896abeeda6579d6b12da0c9854243d1c打包、原子索引写入；源树外包内可执行describe、SDK/检查器/哈希只读5项通过；范围不含HTTP或设备验收。 |

### 模拟一侧逐字节不变的证据

- 升锁前 `build/e-c/baseline-describe.json`、升锁后 `build/e-c/upgrade-describe.json`：解析JSON后以同一 `json.dumps(sort_keys=True,separators=(",",":"))` 固定编码，两份字节完全相同，SHA-256均为 `7b1298abe68b7d8b08fab586e1bed473228aa764cc1ab544626194ba8c1ef040`。
- 必须区分原始文本：原模拟器的 `JSONEncoder` 未排序字典键，跨进程输出原本不稳定。两份原始文本不相等，仅键排列不同；baseline原始SHA-256 `d91ee85527382e876b3a44ffe21ab7d1c9ff9c0d1dfeebd0f44a86ff49b036b0`，upgrade原始SHA-256 `a2424f50e29869f63dd340df5b1f57b72f1c6976a129cc0ca4bed5066253010b`。没有把固定编码比较冒充原始文本完全相等，没有改模拟器以固定其输出。
- `git diff --exit-code 238bfecc9d2080a091075ccae5978b4bd3cde62c -- Sources/XTouchSurfaceSimulator Sources/CompactSimulatorTransport Tests/Fixtures/FrozenSDKs Tests/SimulatorIntegration/test_conformance.py Tests/SimulatorIntegration/test_http_simulator.py Tests/SimulatorIntegration/test_legacy_clients.py` 退出0。旧模拟器实现、传输、旧客户端测试和冻结SDK未改。
- 起点与升锁后进程集成均38通过/0失败/0跳过；包括四冻结fixture符合性和旧SDK1.1/1.2失效关闭、1.2线协议往返。四fixture的公共字节由共享库锁定，未改：v1 `e7d1fe278026778fd1c148f8d1fcfa334cbac6a3202ec01bf52594c205d80f18`；v1.1 `e94698d0ff44125648cf541498ee88219e590ff65a7829100a31fe6f31248aec`；v1.2 `0109293e0aceff6c57d0dee271511ad2a2fc1f3f87e552b34466f93c1c0dcf34`；v1.3 `fd153591d8f4815357068b36141e9dc418f2f67f787367e3f75e945283eabb85`。
- 发现仍为simulation/1.3；最终旧模拟器集成38项也全部通过。模拟器现有交付件没有重建或删除。

### 实体档案与服务

- 档案 `xtouch.compact.standard.hardware`，版本 `1.4`，合同 `1.4`，来源hardware。TX1/RX2/observed114描述的 `mapping_revision = c996458e1c5266d0`。
- 总182控件：推子位置18、触摸18、绝对编码器32、编码器按压32、按键78、可选expression2、可选footswitch2。每层9/9/16/16/39/1/1。无相对输入；不伪造相对编码器。物理A/B层键无专用TX报文，所以不声明虚构layer-key控件。
- 仅32编码器有value显示反馈（环显示整数0..28），78按键有indicator反馈（off/on/blink）。推子、触摸、编码器按压、踏板无反馈；所有控件accepts_input:false，无hold。
- ID为 `a|b.<kind>.<index>`，如 `b.fader.1` / `b.touch.1`。输入地址给出实际输入层；不从软件选择猜设备层。
- 接收通道和灯协议必填；发送通道默认1，可显式指定。配置通过私有capability披露，mapping_revision严格使用共享算法（只哈希控件字段，不哈希capability）；仅改通道/灯协议不会改变mapping_revision，必须重启换instance/epoch，不能用旧context继续。
- 启动参数：`--device`、`--transmit-channel`、必填`--receive-channel`、必填`--light-protocol manual|observed114`、`--surface-instance-id`、`--port`、`--token-file`/`--token-stdin`、`--ready-file`、`--surface-principal-file`、`--write-limit`/`--write-limits`、`--allow-surface-feedback`、`--describe`、`--help`。无电机、换层、切模式、远程输入权限参数。
- 唯一输出边界 `HardwareMIDI.send(HardwareDisplayMessage)`；消息只有buttonLight/ringDisplay/ringStyle三类，编码函数只产生Note或CC10..41，不接受任意MIDI。`everyHardwareDisplayControlAndLegalValueCannotEncodeMotorOrProgramChange` 遍历每个反馈控件与所有合法灯值/环显示/样式；`faderHardwareFeedbackReturnsUnsupportedAndProducesZeroMessages` 证明推子反馈unsupported_feedback且消息0。
- `recordedFVLayerBPositionAndTouchStayIndependentAndNeverCreateOutput` 使用FV记录形态：TX通道1 CC28位置（值127在FV0..127范围）、CC111触摸127/松开0；事件分别为b.fader.1/b.touch.1，hardware source/origin；不把电机发送当观察。
- 生命周期只轮转共享会话，不调用输出；假设备进程检查启动0、首次连接0、断开0、重连0、退出0条新增发送。显示演练中按键1条、灯环样式+值2条；电机CC0、Program Change0。
- `--describe` 不创建MIDI/HTTP/凭据对象。运行时若设备不在或匹配歧义则disconnected；新代次输入未知，重连不重放。输入缓冲溢出换代，旧端点队列丢弃；每次发送前再校验端点身份。显示发送失败不提交accepted反馈事件。
- 显示需权限、connected和匹配层的输入证据；未知/不匹配层拒绝invalid_transition，不用Program Change补齐。物理层键静默，最近一次输入层证据不能证明此后没有未观察的层键动作，现场显示检查要紧随对应层输入。
- 测试适配仅由本地环境 `XTOUCH_HARDWARE_TEST_SCRIPT` 选择，明确test-only并绕开CoreMIDI；公共HTTP没有注入入口。生产启动不设置它；源树外验证未使用它。

### 给 Pipe 的说明

本地交付件：`/Users/ethan/Documents/AstroController/deliveries/xtouch-surface-1.4-880753d`。manifest SHA-256：`2915be89c057ef8c13972d1b61ede0313510a9e83fab1aa3c422896f6c51dac6`。宿主提交：`880753dc896abeeda6579d6b12da0c9854243d1c`；共享库：`fddc05396710fa2fba9ad766b4083fb5f0c1191b`；合同1.4、SDK1.4.0、档案 `xtouch.compact.standard.hardware` 版本1.4、mapping_revision `c996458e1c5266d0`（包内默认describe配置TX1/RX2/observed114）。

标准启动（token文件须提前生成64位小写hex并设0600；不要把token写进日志或命令行）：

```sh
/path/to/delivery/XTouchSurfaceHardware --device 'X-TOUCH COMPACT'   --transmit-channel 1 --receive-channel 2 --light-protocol observed114   --token-file /private/compact-token --port 0 --ready-file /private/compact.ready.json
```

默认不开放显示反馈。需显示时另加 `--allow-surface-feedback`，且取得当前层输入证据；程序没有电机、换层或模式输出。RX通道与灯协议是必填的显式设备配置，不能从输入TX通道推断。本机记录是TX1/RX2/0-2-3，不能当作其他设备的已验事实。

ready文件与stdout的同一JSON对象含status/pid/port/url/source:hardware/test_only:false，以及surface_control.expected/latest_sequence/contract_version。凭据不出现在ready内；token文件、ready文件、进程和运行数据应按实例隔离。HTTP为127.0.0.1上的POST /mcp，MCP2025-11-25/2026-07-28、Bearer token约定与模拟器一致。SIGTERM/SIGINT只移除自己创建的ready inode。不要为生产实例设置XTOUCH_HARDWARE_TEST_SCRIPT或XTOUCH_HARDWARE_TEST_REPORT。

建议B层四角色：使能 `b.button.1`（布尔按下/松开），线速度 `b.fader.1`（绝对0..127），转向 `b.encoder.1`（绝对0..127），停止 `b.button.2`（独立布尔按键）。触摸独立用 `b.touch.1`，不把位置变化当触摸。使用A层时相应换成a.*，先由用户看层指示、再操作以取得地址层证据；本服务不替用户换层。数值缩放、归中再使能、按住使能/松手即停及停机策略由Pipe消费侧决定；不把0..127直接当物理速度。

相对Pipe固定的旧模拟器，本次多了独立的hardware可执行文件与1.4档案；旧模拟器仍1.3，旧交付件不变。请显式用SDK1.4.0 `accepted_sources=("hardware",)` 并只发现1.4与上述档案。默认旧客户端会拒绝hardware；远程输入/renew/reset固定拒绝。输入初始未知，snapshot/events有link；断开、换代、缺口均停止，重新明确准备。换代后使用新的Client/EventCursor上下文；不要让旧client游标或旧已知值跨代复用。首次输入前不要填默认值或用最后发送值冒充设备观察。硬件按住使能是同代次connected中的按下未见松开，不是模拟租约。

显示反馈只改变声明的灯/灯环，推子反馈unsupported_feedback；传输成功不证明物理灯亮或推子位置。部分环消息发送失败时结果可能未知，不自动重试。当前层未知/不匹配返回invalid_transition，先取得同层输入证据再由操作者选择新动作；不通过软件换层。

本轮未连接设备、未做Pipe链测试、未推送或发布。只读包检查不包含HTTP，实体资格仍待现场验收。实体fixture无relative角色而明示跳过13步；19步共同生命周期与gap已跑。旧workflow有1条SDK1.3.0固定版本断言失败，原断言未改；旧模拟器打包脚本仍固定SDK1.3.0命名，此次未调用它重建模拟交付件，新硬件包正确携带SDK1.4.0。此限制不改变旧冻结交付件，消费本次硬件包请按manifest版本读取。

### 交付件与源树外检查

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

- `/Users/ethan/Documents/AstroController/build/e/xtouch-attended.json` 与同内容Markdown `/Users/ethan/Documents/AstroController/build/e/xtouch-attended.md`；可执行脚本 `/Users/ethan/Documents/AstroController/build/e/xtouch/field.py`，源为本仓configs/hardware_attended.py。
- 9步：2步sends_to_device:true、0步moves_motors:true。准备 `python3 -B configs/hardware_attended.py prepare`，演练 `python3 -B configs/hardware_attended.py rehearse`。本轮只运行这两条，不运行实机分支。
- 演练 `/Users/ethan/Documents/AstroController/build/e/xtouch/rehearsal.json`：9 pass/0 fail，逐步E-C-1至E-C-9；启动/输入/断开重连/重启/停止无新增发送；测试按键1条、灯环2条，合计替身输出3、电机CC0、Program Change0、moves_motors0，physical_device_connected:false。
- 人工回答未采集，整个过程“推子有没有自己动过”只能由以后现场回答；替身结果不作实体证据。现场发送步骤需用户刚确认，任何失败停止后续发送，不自动重试。

### 最后全量检查（macOS；XTouchCompactDev/build/e-c）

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

### 合同变更请求、跳过与未验证

- 合同变更请求：无。
- E-C4未完全满足“全部既有检查通过”：旧workflow SDK版本固定断言1项失败。依“其他判断不了的情况跳过并记录继续”处理，未删改/放宽断言，未改共享库或旧模拟打包产物。新的硬件交付没有该版本命名错误。
- 共享实体fixture的relative角色无对应工厂控件，跳过其rich scene精确序号依赖13步，其余19步完整执行；没有伪装相对输入，也没有削弱共享fixture原断言。
- 原始describe文本键顺序跨进程不稳定，只能提供固定编码字节相同与产品实现未变的证据；已写清比较方法与原始哈希，不宣称原始文本完全一致。
- 未连接真实设备、未运行XTOUCH_RUN_HARDWARE_ACCEPTANCE或XTOUCH_FV_ATTENDED实机测试、未改预设/已学习映射/设备档案/应用MIDI路径/硬件验收文档/TODO、未读写旧宿主检出、未读写Pipe、未做Pipe整链或人工GUI/Developer ID资格。
- 没有索引冲突，无需重试；没有需要回派A的共享合同阻塞；没有重base冲突。


### E-C 续派第1次：状态字段澄清与剩余项处理（2026-11-14）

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


## E 后续推进（2026-11-15）

### 开工与结束状态

- 本次依据用户新增授权，允许将SDK升级后过时的精确版本期待迁移到真实锁定SDK1.4.0；不删断言、不泛化白名单、不用xfail/skip遮盖失败。本段更新前次E-C关于SDK版本矛盾尚未处理的状态，旧报告原样保留。
- 开工 status/fetch：HEAD `880753dc896abeeda6579d6b12da0c9854243d1c`，origin/main `238bfecc9d2080a091075ccae5978b4bd3cde62c`，main干净，ahead6/behind0。各提交前fetch；远端未前进，无rebase或冲突。
- 结束HEAD `58b6dce45a68a8847ac1a679aa3b638f4b2894d8`；origin/main `238bfecc9d2080a091075ccae5978b4bd3cde62c`；main干净，ahead9/behind0。新增3个本地提交：

- `669ae17d5df2a9178b02a713fe8fd71c41ca0c90` fix: align simulator delivery metadata with locked SDK 1.4
- `62c7ac263924e9a3318f95fdbec878a1b40c6bdb` test: adopt independent hardware fixture coverage and shared pin
- `58b6dce45a68a8847ac1a679aa3b638f4b2894d8` test: record fixture display feedback only after fake send acceptance

- 共享库锁：`3033ffb3b28931960c39913f0b16679f0f51323b`，按A最终交接经 `SURFACE_PLUGINS_SOURCE=../SurfacePlugins` 和受管脚本update物化；没有直接引用开发检出编译。合同仍模拟1.3/实体1.4，SDK仍1.4.0。
- 本次 `git diff --exit-code 880753dc896abeeda6579d6b12da0c9854243d1c -- Sources` 为0；无产品Swift源码改动。应用MIDI路径、设备映射、预设、硬件验收文档、TODO均未改。未push/tag/Release，根文档仓库未提交。

### 逐项结果

| 任务 | 现状态 | 本次完成内容 |
| --- | --- | --- |
| E-C1 | 完成 | 升至3033ffb；受管物化、模拟发现固定编码字节相等、冻结fixture保持和旧客户端/符合性回归通过。 |
| E-C2 | 完成 | 既有182控件档案不变，位置/触摸分离，真实不支持角色留空，不制造relative或ignored按钮路线。 |
| E-C3 | 完成 | 既有实体服务与三种类型化显示出口不变；本次无产品发送/权限/输入语义变化。 |
| E-C4 | 完成（按真实支持范围执行，缺角色明确跳过） | SDK版本矛盾已修复，workflow80条全过；新增独立fixture28步通过/4步缺角色跳过，原fixture19通过/13跳过保持。实机测试仍缺省跳过。 |
| E-C5 | 完成 | 根build/e清单与脚本重新同步，9步替身演练通过。 |
| E-C6 | 完成 | 干净最终HEAD的硬件包、两份实体fixture与SDK1.4.0、源树外5项只读检查和原子索引均完成。 |

### SDK版本修复与负向证据

- `configs/package_surface_simulator.py`、包内通用模拟示例和精确测试期待统一为SDK1.4.0；模拟协议/档案版本继续1.3。源码逐字节相等、精确SDK版本、归档文件名、manifest版本与全文件哈希断言均保留。
- 新增SDK显式版本解析（AST读取模块级常量，不执行共享代码），打包前/manifest写入前校验归档文件名、嵌入版本、成员清单及每个成员与锁定源码的字节一致。
- 新增2项测试覆盖3类负向：旧1.3.0归档名、归档内旧1.3.0版本、保持版本但篡改SDK源码字节，均必须拒绝。定向 `test_package_surface_simulator.py` 11通过/0失败/0跳过；完整workflow80通过/0失败/0跳过，原唯一版本断言失败已消除。
- SDK1.4.0的独立 `surface_control_testing/` 与README随模拟打包入口交付，manifest明确test-only身份；不会嵌入运行时SDK主包。历史冻结交付件没有改写或重建；本次只重建新的硬件交付件。

### 独立实体fixture接入

- 追加角色键 `surface-control-hardware-independent-v1.4`，映射：button_accepted=`b.button.1`，button_ignored=null，input_a=`b.fader.1`，touch_input=`b.touch.1`，feedback_progress=`b.encoder.1`，input_only=`b.push.1`。全部非空角色互不相同。
- 新 `IndependentHardwareFixtureTests.testIndependentHardwareButtonTouchAndFeedbackFailures` 从锁定fixture读取required_roles，仅缺本场景角色才跳过。实际：accepted按钮按下/松开及恢复12步通过、位置/触摸独立8步通过、value反馈及失败原子性8步通过；无自然ignored按钮路线的4步明确skip，不给绝对编码器贴relative标签。
- 失败反馈先执行正常host显示preflight，再由本仓测试显示适配器拒绝；适配器接受成功后才record accepted。`test_transport_rejected`只在测试运行器里，未加入公共工具、生产错误码或启动选项。原子性逐项比较同注入时间的完整snapshot、当前代次journal、host层证据和已接受发送words；NaN不达出口，无反馈按压返回unsupported_feedback。
- 报告 `XTouchCompactDev/build/e-followup/independent-fixture-report.json`：28pass/0fail/4skip，实际替身显示words2。原hardware fixture原32步保持：19pass/0fail/13skip（缺relative及其精确序号依赖），报告仍在 `build/e-c/hardware-fixture-report.json`。没有修改旧断言或将未支持路线伪装为通过。
- 新硬件包保留原fixture并另带independent文件；两份角色表均通过包内检查器静态角色校验。

### 模拟与冻结字节保持

- `build/e-followup/before-upgrade-describe.json` 与 `after-upgrade-describe.json` 经同一JSON固定编码（sort_keys=True，separators=(",",":" )）后的bytes完全相同，SHA-256均为 `7b1298abe68b7d8b08fab586e1bed473228aa764cc1ab544626194ba8c1ef040`。原始未排序JSONEncoder键顺序跨进程不稳定，仍不声称原始文本完全相同。
- 与共享旧提交fddc053的Git对象对比，四冻结软件fixture及原hardware fixture均逐字节一致；证据 `build/e-followup/frozen-fixture-bytes.json`。该证据从真正共享仓库对象与受管物化文件比较，物化目录不是用于Git历史读取的开发仓库。
- 最终全部旧模拟器HTTP/冻结SDK/四fixture符合性38项通过。模拟器实现和传输未改；旧根deliveries目录不改不删。

### 最后全量检查（macOS）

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

### 本地交付件与现场清单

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

### 给 Pipe 的说明

本次最终XTouch本地交付件为 `/Users/ethan/Documents/AstroController/deliveries/xtouch-surface-1.4-58b6dce`，manifest SHA-256 `98b1e26608043148cf5e029730d07e8955d76f4f396bb6e53449986e8bea7e2b`；宿主 `58b6dce45a68a8847ac1a679aa3b638f4b2894d8`、共享 `3033ffb3b28931960c39913f0b16679f0f51323b`；合同1.4、SDK1.4.0、档案 `xtouch.compact.standard.hardware` 版本1.4、mapping_revision `c996458e1c5266d0`（TX1/RX2/observed114描述配置）。它替代本轮此前的880753d目录作为当前对接版本；历史目录留存不改。

标准启动（token文件提前生成64位小写hex、权限0600；不将token放命令行或报告）：

```sh
/path/to/delivery/XTouchSurfaceHardware --device 'X-TOUCH COMPACT' \
  --transmit-channel 1 --receive-channel 2 --light-protocol observed114 \
  --token-file /private/compact-token --port 0 --ready-file /private/compact.ready.json
```

显示缺省关闭，确需显示时显式加 `--allow-surface-feedback` 并先取得匹配层的输入证据；服务没有电机、换层或切模式参数。RX与灯协议必填，不能从TX推断；当前单台记录TX1/RX2/0-2-3不是其他设备资格。

ready stdout/文件是同一JSON：status/pid/port/url/source:hardware/test_only:false，surface_control里有expected/latest_sequence/contract_version。HTTP为127.0.0.1上的POST /mcp，Bearer token，MCP2025-11-25或2026-07-28；凭据不出现在ready内，实例进程/token/ready/数据目录隔离。生产启动不要设置XTOUCH_HARDWARE_TEST_SCRIPT或XTOUCH_HARDWARE_TEST_REPORT。SIGTERM/SIGINT只清理自己的ready inode。

建议B层四角色：使能 `b.button.1`（布尔按下/松开）、线速度 `b.fader.1`（绝对0..127）、转向 `b.encoder.1`（绝对0..127）、停止 `b.button.2`（独立布尔）；触摸单独 `b.touch.1`。A层使用对应a.*，由用户看实际层指示并操作后依据输入地址确认，不假定起始层，不软件换层。缩放、归中再使能和松手/失联停止由Pipe消费侧实现；不把原始0..127当物理速度。

相对原固定模拟版本，本轮新增独立hardware服务，实体来源只能由设备记录；旧模拟器仍1.3且旧交付件保持。SDK须显式 `accepted_sources=("hardware",)` 并只发现1.4及上述档案；默认旧调用仍拒绝hardware。输入初始未知，snapshot/events包含link；断开、代次变化、缺口都停止并重新明确准备，新的Client/EventCursor上下文不跨代复用旧值。按住使能是同一connected代次里按下未见松开，不是模拟租约。远程input/renew/reset固定拒绝。

按键灯和灯环显示独立于输入；推子无反馈，写它返回unsupported_feedback。显示传输接受不证明物理灯亮或推子位置；部分环发送失败可能结果未知，不自动重试。层未知/不匹配时invalid_transition，取得同层输入证据后由操作者选择新动作，不通过Program Change补齐。

本次SDK精确版本标识矛盾已修复：模拟打包入口/示例/测试统一真实1.4.0，文件名、manifest、版本常量和源码哈希仍严格一致，workflow80全过。硬件包额外携带不依赖relative的独立fixture：C实际28步通过，4步无自然ignored路线跳过；原fixture19通过/13缺relative相关跳过保留。未支持路线不会伪装成能力。测试替身只在独立目录用于测试，没有新增远程注入或生产错误码。

这些提交和交付件仅本地，未推送、未发布、未连接真实设备、未经实机验收；本次也未做Pipe整链或人工GUI验收。源树外验证只读describe/static，不包含HTTP或实体资格。

### 剩余限制与合同请求

- 本次授权内的软件收尾已完成；此前旧SDK固定版本矛盾已经消除，无待修检查失败，无合同变更请求。
- 真实不存在的relative与自然ignored-button路线继续明确跳过；没有改设备映射来制造它们。默认实机测试跳过，Linux因Docker不可用未运行；不扩大资格声明。
- 未读写两个旧宿主检出、Pipe、另两个开发仓库、硬件预设/映射/应用MIDI路径或既有报告内容；未push/tag/Release。

补充措辞澄清：本节最后“未读写……另两个开发仓库”中的“读”表述过宽；实际为接入而只读读取了SurfacePlugins的最终fixture、文档、交接与Git对象，并通过现有受管脚本取源，这是本任务要求的步骤。未写SurfacePlugins、未读写BCR2000Dev；两个被禁止的旧宿主检出及Pipe均未读写。


## E 扩展推进（2026-11-15）

### 状态、授权与范围

- 本次按用户扩大边界授权，增加显式禁止设备访问的离线诊断启动，以及实际交付包源树外HTTP检查；未连接真实设备、不发电机/Program Change、不改应用MIDI路径、设备档案/预设或Pipe。
- 开工 status/fetch：HEAD `58b6dce45a68a8847ac1a679aa3b638f4b2894d8`，origin/main `238bfecc9d2080a091075ccae5978b4bd3cde62c`，main干净，ahead9/behind0。
- 本次提交 `4f6b6ce5e69e5e94f9734cffeba28a36adc396e9` — `feat: add immutable no-device diagnostics and packaged HTTP verification`。
- 结束HEAD `4f6b6ce5e69e5e94f9734cffeba28a36adc396e9`，origin/main `238bfecc9d2080a091075ccae5978b4bd3cde62c`；main干净，ahead10/behind0。远端未前进，无rebase/冲突；未push/tag/Release，根文档仓库未提交。
- 共享锁升至 `a9558995012a0fff1111d3f1fd8a078c41858636`，用本地源经受管脚本物化。已完整读取A“E 扩展推进”交接，独立诊断包及2份docs按其最终接口交付。SDK仍1.4.0、实体合同1.4、模拟合同1.3。

| 扩展事项 | 状态 | 结果 |
| --- | --- | --- |
| 固定disabled模式 | 完成 | 独立无设备适配器，拒绝脚本环境，无运行时切换入口；默认enabled保持既有设备接入。 |
| 零访问与真实HTTP证据 | 完成 | 工厂选择3项单测；生产二进制disabled进程4项集成；最终包源树外只读7、拒绝6、生命周期2项全部通过，MIDI相关10计数全0。 |
| 包内共享capture/verify | 完成 | 独立目录与文档/Schema随SDK；实际包内工具对断链服务采集/离线验证均预期exit1，结构有效与诊断未完成严格分开。 |
| 最终检查/清单/本地包 | 完成 | 全量无失败；9步替身演练；干净HEAD硬件包/原子INDEX/源树外静态与HTTP分别检查通过。 |

### 启动接口与不可访问设备的实现

- 新参数 `--device-access enabled|disabled`，默认enabled。正常模式仍使用原硬件/显式测试适配选择和唯一三类型显示出口；没有新增电机、换层、切模式或远程设备输入路径。
- disabled是创建进程时固定的选择，重复mode参数拒绝；没有HTTP切换工具。它使用 `DisabledHardwareMIDI`，只在首次drain给出disconnected，随后无任何输入；send恒拒绝。运行期间无法连接设备；需要另起新进程按原正常模式启动，显式 `--device-access enabled` 可核对选择。
- disabled对 `XTOUCH_HARDWARE_TEST_SCRIPT`、`XTOUCH_HARDWARE_TEST_REPORT` 任一存在都在工厂前拒绝，不读取脚本、不创建替身、不用fake MIDI伪装源树外证据。
- RX channel与light protocol仍必填。ready/describe标 `device_access: disabled`、`diagnostic_only: true`，ready另带device_io；帮助与README明确无CoreMIDI创建/枚举/连接、没有已连接设备或实体资格。合同来源仍hardware，但snapshot/events的link始终disconnected、inputs/feedback始终空、序号0。
- 开启显示权限也不能越过断链：合法灯环反馈返回invalid_transition；三个远程写入口仍分别permission_denied、unsupported_hold、unsupported_tool；拒绝不改身份、输入、反馈或序号。
- `HardwareDeviceAccess.make` 以注入工厂哨兵验证：disabled不调用enabled/CoreMIDI/脚本工厂；混入脚本请求在任何工厂前拒绝；enabled仍调用原工厂。3个Swift用例均通过。
- CoreMIDI实际调用点记录工厂/client/输入输出端口/源和目的枚举/连接/send与accepted-message计数。disabled的startup、已接纳RPC完成和signal清理输出JSONL；操作名仅固定已知目录，不反射未知请求串或凭据。清理日志在安装signal handler前预编码，signal路径仅做async-safe write与原owned-ready清理，不在handler中锁定/编码JSON。

### 最终包源树外HTTP与零访问计数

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

### 包内只读diagnostics的实际结果

- SDK ZIP新增独立 `surface_control_diagnostics/` 的3文件，未嵌入runtime SDK；另交付 `surface-control-diagnostics.md` 与 `surface-control-diagnostic-capture.schema.json`，所有共享复制文件登记原字节哈希。模拟打包入口也携带同样独立目录，不改变模拟线协议。
- 实际调用包内capture，使用显式hardware opt-in、固定instance/profile/version与max-polls1。capture只产生 `surface_control_discover`、`surface_control_snapshot` 请求；初始断开所以没有发events或任何写工具。手工只读HTTP检查已另核对events页，不把缺失采集页补成通过。
- capture exit1，verify exit1，均为预期断链结果；总体HTTP验证脚本exit0仅表示这些预期断言成立，不代表诊断完整成功。
- capture的snapshot.link.state=disconnected，pages=[]，end.reason=link_disconnected，end.exit_code=1。离线verify期间本服务新增已接纳RPC日志记录0；A工具本身没有网络路径。
- 实际报告：capture_integrity=`verified_recorded_invariants`，diagnostic_status=`incomplete_or_failed`，termination=`link_disconnected`；unknown_control_count=182，validated_page_count=0，event_count=0，source=hardware，authenticity_verified=false，physical_qualification=false。
- unavailable原文：connected_cursor_baseline_unavailable, successful_event_pages_not_captured, event_pages_not_captured, new_events_not_observed。未观察的connected基线、事件页和新事件不计作通过。
- 证据同目录 `disconnected-capture.json`、`disconnected-verification.json`、`shared-diagnostics-cli.json`。token只在临时0600文件中使用，进程停止后删除；日志/捕获/报告均检查不含本次凭据，没有把运行捕获打入冻结交付。

### 最后全量与保持证据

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

### 最终本地交付件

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

### 给 Pipe 的说明

当前最终本地XTouch交付目录 `/Users/ethan/Documents/AstroController/deliveries/xtouch-surface-1.4-4f6b6ce`；manifest SHA-256 `d57c4c0f9abc093f5a842b93ca4367b36c1ff81a5b8512b15b5486eef3df04f1`；宿主 `4f6b6ce5e69e5e94f9734cffeba28a36adc396e9`，共享 `a9558995012a0fff1111d3f1fd8a078c41858636`。合同1.4/SDK1.4.0，档案 `xtouch.compact.standard.hardware` 版本1.4，mapping_revision `c996458e1c5266d0`（TX1/RX2/observed114）。历史目录保持不改，本段是当前交付版本。

新增只用于离线HTTP诊断的明确启动方式：

```sh
/path/to/delivery/XTouchSurfaceHardware --device-access disabled \
  --receive-channel 2 --light-protocol observed114 \
  --token-file /private/compact-token --port 0 --ready-file /private/compact.ready.json
```

该模式不创建/枚举/连接MIDI，永远disconnected、输入未知、输出零；不能加载脚本注入，不能在运行中切换为设备模式。ready/describe标device_access:disabled、diagnostic_only:true；不表示已连接控制台或取得实体资格。正常实体启动默认enabled，显式 `--device-access enabled` 可核对选择；仍须届时单独现场授权，其他启动参数和显示权限门禁保持原义。

ready为status/pid/port/url/source:hardware/test_only:false/device_access/diagnostic_only/device_io，以及surface_control.expected/latest_sequence/contract_version；无凭据。回环POST /mcp、Bearer token、MCP2025-11-25/2026-07-28与原模拟器约定一致。实例/token/ready/数据隔离；token文件须64位小写hex且0600，禁止把token写入命令行或报告；SIGTERM/SIGINT只清理owned ready。

SDK仍显式 `accepted_sources=("hardware",)`，缺省客户端拒hardware。新独立工具可从SDK ZIP或解压目录运行：

```sh
PYTHONPATH=/path/to/delivery/surface-control-sdk-1.4.0.zip python3 -B -m surface_control_diagnostics capture \
  --url http://127.0.0.1:PORT/mcp --token-file /private/compact-token \
  --instance-id EXPLICIT_INSTANCE --profile-id xtouch.compact.standard.hardware --profile-version 1.4 \
  --accept-hardware --max-polls 1 --output /private/capture.json --report /private/capture-report.json
PYTHONPATH=/path/to/delivery/surface-control-sdk-1.4.0.zip python3 -B -m surface_control_diagnostics verify \
  --capture /private/capture.json --report /private/offline-report.json
```

capture仅discover/snapshot/events，verify完全离线，无写入、自动恢复、重放或设备动作。disabled服务初始断开时两个命令都预期返回1：记录结构有效但诊断incomplete_or_failed，有效事件页0、182控件未知；不能为了返回0制造已知值、忽略断链或把未收集部分当通过。exit2表示配置/损坏/不变量失败；exit0也只表示指定范围的有界软件记录一致，非实体/业务验收。capture与报告始终保存于交付目录外。

实际设备用的建议角色未变：B层使能b.button.1、线速度b.fader.1、转向b.encoder.1、停止b.button.2，触摸单独b.touch.1；A层对应a.*。必须由用户看实际层并操作后按地址取证，不软件换层；数值缩放、归中、松手/断链停止由Pipe消费侧负责。disabled模式没有真实输入，不能用它验证这些操作员动作或底盘业务链。

新代次仍全部未知；link断开、epoch变化、事件缺口均停止并重新明确准备，不跨代复用旧值/游标。显示仅声明的按键灯/灯环，推子反馈unsupported_feedback；远程input/renew/reset固定拒绝。显示传输接受不证明物理灯或位置；发送结果未知时不自动重试。设备访问disabled即使开放显示权限也因断链拒绝。

本次真实包源树外验证已分别证明只读HTTP、明确拒绝/鉴权、生命周期和零MIDI访问；它不是完整实体符合性。connected/input流仍仅fake MIDI软件测试。本次未连接真实设备、未做Pipe整链、未推送或发布，全部提交只在本地，实体资格未验。

### 限制与未完成

本扩展授权内的软件工作完成，无待修检查失败、无生产合同变更请求。真实不存在的relative/ignored-button场景仍明确跳过；实机测试默认跳过；Linux因环境不可用未运行。未修改应用MIDI、设备预设/原映射/硬件验收文档/TODO、旧宿主检出、Pipe或根规则；未写其他开发仓库，仅按任务只读读取共享交接/文档并由受管脚本取源。


## F-C 开发与交付交接（2026-11-15）

范围：XTouchCompactDev 独占开发；F-AUDIT-02、COV-01/02、F-3 SC-R01/SC-R05、F-4组合候选交付。未连接真实设备，未运行实机用例；未push/tag/Release，未改设备预设/映射/设备档案、宿主TODO/硬件验收文档、Pipe或两个旧检出，根只追加本报告与由既有publisher登记交付INDEX。没有根仓库提交。

### 提交与外来推进

开工HEAD与origin/main均为`1bb3e07ec5599afc677a8d8d052e138e4700eac0`、main工作树干净。首次提交前fetch时，HEAD和origin/main均已被外部窗口推进到`6fb39719defbfae7f3417ece05d8b71a45384e66`，不是本agent执行ff/rebase。外来提交`fix: show hardware targets and support manual feedback sending`改11个GUI/Panel/本地手动反馈/本地化/回归测试文件，不与本F headless/打包改动重叠；没有覆盖其内容。

本F七个未推本地提交，按顺序：

| SHA | 任务 |
|---|---|
| `7ea10d4832350eb9c39f38dbd234c8cea4908b8d` | runtime SDK剔除测试替身，独立test-support ZIP |
| `dbe49a3e33c1a73a258f23c7a33c0b20e9492132` | 并发慢连接期限/退出零输出/冻结发现golden |
| `3646860bb2a2946599a1fa0255a21eeee27546e3` | 锁共享`8388873f43dacbcd5c0fc4e3eda5590c42b41e90`，官方受管update、本地SOURCE获取 |
| `d2bf3fec81cdd0470619727e0bfe77773916151d` | 专用管道三凭据与operator/display作用域和可信writer |
| `0414143d9732dd79846ce9391efd73076c1f1fea` | 组合包、source provenance、源树外checker/diagnostics脚本 |
| `f825530a34322611d615aa79ec25d2d1a9afee27` | 监督返工1：manifest明确local-unpushed-candidate |
| `1fc23c5cb4e685862c3426c3248ee9489c88e47e` | 自验修正：模拟可选expression未知应如实诊断incomplete，另列observed subset正例 |

结束HEAD=`1fc23c5cb4e685862c3426c3248ee9489c88e47e`；origin/main=`6fb39719defbfae7f3417ece05d8b71a45384e66`；ahead7/behind0，工作树干净。开工与各提交前fetch，无分叉/rebase/冲突。每个提交没有依赖后续产品修复才能编译；最后两项只改打包/检查元数据及其断言。最终全量在最终HEAD再次执行。

### 起点与最终全量（数字来自命令输出，未估算）

首次setup遇到旧受管cache `0db8174...`与锁`b7d9d41...`不一致；旧cache本身clean，使用官方`SURFACE_PLUGINS_SOURCE=../SurfacePlugins python3 configs/surface_plugins_dependency.py update`原子更新。首次失败日志`XTouchCompactDev/build/f/baseline/01.log`；其后尝试的Swift检查因同一cache门禁失败，不是产品断言失败，原输出保留`baseline/03.log`、`04.log`；首轮integration导入失败保留`05.log`。未reset/clean外源。环境物化后，起点可比全量为`baseline-ready/`，最终为`final-complete/`，两者绝对前缀均为`/Users/ethan/Documents/AstroController/XTouchCompactDev/build/f/`。

| 检查命令（在本仓根运行） | 起点结果 | 最终结果 | 日志 |
|---|---|---|---|
| `python3 configs/setup_local_project.py` | exit0 | exit0 | baseline-ready/01.log；final-complete/01.log |
| `python3 configs/validate_repo_commands.py .` | exit0，2 configs/9 variants | exit0，2 configs/9 variants | baseline-ready/06-commands.log；final-complete/02.log |
| `python3 -B -m unittest discover -s Tests/BuildWorkflowTests -v` | 80pass/0fail/0skip | 82pass/0fail/0skip | baseline-ready/02.log；final-complete/03.log |
| `swift test --build-path build/swiftpm --jobs 2` | XCTest两bundle各2和14 tests；Swift Testing四bundle各4、173、127、23 tests，均通过/0fail | XCTest仍各2和14；Swift Testing各4、173、131、23，均通过/0fail | baseline-ready/03.log；final-complete/04.log |
| `swift build --build-path build/swiftpm --jobs 2` | exit0 | exit0 | baseline-ready/04.log；final-complete/05.log |
| `XTOUCH_SIMULATOR_BINARY=build/swiftpm/debug/XTouchSurfaceSimulator XTOUCH_HARDWARE_BINARY=build/swiftpm/debug/XTouchSurfaceHardware python3 -B -m unittest discover -s Tests/SimulatorIntegration -v` | Ran48，47pass/0fail/1skip | Ran56，55pass/0fail/1skip | baseline-ready/05.log；final-complete/06.log |

Swift输出中同一XCTest bundle/suite/All tests重复汇总，不重复累加；131相较127的新增4个app测试来自外来6fb提交。本F新自动用例是Python进程/打包检查，未伪称增加Swift test数量。Swift内的实体fixture子报告仍`build/e-c/hardware-fixture-report.json`=19pass/0fail/13skip、`build/e-followup/independent-fixture-report.json`=28pass/0fail/4skip；缺relative输入与自然ignored按钮路由的原断言/明确skip未改变。

唯一进程skip为`HardwareHTTPTests.test_attended_real_coremidi_read_only`，原因原文：Requires explicitly attended physical controller; disabled in E development。没有新增skip/重试/expected-failure标记。额外native `python3 configs/macos_workflow.py build` exit0，ad-hoc codesign strict验证通过；按仓内原smoke适配器运行`build/app/debug/XTouchCompactApp.app/Contents/MacOS/XTouchCompactApp --startup-smoke`并validate_smoke，通过且`hardwareAccessed:false`。日志`build/f/final/08.log`、`09-smoke.log`。

格式检查是起点已失败项：`python3 configs/format_repo.py --check`报告StartupReadingsTests.swift196–203共8条wrapIfExpressionBodies与SurfacePanelView.swift525 redundantReturn，2文件，起点`baseline-ready/07-format.log`和最终`final/07.log`完全同类；没有顺手修改外来GUI风格。单独Ruff check和format check通过，32files already formatted，`final/10-ruff-check.log`、`11-ruff-format.log`。监督另核对外来origin6fb的CI43728521786失败于相同format；初始origin1bb的CI43705946753成功。本F七提交未推，因此没有它们的远端CI结果，不能说当前三仓CI全绿。

Linux未运行；`docker info`失败（daemon socket不存在），证据`build/f/linux-availability.log`。Linux lane仅为CI配置覆盖，待用户授权推送后才能获得本F精确SHA的CI结果，不以此前CI代替。

### 新增/修改用例、修前失败与修后通过

| 要求 | 用例与证据 |
|---|---|
| F-AUDIT-02 runtime隔离 | 新`RuntimeSDKIsolationTests.test_both_packages_keep_test_double_outside_runtime_sdk`，修前1 test/2 subtest FAIL，AssertionError True is not false，两个packager runtime都含testing；`build/f/packaging-before.log`。修后workflow81 tests OK（后来provenance再增1至82），`packaging-after.log`；最终包独立import再核验 |
| SC-R05双凭据缺功能 | 新`test_scoped_credentials.ScopedCredentialTests`初4tests全FAIL invalidArguments，`credentials-before.log`；实现后新增budget用例共5tests/0fail/0skip，`credentials-after.log`，最终全量56仍全通过（1实机skip）。用例名：test_operator_display_are_separate_trusted_writers_with_enforced_scopes；test_separate_clients_share_the_existing_aggregate_budget；test_v1_principal_persists_owner_only_secondary_ids_rotate_on_restart；test_startup_refuses_bad_records_duplicates_oversize_and_old_input_flags；test_hardware_scopes_keep_remote_input_denied_and_attribute_display_writer |
| SC-R01补缺覆盖 | 新`SurfaceSimulatorHTTPTests.test_lease_expiry_bound_with_concurrent_slow_connections`，旧实现本来满足，缺的是并发覆盖，没有伪造修前生产失败。原单慢连接`test_lease_expires_within_bound_while_a_slow_drip_holds_the_reader`保留。最终新旧均通过 |
| COV-01退出证据 | 新`HardwareHTTPTests.test_start_connect_reconnect_and_both_exit_signals_send_nothing`，SIGTERM/SIGINT各在wait完成后读取持久fake发送捕获，startup/connected/reconnect/exit均0；成功通过，无实机 |
| COV-02模拟字节 | 新`FrozenSimulationDiscoveryTests.test_default_discovery_matches_published_13_under_fixed_json_encoding`。golden从已发布83f6c2b的control-contract发现结果取得，原文件SHA449715e9b32e1cf9a8005db3b97bc659e70128d3ca2b914329c02009d03fdd13与原manifest相符，未改原件。以sort_keys=True/separators=(, :)固定JSON编码，golden SHA8c75f0937e4786bdcb3054cf5c0672edd200159fa55205b49cf47b9528113066；当前完全相等。不声称JSONEncoder未排序键序恒定 |
| F4来源分离 | 新`DeliveryNamingTests.test_candidate_provenance_keeps_remote_base_and_local_ahead_separate`，自有临时Git验证origin基点与ahead本地SHA明确分开；82全量通过 |

断言迁移说明：`test_package_surface_simulator.py`原来的`assertIn(surface_control_testing/README.md, runtime_members)`是在确认错误的打包形态。本修复将其迁到独立support ZIP的`assertIn`，同时runtime用`assertNotIn`/新增独立测试确认完全没有testing成员；测试替身原字节核对、runtime所有源字节核对仍在，没有删覆盖或用宽松子集掩盖变化。manifest的exact-key集合断言也仍精确，只增加4个来源元数据字段；全部文件hash集合精确相等断言保留。

### F-3 给Pipe的准确资料

SC-R01：在本仓根运行上表整套命令，或定向：

`XTOUCH_SIMULATOR_BINARY=build/swiftpm/debug/XTouchSurfaceSimulator python3 -B -m unittest discover -s Tests/SimulatorIntegration -p test_http_simulator.py -k concurrent_slow -v`

真实进程、回环TCP，4条慢drip连接同时活跃、3个1秒hold。每个peer首send必须早于所有hold按请求前时间推得的deadline保守下界，末send必须晚于所有响应后时间推得的deadline上界；不是仅检查线程数量。reader占用约3秒，三条hold_expired的event.time-deadline严格>=0且<0.5秒，无重试。最终实测`build/f/concurrent-slow-expiry.json`为0.0017580833518877625、0.02185725001618266、0.020860708318650723秒；4peer各57次send，首末时间与deadline界全部写入报告。实体hardware没有远程hold租约，此需求适用模拟host。

SC-R05：原`--surface-principal-file`**不能**给两个客户端各发凭据，只持久化owner remote/interface/system三个opaque ID；原单token路径仍如此。现新增显式`--surface-client-tokens-stdin`专用匿名管道/FIFO，严格<=512 bytes JSON `{owner,operator,display}`读至EOF，三个互异64小写hex，tokens只在内存；拒绝与旧token-file/token-stdin共用、重复/缺失/未知键、重复token、非法编码/超长/非pipe输入。旧principal v1文件完全不改；secondary IDs各由host生成，排除全部旧host IDs，进程内稳定、重启变化。请求永远不能选writer。owner保留旧权限与flags；operator仅surface discover/snapshot/events/input/renew，display仅前三读+feedback，两者不获reset或其他工具。hardware输入/续期仍固定拒绝，display仍需feedback flag+connected+层证据；不增加发送出口。各类budget仍由所有credential共享，非每人额外一份。

接入示例在本仓`docs/SURFACE_SIMULATOR.md`末“Separate operator and display credentials (SC-R05)”；最终包`simulation/README.md`同段是可运行Python内存启动示例，无凭据字面值、不写凭据文件/命令行/日志。Pipe supervisor持owner，只把对应Client交给模拟操作者/显示消费者。SDK1.3/1.4线协议未变，hardware另显式accepted_sources=(hardware,)。正负真实进程证明是上述5tests：input/feedback/owner三种writer可区分、无writer请求注入、scope失败不写状态/游标、aggregate预算共享、v1 owner持久secondary换代、实体fake输入来源不变。

XTouch正式现场清单绝对路径：`/Users/ethan/Documents/AstroController/build/e/xtouch-attended.json`及同内容`.md`；生成/操作脚本`/Users/ethan/Documents/AstroController/XTouchCompactDev/configs/hardware_attended.py`。9步：只读启动→按当前人工确认层采集推子位置/触摸/编码器/按键→记旧epoch→拔插换代/未知/不重放/零输出→重启显式开放显示→单按键灯→灯环值/样式→拒推子反馈→退出/确认零电机CC与ProgramChange。每个发送步骤仍须用户刚在场确认。`prepare`与`rehearse`仅用fake演练，9pass/0fail，3条fake显示，0motor CC/0ProgramChange，真实设备0；`build/f/attended-prepare.log`、`attended-rehearsal.log`、`attended-rehearsal.json`。未采集实体/人工观察，不替换硬件验收资格。

### F-4 最终组合候选与包外核对

最终目录：`/Users/ethan/Documents/AstroController/deliveries/xtouch-surface-1.4-1fc23c5`。

- 根manifest SHA-256：`dc557b60b3f725b2d42fbeef3063ad5b417e2f65c047a1c1dbc6eb0ad9c342a7`；root53个逐文件hash（含simulation子manifest），没有未登记文件。
- 子manifest SHA-256：`54b34174fc03149d177c596325f71786d7129d22c179d1279e824ef88457ae8f`；simulation子件28个逐文件hash。
- host=`1fc23c5cb4e685862c3426c3248ee9489c88e47e`，shared=`8388873f43dacbcd5c0fc4e3eda5590c42b41e90`；source_dirty=false，origin=`6fb39719defbfae7f3417ece05d8b71a45384e66`，ahead7/behind0，delivery_status=local-unpushed-candidate。未来ff相同SHA不用重建；rebase变SHA必须重建更新消费者pin。
- 根：合同1.4 / SDK1.4.0 / source hardware / `xtouch.compact.standard.hardware` v1.4 / mapping_revision=`c996458e1c5266d0`；明确TX1/RX2/observed114是待现场逐台确认配置。所有控件accepts_input=false；无远程input/renew/reset权限；默认显示off。允许显示也仍受connected/层证据与typed显示出口限制；只观察/启动/重连/退出不发设备。
- `simulation/`：合同1.3 / SDK1.4.0 / source simulation / `xtouch.compact.standard.simulation` v1.3 / mapping_revision=`2fc51394e3593d7c`；身份不得替换根hardware。完整二进制/schema/4冻结fixture/roles/SDK/checker并列，不启动真实设备。
- 构建命令`python3 configs/package_surface_hardware.py --output-root ../deliveries`；日志`build/f/package-final-complete.log`；clean HEAD打包，构建后status仍干净。既有publisher原子登记INDEX保留全部旧条目。

包外工作目录为`/private/tmp`，二进制、schema、SDK、checker和diagnostics均只来自最终包；以下三个命令全部exit0。完整证据`/private/tmp/astro-f-c-1fc23c5/`，持久镜像`/Users/ethan/Documents/AstroController/XTouchCompactDev/build/f/outside-final/`，逐命令/exit/时长在commands.json，日志01/02/03.log。

```sh
python3 "$DELIVERY/verify_simulation_delivery.py" "$DELIVERY" --evidence /private/tmp/astro-f-c-1fc23c5/simulation
python3 "$DELIVERY/verify_hardware_delivery.py" "$DELIVERY"
python3 "$DELIVERY/verify_hardware_http.py" "$DELIVERY" --evidence /private/tmp/astro-f-c-1fc23c5/hardware
```

DELIVERY为上面最终绝对目录，无需源码路径/PYTHONPATH。模拟四fixture全量遍历，每步有记录；不能把明确skip计为pass：

| 冻结fixture | pass | fail | skip |
|---|---:|---:|---:|
| v1 | 15 | 0 | 25 |
| v1.1 | 17 | 0 | 48 |
| v1.2 | 27 | 0 | 56 |
| v1.3 | 29 | 0 | 68 |

skip都是原公开工具不可表达的私有引擎状态/故障注入、容量配置、注入时钟/进程控制、不可提交的非有限值/前置状态、以及未公开的可信writer映射。精确逐步reason保留在simulation/surface-control-software-v*.json；没有改fixture、删步骤或放宽断言。模拟SDK只读全profile capture/verify如实exit1：仅`a.expression.1`与`b.expression.1`未知，integrity=verified_recorded_invariants、diagnostic_status=incomplete_or_failed、终止unknown_inputs、1页/0新事件；另显式4个已观测控件subset capture/verify exit0、bounded_complete、1页/0事件。两份scope分列，未用subset冒充full。文件`simulation-diagnostics.json`、`simulation-observed-controls-diagnostics.json`、`simulation-summary.json`。全部physical_qualification=false，新事件未观察如实unavailable。

实体static5pass/0fail；HTTP只读7pass、拒绝探针6pass、生命周期2pass、0fail。`--device-access disabled`真实release进程，非fake、永久disconnected，10个MIDI访问/工厂/发送计数全部0；两个进程持久audit20条与5条，owned-ready清理、新进程换epoch/未知/零游标通过。SDK缺省hardware失效关闭，显式hardware只读成功。实体诊断CLI capture exit1、offline verify exit1都是预期link_disconnected，integrity=verified_recorded_invariants、incomplete_or_failed，182控件未知、0事件页，capture只发discover/snapshot；offline verify新增服务RPC=0。参考`hardware/http-verification.json`、`shared-diagnostics-cli.json`、`disconnected-capture.json`、`disconnected-verification.json`和process-*-device-access.jsonl；不把这些称为connected实体符合性或实机资格。

独立`python3 -I -B`核对runtime ZIP没有`surface_control_testing/`，仅runtime ZIP时find_spec为None；显式加入`surface-control-test-support-1.4.0.zip`后才可import测试替身，`04-sdk-isolation.log`。两包test_artifacts都明确独立test-only路径、被manifest hash覆盖；不得拿替身当宿主或验收。源码`SurfaceControlContracts`/SDK合同语义、四fixture、默认模拟发现不改；本仓没有Provider1.0工具。

首件`xtouch-surface-1.4-f825530`**不是最终验收件**，目录/manifest/INDEX保留不修改，原manifest仍`cfa75fa7aa5eb07cace963d42c6a316ab46f22d755b0b984d2c79acdc959a392`。首轮新包外verifier误将full模拟诊断断言为exit0，实际两个optional expression未知导致exit1；首次失败完整`/private/tmp/astro-f-c-f825530/01.log`与诊断捕获保留。没有产品错误或填充未知；修复仅本F新脚本的错误预期为精确unknown/exit1，并另加明确subset正例exit0，原four-fixture fail0断言等不变。最终新SHA重新全量/新包/全包外三命令已通过。父负责INDEX superseded_by标记，避免Pipe选到首件。

### 监督返工与剩余

正式返工1次：manifest必须明确本地未推，而不是泛称unreleased；f825530已修并监督复审通过。开发期父提示的deadline重叠证明与writer保留ID去重在首次功能交回前补齐，非通过删断言整改。包外新检查器错误预期为自主验证发现，自修1fc23c5；父已读完整diff接受。没有达到返工上限的遗留缺陷。

软件范围已完成。剩余：现场预设/层/TXRX/输入边沿/灯环效果/重连/人工观察和Pipe整链均须后续联合在场验收；本轮不取得实体资格。外来6fb格式CI红保留单列，Linux未跑，本F未推无精确SHA CI。是否推送/发布由用户后续决定；本轮没有推送。


## G-C 第一阶段交接（2026-11-16）：G-0、G-4、G-5与G-8评估

本节只追加。独占XTouchCompactDev，未连接实机、未改预设/学习映射/设备档案/硬件验收记录/宿主TODO/冻结fixture/交付布局或manifest字段；F两份交付件和INDEX未改。根现有staged/dirty内容保留，不在根提交、不写Pipe、ARCHITECTURE或两个旧宿主检出。推送由监督审过后执行，开发窗口未擅自推送/tag/Release。G-9尚待共享库阶段通知，未提前改解析或升锁。

### 起点、任务与提交

开工status干净；fetch后HEAD=origin/main=`1fc23c5cb4e685862c3426c3248ee9489c88e47e`。基线CI43735569049失败仅两文件格式，107秒，Linux成功/macOS格式提前失败，不能当完整CI性能基线。

| 项 | 提交 | 结果与边界 |
|---|---|---|
| G-0 | 81f052c7f52c3a355a7757b334e95c40523bbf60 | 仓库自有format_repo.py仅改SurfacePanelView/StartupReadingsTests两个指定文件，15插入/3删除；去冗余return、展开if，无逻辑或断言变化。监督已审推，CI43737998906 success，212秒，Linux90秒/macOS208秒 |
| G-5 | 8209ad337c6aac751d12cfcdcc4ea253889a0a87 | 缺省本仓build/e；显式--workspace-root PATH使用PATH/build/e；复制runner从本地无凭据field-context.json读取原仓/输出路径，不猜父目录名。两新隔离CLI测试，JSON/MD原字节不变。监督已审推，CI43738451847 success，134秒 |
| G-4 | 0d523d755f93e0aa635db21d5c9cebf6a0c90de4 | 纯值core原已接受时间，没假称此前core在读时钟。补宿主LocalMCP配额now与ConsoleModel runtimeSleep注入，生产仍Date.init/250ms；六处进程等待改只读predicate，保留真正期限/无请求性质测试 |
| G-8评估 | 295026f952a64a3d6ae6c89100c59b2182d0beae | docs/testing/TEST_RUNNER_ASSESSMENT.md：现仓脚本直接一条stock SwiftPM调用，无BCR那种逐case起进程旧dispatcher；Python进程隔离不应合并；不强制迁入另一个runner |

各提交前status/fetch，无分叉/rebase/覆盖/stash/reset/分支/worktree。第一阶段报告时HEAD295026f，origin8209，领先2/落后0，工作树干净；G-4/G-8在等监督复审推送，因此无它们的精确SHA CI结论。

### 完整基线与最终全量

cwd均本仓根。每阶段`build/g/<stage>/commands.json`包含实际完整argv、逐命令monotonic秒数、exit及日志绝对路径；不合计重复运行，也不把不同执行组的skip混为一个。基线stage=baseline；G0修后=g0-after；G5修后=g5-after；G4最终=g4-fixed。

| 完整命令 | 起点pass/fail/skip | G4最终pass/fail/skip | 日志 |
|---|---|---|---|
| python3 configs/setup_local_project.py | exit0 | exit0 | 01.log |
| python3 configs/validate_repo_commands.py . | exit0 | exit0 | 02.log |
| python3 -B -m unittest discover -s Tests/BuildWorkflowTests -v | 82/0/0 | 85/0/0 | 03.log |
| swift test --build-path build/swiftpm --jobs 2 | 346/0/1 | 347/0/1 | 04.log，见计数口径 |
| swift build --build-path build/swiftpm --jobs 2 | exit0 | exit0 | 05.log |
| XTOUCH_SIMULATOR_BINARY=build/swiftpm/debug/XTouchSurfaceSimulator XTOUCH_HARDWARE_BINARY=build/swiftpm/debug/XTouchSurfaceHardware python3 -B -m unittest discover -s Tests/SimulatorIntegration -v | 55/0/1，total56 | 55/0/1，total56 | 06.log |
| python3 configs/format_repo.py --check | exit1，两既有文件格式 | exit0 | 07.log |

Swift计数逐原始status行：起点XCTest16pass+SwiftTesting330pass，1条fieldAttendedMotorSession明确skip；最终16+331pass及同1skip。SwiftTesting起点bundle总数4/173/131/23中的131含这个skip；最终4/173/132/23中的132也含skip，不把它们全算pass。不重复计算XCTest suite/All tests摘要，也不计额外0-test框架摘要。进程skip另为test_attended_real_coremidi_read_only，原原因原样保留。没有新增skip/xfail或启用实机环境开关。

G0-after全量与基线同count，全部exit0；G5-after workflow84，Swift346/0/1、进程55/0/1，全量exit0。G8只新增评估文档，代码与已验证G4相同，没有为文档无意义重复全套。Linux本机未运行；已推G0/G5的Linux lane成功，新未推提交以实际后续CI为准。

### G-5反例、字节与替身演练

新AttendedOutputTests两例：`test_standalone_default_stays_in_repository_and_copied_runner_keeps_context`、`test_explicit_workspace_keeps_historical_document_bytes`。使用最小临时文件系统fixture（不是Git额外克隆）复制脚本和纯Python SDK，实际CLI prepare，无设备。缺省不得生成父目录build/e；显式workspace只写指定根；复制runner从无凭据context再次prepare仍定位一致。

同一测试套对81f脚本Git对象修前运行：1fail+1error，缺省越界目录断言True is not false，显式workspace参数被旧CLI以exit2拒绝；`build/g/g5-before.log`。新实现2/0/0：`g5-after.log`；完整workflow增加2。清单JSON SHA=`2183cfde02334e103e7a8d321558015eed2f3162421f11d5a534a5a3f1db3d72`，Markdown SHA=`6feedd77a48a36d8c8226d8e9ac75e8483dea023e9e51c529533498f9d35f193`，缺省/显式workspace/复制runner全部与原workspace文档精确一致，九步骤/提示/问题/发送门均不变。

本仓实际`python3 configs/hardware_attended.py prepare`与`XTOUCH_HARDWARE_BINARY=build/swiftpm/debug/XTouchSurfaceHardware python3 configs/hardware_attended.py rehearse`通过；g5-prepare.log报告9steps/2发送步骤/0motor，g5-rehearsal.log报告9pass/0fail、3假显示、0电机CC/0PC、physical_device_connected=false。旧workspace文档只读取哈希，未改写。

### G-4做法、用例映射与必要真实等待

- XTouchCompactCore本轮前就没有Date()/Date.now/uptime/Task.sleep/Thread.sleep实际读时钟/睡眠；新增CoreTimeBoundaryTests.test_value_core_never_reads_real_time_or_sleeps持续扫描护栏，原core运行代码未改。Date类型的观察时间均由调用方传入，不能误把Date类型本身当作时钟读取。
- LocalMCPServer新增now闭包，生产Date.init，保留原60/60秒严格边界与每次取时/批额度逻辑。ConsoleModel同一个可注入wallClock传给它；新`injectedMCPClockPreservesStrictSixtySecondBudgetBoundary`不用墙钟等待验证60成功、61拒绝、159.999仍拒、160恢复。旧认证/Origin/权限/额度断言原样保留。
- ConsoleModel runtimeSleep可注入，生产仍Task.sleep(250ms)；弱self不被跨等待强持有。原`idleTicksDoNotPublishAndModelOwnsScheduler`同名保留20次idle不publish、model拥有scheduler、waitingApproval全部断言，使用手控continuation scheduler，新增首次tick前仍queued/两次请求都是250ms，stop后显式清理测试continuation。没有改Agent或电机门禁。
- 进程的wait_for_state只重读可观察状态，false时有界等待、超时失败；不重发写、不吞transport异常、不给未知写重试。六原用例名字不变，断言不删，映射如下。

| 用例 | 原等待 | 现predicate与保留的断言 |
|---|---|---|
| test_lost_response_is_accepted_once_and_old_request_cannot_replay | snapshot+0.01轮询 | latest_sequence==1；仍旧CAS拒绝、不重发未知写、只接受一次 |
| test_event_pages_report_current_holds_after_acquire_renew_and_expiry | 固定0.4s | events无holds；仍最后事件hold_expired |
| test_example_describe_and_momentary_expiry | snapshot+0.01轮询 | holds为空，未到达会失败；仍旧describe epoch拒绝与accepted input1/0 |
| test_custom_write_limit_is_shared_atomic_and_recovers | 固定1.05s | server_time>=最后已接受feedback.time+1；之后仅一次renew；原四写共用2/s与失败不改状态断言不动 |
| test_independent_input_cas_writer_attribution_and_expiry_conflict | 固定0.08s | latest_input_sequence==3；仍旧CAS stale_input_sequence与下一输入4 |
| test_independent_budgets_keep_input_rest_renew_and_expiry_available | 固定0.08s | holds为空；仍system expiry绕预算、值false、input sequence5 |

**真正时间性质没改成请求触发：** `test_lease_expires_on_the_process_clock_without_any_request`原1秒无请求等待完整保留；`test_lease_due_before_a_request_is_processed_first_never_pending`慢读占用0.5秒完整保留；原单慢连接及F四并发慢连接deadline+0.5s断言、全部test_hardware_service/offline与typed输出安全测试原字节未改。socket poll的真实I/O预算与外层入口clock仍留在传输/进程边界，不是纯值核心。

另有旧`test_failed_mutations_do_not_consume_write_budget`的有限3轮/skip和1.1秒额度窗口等待，本轮不修改、不新增、不触发；报告不假称该旧代码不存在，也不以其重试刷绿。G4只把非时序性质等待改为predicate，不删除真实时间验证。

首次G4自测：helper误放在单一test class，另三类4例AttributeError，`build/g/g4-after/06.log`保留，未算通过；修为module helper后`g4-fixed`完整全量通过。不是生产行为回归，无断言放宽。新增clock注入/静态护栏是结构测试，不捏造旧产品行为red。

### G-4耗时与稳定性方法

同一机器/同buildpath/jobs2/相同二进制环境，monotonic记录完整command墙钟：baseline三个test命令总42.78004320792388秒→g4-fixed40.22158149903407秒；全进程组29.494465916999616→28.380013458023313秒。baseline工作流82/Swift346pass增加至85/347pass，没有减用例。数据build/g/timing-summary.json；完整7检查总墙钟45.92700537497876→43.50256641599117，但baseline format提前失败不作为同等format工作量收益。单轮受缓存/并行负载影响，不作普遍加速保证。

为隔离等待实现的影响，`build/g/compare_waits.py`读取8209ad3旧测试Git对象与0d523d7当前测试，均运行同一个未改的生产模拟器binary/同SDK，同六case，三对old/new交替，均6pass/0fail/0skip。没有checkout/重置源码、没有失败重试：

| 样本 | 旧测试秒 | 新测试秒 |
|---|---:|---:|
| 1 | 3.0286657919641584 | 2.555682833015453 |
| 2 | 2.8020151249947958 | 2.56003424996743 |
| 3 | 2.833449583966285 | 2.557420875004027 |
| median | 2.833449583966285 | 2.557420875004027 |

原始6日志与方法在build/g/waits-comparison/summary.json。另三独立新实现样本各6/0/0，2.7592529589892365、2.540502750023734、2.4993080840213224秒，build/g/stability/。这是固定数量的稳定性采样，不是遇失败重跑直到绿；没有据此声称数学上证明永不抖动。

### G-8评估与后续

现仓workflow直接一次swift test，CI/macOS共享一个buildpath，已经没有需要删除的逐case launcher。保留stock runner，不引入第二套发现/计数逻辑；Python真实进程隔离用例不能合并一宿主。评估文档记录测量与边界，不修改测试或CI。G-0成功212秒、G-5成功134秒均<5min；F失败107秒只跑到格式，不能与完整成功等量比较；不同cache/编译工作量也不混作测试性能结论。

G-4/G-8等待监督审查/推送，CI编号和精确结论后续只追加；G-9等共享库完成并推送CI通过后再升锁/接入，不提前引用不可从远端取得的SHA。没有需要改变已发布对外行为才能完成的本阶段事项，没有自行推广候选或取得实体资格。


### G-C 第一阶段CI补记（2026-11-16）

监督已审查G-4 `0d523d755f93e0aa635db21d5c9cebf6a0c90de4`与G-8评估`295026f952a64a3d6ae6c89100c59b2182d0beae`，并推送精确HEAD `295026f952a64a3d6ae6c89100c59b2182d0beae`。监督用gh核对该SHA的CI `43739562588`：success，created `2026-11-15T17:10:04Z`、updated `2026-11-15T17:12:11Z`，总127秒，低于300秒。不是沿用G-0/G-5的旧CI；G-4/G-8状态由第一阶段报告的“待审推/CI”更新为“完成并推送、CI成功”。本次只追加CI事实，没有重复全量或改产品代码；工作树干净，HEAD=origin/main=295026f。

G-9暂不实施：现parser对旧Decoder存在真实反例，共享库评估尚未证明完整兼容方案。C没有改解析、没有升锁，也没有引用未推送共享提交；两宿主当前锁8388873、F冻结交付仍不动。是否继续G-9由监督最后裁定，本补记不把调查当作已完成重构。

## H-C H-0b：次级凭据工具目录（2026-11-16，待监督审查）

起点：`git status --short`为空，`git fetch origin`成功，main HEAD=origin/main=`295026f952a64a3d6ae6c89100c59b2182d0beae`。提交前再次status/fetch，远端未前进，0/0。完整提交：`97bbd4e9fab8bd924a3765efc22114a87fa5ebde fix(auth): scope secondary tool catalogues to permitted tools`；本地树干净，未推送、未tag/Release。共享锁不动。禁止实机开关未启，不创建CoreMIDI客户端；实体进程均Debug ScriptedHardwareMIDI本地替身。

实现仅在模拟/实体两个`tools/list`分支以已有`SurfaceClientContext.permits`过滤原描述；不改`tools/call`、输入权限、错误、Schema、owner目录。两来源原owner均7项（实体原目录也含用于明确拒绝的input/renew/reset描述），结果均owner=7、operator=5（discover/snapshot/input/events/renew）、display=4（discover/snapshot/feedback/events）。次级调用成功、只包含授权工具；原描述完整保留及相对顺序不变。README分别说明目录与实体执行拒绝独立，实体仍不接受远程input/renew/reset。

新增2方法（未移动/改名/删除旧方法）：`ScopedCredentialTests.test_simulator_catalogue_only_lists_the_authenticated_role_tools`、`test_hardware_catalogue_only_lists_the_authenticated_role_tools`。各启动真实宿主进程，后者只连接本地脚本替身；逐角色核对完整描述/Schema/顺序、owner固定7名及目录读取不改变快照（排除只读请求自然变化的server_time）。原越权/额度/生命周期/无电机/写后记账用例源码未改；只给ScopedHost新增通用rpc辅助，原call包装保持同一封包。

修复前后：新2方法在旧binary出现4个failure records，精确对应operator/display × simulation/hardware：`XTouchCompactDev/build/h/h0b/catalogue-before-final.log`（Ran2、FAILED failures4）；修后整个scoped模块7/0/0，`catalogue-after.log`。保留两次测试初稿前提错误：`catalogue-before.log`误猜owner顺序、`catalogue-before-corrected.log`误比较自然推进的server_time；纠正前提后才取得正式修前红灯，没有把这些错误称产品缺陷。owner真实HTTP完整目录在修前/修后序列化为sort_keys canonical JSON，`owner-{simulation,hardware}-{before,after}.json`两对各逐字节相同；SHA及计数在`summary.json`，不是依赖HTTP JSON object key随机次序作比较。

全量命令（cwd本仓，所有日志在`build/h/h0b/`）：

| 检查/命令 | 起点通过/失败/跳过 | 最终通过/失败/跳过 | 日志 |
|---|---|---|---|
| `python3 configs/setup_local_project.py` | exit0 | 依赖未变 | baseline-setup.log |
| `python3 -m unittest discover -s Tests/BuildWorkflowTests -v` |85/0/0（4.546s）|85/0/0（5.057s）|baseline-workflow.log / final-workflow.log |
| `python3 configs/macos_workflow.py test` |347/0/1|347/0/1|baseline-swift.log / final-swift.log |
| `swift build --build-path build/swiftpm` |exit0|exit0|baseline-build.log / final-build.log |
| `XTOUCH_SIMULATOR_BINARY=build/swiftpm/debug/XTouchSurfaceSimulator XTOUCH_HARDWARE_BINARY=build/swiftpm/debug/XTouchSurfaceHardware python3 -B -m unittest discover -s Tests/SimulatorIntegration -v` |55/0/1（56项29.695s）|57/0/1（58项29.595s）|baseline-http.log / final-http.log |
| `python3 configs/format_repo.py --check` |未单跑|exit0|final-format.log |
| `python3 configs/validate_repo_commands.py .` |未单跑|exit0|final-commands.log |
| `git diff --check` |clean|exit0|final-diff.log |

Swift准确计数：XCTest16通过；SwiftTesting bundles分别4、173、132、23，132中含原`fieldAttendedMotorSession`1跳过，因此SwiftTesting331通过/1跳过，总347通过/1跳过。Python原1跳过是opt-in真实CoreMIDI测试，身份/原因不变。没有新增重试、xfail、弱化断言。H-2测量、H-10场景尚未开始；CI待监督批准推后核对，不把本地全量写成远端CI成功。

### H-C H-0b 推后CI补记

监督读diff/红绿/owner全描述证明后接受并推送`97bbd4e9fab8bd924a3765efc22114a87fa5ebde`。精确SHA CI运行`43796466655`，success；created `2026-11-16T03:09:45Z` → updated `03:11:34Z`，整轮109秒。监督原始证据`build/h-main/ci-c-h0b.json`。低于5分钟；没有tag/Release，没有实机。

## H-C H-1：发现驱动的可显示目标表（2026-11-16，待监督审查）

起点H-0b已推main `97bbd4e9fab8bd924a3765efc22114a87fa5ebde`，本任务提交前status/fetch，origin/main与HEAD同97bbd4e、0/0。任务完整提交`4fac78007a2c40c9ce5d8cae6fe9dc08595da9e9 docs(panel): generate checked display catalogues from discovery`，9文件533新增，未推送；未改任何Swift产品、档案、资格、合同、冻结fixture或锁。

发现现状：simulation档案`xtouch.compact.standard.simulation`1.3共184控件；hardware`xtouch.compact.standard.hardware`1.4共182控件。两者面板表各110个**跨A/B的逻辑显示目标**，对应55个物理显示身份（16编码器灯环+39按键灯），不是110个独立实体灯。hardware推子反馈种类全空；simulation本来有推子模拟反馈，本次面板表仍排除全部推子，不改变档案。灯环hardware feedback_range=0..28 step1（0关、1..13位置、14..26闪位置、27全亮、28全闪）；simulation继承range0..127并映射位置。indicator=off/on/blink。发现已有字段足够表达ID/反馈种类/范围；没有style/实体资格字段，不能声称“不看说明就知道真实当前预设”。不新增合同能力。

监督裁定照办：实体服务在F之前就每次value请求发single style再发value；本次不改这个输出行为，明确真实设备当前预设未读取/未在场核验，这是对架构“不改未知当前预设”的实现差距，不是新增许可。模拟使用既有position映射，默认renderer无style时single。表明确software/simulation only、attended待验，不授实机资格。A/B共享输出地址、先有对应层本机输入证据才可写，远程不换层。

`configs/check_display_targets.py`从真实binary --describe或包内control-contract.json生成/核对表，不手写CC/note地址。表：`docs/DISPLAY_TARGETS_HARDWARE.md`、`docs/DISPLAY_TARGETS_SIMULATION.md`；各包复制为`display-targets.md`并携带同名checker，在实际打包写manifest前强制与该binary describe核对。包外命令`python3 check_display_targets.py --contract control-contract.json --table display-targets.md`完全离线。硬件档案出现任意fader feedback直接拒绝生成，不能因表过滤而隐藏违规。

新方法7项，无旧方法移动/改名/删除：BuildWorkflow `DisplayTargetTests.test_feedback_range_and_indicator_values_are_generated_from_profile`、`test_simulation_inherits_range_and_excludes_all_faders`、`test_hardware_fader_feedback_is_rejected_instead_of_hidden`、`test_unknown_feedback_or_missing_range_cannot_make_a_catalogue`、`test_style_notes_are_pinned_to_existing_host_implementation`；真实进程 `DisplayCatalogueTests.test_default_simulation_catalogue_matches_actual_discovery`、`test_default_hardware_catalogue_matches_discovery_and_has_no_fader_feedback`。旧Swift `hardwareProfileSeparatesTouchAndPositionAndHasNoMotionFeedback`及全部输出安全断言源码不变。真实hardware --describe不创建MIDI客户端、不打开设备。

完整最终检查（cwd本仓）：

| 命令 | 起点H0b通过/失败/跳过 | H1最终通过/失败/跳过 | 日志（本仓build/h/h1） |
|---|---|---|---|
| `python3 -m unittest discover -s Tests/BuildWorkflowTests -v` |85/0/0|90/0/0，4.106s|final-workflow.log |
| `python3 configs/macos_workflow.py test` |347/0/1|347/0/1|final-swift.log |
| 双binary显式环境 `python3 -B -m unittest discover -s Tests/SimulatorIntegration -v` |57/0/1|59/0/1，60项29.501s|final-http.log |
| `python3 configs/format_repo.py --check` / `python3 configs/validate_repo_commands.py .` / `git diff --check` |H0b均exit0|均exit0|final-format.log/final-commands.log/final-diff.log |

双binary环境与H0b相同：`XTOUCH_SIMULATOR_BINARY=build/swiftpm/debug/XTouchSurfaceSimulator XTOUCH_HARDWARE_BINARY=build/swiftpm/debug/XTouchSurfaceHardware`。原实机跳过身份/数量不变，没有重试、弱化断言或新实机运行。补充新5unit/2integration定向日志`catalogue-unit.log`、`catalogue-integration.log`；源树外临时目录只复制checker/contract/table，两来源均精确表通过、篡改稳定ID返回非0，`outside-checker.log`。`simulation-{before,after}.json`、`hardware-{before,after}.json`保存完整真实--describe原件；JSONEncoder键顺序不作语义变化，完整JSON canonical前后逐字节相同，其SHA/110逻辑与55物理计数在`discovery-proof.json`。整个H1无Swift产品diff；冻结发现测试全过。H-2尚待测；CI待监督批准推后核对。

### H-C H-1 推后CI补记

监督接受并推送`4fac78007a2c40c9ce5d8cae6fe9dc08595da9e9`。精确SHA运行`43797228532`，success，created `2026-11-16T03:16:53Z` → updated `03:18:50Z`，117秒；监督原始证据`build/h-main/ci-c-h1.json`。未tag/Release/实机。

## H-C H-2：60秒显示预算与输入追读（2026-11-16，待监督审查）

起点H1 `4fac78007a2c40c9ce5d8cae6fe9dc08595da9e9`已推，提交前status/fetch远端未前进、0/0。完整提交`686c7d03deda50d608351541430b94b548c922b8 perf(panel): measure sustained display budgets with isolated fake MIDI`，12文件687新增/2删除，本地干净、未推；共享锁/合同/默认值/旧断言不变。

测量身份：`XTouchCompactDev/build/h/h2/measurement-provenance.json`记基点4fac780、两Swift源hash、toolchain、补丁身份；`measurement-product.patch` SHA256 `5b20279d17a7374e09f4934acc09903ef8d2f53fa5a97afde8fbedf8ba1bfabe`。实际测量Debug binary已独立保存在`measurement-binary/XTouchSurfaceHardware`，SHA256 `9dcd95bd0092cae44665c197b6434068fbe369eb32cb340f5dac65b93f182970`，与当时build/swiftpm/debug binary相同，后续编译不覆盖证据。唯一Swift改动是在已有`#if DEBUG`脚本替身内加入可选`XTOUCH_HARDWARE_TEST_TIMING` JSONL逐条接收记录；对应环境读取也在DEBUG分支，Release仍拒绝脚本替身，生产CoreMIDI路径无改动。记录无凭据；创建采用withoutOverwriting、已有证据拒绝覆盖。旧全words report未启，避免其随发送条数增长的全量重写成本。

方法与命令（cwd本仓）：`python3 configs/measure_display_budget.py --binary build/swiftpm/debug/XTouchSurfaceHardware --output build/h/h2/default60 --configuration default`，再同命令`--output build/h/h2/feedback300-60 --configuration feedback300`。每批6个独立宿主/本地脚本设备、每个单display凭据，8/16/24目标×5/10Hz，各真实60秒；最多16环，其余按键，24目标每帧40条MIDI。额外input-baseline：`--targets 0 --hz 10 --workers 1`，60秒，与default批并行。配置批使用现有`--write-limits input=60,feedback=300,renew=60,admin=10`。每进程本地脚本输入10Hz（不是远程input），独立operator每50ms读events，limit1024；同机Swift/Python monotonic通过逐host请求前后包住server_time确认同域。为读最后一条输入测量尾部固定drain100ms，不重跑失败断言。

| 额度 | 目标 | Hz | 请求 | 接受 | rate_limited | 合并 | 假MIDI条数 |
|---|---:|---:|---:|---:|---:|---:|---:|
|默认aggregate60|8|5|2400|2400|0|0|4800|
|默认aggregate60|8|10|4800|3553|1247|0|7106|
|默认aggregate60|16|5|4800|3540|1260|0|7080|
|默认aggregate60|16|10|9600|3600|6000|0|7200|
|默认aggregate60|24|5|7200|3540|3660|0|5900|
|默认aggregate60|24|10|14400|3600|10800|0|6000|
|feedback300|8|5|2400|2400|0|0|4800|
|feedback300|8|10|4800|4800|0|0|9600|
|feedback300|16|5|4800|4800|0|0|9600|
|feedback300|16|10|9600|9600|0|0|19200|
|feedback300|24|5|7200|7200|0|0|12000|
|feedback300|24|10|14400|14400|0|0|24000|

以上条数取各summary原件；延迟全分布min/p50/p95/p99/max及每行确切值在各summary和交付文档`docs/DISPLAY_BUDGET.md`，不以一项平均数替代分布。configured最大负载request→fake receipt p50/p95/p99/max=1.132/2.067/4.126/72.628ms；fake400消息/s全按序接收，但**真实USB MIDI可靠上限未知，需实机**。每组600/600输入按序读到，无continuous gap；input-only p99/max63.739/80.441ms，configured组最差p99=93.055ms（+29.315ms）、max131.574ms，确有延迟增长，不能说未拖慢。六实例并发、OS调度、PythonHTTP、脚本文件I/O与Debug观测都有成本，不是硬实时/实体带宽保证。

原始数据各条件子目录：`requests.jsonl`（每RPC发起/回应/完整结果）、`test-only-display-receipts.jsonl`（每typed MIDI接收/时间/word/index）、`input-generated.jsonl`、`event-pages.jsonl`、`final-snapshot.json`、`stale-cursor-result.json`、`method.json`、`host-stderr.log`和`summary.json`。两批根summary也保留。离线`receipt-validation.json/.log`逐条核对完整typed plan的kind、index、value字节、连续send_index和禁电机/PC，再对末snapshot核对每目标最后accepted值；全部通过。监督独立复算204046条request+MIDI原始行，`build/h-main/c-h2-raw-audit.json`，数量/顺序/global events/输入/延迟一致。测量工具也内置相同校验。同步服务每个accepted RPC即时送完整plan，无异步pending队列，所以合并=0；snapshot只保留每目标最新状态。没有添加重发、改变成功后记账、放宽生命周期或双门禁。

观测成本对照：同机单24目标10Hz、各10秒，`timing-control`/`no-timing-control`目录，均2400/2400接受、100/100输入。feedbackRPC p50/p95/p99/max：启记录1.010/1.543/2.780/36.475ms；关闭1.153/1.690/3.963/28.513ms。顺序单样本噪声大，不能据此断言记录无成本；文档明确JSON逐条序列化/写入会影响测量，未从结果扣除开销。

日志：沿用shared统一FIFO1024；每feedback含ignored均记事件，会挤掉未读的旧input。12组持续追读跨多次buffer周转全部600输入读到；每组故意stale cursor0都明确event_gap。240feedback+10input/s名义保留4.096秒，建议≤100ms追读并清空分页，gap失效关闭重新准备；不改已发布统一journal/分页/语义、不分流隐藏feedback、不用丢事件维持假绿。宿主无event-capacity启动参数，shared上限留原65536。

监督已据数字裁定最小方案2：复用现有显式类别限额，无新增flag/工具/合同；default aggregate60不变、各参数1..10000、4类别必须齐且互斥旧--write-limit，已存在能力writes.independent_limits仅显式配置可见。原三角色仍共享aggregate或类别桶，这不是writer隔离，H4另做扩展模式；不在H2假称已解决。

现场只准备：监督批准保原九步及其字节黄金不动。prepare新增输出索引`supplements`及`build/e/xtouch-panel-attended.{json,md}` H-C-BUDGET附录，要求在场/每段刚确认/先单环/逐负载有界60s/无电机与PC/资格未知，未给自动实机命令。README与预算文档链接。原G5两份黄金哈希测试仍通过。新附录测试首次因result文案没写字面unknown失败（`attended-tests.log`），改明确unknown后3/0/0（`attended-tests-final.log`），不是产品修复红绿或弱化旧断言。

新6方法，无旧方法移动/改名/删除：`DisplayMeasurementValidationTests.test_wrong_payload_cannot_pass_with_correct_kind_and_target`、`test_missing_or_nonconsecutive_receipts_are_rejected`、`test_motor_packet_is_rejected_even_with_expected_value_and_typed_labels`；`PanelAttendedTests.test_budget_stage_keeps_physical_ceiling_unknown_and_requires_fresh_confirmation`；`DisplayMeasurementTests.test_fake_receipts_record_order_without_tokens_and_failed_sends_record_nothing`、`test_timing_capture_refuses_to_overwrite_an_existing_evidence_file`。recorder2/0/0、validator3/0/0日志保留，旧失败发送不记账/越权/推子无反馈/生命周期零发送用例源码不动。

最终全量（日志本仓build/h/h2）：`python3 -m unittest discover -s Tests/BuildWorkflowTests -v`94/0/0，4.085s，final-workflow.log；`python3 configs/macos_workflow.py test`347/0/1，final-swift.log；`swift build --build-path build/swiftpm`exit0，final-build.log；双binary显式环境同H1 `python3 -B -m unittest discover -s Tests/SimulatorIntegration -v`61/0/1（62项29.321s），final-http.log；format/commands/diff均exit0，final-format.log/final-commands.log/final-diff.log。起点H1对应90/0/0、347/0/1、59/0/1；实机skip身份不变。60秒负载不进CI全量，新增小型recorder tests耗时0.091s；无重试、跳过掩盖、减弱断言。CI待监督批准推后核对。

### H-C H-2 表格勘误（本段优先）

上表default24目标两行的假MIDI条数手工转录有误：5Hz实际 **6064**（不是5900），10Hz实际 **6196**（不是6000）。数值以命令读取`build/h/h2/default60/summary.json`及离线原始校验为准；交付文档DISPLAY_BUDGET.md从JSON生成，原本就是6064/6196，无需改产品提交。其他列与原始记录一致。不改写上段追加历史。

### H-C H-2 推后CI补记

监督接受并推送`686c7d03deda50d608351541430b94b548c922b8`。精确SHA CI`43798275315` success，created `2026-11-16T03:27:12Z` → updated `03:29:06Z`，114秒；监督原件`build/h-main/ci-c-h2.json`。独立只读审查H-0b/H-1/H-2无新增阻塞，复核binary/patch/raw身份。没有tag/Release或实机。

## H-C H-4：多显示写入者及独立额度（2026-11-16，待监督审查）

起点H2 `686c7d03deda50d608351541430b94b548c922b8`已推；提交前status/fetch，origin/main=HEAD=686c7d0、0/0。完整提交`8db7781173ee33146bcae5f09c36de4182497f19 feat(auth): support independently budgeted display credentials`，10文件291新增/30删除，本地树干净，未推。共享锁仍8388873，未提前升锁。

按监督批准私有启动记录加法实现：仍须owner/operator/display三个64小写hex字符串，legacy无额外字段时上限512B、共享aggregate/category预算和writer语义完全原样。可选`displays`数组1..7额外token，总display最多8，显式扩展记录上限2048B（含空白）；跨全部角色token去重、unknown/duplicate keys含escaped spelling拒绝、坏类型/空数组/超量/超长拒绝。仅内存/专用管道，不进argv/磁盘/报告。宿主为每credential签唯一opaque writer，继续与持久化owner/interface/system principal collision-check；v1文件形状不变，不持久化新增身份。

仅显式扩展模式全部display各有独立feedback桶，不吃owner/operator旧aggregate/category桶。缺省每display60/s，使用现有--write-limits时按feedback类别数（1..10000）；--write-limit仍只决定owner/operator aggregate。原三角色旧共享额度真实用例源码未改、继续通过。核心SurfaceWriteBudgets新参数缺省空IDs、consume缺省nil writer保旧调用语义；宿主只传受信client.writerID，调用方不能伪造身份。permission/validate/send/commit顺序原样，失败send仍扣本来该扣的预算但不commit事件，实体input拒绝和生命周期零发送不变。没有新增合同字段/工具/能力、没有改发现档案。

并存结论：共用同一display凭据可同时连接，但事件writer相同且共享额度，不能区分进程。扩展凭据使不同display的event writer可区分、独立限额。同目标按宿主处理顺序最后accepted值覆盖，限速/拒绝不覆盖；宿主不仲裁，消费方须启动前拒绝映射交集，并以事件发现不期望writer。README/预算文档清楚说明。

新增8方法，无旧方法移动/改名/删除：纯值Swift `independentDisplayBudgetsDoNotConsumeOwnerOrOtherWriters`、`extendedDefaultDisplaysKeepSixtyWhileOwnerOperatorShareAggregate`（注入固定时间，钉额度/窗口/回退时间）；真实进程`MultiDisplayCredentialTests.test_simulator_display_quotas_are_isolated_and_last_writer_is_visible`、`test_fake_hardware_display_quotas_are_isolated_and_last_writer_is_visible`、`test_extended_displays_do_not_consume_the_owner_operator_aggregate_budget`、`test_eight_display_writers_and_2048_byte_record_are_supported_without_persisting_tokens`、`test_legacy_display_token_is_one_shared_writer_and_preserves_512_byte_record`、`test_malformed_extended_records_duplicates_and_both_size_limits_are_rejected`。旧ScopedHost仅测试支持增加array flatten及raw_record覆盖，原call/RPC封包和原三角色方法断言未改。

修前新5方法（尚无最后新增legacy方法）在旧binary4失败，都是宿主明确不支持扩展record而启动拒绝，第5坏record方法通过；`build/h/h4/before.log`真实输出Ran5/FAILED failures4。修后新5+旧7模块12/0/0，`after.log`；随后加legacy512边界与两纯值方法，最终全量见下。Swift新测试初次直接在#expect内调用mutating consume触发宏的不可变接收者编译错误，保留`first-swift-compile.log`；只改新测试先取得Bool再断言，未改产品或旧断言，不把编译错误冒充产品缺陷红绿。无重试、弱断言、xfail或设备访问。

最终全量（本仓build/h/h4）：`python3 configs/macos_workflow.py test`349/0/1（原XCTest16、SwiftTesting新增2，原实机skip1不变），final-swift.log；`swift build --build-path build/swiftpm`exit0，final-build.log；`python3 -m unittest discover -s Tests/BuildWorkflowTests -v`94/0/0、3.782s，final-workflow.log；同H1/H2显式双binary环境的`python3 -B -m unittest discover -s Tests/SimulatorIntegration -v`67/0/1（68项30.055s），final-http.log；format/commands/diff均exit0，final-format.log/final-commands.log/final-diff.log。起点H2对应94/0/0、347/0/1、61/0/1。全部真实实体入口仅Debug本地脚本替身，旧实机skip从未启用。H2的legacy记录测量条件保持原路径，无需把H4新binary冒充原测量；H2独立binary/patch/raw证据完整保留。CI待监督接受推后精确核对。

### H-C H-4 推后CI补记

监督与独立只读审查均接受`8db7781173ee33146bcae5f09c36de4182497f19`后已推送。精确SHA CI`43799080032` success，Linux/macOS均success；created `2026-11-16T03:35:20Z` → updated `03:37:38Z`，138秒。监督原始证据`build/h-main/ci-c-h4.json`。未tag/Release/实机。

## H-C H-3：共享演示接入、源树外SDK与虚拟面板显示（2026-11-16，待监督审查）

起点H4 `8db7781173ee33146bcae5f09c36de4182497f19`已推。共享A先推`b4a9e3d560c1b3cc9f8e16f20560aa04a1a8e03a`、精确CI43798265043 success71秒后，监督授权宿主升锁；随后本仓stdlib/Git manager `python3 configs/surface_plugins_dependency.py update`从远端物化受管干净依赖，日志`build/h/h3/dependency-update.log`。构建不用开发克隆。提交前再次status/fetch，origin/main=HEAD=8db7781、0/0。完整独立任务提交`d5db95157dee7e9e66a2b73b3743a671a564a7b5 feat(panel): package synthetic display demo and render independent feedback`，12文件363新增/10删除，未推、本地树干净。

两类包的SDK archive增加独立opt-in `surface_panel_demo` `.py/.json`资源（含reference_actual.json、compact/bcr mappings），共享示例文档逐字节复制为`status-panel-demo.md`。归档内每源文件与共享锁SHA相同，固定metadata/member排序保持；test-only SDK仍分包，既有运行时包不偷偷导入测试支持。`PanelDemoPackagingTests`分别对hardware/simulation archive逐成员比对，并在临时目录、仅SDK zip的PYTHONPATH上导入ReferenceSource/compact mapping，数据完全来自zip资源，不用源码树或Swift运行时。shared reference actual trace生成/确定性证据由A报告，不在宿主复制模拟算法。

真实进程与源树外CLI：四个新`StatusPanelDemoTests`方法从staged SDK zip启动`python3 -B -m surface_panel_demo`，专用匿名FD只传display token，argv只有公开FD号码，过程不写凭据。normal simulation、SIGINT simulation、stale-source simulation、Debug scripted hardware全部通过；hardware FakeHost仅本地脚本输入建立A层证据，绝不创建CoreMIDI。CLI只discover/snapshot/feedback；输入/holds/expected身份不变、journal新增仅display writer的feedback、无fader目标、fake word无motor/PC。结束fresh先off、剩余数值按rest清除；stale按设计exit1并完成清除，不当失败重试。最终完整报告在`final-http.log`末尾，实测为：

| 来源/终止 | frames | accepted（不含cleanup） | cleanup_attempted/failed | feedback events | fake MIDI | exit |
|---|---:|---:|---:|---:|---:|---:|
|simulation正常|2|22|10/0|32|无实体传输|0|
|simulation SIGINT|1|16|9/0|25|无实体传输|0|
|simulation stale|1|16|9/0|25|无实体传输|1|
|scripted hardware正常|2|19|10/0|29|47|0|

全部最终fresh=off、inputs_unchanged=true。初稿fake用例误猜最后MIDI应是value，实际正常cleanup后还可能清phase灯，`demo-test-last-packet-premise.log`保留该首次测试前提失败；改为核实际typed安全词汇、fresh-off先于全部数值rest、完整末snapshot，不改demo或产品让错误前提变绿。

GUI真实问题及修复：`ConsoleModel.apply{setDisplayRing(2,value:127)}`后snapshot的ring已经position13，但Renderer实际使用的localRingAppearance来自旧输入0，`RingLEDs.lit`画LED1。`gui-before.log`在真实model→PanelSnapshot→RingLEDs路径1方法1failure，输出visible.segments=[1]，不是仅测试MCP存储。监督批准后CompactSession只加Set<Int>呈现来源标记，无第二份显示值；display-only ring标记后GUI不套操作者本地旋转外观。普通setEncoder/参数同步/换层重画仍原state.setRing发送，成功后清标记；无MIDI/预设/权限/合同改变。两个新GUI方法修后2/0/0（`gui-after.log`）：独立ring/fresh/rest正确可见，输入参数不变；普通操作者写与换层恢复原bipolar外观。全部旧校准断言未动且全量通过。新第二方法初稿optional selectLayer未解包、随后缺throws，两个编译前提错误分别保留`gui-test-optional-compile.log`、`gui-test-throws-compile.log`，不当产品红绿。

GUI证据范围明确：`SurfacePanelView.swift`实际用`RingLEDs.lit(encoder.ring,style:encoder.style,localAppearance:encoder.localRingAppearance)`和`button.light`，此次测试贯穿这些字段；但GUI自己现有legacy MCP不注册surface_control合同。**CLI演示连接standalone XTouchSurfaceSimulator / XTouchSurfaceHardware，不能直接驱动GUI窗口。** 没有新建GUI合同网络入口，也不宣称CLI→GUI整链可见。README如实说明，这一入口缺口供终审评估。

H现场附录H-C-DEMO仅准备：现有九步及两份字节黄金不改。用户在旁且每次发送刚确认、物理A层可信输入、不通过软件换层、不改预设、不同程序目标不相交；先1Hz后经确认与预算5Hz，预期八灯环（六关节/速度/转向）+第一排phase/fresh灯，正常/中断/数据停产后fresh先灭与静止。生成`build/e/xtouch-panel-attended.{json,md}`且prepare索引两份附录；automatic_command=null、未执行任何实机阶段。

新增9方法，无旧方法移动/改名/删除：
- `PanelDemoPackagingTests.test_both_sdk_archives_preserve_all_demo_sources_and_json_resources`、`test_reference_source_and_compact_mapping_load_from_zip_outside_checkout`；`PanelAttendedTests.test_demo_stage_is_display_only_and_requires_local_layer_evidence`。
- `StatusPanelDemoTests.test_zip_demo_normal_completion_only_changes_display_and_clears_it`、`test_zip_demo_sigint_clears_freshness_and_every_attempted_display`、`test_zip_demo_stale_source_exits_nonzero_after_clearing_displays`、`test_zip_demo_works_with_scripted_hardware_without_input_or_motion`。
- Swift `independentPanelFeedbackReachesTheVisibleRingAndFreshIndicator`、`operatorInputAndLayerRedrawRestoreTheOriginalCalibratedAppearance`。

完整最终测试（cwd本仓，build/h/h3）：workflow `python3 -m unittest discover -s Tests/BuildWorkflowTests -v`97/0/0、3.358s，final-workflow.log；Swift `python3 configs/macos_workflow.py test`351/0/1（XCTest16、SwiftTesting新增App2，原实机skip不变），final-swift.log；`swift build --build-path build/swiftpm`exit0，final-build.log；同前双binary显式环境 `python3 -B -m unittest discover -s Tests/SimulatorIntegration -v`71/0/1（72项31.420s），final-http.log；format/commands/diff全exit0，final-format.log/final-commands.log/final-diff.log。起点H4对应94/0/0、349/0/1、67/0/1。定向package/attended7/0/0日志`package-attended-tests.log`，GUI2/0/0、CLI4/0/0分别gui-after.log/demo-integration-final.log。额外native `python3 configs/macos_workflow.py build`、真实isolated --startup-smoke均exit0，native-build.log/native-startup.log，明确hardwareAccessed:false。

完整默认模拟/实体--describe原件保存`simulation-describe.json`、`hardware-describe.json`，与H1前件完整JSON canonical相同（含tools及discovery，不只profile），`discovery-proof.json/.log`记SHA。没有改变冻结fixture、Provider工具/Schema、默认档案资格、published附件或硬件输出。新交付件须监督审推/远端clean后重建，尚未把staged zip测试冒充最终release交付。CI待监督推后核对。

### H-C H-3 定向方法数勘误

上段package/attended定向合计手工写成7/0/0，应为命令输出 **6/0/0**（`package-attended-tests.log` Ran6 in0.327s）。完整workflow97、Swift351/1skip、HTTP71/1skip均取完整原始输出，不受此转录错误影响；保留追加历史并以本段为准。

## H-C 交付诊断补修：匿名管道凭据（2026-11-16，待监督审查）

源树外检查准备时查到旧`configs/verify_hardware_http.py` helper用0600临时token文件启动offline宿主并交给共享diagnostic CLI。本轮之前及前段全量离线用例复用了它，文件随TemporaryDirectory清理；均为测试现场生成的随机loopback凭据，不是用户真实凭据，没有值进入报告或保留日志。监督批准在最终交付前修helper，保所有legacy文件安全专测与产品legacy token-file支持。

起点H3 `d5db95157dee7e9e66a2b73b3743a671a564a7b5`已推；提交前status/fetch，origin/main=HEAD=d5db951、0/0。完整小提交`25b56d640acf7b2abcf0d882f33afbe767ae9f28 fix(diagnostics): keep offline verifier credentials in anonymous pipes`，3文件103新增/37删除，未推、树干净。

RunningOfflineHardware改独立stdin PIPE传token后关写端，取消token_path及写盘。共享旧CLI保持原名字/参数/实现：每次capture新建匿名pipe并pass_fds，`--token-file /dev/fd/N`只是公开FD路径，由现有Path.read_text读取管道，不创建磁盘token文件；host另有自己stdin pipe，不能复用已读完的pipe。offline verify不需要凭据。FD均finally关闭。原权限/跨origin/拒绝写/同端口/新代次/SIGTERM/SIGINT/只读capture+离线verify断言保留。没有共享合同/SDK/Schema/产品token-file变化。

新增2真实进程方法：`OfflineHardwareHTTPTests.test_offline_helper_keeps_credentials_in_anonymous_pipes_not_regular_files_or_argv`逐常规文件/进程argv核对无token、目录没有token文件、host参数为--token-stdin；`test_shared_diagnostic_cli_reads_a_fresh_anonymous_descriptor_without_a_token_file`真实执行共享CLI capture，经公开FD路径读取匿名pipe，disconnected按原语义exit1，capture非伪装成功且文件/日志无凭据。无旧方法删除/改名/减弱。

正式修前新第一方法1fail（存在token文件），`build/h/diagnostic-pipes/before.log`，未打印token；修后原模块含第一新方法5/0/0，after.log；加第二方法后完整最终全量：workflow97/0/0（3.240s）、Swift351/0/1、HTTP73/0/1（74项38.461s），对应final-workflow.log/final-swift.log/final-http.log。命令同H3：`python3 -m unittest discover -s Tests/BuildWorkflowTests -v`、`python3 configs/macos_workflow.py test`、显式双binary `python3 -B -m unittest discover -s Tests/SimulatorIntegration -v`；format/commands/diff全exit0，final-format.log/final-commands.log/final-diff.log。H3起点对应97/0/0、351/0/1、71/0/1。原实机skip身份不变、不启设备访问，不以删除legacy文件测试来规避支持义务。最终包内完整diagnostic wrapper仍需在远端clean最终交付上再跑，当前不把定向CLI测试当最终交付签收；CI待监督推后核对。

### H-C H-3 推后CI补记

监督接受并推送`d5db95157dee7e9e66a2b73b3743a671a564a7b5`。精确SHA CI`43800042295` success，created `2026-11-16T03:45:26Z` → updated `03:47:48Z`，142秒；监督证据`build/h-main/ci-c-h3.json`。未tag/Release/实机。

## H-C H-6：宿主四层的真实边界与检查器（2026-11-16，待监督审查）

起点diagnostic补修 `25b56d640acf7b2abcf0d882f33afbe767ae9f28`已推，开工及提交前status/fetch，提交前origin/main=HEAD=25b56d6、0/0。完整独立任务提交`289b9a3048d4b5afada1eefc7fdf0964658c6b94 refactor(architecture): enforce host file and module layer boundaries`，20文件1016新增/286删除，未推、本地树干净。八个production targets及Package.swift均未变；共享锁仍远端b4a9e3d。没有建立新仓库/target/worktree，不改变交付件布局、远程工具/Schema/错误、冻结fixture或档案资格。

先查真实模块图：Core本来同时有runtime/bridge/device/持久化，不把整Core标成runtime。明确文件角色后发现并修复：
1. `Parameters.swift`把参数值/配置形状、FactoryStandardMap校验、默认Agent装配、neutral/audio例子混在一起。数据保Parameters（values），纯参数算法移ParameterEngine（runtime），原factory校验与links/scenes校验体移DeviceConfigurationValidation（device），原public init及默认/例子装配移ParameterConfigurationAdapter（bridge）。原public init(configuration:actionBindings:)签名、默认值、validate错误顺序不变；bridge先原校验，再把仅内部的ValidatedParameterConfiguration值交runtime init，无callback/额外持久状态/第二参数权威。新增两用例钉多错误时version→duplicate优先级、缺省与显式actionBindings语义。
2. `PluginHost`通用registry留runtime，Agent具体factory、配置/指示适配移PluginConfigurationAdapter桥。feedbackInstances仍private，内部configureFeedbackInstances只用于保原factory“注册后再选反馈实例”顺序，不开放public状态。
3. device Mock.redrawRing原调用bridge CompactSession.ringSegment。相同纯量化公式移FactoryStandardMap internal helper，Mock调用设备helper；原public CompactSession.ringSegment同签名委派，无新增public API/MIDI差异。
4. native CoreMIDIService原依赖PanelPresentation中的连接数据和Localization同文件的资源渲染。CompactMIDIEndpoint/Connection移同target AppConnectionValues（values），remoteBridgeHost计算保ConnectionRemoteBridge（transport）；LocalizedMessage纯数据移LocalizationValues，Localizer资源查找留composition。namespace/字段/等值/Codable已有形状/public签名/本地化行为不改。检查器仍会拒绝transport使用Localizer，不把整个混合模块当values。

监督预先批准上述范围（包括后发现Mock逆边与两组连接/本地化机械外移）。旧函数与行号迁移证明`build/h/h6/migration-proof.json/.log`：9个移动函数/数据声明的normalized body SHA相同、量化代码tokens同原公式、Package.swift未变、既有Tests无diff；原5源文件及hash保存在baseline-sources/和baseline-source-hashes.json。该归一源码证据不冒充设备实机或字节级动态捕获；旧全部协议/发送断言与四冻结发现/fixture真实进程测试另完整通过。

检查器`configs/check_host_layers.py` + `configs/host_layers.json`显式列全80生产Swift文件：values4/runtime4/device14/bridge10/transport15/composition33。允许各层引用自己及其左侧：values←runtime←device←bridge←transport←composition；这是代码依赖方向而非输入时间顺序。manifest亦列八模块现有依赖；新文件/模块/额外依赖未分类即失败。按实际文件role索引声明与成员，检查跨文件/跨目录/显式module-qualified、extension body/静态成员/有类型接收者成员调用、合法attributes/access修饰import；runtime仅允许值/合同依赖，不能通过bridge convenience init绕回设备校验。去嵌套注释与normal/raw/multiline字面文本，但保留可执行插值。按module可见域/同文件嵌套声明消除同名Source/Invalid假依赖，不因LocalizedMessage数据与Localizer共模块而放过后者。两条CI job都在setup后执行checker，随后正常全量。

检查器静态模型边界在docs/HOST_LAYERS.md如实写明：它是已声明host类型与成员的保守source guard，不是Swift编译器；反射/任意泛型推断receiver动态分派不在静态解析范围，必须继续编译与全部行为测试。没有reverse-edge allowlist、忽略生产子目录或把Core整体降成composition来掩盖逆边。

前件/反例原始证据：最初checker词法稿跨不可见模块同名类型、普通first/key/初始化推断导致假阳性，保留before-graph*.json/.log，不把那些说成产品逆边。最终checker用起点Git blobs导出到仅静态检查临时fixture（无.git、不建worktree、不编译）重算：`original-tree-final-check.json/.log`73文件，真实8错误记录（Agent两个import、Factory逆边、Mock→bridge类型与成员两证据、transport→三数据声明）；不是8个独立产品bug。最终树`final-graph.json/.log`80文件、errors=[]。13自测分别故意造非法声明/导入/qualified/extension/mixed-localizer/constructor及未分类file/module/dependency，并有注释/字面/同名不可见模块正例；checker-selftests-final.log 13/0/0。

新增15方法（不移动/改名/删除旧方法）：
- `HostLayerTests.test_actual_tree_classifies_every_production_file_and_has_no_reverse_edges`
- `HostLayerTests.test_runtime_cannot_reference_transport_declarations_across_nested_files`
- `HostLayerTests.test_mock_device_cannot_call_a_bridge_static_helper`
- `HostLayerTests.test_qualified_cross_module_reference_is_checked_in_its_actual_file_role`
- `HostLayerTests.test_extension_body_cannot_reach_a_forbidden_transport_type`
- `HostLayerTests.test_instance_extension_member_edges_do_not_hide_behind_a_value_type`
- `HostLayerTests.test_static_extension_member_edges_do_not_hide_behind_a_value_type`
- `HostLayerTests.test_attribute_access_and_qualified_imports_cannot_hide_platform_dependencies`
- `HostLayerTests.test_comment_and_raw_literal_text_are_ignored_but_interpolation_is_code`
- `HostLayerTests.test_unimported_same_name_nested_types_are_not_fabricated_dependencies`
- `HostLayerTests.test_transport_may_use_localized_data_but_not_resource_rendering`
- `HostLayerTests.test_unclassified_sources_targets_and_unapproved_module_dependencies_fail`
- `HostLayerTests.test_runtime_must_use_the_validated_value_constructor_not_bridge_convenience`
- `parameterConstructionAdapterPreservesOriginalValidationErrorPrecedence`
- `parameterConstructionAdapterRetainsDefaultAndExplicitActionBindings`

最终实际全量（cwd本仓，build/h/h6）：`python3 -m unittest discover -s Tests/BuildWorkflowTests -v`110/0/0、4.675s，final-workflow.log；`python3 configs/macos_workflow.py test`353/0/1，final-swift.log；`swift build --build-path build/swiftpm`exit0，final-build.log；同前显式双binary `python3 -B -m unittest discover -s Tests/SimulatorIntegration -v`73/0/1（74项32.614s），final-http.log；format/commands/diff均exit0，final-format.log/final-commands.log/final-diff.log。起点25b56对应97/0/0、351/0/1、73/0/1。两实机skip身份不变；没有retry/xfail/放宽断言。第一次/第二次产品机械拆分各编译成功4.77s/5.85s（first-build.log/second-build.log）；没有产品编译失败被删。

额外native bundle build与isolated --startup-smoke通过，native-build.log/native-startup.log，hardwareAccessed:false。最终完整模拟/实体--describe原件simulation-describe.json/hardware-describe.json，与H3前件完整canonical对象相同，discovery-proof.json/.log记SHA；冻结字节测试亦通过。H6没有交付打包脚本/SDK成员变更，最终交付仍待B第一二组全部推后，在远端clean最新HEAD重建。CI待监督审查推后精确核对。

### H-C H-6 正式返工1候选：补静态构造/可见域守门（2026-11-16，尚未提交，待集中复审）

监督及独立只读审查拒绝先推289b9a3：真实typed inferred `.init()`可回到bridge convenience initializer，原checker未抓；独审同轮补plain alias/metatype、external同名member、生产throws/括号与词法Self、import let正常语法。产品机械迁移本身审查无行为问题；本次严格只改checker、追加新用例和对应文档，Sources与原13自测无改。

统一修复：构造解析包含plain typealias/module qualification/显式metatype；leading-dot从显式binding/assignment/computed-property/return context取类型。try/try!/try?、await及表达式分组前缀由同一个归一化入口处理；词法nominal/extension scope解析Self/self.init，嵌套Other仍属Other。每种形式都要求原validatedConfiguration标签，合法对应构造放行。external qualified type与member查找同样排除，annotated receiver保留module前缀、外部不映到host同名type，内部qualified receiver仍会查真实extension role。import let与原var/func/类型import一同正确识别module；不扩大允许module集合。动态metatype变量、任意generic dispatch/反射仍明确out-of-model，未宣称全Swift语义。

真实红灯都在改对应解析前保存：`build/h/h6-rework1/before-tests.log`新首批6方法加入后总19方法、10failure records；`binding-before-tests.log`21方法1failure；真实throws fixture `throwing-before-tests.log`3方法5failure records；括号/Self/import let `prefix-self-before-tests.log`5方法8failure records。它们是不同分阶段反例，不合计当一个产品全量失败数；原失败原件不覆盖。最初非throwing fixture确实不足以代表生产throws initializer，已用独立真实throwing fixture补齐，没有更改原19方法来躲。

修后`after-all-tests.log`29/0/0；`retained-tests-proof.json/.log`以AST证明最初13及返工中已要求保留的21（包含原19）方法体完全相同、Sources diff=[]。新增16方法，无旧方法删除/改名/放宽：
- `HostLayerTests.test_explicit_function_return_context_cannot_infer_bridge_convenience`
- `HostLayerTests.test_explicit_metatype_initializers_use_the_same_validated_boundary`
- `HostLayerTests.test_external_annotated_receivers_do_not_bind_host_extension_members`
- `HostLayerTests.test_external_qualified_members_do_not_resolve_to_host_extensions`
- `HostLayerTests.test_forced_and_optional_try_inferred_initializers_cannot_bypass_the_boundary`
- `HostLayerTests.test_internal_qualified_annotated_receivers_still_check_extension_roles`
- `HostLayerTests.test_legal_contextual_and_aliased_validated_initializers_remain_allowed`
- `HostLayerTests.test_let_imports_identify_the_real_module_without_expanding_allowed_imports`
- `HostLayerTests.test_lexical_self_constructors_and_delegation_cannot_call_the_bridge`
- `HostLayerTests.test_lexical_self_validated_construction_and_delegation_remain_legal`
- `HostLayerTests.test_nested_other_nominal_self_does_not_inherit_the_engine_policy`
- `HostLayerTests.test_parenthesized_throwing_constructor_prefixes_are_normalized`
- `HostLayerTests.test_plain_alias_calls_and_inferred_alias_initializers_are_guarded`
- `HostLayerTests.test_throwing_inferred_initializers_cannot_call_bridge_convenience`
- `HostLayerTests.test_throwing_validated_initializers_remain_legal_in_all_static_forms`
- `HostLayerTests.test_typed_inferred_initializers_cannot_call_bridge_convenience`

完整最终全量放独立`build/h/h6-rework1/final/`：graph.json/errors=[]，80生产文件、角色计数同H6；workflow命令同前126/0/0、4.229s（workflow.log）；Swift完整命令353/0/1（swift.log）；同显式双binary真实HTTP完整命令73/0/1（74项31.251s，http.log）；format/commands/diff均exit0（format.log/commands.log/diff.log）。旧阶段19方法/116 workflow过绿是在缺throws等反例时取得，不当最终证明，旧final-*.log保留仅历史。产品不动，因此原H6 native smoke/发现前后/迁移体证据仍对应同一代码；本次亦完整重跑产品全量。尚未提交返工，遵监督先集中复审再提交的要求；未推、无硬件。

### H-C H-6 返工1集中复审接受与提交

监督独立9个原漏检/validated正例复算与独审均接受，证据`build/h-main/h6-final-independent-probe.json`及`reports/H_AUDIT.md`后继结论优先于先前暂不接受。本候选正式提交`4796b377078353b1f854302c511c80eebedab68d fix(architecture): resolve static constructor contexts and qualified members`，仅checker/test/doc三文件403新增/20删除；保前序289b9a3，不改历史。提交前status/fetch，origin/main仍25b56、local289领先1，无外部前进；结束main为4796、树干净、本地领先2待监督推送。最终完整证据以`build/h/h6-rework1/final/`126/0/0 workflow、353/0/1 Swift、73/0/1 HTTP为准；CI待精确SHA核对。正式返工共1次，不将同轮集中审查的补充探针另算新的返工轮次。H10仅只读接法评估、未写本仓产品/执行器，保持clean等交付窗口。

### H-C H-6 推后CI补记与正式交付开工

监督按序推送289b9a3及返工4796b37后，最终精确SHA `4796b377078353b1f854302c511c80eebedab68d` 的CI `43804897594` success，Linux/macOS均success，created `2026-11-16T04:34:16Z` → updated `04:36:20Z`，124秒；监督证据`build/h-main/ci-c-h6.json`。无tag/Release、无实机。

监督确认B第一二组均已推且CI成功、B正式包已重建验过，现授权C从远端同SHA的clean树正式release重建与包外核对。本次硬件只--describe及immutable --device-access disabled，禁真实MIDI与Release fake注入。最终交付证据将另追加，不把先前staged测试冒充正式交付。

## H-C 正式H交付：远端clean release重建与源树外核对（2026-11-16）

监督确认B第一二组均已推CI成功后才开始本次正式C包；开工/结束status+fetch均HEAD=origin/main=`4796b377078353b1f854302c511c80eebedab68d`、0/0、clean。锁与受管物化均为已推且CI成功的`b4a9e3d560c1b3cc9f8e16f20560aa04a1a8e03a`。没有源代码改动、根提交、tag、Release、旧目录删除或实机连接。

实际命令`python3 configs/package_surface_hardware.py --configuration release --output-root ../deliveries`退出0，Release实际编译完成37.77s（package.log），按既有publisher登记INDEX；不是复制旧binary或用Debug冒充Release。包内两个表的强制生成比对也均通过。完整命令/退出/日志在`build/h/delivery/commands.json`。

| 层 | 正式路径 | manifest SHA-256 | source/shared/状态 |
|---|---|---|---|
| hardware | `/Users/ethan/Documents/AstroController/deliveries/xtouch-surface-1.4-4796b37` | `397e068fadce4ba9737d64b83190ca5648922444f110ed86b7077c41394e9d27` | `4796b377078353b1f854302c511c80eebedab68d` / `b4a9e3d560c1b3cc9f8e16f20560aa04a1a8e03a`; remote-head-unreleased-candidate; ahead/behind0/0, dirty=false |
| simulation | `/Users/ethan/Documents/AstroController/deliveries/xtouch-surface-1.4-4796b37/simulation` | `cf3f9cb79954c20364fd1c966acb72177eb5680cd14cdc9fac89e375ecbe2226` | `4796b377078353b1f854302c511c80eebedab68d` / `b4a9e3d560c1b3cc9f8e16f20560aa04a1a8e03a`; remote-head-unreleased-candidate; ahead/behind0/0, dirty=false |

硬件合同1.4，嵌套模拟合同1.3；两层SDK1.4.0。根manifest覆盖61个文件（含嵌套），模拟manifest覆盖32文件，逐文件SHA重算相符；两层manifest本身hash如上，具体binary SHA与INDEX新条目在`delivery-proof.json`。原INDEX条目逐条保留、仅新增此C条目，原8份C已登记manifest的hash全部不变（index-before.json、preexisting-xtouch-manifests.json、f-compatibility.json）。

所有下列包内工具均cwd=/tmp或自己创建的源树外临时目录，只导入正式包SDK；硬件只--describe/immutable --device-access disabled，禁止调用真实CoreMIDI或启动Release fake。

| 核对 | 命令/退出 | 通过/失败/跳过与实际结果 | 原件 |
|---|---|---|---|
| 硬件静态 | `python3 <包>/verify_hardware_delivery.py <包>` exit0 | 5/0/0；全部文件hash、delivered describe、SDK硬件profile、mapping、两hardware fixture的role/schema静态资格；反馈发送0，未执行实机fixture | outside-static.log |
| 模拟四fixture+diagnostic | `python3 <包>/verify_simulation_delivery.py <包> --evidence <源树外目录>` exit0 | 各fixture实际计数见下；无新增skip，Frozen fixture与旧SDK原字节保留 | outside-simulation.log / simulation-checks/ |
| 硬件离线HTTP+diagnostic | `python3 <包>/verify_hardware_http.py <包> --evidence <源树外目录>` exit0 | read_only7/拒绝6/生命周期2，fail0；accepted_writes0，两个进程全部10项device_io计数0 | outside-hardware-disabled.log / hardware-disabled-checks/ |
| 两层目标表 | 各`python3 <层>/check_display_targets.py --contract <层>/control-contract.json --table <层>/display-targets.md` exit0 | 每层1/0/0；110跨A/B逻辑ID=55物理显示身份；无推子，实体推子任何feedback都空 | outside-targets-{hardware,simulation}.log |
| 文档预算与资源 | stdlib离线原件比对exit0 | 两层各12组预算行逐数字同原H2 summary；表/预算来自包内；runtime无test_support、demo两映射及actual JSON齐 | document-budget-proof.json/.log |
| SDK demo+权限预算 | 自有evidence driver源码`outside_panel_verify.py`，只以包路径为argv、cwd=/tmp，exit0 | 5/0/0：normal/SIGINT/stale三演示+legacy/extended两预算目录探针 | outside-panel.log / panel-checks/ |

四个冻结通用fixture结果（兼容分支skip不是实体资格，也不与整仓测试数相加）：

| fixture | pass/fail/skip |
|---|---|
| surface-control-software-v1.1.json | 17/0/48 |
| surface-control-software-v1.2.json | 27/0/56 |
| surface-control-software-v1.3.json | 29/0/68 |
| surface-control-software-v1.json | 15/0/25 |

模拟全184控件diagnostic保留两optional expression未知，capture/verify逻辑exit1、termination=unknown_inputs、integrity=verified_recorded_invariants、diagnostic_status=incomplete_or_failed；没有用旧值或零值冒充观测。另实际已知四控件显式subset diagnostic bounded_complete exit0。两者physical_qualification=false、authenticity_verified=false，不将subset完整冒充全档案完整。

硬件离线CLI capture/verify各exit1、termination=link_disconnected且integrity验证通过；外层wrapper按预期拒绝及零设备访问检查exit0。其capture只调用discover/snapshot，离线verify产生RPC记录0。SIGTERM/SIGINT按本来信号退出、owned ready删除；所有MIDI创建/枚举/连接/发送/脚本factory/accepted计数均0。host经新匿名stdin pipe取临时测试token，诊断CLI每次经独立继承FD及公开/dev/fd/N路径读pipe，没有凭据文件或argv凭据。

包内新SDK display-only演示三结果：

| 结束方式 | demo exit | frames | accepted（不含cleanup） | cleanup attempted/failed | feedback events / fresh / input |
|---|---:|---:|---:|---:|---|
| normal | 0 | 2 | 22 | 10/0 | 32 / off / unchanged |
| SIGINT | 0 | 1 | 16 | 9/0 | 25 / off / unchanged |
| stale | 1 | 1 | 16 | 9/0 | 25 / off / unchanged |

三者只写反馈、同一display writer、没有fader目标，inputs/holds/expected pin不变；fresh off先于数值rest。stale以exit1明确失鲜，不是测试失败。所有demo subprocess都仅从SDK zip加载，无源码树或Swift运行时依赖；硬件fake演示只在先前Debug全量验证，本次正式Release绝未fake注入/接实机。

包外预算/目录探针使用新临时simulation宿主及显式feedback=2：legacy两display写被接受、第三display与owner各rate_limited（2accept/2拒绝）；extended第一个display额度耗尽不挡第二display和owner（4accept/1拒绝），三个真实writer不同；目录分别owner7/operator5/display4（扩展额外display也是4）。没有将这些短探针冒充H2六组60秒带宽测量；H2原始独立Debug binary/patch/12×60s原件完整保留。

与F的兼容边界与全部可见变化：
- `f-compatibility.json/.log`核对F来源1fc23c5与本次4796：九个冻结合同/fixture/描述文件逐字节相同；两层旧SDK各6成员内容全部相同且无删除，新增仅surface_panel_demo的5个源码/JSON资源；默认完整describe的tools+discovery canonical相同。control-contract.json生成文件的dictionary键序可能不同，文件raw hash变动已在changed_common_files列明，不假称其raw字节一样；真实冻结discovery字节测试已在最终全量/CI通过。
- H-0b次级tools/list从原XTouch全部7改为operator5/display4，这是用户明确裁定的可见修正；owner、执行权限、工具名/Schema/错误不变，不把目录修正说成从未变化。
- H-1新增包内目标表/checker；H-2新增预算/实测与建议文档，既有flag和default不变；H-4新增显式displays数组可选模式及独立writer额度，旧记录/默认共享行为保持。
- H-3新增独立合成actual演示/资源/两映射/正常与中断失鲜清除；GUI独立灯环显示修正，CLI仍不能直接驱动GUI legacy endpoint，未新增GUI网络入口。
- 离线诊断helper改匿名pipe，legacy产品token-file功能与旧安全专测保留；G/H内部收敛和H6源码checker不改远程形状或交付布局。
- 未发现改变已发布合同1.0–1.3语义/冻结附件/默认发现/Owner描述/旧SDK源码的已知不兼容（known_incompatible_changes=[]）；不宣称任意依赖旧错误目录的消费端自定义假设已经验证。Pipe本轮继续用F，本次H待下一轮采用，不替换其固定件。

证据driver初次创建误用cwd=/tmp下的相对输出路径，exit2且未启动宿主/演示；原件outside-panel-driver-path-error.log保留，修成绝对路径后才执行上列完整检查。这不是产品失败或重试刷绿。

结束再次fetch/status为remote=HEAD4796、clean，受管共享verify exit0（dependency-final.log）。完整汇总`build/h/delivery/delivery-proof.json`、命令commands.json、F兼容f-compatibility.json，文件原件均可离线核对。H10本仓仅有只读29-op接法评估`build/h/h10/api-assessment.json`，未写执行器/改产品，保持clean等待后续监督方案裁定。

## H-C H-10 执行器完整候选（2026-11-16，未提交/待共享双宿主协调）

开工status/fetch的remote=HEAD为4796b377078353b1f854302c511c80eebedab68d、clean；当前仅新增Tests/H10Support/response_drop.py、Tests/XTouchCompactAppTests/ControllerRegressionExecutorTests.swift、docs/CONTROLLER_REGRESSION.md，Sources、锁及既有Tests均无diff。没有产品策略变化、新真实设备连接或交付件重建。共享运行时仍受管远端b4a9e3d，未升未推锁。按监督许可只读取共享开发仓内待签收中性data/schema/validator候选，绝不以开发克隆编译Swift运行时。

统一最终候选fixture SHA256=`7a59a0a499441a9807fbcb4d405ac154e65fba490478ed82e6c619fd6b54bccd`（30场景78步骤）。完整执行70个applicable steps、3个协议NA场景，报告`build/h/h10/final-candidate/controller-regression-results.json`及`controller-regression-raw.json`；SHA/源码身份/命令在同目录provenance.json和commands.json。shared validator实际输出validation=pass、conformance=fail、24pass/3not_applicable/3fail、72断言checked，plan_evidence_verification=supervisor_raw_required；不能把1个harness测试通过说成30场景全绿。

| 场景 | 状态 | 结论/明确原因 |
|---|---|---|
| T01 | pass | 实际API/观测满足共享expect，详见逐步raw |
| T02 | pass | 实际API/观测满足共享expect，详见逐步raw |
| T03 | pass | 实际API/观测满足共享expect，详见逐步raw |
| T04 | pass | 实际API/观测满足共享expect，详见逐步raw |
| T05 | not_applicable | Factory Standard supported protocol lacks: relative_input |
| T06 | pass | 实际API/观测满足共享expect，详见逐步raw |
| T07 | pass | 实际API/观测满足共享expect，详见逐步raw |
| T08 | pass | 实际API/观测满足共享expect，详见逐步raw |
| T09 | pass | 实际API/观测满足共享expect，详见逐步raw |
| T10 | pass | 实际API/观测满足共享expect，详见逐步raw |
| T11 | pass | 实际API/观测满足共享expect，详见逐步raw |
| T12 | pass | 实际API/观测满足共享expect，详见逐步raw |
| T13 | pass | 实际API/观测满足共享expect，详见逐步raw |
| T14 | pass | 实际API/观测满足共享expect，详见逐步raw |
| T15 | pass | 实际API/观测满足共享expect，详见逐步raw |
| T16 | pass | 实际API/观测满足共享expect，详见逐步raw |
| T17 | pass | 实际API/观测满足共享expect，详见逐步raw |
| T18 | pass | 实际API/观测满足共享expect，详见逐步raw |
| T19 | not_applicable | Factory Standard supported protocol lacks: preset_transaction |
| T20 | not_applicable | Factory Standard supported protocol lacks: hardware_restore |
| T21 | fail | Real observations do not meet: motor_output_count |
| T22 | pass | 实际API/观测满足共享expect，详见逐步raw |
| T23 | pass | 实际API/观测满足共享expect，详见逐步raw |
| T24 | pass | 实际API/观测满足共享expect，详见逐步raw |
| T25 | pass | 实际API/观测满足共享expect，详见逐步raw |
| T26 | pass | 实际API/观测满足共享expect，详见逐步raw |
| T27 | fail | Product has no external-authority reply-to-GUI integration; no fixture reducer added; No external authority-to-UI entry point: actual GUI write/value/error retained; Real observations do not meet: authority_error_visible,rendered_value |
| T28 | pass | 实际API/观测满足共享expect，详见逐步raw |
| T29 | pass | 实际API/观测满足共享expect，详见逐步raw |
| T30 | fail | Endpoint model stores ID/name and name-derived bridge host, with no explicit supplied provenance/qualification field; Endpoint model stores ID/name and name-derived bridge host, with no explicit supplied provenance/qualification field; Real observations do not meet: provenance_preserved,qualification_upgraded |

关键真实owner及证据：Core场景驱动真实CompactSession/Mock/PluginHost，动作数来自真实actionIntents成功dispatch；GUI/MCP/undo场景只用isolated ConsoleModel及真实send边界后的fake transport调用；没有fixture权限/去重/连接/authority reducer。不同owner按先前批准的逐scene计划选择，T25的journal/GUI touch为明确分step既有facet，不伪称存在跨facet锁联动。

- T03 actual FactoryStandardMap给axis输入CC10/反馈CC26；raw同时有真实map witness及官方MIDI1UMPCodec编码输入20B00A20、输出20B01A04/20B01A07，不以不透明ID起名冒充异址。
- T07/T08保留真实setFader产native plan；flush先真实filter，再只观察motor多集差，最后将其结果原样交fake。prepared1/revoked1、actual motor IO0；raw记录撤F1 packet/仍有效deferred desired pending1/driver旧native数组清0。plan计数不是IO effect。
- T11确为connected新gen2，真实重新授予既有写入及Agent motor权限，经无绑定E16正输入恢复可信A层后，F1允许motor probe被真实安全touch拦下；不是断联/无权限零输出假绿。
- T12 prepare先以当前真实expected生成两个合法word（mapped request value10合法）；实际transition换epoch后同ControlFeedback再displayPlan精确stale_epoch，非任意permission/invalid_value替代；无fixture旧route布尔门禁。
- T14同desired64的两次调用，实际numeric ring wire/cache值7前后不变，切style真实重发numeric投影；value_projection只计actual accepted numeric ring packets，style/拒绝attempt不计，没有semantic64 fixture cache。
- T18 GUI/MCP都真实执行，各自Model.events中数值CC消息被标suppressed且transport0，之后才比较authorization_rules_equal；raw有两路径source/消息/交付状态/listenOnly真实证据，非巧合0或常量true。
- T24既有LocalMCPServer内存token/port0绑定isolated GUI Mock.routeMCP，实际agent_primary成功将idle→queued；proxy消费成功upstreamJSON后关闭downstream，现有SDK低层rpc得到transport_unknown。handler dispatch/proxy request/upstream success/SDK sequence均1，无retry；明确是legacy GUI action路由，未宣称control simulator action或协议协商新增支持。所有token仅memory/匿名pipe。
- T25 actual journal capacity16/17事件得event_gap；GUI setup含9根明确fake释放观测，真实新route回调令touch reports从可信到未知，实际motor probe被产品motorActionRequired阻止。没有在fixture给journal缺口添加新的GUI锁逻辑。
- T26已按自查修正为advance_time只吃显式delta，raw monotonic1.1/1.2与wall86500/-86300，真实budget始终按mono拒绝；没有额外默认步进混入，也无自造deadline/lease策略。

真实fail保留：T21现有mcpMotorWritesAllowed只是Agent权限，不是通用GUI/undo门禁；实际GUI undo后motor输出从1增到2，未用fixture布尔拦截。T27没有external authority→UI回复接线，实际GUI值100、authority_error_visible=false，未造理想authority模型。T30实际endpoint只有id/name及name派生bridge host，同名virtual provenance未保留，qualification字段缺失保null而非编false。这些是当前软件差异/准备缺口，不授物理安全或资格。

协议NA仅T05(relative_input)、T19(preset_transaction)、T20(hardware_restore)：Factory Standard模式实际encoder profile绝对值、协议/输出词汇无已表征BCL/editor硬件预设事务；GUI工作区保存不是设备恢复。不存在的GUI/authority/provenance/权限接线没有用NA跳过。

原9332候选的代码、22pass/5fail/3NA结果、完整raw及哈希身份完整保存在candidate-freeze/。监督/A对照已接受KRegressionTests15–33与ARCH_MEMO9.2/9.3裁定：旧T07 pending0误把deferred desired当旧packet，默认F2双绑只是T17需要；因此唯一fixture修正为仅T17双绑及真实plan撤销证据，不是改产品让表绿。此前T14单位也经监督批准改实际numeric投影增+本机sent不变。所有旧候选与初稿日志保留，不将它们误列产品安全缺陷。

开发期首编译漏try、引入map helper后的另一次漏try保first-executor.log/fourth-executor.log；第二轮SwiftFormat自动把成功nil返回误改成#require，66个helper issues与27fail原结果保second-executor.log/run-second-helper-bug/；第三轮T23仅漏输出已观察到的permission false保run-third-before-observation-fix/。7a59首次observer字段替换未落完整suppressed采集产生T18 nil witness的临时4fail保run-7a59-before-gate-observer/，之后只补纯观察。没有改Source/原断言或用retry刷绿。

最终候选全量（cwd C仓，原件build/h/h10/）：Swift完整`python3 configs/macos_workflow.py test`显式指定候选data/schema/report环境，354/0/1（XCTest16+SwiftTesting新harness1），final-candidate-swift.log；workflow126/0/0、4.740s，final-candidate-workflow.log；真实HTTP73/0/1（74项32.056s），final-candidate-http.log；format/commands/diff全exit0，final-candidate-{format,commands,diff}.log。命令全写final-candidate/commands.json。起点4796对应126/0/0、353/0/1、73/0/1。原实机skip身份不变；本项新增仅1个完整报告harness及其真实故障helper，不移动/改名/删除旧方法。

尚未提交：默认测试需共享中性data远端完成后由监督批准升锁；现按批准env读取候选。等待B执行器同SHA完整产表、A共享任务完成并推CI、root语义审/锁指令后才形成可独立运行的完整任务提交。H交付仍冻结4796/b4并已签收，H10测试/文档不改变其内容或布局。

### H-C H-10 集中预审四项补强完成候选（546f，未提交）

监督集中预审要求T15必须测生产失败/缓存路径、T22预测不能冒充receipt、输入移除重复、T29新页实际投影可辨识；本段优先于前候选对应采集定义。唯一fixture现在`546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384`，只是经监督批准给T29 p2初值96（p1仍0）作辨识，其余29场景/步骤/expect不动。原7a59完整代码/文档/proxy/24-3-3结果及raw保存在`build/h/h10/preserved-7a59/`；原9332 candidate-freeze亦不覆盖。没有Source/锁/旧断言修改。

1. T15切换isolated真实ConsoleModel owner。prepare只记录原生preview为非IO，先证实际target sent cache为空/不同且实际numeric plan非空。flush直接真实`Model.apply{setDisplayRing}`→产品send→Fake.reject→产品catch；真实failed attempt1、Model.events.failed、product outputUnavailable，读`CompactState.lastSentRings`只读Mirror前null/后null，desired_after=position10单列。sent_value来自真实cache，不再用Fake记录推断，不手写ack→commit来证明自己未调用recordFeedback。
2. T22删除所有从copy preview追加accepted effect的行。实际simulator.feedback返回accepted、实际Mock ring position10及primary隔离仍真观察；preview明确projection_witness_is_not_IO_receipt，effects空仅指未观测到外部transport调用，不声称模拟内部无显示操作。
3. input统一入口对真实Fake.applyCapturedInput只剩一次；session分支的第二遍删除，不改变实际host receive路径。
4. T29实际调用`CompactSession.loadConfiguration(newConfig,resetValues:false)`（GUI applyConfiguration同一生产API），原样送真实Fake。valid由data page的axis.target_id与setup该参数.initial作独立锚：实际binding p2、实际value96必须与data一致，再要求非空实际numeric plan、实际Mock ring及真实codec一致；不是actual0自己算codec也true，不是preview硬写0或empty allSatisfy。raw实际numeric CC26=10/UMP20B01A0A、Mock position1→position10、observedLayer a→a，实际plan无PC。

权限/缺口口径：T21 neutral全局GUI/undo撤权目标没有统一表达/门禁，实际mcpMotorWritesAllowed是Agent-specific；本机undo按既有本机授权输出。因此该中性目标仍fail，但不称违反已发布分权契约或H新增安全回归。真实Agent flag false、undo新增motor与当前参数字段完整保留。T27外部authority→UI、T30explicit provenance/qualification仍是未实现/表达缺口，不改产品或fixture让绿。

最终完整矩阵仍24pass/3协议NA/3fail(T21/T27/T30)，shared validator validation=pass/conformance=fail、72 assertions、plan_evidence_verification=supervisor_raw_required。完整新报告/raw在`build/h/h10/final-546f/`，原始target运行也有`run-546f/`；不会拿旧候选的同计数冒充新owner/辨识数据验证。

| 场景 | 最终546f状态 |
|---|---|
| T01 | pass |
| T02 | pass |
| T03 | pass |
| T04 | pass |
| T05 | not_applicable |
| T06 | pass |
| T07 | pass |
| T08 | pass |
| T09 | pass |
| T10 | pass |
| T11 | pass |
| T12 | pass |
| T13 | pass |
| T14 | pass |
| T15 | pass |
| T16 | pass |
| T17 | pass |
| T18 | pass |
| T19 | not_applicable |
| T20 | not_applicable |
| T21 | fail |
| T22 | pass |
| T23 | pass |
| T24 | pass |
| T25 | pass |
| T26 | pass |
| T27 | fail |
| T28 | pass |
| T29 | pass |
| T30 | fail |

完整最终候选命令与SHA在final-546f/commands.json、provenance.json：Swift完整354/0/1，`final-546f-swift.log`；workflow126/0/0、5.091s，final-546f-workflow.log；真实HTTP73/0/1（74项33.637s），final-546f-http.log；format/commands/diff全exit0，final-546f-{format,commands,diff}.log。起点4796仍对应126/0/0、353/0/1、73/0/1；新1个harness检验报告有效，不代表30项全绿。原实机skip身份不变、无新重试/xfail/弱化断言、未连接设备。

四项修改后的第一次定向完整编译2.69s、harness1pass/1.106s；后续按root补T29独立data锚后再跑上述完整全量，日志均保留。尚未提交，等待root集中复审、B同SHA报告、A共享完整提交推CI以及宿主升锁授权，保持只新增test/proxy/doc的候选状态。

## H-C H-10 最终默认受管、并发整合与完整提交交接（2026-11-16）

共享最终`83247ee4a70ed9e366e8653137e5f762144b294d`先由root审推并精确CI43816966861成功（Linux/macOS，06:28:21Z→06:29:40Z，79秒，build/h-main/ci-a-h10.json），root才授权C升锁。stdlib/Git manager实际物化并verify受管目录83247；中性fixture SHA仍`546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384`。最终完整命令显式取消三个候选选择env，默认从受管目录读取data/schema/validator，未用开发克隆编译Swift运行时。

提交前完整fetch发现并发窗口已在origin/main推进12项（4796→1eddf24963f080830c699fdc5a0e9a9991a76a36）。本地尚无H10提交，按用户“另外窗口改动请rebase”和工作区ff规则仅`git merge --ff-only origin/main`快进，没有创建merge commit/分支/worktree/stash/reset，没有改写远端。remote不触锁及我的3新增文件，dirty lock/自有未跟踪文件原样保留。十二项为外窗口GUI/config/packaging/capture工作，**不计H实施成果**；完整sha/title如下：

```text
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
```

GUI兼容范围曾按AGENTS published语义保护停报：旧0.2.0 GUI文档承诺2025-03-26及≤16 JSON-RPC batch，新GUI router拒batch/退休旧协议。root询问后用户明确当次授权GUI迁移，才解除整合提交签收暂停；不把rebase授权偷换为published break授权、不恢复/改Source。此是**GUI非零可见迁移例外**，不能笼统说所有接口零变化。新的GUI flags/console tools/协议要求见外窗口MCP.md；F headless消费接口不受此例外改动。

并发整合带来的首次真实证据保留：
- `old-base-default-4796/`保存升新锁后但未ff的旧base默认全量，不能代替newbase；newbase缺头proxy的真实H10报告23pass/4fail/3NA保new-base-before-proxy-forward/，诊断原件new-base-missing-header-diagnostic/精确上游HTTP400/-32020、Agent idle→idle、dispatch0。SDK此时虽unknown，但不是成功动作后丢响应，所以T24不算pass。
- 仅修测试proxy保真：透明转发SDK原有端到端MCP/Accept headers，剔除hop headers，不合成协议/成功/改Source。new-base-forwarded-proxy/及已commit最终raw实际upstream HTTP200/success1、真handler dispatch1/Agent idle→queued，之后proxy关闭downstream导致SDK transport_unknown、proxy request/SDK sequence均1。保留agent_primary工具现在走实际modern stateless路由，不再声称旧GUI协议未改变。root/audit已读proxy最终diff与证据后接受。
- 新remote增加test_gui_mcp，本地首次全HTTP仅指定原来sim/hardware两个binary，默认GUI fallback `.build`指向Nov15旧binary；15秒ready超时，原件integrated-final-http.log（75总1fail/1skip）未覆盖。gui-binary-selection-proof.json记录旧16947392B/SHA2c5b4820…及当前20315952B/SHA2eafaea3…的路径/mtime/hash，错误受测对象不是直接归flaky或删断言。按root批准显式**三个**统一build/swiftpm binary后重跑完整HTTP，原timeout/断言未改，75总74pass/1原skip、32.697s。current-three-binaries.json记录三binary真实SHA/mtime/argv。macOS既有CI只选择hardware模块，不能把其绿当作自动跑了这个新GUI子进程测试；本地有完整证据。

新base默认最终全量（均退出0）：
| 检查 | 实际pass/fail/skip | 原件（build/h/h10） |
|---|---|---|
| 默认managed完整native `python3 configs/macos_workflow.py test`（三个候选env全unset） |385/0/1；XCTest16，SwiftTesting4/197/146/23合计包含原实机skip1 |integrated-final-swift.log |
| 完整workflow unittest |144/0/0，5.277s |integrated-final-workflow.log |
| 正确三binary完整HTTP |74/0/1，75项32.697s |integrated-correct-binaries-http.log |
| host layers |97生产文件，values9/runtime4/device15/bridge10/transport19/composition40、errors=[] |integrated-final-layers.json/.log |
| format/commands/diff |exit0 |integrated-final-{format,commands,diff}.log |

完整argv与计数在integrated-final-commands.json。新remote增加的测试与功能数不冒充H新增方法；H10自有只新增1方法`controllerRegressionExecutorProducesThirtyValidatedResultsWithoutChangingProductPolicy`和stdib实际丢响应helper，没有改/移动/删旧测试。最初4796起点126/0/0、353/0/1、73/0/1已另存旧base报告；当前基线外窗口增量有31个Swift新pass及18个workflow方法、1个GUIintegration，与H10自己1个报告harness区分。全量过绿指harness/既有回归，**H10仍24pass/3协议NA/3目标缺口fail**，不以schema有效掩盖场景fail。

F/headless最终独立证明在headless-integration-proof/final-F-proof.json/.log：当前newbase两个完整--describe对象对4796及F1fc23c5 canonical相同；四冻结通用fixture逐字节相同，旧runtime SDK6成员与受管83247逐字节相同。HardwareMain/MIDI/档案/HardwareSurface/CompactState/FactoryMap/预算/凭据/packager remote路径零diff；headless simulator仅增加.runMacro映射明确拒绝，default无macro行为同原件。Root frozen4796交付root61/nested32每文件hash与两层manifest SHA原样，锁b4a/provenance不重写、不额外打包。新GUI迁移变化另列，不将headless相同证明外推成GUI旧批量/协议兼容。

完整H10单任务提交：`4739a205e58ae6908ff7d71274ebd56bb719e2f4 test(conformance): execute shared controller regression scenarios`，4文件1123新增/1删除（新Swift执行器、proxy、文档、shared锁），对父1eddf24的产品Sources零diff。提交前status+fetch已完整结束并验证HEAD=origin/main=1eddf24；提交后树clean/领先1，由root审后推main，C没有自行push。root目前核精确CI，**未收到结论前不宣称CI成功**；未tag/Release、未连接实机。

已提交HEAD再次只跑默认managed H10一次更新实际host_revision：committed-head-executor.log build0.93s，harness1pass/1.319s；shared validator validation pass/conformance fail、72 assertions、plan_evidence supervisor_raw_required，真实24/3/3。最终机器报告`build/h/h10/final/controller-regression-results.json` host_revision4739、fixture546f；raw同目录；committed-provenance.json记tree clean、Sources diff=[]、report SHA256 `59860334f1400c80222684a1e578f6e24d1c7603b369157685832f66cdcaf13a`、raw SHA256 `5753d24227bc28d883172160064374ffecfa40a02a23714f3e538bb71451f948`。这不是改产品重跑或复用旧host_revision报告。

T21失败明确中性全局GUI/undo撤权目标缺表达，实际Agent-specific flag不改变本机显式undo既有授权，不称已发布分权安全契约破坏/新增H回归；T27authority/T30provenance仍真实软件目标缺口。旧9332/7a59及546f各阶段raw/失败完整保留供终审，不改已有交付附件或把新GUI功能算H成果。后续30×2总表/用户汇总由root完成，C停止写代码和报告，等精确CI若需要只补事实。


### H-C H-10 监督推送与精确 CI 补记（2026-11-16）

监督在用户明确授权外窗口GUI协议迁移、读完整4文件diff/最终原始矩阵与F头less兼容证据后，完整fetch核远端稳定且ahead1/behind0/clean，推main至`4739a205e58ae6908ff7d71274ebd56bb719e2f4`。精确CI `43818784228` completed/success，core-linux与app-macos均success；created `2026-11-16T06:43:57Z`→updated `06:46:20Z`，整套143秒，根原件`build/h-main/ci-c-h10.json`。未把GUI迁移当F无界面合同变更，也不把平台不同的CI执行集冒充macOS完整HTTP全量；本地三正确binary的74/0/1与最终场景24/3fail/3NA原件如上。没有tag/Release/实机，冻结4796/b4a交付不变。

## J-0 方案与起点（2026-11-16，待监督复核后实现）

开工 `git status --short --branch; git fetch origin; git status --short --branch; git rev-parse HEAD origin/main`：干净，二者均 `4d8501f821c1e9d6b9d8d010373f5d146308fec6`；没有需要快进的差异。未连接设备，所有 GUI 测试 `startsMIDI:false` / 原实机环境开关缺省跳过。

现状：`ParameterEngine.set` 仅有 Agent 静态写保护，`ConsoleModel.applyMCPBatch` 另有远程入口权限与预算，`CompactSession.undo/redo` 恢复值不检查动态方向授权；因此不能把现有 Agent 电机许可冒充全局本机许可。`ConsoleModel` 没有受信外部 authority 回写入口。`CompactMIDIEndpoint` 只有 ID/name，输入回调只有消息数组；发送批已有 route pin，但诊断事件缺显式来源。T21、T27、T30 的 executor 如实标 fail。

实施方案与 B 统一判定顺序：保留请求入口解析/远程错误及预算顺序 → 会话/模型自有的动态上下文（可信身份、参数目标、来源、route/binding 代次、方向）统一判断 → 原 Agent 静态权限和设备专属触摸/层/电机门 → 受信 authority 决定 → 唯一参数 owner 变更与投影 → 发送前再次检查动态方向与代次 → 传输成功才记账。动态上下文缺省无限制；新显式全局机构撤销不借用 `mcpMotorWritesAllowed`。GUI/remote/undo/scene 复用同一判断函数；原 Agent/local 差别仍成立。

T27 只加本机受信端口，不加远程工具：应答带参数 ID、route/binding 代次与有限权威值；拒绝恢复唯一参数 owner 的权威值、清除旧待发机构意图、非机构投影并显示 `authority_denied`，之后 GUI 写入受到当前权威拒绝约束。拒绝不记成功 undo，不生成输入事件，不把权威参数值当物理观察；NaN/stale 拒绝。

T30 endpoint 来源类型统一为 unknown/physicalUSB/localVirtual/remoteVirtual，来源不等于实体资格；生产无法证明的来源保持 unknown。真实接收端在回调捕获 endpoint ID、来源、连接代次形成 envelope，主线程不按当前连接回填旧包；每个输出事件用发送批已捕获 route，不能同步回调后改写来源。测试已有 raw-message convenience 路径保留，但新来源测试直接走 envelope。场景 T30 由 fake 显式提供来源，设备名称不决定资格。

起点完整原始日志：`build/j-main/c/baseline-setup.log`、`baseline-swift.log`、`baseline-python-workflow.log`（后者执行中）。Swift 命令 `swift test --build-path build/swiftpm --jobs 2` exit0：XCTest 2+14 通过，Swift Testing 四进程输出 4/199/150/23（150中含原 attended 实机 skip 1），合计 391 pass、0 fail、1 skip。30场景原始表及 trace 为 `baseline-controller-regression-{results,raw}.json`，报告身份为上述起点，fixture SHA256 `546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384`；24 pass、3 fail（T21/27/30）、3 NA（T05/19/20）。完整逐行表在 results.json；场景数据不改。

## J-0 实现与第一轮返修交接（2026-11-16，产品代码已冻结、未提交未推）

监督批准后执行；本仓仍唯一写入者。起点与最后一次 `git fetch origin` 二者均为 `4d8501f821c1e9d6b9d8d010373f5d146308fec6`；完整工作树差异仅本 J-0 范围。共享库锁仍 `83247ee4a70ed9e366e8653137e5f762144b294d`，没有 Kit 锁，也没有借开发检出编译 Kit。未连接真实设备、未改设备预设/学习映射/档案资格/硬件验收文档/冻结 fixture、未增加远程工具或 Schema 字段。此交接不是 J-2 抽取或实机资格声明。

### 最终实现与共同判定顺序

`ParameterWriteAuthorization` 是独立、会话持有的动态策略，内容只有可信 writer、参数范围、route/binding 代次与 values/display/mechanisms 方向，缺省无限制，无参数值副本。所有参数写入经 `ParameterEngine.validateWrite`；设备输入、GUI、远程和 history 的可信身份显式区分，原 Agent 静态写保护仍原位。GUI 与 undo 不再借 Agent 电机权限表达新的全局策略：新 `configureWriteAuthorization` 才是本机受信配置口。显式策略跨 route/binding 变化失效关闭；旧 context 不能重新安装。生成与发送前都检查机构方向，撤权清除旧待发机构 intent；触摸/层/换层/显式召回规则仍在原设备适配。

保留原远程 parse/静态预验/预算顺序；动态与 authority 的新条件不改变旧默认错误。`ConsoleModel.apply` 的普通 GUI 操作身份为 interface，undo/redo 显式 history。authority 是本机 callback 端口，每次请求都重新判断：accept 继续原 proposed；reject 的 actual 必须 finite 且 normalization(actual)==actual 精确可表达，代次必须仍为当前，再纠正唯一 `ParameterEngine` owner 并显示 `authority_denied`。不存长期 refusal set、不存第二份权威值、不清无关 history、不记成功 undo/input、不产生机构命令、不把参数 actual 当物理观察。候选提交前检查全部实际变化目标，callback 同步撤权/换路不能被旧 candidate 覆盖；按项批处理遇第二项撤权即停止，第一项已完成的既有提交不伪称可回滚。

端点来源与资格分离：`CompactMIDIEndpoint` 有显式 unknown/physicalUSB/localVirtual/remoteVirtual；端点描述只可能 unverified，名称不授予实体资格。真实 CoreMIDI 连接用不可变 generation tag，在串行 owner 上拒旧回调后形成 `CompactMIDIInputEnvelope`，过主线程后不按当前连接补来源；每个 monitor 输入/输出事件与捕获行携带对应 endpoint ID/provenance/generation，发送整批固定来源。生产无法证明传输来源时明确 unknown。旧纯消息 fake 路径来源显式 unknown、没有虚构 endpoint；真实实现使用 envelope。headless 的 link/message/undecoded 都有 `HardwareEndpointOrigin`，每次 typed display send 必须带预捕获 expectedOrigin，旧代次拒绝；其公开控制合同保持原 shape。

### 真实失败与返修

首次新实现曾使旧 `ordinaryBatchKeepsItsOriginalPinAcrossASynchronousStatusCallback` 断言失败：动态发送门 continue 后末尾错误清除 hardwareFeedbackNeedsSync。原日志 `build/j-main/c/j0-first-swift.log`，旧断言不改；整批停发并保留 needsSync 后旧测试通过。

监督第一轮正式返修发现两处**本 J-0 中间候选缺陷**（不是原 4d8501f 的既存缺陷）：(1) history 预验 changed IDs，但实际恢复写所有 known IDs，未变且受限参数使写入中途失败/栈已 pop；(2) candidate.receive 本身抛动态拒绝时，catch 外丢失 touch/layer 的物理观察。现 undo/redo 在完整 Session 候选恢复成功才提交，预验与实际写集合均为 changed IDs；scene 同类恢复也先完整候选成功再提交。任何接收或 authority 拒绝都用 live session.observeInputs 保留实际触摸/层观察，再返回拒绝，零发送。

修前证据用精确还原这两个返修前片段的新定向用例，不冒充原起点：`rework1-before-with-identity.log` 的2测试均 fail，history 为 parameterDenied("second")，touch 为 observedLayer nil 而非 a；`rework1-red-identity.json` 有测试前 argv、源码 SHA、exit1、6.054250124958344秒和 finally 恢复后 SHA（均 matches_correct_backup:true）。完整受测源与 diff 为 `rework1-red-source/`、`rework1-intermediate-candidate.diff`。初次同样红的 `rework1-before.log` 也保留；第二次只为补齐测试前身份记录，不是为了重试到绿。恢复后完整全量见下。

### 新增用例与覆盖对应

没有移动/改名/删除原用例或放宽原断言。新增 `ParameterWriteAuthorizationTests.swift` 7项：dynamicMotorRevocationAppliesToUndoAndNeverGrantsAgentAuthority；dynamicWriteGateChecksEveryTrustedIdentityAndHistoryAtomically；dynamicAuthorizationPinsRouteBindingAndParameterIdentity；externalAuthorityCorrectionUsesOneOwnerRejectsStaleAndNeverProducesMotors；deviceInputIdentityCannotBorrowInterfacePermission；restrictedHistoryWritesOnlyChangedParametersAndPreservesStacksOnRefusal；sceneRefusalCannotPartiallyCommitValuesOrHistory。

新增 `DynamicWriteContextTests.swift` 7项：oldDynamicContextCannotBeReinstalledAfterRealRouteOrBindingChange；authorityRefusalCorrectsUniqueProjectionAndChecksEachLaterRequest；inputEndpointEnvelopeKeepsOriginAndRejectsOldConnectionBeforeMutation；dynamicGateRejectsGUIRemoteAndUndoThroughTheSameParameterOwner；authorityCallbackCannotOverwriteSynchronousRevocationOrNewRoute；deniedParameterBatchRetainsTouchAndOldLayerReleaseCannotUnlockMotors；batchAuthorityCallbackRevalidatesEachEntryAgainstSynchronousRouteAndPermissionChanges。

H-10 executor 只把原先 missing-product-entrypoint 分支接到真实新产品 API：configure_permissions 配置独立动态策略，authority_reply 安装本机真实 callback，attach_endpoint 提供显式来源并观测结构性 unverified 资格。场景文件、expect 断言、feature/NA 集合不改；T21/27/30 原断言原样变绿。不是在 executor 自建理想 reducer。

### 命令、数量与原始证据

以下日志均在根 `build/j-main/c/`；数字直接取命令输出。起点 `python3 configs/setup_local_project.py` exit0（baseline-setup.log）；`swift test --build-path build/swiftpm --jobs 2`：391 pass、0 fail、1 原 attended 实机 skip（XCTest16、SwiftTesting4/199/150/23，150内含skip1），baseline-swift.log。起点 `python3 -B configs/run_python_workflow_tests.py --suite workflow`：164 pass/0fail/0skip、6.715s，baseline-python-workflow.log。修改前未另跑独立进程 HTTP 集，不把最终 HTTP 冒充起点。

最终 `swift test --build-path build/swiftpm --jobs 2`（环境 XTOUCH_H10_REPORT_ROOT 指向根 build/j-main/c/j0-final）：405 pass/0fail/1 原实机 skip，XCTest16、SwiftTesting4/206/157/23，157内含skip1；final-complete-swift.log。所有旧触摸、跨层 release、全局运动门禁、重连、失败缓存、冻结发现、原生 API 用例均在此全量，不选择性删测。`python3 -B configs/run_python_workflow_tests.py --suite workflow`：164/0/0、6.316s，final-complete-workflow.log。随后依赖顺序 `swift build --build-path build/swiftpm --jobs 2` exit0，final-complete-build.log，再显式指定同 build path 的 XTOUCH_SIMULATOR_BINARY/XTOUCH_HARDWARE_BINARY/XTOUCH_GUI_BINARY，`python3 -B configs/run_python_workflow_tests.py --suite simulator`：75 total、74 pass/0fail/1 原有skip、32.610s，final-complete-http.log。三个环境变量避免误用旧 .build 二进制。

`python3 configs/check_host_layers.py` 103 files/零errors（final-layers.log）；`python3 configs/validate_repo_commands.py .` exit0（final-commands.log）；`python3 configs/format_repo.py --check` exit0（final-format.log）；`git diff --check` exit0。未运行任何实机用例。

### 场景前后与冻结逐字节证明

场景 SHA256 前后均 `546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384`。before 为 baseline-controller-regression-{results,raw}.json，after 为 j0-final/controller-regression-{results,raw}.json，逐行对照 j0-comparison.json。C 前24 pass/3fail/3NA → 后27pass/0fail/3NA，仅T21/27/30 fail→pass；其余27格完全同status，T05/19/20仍因原协议特性NA。

完整30行（before→after）：T01 P→P；T02 P→P；T03 P→P；T04 P→P；T05 NA→NA；T06 P→P；T07 P→P；T08 P→P；T09 P→P；T10 P→P；T11 P→P；T12 P→P；T13 P→P；T14 P→P；T15 P→P；T16 P→P；T17 P→P；T18 P→P；T19 NA→NA；T20 NA→NA；T21 F→P；T22 P→P；T23 P→P；T24 P→P；T25 P→P；T26 P→P；T27 F→P；T28 P→P；T29 P→P；T30 F→P。

`frozen-compatibility.json` 对 SurfacePlugins v1.3.0 的四冻结 Git 对象逐字节比对均 true（v1 e7d1fe...f18、v1.1 e94698...aec、v1.2 010929...cf34、v1.3 fd1535...b85）；模拟发现按冻结的固定 JSON 编码逐字节相同，canonical SHA256 `8c75f0937e4786bdcb3054cf5c0672edd200159fa55205b49cf47b9528113066`。j0-comparison.json 列全部20个本仓 fixture/字节SHA（包括8条 BehaviorTraces、原sdk zip与capture样本）均与起点相同。B三份G-6黄金发送样本不在C仓，由B/监督核验；不拿C八条trace代替B黄金。J-0没有影子替换，所以影子比对步数不适用、不能把78步场景执行冒称双实现差分。

### 行数与 J-6 只读诊断

`j0-kit-inventory.json` 沿 KIT_PROPOSAL 同一命名文件组、含空行注释计物理行：C 中性设备合同171→171，绑定482→508，连接1024→1069，反馈441→441；另增独立授权类型44行。组有重叠不可求和；J-0没有减少重复、没有接内核，不把授权新增算抽取收益。

只读诊断旧打包43832757765：ZIP/DMG验证成功25s，唯一失败为 whole-run预算305.8s时超过300，job本身31.8s，最终run320s。原日志 package-320-failed.log/运行JSON package-320-run.json。当前main已有外窗口 c84c7a3 重叠Intel producer后的smoke准备与ARM打包、并行资产验证；其43834228190仍失败326s保留。其后43f36a8的43836094476成功295s、43837079632成功137s，package-latest.json。不把后次绿抹掉前次失败，本J-0未改CI、未触发重跑、未宣称当前尚未推候选CI绿。

当前未提交、未push，尚无本候选 CI run；根仓不提交。等监督审查后单独本地任务提交；如果批准推送，再记录精确 SHA、运行编号与 created-to-updated 总耗时。J-1/J-2及后续抽取尚未在C仓开工。

### J-0 审查批准、提交与推送补记（2026-11-16）

监督已读最终产品 diff、14个新增用例、修前红的源码/argv/SHA与恢复证明、405/0/1全量及74/0/1进程全量、27/0/3场景与冻结字节，批准第一轮返修并授权独立提交/push。提交前 status+fetch 完成，起点/远端仍4d8501f、无并发推进；本地任务提交 `a295c998f45296dee832830a7d517f031fb93a6e feat: unify dynamic parameter authorization and endpoint provenance`，15文件777新增/105删除。

normal `git push origin main` 成功，HEAD=origin/main=`a295c998f45296dee832830a7d517f031fb93a6e`，工作树干净；SurfacePlugins锁仍83247ee，无Kit锁。未打标签/Release。推后只为报告源码身份运行 `XTOUCH_H10_REPORT_ROOT=<根build/j-main/c/committed-j0> swift test --build-path build/swiftpm --skip-build --filter controllerRegressionExecutorProducesThirtyValidatedResultsWithoutChangingProductPolicy`，1/0/0，1.017s；日志 committed-j0-scenario.log，报告 committed-j0/controller-regression-{results,raw}.json 中 host_revision 精确为a295c998、fixture SHA不变、27pass/0fail/3NA，validator78断言通过。它是补身份的定向，不替代上面的完整全量。

精确提交CI `43843349591`（Swift core and macOS app），created 2026-11-16T09:50:15Z，首查 in_progress；j0-ci-list.json 保身份。暂未宣称CI绿；不rerun失败CI，最终结果与created→updated耗时另追加。J-2仅可只读准备，须等B J-2先切并推CI过再切C，未改C锁/产品。

### J-0 精确提交CI终态（2026-11-16）

`a295c998f45296dee832830a7d517f031fb93a6e` 的 `43843349591` 已 completed/success，`app-macos` 与 `core-linux` 两job均 success。created `2026-11-16T09:50:15Z` → updated `2026-11-16T09:54:40Z`，整套 **265秒**，含队列/设置/cache/post-job，无冷缓存或排队豁免，符合≤300秒。没有rerun、没有删/跳过/放宽断言。精确API原件 j0-ci-status.json、归纳 j0-ci-final-summary.json、全部run日志 j0-ci-full.log；监督另独立核对同run结论。此CI结论仅J-0，不外推尚未接入的Kit或J-2。

结束 HEAD=origin/main=`a295c998f45296dee832830a7d517f031fb93a6e`，工作树干净，1个本任务提交已推；锁仍SurfacePlugins83247ee、无Kit锁。J-0 C完成，J-2仍只读映射准备，未影子运行/未切换。后续遵循B先切并推精确CI通过才轮到C。

## J-1/J-2 宿主受管依赖准备（2026-11-16，未提交、未接线）

监督后续任务仅授权依赖机制准备，明确不升 Kit 锁、不改 Package/neutral适配、不切 C；须等 B J-2先切并推精确CI通过。开工 status+fetch 完成，HEAD=origin/main仍J-0已推 `a295c998f45296dee832830a7d517f031fb93a6e`，起点干净。现只有四个准备文件：改 `configs/surface_plugins_dependency.py` 为薄入口，新增 `configs/managed_git_dependency.py`、`configs/control_surface_kit_dependency.py`、`Tests/BuildWorkflowTests/test_managed_git_dependencies.py`；**未提交、未push**，未把它们混称完整J-2抽取。

只读参考 B 的同类准备实现，在 C 自仓建立单一参数化算法；没有运行时跨宿主源码依赖。frozen `DependencyLayout` 固定 name/JSON锁路径/ownership marker/首选与旧来源环境名，各调用显式传不可变layout，不使用全局可变当前namespace。C沿用原有 `build/dependencies/{SurfacePlugins,ControlSurfaceKit}` 布局（B为其原有build/seed），两个薄入口保留旧 ensure_dependency/main/_materialize monkeypatch接缝。固定40位lowercase SHA、HTTPS锁、Git环境清理、只取committed对象、来源dirty不复制、干净受管归属检查、不同namespace advisory lock/marker/cache、原子stage发布/失败回滚/并发控制仍由一个engine实现；开发检出永不成为编译路径。

原 `Tests/BuildWorkflowTests/test_surface_plugins_dependency.py` 216行/11项全部字节不动，SHA256仍 `a4a4bcccfee48e5b9df7c916d139db3ec881b7d9de6fd0137dc8753ffef9ddc7`。新增13项同一组针对两namespace对称执行：committed-only与来源/remote/marker隔离；fullSHA/HTTPS负例；离线只读verify；tracked/untracked/ignored dirty cache保留；错namespace marker/foreign HEAD不接管；unmanaged/symlink目标与metadata保留；symlink parent/advisory lock不触外部；缺commit旧cache不变；stage rename注入失败回滚；获取期间用户改动保留；双namespace并发锁隔离；首选/legacy来源冲突独立；Git环境无法重定向操作。新用例完整名称在新文件以及原始日志，不删除/改名/放宽旧测试。

日志根 `build/j-main/c/kit-dependency-prep/`：基线 `python3 -B -m unittest discover -s Tests/BuildWorkflowTests -p test_surface_plugins_dependency.py -v` 11pass/0fail/0skip，2.360s（baseline-existing-manager.log）；新旧manager `python3 -B -m unittest discover -s Tests/BuildWorkflowTests -p 'test_*dependenc*.py' -v` 24/0/0，8.685s（final-managers.log）；全workflow `python3 -B configs/run_python_workflow_tests.py --suite workflow` 177/0/0（final-workflow.log，精确耗时见输出）。`python3 configs/surface_plugins_dependency.py verify` exit0且原输出仍build/dependencies/SurfacePlugins（existing-cache-verify.log）；`swift build --build-path build/swiftpm --jobs 2` exit0、0.74秒，说明现有 Package 仍能通过原受管依赖校验（existing-package-build.log）。format初次仅4个新/重构文件import顺序失败（format.log），按C现行Ruff配置修正这些import，最终 `python3 configs/format_repo.py --check` / `python3 configs/validate_repo_commands.py .` / `git diff --check` 全exit0（final-format.log/commands.log）；没有为通过检查改规则。

`unchanged-boundaries.json` 对 J-0已推Git对象核对旧manager测试、`configs/surface_plugins.lock.json`、`Package.swift` 均SHA原样；Kit锁不存在、未materialize Kit、未接新target、未改Swift产品/场景/fixture。未触发新CI；已推a295的J-0绿不能冒充这四个未提交准备文件的CI。准备留在完整可审的未提交状态，待监督下一步；本项无产品影子/切换证据。

## J-2 前置只读专项：旧发送完成写入新上下文（2026-11-16，已复现，待监督裁定）

本项按监督要求只读产品、仅新增定向测试，**产品代码没有修改**，四个manager准备文件保持原状。开工status+fetch后HEAD=origin/main仍a295c998；`build/j-main/c/late-io-proof/identity.json`逐文件SHA证ConsoleModel/CompactState/NonMotorTestState与已提交J-0对象完全相同，并记录新测试文件SHA与精确argv。测试源 `Tests/XTouchCompactAppTests/LateTransportCompletionTests.swift`，未提交。

真实可达路径是现有GUI诊断 `beginHardwareObservation → startCapture → armNonMotorTests(完整本机attestations) → previewNonMotorTest(.layer(.b)) → performNonMotorTest(.layer(.b))`。它通过原permission/recording/preview/全局触摸门，原产品确实发送 `[request.message]` 单条PC；测试用原FakeMIDIService+ControlledEvidenceWriter，startsMIDI:false，不连接设备、不绕过门禁、不加入新发送入口。

定向命令 `swift test --build-path build/swiftpm --jobs 2 --filter 'approvedSingleLayerCommandCannotEraseNewRouteObservationAfterTransportReturns|acceptedDiagnosticOutputKeepsSendTimeHostLayerAndDeviceLabelAcrossGUIModeChange'` exit1，2tests fail/4 issues，原始before.log：

- approvedSingleLayerCommandCannotEraseNewRouteObservationAfterTransportReturns：唯一已接受PC之后，fake的现有afterPinnedSend同步报告route generation0→1，再通过真实onMessages回调送新route的Layer B encoder输入。callback内实际observedLayer=B；旧send返回后仍执行session.didTransmitLayerAssertion并清liveHardwareValues，最终observedLayer=nil、liveHardwareValues=nil，两个断言真实失败。sendCount始终1、old记录endpoint generation0、当前generation1；原actor source硬件标识正确，needsSync仍true（授权诊断不进入普通末尾清false分支）。raw print为 `LATE_IO_ROUTE_PROOF sendCount=1 oldGeneration=0 currentGeneration=1 callbackObserved=...b finalObserved=nil`。
- acceptedDiagnosticOutputKeepsSendTimeHostLayerAndDeviceLabelAcrossGUIModeChange：在同一已授权单PC的传输返回前同步调用现有GUI setLayer(B)与setConsoleMode(mock)。观察模式的host切层仅抑制反馈，mock反馈只进本进程mock，物理sendCount仍1。旧output的actor/source与endpoint stamp仍保正确旧值，但record按事后session.state.layer写hostLayer=B、按事后hardwareMode写文本 `OUT %@ [MOCK]`，实际旧发送创建时hostLayer=A、物理输出文本应为`OUT %@`，两个断言真实失败。raw print `actor=hardware recordedHostLayer=b ... label=OUT %@ [MOCK]`。

普通GUI的setLayer/realign路径目前不能证明产生“最后/唯一PC”：selectHostLayer固定使16rings+39buttons显示缓存失效并生成后续反馈，PC插在第一项。因此不能把构造`apply { [PC] }`当作真实UI证据；本项没有造这种理想场景。普通末尾hardwareFeedbackNeedsSync=false的单PC风险在现有普通GUI计划中暂未证实可达，诊断单PC的旧IO完成覆盖新观察已真实可达。

建议裁定的有界修复：send创建时同时捕获route/authorization/device mode/hostLayer（actor source已有捕获）；每次实际transport接受后先以这份旧scope记录真实sent证据，再核当前route代次/端点、binding/authorization、device mode和hostLayer仍属该发送上下文。已换上下文就停止旧batch，不调用新session的didTransmitLayerAssertion、不清新live/cache/press事实、不把旧完成用于清新连接needsSync；accepted的真实IO仍记sent、不重试、不重放、不发送补偿。record输出的hostLayer和物理/mock文本显式用发送时scope，不读取回调后的当前值。设备触摸/层/电机门原位不动，不增加任何发送；需同步撤权/换路/换host层/换mode控制与原全量回归。J-2的DeviceSource和单调at仍需额外显式创建时捕获，不能由actor.agent或wall Date/provenance反推；本项尚未做J-2接线。

## J-0 独立安全补修：late-IO 完成归属（2026-11-16，本地已提交、待审未推）

监督批准前述真实诊断单PC路径修复，并补查same-route发送期间更晚输入。本任务与J-2 manager准备分离；不连接实机、不增加输出、不更改触摸/层/电机门禁或冻结fixture。

### 基线红与修复形状

原a295产品字节上的最初2红保留为 `late-io-proof/before.log`、`identity.json`；最初测试源从三例红源逆转唯二新增操作精确回收保存 `initial-two-red-test-source.swift`，SHA与初次identity所记录 `ee85c3d709d85ac245c199ec93ba9ea80156bf4a87f90f3e974d52010f9970ff` 完全相同，证明在 initial-red-source-recovery.json，不是假称后来用例就是原件。

同route第三例也在产品未改的a295上先红：`sameRouteLayerInputDuringAcceptedPCRemainsAMismatchAndBlocksExplicitRecall` 用同一固定Date=123，PC之前有F1=23读数，真实已授权诊断PC发送期间实际callback给Layer B encoder=42（另测touch=false/true）。旧完成清掉新Layer B/mismatch/live cache，随后真实GUI enableHardwareWriteback+recallMotors错误产生额外电机输出。`before-three.log` 为3test fail/12issues，源码 `three-case-red-test-source.swift` 和精确argv/SHA `identity-three-red.json` 均保留。全部为原FakeMIDIService/ControlledEvidenceWriter，唯一诊断PC仍通过完整本机前置/recording/preview/全局触摸门，不造新发送入口。

现send在dispatch创建时捕获actor source、真实device mode、hostLayer、route/authorization/binding、TX/RX/LED协议及listen/观察模式。每次transport真实接受后先按旧scope记sent，再核当前scope；若已换route/绑定/host层/mode/权限就停止旧batch，不能对新session/cache/needsSync做旧PC完成动作，不重试不重放、不发补偿。最后一条真实已接受的receipt仍为sent；有余项被旧scope停止时整批为suppressed。失败的旧scope也只记录旧失败，不用旧失败清新session。

same-route晚输入用**观察/接收revision**而不是wall时间：CompactState的decode观察计数与layer/fader观察revision仅描述真实输入；PC接受后使cutoff之前current证据失效，保留之后真实layer/mismatch/fader事实，触摸事实不被清除。Model receipt revision只留发送期间更新的live读数/press；PC之前F1读数仍失效，之后encoder读数及原时间戳保留。revision不读clock、无定时器、不把sent升级成观察；既有硬件权威、未知与跨层release规则不改。

输出event新增内部明确 `deviceSource`（simulation/hardware）与dispatch配置事实，和actor `.source.agent` 分离；捕获行hardwareMode/listenOnly/hostLayer/TX/RX/LED标记取发送时事实，旧物理发送不会在同步换mock后被标成mock。它们是内部diagnostic事件的加法，不新增远程字段/工具/Schema，不改变发布的控制合同或实体档案资格。J-2的单调at仍需调用方另注入，本补修没有把Date变成monotonic。

### 用例、独立树与完整验证

新增 `LateTransportCompletionTests.swift` **3项**（无原用例移动/改名/删除/断言放宽）：approvedSingleLayerCommandCannotEraseNewRouteObservationAfterTransportReturns；acceptedDiagnosticOutputKeepsSendTimeHostLayerAndDeviceLabelAcrossGUIModeChange；sameRouteLayerInputDuringAcceptedPCRemainsAMismatchAndBlocksExplicitRecall。前两项覆盖同步换route/换host层与mode，第三项touch=false/true均要求mismatch保留且真实显式召回零新增电机。after-three.log先证明3/0/0，再在完整全量里执行；原有touch/旧层release/全局运动/失败发送/重连/Agent静态保护用例全量原样通过。

为证明**纯安全提交独立可构建/测试**，经监督允许将自己四个manager准备文件逐字节备份到忽略目录 `late-io-proof/standalone/preserved-preparation/`，暂恢复a295原SP入口、暂移三个未提交新prep文件，完整检查后finally逐字节恢复。没有stash/reset/checkout、没有动他人文件。恢复四个SHA全部相等（standalone/preparation-restoration.json）；因此下面Python数量是纯安全树的164，**不是包含manager准备的177**。

精确argv、退出码与monotonic命令墙钟在 `standalone/commands.json`：

- `swift test --build-path build/swiftpm --jobs 2`：408pass/0fail/1原attended实机skip（XCTest16，SwiftTesting4/206/160/23，160内含skip1），swift.log；命令总墙钟7.8578470420325175秒。
- `python3 -B configs/run_python_workflow_tests.py --suite workflow`：164/0/0，输出5.180秒，workflow.log；命令墙钟5.2898552500410005秒。
- `swift build --build-path build/swiftpm --jobs 2`：exit0，build.log，命令1.5124680420267396秒。
- 同一build path三个XTOUCH_{SIMULATOR,HARDWARE,GUI}_BINARY显式指向当前二进制，`python3 -B configs/run_python_workflow_tests.py --suite simulator`：75total/74pass/0fail/1原skip，输出31.543秒，http.log；命令31.650863707996905秒。
- format/check、validate_repo_commands、host_layers、git diff --check全exit0，对应format.log/commands.log/layers.log/diff.log。

`standalone-comparison.json` 证候选产品diff SHA256 `480ba97e19ce277538097a9573b7a30f3490be183124b6ca11c029e4e5ca858f`、新测试SHA256 `221d279e842ba706be81ea1d16484416d7f094378f026b4c844114ed4458dc20` 在完整独立检查前后与提交前字节完全一致。standalone/candidate.diff及candidate-test.swift保测试对象，commands ledger保完整命令环境的三受测二进制选择。全部30场景status与a295相同：27pass/0fail/3NA，fixture SHA仍546fbc2a...3384；raw/results位于standalone/scenarios/。全部20本仓fixture（含8条行为trace）对a295逐字节相同；模拟发现canonical与发布冻结值逐字节相同，SHA8c75f093...3066。B三份G-6黄金由B/监督负责，不把C trace替代其证明。

提交前独立fetch完成，HEAD=origin/main仍a295，index原空；只stage六个产品文件与新测试共7文件。独立本地提交 **`d22826e26366be20a674b72f9155fa28d9b393c5 fix: preserve new observations across late transport completion`**，parent a295c998，Git tree **`753722b8e8336c40de7d18feb4f804c26d41651d`**（commit-identity.json），7文件244+/30-。产品diff/测试字节与上述独立全量对象匹配，manager4不在提交内。当前未push、无本提交CI，等监督读SHA/diff/红绿证据审查后才能推。工作树只剩原manager4准备，J-2仍未接线/未升锁/未影子/未切换。

补本地提交身份：`XTOUCH_H10_REPORT_ROOT=<根build/j-main/c/late-io-proof/committed-scenarios> swift test --build-path build/swiftpm --skip-build --filter controllerRegressionExecutorProducesThirtyValidatedResultsWithoutChangingProductPolicy` 1/0/0、0.942秒，committed-scenario.log；报告host_revision精确d22826e、fixture不变、27/0/3、validator78断言pass。它只补SHA身份，不替代独立树完整全量。再次核本地commit内SP入口与a295字节完全相同、无新manager/Kit锁文件。

### late-IO 审查与精确推送CI（2026-11-16）

监督已读完整7文件、scope/receipt revision、三条真实路径测试、独立树408/164/74+skip日志、身份恢复与冻结字节，批准补修。再次status+fetch确认HEAD=d228、origin=a295稳定后 normal `git push origin HEAD:main` 成功，HEAD=origin/main=d22826e；只剩manager4准备未提交，未混J-2。精确CI **43859338247**，Linux/macOS全success，created **11:37:10Z**→updated **11:40:22Z**，整套 **192秒**，无冷缓存/队列豁免、无rerun。API原件 late-io-proof/ci-status.json、全run日志ci-full.log，监督另独立核相同结论。此为单列安全行为修复：旧IO完成不再覆盖更新事实/改写旧发送scope；不藏作抽取零差异。

### J-2 并行影子设计交审（2026-11-16，尚未实现/切换）

监督已撤销“C影子也等B”的过严限制：两个宿主可并行影子，正式切换仍须B先切并推精确CI过。shared目标12ba0ed已绿；Kit最终a52c747c441e0ae44f6709623724c3b9774b1ff2精确CI43859258682双平台绿54秒，K的Source/API/Tests同0bd，最终锁必须用a52。C尚未改锁/Package，先交本方案；产品runtime仍native，J-2不先切/不推。

最小可信注入：ConsoleModel独立eventMonotonicClock（默认systemUptime，不能把now(Date)转作中性时间）、record UUID factory（MonitorEvent/MCPAuditEntry真实记录ID）、operation UUID factory（已有controlToken/诊断approval/attempt/optional plugin lifetime等opaque ID）；CompactPluginHost的真实RemoteRegistry epoch增加显式constructor参数（默认原UUID）。模拟/实体合同surface的instanceID/epoch/writerIDs已有显式ctor，本来就确定，继续由各owner独立同seed工厂创建；mappingRevision仍真实合同内容派生，绝不用计数冒充。Bearers为秘密诊断，不入业务trace；不事后重写epoch/ID/writer/time。

IO在真实CoreMIDI外层接收时捕获单调时间，fake输入由fixture clock注入；输出scope创建时捕获at/真实deviceSource/hostLayer/binding代次/已知实际layer。中性投影只用创建时事实；agent仅actor，不能代表DeviceSource；缺时间不造值。GUI void入口计划用默认nil的只读commit/outcome观察口，在真正owner提交/拒绝点通知，不能用bounded journal保留条数推断成功；surface/core的实际throw/return/disposition直接作证。该口不得参与授权或增加写入。

差分两边分别独立model/plugin/session/surface/mock/wire/clock/ID序列：reference保原JSON/native API oracle；candidate只收Kit ScenarioAction，由设备测试适配调用原native API，并通过Kit assertion/trace格式比较。所有数据字段/列表顺序/重复多重性精确比较，队列身份包含source/endpoint/context/origin/值/时机，不只bytes。未被原owner保存的字段不能事后猜；需在真实创建边界补只读trace事实。ShadowComparator比较前后代次/接受拒绝/完整撤销/非空真实input观察/反馈与实际transport；秘密/PID/临时端口等非合同诊断单列，不忽略合同epoch/writer/time/记录ID。

计数从原fixture解析输出，不估算：30场景78原step，C适用27场景70个操作step，逐所有实例为**78份step-instance样本**（T01/T22/T24含多实例），其余3场景NA保持；8条C golden共**20步**。完整每场景/实例计数和8个原golden SHA在 kit-dependency-prep/shadow-count-plan.json。计划不是已跑差分数，实际执行后必须另核零差异与非空样本。

物理角色ID跨A/B硬件层/软件bank稳定；旋转/按下/触摸可分actuation role，层/组进opaque context，旧layer-qualified control_id保logical target，Effect.affectedElements用physical role。ProtocolModeCapability只Standard MIDI真协议mode，不把A/B/bank当mode。未知实际layer不能从UI推断。Conformance只test targets；两依赖走受管SHA路径，不编译开发检出；manifest将记录真实Kit SHA及shadow状态直到监督批准切换。

J-2来源澄清（监督纠正）：开发C一度由H10 validator缺失错误推断所有fixtures迁移，向监督提议移四冻结consumer fixture账本，尚未实施packager。监督逐Git对象/实盘纠正：四个surface-control-software-v1/v1.1/v1.2/v1.3以及两hardware-v1.4仍属于SurfacePlugins12ba，只有controller-regression数据/schema/validator等迁Kit。已立即把刚改的SharedSurfaceScenarioTests四fixture locator恢复SP，hardware fixture executor未动；packager四路径一直未改。后续manifest仅加真实Kit SHA/stage/实际引用Kernel文件hash，SP仍实际拥有的路径账本不移动，不虚构来源。

## J-2 正式切换完成并推送（2026-11-16，代码冻结）

监督完成影子审查后明确批准primary切换；B先行正式件6ac03bce39db16c5032c642965b00388c9a909ca的精确CI43870735261已全绿296秒，顺序门成立。C primary现只用Kit ScenarioCatalog/ScenarioAction/AssertionEvaluator；native JSON入口及原assert只留独立reference oracle。运行时绑定/连接/反馈/触摸/层/电机算法仍各原native owner，未进入J-3/J-4。

完整本块提交 **676093b370cda58cd96923716fd466d99abb0c2d feat: adopt neutral device contracts and conformance scenarios**（parent d22826e；tree **101f183ff502726a9f1c8199d577c184dd9d9cfa**），31文件2104+/358-，含此前四个manager准备文件，旧216行11 manager测试字节仍原样。监督已读31文件、sidecar生命周期/默认真实capture、注入factory与真实时间、物理role-context-target、Package DAG、manifest真实来源与primary/reference边界并批准推。再次status+fetch确认origin=d228稳定且工作树干净，normal push main成功，HEAD=origin/main=676093b。未打tag/Release、未打包/登记INDEX、未接真实设备、未改预设/学习映射/硬件资格或硬件验收文档。

最终受管依赖：SurfacePlugins **12ba0edbc1f2c46eea5311f9b8f982d563c55b75**；ControlSurfaceKit **655f443abb2a3977e6c30deb1fe6d20a97d47191**（已绿56秒）。二者均HTTPS完整SHA、独立namespace/cache/marker、干净受管clone；没有编译开发检出。Kit Conformance只test targets，生产只能Contracts，checker新增主动违规负例证明不能靠改allow-list引入Conformance。manifest如实标contracts-and-conformance，新增Kernel SHA与实际Contracts文件hash；四consumer fixture和两hardware fixture继续SP来源，Conformance不进runtimeSDK。

切换后最后一轮完整检查在根 **build/j-main/c/j2-final/**：**ledger.json**十项全exit0，Swift **421pass/0fail/1原attended实机skip**（XCTest16，SwiftTesting4/214/165/23，165内含skip1；swift.log），Python **179/0/0**（workflow.log），HTTP **75total/74pass/0fail/1原skip**（http.log）；build/format/layers/commands/diff/双依赖verify全过。实际命令及monotonic墙钟逐项在ledger，不估算。全部代码完成这轮后冻结；source-manifest.json、candidate.diff、commit-identity.json保精确受测源/提交树身份，final-proof.json保实际依赖HEAD/clean status/来源和全fixture哈希。

原生场景primary：**27pass/0fail/3NA**（T05/19/20保原NA），fixture仍SHA256 **546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384**；primary/controller-regression-{results,raw}.json，78原expect全部通过。补已提交身份的committed-primary.log和committed-primary/报告，host_revision精确676093b，1定向pass/0fail/0skip、0.975秒，不替代完整全量。

正式审查的完整双owner影子：**70操作/78 step-instance样本，41实际输入观察/251反馈/248实际transport，0差异**；原件 review-final/shadow/independent-shadow.json，切后复验 j2-final/shadow/independent-shadow.json；13个样本有真实pending，5个有真实撤销。真实model/plugin/session/surface/mock/wire/clock/ID序列均独立；epoch/writer/记录ID/业务时间从可信ctor/最小factory同seed真实创建，不事后归一。GUI commit witness在真正完成点通知、默认nil，不依赖bounded journal保留条数。低层无caller scope=nil真实unknown；真实Model入口默认捕获已知source/route/binding/origin，native sidecar只保存immutable provenance/id/time、不存第二份desired/参数值，随原slot create/coalesce/revoke/consume同步；release只搬原scope，真实transport结果另记，sent不当observed。新增known/nil、两slot、同bytes异scope不能误消费、换代保触摸与prior-layer A→正B→旧A release对照均过，未因unknown加NA。数学集合只在稳定只读日志中排序；原typed比较、有序数组/重复多重性/native字节断言不改。

**8条golden共20步**独立双owner0差异，旧byte断言原样全过。稳定全字段日志 `XTouchCompactDev/build/j/j2-shadow/golden-shadow.json`（仅Set字段排序呈现），native generated文件在同目录native-golden-bytes/；**review-final/native-golden-byte-proof.json**逐文件证明generated/当前fixture/d228 Git对象SHA与字节全同。监督另独立核 c-goldens-approved-proof.json；20份本仓fixtures对d228全字节不变。模拟发现canonical冻结字节同一SHA **8c75f0937e4786bdcb3054cf5c0672edd200159fa55205b49cf47b9528113066**。不以C八trace替代B三份G-6发送样本。

映射基表在Kit docs/neutral-contract-mapping.md；实际C投影在Core/NeutralDeviceProjection.swift与App/ConsoleNeutralProjection.swift。物理role跨A/B稳定，旧layer-qualified control_id只作logical target，输入context将处理前硬件证据明确标prior-device-layer并另留本报文inputFacet；后置实际native证据仍由原归约器给出，旧层release不消除新mismatch。actor agent与真实deviceSource分离；receipt/dispatch/实际transport返回时间均由外层单调域捕获，Date仅旧wall诊断；未知不从UI/当前mode补填。协议mode只有standard-midi，硬件display-service capability不含机构/管理方向；原typed硬件输出词汇未扩。

按KIT_PROPOSAL同一命名文件组的行数在kit-inventory.json（含空行/注释、组重叠不可相加）：C合同171→171、绑定508→508、连接1085→1147、反馈457→499；新设备知识投影Core168/App68行。增加的是设备侧元数据/投影，不能冒称已抽走这些native算法或减少重复；公共中性类型/场景/断言由Kit复用，J-3/J-4未开始。

首次准备中的编译错误与本地codesign生成temp阻断日志均保j2-shadow/（没有改原断言/删case/改schema刷绿）。codesign-repair/moved-generated-temporaries.json记录仅移走本仓生成11,013,696字节cstemp的SHA；当时无本仓构建进程，未clean/reset源码。来源误推四fixture已在前节纠正，最终SP账本路径原样。

精确676 CI已由push触发，**j2-final/ci-list.json**记录run身份；终态及created→updated≤300秒由监督接手核。此处不提前宣称CI绿。源码冻结，J7只读审查已启动；后续如有缺陷由监督另派，不自行继续J-3/J-4或打包。

## J-7 第一轮集中返修：J-AUDIT-03 与676 CI失败（2026-11-16，本地提交待复审）

开工status+fetch：HEAD=origin/main=`676093b370cda58cd96923716fd466d99abb0c2d`，干净。独立lead与C helper确认J-AUDIT-03（`build/j-main/audit/c-notes.md`、`reports/J_AUDIT.md` open）：四个入口在trusted parameterAuthority callback前复制完整session，只比authorization后提交旧candidate，same-route新touch/layer/nested value可被覆盖；send门只能看到被覆盖状态。676精确CI43875928464 **failure246秒**，并非预算：shadow左T24等待owned MCP就绪失败、右成功，引发所有原严格差分断言失败。旧CI未rerun，原件 `build/j-main/supervision/c-j2-before-audit-fix-failed.log`保留；不把本地原绿冒充676远端绿。

监督批准最小canonical revision与T24有界结构修复。本地完整任务提交 **5593d7b448fb2c33ddb586badceb499a79a261d9 fix: preserve canonical state across authority reentrancy**，tree **7fc9c2b5d35683ebe823008dc059290bb8daec24**，parent676，3文件373+/148-（两H10测试移suite带缩进），工作树干净、ahead1、**未push**。无Kernel运行时抽取、无新发送、无门禁/fixture/schema/timeout放宽、无真实设备/执行器连接、无打包/INDEX/根提交。

### 红与绿、真正owner语义

产品字节仍676时先新增 `AuthorityReentrancyAuditTests.swift`，原产品SHA/新测试源码/精确argv在 `build/j-main/c/j7-rework1/red-identity.json` 及相邻源副本。最初新测试一个captureScene包装闭包返回类型编译错误已修为返回[]，未改产品后才跑有效红。`676-red.log`：4tests中3fail/68issues、readonly对照1pass；不是把编译失败冒充语义红。

三个红用例各跑gui/agent/receive/undo/redo/scene六分支（四candidate入口、history/scene分支覆盖）：same-route当前stamp touch101=127后touch丢、显式recall/换层可误发送；正B层输入被旧candidate清除、旧A release后mismatch丢；callback合法nested同scope F1=33被外提案覆盖。所有motor权限显式允许，不用关闭motor掩盖。readonly callback查询panel/session/bank不写owner，原676即pass。真实输入只通过原routed fake（startsMIDI:false），不构造新远程入口。

现ConsoleModel维护私有canonical session mutation revision：真实session写入才计数，纯查询不动。四candidate入口保存copy-base，trusted callback前后另核完整canonical revision与原authorization；旧提案一律staleContext可见拒绝，保留callback已经合法提交的新physical/business事实，不回滚nested mutation。receive保持原native候选业务执行一次，在authority前向canonical发布同序实际physical观察，记录发布后revision；有更新后拒stale，catch不重放旧消息覆盖新事实。无callback正常路径最终native state/bytes与旧序列相同；没有把sent当观察。

有效定向绿 `authority-green.log`：同4tests全pass，readonly对照仍pass。新增4项完整名称：authoritySameRouteTouchCannotBeOverwrittenByAnyCandidateEntry；authoritySameRouteLayerEvidenceAndOldLayerReleaseSurviveEveryCandidateEntry；authorityNestedSameScopeMutationRemainsCanonicalAndOuterProposalIsRejected；authorityReadOnlyQueriesDoNotRejectAnOtherwiseValidCandidate。没有删除/放宽原用例。

### T24结构证据与归因界限

旧CI记录两个全局H10 tests分别13:31:09.049633Z和09.076772Z并发启动；每个测试会在.main队列建立owned listener，primary一次、shadow两次，ready还需Task MainActor更新；原ready budget5秒、subprocess15秒。CI没有listener具体错误状态，所以不能声称知道唯一NW内部根因。

新增仅测试诊断（onReady/onError/active harness/monotonic阶段），不含凭据，argv只记录python3,-B,Tests/H10Support/response_drop.py，stdin字段port/token-redacted/sdk，不写token。风险实测：`t24-layout-before.log`原测试布局最大active **2**，三次真实response-loss proxy都执行；首listener进入后约0.576秒才两者一起ready。将**仅这两个H10验收测试**放 `ControllerRegressionAcceptance(.serialized)` 后，`t24-layout-after.log`最大active **1**，三次真实proxy仍全执行，全部原严格断言通过，5秒与15秒原deadline字面不改。此为并发/主actor调度风险证据与结构修复，不把旧CI根因武断归为唯一事件。没有rerun旧CI、没有延长等待、skip/xfail T24、缓存业务结果或共享reference/candidate owners。

用例移动对应：原global `controllerRegressionExecutorProducesThirtyValidatedResultsWithoutChangingProductPolicy` 与 `independentNativeAndTypedOwnersMatchEveryApplicableControllerStep` → 同名方法移到 `ControllerRegressionAcceptance` serialized suite；函数体/比较/NA集合不缩减，3个实际丢回复仍跑。helpers仍设备测试代码，两独立model/plugin/session/mock/wire/clock/identity owners不共享。其余全套tests保持原并行设置。

### 最终完整证据

根 `build/j-main/c/j7-rework1/final/ledger.json` 十项全exit0，精确argv和单调命令墙钟逐项可核：Swift `swift test --build-path build/swiftpm --jobs 2` **425pass/0fail/1原attended实机skip**（XCTest16；SwiftTesting4/214/169/23，169内skip1），swift.log；native build exit0；Pythonworkflow **179/0/0、13.449秒**，workflow.log；显式同build path三binary的HTTP **75total/74pass/0fail/1原skip、31.869秒**，http.log；format/layers/commands/diff/SPverify/Kitverify全部exit0。新增仅4 Swift tests，原421保留。

primary27pass/0fail/3NA、78原expect全过，fixture仍546fbc2a...3384；shadow仍70动作/78 owner-state/41观察/251反馈/248transport/0diff；8golden20步typed及稳定日志0diff，generated与当前frozen逐字节全同。20个本仓fixtures逐一对676 Git对象全部字节相同；冻结模拟发现canonical仍8c75f0937e4786bdcb3054cf5c0672edd200159fa55205b49cf47b9528113066。合B20P/10NA后的供应方矩阵仍47P/13NA，C不代跑B。依赖锁与来源仍SP12ba+Kit655未变，双verify原件同目录。`proof.json`列scene counts/fixture哈希/8golden sha/serialized前后活动计数/用例移动对应；`source-manifest.json`、`candidate.diff`、`commit.json`列精确受测源码与提交树。

监督/lead复审前源码冻结、未push；复审合格后才能normal push新任务并核全新精确CI。676 failure永久保留，不以本地全绿消除其远端失败记录。J8仍暂停，未继续J-3/J-4。

### J-AUDIT-03 复审批准与新CI身份（2026-11-16）

root已读559全部产品/测试diff、ledger/proof，独立lead同意关闭03；核两H10方法去空白等价、原deadline与3个proxy不变，批准推。再次fetch确认HEAD559/origin676稳定且工作树干净，normal push main559成功，HEAD=origin/main=`5593d7b448fb2c33ddb586badceb499a79a261d9`，tree`7fc9c2b5d35683ebe823008dc059290bb8daec24`，源码冻结，未打包。

完整测试命令确实在precommit工作树运行，**不能把full primary报告的host_revision676当成559**。`j7-rework1/final/tested-tree-identity.json`保存三个已提交Git blob和SHA256，并逐一核与precommit受测source-manifest相同：ConsoleModel blob0901ff97d80f87e0a41c805a12aeeaa5bca5b81c；H10测试blob62fa36c3d66d1fa83961dca97e9c5a771333879f；新audit测试blobef3a8748af29dfca4397a6d4d8a1a687168bf5a4。

另在提交后用`--skip-build --filter controllerRegressionExecutorProducesThirtyValidatedResultsWithoutChangingProductPolicy`定向补身份：1pass、1.056秒，committed-primary.log与committed-primary/报告host_revision精确559，27P/3NA/78expect；它只补已提交SHA报告，不冒充新的全量。原完整425/179/74+skip仍引用precommit原件与三blob等价证明。

精确**新**CI `43885361507`，created `2026-11-16T14:24:21Z`，当前in_progress，身份原件`j7-rework1/ci-list.json`。未rerun旧676 failure43875928464、不跳任何case；新CI终态/两job与整套≤300秒待核，未提前宣称绿。B预算308秒结构问题尚待最终绿，四仓最终CI齐之前不启动J8。

### 559新CI终态与J8只读准备（2026-11-16）

559精确run43885361507 completed/success，core-linux/app-macos均success；created14:24:21Z→updated14:28:02Z，整套221秒≤300，无rerun。原件j7-rework1/ci-status.json、ci-full.log；监督另核supervision/ci-c-audit-fix.json。C代码冻结。B旧预算308s另按结构诊断，不借C绿推进J8。

只读确认C response_drop.py也用默认ThreadingHTTPServer.bind，Python stdlib HTTPServer.server_bind确会调用socket.getfqdn(host)，存在同型潜在反DNS等待；但本C新run功能全绿且221秒内，依监督裁定不为假设改C、不重跑、不再推。旧676 ready失败没有listener错误证据，仍不武断说DNS是唯一历史根因。

J8准备清单存 `build/j-main/c/j8-prep/visible-changes-and-safe-commands.md`：精确区分F1fc→H4796与H→最终559的全部可见增量，覆盖外窗口GUI协议迁移/flags/stdio/aligned工具/库与迁移/macro/参考arm/AX和编辑体验/universal包/foreign capture/offscreen，另列J0/lateIO/J2/J7及headless冻结边界。Git原件f-to-final-log.txt、h-to-final-log.txt；引用H/I原汇总及用户GUI迁移当次授权，不把它外推成headless不兼容授权。文内准确包外checker/HTTP-disabled/shared诊断/simulation四fixture命令仅作准备，未启动任何包/产品、未改代码/INDEX/Pipe，等root四仓最终CI门。


## J8 正式准备：F/H→559完整可见变更与安全包外命令（2026-11-16，未执行）

四仓最终精确CI已由监督确认全绿；B904精确run43887161644成功149秒。监督先放B publisher，C须等B完成INDEX后另行执行放行。以下为此前已核只读清单的正式报告落地，内容不再仅依赖ignored prep；本节不代表C已打包或写库存。源码仍5593d7b冻结。

范围：F `1fc23c5`、H冻结交付 `4796b377078353b1f854302c511c80eebedab68d` →最终 `5593d7b448fb2c33ddb586badceb499a79a261d9`。由Git实际累计diff、逐提交标题/路径、reports/C.md H-10并发整合、REVIEW H/I汇总与最终软件证据交叉；不把外窗口功能漏算，也不把它们算作本J开发。只读准备，未运行打包/产品、未写INDEX/Pipe。

## 边界先说明

- GUI与两无界面服务是不同接口。GUI从旧2025-03-26/JSON-RPC批数组的迁移，曾明确停签，后获用户当次授权；**这是可见的不兼容GUI迁移**，不声称GUI 0.2.0旧调用零变化。
- 无界面simulation 1.3默认发现/profile/mapping/四冻结consumer fixture维持冻结字节；hardware 1.4工具/Schema/固定远程输入拒绝/闭合显示输出词汇维持。H→最终headless主要新增内部端点代次捕获/发送pin与来源metadata，不新增远程输入、电机、换层或新权限。
- “发现字节不变”不等于整个交付树/SDK/manifest零变化：SDK有H的status-panel demo附加成员；新资源、来源提交、Kernel provenance和checker是可见新增，附件/旧冻结件不改。
- 没有J6自有虚拟端点release rehearsal选项，没有证明显示流量不会挤掉所有输入FIFO，也没有本轮更改实体资格。optional arm只读示意不接真实机器人。

## H冻结件4796→最终559（这部分也全属于F→最终）

|范围/出处|用户可见结果|
|---|---|
|GUI启动可选插件，3c4a09e|`--robot-sim/--chassis-sim/--output-sim`替换GUI原`--*-plugin`；旧名字明确失败并提示替代。默认不装可选插件；headless flag不借此改名。|
|GUI MCP迁移，43b0760；MCP.md|不再服务2025-03-26/无会话旧调用，JSON-RPC数组整批拒绝（不执行任何成员）；支持modern stateless2026-07-28 mirrored metadata/HTTP headers，或2025-11-25 initialize→initialized/session。旧/未知legacy initialize只协商到支持版本，后续必须用协商头；未知modern/mirror不一致明确错误。build identity改用真实bundle marketing/build或unbundled，不拿协议常量当build。默认MCP仍off。|
|GUI工具与安全bridge，f1e33c7/63499b0|新增本地stdio bridge、read-only smoke、只在确认Mock后的显式write/restore probe。stdout仅协议，token仅环境/内存、不argv/文件；只接IPv4 loopback /mcp，禁代理/跳转。认证`XTouch-Source`和同步`XTouch-Require-Source: mock`防probe与恢复间换source，冲突HTTP409；不提供source setter/权限提升。|
|GUI aligned console tools，63499b0；ConsoleModel+MCPTools|新增list_parameters/get_parameter/set_parameters/list_controls/get_status/reset_group/get_agents/start_agent/interrupt_agent/stop_all_agents/list_midi_endpoints，严格字段与data text+structuredContent envelope。参数批values 1–256 unique IDs整体预验/预算，独立报告deferred/motorsWithheld；不能把成功software write称实际电机到位。原get_state/set_parameter/agent_primary保原工具结果/权限行为。工具不能改source/端点/预设/学习/层/召回/批准。|
|GUI权限/调用历史，63499b0|独立默认off的Agent task-control permission，设置显示固定限额与最后100次method/time/success（不含参数/凭据）；get_parameter未知physical actual/output为null。metadata lastUpdated不冒充wall observation。|
|配置库/工作区保护，dfad0f5|增加命名configuration library：保存配置而非当前参数值、连接、profile或权限；加载/删除需确认，重名/空名/重复ID/超4MiB拒绝。损坏原件保留fingerprint backup，symlink拒绝；工作区显式相邻迁移链（当前仍v1），future版本明确拒绝，不当损坏v1覆写，无注册迁移不猜。|
|macro，3b51795|GUI配置可定义1–64步set/step/toggle/resetGroup宏，并绑定按键runMacro；同步有界、沿原权限/量化/联动/history/触摸/电机路径，逐步显示applied/deferred/withheld/rejected，一次宏形成一个undo组。scene recall仍不获电机权限。headless simulator明确拒`.runMacro` mapping为unsupported_mapping；默认映射原字节不变。|
|optional reference arm，b68b912|可开关只读arm panel、`--reference-arm-example`示例。只由软件参数arm.j1–j4(度)及可选j5/j6/gripper/speed/enabled绘制，不是物理遥测/真实机器人数字孪生，不产生I/O；panel选择单独存储。|
|GUI可访问性/编辑体验，8ffcd82/43f36a8|控件新增稳定AX ID，参数/库/宏/预览可自动检查；parameter workspace改LazyVStack保持大量参数导航响应，配置库命名Return提交且有焦点行为。并非实机验收。|
|原生GUI包，b5cd1c9/56339d8及CI尾声|支持arm64+x86_64 universal ad-hoc ZIP/DMG，部署最低macOS14；slice/最终payload哈希与来源/依赖、locale资源及隔离GUI首帧/独立headless smoke验证。不是notarized发布，未tag/Release。后续并行compile/smoke/cache只改变验证结构与耗时，不新增产品权限。|
|capture交换，edcc120/adf15fa|离线common格式可检查BCR等外设备capture，UI显示名字/大小/SHA/完整性/错误；foreign可检查但不冒充Compact replay。实际replay只允许Compact源，旧RX输出全部跳过，只进隔离mock/session，不控制live transport、不产生实体资格；替换placeholder为已提交样本/来源。|
|独立offscreen验收，3f5e5a4/5c8d4df|增加明确`--offscreen`且必须`--integration-test`、Debug专用的拥有窗口/AX验证；Release拒绝该入口，普通启动不能因此隐藏；隔离用户存储/MIDI，不能代替人眼或实体资格。|
|默认GUI显示/软件控制保护，a295c99|新增独立动态write context，GUI/远程/history/scene同一个动态判断，Agent静态与本机差异保留；新全局机构撤权不把旧mcpMotorWritesAllowed偷换为本机权限，undo/scene不能绕动态撤权。默认策略不新增限制。|
|外部authority拒绝，a295c99|只有受信本机callback port，无新remote工具。reject恢复唯一参数owner到finite且精确可表达的actual值，并给可见authority_denied；stale/NaN/不可表达拒绝，不当物理观察、不记成功undo、不产生机构补偿，不清无关历史。|
|端点来源/生命周期，a295c99|每输入/输出保捕获端点ID/provenance/generation，unknown明确unknown，不凭同名/remote bridge字符串获实体资格；真实GUI/CoreMIDI及headless内部拒旧generation，headless每次显示发送携带expected origin，route变了invalid_transition，不把旧输入/输出用于新连接。远程工具字面/Schema不改。|
|late-IO安全补修，d22826e|实际已授权单PC/最后发送同步换route/source/host层后，真实sent按旧scope记录，旧完成不能清新连接观察/cache/needsSync；同route更晚physical输入按revision保留，不能把同timestamp当同事实，旧层release仍不解新mismatch。旧输出标签不会被新mock mode/层误标。|
|Kernel J2，676093b|宿主受管锁SP12ba+Kit655，生产仅中性Contracts，conformance仅测试；场景primary用Catalog/Action/Evaluator，保独立native reference。physical role跨A/B稳定，logical target与context分开；agent actor≠deviceSource，IO单调at≠Date，prior-device-layer不假称当前层。新增planned provenance sidecar不存第二份参数值/不改调度或门禁，低层nil真实unknown，Model已知事实默认捕获。manifest新增真实Kernel SHA/Contracts hash与contracts-and-conformance采用状态；四fixture仍SP账本、Conformance不混runtimeSDK。|
|authority同route重入安全，5593d7b|touch/layer/合法nested值在callback期间改变canonical owner，旧candidate必须staleContext拒绝并保新事实；四入口(gui/agent/receive/history+scene)不再用只auth相等覆盖新状态。receive拒绝后不重放旧消息清新证据；readonly query不制造mutation。|
|测试/CI/诊断尾声，4739a20及1a777c..4d8501/559|H10/J2独立真实owner场景、8golden、完整原断言和strict expect，T24三次真实response-loss保留；两harness置serialized suite，最大并发2→1，原5/15秒不增。CI整套300秒含队列/cleanup，无冷缓存豁免。它们改变验证与报告，不是新的产品业务功能或实体资格。|

## F1fc→H4796额外增量（与上表合并才是F→最终全清单）

|范围/出处|可见结果|
|---|---|
|角色目录修复97bbd4e|secondary tools/list只列当前credential允许的工具（owner/operator/display角色对应），不再给只读/显示者列不能调用的写工具；调用权限拒绝原位，修复是授权下的可见目录修正。|
|多display/预算8db7781|显式credentials stdin可选`displays`额外1–7个独立display；旧三key记录仍≤512B，扩展记录≤2048B，hex64/去重/重复key/保留writer校验。只有显式扩展才独立feedback writer预算，默认空列表仍原aggregate60/s，legacy错误/配额不放宽，不把token放文件/argv。|
|独立显示状态d5db951|GUI独立ring/light feedback可见地跟随权威显示intent，不被参数投影覆盖，也不反写参数/input或批准Agent；持续显示与实际physical读回分开。|
|状态面板交付工具4fac780/686c7d0/d5db951|增加由真实discovery生成并checker核的hardware/simulation display-target表、预算/测量工具与文档、SDK内synthetic status-panel-demo成员；示例只显示，结束/信号/过期清显示并给成功/失败结果。数据是synthetic/fake测量，非真实USB容量/实体资格。原runtime SDK既有6成员未删改，增演示模块，不将整个SDK ZIP称与F完全相同。|
|离线诊断25b56d6|包外HTTP verifier与shared diagnostic CLI凭据改匿名stdin pipe(/dev/fd)，不在临时磁盘token文件；仍只连自有loopback服务，hardware验证用不可切换device-access disabled，拒绝探测与read-only capture分开，零MIDI/零accepted writes。|
|工程/时间8209ad3/0d523d7/295026f/289b9a3/4796b37|默认attended输出路径限本检出；注入host clock与等待真实测试状态；文件/target责任边界与反例检查。产品默认输出/实体安全/冻结合同未因此变化，不把测试换等待方式当新功能。|

F→最终完整提交清单在`j7-rework1/f-to-final-log.txt`；H→最终在`h-to-final-log.txt`。原H汇总与C H-10整合报告保用户GUI迁移授权例外；未更改历史附件/来源或要求Pipe立即采用。

## J8未来允许时准确命令（此处未执行）

先决：root确认四仓最终精确CI全绿且各整套≤300秒；C main559干净、两受管clone干净且SP12ba/Kit655可远端取到。仅在本检出运行：

```sh
python3 configs/package_surface_hardware.py --configuration release --output-root ../deliveries
```

该现有publisher会生成完整hardware root及嵌套simulation、保存原目录并登记root INDEX；所以**只读准备时不可提前运行**。不另跑GUI universal packaging作为这份headless交付来源。不要手工复制旧binary或重写旧manifest。

包外验收不依赖源码，不连接设备。下面路径须用实际新root替换，evidence在包目录外、cwd为新建自有scratch：

```sh
ASTRO_C_J8_BUNDLE=/Users/ethan/Documents/AstroController/deliveries/xtouch-surface-1.4-5593d7b
ASTRO_C_J8_EVIDENCE=/Users/ethan/Documents/AstroController/build/j-main/c/j8-outside
ASTRO_C_J8_SCRATCH=$(mktemp -d /tmp/astro-c-j8-outside.XXXXXX)
cd "$ASTRO_C_J8_SCRATCH"
python3 -B "$ASTRO_C_J8_BUNDLE/verify_hardware_delivery.py" "$ASTRO_C_J8_BUNDLE"
python3 -B "$ASTRO_C_J8_BUNDLE/verify_hardware_http.py" "$ASTRO_C_J8_BUNDLE" --evidence "$ASTRO_C_J8_EVIDENCE/hardware-http"
python3 -B "$ASTRO_C_J8_BUNDLE/verify_simulation_delivery.py" "$ASTRO_C_J8_BUNDLE" --evidence "$ASTRO_C_J8_EVIDENCE/simulation"
```

- describe-only checker核所有文件hash、delivered binary/profile/182 controls/mapping和两hardware fixture角色，不枚举MIDI。
- HTTP checker仅起包内binary `--device-access disabled --token-stdin --port 0`；匿名pipe令牌不打印/落盘，证据验证device_io全零、固定拒绝/epoch/ready cleanup。内含独立shared `surface_control_diagnostics capture`与`verify`调用，分别只读capture/离线verify；断开链capture/verify预期exit1，checker整体通过且物理资格false，不误报failure为实体不合格/成功为实体合格。
- simulation verifier从包内SDK ZIP导入，实际跑四fixture与all-profile/observed-control diagnostics，不启动hardware root。
- 三条验收使用包内资源，各带SDK而不改源码/旧件；自有evidence只增不覆旧。任何验证失败保日志，不重试到绿。

最终再由root核manifest main+simulation的source_commit559、SP12ba、Kit655、integration状态、所有files_sha256、SHA库存与旧INDEX前缀。Pipe唯一追加由root写，不由C写；明确不要求Pipe现在采用。

## J8 正式交付与包外签收（2026-11-16）

监督确认四仓最终精确CI全绿并观察B904 publisher完成INDEX22登记后，才正式放行C。C再次fetch核HEAD=origin/main=`5593d7b448fb2c33ddb586badceb499a79a261d9`、工作树干净；两锁/实际受管HEAD为SP12ba0ed、Kit655f443且cache含ignored检查全clean，新559目标目录不存在。原件 `build/j-main/c/j8-delivery/preflight.json`、index-before.json，不从旧binary复制、不改旧目录/源码/资格。

准确命令 `python3 configs/package_surface_hardware.py --configuration release --output-root ../deliveries` exit0、总39.12108795897802秒，真实Release编译35.56秒；两个display catalogue checker均通过。日志publisher.log，argv/cwd/exit/时长publisher-command.json。新交付 **deliveries/xtouch-surface-1.4-5593d7b/**，主 **manifest SHA256 be8f12011dd84d8344c416f212e16c05c760aac0c1d0e9d371ee9cd4b67c274f**；嵌套simulation **manifest SHA256 0cdf84867fb261eab17595eaa81b941859b136d8614f249bc65e3eec63eed7a7**。两层source_commit均559、source_dirty=false、SP12ba、Kernel655、integration=contracts-and-conformance。主61/nested32声明文件hash共93项逐个验证全match（含嵌套重复计数，不谎称93 unique files），实际文件集合与各manifest精确相等。

既有原子publisher只登记该559一条，INDEX **22→23**；22个旧对象完整逐字段保持，无删除/改旧对象。注意publisher按记录排序，**不是字节/列表前缀append**；开发初次proof误用prefix条件而assert失败，随后只读查明added1/removed0/old objects全相同，未重跑publisher或任何验收、未手工改INDEX。final-proof.json明确记录exact_list_prefix=false与实际排序语义。完整跨两宿主旧1119文件/21历史对象由监督统一复核，C不代宣称已核那个全局快照。

随后只在自有source-tree外 **/tmp/astro-c-j8-outside-l7xt8_q2** cwd，用实际包内文件和SDK验证，外部PYTHONPATH清除、禁pyc、测试注入环境清除；完整argv/cwd/exit/秒数在outside-ledger.json：

- `python3 -B <新root>/verify_hardware_delivery.py <新root>` exit0，0.07714941701851785秒；describe-only **5pass/0fail**，核all hashes/delivered binary/SDK profile/mapping/角色，feedback_sent0、hardware_connected=false。outside-describe.log。
- `python3 -B <新root>/verify_hardware_http.py <新root> --evidence <.../j8-delivery/hardware-http>` exit0，0.34543595800641924秒；实际包内binary固定 **device-access disabled** loopback：7 read-only、6 refusal、2 lifecycle全pass、fail0。两进程CoreMIDI工厂/client/port/枚举/connect/send/accepted计数全0，accepted writes0，SIGTERM/SIGINT owned-ready清理通过，新进程new epoch。outside-http.log与hardware-http/http-verification.json、device-access jsonl。
- 上一checker中包内SDK `surface_control_diagnostics capture` 与 `verify` 各实际执行一次，anonymous token pipe(/dev/fd)、无token文件/argv，**capture exit1、verify exit1均为link_disconnected预期**；capture_integrity=verified_recorded_invariants，diagnostic_status=incomplete_or_failed，不当实体通过。只见surface_control_discover/snapshot，verify没有新增RPC，authenticity_verified=false、physical_qualification=false。原件hardware-http/shared-diagnostics-cli.json、disconnected-capture.json、disconnected-verification.json。
- `python3 -B <新root>/verify_simulation_delivery.py <新root> --evidence <.../j8-delivery/simulation>` exit0，0.7195517499931157秒；四fixture逐项：v1 15P/0F/25原scope skip；v1.1 17P/0F/48skip；v1.2 27P/0F/56skip；v1.3 29P/0F/68skip。all-profile diagnostics因2个unknown controls，真实exit1/incomplete_or_failed（不掩成完整），observed explicit subset4控制exit0/bounded_complete；两者software-diagnostic-only、physical_qualification=false。outside-simulation.log与simulation/simulation-summary.json。

两层runtime SDK ZIP成员都不含surface_control_testing、ControlSurfaceKit或SurfaceDeviceConformance；test double仅单独test-support ZIP，Kernel provenance哈希不等于混入runtimeSDK。逐成员、ZIP SHA、两manifest/allhash/INDEX新增对象、包外原始报告及source前后身份都保 **j8-delivery/final-proof.json**。验收后HEAD=origin=559且status空；没有触及源树/旧交付/设备状态。没有把describe/fake/disabled诊断叫实体资格；未tag/Release、未写Pipe，监督统一做唯一追加并明确不要求Pipe现在采用。

与F/H全部可见变更已在上一正式J8准备节完整列出（含其他窗口GUI授权迁移、库/macro/arm/bridge/打包等），本节交付沿用该清单，不隐去GUI不兼容或把内部native算法误称已抽J3/4。

### J8 发现与静态contract字节口径更正（监督/lead独立核，2026-11-16）

此前C部分补记/消息将8c75简称“实际session固定编码发现”不够准确，现明确纠正，旧文字不重写：**test_frozen_discovery.py实际执行的是binary `--describe`，取其discovery对象，再用Python sorted_keys+compact JSON得到SHA256 8c75f0937e4786bdcb3054cf5c0672edd200159fa55205b49cf47b9528113066，与冻结published benchmark逐字节比对；它不是抓实际HTTP session或原wire字节的实测。** 该测试/fixture从295至559没变，RPC discover与describe调用同一controls.discovery，但不能因此外推任意HTTP JSON键序固定。

另外**H4796与新559的simulation/control-contract.json静态文件**均42006字节、单行非pretty，raw bytes因448处nested object key序不同而不相等；JSON tree与完整canonical对象相等，独立证明`build/j-main/supervision/c-static-contract-order-proof.json`。原JSONEncoder()未设sortedKeys、packager原样保存stdout，两段源码H→J均无formatter/序列化更改，不改新包/旧H/原测试以追求raw顺序。这个新件格式事实要与8c75 benchmark、20本仓fixture原byte保持分别列出，不能用semantic tree相等冒称静态文件raw相等。

J8配额口径补充（监督逐源码核）：包内verify_simulation_delivery.py启动simulation显式带`--write-limit 10000`，四fixture合计88pass/0fail及其原scope skips是在该显式测试额度下完成，**不是默认60/s吞吐验收**。没有更改产品默认配额、包、测试或重跑；默认配额/限流行为由原单元与完整HTTP/精确CI覆盖。hardware-disabled checker零accepted writes也不证明实体吞吐能力。


## J轮最终补证：旧4d HTTP基线与交付口径收口（2026-11-16）

本节补齐开工时未本地另跑的完整macOS HTTP基线：**这是收尾阶段一次补跑精确旧4d基线，不是开工当时实跑，也不是新559测试。** 原起点Swift391、Python164已有原始报告，本次不重复。旧精确CI43837884752成功113秒（09:14:01Z→09:15:54Z）；其Linux HTTP75项为54pass/21平台skip，macOS仅hardware_service 6pass/1旧attended skip与offline 6pass，不能将该旧CI说成macOS完整75项基线。

补跑来源为 `4d8501f821c1e9d6b9d8d010373f5d146308fec6`，tree `2717a18a6db2857ff4ee0b713a16cf6cd6778b53`，由git archive导出到 `build/j-main/c/baseline-http-source/`；根无.git、不建分支/worktree、不初始化仓库。archive TAR SHA256为 `fd143d721735a4cdaad3c478b87389ec0bff827da1d37d47791dfd82da96329d`。`baseline-http-evidence/archive-source-manifest.json`列355个原Git blob、mode、SHA256；监督已独立逐355文件核Git对象与运行后文件全同，三个旧binary也逐一独核，证明在 `build/j-main/supervision/c-baseline-http-personal-proof.json`。

旧受管脚本按原锁 `83247ee4a70ed9e366e8653137e5f762144b294d` 获取独立干净SurfacePlugins依赖；不借当前SP12ba/Kit655或当前559 binary。原argv/cwd/exit/时长逐项列 `build/j-main/c/baseline-http-evidence/ledger.json`（全部exit0）：

```sh
# cwd=/Users/ethan/Documents/AstroController/build/j-main/c/baseline-http-source
python3 configs/surface_plugins_dependency.py ensure
swift build --package-path /Users/ethan/Documents/AstroController/build/j-main/c/baseline-http-source --build-path /Users/ethan/Documents/AstroController/build/j-main/c/baseline-http-source/build/independent-debug --jobs 2
swift build --package-path /Users/ethan/Documents/AstroController/build/j-main/c/baseline-http-source --build-path /Users/ethan/Documents/AstroController/build/j-main/c/baseline-http-source/build/independent-debug --show-bin-path
python3 -B configs/run_python_workflow_tests.py --suite simulator
```

ensure 7.555091625021305秒、独立Debug构建35.70065366697963秒（Swift输出33.36秒）、show-bin-path 0.6203521669958718秒、完整HTTP命令33.07445545803057秒。原日志分别dependency-ensure.log、build.log、bin-path.log、full-http.log；后者明确 **Ran 75 tests in 32.935s，OK(skipped=1)：74pass/0fail/1原attended实机skip**，SHA256 `1c64d68b7632d3cac4b222a94d2b2bd4c65878a9e3cf509aefffe16e81343ff8`。没有重试当前失败、没有打开attended环境或连接实机。

HTTP使用显式旧binary环境，下列路径完整前缀均为 `/Users/ethan/Documents/AstroController/build/j-main/c/baseline-http-source/build/independent-debug/out/Products/Debug/`；对应 `old-binaries.json` 保存全路径/大小/SHA256：

|环境变量|该前缀下文件|SHA256|
|---|---|---|
|XTOUCH_SIMULATOR_BINARY|XTouchSurfaceSimulator|c95110f912d46d6e4f7d0ad787ce577655466749f9cb0ed082a871e920fb2905|
|XTOUCH_HARDWARE_BINARY|XTouchSurfaceHardware|1ec93df133b9f6ce3e4cf953f37b5a2475e0abed0dccb40aadd1d82d7a77e78e|
|XTOUCH_GUI_BINARY|XTouchCompactApp|aa07203242a0f4a5d5c410f593e963d2609338e107a544303fd5b329b39cd18f|

外部PYTHONPATH、获取源override、测试注入与attended环境均清除，SDK只取archive内旧832受管来源；只跑原Mock/Debug fake/disabled测试。archive源码、旧依赖与独立构建仅在ignored build内，不改新559源码或交付件。

再次固定交付范围：上节8c75是`--describe.discovery`经Python sorted_keys+compact的冻结published benchmark字节，不是实际HTTP session/wire字节实测；H/J静态simulation/control-contract.json各42006B，448处object key顺序不同、raw不等，JSON tree相等及完整canonical SHA256 `7b1298abe68b7d8b08fab586e1bed473228aa764cc1ab544626194ba8c1ef040`，原20fixture字节保持另有独立证明。包外四fixture88pass使用checker显式`--write-limit 10000`，不能称默认60/s吞吐验收。上述只精确补报告，不改formatter、fixture、额度、包或原报告，不重复运行任何测试。

最终C源码仍HEAD=origin/main=5593d7b，树干净，J2停在两宿主Contracts/Conformance正式采用，J3/J4未启动。新件主manifest SHA256 `be8f12011dd84d8344c416f212e16c05c760aac0c1d0e9d371ee9cd4b67c274f`、嵌套simulation `0cdf84867fb261eab17595eaa81b941859b136d8614f249bc65e3eec63eed7a7` 保持；此次仅追加本报告与append身份原件，不运行产品/构建/测试/fetch，不写INDEX/Pipe、不触及源码或交付。原报告前缀逐字节保持，证明 `build/j-main/c/final-report-append-proof.json`。


## J续轮 J3 起点实跑与中性归约器形状（2026-11-16）

按新用户继续指令重读根AGENTS/J-MAIN/本仓AGENTS，status+fetch后main=origin/main=`5593d7b448fb2c33ddb586badceb499a79a261d9`且clean；SP12ba、Kit655锁未变。全部新证据独立存 `build/j-main-cont/c/`，不覆盖J2原件。当前阶段只定形状，产品仍native，未开始J3影子/切换，未改产品代码或原测试。

本次实际完整命令与墙钟/exit0见 `baseline/ledger.json`：`swift test --build-path build/swiftpm --jobs 2` 11.007648665981833秒，XCTest16+SwiftTesting4/214/169(内含1原attended skip)/23，即**425pass/0fail/1旧skip**；`swift build --build-path build/swiftpm --jobs 2` 1.1714314160053618秒；`python3 -B configs/run_python_workflow_tests.py --suite workflow` **179pass/0fail/0skip**（输出11.231秒，命令11.338843124976847秒）；相同runner `--suite simulator`使用本次build路径显式三个binary，**75total=74pass/0fail/1原attended skip**（输出31.495秒，命令31.593162083008792秒）。不是引用上轮数字。format/layers/commands/diff/SPverify/Kitverify也全exit0，逐项argv/log在ledger；清除attended/fixture更新/测试注入/外部获取源环境，不接实机。

本次原场景27pass/0fail/3NA，NA仍T05/T19/T20；fixture SHA256仍546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384。独立owner仍70actions/78samples、41observations/251feedback/248transport、0diff；8golden/20steps、typed与稳定日志0diff，8generated逐字节等frozen；20本仓fixture逐SHA保持。HTTP中的冻结发现8c75固定编码断言通过，范围仍`--describe.discovery`的Python sorted_keys+compact编码，非HTTP raw-wire声明。`baseline/proof.json`保存30格状态、各golden/fixture hash及所有count；原始h10/shadow分别定向新证据根。golden测试旧输出路径硬编码，因此先逐字节备份该旧generated目录，运行后将本次输出复制baseline/golden-output再完整恢复旧目录；`legacy-output-restoration.json`证明旧文件全byte保持，未改测试、未把新证据覆盖旧J2原件。源码结束仍clean559。

实际中性形状/字段/调用顺序/影子边界详细写 `build/j-main-cont/c/j3-native-shape.md`，已发监督/K。候选公共runtime必须真正接管：binding target lookup索引、context更替/route transition及旧scope admission、pending physical-role IDs和cache-validity inventory与exact revoked/cache IDs；切换后不能保native同类Set或原算法继续裁定。参数值/typed desired与sent payload字典仍唯一nativeowner。触摸continuity、实体A/B证据、mismatch、motor/PC/explicit recall以及J7 canonical revision/late-IO receipt revision全保适配层。soft-bank变更保真实touch/observedLayer用于门禁，不能混同display cache清除；physical connect(false)零输出，simulation connect(true)原顺序单独保留。

发现待裁定的真实差异：C旧routeChanged仅connected/inputID/outputID/transportGeneration，不比较name/origin，而K根据B事实拟包括name/origin。已向监督提交用显式generic semantic RouteIdentity与完整captured provenance分离的方案；不能静默加强C原谓词或放宽影子字段。监督批准形状后才改产品接影子，正式切换仍须B先完整推CI绿。


## J续轮 J3 完整影子交审（2026-11-17，未切换/未提交/未推送）

监督准按K本地完整对象接线；当前受管锁c6c76c8ce31973c6891141e5d6144b68417bea7c，随后K精确CI43903430796双平台成功61秒，已远端可达。SP仍12ba。产品行为仍由原native Set/字典有效性/first-match/route谓词决定，Kit只是独立被比较对象，未越过B先切推CI或root审影子门。所有新证据在 `build/j-main-cont/c/j3-shadow/`，先前J2与本续轮起点均保留。

### 独立性与字段边界

这次不是拿J2 nativeAction/typedAction两驱动都调用同一新Core当抽取证明：每次实际Core操作内，原pendingMotor Set与Kit ContextResourceIndex分别持独立状态，同一个insert/coalesce/remove/removeAll/query输入推进；原三类sent-cache字典的有效key集合与Kit各自Index同样独立。原ParameterEngine.configuration.assignments first-match与Kit BindingContext独立查找，连opaque targetReference（原assignment位置）与实际action结果都比，参数/动作值仍唯一native configuration。Model原route-change谓词对比Kit ConnectionState.apply、原发送scope的route分量对比完整captured/current Kit semantic snapshot；其他auth/layer/mode/触摸与最后transport pin门仍原native。Kit不是由native将要撤销的答案反填。

recorders是每owner初始化的独立只读内存sink，值owner复制时可共享诊断sink但不共享Set/字典/Kit reducer状态；不含权威参数/门禁状态、不读env/clock、不写文件、不调用外部代码。所有真操作包括原全量都执行双leaf，测试层才导出raw。J7 canonicalSessionRevision四入口、authority前真实physical发布/拒绝不重播旧batch、lateIO revision cutoff源码逻辑未改，原安全用例完整通过。

比较字段：pending/cache mutation前后精确IDs、非空撤销IDs、consume是否命中、captured scope每字段（实际hostLayer/bindingGeneration/authorizationRouteGeneration、协议TX/RX/lightProtocol及受信planning已知source/endpoint；低层未知保nil），binding targetReference与完整action、配置context代次/changed、route输入/输出ID与真实transport generation/status。scope不含per-input facet或observed层知识，已知provenance从真实prepare元数据捕获并随coalesce更新，不从当前连接回填；不把未知变NA。现有J2完整feedback/transport/观察/ID/时间比较与8golden原断言照旧。

唯一数学集合表示：原Set pending与字典keys没有发送顺序，因此按原public getter的numeric-sorted比较集合成员，scope对应同一稳定ID；Kit注册顺序原样留在每条scope-inventory input中，没有抹掉。**所有真实feedback/transport数组、release触发发送次序、重复多重性、ID与时间都未排序归一或忽略。** C route固定公共IDs/gen/status，extra为空；完整端点name/provenance仍原connection/事件保存，cosmetic变化不制造新失效。原physical-role字符串switch移到Models值类型property、旧NeutralProjection代理，不复制mapping或打破runtime→device边界；layer checker保持0错误。

### 原始逐步记录与真实非空路径

`shadow/j3-context-leaf-shadow.json` **82,176条**原native-vs-Kit独立leaf比较，全字段字符串逐行相等、0差异；SHA256 `83f238434087a31b2eddb54f34114764a5c0c573bcf11f272708e3fb25d78d2a`。它涵盖所有适用场景的真实owner操作，不是由结果表倒填；`proof.json`按26种operation逐项计数、给非空撤销/cache样本的row_index与完整内容。原70actions/78owner-state样本的J2完整比较仍41观察/251feedback/248transport、0diff，单独`shadow/independent-shadow.json`，不把这个旧pair本身冒充新的独立算法证据。

8golden的既有typed/stable日志与20步原byte断言全通过；另外在同一真实golden owner中取独立leaf **7,182条**，全部相等。`golden-output/golden-shadow.json`新增j3_context_leaves仅证明输出，不改旧断言/场景数据；8generated逐字节等当前frozen及起点559。新增定向6份raw共 **4,581条**，分别真实deferred/cache生命周期、binding查找/代次、physical evidence、cosmetic/real route reentry、authority touch与binding reentry，全部相等。上述保存比较合计 **93,939条**，不是93,939个场景步骤。

### 新增方法与失败证据口径

新增5个Swift方法：Core actualDeferredAndDisplayRegistriesShadowExplicitSameContextAndReconnect（真实先2后1再coalesce2，numeric getter[1,2]，同层操作真实撤销，重复physical connect(false)均零输出且保touch）；bindingLookupAndRevisionShadowAllPhysicalRolesWithoutBorrowingValues（所有原assignment，动作与空查找，metadata edit不升代，loadConfiguration才升）；contextInvalidationRetainsPhysicalMismatchAndOldLayerReleaseSafety（正B证据/旧A release/同A重选仍mismatch，显式recall零motor）；App neutralRouteShadowKeepsCosmeticDescriptorsAndRealStaleBatchRulesSeparate（同IDs/gen的name/provenance变化不撤旧意图，真正route在发送内更替后截断旧batch）；neutralContextShadowCannotCommitOverCallbackBindingOrTouchMutation（两分支均staleContext、保touch和canonical值，后续显式recall不能发触摸fader）。无旧方法删除或改名，无旧断言放宽；H10/golden只加取审计数据与相等断言。

本块是抽取验证，不声称修复既存产品缺陷，因此没有伪造旧559业务红。最初新测试`#expect`包tuple-keypath allSatisfy产生Swift宏编译错误，日志shadow-core-targeted.log，改为先求普通Bool再expect后通过；另初次layer checker指出runtime调用device projection的逆边，已通过上述值身份搬移修正而非放宽角色边。它们是开发中间候选错误，不冒称原产品红证据。最终原始定向raw取本次完整全量，不拿早期编译失败当语义失败。

### 完整全量与当前阶段

同次 `ledger.json`十项全exit0，实际argv/cwd/耗时逐项可核：`swift test --build-path build/swiftpm --jobs 2` **430pass/0fail/1原attended skip**（XCTest16；SwiftTesting4/217/171内skip1/23），命令119.14151316700736秒；build 1.7218927500071004秒；workflow **179/0/0**（输出11.392秒，命令11.5141552920104秒）；HTTP **75total=74pass/0fail/1旧attended skip**（输出42.967秒，命令43.07118299999274秒）；format/layers/commands/diff/两受管verify全部0。HTTP三binary显式指本次Debug构建，路径原件binary-paths.json，不指旧包。所有新原始日志保同目录。

场景仍 **27pass/0fail/3NA(T05/T19/T20)**，78原expect全过，fixture SHA546fbc2a...3384；20本仓fixtures逐SHA未改，8c75冻结`--describe.discovery`固定编码测试通过（非HTTP raw-wire声明）。旧硬编码golden输出目录再次按备份逐byte恢复，证明legacy-output-restoration.json。`source-manifest.json`保存本次受测所有源文件SHA与changed列表，candidate.diff含新增未跟踪文件完整diff；未提交/切换/推送，不开始J4。

影子阶段完整反射诊断有明确成本：Swift从起点11秒到119秒，H10 raw约204MiB。原件保留，不忽略字段压绿；正式切换后必须删除生产旧leaf并去掉默认诊断保留，旧oracle只放Tests，避免长期GUI无界诊断存储。root已明确此收口要求。当前只交本次完整影子待监督审，仍须B正式切推精确CI绿之后才轮到C。

J3影子非空路径补摘要（只读解析原raw，不重跑）：跨上述93,939保存比较，非空pending removeAll撤销 **7** 条、非空cache invalidation **286** 条、真实pending consumption成功 **5** 条、旧route发送scope拒绝 **1** 条；精确file/row_index/完整样本在proof.json的all_saved_true_leaf_samples。H10子集自身只有2条非空撤销、230条非空cache，不把它与包含golden/定向的总数混称。


## J续轮 J3 第一轮集中返修：全量强制差异门（2026-11-17，仍仅影子）

监督指出此前CompactContextAudit.compare只append records，原全量有大量owner未导出/断言records；**先前保存的93,939条可证零差，但仅据这些不能保证所有430用例内的未导出比较都零差。** 本轮按该具体问题补门，不切产品、不推送，不扩其它功能。相对首次shadow受测source-manifest，实际仅2文件改变：ContextShadow.swift增加DEBUG逐调用precondition；新增BuildWorkflowTests/test_context_shadow_gate.py的2项真实probe用例。两SHA及完整delta见 `build/j-main-cont/c/rework1/final/proof.json`，其余产品、原测试、锁和断言字节保持首次影子版本。

### 实际声明的红→绿，不是另造checker

新Python测试直接从真实Core ContextShadow.swift截取完整CompactContextComparison与CompactContextAudit声明，逐字节嵌入独立main.swift，只补Foundation import与调用main；用`swiftc -D DEBUG <main.swift> -o <probe>`编译，并`swiftc -D DEBUG -dump-ast <main.swift>`保真实AST。probe使用原compare方法传native="native"、candidate="other"或等值对照；无unsafe fork/全局共享sink，不在纯owner读env/写文件，不加remote或产品flag。测试artifact环境变量仅Python测试层输出证据。

**本轮返修前影子候选**（不是旧559既存产品）红原件 `rework1/gate-red.log`、gate-red/identity.json、ContextShadow.full.swift、actual-audit-declarations.swift/main.swift/AST/binary/标准输出：真实source SHA2e854c8610fa302c662790da1e3bdeed9f4254e1fa38fad265bc2b36a42225e4，实际声明SHA cc44d3a53b452106ce9214dbe5c0b8e1238615bf68738a0bdefe37f8a75fbe17。旧recorder mismatch child **exit0**且输出COMPARE_RETURNED records=1，equal child exit0；新父测试实际2项中 **1fail/1pass**，失败就是“不等仍正常返回”，并非编译失败。

修后每次compare先原样记录，再在DEBUG下严格`precondition(native == candidate, ...)`；不是hasRecords检查，不改变native返回值、权限或安全语义。真实新source SHA **23a95fd2650dad314ce61cd4d7587b91dcb0844588888529fcc2c9c453f09661**，声明SHA **af189c2bd33cad837ebe96606447823450c0ca11680d8b9c7048dc1d0cc20348**。`gate-green.log`及独立green artifacts：相同不等调用 child **exit-5**，stderr明确J3 shadow mismatch，返回标记不存在；equal child仍exit0。父2项全pass。完整workflow还再次实际跑相同两probe，final/gate-workflow保源码/hash/AST/argv/binary/退出码，实际声明与最终Core source hash完全一致；没有复制一套总能成功的checker。

### 必要完整复验和未导出owner的覆盖口径

新目录 **build/j-main-cont/c/rework1/final/**，不覆盖首次shadow任何原件。ledger十项全exit0：`swift test --build-path build/swiftpm --enable-code-coverage --jobs 2` **430pass/0fail/1原attended skip**，181.19865908299107秒（本次插桩重编输出69.38秒）；build22.093366999994032秒；workflow **181pass/0fail/0skip**（原179全保+2负控），输出16.095秒/命令16.21929454198107秒；HTTP **75total=74pass/0fail/1原skip**，输出48.028秒/命令48.16268991702236秒；format/layers/commands/diff/SPverify/Kitverify全0。HTTP binary-paths原件明确本次构建，未引用旧包。

原全量每个真实compare入口现在都执行严格DEBUG失败门，所以任何未导出owner的不同都会使本次Debug进程失败，不能再静默只append。标准编译器profile补充观测汇总保在final/coverage/：10份原profile/导出JSON及各SHA；准确命令`xcrun llvm-profdata show --function=ContextAudit --counts <.../default.profdata>`与输出audit-profile.txt/identity.json。其compare入口Function count **914,819**，precondition equality闭包 **914,882**，audit构造 **1,972**。**它们只称编译器观测计数，不是精确实际操作总数；两个计数差异原因尚未独立确认，不能武断归为并行竞争丢计数。** 强制每次检查成立依赖真实入口代码、负控与完整Debug成功退出，不依赖覆盖率数字刚好相等。未增加手写全局计数器，不为统一数字重复测试，不将插桩开销带最终生产CI。

### 保存的完整raw仍严格零差及收口限制

本次H10真实独立leaf仍 **82,176**，golden **7,182**、6份定向 **4,581**，总 **93,939条精确可核保存比较**全native==candidate；原比较字段一项不删。所有operation计数/fileSHA/完整非空样本file+row_index见final/proof.json。非空pending撤销7、非空cache撤销286、真实consume5、旧route拒绝1仍成立；这组精确保存比较与上面的编译器观测计数分别列出，不混称全量精确次数。原J2 pair70actions/78samples、41观察/251反馈/248transport仍0diff；30格仍27pass/3NA(T05/T19/T20)、fixture SHA546f...3384，8golden20步生成byte等frozen及首次shadow，20本仓fixture SHA全保持，8c75固定编码发现断言仍通过。旧硬编码J2输出目录再次逐byte还原，有独立restoration证明。

本返修未切换、未提交、未推送；HEAD仍559，Kit锁c6绿远端可达。新完整candidate.diff/source-manifest/proof/原始日志交监督复审，等批准及B先切推CI门。正式cut必须把旧leaf与默认无界diagnostic保留移出生产到Tests-only，不把当前暂态shadow/插桩当最终运行架构，不开始J4。


## J续轮 J3 第二轮审查发现的独立前置安全修复（2026-11-17，待审，非抽取切换）

监督在最后一次J3影子集中审查指出：当前候选提前apply连接snapshot，只比changed/gen，未证明真实Published边界。进一步按监督要求对**精确旧559**做真实Combine重入，发现原产品本身有latest-route归属漏洞，监督裁定必须先独立修复，不能盲保漏洞或称J3零差。本节只交独立native fix，不混Kit新锁、index/binding接线、J3强制诊断或J4。

### 旧559真实红与来源

`build/j-main-cont/c/rework2/old559-source/`由git archive精确5593d7b448fb2c33ddb586badceb499a79a261d9、tree7fc9c2b5d35683ebe823008dc059290bb8daec24导出，无.git、不建branch/worktree。old559-source-manifest.json记录全部368个Git原文件/blob/mode/SHA；旧红运行后逐368原source SHA仍相同。两受管依赖仍SP12ba/Kit655，独立Debug build，只新增真实Combine+fake routed MIDI测试文件（SHAca4c26e65a1adf1b1d587325c8616966bd25435a2a262fd43bbe524b1897f1e8），不连接设备/GUI窗口。

精确argv/cwd/exit/源码身份在old559-red-command.json：`swift test --build-path build/independent-debug --jobs 2 --filter 'j3RoutePublication|j3RoutePermission|j3RouteCosmetic'`，exit1、62.258311290992424秒。**3tests全fail/13issues**：connection willSet订阅里同步通知inner新route12后，outer旧setter又落地11；permission willSet订阅同样actual12/model11/auth11；两者旧origin11值31被接受，最新origin12值47反被丢。cosmetic同IDs/gen，actual inner/remoteVirtual却model outer/physicalUSB；已知touch/pending与零自动发送对照成立。完整old559-red.log保原预期，不是用当前影子候选冒旧产品失败。

### native协调器及安全边界

ConsoleModel将最后收到的可信full raw snapshot作为硬件IO的唯一current，Published connection只作为UI已提交投影。notificationRevision负责latest descriptor与旧continuation撤销；hardwareRouteRevision仅比较原C固定connected/inputID/outputID/transportGeneration，和稳定完成revision分开，cosmetic-only不创造epoch/撤意图/拒IO。每轮最多16个连接通知，pending只保最新一份；超过后可见失败、关闭原continuity/显式action及MCP机构门，用外层owned Task.yield分批续，不timer解锁、不自动重放效果。保持普通非重入的permission→connection→authorization→诊断→passive connect顺序；每个能重入publication后旧ticket停，串行drain避免递归setter把已处理的新连接覆盖回旧连接。

只有真实semantic handover未稳定或其物理事实队列尚未处理完，才fence硬件发送/显式motor action，采用既有routeChanged错误/显式suppressed事件；Mock不封。硬件接收、发送pin与authority route核验看可信canonical snapshot，不看willSet中暂旧UI。旧origin立即拒，不给无来源handover消息补当前端点；handover队列最大64 envelope/256 messages，过载可见且既有运动许可关闭，已知touch保留。纯cosmetic窗口仍正常参数输入与display IO，最新metadata仍latest-only。

handover可信输入保存原envelope、mono at（nil不填）、wall timestamp、decoded map、host/prior hardware层、binding generation与原source/endpoint。只保真实物理事实，**不重放旧业务intent/feedback**；接触安全owner即时收到真实touch边沿，其他观察待对应route稳定后按原解码一次推进；新route/协议上下文过期不回填。CompactState.receive仅拆出原物理观察归约体observeDecodedInput，Session提供同一纯适配入口，没有新remote注入点/值权威。drain期间后到输入仍按收到顺序排在前一receipt之后，不让旧A观察盖掉后到B/旧A松手门；Mock收到的physical事实仅沿原独立safety/history路径，不污染Mock的层观察。

这是宿主callback/Published所有权策略，设备触摸/层/motor/PC/explicit-recall安全仍原适配，不上移Kit开关；已发布headless Schema、Provider1.0、冻结fixture、模拟发现语义未改。

### 新增8方法、红绿与中间候选限制

RoutePublicationAuditTests新增8方法：j3RoutePublicationWillSetCannotReplaceNewerTransportSnapshot；j3RoutePermissionWillSetCannotResumeAnOlderConnectionNotification；j3RouteCosmeticWillSetPreservesNewerMetadataWithoutRevokingPendingIntent；j3HandoverReceiptsKeepCapturedScopeAndOnlyRecordPhysicalFactsOnce；j3HandoverLimitsYieldAndFailClosedWithoutLosingKnownTouch；j3HandoverDoesNotQuarantineTheIndependentMockSurface；j3CosmeticPublicationKeepsNormalHardwareInputAndDisplayIO；j3HandoverObservationDrainDoesNotReplayOldLayerFactsOverNewInput。没有旧用例移动/改名/删断言。原3真red到native-three-green2.log的3P，最终native-eight-green.log **8P/0F/0skip**；完整原全量也实际执行这8项。

关键证据：old31拒/latest47稳定后正常进入；handover47只物理观察不改参数，3receipt/3observation，at42.75+wall100+原endpoint3/gen12/prior layer nil/binding0原样保；后续正常输入49和新鲜显式操作按原门走。后到正B与旧A release在观察drain中共4实际观察，最终B mismatch/显式motor零。过载20条有限真实通知链在首同步turn≤16后yield，实际latest31，MCP motor许可false、已知touch1保、自动发送0。新鲜local explicit recall按旧**逐根**规则可发送未触摸8根，但touch1零、PC零且pin只latest，不把局部touch扩成原来不存在的全局单根recall门。Mock69保持模拟发送/硬件0；纯cosmetic input64/display IO通过且route gen10不变。

保全部开发中间原件：native-three-green.log曾是我新增fence分支忘返Delivery的编译错误，随后改为既有.suppressed；native-five-green.log最后一条新测试错假设“触摸1时显式recall所有9根都零”，实际原语义是单根touch门（全局触摸门针对PC/换层）。已向监督解释并按原语义改新断言，旧全部安全断言未改/放宽，后续native-six/seven/eight日志均保，不将这些中间候选冒称旧559缺陷红。

### 受保护主仓纯树全量与WIP恢复

监督批准在主C保真实.git做纯fix树验证，避免archive H10向上发现根文档仓而错误归属revision。status+fetch确认main=origin559、index原clean；先核当前18 ownWIP路径逐SHA等已知rework1 manifest，未发现他人变动。完整byte/mode/状态备份 **rework2/wip-backup/**；只逐文件用HEAD Gitblob物化旧源，暂移自己未tracked shadow源/测试，不stash/reset/checkout-clean、不建branch/worktree；使用正规manager把两缓存锁到旧12ba/655。精确stage仅CModel/CompactState/CompactSession/新测试4路径。

完整受测index **tree d73abe865a25fba33f19a74a22bc12cd4d04aa19**；precommit HEAD559，source-manifest.json含369个真实index blob/SHA，postrun逐项同，proof.json再次逐index blob核全同。H10 host_revision诚实仍559，不能冒称“559无改”或未来尚未生成的新commit；以后commit须tree/blob同此受测对象。当前index仍精确该tree，完整diff **rework2/native-full/native-fix.diff**，SP/Kit锁仍12ba/655，不混任何J3依赖/接线。

本次ledger 12条含2个manager update及10检查全exit0：`swift test --build-path build/native-safety-fix --jobs 2` **433pass/0fail/1原attended skip**（425原pass+8新；XCTest16+SwiftTesting4/214/177内skip1/23），85.48369283298962秒；build1.5941869160160422秒；workflow **179pass/0fail/0skip**（输出13.542秒，命令13.672686833015177秒）；HTTP **75total=74pass/0fail/1原skip**（输出33.176秒，命令33.3038870000164秒）；format/layers/commands/diff/两受管verify全0。显式三binary来自独立scratch build/native-safety-fix，binary-paths.json可核，未引用archive/旧包/混合WIP binary。

场景仍27P/3NA，fixture546fbc2a...3384；独立70actions/78samples/41观察/251feedback/248transport仍0diff。8golden20步typed/stable零差，8generated逐byte等frozen及本续轮起点；20本仓fixture SHA全同，8c75固定编码发现测试过。proof.json保存各hash/count；旧J2硬编码生成目录已byte恢复。没有刷CI、无实机资格主张。

finally完整恢复18 ownWIP并合nativefix，15个非重叠原路径byte相同，3个重叠源有明确nativefix/候选publication阶段合入；untracked全部回原位置、备份原byte仍存，恢复清单在wip-backup/restored-manifest.json，受管Kit按原WIP c6正规恢复。**当前working WIP混合树未宣称是上述受测纯树**；J3候选改为临时reducer计算、实际connection store后才提交其独立published state及full before/after snapshot比较，不从native重新seed；该合并待独立fix提交后以新native SHA为旧参考另行影子。当前只交已完整验证的纯index安全块等监督审，未commit/push、未J3 cut、未J4/J6/J8。


### 独立nativefix测试质量返修：pin断言禁止空过（2026-11-17）

监督读完整fake发现sendPinned成功路径只sent.append，acceptedPins从未append，两处allSatisfy因此空数组空过；**此前这两条“只最新pin”的额外证据主张不充分，不能拿旧full433的绿掩盖此缺口。** 本次只修新fake recorder/新断言与诊断输出，不改3个生产blob、原3旧559红、任何既有测试或产品门。

先保纯测试质量negative：只加nonempty/count==sent.count断言、仍保遗漏recorder的fake，实际2cases fail/4issues，pins0而sent10/8；原件pin-recorder-quality/red-recorder.log、red-recorder-command.json、AssertionsOnly.swift。此非产品红。然后在真实sendPinned guard成功后实际append(inputID,outputID,generation)，每个声称pin正确的case先验acceptedPins非空、count等于全部sent（raw send绕pin也不能空过），再验最新inputID/outputID/generation；不只比generation。

必要8cases复验exit0，命令/旧12ba+655独立archive源码范围在green-eight-command.json，5.639629042008892秒；**8P/0F/0skip**，输出0.020秒。实际raw诊断：receipt case pins10/sends10，每一tuple **(3,3,12)**；overload case pins8/sends8，每一tuple **(1,1,31)**。完整green-eight.log保所有tuple，非估算/空集合真值。test SHA256 dd0a32a7fed1e39e893abb04b7a8a47571d7d87592b30c9e234863eab964cec4。

按监督批准不无因重跑全量：生产三个blob逐SHA仍与已完整433P/1skip、179workflow、74HTTP/1skip受测tree d73相同，proof记录source SHA；新强断言仅必要8cases复验。**最终独立staged tree更新为8da401ee574df23dc677b35be78c644457e49993**，相对d73唯一变化是新RoutePublicationAuditTests文件，不能继续将d73称最终tree。精确final-native-fix.diff、369项final-staged-source-manifest、final-staged-tree-proof在pin-recorder-quality/，两锁仍SP12ba/Kit655。当前18个J3 WIP恢复/合入证明不变，stage仍只独立fix4路径，未commit/push，等监督复审。


### 独立nativefix已审提交、推送与精确CI（2026-11-17）

监督复审准仅stage4文件，提交前status+fetch确认main/origin559稳定，index tree精确8da401e；Conventional提交 **a5324f73f908146bb7b1a4310d4d8385e22488c7**（fix: preserve latest route during connection publication），commit tree严格 **8da401ee574df23dc677b35be78c644457e49993**，369个提交blob逐SHA等reviewed manifest。原HEAD559+fix的受测身份与生产3blob同字节映射都保committed-identity.json，未把precommit full报告冒称在新SHA实跑。正常push origin/main成功，没有混J3Package/锁/接线，commit仍SP12ba/Kit655；18个J3 WIP及备份保留，working tree dirty是已知影子，不叫交付clean。

精确新CI **43924681598** completed/success，head严格a532，app-macos/core-linux均success；created **2026-11-16T18:02:47Z**→updated **18:05:39Z**，整套 **172秒≤300**，含队列/清理，不rerun。ci-final.json、ci-summary.json、ci-full.log在pin-recorder-quality/，监督另独核supervision/ci-c-publication-fix.json。此前progress响应为滞后状态，不把其181秒elapsed当完工耗时。

此为独立前置安全修复，不是J3cut。后续旧参考改为a532，不拿against559的旧93,939 raw冒新边界证明。最终Kit545ba46c3cb5298663c3dd12e53604a5a68da7a0已另核精确CI43913657635双平台success，17:00:12Z→17:01:11Z整59秒；kit545-ci.json原件保。按监督后续指令只在未提交影子WIP升545重出完整published snapshot/负控/全量，仍须B先切推CI绿才可C正式切。


## J续轮 J3 正式切换交审（2026-11-17，本地commit，未推）

### 最后影子基线是a532，不是旧559

监督确认B ffd2d40精确CI43926019570三job成功273秒后，亲读C最后完整影子原件并逐行亲核 **96,376条**全字段0diff，正式准C切。该轮目录 `build/j-main-cont/c/final-a532-545/`，HEAD/旧参考明确a5324f73f908146bb7b1a4310d4d8385e22488c7、Kit545ba46c3cb5298663c3dd12e53604a5a68da7a0，不能用以前against559的93,939替代。实际439P/1旧skip、181workflow、HTTP74P/1skip；H10真leaf82,336/golden7,182/定向等合96,376，7非空撤销/298cache/5consume/1旧route拒绝、45published-full/46previous-full/9真实Combine边界（permission/connection/cosmetic before-willSet、after-nested-receipt、stable-final）均零差。Kit候选临时计算、不提前提交，真实Published store返回后才提交独立value history/full raw；无native reseed。

本块两次集中shadow补证已分别保rework1（默认只append未导出owner不足→实际强制负门）与rework2（提前candidate snapshot/未证明publication→发现旧559真正漏洞、独立a532安全修复、重出新96376）。独立安全fix行为变化单列，不冒充抽取零差。最后影子全量/fixture/golden的完整证明及root独核在final-a532-545/proof.json与supervision/c-j3-final-shadow-personal-proof.json。

### 实际生产所有权与删除对应

本地Conventional提交 **5ee812db0342d44c1bde2c475cd1a47d8128aec7**，parent a532，tree **3ebc001c61e1adde4bfadcf53b06a88c561b8989**，25文件，working status空；提交前fetch origin稳定。全部commit blob逐SHA等最终source-manifest，committed-identity.json可核，未push、未J4。

- 原ParameterEngine.assignment first-match及native targetRef搜索从生产删除；唯一Kit BindingContext.target结果引用唯一native validated configuration内动作，不复制参数值/量化/业务定义。旧实现留Tests/*Tests/LegacyContextReference.swift的LegacyBindings。
- 原CompactState.pendingMotor Set与nativeResourceScopes诊断图从生产删除，Kit ContextResourceIndex唯一持pending IDs/3类cache validity。类型payload仍单份native字典，失效按Kit返回IDs移除；原numeric-sorted Set展示保留，feedback/release发送数组次序和重复多重性不排序。旧Set/缓存key有效性算法留Tests里的LegacyResources。触摸/pressed/实际观测freshness等设备安全Set仍native，不能当普通缓存上移或抹掉。
- 原onConnection及canonical route/dispatch的手写比较从生产删除，唯一Kit ConnectionState transitions/ConnectionSnapshot equality；候选先算value，真实store后提交，保持a532 native协调器的canonical-current-vsUI、semantic-vs-notification、bounded handover、最新IO、touch/mismatch顺序。旧route谓词和published历史只Tests/LegacyConnectionReference.swift。

静态CompactSurfaceSimulator.profile的configuration first-match**保留**：它构建冻结公共descriptor，不是每次输入的controller绑定lookup；旧发现/four fixtures不借抽取改语义。MIDI编码、实体A/B、触摸连续性、layerMismatch、motor/PC/explicit-recall、端点选择、QuickLearn等设备/host策略均未上移Kit可选项。详细映射/新设备供给清单在docs/CONTROL_SURFACE_KIT.md及loc-and-delete-map.json。

### Tests-only值参考、失败门与覆盖对应

旧资源/绑定leaf完整迁到两个测试target的LegacyContextReference.swift，二文件逐byte相同。LegacyResources/LegacyBindings/LegacyConnectionReference都是真struct，mutating existential随candidate值复制，原Set/config/published state在struct内；仅记录sink class可共享。跨Core/App最窄同包package-private协议是非public内部test hook，DEBUG状态默认nil，Release无reference字段，任何配置都不默认分配/保留recorder；reference只收同一输入、独立生成旧期望并严格核Kit结果，无权改返回值/权限/参数/设备安全。

新增3项：valueReferenceCandidateCopiesAndDiscardDoNotMutateCanonicalResourceOrBindings（candidate改变bank/binding/cache后丢弃，canonical原pending/cache/lookup/generation仍对，后续release命中）；defaultKernelOwnersAllocateNoLegacyReferenceOrDiagnosticHistory；connectionReferenceIsAValueAndDefaultModelRetainsNoReference。原6个本块J3方法与真正Combine三phase保留，旧全部产品用例不删/放宽。实际test-only强制sink仍由BuildWorkflowTests编译真实声明，DEBUG故意不等child非零、equal0，源码/AST/binary/argv保gate-workflow-corrected。并核Release二进制无LegacyResources/LegacyBindings/LegacyConnectionReference/旧Audit实现符号，release-no-legacy-symbols.json。

首切后完整检查被#require成功抓到Simulator.reset新owner丢test reference（j3-cut-final/swift.log保）：修为DEBUG下复制struct refs、按原构造输入归零/重建后安装，不从Kit结果seed；必要H10定向cut-reset-target.log 1P7.834秒。开发编译日志cut-compile/2保独占访问及嵌套require宏错误，修局部快照/宏分离，没有改变比对条件或假称原产品红。

### 切后全量与原始新参考

目录 **build/j-main-cont/c/j3-cut-verified/**：`swift test --build-path build/swiftpm --jobs 2` **442P/0F/1原attended skip**，19.969877666037064秒（XCTest16，SwiftTesting4/219/181内skip1/23）；build1.7195550839533098秒；最终workflow **181P/0F/0skip**（输出12.079秒、命令12.18488408299163秒），HTTP **75total=74P/0F/1原skip**（输出32.246秒、命令32.349897957989015秒）；format/layers/commands/diff/两受管verify全0。Release `swift build --build-path build/j3-release --configuration release --jobs 2` exit0、50.731584166991524秒（输出49.39秒）。所有精确argv/exit/时长逐项ledger.json，三HTTP binary路径独立记录，不指旧包。

旧方法/场景断言全部保：30格27P/3NA(T05/T19/T20)、fixture546fbc2a...3384；J2独立whole-owner70actions/78samples/41观察/251反馈/248transport仍0diff。真正Tests-only旧leaf参考本次保存 **88,756条**严格零差（H10 **79,278**、golden **2,782**、其余定向含copy/Defaultnil/published），每次变更核before/after全IDs与captured scopes、返回撤销IDs和cache读取完整payload，binding old targetRef/action、route previous/published/full/semantic/gen均核；数量因hook粒度变化不同，不伪称旧96,376继续复用。raw见shadow/、context-raw/及golden-output/，当前真实Kit运行描述的必要H10定向原件另在j3-cut-stage-label，1P7.845秒（仅自定义evidence product_behavior文字从native-shadow改Kit runtime，无action/assert/producer变更）。

8golden20步typed/stable0diff，8generated逐byte等frozen及本续轮起点；20本仓fixture SHA全同，8c75仍`--describe.discovery`的固定Python sorted_keys+compact字节，不称HTTP raw-wire。旧J2硬编码输出目录再次逐byte恢复。proof.json列全部逐项hash/原件；full后只有下节Python元数据exact-set修正与H10报告stage文字两个测试元数据文件改变，生产blob全同，已各必要复验，不无因重跑442或coverage。

### 包装provenance断言精确迁移：原5保留，新增5，实际10

我最初把新文件名猜作ControlBindings.swift并漏两个Boundary，曾报告“9 runtime sources”；workflow的exact set断言正确抓到1F（workflow.log原件保），**真实545模块是原5+新增5=10**。producer扫描实际compiled模块本来就列10，没有删Boundary来凑9。修正仅准确expected set，workflow-corrected.log全181P。自定义manifest integration从contracts-and-conformance改为contracts-conformance-binding-and-connection，表示本次真正采用；不改已发布wire Schema/四fixture/默认发现。

原5路径为Package.swift、LICENSE、DeviceContracts下Boundary/Capabilities/DeviceContracts三文件，原每一项精确set成员与for-each实际blob SHA检查均保；新增5为BindingContext下BindingContext/Boundary/ContextResourceIndex三文件与ConnectionState下Boundary/ConnectionState两文件。**十项全部来源受管Kit545**，如下真实SHA；四个consumer冻结fixture仍SurfacePlugins12ba账本。runtimeSDK仍只SP Python，不塞Swift Kernel或Tests-only oracle/Conformance。

|Kit545来源路径|SHA256|
|---|---|
|Package.swift|948a0bdf39a47a5d27654d03743895da6bc650f6cb00ba78bb24877ceedf4499|
|LICENSE|b67e6a2b3f149f3d0701f7aa54ee7c921071b96605a85d42667178598c2cf82b|
|Sources/SurfaceDeviceContracts/Boundary.swift|9af09dc59ce1e88b93ebd3e4a7211a28f124dfaba74e4a3b7e5f214b9f3cdd4f|
|Sources/SurfaceDeviceContracts/Capabilities.swift|0b04676f2009637cf08e6ca24081801958eed5e149874b852e6dc5c82b27eb71|
|Sources/SurfaceDeviceContracts/DeviceContracts.swift|302b429156de43462aa59e78bb060371e6078ceef4784c5159e31414b725e32b|
|Sources/SurfaceBindingContext/BindingContext.swift|d65c293f8f854cabdd5e93e357141b71e68de49af670ab39c75b9825105dcdac|
|Sources/SurfaceBindingContext/Boundary.swift|8c8cf25816738947ef5de810bf5ac064b6962e50474ad706a8bf524d4abefefb|
|Sources/SurfaceBindingContext/ContextResourceIndex.swift|599366fce6eba4eb9d93c0531f0b426e6e69cb1bbb7ff729547d990ffbcaa5ad|
|Sources/SurfaceConnectionState/Boundary.swift|ebefc95e0db7e6b65f834faf820c1b9899f4f644308a3c7e736b8059500948c3|
|Sources/SurfaceConnectionState/ConnectionState.swift|1ea981778cc246e2e17cffc9635b83f7fdfebb453af9decfd5d79fc42dc12810|

实际字段原件kernel-provenance-exact.json，严格断言diff在提交Tests/BuildWorkflowTests/test_package_surface_simulator.py，未改为subset或删除旧hash循环。

### 重复候选范围数字（同提案口径，不混同直接可合并量）

loc-and-delete-map.json按KIT_PROPOSAL原文件分组、物理行含注释/空白，a532→本cut：neutral合同171→186；binding候选508→533；connection候选1158→1410；feedback候选505→741（CompactState跨组重叠，不能相加）。DEBUG nonpublic hook也如实计行，**这些是仍留宿主的候选范围体积，不是声称每行都语义重复**；代码量增加不能假说重复减少百分比。实际已删公共leaf所有权按上述逐方法删除表列证，设备安全/业务值/IO/GUI剩余部分继续native。

Kit当前Source共 **1010物理行**：DeviceContracts357、BindingContext199、ConnectionState74、Conformance373、FeedbackPlanning7。C编译runtime前三模块合630行，tests另依Conformance373行；是模块编译范围，不声称每行皆被动态调用。B也锁相同Kit545，具体B调用范围由B报告核。没有J4调度切换。

本块已在本地完整commit供root审，根reports只追加未提交；不push、不tag/Release、不J4/J6/J8，等最终审推。


### J3已审推5ee，CI功能成功但302秒未满足预算（2026-11-17）

root亲读生产Kit唯一决定/Tests-only struct参考、逐88,756 raw程序核0diff、378个commit blob对manifest、8golden冻结byte、10项Kit545 provenance后准push。再次status+fetch稳定，normal push main **5ee812db0342d44c1bde2c475cd1a47d8128aec7**；HEAD=origin同SHA、working tree空，J3产品冻结，未自行J4/J6/INDEX/Pipe/tag/Release。

精确CI **43936462358**，app-macos与core-linux均conclusion success，overall success；但 **created2026-11-16T19:10:01Z→updated19:15:03Z=302秒**，超用户300两秒，**不能签收预算**。未rerun/手动重触发。j3-cut-verified/ci-final.json、ci-summary.json、ci-full.log、ci-timing-breakdown.json、ci-native-key-lines.txt及下载的ci-python-times-mac artifact均保。mac job298秒/Linux133秒；mac主要串行setup19、layer10、181workflow32、compile111、cache7、Swift tests52、link5、bundle17、startup5。live budget步骤19:14:56只看见296.0秒而绿，其后post/完成到302；该缺口明确，不能用job起点或更晚计时剔除queue/post。

root准独立CI结构任务，产品语义冻结，只读分析路径 **build/j-main-cont/c/ci-structure-302/PROPOSAL.md**，clean5ee/sourceSHA原件read-only-proof.json。setup代码只Git ensure两依赖再swift package dump-package，不是build共享库；layer CLI及workflow实际树用例又dump。bundle17中增量build3.63/show-bin.59，实际大头Swift app_icon解释编译11.34，不可声称又重建111秒。依赖cache确实已覆盖两锁（本次545使其miss）；build cache恢复a532，暖缓存也不能豁免302。

完整181workflow会运行临时Git、Python SDK/JSON/publisher子进程、实际root Swift manifest dump，以及私有tmp的swiftc/AST/真实负控probe；无实际native App/Hardware/Simulator服务依赖。子进程15/60秒限保持，所有原assert需保。由于真实Swiftc/manifest/CPU存在，不无证据在同VM与native compile抢锁/CPU并发。建议独立同平台validation-macos并行job承接已测brew+format10/layer10/完整workflow32（共52串行秒移出native关键路径），native保compile/test/link/HTTP/bundle/startup原全套、Linux原样；这是待root批准的结构方案，不宣称新运行已250秒。post reserve20只更严格投影检查，起点/300规则不变，完成后根仍gh核created→updated。未改任何源码/YAML/测试/预算阈值，等root裁定实施，不以只暖重试刷绿。


## 独立CI结构任务：拆mac验证lane并在运行前守门（2026-11-17，本地已提交未推）

用户300秒规则不变；旧5ee run43936462358功能success但302秒仍不合格，原log/timeline/失败预算签收状态保留，未rerun。root批准只改CI结构，J3产品语义冻结，不借此启动J4/J6。

本地Conventional commit **9fa33ea7eda5b04fbb1ac4812f1083c91c125b2c**（ci: parallelize validation before native execution），parent5ee，tree **2898fcdb643eacee1e4905b8b14f45b38336c29f**，5文件，working tree空，**未push**；此时B另一次mac queued，按root要求不主动叠加排队。旧375 tracked文件逐byte等5ee，包括所有产品/两个锁及无关旧断言，unchanged-blob-proof.json。仅YAML、ci_job_budget.py、ci_validation_gate.py、原CI预算测试的精确拓扑对应与新gate测试改变。

开工fetch成功确认5ee；提交前fetch一度SSH连接20.205.243.166:22关闭后shell继续本地commit，是我未先停下检视的流程疏漏。随即重新成功fetch确认origin仍5ee、本地父相同，无远端新语义需rebase；未push、不改写历史，实际状态如committed-identity.json。

### 命令迁移表与实际前门

|原mac串行步骤|新位置|保留的原命令/意义|
|---|---|---|
|brew+format（旧实测8+2秒）|validation-macos|brew install swiftformat ruff；python3 configs/format_repo.py --check|
|host-layer（旧10秒）|validation-macos|python3 configs/check_host_layers.py，仍同mac平台实际Package graph|
|完整Pythonworkflow（旧32秒）|validation-macos|python3 -B configs/run_python_workflow_tests.py --suite workflow，所有原181方法保|
|native compile111秒|app-macos，独立并行|swift build --build-path build/swiftpm --build-tests，不整个job needs验证|
|首个实际native执行之前|app-macos新gate|python3 configs/ci_validation_gate.py --producer validation-macos，编译cache可先保，但test/产品必须验证已success|
|Swift测试/link/硬件HTTP/offline/bundle/startup|app-macos gate之后|原所有命令原样，无always/continue-on-error绕过gate|
|Linux检查|core-linux|原所有命令原样，仅预算添加显式20秒post预留|

两mac都macos-26、Xcode26.6、同workflow SHA显式checkout ref、各自正规ensure同两锁。validation独立VM不与native争SwiftPM锁/CPU；它会运行实际swift package dump、私有tmp Swiftc/AST/严格negative gate、临时Git/JSON/Python，但不运行真实native产品/服务。app后续build/smoke代码无swiftformat/ruff依赖，仍保swift/sips/iconutil/codesign/资源/locale/source身份验证。移出旧实测52串行秒只是结构目标，**不声称新CI已250秒或预算成功**；queue/cold仍无豁免。

### Gate身份、失败关闭与等待范围

permissions仍contents:read/actions:read；token只GH_TOKEN进程内HTTP Authorization header，不在argv/报告/磁盘。构造同repo run API，核run_id/repo/current attempt，严格唯一producer/consumer名字、两job API head_sha一致且等run head_sha，任何missing/duplicate/partial-page/wrongrun/attempt/SHA或failure/cancel/skip/neutral/timeout均失败，不能借旧attempt成功。等待每2秒轮询只状态（不是重跑测试），API timeout≤15且按run.created剩余预算夹紧；达到300拒绝，等待中run/attempt/SHA变化也拒绝，既有15/60秒测试限不改。

app编译可提前，首个Swift test以及所有HTTP/bundle/startup在gate返回0之后才执行；结构测试还查native段无continue-on-error/always绕门。PR merge checkout与API head区分按root裁定：两lane明确checkout github.sha且本机HEAD==GITHUB_SHA，API同时以同run两job head_sha核一致，不把PR head与merge ref混为一物；main二者相同。CLI成功stdout仅输出repo/run/attempt/job IDs/API head/checkout SHA和实际wait_seconds，便于新CI核等待，不落凭据。

### post预留与原测试精确对应

ci_job_budget.report/CLI默认post reserve0，旧300秒deadline/API全保，旧exact300冷/暖pass与301fail测试仍原样。CI三lane都显式--post-reserve-seconds20，elapsed280+20=300可过，281+20=301必须fail；报告区分实际超300与预留不足，不谎称实际281已超300。此只能更严格，最后root仍核run.created→run.updated完整结果，post不剔除。

原CI拓扑测试仅两处literal数量2→3（budget step数量、20分钟job数量），root已明确批准这一新增lane对应；原两个CI lane及package原3个budget、所有原缓存/编译前后顺序断言保。未用改step命名/表达式躲字符串检测。新增实际gate/DAG/reserve测试如下（旧181 IDs逐一在新191中，无失落）：

- test_ci_job_budget.CIJobBudgetTests.test_post_reserve_is_stricter_without_changing_original_deadline
- test_ci_validation_gate.ValidationGateTests.test_a_new_attempt_while_waiting_cannot_reuse_old_success
- test_ci_validation_gate.ValidationGateTests.test_cli_checkout_binding_and_credentials_stay_in_memory
- test_ci_validation_gate.ValidationGateTests.test_exact_success_is_required_and_has_no_wait
- test_ci_validation_gate.ValidationGateTests.test_missing_wrong_or_duplicate_job_name_fails_closed
- test_ci_validation_gate.ValidationGateTests.test_pending_validation_waits_then_uses_same_attempt_success
- test_ci_validation_gate.ValidationGateTests.test_validation_failure_cancellation_skip_and_neutral_do_not_run_products
- test_ci_validation_gate.ValidationGateTests.test_wait_never_extends_created_at_deadline_for_late_consumer
- test_ci_validation_gate.ValidationGateTests.test_workflow_moves_complete_validation_and_gates_before_every_native_execution
- test_ci_validation_gate.ValidationGateTests.test_wrong_run_attempt_repository_and_sha_are_never_substituted

### 实际本地验证与来源身份

`python3 -B configs/run_python_workflow_tests.py --suite workflow` **191pass/0fail/0skip，输出11.705秒**，workflow-verified.log；此前190版本完整也0但后新增等待中attempt变化检测后再跑最终191是必要代码复验，不是rerun旧CI。原302的artifact181 test IDs逐项比对，missing_old=[]、new10，inventory-proof.json；**尚不将本地执行冒云端新validation lane实际执行**，新run再下载该lane per-case artifact核全inventory。

format_repo --check、check_host_layers0errors、validate_repo_commands、git diff --check全exit0；Ruby标准YAML parser核jobs精确core-linux/validation-macos/app-macos，yaml-parse.log。实际GitHub旧run jobs API已只读核run_attempt/head_sha/run_id字段真实存在，未用猜测字段。全部受测5文件SHA与commit blob一致，tested-ci-source-manifest/committed-identity保存，ci-structure-staged.diff完整。没有重复产品442全量，因产品/锁所有blob未变；下一次精确CI本来会全套。

当前仍未push，等待root审diff与新队列时机；只有新精确SHA CI全部lane成功且created→updated≤300才可签预算。不删除旧失败、原件、WIP备份，不改Scope/断言/超时来刷绿。


### CI结构9fa已准推与后续J6第一组只读设计（2026-11-17）

root亲核9fa五受测blob、375旧tracked全同、181→191 inventory保，批准必要新结构revision正常push（不是重跑旧5ee302）。本次先独立执行fetch，确认成功才进行下一工具调用；HEAD9fa/origin5ee稳定，normal push main9fa成功，随后HEAD=origin9fa、工作树空。真实新run **43942323333** created **2026-11-16T19:43:37Z**，曾queued；root后下载实际app joblog，compile/cache19:44:44前完成，validation仍queued，gate真正等233秒，到19:48:37整run300秒**fail closed**，native tests/HTTP/bundle/startup未运行、budget也fail。不是API身份bug，不能豁免或重跑；validation可能仍排队，整体终态待后续准确gh原件，未宣称任何新预算成功或J4顺序门已过。原5ee302、9fa真实等待/失败均保。

按root下一任务只读准备C J6第一组，详细 **build/j-main-cont/c/j6-retention-design/PLAN.md** 与read-only-proof.json；参考A的reports/J6_HOST_INTEGRATION_DESIGN.md、已推SP5ff（CI78秒）和B9f8只读语义，C已按当前9fa/J3新接缝定位。仅方案，不升SP锁、不写产品、不运行GUI/服务/MIDI/测试、不J4/ownedGUI/ownedvirtual/INDEX/Pipe。

拟第一组为SP5ff+SDK1.5与显式--surface-input-event-capacity1...65536双headless端到端：默认nil不添cap/tool，simulation1.3/hardware1.4七descriptor/错误/发现字节保；启用明确profile1.5+events.input_retention并注册一个readOnlyHint新parser。角色白名单仅cap开时加read，不能全局放开new name导致默认未知工具错误优先级改变；不花任何write budget，不给调用者writerID。所有init/reset/layer/endpoint重建需传同capacity，特别不能丢J3 DEBUG struct refs或从Kit结果seed；只共享已有SP历史，不再造FIFO/参数权威。

包/SDK迁移设计明确旧/current分开：C当前FrozenSDKs只1.1/1.2，保其原set/出处；独立增加真实旧1.4ZIP fixture与SHA，再为旧方法SDK1.4原断言列一对一legacy输入迁移，新增current1.5，不把全局1.4→1.5代换当保覆盖。旧四fixture/SP来源及原diagnostic schema URI/bytes不变，新1.5独立URI同时存在。默认wire版本不跟SDK版本升；current zip/member/version/manifest用明确allowlist核，不能任意读manifest就信。

B9f8的Support/NativeDiagnostics旧ZIP路径失败已纳入本设计教训：C全tracked grep **48 hits/15files**完整账本sdk-version-path-inventory.json，C无Support目录，不能假报跑B的checker；C等价包内复制的是verify_hardware_delivery/verify_hardware_http/verify_simulation_delivery三脚本。计划要求真正新包在source-tree外跑这三个checker、诊断capture+verify/两schema/current SDK1.5面板CLI与cleanup负例、CI硬件/offline对应命令、完整HTTP与retention新验证；只workflow unit+surface HTTP不足。旧attended生成路径只读确认SDK引用，不执行实机。所有这些均尚未实施/实跑，等root另放第一组。


## 独立CI集中返工：9fa实际lint红与validation Intel迁移（2026-11-17）

J6开工实际基线9fa：Swift442P/1原skip、191workflow、HTTP74P/1skip均0；但format --check实际失败：新test_ci_validation_gate.py三处E702分号（79/102/111），拆开后Ruff format还指出此前4个CI Python文件未格式化。原始j6-baseline/format.log与format-corrected.log完整保；**此前9fa“format0”报告不成立**，多命令shell后面的成功状态遮了前面lint失败，这是我的流程错误，不以外部排队掩盖。root要求先独立CI修正而不并J6，已执行。所有后续验证使用逐命令subprocess及显式exit，任何非0立即停止，ledger保每项原始exit。

本地Conventional **de4e2b8f8484d7861953874c9e21ffc3514a01e4**（ci: validate on Intel and enforce clean test formatting），parent9fa、tree **8e075041b61e37bfd8f661fed0d8a5f27d511e80**，5文件，clean未push；提交前独立fetch成功后才提交，root审后才可推。ci-lint-intel-fix/candidate.diff、commit.json、tested-manifest.json可核。

修正分两类：三处E702拆行+四文件真正Ruff格式；configs/ci_job_budget.py、ci_validation_gate.py及旧test_ci_job_budget.py AST逐一与9fa完全相同，不改任何行为/预算/断言。test_ci_validation_gate.py除实际runner拓扑case外其余方法AST全同；该case明确app macos-26 ARM保留，validation移 **macos-26-intel x64**，同Xcode26.6/SHA/锁/gate/191inventory，validation只恢复pure Git dependency cache且key新增runner.os/runner.arch，不恢复ARM native SwiftPM产物。root已取得GitHub check-run annotation确认ARM runner capacity constraints；不是仍把原因写未知。该迁移不降低原ARM native测试平台，191验证改由标准Intel运行。

官方依据（仅佐证runner标签/工具链，非声称本次云端已执行）：[GitHub macOS26 GA说明](https://github.blog/changelog/2026-02-26-macos-26-is-now-generally-available-for-github-hosted-runners/) 明确macos-26与macos-26-intel分别ARM/x64；[runner-images软件清单](https://github.com/actions/runner-images/blob/main/images/macos/macos-26-Readme.md)含/Applications/Xcode_26.6.app。

实际验证ci-lint-intel-fix/ledger.json六项逐exit0：format_repo自动修正、独立format --check、完整workflow **191P/0F/0skip（输出11.443秒）**、host-layer0errors、validate-repo-commands、git diff --check。没有产品变动所以不无因重复442Swift/74HTTP；375其它tracked文件逐byte等9fa，含全部prod/锁/其它旧断言，AST与原blob详见ast-preservation.json/unchanged-source-proof.json。

J6尚未开始产品/锁更改。已准备的真实旧SDK1.4 fixture从未tracked位置移到自有ignored **build/j-main-cont/c/j6-retention-design/SDK14-prepared/**，全部文件SHA与位置在j6-fixture-preservation.json，不删除备份，不混CI提交。待此独立CI块审推再恢复已批准retention第一组。保旧5ee302、9fa gate等待/queued/fail、baseline lint失败所有原件，不rerun/空提交刷绿，实际新CI仍必须created→updated≤300及20秒post reserve，队列无豁免。


### J续轮 C：原生 CI 标准 Intel 容量迁移（2026-11-17）

- 旧 `37e9d4b35eac0343d91dcef336aab0981d1cb142` 的精确 CI `43947525115` 最终 failure：20:13:29Z→20:24:41Z，672 秒。Intel validation success（包括真实 191 workflow 与 lint），Linux success；ARM app 20:23:33Z 才开始，gate 与 budget 按原 created 起点正确拒绝，native tests/HTTP/bundle/startup 没执行。未重跑、未取消。原件 `build/j-main-cont/c/app-intel-implementation/ci37-final.json`。这不构成完整 CI 通过。
- 独立必要基础设施提交 `67d7940`，仅 `.github/workflows/ci.yml` 和 `Tests/BuildWorkflowTests/test_ci_validation_gate.py`：app runner `macos-26`→`macos-26-intel`；保 Xcode26.6、deployment14、全部原命令与顺序/同 run-SHA gate/300 秒+20 秒 post reserve。原生缓存 key/save/restore prefix 加真实 OS+arch，依赖缓存同样按 OS+arch 隔离；没有 ARM 编译缓存 fallback。原平台本机 ARM 测试仍仅证明 ARM，未来云端 Intel 另记实际结果。冷 Intel 编译与排队风险尚未实测，不预签预算。
- 按监督批准隔离自己的 J6 WIP：14 tracked 路径恢复旧 blob，3 个新增根暂移自有 ignored 备份，共 22 文件；期间受测树真实本仓 clean，SP12ba正规 update。完成提交后22文件原字节/模式全部恢复，SP5ff再正规 update，未混入提交。备份及 before/restored manifest 永久保留于 `build/j-main-cont/c/app-intel-implementation/`。
- 每命令独立检查实际 exit：format_repo --check 0、check_host_layers 0、validate_repo_commands . 0、完整 workflow `Ran 191 tests in 13.432s / OK`、git diff --check 0；精确 argv/elapsed/log 在 `checks.json`，每项原始输出 `check-{0..4}.log`。原 workflow testcase ID 列表完整保留（AST 193 个定义，实际 discovery 执行 191，二者不混称）。
- `proof.json`：378 个其余 tracked blob 与37逐字节相同；全部 YAML run 命令原样；两个受测 blob SHA 与 commit 一致；commit.json 记录提交 tree/clean 身份。未运行产品/无因重跑 Swift。当前提交尚待监督审准 push，新 CI 实际总时长须另核。


### J续轮 C：37 注释兼容终态与67冷 Intel实测（2026-11-17）

`37e9d4b35eac0343d91dcef336aab0981d1cb142` 仅把 SimulatorMain 四行注释放进原局部函数体，执行 tokens 3018 个与de4相同、去整行注释后全部其余bytes相同。官方SwiftFormat0.62.1与本机0.64.4各跑原 Sources/Tests全部范围/原flags；Ruff0.16.4与本机0.15.17各跑原完整Python范围，所有check/format实际exit0；191 workflow通过。证据 `build/j-main-cont/c/lint-compat-fix/`，原官方0621红、两个version/全部独立stdout及恢复J6 manifest保留。它的云端终态不是全绿，见上一节672秒失败。

`67d7940915bde6d6cefadee8b5761cbc6bc0bf87` 正常fetch成功后push，精确run **43950125574 failure**，20:28:23Z→20:36:21Z=**478秒**。Linux success、Intel validation success；Intel app20:28:28Z即实际开始，setup82秒，nativecompile20:30:19Z→20:36:07Z=348秒（编译器自报327.06秒）。compile成功但whole-run gate+budget按原300秒正确闭合；native tests/两HTTP/link/bundle/startup都没执行，不能声称本run有这些验收。原生编译cache实际save保留，但不重跑/不靠暖cache把这次冷失败签绿。精确全API/完整app log/摘录在 `app-intel-implementation/{ci-final.json,ci-app.log,ci-app-extract.log}`。两AST差额为test_python_case_timing.py:28/:31父用例内动态fixture方法，非缺跑：顶层191方法与191原执行ID逐一对应，`test-definitions-extra.json`。

只读后续结构分析见同目录 `structural-analysis.md`：setup裸dump-package默认scratch.build而app缓存build/swiftpm，但CLI manifest-cache默认shared，故不能把82秒全归因重复编译；尚无子阶段计时。建议可选同scratch/cache+保默认行为/逐阶段计时，保原所有验证；原生compile348秒自身超300，不能预签此举就能冷绿。两套HTTP在gate成功/编译链接完后可与native tests独立process并行；bundle现仍调用SwiftPM，不能未经证明与test争同workspace。所有命令/timeout/断言/每子进程exit必须原保，CPU竞争真实量时。未实施任何进一步infra改动。

### J续轮 C：J6第一完整组—显式输入保留与SDK1.5（本地08018a9待监督审推）

完整提交 **08018a9cff2cd35f48ee9b382513b4964ff3a498**，parent67d，29文件。只做已经批准的组①；未接GUI/owned端点/J4、未改设备档案/资格/预设/学习/硬件验收/hostTODO、未碰Pipe或真实deliveries/INDEX。SP完整锁 **5ffbac79699505a76298172e8e6f28f7de3df88b**，Kit仍 **545ba46c3cb5298663c3dd12e53604a5a68da7a0**，经原受管Git机制正常update/verify，不编译开发检出。代码和本地包当前未push、不标签/Release。

双headless入口新增显式 `--surface-input-event-capacity N`（1..65536，重复/缺参/非法值启动拒绝），传唯一共享SurfaceControlSession的bounded历史，不持第二份参数值。仅选项出现才把原stable profile ID的version变1.5，显式追加events.input_retention和第八只读tool。默认simulation1.3/hardware1.4的ID/version/caps/七工具不变；原七请求解析/权限/预算/hold维护/hardware drain顺序保留在原else分支。新read经真实共享严格parser，所有已认证read角色都可用，零写额度消耗。reset/reconnect保配置容量、清旧历史并拒旧身份；硬件输入仍仅可信transport，display-only类型不扩到电机/PC。

Runtime SDK改1.5.0、test-support独立打包；增加旧/新诊断schema及四retention声明示例资源，均来自锁定共享源。包内三checker和通用roundtrip示例严格接受明列1.4/1.5，按manifest ZIP名/hash/嵌入版本交叉校验，拒未知/错名/改hash/嵌版本不符/多ZIP。C的三个checker均在final manifest已存在后运行，无B generator先于manifest的问题，因此没有新增manifest field/侧车，也未扩大默认contract版本。SDK/current CLI/文档库存已核；旧1.4硬断言留在真实legacy fixture测试中。

**基线与最终实际命令**（完整argv/env/exit/elapsed均有原件）：

|检查|起点（9fa实际基线，后续CI-only提交执行tokens/默认行为不变）|本组最终|日志|
|---|---|---|---|
|`swift test --build-path build/swiftpm --jobs 2`|442P/0F/1旧attended skip，19.298s命令|446P/0F/1旧skip，18.169s命令|j6-baseline/swift.log；j6-final/command-3.log|
|`swift build --build-path build/swiftpm --jobs 2`|exit0，1.219s|exit0，1.227s|baseline/build.log；final/command-4.log|
|`python3 -B configs/run_python_workflow_tests.py --suite workflow`|191P/0F，11.519s命令|208P/0F，12.883s命令|baseline/workflow.log；final/command-5.log|
|同runner `--suite simulator`，显式三current binary env|74P/0F/1旧skip，32.053s命令|80P/0F/1旧skip，runner33.813s|baseline/http.log；final/http-correct-binary.log|
|format/layers/commands/diff|基线format真实E702失败已单列修复历史|各exit0|final/command-0/1/2、format-latest/layer-latest/commands-latest；git diff --check|

所有数字从stdout计数：Swift Testing430通过+XCTest16通过=446，独立attended skip1，不把重复suite summary相加；`counts-and-frozen-proof.json`可核。最终H10原报告host_revision是precommit67d（当时有本组WIP），不是冒称080；391个最终commit Git blob逐SHA与tested-source-manifest相同，commit-identity.json记录实际tree/clean身份。

保留的失败和处置：新Core test首轮3P/1F只是fixture误把输入6当作当前业务值（显示反馈不改业务输入7），改测试输入为真实当前7以验证ignored，生产代码未为此改变，绿4P原件 `j6-core-retention-{initial,green}.log`；不冒称旧产品红。首次完整HTTP81总为79P/1F/1skip，旧GUI15秒ready超时，原因执行ledger漏GUI binary env，使test回退到未重建旧.build App；两binary SHA/大小证明见gui-binary-scope-error.json。原失败command-6.log保留，监督批准纠正受测范围后显式current三binary运行完整81总，80P/1skip。未改15秒/旧assert或重试mutation。正确binary版本与源manifest对应，不把错scope输出签为全过。

**测试对应与新增完整清单**：原191 workflow方法与原hardware HTTP7方法的AST全相同（不含helper/setUp），`test-migration.json`逐方法列出198原方法；原DeliveryContentTests、PanelDemoPackagingTests、RuntimeSDKIsolationTests继续用真SDK14输入执行所有旧字面1.4断言。新增Current同名class复制原测试体，仅新副本字面版本1.4→1.5，逐对应仍保每成员/hash/隔离/精确set判断；13新副本清单如下，另4metadata+6HTTP也逐一列出。SDK14 ZIP及test-support源于真559旧交付，locked-shared-files.zip含12ba原共享输入，全档/每成员hash/provenance独立冻结；测试临时subset Git repo有诚实新身份，不伪装12ba本体。没有旧fixture改名或少覆盖。

Tests/SimulatorIntegration/test_input_event_retention.py：

- `InputRetentionHTTPTests.test_default_has_exact_old_seven_and_strict_optin_parser`
- `InputRetentionHTTPTests.test_hardware_retained_input_uses_real_source_and_never_injects_or_moves`
- `InputRetentionHTTPTests.test_hardware_retention_is_visible_to_each_read_role_without_spending_writes`
- `InputRetentionHTTPTests.test_simulation_retention_is_visible_to_each_read_role_without_spending_writes`
- `InputRetentionHTTPTests.test_simulator_optin_lists_eighth_readonly_tool_and_survives_global_feedback_gap`
- `InputRetentionHTTPTests.test_simulator_reset_stales_old_cursor_and_preserves_explicit_capacity`

Tests/BuildWorkflowTests/test_surface_sdk_metadata.py：

- `SDKMetadataTests.test_changed_zip_hash_missing_file_and_multiple_archives_fail_closed`
- `SDKMetadataTests.test_embedded_source_version_must_match_manifest`
- `SDKMetadataTests.test_exact_legacy_and_current_versions_are_supported`
- `SDKMetadataTests.test_unknown_or_ambiguous_module_versions_are_rejected`

Tests/BuildWorkflowTests/test_panel_demo_packaging.py：

- `CurrentPanelDemoPackagingTests.test_both_sdk_archives_preserve_all_demo_sources_and_json_resources`
- `CurrentPanelDemoPackagingTests.test_reference_source_and_compact_mapping_load_from_zip_outside_checkout`

Tests/BuildWorkflowTests/test_package_surface_simulator.py：

- `CurrentDeliveryContentTests.test_generic_delivery_excludes_integrations_tests_and_host_sdk_copies`
- `CurrentDeliveryContentTests.test_kernel_provenance_records_adopted_contracts_and_keeps_four_fixtures_with_plugins`
- `CurrentDeliveryContentTests.test_manifest_follows_the_shared_delivery_convention`
- `CurrentDeliveryContentTests.test_manifest_records_contract_sdk_revision_and_every_hash`
- `CurrentDeliveryContentTests.test_manifest_refuses_a_binary_serving_another_contract_version`
- `CurrentDeliveryContentTests.test_manifest_refuses_sdk_archive_with_old_filename`
- `CurrentDeliveryContentTests.test_manifest_refuses_wrong_sdk_version_and_modified_source_bytes`
- `CurrentDeliveryContentTests.test_role_map_matches_each_fixture_subset_and_public_default_controls`
- `CurrentDeliveryContentTests.test_sdk_zip_is_reproducible`
- `CurrentDeliveryContentTests.test_shared_files_are_identical_to_the_locked_dependency`

Tests/BuildWorkflowTests/test_runtime_sdk_isolation.py：

- `CurrentRuntimeSDKIsolationTests.test_both_packages_keep_test_double_outside_runtime_sdk`

新Swift四方法在 `Tests/XTouchCompactCoreTests/InputEventRetentionTests.swift`：

- `explicitInputRetentionKeepsProfileIdentityAndDefaultContractFrozen`
- `retainedInputSurvivesDisplayFloodWhileOriginalGlobalJournalStillGaps`
- `retainedHoldExpiryIsInputWhileRenewIsSilentAndResetPreservesCapacity`
- `hardwareRetentionKeepsRealSourceAndReconnectClearsOnlyHistoricalContext`

新HTTP6原件 j6-http-retention-roles.log 6P；1025 feedback真实HTTP使旧global FIFO event_gap但独立输入cursor保留原事件，明确使用显式write-limit10000，不把此当默认60吞吐；owner/operator/display只读白名单/严格parser/stale/reset/reconnect/硬件零发送都有正反。新metadata4拒未知/歧义/嵌版本差/文件hash/错名多ZIP；旧与新两个精确版本各正向。

**回归原始证据**：`j6-final/h10` 30场景27P/3NA/0F、78断言，场景SHA **546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384**不变；`j2/independent-shadow.json`70动作/78样本/41观察/251反馈/248transport/0差异。J3 Tests-only旧leaf原始79278行各native==candidate、matches均true，所有真实入口强制门仍由原workflow负控probe执行；未改比较条件。`fixture-golden-proof.json`：旧20本仓fixture字节同67，8份新生成native JSON与冻结fixture逐byte同、共20步；已复制到本组native-golden-bytes，golden-shadow.json全部0差异。共享四消费者fixture与冻结12ba fixture ZIP逐bytes同，counts-and-frozen-proof列四SHA。固定编码发现8c75基准测试未改且通过；它是--describe discovery经Python固定编码的benchmark，不是实测任意HTTP wire。

**真实clean包及源外验收**：先本地完整commit取得诚实clean tree，再运行原 `python3 configs/package_surface_hardware.py --configuration release --output-root ../build/j-main-cont/c/j6-final/delivery-local`，exit0、Release编译器34.85s；包`xtouch-surface-1.4-08018a9`仅落ignored证据root，自有INDEX，无真实交付登记。

- 真实包内verify_hardware_delivery：源树外cwd运行，5P/0F，describe-only，无MIDI。
- 真实包内verify_hardware_http：disabled路径7read/6refusal/2lifecycle通过，0写/所有设备factory/enumeration/send计数0；包内diagnostics真CLI capture/verify均预期exit1（disconnected）且invariants verified，无实体资格。
- 真实包内verify_simulation_delivery：四冻结fixture88P/0F/197不适用项，原显式write-limit10000；不称默认60负载。全部profile诊断预期unknown expression2→exit1，显式已知scope诊断exit0，均非实体资格。三命令完整argv/cwd/exit/elapsed在outside-checker-ledger.json，日志outside-checker-{0..2}.log，所有测试报告可直接读。
- 额外 `outside-driver.py` 在源树外只导入包内SDKZIP，实际sim/hardware(disabled)显式1.5各capture+verify；前者unknown_inputs、后者link_disconnected，内层预期1且核验recorded invariants；真实模块CLI surface_panel_demo经匿名token FD对包内sim运行0.4s，exit0/complete、非空frames、cleanup_failed0、inputs/holds不变、最后fresh灯off。3P/0F，summary/完整argv、stdout、capture与verify都在outside-current-sdk。最初写driver时工作目录相对路径错使未启动，outside-driver.log exit2原件保留；更正绝对脚本路径后outside-driver-actual.log真实0，不混作产品红。凭据始终匿名pipe/内存，未写入产物/日志。
- package-proof.json逐核全部payload hash与clean前后，outer manifest SHA **4ac6c4a69cb3f78788c63cce0540f09b4a904aae8975b253b9b92cbfb7701729**（73文件），nested sim manifest SHA **deecfd5c08235545b74465a2b9eae90f05efe46a2bf810b46acc4024af21ebdd**（38文件）；均真实source080/SP5ff/Kit545/SDK1.5/defaultcontract1.4或1.3。runtimeSDK SHA **0a215f51e5b29ab5ec63c972148d4a3834467bb0111488f9220e8c23070a9e01**，与B真实package15及nested sim ZIP逐byte同，独立test-support未混runtime。

本组尚待监督完整diff/测试审查，未获准推送，故没有080推后CI成功证明。云端旧67冷失败不影响上述真实本机验收，但最终CI300门仍未满足，J4未开始；不宣称四仓最终收尾。


### J续轮 C：080监督审推与下一组只读方案（2026-11-17）

监督亲读080产品/全部测试/实际包验，独立核391受测blob、79278原始旧leaf对照、8黄金bytes、全部payload hash/SDK跨host bytes与原场景statuses后批准。再次status clean、fetch成功且origin仍67d，正常push main到 **08018a9cff2cd35f48ee9b382513b4964ff3a498**。精确新run **43954396830**，created20:53:20Z；此时仍运行，不写“CI通过”。本次是必要新产品完整组，未重跑67旧冷失败。完整API原件持续保存 j6-final/ci-current.json，终态另追加。

按要求只读给出下一组Release owned-only后端方案 `build/j-main-cont/c/j6-owned-design/PLAN.md`：在080重新定位、独立typed工厂、仅创建返回的自有端点refs、禁枚举/物理fallback、私有继承FD驱动、回执与输入观察分开、有界失败关闭、专用profile1.5/已发布ownedcap，默认1.3/1.4不变；与GUI/J4/合同扩展分开。仅提出FD接口/信号清理两个监督裁定点，没有开始实施、构建、运行MIDI或服务。引用Apple主文档说明source/destination callback线程与client自动终止清理；不把API文档当本机运行证据。源码仍clean080。


### J续轮 C：080精确CI终态（2026-11-17）

run **43954396830** completed/failure，created20:53:20Z→updated21:01:32Z=**492秒**，未通过用户300秒预算。Linux与validation success；app的compile、same-run/SHA gate、native tests、link、两HTTP、bundle、startup全部功能步骤成功，最终wholebudget失败。compile139秒，native tests147秒，link9秒；其它步骤精确时序/结论原件 `j6-final/ci-final.json`，原app日志 `ci-app.log`。不rerun、不豁免、不把功能成功称整套CI绿；后续仅只读诊断，任何必要infra变动须监督另批。产品仍clean080，Release owned方案尚未实施。


080 CI timing补充：三T24真实proxy单调时间分别9.552389908s、1.326491202s、1.324948520s（ci-h10-proxy-timing-proof.json），不支持B式每次35秒DNS主因。两个serialized H10方法实际65.089s与58.516s，Swift Testing整体137.513s，native CLI步骤147秒；其余MainActor用例出现37–59秒。尚无CPU/每阶段profile，不把调度或全字段raw序列化假说称唯一原因。全部原功能断言成功仍不抵消whole492秒失败；不rerun080，等监督独立结构裁定。


### J续轮 C：080 两项H10独立采样与缓存诊断（2026-11-17）

监督授权后，仅本机原两serialized H10，以真实current binary/原filter运行，无CI rerun、无实机、无权限请求，产品/测试源码完全未改且仍clean080。新证据根 `build/j-main-cont/c/j6-performance/`，完整可读结论 `DIAGNOSIS.md`、逐argv/PID/env/exit在各run.json。首10秒sample只部分窗口，2P/13.943秒；补完整进程窗口2P/18.600秒（5.755+12.844）、命令20.704秒，sample仅自有SwiftTesting PID17104，exit0；采样有开销，不拿两次wall差作无仪器性能结论。

完整主线程9261样本按调用树self权重逐项守恒：legacy reflection6392=69.0206%、wait1203=12.9900%、JSON383=4.1356%、legacy其它343=3.7037%、其它reflection289=3.1206%、init其余257=2.7751%、其它208=2.2460%、snapshot其余186=2.0084%。它们是本机主线程栈样本比例，不是精确CPU秒或CI比例。包含子调用的重叠init66.9258%、snapshot4.5351%另列，不相加。可直接看到MainActor同步执行的LegacyResources.check→String(reflecting:)；未证明所有云端延迟同因。T24三proxy合计1.991487625秒/两test wall18.600=10.7069%，独立分母，非DNS主因。sample完整原文/分组计数和phase原始单调时间在full-window-profile。新79278条完整raw逐native==candidate/matches，J2 70/78/0diff，H10原27P3NA/78断言，未丢记录或弱化强制门。

缓存只读实查：两受管库确为depth1 shallow，root restore_git_mtimes算法不能套用它们；树SHA/mtime样本在dependency-cache-facts.json。可考虑按库独立action cache，避免SP锁变连未变Kit也重新物化；跨SHA同blob只能用已验证namespace/remote/path+OID+实际bytes/mode的缓存输入mtime账本，不是把浅HEAD时间/截断hash当权威。metadata缺失/改blob/新删文件必须保重编译，不改来源验证。setup同scratch+manifest-cache local需核外部lock与Package.swift Python验证是否会被JSON缓存绕过，并在准确CI Swift6.3上测试；此时没有实现或预签300。更完整安全方案/风险均DIAGNOSIS.md。


### J续轮 C：独立 Tests-only 精确表示复用（6b4f933，本地待审推）

提交 **6b4f9336b0c47cb3323b3c8613b23fbb9dcad96f**，parent080，5个Tests文件。未改任何Sources、Package、锁、YAML、默认语义或原断言。开工/提交前fetch成功，origin仍080；local clean。`j6-performance/presentation-optimization/source-identity.json`逐列387个其它tracked blob与080相同；commit-identity.json核392个最终Gitblob与实测manifest全部一致。Release owned唯一未tracked WIP按hash `6b45c5e601d2f7c76f377c5e54641c90cf2685d5e65945ecfffa6130dc361286` 移到 `j6-performance/owned-wip-backup/`，manifest/原件保留，不在本提交，待独立组恢复。

仅两个Test target的LegacyContextReference字节同副本增加展示catalog：Data完整字节键，含编码版本/类型tag、数组数量和顺序/重复、Int全部位、String原UTF8长度+字节、optional presence、scope全部8字段与endpoint全部4字段、mutation各case/ID/完整scope/optional payload。不是String语义==或hash-only命中。每个字符串miss仍调用原 `String(reflecting:)`，hit只复用该原输出；1024 entry与1MiB界限满后仅停止复用，继续反射/比较，不跳步骤。route full evidence与LegacyBindings原算法尾逐byte不变。CompactContextAudit.compare及precondition/记录getter代码片段也与080逐byte相同；每次compare仍入完整有序原记录。缓存只持纯展示，不能影响值owner/授权/接受或返回值。

新增Core4方法（全绿）：

- presentationKeysUseRawUnicodeOrderMultiplicityAndNilTags：NFC/NFD语义相等但原UTF8不同、长度歧义、数组顺序/重复/空值、nil与unknown区分。
- presentationScopeKeyMissesForEveryFieldAndEveryEndpointField：逐字段变化都miss，并用真实Mirror字段清单阻止未来字段静默漏键；4个endpoint字段完整。
- presentationMutationKeyIncludesCaseIdentifierPayloadAndAllNumericBits：case/ID/optional payload及Unicode完整；本scope无Double字段，另以同uint位型primitive验证±0和两NaN payload不被canonical化。
- presentationHitsPreserveEveryComparisonAndCapacityOnlyDisablesReuse：200表示请求仍100完整compare；1024容量满后的值仍继续format并返回精确原文本。

真正误命中负控不是假checker：临时在**实际新DTO**两副本故意漏掉endpoint.connectionGeneration，单跑上述scope测试，真实1失败/4issues（错误命中返回旧文本且formats16而应17）；fault/correct完整源码、argv、SHA、exit在negative-omit-generation/。finally两副本逐SHA精确恢复，最终全量绿。最初新单测有remove缺id label编译错误，new-unit-initial.log保留；仅修新用例调用标签，不冒称既存产品红。

原Python gate两方法AST保留，新增cached equal/mismatch两方法；同实际audit声明源编译探针，equal/memo-equal exit0，mismatch/memo-mismatch真实异常-5，未返回COMPARE_RETURNED。最终probe完整源码/AST/编译SHA/argv/四exit在final/gate-probe；不是独立永远成功的检查器。新增H10只另写presentation-format-counts.json/打印计数，原输入/执行器/所有assert/78步/比对/原报告shape不变。

**无采样受保护A/B**（controlled-ab/proof.json）先逐byte保存自己3个tracked测试文件与新unit，再仅恢复这3份到真实080 blob并暂移自己新unit；原两个H10执行后finally全部恢复并核SHA，再执行优化版本，未用stash/reset/worktree：

|原两H10|原080，无sample|memo，无sample|
|---|---:|---:|
|controllerRegression...|3.490秒|1.792秒|
|independentNativeAndTyped...|7.558秒|3.918秒|
|测试整体stdout|11.049秒|5.711秒|
|命令含各次重编译|26.698秒|14.315秒|

测试总wall减少5.338秒；命令含不同编译工作，不能当纯执行比率，更不能推算CI必绿。首次带sample的18.600秒只作profile，不拿它混比。H10第二方法实测可复用表示请求 **422976**，真正原reflection builder调用 **19830**，保留其它未memo的小量反射。原算法相同/请求点一一替换；此计数针对eligible展示请求，不冒称所有Swift reflection调用总数。

四份**完整原始**报告（H10 raw/results、J2 independent-shadow、79278行J3 leaf）在A/B以及最终全量都逐字节相同，原身份/时间不做事后映射；前置两次原080 profile运行之间同样四文件byte同，现有真实输入工厂已稳定。complete-equivalence-proof.json列完整SHA/大小与不变代码证明，全部原始文件均保留。最终仍70动作/78owner样本/41观察/251反馈/248transport/0差异、79278行每native==candidate/matches真、H10 27P3NA/78断言。

**最终完整命令**均独立真实exit0，精确argv/env/elapsed在final/ledger.json：

- swift test --build-path build/swiftpm --jobs2：450P/0F/1旧attended skip，命令12.3776秒。
- python3 -B configs/run_python_workflow_tests.py --suite workflow：210P/0F，stdout12.850秒/命令12.966秒。
- 同runner --suite simulator，显式current GUI/Hardware/Simulator三binary env：80P/0F/1旧skip，stdout33.537秒/命令33.633秒。
- format_repo --check、check_host_layers、validate_repo_commands .、git diff --check各0；另官方SwiftFormat0.62.1全Sources/Tests原flags、Ruff0.16.4原完整check+format范围各独立0，cloud-lint-ledger.json及三log。
- 原8份新生成native黄金JSON与冻结fixture逐byte相同，共20步；final/native-golden-bytes保原件。26个080 fixture文件完全未改（原20历史+J6刚加6个SDK14资源），原固定编码8c75发现断言通过。final/proof.json逐列SHA、实际count；不把这项说成任意HTTP原wire固定。

完整受测源码仍precommit080+明确Tests patch；最终6b4的392blob全与tested manifest同，因此H10原报告host_revision=080如实是运行时HEAD，未冒称当时已是6b4。产品/包/依赖代码全同080，无须无因重建包/交付。未push6b4，等待监督完整diff/负控/raw/测试审准；现无该提交的推后CI。080旧492秒失败仍保留，不rerun、不用本机提速预签300。


### J续轮 C：6b4审推与setup本机子阶段诊断（2026-11-17）

监督独立复审392受测blob、387无关blob、四大raw逐byte（J3rows原件156852648字节）、8黄金与所有新增负控后准推。再次status clean、fetch成功，normal push main到 **6b4f9336b0c47cb3323b3c8613b23fbb9dcad96f**，精确新run **43963349245**，created21:45:48Z。此时尚待终态，未称300预算通过；不是rerun080。

按监督新任务只用外部observer委托原setup.main，未改任何repo脚本、源码、缓存策略或跳任何verify；explicit脚本/完整stdout/stderr/report在 `build/j-main-cont/c/setup-phase-diagnostic/`。实际Xcode27.2/Swift6.4.2/ARM（CLI完整version在local.json），与云端Xcode26.6/Swift6.3.3/Intel不同。真实setup总1.072192秒；ensure_local_build_environment0.000010、load_app_build_settings0.000188、validate_commands0.002989、SP ensure0.018505、Kit ensure0.020262、原裸swift package dump0.955587秒，所有exit0。两受管目录inode/HEAD/clean/shallow前后同，inprocess manager materialize/fetch均0，复用成立；原bare dump未加-v，manifest缓存是否命中unknown，不臆测。原stdout验证/ready两行保持，marker成功hash cff3adb...与观测前原值同。source clean。

observer首尝试SimpleNamespace漏DEVNULL属性，停在dump调用前并使原setup按失败语义不留成功marker；原件在attempt0-observer-error，明确只是观察器错误。更正为透明属性代理后完整exit0，marker恢复原成功hash；未掩盖失败或拿首轮当完整setup测量。两次均无产品启动/实机。本机没有复现82秒，无法从该结果确定云端瓶颈；后续可另批显式phase-report工具flag在真实云端计时，默认stdout/marker不变，缓存策略仍不擅改。


6b4精确新CI终态：run43963349245 completed/failure，created21:45:48Z→updated21:52:10Z=**382秒**。Linux、validation success，app全部功能步骤成功，仅最后wholebudget失败；未rerun，不签300。app setup36秒、compile56秒；same-run validation gate21:48:01→21:49:57真实等待116秒，native测试随后才执行。完整API保存presentation-optimization/ci-final.json，日志另存，后续只读分解，不豁免等待或靠本机表示提速预签整套。


### J续轮 C：独立四任务 CI DAG（d51e195，本地待审推）

提交 **d51e195df00f5c5d61ee99fc09cc2034e01fada7**，parent6b4，5文件；status clean，开工/提交前fetch均成功、origin仍6b4。未推送、没有本提交CI绿声明。所有Sources/Package/锁/fixtures/原产品语义、Swift展示优化原件都同6b4；仅YAML、新CI helper、对应Python测试。`ci-preflight-dag/proof.json`独立列389无关tracked blob同父、旧210 test IDs完整保；tested-source-manifest.json与commit-identity.json核394最终Gitblob全同实测。owned草稿按0560ebb6280beddfe2729bd82f87de00975576f75af60b39ad08d00a9bffdba5及mode移入ci-preflight-dag/owned-pause/，原件/manifest保留不混提交。

来源是6b4精确382秒失败：两个Mac都及时启动，preflight原生产边界前还串行等待workflow73秒，使app gate等116秒；不是retry旧CI、不是改变计时起点。Linux完整job逐byte同父，普通Release/package.yml的三lane也全未改。

|原命令/门|本次精确位置|
|---|---|
|validation原brew install swiftformat ruff、format_repo --check|preflight-macos，helper内先brew成功才lint，与完整setup同时启动|
|validation原完整setup_local_project.py|preflight-macos，原argv原函数全保，无省verify/dump|
|validation原check_host_layers.py|preflight-macos，两个独立分支join全成功后执行|
|validation原完整Python workflow suite|workflow-unit-macos，原210全保，另含本组10新case|
|该unit的环境准备|独立同SHA/full history/Xcode26.6/工具链/root mtime/两受管库cache+完整setup，cache只restore不加writer|
|app原setup/compile|原样可与preflight并行|
|app原完整swift build --build-path build/swiftpm link-all|原argv唯一一次移到compile阶段、cache save前、gate前；纯链接不运行产品|
|app原API gate|显式固定producer改preflight-macos，仍等同run/attempt/SHA的整个job completed/success（含post），没有可关选项|
|app全部native/两HTTP/bundle/startup/manual诊断|全部仍gate后，HTTP与bundle均保串行，没有新prelinked mode/编译flag|
|原per-case日志|workflow unit与app原各日志/每case时间全部保，preflight新增两个子命令原始日志和工具identity|
|预算|CI精确3→4个mandatory jobs，各300+20 reserve、run.created起点不变；package仍3且原断言保|

AGENTS的“setup before plugin actions”保；unit实查确有真实Swift package dump、swiftc actual声明编译/AST/异常负控、两库SDK源与metadata读取，所以unit仍完整setup，不能只跑两个ensure绕D9/metadata。unit源码不实际调用ruff/swiftformat，只静态断言这些命令，因此不装brew也保完整测试。四job最后都成功且整体created→updated<=300才签收/交付；unit并非可选，不会因app先通过就提前签收。

新 `configs/ci_preflight_parallel.py` 固定Xcode路径，前后记录Swift/Git/Python selected/resolved路径、实际exe SHA、version，以及xcrun解析出的固定Xcode Swift SHA；任何变化使整个preflight失败。实际command argv仍原3条，每条独立stdout+stderr日志/原exit，setup失败不会被lint0遮盖，brew失败不伪称lint已跑，launch失败仍join另一分支，早期异常默认失败。报告只白名单工具身份/argv/状态/时间，不dump环境/凭据。默认原setup脚本/stdout/marker和cache策略全无改动；这不是尚未实施的 --phase-report（子函数分解另案）。

Homebrew主来源说明这两公式没有Git/Python runtime依赖（[swiftformat](https://formulae.brew.sh/formula/swiftformat)，[ruff](https://formulae.brew.sh/formula/ruff)；2026-11-17查），Swift仅用于前者source build、Rust用于后者source build。仍以真实新CI的前后exe身份为最终证据，不能只靠文档或fake试验保证安装结果。没有在用户本机运行全局brew install；本机Xcode27.2而CI固定26.6，CI helper真实并行耗时/身份还须新run测。

**测试对应**：原210用例ID都保留。CIJobBudgetTests.test_workflows_report_always_and_save_after_compile_before_tests只将CI budget/timeout精确3→4，package仍3，compile/save/cold等原判断全保。ValidationGateTests原拓扑方法保持test ID，改为精确检查preflight/unit/app三块、full setup、固定工具链/同SHA、unit不可选/restore-only、原完整link在gate前且唯一、所有真正运行在gate后；原wrong run/attempt/SHA/name/missing/failure/timeout negative全部方法未删。新增：

- test_unit_success_never_substitutes_for_preflight_failure
- test_preflight_success_releases_runtime_while_unit_is_still_mandatory_and_running
- 新PreflightParallelTests.test_two_complete_phases_overlap_and_keep_every_original_command_and_log：真实ThreadPool两分支用barrier证明重叠，记录完整三个原argv和两文件原输出。
- test_setup_failure_cannot_be_hidden_by_successful_lint
- test_install_failure_preserves_setup_and_never_claims_lint_ran
- test_lint_failure_is_not_replaced_by_setup_exit
- test_command_launch_failure_still_joins_the_other_phase
- test_tool_path_hash_or_version_change_fails_after_join（四工具/四身份字段反例）
- test_fixed_xcode_is_checked_before_starting_any_command
- test_actual_identity_reader_binds_resolved_binaries_and_fixed_swift（实际读fixture文件hash，改变binary后确实变hash）

初测219中只新增fixture路径期望少resolve，/var与/private/var别名导致1F，workflow-initial.log真实保留；修新test的期望canonical path，没有改生产逻辑或旧断言。之后完整 `python3 -B configs/run_python_workflow_tests.py --suite workflow` **220P/0F/0skip，13.535秒**，workflow-final.log。format_repo --check、check_host_layers、validate_repo_commands .、官方Ruff0.16.4全原范围check/format、git diff --check每项独立exit0，checks.json/check-{0..5}.log。原Swift/HTTP产品代码及锁逐blob不变，因此没有无因再跑本机native/HTTP或重建交付；沿用父6b4真实450P1skip/80P1skip作为未变产品证据，不冒称本提交另跑。精确新CI将重新完整执行这些检查。

计划/全旧→新映射在ci-preflight-dag/PLAN.md，受测源码manifest/完整diff/全部日志可核。没有删旧失败、取消或rerun6b4，不把估算308/更少写成已达标。额外Mac worker排队、cold与CPU竞争仍可能使300门失败，必须保存新真实时序；没引入mtime账本、manifest-cache或bundle纯装配策略。下一步只待监督审5文件后按授权推main。


### J续轮 C：d51精确四任务CI成功与J3收口（2026-11-17）

监督审准后fetch成功normal push **d51e195df00f5c5d61ee99fc09cc2034e01fada7**；精确run **43972258892** 四job及overall **SUCCESS**，created22:40:10Z→updated22:43:57Z=**227秒**，含queue/cold/setup/post，所有原300+20 reserve规则仍在。完整API `ci-preflight-dag/ci-final.json`、四原始job日志 `ci-{app-macos,preflight-macos,workflow-unit-macos,core-linux}.log`、下载exit/日志SHA/各实际count lines在ci-log-downloads.json与ci-count-proof.json。

Mac unit实际220P；Linux workflow220P、SwiftTesting254+XCTest2=256P、HTTP81总58P/23平台skip；app SwiftTesting435含1旧attended skip、XCTest16，合450P/1skip；硬件HTTP7总6P/1旧skip、offline6P。完整原输出可核，不把平台skip算pass。preflight原始artifact `preflight-artifact/{preflight.json,setup.log,lint.log}`全部保存；前后真实Swift/Git/Python/固定Xcode Swift路径、exe SHA、version完全同，两个原完整分支成功，现场guard并非只靠formula文档。

这是新DAG实测成功，不改写67冷478、080492、6b4382等原失败，也不把本机memo数字当CI成功依据。root已据此签J3并放K进入J4形状；C自己没有提前写J4。owned完整第二组按授权恢复0560草稿并继续，仍为独立未提交WIP，不与DAG/缓存策略/GUI混合。


### J续轮 C：J6第二完整组 owned-only 后端（b25bd78 + 独立CI 1e75be3，冻结待独审）

产品/测试完整本地提交 **b25bd78dc4938079f189912c9d1a5e4dd3179ac0**（parent d51，21文件）；CI调用单独提交 **1e75be355edb1ebe675d119eb4c1109382c465b9**（2文件，12增1删）。当前clean，两个均未push，未升766锁、未写J4/GUI。SP5ff/Kit545保持，原已推d51四任务227秒CI成功是本组明确起点；没有假称b25或1e75已有CI。Root要求先独立只读审边界后才能推，现冻结源码释放slot。

**范围与授权裁定**：执行 `j6-owned-design/PLAN.md`，采用与credential stdin分开的私有继承FIFO，不加self-pipe/取消server重构。新增 --owned-virtual-rehearsal/--owned-virtual-steps-fd，严格拒重复、设备名/显式device-access、所有Debug注入env混用；新模式专用profile xtouch.compact.owned-virtual-rehearsal/1.5 + SP5ff已发布session.owned_virtual_rehearsal。retention独立，默认不开仍七工具，不搬共享合同或新增公共字段。新ready/describe/audit明确owned_virtual_rehearsal=true/physical_evidence=false，实际origin localVirtual。普通hardware1.4与simulation1.3保持；默认help/describe对真实旧Release逐byte同。新模式只有显式--owned在前的help才额外解释FD，不更改普通help字节。

**边界实现**：独立OwnedVirtualMIDISystem/OwnedVirtualHardwareMIDI，只持自己创建返回的client/source/display destination/ports。CoreHardwareMIDI普通factory与全局枚举根本不进入；没有按名字/UID找替代、没有物理fallback。只读自己的UID，每次publish/send/最终owner commit核own origin/gen；未知不补、旧回调不沿用。HardwareMIDI.send仍封闭HardwareDisplayMessage，只有灯/环，不能表达motor/PC。私有peer从FactoryStandardMap生成TX地址，不接受原始refs/output/preset/权限字段；MIDIReceivedEventList只向本进程source发布。display destination的callback只记独立receipt，即使TX/RX同频道、CC地址与真实输入别名也绝不回灌输入或值owner。

**所有hop界限**：FIFO 4096单行/65536buffer/64commands，直接nonblocking serial drain，不每块data创建Task。CoreMIDI列表在copy前限64 packets、每packet64 words、总4096；source/destination/notification callback无async排队。input在调用CoreMIDI发布**前**预留4096 ticket，callback→incoming→handedOff仍占配额，只有最终serial owner在完整canonical origin/gen校验下原子提交/拒绝才释放；callback fault自己不能释放额度再续许可。display用独立4096 reservation/receipt，不能占input slot。无关通知O(1)过滤，无全局发现。overflow/坏帧/陈旧gen/IO错误可见fail-closed，serial owner清理并非零；没有重试原命令。纯fake专测发布前与handoff后两个堵塞点，实际CoreMIDI测试又核source/dest隔离。

**生命周期与清理**：ready前/启动/重连/清理不发显示，不制造input或初值。新连接清观测并需新输入层证据；旧反馈不重放。Client跨重连复用，仅轮换自己的endpoints，不显式dispose最后client再重建。peer finish等待已预留输入/receipt的有界收口，失败/超时非零。cleanup逐个仅自有handle，尝试一次，任何不确定失败latch后再次调用仍错误但不再native重试。信号保原async-safe ready inode unlink与原signal终止，OS销毁client；报告只用最后可见counter和结构性零send路径，不伪造最终Swiftcounter/claim deinit运行。没有碰设备预设/map学习/资格/硬件验收文档/hostTODO或真实设备。

**可核对提交/运行身份**：为了原packager诚实要求clean committed HEAD，先把所有完整实现、Debug全量绿代码做本地b25（未推），再从clean b25执行Release包和源外演练。不是把半块抽取提交，所有产品路径/软件用例已经完整，Release结果之后交审。`commit-identity.json`核407个最终Gitblob与final/tested-source-manifest.json全部同、tree/clean可查。H10实跑时HEAD=d51+明确本组patch，原报告host_revision如实d51，不能冒称当时已b25；最终同blob映射提供受测身份。独立CI commit的ci-mapping/identity.json/commit.json核405其它父blob同b25、2 changed blob与实测同、clean；不改任何产品或锁。

**全量命令/数字**（原argv/env/exit/elapsed在 `j6-owned/final/ledger.json`，每项原件command-{0..7}.log）：

|检查|起点d51/父产品的真实证据|本组最终实际|
|---|---|---|
|Swift全量|450P/0F/1旧attended skip（d51精确CI与6b4本机原件）|463P/0F/1同旧skip；swift test --build-path build/swiftpm --jobs2，命令14.869秒|
|完整Python workflow|220P/0F|224P/0F，14.304秒stdout/14.417秒命令|
|完整HTTP current三binary|80P/0F/1旧skip（父代码本机，d51各平台原件）|84总83P/0F/1旧skip，命令35.013秒|
|build|父源码编译通过|swift build同path/jobs2 exit0，1.838秒|
|format/layers/commands/diff|原检查全保|每项独立exit0|

官方SwiftFormat0.62.1全部Sources/Tests原flags、Ruff0.16.4原完整check/format范围也各独立exit0，final/cloud-lint-ledger.json。没有删旧用例/断言/改15或60秒。初版CoreMIEventListAdd比较nonnull与nil警告仅新代码，改回原单word构造的非可选API用法，最终编译无该假guard。最初newHTTP第三case误复用SDK Client跨epoch导致sequence_rollback（2P/1Error，http-initial.log），按既有SDK语义重新构造Client后3P，再新增defaultbytes case最终4P；SDK/错误/高水位断言没有改变。

**新增完整方法清单与覆盖**（两个Swift新文件只在Mac test target；无实际MIDI的fake）：

- `Tests/XTouchSurfaceHardwareTests/OwnedVirtualTransportTests.swift:ownedStartupAndReconnectionNeverSendOrReplayAndUseOnlyOwnedReferences`
- `Tests/XTouchSurfaceHardwareTests/OwnedVirtualTransportTests.swift:ownedInputLeaseRemainsChargedUntilFinalCanonicalCommitAndCannotCommitTwice`
- `Tests/XTouchSurfaceHardwareTests/OwnedVirtualTransportTests.swift:ownedPublicationBacklogIsBoundedBeforeTheCoreMIDIHop`
- `Tests/XTouchSurfaceHardwareTests/OwnedVirtualTransportTests.swift:ownedHandoffDoesNotReleaseCapacityAndFaultedTicketsCannotRenewPermission`
- `Tests/XTouchSurfaceHardwareTests/OwnedVirtualTransportTests.swift:ownedRemovalDuringPendingInputOrLastSendCannotCommitAnOldCandidate`
- `Tests/XTouchSurfaceHardwareTests/OwnedVirtualTransportTests.swift:ownedDisplayReceiptsNeverCreateInputAndCannotConsumeInputBudget`
- `Tests/XTouchSurfaceHardwareTests/OwnedVirtualTransportTests.swift:ownedDisplayReservationIsBoundedBeforeSendAndOldPinsFailClosed`
- `Tests/XTouchSurfaceHardwareTests/OwnedVirtualTransportTests.swift:ownedCleanupFailureIsVisibleAndNeverRetriesNativeDisposal`
- `Tests/XTouchSurfaceHardwareTests/OwnedStepTests.swift:ownedStepProtocolIsStrictAndUsesFactoryControlIdentityNotCallerAddresses`
- `Tests/XTouchSurfaceHardwareTests/OwnedStepTests.swift:ownedStepReaderRejectsFilesAndBoundsCommandsBeforeAnyTaskOrPublication`
- `Tests/XTouchSurfaceHardwareTests/OwnedStepTests.swift:ownedPrivateFinishHasNoDuplicateEofAndRejectsTrailingFrames`
- `Tests/XTouchSurfaceHardwareTests/OwnedStepTests.swift:ownedProfileIsSeparateAndRetentionRemainsAnIndependentCapability`
- `Tests/XTouchSurfaceHardwareTests/OwnedStepTests.swift:ownedNativePacketBoundsApplyBeforeCopyOrCallbackHandoff`

新Python workflow：OwnedBoundaryTests两case（真源正向；故意每个global/ordinary API和Task/async hop调用均被实际checker拒绝，注释/文字不误作调用），OwnedMappingTests两case（完整旧targets原样+源template不变；标记/source/version/缺target拒绝）。所有原220方法保留，没有移/改名旧测试。原check_host_layers CLI现在始终附owned边界检查，没有可关闭安全开关；role清单登记3新transport文件。

新四实际HTTP方法：

- test_real_owned_references_unknown_start_and_display_never_becomes_input：真实own source/dest，未知层拒feedback，私有input一次，故意同TX/RX令ring CC26与expression输入别名，完整inputs不变；两次实际accepted sends非空、精确旧origin、仅灯环，所有enumeration/ordinary/scripted factory0，client实际1。
- test_remote_input_rejects_and_private_disconnect_reconnect_does_not_replay：remote input固定拒绝，private disconnect/reconnect新UID/gen/epoch，未知/feedback清空、无生命周期输出，fresh input才回来。
- test_owned_permission_bad_frame_and_signal_cleanup_are_visible_and_send_nothing：原显示permission拒绝、4097坏帧exit1/fatal日志、SIGINT/SIGTERM原返回signal与inode清理/零额外send。
- test_default_bytes_and_owned_startup_conflicts_are_explicit：默认describe38889B/help715B对真080 Release原byte同，所有mode冲突/Debug env拒绝。新3文件Fixture/OwnedRehearsal provenance冻结的只是旧Release的可核默认基准，四共享合同fixture/旧20历史fixture完全未动。

**主线回归**：final/proof.json亲解析463P1skip、79278行native==candidate/matches真；J2仍70动作/78owner样本/41观察/251反馈/248transport/0diff；H10 27P3NA/78断言、场景SHA546fbc...不变。8份新generated native黄金JSON对冻结原bytes全同，共20步；原26 fixture（20历史+6 SDK14）逐SHA同，固定编码discovery8c75原测试通过。不把这些声称任意HTTP raw wire固定，不改变已发布语义。

**真实clean Release与源树外验收**：命令 `python3 configs/package_surface_hardware.py --configuration release --output-root ../build/j-main-cont/c/j6-owned/delivery-local`，Release编译器22.93秒、exit0，只有ignored evidence root的自有INDEX，不动deliveries/INDEX。产物xtouch-surface-1.4-b25bd78，普通manifest contract仍1.4、nested sim1.3、SDK1.5、Kit545。

- 源外cwd运行包内原3checker全部exit0：describe5P；disabledHTTP7read/6refusal/2lifecycle，nativefactory/enumeration/send计数0；simulation四fixture88P/0F/197合同不适用项，原显式write-limit10000，不称默认60吞吐。包内diagnostic capture/verify真CLI的disconnected exit1与unknown expression exit1如实预期，非实体资格。
- 源外复制**完全相同**4个newHTTP测试及全部helper方法，只有module级BINARY绑定改为显式artifact env，并加包内SDK ZIP路径assert；所有方法AST一一相同，fixture同byte。真正Release binary+仅包内ZIP导入，**4P/0F，1.054秒**，逐PID/argv/ready/private-steps/完整raw stderr与scope在outside/owned-release-records（5个actual service PID，包括两个signal子情形）。无Debug fake/无Source SDK导入。原初始copy proof的guard前SHA与最终guard后SHA明确区分，release-proof.json记录最终actual/outside SHA与AST相等。
- 包内generate_owned_virtual_mapping从已核SDK compact硬件template与真实newmode --describe生成专用mapping，未扩共享bundled allowlist或改targets。实际包内SDK CLI用匿名token FD、显式hardware source/该mapping路径连Release owned实例，2frames/19显示accepted/cleanup_attempted10/cleanup_failed0、inputs全同、fresh灯最后off；所有命令与原stdout在outside/demo-result。还真实验证普通Release即使没有owned，Debug script env在nativefactory前非零拒绝。额外3P/0F，demo-records单独一个Release实例。凭据始终匿名pipe/内存，没有写argv/文件/报告。

outside/ledger.json列4段完整argv/cwd/exit/elapsed与三包checker及4test原log；demo_cli.py/summary含追加场景代码和真实结果，所有脚本/原件保留。release-proof.json逐核全部payload hash/source/Kit/SDK/5 actual PID；两个manifest SHA **b168811b4c939e8fbab6d3d141c67a4967144df98223f7cd5eba15ff0ccaf869**（75文件）、**a5d22946544b82a9230c8024de7a01f21a064c7148996763a5cd403ba12530e1**（38文件）；runtime SDK仍 **0a215f51e5b29ab5ec63c972148d4a3834467bb0111488f9220e8c23070a9e01**，nested与外层同byte。当前artifact/source树没有被外部验收改写。

**独立CI映射**：现Mac原仅选旧hardware_service/offline文件，Linux会platform-skip新的Mac CoreMIDI四case；因此按root批准单独1e75提交，after-preflight显式Debug binary运行owned4case，并上传全部owned records到原Python artifact；staticguard确认该调用不能早于gate，保原DAG/其它命令/assert/300+20/原日志全无删。没有新Release CI编译，CI Debug与本机真正Release明确分标。该CI映射完整224 workflow再次13.667秒通过，format/layer/commands/diff逐项实际exit0（ci-mapping/checks.json）；早先两条诊断shell合并状态未当独立exit证据，已用独立subprocess逐项核查原件，不以尾命令掩盖。

该完整组尚待root与独立readonly审；未push、无本组推后CI结论、未启动J4影子、未改RootTODO/ARCHITECTURE/真实INDEX/Pipe/标签/Release。后续从独审缺陷修复或准推开始，当前源码冻结，K766可达绿只是下一主线输入，不提前升锁或混一半owned。


### J续轮 C：owned第一次集中返工——计数更正与红绿（2026-11-17，未推）

先明确更正：此前b25报告/短交接把完整HTTP写成84总=83P1skip，是我的汇报加法错误。原b25 `j6-owned/final/command-6.log`实际为 **Ran85 / OK skipped1**（34.892秒），本轮rework1原完整HTTP也是 **Ran85 / OK skipped1**（34.326秒），均为**84P/1skip**。亲核两份原始test ID与重复次数完全同，无新增/丢case；原件不改、不为数字重跑。以前83P/84总的文字由本追加明确撤正，后续汇总应以85总/84P1skip为准。

root与只读owned_review初审指出P2：UID撤销可见性、public dest同word回执误归属、cleanup后library可重开，及只写FIFO/系统失败测试缺口。本轮按第一次集中返工完整处理，未称发现实体注入或已证错目标发送。原1e75/b25产品受测红源码/argv/SHA在rework1/red-source/red.json：7新定向中5F/2P、6issues，UID idle2、terminal reopen、foreign同word假finish、writeFD均实际失败；factory connect/UID和publish/disconnect失效负例在原候选已经通过，作为补覆盖而非冒称产品红。

新修改：每次owner drain（包括周期maintenance/只读请求）仅复核两个自有UID，变化/读取失败立即封scope并throw，Main清canonical观察后显式cleanup/非零，不等新input/feedback，也不枚举外端点。cleanup状态在锁内terminal，startPeer/drain/establish/publish/send/commit均拒绝；正常/不确定cleanup后再reconnect都不create/connect，重复cleanup仍保持原不确定错误且不native重试。Steps在owned factory前检查F_GETFL读权限，只写端拒绝，不动旧token规则。

每次自有display send用唯一非零native mach packet timestamp，完整stamp由CoreMIDI packet copy保留；callback以其创建时one-time origin（不是current回填）、gen、完整word、唯一stamp匹配pending send。不匹配记录unknown，ticket/accepted明确null，保原packet stamp和callback旧代scope，不能ack own或让finish假完成；旧dest回调不能冒用新ticket，sent仍不当observed。小量创建/关闭metadata盒只持来源证据，不持参数值。信号处理方案完全未扩。

修后21 owned Swift定向通过（原13覆盖全保，8新增；原callback测试机械迁移为带stamp包，原word断言保）。新增system connect/publish/disconnect/UID失败负例核own handles最终清理、tickets在最终owner拒绝前仍占，均无自动retry。真实Debug CoreMIDI旧4case全部通过1.538秒，原始两send/receipt timestamp相同（11786194164813、11786194170288），word/scope均相同；新matched字段未放宽，rework1/debug-records可核。中间尚未接齐新协议的编译日志green-initial/green2保留，不冒充产品红；最后源与编译身份由final与commit-identity给出。

本轮最终完整实测：Swift **471P/1旧skip**、workflow **224P/0F**、HTTP **85总84P/1旧skip**，build/format/layers/commands/diff均独立exit0；完整argv/env/elapsed在rework1/final/ledger.json。官SwiftFormat0.62.1与Ruff0.16.4原完整范围check各0。79278严格raw逐native==candidate、70/78/41/251/248中性事实不变，8 native黄金20步原bytes同、29先前fixture全部同（原26+新owned基准3），default help/describe及固定编码8c75断言仍全通过；final/proof.json列实际计数/SHA。

完整本地fix提交 **8d743f89f58f2c3af248d3d666728da8db8664eb**，parent1e75，8文件；commit前fetch稳定，source clean、407 Gitblob逐与tested-source-manifest同，commit-identity.json记录tree。未push，未混766/J4，按真实clean对象再重建Release并复跑原源外矩阵，最终结果随后追加交root/readonly复审。


### J续轮 C：8d743f8 第一次返工完整Release交回；第二轮顺序问题待审（2026-11-17）

第一次集中返工完整对象 **8d743f89f58f2c3af248d3d666728da8db8664eb**（8文件、clean、407受测Gitblob同），未推送。原红7方法逐对应：UIDMutationWhileIdle、UIDReadFailureWhileIdle、CleanupIsTerminalBeforeAnyReconnectFactoryCall、SameWordForeignReceiptCannotFinish、StepReaderRejectsTheWriteEnd为5F共6issues；FactoryConnectAndUIDFailures、PublishAndDisconnectFailures为原就已通过的2P。红不是旧实体注入证据，而是scope撤销可见性、audit归属、库terminal防御/FD前验缺口。原源码/argv/SHA/output都在rework1/red-source、red.json、red.log，不删不改。修后21 owned单测全过，其中新增跨代OldDestinationReceipt精确保旧origin/gen、ticket/accepted nil且不消费新ticket；实际packet-bound测试保留原word断言并新增原timestamp123456789不丢。

最终全量（来自输出，非估计）：**471P/1旧skip Swift、224P workflow、HTTP85总84P/1旧skip**，并且build/format/layers/commands/diff及官方SwiftFormat0.62.1、Ruff0.16.4各独立exit0。再次明确：b25之前83P/84总是汇报错误；原b25日志也Ran85，原件与case inventory未变，正确均84P1skip。C汇总/最终交接须沿用本更正。final/ledger.json记录命令15.497秒Swift、14.718秒workflow、34.442秒HTTP；不要把源候选compile补接口失败log当产品红。

**本轮真实clean Release** 原命令重建到ignored `rework1/delivery-local/xtouch-surface-1.4-8d743f8`，编译器4.22秒、exit0；source_commit8d/source_dirtyfalse/SP5ff/Kit545。源外cwd运行原矩阵 `rework1/outside/ledger.json`：

|实际命令|结果/原件|
|---|---|
|包内verify_hardware_delivery|exit0，原describe-only5P，command-0.log|
|包内verify_hardware_http|exit0，原disabled7read/6refusal/2lifecycle、零factory/enumeration/send；diagnostics捕获/verify原预期disconnected exit1，command-1.log及disabled-http|
|包内verify_simulation_delivery|exit0，四fixture88P/0F/197合同不适用，原显式write-limit10000；unknown expression预期exit1，command-2.log及simulation|
|原同4HTTP tests + 全部helper方法源外复制，包内SDK ZIP + 真Release|**4P/0F，1.106秒**；仅module级BINARY显式路径与SDK来源assert适配，所有方法AST与原文件完全同；command-3.log/release-records完整ready/private steps/原stderr/退出结果|
|原demo_cli.py包内generator + SDK真实CLI + Release拒Debug输入|额外**3P/0F**，command-4.log/demo-result；CLI正常显示与清理、inputs不变，仍physical_evidencefalse|

49条真正Release matched send/receipt逐ticket查找核完整word/原packet_timestamp/完整captured origin相等，release-proof.json逐列原值，不靠值相同推断发送者；所有record的普通factory与source/dest enumeration0。未知/旧callback的purefake负控另由21单测证明，未把actual matched样本声称foreign敌对发送的实机认证。信号仍只原handler/OS销毁，未claim最终Swiftcounter或deinit。

两个真实manifest SHA **fabfbef08e4257af2d2b026ca73a7fe0a4ae771b0c9aa210db4dbeaac04d9da2**（75文件）与 **ed7d0ba52043fccffaee4f7c85aad2f538fd469b152688acf644dde78aabec81**（38文件）；全部payload逐hash通过，SDK仍0a215f51...与nested同来源，source前后clean。这里只是ignored验收包/自有INDEX，没有真正交付登记或Pipe写入。

**已明确发现、尚未私改的第二次集中返工待办**：root读diff发现takeReceiptEvidence返回matched+unknown，会把同一callback中的unknown→own audit重排为own→unknown。当前没有显式“分组摘要”契约/标签，也没有arrival ordinal；不能将该audit输出称原始callback顺序，更不能靠foreign可自选的timestamp重建顺序。现同word负控分两次take，未覆盖混批顺序；此点真实成立。源输入顺序、真实send顺序没有因此排序，所有packet原stamp仍保留。此前“完整raw stderr”仅指实际程序emit出来的原字节，不是证明callback interleaving不变的原始trace。本追加明确范围，release-proof也标order limitation，不冒称已签收。

root已把顺序点列入第二次集中返工，要求先独立只读审8d全部修复后一次性列全；目前**不实施第二轮、不推送、不进入766/J4影子、不碰GUI**。代码冻结clean8d，完整原件与本交接已交root，等待readonly复审统一结论后修，避免零碎返工。


### J续轮 C：owned第二次集中返工最终交审 eca6f3b（2026-11-17，未推）

仅修root/readonly剩余receipt audit顺序P2，完整独立提交 **eca6f3bb1f5c04018e319691b67640340d379345**（parent8d，2文件，109增13删）；当前clean、未push。生产只一个总容量4096的ReceiptQueueEntry数组，matched ticket与unknown完整evidence按NSLock内实际callback/packet入队顺序交错存储；不按foreign可任意提供的stamp排序。serial owner取时才查实际send reservation的accepted状态，unknown ticket/accepted仍nil，不释放own pending，不改变任何真实send/source input/budget/finish/signal路径。source identity.json核405其它8d blob同，commit-identity核407受测Gitblob同；send方法原文本相同。root已亲读最终两文件与5新增测试并独立核其它blob、H10/黄金。

**真实8d红证据** rework2/red-source/red.json/red.log：新增4个定向，UnknownThenOwn与InterleavedCallbacks真实2F共7issues；OwnThenUnknown与BeforeSystemReturn原就2P，不冒称4个都红。输入为实际Fake system的callback packets，包含不相等且故意高低乱序foreign stamp、真实own stamp、完整captured origin/gen和word。原比较未归一/删字段。

修后保原21 owned方法并加5方法：

- ownedReceiptBatchUnknownThenOwnKeepsActualPacketOrder
- ownedReceiptBatchOwnThenUnknownKeepsActualPacketOrder
- ownedReceiptInterleavedCallbacksKeepOrderWithoutSortingForeignStamps
- ownedReceiptCallbackBeforeSystemReturnNeverInventsAcceptedStatus：fake真实callback先于system.display返回，owner当时取到false而非捏造true，返回后的下一次真正send再取到true；原send逻辑未改。
- ownedReceiptSharedQueueEnforcesOneTotalBoundAndPreservesMixedEntries：4095unknown+1own占同4096，下一项overflow可见封scope，前4096顺序/字段保留，unknown不能消费own finish或input slot。

最终完整命令都独立exit0，rework2/final/ledger.json逐argv/env/elapsed与原command0..7：**476P/1旧attended skip Swift**（命令14.945秒）、**224P Python workflow**（命令13.092秒）、**HTTP85总84P/1旧skip**（命令35.249秒），build/format/layers/commands/diff均通过。官SwiftFormat0.62.1与Ruff0.16.4原范围亦独立0，cloud-lint-ledger.json。再次以实际85原log为准，先前b25报告83P/84总错误已在两段正式追加撤正，不为数字重跑。

root独立核85所有原方法ID前后完全同、8黄金原bytes、29现有fixture不动，H10仍27P3NA/78断言。final/j2严格leaf79278条与另外10个named J3 audit6696条分别逐native==candidate/true，按scope分开不重复计；原中性70动作/78样本/41观察/251反馈/248transport不变。root proof supervision/c-eca6-personal-proof.json；本机final/proof及完整raw都保留。

**最终clean Release原矩阵**：按原package命令重建至ignored `rework2/delivery-local/xtouch-surface-1.4-eca6f3b`，编译器3.67秒、exit0，sourceeca/source_dirtyfalse/SP5ff/Kit545，未升49ad。源外只包内SDKZIP+Release executable，rework2/outside/ledger.json全部5命令exit0：

- 原包内verify_hardware_delivery 5P；verify_hardware_http disabled原7read/6refusal/2lifecycle、零nativefactory/enumeration/send，diagnostics预期disconnected exit1；verify_simulation_delivery原四fixture88P/0F/197合同不适用（明确原write-limit10000），unknown expression预期exit1。所有旧checker输出与诊断JSON保留，不伪称实体资格。
- 原完全相同4个owned HTTP tests/helper方法AST，Source外仅BINARY显式artifact路径和SDK来源assert，真正Release **4P/0F，1.076秒**，command-3.log；defaultbytes、模式冲突、CoreMIDI真实ownedrefs、同频道地址alias不回灌input、未知/权限/remote拒绝、重连无重放、坏帧非零和两signal原范围全保。
- 原demo_cli额外 **3P/0F**（command-4.log）：包内mapping generator+SDK CLI真实显示/清理、inputs不变、Release仍拒Debug输入；不是GUI/实体证据。

rework2/release-proof.json核全部payload hash、source前后clean、49真正Release matched send/receipt的stamp/word/captured scope原值、6个实际Release实例（四test场景共5+CLI1），原始argv/ready/privateFD步骤/每条audit/退出都在outside/release-records。新queue混合unknown顺序的精确证据是5新单测/红绿；真实4test矩阵没有声称额外foreign adversarial到达场景。8d“matched+unknown不是原始接收trace”的Pending点由本提交实际单queue修复，不靠重命名摘要消除。

最终两个manifest SHA **ea3a1f4a42a67ce90f0cc36ffe1e6650ebea2e4c7ccf828535a4fd5676cb3887**（75文件）与 **ad0d98a61ce588764d48cb722ef824daab09de8d5f5c9e5c5cf35c220443c7c7**（38文件）；SDK仍0a215f51...、nested/外层同byte，所有原件与早前失败均不删。只ignored验收包/自有INDEX，不写真实deliveries/INDEX/Pipe、无tag/Release。

源码冻结clean eca；完整owned组为b25+1e75+8d+eca，尚待root最终受测身份/Release表审准才能推并核精确CI300。没有新增实现/测试范围，没有第三轮返工或混J4/GUI/缓存。root准推及CI成功后，下一主线先交锁49ad的详细J4影子接线方案，不直接cut，C正式cut仍等B先切推绿。

### J6 owned 最终远端 CI 收口（2026-11-17，eca6）

- 完整组 b25bd78 → 1e75be3 → 8d743f8 → eca6f3bb1f5c04018e319691b67640340d379345 已经监督批准正常推 main。精确运行 43990334662 的 preflight-macos、workflow-unit-macos、core-linux、app-macos 及 overall 均 SUCCESS；created 2026-11-17T00:46:28Z → updated 00:50:42Z，整套254秒，含队列/后处理，未重跑旧运行。
- 云端实际数（不以本机替代）：mac native SwiftTesting 460P/1旧attended skip、XCTest16P，合计476P/1旧skip；mac HTTP hardware-service 7总=6P/1旧skip，offline-diagnostics6P，owned-virtual Debug四例4P（2.944秒）。workflow mac224P。Linux workflow224P、SwiftTesting254P/XCTest2P、HTTP85总=58P/27平台skip。云端没有宣称 Release。
- 精确API/分层计数证明：`build/j-main-cont/supervision/c-eca6-exact-ci-proof.json`；完整原始job日志：`build/j-main-cont/supervision/c-eca6-ci-full.log`；监督API原件`build/j-main-cont/supervision/ci-c-eca6.json`。可选Python artifact下载因TLS握手超时失败，报告不把它冒充已下载；完整真实job日志已经保存并逐数核对。
- 本机完整Release四例/CLI/三个包检查与两manifest哈希、源码407blob身份、旧85HTTP方法ID等仍以此前 rework2 正式交接与原件为准；本次仅补远端CI终态，不重新运行产品。

### J4 已批准影子开工（2026-11-17；未切换、未提交）

- 起点 main/origin eca6；SP5ffbac79699505a76298172e8e6f28f7de3df88b保持。受管内核升至49ad4a7b8aa1160b9369733f0c8681647a41cd51（已由监督核精确CI65秒成功）；开发克隆不作为编译依赖。方案`build/j-main-cont/c/j4-shadow/PLAN.md`及监督补充已批准。
- 基线真实命令/exit/耗时/环境与日志在`build/j-main-cont/c/j4-shadow/baseline/ledger.json`及command-*.log，Swift476P/1旧skip、workflow224P、HTTP85总=84P/1旧skip；基线已在49ad受管获取/依赖DAG准备时采集，产品仍eca原生逻辑；不能把这份称为旧545完全未改Package的独立checkout。
- 当前只影子：原native返回、参数权威、一次canonical过滤、发送和提交顺序仍决定产品行为。新的可变scheduler引用为值existential，诊断class只追加记录；排队来源与dispatch来源分开，未知保nil，调用sendPinned后的pin拒绝算adapter admission attempt，下层原生/物理发送未知。
- runtime provenance将精确从旧十路径扩为十四路径：原三模块八源码、Package.swift、LICENSE的逐hash校验覆盖保留，新增FeedbackPlanning四源码；Package.swift的hash按49ad实际新blob核，不能说旧十个hash值全不变。shadow阶段manifest明确feedback-shadow；SDK/冻结wire fixture不因此迁移或改写。完整最终证据待本块交审。

### J4 功能层影子交审（2026-11-17；性能层另审，未cut）

- 完整交接：`build/j-main-cont/c/j4-shadow/final-reviewed-shape/FUNCTIONAL_HANDOFF.md`；完整tracked+8新增文件diff为`functional-shadow-full.diff`（205188B），415文件受测前后SHA全符。122产品/包/依赖元信息文件在`product-sha256.json`，该文件SHA53f834a93c6a0b3390bcfc0bc5cc7f4e783bdd879d1fe832a868f9238b82a733。代码仍native决定，未提交/推送/切换。
- 最终功能全套每项exit0：Swift492P/1旧skip；workflow226P；HTTP85总84P/1旧skip；Release37.833787秒。原命令/环境/耗时/log在`ledger.json`/command-0..12.log。Swift实际191.30秒，App suite173.697秒，H10独立135.447/原30结果38.247；**功能绿不等于CI预算已签**，未用旧eca254秒冒新预算。
- 场景27P/3NA、完整results与本块基线逐树全同，资产546fbc…字节不动；J2 70/78/41/251/248零差、J3 H10 leaf81990零差。8golden20步eca Git/fixture/generated逐byte同，29fixture全未改，8c75固定编码--describe discovery通过；原件与范围见matrix-default-proof/source-assets-proof/golden-proof.json。原方法无删除改名（method-inventory.json）；旧包装十路径与逐hash检查保、加真实Feedback四源码；旧8源+LICENSE byte同，Package按49ad新hash验。
- 功能raw亲解析（functional-evidence-summary.json）：77文件39313行3612222363B；strict8498行(stage2712/preflight2892/receipt2894)全字段0差；每entry强制precondition、真声明普通不等及Unicode UTF8不等子进程非零。scheduler19434输入，每branch cold input-only全步重放；1419 accepted-current、5 rejected-current、1 accepted-old-scope为真实已证matched。另1361归属未证（1356creation已知但因果/fullplan未绑定，5creation未知），全量记unmatched/persistent alignment，不能称策略差异/NA，也不偷配first。生成对照与每类别全字段例子见summary；调度仍native。
- 本轮自查真实红：metadata-red中间shadow2F7issues（非eca历史问题）；constructor-red中间harness1F17issues。修后4定向及全套绿。DEBUG backing将纯元数据与canonical owner代次隔离，真setter/撤权仍原义、Release原stored/didSet路径；ref在原sync前建真实构造历史，不seed。调用期只保原withPlannedProvenance已有值并透传原prepare，无新增factory/clock，原MonitorEvent记录不因J4改写；fader原sidecar优先。候选审批用原NonMotorTestGate纯值副本逐具体command，不借一个testAllowed准许其它提案；实际filter/审批/IO不双跑。
- 性能已单独诊断：profile-current两个原H10 exit0，165.554秒，真实8秒samples中storeInput/encodeStep为主要CPU子树；确切窗口比例与完整CPU日志在sample-method-proof.json/run.json，不把窗口当整run分摊。最小Tests-only表示catalog/冷branch引用寿命/流式提案`REPRESENTATION_PLAN.md`待监督批准，原3.4GB/低速功能绿全保。产品源码冻结给监督/只读审并行审查；性能优化不碰策略/Core/gates/原断言/期限，不推不cut。

### J4 Tests表示层收口交审（2026-11-17；产品122SHA未改）

- 功能层已监督及独立只读签收，产品仍native且未cut/push。本层完整交接`build/j-main-cont/c/j4-shadow/representation-final-checks/REPRESENTATION_HANDOFF.md`，source6项SHA/完整Tests-only diff及functional差异身份均在同目录与profile-memo-complete/representation-identity.json。新增4catalog用例绿，完整codec/每Plan15字段miss/UTF8/±0/null/有序重复/错ref/parent/branch负控；所有19434真实节点cold input-only全字段对照保。最大live branch state2，流式/无损目录不省字段、不改策略/比较/时限。
- 实测性能不掩旧慢件：原完整JSON suite165.554/argv168.23838566697668秒；首catalog suite222.212/argv225.1835688749561反而更慢；partial memo112.073/114.13077245798195；最终live+cold组件memo73.297/76.85580879199551。原两case分别14.778和58.518，全部stdout/sample/CPU/RSS原件与performance-matrix.json可核；**未预签远端CI300秒**。原真实每条审批/设备filter/IO不双跑，12,2,0等业务/来源字段未归一。
- 原17其余trace同新表示真实运行exit0（含8golden20步及所有focused）；4新catalog绿；必要226workflow/layers/两formatter/diff均原项0。新4测试不被加法冒为全套496，原全功能492P1skip/HTTP84P1skip/Release37.8338仍按已签功能scope。
- 表示A/B保全部失败：原77随机attempt真实exit1，46 scheduler输入/step差异仅两pin原默认UUID；32plain差异原件不改。原75个确定trace19334输入/step逐byte同，12plain仅原proof_authorization数学Set两成员反射顺序（逐old/new/file/row已存，未改raw）。两pin用既有受信ctor预定factory按准保护备份/旧签source物化真实跑旧JSON/新catalog，finally逐bytes/mode恢复/122prod前后同；2files100输入100step/20plain全byte同。combined-byte-equivalence.json明确75+2控制范围，共77trace19434输入/step表示0差；不事后remap随机ID/time、不靠hash唯一、不要求全局唯一reference。
- 未证receipt归属仍是功能层独立栏，不作为已证策略差异。GUI/profile文档等后续未实施，INDEX/Pipe/设备资格不碰；待监督表示层审准及B cut精确CI绿才可另准C cut。

J4表示段勘误与最后身份：上段“12,2,0等业务/来源字段”系文字笔误，无任何度量含义；准确表述为“业务ID/time/来源字段未归一”。最后factory注入后格式/0621/diff检查每项exit0见representation-final-checks/post-factory-checks.json，最终6项测试源SHA为final-tested-sha.json；226 workflow原件仍是同产品/同表示算法、factory注入前已执行的必要suite，不冒称注入后再跑整套。两pin确定输入的旧/新真实执行均随后通过，所有源mode/byte恢复原件保。

### J4 表示层第一次集中返工交审（2026-11-17；三类P2一次收齐）

- 产品/Core/策略/IO/旧时限完全不改，122已签SHA逐项同。当前7个Tests源SHA、完整reader修复diff、格式v2/真实红绿/命令范围在`build/j-main-cont/c/j4-shadow/reader-rework1/HANDOFF.md`、final-source-sha.json、reader-fix-complete.diff；Repo内统一FeedbackCatalogDocument Reader替代旧ignored compare-tool担保。原v1/原73.297秒/旧4catalog/15字段miss/随机46差等全部原件保，未冒新fix已测。
- 真红：red/旧源码manifest+command.log，3例失败11issues，旧decoder实收open/dup/noncanonical、无效node身份、expected input伪装；red-header旧工具接受schema999/nodes0001/extra的实际exit0与坏文件/binarySHA/argv保存。不是49ad历史数据丢失。修后11个catalog全绿（原4与15字段miss保）：全type exactkeys/type/rawdup/canonical decimal/base64/forwardref、zero/dup/乱序/未来/等价wrongparent声明谱系、actual.input owner/ordinal/context、嵌套plan漏字段真拒。
- 新schema2明示：header闭合schema/nodes/records/scheduler_records/完整原Recorder lineage，数字身份均规范十进制字符串、parent null明示；v1历史件不改，新Reader拒旧版本。每JSON先raw duplicate门；大图定义直接校已有child<id与全结构Data键，不反复展开。实际导出完成后由Repo同Reader读**持久化**产物再逐branch cold input-only，不再只memory cold；单调源node/declared谱系/总record和scheduler计数守完整覆盖/漏叶。实际step.input原encodeInput bytes与完整input ref展开bytes一致才复用，不语义==/不写回expected。Item/Plan/Endpoint/Proposal/Ready/Gate/Proof/Receipt/Association嵌套layout与codec-shape也守。
- 实际77个新文件均完成严格读盘/冷重放：39313原事件/19434节点，最大同时branch states2（summary.json）。同原两H10新suite106.385秒（15.767+90.618），argv108.27636733400868秒，exit0；其余17trace同v2实际exit0、7.446590415958781秒，含8golden20步/所有focused，均走相同持久化reader/cold。没有拿旧73.297当新预算，也没有无因重跑492原生/Release。
- Repo内实际统一Reader的offline audit完整展开对原75确定+受控pin2：77files/39313事件、19434 input与19434 whole step逐byte全同，0 scheduler差（strict-byte-ab-proof.json/audit-command.json/原stdout）；19 plain行仅原proof_authorization数学Set两成员反射顺序，逐old/new/file/row保set-reflection-only.json，不宽化业务ID/time/数组。离线全展开耗时332.044814秒仅为证据验证，不冒CI耗时；CI默认小矩阵必跑、每真实export readback/cold始终必跑，env只额外加既存产物完整A/B。
- 必要checks/ledger.json两formatter(含0621)/layers/226workflow/diff每项独立exit0；新7源前后SHA同，原functionality签收不变。本块第一次集中返工完整交root/独立复审，未commit/push/cut。B的实际CI失败/预算未过不构成C豁免，仍等其先cut精确CI绿且监督另准C正式切。

### J4 CUT / 后续GUI只读计划交接（2026-11-17）

- 已签功能122产品源SHA及表示层7Tests guard SHA均保持，readonly-proof.json逐核；本阶段没有产品/锁/提交/推送/构建/服务/GUI运行。C CUT仍等B最终精确CI全绿<=300与Root另准。
- 具体简版`build/j-main-cont/c/j4-cut/CUT_PLAN.md`已经交Root：逐old leaf/method删除→Kit primary、三PC域、native callback/触摸/跨层/late IO与record后scope、独立Tests old oracle、全量argv/黄金/场景/LOC/完整任务提交。物理LOC起点与身份在j4-cut-readonly/before-loc-and-identity.json；不预估cut后重复百分比。
- Root细化三点已纳入计划：Console仅真实对应result构造receipt，record(.sent)重入后再读scope，不造fake notAttempted predicate；typed新shadow scope==不是eca oracle，Core-primary选择原typed send内部刷新/pin guard同位置控制原invalid_transition/成功，普通成功commit不加acceptedCurrent新门、owned commitFeedback原UID/terminal门保；RX0+CCch1num1旧any-channel机制分类反例明确，统一设备adapter覆盖PC/allchannel CC1…9并cut前实测，不用fallback display放宽门、不擅自新增一般Console拒绝。当前未实施。
- 后续GUI完整具体只读方案`build/j-main-cont/c/j6-gui-readonly/PLAN.md`：approved xtouch.compact.gui.virtual/1/x.xtouch.gui_virtual、无N1.3/显式retention1.5；工厂前不可变Mock-only、唯一canonical ConsoleModel/session/mock、本地真实gesture成功提交后journal、独立最小私有FD display listener且不fallback legacy dispatcher、两实际MCP协议/CLI/UI/清除失败与失联矩阵、unknown外设与无hold、当前SDK对默认contract1.3文档精确范围。
- 实际设计缝隙已直报：当前faderPresentation cap来自参数bank target，不能把mock.faders反馈变化冒为真实UI显示已变；显式GUI需独立display-position呈现而不改参数/observed/input，或先不声明fader feedback。最终FD字段/flag与实际GUI控件子集在实现前接口细化，不默等、不代签当前产品。GUI尚未放行，当前普通GUI默认closed事实不提前改文档；无新SP字段/资格/预设/map/INDEX/Pipe动作。

只读计划补充（同阶段无产品改动）：CUT_PLAN已加入最小host-private TypedDisplayPlan/HardwareDisplayAdmission与HardwareMIDI.send(admission)伪签名，Payload固定HardwareDisplayMessage；原expectedOrigin/request/index/writer/time原值传递，不新增ID/clock，原SP授权成功层负责display grant，真实pin刷新与错误位置原义固定。GUI PLAN补了最终拟flag/FD单帧bootstrap/ready公开字段表和首版主面板接受子集（外设暂unknown且不公开接受、无hold），参数target/display投影分离；明确程序化PanelIntents、合成NSEvent、真实OS用户手势三种证据分别命名，截图或HTTP回执不冒input。122产品与已签7Tests SHA再次全部同；补充后按Root指令idle，不cut/commit/push/升锁。

GUI只读计划范围勘误：encoder反馈原表0…28误混hardware typed service；已按Root实际CompactSession.setDisplayRing软件helper更正为0…127输入→ringSegment转换→desiredRing/hasDisplayOnlyRingIntent真实UI渲染。hardware typed ringDisplay仍0…28，GUI descriptor须按软件实际路径/共同range约束声明，不照搬硬件段域。仅计划/报告更正，无Source/合同/锁改动，未额外测试。CUT仍等B精确CI绿<=300，GUI仍等Ccut绿。

### J4 完整影子阶段独立收口提交（2026-11-17；不是CUT）

- Root因B预算修复延长，明确解除“完整shadow阶段不commit”的额外限制，仅允许完整已验影子收口，不准Core-primary CUT。按该授权本地提交 **aab299dc3d75f2af18b96fe84aec1e2af47a4f85**（`test: verify complete shared feedback shadow`），32文件4077+/64-，tree **d62b2627370508921540bb59a8c88233f57f7f9e**。工作树clean；origin/main仍eca6f3b，未push、未tag/Release。原native判定仍实际owner，Core只是比对对象，README/采用文档/manifest明确J3 adopted与J4 feedback-shadow。
- 开工与提交前status/fetch均成功，无远端前进；SP5ff/Kit49ad受管remote完整SHA/clean verify，未升8c/未接AST API/未编译开发克隆。420个Git blob逐SHA全部等最终命令受测manifest，staged-tree-identity.json/commit-identity.json列全；测试在precommit HEADeca6加此完整树上执行，原report.host_revision保eca6不冒新SHA，以blob绑定新提交。
- 一次最终完整全验每项exit0：`build/j-main-cont/c/j4-shadow-close/final/ledger.json`完整argv/env/elapsed和command-0..11.log。Swift503P/1旧attended skip（SwiftTesting488总含1skip，XCTest16P）；workflow226P，HTTP85总=84P/1旧skip；setup、当前/0621全范围format、host layers、commands、build、两锁verify、diff均独立0。新原生计数来自本次命令，不用旧492/503加法预估。未额外无因重复Release：产品代码仍已签功能层，Release37.8338原件范围不扩大。
- 原30场景完整results逐树与本块基线全同，27P/3NA、资产546fbc…同字节；J2 70ops/78samples/41观察/251反馈/248transport0diff，J3leaf81990/0；77个schema2产物39313原事件19434持久化严格Reader/cold节点，strict8498(stage2712/preflight2892/receipt2894)原UTF8全字段0差。verification-proof.json逐数；原8native黄金20步Git/fixture/generated逐byte同，native-goldens/保存本次generated；29fixture SHA不动，8c75只指固定编码--describe discovery原义。原actor/source/UID/time/array顺序与多重性不归一。
- 方法声明对应method-map.json原ID无删除/改名，所有新增完整列；旧packager两metadata case保原10path+逐hash校验并加真实4源=14，Package按49ad新blob、旧8runtime源+LICENSE字节同，四消费fixture仍SP；strict reader rawdup/closed/schema2/canonical/ref/lineage/actual.input/nested DTO负控与失配必失败保留。原nil/多重receipt未证归属独立栏，不作策略差异/NA，不偷first配对，原所有红/慢/随机/v1证据不删。
- LOC：loc-and-stage.json按KIT_PROPOSAL物理行（空行/注释含）记录；proposal两反馈文件eca748行/current993行，增加的是shadow/adapter仪表，不是抽取收益。Kit反馈4生产源220行。此阶段common runtime删除/切换0，授权guard/scope predicate/native最终判定/receipt记账概念仍native；不把220或993算语义重复百分比、不相加重叠组。后续CUT真删除与跨host连续>=4同文按精确最终树另算。
- 完整源码diff318293B、420源SHA、逐Git blob、LOC/方法/原始raw/测试报告均在final/HANDOFF.md及同目录；本地完整对象交Root审准前不推。新精确CI尚未创建，无新CI通过声明，不能用eca旧254s或本机suite推测<=300；推后须gh核精确全mandatory/whole含queue/cold/post。C Core-primary CUT仍等B精确全绿与另准，GUI/INDEX/Pipe/资格/预设/map未动作。

J4影子推送登记：Root审准完整aab299d后再次status/fetch成功，远端仍eca6；正常push main成功（无force/amend/tag/Release）。本地HEAD=origin/main=aab299dc3d75f2af18b96fe84aec1e2af47a4f85且clean。精确新CI **44080148451**，created2026-11-17T12:07:09Z，初始in_progress；完整API初件j4-shadow-close/final/ci-initial.json，push-proof.json绑定身份。终态/四jobs/whole300由Root接手核，当前不声称通过、不rerun。产品仍native-primary；GUI与CUT均未开工。

### aab影子CI首次结构诊断（2026-11-17；只读）

精确run44080148451最终FAILURE，fresh no-cache API已completed，created12:07:09→updated12:21:59整890秒；此前cached in_progress读数范围更正，未取消/重跑。三job成功，app134028293414功能各step也全success，native test617秒非timeout；唯一失败whole预算。app原log编译143.60s、H10两例140.668/466.145、suite609.801，HTTP3/2/3、bundle13、startup2秒。原件j4-shadow-close/ci-structure-readonly/run-fresh.json/app-job.log/DIAGNOSIS.json。

C当前aab clean/49ad未改，未GUI/CUT；仅一次同已编译binary原两H10自有PID CPU/RSS sample，exit0、suite111.704秒，原结果16.849/独立94.855（完整argv/环境/source/binary SHA/CPU与samples存profile/）。early窗口storeInput87.10%、stepEncoding64.98%；independent export66.32%、strictReader29.76%含JSONObject26.00%、cold34.21%含shared decode10.21%、stepEncoding44.24%，均嵌套窗口子树不是整run加法。不臆称617秒唯一因scalar异常、ObjC或资源争用。

最小只读方案ci-structure-readonly/PLAN.md：等待K严格AST/保真公共测试支持远端精确green，统一Tests helper完整raw gate→保真AST→共享入口，原Data独立reference逐所有raw full encodeInput bytes+Double bits/UTF8；实际persisted Reader/cold/lineage/field/阈值/所有503+1旧assert全部保。其他memo/IO只按新阶段计时证据另提，当前无Source/锁/测试断言改动或新提交。用户300规则未获豁免，原890红不重跑。

诊断计数精度勘误：上一段本机原结果测试应为stdout直接记录的 **16.848秒**，不是16.849；独立94.855秒、suite111.704秒不变。完整argv elapsed=114.53791579196695秒；ps采样最大RSS=534000KiB（非全程精确峰值）。原stdout/profile原件不改；只读PLAN对应笔误已更正，无源码/锁/测试更改。

### aab CI FIRST整体只读方案补齐（2026-11-17；未实施）

完整具体方案`j4-shadow-close/ci-structure-readonly/FIRST_PLAN.md`，四lane逐step API墙钟`STEP_WALLS.md`/step-walls.json。native前242秒=compile API161+其余81；Swift内部143.60不是整个compile step，另约19.713秒Planning启动观察不能相加冒独立phase。测试617、后至updated31，whole890。当前三个mac lane均Intel26.6，preflight不另编ARM；依赖组合cache miss、编译restore eca真实key与源码编译完成消息证明已保存，不用每文件消息数量冒耗时。

FIRST不只等parser：Tests完整字段node tuple代历史数组线性memo扫描、不可变ref的有界canonicalData缓存且actual.input仍独立完整encode核、每真实type/case首次布局校验与逐record动态门保；统一K.decodePayload(raw)直接AST→decodeInput(payload:)，不经NSNumber visitor或旧trialdecode。代表sample更细specific-expression-proof.json显示full payload equality早27.89%/独立20.92%，Mirror仅1.45%/0.93%，均嵌套窗口不相加、不外推整CI。oldData完整77/19434接受集/UTF8/bitPattern迁移proof及所有strict读盘/cold/字段负控不能省。

编译准备列独立工具phase报告与同scratch/manifest策略验证提案，保原所有setup/D9/layers/gate/编译与link/HTTP/bundle，尚未实施缓存mtime或拆testtarget新DAG。现前后固定段已占273秒，不能凭parser或本机profile推测300；若仍缺cold余量，需按实际phase另审结构，不拿warm覆盖失败。只读期间仅读源码/旧log/本地swift package --help，未编译新Kit/重跑全套/改Source锁YAML/启动GUI或CUT。

### C J4 FIRST完整性能结构组交审（2026-11-17；本地完整提交，未CUT/未推）

- 提交 **f8dc367675829f093f6ae92766b86e7dd7cc8acf** `perf(test): reuse complete feedback shadow traces`，tree **438ba338c34fefa905a575f9081c7fb4d62baded**；Git26文件1348+/1553-。开工及提交前fetch成功，origin/main仍aab299d；main工作树clean、ahead1，未push/tag/Release。完整短交接 `build/j-main-cont/c/j4-first/final/HANDOFF.md`，完整源码diff complete-staged.diff，419 Git blobs逐SHA同最终受测清单与身份commit-identity.json/staged-tree-identity.json。
- 113份生产Swift源逐byte同aab；J4产品仍原生决定，Core只是比对对象。SP5ff保持；内核正规受管锁升远端已绿 **8c8b58e48b3c2a8239ce882821ee3edeefb99ec7**，四runtime targets共12源逐byte同49ad（kernel-runtime-same.json），新严格AST只Tests用；没有编译dirty/未绿/开发克隆。无GUI/CUT/INDEX/Pipe/设备资格/预设/map改动。
- 三helper原Core/App两份各自逐byte同，Catalog479/Reader203/Reference370，移为唯一Tests support531/136/394；method-migration.json列原两路径→新路径/行/SHA，801个原方法声明regex观察全部保（不是执行case数）。Support只依赖Core/Conformance等已有依赖，不依赖App、不入任何生产product；普通Core import与Reference的DEBUG体确保Release不需@testable。生产/原Tests优化模式不动，只有Support Debug **-O + -assert-config Debug**，严格层图/精确flags负控拒绝外溢、Release配置、-Ounchecked或删断言配置。
- A1统一 `K.decodePayload(raw)` 直接精确AST→semantic入口，不用NSNumber visitor/旧ScenarioPayload trialdecode；A2所有字段完整child-node Data tuple，hash仅索引，单exact bucket只保最后一项raw完整比较快路径，nil/重复ref不当身份；A3值型8MiB expected canonical bytes缓存，actual.input仍逐次独立完整encode核；A4每真实type首次layout/codec shape验证，动态record闭集/缺字段/rawdup/完整谱系每条仍核。原15字段miss、UTF8/NFC、±0、null、顺序/重复、copy/discard、错ref/parent/actual input等保且新增负控。
- B1/B2显式phase-report、CI同scratch/local manifest，原无参argv/stdout/marker语义保；全部validate/两ensure/Package verify/dump/layers/exact preflight gate/所有原native与HTTP/bundle/startup仍执行。自然build/前缀先剥再安全build_path，不产生build/build；namespace及Git元数据/symlink先验证才诊断Git、不读写外源。默认本地build/Release/package命令不变，CI Debug bundle显式local；原两项exact argv测试仅迁移至新增显式参数的完整命令，原数量/顺序/失败传播/时限断言保，未删除或放宽。
- 同原两H10代表：aab111.704秒，首完整tuple反慢189.845秒（保原件），增加精确last快路径95.073秒，再仅Support O+Debug-assert **53.261秒**（argv55.670624）；所有CPU/RSS/sample/原输入/raw在j4-first/profile*。不得外推CI300。真实当前优化后二进制Support.generated缺provenance子进程 **signal5**，原条件守卫新增诊断消息精确命中，原逻辑不变；optimized-trap.log及原child复制日志可核，非另编空checker。16项定向layout/input/schema/branch/完整codec与缓存负控通过。
- 8c迁移一次完整old Data入口兼容原件 migration.log：**77文件、274012原JSON行、19434输入、236125 number-bit检查全部bytes/UTF8/null/bool/Double bits一致**，最大行29280B未超1MiB；不把昂贵旧trialdecode重新塞回每次cold路径。实际每export仍strict读持久化schema2/header/definition/event并逐branch cold真实input-only，全字段/全部步数不减。
- 最后完整13命令逐exit/argv/env/elapsed在final/ledger.json与command-0..12.log，全部0：**508P/1旧attended skip**（SwiftTesting493总含1skip、XCTest16P）、239 workflow、HTTP85总 **84P/1旧skip**；Swift全命令57.428635秒，两formatter含0.62.1/边界/命令/两锁verify/diff均过。独立另scratch冷Release **43.99秒**，最终Release同scratch增量2.287504秒，分标不冒冷。完整命令前后419源无漂移；未用本机数冒CI结果。
- Root与独立审唯一P2：本FIRST新增post-identity诊断失败仍留configured成功marker，**中间候选真实1F→修后1P**，不是aab历史产品缺陷。修为统一失败清marker，默认无参执行保。tool-rework1保存红完整源码SHA/原源码、精确负控stdout/argv、green.log与最后6命令ledger；最后完整workflow **240P（18.740秒）**及所有必要工具各0。two-blob-delta.json证明相对上述508/HTTP/77受测树仅setup Python及其新负控2blob变化，另417全同；依监督要求没有无因重跑508/HTTP/77。最终419 Git blobs逐同该新完整SHA。
- 全77对aab离线证明 final/full-byte-comparison.{json,log}：**39313事件、19434完整input与whole step逐bytes0差，8498 strict**；12行仅proof_authorization原数学Set反射序，每old/new/file/event保，不改原件/业务ID/time/反馈数组。另真实中间慢件60文件/36944事件/17930 input+whole step、8358 strict全0差，11个同类Set序行单列，未把60冒77。
- assets-proof.json：29本仓fixture逐byte不变，8真实generated native黄金20步逐byte==aab Git==fixture，原件复制native-goldens。场景27P3NA、资产546fbc…不变；30业务results及所有其余字段与旧受测报告相同，**只host_revision真实eca6→aab来源delta**，不称整JSON字节同。原proof脚本错误地要求source身份也相同的失败保留，修的是证据假设，不改测试/场景。J2仍70/78/41/251/248零差，J3 H1081990零差；8c75仍固定编码--describe基准，不冒任意HTTP wire。
- 本组生产概念重复/运行时切换删除量 **0**，源码113全不动；测试helper去重与性能不当J4 CUT收益。起点完整503P1skip/226workflow/84HTTP1skip与aab精确CI44080148451功能绿/whole890失败原件仍前段路径可核，未取消/重跑。当前新提交尚无CI，必须Root完整审准才push、精确新四jobs/overall whole<=300（含queue/cold/post20reserve），不拿暖cache/代表53秒代签预算。后续GUI/CUT继续按Root顺序另准。

FIRST计数字段排版澄清：上段“J3 H1081990”应读作 **J3 H10：81990 次比较、0差异**，与原command-5.log完全相同，无新度量或重新执行。

FIRST推送登记（2026-11-18，本地时区）：Root完整审准f8dc367后status/fetch成功，origin仍aab、无远端语义前进，正常push main成功；HEAD=origin/main=**f8dc367675829f093f6ae92766b86e7dd7cc8acf**且clean。精确新CI **44121318088**，created **2026-11-17T16:03:12Z**，初始in_progress；no-cache完整API原件j4-first/final/ci-push-initial.json，push-proof.json绑定身份。Root接精确四jobs/overall/whole300终态，当前不预签绿；旧aab失败未rerun，无force/amend/tag/Release，无Source/GUI/CUT/INDEX/Pipe后续动作。

### f8dc FIRST精确CI与SECOND只读诊断（2026-11-18；冻结，无新Source）

- 精确44121318088 fresh API最终FAILURE，created2026-11-17T16:03:12Z→updated16:14:14Z，whole **662秒**；workflow-unit/preflight/Linux success，app134173136768所有功能步骤success，仅whole300预算fail。原aab890与f8dc662均不取消/不rerun，不拿功能绿当签收。正式原app日志由Root connector成功取得 `build/j-main-cont/supervision/c-f8dc367-app-job-connector.log`（275434chars）；旧c-f8dc367-ci-full.log0B是CLI EOF错误，不当日志。自身fresh run/jobs原JSON与逐step在j4-first/second-{run,jobs,step-walls}*。
- 主路径aab242+617+31→f8dc **202+423+37=662**。setup40→28，compile API161→132（内部143.60→121.96，两个边界不相加），H10两方法121.384/294.863、suite416.315；三HTTP共8、bundle17、startup4，gate1秒无长等待。三mac均Intel26.6，不是preflight另编ARM。组合依赖cache miss、恢复aab编译cache属于混合状态，不称完整cold/warm。
- 唯一额外小诊断artifact11299B（app Python times/phase，非重复大下载）原件second-readonly/app-small-diagnostics.zip，实际setup/phase.json：dump **26.298244658s**、SP ensure1.332277024、Kit ensure0.546926605，其余约0.336s；两个库起点不存在，终点clean浅clone。未臆归网络/SDK，dump内部compile/evaluation仍未分清。
- phase-proof.json按scope分：独立case60个Txx产物read83.117/cold73.604/encodeStep50.667/decodeAST29.792/inputEncode5.231/intern4.530，总246.941，对294.863余约47.922未分解；另17focused/golden40.298不混算。原30结果case同样装shadow且逐entry强制检查，但没有export，121.384没有这些metrics；不得拿77总287.239去减其suite，也不把该case影子关掉当去重。
- 本机现有Debug对象DWARF compile-unit确认Support optimized=true，生产Core和K严格parser没有该属性（local-object-optimization-proof.json）；既有Root-reviewed Package/layer和真实CI signal4说明断言保，但CI普通build日志未输出frontend argv，不冒直接命令行验证。复用已有同Swift-source representative samples，不另跑全套；AST/host表示/J3各窗口百分比在existing-optimized-stack-proof.json，嵌套不相加、不外推CI速度。
- SECOND只读方案 `build/j-main-cont/c/j4-first/second-readonly/PLAN.md`已交Root：保原两个H10完整body/全部场景状态进展，建议测试作用域mandatory ack的有界诊断worker，捕获完整immutable step/row、每recorder FIFO，真实candidate.apply/strict比较/filter/IO时点不变，case结束前完整持久化读盘/cold必须收口；另K test-only Conformance同模块优化需先合法性probe、成对source/build cache需独立Root审，不复制/alias/改mtime绕边界。原全部508/240/HTTP/字段/步数/期限/硬件边界继续保持，新的41秒native预算余量只是当前239固定段+20reserve的算术限制，不是达标预测。
- 本阶段仅日志/API/现有对象/源码只读，f8dc main/origin clean，无新锁/Source/YAML/提交/推送，无GUI/CUT/INDEX/Pipe；等待Root裁定，不以新label或空提交刷绿。

## J-FINISH F-1 CI 分类草案（2026-11-18）
- 开工 clean，fetch 后本地与远端均为 `f8dc367675829f093f6ae92766b86e7dd7cc8acf`；尚未提交或修改 CI。
- 分类表：`XTouchCompactDev/docs/testing/ci-layers.md`，含原 run `44121318088` 四 job 每一步实际耗时与所有检查去向。
- 原 run created→updated 为 662 秒；native 编译 132 秒、Swift 测试步骤 423 秒；仅预算检查失败。
- 只建议把完整双 owner 迁移证明 `independentNativeAndTypedOwnersMatchEveryApplicableControllerStep`（294.863 秒）移到独立 workflow；方法、输入和断言原样保留。
- 产品 30 场景回归（121.384 秒）、8 份原生黄金及 20 步独立比较、全部其它 Swift/Python/HTTP/安全负控仍逐 push 运行。并发 case 时间不相加、不冒称独占 CPU。
- 独立 workflow 计划手动、每夜与相关路径触发，30 分钟；同一 SHA 绿才可切换/交付。三份 G-6 是 BCR 专属，Compact 对应原 8 份黄金。
- 原日志、run JSON、全部 Swift case 时间与 SHA：`build/j-finish/c/`；当前证据约 964 KiB。等待监督批准分类后实施，无实机操作。

## J-FINISH F-1 分层实现待审（2026-11-18）
- 监督批准只移动完整双 owner 证明；其余原场景/黄金/回归不变。产品、原测试源码/断言、阈值、fixture、两锁均未改。
- 新 `full-proof.yml` 手动+每夜+相关路径触发，30 分钟；normal 用明确 regression env 与专用 Python shell，只认可原 Swift test argv，打印实际追加的唯一过滤并透传退出码。
- 首直接加参数触发原精确 manifest-cache 命令形状断言：239/240 通过；按监督批准的透明入口修复后，原相关 13 项通过，未改旧断言。新增 4 项独立入口/argv/全集配置验证通过。
- 原 module-qualified 正则只命中 list、实际未排除；真实执行发现后改为唯一方法名。两 workflow 执行前强制 inventory 仅命中批准的一方法，未来同名/近名冲突拒绝运行。
- 最终真实入口运行 492 项 Swift Testing 全过，日志确认唯一完整证明未执行、30 场景回归与 8 份黄金和固定 pin 接受/拒绝比较均仍执行；list 509 声明分为 508+1，交集 0、并集完整。
- ruff check/format、命令清单验证和 diff 检查通过；现有 binary 的本机运行不冒充新提交云端编译证明。
- 5 个改动路径与完整本地检查已交监督，尚未提交/推送；原失败记录与最终日志在 `build/j-finish/c/`，未连接实机。

## J-FINISH F-1 已推待云端验收（2026-11-18）
- 监督审准后再次 fetch/status；`0b37ec6a41795c93cf398120edd141a7be1881ca`（`ci: separate complete controller migration proof`）已从 f8dc 正常快进推送 main，工作树干净。
- Normal run `44136327783`、路径自动完整证明 run `44136327776` 同 SHA 运行中；未提前记绿，等待自动证明结束后按任务书手动触发同 SHA 完整证明。
- 新基线 GUI 只读方案为 `build/j-finish/c/gui/PLAN.md`，重新定位当前 canonical owner、immutable Mock-only、专用最小 display FD/listener、独立显示投影与实际 GUI/SDK 验证；尚未改 GUI 产品。

## J-FINISH F-1 首次云端失败与格式修复（2026-11-18）
- `0b37ec6` normal `44136327783` 最终 198 秒但 failure：preflight 新配置测试文件格式不合仓库 Ruff 配置，app 按原门拒绝继续；Linux 与 workflow-unit 成功。
- 原因是本机先跑默认 Ruff 配置，遗漏 `configs/ruff.toml`。已用仓库格式配置仅改新文件3处换行，同AST；不改断言表达式。
- 完整 `python3 configs/format_repo.py --check`、新增4配置测试与diff检查通过，监督审准后 fetch 再提交 `05dbee1e68cad9891e7c5aae5e65b31b195d378d` 并正常推 main。
- 原失败与preflight小型artifact保留在 `build/j-finish/c/`；不重跑旧run、不调整预算。新精确SHA验收尚在等待，F1未记完成、未开F2切换。

## J-FINISH F-1 预算未达与完整证明（2026-11-18）
- `05dbee1e68cad9891e7c5aae5e65b31b195d378d` normal `44137169205` 最终 failure，created→updated 503 秒（17:27:23Z→17:35:46Z）；排队也计预算，未豁免。
- preflight/workflow-unit 的预算步骤失败；app 原 exact-validation gate 因前置红而拒绝后续 native 执行，不能记“native功能全跑过”。逐步实际时间在 `build/j-finish/c/ci-05dbee1-final.json`。
- 同 SHA 自动完整证明 `44137169185` 成功 613 秒（17:27:23Z→17:37:36Z）；其结束后手动完整证明 `44139723434` 成功 785 秒（17:41:21Z→17:54:26Z），均≤30分钟。
- GitHub dispatch 不接受该完整 SHA 作为 ref（422 原样保留），改指定当时仍精确指向05dbee的 main，并核返回 run.headSha 一致；没有重跑旧失败 run。
- F1 分类与覆盖迁移已实现，但300秒验收未达，本轮不再性能循环；不做C feedback cut，J4保持已签影子，调度仍native。F3完整GUI组独立继续，不冒F5交付门已过。

## J-FINISH F-3 GUI 完整组最终待审（2026-11-18）
- 基线 `05dbee1`；最终15路径冻结，未提交。`build/j-finish/c/gui/complete.patch` 为82,050字节；`source-manifest.json` 426文件记录最终SHA。
- 显式 GUI profile `xtouch.compact.gui.virtual`、simulation；同一ConsoleModel.session/mock，无第二参数owner。最小display listener/私有FD、永久NullMIDI/NullOSC、volatile语言与无业务存储；默认路径/两锁/原产品合同与fixture未改。
- 两次独审集中返工：第一次关闭配置低层/宏/库与active显示授权旁路；第二次关闭inactive撤权仍记账和语言suite持久化。最低配置12入口、同秒61次拒绝后仍完整60次额度、双sequence/feedback不变、原普通语言持久化与volatile隔离、层的原机制方向均有定向绿；不删旧断言。
- 原完整Swift一次：Core254/App194/MCP26/Journal23全过，Localization4中1项新文案缺key失败；复用原key后仅相关1项复验通过。8黄金20步、J3 81,990叶子、J2 70操作78样本零差；之后只跑修复相关检查，未冒称最终全套重跑。
- 244 Python workflow全过；最终8 GUI初版测试与之后相关3/2/1/5项分次通过；仓库format、层边界和diff检查通过。首次FD背压测试未填满实际容量的红也保留，修正harness后绿。
- 原Release GUI双protocol正常/失鲜/SIGTERM/断开清除8项，加SIGINT/clear已接受后真实TCP丢回执4项均过；不确定clear只发送一次。中间AX错id未命中0→0原件保留，正确surface.encoder.1 AXIncrement成功0→1。
- 最终Release binary SHA256 `2f660284b731d53e05b915b4756b445f8fdc9fa33813f5e73b6b673afb4d634a`；SDK1.5 SHA256 `0a215f51e5b29ab5ec63c972148d4a3834467bb0111488f9220e8c23070a9e01`。`final-release-identity.json` 如实记dirty precommit HEAD05dbee，不冒远端干净交付。
- 同最终binary的 `final2-window-summary.json`/截图/AX证明可见fader64→23→0、业务target0、反馈输入不变；实际AX输入0→1；实际Rename越界先撤销endpoint，正在运行caller清除失败非零可见。属于窗口/AX自动化，不是人手或实体证据。
- 所有GUI进程退出、桌面释放；最终hash交独立审查者核对，待监督准提交。F1 normal预算未达，不做feedback cut或F5交付，不写Pipe/库存。

## J-FINISH F-3 最终审准推送（2026-11-18）
- 监督与独立审查者对最后15路径、两轮返工及最终Release身份签收，无剩余阻止项；再次fetch/status/diff检查后提交并正常推送 `b45ba7c7137e4eec41a680474b203a52f089ee96`（`feat(gui): expose canonical virtual display surface`）。
- 15路径942行增/23行删；426个最终source-manifest SHA逐一对已提交blob，差异0；工作树clean。原产品测试文件、Package、两锁/冻结fixture无diff，新增GUI测试独立。
- 最后相关5项（含inactive撤权完整60额度、volatile语言、12配置入口与层权限）通过；同最终binary的实际Window/AX配置越界使listener撤销、caller清除失败非零证据已签。
- SP仍 `5ffbac79699505a76298172e8e6f28f7de3df88b`，Kit仍 `8c8b58e48b3c2a8239ce882821ee3edeefb99ec7`，均为可达已绿来源，未升锁。J4反馈仍影子、调度仍宿主。
- 推后产品冻结，精确normal/自动完整证明与随后手动同SHA证明待云端；后续结果只追加本报告，不新增host docs提交或重跑旧失败run。未交付/未改库存/Pipe/发布资产。

## J-FINISH 最终 main 每次推送 CI 结果（2026-11-18）
- `b45ba7c7137e4eec41a680474b203a52f089ee96` normal run `44145566868` 最终 failure，created→updated **340秒**（18:13:50Z→18:19:30Z），仍未满足300秒。
- preflight-macos、workflow-unit-macos、core-linux全部success；app编译/链接/cache成功，但原exact-validation gate因whole-run预算到期拒native，末尾budget步骤也失败。其后native回归、HTTP、GUI启动未执行，不能写“全部native功能云端通过”。
- 全部job/step实际耗时：`build/j-finish/c/ci-b45ba7c-final.json`、`ci-b45ba7c-step-times.json`；失败原日志 `ci-b45ba7c-failed.log`。
- 不做额外优化、预算豁免或旧run重跑；自动完整证明 `44145566993` 同SHA仍在运行，结束后再手动同SHA。产品和host文档保持冻结、工作树clean。

## J-FINISH 最终 main 自动完整证明与手动门（2026-11-18）
- `b45ba7c` 自动完整证明 `44145566993` success，created→updated **856秒**（18:13:50Z→18:28:06Z），独立30分钟门内；其成功不替代normal340秒预算失败。
- 自动结束后核远端main仍精确b45，手动触发 `44148313253`；返回headSha逐字核为 `b45ba7c7137e4eec41a680474b203a52f089ee96`，终态尚待。
- 自动run原日志、SHA与实际证明计数保在 `build/j-finish/c/proof-b45ba7c-auto{.json,.log,-summary.json}`；不保云端完整原始trace资产、不冒所有native suite都在这条独立workflow执行。
- 只追加root交接，产品与host文档不再改；未重跑任何旧失败run。

## J-FINISH 最终手动证明终态（2026-11-18）
- `b45ba7c7137e4eec41a680474b203a52f089ee96` 手动完整证明 `44148313253` **success，903秒**（18:29:02Z→18:44:05Z），同SHA、独立30分钟门内。
- 最终normal `44145566868` failure340秒；自动完整证明 `44145566993` success856秒；手动完整证明success903秒。两种完整证明通过不能覆盖normal预算失败或替代其未执行的native检查。
- 手动run原日志、JSON、SHA与实际计数：`build/j-finish/c/proof-b45ba7c-manual{.json,.log,-summary.json}`。中途本机 `gh watch` 一次GitHub API EOF仅为读监控失败，随后API读到真实success；未重跑run或改变产品。
- 最终本地main=origin/main=b45，工作树clean，SP5ff/Kit8c锁不变。F3完整GUI已审准推送、F4已签，无新代码或文档提交；F1预算未达，C feedback cut和F5交付不做，未改库存/Pipe。

## 2026-11-18 常规 CI 恢复

- `e6fef2a` 让精确 SHA 的前置作业保留完整 manifest 检查，原生作业直接准备已验输入，签名烟测复用本作业链接的 Debug 程序。`44216110509` 全部功能成功，预算失败，333 秒。
- `2e0cb9b` 复用首次测试编译已生成的四个程序，精确校验存在与执行权限。工具链版本与缓存身份复用一个命令，输入不变时复用已恢复缓存。新鲜本机构建生成四个程序及 523 项声明，全套工作流 245 项通过。`44219017182` 原生排队 163 秒，整套 444 秒，预算失败。
- `e1c76f7` 将完整证明放到标准 arm64 池，普通 CI 继续用 Intel。`44219638795` 的原生作业等 runner 105 秒，执行 274 秒，整套 379 秒。全部回归、三组 HTTP、签名和真实启动成功，唯一失败项是预算。准备 1 秒、编译 73 秒、原生回归 109 秒，实际复用缓存。原件见 `build/ci-recovery/c/`。
- 三个提交均只涉及 CI 和测试运行工具，产品、测试用例、两锁和外显合同没有改动。普通 CI 门未过，反馈仍在影子状态，交付继续等待。
