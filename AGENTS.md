# AstroController 工作区指导

更新：2026-11-18（当前状态）。监督维护。[完整归档](reports/AGENTS_ARCHIVE_2026-11-13.md)非现行规则；索引省略的技术细则仍按归档同编号执行，历史排期/授权不延续，新决定优先。

## 目标与边界

本工作区建设一个控制台平台：把虚拟或真实的控制台变成业务系统可以安全使用的操作面，第一个消费方是RobimPipe。最终架构与演进顺序见[ARCHITECTURE.md](ARCHITECTURE.md)，现状与待办见[TODO.md](TODO.md)。

不变的边界：通用合同在供应方、业务映射在消费侧；来源显式区分simulation与hardware，模拟不冒充实体，远程不能注入实体输入、不能让机构运动；不连接真实执行器（真实底盘/机器人需执行端独立安全评审）。Pipe五子仓永久只读，仅其根ASTROCONTROLLER_{TODO,ISSUES,DEV_GUIDE}.md可写，不改PLAN/TODO/子仓文件/pin。Pipe根目录是文档仓库PipeRoot（公司GitLab flash/projects/PipeRoot，master；Mac与现场机robimpipe1共用一套历史，规则见其REPOSITORIES.md），由Pipe监督随轮提交推送；本工作区写其根文件后不在该仓库提交，除非用户当次要求。

## 工作区

|路径|内容/职责|
|---|---|
|SurfacePlugins/|共享合同、四业务插件及SDK；开发A|
|BCR2000Dev/|BCR宿主、GUI与Provider；开发B|
|XTouchCompactDev/|XTouch宿主与模拟器；开发C|
|ControlSurfaceKit/|控制器内核（设备无关的公共层）；开发K；远端NorthBoundWisdom/ControlSurfaceKit，2026-11-16建仓，J轮起开发（D38）|
|deliveries/|冻结交付；INDEX.json库存含历史阶段件|
|prompts/|只放现行任务书；已结束各轮的任务书已移除，可从根仓库历史取回（见prompts/README.md）|
|reports/|A/B/C/K 本轮追加交接、监督 REVIEW 及签收；轮末原样归档|
|archive/|已结束各轮的计划、规格、记录；非现行，不据此开工|

主工作区在`ethans-macbook-pro`的`~/Documents/AstroController`；另一台电脑（接BCR2000）有三个原有子仓与本文档仓库的拷贝（`ControlSurfaceKit`需要时另行克隆），用于本机开发、CI维护与BCR在场验证（D36）。文档以主工作区为准，另一台改完须同步回来。

子仓各用 `main`，不建分支/worktree。根仓库仅本地使用，规则见下节。禁止读写/搬运`/Users/ethan/Documents/`下两个同名旧宿主检出。子仓AGENTS有效：跨仓以本文、硬件/代码以子仓为准。设计基线：BCR2000Dev/TODO_DOMAIN_INTERFACES.md第2部分3/4/7/8节。

## 根仓库（仅本地）

- 用途：给规则、计划、prompt、交接报告和工作区 FreeCM 接线留历史。**没有远端，不添加remote，不push，不打tag。** 分支只用init时的默认分支，不建分支/worktree。
- 跟踪：根下`*.md`、`prompts/`、`reports/`、`deliveries/INDEX.json`、`.gitignore`，以及 `configs/freecm.commands.jsonc`、`configs/workspace_workflow.py`、`.vscode/extensions.json`。子仓各自拥有 `.git` 与远端，继续独立检出。`build/`、交付目录、其他编辑器本地文件和凭据继续忽略。
- 根目录 FreeCM 仅编排本地 Config、Build、Run。各宿主的 Git 锁和构建入口继续由各宿主管理，适用 D2、D9。用法见 [FREECM.md](FREECM.md)。
- 各子仓的提交、fetch、rebase、推送规则不变，与根仓库互不影响；在根目录执行的git命令不作用于子仓，操作子仓用`git -C <子仓>`或先进入该目录。
- **禁止在根执行`git clean`（尤其带`-x`/`-X`/`-d`）、`git reset --hard`、`git checkout -- .`、`git stash -u`**：被忽略的子仓、`build/`证据和`deliveries/`只存在于磁盘，这些命令会删除或覆盖它们。不用`git add -f`把被忽略内容加进来。
- 提交：由监督在一轮结束、裁定或规则变更后提交，Conventional Commit，前缀用`docs:`（规则/计划/架构）、`chore:`（忽略规则、整理）。开发窗口与subagent只按原规则追加`reports/`和改自己的子仓，**不在根仓库提交**；监督提交前用`git status`和`git diff`确认内容。
- `reports/A.md`、`B.md`、`C.md`、`K.md`、`REVIEW.md` 在一轮内只追加，轮末整份原样移入 `archive/reports/<轮次>/`，新同名入口用标题和归档链接开始。`P_REVIEW.md` 继续只追加。归档保留原字节；不重写、不 amend 已有提交。
- 提交前确认不含凭据、token、绝对路径以外的个人信息；发现已提交的敏感内容时停下报告，不自行改写历史。

## 现行规则

- 各管负责仓库；合同请求经交接→监督裁定→A实现，宿主不复制绕过。每任务Conventional Commit；reports/A/B/C.md只追加SHA/范围/检查/未验证/行为变化/遗留。
- 用户 2026-11-18 指定全部 subagent 使用 `gpt-6.2-sol`、`medium`。新建与接替代理均显式采用该配置；旧模型代理停止后不再续用，已有工作区进度与验证证据继续保留。
- 开工/提交前status+fetch；不覆盖/stash/reset他人改动。硬件并推同远端：落后仅ff-only，分叉仅rebase自己未推提交，保硬件语义/不明停报，rebase后全测；不merge/改写已推历史/force。
- 推送：`main`推送与锁变更已获用户常设许可（D36），当次prompt写明“不推送”的以prompt为准。顺序固定：共享库（SurfacePlugins）先推并CI通过→控制器内核（ControlSurfaceKit）→宿主升锁→宿主推送；宿主的锁不得指向远端取不到的提交。tag/Release仍须用户当次决定；main推送非发布。受管build依赖非开发克隆。自仓检查并记录，推后gh核对精确SHA的CI，不刷绿/删放宽断言/虚报实体资格。300 秒仍是每次推送的整套 CI 质量门，排队和冷编译均计入，超时按结构问题处理且如实记录。按 D41，精确提交上的所有功能检查实际执行并成功、仅预算步骤失败时，允许切换和交付继续；独立证明仍按适用范围验收（D39、D40）。
- 不改设备预设/学习映射、硬件路径、host TODO/TODO_HISTORY/硬件验收文档；不改BCR Provider1.0工具名/错误语义与设计基线C03/C05状态。默认可选模拟器不启用，不自动召回电机。
- 监督不写产品代码；读diff/交接/status/log，按基线8节审中性/一致/兼容/断言，追加REVIEW/转责任窗口/更新规则。默认不全测，必要验证用独立build-path。
- 每轮证据不超过 5GB；只留命令、数量、哈希、差异清单和关键日志。签收后不保留超过 100MB 的原始 trace，保留其哈希、计数和必要摘要；不删除尚未签收或他人的证据。构建缓存与变异体构建用完清理，不重造已退役的证明。
- 每条交接不超过 20 行，写完整句子并标清数字的名称、单位和适用范围。监督按风险分级审查：普通改动读差异与相关检查，安全路径另加独立只读审查，轮末独立总审；不无因重做全量复证。每仓每项最多两次集中返工；仍未通过则保持原实现、记录原因，继续不依赖它的工作。
- 影子比对只用于迁移：块切换并签收后同轮删除旧实现基准、整套记录重放与迁移证明。先逐项核对产品唯一覆盖，必要时保留或改写为直接产品测试；场景库、黄金样本、产品与安全回归不退役。
- 共享合同非引擎，两宿主无源码互依，公共的控制器逻辑只经ControlSurfaceKit共享；四仓MIT/NorthBoundWisdom。宿主持值/绑定/反馈/设备适配。插件仅参数定义/动作/语义灯；Foundation-only/Linux/Sendable同步确定值，注入时间，无回调/异步/timer/Date.now及宿主/设备/数量槽位/MIDI域/本地化假设；静态显式装配。

## 决定索引（技术细则见归档同编号）

已结束的单轮授权原文见 [2026-11-18 决定归档](archive/AGENTS_DECISIONS_2026-11-18.md)，不延续为当前授权。

|编号|至今有效的要点|
|---|---|
|D1|SurfacePlugins包；Contracts/Conformance及四业务targets，命名见归档。|
|D2|remote+完整SHA锁；stdlib/Git物化受管依赖再编译，无FreeCM；SOURCE/旧PATH仅获取源。|
|D3|step可选；0锚网格含端点，平分取小，toggle中点分界。|
|D4|Agent七态/默认8槽位，越界错误，Mock注入时间。|
|D5|BCR七态0/40/127/96/72/20/8；XTouch running on、waitingApproval blink、其余off。|
|D7|自仓检查记交接，实机未验不宣称。|
|D8|旧Agent enum/API仅legacy；生产中性绑定/通用action/IndicatorID、适配器映射；穷举switch可需改。|
|D9|受管build检查归属/revision/dirty、原子物化、失败可见；不reset/clean外源、不导入FreeCM策略。|
|D10|M2/M3已完；新surface_兼容旧工具；禁发布由D30指定授权取代。|
|D11|完整安全门含心跳/fresh actual/off-on/限位/速度；无可信actual拒发，remote不可注入观测。|
|D12|XTouch独立新保护字段用v2，拒v1伪装；旧v1原shape、neutral默认v1；BCR不变。|
|D13|OSC Float32首帧actual精确有限，否则invalidActual+ID/撤武装，fresh actual+off/on恢复；禁epsilon放宽；其他线为Double。|
|D14|可信at/event:nil记账/独立write clock；控制即时/idle不入journal，actual默认4Hz首末即时/容量1024；Provider1.0不变，冻结由D30取代。|
|D15|统一instance/能力发现；realtime拒advance，reset需write+独立admin默认false；新默认60/s；追帧超2s fault/revoke/freeze。|
|D16|legacy rounded/exact不舍入，host clamp default；PluginError保域信息；token guard256/换代清空，熵归host。|
|D17|BCR显式start诊断output/启动不滥报，decode错可见；I/O单调同域，Date仅兼容；XTouch说明无可信receiver。|
|D18|模拟主线；消费源码只读，隔离实例不碰既有服务/数据。|
|D19|内容mapping先验于epoch/能力词表/规范化/hold到期关闭；surface拒旧mock、shared源唯一、物理层键不换epoch。|
|D20|并行规则见上；推送需授权，共享先于宿主。|
|D21|Pipe只根文档交接，隔离实例不碰他人pipe-dev/旧卷；旧整改已完。|
|D22|1.2无序号反馈仍记事件、刷新不重发/stale确定未执行、events含holds/accepts_input计mapping；writer由D24扩展。|
|D23|CI完成标准/macOS14；hold可输入且rest静止；专用集成不入通用约定；1.3提案被D24取代。|
|D24|1.3独立input_sequence+统一journal、可信opaque writer/四类预算；旧global CAS/聚合额度保持；第二项目/多凭据待需求。|
|D25|Pipe五子仓永久只读；发布需精确CI/双host采用重建/整链签收及当次授权。|
|D28|1.3/四fixture不变；checker/统一交付INDEX/兼容CI/版本规则已交。|
|D32|硬件路径只增拒绝/抑制、不增发送，硬件输出边界不放宽：BCR Provider `--hardware-output observe\|write` 缺省 observe，Provider1.0 工具名/Schema/错误语义不变；XTouch 松手不消除层不一致，换层断言全路径触摸门禁。|
|D33|BCR 回声证据仅在传输接受后记录；操作者显式召回视为在场确认，重连后非操作者电机输出须新的显式动作；计时用例只加诊断不动阈值；trace 中性声明只在测试支持代码。|
|D35|实体来源合同 1.4：远程永不注入输入、永不致机构运动；模拟会话仍 1.3 且冻结基准不变。XTouch 实体服务输出不可表达电机 CC 与 Program Change；BCR 实体显示反馈须同时 write 策略与显示权限。Pipe 产品子仓只读，供应方仅维护其根三份对接文档；当次用户明确授权的例外单独记录。|
|D36|用户2026-11-15：三仓处于开发阶段、无生产负担，可直接修改，不为历史形状保留兼容外观（已发布的合同语义、冻结fixture与附件仍不改）；推送与锁变更常设许可，顺序与CI核对见现行规则；可在接BCR2000的那台电脑上长期开发；BCR实机可用于在场验证（发送步骤须用户在场）；CI超过5分钟视为不合理。|
|D37|ARCHITECTURE.md 只写最终理想架构与持续演进方向，现状与进度只写 TODO.md；历史阶段计划归档。控制器内核的建立和抽取已由 D38 授权。|
|D38|用户2026-11-16：批准抽取控制器内核，独立仓库`ControlSurfaceKit`（NorthBoundWisdom，MIT，main），理由是要为更多设备做准备（如X-Touch One）；取代D37“开工仍须用户决定”。验收标准为“接一台新设备只写设备知识”。远端已由用户于2026-11-16创建并与本地`ControlSurfaceKit/`连通（初始提交37c6fdc）。推送顺序SurfacePlugins→ControlSurfaceKit→宿主。抽取按reports/KIT_PROPOSAL.md的顺序，逐块影子比对、零差异才切换；设备专属安全策略留在适配层，不改已发布合同。|
|D39|用户2026-11-18：两宿主CI仅因300秒预算失败（B 297dbc1 658秒、C f8dc367 662秒），批准**CI分层**：每次推送的CI仍≤300秒（不豁免排队/冷缓存），保留全部回归检查与固定的代表性影子比对；J轮新增的完整影子与迁移证明原样移入独立workflow（手动+每夜+路径触发，时限30分钟），其在同一提交上成功是切换与交付的必过门。不删测试、不改断言/产品源码，只改执行位置；不采用B的跨平台编排方案。J轮收尾按prompts/J-FINISH.md。|
|D40|用户2026-11-18：硬件测试告一段落，下一轮只做开发与整理、不连设备。已切换并签收的块，其仅测试用的旧实现基准、整套记录重放与迁移逐字节证明删除；此后影子比对是临时的，一块切换签收后同一轮删除（场景库、G-6黄金样本、产品回归与安全测试不在此列）。联合实机验收延后。用户确认第三台设备是X-Touch One，内核抽取继续，下一块为调度中可共用的部分。该轮任务书 prompts/O-MAIN.md（已结并移出，见根仓库历史）。|
|D41|用户2026-11-18：300 秒保留为推送 CI 质量门。精确提交的所有功能检查均实际执行且成功，唯一失败为预算步骤时，切换和交付可以继续。汇总记录 run、耗时、失败步骤与仍适用的独立证明。若有功能检查失败、取消、未运行或证据缺失，例外不成立。|

## 当前状态

现状和后续计划见 [TODO.md](TODO.md)。W 轮已结，见 [监督汇总](archive/reports/W/REVIEW.md) 与 [独立总审](reports/W_AUDIT.md)。BCR MCP 启动探测已修复，BCR 合并队列和 Compact 三类非电机显示生成缓存已采用内核，并退役各自本轮签收的影子。两宿主已采用 Kit 的构建期打包工具。两份 W 软件交付见 [库存](deliveries/INDEX.json)，Pipe 继续固定 F 件。300 秒质量门与验收例外按 D41；BCR 首次新锁的冷构建超预算留债。联合实机验收仍由用户另行安排。

## 文档地图

- [ARCHITECTURE.md](ARCHITECTURE.md)：最终架构与演进顺序，先读这一份。
- [TODO.md](TODO.md)：现状、正在进行、接下来、等外部条件。
- prompts/：只放现行任务书。
- reports/：A/B/C交接、REVIEW监督汇总、F_AUDIT独立审查、FV实机记录、P_REVIEW对Pipe证据的核对、ARCH_MEMO架构备忘（概念区分与回归场景库仍有效）。
- archive/：已结束各轮的计划与记录、旧版TODO与阶段架构，索引见[archive/README.md](archive/README.md)。
- deliveries/INDEX.json：交付件库存。
