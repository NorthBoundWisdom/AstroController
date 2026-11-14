# I轮统一操作单B照单演练

最终同版演练已完成。仅执行统一操作单第1.3节B两条安全命令、第2节一条plan、第3节两条plan；没有执行attended/source-hardware启动、底层MIDI、设备枚举或联合Pipe程序。没有改统一单、Source、F/H包、INDEX、Pipe或Root REVIEW。

## 最终身份与原件

- 执行cwd：`/Users/ethan/Documents/AstroController`，与统一单相同。
- 全新Root DAY：`/Users/ethan/Documents/AstroController/build/i/day-records/20261117.fSDi6l`，按统一单`mktemp`规则创建，未复用旧ready/输出。
- 统一稿SHA：`e2b8231217e7e0feef71e82acd84eaee071a290b1a25f5e89bcbb8d9ebfb03a7`；执行前后均相同，全文副本 `BCR2000Dev/build/i/b/unified-sheet-confirmed-fSDi6l/ACCEPTANCE_DAY.executed.md`。
- B owner SHA：`bf3689188a9970e54ffef21133e48f830740f09bbda73fb99dc0ddd3a61c1e51`，即统一稿固定bf368版本。
- F M1 pin：`6732f0a2ba7cffee40b1fc2bbede0124951eba27c8cb14b5f7e4feaf53930da5`，先核一致再导入F SDK。
- 实际F `BCRProviderService` SHA：`d33a83e37032d17a056b50271a33eb73177f04f1082a6fbfab19588a79f1fc10`；`BCRProfileTool` SHA：`c5de81f3002c2c2b3c6717f1b20a11e5629c9380765f5e1104e615d650b14023`。
- 逐命令绝对argv/cwd/rc/耗时/实际binary SHA：`BCR2000Dev/build/i/b/unified-sheet-confirmed-fSDi6l/commands.json`；同目录每条stdout/stderr、`identity.json`、`cleanup.json`、`summary.json`。内部每条包内工具命令、真实匿名FD路径与rc/stdout/stderr在对应DAY子目录`commands.json`及逐条日志，不存在空TOKEN_FD。

## 五条原样安全命令

| 统一单命令 | 实际 rc | 结果 |
|---|---:|---|
| 1.3-B-Mock | 0 | F真实可执行的明确Mock |
| 1.3-B-owner21 | 0 | F真实可执行的明确Mock |
| 2-B-plan | 0 | 仅打印plan，未启动hardware |
| 3-B-candidate-observe-plan | 0 | 仅打印plan，未启动hardware |
| 3-B-candidate-write-plan | 0 | 仅打印plan，未启动hardware |


所有命令用Root cwd及绝对F路径。第1.3第二条确为**positional** `rehearse_legacy_owner.py F output`，没有采用早期错误的命名参数。三个plan只有外层Python脚本运行，其打印JSON中的F hardware argv没有执行；均验证plan_only=true/hardware_started=false。

F真实Mock的包内四fixture合计 **88pass/0fail/197既有capability skip**；包内catalogue与diagnostic capture/offline verify通过。Provider1默认console-only模式以三角色匿名stdin启动，实际owner目录 **21**，secondary legacy按F精确http403。这里使用未带Pipe保护配置的显式软件Mock，仅证明F模式/credential/工具路径；**绝不称为第5.1联合就绪**。

## 凭据、清理和未走阶段

父进程在内存产生三角色，F stdin为匿名JSON pipe；checker/diagnostic使用真实私有继承FD或stdin。原始stdout/stderr由各薄owner对其实际token在内存逐条检查后才保存；外层又检查role/token字面值格式，未见凭据输出。没有凭据文件、argv token或报告token，未打印headers。公开ready只有URL/provider_id/PID；实例由固定argv并由认证discover的expected确认，不推定ready有不存在的instance字段。

本次owned F进程 **66769、66797** 均由各脚本finally terminate/wait，随后ps返回1且无comm，`cleanup.json`两项gone=true。没有pkill/停止别人的进程。

**旧GUI PID63504设备清场前检仍FAIL**。软件Mock成功不把该FAIL改成PASS，不宣称整机无第三方MIDI占用。第2/3所有真实按/松、CC12物理边沿、灯/灯环、拔插/重连为 **NOT_RUN**；F Release无安全完整硬件替身入口，不用SDKdouble/新源码binary补记通过。第5.1保护配置、单owner匿名pipe与Pipe消费者FD接线只读约定，联合现场 **NOT_RUN**；不能拿本次owner21未保护Mock例子替代`controller_flow.f-final.host.json`。在场发送仍须用户TTY刚确认，物理观察不能自动回答。

## 统一稿修订与前轮原件

首轮ca0b9b3…6d41ae在另一个新DAY `20261117.PQiser` 执行第1.3 B两命令+第2 plan三项全rc0，owned52744/52784退出；原件`unified-sheet-PQiser`未覆盖。

Root随后补第3两个plan，通知dff318…00502；实际文件又由Root补F secondary403/X7预期说明成为e2b823…fb03a7。执行守卫在**调用任何命令前**因Doc SHA不符抛AssertionError，DAY `20261117.ORu9fc`执行命令数0；`unified-sheet-final-ORu9fc/precondition-failure.json`与当时Doc副本原样保留，没有在该路径重试。不是产品/操作命令失败。

第1.3整块与第2 plan块在首轮和最终稿字节相同，block SHA分别 `20cae356c0232bce2299d43ab56ff299221ae21da18f08d8c5dd511d7d70b7b8`、`17b764f817c3d81762fd9ed0ef134debe6a5f0ae3ea5f1bfdd20e23c453bd229`。Root确认冻结最终e2b全文后，才使用本报告全新fSDi6l DAY **一次完成全部五项**。这不是重复失败命令/复用旧路径刷绿。之后Root只追加执行结果附记时无需再重复安全组。

本B不编辑统一单/包/资格/平台/Source，不新增验收项。最终可走安全部分照单通过，现场/联合硬件不足如上明确保留。
