# ControlSurfaceKit 第一版抽取方案（H-9，2026-11-16，待用户决定）

**建议选独立仓库，先抽合同与符合性，再抽上下文和失效规则，最后考虑调度。此处只做准备，不创建仓库、不移动代码。** 开工前仍须完成宿主内部收敛，并取得用户对本方案的决定（D37）。架构依据为 `ARCHITECTURE.md` 5.3/15；场景原文实际位于 `reports/ARCH_MEMO_CONTROL_SURFACE_2026-11-14.md` 20.2，任务书的 `ARCH_MEMO.md` 是简称。

## 范围与代码证据

按 H 已审生产 Git 对象 BCR `3e81ac2`、X-Touch `4739a20` 逐文件计物理行（已含H-6拆分）（含注释/空行）；完整清单、SHA256与计数方法见 `build/h-main/kit-inventory.json`；开工前件另存 `kit-inventory-baseline.json`。BCR H-5 `da91cec` 已把应用层连接、预设、恢复、按键反馈拆成真实 owner；按用户要求整合其他窗口的并发提交后，计量已重新取Git对象（旧H计量保留在kit-inventory-pre-concurrent.json），新增历史/捕获功能仍属宿主，不能把应用层搬迁算作已实现公共内核。生产文件在各宿主 `Sources/`、测试文件在 `Tests/` 下；同一文件可承担两种职责，**行数不可相加为工作量**。

| 第一版部件 | BCR 对应文件与行数 | X-Touch 对应文件与行数 | 相同处与直接合并的限度 |
|---|---|---|---|
| 中性设备合同 | BCRSurfaceDomain/{MIDIModels,SurfaceDevice}.swift：455 | XTouchCompactCore/{Models,CompactHardwareProfile}.swift：171 | 输入/显示/观察可用共同词汇；原类型含 MIDI 地址与设备枚举，不能原样成为中性合同 |
| 绑定上下文 | BCRSurfaceDomain/{SurfaceConfiguration,NeutralConfiguration,HardwareMap}.swift：719 | XTouchCompactCore/{Parameters,ParameterEngine,DeviceConfigurationValidation,ParameterConfigurationAdapter,FactoryStandardMap}.swift：482 | 都有物理控件→参数/动作；BCR 组/页/学习映射与 Compact 软 bank/实体 A/B 层不同 |
| 连接状态机 | BCRSurfaceDomain/SurfaceSession.swift：1059 | XTouchCompactCore/{CompactState,CompactSession,CompactInputObserver}.swift：1024 | 都要作废旧代次；BCR MainActor 回调所有者与 Compact Sendable 值归约器不能整类合并 |
| 反馈计划与调度 | BCRSurfaceDomain/{FeedbackScheduler,SurfaceEngine}.swift：954 | XTouchCompactCore/{CompactHardwareSurface,CompactState}.swift：441 | 共同步骤是计划、权限校验、发送后记账；BCR 同步确认/合并桶和 Compact 电机/触摸/层安全状态不是同一调度算法 |
| 符合性场景库 | MockBCR2000.swift 168行；三份G-6黄金测试74/97/56行 | MockXTouchCompact.swift 205行；SessionTests.swift 172行 | 第一版应携带中性数据、断言与 trace 格式；执行器留在设备适配，不能用“测试名字相似”当作实现等价 |

**可直接合并的已证实比例：上述对应文件中，完整文件字节相同的比例分别为 0/4、0/8、0/4、0/4（均 0%）。** 这是“可以整文件原样搬走”的保守计量，不是语义相似度，也不是声称内部没有相同片段。没有两宿主差分执行证明的函数，不计入“已证实可直接合并”；目前不批准任何生产函数直接抽取。另按去空白/注释/import/孤立括号后的连续≥4行完全同文代码测量，只有绑定组6行相同（BCR 6/493=1.22%，Compact 6/316=1.90%），其他三组为0；这也不是函数语义等价证明。H-10另已形成真正共用的30场景/78步数据：两宿主读同一SHA `546fbc2a6f1d20f9e116a91558f4dd67891bfaba797b9778e85d975fe4cd3384`，数据复用100%；执行器仍各自调用本机实际API，B17通过/3失败/10不适用，C24通过/3失败/3不适用，不把有效报告误作语义等价证明。已经共用的参数量化、插件、控制合同会话在 `SurfacePlugins`，不重复搬入 Kit。抽取后的复用比例只能随每块差分结果更新，不能把共同名词折算成代码百分比。

必须留在适配层：BCR 的 Quick Learn、108逻辑控件/组、绝对/相对/14位 NRPN、LED模式、BCL预设事务与恢复、端点选择；Compact 的 A/B输入/反馈独立地址、触摸连续性/层不一致、电机/Program Change副作用与显式召回、两种按键灯编码。CoreMIDI、GUI、HTTP/SSE、凭据、持久化、Provider 1.0 均不进 Kit。Kit 不包含业务参数权威的第二份存储。

## 仓库选项与锁

| 选项 | 代价 |
|---|---|
| **独立 `ControlSurfaceKit` 仓库（建议）** | 边界最清楚，独立 MIT/CI/版本；增加一份远端完整 SHA 锁、受管依赖缓存和跨仓推送顺序 |
| 在 `SurfacePlugins` 增加独立产品 | 少一个仓库；控制器内核与业务插件共用发布/CI节奏，须明确修改现有“共享合同非引擎”的治理边界，不能仅靠新增 target 默默改变职责 |
| 暂放一个宿主仓库的独立 package 子目录 | 初期管理较少；另一宿主被迫锁竞争宿主仓库，取得源与CI耦合，不符合最终的两宿主无源码互依方向，最多只作短期影子原型 |

若选独立仓库，两宿主分别提交 HTTPS remote + 完整40位 revision JSON 锁，沿用现有 stdlib/Git 受管、干净、原子物化机制；开发检出只作 acquisition source。Kit 先推、精确 SHA CI 成功后宿主升锁；不使用浮动分支、tag范围或直接编译另一宿主源码。

## 顺序、验收与风险

1. **合同/场景先行**：命名与数据只含输入、观察、效果、上下文和副作用集合；T01–T30 每设备都有结果/明确不适用理由，失败保留。Linux/Foundation/Sendable、注入时间、零设备I/O检查通过。
2. **绑定上下文和连接失效**：先在两宿主各自包边界，影子执行当前实现与候选归约器；逐步比对输入接受/拒绝、代次、队列撤销与反馈 trace。所有适用场景零差异才切一边，再切另一边；差异留在适配而非放宽断言。
3. **反馈计划，再调度**：先共享不可变计划及副作用并集校验，再逐项证明去重键、失败记账、上下文作废；保留同步确认与设备门禁。BCR三份G-6原始黄金逐字节一致，Compact触摸/旧层release/全局运动门禁全过，才允许替换一块。
4. **每步锁定交付**：每提交可独立编译/全测；两个宿主冻结发现/fixture/工具Schema与错误不变，生命周期零发送，CI整套<5分钟。没有证明的块继续留宿主，不以“全部抽完”为完成条件。

主要风险是把相似流程误当相同语义、把已发送当观察、跨层释放触摸门禁、重入同步发送顺序变化，以及新公共层暗中持有第二份权威状态。用独立oracle/原始trace与双实现差分约束这些风险；本方案不授权硬件连接、建立新仓库或进行抽取。**请用户决定仓库方案；本轮只交纸面准备。**
