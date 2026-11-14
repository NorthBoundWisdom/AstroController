# I 轮 C：照统一操作单的安全演练（2026-11-16）

本次逐字核对 `reports/ACCEPTANCE_DAY.md` 第1.3节两条C完整命令与第4节阶段/API/停止用法，仅执行两条C安全命令各一次；未执行attended/enabled/任何MIDI端点或实机操作。执行时操作单SHA256 **`ca0b9b3e0c2e8b1f6f3b7465183c18f173fd8643ae45d6827a458cb08b6d41ae`**，执行完成时仍相同。原文精确快照保在本次证据目录 `ACCEPTANCE_DAY.executed.md`。没有编辑统一单、REVIEW、TODO、Pipe或产品Source。

全新DAY：`/Users/ethan/Documents/AstroController/build/i/c/unified-sheet-20261116-il8pkjj2`。命令变量展开与统一单第1.3节等价：`W=/Users/ethan/Documents/AstroController`，`X_OWNER=$W/build/i/c/day_owner.py`，`X_F=$W/deliveries/xtouch-surface-1.4-1fc23c5`，DAY取上述新目录。它没有残留ready；两个child evidence子目录均由既有命令create-only创建。脚本SHA256为统一单固定的 **`eeacc5ed16b2abd1ca00d5b8ad3f4cbcb27b001702a8e60b750f48c33a79ef53`**。

执行的完整argv（仅记录本次执行，目录已存在，不可再原样运行刷绿）：

```sh
python3 -B /Users/ethan/Documents/AstroController/build/i/c/day_owner.py --disabled-rehearsal --evidence /Users/ethan/Documents/AstroController/build/i/c/unified-sheet-20261116-il8pkjj2/F-xtouch-disabled
python3 -B /Users/ethan/Documents/AstroController/deliveries/xtouch-surface-1.4-1fc23c5/verify_simulation_delivery.py /Users/ethan/Documents/AstroController/deliveries/xtouch-surface-1.4-1fc23c5 --evidence /Users/ethan/Documents/AstroController/build/i/c/unified-sheet-20261116-il8pkjj2/F-xtouch-simulation
```

实际从workspace根执行，stdin=DEVNULL，没有从终端继承角色凭据或调用现场模式。两条都仅一次，exit0/exit0，stderr均空。命令、rc、stdout/stderr路径与观测耗时精确存 `command-results.json`，原件 `disabled.stdout/.stderr`、`simulation.stdout/.stderr`。没有失败需要改命令，没有重试或改工具/断言。

## 第1.3节结果与原F身份

| 原F文件 | SHA256 |
|---|---|
| hardware Release `XTouchSurfaceHardware` | `bf47bed91d8a65dc2f166acf6fd3aa379bcfeff23e947e6f88ca4953da41edba` |
| simulation Release `simulation/XTouchSurfaceSimulator` | `b285c8458ac54b553887a21360548416d26edd2d1545b27ee1d8ce5ddf9bf346` |
| root manifest | `dc557b60b3f725b2d42fbeef3063ad5b417e2f65c047a1c1dbc6eb0ad9c342a7` |
| simulation manifest | `54b34174fc03149d177c596325f71786d7129d22c179d1279e824ef88457ae8f` |
| 原SDK ZIP1.4.0 | `6be24d48b18fbde779e60a6bdc0abae0e65d3b477e0efa02ef3a0cc26cdc5468` |

`preflight.json`保存文件字节数和上述SHA；没有使用当前Source binary或H包。命令后重新核全部原F manifest声明文件：root53项、nested28项均匹配，`posthash.json` mismatch均空。未重建、未改交付件。

原F hardware immutable-disabled结果：

- `snap/events/mark/reject`，然后停止自有观察进程、另起显示许可仍disabled进程，再`snap/reject`：**6stage exit0、0失败**，不是6项实机资格。
- 两个owned Popen PID51630/51652分别SIGTERM return -15，ready均被原F删除；演后安全pid/comm盘点均无这两个PID。没有按名称pkill或停止他人进程。
- 原F进程stderr分别24/11条JSONL audit，逐条逐字段复算client/ports/factory/script/enumerate/connect/send/accepted-message全部0，见 `zero-device-audit.json` 与 `F-xtouch-disabled/process-{1,2}/stderr.jsonl`。
- 原SDK diagnostics capture与verify各 **预期exit1**，termination `link_disconnected`、integrity `verified_recorded_invariants`、diagnostic `incomplete_or_failed`；没有将其非零改成通过实体诊断。原件 `F-xtouch-disabled/diagnostic-{capture,verification}.json`。
- owner三角色只存内存，经host匿名stdinJSON与每调用新display匿名FD；运行结束用三内存token逐文件扫描本次owner evidence均不含值，凭据文件创建0，随后清空内存。`F-xtouch-disabled/summary.json`保存 `private_value_scan`，未将token或其指纹写入本报告。原simulation verifier同样在每fixture/capture序列化持久化前用该进程内存token作不出现断言；没有将凭据值交给外部shell/环境/argv/日志。

原F simulation四冻结fixture（逐项取实际summary）：

| fixture | pass | fail | 原能力skip |
|---|---:|---:|---:|
| v1 | 15 | 0 | 25 |
| v1.1 | 17 | 0 | 48 |
| v1.2 | 27 | 0 | 56 |
| v1.3 | 29 | 0 | 68 |
| 合计 | **88** | **0** | **197** |

原能力skip保持原checker结果，不新增跳过。全档诊断有两个optional expression未知：capture/verify预期exit1，不能填0；明确四控件subset bounded_complete、exit0。原件 `F-xtouch-simulation/surface-control-software-v*.json`、`simulation-summary.json`、两份diagnostics。总体命令pass2/fail0、原F设备访问0不等于connected输入或灯通过。

## 第4节逐字核对与保留边界

第4节现场入口精确对应本轮核SHA的owner：`--attended --evidence "$DAY/xtouch-A"`，只有显式mode并从 `/dev/tty` 刚确认 `START OBSERVE` 后才会启动enabled。本轮没有调用它。阶段对应既有E-C-1..9：snap→人工四类输入后events→mark/物理拔插→replug→displays/START DISPLAYS→button/SEND BUTTON→ring/SEND RING→reject→stop，与实现固定stage一致；`displays`会先停旧自有Popen再新代次显示许可，不自动重放旧值。按钮/灯环要当前A输入证据与本次刚确认，不能用静默A键推断；只有一次原SDK反馈调用，没有自动写重试。

`events`只是原始数据，按统一单**人工**核四类required、touch/button两个边沿、position/touch独立、hardware来源、连续sequence、无gap/截页，exit0不代表这些现场动作已通过。`replug`须new epoch+connected+inputs/feedback空+旧cursor stale_epoch；它不模拟物理断插。`reject`仅要求原禁止推子feedback得到unsupported_feedback，不发电机/PC探针。`stop`/异常Ctrl+C走本次Popen cleanup，ready不清就不再启第二writer。统一单没有把typed无motor/PC表达能力、disabled counters0、用户观察与线上主动抓包混为一谈。

本轮逐字核对未发现阻止两条安全命令执行的问题，无需修操作单或脚本。第4节connected功能只作代码/命令映射核对，**真实四类输入与触/松边沿、USB断插、connected按键灯/灯环、线上motor/PC观察全部NOT_RUN**。不用安全stub、独立Python协议double、源码Debug或旧H结果补作通过。

安全pid/comm复查仍见 **BCRAgentConsole PID63504**；`privacy-cleanup-precheck.json`仅PID+固定标签，未存系统argv或访问旧宿主文件。接设备前清场仍 **FAIL**，须用户正常退出后再查，本轮没有替用户退出。disabled/sim安全命令成功不能抹掉此FAIL。

联合Pipe只核统一单已有父进程真实FD协议/公开argv，**未启动Pipe或做跨shell secret broker**，未修改Pipe。独立X是A、既有joint是B的层选择须双方明确；Pipe当日单/实际FD接线仍未提供时不进入联合动作。以上均保留为现场前置，不用本轮安全演练推导联合链通过。

本次全部文件SHA索引为本DAY `evidence-sha256.json`；集中机器可核对摘要 `rehearsal-proof.json`、DocSHA前后 `completion.json`。C源码仓保持原main干净，没有新提交/push、没有重建/实机/opt-in测试。

## 操作单合稿后的 C 块等价补证（同日，只读比较，不重跑）

上述执行开始/完成时的DocSHA `ca0b9b3e0c2e8b1f6f3b7465183c18f173fd8643ae45d6827a458cb08b6d41ae` 是本次原件，不冒称整份文件此后始终不变。Root之后只在第3节B候选补两条plan说明，当前整DocSHA为 `dff318af86a7518b8ab9474fb03a1d35e30716d655535b83833a368ba1c00502`。

已将本次执行快照与当前稿**逐字节**比较：第1.3节整段相同（SHA256 `9f239559239f6c97340d57dc5b57fd7faafdb93b321a0fd287547cebf3cd7bc6`，含C两条完整命令），第4节整段相同（SHA256 `392c9a6aebdf7e06f0b1896cbe80850bc9d849b98ff69536007ac8b02bdf0dec`）。证明 `current-document-C-block-equivalence.json`。因此本次字面执行的两条C命令与当前操作单C块一致，不因无关B文案再运行C。原件、原DocSHA与原命令rc均保留。Root冻结可执行命令后C停止额外操作，不再fetch或改Source。
