# I 轮 C：明日在场验收准备（2026-11-16）

本稿供监督合入统一 ACCEPTANCE_DAY；尚未执行现场。只收尾与演练原 F 包，不改 Source/合同/依赖/CI，不修其他窗口 CI，不提交/推送、不重建 F/H、不连接真实或虚拟 MIDI。所有本轮可执行支持仅在 ignored `build/i/c/`。凭据只在内存或匿名管道，无凭据文件/环境变量/日志。下列现场命令须等统一稿与用户在旁授权，本文记录不构成发送许可。

## 当前仓库与最新 CI

开工本地 `4739a205e58ae6908ff7d71274ebd56bb719e2f4`，干净；完整 fetch 后只 `git merge --ff-only origin/main`，结束 HEAD=origin/main=`1a777cd02beb04f3d8a801008fe14658860075b1`，干净。没有自己未推提交/分叉/重写历史。

仅只读识别三个外窗口提交的标题与文件范围：`3f5e5a4 feat(acceptance): add owned offscreen AX verification with explicit manual boundaries`、`adf15fa test(capture): replace placeholder with committed BCR recorder evidence`、`1a777cd ci: report job wall time and preserve successful compile caches`。包含 GUI 可见功能/输入调整、offscreen/AX 验收脚本、capture 样本、CI wall/cache、其文档与测试；这些不算 I 成果，也未执行其 UI/N5/AX 脚本。对 H4739 的 headless hardware/simulator/transport、硬件合同/缓存/档案、SDK 生成器、锁和两个 packager 路径 diff 为空（`build/i/c/repository-proof.json` 的逐路径列表）。不能将 GUI 新增行为概括成所有接口零变化。既有 GUI 协议迁移已由用户在 H 整合时单独授权，不代表本轮再授权迁移。

| 精确 SHA 的远端运行 | 结论 | createdAt → updatedAt | 完整耗时 |
|---|---|---|---|
| [43826769617 Swift core and macOS app](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/43826769617) | success | 07:51:37Z → 07:54:25Z | 168 秒 |
| [43826810126 Package macOS app](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/43826810126) | success | 07:51:57Z → 07:56:54Z | 297 秒 |

两者都对应完整 `1a777cd02beb04f3d8a801008fe14658860075b1`。保存 `build/i/c/ci-core.json`、`ci-package.json`（含 jobs/steps）；297 秒接近 300 秒但未超。本轮未改 CI、未重跑刷绿。命令：`gh run view 43826769617 --json databaseId,headSha,status,conclusion,createdAt,updatedAt,jobs,url`，另对 43826810126 相同命令。

## 明天固定身份与零设备预检

正式入口固定 `/Users/ethan/Documents/AstroController/deliveries/xtouch-surface-1.4-1fc23c5`，原包 Release `XTouchSurfaceHardware`；不使用当前源码 `.build`/`build/swiftpm` 或 N5 应用，也不切换到 H。源 `1fc23c5cb4e685862c3426c3248ee9489c88e47e`，共享锁 `8388873f43dacbcd5c0fc4e3eda5590c42b41e90`。root manifest SHA256 `dc557b60b3f725b2d42fbeef3063ad5b417e2f65c047a1c1dbc6eb0ad9c342a7`，嵌套 simulation manifest `54b34174fc03149d177c596325f71786d7129d22c179d1279e824ef88457ae8f`。逐二进制/工具 SHA 和字节数见 `build/i/c/f-artifacts.json`。本轮运行后重新核对 root53 / nested28 项 hash 全一致，`f-post-run-integrity.json`。

可直接照抄的本轮已执行无设备命令（工作目录为 AstroController；不执行 F README 中构建/旧 token-file 示例）：

```sh
cd /Users/ethan/Documents/AstroController
F="$PWD/deliveries/xtouch-surface-1.4-1fc23c5"
python3 -B "$F/verify_hardware_delivery.py" "$F"
python3 -B build/i/c/f_offline_pipe.py "$F" --evidence "$PWD/build/i/c/f-offline"
python3 -B "$F/verify_simulation_delivery.py" "$F" --evidence "$PWD/build/i/c/f-simulation"
python3 -B build/i/c/f_roles_offline.py
```

四条总体 exit 均0，stderr空。可重复时不得同时运行/占用其 evidence 的 ready；发现同路径 ready 先核 owner，不删除未知进程状态。`f_offline_pipe.py` 是监督批准的薄匿名管道编排：加载原包 `verify_hardware_http.py` 的原有检查，替换的仅凭据交付/清理——host `--token-stdin`，每次原诊断 CLI `--token-file /dev/fd/N` 用新匿名继承 pipe（旧 CLI 此路径已实测支持，不能复用已 EOF 的 pipe）。未改包内文件/断言，未给 Release 加 Debug hooks，未落临时 token 文件。原包 HTTP wrapper 原样会写临时测试 token 文件，故 I 不能直接照抄运行它。

预检还应查看 `ps -axo pid,ppid,command`、`lsof -nP -iTCP -sTCP:LISTEN`，核对是否已有 XTouch GUI/headless/其他窗口拥有设备；本轮只保存盘点 `process-inventory-after.txt` / `listen-inventory.txt`，没有停止他人进程。进程盘点不能证明物理 MIDI 无其他应用占用；现场由用户确认只留本次拥有进程。端口用0，由 ready 读取实际分配值；不用猜端口/instance，不抢占原服务。

## 已执行替身/无设备证据，及不能覆盖的边界

| 原件与范围 | 通过 / 失败 / 跳过（取实际输出） | 日志 |
|---|---|---|
| 原 F Release `--describe` + 原包静态 checker | 5 / 0 / 无 skip 字段 | `build/i/c/f-describe-check.json` |
| 原 F Release real HTTP，immutable disabled，原 checker 断言 | 7 read-only +6 refusal +2 lifecycle，fail0 | `f-offline/http-verification.json`、`anonymous-orchestration.json` |
| F 原 ZIP diagnostics capture / verify | 两者 exit1（预期 disconnected）；integrity verified，diagnostic incomplete | `f-offline/disconnected-{capture,verification}.json`、`shared-diagnostics-cli.json` |
| F 原 Release 严格三角色匿名 stdin，两种启动（无/有显示许可） | 2 mode /6 role checks，fail0 | `f-roles/summary.json`、两目录 `ready-record.json` / `audit.jsonl` |
| 当日薄 SDK client，display FD 每调用新管道，snapshot/mark/check | observe 模式与 display-on 模式各3项 exit0 | `f-roles/{observe,display-on}/adapter-summary.json` 及每动作 stdout/stderr |
| 原 F simulation 四冻结 fixture（原 checker） | v1:15/0/25；1.1:17/0/48；1.2:27/0/56；1.3:29/0/68（通过/失败/跳过） | `f-simulation/surface-control-software-v*.json` |
| simulation 全档诊断 / 显式四控件 subset | 全档 unknown expression2，capture/verify exit1；subset bounded_complete exit0 | `f-simulation/simulation-{diagnostics,observed-controls-diagnostics}.json` |

无设备硬件实际检查了：hardware1.4 显式 opt-in；默认 SDK 拒绝hardware；182控件均不可远程输入；disconnected、inputs/feedback空、sequence0；HTTP token401/Origin403；input permission_denied、renew unsupported_hold、reset unsupported_tool、ring feedback invalid_transition；拒绝后值/identity/sequence不变；新进程换epoch，旧事件游标 stale_epoch；SIGTERM/SIGINT ready移除。两原进程退出 -15/-2 是信号退出记录，不当成测试失败。全部 CoreMIDI/script factory/client/ports/enumerate/connect/send/accepted-message counters0（首进程20 audit rows=1start+18request+1cleanup，次进程5=1+3+1）；无 device access、accepted writes0、physical qualification false。

F 目录实际保持所有者/操作者/显示各7个工具，不具有 H 的角色过滤。执行权限按角色和进程许可双检查：operator feedback permission_denied；display 无显示许可反馈 permission_denied；display 有许可但 disabled link 时 invalid_transition；任何角色 hardware input仍 permission_denied。凭据未进 argv/环境/ready/证据；适配器扫描本次内存 token 不出现在输出文件。

**未演练的硬件内容：**原 F Release 不含 Debug script adapter；其 disabled 不可能产生硬件输入/connected或真正亮灯，不能覆盖 E-C-2 输入、E-C-3/4物理拔插、E-C-5/6/7连接后显示以及 E-C-8/9真实线上报文。已有 `TestOnlyHardwareHost` 是独立 Python 协议 double，不是 F executable；已有 BCR virtual responder 固定 BCR 名称/CC/协议，不可冒充 XTouch fader/touch。监督明确不新建底层虚拟 MIDI helper，不启动任何端点，因此完整 F 硬件九阶段本轮未演练；没有用源码 Debug 运行或旧 H 日志补作证据。旧 `build/e/xtouch/field.py` 的动作/九项顺序可复用，但它硬编码源码 Debug binary、临时 token 文件并写常量 motor_cc0，**启动命令不能原样执行，不能把它的0当本次 measured wire count**。

## 现场九阶段：供应方动作、完整命令与判定（待统一稿）

先请用户双手离开所有推子，亲自检查并**手动按回 A 层**。上次误发换层命令后留在 B；本轮不软件换层、不发 Program Change、不改预设。物理 A 键本身可能让9推子按设备预设移动，必须用户在旁确认无手再由用户操作，不能当软件验收发送或自动召回。A/B键静默，必须按 A 后再由 A 输入地址证据确认，不能仅猜启动层。已知这台 FV 样机 TX1/RX2、observed114(0/2/3)；这是旧在场证据，不是所有样机默认，现场不符就停止，不能猜或改协议试发。

以下 FD 是统一稿的**内存凭据拥有者预先提供的已打开匿名继承管道编号**，不是凭据值。`ROLES_FD` 为 `{owner,operator,display}` 严格JSON+EOF（<=512B、三个不同64lowerhex）；每次 `DISPLAY_FD` 是独立新管道，仅显示token+EOF。只能保存FD编号，不能把 token 放shell变量/环境或磁盘。C不另造凭据broker；统一稿接线前这些FD变量不能凭空运行。

```sh
cd /Users/ethan/Documents/AstroController
F="$PWD/deliveries/xtouch-surface-1.4-1fc23c5"
SITE=/Users/ethan/Documents/RobimPipe/configs/attended_site.py
CLIENT="$PWD/build/i/c/f_field_client.py"
DAY="$PWD/build/i/c/attended-20261117"  # 新的本次证据目录；若已存在先核拥有者，不复用/删除
mkdir -m 700 "$DAY"
RUN="$DAY/observe"   # 此子目录必须尚不存在，launcher create-only
python3 -B "$SITE" start-xtouch-host --delivery "$F" --directory "$RUN" \
  --surface-client-tokens-fd "$ROLES_FD" > "$DAY/start-observe.json"
```

此为只启动原 F 的现有 Pipe Root launcher，不启动 Pipe 子仓平台、不执行 Source UI脚本。launcher核manifest，确切参数为 `--device 'X-TOUCH COMPACT' --transmit-channel 1 --receive-channel 2 --light-protocol observed114 --port 0 --surface-client-tokens-stdin --ready-file "$RUN/ready.json"`，初阶段无 `--allow-surface-feedback`。默认 enabled 会访问实际设备，**本轮没有执行这条现场命令**。`RUN/owner.json` 只存 PID/birth/argv，`process.log` 是ready/错误，凭据在子进程 stdin 内存中。

E-C-1：等 ready 后读取真实公开身份，不固定 localhost port 或 instance：

```sh
python3 - "$RUN/ready.json" <<'PY'
import json,sys
r=json.load(open(sys.argv[1]))
print(json.dumps({k:r[k] for k in ('pid','port','url','source','test_only','surface_control')},indent=2))
PY
python3 -B "$CLIENT" snapshot --ready-file "$RUN/ready.json" --token-fd "$DISPLAY_FD" \
  --state "$DAY/cursor.json" > "$DAY/01-snapshot.json"
```

应见 sourcehardware/test_onlyfalse/contract1.4，snapshot linkconnected、inputs/feedback空。服务启动无显示写请求，类型输出生命周期不发消息；现场用户看推子无软件驱动。ready迟迟不来/ambiguous/disconnected/已有非空输入不猜原因、不并发开第二服务；看 `process.log` 后按下面stop结束。ready路径不存token。

E-C-2：请用户保持 A 层，依次小幅移动第1推子、轻触并松开、转第1编码器、按下松开第1按键；全程无软件输入。为观察每种输入中间值可重复**只读** snapshot，每次新 DISPLAY_FD；最终：

```sh
python3 -B "$CLIENT" observe --ready-file "$RUN/ready.json" --token-fd "$DISPLAY_FD" \
  --state "$DAY/cursor.json" > "$DAY/02-input-events.json"
```

应见 `a.fader.1/a.touch.1/a.encoder.1/a.button.1`，touch与position分开、press/release有事件，source/originhardware、连续sequence。薄client检查A来源/四类出现/读出事件，**不会替用户造输入或换层**；人工核touch press与release两值及位置读数，不能只靠最终touchfalse判两个事件齐全。任何B输入、缺一类、event_gap、错误来源/序号都失败并停，保存原始snapshot/events；不删失败重来刷绿。

E-C-3：保存公开epoch/cursor（不含token），再请用户拔USB、等3秒后插回，暂不动控件。拔下时可 snapshot 记录disconnected：

```sh
python3 -B "$CLIENT" mark --ready-file "$RUN/ready.json" --token-fd "$DISPLAY_FD" \
  --state "$DAY/cursor.json" > "$DAY/03-before-disconnect.json"
```

E-C-4：插回后先等connected但不动控件：

```sh
python3 -B "$CLIENT" replug --ready-file "$RUN/ready.json" --token-fd "$DISPLAY_FD" \
  --state "$DAY/cursor.json" > "$DAY/04-replug.json"
```

应见新epoch、inputs/feedback未知/空、旧cursor stale_epoch、无重放；不得把新gen的未知值用旧snapshot填回。出现任何自动反馈/推子自行移动都停止；公共F API不能测线上报文0，需用户现场观察并明确只依据类型词表/生命周期实现，不能填虚假的抓包计数。

E-C-5：停止自己observe进程，再新目录新进程开放显示；首次启动仍无反馈请求，不自动重播前值：

```sh
python3 -B "$SITE" stop --directory "$RUN" > "$DAY/05-stop-observe.json"
RUN="$DAY/displays"
# ROLES_FD 必须重新提供相同角色记录的新匿名pipe；旧pipe已EOF
python3 -B "$SITE" start-xtouch-host --delivery "$F" --directory "$RUN" \
  --surface-client-tokens-fd "$ROLES_FD" --allow-surface-feedback > "$DAY/05-start-displays.json"
python3 -B "$CLIENT" snapshot --ready-file "$RUN/ready.json" --token-fd "$DISPLAY_FD" \
  --state "$DAY/cursor.json" > "$DAY/05-initial-snapshot.json"
```

用户仍在A，请用户再转第1编码器，取得新epoch当前A证据。不依赖被停止进程的层证据，不向宿主声明层。显示权限只允许灯，不使远程输入/电机/换层成为可表达能力。

E-C-6：**用户在设备旁刚明确同意本次按键灯发送后**，运行一次，不重试未知结果：

```sh
python3 -B "$CLIENT" button --confirmed --ready-file "$RUN/ready.json" --token-fd "$DISPLAY_FD" \
  --state "$DAY/cursor.json" > "$DAY/06-button.json"
```

只请求 `a.button.2 indicator on`，应见A第2按键灯；expected 1条typed button显示消息，不是本轮已测线上计数。用户口述亮的是哪盏，写入现场记录。若错灯/无灯/错误/结果unknown，立刻停后续发送，不用猜layer或换protocol探测。

E-C-7：**用户在旁再次刚同意本次灯环发送后**：

```sh
python3 -B "$CLIENT" ring --confirmed --ready-file "$RUN/ready.json" --token-fd "$DISPLAY_FD" \
  --state "$DAY/cursor.json" > "$DAY/07-ring.json"
```

只请求 `a.encoder.1 value13`，应见A第1编码器灯环变化；原F发送single样式+value两条typed显示消息，未读取设备当前预设，也未证明其现有预设样式。多消息中途失败outcomeunknown，禁止自动重试。灯环/按键不符就停止，保原始错误与用户观察。

E-C-8：不发送电机探针，不对任何推子写MIDI；仅请求原合同明确禁止的推子feedback以确认拒绝：

```sh
python3 -B "$CLIENT" check --ready-file "$RUN/ready.json" --token-fd "$DISPLAY_FD" \
  --state "$DAY/cursor.json" > "$DAY/08-fader-rejection.json"
```

应为 `unsupported_feedback`、无accepted fader event；用户回答“从服务启动到现在，除自己手动切A/手动推动外，推子是否自行移动”。原F输出词表不能编码motorCC或ProgramChange；本client不将常量0当实测。若公共API意外接受推子反馈，立即停止；不额外测电机/软件换层来确认。

E-C-9（任一步失败也直接用此停止）：

```sh
python3 -B "$SITE" stop --directory "$RUN" > "$DAY/09-stop.json"
```

现有launcher按PID出生身份/进程组校验，仅停止本次owner，身份不符拒绝，不能 `pkill`/遍历杀其他服务。应移除自己ready、无退出发送；保owner/process.log与每步JSON。无法确认停净则不启动新发送，用户可物理断开USB。上述现场命令仅 `f_field_client.py` 的snapshot/mark/推子拒绝三种在F disabled实测，observe/replug/灯仍未实测connected场景；合稿后再照统一稿做安全无设备演练，不能将本稿称完整现场已通过。

## 与 Pipe 联合的接口交接

Pipe沿用F，不改pin/映射/子仓。本机供应方只提供 ready URL、port、实际instance/expected epoch；operator/display分开内存凭据，Pipe显示程序仅接同display身份的独立纯tokenFD（不是角色JSON、不是owner）。Pipe的 `attended_site.py` 已有上述匿名角色launcher，读取JSON后子stdin；遥操作/面板接 `--surface-display-token-fd`，不能借操作者token开远程输入或复用消费过的FD。操作者远程input/renew在hardware仍拒绝。观察阶段无显示启动flag；需要灯反馈才显式 `--allow-surface-feedback` 并满足当前connected+A输入证据。F三角色共享旧aggregate预算，H多display独立预算不能套用到F。

F README旧示例建议B-bank chassis IDs；明天用户手动A后，Pipe active mapping必须显式 `a.*` 对应，不得由供应方软件切回B“修复”。Pipe window负责确认它的A映射与ready identity；C不改Pipe映射，也不能在未核定A映射时开始联合输入。若当前Pipe映射仍B，记录阻塞交Pipe/root，不现场偷偷换合同或设备预设。

## 可选 H 状态面板（单独阶段，不能替换 F 联合入口）

H固定可选包 `/Users/ethan/Documents/AstroController/deliveries/xtouch-surface-1.4-4796b37`，source4796b377078353b1f854302c511c80eebedab68d/sharedb4a9e3d560c1b3cc9f8e16f20560aa04a1a8e03a，root manifest `397e068fadce4ba9737d64b83190ca5648922444f110ed86b7077c41394e9d27`。本轮未重建/未启动它；可选项只有用户明确另行选择后准备，不是明天F必过项。若使用实体Hhost须先停止F自己进程，Root以同类匿名角色stdin方式另拥有H进程、明确显示许可/当前A证据；不得用固定Fmanifest校验器强行认可H，不能同时占用设备。

H原SDK文档命令（对**已经正确拥有且明确source的H宿主**；URL/instance取该H ready，fresh DISPLAY_FD为H显示凭据，不是F）：

```sh
H=/Users/ethan/Documents/AstroController/deliveries/xtouch-surface-1.4-4796b37
PYTHONPATH="$H/surface-control-sdk-1.4.0.zip" python3 -B -m surface_panel_demo \
  --url "$H_URL" --instance-id "$H_INSTANCE_ID" --token-fd "$H_DISPLAY_FD" \
  --mapping compact --source hardware --hz 1 --duration 15
```

只合成关节角/底盘速度转向→A编码器1..8，阶段→A按键1..7，新鲜→A按键8；只反馈不输入/续期/reset。用户预期灯环随合成运动、结束/中断/源停止清除并熄新鲜灯。对真实设备每次开始发送仍需用户在旁刚确认。先看原包 `status-panel-demo.md`，若只展示软件应显式source simulation并使用H simulation宿主，不能让模拟冒充硬件。CLI headless demo没有GUI直接连通显示入口，不能承诺GUI同步看到。H已完成的旧演练记录与I未演练状态区分；I本稿不新增底层工具或重跑实机。

## 本轮交接状态

没有 Source/host TODO/预设/档案/资格/硬件验收改动，没有新提交/push/tag/Release/重建。只新增此准备稿与 ignored 编排/日志。Root仍需合并统一稿、接上内存FD拥有者、由Pipe确认A映射、由用户现场确认RX/light协议与按A动作；随后C按统一稿再做能安全覆盖的原F无设备演练。真正connected硬件九步与联合Pipe业务链全部未执行，资格仍未获得。

## I-C 薄修正：安全盘点与统一稿 FD 接线（2026-11-16）

此段覆盖上文预检的 `ps ... command` 建议：**禁止采集/保存全系统 argv/args/command**，以免无关进程参数带入隐私。只在内存读取 `ps -axo pid=,comm=`，再仅输出匹配已知宿主的 PID 和固定标签；不存执行路径。已对本轮新建的 `process-inventory.txt`、`process-inventory-after.txt` 本机内存扫描敏感 flag 名（不打印参数值），并将两份原全 argv 盘点全部替换为安全结果，旧内容不保留。旧盘点不是验收结果。更正记录 `build/i/c/process-inventory-privacy-correction.json`；其中命中的 `--token-fd` 只是 flag 名，未读取/打印凭据值。原证据索引已重算。

安全盘点实际见 `BCRAgentConsole` PID63504 仍开。**接设备前清场预检 FAIL**：需用户在接设备前正常退出该旧应用；本轮没有访问其旧宿主检出文件、没有连接设备或替用户 quit/kill。原 F disabled/simulation 无设备演练仍有效，但不能称清场通过。进程名盘点本身也不能证明所有物理端点无其他占用。

统一操作单不能留下凭空的 ROLES_FD/H_DISPLAY_FD。上文命令块是尚待 Root 内存 broker 接线的草稿，**不是最终可独立照抄入口**；Root 负责薄 broker，只串已有 F exe/SDK/CLI，不加底层 MIDI、产品功能或产品状态。C 无需再造第二个 broker/field owner。

已只读复核的现有公开调用为：

```text
python3 -B /Users/ethan/Documents/RobimPipe/configs/attended_site.py \
  start-xtouch-host --delivery ABS_F_DIR --directory NEW_ABS_DIR \
  --surface-client-tokens-fd INTEGER_FD [--allow-surface-feedback]
python3 -B /Users/ethan/Documents/RobimPipe/configs/attended_site.py \
  stop --directory OWNED_ABS_DIR
```

`start` 的 directory 必须不存在，launcher create-only；内部先核固定 F manifest，再 `read_bundle(fd)` 要求匿名 FIFO（S_ISFIFO且nlink0）、限512字节/2秒读到EOF、严格且无重复键的 owner/operator/display、三个不同64lowerhex token。调用者仅在内存持角色记录，`os.pipe()`→写compactJSON→关闭write端→以`pass_fds=(read_fd,)`启动现有CLI，argv只含FD数字；父进程之后关闭自己的read端。不得把record值插入shell/环境/日志。原 launcher 再以 `stdin=subprocess.PIPE` 启原F binary，把compactJSON写子stdin后关闭；`start_new_session=True`，公开owner.json为PID/birth/公开command。CLI启动结果只有pid/ownership，不承诺ready；broker应等自己ready文件，读取真正url/port/instance，并确认process仍在。

纯display token给现有 `surface_credentials.read_token` 时须恰好64ASCII字节，**无newline**（它limit64且不strip）；角色JSON无需newline。每次下游CLI必须新建匿名pipe+EOF+pass_fds，不能复用耗尽的FD。F原诊断CLI `/dev/fd/N` 方式已在本轮验证。`stop` 只读本次owner，校验PIDbirth和pgid==pid后SIGTERM、最多等10秒；identity不符拒绝，不信任单一PID、不用pkill。所有这些都是已有API，不需改Source，本轮没有执行enabled现场启动。

Root统一field检查还需比本草稿旧adapter更严：不是“任意一个输入出现”即通过；必须在当前epoch完整事件范围确认四种required `a.fader.1/a.encoder.1/a.touch.1/a.button.1`，位置/编码器scalar，touch/button各自真实press和release boolean、来源hardware、连续序号、无event_gap/截断，position/touch独立。replug必须同时new epoch、connected、inputs/feedback空、旧游标stale_epoch；灯必须当前A证据与本次在旁刚确认，不能仅历史任意A事件。旧 `f_field_client.py` 仅有all四snapshot keys/来源/序号检查，touch/button两边仍依人工核，故不把它当最终自动验收器。Root新field工具的安全stub-only正例只证明编排/断言，**不构成F实体输入/灯/拔插通过**。本轮后续等待Root统一稿，不新增connected演练结果。

## I-C 当日命令块的薄内存拥有者（2026-11-16）

监督授权的命令块现已存档为 **ignored** `build/i/c/day_owner.py`，SHA256 `eeacc5ed16b2abd1ca00d5b8ad3f4cbcb27b001702a8e60b750f48c33a79ef53`。它仅将上文原 F 可执行件＋原 SDK/diagnostics CLI 的固定命令放进同一个内存进程拥有者，**不是产品工具、新协议、底层 MIDI helper、自检/自动验收器或面板功能**。不改原 F；启动前核固定 F manifest 与其所有声明文件 SHA；不构建源码，不写凭据文件，不提供任意RPC/rawMIDI/eval接口，不自动重试写。

不再需要由独立 shell 凭空提供 ROLES_FD。可直接复制的安全演练入口为：

```sh
python3 -B /Users/ethan/Documents/AstroController/build/i/c/day_owner.py --disabled-rehearsal
```

默认在 `build/i/c/day-YYYYMMDD-HHMMSS` create-only 建本次证据目录，也可用 `--evidence /ABS/NEW/DIR` 明确指定尚不存在目录。必须显式选择模式；不带模式实测exit2且不启动宿主。安全模式固定传原 F `--device-access disabled`，不接受用户改binary/source/合同/设备参数；原F不可在运行期开启device access。角色记录由Python secrets只在内存生成三个不同64lowerhex；child stdin PIPE传compactJSON+EOF。每个固定stage与每次online diagnostics均新建匿名display pipe、恰好64bytes+EOF，`pass_fds`继承，仅FD数字进argv；不会复用耗尽FD。原CLI只用 `/dev/fd/N`，不落token文件。ready仅白名单公开status/PID/port/URL/source/test_only/expected/合同身份，实际端口与instance来自本次owned ready；输出不含凭据或凭据指纹。

供统一稿审核的未来现场入口（**本轮未执行，不构成现场发送许可**）：

```sh
python3 -B /Users/ethan/Documents/AstroController/build/i/c/day_owner.py --attended
```

只有此显式模式才可能启动enabled，并先从 `/dev/tty` 读取用户在设备旁的 `START OBSERVE` 刚确认；不是从被代码/凭据占用的stdin读确认。先要求用户正常退出其他宿主、手离推子并亲自按回A，不能把仍开的BCRAgentConsole63504当清场通过。TTY固定阶段为 `snap / events / mark / replug / displays / button / ring / reject / stop`：

- `snap` 为只读快照，`events` 为完整原样页和**人工判定**提示；人须核当前epoch四种A输入、scalar位置/编码器、touch/button分别press+release、来源hardware、独立position/touch、连续序号且无gap/截断，不是任意事件出现即可通过。
- `mark` 保存公开epoch/游标；用户物理断开/等3秒/重连后 `replug` 核new epoch、connected、inputs/feedback空、旧cursor stale_epoch。它不控制物理拔插，不软件换层。
- `displays` 对应已有E-C-5（不新增验收项）：从TTY要求 `START DISPLAYS`，停止同一Popen拥有的观察进程，另启显示许可。启动不主动写；用户须再保持A并转编码器建立新代A证据。
- `button / ring` 分别在TTY要求刚确认 `SEND BUTTON / SEND RING`，必须已经display session、connected、最后硬件输入为A且该页未截断。只写原定 `a.button.2 indicator on` 或 `a.encoder.1 value13` 一次；不能用软件确认静默A/B键，仍须用户旁边确认当前A。unknown/error不重试。
- `reject` 只用原合同请求 `a.fader.1 value64` 并检查 `unsupported_feedback`，不产生电机探针；真实无motor/PC仍靠原typed词表及用户全程观察，未抓包不得写实测0。
- `stop` 或异常/中断通过原有owned Popen handle给本次host SIGTERM并wait；不按名称pkill、不碰其他PID。ready须自行删除；停止失败就报失败，不能继续新发送。错误前的真实snapshot和固定stderr/exit留证，不打印远端异常正文或凭据。

**实际只执行了安全分支**（开发首次disabled原件也保留，不覆写；最终固定脚本重跑原件在 `day-owner-disabled-final-20261116/`）。最终复制命令：

```sh
python3 -B /Users/ethan/Documents/AstroController/build/i/c/day_owner.py \
  --disabled-rehearsal \
  --evidence /Users/ethan/Documents/AstroController/build/i/c/day-owner-disabled-final-20261116
```

该目录已经存在，不得再次原样运行；下一次选新目录或使用无evidence的timestamp入口。此次exit0；`snap/events/mark/reject`＋显示许可新进程`snap/reject`共6stage，6个exit0/0失败。两个owned Popen均SIGTERM return -15、ready移除；各24/11 audit rows，全部 CoreMIDI/script/client/ports/enumerate/connect/send/accepted-message counters0。原 diagnostics capture/verify各exit1（预期link_disconnected，非实体诊断通过）。凭据文件创建0，完成后将三内存token扫描本次所有证据文件，均未出现后清空内存记录。实际输出为 `build/i/c/day-owner-disabled-final.stdout.jsonl` / `.stderr`（空）、`day-owner-disabled-final-20261116/summary.json`，薄证明 `day-owner-rehearsal-proof.json`。未选择模式的输出在 `day-owner-no-mode.{stdout,stderr}`，实测exit2。

这些结果只证明原 F disabled HTTP、匿名FD编排与拥有者cleanup，并不通过实体输入、touch/button两边、实际拔插、connected显示或线上motor/PC观察；summary逐项 `not_run` 保留，不把安全stub/disabled正例算实体通过。当前connected功能仍未演练。

联合Pipe阶段仍遵守现有父进程的凭据拥有关系：由Pipe既有父进程提供匿名纯display FD，supplier角色JSON由该联合拥有者持有。这个独立当日命令块**不会导出或打印内存token，不实现跨独立shell secret broker，也不能伪造一个FD数字让Pipe消费**。独立供应方九阶段与联合Pipe阶段的进程交接由Root统一稿/既有Pipe父进程安排，不在此存档里扩功能。

## I-C 最后身份收尾（2026-11-16 08:46:00 UTC 快照，随后停止追远端）

依监督要求只收尾身份：status确认开工仍干净，完整fetch一次，origin实际已经从先前1a前进至 **`ec641023d9bdafa01f9d4bc8dedd0ab3f68218d8`**，不是通知时的5c8。仅 `git merge --ff-only origin/main`，结束 **HEAD=origin/main=ec641023d9bdafa01f9d4bc8dedd0ab3f68218d8，status为空clean**。没有Source编辑/新测/重建/提交/push/rebase/CI修复/CI rerun；不再额外fetch追未来push。

本次只读标题和files范围，不做新代码审查：709e1ab whole-run300s预算、156d5b3并行release架构、6e87c87 Python timings/只读simfixture共享、5c8d4df native acceptance hooks Debug-only、39abad2 overlap package/smoke准备、ec64102 ARM producer组装universal。文件范围包含 `.github/workflows`、CI/config/macOS app打包编排与文档、App/Debug offscreen hooks、对应workflow/App/HTTP测试；**没有修改headless Hardware/Simulator生产代码、transport、硬件profile/合同/SDK/共享锁或两个surface packager路径**。因此本次范围检查未见F/H头less前提变更；这不是完整语义复审，不宣称GUI行为零变化，也不把外窗口改动算I成果。

精确ec64102的全部gh runs在该快照：

| run | 状态/结论 | createdAt → updatedAt | 完整耗时 |
|---|---|---|---|
| [43832670088 Swift core and macOS app](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/43832670088) | completed / success；Linux和macOS job均success | 08:36:59Z → 08:39:17Z | **138秒** |
| [43832757765 Package macOS app](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/43832757765) | completed / **failure**；macos-26 smoke fail，两个架构及intel smoke success | 08:37:38Z → 08:42:58Z | **320秒，超过300秒** |
| [43833679881 Package macOS app](https://github.com/NorthBoundWisdom/XTouchCompactDev/actions/runs/43833679881) | **in_progress，无结论**；arm64运行中、x86_64 success | 08:44:23Z创建，记录updated08:44:28Z | **没有完整耗时**；检查时已97秒 |

不能称最新SHA CI全绿。失败/超时预算/运行中属于当下可见事实，本轮按要求不修他人CI、不rerun、不无限等待，也不把运行中当通过。F/H固定包、统一单C命令、之前一次照单disabled/sim演练原件均不变；未因新HEAD重建或另跑测试。

完整证据只在 `build/i/c/ref-terminal/`：status/ref前后、fetch/ff stdout/stderr、标题/files、gh list与三个精确run jobs JSON、`terminal-proof.json`（checked_at08:46:00Z、HEAD/origin/clean、完整耗时/进行中耗时区分）。这是I结束时的身份快照，不对未来远端推送/运行结论作承诺。
