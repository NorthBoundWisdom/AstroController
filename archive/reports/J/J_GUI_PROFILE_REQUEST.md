# J6 GUI virtual profile 正式声明请求（2026-11-17）

**状态：交监督裁定，尚未批准B实施。** 依据用户“新字段或声明由A写一页请求”。对象是B的 `build/j-main-cont/b/j6-gui/PLAN.md`（B基线 `3b5725be4aa7466590f58b16d21913fc3e1ef077`、共享SP5ff、Kit545），不是新增共享运行时。A只读SP `5ffbac79699505a76298172e8e6f28f7de3df88b` 核对，建议裁定为**既有host-private扩展机制下的新宿主档案声明，无需共享源码/SDK/Schema变更**。

**拟声明。** 仅实际GUI的显式 `--gui-virtual-surface` 启动产生 `source: simulation`、新profile ID **`bcr2000.gui.virtual`**、初始profile version **`1`**、host-private capability **`x.bcr.gui_virtual`**；不用只允许hardware的 `session.owned_virtual_rehearsal`。version `1`是该新档案的独立初始版本，不是合同版本。建议将无retention与显式N两种已存在能力组合一并写入首版声明：无N仍contract **1.3**；只有显式 `--surface-input-event-capacity N`（1…65536）才增加既有 `events.input_retention`、已有独立输入序号能力及第8只读工具，并声明contract **1.5**。此后对已采用档案再改解释/能力仍须有意管理profile版本；任何配置/来源/解释变化都换epoch，不能因profile名或mapping hash相同沿用身份。C未来同类GUI档案的ID/host-private名称由C另交其实际方案，本请求不替C命名或批准实现。

**既有依据。** SP5ff `Sources/SurfaceControlContracts/ControlTypes.swift:78–89,101–106,129–140` 已接受合法 `x.<host>.<name>`，且profile ID/version是明确值；`docs/versioning.md:11–16` 将host profile版本与合同minor、schema版本分开，并明确cap/ID/version不进mapping内容hash。`ControlTypes.swift:301–314` 已仅按retention/实体演练cap选择1.5，普通private cap不会升级合同。`SurfaceControlTools.swift:26–28` 的现有profile Schema为字符串ID/version和字符串cap数组，不需新字段。SDK `clients/python/surface_control/__init__.py:392–418` 已支持调用方profile allowlist、1.3/1.5、cap一致性和source约束。新的GUI档案不能冒称旧 `bcr2000.mock` 或hardware档案；CLI用B从实际GUI profile生成的显式 `--mapping PATH`，不扩大共享bundled map allowlist、不跳过身份/映射检查。

**安全含义与边界。** `x.bcr.gui_virtual`只说明宿主专用模式，不是权限、参数owner证明或零MIDI证明。B必须按其PLAN结构性永久Mock-only：同一个既有GUI canonical SurfaceSession/参数与render owner、无另建headless/参数字典；独立display-role凭据与listener；legacy tools、原生MIDI/Keychain/外部output工厂从底层不可达，source/endpoint/preset/restore等绕入口亦受不可变门禁。内部注册复用既有7工具（N才+1），对导出的display凭据只显示/允许既有discover/snapshot/events/feedback（N再+input_events）；input/renew/reset、旧参数/业务/设备工具一律无权限。GUI真实本地手势可以按现有interface输入路径记账，反馈不得写参数、产生输入或伪造物理观测；没有按键lease-rest证明就不得声明hold。以上是B实施/实测责任，不能由private cap或本次纯SDK小测代签。

**兼容范围。** 不新增generic capability、工具名、Schema字段、共享错误或SDK版本，不把设备名写进共享产品。普通GUI启动/旧工具目录、默认simulation1.3/hardware1.4发现、四冻结fixture、原生成JSON和发布附件均不动。显式GUI新profile/private cap是新增可发现的宿主声明，消费者仍显式pin ID/version/contract/cap与完整expected；不要求Pipe采用，不构成实体资格。B已有SDK1.5/共享5ff即可支撑此声明，不需要SP新提交。

**实际针对性验证。** `build/j-main-cont/a/gui-profile-request/` 保存从5ff Git对象取出的精确SDK、Schema、typed example与规则源SHA（`source-manifest.json`），以及完整argv/脚本SHA/耗时/输出（`command.json`、`check.log`、`results.json`）。纯SDK/Schema **4测试、0失败/0错误/0跳过**，实际覆盖无N的1.3与N的1.5样本均接受 `bcr2000.gui.virtual/1/x.bcr.gui_virtual`；profile ID/version allowlist错配拒绝；private GUI cap不自动开启InputEventCursor；simulation冒加hardware-only rehearsal cap拒绝。两样本mapping均 `8b7d0e4139b1c45c`，说明cap/档案身份不改变控制内容hash。样本控件来自现有typed合同示例，**不是尚未实现的B完整GUI profile或GUI安全证明**；未构造/运行宿主、GUI、MIDI或网络，SP工作树仍clean。没有重复全量测试。

**请求裁定：** 接受上述初始GUI档案/private声明及其两种已定义能力组合，按现有SP5ff协议由B实施；无需共享产品改动。若监督要求两个初始组合使用不同profile版本，只需B调整宿主声明/调用方allowlist，不需要新增共享语义。裁定前B继续等待，不以本请求冒称已批准。

## 监督裁定（2026-11-17）

批准上述B初始档案声明及两种已有能力组合；采用profile version 1，不增加共享代码/Schema/SDK/工具或错误。所需x.*与retention机制已在推绿SP5ff，无新共享提交/升锁必要。新GUI完整实现及真实GUI安全证据仍由B完成并交审，不能以纯SDK小测代签；C名称/方案尚未代批。具体实施约束见 reports/J_CONT_DECISIONS.md 同日GUI裁定。

## C GUI初始profile请求（2026-11-17，独立待裁定）

**状态：仅请求共享形状裁定，C尚未提交完整GUI实施方案，不批准产品/实机输出。** A只读工作区C固定已推Git对象 **`eca6f3bb1f5c04018e319691b67640340d379345`**（当前J4 WIP未用作事实、未编辑）与冻结SP **`5ffbac79699505a76298172e8e6f28f7de3df88b`**。建议C未来显式GUI virtual模式的新初始档案为 **`xtouch.compact.gui.virtual` / profile version `1` / `x.xtouch.gui_virtual`**，始终 `source: simulation`。首版同时声明两个已有组合：无retention N仍contract **1.3**；只有显式input-retention容量N才用现有 `events.input_retention`+独立输入序号及contract **1.5**，N沿已有1…65536规则。profile version独立于contract minor；模式/配置/映射解释变化按既有身份规则换epoch，mapping hash相同不代替完整expected与epoch。普通层键若沿原已声明层语义，不应为省事无条件换epoch或改原层键语义。**hardware-only `session.owned_virtual_rehearsal` 不能用于GUI simulation。**

**共享机制判断：足够，不申请新共享源码/字段/工具/SDK/错误。** SP5ff `ControlTypes.swift:78–89,129–140` 已允许合法x.*并禁止simulation冒用hardware rehearsal；`:301–314`已按既有cap选择1.3/1.5；`SurfaceControlTools.swift:26–28` profile ID/version/cap数组无设备枚举假设；SDK1.5 `surface_control/__init__.py:392–418`支持caller ID/version allowlist、既有cap/source检查。新档案是宿主私有声明，不冒用旧 `xtouch.compact.standard.simulation` 或hardware profile，不增加generic capability/Schema属性；private cap不授予权限、证明零MIDI、提供物理资格或替代参数owner证明。消费者使用C依据**最终实际声明**生成的显式`--mapping PATH`，不改共享bundled map allowlist/旧附件/冻结fixture/default发现。

**公开逻辑声明必须来自当前GUI canonical owner。** C `ConsoleModel.swift:215–227` 的session/mock是现有权威；`:1172`虚拟手势与`:1309–1371`接收/原子commit、`:1435–1562`反馈分发是接入缝。`CompactSurfaceSimulator.swift:50–79`另建session/mock并load/reset配置，绝不能把它加到GUI旁当第二model；其`:189` momentary touch及`:240` expiry另有standalone参数行为，`:28–35,82–108` profile中的hold能力不能照搬。

|拟公开部分|当前canonical事实与要求|需C在实际GUI方案/证据中明确的部分|
|---|---|---|
|fader、encoder逻辑输入|从本机真实GUI手势及该次canonical接收结果记录simulation/interface输入；`MockXTouchCompact.swift:28–57`给出模拟0…127绝对值，encoder的delta UI操作最终也发绝对值，不能因旋钮无端点就宣告relative。|稳定layer-qualified control ID、当前GUI配置的映射/eligible输入、接受/忽略结果、当前层与inactive状态处理；是否所有9/16个都真实在UI可操作，不能由独立simulator数量推定本GUI覆盖。|
|button、encoder-push、touch|`MockXTouchCompact.swift:9,11–13,35–42,60–84`区分touch/press集合与button light；真实press/release路径可用boolean，不能把灯on/off当按键边沿。|每类实际GUI事件是否有完整两边沿、哪些没有可输入面、受保护/动作绑定如何拒绝；**初始不宣告hold/input.hold**，除非C证明同canonical参数路径按rest/到期确实静止，不能用standalone专用补逻辑充证据。|
|fader显示、encoder ring、button light|复用当前GUI session的display投影/校验，只应用于当前mock和实际渲染；同类现有示例在`CompactSurfaceSimulator.swift:283–311`调用session.setDisplayRing/Fader/Button，但必须作用于GUI原session，不能调用整个独立composition。encoder位置与`rings/ringStyles`、button press与`buttons`分别保存（Mock`:8–15`）。|声明value/indicator仅限真实渲染支持的范围/状态、层门禁/触摸/重绘/清除语义、blink究竟如何呈现；不能把wire编码域/业务参数单位混成反馈范围。fader虚拟显示变化亦不得回填为新的accepted input或机械实际。|
|层、未知及可选外设|层由真实本地GUI操作和canonical session/mock解释，映射依当前canonical配置；初始seed可为明确已知的模拟状态，但不是物理观测。`MockXTouchCompact.swift:20,87–96` expression可nil，未出现输入不能补0/关。|是否公开全A/B还是已证实子集、两层状态与当前物理角色的对应、如何不从另一层/参数/已发送显示倒填输入；pedal等没有真实GUI输入面就不宣告，保持未知；不造MIDI协议/地址/实机行为。|

**最低实际接入边界。** 后续C方案应是host-only canonical port：只持共享会话日志/游标与已接受事件投影，不拥有另一个parameter engine/mock镜像；根据最终GUI实际控件/配置生成新profile与mapping，所有刷新/重建保同一mode/cap容量，使用`canonicalSessionRevision`防重入。单独loopback listener/私有最小display credential，复用7工具descriptor（N才第8read）；display可见/可调用仅discover/snapshot/events/feedback（N再input_events），input/renew/reset、旧set_parameter/agent/device/配置工具均拒绝。现`ExternalServices.swift:11–24,56–95,110`是旧全权GUI router与Keychain启动路径，不得直接给新display bearer；`LocalMCPServer`可复用传输/ready而不能放开旧dispatcher。新模式必须在`XTouchCompactApp.swift:38–65` model/factory构建前验证与hardware launch冲突，**永久Mock-only**，显式注入永不可原生构造/枚举/连接/发送的服务，并封住useHardware（ConsoleModel`:444`）、endpoint/start/restore/旧MCP与外部output路径；单设startsMIDI=false或仅禁UI不够（`:247,309`及`CoreMIDIService.swift:53,114–137,208–209`后续仍有原生start/枚举能力）。不得读取普通用户硬件配置、Keychain或回落真实服务。

**精确小验证与边界。** 针对性验证仅 **1条命令、4项unittest，0失败/错误/跳过**（实际unittest0.023秒；完整argv/wall耗时在`build/j-main-cont/a/c-gui-profile-request/command.json`）。脚本用从SP5ff Git对象导出的SDK1.5与旧默认discovery Schema，接受上述新ID/version/xcap的1.3与已有N1.5组合，拒caller错ID/版本、privatecap默开retention、simulation冒hardware-only cap；两示意样本mapping均`94c933bbc7cc519e`。`shared-source-manifest.json`记录SP SHA、SDK/Schema/example原字节hash及脚本hash，`host-source-manifest.json`记录C eca6各引用文件hash/行数；`check.log/results.json`保真实输出。样本只有3个无hold的示意逻辑控件，**不代表C最终GUI全profile、真实GUI事件或实现安全已通过**。没有运行GUI/MIDI/host测试/网络/全量，没有改C WIP、SP产品或锁。

**请求监督裁定：** 接受C初始GUI profile/private名称及无N/有N两种既有组合可用SP5ff实现、无需新共享合同；具体控件子集、hold声明、GUI canonical port/权限/隔离/真实SDK CLI证据仍由C后续独立方案交审。若C发现必须新字段或新共享语义，先列具体缺口再走A请求，不先实现、不因此扩大实体输出权限。此节未获裁定前不视为实施批准。


## C 初始声明监督裁定（2026-11-17）

批准上述C新私有profile/version1与无N1.3/显式N1.5组合，使用已有SP5ff机制，无需共享产品变更。具体GUI实现与控件子集、无hold/未知、唯一canonical owner、永久Mock-only/最小凭据及真实CLI安全证据仍须C单独完整方案审查；当前不代签产品或任何实体权限。详见J_CONT_DECISIONS同日裁定。
