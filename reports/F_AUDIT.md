# F-1 独立实现审查（2026-11-15）

审查者：独立只读 subagent `/root/f_audit`；没有参与 E/F 开发、没有运行测试或连接设备、没有改产品代码。本文是 F 修改前的代码审查，开发修复后的复审由监督记录。所有行号均对应下列起点 HEAD。

审查范围：从 E 前最后提交至起点 HEAD 的完整提交清单如下；读取累计 diff、关键实现与测试，含后续 CI、性能/计时注入修改。未对物理设备、实际 USB 总线、操作者行为作资格结论。测试代码存在与本轮实际跑过测试分开，本文没有测试通过数字。

## 审查范围及完整提交列表

### SurfacePlugins

基线 `236705c`（不含）至 `b7d9d417e2288363c53f8748033a87c3ce246b62`（含）。

```text
baa0d8f9ad86c27c6e1e8650dbeafb8812117619 feat: add hardware source control contract sessions
7056f26b3b4116d5b859f54cb9fa8204409c698e feat: document and generate hardware contract 1.4 schemas
a74bda8ff0fe088df53cf36d5609c5b54811ce72 feat: require explicit hardware opt-in in SDK 1.4.0
06fde5598d3532e262c474209d6d421829ef61ed feat: provide isolated test-only hardware host double
d175a88c41e237c51b33879cc2a060ed64d28e7f feat: add hardware fixture and passive conformance checks
fddc05396710fa2fba9ad766b4083fb5f0c1191b test: add common hardware lifecycle fixture coverage
3033ffb3b28931960c39913f0b16679f0f51323b test: add independent hardware input and display scenarios
a9558995012a0fff1111d3f1fd8a078c41858636 feat: add bounded read-only surface diagnostics
0db81740471691ef11da9ce9b911354f972f15e0 ci: verify generated hardware schemas and compare test-double tokens safely
bc6395b92c08c4cd918a467063314a37ba82cc82 perf(contracts): read JSONValue.encoded output without trial decoding
3823f637c841d7f536df83f7a8e9e6ea6261696a fix(testing): skip the reverse DNS lookup when the test host binds
35a5e43d22079dab3a929189c86d4c7c27ec1adc ci: cache the SwiftPM build and keep it incremental
bd61126225885a12bc162063309292ec5d404945 perf: reuse immutable robot chassis and output tool descriptors
617d08be6ef7b7ee9c6639ec7d92ce2761345238 test: use valid output limits in descriptor lifecycle fixture
b7d9d417e2288363c53f8748033a87c3ce246b62 perf(test): wake loopback fixtures on shutdown without shortening timers
```

### BCR2000Dev

基线 `dd0b523`（不含）至 `7f1656341b8659a6c1218bc877f3474b39f6984f`（含）。

```text
87b1b7bcffc19f27e3dc9151170b464089d57798 build: lock shared hardware control contract 1.4
b4593034be8db175799bd8f0ea1f82456b427618 test: document observable physical feedback delivery
07fd76aac3a03989e4f2e52bf28842a50a4f5b1d feat: expose trusted hardware surface contract sessions
18a4308e1e34a32645a1afc26ba4a19aacf7b948 test: cover hardware surface journals and loopback transport
8c41aa3b64774070ff42cecd6524ff5c7d7e3fd2 docs: prepare attended BCR hardware acceptance checklist
cdfabb64ed42bd662b4a8dbfe955aaee3e5c7659 build: package SDK 1.4 and optional hardware profile assets
d800b5f044e027808840e98f7fc122dca91995e3 fix: verify explicit skipped XCTest results without losing coverage
b9b93068d24749e89b6ba5c7f2f345ef888fdaec fix: match hardware description to runtime configuration
b09a5e1ae61cbd026a49f600f584dbeb29a431f5 feat: check hardware role readiness without changing learned maps
a3412fdf60ed818fdac1820560bf0d5f4607b119 test: adopt independent hardware fixture with real host failure paths
500c2195254b9d209c7cad5cd583b1de9cc6673f docs: gate attended role preparation with offline readiness checks
548e80d9d8b1fc6f403d704fc6daaf56bd04a4eb feat: stage unverified independent hardware role candidates
1e21f85535d2e3506bf82065e7f30cfa3ecc5332 build: deliver independent diagnostics and candidate evidence plans
629dba4826a3b3766c32be4ad769b8bd4cfe3c94 build: lock pushed SurfacePlugins 0db8174
572496c01044c9448cc05de3cbc3340ca92f612f fix(hardware): harden the 1.4 hardware surface host paths
b78a75cac86e3195d2af90308aa9e749f69f5155 fix(e): track the attended field tool and tighten hardware scripts
abba32b4948f104b7882590ec3f1bf861e09251e ci: run Swift tests in parallel and stop compiling the app twice
a2158a5cb40cf2e718184d4b6c91859f7a9b6fa3 ci: time the steps of the lost-response transport case
6dfceff1e1a587d12a4e7a7de52363c1df67d25d ci: stop the 35 s reverse DNS stall in loopback HTTP test servers
78de4ed798d4bd90d7354981b083a0816954ce8d ci: cache the SwiftPM build and keep it incremental
13fb1e4628fa59a2145f24444a8a29cdc1fa6149 test: add xunit timing reports and record baseline
e5eceff46d62e8a571d6f5402655098e59847a00 refactor(ui): inject host time without changing production cadence
eb09671d5aaf0dd6bce846e2b1311911e66af99a test: drive fixture and duration assertions with injected time
edf95a57783717ac8fc935982ad4109fff5661f5 perf: cache immutable contracts and journal timestamp formatting
9696170ea898513c0d179899f858597574c1cd96 test(codex): await process state and inject restart backoff sleep
cd8bc9d542c891f5a88fc60bd9f57f638f448127 docs: record timing gains validation and unmet performance targets
c691bf3566eaa4f3aaea19f455ce7a291c01422c perf(test): batch native XCTest processes with exact case accounting
5a8b35532b22f805c6db12a87bb209ac4b471d25 docs: record batch runner results secondary timings and audit correction
1635e043c092e2d419459675a28144752e759ad0 test: observe live scenario identities on every step
7be68974109b0d2c758598ca0f3816657dfd2ee7 test: drain connection offer work before asserting no prompt
3e0fa7a9acd6e008fad4f264c3bf9be3c4ee05e3 build: lock SurfacePlugins b7d9d41
7f1656341b8659a6c1218bc877f3474b39f6984f fix(test): run batches from the aggregate test bundle on older toolchains
```

### XTouchCompactDev

基线 `238bfec`（不含）至 `1bb3e07ec5599afc677a8d8d052e138e4700eac0`（含）。

```text
3c97d08374fb8df9116ef7671ec0aa13856b00b9 build: pin hardware control contract 1.4 from local source
cade3fbd4e8470766a100adff858be107e20cd36 feat: declare factory hardware input and display-only profile
50e4988a18f863ebf5c7612cbc503f629c1bcbe9 feat: add headless hardware observation and display service
fed2661730499c4ba3355cee3880f0db46d5814c test: exercise hardware lifecycle and typed display boundary
cdf829456347fb1869b153a405fe260c873b3b81 test: prepare attended hardware checklist and fake-only rehearsal
880753dc896abeeda6579d6b12da0c9854243d1c build: package hardware service with SDK 1.4 and passive verification
669ae17d5df2a9178b02a713fe8fd71c41ca0c90 fix: align simulator delivery metadata with locked SDK 1.4
62c7ac263924e9a3318f95fdbec878a1b40c6bdb test: adopt independent hardware fixture coverage and shared pin
58b6dce45a68a8847ac1a679aa3b638f4b2894d8 test: record fixture display feedback only after fake send acceptance
4f6b6ce5e69e5e94f9734cffeba28a36adc396e9 feat: add immutable no-device diagnostics and packaged HTTP verification
e27e00bceca778dbbba8067f8dfb9a299447ce16 build: lock pushed SurfacePlugins 0db8174
8a8a2cefbcf8ed6bdc50745a143186a8a9183048 fix(hardware): recover invalidated links, rate limit display attempts
83ebecb6b9de2bc8aafcb1782830a9833b98c953 ci: build once per push and package releases separately
ae5ec5919c0e60fbe072e4b599cdae2af7667a93 test: resolve the hardware service binary before tests change cwd
ed6dcf0ec447fea5530aa8e4b8e1aa640fb74fdc build: lock SurfacePlugins 3823f63
6b874737c2a1eff1ae5b891738194661bd1e796c ci: cache the SwiftPM build and keep it incremental
1bb3e07ec5599afc677a8d8d052e138e4700eac0 build: lock SurfacePlugins b7d9d41
```

## 逐项结论

| 规定 | 结论 | 实现与测试证据（起点行号） |
|---|---|---|
| 实体来源远程不能注入输入 | 成立 | 共享 `SurfacePlugins/Sources/SurfaceControlContracts/SurfaceControlSession.swift:85–98,186–188,294–296` 在 expected 校验后固定拒绝 input/renew/reset；只有 `254–273` 可信内部 API 接受 hardware。BCR `HardwareSurfaceControlAdapter.swift:124–156,174–182` 只有 device hook 记实体输入；`SurfaceSession.swift:582–639` 私有 receive 确认 inputSource/source/echo，候选 engine 与 journal 一并提交。旧远程 `ProviderMCPModule.swift:148–166` 在 surface 合同安装时拒绝 console_mock_input，无合同而 hardware 时也拒绝；参数写 `SurfaceMCPModule.swift:242–260` 仅写参数，不调用 receive。X-Touch `HardwareMain.swift:321–344` 固定拒绝，唯一 receive 来自 `228–240` MIDI drain，工具解析无可信输入 operation。对应 `ControlV14Tests.swift:21–56`、BCR `HardwareSurfaceControlTests.swift:130–159`、X `test_hardware_service.py:149–173`。远程 set_device_source 会发送显示，另见 F-AUDIT-01，但不伪造 hardware input。 |
| X-Touch 输出表达不出电机 CC/Program Change | 成立 | `CompactHardwareProfile.swift:37–56` 输出 enum 只有灯/环显示/样式，CC 编号10–41，Note0–38；`HardwareMIDI.swift:12–16,135–146` send 只接此 enum，唯一 MIDISendEventList 出口。`HardwareMain.swift:325–334` 所有发送通过 typed plan。`CompactHardwareProfileTests.swift:19–38` 遍历 profile 全部声明 feedback 控件、所有 ButtonLight、环0…28及 RingStyle.allCases，逐 word 排除PC/电机CC并确认RX通道。测试配置仅RX2/observed114；编码器通道OR不改变类别，其他LED协议仍需物理确认。 |
| 启动、连接、重连、退出零发送 | 不成立（BCR）；X 实现成立但退出计数用例需补强 | BCR `ProviderService.swift:397–406` 创建 session 后 selectSource，`SurfaceSession.swift:259–274` 会 fullFeedback，连接恢复 `737–755` 同样 fullFeedback，write 时由 `696–720` 实际发送。非空有绑定配置可重现；现有 `HardwareOutputPolicyTests.swift:40–80` 明确钉住旧 lifecycle 输出字节。实体进程脚本 `verify_hardware_surface_transport.py:143–200` 没断言启动/重连前后发送总数不变。X `CompactHardwareSurface.transition:31–34` 只换代，CoreMIDI init/drain/deinit 无send，main退出cleanup也无send；`test_hardware_service.py:85,117` 验证启动0/重连不增加，close后仅查ready文件121行，没有取退出后的send计数。修复见下。 |
| BCR显示write策略+显示权限 | 控制合同1.4路径成立；不能扩称所有Provider1.0写路径 | `HardwareSurfaceControlAdapter.swift:183–205` 同时校验 permissions.feedback、parameterWrite、hardwareOutput.write、hardware connected；`HardwareSurfaceControlTests.swift:96–127` 四组合，只有write+allowed增加1。真实进程脚本 `verify_hardware_surface_transport.py:155–164` 亦四组合。既有 Provider1.0 set_parameter 等仍按原 parameterWrite+write输出，`ProviderHardwareVisibilityTests.swift:23–60` 钉住既有语义；F不能改冻结错误语义，交付必须明确两条API边界。 |
| 未知不填充、换代不沿用、重连不重放 | 会话层成立；BCR宿主显示重放不成立 | 共享 `SurfaceControlSession.swift:15–18,148–150,277–285` hardware不能seed，换代全新session清 inputs/feedback/history；`ControlV14Tests.swift:21–56` 有未知/断开/重连/feedback不冒充input。BCR adapter refresh111–121检测mappingContext/input generation/source，core换代后prepared清空，`HardwareSurfaceControlTests.swift:41–94` 未知与断代；但 engine 仍存参数并在重连fullFeedback回放，属于F-AUDIT-01。X transition清observedLayer，CoreMIDI drain111–128清pending防旧包重放；真实进程 `test_hardware_service.py:102–118` 检查重连inputs空/sequence0/发送计数不变。 |
| 模拟逐字节不变 | 冻结文件成立；发现结果有规范化比较，须区分原始wire字节 | 只读 git diff `SurfacePlugins 236705c..b7d9d41` 四 `fixtures/surface-control-software-v1{,.1,.2,.3}.json` 与 `docs/surface-control-{examples,tools}.json` 无变更；下面独立哈希表可核对。`ControlV14Tests.swift:60–69` 将1.3 example解码再sortedKeys编码与session比较，证明同一固定编码下bytes相等，不证明JSON任意键顺序逐字节稳定。BCR SurfaceControlAdapter与X模拟器执行入口在本累计diff未改；X打包模拟README/SDK版本增量属于交付元数据，不能称SDK ZIP逐字节不变。监督应要求新测试固定四fixture哈希和同编码下1.3发现结果，对照E前基线；F新主包排除测试替身后SDK ZIP自然变更。 |
| SDK缺省拒绝实体来源 | 成立 | `SurfacePlugins/clients/python/surface_control/__init__.py:215,246–250,369–380` accepted_sources默认simulation，hardware须显式允许且合同1.4；本地mutate514–517拒绝写输入。`tests/test_hardware_sdk.py:44–62` 缺省拒绝、显式接受并断言拒绝不触达transport；双宿主真实进程也有缺省/显式路径测试。 |
| 测试替身不能成为宿主交付件 | 标识成立，SDK打包隔离不成立（F-AUDIT-02） | 替身包 `surface_control_testing`、类TestOnlyHardwareHost、README均写test-only；主机Debug注入也明确test-only且Release拒绝（BCR ProviderService366–385；X HardwareMain211–220）。但BCR package_provider114–127、X package_surface_hardware44–55/71–75以及package_surface_simulator63–77/125–130将surface_control_testing直接放入运行时SDK ZIP，违反E计划§3“不进运行时的SDK zip主包”。共享交付文档129–130仅禁止嵌入runtime Python子包，与方案要求不一致，必须同步修正。 |

文件路径省略前缀时：HardwareSurfaceControlAdapter/ProviderMCPModule位于BCR2000Dev/Sources/BCRProviderMCPAdapter；SurfaceSession位于BCR2000Dev/Sources/BCRSurfaceDomain；HardwareMain/HardwareMIDI位于XTouchCompactDev/Sources/XTouchSurfaceHardware；CompactHardware*位于XTouchCompactDev/Sources/XTouchCompactCore。

## 缺陷与修复要求

1. **F-AUDIT-01（阻塞，B）**：实体 headless 会话在启动、连接与重连可发送保存的engine反馈。为明确hardware-profile/headless新增生命周期不发送政策；保留GUI/普通SurfaceSession与Provider1.0旧行为，不全局改旧write字节测试。headless远程set_device_source路径同样应受政策限制。真实进程测试必须用非空可显示绑定配置，并在write且显示权限开启时证明startup/connect/reconnect/shutdown发送计数不增加；注入旧反馈后断开/重连不回放，四显示组合继续通过。先新用例在旧实现失败，修复后通过，不删除/改弱旧断言。
2. **F-AUDIT-02（阻塞，A+B+C）**：新运行时SDK ZIP排除surface_control_testing；需要测试支持的检查命令从独立明确test-only zip/目录加载，不可偷偷依赖开发源。更新共享交付规则与示例，新增ZIP成员反断言。不改任何旧交付附件。
3. **F-AUDIT-COV-01（证据缺口，C）**：X测试应在真实进程退出后读取fake transport计数，确认exit增加0；目前代码可确认没有exit发送，但用户明确要求用例计数。
4. **F-AUDIT-COV-02（证据缺口，A/B/C协调）**：补可重复的四冻结fixture精确hash与1.3 discovery固定编码比较；现有git比较与历史交接不可替代最终交付中的持续回归证据。勿把sortedKeys固定编码相等说成任意原始JSON串相等。

没有要求风格重构。后续版本锁升级/打包时需检查这两处缺陷已修，新交付才可称F审查通过。

## 仅实机可以确认

- 真实设备当前preset/Standard模式、RX/TX/LED协议匹配，按钮真实按下松开边沿、显示真实亮灭、实际断开重连；替身不授予实体资格。
- 系统级/物理总线“零输出”不能由调用点计数完全证明；软件计数只证明受控发送出口。
- X-Touch真实电机/层无动作与BCR候选映射的在场整链；本轮不连接实机，因此一律未验证。

## 冻结文件独立读取哈希

（直接git object读取E前字节，与磁盘起点逐字节比对；不是运行测试。）

| 文件 | E前=起点 | SHA-256 |
|---|---|---|
| `fixtures/surface-control-software-v1.json` | True | `e7d1fe278026778fd1c148f8d1fcfa334cbac6a3202ec01bf52594c205d80f18` |
| `fixtures/surface-control-software-v1.1.json` | True | `e94698d0ff44125648cf541498ee88219e590ff65a7829100a31fe6f31248aec` |
| `fixtures/surface-control-software-v1.2.json` | True | `0109293e0aceff6c57d0dee271511ad2a2fc1f3f87e552b34466f93c1c0dcf34` |
| `fixtures/surface-control-software-v1.3.json` | True | `fd153591d8f4815357068b36141e9dc418f2f67f787367e3f75e945283eabb85` |
| `docs/surface-control-examples.json` | True | `0b8cb50fa2771dcea604665a1cff43310f763cac69cd1cfb760855873099206d` |
| `docs/surface-control-tools.json` | True | `2bf891a9a358a7928bd063e59094f041e040447b7a833d5d267b359ee1c8292e` |


## F 功能复审 — C（2026-11-15，交付包尚未定版）

本节只追加；原前135行保留。独立复审读了 `7ea10d4832350eb9c39f38dbd234c8cea4908b8d`、`dbe49a3e33c1a73a258f23c7a33c0b20e9492132`、`3646860bb2a2946599a1fa0255a21eeee27546e3` 和 `d2bf3fec81cdd0470619727e0bfe77773916151d` 的相关全部diff/新增测试与下列原始日志。没有运行宿主/测试、没有连接设备；最终组合包尚在开发，不在本节签收。

- **SC-R05鉴权接受**：`XTouchCompactDev/Sources/CompactSimulatorTransport/SurfaceClientCredentials.swift:14–19` 固定operator/display允许工具，不接受请求指定scope/writer；`51–89` 专用FIFO、512字节、三角色固定key、3个不同64位hex token、重复key拒绝、独立随机opaque writer。`34–47` reserved set同时纳入owner/interface/system和另一secondary，避免writer碰撞。两main在读旧principal后调用reservingWriterIDs，再构建HTTP服务（HardwareMain约210行、SimulatorMain约190行）；owner仍writer nil回退既有principal。凭据不进principal文件，不进入ready或事件。
- **执行范围接受**：`LoopbackHTTPServer.swift:126–142` 从Bearer映射可信context；HardwareMain和SimulatorMain在tools/call解析前调用client.permits。所有代码保持同步串行，body不能替换context。input/feedback将client.writerID传到核心，owner nil继续使用旧remoteWriterID。hardware input仍validateInput拒绝；secondary reset/legacy先按权限拒绝，owner原有固定拒绝码未变。原聚合及四类预算实例未按客户端拆分，不能用第二凭据扩大额度。
- **五条真实进程用例接受**：`Tests/SimulatorIntegration/test_scoped_credentials.py` 的 `test_operator_display_are_separate_trusted_writers_with_enforced_scopes`（71）、`test_separate_clients_share_the_existing_aggregate_budget`（118）、`test_v1_principal_persists_owner_only_secondary_ids_rotate_on_restart`（135）、`test_startup_refuses_bad_records_duplicates_oversize_and_old_input_flags`（155）、`test_hardware_scopes_keep_remote_input_denied_and_attribute_display_writer`（184）。它们检查成功写入者不同/opaque、错scope拒绝且状态不变、owner reset旧语义、surface页可读、错误token401、所有角色共享2/s、owner持久而secondary轮换、凭据不落盘、坏记录/重复key/非pipe拒绝、hardware原边界及实体/显示/owner三writer区分。硬件用例只用Debug scripted MIDI。
- **before/after日志已逐行核对**：`XTouchCompactDev/build/f/credentials-before.log` 为4总数/4fail，失败均新参数尚不可用（invalidArguments），包含hardware/sim及describe；`credentials-after.log` 为5总数/0fail/0skip；新增aggregate第五条在功能后加入，因此不把首次日志伪写成5条before失败。`credentials-full-after.log` 为56总数、1既有实机skip、0fail，仍是阶段全套结果，最终包前需按最终HEAD重跑。
- **F-AUDIT-02在C的修复接受**：7ea10d4两种包都把testing排除runtime ZIP，单独 `surface-control-test-support-1.4.0.zip`；manifest显式test-only path并分别登记共享源哈希。`test_runtime_sdk_isolation.py` 真实stage两入口，断言runtime无testing/test-only全是testing且字节来自共享源；`packaging-before.log` 为1测试的2个subTest失败（隔离断言），`packaging-after.log` 81总数/0fail，隔离测试通过。
- **F-AUDIT-COV-01在C关闭**：`test_hardware_service.py:123–140` 实际分别以SIGTERM/SIGINT退出，wait之后读取fake计数仍0；已有typed出口未变，不拿该计数声称物理总线测量。
- **SC-R01与发现回归接受**：dbe49a3四并发slow-drip连接在期限前后持续发送，三hold分别断言expiry事件时间不晚于deadline0.5秒；不是仅一个慢连接或多个串行连接。`concurrent-slow-after.log` 为1测试通过，三次lateness 0.0008222499745897949/0.0007637916714884341/0.0008822499657981098秒；`coverage-after.log` 为51总数、1实机skip、0fail，该次同用例0.00199516664724797/0.0006258333451114595/0.02796433330513537秒。发现回归用独立已发布1.3档案固定规范编码bytes及SHA，准确说明并非原始JSON键顺序固定。

本节无新阻塞缺陷；尚未复审C最终组合交付脚本/源树外最终包证据，也未审B最终SC-R05测试。实体资格继续未验证。


## 开工后外来 X-Touch 提交补审（2026-11-15）

补审精确范围：`1bb3e07ec5599afc677a8d8d052e138e4700eac0..6fb39719defbfae7f3417ece05d8b71a45384e66`。独立读取累计11文件diff，包含GUI/panel/本地手动发送/本地化和StartupReadingsTests；没有改Package.swift、XTouchCompactCore、CompactSimulatorTransport、XTouchSurfaceHardware或模拟器服务，故headless服务类型约束与实体输出出口不受该外来提交影响。

`ConsoleModel.swift:707–716` 新sendStagedState仅有本地panel intent调用（ConsoleModel+Panel约296行），要求hardware+listenOnly+非诊断+connected；临时setListenOnly(false)在既有334–340行确认当前attachment的显式操作者动作，recallFaders仍受原核心触摸门。最后恢复listenOnly时丢弃pending motor，不留下松手自动发送。既有单出口 `send:919–955` 的层断言验证、fresh-operator门及逐消息filterFeedbackForDelivery未被删除/放宽；sendPinned仍固定端点与generation。新分支不产生Program Change，不添加远程RPC入口，也不把transport sent当物理位置。

`StartupReadingsTests.swift:180–206` 新manualSend测试覆盖显式Send前输出0、触摸F2不发电机、没有pending、无ProgramChange、动作后恢复listenOnly且后续编辑不发送。其余新增测试将软件目标cap与hardwareReading/deviceMarker明确分开，失败/暂存/新输入覆盖旧发送状态，不造已知实体位置。原测试断言保留并增加检查。结论：此范围未发现影响F安全边界的缺陷；这是GUI本地显式操作者功能，并非本轮连接或验证硬件。未核对该外来提交CI运行结果；不把当时queued的43728521786表述为success。


## C 最终包代码与静态库存复审（2026-11-15）

复审 `0414143d9732dd79846ce9391efd73076c1f1fea` 与 `f825530a34322611d615aa79ec25d2d1a9afee27` 完整diff及新增 `verify_simulation_delivery.py`：硬件根与独立simulation/由同一干净HEAD构建，simulation有独立manifest/档案/fixture/SDK/roles，根manifest继续覆盖全部嵌套文件；不把simulation实例解释成hardware。包内新checker只导入包内runtime/checker/diagnostics，四fixture逐一运行，捕获与报告存包外，凭据匿名pipe/内存，未发硬件命令。硬件只读与拒绝探针继续由原disabled HTTP检查器承担，保持两种资格分离。没有更新旧交付目录。代码审查接受。

监督发现provenance仅标unreleased不足以说明未推送，C经正式返工用f825530修正为ahead>0的`local-unpushed-candidate`，同时记录source_origin_main/source_ahead/source_behind；ahead0用remote-head-unreleased-candidate。`test_candidate_provenance_keeps_remote_base_and_local_ahead_separate` 使用独立临时Git仓检验远端基点与本地commit不同；`build/f/candidate-status-tests.log` 为82总/0fail。此为监督发现的问题，非本审查者发现。

独立只读重算 `/Users/ethan/Documents/AstroController/deliveries/xtouch-surface-1.4-f825530`：root manifest SHA256=`cfa75fa7aa5eb07cace963d42c6a316ab46f22d755b0b984d2c79acdc959a392`，53文件全部hash相符；嵌套manifest SHA256=`dd1337c54cadc5fac715fc4998fa44c8841403c7b59342a776638536c02c0dc6`，28文件全部hash相符。两runtime ZIP原字节相等、testing成员0。两manifest均HEAD=f825530全SHA、origin=6fb3971全SHA、ahead6/behind0、source_dirty=false、shared=`8388873f43dacbcd5c0fc4e3eda5590c42b41e90`、local-unpushed-candidate。这份候选不是当前远端HEAD构建，也不表示发布；尚待最终包外执行日志，不在此预先宣称通过。


## C 最终包独立复审结束（2026-11-15）

最终源码与包为 `1fc23c5cb4e685862c3426c3248ee9489c88e47e`，目录 `/Users/ethan/Documents/AstroController/deliveries/xtouch-surface-1.4-1fc23c5`。已完整读1fc提交与 `XTouchCompactDev/build/f/outside-final` 的commands/raw JSON/调用点计数证据，并独立复算root 53项和simulation/28项文件hash，全部相符。root manifest SHA256=`dc557b60b3f725b2d42fbeef3063ad5b417e2f65c047a1c1dbc6eb0ad9c342a7`；子manifest=`54b34174fc03149d177c596325f71786d7129d22c179d1279e824ef88457ae8f`。前述f825候选保留为历史，不能替代此最终manifest。

1fc只修新包外验证器与README：初次验证器误把全profile诊断期望为exit0，实际可选的a/b.expression.1没有观测应unknown/exit1。修复后精确断言这两个unknown、reason=unknown_inputs、capture_integrity verified与diagnostic_status incomplete；另开明确四控件subset，分别证明exit0/bounded_complete。这不修改产品输入默认值，不缩窄原全profile报告，不放宽旧测试。该预期错误与修正接受。

包外commands实际全部exit0：simulation四fixture、hardware静态、hardware disabled HTTP各由包内脚本执行，工作目录 `/private/tmp/astro-f-c-1fc23c5`，不是开发源。四fixture逐项 `pass/skip/fail` 为v1=15/25/0、v1.1=17/48/0、v1.2=27/56/0、v1.3=29/68/0；skip仍如实保留。全profile诊断exit1、2未知、1有效页、0新事件；四known subset诊断exit0、0未知、1有效页、0新事件。两种报告都有physical_qualification=false，未将空事件报告成新设备观测。

hardware静态5pass/0fail；disabled HTTP只读7pass、拒绝探针6pass、生命周期2pass、fail0、accepted_writes0。已逐行核对20/5条两进程JSONL全部device_io计数为0；capture与verify均预期exit1、link_disconnected，只读采集实际discover/snapshot，events页由手工HTTP另查，不虚填采集页；离线verify新增RPC0。输出出口安全约束未变。结论：C代码、打包隔离、真实进程软件资格及最终源树外证据接受；当前仍是local-unpushed-candidate，未经实机验收/发布，不能称remote HEAD构建。


## B 连贯实现正式复审（607f867，2026-11-15）

审查完整实现提交 `607f86713a1708a4324ebfb2222bcea8d823bc01` 的产品、测试、打包、工具和文档；重复内嵌schema用精确旧runtime catalogue独立hash比对覆盖。原冻结25名称与 `build/f/baseline-old-new-catalogues.json` 的old-robot精确一致，25完整descriptor规范编码SHA均相同；old default21/robot25/both28，F起点30/45/59，修正21/38/52与现场表吻合。

- 产品auth/lifecycle/F2部分接受：headless唯一构造处硬编码hardwareLifecycleFeedback=false；所有启动/连接/重连/synchronize/config替换同步入口经同一helper，GUI默认true保留旧行为。`HardwareOutputPolicyTests.testHeadlessLifecycleDoesNotReplayNonemptyBindingsOrDisplayState` 用非空绑定验证0发送、显式legacy写与1.4显示仍可发送、重连不回放；原write字节测试未改。真实进程 `hardware-owner-final/report.json` 4pass/0fail/0skip，`hardware-scoped-final/report.json` 同为4pass/0fail/0skip，四write/display门组合、来源/输入未知/断代、远程source切换与退出计数均有实际断言。修复前 `hardware-before-valid2.log` 明确首错为Startup replayed bound engine feedback，finally又报Exit sent feedback，两个原始错误均保留，不以最后异常掩盖首错。
- SC-R05接受：专用pipe三token严格式≤512、不同hex64、重复/未知/缺key拒绝；secondary名单在HTTP鉴权后router前固定，只允许surface读及operator input/renew或display feedback，legacy/reset/SSE/DELETE禁止；initialize/ping/initialized只为协议握手，不含写操作。请求同步作用域writer在defer恢复，adapter输入/反馈使用该上下文，硬件输入仍固定拒绝。writer exclude覆盖legacy三ID，凭据不进v1principal。真实进程双协议各24并发事件检查writer不串线，owner紧随secondary后保留权限。`clients-final/report.json` 11pass/0fail/0skip，包括两协议、坏records、冲突、非pipe拒绝与全体共享2/s预算；错scope不消耗预算。`clients-before.stderr.log` 是旧实现不识别新参数的红证据。
- F2工具目录/CLI接受：7个GUI-only工具从headless移除，shared pair仅显式robot/chassis出现，不改变冻结25工具。machine record分别标冻结全集/条件缺席/登记增量；不会将缺省21描述成全部25都存在。实际CLI不是调用内部verify函数替代：监督发现最初缺现代metadata/mirrored headers并要求返工，`catalogue-cli-before.log` 是真实CLI失败；修复正确MCP2026-07-28 _meta+headers，并核对provider ID回包。`catalogue-cli-after.log` 13种启动选项/组合及额外负例共14pass/0fail/0skip。失败分类恒定、不反射peer文本；`test_reflected_credential_in_unregistered_peer_tool_is_never_printed` 使用真实HTTP peer反射随机credential并验证stdout/stderr无该值。此CLI协议缺陷与泄露预审意见属于监督发现，非本审查者发现。
- 测试证据阶段数量：baseline Swift696总/0fail/adapter1skip；实现前提交验证Swift698总/0fail/adapter1skip，新增两Swift用例；workflow126总→128总，均OK（`baseline-*.log`、`final-*-precommit.log`）。这是升锁前阶段报告，不冒充最终HEAD全量。Linux未由本审查者执行。
- SC-R01原真实进程用例已读：24并发不完整连接+authenticated/unauthenticated floods；`sc-r01-process/report.json` 记录expiry_lag_s=0.001、bound0.5、stalled24、flood3326/1619。该次源7f16563/sharedb7d9d41，不能冒充F最终包新运行。

**F-AUDIT-03（新发现，B正式返工第1次）**：`Support/NativeDiagnostics/f_candidate_probe.py` 的display读取console_events仅一页limit256却声明“恰好一条sent”；ProviderEventJournal.read只prefix(limit)，latest_sequence仍是全局高水位，因此第二输出若在未返回尾页会被漏掉。raw-edges还直接跳after_sequence到全局latest而跳过尾页。候选清单的exact output/edge判据可能误通过，属于证据正确性问题，不是风格。已向监督报告；监督要求未完整页failclosed或遍历固定高水位、检查display dropped与分页红绿负测。最终修复未完成之前，候选probe/现场判据与最终包暂不接受。其余业务ID、默认资格与候选不晋升的文档边界清楚，计划中Pipe当前blocked明确保留，未猜改消费方代码。


## F-AUDIT-03 返工复审（B，99d72ee）

修复提交 `99d72eec785a6cdd7b6b1e843f2c5587576df0ac` 全diff已读，正式返工次数1。新增 `require_complete_console_page` 在raw-edges/display两个分支读取后、计数/推进cursor/打印passed之前执行：同generation、非reset、dropped=0；逐事件sequence必须是精确Int且连续；覆盖的最后sequence（空页则原cursor）必须等于latest_sequence。未完整页直接失效关闭，不能再将截断页误当唯一输出，也不能跳过未见尾页。已有exact一条sent与CC67/68、127/0、input_sequence不变断言保留。

新 `Tests/BuildWorkflowTests/test_candidate_probe.py` 通过专用真实pipe输入随机内存凭据、替身surface/provider模块调用完整probe.main，构造“第一页一条正确sent但高水位2”及dropped=1两负例，并保留完整一条正确sent正例。原始 `build/f/rework1-pagination-before.log` 为3总/2fail（两负例错误返回0），`rework1-pagination-after.log` 为3总/0fail/0skip。此测试直接检验原误通过场景，未镜像实现内的循环细节。结论：F-AUDIT-03关闭，修复接受。

另读 `ca0524e` 升共享锁到8388873，无产品改动；`locked-swift.log` 显示698总/0fail，adapter1实机skip保留。B产品/新凭据/目录兼容/候选探针代码现在无待修独审阻塞；尚需最终HEAD全套、最终候选替身演练与最终包外CLI/诊断证据，不能以前段证据替代最终交付验收。


## B 最终源码与包外证据复审结束（2026-11-15）

已读第二次证据返工提交 `e6152d75e7171252e40cec90c519bf7efebcdb11` 全diff：仅给已有transport检查增加E前四fixture固定SHA、raw --describe-surface固定SHA及包内control-contract字节相等断言，未删旧断言/改阈值。`build/f/rework2-swift.log` 698总/0fail，adapter1实机skip；`rework2-buildworkflow.log` 131总/OK。分页修复后 `rework1-candidate-rehearsal.log` 六case全部passed，原source_map_unchanged=true、软件ready与实体unverified分列保持；新helper仍实际跑过edges/raw-edges/on/off真实子进程正向路径。未连接设备，未替用户晋升映射。

最终目录 `/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-e6152d7`；独立复算manifest SHA256=`6732f0a2ba7cffee40b1fc2bbede0124951eba27c8cb14b5f7e4feaf53930da5`，78文件全部hash相符。manifest精确源e6152d7全SHA、origin=7f16563全SHA、ahead4/behind0、source_unpushed=true、source_dirty=false、status local-unpushed-candidate、published=false、physical_qualification=false、shared8388873。runtime SDK无testing成员；与C最终runtime ZIP SHA都为 `6be24d48b18fbde779e60a6bdc0abae0e65d3b477e0efa02ef3a0cc26cdc5468`，测试替身单独明确TEST-ONLY ZIP。

读 `build/f/outside_verify.py`、`outside_robot_catalogue.py` 与对应最终原始报告：包外 `/private/tmp/bcr-f-outside-final-complete` 只启动包内模拟Provider（显式write-limit1000），checker/diagnostics从包内ZIP；四fixture pass/skip/fail依次v1=15/25/0、v1.1=17/48/0、v1.2=27/56/0、v1.3=29/68/0。包内实际CLI surface模式28工具/冻结21/其余登记7；另 `/private/tmp/bcr-f-robot-catalogue-e6152d7/report.json` 实际包内CLI在robot模式38工具/完整冻结25，均passed=true。参数stdin、provider ID/现代headers匹配，报告无凭据。模拟诊断capture/verify均exit0，108控件scope、2有效页、0新事件，physical=false；没有把0新事件冒充操作者操作。实体部分只执行包内hardware --describe-surface，精确匹配打包描述、所有accepts_input=false、默认mapping536dde29ef12189d，没有native MIDI启动，不宣称hardware HTTP/实机资格。

原始失败保留且必须跟最终报告一起读：早次roles参数误给单fixture局部映射导致全skip；`outside-final-approved.log` 对应 `/private/tmp/bcr-f-outside-final` 的v1.3曾6fail/7pass/84skip（rate_limited）。最后启动显式1000/s为批量符合性提供配额，四fixture再按同一完整roles执行；没有改默认60/s、既有限额测试或失败断言，不能把该最终检查称作默认60/s高频全套通过。这属于验证启动参数修正，未接受“多次运行直到绿”的解释；最终真实配置与失败原因均需交接如实列出。

结论：B代码、F-AUDIT-01/-02/-03修复、F2工具目录及实际CLI、SC-R05权限/写入者/共享额度、候选只准备边界与最终包外指定范围接受。B正式返工两次（分页判据、冻结字节证据）；不影响前述监督预审发现的CLI协议/日志反射修正记录。当前无待修独审阻塞；Linux/现场设备与Pipe采用后的联合整链均未由本审查者验证，本地候选不是当前远端HEAD正式构建。
