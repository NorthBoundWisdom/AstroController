# B BCR2000

O 轮已结，全文原样归档于 [archive/reports/O/B.md](../archive/reports/O/B.md)。

## W-1 MCP 启动验收

- `34fe9afcc23541bbef2d8bfb8a78f18929c49a16` 仅修改就绪探测。`TimeoutError`、`ConnectionError` 和 `URLError` 在原 15 秒内可继续探测，每次按剩余时间限制 timeout，迟到的 200 不通过。已就绪后的两套协议与通用请求的 5 秒默认值原样保留。
- 本机以签名 x86_64 Debug app 和 Rosetta 对 `75b6a2e`、`266f6a7` 各做两次完整原样验收。四次均在 3.400 秒内到达监听标记并通过两套协议和 offscreen 审计，未自然复现 Intel CI 故障。本机 macOS 和 Python 与 GitHub Intel runner 不同。
- 隔离回环的实际 HTTP 延迟夹具使原循环在 5.010 秒直接超时，候选在 5.343 秒成功。永久不响应在 15.002 秒失败，末次探测 timeout 4.788 秒。候选实际 app 的两套协议和 offscreen 审计通过。246 项 Python 检查通过。
- 该提交精确常规 CI `44234695971` 用时 288 秒并通过，完整证明 `44234695992` 用时 390 秒并通过。无实际硬件或旧 CI 重跑。证据见 [W1-EVIDENCE.md](../build/w/b/W1-EVIDENCE.md)。

## W-2 BCR 队列切换与首轮补正

- `c20cf406cecc035d9e128fedf76c4a529f5e148b` 将待发队列、FIFO、替换、限速和冷却交给 `FeedbackQueue`。宿主保留完整 MIDI 键与归因、来源与端点/映射/换代门禁、实际传输、既有失败与同步回调/回执顺序。该次常规 `44235977497` 用时 343 秒且仅预算失败，完整 `44235977398` 用时 341 秒并通过。独审发现非法 drain 缺少既有失败事件，暂缓签收。
- `9006a8cc5856f7bcbfdc4e696cf1c090fe800e8f` 在原 flush 调用点补发 `.failed(.feedback, …)`，禁止该通知在同步重入中自递归，队列观察顺序保留。普通空批和已经暂停的冷却不发新事件。非法 drain 保留队列并发送 0 条，非法失败时钟只暂停后续合并发送，清空或换代恢复，原 transport 拒绝及同步授权不变。
- `34fe9af` 的独立切换前证据覆盖 216 个队列实例、744 次操作，零差异。补正后本地完整 925 项无失败，只有原有实机 opt-in 项跳过，220 个队列实例的 771 次操作零差异，四个定向、七个代表和历史证明全部通过。切换后的回放与独立切换前证据分开记录。
- `9006a8c` 常规 `44236847568` 功能全过，最终墙钟 302 秒，记录多出的 2 秒。完整 `44236847593` 成功，489 秒，精确工件为上述 220 个实例、771 次操作零差异。独审关闭 drain 事项，监督签收。未连接实机，无 Session 请求策略切换。证据见 [RESULT.md](../build/w/b/w2-rework/RESULT.md)。

## D40 BCR 调度迁移证明退役

- `c5f5415b4f346b954c2753ff069c13714c38c2a8` 移除已签收的旧调度基准、调度及 J2 双轨归档回放、临时 codec/recorder 和已空的完整证明 workflow。普通产品回归每项执行一次。12 个原生和 10 个 portable 退役选择器均为测试专用证明，原地图 memo 用例保留两条原始 copy/version 断言并改为直接用例。
- T12 直接验证两个旧 hardware 队列项撤销、无旧 hardware 尝试及同字节 Mock 来源。T18 直接验证 512 条满 journal、成功记录恰增一次、`p1=64` 及新增设备尝试全无失败。原 30 场景、G-6、设备边界与异常时钟回归保留。
- 本地原生 913 项无失败，只有原有实机 opt-in 项跳过，portable 566 项与 Python 239 项全过。原 30 场景中 20 个适用通过、10 个不适用。精确常规 `44239006945` 成功，255 秒。已签收的大 trace 仅留摘要、哈希、计数和小代表样本。证据见 [d40](../build/w/b/d40/)。

## W-3 Intel CI 单次结构调整

- `70c6349cc870df4c76330beb2c43b0a84ea817b8` 将原 Intel GUI ad-hoc build、前台 smoke 和 MCP 验收搬入同型并行 job，provider 交付继续自己的原检查。两组产物、源检查、过程清理和全运行 300 秒门各自可核。原生、portable 及 Python 产品回归继续运行，产品和锁未改。
- 精确 run `44239807647` 四组全过，整套 229 秒，较 `c5f5415` 的 255 秒减少 26 秒。旧 Intel delivery 251 秒，拆分后 provider 225 秒、GUI 143 秒。新两组排队分别 4 秒和 3 秒。ARM 原生旧 244 秒、新 95 秒，编译冷热差异也影响整套耗时。
- Provider restore/compile/save 从 3/59/1 秒变为 6/60/跳过，transports/display budget/demo 从 30/1/58 秒变为 45/2/60 秒。GUI build/smoke/MCP 从 51/9/15 秒变为 63/9/16 秒，放在并行分支。缓存目录确无该 SHA 的新增 delivery 缓存，唯一功能之外的跳过是已命中同锁缓存的保存步骤。239 项 Python、拓扑和 actionlint 通过。阶段证据见 [phase-comparison.json](../build/w/b/w3/phase-comparison.json)。

## W-4 BCR 共用打包工具

- `18223dfb1b0e212071a2d1184073d96b083e63d0` 只接入 Kit 的构建期复制、固定 ZIP、哈希与 inventory。Kit 锁为 `b8816867aa978f6b5f07d4b2745f3bc34eeafe5a`，其精确 CI `44235016881` 成功，90 秒。SurfacePlugins 锁保持 `5ffbac79699505a76298172e8e6f28f7de3df88b`。原服务启动、凭据、就绪、CLI、交付布局与应用源码保持原样。
- 同一 `c5f5415` 源和已验收软件包输入，两边均用相同 b881 和同一 publisher 时间。Debug 83 文件、Release 83 文件、登记 99 文件，合计 265 个文件逐字节相同，包含 manifest、全部 ZIP 和 INDEX。八项打包定向检查、239 项 Python 通过。另以普通 Python 实际生成未登记 Debug 包，三个 ZIP 独立校验通过，受管 Kit 验证且含忽略文件也干净。W-2 包保持原来源与哈希。
- 精确 `44240683210` 用时 335 秒。新锁的四组 SwiftPM 均冷。Intel provider restore/compile/save 为 1/161/5 秒，GUI restore/build/smoke/MCP 为 2/207/16/20 秒，GUI 全部功能及其他三组成功。唯一失败是 GUI 的全运行 300 秒预算。D41 可放行，预算质量仍记超时 35 秒，不追加结构尝试。无实机。证据见 [W4-EVIDENCE.md](../build/w/b/w4/W4-EVIDENCE.md)。
