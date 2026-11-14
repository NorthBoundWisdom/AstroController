# W 轮独立安全审查

审查停点为 2026-11-18 12:17 CST。按 W-MAIN 安全边界读取固定提交、审查证据和精确 GitHub Actions workflow 身份。此窗口未修改产品、重跑全量检查或接触实体设备。

## 签收阻断

BCR 调度切换 `c20cf406cecc035d9e128fedf76c4a529f5e148b` 已推送，**暂缓签收**。O 轮 `build/o/b/clock-decision.md:3` 要求在原调用点用现有 `SurfaceSessionEvent.failed(.feedback, …)` 报告无效 drain。提交中 `FeedbackScheduler.drain` 捕获队列拒绝并返回空批，`SurfaceSession.flushFeedback` 当作正常空批。该提交向 `SurfaceSession` 唯一新增的是 internal `feedbackClockIssue`，现有回归也只观察这一 getter。未见 W 轮裁定取代 O 的事件要求。保持原有失败事件同时，应继续证明异常 drain 保有完整队列、发送 0 条，恢复需可信时钟。用普通空批负控和实际会话事件断言检查区别。

BCR 的无效 cooldown 回归证明，单次不可信失败时钟仍保有原 transport 拒绝、`connection.lastError`、Provider `delivery_failed`、现有回调和原结果顺序。整改应保持这些事实与同步换代门禁，避免新时钟诊断改写运输结果或旧 scope 的冷却改变新 scope。当前 B 改动没有触及 Provider/硬件适配层，队列 payload 保留来源、端点、映射修订及输入上下文，最终 preflight 与回执线性化仍在宿主。有限时钟的本地独立队列对照 216 个 owner、744 次操作零差异，仍不足以覆盖上面的失败事件遗漏。该阻断同样适用于预先固定的候选 patch（SHA-256 `bfff710b59a12ff5c2c55ba90b9a56173fcc60f535573fb8f14057de4d70e8f1`），其 diff 与已推提交一致。未签收前保留证明与旧基准。

## 精确提交与 CI

| 仓库 / 已审提交 | 精确 run 与状态 | 审查结论 |
|---|---|---|
| SurfacePlugins `8d64f8422cf8a432dc1916dde8fb3ad640752c94` | [Swift 44235573765](https://github.com/NorthBoundWisdom/SurfacePlugins/actions/runs/44235573765)，成功，74 秒 | Linux/macOS 均通过。仅删 Pipe 已迁移的旧试验、其测试步骤和 README 引用。公开 SDK、schema、fixture、合同版本及两宿主锁无变更。 |
| ControlSurfaceKit `b8816867aa978f6b5f07d4b2745f3bc34eeafe5a` | [Checks 44235016881](https://github.com/NorthBoundWisdom/ControlSurfaceKit/actions/runs/44235016881)，成功，90 秒 | Linux/macOS 均通过。工具为构建期 Python 标准库复制、固定 ZIP、哈希和盘点，没有运行时依赖。O 来源的预发布宿主工具对照为 BCR 99 文件、Compact 77 文件全树逐字节相同，接入仍待按实际受管锁对照每个宿主的最终 manifest 和全部 ZIP。 |
| BCR `34fe9afcc23541bbef2d8bfb8a78f18929c49a16` | [常规 44234695971](https://github.com/NorthBoundWisdom/BCR2000Dev/actions/runs/44234695971)，成功，288 秒；[完整 44234695992](https://github.com/NorthBoundWisdom/BCR2000Dev/actions/runs/44234695992)，成功，390 秒 | W-1 可签收。改动局限于 MCP 启动测试等待和直接回归。仅 ping readiness 对指定 transport 错误继续等，接受截止仍为 15 秒。两版本协议、原断言、握手后 5 秒和单次请求语义保持，Intel delivery 的所有步骤成功。 |
| BCR `c20cf406cecc035d9e128fedf76c4a529f5e148b` | [常规 44235977497](https://github.com/NorthBoundWisdom/BCR2000Dev/actions/runs/44235977497) 与 [完整 44235977398](https://github.com/NorthBoundWisdom/BCR2000Dev/actions/runs/44235977398) 运行中 | 已推但暂缓签收，原因如上。两条 run 的 `headSha` 均核对到该提交。 |
| X-Touch `30d9ba5b0197affe16e9dfc4d3ac662cd74d3fb3` | [常规 44235485451](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/44235485451)，成功，285 秒；[完整 44235485480](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/44235485480)，运行中 | 当前仅影子。常规功能步骤均成功，两个 manual desktop diagnostic 步骤按触发条件跳过。待 BCR 先签收及本提交完整证明。 |

BCR 的两条已审提交保留 SurfacePlugins 锁 `5ffbac7` 及 Kit 锁 `0405d30`。X-Touch 保留 SurfacePlugins `5ffbac7`，升 Kit 锁到有绿色精确 CI 的 `a9651a0`。`30d9ba5` 与固定影子 patch SHA-256 `87d0d2b9ecb3b2c5696d8da2455129472fb54bcc826747b514fd51cc20cef1de` 一致。DEBUG 影子只收输入与缓存事实。生产 Release 保持旧缓存 owner、按钮/环/样式原来生成和 redraw 次序。最终端点 pin、touch/layer/motor、硬件服务输出词表和远程禁止实体输入的适配路径没有变更。T15 观察实际生成缓存并保留原失败断言。已有本地证据为 30 个 owner、70 个操作、8,965 行旧回放零差异，5,101 个新增显示比较。C 当前真实切换仍未签收。

Kit 的最小假想适配器已把延时和撤销路径交给共享队列，X-Touch One 纸面策略复用队列和请求状态，只由适配器提供编码、观察、scope、权限和设备门禁。两宿主均切换后的 W-2 终验尚未发生。W-3 仅见方案，W-4 宿主接入及重建尚未签收。

## Pipe 对接范围

W-6.1 的固定 O 件用包内 SDK 做了 24 次只读目录请求，涉及两宿主、两类来源、三角色和两 MCP 版本。安全审计显示 X-Touch 禁用模式 0 枚举/连接/发送，BCR 仅进程自有虚拟端点 0 native 工厂、0 发送并清理了全部自有引用。普通 BCR 实体 1.4 未启动。O 角色过滤与现行说明一致，F 冻结映射的取消键为用户通道 1 CC12。Pipe 采用预演只访问源树外 git archive 和离线消费者单元测试，已确认精确 F pin 的拒绝和独立候选取值。供应方修改限 PipeRoot 对接文档。未改变冻结发现、Provider 1.0 与实体安全边界。[角色表](../build/w/pipe-roles/REPORT.md) · [采用预演](W_PIPE_ADOPTION_DRYRUN.md)

## BCR 时钟整改窄复审

相对 `c20cf40` 的三文件 WIP 已独立审读，快照 SHA-256 为 `fa2ed8b99ddf615939d23a54aa70baa2a42a9be200e69b110878618e6e928ff3`。`drainForFlush` 将无效 drain 的错误带回原调用点，`flushFeedback()` 发既有 `.failed(.feedback, …)`。无效 drain 的空批仍保持队列原子性且无发送。同一失败事件的同步回入仅抑制递归报错，下一次正常 flush 仍可恢复。直接测试让失败回调实质回入一次，断言只收到一次失败，再恢复发送并额外调用一次有限时钟的空批 flush，断言无新发送或失败事件。无效 cooldown 的原 transport 拒绝路径未动，扩充的负控核对全部反馈失败事件仍只有原错误，之后挂起的 flush 保留队列且不重复报错。未发现阻断代码在这份 WIP 中仍存在。该结论仅覆盖工作区快照，原已推 `c20cf40` 的阻断和精确门状态仍以对应提交为准。

X-Touch `30d9ba5b0197affe16e9dfc4d3ac662cd74d3fb3` 的 [完整 44235485480](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/44235485480) 已按精确身份核实成功，435 秒，所有步骤均执行成功。其常规 285 秒成功。该提交完成前置影子证明，C 生产切换仍由 B 签收门约束。

原 BCR `c20cf40` 的 [常规 44235977497](https://github.com/NorthBoundWisdom/BCR2000Dev/actions/runs/44235977497) 终态 343 秒，唯一失败为整套预算，全部功能检查已实际执行并成功。两个跳过步骤是预算失败后的 cache/setup 收尾。[完整 44235977398](https://github.com/NorthBoundWisdom/BCR2000Dev/actions/runs/44235977398) 341 秒全绿。此 CI 结果满足 D41 的预算例外条件，原无效 drain 事件遗漏仍独立阻止签收。

整改已推 `9006a8cc5856f7bcbfdc4e696cf1c090fe800e8f`，其父提交为 `c20cf40`，固定 Git diff 的 SHA-256 与上面独审的 WIP 完全一致，且 `git diff --check` 通过。原事件遗漏在该精确提交上的独立代码阻断已解除。其 [常规 44236847568](https://github.com/NorthBoundWisdom/BCR2000Dev/actions/runs/44236847568) 和 [完整 44236847593](https://github.com/NorthBoundWisdom/BCR2000Dev/actions/runs/44236847593) 已核对 `headSha`，复审停点均在运行。调度最终签收及 D40 退役仍需这两条同 SHA 检查终态。

## W 轮最终独立复审

复审以本轮四仓固定 Git 对象、工作流终态和脱敏证据为准。保留前文记录的 BCR 无效 drain 事件阻断。后继 `9006a8cc5856f7bcbfdc4e696cf1c090fe800e8f` 在 `flushFeedback` 原调用点报告现有 `.failed(.feedback, …)`。直接回归验证发送为零、完整待发队列保留、失败回调同步回入只报一次、有限时钟恢复、普通空批不报错。无效失败时钟仍只暂停归并队列，原传输错误、同步结果、接受回调和监视器次序保持。`44236847568` 所有功能及实时预算步骤通过，最终由创建到更新为 302 秒。`44236847593` 完整证明 489 秒成功，原代码阻断已解除。[修复提交](https://github.com/NorthBoundWisdom/BCR2000Dev/commit/9006a8cc5856f7bcbfdc4e696cf1c090fe800e8f)

- **BCR 调度与退役。** 旧生产对照为 216 个队列所有者、744 次操作零差。修复后的本地生产回放为 220 个所有者、771 次操作零差。共享队列只拥有完整键、待发项、顺序和限速冷却。宿主仍持有写策略、同步逐请求准入与回执、新鲜端点检查、回调线性化和匹配 scope 后的失败批尾重入队。`c5f5415b4f346b954c2753ff069c13714c38c2a8` 退役 12 个原生迁移检查并改写 1 个值复制检查，保留 913 个原生、566 个可移植选择器。T12 保留两个旧实体项的精确撤销与同字节 Mock 发送区分，T18 保留满日志、真实成功记账增 1、无新增失败尝试和最终值 64。三份 G-6、四条时钟反例及直接场景均在。精确常规 255 秒成功。[回归运行](https://github.com/NorthBoundWisdom/BCR2000Dev/actions/runs/44239006945)
- **Compact 调度与退役。** `532042adc2f3e6ace59d07243ba7bcf536c887c8` 只采用按钮灯、灯环、灯环样式的类型化生成提议缓存。缓存与宿主索引同起同消，原有 scope、生成顺序及样式触发灯环重绘保持。实体触摸、层连续性、推子电机、原生 transport receipt 和最终 endpoint pin 仍由宿主检查。独立旧字典对 5,101 次生成或失效操作逐步比较零差，常规 279 秒、同提交完整证明 394 秒均成功。`b8f5fa032253e3d97bb71be3a587cd845b7d1cd2` 只退役这组已签的迁移基准，原两条直接产品测试的 24 条断言、T15 实际缓存失效和八份 golden 保留。未采用的旧调度保留 8,965 条、70 步、30 个所有者的历史比较，30 个导出成员逐字节一致，Kit 的共享候选支持仍被该证明引用。本提交常规 230 秒、完整证明 334 秒成功。[切换完整证明](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/44238534108) · [退役完整证明](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/44239978854)
- **300 秒质量门。** `70c6349cc870df4c76330beb2c43b0a84ea817b8` 的一次结构调整将 BCR GUI 和 Provider 验收分为并行 Intel 作业。全部原功能检查、进程退出检查和证据上传均实际通过，阶段的 300 秒门仍生效。同锁暖路径整套由 255 秒到 229 秒。Intel Provider 的恢复、编译、保存由 3/59/1 秒到 6/60/0 秒，省去命中同锁时的新 SHA 保存。BCR 新锁冷缓存的 Intel Provider 恢复、编译、保存为 1/161/5 秒，GUI 恢复、构建、烟测、MCP 为 2/207/16/20 秒。整套所有功能通过，最终 335 秒仅 GUI 预算步骤失败，后续跳过的是 Python setup 收尾。按 D41 签收适用功能，结构债保留。[结构调整运行](https://github.com/NorthBoundWisdom/BCR2000Dev/actions/runs/44239807647) · [BCR 升锁运行](https://github.com/NorthBoundWisdom/BCR2000Dev/actions/runs/44240683210)
- **共享工具、合同和取件。** SurfacePlugins `8d64f8422cf8a432dc1916dde8fb3ad640752c94` 仅移除 Pipe 已迁回的试验，精确 CI 74 秒通过。两宿主仍锁 `5ffbac79699505a76298172e8e6f28f7de3df88b`。Kit `b8816867aa978f6b5f07d4b2745f3bc34eeafe5a` 的 90 秒精确 CI 通过。最小适配器复核通过 17 场景、35 步、50 条断言，13 条负控按预期拒绝。X-Touch One 纸面策略复用共同队列和提议状态，设备知识与安全准入仍在适配器。W-4 通过宿主管理器核定 Kit 完整 SHA 后以普通 Python 加载。两边升锁前后的 Kit Swift 源与 manifest 字节相同，受管 Git 树保持干净。同源固定输入逐字节对照 BCR 265 个、Compact 156 个文件，含全部 manifest、ZIP、INDEX、BCR 直接 Debug/Release 与 Compact 独立及嵌套模拟。BCR `18223dfb1b0e212071a2d1184073d96b083e63d0` 与 Compact `a50f8659e957fbbb2a5bbc113af75ed3fba4ab0f` 只改各自打包脚本和 Kit 锁。Compact 实际软件构件验证硬件 75 个、两套模拟各 38 个文件，ZIP 和冻结发现一致。包外描述 5 项、禁用设备的 HTTP 15 项和模拟 fixture 88 项通过。Compact 精确常规为 183 秒，仍适用的完整证明为 291 秒，均成功。[Compact 常规](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/44242056483) · [Compact 完整证明](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/44242056444) · [共享合同 CI](https://github.com/NorthBoundWisdom/SurfacePlugins/actions/runs/44235573765) · [Kit CI](https://github.com/NorthBoundWisdom/ControlSurfaceKit/actions/runs/44235016881)
- **交付与 Pipe。** INDEX 保留原 25 条，追加经精确 CI 和包外检查的调度交付。独立复算 `bcr2000-surface-1.3-c5f5415` 的主 manifest `b4f510f98f274e11437a27bfb630b119da8cc23437d9d7f9db6dfff09aae7c21`、97 条外层哈希及两个子 manifest 清单，Kit 锁 `0405d30`。复算 `xtouch-surface-1.4-b8f5fa0` 的主 manifest `52913d766325301dde71b071d2f244d2367e45ba7d2626e4aff0ed1226155e5c`、75 条外层及模拟子 manifest 的 38 条哈希，Kit 锁 `a9651a0`。两件为 W-2 产品源，正式 W-4 打包脚本各自新提交。W 件采用预演仅替 pin 时 26 项正确拒绝，隔离进程临时核准精确 manifest、SDK 配对、归档与来源哈希及五个新成员后 26 项通过。Pipe 三份根对接文档更新，未在 PipeRoot 提交，固定 F 和五个产品仓不动。冻结 Provider 1.0、默认发现、应用角色权限与实体禁令未变。没有连接实体设备、运行真实执行器、打 tag 或发 Release。[交付库存](../deliveries/INDEX.json) · [Pipe 采用预演](W_PIPE_ADOPTION_DRYRUN.md)
