# S0：Surface业务模拟首条纵切规格

状态：已实现并完成首轮验收，2026-11-12。产品合同由A实现、B/C适配、监督逐diff验收；最终交付见[SURFACE_SIMULATION_DELIVERY.md](SURFACE_SIMULATION_DELIVERY.md)。消费方脏工作区及读取文件哈希见reports/S0-consumer-baseline.json，不改写或提交这些外部改动。

## 实际需求矩阵

| 需求 | 现状 | 本轮归属/处理 |
| --- | --- | --- |
| 固定公开交付件与实例身份 | Pipe ProviderArtifact/Binding已做manifest与SDK pin | 两host交付独立模拟artifact和新合同/SDK，旧1.0保持 |
| BCR模拟输入/事件/反馈 | 旧工具已存在但固定网格；旧输入库存与业务journal不同 | 保留旧语义，新surface_control合同明确定义独立控件输入/反馈状态和事件 |
| 第二控制器公开profile | P4-R01缺口，XTouch已有Mock/Core但没有同通用公开合同 | 新增host声明的profile/version/stable control IDs/能力，统一schema，不虚构物理支持 |
| 模拟事件推动真实平台 | 正式ConsoleEvents/run_events故意只允许hardware；allow_mock_observation不授动作权 | 不改正式bridge；新增显式模拟示例消费者，限制独立owned mock taskless trial |
| all-off/arm/start/pause/cancel与权威反馈 | controller_bridge.ActionGate/dispatch/feedback_values及controller_trial已存在 | 复用其消费逻辑和真实Flashroll API；不重复平台状态机 |
| 机器人/底盘actual/租约/停止 | shared参考模型和Pipe独立设备Mock均已存在 | 共享参考场景单独测确定性/异常，不复制Fanuc/传感器，不冒称设备Worker/焊接资格 |
| 实体输入/回读资格 | P4-R02、C03/C05待硬件 | 暂不纳入，不阻塞模拟开发 |

## 明确的第一条业务场景

场景ID：surface-pipe-taskless-v1。四个独立普通模拟输入参数由消费者映射为arm/start/pause/cancel，三路反馈为state/progress/link。控制ID与数值范围从profile发现，再按显式mapping绑定；不硬编码另一host的布局。按公开range将绝对值解释为off/on，原始值和结果保留。

新演练**不绕过**agentWritable或externallyProtected；使用独立非保护演练参数。正式Pipe的四个protected命令参数和旧operator入口保持不变。模拟事件始终标source=simulation并带可信host注入的origin，客户端不能自报hardware。不得将演练profile映射到工业审批/执行放行。

1. 新建本轮专属隔离Mock平台实例/数据目录/端口与凭据，核对unit/deployment身份。使用已存在的冻结Pipe镜像与原launcher，不修改源码或现有运行栈。
2. 每次演练独立创建带taskless-controller-trial-v1标记的单manual step Workflow，task_type/subworkflow均为空。使用controller_trial既有定义/验证，不启动设备任务。
3. 通过公开模拟Provider产生all-off、arm-on-alone、单action输入。相同配置的BCR和XTouch分别运行，动作消费后必须重新all-off和arm。
4. 消费者验证输入实例/epoch/映射/序列/来源/新鲜度，使用平台当前精确target/version和持久reserve-before-send，最多一次POST。不得刷新旧样本期限，不重放模糊结果。
5. 平台依次验证manual gate released/running、paused、canceled；只有随后权威snapshot产生反馈写回，反馈事件不产生新的业务命令。命令回执不是设备停稳。
6. 关联报告包含input序列、动作、平台target/version/event cursor、反馈与公开artifact哈希；不包含令牌。两host的语义结果相同，设备呈现差异可保留。

该正例证明真实平台编排闭环，不证明正式Worker/Fanuc/焊接工艺执行。Robot/Chassis模型推进与停止确认通过独立场景验收；后续真实业务执行扩展需另声明场景范围，不能把taskless结果扩大。

## 必须覆盖的负例

- 默认没有模拟输入权限、未知profile/编码/控件、非法范围/NaN、保护参数：明确拒绝，无状态/日志部分提交。
- 旧instance/epoch/映射、旧或重复输入、事件gap、实例重启/换源：当前消费者停止消费，不续旧arm。
- 同值的新输入不能为旧意图续期；反馈/readback/agent写不冒充新的操作事件。
- 掉线、丢应答、慢请求或主循环停顿：不自动重试写，不将未知当未执行；恢复需明确新演练上下文。
- 模拟消费者只能指向明确owned mock与taskless标记，错车/错部署/真实设备Task/旧生产入口一律不能借模拟演练动作放行。
- 独立A/B provider及平台：A的reset/restart/stop不改变B的epoch/参数/任务；所有清理只针对本轮自己创建的资源。

## 实现与交付分工

A：SurfaceControlContracts、中性校验/事件/回放数据；共享核心同步Sendable/注入time，描述符不含固定设备假设。
B：BCR适配、旧1.0兼容、共享公开Python SDK与可选Pipe示例消费者、交付打包。
C：XTouch适配与不初始化CoreMIDI/SwiftUI的headless模拟器，同合同及SDK验证。
监督：S0、合同裁定、实际diff review、独立平台/跨host/Linux验收与根目录进度。SDK和演练工具不得成为宿主业务核心依赖。

两host只从各自build受管同SHA依赖编译；普通Console/Provider默认行为不因显式模拟工具改变。具体API以A提交后审查批准的合同为准。
