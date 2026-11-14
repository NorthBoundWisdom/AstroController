# Surface业务模拟首轮交付与验收

> 当前版本：Q/R合同1.3交付见本文最后一节；M轮1.2冻结交付仍供Pipe当前采用，见倒数第二节。前面的N/R4/P3均为历史。
日期：2026-11-12。三个GPT-6.1 Sol high开发代理实施，监督窗口读取实际diff、裁定合同并独立验收。首轮已完成公开模拟Surface → 真实Pipe平台编排 → 权威反馈闭环；下一轮设备Worker纵切见[TODO](../TODO.md)。

## 该轮交付快照

| 仓库 | 交付时提交 | 交付范围 |
| --- | --- | --- |
| SurfacePlugins | `53f20869d64491d841b50213452e93cd6c1eccb4` | 新独立SurfaceControlContracts、6个可选工具、公开schema及4场景40步fixture；原业务合同保持 |
| BCR2000Dev | `214bc5ea36f65c6f8d908cdd0d11c8c768d7c0cc` | 显式opt-in的BCR Mock适配、独立SDK与交付件、Pipe演练消费者；默认GUI/Provider及合法旧Unicode ID保持 |
| XTouchCompactDev | `7cfcbb13e1b2ab25e30481cbd38987e4a1c42067` | 无CoreMIDI/GUI的XTouchSurfaceSimulator、178个分层模拟控件、同版SDK/例程、独立交付件 |

两宿主锁并实际从build物化同一共享53f2086；BCR使用build/seed，XTouch使用build/dependencies。SDK和两个交付示例逐字一致，XTouch记录逐文件上游提交/hash；无运行时宿主源码依赖。三仓main均干净，均为本地提交，尚未推送或打标签。

## 可直接消费的本地产物

- [BCR交付目录](../BCR2000Dev/build/business-optin-artifact)：32文件，manifest SHA256 `9782ae7010face8ad0aee78ebc6db9ed7043d38609d1596f9f8b6b515104c35a`。
- [XTouch交付目录](../XTouchCompactDev/build/deliveries/xtouch-simulation-sdk-c027618)：12文件，manifest SHA256 `cb3a7d3831a6aef62290a8a01002bb14dea80f1d68d91160c344c6cc4e7253fa`。
- [BCR接入说明](../BCR2000Dev/docs/SURFACE_SIMULATION.md)与[XTouch接入说明](../XTouchCompactDev/docs/SURFACE_SIMULATOR.md)给出启动、权限、token、ready元数据、客户端和停止方式。
- 包内`surface-control-sdk-1.0.0.zip`、`examples/surface_roundtrip.py`可独立运行；`examples/pipe_surface_trial.py`显式消费固定manifest及只读Pipe工具和owned Mock状态。Provider/SDK不读取供应方Sources。

两个manifest均精确对应上述HEAD且dirty=false，监督复算全部文件hash一致。build产物未进git；这是本地软件交付，不是正式Release。

## 真实业务结果

S0场景`surface-pipe-taskless-v1`：独立普通模拟输入all-off → arm → start/pause/cancel，经过公开Provider和交付SDK，调用Pipe既有真实Flashroll编排API；状态回到独立显示反馈，反馈不产生新操作。

| 消费端 | 平台 | 权威结果 | 原始报告 |
| --- | --- | --- | --- |
| BCR公开产物 | 本轮独立A，execution4 | running → paused → canceled；版本/事件游标变化，3路反馈 | [BCR/Pipe](../BCR2000Dev/build/business-pipe/bcr-optin-http/pipe-trial/surface-pipe-report.json) |
| XTouch公开产物，复制至源树外消费目录 | 本轮独立B，execution1 | running → paused → canceled；同样反馈语义 | [XTouch/Pipe](../BCR2000Dev/build/business-pipe/xtouch-final-01/pipe-trial/surface-pipe-report.json) |

监督逐项比较action、平台状态、manual gate/step状态和feedback语义完全一致。来源均simulation，正式hardware operator bridge未修改；模拟参数不绕过agentWritable/externallyProtected。同名trial重跑冲突已通过fresh output路径hash修复；旧失败目录保留，未重试不确定写。

这些是**真实平台的taskless编排**，没有创建Worker/设备Task，不声称Fanuc/焊接或物理执行通过。已有参考Robot/Chassis的推进、actual/target分离、租约、停止继续由共享测试及当前旧Provider14组黑盒验证；真正控件→设备Worker业务场景为下一轮。

本轮平台复用冻结镜像`sha256:5cc52e615f31b6cf32dd4885e767a462e7d00bf12ddd87e049ff910eb22269f0`，源文件只读，状态/凭据/数据库与端口均为本轮独立实例。A停止后B权威snapshot完全不变；A/B测试栈随后均停止，运行中的本轮容器数为0。保留私有测试数据卷与忽略目录内证据供复查，未触碰用户既有栈。

## 验证范围

- macOS：共享116；BCR最终完整432 Swift、69工作流、18客户端/例程（含旧SDK6）、40场景步骤、旧14黑盒、新7网络场景、原生签名/双语启动及双协议MCP；XTouch完整187 Swift、25工作流、12客户端/例程、40步骤、7真实HTTP、独立Release交付与原生启动。
- 监督独立Linux（Swift6.0.3 arm64、network=none、冻结源码、独立build目录）：共享116；XTouch Core95+本地化3=98、无界面模拟器编译及真实loopback7、SDK12、依赖管理器11。App由既有平台guard排除。
- Linux记录精度：共享151产品树116通过后发现boundary脚本漏登记新target，53仅补两行精确白名单，Sources/Package逐字相同，后继boundary独立通过。XTouch首次archive缺Git元数据致唯一fixture provenance失败；补同HEAD只读元数据副本后定向1项通过（其余97已过）。SDK首次runner缺PYTHONPATH，修调用后仅重跑SDK12及尚未执行的manager11，未改产品绕过测试。
- 监督另将Pipe当前消费者包按原样复制到本工作区build，针对最终BCR公开artifact运行其5个公开交付黑盒：全部通过。关闭pytest缓存与字节码写入，所有临时Provider/数据在本工作区，不修改外部消费源码。
- 硬件保护、Provider1.0 Schema/C03/C05等历史边界保持；未执行硬件验收、远端CI或版本发布。

## 审查结论与证据

本轮必须修改项均已关闭：reset时间水位、返回schema不一致、显示overlay跨映射残留、虚构参数映射与同值保护检查、SDK失败/时钟回退后旧样本复用、共享边界登记、HTTP慢滴流总预算、重复output先mutation、演练重名、默认合同安装破坏旧参数ID。没有未关闭的本轮代码必修项。

详细过程见[监督review](../reports/REVIEW.md)与[各仓交接](../reports/B.md)。忽略产物的独立验证摘要为`SurfacePlugins/build/review-linux/results/business-final-proof.json`；Linux原始日志在同一review-linux目录。

## 2026-11-12 R4 整改后的当前交付（取代上文的版本与产物）

上文记录的是首轮（合同 1.0）交付，其中的提交号和产物已被取代：XTouch 的 `7cfcbb1` 因外部 rebase 不再在 main 上，旧交付目录未重建。

| 仓库 | 远端 main（已推送） | 内容 |
| --- | --- | --- |
| SurfacePlugins | `68b7a5cd487f809a9715c4ab607d35c4e67ea332` | 合同 1.1（mapping revision、能力词表、数值规范化、input.hold / surface_control_renew）、Python SDK 1.1.0、fixture v1 与 v1.1、`integrations/pipe` |
| BCR2000Dev | `f9ee069c0d5af41136e11c5f0745f640508a0f95` | profile `bcr2000.mock` 1.1；按钮租约（最长 5s）；旧 mock 输入在启用 surface control 时拒绝 |
| XTouchCompactDev | `31461f2d9b72f4c7ae280c623e83b9f81aca52f2` | profile `xtouch.compact.standard.simulation` 1.1；层键、踏板、推子触摸租约（最长 10s） |

本地交付件（未进 git，子代理生成，监督未复算 hash）：
- BCR：`BCR2000Dev/build/p2b-provider`，manifest sha256 `b160c91f29a4446fad840a0c28e6d4b56ab154cf0d68e8fecdea53f7d1de92e6`，source f9ee069，dirty=false。
- XTouch：`XTouchCompactDev/build/deliveries/xtouch-surface-simulator-31461f2`，manifest sha256 `43f569b758ce855ab953df845ec5106d15e7f8dbf9318fa1b0a470fb1cd0a47f`，source 31461f2，dirty=false。
- 两份交付件的 SDK、schema、fixture 均从受管依赖中的共享 68b7a5c 复制；Pipe 演练脚本不再随宿主交付件发布，位于 SurfacePlugins `integrations/pipe/`。

验证范围与限定：
- 两宿主进程内场景：v1 40 步、v1.1 65 步，逐步语义字段差异 0（监督比对报告文件）。
- 真实 HTTP/进程：各宿主自己的集成测试（BCR transport 8 项、XTouch 22 项），含真实时钟租约到期。
- **未重做**：合同 1.1 下的真实 Pipe taskless 闭环（上文 A/B 结果是 1.0 产物的）；`integrations/pipe` 脚本只跑过“已有输出目录零变更”单测。Linux、实体硬件未验证。
- 已知红灯：BCR 远端 main `LEDRingTests.swift:56`（硬件侧，R4-30）。

## 2026-11-12 P3 后的当前交付（取代上一节的版本与产物）

| 仓库 | 远端 main（已推送） | 交付件（本地，未进 git） | manifest sha256 |
| --- | --- | --- | --- |
| SurfacePlugins | `e527bd0757d54377a50d46b8943c1a7ae5c73f98` | — | — |
| BCR2000Dev | `fbcc04cdce2da1f4c6a80f521c04c6608309bcb2` | `BCR2000Dev/build/p3b-provider` | `manifest.json` `e62004598a42015a57f888d32f1e16de4c1002d988d37f7b903da31f3b005842`；`surface-control-manifest.json` `d764d01769de5a610e6ec072c8b4aa73ec19409552f83f45b8aae561cf7132e8` |
| XTouchCompactDev | `4a001149d5adf90c81018ad21aa5417ea68318b2` | `XTouchCompactDev/build/deliveries/xtouch-surface-simulator-4a00114` | `59b9ba54420cbc8821715c9a635f67fa40067558ab9663e93ef2d56582959c33` |

- mapping_revision：BCR `2813b4891860c6da`，XTouch `7bfb0ee61f447bfc`。SDK zip sha256（XTouch 交付内）`1dcc3ce363c7d0b7db4a1c87d0c7827753987164e6c615b3306b00c51bcd7e85`。三份 manifest 的 sha256 由监督复算。
- 租约到期延迟：两宿主都有真实进程测试，硬上限 0.5 s；本机实测 XTouch 约 1–3 ms（慢连接占住读取约 3 秒时），BCR 约 1–8 ms（空闲与洪泛下）。条件：进程在运行、主线程未被宿主同步操作阻塞。
- 合同 1.1 真实 Pipe taskless 闭环：BCR（单元 A）与 XTouch（单元 B）均 running → paused → canceled，证据在 `BCR2000Dev/build/business-pipe-p3/`。只证明平台编排，不含 Worker、设备或实体。
- 本轮隔离平台已停止；launcher 保留了 4 个命名卷（`pipe-dev-a-4b2c3aa2702395cc-*`、`pipe-dev-b-57989f86942b5972-*`）。
- 未验证：Linux、实体硬件、GUI 人工操作、设备 Worker 纵切（S5）。测试均由开发子代理运行，监督未重跑。



## 2026-11-12 N 轮当前交付：合同 1.2（取代上一节版本与产物）

三个 GPT-6.1 Sol high 子代理分别实施，监督读取实际 diff 并审查通过。三仓 main 已依次快进推送并逐仓核对 ls-remote；未 force、未打标签/Release。

| 仓库 | 已推送提交 | 当前本地交付目录 | manifest SHA-256 |
| --- | --- | --- | --- |
| SurfacePlugins | `8a9f3b31f6fe2d5c3bde171da305dc7059060de0` | 合同 1.2、SDK 1.2.0、三个 fixture | — |
| BCR2000Dev | `caceb4cd00021e30f89af354ca6829083e65f35e` | `BCR2000Dev/build/n-b4-provider` | `manifest.json` `137915400a7f42494d9936451a8dd463799d8ab5ff9cc6535eb8d2749ea0511d`；`surface-control-manifest.json` `4a9e1c6b9ddc0cde0ab65282a1e05b2d3458291cf8e610589e2f5063b2ef923f` |
| XTouchCompactDev | `4a1b88d6d80cf99a679fe88e434c6d73718a5e5a` | `XTouchCompactDev/build/deliveries/xtouch-surface-simulator-4a1b88d` | `dcfd5aeb499a2a77387b949708ffae421e012ae648785663b8cd9160c95ba96d` |

- 两宿主均锁共享 `8a9f3b31f6fe2d5c3bde171da305dc7059060de0`，profile 版本 1.2。默认 mapping_revision：BCR `bd169e1fddae247e`，XTouch `2fc51394e3593d7c`。
- BCR 新增 `--simulation-configuration <file>`，严格复用模拟专用 SurfaceConfiguration v7 子集，仅内存 Mock。交付内 `examples/simulation/` 含配置、角色映射、说明和真实二进制生成的描述；示例 mapping_revision `3d93301a62d6f9b6`，两份 manifest 的 `simulation_examples.held_enable_axes` 均记录该独立映射。顶层 mapping 仍描述原演示配置。
- 两交付 SDK zip SHA-256 相同：`75edcfcb26560fd18fa6f91277d6a4d2cd6468f18b680a0421416bf8390c1bc1`。监督复算 BCR 两份 manifest 的 37/36 个文件、XTouch 16 个文件、共享 Git 对象 provenance 和 zip 源码均一致；schema、SDK zip、三个 fixture 等 8 份共有产物逐字相同。source_commit 均为上述已推送 HEAD，source_dirty=false。证明摘要：`build/n-review/final-artifacts.json`。
- 三个 fixture 每宿主各 40/65/83 步，共 188 步。监督比较九项逐步语义字段（scenario/step/operation/status/disposition/actual_error/accepted_input_count/epoch_changed/sequence），差异 0；报告均为最终干净 HEAD，同共享 SHA。证明：`build/n-review/fixture-comparison.json`。fixture 是进程内真实 Mock，会话和网络并发另有测试。

验收（子代理执行，监督读 diff/报告并独立核对产物，未重跑全部测试）：共享 Swift133 / SDK35 / Pipe集成10 / 15 schema与13 typed examples；BCR Swift509 / 工作流71 / 旧客户端6 / 边界20 / 源树外Release transport11 / 旧Provider14组；XTouch Swift239 / 工作流46 / Debug与源树外Release HTTP各26。格式、build、依赖verify与schema生成一致性通过。中途失败及修正均在 reports/B.md、reports/C.md，如实保留，无放宽断言。

合同行为：反馈可省 expected_sequence（仍记事件占序号），SDK refresh_sequence 只读不重发；events 带读取时刻 holds；accepts_input 计入 mapping_revision，false 统一 permission_denied。XTouch 动作绑定的模拟输入错误由 unsupported_mapping 变为 permission_denied，false 拒绝优先于 inactive_layer；true 非活动层仍 ignored。BCR 动态输出使能保护更换会轮换映射/epoch，旧请求 stale_mapping。真实HTTP并发验证反馈全接受，输入仅在确定未执行的 stale_sequence 后显式刷新。

租约到期硬上限仍为 0.5s：BCR 源树外Release实测空闲8ms、洪泛1ms；XTouch慢连接0.233/0.553/1.510ms。当前 BCR GUI 无启用 Surface Control 的入口，不创建此类租约；显式嵌入GUI仍受主线程同步阻塞限制，不声称GUI时延已测。

消费边界：两宿主旧1.1真实 Pipe resolver 均装配成功；最终1.2的供应方角色/类型/hold/反馈检查通过，但当前 Pipe 的版本/SDK/schema/能力白名单尚未更新，真实 resolver 明确拒绝，**没有声称1.2 Pipe整链已通过**。所需更新已回填 `RobimPipe/ASTROCONTROLLER_TODO.md` 第3、4节，源码未改。新1.2下真实平台/taskless/Worker整链、Linux、GUI人工与实体硬件未验证；本轮未启动或触碰任何Pipe容器/数据卷。稳定写入者身份 SC-R05 继续延后。


## 2026-11-12 M 轮：保留供 Pipe 1.2 采用的交付

以下是实际跑过1.2真实平台taskless的冻结交付，Q1.3另见下一节。两host共享锁均为6071354e454bf1c5584e4608aa4ecf022c58238a；源码main已向前，不要拿当前1.3描述替代这批1.2固定值。

| 项 | BCR | XTouch |
| --- | --- | --- |
| source_commit（均已推送） | 6acc14b649f2d1efaf983e86804a3790e21df2f9 | 54d2120688215cb87607be3c53b233f685d566c8 |
| 目录 | BCR2000Dev/build/m-b4-provider-final | XTouchCompactDev/build/deliveries/xtouch-surface-simulator-54d2120 |
| manifest SHA256 | 088864e186103f2b57a7962ec2c2d16b5feda07206cb7d5ce92b810163a8efe5 | 868e544027995cf864e1feeabedb6f2fb27d781bf903be715e7a9dbdd7beb110 |
| Surface manifest SHA256 | 7107859e07377ffc84e20961c276ed8f0cbbcb2ebfbfd8d027ac80f57964d3cc | — |
| profile版本 / 默认mapping | 1.2 / ef0e106767594759 | 1.2 / 2fc51394e3593d7c |
| 底盘示例mapping | 3d93301a62d6f9b6 | 49d7fa84456ffc4e |

SDK1.2.0 zip共同SHA256：75edcfcb26560fd18fa6f91277d6a4d2cd6468f18b680a0421416bf8390c1bc1。source_dirty=false，监督已复算两份B manifest的39/38文件及C18文件、共享provenance/zip源码。BCR默认hold仅可输入momentary；通用配置与Pipe角色文件分目录。XTouch新增严格可配置模拟参数集、参数绑定touch momentary恢复及可调聚合写额度，保默认mapping不变；Linux ready inode误删替换文件缺陷已修。

真实Pipe taskless：BCR单元A、XTouch单元B均start→running、pause→paused、cancel→canceled，9条feedback/host全accepted，两host归一化状态、step、gate、反馈相同。证据BCR2000Dev/build/business-pipe-m/{bcr-12,xtouch-12}/pipe-trial/surface-pipe-report.json、m-pipe-summary.json、cleanup-proof.json。原演练报告.raw.json保留，正式报告的delivery_provenance明确来自manifest（包括SDK/profile/mapping），没有改演练脚本或Pipe源码。使用原launcher与冻结镜像5cc52e61…；只证明平台编排，不含真实Worker/Mock CAN整链或实体设备。

本轮A/B容器网络和token均已清理，14个既有容器名字/ID在演练前后相同。按最新D24-5，P3和M共8个精确自有数据卷经state/report/deployment/owner label与无容器引用核对后逐名删除，无force/glob/prune；删除前原proof及历史retained字段保留，新增volume-removal-proof.json，监督另行确认8名字均不存在。重跑须新建专属state/端口/凭据，不复用已删除数据库卷的旧状态。

## 2026-11-13 Q/R 当前交付：合同1.3与设备插件场景

三名GPT-6.1 Sol high实施，监督审实际diff、两次CI编译定位、独立哈希/跨host报告核对。R-1第二项目和R-4按用户决定跳过；不打标签/Release。P进度见本节末尾，不把M taskless或R3参考模型当成Pipe Worker资格。

| 仓库 | 冻结验收提交（已推main可达） | 当前交付目录 | manifest SHA256 |
| --- | --- | --- | --- |
| SurfacePlugins | cc37282cba55444849627aaa2e890d45b83635d4 | 合同1.3、SDK1.3.0、四个协议fixture和独立设备场景 | — |
| BCR2000Dev | ed213e1355f40ac2f13dc7f059743036ae384c2f | BCR2000Dev/build/q-b6-provider | 3d89a60f60167fcb0e0a59b7a40f56a227b6d88b57961aa5e15b8e1c2f4c8ebb；Surface manifest2b59334b3022699216603690f33119fae65526484e1c079874dfc65ecc480a30 |
| XTouchCompactDev | 885e4129f474aa9280317a0cb883af79223f7046 | XTouchCompactDev/build/deliveries/xtouch-surface-simulator-885e412 | e5241d170c6d6885d2dcdadd6a3d3e32756a10ebf7ab77488ab1fbb90e7c1694 |

两host锁同完整共享cc37282，source_dirty=false；profile均1.3，默认mapping仍B ef0e106767594759 / C2fc51394e3593d7c，中性示例仍B3d93301a62d6f9b6 / C49d7fa84456ffc4e。SDK1.3.0 zip共同SHA256：9c9ca8347a0b4e77cd5f866ec7ed14e1cf3f7ad9dec97acb9cdfa46abc1c7d10。监督复算B双manifest40/39文件、C19文件、全部shared Git对象provenance、zip成员源码；两交付schema、四fixture、SDK及合同文档共9文件逐字相同。证明摘要build/qr-review/final-artifacts.json。

协议：保留连续全局journal/旧expected_sequence CAS；新expected_input_sequence只受输入、ignored和系统expiry影响；SDK cas=auto/global/input，不自动重发。可信writer由host注入，remote/interface/system分开，显式private principal文件才落盘，默认内存且describe无写入；单bearer下所有远程client同principal，不声称区分操作者和桥。显式--write-limits启用input/feedback/renew/admin独立额度，旧--write-limit聚合语义保留；反馈限满不挤占输入/renew、系统expiry不受写预算阻塞。详见SURFACE_Q_TASKS.md及交付合同文档。XTouch885e412额外修复全部18触摸blocked时input.hold虚假声明，默认配置和中性映射不变。

验收：共享Mac/Linux Swift141、SDK44、Pipe集成10、schema15/typed13与生成器逐字对照；BCR在最新硬件后继上rebase后Swift532/工作流87/客户端6/边界20、native/MCP通过，源树外Release transport15及旧Provider14组通过；XTouch Mac250/Linux147/工作流46、Debug与源树外Release HTTP33、native及zip双协议通过。中途失败及修正（包括一次旧SSE超时、测试路径/fixture设定错误）均保留在各交接日志，未删断言或放宽超时。

四协议fixture每host40/65/83/97，共285步；监督在最终clean HEAD比较九项旧语义字段加input_sequence/writer_kind，差异0，旧三fixture字节未改。证据build/qr-review/fixture-comparison.json及冻结的两host原报告。R3独立测试消费者从parse/session经真实四插件到snapshot反馈，Agent8/Robot10/Chassis17/Output16共51步，target≠actual、lease/断流停止、可信actual/心跳与off/on恢复均验证；Mac/Linux整份报告精确相同，证明build/m-review/device-scenarios-cross-platform.json。该资源不进公共协议fixture和通用角色交付，不代表Pipe Worker或实体设备。

CI：三仓本轮交付提交远端CI全部success：[共享cc37282](https://github.com/NorthBoundWisdom/SurfacePlugins/actions/runs/43238093361)、[BCR ed213e1](https://github.com/NorthBoundWisdom/BCR2000Dev/actions/runs/43263334900)、[XTouch885e412](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/43242965770)。BCR真实CI清单532项、5/5模块、532完成/0失败，后续native build/smoke及两协议MCP全部通过。 精简run数据与完整BCR日志在build/qr-review/{bcr-final-ci.json,bcr-final-ci.log,xtouch-final-ci.json}及build/m-review/shared-final-ci.json。两处Core/GUI泛型actor类型标注分别获用户明确授权，独立fix/全量复测；不更换runner，不删/放宽时间断言，已推历史不改写。

P：两个host的整链启动说明/许可/租约/额度/停止清理已随包，Pipe根ASTROCONTROLLER_DEV_GUIDE.md和TODO给出1.2→B3→1.3采用顺序。最新只读证据显示Pipe P1采用1.2已提交1eae989并有02ea140测试清理后继，固定值与M匹配；provider214通过/5跳过、其全量2661通过/7跳过且0失败，但尚无可核对的B3 Worker/MQTT/Mock CAN整链报告。P-3不签收，不能用上述taskless/参考模型代替松手、掉线、到期实际停稳及A/B隔离证据。五个Pipe子仓始终只读，仅根交接文档更新。SC-R05在单凭据下只部分满足，多凭据按D25留待实际需求。

CI后继还修复了Swift6.0 aggregate/split XCTest布局汇总兼容（完整模块/case终态/计数/错误均校验，非忽略missing），以及hold timer启动排队重复等待：在Task入队前捕获绝对截止点，新增原实现lag160ms red→green，旧100ms断言/1ms guard/2ms tolerance保留。Console仅在测试夹具关闭无关Mock驱动/MIDI启动并加强输入源guard，原40/50/50ms与publications/选择断言全部保持，GUI生产调度未改。原始失败和后继验证完整保留。

最后CI-tool ed213e1按manifest+swift test list精确发现532个ID，5个fresh进程依次运行，逐case start/terminal与inventory完全吻合，覆盖aggregate/split/Selected三种真实结构及已知0case placeholders；所有模块仍执行，任一缺/重复/未知/失败/计数冲突返回失败。CI保原100ms及GUI40/50/50ms要求并实际全部通过。本地原生MCP曾两次15s未ready，第三原样采样诊断通过；没有认定未证根因，原始日志保留，最后真实CI两协议native MCP独立通过。


交付冻结后继（最终只读核对）：硬件窗口继续推相同远端，BCR远端已到d08f941575cc87c52d48a82ef98de2a93336e313（比本轮ED多10个后继，含offscreen/UI/硬件文档与测试工作）、XTouch到72e4e644999131afdb62ca764eed1d72a29a62c5（比885多4个硬件/面板后继）。本轮ED/885均仍是remote main祖先；冻结artifact/manifest不改写为这些后继，也不把后继硬件结论当作本轮已验。工作区保持已验交付HEAD、干净、零未推送提交；下一次开发按D20先ff-only到新origin再按范围验证。此处“CI全绿”明确指本轮三个交付提交，BCR新硬件后继的独立CI仍在进行，C新后继CI已success。


## 2026-11-13 T轮统一交付（最终三仓CI全部通过）

三个GPT-6.1 Sol high子代理实施，监督逐项审diff、退回整改、独立核对产物/Git对象/跨宿主报告。合同1.3、四fixture、共享Sources逐字不变。统一出口是`deliveries/INDEX.json`；它是库存索引，旧阶段条目B bfa1151、C9530a46保留，不能当作本轮最终验收。

| 仓库 | 最终提交 | 当前统一目录 | root manifest SHA256 |
| --- | --- | --- | --- |
| SurfacePlugins | c6b3083de6e96a8315aee58c7bf18d97003aa21a | SDK1.3.0+live checker/兼容矩阵/版本规则与发布清单 | — |
| BCR2000Dev | d8e15a4cb7cfc5ec0ae2cff25d6917966acee0d4 | deliveries/bcr2000-surface-1.3-d8e15a4 | bc8a3807b88f387906cac5c53410145c742e6cc21fe01bcb1959a3a9dafaef6f |
| XTouchCompactDev | 83f6c2b7c6d093970532917a09e8c07c33065d0b | deliveries/xtouch-surface-1.3-83f6c2b | ef9b86fb5659edc6b21da23ce15dfcf723d6ebf89a832a663a6d0ebb8965b044 |

两host同锁完整c6b3083，profile均1.3、source_dirty=false；default mapping B ef0e106767594759 / C2fc51394e3593d7c，中性chassis mapping仍B3d93301a62d6f9b6 / C49d7fa84456ffc4e。B47文件（surface manifest46）、C25文件、各17共享来源全部逐字对Git对象。B surface manifest SHA=46c6a6c7325c7d7e570faefc70c11f08d50bbfa265c42a789668199ff8a68ed9。两SDK zip逐字相同，SHA49cdbad96f453e408895f61ab7cc325a6d5850a5ea1aaa5161649df15c28cf1a，成员恰surface_control本体及surface_conformance两个模块。root证明build/t-review/index-and-artifacts.json；8独立进程跨两打包实现并发发布/保全部INDEX/去重/hash/锁释放另有证明。正式包未包含token/principal记录，报告在包外。

本地验证：shared Swift141、Python74（SDK44/checker14/matrix16）、Pipe10、schema15/typed13；B最新完整CI链Swift539独立XCTest进程、workflow111/client6/boundary20/native双语smoke/MCP/transport19，最终clean d8e四fixture285步及源树外Release transport17pass+2缺旧zip skip/旧Provider14全部通过。C Mac252/workflow57/HTTP38、同CI pinned官方Swift6.2.4/aarch64一次性容器Swift149/workflow57/HTTP36pass+2缺旧zip skip、build/validate/verify通过；四fixture285行与Mac完全相同，源树外Release HTTP38通过，容器与自有pull全退出。

B先后bfa/069两CI失败记录和阶段包保留：bfa的GUI publication0、hold lag117ms，069的SSE合并80ms未到。最终d8e仅CI/测试改动，统一采用SwiftPM标准单worker逐case独立进程，撤四case名单；五现有module强制存在，新增module/case自动纳入。discover、逐条progress、真实child start/terminal/每层suite计数、primaryXML、零SwiftTesting sidecar与真实exit全绑定；XML不能掩盖skip/0tests/未知/缺/重复/异常。成功verification与完整原始stdout/两XML已上传CI诊断artifact并下载复核。保全部原时间阈值与生产Sources；本地539实际175.558s，远端539实际264.334s/111工作流通过。真实deinit诊断证明跨case清理可污染测量，但不声称是两失败的唯一因果，也不宣称任意繁忙MainActor下100ms保证。最终B包除两manifest外payload与069阶段逐字相同。

root最终clean d8e/C83f四fixture40/65/83/97共285步/11语义字段零差异。live每host每协议v1=15pass/25skip、1.1=17/48、1.2=27/56、1.3=29/68，合88pass/197skip/0fail；每pass关联clean同SHA进程内step并核可比数值，每skip均executed:false+原因，私有atomic/clock/capacity/无可信writer等不算pass。两host只把真实controlID归一为逻辑role后完整285行相同；12真实报告schema通过，证据build/t-review/{inprocess-comparison,live-host-comparison,c-live-inprocess-comparison}.json。冻结旧SDK1.1/1.2真实unsupported_contract拒1.3，不称为旧SDK正向往返；另有旧wire请求形状成功正例进CI，CI缺旧zip时仅两门禁测试明确skip。

远端三仓指定SHA均completed/success：[共享c6](https://github.com/NorthBoundWisdom/SurfacePlugins/actions/runs/43274304577)、[B d8e](https://github.com/NorthBoundWisdom/BCR2000Dev/actions/runs/43287814198)、[C83f](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/43274879222)。root下载B原始CI artifact，重新解析真实539单case输出/primary XML/sidecar，五module11/271/164/26/67、全部started=completed=1且pass、SwiftTesting0/exit0，inventory与本机完全相同；native/smoke/MCP/真实transport及always上传全部成功。CI缺两旧SDK ZIP时明确skip，旧wire仍实际通过。证明build/t-review/bcr-final-ci-verified.json及原始下载目录。三main快进，无force/tag/Release。

Pipe继续固定M1.2两份旧件与原hash，不自动换成T1.3。本轮新交P2四正常链、P3 release/operator_kill/hold_bound已按V八项只读初审；P3故障矩阵暂停、peer未跑，还缺反馈journal事件seq/time、host hold_expired时间和其他容器前后对照等，不签收P-3。operator_kill实际停稳1.117s/cause意图租约到期已登记V-F01，要求消费侧解释桥仍持续发motion与各deadman保护边界，不据此直接判Worker实现错误。W无新具体用例、X缺完整整链签收和当次授权，均未执行。五个Pipe子仓保持只读，只根交接文档同步。

旧build具体清单见SURFACE_CLEANUP_REVIEW.md：33旧目录204.3MiB，原扫描无Markdown引用的5个候选43.13MiB；用户未确认前不删，当前Pipe pin/旧SDK输入和历史证据保留。


## 2026-11-13 正式发布：D30 / X2（含勘误1、2）

V-1 / P-3已签收，D29-2(a)(b)(c)齐备：1.2双车strong peer7/7，1.3两host各release/operator_kill四单车抽样4/4；签收记录为 `reports/P_REVIEW.md` 最新“D29 / V-1 签收”。旧单车hold_bound、lease_reply_loss、console_generation、lease_expiry两宿主共8例缺非自有容器前后对照与逐例计数/周期汇总，但实际停稳、不重放、自有清理成立；另3例早期反馈事件序号缺失、2例旧operator_kill缺宿主到期事件，均not_recorded、未倒填。用户D30选择带例外签收，不要求重跑。

| 仓库 / 标签 | 冻结目标提交 | Release |
| --- | --- | --- |
| SurfacePlugins / v1.3.0 | c6b3083de6e96a8315aee58c7bf18d97003aa21a | [Release](https://github.com/NorthBoundWisdom/SurfacePlugins/releases/tag/v1.3.0) |
| BCR2000Dev / v0.2.0 | d8e15a4cb7cfc5ec0ae2cff25d6917966acee0d4 | [Release](https://github.com/NorthBoundWisdom/BCR2000Dev/releases/tag/v0.2.0) |
| XTouchCompactDev / 0.2.0 | 83f6c2b7c6d093970532917a09e8c07c33065d0b | [Release](https://github.com/NorthBoundWisdom/XTouchCompactDev/releases/tag/0.2.0) |

| Release | 附件 | SHA256 |
| --- | --- | --- |
| SurfacePlugins | surface-control-sdk-1.3.0.zip | 49cdbad96f453e408895f61ab7cc325a6d5850a5ea1aaa5161649df15c28cf1a |
| BCR2000Dev | bcr2000-surface-1.3-d8e15a4.tar.gz | d34d0777b5347460f05a4971e6d2799e105c0f043e47f27cdf20f49d4defb43e |
| BCR2000Dev | SHA256SUMS | a6a5bfa8015fb784a4b7a6f863910d2a290b4415e21b94852cad656dad08b035 |
| XTouchCompactDev | xtouch-surface-1.3-83f6c2b.tar.gz | adb71acb61e852d185a2d9512952ac23524d2084a95ff289889be2d4bd402a03 |
| XTouchCompactDev | SHA256SUMS | 239dc63153613cd9f2451acd22d0c09e73154f4f974686142c804c509e3669d8 |

BCR manifest SHA256 `bc8a3807b88f387906cac5c53410145c742e6cc21fe01bcb1959a3a9dafaef6f`，XTouch manifest SHA256 `ef9b86fb5659edc6b21da23ce15dfcf723d6ebf89a832a663a6d0ebb8965b044`；两host同锁shared c6b3083、source_dirty=false，合同1.3 / SDK1.3.0 / profile1.3。默认mapping B ef0e106767594759 / C2fc51394e3593d7c，底盘示例B3d93301a62d6f9b6 / C49d7fa84456ffc4e。

三标签均为annotated、远端peeled SHA精确吻合；三个Release均非draft/非prerelease，全部附件下载后逐字哈希一致，远端asset digest也吻合artifacts.json。两归档解压后47/25文件、manifest及所有文件模式（含可执行位）与原目录一致。附件内容未重建、未重新生成SDK，只有冻结目录的tar.gz原样归档。

既有三指定CI success、四fixture285步11字段差异0、每host live88pass/197明确skip/0fail、XTouch Linux Swift6.2.4等证据只读复核，不重跑测试。标签触发的共享Swift run43406073652和BCR自动release run43406179166仅这两次被及时取消；共享仅容器初始化开始，未运行build/test，BCR所有job均未执行step，未自动产生额外附件。原指定验收CI未取消或修改。XTouch标签不触发其main-only CI。

计时按原始字段计算：5例kill−末次续期0.014–0.053秒；宿主expiry相对自报deadline晚1.128–7.824ms；expiry→观察实际零速0.225–0.269秒（约0.23–0.27秒）；signal_to_observed_zero_s为0.496–0.544秒，1/5≤500ms。不同字段case.stop_latency_s为0.505–0.562秒。500ms仅为观察目标，不参与case通过判定。宿主时间与观察端monotonic数值相容，推断同域，不声称bundle证明同源。

已记录的prompt描述差异由勘误1/2按原始字段更正；BCR硬件main后继数量已比原prompt增加，不改变冻结目标。未移动/删除任何标签或Release，未推main、未rebase、未改产品代码/合同/fixture，未改Pipe子仓或其pin，未启动/连接模拟资源。两二进制均macOS arm64、ad-hoc/linker-signed，无Developer ID/公证资格声明；无实体硬件或人工GUI验收结论，不包含目标之后硬件侧提交。原deliveries/INDEX与旧build目录全部保留。软件版本号不是线上合同版本；main推送不是版本发布。

证据：`build/x-release/artifacts.json`、`publication-*.json`、`release-*.json`、`downloaded-*/`、`tag-run-*.json`及归档解压verify目录；发布说明为 `build/x-release/notes-<repo>.md`。U轮草稿为 `prompts/U-surface-guidance.md`，仅起草，未下发或执行。


2026-11-13 U/Y1 documentation only：SurfacePlugins `236705c4805505aa8a42bfc880bca0e926d7a675` 已快进推送main，[CI43407511405](https://github.com/NorthBoundWisdom/SurfacePlugins/actions/runs/43407511405) completed/success（macOS/Linux）；[新增hold/renew指导](https://github.com/NorthBoundWisdom/SurfacePlugins/blob/236705c4805505aa8a42bfc880bca0e926d7a675/docs/surface-control.md#choosing-hold-and-renewal-periods)。合同1.3、代码/SDK/schema/四fixture及两宿主锁c6b3083不变，**不影响 v1.3.0 附件**，未重打交付件/标签/Release。
