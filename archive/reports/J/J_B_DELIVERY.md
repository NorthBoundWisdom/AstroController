# J BCR 最终交付与 F/H 全部可见行为差异（2026-11-16）

交付：`deliveries/bcr2000-surface-1.3-90406d4/`。来源HEAD=origin/main=`90406d483c5913f051a35356c692c534823d8712`，前后clean/0ahead/0behind，Release、published=false、physical_qualification=false。Kernel=`655f443abb2a3977e6c30deb1fe6d20a97d47191`（managed_clean=true、实际contracts+conformance采用、runtime lifecycle/binding/scheduling仍native-host）；SurfacePlugins=`12ba0edbc1f2c46eea5311f9b8f982d563c55b75`。

精确最终CI `43887161644`三job全部success，14:34:36Z→14:37:05Z整149秒。旧6c产品CI `43883833591`全功能pass但预算308秒failure仍保留，没有rerun、预算/断言豁免或将新结果回填旧run。最后小修仅literal-loopback测试proxy避免reverse DNS，产品Sources/Package/configs/CI配置均与6c相同。

## 发布库存与 hashes

监督J7源审关闭后明确放行，开发B先fetch确认clean904=origin，执行：

```text
python3 configs/package_provider.py --configuration release --output-root ../deliveries --hardware-map ../deliveries/bcr2000-surface-1.3-e6152d7/hardware-map.json
```

publisher完整exit0，日志`build/j-main/b/j8/publisher.log`。沿H同配置只读使用F冻结map，创建全新904目录并由原子publisher登记INDEX；不改已有目录/资格/预设，不打tag/Release。INDEX阶段完成后已通知监督释放C，不再写INDEX。不是GitLab/其他托管发布。这里不要求Pipe现在采用；Pipe仍固定F件。

| 文件 | SHA256 |
|---|---|
| `bcr-provider-sdk-1.0.0.zip` | `6049e8d93dea6c51eadf7e15c2d206288ee836627ffe094ce4db95ba004132d3` |
| `manifest.json` | `de618ec93cc5b497b9024147c6b5a1d5ffced4e124e2a51a20f1545c4070502b` |
| `surface-control-manifest.json` | `b31614b7cca4a561bd20f8d0e6ccd3d311028c44d7182409da5a23ce0ddcdff5` |
| `surface-control-sdk-1.4.0.zip` | `c277eb0a78c2dc165aac7ab0384c00853376bf119df5906f65d8e724c6a9423e` |
| `TEST-ONLY-surface-control-testing-1.4.0.zip` | `5acb1eb0613b278e9a93597a6144018414347d7068618957d07b7022a88b46a4` |

`package-proof.json`逐项核主manifest所有89个文件hash，SDK runtime ZIP没有surface_control_testing，TEST-ONLY包分离；主/surface manifest与Kernel adoption信息均包含在交接。硬件map及simulation `control-contract.json`与F、H逐字节相同；静态hardware published profile仍原mapping_revision `536dde29ef12189d`，所有accepts_input=false。candidate仅完整性/unverified，不宣称硬件资格。

## 源树外实际检查

已完整读`BCR2000Dev/build/h/ci-frame/outside_verify.py`：唯一启动的服务明确--simulation-profile；hardware路径只有--describe-surface，在native设备构造前静态退出；candidate只是offline verify。没有运行--source hardware live或实机测试。执行位置`/private/tmp`：

```text
python3 /Users/ethan/Documents/AstroController/BCR2000Dev/build/h/ci-frame/outside_verify.py /Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-90406d4 /private/tmp/bcr-j8-outside-90406d4
```

exit0，根日志`build/j-main/b/j8/outside.log`，实际原件`/private/tmp/bcr-j8-outside-90406d4/summary.json`及逐checker stdout/stderr/report：

- manifest89/89 files hash；runtime/test SDK边界通过。
- 包内surface_conformance实跑四冻结fixture：v1 15pass/0fail/25兼容skip；1.1 17/0/48；1.2 27/0/56；1.3 29/0/68，合88pass/0fail/197兼容分支skip。不混作整仓测试数，也不是实机跳过。
- 包内Provider目录checker：simulation模式actual28，21个适用冻结工具完整描述hash同，另7个注册surface增项；未把21称完整25。
- 包内surface_control_diagnostics capture exit0、verify exit0；targets checker0、budget checker0；simulation-only demo4pass/0fail/0skip，normal/stale/SIGINT CLI与独立SDK injected-data-clock progress各明确入口、cleanup_failed0。candidate integrity0且hardware_qualified=false。
- 先核包内verify_provider_catalogue --help确认--robot，再在新的树外目录`/private/tmp/bcr-j8-robot-catalogue-90406d4`用包内Release --robot-sim（无hardware/surface-profile）与包内checker `--robot --token-stdin`补验：**exit0、actual38、全部25冻结旧工具描述hash相同、13注册增项**。报告`report.json`，根日志`j8/robot-catalogue.log`与driver `outside_robot_catalogue.py`；只Loopback Mock/只读tools/list。

所有Bearer仅匿名stdin/继承FD，不在argv/普通配置文件；两driver结束均逐证据文件检查token未出现。此为软件/loopback/static描述资格，不是USB、灯、实体链或现场资格。SOURCE树外使用的checker/diagnostics/SDK均包内原件；未用开发源码替代包内runtime。

## 差异比较基线与覆盖方法

F固定件：BCR `e6152d75e7171252e40cec90c519bf7efebcdb11`，78文件；H件：`be3d29f323156d14c066099faa7dd67a2801ca7d`，89文件。当前904也是89文件，不能由数量相同推内容无变化。

读取Git对象`e6152d7..90406d4`及`be3d29f..90406d4`完整commit清单/源码diff，结合既有reports/B.md的G/H/I/J与其他电脑提交记录，核祖先关系；证据`j8/behavior-baseline-membership.json`、`j7-ci/behavior-log-{f,h}-to-final.txt`、`behavior-stat-h-to-final.txt`。以下逐项区分F→最终新增与H→最终新增，覆盖其他窗口的GUI/持久化/capture/probe/包检查，不只J改动。

### F→最终新增、H已包含（H→最终不再算新增）

| 可见变化 | 用户/消费方影响与边界 | 源提交/证据 |
|---|---|---|
| 次角色工具目录按角色过滤 | secondary credentials的tools/list只显示允许集合；owner目录不受该过滤，真正执行权限原门仍在；冻结旧descriptor内容不变 | dd64036，H报告 |
| 可配置独立写类别预算/多显示身份 | input/feedback/renew/admin可显式独立预算；旧默认aggregate保持。surface-client-tokens可display array；每身份独立display额度及--display-write-limit1..1000，无参保持旧aggregate；同credential多client仍共享writer/额度，不当多个身份 | 090031f、9a4bba6；现help/ProviderService |
| 可验证display目标/预算/状态面板工具交付 | 包内离线target目录/预算证据、通用CLI/SDK demo和GUI面板样例；只写显示不注入输入/参数/动作；BCR顶排可见组仍需在场确认，0不冒充熄灭、blink静态不冒充真闪；硬件默认visual-only按钮无灯声明保持 | 317b6e8、09003b1、H报告/包内checker |
| 繁体中文 | GUI/本地信息支持English、简体、繁体并按既有语言规则展示，用户命名不翻译；没有改变wire控制合同 | bbae6b3、l10n测试 |
| 参数Undo/Redo | 50层value-only history，同source/control0.4秒合并；不撤销定义/map/管理操作；源/配置切换清history、恢复时重新检查保护与安全门；宏/批写作为组处理 | 22f8ee2、ParameterValueHistory/Session |
| 持久命名scene | 捕获/改名/删除/显式覆盖/召回数值；当前不存在参数可报告跳过，当前受保护数值变化整批拒；不更换设备map/预设/业务定义 | 81b2593、ParameterScene/Session |
| 软件颜色与组高亮 | 参数color tags/group highlight只属UI元数据，不改MIDI内容/学习身份/参数值；输出运行时元数据编辑不误停/重新使能安全会话 | a4c927a、d217f0e |
| 宏toggle与逐步结果 | set/step/toggle/resetGroup；toggle只开关型参数；每步applied/rejected+原因，拒一步继续后续；整个宏值变化仍一条undo。GUI配置增至v10，旧7–9读入不自动重写；headless strict simulation config仍v7，不能传GUIv10冒充 | c8a8b20、CONTROL_MAP版本史 |
| 被动JSONL录制 | 有界、写盘离开输入热路径，原输入/反馈/上下文/SysEx红摘要证据；独占创建/完成flush/截断与overflow可见；不记录SysEx预设原文/凭据，不改变设备 | e44099d、capture测试 |
| 离线审查/隔离Mock重播 | 从文件审查完整性/时序/上下文，在全新unconnected Mock重播输入；绝不重播录制输出到实机，异版本/不支持扩展先拒，默认/已发送不当真实观察 | ba25c02、d6aadab |
| 被动输入覆盖与指纹export | 显示哪些已声明控件真的观察到、未知/不支持/冲突分开；fingerprinted exports供后续在场验收；不能把覆盖统计当实体资格 | 3392f01 |
| 软件分层/Swift开发API迁移 | ConsoleDeviceWork/Presentation/事务owner拆分，legacy domain/export facade移除；直接Swift使用者需import实际模块/共享值。两host无源码依赖，冻结Provider1.0/SDK wire不因此变化 | 259fff3、5132ba3、da91cec、G/H报告 |
| 候选/交付status更准确 | clean远端HEAD与dirty/未推候选状态区别显示；生成交接地址基于包map，不手写某设备地址；不改变candidate未验证资格 | 44dca54、1b19565、7a62562 |

### H→最终新增（亦均属于F→最终差异）

| 可见变化 | 具体行为/限制 | 源提交/证据 |
|---|---|---|
| 跨设备capture共同JSONL envelope | 输出schemaVersion/sequence/source/direction/delivery/timestamp等共同字段，BCR clock/map/origin仍扩展；NRPN新输出拆4个canonical CC行并留logicalNRPN，旧未发布12-byte形式仍可读。外来XTouch录制可只读inspect，但replay在构造BCR/session/MIDI前明确拒；SysEx仅hash/长度红摘要，不捏造A/B层/电机事实 | 2fdd1ca、6c53862、CAPTURE_FORMAT |
| 本地文件安全保护 | 配置/map/库/录制IO拒最终文件/直接父symlink(含断链)、普通文件+读前后限额；JSON4MiB/离线16MiB原限；同目录排他temp+fsync+原子替换、重核旧字节；SHA备份排他/冲突不覆盖。future版本或损坏文件/损坏或symlink备份、备份失败明确阻止覆盖；库每次保存重验外部换入 | f262eb2、LocalDataFile/ProtectedJSONFile/ConfigurationLibrary |
| 默认MCP smoke只读 | 默认只发现/读取/鉴权/Origin；只有显式--write才写/回读/保护拒绝/原子性probe且finally恢复。写与恢复要求确切Mock并带X-BCR-Require-Source同步重校；source未知/硬件零写拒。GUI已鉴权响应有X-BCR-Source，未鉴权不泄来源；不增工具、不放权限、headless1.0不加这些GUI头 | 3e693bc、MCP.md |
| GUI可访问性稳定ID | 控件已有可访问性身份纳入检查，拒缺失/漂移；不是硬件学习身份变更 | 5553413 |
| app打包检查与来源更强 | 最终ZIP/只读DMG解出的bundle分headless value-model与GUI三语首帧，hardwareAccessed=false/窗口字段按mode严核；sidecar commit/dirty/arch/minOS14/plugins/signature/checksum与bundle一致。去Intel hosted runner不去universal切片。manual release workflow只构建/验、不发Release | 8b81cac、02f3b07；Provider交付布局此提交本身不变 |
| GUI/remote/history统一可撤动态授权 | 新host context显式配置时同一身份/当前source+generation+binding+目标范围/方向判断，write与display分开；旧local/Agent静态区别和默认nil行为保留，不把gateway只读角色强施本机UI。组reset/scenes/macros/software controls也过该门，无新RPC | d7b3960、6ac03bc、B J0/J2红绿 |
| 外部authority拒写可见回权威值 | 受信本机callback，finite/可精确表示/current-context；拒绝纠正唯一engine权威数值+GUI错误，无成功input/undo/额外设备包；stale/NaN明确拒。不是新remote写actual或第二参数存储 | 同上 |
| 每IO端点来源/代次 | 内部receipt/monitor/input事实带endpoint ID、连接代次、已知origin，unknown/deviceID nil保未知；真正CoreMIDI接收前盖章、旧gen拒，排队带原source/context。名字相同的虚拟端点不升级USB/人类/实体资格 | 同上 |
| old IO归属和过代证据修复 | 同步send回调换source/route/map后仍记原send source/control/origin；只同scope更新echo/error/cooldown；旧失败batch不跨代重排；route本地清旧echo/absolute/increment/trigger引用，不发包。历史lastInput/output不清但不当新代fresh | 6ac03bc；SourceEpoch红绿/旧byte trace保 |
| explicit display事务修复 | 全局300 monitor不再作本次receipt；窄overlay undo不能回写whole旧engine/新config/value/echo。actualsend返回/log前提交current canonical core，保重入hardware input_sequence/journal/feedback；same目标更晚成功supersede或epoch变化时旧事务delivery_failed且IO可能已发生，不返stale、不盲重发、不写新epoch旧accepted，不新schema | 6c0f9bf；J7独审关闭/14用例 |
| 内核中性事实/格式采用 | 第二HTTPS/fullSHA受管依赖；production只DeviceContracts、Conformance仅test；input physical role和逻辑group facet分离、hardware组未知不从UI猜、relative-delta不是position、pulse/nil不是release；发送成功不是观察。主场景Catalog/Action/Evaluator共享、7data文件原hash。native连接/绑定/调度仍未抽，不称新设备完整runtime已复用 | 6ac03bc、Kernel655、CONTROL_SURFACE_KIT |
| 交付manifest新增Kernel来源 | 记录remote/完整revision/managed_clean/实际contracts+conformance采用和native runtime owner；受管seed两套独立所有权/dirty/fullSHA/source-only/atomic保护，不用开发clone编译 | 6ac03bc、904新manifest |

### 检查/性能变化与未新增行为

CI/测试结构、Linux可编slice、native每case恰一次核对、同镜像cache、辅助工具预编并行、metadata同scratch、显式precompiled discovery、true-loopback无reverseDNS等修复均保所有测试断言与真实时间隔离；不改变产品业务协议。904最后仅补T24 test proxy的无DNS绑定及因果测试，旧6c308秒failure保留，新904149秒是实测，不是减少断言/阈值。H回归场景库原来6个产品缺口被J0修复，数据文件/哈希未变，不是通过改场景“绿化”。

现交付**没有**新增发行版owned-virtual-endpoint完整实体rehearsal选项、display/input FIFO优先级修复、默认CLI直连GUI虚拟控制台或BCR新灯资格声明；这些J6未完成，不能由包外simulation通过推断已经实现。远程仍不能注入实体输入/触发电机，lifecycle零发送、BCR显示双条件、unknown不填/换代不沿用/不重连重放保持；实机/业务整链由另外现场流程安排。

## 复核索引与责任

主/SDK全部文件hash与SDK隔离：`build/j-main/b/j8/package-proof.json`；源树外四fixture/完整25目录/diagnostics/面板：上述两个private/tmp目录；source HEAD=origin=904 clean前后与publisher/log均保留。H/F原包只读不改，不删除旧库存。不写Pipe，root负责用户唯一允许的追加。只跟踪本正式文档与reports/B追加，不在root文档Git提交。

监督包外范围补记：已亲读实际 driver，simulation fixture 会话显式使用 `--write-limit 1000` 及上述模拟权限，不把88通过称为默认60/s高频验收；默认额度/隔离/拒绝仍由既有全量与CI专用测试覆盖，产品默认未改。包内默认目录与robot-sim完整目录的计数分别记录，兼容scope skip与实机资格不混算。
