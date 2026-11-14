# J6 文字残留与 BCR 按键灯声明静态复核（2026-11-17）

状态：**独立只读证据/建议，尚未修改产品或活跃文档，不是实体资格签收。** 固定Git对象：B `3b5725be4aa7466590f58b16d21913fc3e1ef077`、C `eca6f3bb1f5c04018e319691b67640340d379345`、SP `5ffbac79699505a76298172e8e6f28f7de3df88b`。未把B/C正在写的J4 WIP当事实，未访问旧Documents检出、用户学习map/硬件配置、专门硬件验收文档或任何冻结交付文件；未运行GUI/MIDI/服务/host tests/全量。

只读原件在 `build/j-main-cont/a/text-profile-review/`：`manifest.json`保存40个固定Git blob（B24/C12/SP4）的完整SHA/长度/行数；`read-commands.json`保完整git-show argv/exit（另有1个候选脚本路径在该提交不存在，只是路径探查，不是产品检查失败）。`text-scan-evidence.json`与两`*-active-v3.log`保最终直接字面git-grep命令及输出；初次word-boundary写法未匹配到已知迁移注释，已保初始日志并改用实际`v3`字面检索，不把错误查询的无输出充当结论。以下行号均来自该固定对象，不是WIP。

## A. 活跃文字：确认要改、保留与实施后再补的最小清单

|项/精确位置|静态结论|交给B/C完整文档组的最小建议|
|---|---|---|
|两host活跃help中的“v3”|对Sources/configs/README做字面检索：B仅`Sources/BCRSurfaceDomain/HardwareMap.swift:49`的旧map迁移注释；C无命中。Provider/ProfileTool/两C headless help无v3残留。|**没有一条已证实的错误help待修改**，不能按旧任务书造修改。B `docs/CONTROL_MAP.md:127,193,274`为真实历史格式迁移说明，保留；归档/只追加报告/冻结资产不重写。|
|B当前交付说明SDK名：`docs/SURFACE_SIMULATION.md:206,315`|正文与可执行示例仍写`surface-control-sdk-1.3.0.zip`；同一已推提交`configs/package_provider.py:35,129`实际打SDK1.5.0。这是**活跃、可确认的旧文字**。|改为本次交付真实SDK1.5.0名，或由artifact manifest确定SDK路径；**合同/默认profile仍1.3**，不要把wire版本也改1.5。该文`:308`只列两个runtime包，需补诊断/面板包与独立test-support说明，以实际打包名单为准。`:260`若说明“1.3引入的CAS行为”则保历史含义，不能机械替换所有1.3。|
|C `docs/SURFACE_SIMULATOR.md:375–379`|该段称“shared SDK1.3 round trip”，又说从当前受管源导入；当前packager/sdk已1.5，存在SDK版本与contract1.3混称。|明确“锁定当前SDK对默认contract1.3的roundtrip”，另单列真正冻结旧SDK兼容测试；保原旧版本断言/证据，不改旧SDK字符串。其他现行打包SDK1.5正文已更新，不需再改默认wire1.3/1.4。|
|B候选说明：`Sources/BCRConfigurationAdapter/HardwareRoleCandidate.swift:134–146`、`docs/PROVIDER_QUICKSTART.md:112,144–146`|candidate明确`ready=false / software_ready=true / hardware_qualified=false / unverified`，fake-device或离线通过不授资格；这些不是过时字样。|继续保留；把“已推main/干净构建”与“未发布candidate”“实体资格”分开。不要因为J6演练/GUI做完就把候选改成已资格。当前没有根据把此处描述判错。|
|C `docs/SURFACE_HARDWARE.md:212–215,232`与packager provenance|“combined candidate root hardware1.4 / simulation子目录1.3”描述默认包两个不同profile；`local-unpushed-candidate`是按真实ahead动态生成，非所有candidate都声称未推。|不是现成错误。若要改善可读性可写“unreleased delivery candidate”并保持真实provenance；不得换成已Release/physical-qualified或把默认主manifest改1.5。|
|B `README.md:358–359`；C `docs/SURFACE_SIMULATOR.md:730–735`、`docs/SURFACE_HARDWARE.md:306–311`|固定基线下GUI尚未开放shared-control endpoint，CLI连独立服务、GUI渲染已有另一范围证据，这些限定当下仍真实。|在**实际GUI J6完成且验收后**另加“显式GUI virtual模式/新profile/最小凭据/实际SDK CLI”入口；保“普通GUI默认关闭”与旧legacy边界，不提前把未来计划写成已可用。B README358同时补下节按键灯原因，不能泛称BCR协议不支持灯。|
|手写设备地址：B `docs/CONTROL_MAP.md:36,180–189`，C `docs/MIDI_PROTOCOL.md:21–41`|前者明确Mock-only序号及NRPN协议常量，后者明确Standard TX/RX不同地址空间/灯环模式/禁止自动模式切换，属于**设备协议知识**，不是可随意删除的业务地址残留。|保留协议表与其未验证范围；消费者/GUI演示说明使用稳定control ID+本次profile/map，不另手抄某个学习map的CC。未读取用户map，不能宣称已重新核对任何具体实体地址。|
|B生成交接地址的机制：`configs/check_handoff_addresses.py:56–75`、`configs/package_provider.py:21`|现已有按**本次所选map**渲染表格的路径，未出现control则写unavailable；脚本另有检查历史参考表的模式。|新交付继续从所选map生成，不把固定参考表当所有自定义map的前置条件。本轮未运行该脚本、未读取它引用的专门验收文档/用户map，也不改既有F/H/附件原字节。|

结论：这次确证的活跃文字修正主要是B旧SDK ZIP/包成员说明与C“SDK1.3”措辞；未发现需要修的v3 help。候选未资格、协议地址表及历史迁移语义应保留。GUI入口说明是后续实现完成后同组更新，不能提前刷成已完成。

## B. BCR hardware profile 无按键灯的正式一页判断

**建议监督裁定：无需新共享字段/工具/能力；维持当前默认map、visualization-only策略和实体资格状态，公开静态原因。本轮不新增资格或发送授权。** 现有合同早已支持`ControlFeedbackKind.indicator`（SP5ff `ControlTypes.swift:11`）；B hardware builder也不是全局禁按钮灯。不能以“Mock画得出来”或“CC/Note能编码”推成“当前实体map已证明可点灯”。

|层次|固定代码证据|它能证明/不能证明什么|
|---|---|---|
|Mock/GUI渲染与模拟合同|B `SurfaceControlAdapter.swift:179–190`按键声明`.indicator`，只对momentary且真实可rest者声明hold；`SurfaceSession.swift:849–863`有Mock显示校验/写入。|软件有独立按键显示路径；不是物理LED地址或输入边沿的证据。|
|可表达的协议/host输出词汇|B `MIDIModels.swift:246–265`可按所选身份编码CC或Note反馈；`HardwareSurfaceControlAdapter.swift:240–245`把indicator off/on/blink映到0/127/96，已有`x.bcr.indicator_blink_static`（`:69–71`）。|发送词汇和既有语义已足够，无需新generic“button-light”字段；blink是明确的静态表现，不冒称固件真闪烁。输出字节能构造不说明LED在当前preset真的接受该地址/效果。|
|当前公开硬件声明|`HardwareSurfaceControlAdapter.swift:44–61`只迭代**实际learnedHardwareMap.entries**，`visualizationOnly==true`则`feedbackKinds=[]`，否则连续控件为value、按钮为indicator；`:75–79`仅存在真实descriptor时才宣告对应cap。|若所选map按钮皆visualization-only，就没有indicator声明；不是共享合同缺字段。若另一map非visualization-only且满足编码条件，现有builder即可声明indicator。该条件**不是**physical-qualification数据库校验，声明可用亦不自动授实体资格。|
|缺省与导入政策|`HardwareMap.swift:46–62`真实map只能显式学习、缺省entries为空；Mock preset独立`:133–141`。`ProviderService.swift:260–288`从空map起步，只在显式/owned路径读取所选map；不能以Mock fallback冒充实体。`BCRPresetButtonLearning.swift:54–57`新读入或已有preview按钮保持visualization-only；`BCRPresetAlignment.swift:161–182`补齐按钮标preview，`:18–21`启用功能默认false；`:203–214`只有显式enable才清该策略。|静态原因是缺少已学习条目或保守的导入/预览策略，不是“设备没有灯”。本核对**未读取任何当前用户map或冻结交付map**，不能把条件推理写成该台当前实机所有按钮字段已复核；精确实例仍以它自己的discover/所选map pin为准。|
|执行门与离线readiness|`SurfaceSession.swift:865–871`拒visualization-only、NRPN/越界；`SurfaceEngine.swift:827–845`即使有本地presentation也不对visualization-only发反馈；adapter`:225–254`仍须display权限+gateway parameterWrite+hardwareOutput.write+hardware来源+连通。`HardwareRoleReadiness.swift:113–139,168–186`已给visualization/encoding/momentary/display缺口原因；Report`:34–35`始终`hardware_qualified=false`。|只读理由/已有诊断足够解释缺声明；不能靠新cap、调大budget或演练通过绕门。readiness成功只是软件条件，不是实机资格。|

**候选为何不能顺手“开灯”：** `HardwareRoleCandidate.swift:65–78`仅在独立候选副本中清两按钮的visualization-only并保原学习身份/pressMode；`:134–146`仍明确test_only/ready=false/hardware_qualified=false，列出四项未取得证据：当前preset身份与学习地址匹配、逐按钮实际press/release、实际LED输出地址/编码与on/off结果、该候选/endpoint的在场整链验收。程序仅保留继承的momentary声明不能充当fresh观测。A只读代码，没有调用候选staging、修改map/preset、或发送任何包。

**最小公开说明建议（可放B README358旁、PROVIDER_API133旁）：** “按键灯在共享indicator合同及Mock中已支持；本实例只按所选学习map声明反馈。未学习或visualization-only按钮没有可写灯声明；候选/离线readiness不授实体资格。检查本实例discover和离线readiness理由，不根据设备型号或GUI渲染推定灯地址；实体显示仍须write策略与display权限及在场资格。” 这段不需要新的wire字段。若未来产品要求discover直接返回每种缺反馈的解释码，则另提精确显式加法合同请求；**本轮不申请**，不改旧Schema/错误。

未来要改变默认映射/实体资格，须用户另排在场验证并按职责窗口取得精确设备/固件/模式/endpoint/preset/map hash的fresh证据；逐目标确认真实输入与LED on/off、输出不被当输入、换代清未知/重连不重放、原双门及既有顺序/预算/失败可见。传输receipt、虚拟自有端点、Mock截图均不得代替物理观察；本任务不授权该验证或新增发送。Provider1.0与已发布1.0–1.3、冻结fixture、资格/学习map/预设保持原样。

## C. 交给后续完整组的最小动作

- B文档组修上述确认的SDK名/成员清单，并补“所选map→feedbackKinds”的原因说明；不要改默认map或把candidate改qualified，不重写历史/专门硬件验收文档。
- C文档组澄清当前SDK对contract1.3测试的表述；实际GUI endpoint完成后再补新profile/private cap/CLI路径，保普通GUI关闭与独立服务的旧行为说明。
- 两边新演示映射/说明从最终实际profile/稳定control ID生成，协议数值留在设备协议资料；不读用户map来强行消掉“未知”，不新增共享灯字段或默认cap。
- A本次未改SP5ff产品/宿主/Kit/Pipe、未升锁、无测试或真实I/O成绩；这份静态判断不代签后续文档提交、GUI实现或实机验收。需要改活跃文件时由唯一host writer在其完整任务组内落实并交审。
