# 联合实机验收当天操作单（供应方）

对象：2026-11-17，用户这台 Mac、BCR2000、X-TOUCH COMPACT、Pipe 自有 Mock 平台。**不连接真实底盘/机械臂。** 本单只整理已有 F 现场清单及 H 可选演示；没有新增验收项、修改设备或授予本轮实机操作许可。现场由用户与终审者执行。

本轮演练结论与现场结论分开：F 原可执行的只读/Mock/永久禁设备部分可以安全照单演练；F Release 没有完整、可锁定专属端点的硬件替身入口，实体输入/灯/拔插完整阶段没有在本轮演练。独立 SDK 协议替身不是 F 硬件二进制，也不是实体证据。每个现场阶段失败就停，不自动重试未知写结果、不改预设/映射/协议试发。

## 0. 选择交付件与当天顺序

| 用途 | 固定目录 | 顶层 manifest SHA-256 |
|---|---|---|
| 明天 BCR 主验收 | `/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-e6152d7` | `6732f0a2ba7cffee40b1fc2bbede0124951eba27c8cb14b5f7e4feaf53930da5` |
| 明天 X-Touch 主验收 | `/Users/ethan/Documents/AstroController/deliveries/xtouch-surface-1.4-1fc23c5` | `dc557b60b3f725b2d42fbeef3063ad5b417e2f65c047a1c1dbc6eb0ad9c342a7` |
| 仅可选供应方合成面板演示 BCR | `deliveries/bcr2000-surface-1.3-be3d29f` | `ba77580cd5276d680454ce8852c03b2b836bf4afc3c186b96c86d5d2098527bb` |
| 仅可选供应方合成面板演示 X-Touch | `deliveries/xtouch-surface-1.4-4796b37` | `397e068fadce4ba9737d64b83190ca5648922444f110ed86b7077c41394e9d27` |

F 来源分别 `e6152d75e7171252e40cec90c519bf7efebcdb11`、`1fc23c5cb4e685862c3426c3248ee9489c88e47e`，共享8388873。F runtime SDK三副本均1.4.0、ZIP SHA `6be24d48b18fbde779e60a6bdc0abae0e65d3b477e0efa02ef3a0cc26cdc5468`；B Provider SDK1.0.0。X模拟子manifest为 `54b34174fc03149d177c596325f71786d7129d22c179d1279e824ef88457ae8f`。不要运行源码树新编译的 binary、N5/AX/UI脚本或README里的构建命令。

执行顺序：先在不接设备时做第1节；再由用户接两台USB控制台（不接执行器），做BCR独立1.4与候选、X独立A层1.4；然后停止单独宿主，在“宿主已就绪”处与Pipe操作单对接。可选H演示独占设备、另起另停，不替换F联合入口、不让Pipe采用H固定值。

**一台设备只能由一个宿主写入。** 关闭控制台GUI、旧Provider/Hardware服务、厂商/BCL编辑器、MIDI探针/监视器、DAW/重映射程序等可能占用该设备的应用。当前只读盘点发现旧 `BCRAgentConsole` PID63504仍开；明天接设备前请用户在该应用正常退出并复查，不能照抄PID去kill，也不自动停止别人的进程。进程列表不是任意第三方MIDI占用的证明，用户仍须确认独占。

X当前停B。独立供应方阶段开始前，用户确认**所有手离开9根推子**，亲自按回A；设备本机切层可能按预设移动推子，不把它当软件发送。软件不发Program Change、不切模式、不自动召回。A/B键本身静默，还要在新会话取得A地址的真实输入证据。旧样机TX1/RX2、灯协议observed114（0/2/3）只作既有记录；现场须核对，未知/不符就停，不轮流试协议。

## 1. 不接设备的启动前自检（只读，不发送）

新终端：

```sh
cd /Users/ethan/Documents/AstroController
W="$PWD"
B_F="$W/deliveries/bcr2000-surface-1.3-e6152d7"
X_F="$W/deliveries/xtouch-surface-1.4-1fc23c5"
B_OWNER="$W/BCR2000Dev/build/i/b/owned_f_session.py"
X_OWNER="$W/build/i/c/day_owner.py"
mkdir -p "$W/build/i/day-records"
DAY=$(mktemp -d "$W/build/i/day-records/20261117.XXXXXX")
printf '%s\n' "$DAY"
```

`DAY`只存公开ready、采集/检查/用户观察，不存凭据。目录不得是交付目录；不复用旧ready，不删除未知记录。

### 1.1 完整性与实际可执行加载

以下是标准库/系统核对命令组及包内既有工具，不安装或新造产品自检器：

```sh
python3 -B - "$B_F" "$X_F" <<'PY'
from pathlib import Path
import hashlib,json,sys
pins=['6732f0a2ba7cffee40b1fc2bbede0124951eba27c8cb14b5f7e4feaf53930da5',
      'dc557b60b3f725b2d42fbeef3063ad5b417e2f65c047a1c1dbc6eb0ad9c342a7']
for name,pin in zip(sys.argv[1:],pins):
    root=Path(name); raw=(root/'manifest.json').read_bytes()
    if hashlib.sha256(raw).hexdigest()!=pin: raise SystemExit('STOP：F manifest与固定值不同：'+name)
    m=json.loads(raw)
    for rel,want in m['files_sha256'].items():
        p=Path(rel)
        if p.is_absolute() or '..' in p.parts or not (root/p).resolve().is_relative_to(root.resolve()):
            raise SystemExit('STOP：manifest路径越界')
        if hashlib.sha256((root/p).read_bytes()).hexdigest()!=want:
            raise SystemExit('STOP：交付文件缺失或哈希不同：'+rel)
    print('PASS F完整性',root.name,'payload',len(m['files_sha256']))
PY
"$B_F/BCRProviderService" --describe-surface
"$B_F/BCRProfileTool" --verify-hardware-candidate "$B_F/candidates/unverified-four-role"
"$B_F/BCRProfileTool" --check-hardware-roles "$B_F/hardware-map.json" "$B_F/role-readiness-request.json" --hardware-output write --allow-surface-feedback
"$X_F/simulation/XTouchSurfaceSimulator" --describe
python3 -B "$X_F/verify_hardware_delivery.py" "$X_F"
```

逐条运行，不用`set -e`把预期拒绝误当损坏。完整性应B78/X53 payload匹配；candidate verifier应integrity/software_ready成立而hardware_qualified仍false；默认B readiness **预期exit3/ready:false**（默认52按钮仍preview，不能当使能/停止/按键灯）。describe与X静态checker应exit0，X为5pass。`--describe`/ProfileTool不启动MIDI，`write/allow`在离线checker仅为声明条件，不授真实发送许可。失败看本条stderr/JSON；哈希不符先报告，绝不重建或改包。

### 1.2 进程与端口

```sh
ps -axo pid=,comm= | awk '$NF ~ /(^|\/)(BCRProviderService|BCRAgentConsole|XTouchCompactApp|XTouchSurfaceHardware|XTouchSurfaceSimulator)$/ {print}'
lsof -nP -a -iTCP:18787 -sTCP:LISTEN -Fpcn
lsof -nP -a -iTCP:18788 -sTCP:LISTEN -Fpcn
```

只输出PID/可执行名，不取argv，避免记录私密参数。`lsof`无listener时exit1且无输出是正常；有listener时记录拥有者，不抢端口、不pkill。当前样例：18787/18788无listener，但PID63504/BCRAgentConsole使**设备清场前检FAIL**。请用户退出后再查。所有新宿主使用port0，实际URL/端口从ready读取；两个示例端口空闲不能证明整台电脑已清场。这里不运行MIDI self-test或端点枚举/发送。

### 1.3 只在软件里照单预演

本组可在不接设备时运行；薄Python命令存档仅组合原F executable/原SDK/包内checker及匿名pipe，不是新宿主、产品功能或底层MIDI工具。先核命令存档：

```sh
shasum -a 256 "$B_OWNER" "$X_OWNER"
python3 -B "$W/BCR2000Dev/build/i/b/rehearse_existing.py" --delivery "$B_F" --output "$DAY/F-bcr-mock"
python3 -B "$W/BCR2000Dev/build/i/b/rehearse_legacy_owner.py" "$B_F" "$DAY/F-bcr-owner21"
python3 -B "$X_OWNER" --disabled-rehearsal --evidence "$DAY/F-xtouch-disabled"
python3 -B "$X_F/verify_simulation_delivery.py" "$X_F" --evidence "$DAY/F-xtouch-simulation"
```

当前命令存档SHA：B owner `bf3689188a9970e54ffef21133e48f830740f09bbda73fb99dc0ddd3a61c1e51`；X owner `eeacc5ed16b2abd1ca00d5b8ad3f4cbcb27b001702a8e60b750f48c33a79ef53`。不符先停，按本单修订记录核对，不去重建F。

F次级目录仍是旧行为：B operator/display调用tools/list均HTTP403；X operator/display各见全部7个控制合同工具，但执行权限仍限制。**不要按H的operator5/display4目录要求验F。**

预期：B/X四fixture各88pass/0fail/197原能力skip；B原F Mock capture/verify exit0、owner21/角色拒绝精确；X原F禁设备6个采集/拒绝stage与两次owned cleanup通过，设备IO全0，diagnostics capture/verify **预期exit1/disconnected/incomplete**。X全模拟档两optional pedal未知可使诊断exit1，明确四控件subset才bounded_complete/exit0，不把未知填零。证据都在`DAY`，失败留原件、改操作单再用新目录演练，不在原输出路径刷绿。

这**不覆盖**真实BCR hardware1.4/CC67/68 raw边沿/灯/断插，或X真实输入/connected灯/断插/线上报文。F Release无安全完整硬件替身入口；不使用源码Debug binary、H binary或独立Python协议double冒充F硬件。当前旧GUI仍开不影响明确Mock/禁设备预演，但前检仍FAIL，不能继续任何现场连接。

## 2. BCR独立合同1.4（F件，现场待验）

依原F/E现场清单的事件/未知、断开换代、灯环阶段，不接Pipe。现场前检通过后接BCR USB；用户读取当前预设号，并逐地址比对F `hardware-map.json`，不切预设、不写BCL、不自动学习。第4流程旋钮的F说明写CC11是冻结旧笔误，**正确为用户通道1 CC12**；前三个CC8/9/10。

先可只打印启动计划，不接设备：

```sh
python3 -B "$B_OWNER" --delivery "$B_F" --run "$DAY/bcr14-observe" --mode sc14-default-observe --instance acceptance-bcr14 --plan
```

现场才执行：

```sh
python3 -B "$B_OWNER" --delivery "$B_F" --run "$DAY/bcr14-observe" --mode sc14-default-observe --instance acceptance-bcr14 --attended-hardware
```

父命令在内存产生三角色、经匿名stdin注入F，等待操作员TTY输入`START`后才启动hardware；缺该flag/TTY不启动。不另开一个宿主；会话内固定命令如下。凭据不打印/落盘/放环境或argv。`ready-public.json`保本次公开URL/provider_id/instance/expected；不把它当实体资格。

| 顺序/会话命令 | 用户动作与应见 | 通过 / 失败去向 |
|---|---|---|
| `status`，再`snapshot` | 确认本次source=hardware、hardware_output=observe，endpoint是目标BCR；profile bcr2000.hardware/1.4、default mapping536dde29ef12189d | 未操作前inputs未知/空，不把缺值补0；身份/档案不符或没ready看本次host.stderr.log并`stop` |
| `capture` | 看到采集开始后小幅转动指定已映射旋钮；读真实hardware事件，确认control/value/sequence，而不是旧snapshot | 当前窗口source/origin、epoch与顺序一致；unknown/断线/gap按原诊断器非零保留，不自动重试。每次采集独立capture-NNN文件 |
| `capture`（新窗口） | 拔USB，等断开，再插回；暂不动控件 | 应有断开/新epoch、旧已知值失效；缓存不冒新观测。没有实际断开证据就不算通过 |
| `repin`，再`snapshot`/新`capture` | 重新bootstrap新expected，再由用户动一次旋钮 | 不重用旧epoch/cursor；无启动/重连显示重播。任何异常先`stop` |
| `stop` | 停父命令自有Popen，确认该PID消失 | 不发退出清除MIDI；灯可能留在最后状态，不把灭灯当退出标准。停不净不再启第二宿主 |

离线复核每个采集文件（把本次公开文件名NNN换成实际序号）：

```sh
PYTHONPATH="$B_F/surface-control-sdk-1.4.0.zip" python3 -B -m surface_control_diagnostics verify \
  --capture "$DAY/bcr14-observe/capture-NNN.json" --report "$DAY/bcr14-observe/verify-NNN.json"
```

灯环阶段先确认observe已停，再新会话：

```sh
python3 -B "$B_OWNER" --delivery "$B_F" --run "$DAY/bcr14-write" --mode sc14-default-write --instance acceptance-bcr14 --attended-hardware
```

实际同时开启`--hardware-output write --allow-surface-feedback`，启动仍零发送、新epoch重pin。用户在旁刚确认后会话输入`ring64`、该条TTY输入`SEND`；应见pushEncoder.1.1对应环变化。再单独刚确认`ring0`/`SEND`到rest位置，**0不一定全灭**。公开1.4 input_sequence应不变；RPC accepted只证明传输接受，用户实灯观察另记。错灯/无灯/unknown结果立即stop，不自动补发。

## 3. BCR四角色候选在场核对（F件，不晋升默认）

只用F原候选：`$B_F/candidates/unverified-four-role`，mapping `0283a140c7e310a1`；默认`536dde29ef12189d`仍应拒绝硬件使能/停止角色。已在设备侧修好按钮是已知事实，**不是在场验证**。

| 角色 | 控件 | 既有地址与期望 |
|---|---|---|
| 使能 | button.1.1 | 用户通道1 CC67，按127、松0，momentary |
| 线速度轴 | pushEncoder.1.1 | 通道1 CC8，绝对0..127 |
| 转向轴 | pushEncoder.1.2 | 通道1 CC9，绝对0..127 |
| 停止 | button.1.2 | 通道1 CC68，按127、松0，momentary |

先运行第1节原candidate verifier。用户报预设号、逐地址/momentary一致原话；不一致就停，不在设备/文件上“修好”再验。下面对应F候选原11个供应方子阶段；其余联合链阶段交Pipe。

```sh
python3 -B "$B_OWNER" --delivery "$B_F" --run "$DAY/candidate-observe" --mode sc14-candidate-observe --instance acceptance-bcr-candidate --attended-hardware
```

本轮只允许下面两个**计划命令**，不连接设备、不运行F硬件宿主；它们只核命令路径/flags，不能计为实体阶段通过：

```sh
python3 -B "$B_OWNER" --delivery "$B_F" --run "$DAY/candidate-observe" --mode sc14-candidate-observe --instance acceptance-bcr-candidate --plan
python3 -B "$B_OWNER" --delivery "$B_F" --run "$DAY/candidate-write" --mode sc14-candidate-write --instance acceptance-bcr-candidate --plan
```

确认START和本次公开pin后，按顺序：`snapshot` → `edges-a` → `raw-a` → `edges-b` → `raw-b`。每个edges提示`awaiting_new_edges`后，用户对相应按钮**一次按下再一次松开**；raw提示`awaiting_new_raw_edges`后重新按/松一次。两份证据分开：1.4同epoch/无gap accepted true/false；Provider1原始console_events同generation连续、channel0 CC67/68恰为127/0。缺/多/错值、ignored、断代立即stop，不能用第二次按来冒充松开。raw读要owner凭据，布尔读operator；薄父命令按现成probe需要传，不把owner交给面板。

输入`stop`后新写会话：

```sh
python3 -B "$B_OWNER" --delivery "$B_F" --run "$DAY/candidate-write" --mode sc14-candidate-write --instance acceptance-bcr-candidate --attended-hardware
```

每条都用户在旁刚确认`SEND`，顺序`led-a-on`、`led-a-off`、`led-b-on`、`led-b-off`。现成F probe检查一条正确CC67/68、127/0 sent事件、1.4 input_sequence不变；用户独立答对应灯确实on/off且无错灯。默认未确认的on/off不自动发送。任一失败stop，保这次输出；不自动重试、安装候选或改资格。完成`stop`；不执行原F文档中联合teleop运行命令，由第5节与Pipe对接。

### 候选通过后怎样成为默认（仅说明，今天和明天都不改）

原map/冻结F/H不原地修改。验收之后另授权新promoted map/config：只有两条`entries[control=button.1.1/button.1.2].visualizationOnly=false`；保已核`midi.kind/channel/number`与`pressMode`，其它50按钮保持preview；config两buttonBehavior保持momentary、两轴absolute及candidate参数/assignments，不携带starter Agent/macro/reset。更新操作者管理的`--hardware-map/--configuration`路径和Pipe角色/expected pins，不把candidate-manifest的ready/hardware_qualified手改true。

由责任窗口审新证据/默认选择，另产新包：重生成hardware-control-contract/mapping_revision、新epoch、manifest/file hashes/INDEX；Pipe独立改其固定值/阶段证据。现阶段原件、预设、学习映射、现有资格声明/硬件验收文档全不改。

## 4. X-Touch独立合同1.4（F件，A层，现场待验）

先停其它X宿主，用户无手触推子、手动回A并核Factory Standard；TX1/RX2/observed114须按这台旧证据现场确认，不猜。下面命令存档只封装原F executable/原SDK，不建虚拟MIDI或新协议。**本轮只执行1.3节disabled模式，不执行这里的attended。**

```sh
python3 -B "$X_OWNER" --attended --evidence "$DAY/xtouch-A"
```

它从`/dev/tty`读`START OBSERVE`后才启动device-access enabled、无反馈许可；固定命令表如下，`events`是原始数据采集，**人工逐项核对**，exit0不是自动在场合格。

| 原E-C阶段/会话命令 | 操作者动作、应见与通过标准 | 失败看哪里/停止 |
|---|---|---|
| E-C-1 `snap` | ready sourcehardware/test_onlyfalse/1.4，link connected；初inputs/feedback未知/空；本机A已由用户确认 | 本次process-N/stdout、stderr与NN-snap.json；错身份/无ready即stop |
| E-C-2 `events`前用户依次动F1、触/松F1、转E1、按/松button1，再`events` | 本epoch全部相关事件需包含a.fader.1、a.encoder.1 scalar，a.touch.1与a.button.1分别true和false边沿，位置/触摸独立；hardware source/origin、序号连续、无gap/截页 | 不把最终false代两个边沿；B层/缺一类/断代/不全即stop，不造输入 |
| E-C-3 `mark`，用户拔USB；可`snap`记录断开 | 保存本epoch/cursor，拔插前记录；拔下应disconnected，不重用旧已知值 | 保public-cursor与各JSON；没有断开证据不算通过 |
| E-C-4 用户插回，暂不动作，再`replug` | 新epoch、connected、inputs/feedback空；原cursor必须stale_epoch；无旧目标重播 | 若有层不明重新人工核A；不是软件换层。异常stop |
| E-C-5 `displays`，TTY `START DISPLAYS` | 停旧observe、另起带allow-surface-feedback宿主；启动仍零发。用户保持A并转E1取得**新代次A输入证据** | 不复用旧进程证据；日志/ready没清理不启下一进程 |
| E-C-6 `button`，TTY `SEND BUTTON` | 用户在旁刚同意，本次a.button.2 indicator on；应亮A第2灯，用户实物观察另记 | 错灯/无灯/unknown立即stop，不试别的灯协议 |
| E-C-7 `ring`，TTY `SEND RING` | 再次刚同意，本次a.encoder.1 value13；应见第1环变化，原F为样式+数值两typed消息 | 多消息中途失败可能unknown，不自动重试 |
| E-C-8 `reject` | 仅请求合同禁止的fader feedback，应unsupported_feedback；不发送电机探针/PC | SDK/host拒绝证据不等于物理抓包0；若接受意外反馈即stop |
| E-C-9 `stop`（任一步失败也直接此步） | 只停本次Popen；ready删除，退出不发清除MIDI | 无法证停净不启动新writer；必要时用户物理断USB |

现场“无电机与换层命令”依据：原F headless闭合输出词表不能编码motorCC/PC，软件单元/禁设备检查保持；用户记录除了自己的手动按A/推动之外是否出现自行运动/切层。**没有报文级主动抓包工具就不填写“实测motor_cc=0/PC=0”**，不运行旧源码field.py的常量0当实测，不加电机/PC探针。若设备不是已核Standard/RX/协议或有自动动作，立即停止，不能用灯接受推断安全。

## 5. 与Pipe联合：只做到“宿主已就绪”交接点

Pipe平台、部署/工位/业务/lease/Root流程、实际motion归零判定及其停止链由Pipe自己的操作单负责。本单不启动它们；设备显示命令不等于Mock实际运动。到本节前停止第2–4节所有独立父命令，确认owned PID结束。**联合宿主和consumer必须由同一个可信Pipe父进程管理内存凭据、真实继承FD**；不能在另一个shell把同一数字当作FD，也不能用ready传secret。对方操作单/接线未提供、层未确认时不开始联合动作。

### 5.1 BCR Provider1流程（owner21，不是SC1.4）

既有Pipe模板原启动命令如下；只在它真正拥有的owner匿名pipe已接到stdin后执行，不能把三角色JSON喂给`--token-stdin`：

```sh
"$B_F/BCRProviderService" --source hardware --hardware-output write \
  --hardware-map "$B_F/hardware-map.json" \
  --configuration /Users/ethan/Documents/RobimPipe/configs/controller_flow.f-final.host.json \
  --port 0 --token-stdin
```

这是在Pipe父进程中作为子进程执行的完整argv；owner纯64字节+EOF通过Popen.stdin匿名pipe，不带命令参数值。若先observe，只把write改observe，仍不注册SC7；真正联合反馈前停observe、fresh write会话。**不使用B薄owner的未带保护配置legacy示例冒充联合就绪。** 实际保护文件SHA `2c3b1b3ceae68241dd1b9495dc310ac5e7fe1122e4ee464f10b9d4db2a3e1114`，general.1..4 agentWritable=false/externallyProtected=true/step1，general.5..7可写/step1。没有该正确保护配置就不ready。

不能加`--hardware-profile`、`--surface-instance-id`、`--allow-surface-*`，否则owner21变28，与当前Pipe schema4 `surface:false,console:true`严格目录不匹配。写灯需要write策略**和**legacy parameterWrite授权（默认允许、不能留`--read-only`）；SC的`--allow-surface-feedback`不适用于这个console-only模式。owner用于legacy读/状态反馈；secondary不能调legacy，不把owner给状态面板。

供应方确认本次完整`provider.ready` JSON中sourcehardware、hardware_outputwrite、URL、provider_id、正确映射/保护参数与owner目录21。将**首条完整JSON**保存到公开ready文件，不传混有后续日志的整个process.log。交给Pipe：F路径/M1、url与实际端口、provider_id、ready文件、capabilities console=true/其余false、上述host配置哈希；Pipe填本次`mcp_url`/`expected_provider_id`/自有Mock deployment等，不照抄18787或占位字符串。

流程控件已一致：pushEncoder.1.1/.2/.3/.4→general.1/.2/.3/.4，CC8/9/10/**12**；显示general.5/.6/.7→pushEncoder.1.5/.6/.7，CC13/14/15、参数范围0..100。旋钮不是按键；不由供应方MCP将四命令参数归零/触发，物理动作及阈值按Pipe当前清单。供应方不操作平台步骤。

### 5.2 SC1.4遥操宿主（同一父进程的匿名角色JSON）

BCR用已核F candidate map/config、源hardware、显式hardware-profile/instance、port0、三角色stdin；有显示才write+allow-surface-feedback。既有完整argv（公开实例可由本次owner选，但必须同时交给consumer）：

```sh
"$B_F/BCRProviderService" --source hardware --hardware-profile \
  --hardware-map "$B_F/candidates/unverified-four-role/candidate-hardware-map.json" \
  --configuration "$B_F/candidates/unverified-four-role/candidate-configuration.json" \
  --surface-instance-id acceptance-bcr-candidate --hardware-output write \
  --allow-surface-feedback --port 0 --surface-client-tokens-stdin
```

X-Touch既有完整argv：

```sh
"$X_F/XTouchSurfaceHardware" --device 'X-TOUCH COMPACT' \
  --transmit-channel 1 --receive-channel 2 --light-protocol observed114 \
  --port 0 --surface-client-tokens-stdin --allow-surface-feedback \
  --ready-file "$DAY/pipe-xtouch-ready.json"
```

这些现场命令同样由Pipe现有父进程实际接stdinJSON后启动，不能直接在空stdin的shell开着等。`owner/operator/display`恰三个互异64lowerhex，整个JSON<=512B+EOF；另给consumer的display FD只是单个64原始字节、不换行，必须每个child真实pass_fds继承。F不支持H新displays数组/独立额度，不向F传H新参数。

BCR公开ready没有X式surface_control.expected：交URL/provider_id与owner选定的instance，consumer认证discover取epoch/profile/mapping；candidate必须0283a140c7e310a1，默认536dde29ef12189d仍不具两按钮角色。X从ready的surface_control.expected取instance/epoch/profile/version/mapping，再与认证discover逐字段比；ready不是当前物理层证据。operator在hardware不能inject/renew，display只SC反馈；owner只在供应方原raw/显示probe需要legacy核对时受控使用。

**当前层对接差异必须明确处理：**供应方第4节是A；当前Pipe真实角色/生成器是`b.button.1,b.fader.1,b.encoder.1,b.button.2`及B反馈。保现有Pipe映射时，联合B阶段需要先停A独立宿主、用户再次确认无手后**手动选B**、新宿主取得本代次B输入，再按既有Pipe B层清单。若对方选择全程A，由Pipe窗口自己选/审A角色文件；供应方不改角色、不用软件PC“修正”。两操作单确认同一阶段的层以前，不进入联合遥操作；不把起始手动回A默认为整天的B角色已经可用。

到“宿主已就绪”需双方复述：固定F路径/hash、自己进程PID/出生身份、实际URL/port、B provider_id、SC actual instance/epoch/profile/mapping、对应层新输入证据、显示权限状态、token角色与真实私有FD接线、停旧writer已完成。Pipe当天操作单未提供时只记录这些接口，**不宣称联合接线已照单走通**。

## 6. 可选H合成状态面板（独立占设备，不换Pipe固定值）

所有F writer已停后才可另选H；明天可选，不是F必过项。I仅安全模拟演练：

```sh
H_B="$W/deliveries/bcr2000-surface-1.3-be3d29f"
python3 -B "$H_B/diagnostics/verify_status_panel_demo.py" --artifact "$H_B" --output "$DAY/H-bcr-panel" --simulation-only
```

应4case通过（3真实CLI+1明确SDK数据时钟progress），cleanup_failed0，stale exit1是清除成功后的源失鲜，不是硬件/实时Hz资格。X的H CLI只对已正确拥有的H宿主，用其原SDK（不要用F ZIP）：

```sh
H_X="$W/deliveries/xtouch-surface-1.4-4796b37"
PYTHONPATH="$H_X/surface-control-sdk-1.4.0.zip" python3 -B -m surface_panel_demo \
  --url "$H_URL" --instance-id "$H_INSTANCE_ID" --token-fd "$H_DISPLAY_FD" \
  --mapping compact --source hardware --hz 1 --duration 15
```

H_URL/H_INSTANCE_ID来自该H现有owner ready，H_DISPLAY_FD由同一可信owner新建继承，不能拿F的FD或自己填数字。B H实体演示必须显式候选/组1、write+显示权限；默认B按钮不具fresh灯资格应零写拒绝。X须当前层A真实输入。两台每次开始显示前都需人在旁刚确认，包含演示结束的既定清除；只合成关节/车速/转向/阶段，不写input/renew/reset。正常结束/中断/源停止后数值rest、新鲜灯off；数值0不保证所有样式全灭。默认CLI不直连GUI，这一已知限制不在I修复。

## 7. 失败与停机速查

- 任何灯错/无灯、unknown写结果、层不明、event_gap、旧epoch、错误身份：停止后续发送，留这次结果；不自动重试/改预设/试协议/手动改qualified。
- 所有薄父命令只停止自身Popen；先`stop`，Ctrl+C也走owned finally。联合进程由Pipe已有owner按PID birth/PGID停止；身份不符拒绝，不用pkill，不删除未知ready。停不净就不启动另一个writer，用户可物理断USB。
- 宿主生命周期本身零发送，故退出不保证灯灭。仅有明确已授权的客户端off/rest动作可发；出错不能自动发一串清零“补救”。
- 退路是停止/观察模式、保留证据、回到显式软件Mock演练；Mock成功不能补记实体通过，更不能连真实机器人试。

## 8. 本轮证据与未完成项

完整库存/可执行只读核对：`reports/I_A_PREP.md`、`build/i/a/`；B逐命令：`reports/I_B_PREP.md`、`BCR2000Dev/build/i/b/`；X：`reports/I_C_PREP.md`、`build/i/c/`；静态Pipe对接：`reports/I_PIPE_CHECK.md`。本单是统一修订稿；合稿后还要按第1节安全命令组再次从新目录完整走一遍，结果另档，不拿此前零散执行冒充照统一单。

当前必留风险：旧BCR GUI须用户退出；F默认按钮不可用、候选设备端修复未在场验证；X手动A/联合B阶段边界与RX/灯协议须核；完整F实体替身演练不可完成，明天相关步骤是首次真实验证；同名端点/缺输入/错灯不猜测；Pipe当日操作单/实际FD接线和A/B选择仍待对方确认。本轮不修H10六失败格、Kit抽取/选仓、FIFO慢读边界或CLI/GUI限制，不改合同/依赖/CI结构。


## 9. 合稿安全演练已完成（2026-11-16；不代现场结论）

第8节所要求的合稿安全组现已执行。B最终全文执行版SHA `e2b8231217e7e0feef71e82acd84eaee071a290b1a25f5e89bcbb8d9ebfb03a7`；新DAY `build/i/day-records/20261117.fSDi6l`，两条F Mock与三个plan各一次rc0、四fixture88/0/197、owner21、两自有PID66769/66797已退出。逐命令和原文快照在 `BCR2000Dev/build/i/b/unified-sheet-confirmed-fSDi6l/`，报告 `reports/I_REHEARSAL_B.md`。

C执行版SHA `ca0b9b3e0c2e8b1f6f3b7465183c18f173fd8643ae45d6827a458cb08b6d41ae`；其第1.3两条C命令和第4节在随后合稿中没有改变。新DAY `build/i/c/unified-sheet-20261116-il8pkjj2`，两条命令各一次exit0；禁设备6stage、两owned cleanup、逐字段deviceIO全0；F模拟88/0/197。原件与命令块对照在该DAY，报告 `reports/I_REHEARSAL_C.md`。最后仅增补F目录行为与本结果附记，所有实际执行的shell命令块不变；根另保存最终命令块等价证明，不要求为纯结果附记重跑。

修订保留：初稿legacy脚本命名参数静态核对后改为其真实positional参数（坏命令未执行）；补明确B第3两条plan；文案修订期间B的DocSHA守卫在任何命令前停止，原失败与零执行目录保留，确认最终e2b后在另一新目录一次完成五项，不重试产品失败或覆盖旧输出。C未因B文案变化无关重复。

**当前设备清场仍FAIL：旧BCR GUI PID63504未由本窗口退出。所有真正connected的实体输入/灯/拔插及联合FD/平台链仍NOT_RUN；不是“整天全部阶段已演练”。** 现可确认的是F原工件完整、能加载、明确Mock/禁设备/只读路径可按单运行。F/H文件未改，无新Source提交、依赖或CI结构调整。本单列出的现场正例、用户观察与双方交接，必须明天在满足前置条件后取得新证据。
