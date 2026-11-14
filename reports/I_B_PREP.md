# I-B 供应方准备与当天操作单草稿

本稿只收既有F现场清单；明天主件为F最终包，H be3仅可选合成状态面板。I轮不启动真实硬件、不枚举物理MIDI、不opt-in、不改包/映射/资格/硬件验收。等待监督统一 `ACCEPTANCE_DAY.md` 后，再严格照其安全部分演练一次。

## 已完成状态与边界

- B main已ff-only到 `9fc56ae57fe4883af3e0d883d71271cfea9ea0f3`，与origin相同、clean。新增39929f1/9fc56ae只涉及CI、Python测试及transport checker文件，未见产品/合同/映射/SDK文件改变。更早common capture导出格式确有扩充，不从文件范围声称整棵源码所有对外行为完全相同；明天不以新main替换F。
- 精确push CI43827456219三job success，07:57:19→07:59:46Z整147秒；同SHA cold dispatch43827766866三job success，07:59:55→08:02:17Z整142秒。原JSON `BCR2000Dev/build/i/b/ci-{push,cold}-9fc.json`。本轮不修CI。
- F M1 `6732f0a2ba7cffee40b1fc2bbede0124951eba27c8cb14b5f7e4feaf53930da5`，78声明成员全匹配；M2 `1341a255dc1284ef72da46d1e8c6786f7a42eb9cf5e2821728e9963599f1d9eb`。H be3 M1 ba77580…527bb、89声明成员匹配。`build/i/b/package-integrity.json`。
- **真实自检不通过项**：旧BCRAgentConsole实例PID63504仍开。I轮不自动停它；设备连接前由用户正常退出并复核。自己的F Mock过程结束后会停自身PID。不能写“环境已清空”。
- **F Release硬件替身缺口**：无Debug假设备支持、无`--no-device-io`、无CLI端点ID锁定；硬件启动自动解析原生端点。包内虚拟self-test会枚举MIDI且不能把F锁到只owned IDs，故本轮不运行，不新造低层发送。F真实硬件1.4/候选raw边沿/灯/断重连链没有可安全完整替身入口，明确未演练；不能拿Mock1.3或独立SDK double充当F硬件证据。

## 一次性变量与不接设备预检

新终端执行（路径均是现有工作区，凭据此处不存在）：

```sh
cd /Users/ethan/Documents/AstroController/BCR2000Dev
F=/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-e6152d7
H=/Users/ethan/Documents/AstroController/deliveries/bcr2000-surface-1.3-be3d29f
DAY=$(mktemp -d /private/tmp/astro-acceptance-b.XXXXXX)
ps -axo pid=,comm= | awk '$NF ~ /(^|\/)(BCRProviderService|BCRAgentConsole|XTouchCompactConsole|XTouchHardwareService)$/ {print}'
lsof -nP -iTCP:8787 -sTCP:LISTEN
```

通过：无未知宿主/图形程序占设备；如输出63504/BCRAgentConsole，用户退出后重查，不能自动kill别人进程。关闭BCR GUI、旧Provider、BCL/厂商编辑器、MIDI监视/探针、DAW等可能写同设备的程序；**每设备只一个写入者**。本检查不枚举MIDI，不能单凭ps证明所有系统MIDI占用已经清空，仍要操作者确认。8787占用时不抢占，全部本轮宿主用`--port 0`，从ready取实际空闲端口。

```sh
python3 -B - "$F" <<'PY'
import hashlib,json,sys
from pathlib import Path
p=Path(sys.argv[1]);expected='6732f0a2ba7cffee40b1fc2bbede0124951eba27c8cb14b5f7e4feaf53930da5'
assert hashlib.sha256((p/'manifest.json').read_bytes()).hexdigest()==expected,'F manifest pin mismatch: STOP'
m=json.loads((p/'manifest.json').read_text());bad=[n for n,h in m['files_sha256'].items() if hashlib.sha256((p/n).read_bytes()).hexdigest()!=h]
assert not bad,('F member mismatch: STOP',bad)
print({'manifest_pin_matches':True,'members_verified':len(m['files_sha256']),'hardware_qualified':False})
PY
"$F/BCRProviderService" --help
"$F/BCRProviderService" --source hardware --hardware-profile --hardware-map "$F/hardware-map.json" --describe-surface
"$F/BCRProfileTool" --verify-hardware-candidate "$F/candidates/unverified-four-role"
"$F/BCRProfileTool" --check-hardware-roles "$F/hardware-map.json" "$F/role-readiness-request.json" --hardware-output write --allow-surface-feedback
```

这些命令不打开设备。最后一条**预期exit3/ready:false**：默认52按钮仍visualizationOnly，不能充使能/停止或按键灯。候选完整性应integrity_valid/software_ready:true，但ready/hardware_qualified:false。失败看本条stderr/JSON，停止，不改字段绕过。F冻结handoff手写CC11是已知错文，**以原hardware-map和已有G澄清为准：取消pushEncoder.1.4=用户通道1 CC12**；前三个8/9/10。

## 凭据与薄进程owner（供现场；I只跑plan）

`build/i/b/owned_f_session.py`只是现有F Popen/SDK/probe命令的父进程编排，非产品/新诊断器，无MIDI/虚拟发送API、无broker/socket/eval。它在内存产生三role，F stdin为专用匿名JSON pipe，子probe有独立私有stdin或FD。日志先在内存查秘密，再落无secret文本；不输出token。硬件分支必须`--attended-hardware`且operator TTY输入START；每条灯/灯环写另须本条前输入SEND。I轮绝不执行该opt-in分支。

脚本SHA文件 `build/i/b/scripts-sha256.json`；owner当前SHA `bf3689188a9970e54ffef21133e48f830740f09bbda73fb99dc0ddd3a61c1e51`。修改命令草稿若导致SHA变更，应重新记录给监督，不能把薄编排冒F可执行。

所有session互斥：上一owner输入`stop`（或Ctrl+C，只停自身Popen）并确认其PID消失，再起下一场；若留下显示值，停止进程本身不保证清零，先按既有独立清除动作确认后再停。未知写结果不自动重放。

## B1：F合同1.4独立验收（现场待验，I未完整演练）

先仅plan核复制路径，不启动硬件：

```sh
python3 -B build/i/b/owned_f_session.py --delivery "$F" --run "$DAY/bcr14-observe" --mode sc14-default-observe --instance acceptance-bcr14 --plan
```

联合验收当天、用户在场授权后，才将`--plan`替换为`--attended-hardware`（以下命令**本轮不执行**）：

```sh
python3 -B build/i/b/owned_f_session.py --delivery "$F" --run "$DAY/bcr14-observe" --mode sc14-default-observe --instance acceptance-bcr14 --attended-hardware
```

实际F参数为`--source hardware --hardware-output observe --hardware-map F/hardware-map.json --port 0 --surface-client-tokens-stdin --hardware-profile --surface-instance-id acceptance-bcr14`。ready必须source=hardware/hardware_output=observe；owner目录28（既有21+显式SC7），client discover source=hardware、bcr2000.hardware/1.4、default mapping536dde29ef12189d。执行器打印/保存的ready-public只含URL/provider_id/contract expected等非秘密；`status`核实际source/destination身份，由用户确认是目标控制台。

按owner提示输入既有动作：

| 动作/完整输入 | 操作者动作 | 应见/通过 | 失败/停止 |
| --- | --- | --- | --- |
| `snapshot` | 先不碰控制台 | 未观测控件不得制造初值；已有已知值须能对应真实新硬件事件；不把业务默认值当device input | 看probe输出unknown_input_count、link与原journal；异常stop |
| `capture` | 捕获窗口内转一个顶部旋钮 | 包内只读diagnostic捕获硬件accepted事件，ID/value/epoch/sequence连续；每次独立`capture-NNN.json`/report及argv/返回码保留 | 退出1表示未知/断线/gap/未观测，非自动判全通过；退出2是结构/配置错，stop |
| `cancel-read` | 等awaiting_new_cancel_CC12，组1第4旋钮转一次 | Provider1 console_events同generation完整新页，sourcehardware/channel0/CC12；不是CC11，不解释为Pipe动作已执行 | 无新CC12/断代/gap即stop查预设/映射 |
| `capture` | 单独一次拔USB，再插回 | 旧窗口非零退出或会话失效应保留，旧expected不能继续使用 | 不自动重试、不要静默忽略gap |
| `repin` 后 `snapshot` | 插回后尚不操作，再新转一次 | 新epoch区别旧；inputs旧值清掉/未知，重新收到新硬件事件才成为已知；不得旧输入重放或重新武装 | 不符合则stop |

observe绝不输出灯/灯环。它不是完整物理stop证据，只是供应方观测。未知数量未必全控件：若设备自发上报，必须用新硬件journal解释，不强行要求全部空。

停observe后，启动独立write场（同样本轮不执行）：

```sh
python3 -B build/i/b/owned_f_session.py --delivery "$F" --run "$DAY/bcr14-write" --mode sc14-default-write --instance acceptance-bcr14 --attended-hardware
```

参数额外同时含`--hardware-output write --allow-surface-feedback`，每次新epoch重新pin。在场刚确认后输入`ring64`，观察pushEncoder.1.1对应灯环到64；再独立刚确认`ring0`，应到约定rest位置（**0不等于全灭**）。输入序号不变、只有显示反馈，transport accepted不等于实灯已确认。失败立即stop，保日志，不新增设备预设/BCL操作。退出/重连本身不重发旧显示。

捕获后离线核对（把NNN换成owner刚打印的实际数字；此路径不是凭据）：

```sh
PYTHONPATH="$F/surface-control-sdk-1.4.0.zip" python3 -B -m surface_control_diagnostics verify --capture "$DAY/bcr14-observe/capture-NNN.json" --report "$DAY/bcr14-observe/verify-NNN.json"
```

未知、断线或gap所致exit1必须保留为该窗口真实状态，不能当完整实体通过；只在实际动作/证据符合该小阶段时签小阶段。

## B2：四角色候选（现场待验）

仍先用户读当前预设号，与candidate CC8/9、67/68及momentary127/0比对；不切模式/不写预设。否或拿不准即停止。

```sh
python3 -B build/i/b/owned_f_session.py --delivery "$F" --run "$DAY/candidate-observe" --mode sc14-candidate-observe --instance acceptance-bcr-candidate --attended-hardware
```

仅显式选包内candidate map/config（不改默认），预期mapping0283a140c7e310a1。`snapshot`，再依次`edges-a`、`raw-a`、`edges-b`、`raw-b`；每次等原probe的awaiting marker才让人按下并松开一次。a=button.1.1/用户通道1 CC67，b=button.1.2/CC68。boolean accepted true/false与Provider1 raw127/0是两套独立证据，不能互代；同epoch、无gap、无ignored/重复/缺失。旧probe只有两个按钮，不增加第三角色或新验收项。

停observe，另起write：

```sh
python3 -B build/i/b/owned_f_session.py --delivery "$F" --run "$DAY/candidate-write" --mode sc14-candidate-write --instance acceptance-bcr-candidate --attended-hardware
```

每个动作都须刚确认在场：`led-a-on`→人观察并记录→独立确认`led-a-off`；再b同样。包内f_candidate_probe display使用owner凭据，因为它同时核Provider1 raw sent，要求仅CC67/68一条127/0、input_sequence不变；物理灯on/off原话另记。I没有按这些硬件命令发送，也不能由SDK double当通过。

## B3：与Pipe联合只写供应方半边

**先分清模式，停旧host再起新host。** 不改Pipe固定文件；它的实际deployment/平台/phase由Pipe操作单负责。

### Provider1实体流程：owner21，与当前schema4配置匹配

```sh
python3 -B build/i/b/owned_f_session.py --delivery "$F" --run "$DAY/pipe-flow-observe" --mode legacy-observe --attended-hardware
```

实际F参数：`--source hardware --hardware-output observe --hardware-map F/hardware-map.json --port 0 --surface-client-tokens-stdin`。**不能加**`--hardware-profile`、`--surface-instance-id`或`--allow-surface-*`，否则显式注册SC7、owner变28，与Pipe `surface:false`严格目录不匹配。

流程需要反馈时，先停observe再用`--mode legacy-write`新session。灯写的条件是**write策略+legacy parameterWrite授权**（默认允许；不要留`--read-only`），不是绕过显示授权；SC1.4才另需`--allow-surface-feedback`。受保护参数仍不可写。Pipe flow读/反馈使用owner credential，operator/display secondary不能调legacy get/set_parameter/console_events。F Mock已实测三role stdin+console-only owner21。

交给Pipe的非秘密信息：`ready-public.json`实际`mcp_url`、`expected_provider_id`、PID、artifact路径与M1 pin、capabilities={console:true,robot:false,chassis:false,surface:false}。例子18787与旧expected_provider_id必须换为本次ready；Provider1没有SC instance ID，身份用实际provider_id。角色凭据只由**Pipe原父进程**在同内存/匿名FD交其子客户端，不能跨终端复制secret。本薄owner示例不新建secret broker；联合执行由Pipe原父进程复用相同F argv与文档stdin模式并启动consumer。不得把token写ready、环境文件、命令行或报告。

### SC1.4独立/遥操作：owner28

采用B2 candidate-observe / candidate-write的参数场次；后者显示须write+allowfeedback；移交除URL/provider_id外还有actual `expected.instance_id`（即指定acceptance-bcr-candidate，经discover确认）、epoch、profile1.4、mapping0283...及candidate manifest/hash/roles。operator只读硬件事件，不能远程inject/renew硬件；display仅SC feedback。Pipe原父进程统一起host和consumer并提供roles FD。原默认按钮仍不能用于使能/停止，不能改surface:false来绕过当前Flow strict pin；两类流程分场。

供应方只到host ready+角色/固定值核对处，双轴归中/按住使能/小幅位移/松手-stop/独立stop-button/拔线-stop与平台actual归零、lease撤销由现有联合Pipe清单执行。目标只能自有Mock，无真实底盘/机械臂。

## B4：H可选状态面板

必须先停止所有F writer；H不让Pipe改固定值。I安全排练只用包内命令：

```sh
python3 "$H/diagnostics/verify_status_panel_demo.py" --artifact "$H" --output "$DAY/H-panel-mock" --simulation-only
```

已验证4case：3真实CLI(normal/stale/SIGINT)+1明确SDK-progress，不混称4个CLI。合成数据非实机/平台actual资格。若明天选H硬件演示，原H现场清单要求显式candidate、组1、write+allowfeedback、display角色与每发送步骤刚确认；默认F无按钮fresh灯应拒绝，不改预设/资格；I没有演练此硬件分支。

## 后续晋升默认：这里只说明，不执行

验收后另授权新map/config：仅button.1.1/button.1.2条目的visualizationOnly=false；保已核midi.kind/channel/number与pressMode，其他50按钮保持preview；config按钮保持momentary、两轴absolute及candidate四参数绑定，不带starter Agent/macro/reset。更新operator startup --hardware-map/--configuration和Pipe角色/pins；新host/package重生成hardware-control-contract/mapping_revision/epoch/manifest/INDEX。**本轮和明天现场都不改**；不把candidate-manifest ready/hardware_qualified手改true，不覆盖F/H。

## 演练原件与不足

`build/i/b/f-rehearsal-complete/commands.json`为每条真实argv/返回码/stdout/stderr（raw先内存排秘密）：F exe offline+真实Mock，四fixture88/0/197、catalogue、diagnostic capture/verify通过；F secondary tools/list按原F精确http403，不能套H operator5/display4预期。`f-legacy-owner21-exact-scope`为F真实Mock default21+owner general.1..4写读归零，secondary legacy精确http403。`SDK-PARTIAL-NOT-F-HARDWARE`仅既有F独立SDK double，覆盖未知/两按钮boolean/逻辑feedback/断代重置，**不是F hardware exe、无raw console_events/MIDI灯/双门策略**。`h-panel-simulation-only`4case通过。

保留两次编排错误：first把匿名FD占位符写成字面路径导致checker exit2；第二漏F SDK rpc的必填params导致Python TypeError。仅修薄编排命令后完整一次走通；不改F/断言/超时，不把编排失败说成产品缺陷。没有在场答复/物理灯/链路证据；必须联合现场完成。
