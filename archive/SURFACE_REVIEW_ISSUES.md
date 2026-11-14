# Surface 模拟问题登记（R4）

建立：2026-11-12。来源：监督窗口对未推送业务模拟提交的静态代码/架构审查（只读，未跑测试），原始逐条论证见 [reports/REVIEW.md](../reports/REVIEW.md) 2026-11-12“静态审查”一节。本文是**当前的问题状态表**，整改计划见 [SURFACE_DEV_PLAN.md](SURFACE_DEV_PLAN.md)。

审查基线：SurfacePlugins `53f2086`、BCR2000Dev `214bc5e`、XTouchCompactDev `7cfcbb1`（审查后被外部 rebase 到 `4d91cec` 之上，现为 `17bfb14`，内容相同）。

**2026-11-12 N轮收尾：R4-01–36、R4-38及R4-37的SC-R04/06均已关闭并推送（共享8a9f3b3 / BCR caceb4c / XTouch4a1b88d）。R4-37的SC-R05稳定写入者身份继续延后。供应方N轮必修项全部完成，Pipe1.2消费侧升级由其窗口处理，见RobimPipe根ASTROCONTROLLER_TODO第4节。**

状态取值：`open` 未处理 / `assigned` 已派发 / `fixed` 已提交待审 / `closed` 审查通过 / `decision` 等用户决定。

## 一、必须修改

| 编号 | 仓库 | 问题 | 失败情形 | 处理 | 阶段 | 状态 |
| --- | --- | --- | --- | --- | --- | --- |
| R4-01 | BCR | 旧 `console_mock_input` 被新观察者记成 `origin: remote` 的 accepted input，绕过 `--allow-surface-input` 与 CAS | 只给 parameterWrite+deviceControl，用旧工具转 `simulation.start` → SDK 视为业务意图 | 启用 surface control 时旧 mock 输入工具拒绝（D19-1）；观察者遇到意外来源改为换代而非记录 | P1-B | closed（B 5db1525，已推送） |
| R4-02 | BCR | 显示反馈覆盖层经 Mock `receive` 改写设备位置，scalar 输入用被改写的 current 算 delta | 先 feedback 80 再 input 80 → delta 0 → `ignored/no_change`，参数不变 | 绝对输入以最后实际输入值为基准，覆盖层不改模拟输入位置；补回归 | P1-B | closed（B 5db1525，已推送） |
| R4-03 | 根目录 | TODO S4-2、S2-2 勾选超出证据；TODO:34 仍写“S1/S2开始实施” | 计划状态误导后续排期 | 本轮改为部分完成并拆子项 | 监督 | closed（TODO已改） |
| R4-04 | 三仓 | 远端推送记录与 AGENTS 不符；宿主锁定的共享 SHA 未推送 | 见 R4-26 | AGENTS 补记现状；推送顺序写入 D20 | 监督 | closed（AGENTS补记；三仓已按授权推送） |
| R4-05 | SDK | “通用”SDK 写死 arm/start/pause/cancel、0..127、阈值64、两个 profile 名 | S5 连续轴/deadman 无法使用；违反消费侧映射原则 | SDK 中性化并迁入共享包（D19-6） | P1-A | closed（A 68b7a5c；宿主删副本于P2） |

## 二、合同与架构（D19 已裁定）

| 编号 | 问题 | 裁定 | 阶段 | 状态 |
| --- | --- | --- | --- | --- |
| R4-06 | `mapping_revision` 无语义：BCR 每次随机、XTouch 恒为 "1"，`stale_mapping` 永不可观测 | D19-2：由 profile 映射内容确定性派生；校验顺序 mapping 先于 epoch | P1-A → P2 | closed（共享68b7a5c / BCR f9ee069 / XTouch 31461f2，均已推送） |
| R4-07 | capabilities 三套互不相交，无法按能力发现 | D19-3：共享登记词表 + `x.<host>.` 扩展前缀，profile 校验一致性 | P1-A → P2 | closed（共享68b7a5c / BCR f9ee069 / XTouch 31461f2，均已推送） |
| R4-08 | `.number(80)` ≠ `.double(80)`，no_change 判断依赖表示 | D19-4：会话内统一数值规范化并提供比较 API | P1-A → P2 | closed（共享68b7a5c / BCR f9ee069 / XTouch 31461f2，均已推送） |
| R4-09 | SDK 接受合同外的 `readback` 事件 | 随 SDK 迁移删除 | P1-A | closed（A 68b7a5c；宿主删副本于P2） |
| R4-10 | SDK 由 BCR 持有、XTouch 复制（宿主间源码依赖）；BCR schema 手工副本无防漂移 | D19-6：SDK/schema/fixture 唯一来源为 SurfacePlugins，宿主从受管依赖打包并删副本 | P1-A → P2 | closed（共享68b7a5c / BCR f9ee069 / XTouch 31461f2，均已推送） |
| R4-11 | Pipe 专用演练脚本随通用交付件发布 | D19-6：移至 SurfacePlugins `integrations/pipe/`，不进通用 SDK/宿主交付件 | P1-A → P2 | closed（共享68b7a5c / BCR f9ee069 / XTouch 31461f2，均已推送） |
| R4-12 | 无按住/租约语义，客户端掉线 = 一直按住；S5 deadman 前置 | D19-5：合同 1.1 可选 `input.hold`（hold_s、静默续期、到期回 rest 并记事件、未处理到期则拒绝读写） | P1-A → P2 | closed（共享68b7a5c / BCR f9ee069 / XTouch 31461f2，均已推送） |

## 三、BCR 建议项

| 编号 | 问题 | 处理 | 阶段 | 状态 |
| --- | --- | --- | --- | --- |
| R4-13 | `observe` 失败写入粘性 `observationError`，所有工具含 discover 永久失败，仅 admin reset 可恢复，无日志 | 改为记录诊断并换新 epoch（fail closed 但可恢复） | P1-B | closed（B 5db1525，已推送） |
| R4-14 | 每次调用/输入都整份 JSON 编码配置做比较 | 改用修订计数（确认所有变更路径递增） | P1-B | closed（B 5db1525，已推送） |
| R4-15 | input/reset 先改真实会话再做可失败的校验/记录，不是副本后提交 | 所有可失败校验前移；变更后只做不可失败的记录；reset 先做会话侧可失败步骤 | P1-B | closed（B 5db1525，已推送） |
| R4-16 | 按钮 value/indicator 共用一个显示槽；blink 映射 96 未文档化 | 按钮只声明 indicator；blink 呈现规则写入 CONTROL_MAP | P1-B | closed（B 5db1525，已推送） |
| R4-17 | 覆盖层一直遮蔽参数反馈直到 reset/配置变化，未文档化 | 写入 SURFACE_SIMULATION.md | P1-B | closed（B 5db1525，已推送） |
| R4-18 | 非合同错误一律编码为 `invalid_argument`，且写入预算已扣 | 透传宿主领域错误码；预算在全部校验后扣 | P1-B | closed（B 5db1525，已推送） |

## 四、XTouch 建议项

| 编号 | 问题 | 处理 | 阶段 | 状态 |
| --- | --- | --- | --- | --- |
| R4-19 | profile 声明 A/B 层 178 控件，但公开接口无法切层，B 层 89 控件永远 ignored | 以物理层选择键作为公开输入控件，切层为普通 input 事件（D19-7） | P1-C | closed（C 已推送 31461f2） |
| R4-20 | 每次 accepted input 后重放全部覆盖层，被输入推子被电机拉回显示值 | 跳过本次输入控件或明确文档化，补测试 | P1-C | closed（C 已推送 31461f2） |
| R4-21 | `--surface-instance-id` 无校验；token 文件不检查属主/权限、仅 ≥16 字符 | 与 BCR 对齐（≤128 可见 ASCII；64 位小写 hex；私有文件或 stdin） | P1-C | closed（C 已推送 31461f2） |
| R4-22 | 写预算在校验前扣；JSON-RPC 错误码一律 -32600；ready 文件不清理 | 预算后置；-32700/-32600/-32601/-32602；退出清理 ready | P1-C | closed（C 已推送 31461f2） |
| R4-23 | 交付目录名带 BCR 提交号 `c027618` | 以 XTouch HEAD 命名 | P1-C | closed（C 已推送 31461f2） |

## 五、计划/文档建议

| 编号 | 问题 | 处理 | 状态 |
| --- | --- | --- | --- |
| R4-24 | AGENTS D2 写“不依赖 FreeCM”，BCR `04d1e63` 后 seed 获取挂在 FreeCM configure 命令上 | B 核实无 FreeCM 的直接入口并写入 SHARED_PLUGINS.md；监督更新 D2/D9 | closed（B 5db1525，已推送） |
| R4-25 | 演练示例每次都调用 admin reset，消费者常规需要 reset 许可 | 演练脚本迁移时文档写明“演练进程即实例 owner”，或改为每次启动新实例 | closed（integrations/pipe/README） |

## 六、审查后新发现（2026-11-12 14:20 后）

| 编号 | 问题 | 影响 | 处理 | 状态 |
| --- | --- | --- | --- | --- |
| R4-26 | BCR `214bc5e`、XTouch `17bfb14` 已在远端 main，二者锁定的共享 `53f2086` 仍只在本地 SurfacePlugins | 任何从远端克隆宿主的人无法物化依赖，构建失败 | 需用户授权推送 SurfacePlugins main（D6）。未授权前不推送 | closed（用户授权，SurfacePlugins 推送 68b7a5c） |
| R4-27 | XTouch 本地提交被外部 rebase 到硬件侧 `4d91cec`（踏板/参数持久化/电机门）之上，SHA 全部改变 | SURFACE_SIMULATION_DELIVERY 及 XTouch 交付件 manifest 的 `source_commit 7cfcbb1` 已不在 main；模拟器未在含 `4d91cec` 的基线上重新验证 | P1-C 先在新基线上构建并跑测试；P2 重新生成交付件 | closed（C 已推送 31461f2） |
| R4-28 | 本工作区检出被其他会话直接操作（rebase/push），而 `/Users/ethan/Documents/` 下的两个检出正在做硬件本体开发并推送同一远端 | 本地提交可能与远端分叉；host 仓 TODO.md 是冲突热点（本次 rebase 即在此冲突） | D20：开工先 fetch，只 fast-forward；不改 host TODO.md/硬件文档；分叉时不自行 rebase，报告监督 | closed（D20） |
| R4-29 | P1期间两宿主远端各前进（XTouch 73ad57c/517a99e格式化模拟器源码；BCR 9个硬件提交改SurfaceSession/Engine/Device），本地提交分叉或与未提交改动重叠 | 延迟集成会放大冲突 | D20补充：只rebase本工作区未推送提交到origin/main，保留硬件语义，全量复测，不push | XTouch closed（f847396）；BCR closed（5db1525 rebase到ff951e8后推送） |
| R4-30 | BCR origin/main 自身 LEDRingTests.swift:56 失败（硬件侧 bb67e86 实现 pan 显示后旧断言未改） | 宿主全量 Swift 有 1 个与模拟无关的红灯 | 转交 /Users/ethan/Documents/BCR2000Dev 硬件开发窗口修测试或实现；本工作区不改 | closed（用户2026-11-12已转交硬件窗口，本工作区不处理） |
| R4-31 | XTouch 串行监听下租约到期可能被慢连接推迟最多3秒 | 作 S5 deadman 时停止延迟上界偏大 | S5 前裁定：并发读取或缩短读取预算；BCR 侧同样需给出到期延迟上界 | closed（XTouch 4a00114 实测约1–3ms；BCR fbcc04c 实测约1–8ms；硬上限0.5s；均已推送） |
| R4-32 | 合同1.1下真实Pipe taskless闭环未重做（首轮结果属1.0产物） | 1.1交付件缺真实平台证据 | P3-B在本工作区build下新建本轮专属隔离平台重跑BCR与XTouch；不碰他人正在运行的容器 | closed（BCR fbcc04c 单元A、XTouch 4a00114 单元B，running→paused→canceled；仅平台编排） |
| R4-33 | XTouch模拟器未在31461f2之后的硬件侧提交上复测 | 可能存在组合回归 | P3-C在最新origin/main上全量复测并重建交付件 | closed（XTouch 4a00114 已推送） |
| R4-34 | 共享 `integrations/pipe/pipe_surface_trial.py` 与当前 Pipe 不兼容：Pipe c3fa355 后 `tools/controller_trial.py` 只导出 main，实现在 `pipe_bcr_provider.controller.{trial,bridge}` | 对当前 Pipe 直接 AttributeError，1.1 下的 taskless 闭环跑不了 | P3-A 改为从可安装包导入，保留 legacy 选项 | closed（A e527bd0；真实端到端已由R4-32验证） |
| R4-35 | 两宿主交付件 manifest 字段不一致（Pipe SC-R03）：BCR 沿用 Provider 1.0 字段，缺 schema_version/source/source_dirty/profile_id/profile_version；XTouch 缺 artifact 与 mapping_revision | Pipe 加载器需要主机特判 | P3-A 写公共字段约定 `docs/surface-control-delivery.md`；P3-B/C 对齐，XTouch 现有字段不改名 | closed（XTouch 4a00114；BCR fbcc04c 另出 surface-control-manifest.json） |
| R4-36 | BCR `--simulation-profile` 是固定配置且禁止换配置，未绑定参数的控件拒绝输入，装不出 Pipe 底盘四角色（使能/速度/转向/停止+三路反馈） | S5 的 BCR 部分无法装配 | N-B1/B4提供中性可配置模拟参数集及交付示例；已回填RobimPipe根TODO S1 | closed（N-B1/B4，BCR caceb4c；配置/示例已交付，1.1真实resolver装配成功，1.2消费侧需升级） |
| R4-37 | Pipe 需求 SC-R04（续租对只读方可见）、SC-R05（写入者标识）、SC-R06（标出可输入控件）需要改已发布 schema | 只读消费者多一次 snapshot 请求；无法区分远程写入者 | P3文档化后，N轮合同1.2完成当前holds与输入声明；Q1.3已有host-issued principal；多remote区分按D25延后 | SC-R04/06 closed（共享8a9f3b3、BCR caceb4c、XTouch4a1b88d）；SC-R05 partial（Q1.3三类归属已实现，多凭据区分仍R5-13 deferred） |
| R4-38 | Pipe 新需求 SC-R08：显示反馈写入与输入共用序号比较，遥操作桥回写实际值时遇到操作者同时输入会得到 stale_sequence，反馈丢失 | 反馈不可靠；桥不重试 | D22-1/D22-2：反馈可不带序号；SDK 提供 refresh_sequence | closed（共享8a9f3b3；两宿主真实HTTP并发反馈全接受、stale输入显式refresh回归） |

N轮监督新增 N-01（动态输出使能保护导致 BCR accepts_input 陈旧）已于57d32ec修复并全量509测试通过，见reports/REVIEW.md。当前供应方本轮必修项均关闭；Pipe1.2消费侧升级清单已转根todo，不纳入供应方代码完成声明。

## 七、N 轮独立复审新发现（R5，2026-11-12）

来源：本窗口对已推送的 N 轮结果做的只读复核，见 reports/REVIEW.md 最后一节。处理安排见 [SURFACE_ROADMAP.md](SURFACE_ROADMAP.md)。

| 编号 | 仓库 | 问题 | 影响 | 处理 | 状态 |
| --- | --- | --- | --- | --- | --- |
| R5-01 | 三仓 | 远端 CI 全部失败且未被任何交接提到。SurfacePlugins 从未通过（Linux 安装 action 不支持 runner 的 Ubuntu；macOS 被取消）；BCR 因共享包未声明最低平台在 seed 构建失败；XTouch 的 Linux 任务因打包命名测试遇到 git 目录属主检查失败 | “测试全过”只对开发机成立；从远端克隆的人看到的是红灯 | M-A1、M-B4、M-C1；D23-1 把 CI 结果列为完成标准 | closed（共享cc37282/B ed213e1/C885e412最后CI全部success；原失败保留） |
| R5-02 | BCR | 默认模拟配置给全部按钮声明 hold（含 toggle 绑定和不接受输入的按钮）；可配置模式只给 momentary 声明 | toggle 上的 hold 到期恢复不了效果，声明不如实；同一宿主两套规则 | M-B2（D23-3） | closed（M统一可输入momentary/touch恢复规则，B ef0e106767594759；C零hold边界885e412也已修） |
| R5-03 | 三仓 | N 轮由另一个窗口执行、审查并推送，并改了 prompt 里的署名要求 | 记录性：推送不是本窗口做的 | 无需处理；本窗口已独立复核结果 | closed（记录） |
| R5-04 | 共享、XTouch | 写入额度每秒 60 次，输入、反馈、续期共用；XTouch 写死不可调；文档没有频率建议 | 反馈和续期可能挤占输入额度 | M-A2 文档；M-C3 可调；按类别分开留给 1.3 提案 | closed（M频率/聚合额度文档及C可调；Q显式四类独立额度，默认/旧聚合语义保留） |
| R5-05 | 共享 | 不带序号的反馈仍占序号，输入方因此重发；重发概率随反馈频率上升 | 可用但不理想 | M-A4 提案：输入和显示分开计序号 | closed（1.3新input CAS与统一journal；auto不受feedback影响，legacy global仍保原义） |
| R5-06 | XTouch | 没有可配置的模拟参数集 | 与 BCR 不对称；消费方只能用未绑定参数的控件 | M-C2（D23-4） | closed（M严格可配置参数集、七角色中性示例及真实describe/输入/expiry测试） |
| R5-07 | XTouch | 动作绑定控件的输入错误码由 `unsupported_mapping` 变为 `permission_denied`（1.2，有意，文档已写） | 消费方按旧错误码判断的逻辑会失效 | 写进给 Pipe 的说明 | closed（记录） |
| R5-08 | BCR | 交付件里的 `chassis-roles.json` 是 Pipe 的配置格式，和通用示例放在一起 | 通用交付件带了消费方专用内容 | M-B3（D23-5） | closed（B集成文件独立integrations/pipe，manifest标非公共集成示例） |
| R5-09 | 共享 | SDK 缺测试：不带序号的反馈返回的序号比本地大不止 1 时，本地序号和事件游标的行为 | 多写入者下的行为没有被钉住 | M-A3 | closed（SDK36跳号/连续cursor回归；Q44含双序号与writer校验） |
| R5-10 | BCR | 严格解码的字段白名单手写，硬件侧给配置类型加字段时会失配 | 新字段被拒绝或被放过 | M-B1 | closed（B严格白名单与实际完整Codable键集合测试，C相应层级也已覆盖） |
| R5-11 | Pipe | 只读消费者和遥操作桥只认合同 1.1，对 1.2 profile 直接拒绝；Flashroll 同期升了插件 API 2 | Pipe 的整链场景无法用 1.2 交付件 | Pipe 窗口处理，清单在 RobimPipe/ASTROCONTROLLER_TODO.md 第 4 节 | closed（D30/X2勘误2：1.2 strong peer7/7、1.3抽样4/4，V-1带明示not_recorded例外签收；见reports/P_REVIEW.md） |
| R5-12 | 三仓 | 合同 1.2 没有真实 Pipe 平台证据 | 1.2 交付件只在宿主自己的测试里验证过 | M-B5 重跑 taskless 闭环 | closed（M1.2两host真实平台taskless running→paused→canceled，非Worker；证据/清理齐） |
| R5-13 | 两宿主 | 合同 1.3 的写入者标识在单凭据下，所有远程客户端是同一个写入者；Pipe 的 SC-R05 原意是区分“模拟操作者”和“其他代理（如遥操作桥）” | 1.3 只能区分远程、界面、系统到期三类，SC-R05 只部分满足 | D25-4：现在不做多凭据；已在 Pipe 开发指导里写明限制和可行的替代做法（桥只读输入、自己只写反馈，用事件种类区分） | deferred（D25本轮不做多凭据；1.3单bearer同remote principal，仅部分满足SC-R05，等真实需求） |


## 八、M/Q/R执行新增整改与最终状态（2026-11-13）

| 编号 | 范围/失败情形 | 修正与验收 | 状态 |
| --- | --- | --- | --- |
| R6-01 | CoreMIDIService.swift:305 async generic body未隔离，Swift6.0拒non-Sendable T跨actor返回 | 用户单独D26授权仅body加MainActor，独立cdb4e83，全测；最后ED CI完整通过 | closed |
| R6-02 | ConsoleViewModel.swift:451 withDisplayTransfer同型GUI泛型桥 | 用户D27另授权一行MainActor；仅未推commit按D20 rebase到11个硬件后继后0ffdcae，全测；最后ED CI通过 | closed |
| R6-03 | C全18touch映射动作/只读/保护后hold全nil仍宣input.hold，合法programmatic profile invalid | red复现→885e412动态能力，三族18控件/拒绝原子/reset回归，默认/中性mapping顺序不变；最后CI双lane通过 | closed |
| R6-04 | B hold Task获得actor后才开始完整相对sleep，启动排队时间重复延长租约 | f7fd817入队前捕获绝对SuspendingClock截止；旧lag160ms red/newgreen，原100ms/1msguard/2mstolerance保持；CI通过 | closed |
| R6-05 | Swift6.0单aggregate bundle与新工具链split布局使旧5bundle汇总误报缺包 | 266664f严格兼容；ed213e1先发现532 exact IDs，5fresh模块进程隔离、3格式完整验证，missing/重复/unknown/count/exit失败都红，532全部远端通过 | closed |
| R6-06 | Console下一帧测试夹杂自动Mock/MIDI初始化publication，固定sleep无法归因 | 27d71d3仅测试夹具关既有两开关并加强source/callback/group guards；原40/50/50ms/全部断言保持，无GUI生产调度改动，最后CI通过 | closed |

本轮供应方必修问题全部关闭，所有原始失败日志保留。P-3仍是消费方实际报告前置，不用M taskless/R3参考模型代替；R5-13按用户选择留待多凭据真实需求。三仓最后CI与最终交付哈希见SURFACE_SIMULATION_DELIVERY.md最后两节、reports/REVIEW.md。没有标签/Release或实体资格结论。

## 八、下一阶段登记（R7，2026-11-13）

来源：监督对 M/Q/R 交付后状态的只读核对，处理安排见 [SURFACE_PLAN_NEXT.md](SURFACE_PLAN_NEXT.md)。这些不是缺陷，是为了让交付能被独立验证和长期维护。

| 编号 | 仓库 | 问题 | 影响 | 处理 | 状态 |
| --- | --- | --- | --- | --- | --- |
| R7-01 | 三仓 | 交付件散落在两个宿主的 build 目录里，共三十多个，没有索引；build 目录合计约 10 GB | 消费方和审查者要靠文档里的路径找；旧目录容易被误用 | T-A5、T-B2、T-C2 统一出口和索引；V-4 清理 | closed（统一出口/INDEX完成；V-4具体清理另待用户确认） |
| R7-02 | 共享 | 没有可以对真实宿主独立运行的符合性检查；协议 fixture 只在两个宿主各自的进程内测试里执行 | 拿到交付件的人无法自己验证；两宿主一致性只能靠比对各自的报告 | T-A1、T-B4、T-C4 | closed（shared c6+B d8e+C83f，12真实报告/跨host比对） |
| R7-03 | 三仓 | 旧版本客户端（1.1、1.2 的请求形状和冻结的旧 SDK）对当前 1.3 宿主的兼容没有直接测试 | 向后兼容只靠“只做加法”的约定 | T-A2、T-B3、T-C3 | closed（四版本SDK matrix/旧SDK拒绝门禁及旧wire实测进CI，缺ZIP仅两项显式skip） |
| R7-04 | 共享 | 没有成文的版本规则、变更记录和发布检查清单 | 发布时无据可依 | T-A3、T-A4 | closed（共享c6，版本/历史/发布清单随包） |
| R7-05 | 两宿主 | 硬件窗口在已验收提交之后继续推送（01:18 时 BCR 多 11 个、XTouch 多 4 个），模拟器没有在这些提交上回归 | 已验收的结论不覆盖当前远端最新提交 | T-B1、T-C1 | closed（最新硬件基线回归，最终三仓CI全部success） |
| R7-06 | 两宿主 | 模拟文档是历次累加的，1.1、1.2 的过渡说明和当前行为混在一起 | 读者难以分辨当前行为 | T-B5、T-C5 | closed（B/C正文与历史分离，旧pin保留） |



## 九、T轮最后CI新增（R8，2026-11-13）

| 编号 | 仓库/位置 | 失败情形 | 要求 | 状态 |
| --- | --- | --- | --- | --- |
| R8-01 | BCR Tests/BCRAgentConsoleTests/ConsoleRefreshTests.swift:44 | bfa1151/run43276220087完整CI中下一帧publication为0，预期1；case0.784s | 保原40/50/50ms及全部行为断言，定位调度/fixture/跨case原因；不改GUI生产除非明确授权 | closed（d8e通用case隔离与真实raw/XML校验，指定CI通过；原阈值保持） |
| R8-02 | BCR Tests/BCRProviderAdapterTests/SurfaceControlHoldTests.swift:321 | 同CI短0.2s lease记录expiry lag117.2ms，超过100ms测试要求（仍低于500ms外部上限） | 定位默认timer/actor排队，保100ms断言与500ms公开保护，不重试刷绿 | closed（d8e通用case隔离与真实raw/XML校验，指定CI通过；原阈值保持） |


V-F01（U待消费侧解释/裁定）：P3 operator_kill实际停稳上界1.117476542s/cause=intent_hold_expired，最后续期约1s；桥仍发18个nonzero命令。缺host hold_expired事件sequence/time，未证明300ms Worker watchdog或500ms平台deadman先停。需要Pipe解释两层保护是否仅覆盖桥失联，和操作者意图租约停止期望的区别；不据此直接判Worker实现坏，也不改供应方合同/重试或TTL。完整字段/路径见reports/P_REVIEW最新V后继。R5-11维持未签收。


R8-03（closed：d8e通用独立case进程，原80ms断言保持，539真实CI通过；不宣称任意繁忙actor下相同延迟）：BCR Tests/BCRAgentConsoleTests/SSEStreamTests.swift:84/88，06952e0/run43280392786中80ms后只收到初snapshot（1条、arm.j1=0），预期合并最新值（2条、100）。其余原4隔离实时时间case本次通过，不能因此宣布全部CI闭环。B继续诊断SSE订阅/调度与生命周期，保80ms和所有旧断言，不机械追加失败case白名单，不刷同SHA。


2026-11-13 V2取代上一V快照：16单车及限定只读survivor全部hash已核对，strong_peer仍not_run_resource_precondition。V-F01监督裁定：X/B1.117476542/1.222863916s与操作者hold≈1s一致，300ms watchdog/500ms deadman保护桥→Worker，不覆盖桥继续发命令时的操作者→桥掉线；属于消费侧hold参数选择，非供应方缺陷，不改合同。Pipe仍需书面确认目标；若目标500ms，U建议候选hold.3–.5s、约hold/3续期并留端到端余量实测。P6 B .88–1.17s授权检查越1s Native grant只作同类参考，不作供应方归因。当前缺项详见P_REVIEW最新V2（逐case stale3已满足，不再列缺）；D29-2(a)未/(b)已/(c)未，尚无发布授权。

## 2026-11-13 D30 / X2 签收更新

R5-11与V-F01均closed。V-1/P-3按D30带明示历史not_recorded例外签收：1.2 strong peer7/7、1.3四独立单车抽样4/4。V-F01书面答复operator-loss-policy.md，SHA256 e2c9acebcda444410fd53323e979ff1d1c53fc6f46117165b5844377fdcc4b11；时长按原始字段计算，expiry→零速0.225–0.269s，kill→零速0.496–0.544s，仅1/5≤500ms，不参与case通过判定。旧未签收记录保留为历史，以P_REVIEW最新D29/V-1签收为准。R5-13仍deferred，未引入多凭据。
