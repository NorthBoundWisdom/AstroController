# C X-Touch

O 轮已结，全文原样归档于 [archive/reports/O/C.md](../archive/reports/O/C.md)。

### W-2 非电机显示缓存影子

- `30d9ba5b0197affe16e9dfc4d3ac662cd74d3fb3` 升内核锁到已通过 CI 的 `a9651a00a6262db13a84650116e2d4bd5488d6cb`，SP 锁保持 `5ffbac7`。原生缓存继续决定产品输出。独立 Kit 影子仅接收验证后的类型化请求和原生显式失效操作。
- 本机 5,101 次显示缓存对照零差，30 份历史记录共 8,965 条即时及冷重放记录逐字节一致。Swift 常规层 525 项通过及一项原有实机跳过，Python workflow 239 项通过。T15 直接读取实际有索引的 ring proposal 并验证失败后失效。
- 精确常规 [44235485451](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/44235485451) 285 秒成功，完整证明 [44235485480](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/44235485480) 435 秒成功。两门证据见 [shadow-exact-gates.json](../build/w/c/shadow-exact-gates.json)。

### W-2 非电机显示缓存切换与签收

- BCR 先签收 `9006a8c` 后，C `532042adc2f3e6ace59d07243ba7bcf536c887c8` 将按钮灯、环值和环样式生成缓存改用 `FeedbackRequestState` 的 `.suppressAfterProposal` 与 `.discard`。宿主保有目标值、索引范围、失效、重绘与顺序。实际传输回执和触摸、层、电机、最终端点门保持原职责。
- 本机完整证明 23.283 秒，5,101 次实际 Kit 对独立旧字典的对照零差。30 份历史调度记录共 31,571,363 字节与签收基线完全一致。H10 有 27 场景通过、3 场景不适用、70 个适用操作及 78 条断言，八份黄金和普通/owned 六项发送及事务测试通过。
- 本机 Swift 常规 525 项通过及一项原有实机跳过，Python workflow 239 项通过，模拟器 HTTP 34 项通过。GUI HTTP 首次漏指定隔离构建路径，默认构建未在期限内就绪。以本次候选的 `XTOUCH_GUI_BINARY` 核验通过，保留两次日志。未连接真实设备。
- 精确常规 [44238534197](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/44238534197) 279 秒成功，完整证明 [44238534108](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/44238534108) 394 秒成功。监督已签收。[切换证据](../build/w/c/CUT_READY.md)

### W-2 D40 退役

- `b8f5fa032253e3d97bb71be3a587cd845b7d1cd2` 只删除已签收的 5,101 次显示生成缓存迁移对照、计数和刻意错误的等价策略探针。两项直接测试的 24 条断言行保留，T15 继续检查实际索引生成值。三类生产状态、锁、实体门和 fixture 保持原状。
- 本机 Swift 常规 524 项通过及一项原有实机跳过，测试库存由 527 降至 526，减少的是一个迁移负控。Python workflow 239 项通过。保留的历史独立调度 lane 完成 8,965 条即时及冷重放，覆盖未切换的推子、挂起意图与回执因果。30 份记录共 31,571,363 字节与切换件完全一致。这一口径与已退役的非电机生成缓存证明分别记账。
- 精确常规 [44239978662](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/44239978662) 和历史证明 [44239978854](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/44239978854) 已触发，等待终态后再从干净远端源码暂存 Release。[本机退役证据](../build/w/c/D40_READY.md)

### W-2 交付与 W-4 收尾

- D40 提交 `b8f5fa032253e3d97bb71be3a587cd845b7d1cd2` 的精确常规 [44239978662](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/44239978662) 230 秒成功，历史证明 [44239978854](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/44239978854) 334 秒成功，8,965 条保留记录由 70 个操作和 30 个 owner 产生。
- 从上述干净远端源码构建的 W-2 件已由监督登记于 [xtouch-surface-1.4-b8f5fa0](../deliveries/xtouch-surface-1.4-b8f5fa0)。主 manifest SHA-256 为 `52913d766325301dde71b071d2f244d2367e45ba7d2626e4aff0ed1226155e5c`，核对 75 个文件。嵌套模拟器 manifest 为 `81309cb551dec0efaa8ba8f34c40f41d17f202ca74b321b4c630496847604124`，核对 38 个文件。
- 三个包外检查均通过。离线硬件有 7 项读取、6 项拒绝、2 项生命周期检查，诊断采集和核验均以 `link_disconnected` 退出 1。四个冻结模拟 fixture 有 88 项通过、0 项失败及 197 项不适用。未连接实机，无实体资格结论。[包外证据](../build/w/delivery/c-evidence/summary.json)
- W-4 提交 `a50f8659e957fbbb2a5bbc113af75ed3fba4ab0f` 只改两份打包脚本及 Kit 锁至 `b8816867aa978f6b5f07d4b2745f3bc34eeafe5a`，SP 锁保持 `5ffbac7`。基于真实 W-2 二进制和描述的同源同锁对照核对 156 个文件，含 manifest、ZIP 和私有 INDEX，逐字节零差。239 项 Python workflow、格式、架构分层及命令检查通过。[同源对照](../build/w/c/w4/current-w2-parity.json)
- 在推前干净本地提交上，两个原有 Release 打包 CLI 实测硬件 10.074 秒、独立模拟器 62.033 秒，两者退出 0。三层实际输出均正确记录 `local-unpushed-candidate`，主/嵌套/独立 manifest 分别核对 75/38/38 个文件，冻结 ZIP、发现结果及源外验收通过。两份受管仓含 ignored 复验干净且无 `__pycache__`。验证件留私有目录，已登记的 W-2 件和正式库存保持原样。[W-4 实际打包证据](../build/w/c/w4/real-evidence/summary.json)
- W-4 精确常规 [44242056483](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/44242056483) 183 秒成功，历史证明 [44242056444](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/44242056444) 291 秒成功，两门均无需 D41。历史 lane 仍限未切换的推子、挂起意图与回执因果。监督已签收，C 干净且等于远端 `a50f865`。
