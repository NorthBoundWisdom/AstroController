# Q轮执行裁定：合同1.3

2026-11-12监督裁定。依据共享提案`SurfacePlugins/docs/proposals/surface-control-1.3.md`，用户已选择宿主签发并绑定凭据。M交付仍固定合同1.2/shared6071354；以下作为独立Q提交执行，不把1.3代码混入M。P尚缺Pipe1.2升级和B3证据，不阻塞Q提案裁定；不修改Pipe源码。

## D24：已裁定的最小范围

1. 合同1.3/schema_version1/SDK1.3.0；旧v1、v1.1、v1.2 fixture逐字不变，新增v1.3。旧1.2请求的全局CAS含义不变，所有新字段为显式能力支持的可选加法。
2. 采用统一journal `sequence` 加独立连续 `input_sequence`。能力`input.independent_sequence`；discovery/snapshot/events页的可选`latest_input_sequence`必须与能力一致；事件可选`input_sequence`表示该事件提交后的input highwater。accepted/ignored input及host hold_expired均增加input序号，feedback不增加，renew静默不增加，reset以旧全局CAS换epoch并清零两个计数。任一所需计数耗尽必须在host执行前拒绝。
3. input请求恰选旧`expected_sequence`或新`expected_input_sequence`，都缺或都有为invalid_argument；旧字段比较全局，新字段仅在新能力下比较input，失败用`stale_input_sequence`（确定未执行）。JSON Schema与strict parser表达同一互斥规则。输入/反馈/租约的身份、时钟、pending-expiry及copy-validate-commit防线不变。reset仍只用旧global CAS。
4. SDK自动按能力选择新input CAS，并保留调用者显式global/input/auto模式。分存两个CAS highwater，refresh_sequence仍返回global且只读；新增refresh_input_sequence。任何mutation/refresh不推进EventCursor自己的journal游标，分页历史input_sequence不能回退当前CAS。事件输入highwater需保持类型/单调/与event kind一致的验证；未知传输结果不重试。BinaryRoleCursor现有全局superseded安全含义保持，不趁机放宽。
5. 能力`events.writer_id`与事件可选`writer_id`；开启后每条事件必须由可信host API注入非空、有限长度opaque ID，不接受远程请求writer字段。remote取已认证bearer credential绑定的principal，interface和system expiry各有独立host principal，expiry不可归给最后调用者。共享核心只处理脱敏ID，不读取/哈希凭据、不签发身份、不含宿主名。
6. 当前两个宿主均只有单bearer credential，所以同凭据的所有客户端属于同一个remote principal，明确不声称逐客户端区分。默认host生成随机ID，保证当前instance/进程中跨连接稳定；新增同名`--surface-principal-file PATH`用于显式持久化host签发的principal记录。未给路径不写任何文件。记录schema_version1，含三个互异的remote_writer_id/interface_writer_id/system_writer_id（随机128位或更多熵），不含凭据或其公开指纹。仅host启动配置把验证后的唯一credential与remote ID绑定，客户端不能选择此文件或ID。路径存在时校验当前用户所有、普通非symlink文件、0600、严格键/版本/ID且三者不同；不存在时仅显式指定路径才安全create-only/原子创建0600，拒绝覆盖/竞争/符号链接。重用该host记录时重启/显式credential轮换可保principal，instance/epoch仍正常换代。测试只在自有临时目录创建，不触碰用户配置/数据目录。私有记录由运维管理，公共manifest不收录它；无多credential管理API和身份联合。
7. 显式独立分类预算模式`--write-limits input=60,feedback=20,renew=60,admin=5`，四项必填、正整数1..10000、未知/重复/缺项拒绝。与显式`--write-limit N`互斥；未给新flag继续原默认聚合60与旧flag语义。input/feedback/renew/admin(reset)四类按instance共同计数，跨客户端共享、不借额，固定1秒窗口。系统expiry不耗外部预算；校验成功后才扣额，失败不改变状态/计数。host clock回退不送免费额度。
8. 独立模式才声明`writes.independent_limits`，discovery可选`write_limits`结构：window_s=1、input_per_window/feedback_per_window/renew_per_window/admin_per_window正整数；与能力一致。共享只提供值类型描述和schema，不实现host计时器。限流错误保各host既有码，限流确定未执行。验证feedback满额后input及renew可执行、renew满额不阻止rest/stop、系统expiry不会被额度卡住，旧聚合模式仍按总量拒绝。
9. 两host采用相同Q共享SHA，profile升1.3（控制mapping内容未改则mapping hash保持M值）；Q新能力、writer配置或额度配置重建instance/epoch，不污染mapping hash。BCR旧Provider1.0与XTouch旧工具的Schema/错误语义/预算不改；Q分类预算仅surface_control工具。静态describe可用不含私有凭据的演示principal配置，真实writer ID只来自运行host；交付仍不携带principal私有文件。

## 执行与验收

- A先共享合同/schema/examples/SDK/fixture/文档，按主题本地提交并完整验证，给B/C准确API。监督审查推送后再通知宿主升锁。M文档提案先独立提交，Q不能改写M已推送历史。
- B/C完成M交付和1.2 taskless后接入Q，共享统一字段/规则，保持各仓边界。按任务提交，不push，监督审查推送；开工/提交前fetch，硬件并发后继只rebase未推送提交、重跑全测。
- 增加真实HTTP：反馈不带CAS期间new input CAS不冲突；legacy global CAS仍stale；input/hold-expiry冲突拒绝；连续journal可读；trusted writer跨连接/文件重启稳定、expiry系统归属、请求伪造拒绝；独立预算与旧预算。
- 旧fixtures逐字不变；两host跑四fixture并逐步语义比较。clean HEAD交付、源树外完整回归、文件/SDK/shared provenance hash及三个仓库最后提交CI均验收。Linux在CI固定且有真实执行证据。
- Pipe采用1.3及其Worker整链另由Pipe窗口实施，供应方只写根交接文档。不得以Q本地通过代替P的B3报告。

## R轮可独立执行范围

R-1用户明确本轮跳过。R-2固定共享和XTouch Linux CI，监督核对指定最终提交与独立冻结Linux测试。R-3按用户点名需求实现surface驱动的真实设备插件确定性场景：parse→共享session→测试消费者映射→真实Agent/Robot/Chassis/Output核心或binding→注入advance→权威snapshot反馈；涵盖目标/actual分离、租约/断流停止及安全门，反馈不冒充actual。映射留测试消费者，不进共享SurfaceControlContracts；建议独立test target/fixture，可输出机器可读报告。R-4多参数batch/外部遥测只在实际消费需求出现时实施，目前不虚构需求扩合同。


## 2026-11-13执行结果

A共享cc37282、B ed213e1、C885e412已审查、快进推送并指定提交CI全部success。两host同锁cc37282，SDK1.3.0一致，四fixture285步11字段差异0，源树外全部回归/哈希通过。R2真实Linux HTTP固定CI，R3四插件51步两平台整份机器报告相同。R-1/R-4按用户决定跳过；P-3仍待Pipe自己的B3 Worker/Mock CAN实际停稳报告，未代签收。完整版本/证据见SURFACE_SIMULATION_DELIVERY.md和reports/REVIEW.md。
