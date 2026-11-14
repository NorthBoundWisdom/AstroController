# P轮对接审查（2026-11-12）

当前结论：P-1供应方启动/许可/租约/反馈频率/停止清理说明已随两host交付。P-2需求入口和编号机制已建立，既有SC-R04/06/08已由1.2/1.3回应，单凭据写入者SC-R05仅部分满足（R5-13，D25本轮不做多凭据）。P-3仍待Pipe自己的B3真实Worker/MQTT/Mock CAN报告，未签收整链通过。

本聊天原始核对时Pipe只认1.1；后续只读发现其正采用1.2，不能继续引用旧状态。五个子仓始终只读，不运行其测试、不启动其服务、不生成代验收报告。仅根ASTROCONTROLLER_TODO/ISSUES/DEV_GUIDE可回填。

已核对现成采用证据：

- robimweld_pipe当前delivery.py为SDK_VERSION1.2.0，SDK_BY_CONTRACT支持1.1/1.2；相关delivery/roles/follower/intent/bridge/schema改动正在其工作树推进。
- tests/fixtures/surface-1.2-chassis-descriptions.json以及build/p1-public-descriptions-01/{bcr,xtouch}.stdout.json：public二进制/config/describe hash与供应方M1.2原包对应，底盘示例mapping BCR3d93301a62d6f9b6、XTouch49d7fa84456ffc4e，profile/合同1.2。
- 两份新fixture保留的manifest与M原包逐字相同：BCR6acc14b的088864e186103f2b57a7962ec2c2d16b5feda07206cb7d5ce92b810163a8efe5、XTouch54d2120的868e544027995cf864e1feeabedb6f2fb27d781bf903be715e7a9dbdd7beb110；SDK zip75edcfcb…1bc1及源码84618c3b…b4c、fixture中现存文件均与原包一致。fixture目录并非完整程序包，完整原包所有manifest文件由监督另行复算；不能以fixture子集当完整部署验收。
- A只读审计最初见build/p1-provider-02.xml为219项（213通过/1失败/5跳过），失败为formal package不导入teleop bridge的静态隔离断言；后来已出现p1-provider-03.xml，结果以最新原文件为准，根review后续记录。未把旧失败/测试日志当当前源码最终结论。

限定搜索范围为根交接、五仓docs/tools/build/audit，目前未找到引用上述两host交付pin并串联真实Worker/Mock CAN的B3机器报告。旧PAD遥操作浏览器报告或供应方M taskless都不是此验收。

收到B3后必须逐项核对：完整manifest/SDK/profile/mapping/source对应，A/B分别消费各自实例且互不影响，输入→平台授权租约→目标Worker→Mock CAN实际速度/转向→停稳→独立Surface反馈关联完整；松手/掉线/到期三类都展示actual停稳，不以HTTP accepted或显示灯替代；unknown不重放、不自动重武装；记录反馈拒绝数/输入序号冲突重发数；记录自有资源清理和未触碰已有服务。真实报告不齐前P-3保持开放。

最新后继核对：p1-provider-03.xml为219测试、0失败/0错误、5跳过=214通过。5跳过分别为test_public_controls_bootstrap_and_mock_cannot_approve、test_public_mapping_epoch_rejects_old_cursor_and_latches、test_public_journal_overflow_rejects_gap_and_latches、test_public_same_port_restart_does_not_rebind_existing_consumer、test_public_accepted_move_timeout_is_not_replayed，均要求显式Provider交付参数，是旧公开进程测试。build/plan-v2-20261112/CHECKPOINT.md:43仍将整链脚本列后续；未发现新B3脚本/报告或SC-R09。不能将单位测试通过/描述固定值匹配替作Worker整链。


最终只读更新：Pipe P1已提交1eae989 feat(surface): consume pinned surface control 1.2 deliveries，后继02ea140 test: isolate simulator route fixtures and clean static checks。handoff/P1.md及REVIEW.md确认采用升级已完成；build/p1-provider-final.xml=214通过/0失败/5跳过；根build/plan-v2-20261112/full-01-summary.json=2661通过/0失败/0错误/7跳过（2668总数）。handoff/P1.md:31仍将真实服务/SDK/平台MQTT/CAN时序列P2/P3未覆盖，尚无新整链脚本/B3报告。前文“尚未提交/采用中”是旧时点，不作为最终状态。固定值匹配不变；P-1/P-2已完成，P-3外部报告待交。


## 2026-11-13：T轮执行期间的前置检查（非V整链签收）

只读找到Pipe `handoff/P2-process.md` 和 `build/tests/P2-process-live-04/report.json`；前者明确只管理两宿主进程、两个SDK Client discover及退出，输入/续期/反馈/reset均0，未起平台。两宿主verified_stopped=true只证明该进程清理，不能证明Worker、MQTT、Mock CAN实际停稳。报告SHA记录4335147e45b3a43924ab1b24fe1a7faa8e3c478cf8489401c704eced37789d53；此时未交P2/P3整链报告，V-P3-review八项核对尚未具备前置，R5-11仍开放。

未发现SC-R09起的新具体多远程写入者用例；W尚未在规划标记开始。X缺Pipe整链签收和本次标签/Release授权，不执行。没有运行Pipe脚本/测试/服务或写五个子仓；给Pipe的完整prompt仍是根ASTROCONTROLLER_PROMPT_CHAIN.md，最终交付位置仅在允许的根ASTROCONTROLLER文档同步。


## 2026-11-13：V-P3逐项只读审查（P2已交；P3为进行中快照，不签收）

本轮T执行期间新增handoff/P2.md、P3.md，故启动V只读核对，修正前一时点“只找到process helper”。未运行Pipe任何测试/脚本、未连接/启停容器、未写五子仓。快照：P2正常A/B×BCR/XTouch四项已passed，P3仅首个A/XTouch release通过（73454318477836780ab4c2dfcfe874c091822be56786f9ce0043bee7937b0dd7），其余故障和peer矩阵进行中。

证据根：`/Users/ethan/Documents/RobimPipe/build/teleop-chain/20261112T172621Z-A`及`20261112T172813Z-B`（两top report SHA分别7e9a5835f5c2f9f193b4b7550bf6e57f6d3bbdb19d4105c9b057cfb9bec37214 / 2cf5009efdb78ae4d7f139344d02ecd125dae43d63634bc07d0bf1c69e9bc6b5）；P3根`build/teleop-faults/20261112T181714418301Z-A/xtouch-release`。root机器核对摘要`build/t-review/pipe-partial-v-review.json`。

| 项 | 结论 | 依据/还缺什么 |
| --- | --- | --- |
| 1 版本对应 | 已核固定字段，显式共享版本待补 | 四case report.surface.manifest_sha256/source_commit/contract_version/sdk_version/expected均匹配M1.2；root自己复算供应方两个manifest得088864…8efe5 / 868e54…b110，实际底盘mapping3d93301a62d6f9b6 /49d7fa84456ffc4e、profile1.2正确。报告没有surface_plugins_revision显式字段；由相同manifest可推导shared6071354e454bf1c5584e4608aa4ecf022c58238a，需报告回填，不能说它已直接记录 |
| 2 正常链 | 大部分满足，反馈事件序号缺失 | report.operator_inputs给输入序号与time，bridge.jsonl含lease_granted/worker_ready/motion_commanded（lease_id、seq、surface_sequence、vx/wz、t_wall）；native_samples真实motor_rpm约5.95238后actual_stop motor_rpm/forward_speed均0且telemetry_age约10–42ms，反馈source=status_task有实际来源且snapshot显示一致。report.feedback_task和bridge.jsonl feedback仅written数值，不含surface反馈journal事件sequence/time；需补反馈事件页或写入返回事件，串完整最后一段 |
| 3 三种停车 | 不满足完整矩阵 | P2 release四项有实际0；P3首案A/XTouch release实际0、stop_latency_s0.13796、cause=intent_released。操作者进程掉线的last renew→hold_expired→Mock actual stop三时间，以及enable上限/平台lease expiry仍未交全。不能判断是否等宿主到期才停，不能替Pipe跑 |
| 4 不自动恢复/不重放 | 首案满足，其余未覆盖 | P3首release no_replay_samples=26、恢复窗口真实0，operator_events仅显式command ACK+允许的stale重试，未知结果规则有纯测试；全故障矩阵还须每项实测恢复窗口和无新lease/motion。P2正常链不能替异常证据 |
| 5 两宿主两车互不影响 | 覆盖正常组合，故障并行隔离不满足 | P2 A/B×两个host均过，但为串行。P3 handoff明确--with-peer not_run/无双栈GO，没有一车故障时另一车持续运动的实测；必须补或明确未验，不能把串行当隔离 |
| 6 拒绝与重发/周期 | P2满足，P3需逐case汇总 | 四项每项feedback_rejected_count=0，input_stale_sequence_retries=1，合0拒绝/4重发；bridge事件运行时长XTouch A1.620/B1.664s、BCR A2.561/B2.586s；bridge.json feedback.period_s=.5、command_period_s=.05。极短正常样本不足决定U调频，不能外推长期负载；P3须补按错误码拒绝、重发、运行时长/周期汇总 |
| 7 清理 | 自有资源停止满足，其他资源不变无法判断 | P2 surface.verified_stopped、top cleanup.verified_stopped true；P3 cleanup.passed/stack_cleanup.verified_stopped及各子进程/表面true。缺机器上其他容器前后name+ID对照，不能从自有列表为空推出其他未变；请附脱敏前后清单 |
| 8 范围声明 | 满足 | scope明确simulation-only/synthetic operator，actual_samples hardware_executable=false/qualification=simulation_only；未称实体操作员/设备资格 |

凭据审查只看字段名/文件名/规则：47个公开report/jsonl/log未发现Bearer或literal credential模式；bridge配置仅token_env环境变量名称，无literal64hex凭据字段命中。未读取含私密状态的state.json，也未打印凭据。未发现SC-R09及之后新具体需求；SC-R05单凭据限制仍是已知partial，W前置仍未满足。

结论：**不签收P-3**，R5-11仍开放；已有P2真实Worker/Mock实际运动与松手停止证据可确认收到，不再写“无整链报告”。缺项是反馈事件序号、完整三种停车/故障恢复、双车并行隔离、每故障计数和外部资源前后清理对照，另显式shared revision回填。X发布三条件仍未齐；没有标签/Release授权或动作。此处是进行中审查快照，后续P3补交后按同八项复核。


### V进行中后继：operator_kill/hold_bound与真实暂停

handoff/P3.md新追加batch182238162693Z：XTouch operator_kill与hold_bound通过；mqtt_disconnect因平台首次lease POST409 worker_error、尚未进入运动而失败，原报告保留并verified stop，不能拿一直0当停车。XTouch目前3/8（含前release），BCR未开始；Pipe借slot做其他工作而暂停新车，peer仍未运行。本窗口不代其GO或启动任何资源。

root只读`build/teleop-faults/20261112T182238162693Z-A/xtouch-operator_kill/report.json`：fault_trigger_monotonic=129042.577971041，最后hold_renewed.monotonic=129042.432800625/requested_hold_s≈1，consumer_stop.cause=intent_hold_expired/t_mono=129043.4809，actual_stop.read_completed_monotonic=129043.695447583/motor_rpm=0/forward_speed=0，stop_latency_s=1.117476542。期间18个nonzero命令、最后surface_sequence仍11。**发现V-F01：该操作者掉线case未证明Mock在300ms看门狗/500ms平台deadman窗口内先停；实测约1.117s并由意图租约到期停止。** 这不直接证明Worker实现错误（桥仍可能持续发新命令），需要Pipe解释控制链各租约的边界并裁定掉线停车期望。报告没有宿主hold_expired事件sequence/time，三时间链仍不完整，不能把consumer原因字符串当已观察的宿主事件。

hold_bound.stop_latency_s=0.089900916/cause=intent_lease_too_long，已有对应实际0。mqtt_disconnect失败是前置worker_error，不是已验证的MQTT断流停车；其余case不继承资格。R5-11仍开放，V-F01登记为U待消费侧解释/裁定议题，不修改Pipe代码/TTL/供应方合同。


## 2026-11-13 V2 / D29：重做V-1（取代上一快照）

本节**取代上一快照**的“XTouch3/8、BCR未开始/等待故障矩阵”当前状态，旧节仅为历史。root和GPT-6.1 Sol high只读子代理分别核对，未执行Pipe脚本/测试、未操作/连接资源、未改任何子仓/三个供给仓库。当前P3单车**16/16**：final summary SHA6a32dd91452392ce948e2a2bbeda1357013ebcfa0416bbad2827f7090d6c43c8；single matrix SHA83fc96b5eeb10de1a3e650e2db8d573e32e74a3f3bd3df774e8996894629b2ce；16份rows[].report_sha256全部复算匹配，完整逐case路径/字段在build/t-review/v2-pipe-review.json。

**资格边界：14份moving→fresh实际0；2份lease_reply_loss为pre_entry_no_motion_not_moving_stop**，不能把16/16说成16次运动停车。14份停稳时motor_rpm/forward_speed均0，实际age+RTT最大0.046502166s，后续27–46个样本全0；每case无重放观察有25–44样本。全部cleanup.passed、surfaces[].verified_stopped、stack_cleanup.verified_stopped为true，containers/processes remaining均空。4个恢复case还有restore_no_new_lease_reservation_audit.passed=true；新start后lease_requested/motion_commanded均0，总真实lease POST仅1。

| 故障类 | XTouch stop秒 / 原因 | BCR stop秒 / 原因 | 核对范围 |
| --- | --- | --- | --- |
| release | 0.137959 / intent_released | 0.103916 / intent_released | moving→fresh0，不以expiry冒充松手 |
| operator_kill | 1.117476542 / intent_hold_expired | 1.222863916 / intent_hold_expired | 实际停止成立；宿主hold_expired事件时间尚缺 |
| hold_bound | 0.089901 / intent_lease_too_long | 0.225267 / intent_lease_too_long | 合法supplier renew超consumer上限后实际0 |
| mqtt_disconnect | 0.225413 / mqtt_publish_failed | 0.197494 / mqtt_publish_failed | zero_sent=false仍实测0，不称已成功发送zero |
| console_generation | 0.102477 / surface_transport_unknown | 0.190806 / surface_transport_unknown | 旧bridge exit2，新instance，不自动恢复输入 |
| bridge_restart | 0.443305 / 被SIGKILL后实际0 | 0.442053 / 被SIGKILL后实际0 | consumer_stop=null不伪造cause；restart真实prepare/reconcile ended、replayed:false |
| lease_reply_loss | pre-entry未运动 | pre-entry未运动 | 单次POST201仅丢回复，所有51/48样本0，不重放，公开终态ended/released |
| lease_expiry | 2.083000 / lease_expired | 2.072962 / lease_expired | Worker遵守platform deadline；end_reason=worker_stopped/end_detail='lease expired'，不是server sweeper资格 |

八项新结论：

| 项 | 当前结论与依据 |
| --- | --- |
| 1 版本 | 固定manifest/source/contract1.2/SDK1.2.0/profile1.2/mapping均核对相符；root现复算M1.2 manifest B088864…8efe5/C868e54…b110。报告仍缺显式surface_plugins_revision；匹配manifest可推导6071354e454bf1c5584e4608aa4ecf022c58238a，不能冒称已直接记录 |
| 2 正常证据链 | P2四正常链已证明输入→lease/Worker command→真实Mock运动/0→status_task显示反馈；反馈journal事件sequence/time仍缺。P3仅3早期X启反馈，余13feedback=false，不把未启用反馈当已写入0拒绝证据 |
| 3 停车原因 | 两host单车8类齐备，含release/kill/expiry；operator最后renew→宿主hold_expired事件→实际0三时间仍缺宿主事件，consumer原因字符串不能替代。下述V-F01已作边界裁定 |
| 4 不重放 | 单车已满足当前范围：14份停稳后样本均0，未知丢回复不重放；4恢复audit无新lease/motion。peer恢复窗仍待强隔离材料 |
| 5 两宿主两车 | 单车16/16满足host故障覆盖，但全是独立A，strong_peer_status=not_run_resource_precondition。限定只读R3 B survivor是passed_readonly_availability_only，11样本/4HB/零写且B未运动，不是strong moving peer。D29-1已授权后续7case双owned临时车矩阵，尚未执行不签收 |
| 6 次数/周期 | **逐case stale_sequence_retries已齐：3早期X各1，其余13各0，总3**，从缺项删除。仍缺按错误码反馈拒绝数和统一逐case运行时长/反馈周期/命令周期汇总；feedback=false应明确not_enabled/attempts0，不伪造反馈成功。P2既有0拒绝/4stale属于另一正常样本，不能混算P3 |
| 7 清理 | 单车自有资源verified stop成立；仍缺其他容器运行前后name+ID/哈希对照。survivor严格GET/只订阅、无publish证明有限只读范围，不能推出全机器他人资源前后相同 |
| 8 范围 | 满足：Mock/synthetic operator、无实体/物理人审资格，未把单车/只读survivor当强peer或Task推进 |

### V-F01监督判断与U轮文档值

X最后renew mono129042.432800625、hold≈.999998667；kill129042.577971041→consumer stop129043.4809→actual read complete129043.695447583。B最后renew130759.258484291、hold≈.999997125；kill130759.332753750→consumer stop130760.3004→actual complete130760.555617666。两host约1.1–1.2s与**操作者意图租约hold≈1s**一致。300ms驱动watchdog/500ms平台deadman保护的是**桥→Worker**断流；桥仍持续发送时，它们不覆盖**操作者→桥**掉线。故这是消费侧意图租约参数与预期值的选择，**不是供应方缺陷，不改合同**；不再把这次kill没在300/500ms先停直接当供应方问题。仍请Pipe书面确认分层边界和操作者掉线目标。

若Pipe要求掉线后500ms内实际停稳，由其缩短hold（候选0.3–0.5s），按约hold/3续期，并给桥轮询/传输/Worker实际制动留端到端余量后实测，不能把hold=.5直接当500ms硬保证；不放宽安全TTL/断言。该建议进入U轮文档。P6 B首轮1.171905s平台授权检查后1s Native grant失效是同类时序预算参考；24g后另例keepalive间隔约1.084s、末次授权检查.883683s也fail-closed。不能追认独立写锁实验为历史1.17s唯一根因，也不能把约晚5s合盖日志直接作同因；不归因供应方。连续开盖接电仍未获本次授权。

### 当前真正仍缺

1. strong双车隔离：D29-1后由Pipe Root排期，至少两host各3故障+对调1次，共7case；单车/只读survivor不替代。
2. 显式surface_plugins_revision字段；M1.2为6071354…238a。
3. 反馈journal事件sequence/time；13个feedback=false case明确未启用，已有原始数据能导出则补，不虚构事件。
4. operator_kill的宿主input/hold_expired事件sequence/time，补完整三时间。
5. 逐case反馈拒绝按错误码、完整运行时长/反馈周期/命令周期汇总（stale重发已交3，不再列缺）。
6. 非本次自有容器前后name+ID/哈希对照。
7. Pipe对V-F01的书面边界解释和操作者掉线目标。

结论：**仍不签收V-1/P-3**（strong peer未跑及上述报告缺项），单车16/16已核对通过其限定资格，不再列为缺项。D29-2(a)未满足；(b)T1.3两host live88pass/197明确skip/0fail已满足；(c)Pipe先采用1.3后4单车抽样尚未交，未满足。P_REVIEW将来须同时有1.2正式签收和1.3抽样核对，之后也需用户当次tag/Release授权。新Pipe执行prompt将由监督按D29追加到其根ASTROCONTROLLER_PROMPT_CHAIN.md，不由本窗口执行资源或源码任务。


V2补充只读凭据/需求核对：16份公开case报告与166个对应.log/.jsonl按字段名和模式扫描，literal credential字段命中0、Bearer/secret日志模式命中0，只保存位置/布尔结果未打印值，未读私密state。需求记录未发现SC-R09及之后新条目，W仍未启动。结果记入v2-pipe-review.json；此扫描不是安全保证或对消费源码的测试执行。


## 2026-11-13 X2 只读复核：签收与发布暂停

用户要求执行 `prompts/X2-signoff-and-release.md`，本次授权范围已经读取；依其“复核发现不一致就停在发布之前”要求，未签收 V-1/P-3，未创建或推送标签，未创建 Release，未改附件/提交/标签目标，也未重跑测试。

- bundle SHA256：`7e0afdd5186b342ebf8657324f8597ca976ea892e358be7c7902f08e125b49e7`；references 234/234 逐文件复算通过，零缺失、零不一致。peer summary passed 7 例、consumer b1f4c25、image 4038；sample summary passed 4 例、consumer fe570fb，peer_prerequisite SHA 精确指向 peer summary。
- **与 X2 第2节事实1不一致**：7例 peer continuity 均 passed，但 samples.actual_rpm 均从 `5.952380952380952` 上升至约 `23.808–23.810`，不是“一直保持在5.95rpm”。例：`RobimPipe/build/d29-execution-20261113/peer-12-01/xtouch-A-operator_kill/attempt-01/report.json`，cross_vehicle.continuity.samples 首值5.952381、末值23.809284。不能把持续运行通过写成恒定转速。
- **与 X2 第2节事实3的约1ms描述不一致**：5例 operator_kill 的 host expiry time − host_hold_deadline 依次为1.519791 / 7.823958 / 1.128083 / 1.347375 / 5.816500ms；BCR peer例为7.823958ms、BCR 1.3例为5.816500ms。不同时间字段不得混用；本轮未据此认定安全门失败。
- 另：fetch 后 BCR origin/main 比目标多14个提交（prompt背景为13个），目标仍为其祖先；不更改冻结目标。三指定CI均 completed/success，目标锁一致，三个标签名本地/远端未使用，两个旧标签均为目标祖先。两可执行文件为arm64、ad-hoc/linker-signed、无TeamIdentifier；未声称Developer ID签名/公证。

证据：`build/x-release/bundle-verification.json`、`git-preflight.json`、`preflight-deviations.json`。这里只核对已有文件及远端状态，不执行模拟资源。下一步需先修正/裁定 X2 上述两条事实，再恢复其签收与发布流程；不把暂停写成完成，U草稿尚未起草。


X2 勘误 1 已更正两条描述，证据本身无误，继续签收与发布。

### 2026-11-13 勘误1后续复核：停车拆解范围仍需更正

勘误的两项原始数据已抽查：7例peer转速单调不减、持续非零，11–19样本；5例expiry相对host deadline的数值沿用上次精确计算。234引用及指定CI按勘误不重做。两冻结交付manifest/INDEX/全部47与25文件及SDK ZIP哈希均符合X2，source_dirty=false；文件名及JSON字段名扫描未命中存储凭据，未打印内容。

但X2第2节事实5的“hold到期后到实际0约0.23–0.25秒”不覆盖全部5例。按同一口径 `actual_fresh_zero.read_completed_monotonic − host_hold_expired[0].time`，依次为：

| 运行/宿主/单元 | 到期事件→实际零速观察完成（秒） |
| --- | --- |
| peer-12-01 / XTouch / A | 0.231203166 |
| peer-12-01 / BCR / A | 0.269166708 |
| peer-12-01 / XTouch / B | 0.256799292 |
| sample-13-01 / XTouch / A | 0.247533874 |
| sample-13-01 / BCR / A | 0.225388500 |

五例范围为0.225389–0.269167秒；两例1.3抽样范围为0.225389–0.247534秒。即使用read_started而不是read_completed，BCR peer例仍约0.268秒。这里沿用“宿主事件与观察端monotonic数值相容”的推断，不声称bundle证明同源。建议若指全部5例，写“约0.23–0.27秒”；若保留约0.23–0.25秒，应明确仅指1.3两例。此项是prompt描述差异，不判定原始证据或安全语义失败。

另查BCR目标提交的release.yml会在v*标签推送后自动测试/构建/发布；继续时须防止本次自动运行重建或上传授权附件之外的包（计划仅取消本次标签触发的那次run，尚未执行）。

依勘误最后一条“后面如果再遇到prompt描述与原始证据不一致，先停、记录、报告”，再次暂停于V-1签收写入及标签/Release之前。无新签收、无标签/Release/main推送、无重跑测试、无交付件内容改动；U草稿未起草。精确字段证据：`build/x-release/corrigendum-1-preflight.json`，交付复核：`build/x-release/delivery-preflight.json`。


X2 勘误 2 已按原始字段更正计时数字并调整差异处理规则，证据无误，继续。

## 2026-11-13 D29 / V-1 签收

依据用户当次D30授权、X2及勘误1/2，**V-1 / P-3带下列已明示例外签收**，D29-2(a)(b)(c)齐备。之前暂停是prompt描述性数字不准确，证据未变；以后描述性数字按原始字段计算并记录，身份/安全语义/附件/CI/凭据不一致仍须停下。

来源：`RobimPipe/build/acceptance-bundles/p3-d29-20261113T091042263441Z/{bundle.json,HANDOFF.md}`。bundle SHA256 `7e0afdd5186b342ebf8657324f8597ca976ea892e358be7c7902f08e125b49e7`，234个引用全部复算，零缺失/零不一致，既有复核不重跑。peer summary SHA256 `1b47be919588cab4a45783b0fbd03d9cc2a9d1a519bb5c3942e3d71b91e5acb2`，passed 7例，consumer `b1f4c251d1817f943e9a58b478be4f1dc560c043`，镜像 `sha256:4038037c717b1bf8c99dd490adc65031b145328c5dced58348587aa85f152881`；sample summary SHA256 `6e8479d4752c330d5ed447baa9a1dfd0cbda20f2c3760bd1ae9568be4fd74e22`，passed 4例，consumer `fe570fbbc63eaa3d4b51ec59a7b92f536bbbc439`，peer_prerequisite精确指向peer summary。

1. **1.2双车隔离7/7通过。** peer在整个故障/恢复观察窗持续非零，7例actual_rpm由5.952381单调不减升至约23.81，11–19个样本、无下降，符合持续运动不受故障车影响的判据；不是恒定转速。lease POST计数前后不变；逐例最大采样间隔0.176692–0.203334秒，低于0.75秒上限；心跳3–4个，两车清理均确认，非自有容器前后不变，所记录运行窗无睡眠事件，反馈拒绝0。
2. **1.3抽样4/4通过。** 两宿主各release/operator_kill，共4个独立单车抽样；实际停稳、不重放、自有清理成立。manifest为BCR `bc8a3807b88f387906cac5c53410145c742e6cc21fe01bcb1959a3a9dafaef6f` / XTouch `ef9b86fb5659edc6b21da23ce15dfcf723d6ebf89a832a663a6d0ebb8965b044`，shared `c6b3083de6e96a8315aee58c7bf18d97003aa21a`，consumer fe570fb。抽样不宣称1.3完整故障矩阵。
3. **掉线三时间。** 5例顺序均为最后成功续期→宿主hold_expired→观察到Mock实际0。按宿主事件time减host_hold_deadline，晚1.128083–7.823958ms，低于合同到期处理上限0.5秒。宿主事件时间与观察端monotonic数值相容，推断同一时钟域；bundle没有声称同源。
4. **独立输入序号实证。** 1.2的7例每例stale_sequence重发1次，1.3的4例stale_sequence与stale_input_sequence均0，成为Q轮独立input CAS在真实Worker/MQTT/Mock链路的首次实证。
5. **500ms仅为观察目标，不参与case通过判定。** 按原始字段计算，signal_to_observed_zero_s为0.495916–0.543590秒，5例1例≤0.5秒；case.stop_latency_s是不同的保守上界，为0.504942–0.562363秒。kill−末次续期0.014171–0.052745秒；expiry→观察到零速0.225389–0.269167秒。不得混用两种停车字段。

| case | kill−续期(s) | expiry−host deadline(ms) | expiry→0(s) | kill→0(s) | stop_latency_s(s) |
| --- | --- | --- | --- | --- | --- |
| 1.2 peer / xtouch / A | 0.028992 | 1.519791 | 0.231203 | 0.503491 | 0.514168 |
| 1.2 peer / bcr / A | 0.032477 | 7.823958 | 0.269167 | 0.543448 | 0.562363 |
| 1.2 peer / xtouch / B | 0.014171 | 1.128083 | 0.256799 | 0.543590 | 0.552173 |
| 1.3 / xtouch / A | 0.052745 | 1.347375 | 0.247534 | 0.495916 | 0.504942 |
| 1.3 / bcr / A | 0.020711 | 5.816500 | 0.225388 | 0.510159 | 0.519758 |

上述数字按原始字段计算，精确字段路径保留在 `build/x-release/corrigendum-1-preflight.json` 与 `preflight-deviations.json`。U文档推荐的停车链路余量改为约0.23–0.27秒；候选hold约0.2秒、续期约hold/3，需要消费侧实测预算，不能声称已证明稳定500ms。

### 签收例外（用户选择带例外签收，不要求重跑）

- 旧单车中有 4 类故障只有旧数据：hold_bound、lease_reply_loss、console_generation、lease_expiry，两宿主共 8 例。这 8 例缺非自有容器前后对照和逐例计数/周期汇总，安全语义（实际停稳、不重放、自有清理）是齐的。
- 另有 3 例早期反馈事件序号缺失，2 例旧 operator_kill 缺宿主到期事件。
- 以上都已标为 `not_recorded`，没有倒填。用户已选择带例外签收，不要求重跑。

V-F01书面边界答复：`robimweld_pipe/drivers/bcr_provider/docs/operator-loss-policy.md`，SHA256 `e2c9acebcda444410fd53323e979ff1d1c53fc6f46117165b5844377fdcc4b11`（bundle references已核）。操作者→桥由意图hold保护，桥→Worker由watchdog/deadman保护；桥仍发送时，后者不替代操作者意图租约。R5-11、V-F01关闭；这是软件Mock资格，无实体控制器/设备验收或人工GUI资格。供应方本轮未启动服务/容器、未改Pipe子仓/固定版本、未重跑测试。


### X2发布完成

D30三个指定标签/Release已完成，附件下载哈希全匹配；完整URL/资产哈希见SURFACE_SIMULATION_DELIVERY.md最新“正式发布”。两次暂停记录保留，勘误1/2已更正描述；本次不重跑测试。U仅起草，未执行。

## Pipe I 轮（真机首次 bring-up 准备）终审（2026-11-16）

只读核对，未跑测试、未连设备。依据：Pipe `handoff/I.md`、根 `FIELD_DEPLOY_GUIDE.md`（SHA `7cfca73e…`）、`build/i/entry/field-bundle-001/` 与 `robimpipe-field-ubuntu2404-amd64.tar.gz`、`configs/field_runtime.py`（SHA `7a397d1b…`）、`handoff/FANUC_GATEWAY_INTERFACE.md`、五仓 `git status`/分支。

**裁定：接受为“软件部署准备完成”，不构成任何真机运动或工艺资格。**

核对一致的：
- 五仓工作树干净，本地 HEAD 与 GitHub 远端一致（flashroll `4353103`、flash-page `f8289c3`、flash-worker `6e141b6`、Pipe `f8462ba`、UI `1e2770f`）。GitLab（各仓 `origin`）未推，Pipe 落后 11 个提交；这些提交在 GitHub 上没有任何 CI 记录。
- 压缩包内操作单、`SHA256SUMS` 与磁盘上的定版逐字节相同；包内无真实配置，只有各仓已跟踪的示例与开发用 `.env`。
- `field_runtime.py` 启动 Worker 前强制清空全部设备地址并关闭相机、雷达，环境被改动即拒绝启动；底盘 Worker 不登记不启动。平台与真实设备在本轮路径上没有任何连接。
- 状态面板候选只在两个未推送的本地分支，主线与 G 相同。

问题与遗留：
1. 操作单 3.0 与压缩包不一致：操作单要求把交付目录 `field-bundle-001` 复制到新建的 `$HOME/robimpipe-field`（已存在则停），压缩包解开的顶层目录就叫 `robimpipe-field`，包内 README 则直接进入该目录。在 `$HOME` 下解包会让操作单第一个命令块失败。操作单全文没有出现压缩包文件名。
2. PAD 的设备绑定只接受 simulation 来源，PAD 明天不能遥控真车、不能显示真实图像或点云。这是既有合同的门，本轮按要求未放开；是否开放真实来源合同需用户决定并另起一轮。
3. Fanuc HTTP 网关不在五仓，手里只有 Windows 参考包，且其请求形状、枚举与现客户端有 5 处差异；明天 4.3 节能否执行取决于现场是否有人提供在运行的网关。
4. Livox 二进制要求 GLIBC 2.38，Ubuntu 22.04 不能作为备选（纠正了初稿的备选建议）。
5. 操作单 887 行、约 86 KB，证据式行文，现场照着执行负担大；内容本身未发现与代码矛盾之处。
6. `configs/` 仍未入库，`field_runtime.py` 只存在于本地与部署包；`configs` 旧测试 7 项因面板候选被隔离而失败，与部署入口无交集。
7. Pipe 根 `ASTROCONTROLLER_TODO.md` 在 16:50 的改动来自本工作区的开发窗口（规则允许写该文件），不是异常。

## Pipe J 收尾 + K 轮终审（2026-11-17）

只读 `handoff/{J,K,K-DEMO,J-safety-review}.md`、`build/k/DECISIONS.md`、J4 `classification.json`、物理控制拒绝代码（`device_config.py`、`policy.py`），另核五仓状态与 GitHub 远端；未跑测试。

**裁定：接受。** J 收为“只读显示 + 虚拟 CAN 受限遥控”，K1/K2/K3/K5/K6/K7 完成，K4 按任务书允许的止损只交离线工具。真实底盘遥控在本发行关闭，没有绕过口。

核对结果：
1. 五仓工作树干净，本地 HEAD 与 GitHub 完全一致（flashroll/flash-page 为 master，其余 main）。`git status` 显示的 ahead 是相对 GitLab `origin`，按规则未推 GitLab，不是遗漏。
2. 关闭真实遥控的原因是证据覆盖不足，不是产品失败。J4 共 200 次尝试，89 次未形成有效观测：72 次浏览器准备失败、16 次无基线、1 次 CDP 超时。另有 1 次测量丢失被剔除，可用观测 110 次。松开使能、浏览器崩溃、CAN 发送错误三类的有效观测为 0。110 次中最大值：PAD 断网 195 ms，反馈停止 298 ms（接近 300 ms 设计值）。没有超出设计时限的记录。
3. 物理控制的拒绝落在四处：配置、Worker 启动前、能力广告、租约登记。`confirmed_field` 也不能打开，没有 override。
4. Pipe 最终 3576/0/7 是“dd6006f 原全量 + field 组在 ca6e377 重跑替换”拼出来的数，报告已如实说明。下一轮要求在最终 HEAD 上完整跑一次。
5. 五仓 GitHub 上没有 CI，报告未声称 CI 通过。
6. 演示需要两个触点同时按住，Mac 单鼠标做不到。用户自行验收不方便，下一轮补一条自动验收命令和局域网平板入口。
7. 根下现场文档有六份（I/J/K 各版），现行版不明显，下一轮收成两份。
8. K.md 行文代号密集，用户难读，下一轮要求开头用平常话写。

后续：`prompts/PIPE-L-MAIN.md`。内容是只修测试壳、完整重跑 J4；经授权准备真实遥控的五条件重开门（无现场资料时开不了）；现场资料接收；一条命令验收；文档收敛。

## Pipe L 轮提前收尾（2026-11-17 14:10）

用户决定在正式故障矩阵之前收尾，开始现场硬件调试。

- 已完成：
  - 十类预跑，每类 3 次有效，都在事先定的时限内，不算正式资格；
  - L-3 条件门、L-4 资料接收、L-5 `accept` 已提交；
  - robimweld_pipe `131ba00` 真正完整全量 3692/0/7，ui `cb7dc62` 为 578/0/1。
- 未完成：正式矩阵、独审数据签收、外置回执、L 包封装、`accept` 实跑。条件 a 不成立，所以真车保持关闭。
- 推送：按用户当次要求，robimweld_pipe `ca6e377..131ba00` 和 ui `f5e0223..cb7dc62` 已快进推送到 GitLab。五仓本地、GitHub、GitLab 一致。
- 现场文档：四份现场文档补了现状说明。`FIELD_HARDWARE_TEST.md` 5.1 节去掉了会关闭交互终端的 `exit`，16 个 shell 块 `bash -n` 全过。RobimPipe 根仓库提交 `d7eae19`。
- 后续：`prompts/PIPE-L-CLOSE.md`，内容是停下、清理自有环境、如实重写 L.md、未完成项进 TODO。

## Pipe L 轮收尾核对（2026-11-17 15:00）

接受。RobimPipe 根仓库提交 `017c0f7` 只改了 `handoff/L.md` 和 `TODO.md`。

- L.md 前十行用的是平常话，未完成项与事实相符：正式矩阵、数据签收、回执、封包、`accept` 都未做，真车关闭。
- TODO 新增七项，包括 32 个匿名卷归属待核，不 prune。
- 五个产品仓的 HEAD 在本地、GitHub、GitLab 三处一致，工作区干净。

L 轮结束。下一轮从 Pipe 根 TODO 的“L 轮收尾与后续”接续。
