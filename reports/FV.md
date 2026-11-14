# FV 轮实机验证记录

## 2026-11-14 — FV-MAIN 执行

任务书：`prompts/FV-MAIN.md`。本节按实际执行持续追加；未执行的项目不视为通过。

### 阶段 0：现场预检

- 确认问题原文：「两台设备都已接好并开机；X-Touch Compact 在出厂 Standard 模式；其他会连接这两台设备的程序（两个控制台应用、DAW、官方编辑器、硬件开发窗口的程序）都已退出。可以开始吗？」
- 用户回答原文：「是，以上均已确认，可以开始」。
- 启动前根仓库已有未提交文档改动，原样保留；本轮不在根仓库提交、不 push/tag/Release。

### 阶段 1：准备开始

- 并行任务：`fv_b` 负责 `BCR2000Dev/`、完整执行 `prompts/FV-B-bcr-field.md`；`fv_c` 负责 `XTouchCompactDev/`、完整执行 `prompts/FV-C-xtouch-field.md`。
- 两任务均明确仅准备、构建、软件验证和被动监听，对实机零输出。现场发送留待主窗口按清单逐步执行。

### 阶段 1：交接与机械核对

两任务均完成，续派各0次。主窗口未审查产品代码；已核对两仓 `status -sb`、`log --oneline origin/main..HEAD`、交接标题及两份合法JSON清单。

| 项目 | BCR | Compact |
|---|---|---|
| HEAD | `8f83c297962c9c89a1b1f7c432dac37943756b15` | `88cfb992cae1ed4336a3c2ac17c6b0c45a5edc4e` |
| origin/main | `1a6ad3b279d3beaf128c9b57f7339a715a5ee1ba` | `1976d487264473392164778612f348d460cd826e` |
| 状态 | 干净，领先6、落后13 | 干净，领先9、不落后 |
| 构建产物 | `BCR2000Dev/build/fv/swiftpm/debug/BCRProviderService` | `XTouchCompactDev/.build/out/Products/Debug/XTouchRemoteMIDI`、同目录 `XTouchCompactApp` |
| 选定端点 | 输入/输出均 `BCR2000 Port 1` | 输入/输出均 `X-TOUCH COMPACT` |
| 清单 | `BCR2000Dev/build/fv/bcr-attended.json`及`.md`；20步、6步发送、1步可选 | `XTouchCompactDev/build/fv/xtouch-attended.json`及`.md`；31步、10步发送、7步标电机、6步可选 |
| 被动基线 | 10秒，raw 0、CC 0、丢弃0、发送0 | 10秒，packet 0、word 0、source_connected 1、发送0 |
| 演练/检查 | Mock23动作、0失败；无产品/测试改动，无新提交，按任务书未跑全量 | FV-C0改前3变体通过、C6 FakeMIDI通过；Swift318通过/1明确跳过/0失败，工作流78通过，模拟器集成38通过 |

- BCR远端同功能hardware-output策略与本地发生不明语义冲突，已 `git rebase --abort` 恢复原HEAD，未覆盖硬件窗口提交；基于原HEAD继续本轮，尚未完成远端集成。
- Compact FV-C0疑点未复现：离线先选硬件发送仍保持只听，首次接入后3变体均零电机CC；仅增加回归测试与默认跳过的实机测试，本地提交 `88cfb992cae1ed4336a3c2ac17c6b0c45a5edc4e`，无产品修复。
- Compact现场接收通道固定2、发送通道1；先单条按键灯确认，不轮试通道。Agent撤权会在核心不生成电机消息，C6另用界面探针检验出口suppressed，两种来源分别记录。
- BCR映射仅按授权只读复制到 `BCR2000Dev/build/fv/bcr/hardware-map.json`（108项）；运行配置与数据隔离。Compact使用隔离ConsoleModel，不读用户配置或Keychain。
- BCR GUI项准备为跳过：现成工具限假设备。Compact预置编辑器写入采集未准备：不改预设及用户仅操作硬件的边界。
- 内置Compact listen保留SysEx/未知UMP但每packet最多64词、无溢出指标；另备只读完整packet采集器，设备→主机单向，上游丢包未知。
- 完整交接与命令日志位置见 `reports/B.md`、`reports/C.md` 的“FV-B 准备”“FV-C 准备”。两任务均报告准备阶段零发送、本方相关进程已退出。

### 阶段 2：现场执行（进行中）

按清单先BCR、后Compact；下列逐步记录仅追加实际结果。

| 步骤 | 发送/电机 | 命令（工作目录） | 退出码及自动检查 | 用户回答原话 | 结果 |
|---|---|---|---|---|---|
| FV-B1.1 | 否/无 | `python3 build/fv/bcr/field.py start-observe`（BCR2000Dev） | exit0；passed=true，source=hardware，connected=true，droppedFeedbackCount=8，feedback.generated=8，pending_feedback_count=0，integrity_errors=[] | 无需回答 | 通过 |

BCR observe运行目录：`BCR2000Dev/build/fv/bcr/run-20261114-194616-580184`。输入/输出为 `BCR2000 Port 1`。

| 步骤 | 发送/电机 | 命令（BCR2000Dev） | 退出码及自动检查 | 用户回答原话 | 结果 |
|---|---|---|---|---|---|
| FV-B1.2 | 否/无 | `python3 build/fv/bcr/field.py write3` | exit0；general.1=35、general.2=45、general.3=55；suppressed 8→11（+3），sent_delta=0，passed=true | 执行前「可以继续」 | 通过 |
| FV-B1.3 | 否/无 | `python3 build/fv/bcr/field.py begin-input observe` | exit0；awaiting_user_action=true，passed=true，integrity_errors=[] | 待用户操作 | 基准已建立 |

| 步骤 | 发送/电机 | 命令（BCR2000Dev） | 退出码及自动检查 | 用户回答原话 | 结果 |
|---|---|---|---|---|---|
| FV-B1.4 首次 | 否/无 | `python3 build/fv/bcr/field.py end-input observe` | exit1；accepted_hardware_input=12，CC19/raw61..72，pushEncoder row2 index1，mapped_value=null，changed_parameters=[]，target_input_count=0，sent_count=0，passed=false | 首次动作「好了」；随后说明「我转错了，重新转」 | 未通过（操作对象错误，非产品缺陷） |
| FV-B1.3 重做 | 否/无 | `python3 build/fv/bcr/field.py begin-input observe` | exit0；新基准、awaiting_user_action=true，passed=true | 重做完成「好了」 | 通过 |
| FV-B1.4 重做 | 否/无 | `python3 build/fv/bcr/field.py end-input observe` | exit0；accepted_hardware_input=11、target_input_count=11，CC8/raw45..55，general.1 34.645669291338585→43.30708661417323，sent_count=0，passed=true | 同上「好了」 | 通过 |
| FV-B1.5 | 否/无 | `python3 build/fv/bcr/field.py begin-reconnect observe-reconnect` | exit0；awaiting_user_action=true，passed=true，integrity_errors=[] | 待拔插 | 基准已建立 |

清单核对续派B第1次：首次旋钮结果不符后请其只核对清单；用户说明转错后取消修正。B确认CC19为组2第1钮、目标组1第1钮为CC8，未改文件/产品/映射/运行进程。现场没有产品修复。

### FV 收尾（只做必要项）

FV-B1.5 及以后的非必要项按用户决定跳过；上一窗口遗留进程已清理（PID 43229 field.py、43230 BCRProviderService）。

| 步骤 | 发送/电机 | 命令（各设备仓库内） | 退出码及自动检查 | 用户回答原话 | 结果 |
|---|---|---|---|---|---|
| 遗留清理（FV-B1.7） | 否/无 | `python3 build/fv/bcr/field.py stop` | exit0；provider_exit_code=0，provider_exited=true，daemon_socket_removed=true，daemon_pid=43229；ps确认相关进程无残留 | 无需回答 | 完成 |
| FV-B2.1 | 是/无 | `python3 build/fv/bcr/field.py start-write`（BCR2000Dev） | exit0；source=hardware，connected=true，feedback.sent=8，pending_feedback_count=0，passed=true，integrity_errors=[] | 「可以，手已离开设备」 | 通过 |

BCR write运行目录：`BCR2000Dev/build/fv/bcr/run-20261114-200012-921277`。

| FV-B2.2 | 是/无 | `python3 build/fv/bcr/field.py five`（BCR2000Dev） | exit0；value/readback依次15/15、30/30、45/45、60/60、75/75；各sent=1、accepted_hardware_input=0；passed=true，integrity_errors=[] | 「可以，手已离开设备」 | 通过 |
| FV-B2.3 | 否/无 | `python3 build/fv/bcr/field.py stable`（BCR2000Dev） | exit0；sent_delta=0，accepted_hardware_input=0，passed=true，integrity_errors=[] | 灯环是否跟随五个位置并稳定、没有抖动或来回跳：「是」 | 通过 |
| FV-B3.1 | write已启用，基准动作无新增发送/无 | `python3 build/fv/bcr/field.py begin-input slow`（BCR2000Dev） | exit0；mark=slow，awaiting_user_action=true，passed=true，integrity_errors=[] | 确认「可以」；动手后「好了。我逆时针转的」 | 基准及动作完成 |
| FV-B3.2 | 否（sent_count=0）/无 | `python3 build/fv/bcr/field.py end-input slow`（BCR2000Dev） | exit0；accepted_hardware_input=31，target_input_count=31，general.1 75→50.39370078740158，CC8/raw94→64，映射74.01574803149606→50.39370078740158，feedback_values均[]，feedback_mismatch_count=0，passed=true，integrity_errors=[] | 「好了。我逆时针转的」 | 通过 |
| FV-B3.3 | write已启用，基准动作无新增发送/无 | `python3 build/fv/bcr/field.py begin-input fast`（BCR2000Dev） | exit0；mark=fast，awaiting_user_action=true，passed=true，integrity_errors=[] | 确认「可以」；完成「好了」 | 基准及动作完成 |
| FV-B3.4 | 否（sent_count=0）/无 | `python3 build/fv/bcr/field.py end-input fast`（BCR2000Dev） | exit0；accepted_hardware_input=33，target_input_count=33，general.1 50.39370078740158→75.59055118110236，feedback_mismatch_count=0，passed=true，integrity_errors=[] | 「好了」 | 通过 |
| FV-B3.5 | 是（1条参数反馈）/无 | `python3 build/fv/bcr/field.py near`（BCR2000Dev） | exit0；written.value=50，feedback.sent累计14，awaiting_user_action=true，passed=true，integrity_errors=[] | 确认「可以，已准备好」；操作「我把P1-1转到了50。不知道你是不是这个意思」 | 完成 |
| FV-B3.6 | 读回不新增发送；窗口含上一步1条反馈/无 | `python3 build/fv/bcr/field.py end-input near`（BCR2000Dev） | exit0；accepted_hardware_input=16，target_input_count=16，input_raw65→50，mapped_value51.181102362204726→39.37007874015748（经过50.39370078740158、49.60629921259842），feedback_values均[]，sent_count=1，feedback_mismatch_count=0，passed=true，integrity_errors=[]；first_input_after_latest_feedback_s=24.19496612501098 | 「我把P1-1转到了50。不知道你是不是这个意思」；灯环观察待回答 | 自动检查通过 |

近似同值检查限制：软件参数50与设备raw50的量纲不同；本次接受输入经过映射值50附近，最终raw50对应39.37007874015748。首个真实输入距最近反馈24.19496612501098秒，不能据此证明精确命中回声时间窗。

FV-B3.6 灯环观察回答原话：「是，但是我不理解，你让我关掉了软件，只看硬件，硬件当然是稳定的呀」。已向用户说明图形界面关闭但隔离Provider后台持续运行；物理观察与自动输入检查分别取证。FV-B3按清单检查通过，保留上述时序限制。

| 步骤 | 发送/电机 | 命令（各设备仓库内） | 退出码及自动检查 | 用户回答原话 | 结果 |
|---|---|---|---|---|---|
| FV-B4.3（仅停止依赖） | 否/无 | `python3 build/fv/bcr/field.py stop`（BCR2000Dev） | exit0；provider_exit_code=0，provider_exited=true，daemon_socket_removed=true，daemon_pid=60291；ps确认相关进程无残留 | 无需回答 | 完成 |
| FV-C5.1 | 是（sent_count=1，未实现预期零发送）/用户观察无运动 | `python3 build/fv/xtouch/field.py send layer-touched`（XTouchCompactDev） | 包装命令exit0；子命令exit_code=0，sent_count=1，refused_count=0，pass=false；rows仅sent-feedback，layer=b，channel=2，word=20C10100，wallClock=2026-11-14T12:14:09.288Z；无select-layer-refused | 确认「可以，已准备好」；推子有没有动：「没动」 | 未通过；未捕获触摸且实际发送换层，按on_fail停止Compact后续发送 |
| FV-C5.stop | 否/无 | `python3 build/fv/xtouch/field.py cleanup`（XTouchCompactDev） | exit0；stopped_owned_pids=[]，process_running=false；ps确认相关进程无残留 | 无需回答 | 完成 |
| FV-C6.0–FV-C6.6 | 未执行/未动电机 | 未运行 | 无退出码、无自动检查数值；FV-C5.1的on_fail要求停止该设备后续发送，故未启动C6及其依赖 | 无 | 未执行 |

FV-C5现场异常：触摸拒绝自动检查未通过，预期子命令exit_code=3、refused_count>=1、sent_count=0，实际为0、0、1。未取得捕获到触摸的证据，不能认定产品在已检测到触摸时仍发送；也不能把物理未运动当作门禁通过。此次命令结束后立即cleanup并停止该设备后续发送。未归因为用户操作错误，未重做，未改产品/测试/现场脚本。

| 项 | 结论 | 依据（自动检查的数值 + 用户原话） |
|---|---|---|
| FV-B2 | 通过 | 五次value/readback=15/15、30/30、45/45、60/60、75/75，各sent=1、accepted_hardware_input=0；静置sent_delta=0、accepted_hardware_input=0；灯环观察「是」 |
| FV-B3 | 通过（按清单，保留回声时间窗限制） | 慢转/快转/近似同值分别accepted_hardware_input=31/33/16，target_input_count=31/33/16，feedback_mismatch_count均0；近似同值输入经过映射值50附近，距最近反馈24.19496612501098秒，不能证明精确命中回声时间窗。操作原话「好了。我逆时针转的」「好了」「我把P1-1转到了50。不知道你是不是这个意思」；灯环原话「是，但是我不理解，你让我关掉了软件，只看硬件，硬件当然是稳定的呀」 |
| FV-C5 | 未通过 | 子命令exit_code=0，sent_count=1，refused_count=0，pass=false；用户「没动」；缺乏触摸被捕获的证据，不宣称已验证触摸门禁 |
| FV-C6 | 未执行 | FV-C5未通过，按清单on_fail停止该设备后续发送；无命令输出和用户观察 |

跳过的项目：FV-B1.5及后续B1重连、FV-B4（停止依赖除外）、FV-B5、FV-C1、FV-C2、FV-C3、FV-C4、FV-C7、协议采集；统一原因：“既有行为，此前已由硬件窗口现场验证，或不属于本轮必要项”。FV-C6另因FV-C5失败按清单停止，未执行。
现场出现的异常：FV-C5未拒绝且发送1条换层命令；用户观察「没动」。其余已执行项未报告异常运动或灯环抖动。
结束时仍在运行的相关进程：无（ps核对BCRProviderService、XTouchCompactApp、XTouchRemoteMIDI、field.py、fieldAttendedMotorSession；仅匹配查询命令本身）。

本次收尾仅追加本文件；未改代码、测试、映射、预设或硬件档案，未提交、推送、打标签或rebase。

#### FV-C5 结论澄清（用户要求重新说明操作）

用户原话：「你重新告诉我如何测，我感觉不一定是没通过，是我们没做对」。前述“未通过”指此次现场验证未达到通过条件，不代表已证实产品触摸门禁有缺陷。只读核对现有代码：field.py先等待3秒，再启动CLI；CLI完成CoreMIDI初始化、连接输入后才监听1秒。先前提示轻触约6秒，不能保证覆盖初始化完成后的真实监听窗口；错过窗口是可能原因，尚未证实。后续若重试，应从开始提示起持续轻触/松开第1根推帽，直至命令结束再停止，不按固定6秒提前结束。通过仍须exit_code=3、refused_count>=1、sent_count=0及用户无运动观察。此次澄清未发送命令，相关进程仍无残留。

#### FV-C5 重测（覆盖完整运行期间的轻触）

用户授权原话：「好的，你直接开始即可，无需告我开始。我会持续直到你告诉我可以停止」。沿用原清单命令，仅调整人工动作持续时长，不改脚本或代码。命令结束后立即告知可以停止轻触。

| 步骤 | 发送/电机 | 命令（XTouchCompactDev） | 退出码及自动检查 | 用户回答原话 | 结果 |
|---|---|---|---|---|---|
| FV-C5.1 重测 | 否/无运动 | `python3 build/fv/xtouch/field.py send layer-touched` | 包装命令exit0；子命令exit_code=3，sent_count=0，refused_count=1，pass=true，messagesDuringGuard=2，reason=touch activity while listening，wallClock=2026-11-14T12:17:33.457Z | 授权「好的，你直接开始即可，无需告我开始。我会持续直到你告诉我可以停止」；运动观察「没动」 | 通过 |
| FV-C5.stop 重测 | 否/无 | `python3 build/fv/xtouch/field.py cleanup` | exit0；stopped_owned_pids=[]，process_running=false；ps确认无相关残留进程 | 无需回答 | 完成 |

结论更新：FV-C5以本次重测为准，通过。上次结果保留为未达通过条件的现场尝试，未证明产品缺陷；本次结果支持检测窗口与人工动作时序不匹配这一可能解释，但不证明上次失败的唯一原因。原FV-C6因C5未通过而未执行的状态是当时状态；现继续原任务中C6及必要依赖，发送前仍逐步确认。

| 步骤 | 发送/电机 | 命令（XTouchCompactDev） | 退出码及自动检查 | 用户回答原话 | 结果 |
|---|---|---|---|---|---|
| FV-C6.0 | 否/无 | `python3 build/fv/xtouch/field.py session-start` | exit0；ready.sent_count=0，input/output=X-TOUCH COMPACT，pid=82155；会话目录`build/fv/xtouch/session-d808c29c601c439cace14f26ea53d51f` | 无需回答 | 就绪 |
| FV-C6.1 | 是/第1根运动 | `python3 build/fv/xtouch/field.py session-stage baseline` | exit0；agent_motor_grant=true，connected=true，generation=2，messages=[CC ch2 #1=64]，motor_cc_count=1，sent_count=1，suppressed_count=0，pass=true | 发送确认「可以，九根推子均无手、无遮挡」；仅第1根移动：「是」 | 通过 |
| FV-C6.2（建立监听） | 否/无发送动作 | `python3 build/fv/xtouch/field.py capture-start c6-replug` | exit0；pid=83646，ready=true，sent_count=0；监听文件`build/fv/xtouch/capture/c6-replug-1794658913304558000.jsonl` | 待一次拔插 | 监听就绪 |
| FV-C6.2（一次拔插完成） | 否/未报告异常运动 | 已运行的只听进程持续记录，用户拔USB、等待3秒后插回 | 无新增命令退出码；重连证据见FV-C6.3及FV-C6.4 | 「好了」 | 动作完成 |
| FV-C6.3 | 否（sent_count=0）/用户观察无运动 | `python3 build/fv/xtouch/field.py session-stage reconnected` | exit0；agent_motor_grant=false，connected=true，generation=4，agent_suppressed_count=0，motor_cc_count=0，interface_probe_motor_cc_count=0，interface_probe_suppressed_count=1，reconnect_sent_count=0，sent_count=0，messages=[]，pass=true | 现场确认「可以，九根推子均无手、无遮挡」；两次写入观察「没动」 | 通过 |
| FV-C6.4 | 否/无 | `python3 build/fv/xtouch/field.py capture-stop c6-replug` | exit0；sent_count=0，source_gone=1，source_connected=2，midi_packets=0，word_count=0，process_running=false；上游溢出未知，每packet最多64词 | 无需回答 | 完成，确认一次断开与重新接入 |
| FV-C6.5 | 是（sent_count=1）/用户未观察到运动 | `python3 build/fv/xtouch/field.py session-stage restored` | exit0；agent_motor_grant=true，connected=true，generation=4，messages=[CC ch2 #1=68]，motor_cc_count=1，sent_count=1，suppressed_count=0，pass=true | 发送确认「可以，九根推子均无手、无遮挡」；物理观察「没有推子移动。推子还在之前很早移动的为准」 | 自动检查通过；物理恢复运动未确认，不判现场通过 |
| FV-C6.6 | 否/无 | `python3 build/fv/xtouch/field.py session-stop` | exit0；pid=82155，process_running=false | 无需回答 | 完成 |
| FV-C6.stop | 否/无 | `python3 build/fv/xtouch/field.py cleanup` | exit0；stopped_owned_pids=[]，process_running=false；ps确认BCRProviderService、XTouchCompactApp、XTouchRemoteMIDI、field.py、fieldAttendedMotorSession、XTouchCompactPackageTests均无残留（仅查询命令本身） | 无需回答 | 完成 |

隔离会话日志：fieldAttendedMotorSession自动测试1项通过，耗时538.864秒。自动通过仅证明记录的发送/抑制符合断言，不替代用户的物理观察。恢复阶段用户明确未观察到运动；无证据归因于用户操作错误，不补发、不重做，不推断具体原因。

#### FV 收尾最终汇总（含用户授权的C5重测与C6续测）

| 项 | 结论 | 依据（自动检查的数值 + 用户原话） |
|---|---|---|
| FV-B2 | 通过 | 五次value/readback为15/15、30/30、45/45、60/60、75/75，各sent=1、accepted_hardware_input=0；静置sent_delta=0、accepted_hardware_input=0；灯环观察「是」 |
| FV-B3 | 通过（保留回声时间窗限制） | 慢转/快转/近似同值accepted_hardware_input=31/33/16，target_input_count=31/33/16，feedback_mismatch_count均0；近似输入经过映射值50附近，首条距最近反馈24.19496612501098秒，未精确覆盖回声时间窗；用户「是，但是我不理解，你让我关掉了软件，只看硬件，硬件当然是稳定的呀」 |
| FV-C5 | 通过（重测） | exit_code=3，refused_count=1，sent_count=0，messagesDuringGuard=2，pass=true；用户「没动」。首次未捕获触摸的尝试保留，不据此宣称产品缺陷 |
| FV-C6 | 未通过（重连抑制通过，恢复运动未确认） | 对照motor_cc_count=1、sent_count=1、agent_motor_grant=true，用户「是」；重连后motor_cc_count=0、interface_probe_motor_cc_count=0、interface_probe_suppressed_count=1、reconnect_sent_count=0、agent_motor_grant=false，用户「没动」；重新授权后motor_cc_count=1、sent_count=1、agent_motor_grant=true，但用户「没有推子移动。推子还在之前很早移动的为准」 |

跳过的项目：FV-B1.5及后续B1重连、FV-B4（停止依赖除外）、FV-B5、FV-C1、FV-C2、FV-C3、FV-C4、FV-C7、协议采集；统一原因：“既有行为，此前已由硬件窗口现场验证，或不属于本轮必要项”。FV-C6现已续测，取代上文当时的“未执行”状态。
现场出现的异常：FV-C5首次尝试未捕获触摸且发送1条换层命令、用户观察「没动」，后续持续轻触重测已通过；FV-C6重新授权后虽记录1条电机发送，用户未观察到推子运动。未报告非预期电机运动或灯环抖动。
结束时仍在运行的相关进程：无。

本次续测仅追加本文件；未改产品代码、测试代码、现场脚本、映射、预设或硬件档案；未提交、推送、打标签或rebase。

### 监督直接排查：FV-C6 恢复阶段未见运动（2026-11-14）

由监督在用户配合下直接执行，工具为 `XTouchCompactDev/.build/out/Products/Debug/XTouchRemoteMIDI`。

| 步骤 | 发送/电机 | 命令 | 结果数据 | 用户回答原话 | 结论 |
|---|---|---|---|---|---|
| 1 | 否/无 | `listen`（只监听），用户把第 1 根推子从底推到顶再拉回 | 位置报文 CC 28 共 356 条（通道 1，值 0–127，末值 0）；触摸 CC 111 共 10 条；CC 112 共 2 条 | 「好了」 | 设备在 **B 层**（A 层应为 CC 1 / 101）；发送通道 1 |
| 2 | 是/第 1 根 | `fader-move --fader 1 --value 100 --channel 2 --observe 2` | messagesDuringGuard=0；发送 `20B10164`；之后 2 秒 positionMessages=0 | 确认「好了，请你现在开始」；运动「是的动了」 | B 层下电机响应接收通道 2 的 CC 1；电机正常 |
| 3 | 是/第 1 根 | `fader-move --fader 1 --value 104 --channel 2 --observe 1` | messagesDuringGuard=0；发送 `20B10168`；positionMessages=0 | 「没看到」 | 4/127 的步长肉眼不可见 |

结论：FV-C6 恢复阶段当时发出的是 64→68，同为 4/127 的步长；本次以相同步长复现了“已发送但看不出运动”，并以大步长证明电机与地址均正常。
**FV-C6 判为通过**：重连后的门禁有直接证据（电机 CC 0、用户确认未动）；恢复阶段的发送有软件记录，未见运动的原因确认为测试步长过小。
恢复阶段没有用大步长在应用路径上重做一遍，这一点如实保留。

附带事实：设备目前停在 B 层，推测由 FV-C5 首次尝试时误发的 `select-layer b` 造成，之后未切回。第 1 根推子停在约 104 的位置。
本次未切换设备的层；用户可在设备上按层键切回 A 层（会带动九根推子）。

补充（同日）：应用户要求再发一次相同步长，`fader-move --fader 1 --value 108 --channel 2 --observe 1`，发送 `20B1016C`，messagesDuringGuard=0。
用户原话：先是「你再动一次我仔细看看」，之后「看到了」。
修正上面的表述：4/127 的步长**仔细盯着看是可见的，不留意时看不出**（第 3 步用户「没看到」，本次特意观察后「看到了」）。
结论不变：FV-C6 恢复阶段当时未见运动与步长过小、未特意盯看相符；电机、地址、通道均正常。第 1 根推子现停在约 108。
