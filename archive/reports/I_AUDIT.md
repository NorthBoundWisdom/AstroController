# I 轮独立只读审查（2026-11-16）

范围：`prompts/I-MAIN.md`、`reports/ACCEPTANCE_DAY.md`、`I_A_PREP.md`、`I_B_PREP.md`、`I_C_PREP.md`、`I_PIPE_CHECK.md`；对照原 F README、候选 manifest/probe、`build/e/bcr-attended.json`、`build/e/xtouch-attended.json`，只读查看两份薄父命令与 C 统一操作单演练原件。没有运行测试、供应方/Pipe 程序、SDK、设备枚举或任何实机操作；没有 fetch、提交、修改产品/操作单/交付件/Pipe。独立哈希复算仅使用标准库读取文件。

## 结论与必要限制

当前稿作为**待现场执行、明确有前置条件的供应方操作单**可以接受，未发现须改产品才能进行明日 F 验收的阻塞。它不证明已完成全部照单硬件演练或联合接线：旧 BCRAgentConsole PID63504 使清场前检仍 FAIL；F Release 没有可安全锁定的完整硬件替身入口；connected 输入、按钮 raw 边沿、真实拔插、灯与实际线上报文仍 NOT_RUN；Pipe 当天操作单、共同父进程 FD 接线及联合 A/B 选择仍待确认。不能在最终汇总把这些条件改写为通过。

审查时当前操作单 SHA 为 `dff318af86a7518b8ab9474fb03a1d35e30716d655535b83833a368ba1c00502`。第8节仍写合稿后的安全段统一演练待完成，B 正在补其原件；本审查不提前签收尚未返回的最终演练，也不要求再跑完整硬件。若最终稿仅补记录/状态，应引用实际执行稿与命令范围，不能仅以新全文 hash 推断所有新命令已执行。

## 固定件、角色与两种 BCR 模式

独立复算 F B 顶层 manifest `6732f0a2ba7cffee40b1fc2bbede0124951eba27c8cb14b5f7e4feaf53930da5` 及78声明 payload、F X 顶层 `dc557b60b3f725b2d42fbeef3063ad5b417e2f65c047a1c1dbc6eb0ad9c342a7` 及53声明 payload，全部相符。A 报告的133唯一磁盘文件与242次重复覆盖哈希比较有明确区分；21目录/21登记与当前来源、构建时 local-unpushed 标签亦分开，未要求改冻结包。原 F 来源 e6152d7/1fc23c5、共享8388873；当前 main CI 和 H 可选演示不代替 F 来源。

操作单正确将 Provider1 流程的 owner21、console-only/surface:false 与 SC1.4 的 owner28/显式 hardware-profile 分场。联合 Provider1 argv使用 Pipe 自有保护配置；general.1..4 不可远程写且 externallyProtected，general.5..7 供反馈；不能拿 B 薄 owner 未加载该配置的 legacy 演练当联合就绪。SC硬件显示仍要 write 策略与 allow-surface-feedback，display 不取得 legacy 或实体输入权限。

F目录事实由 B/C 实际报告保留：B secondary `tools/list` 返回403，X operator/display 都列出7工具；不是 H 的5/4过滤目录。建议在统一操作单1.3或5.2补这一句，避免现场按 H 目录误判 F。此为最小文档澄清，不是要求变更 F 权限或工具。

## 可复制命令与凭据继承

独立核 B owner SHA `bf3689188a9970e54ffef21133e48f830740f09bbda73fb99dc0ddd3a61c1e51`、X owner `eeacc5ed16b2abd1ca00d5b8ad3f4cbcb27b001702a8e60b750f48c33a79ef53`，均与操作单相符。两者只启动固定 F executable/原 ZIP；内存生成角色记录，宿主 stdin 是私有 PIPE，子 probe/CLI 每次新建 pipe、写64原始字节并关闭写端、真实 `pass_fds` 继承。没有把跨 shell 同数字当有效 FD，也没有导出/打印凭据来连接联合进程。写操作另有 TTY 刚确认；生命周期不靠清灯掩盖安全边界，unknown不重试。

第5节 argv明确依赖 Pipe 既有可信父进程实际接 stdin/consumer FD，不是拿去空 stdin shell直接执行的独立启动器；缺其接线不开始联合动作。公开 ready仅传URL/实际端口/provider_id或SC expected，不携 secret；B首行完整JSON、X独立ready文件的形状有区分。H可选硬件示例同样依赖现有 H owner提供真实 FD；没有现成拥有者接线则跳过可选段，不能填一个 FD 数字冒充演练，也不需为可选段扩建 broker。

## 原现场动作、就绪与证据范围

B候选显式选择原 F map/config，CC67/68各自127/0 momentary；1.4 boolean edges 与 Provider1 raw 需各自新窗口，不能互代；按键灯on/off逐条确认、transport accepted与人眼观察分开。取消稳定ID仍pushEncoder.1.4，以已核 F hardware-map 的用户通道1 CC12为准，冻结 handoff 的CC11不被改写。默认52按钮仍preview，候选软件就绪不等于硬件资格，验收后晋升说明没有要求今天/明天修改预设、map或qualified。

X独立阶段先用户手动回A、所有手离推子；当前Pipe角色实际为B，联合阶段必须另停旧writer、用户手动选B并取得新代次B输入，或由Pipe自己审定A角色，不以A证据冒充B。TX1/RX2/observed114只按已有该台记录待现场核，不猜协议。推子位置与touch分别读取，touch/button分别核press/release；新epoch/unknown/旧游标拒绝与显示会话重启分别列出。原headless词表不表达motorCC/Program Change；无抓包则不能填写“实测0”，旧field.py常量0亦不算证据。

C 统一操作单原件 `build/i/c/unified-sheet-20261116-il8pkjj2/` 已只读核：两条安全命令 exit0；disabled六stage通过，两owned进程return -15且ready移除，24/11 audit rows各10类device_io全0；simulation四fixture合88pass/0fail/197能力skip。diagnostic capture/verify预期exit1/disconnected/incomplete，不变成实体通过。该执行稿SHA `ca0b9b3e0c2e8b1f6f3b7465183c18f173fd8643ae45d6827a458cb08b6d41ae` 与上述当前稿差异仅为新增B候选两个plan块，C两条命令没有改变；不能因此宣称C执行过B新plan。C原件自己明确 physical_precheck FAIL、connected_input_light_replug NOT_RUN，结论可信。

I_PIPE_CHECK 对公开固定值、保护配置、schema4、CC12和B角色的核对不假装执行Pipe。缺 `handoff/ACCEPTANCE_DAY.md` 已列为未对接，不以当前业务模板的占位URL/provider_id/deployment当ready。H可选合成面板、6个H10失败格、Kit方案、FIFO慢读及CLI/GUI限制均保留原范围，不因明日验收另开功能或重建F/H。

这是独立只读的软件准备审查，终审与用户的明日现场验收仍独立进行。

## I 最终限定接受补记（2026-11-16）

已只读核 `I_REHEARSAL_B.md` 与 `unified-sheet-confirmed-fSDi6l/{commands,summary,cleanup}.json`：同一e2b执行稿在新目录五条安全命令各rc0，前两条实际运行原F Mock，后三条只打印plan；88pass/0fail/197能力skip、owner21，owned66769/66797均gone。与前述C两命令安全演练共同构成操作单支持子集通过，不能覆盖现场命令或未加载Pipe保护配置的联合模式。最终稿SHA `298a62d7806b34b2d4d9be295332545048d0dc3c05fcbbf77cfcd10821dccde1` 已独立复算；B执行稿17个shell块、C执行稿16个shell块均逐块保留在最终稿，目录403/7澄清与§9结果附记不要求再次运行相同命令。§9明确覆盖§8待补记录的状态，没有把硬件未演改绿。Pipe I节1178–1214的整段旧prefix与追加后全文SHA亦独立复算相符。

结束身份原件为A832/B9fc/Cec64，均main、0/0、clean；C精确ec64的package运行43833679881最终success，created→updated146秒。I-MAIN同时保留同SHA此前package failure320秒及本窗口未修/未重跑的事实，未以最新成功抹掉失败；最新源码CI不是F实体资格。**限定接受I准备资料和已执行的软件安全子集；清场仍FAIL，所有connected实体及联合FD/平台链仍NOT_RUN，明日须在既有前提满足后由用户和终审者取证。** 本补记没有运行测试、产品、Pipe或设备，也没有修改操作单/产品/交付件。
