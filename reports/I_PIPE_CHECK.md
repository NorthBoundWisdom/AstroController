# I 轮：Pipe公开固定值与供应方F准备的只读核对

2026-11-16。仅静态读取公开配置、Python源码和交接；未import或执行任何Pipe程序、未启动平台/宿主、未读`hardware-real.env`或真实凭据文件、未操作git。仅写本报告及`build/i/a/pipe-check/`证据。未改Pipe。H交接仍声明进行中，未把它当终审或要求明天采用H交付件。

固定值无差异：公开`robimweld_pipe/drivers/bcr_provider/pipe_bcr_provider/final_deliveries.py:3–13`与供应F包实际字节的10项独立比较全部相同：B M1=`6732f0a2ba7cffee40b1fc2bbede0124951eba27c8cb14b5f7e4feaf53930da5`，X根M1=`dc557b60b3f725b2d42fbeef3063ad5b417e2f65c047a1c1dbc6eb0ad9c342a7`，X模拟M1=`54b34174fc03149d177c596325f71786d7129d22c179d1279e824ef88457ae8f`，三份runtime ZIP均`6be24d48b18fbde779e60a6bdc0abae0e65d3b477e0efa02ef3a0cc26cdc5468`，共享来源均`8388873f43dacbcd5c0fc4e3eda5590c42b41e90`。路径固定F B e6152d7、X 1fc23c5，没有偷换成H。

## 不一致与待对接表

以下RobimPipe内路径相对`/Users/ethan/Documents/RobimPipe`；供应方路径相对AstroController。本次只记录，不替任何窗口改动。

| 项目 | 精确路径/行 | 当前值或现状 | 应按既有约定处理 |
|---|---|---|---|
| **X-Touch遥操作层与供应方明天先按回A的安排不一致** | `robimweld_pipe/tools/surface_hw_chassis_roles.xtouch.example.json:22,25,35,45,50,55,60`；入口实际选该文件见`configs/attended_chain.py:500–509,632–638` | enable=`b.button.1`，linear=`b.fader.1`，steer=`b.encoder.1`，stop=`b.button.2`；反馈也全部`b.*`。不是只有旧说明写B | 供应方A层阶段不能直接当作当前Pipe B层角色已准备。根需在两操作单明确阶段边界：若保留当前Pipe角色，则联合遥操阶段须由用户另行手动切B、取得本代次B原生输入/匹配层证据；如要全程A，须由Pipe窗口自己决定并审查角色改动。A不改角色、不软件换层、不用A输入假装B。 |
| 同一层差异也写进了可生成的操作步骤 | `configs/build_e_checklists.py:329,353,409–410` | 明写“XTouch B层”、B层前置确认和四个`b.*`控件 | 根操作单不能一处要求A、一处默默沿用B控件。上述既有B阶段若继续采用，应显式分开，不新增软件Program Change。 |
| F随包旧取消说明与实际映射不同，消费方已按正确值采用 | 供应方`deliveries/bcr2000-surface-1.3-e6152d7/F_PIPE_HANDOFF.md:16`写CC11；实际`hardware-map.json:44–51`是row1/index4、channel0、number12；Pipe `configs/ATTENDED_E.md:17`、`configs/build_e_checklists.py:208,233`已写CC12 | 固定F文档仍保留旧笔误；当前Pipe稳定ID仍`pushEncoder.1.4→general.4`，实际取CC12 | 以已核哈希的hardware-map为准，操作单明确取消CC12（用户界面通道1；JSON通道0）。不改F包、不把稳定ID换成别的控件；Pipe无需再等此项澄清。 |
| 当前CLI help字符串仍称v3，实际正式绑定已是schema4 | `configs/attended_chain.py:733`对`--binding-file`的help写reviewed v3；实际`configs/controller_flow.f-final.example.json:2`及`configs/attended_flow.py:338–345`要求4 | 旧help标签未同步，实际前检严格schema4 | 操作单使用当前F-final schema4模板与原保护配置，不根据这条help退回旧v3。仅记录文案，不在本轮改源码。 |
| Pipe当天操作单尚未提供，不能声称已逐条对齐 | `handoff/ACCEPTANCE_DAY.md`，无行号（文件不存在） | 开始及结束检查均不存在；`handoff/H.md:3`仍标工作中、非终审 | 根可把当前公开G/H入口及本表差异交给Pipe，但不能把缺失的I当天操作单当作已验。未等待其创建，未催别的窗口。 |

## 宿主已就绪时应交给Pipe的公共信息

这些是现有两种用法，不是互相可替代的启动配置。尤其不能把供应方独立SC1.4测试宿主直接复用成Provider1.0流程宿主。

| 用法 | 已存在的启动/读取约定 | 交接信息与校验 |
|---|---|---|
| **Provider1.0四旋钮流程** | `configs/controller_flow.f-final.example.json:4–8`固定robot=false/chassis=false/**surface=false/console=true**；`configs/build_e_checklists.py:225`启动F BCR、`--source hardware --hardware-output write`、F map、Pipe自有`controller_flow.f-final.host.json`，单owner `--token-stdin`，没有`--hardware-profile` | 提供本次完整公开`provider.ready` JSON：`url`（含实际端口）、`provider_id`、source=hardware、hardware_output=write；把url/provider_id填入本次schema4 binding，传`--provider-ready`和owner FD。`controller/provider.py:73–81`按这些能力核工具目录，若混进SC surface工具会与surface=false不符。`provider.py:191–205`要求ready文件是本次完整JSON并匹配URL/provider ID/write，不直接给带后续日志的整个process.log。 |
| **BCR SC1.4遥操** | `configs/attended_site.py:173–192`显式`--hardware-profile`、F candidate map/config、`--surface-instance-id`、write/observe；`--surface-client-tokens-stdin`见204，显示许可见208–209。候选仍非默认，revision=`0283a140c7e310a1`；默认`536dde29ef12189d`仍不具使能/停止资格 | BCR公开Provider1.0 ready不含surface_control.expected。由owner同时向宿主和consumer交接本次非秘密instance ID；公开process.log首行给url/provider_id/PID/write。consumer再用display凭据、实例pin做认证hardware1.4 discover取得expected/epoch/mapping。`attended_chain.py:124–185`不把缺test_only字段当实体资格；不伪造XTouch ready形状。 |
| **X-Touch SC1.4遥操** | `configs/attended_site.py:194–209`：TX1/RX2/observed114、`--port 0`、三角色stdin、独立ready.json、显式显示许可。当前角色文件是B层 | 公开ready.json交出`status,pid,port,url,source=hardware,test_only=false,surface_control.expected`；expected包含instance_id/epoch/profile/version/mapping。`attended_chain.py:102–123,173–175`把它与认证discover逐字段比较。ready不证明当前物理层；还须本阶段所选层的当次原生输入证据，不能只凭层按钮/旧ready猜层。 |

`configs/attended_chain.py:594–609`在host-ready阶段读公开ready后才填实际URL和实例；`attended_site.py:204`的port0由OS分配。**端口开放不等于ready、也不等于已通过认证/角色/层验证。** BCR流程ready校验读一个完整JSON；BCR遥操入口只读取process.log首行；XTouch读取其公开ready.json。不要把这三种读取形状混在一起。

本次binding模板`mcp_url`仍是示例18787，`expected_provider_id`和deployment_id仍是明确占位（`controller_flow.f-final.example.json:12–20`）；已有说明要求每次用当前ready与自有Mock部署填新副本，不应直接运行未替换模板。A没有读取实际运行配置或凭据来推测这些值。

## 凭据FD接线（现行G方式）

| 接口 | 精确现行代码 | payload/连接要求 |
|---|---|---|
| 宿主三角色注入 | `configs/surface_credentials.py:24–78`；`attended_site.py:162,204,210–216` | 一个无路径匿名pipe，nlink=0，512字节/2秒有界；严格JSON恰有owner/operator/display三个键，各64个lowercase hex、互异，重复/缺/多键拒绝，EOF结束。helper读bundle后经另一匿名stdin pipe注入宿主，不把token写入ready、日志或owner记录。 |
| SC1.4遥操桥 | `surface_credentials.py:48–55,81–94`；`attended_chain.py:483–485,658–666` | consumer独立display FD是**单个64字节原始token**，不是整个JSON bundle、不带换行；父进程须真正持有该FD并`pass_fds`给子进程。不能只在另一个shell导出同一个数字就视作FD已接好。operator凭据不能写实体输入，display不获得owner legacy API。 |
| Provider1.0流程桥 | `attended_chain.py:723,775–778`；`attended_flow.py:539–546` | 独立owner token FD；同样原始64字节与真实继承。该流程用Provider1.0 legacy参数读写，不能改传display凭据。provider本身走单owner `--token-stdin`，不把三角色JSON误喂给它。 |

上层owner需要在内存中保留对应凭据来构造各次独立pipe，公共ready只交非秘密身份，不携带凭据。实际桥构建`surface_display_token`优先于旧token_env占位，见`surface_hw/teleop_bridge.py:1714–1720,1896–1905`。没有把通用旧ASTRO_DEV_GUIDE的token-file/v3/env示例当本次启动约定，也未建议把凭据落地。

## 已静态匹配的控件与保护文件

无需改的当前值（详情在证据JSON）：流程四输入`pushEncoder.1.1..4→general.1..4`，实际CC8/9/10/**12**；三反馈`general.5..7→pushEncoder.1.5..7`，CC13/14/15。例绑定见`controller_flow.f-final.example.json:21–52`，宿主实际assignments见`controller_flow.f-final.host.json:2–113`。

自有宿主配置SHA=`2c3b1b3ceae68241dd1b9495dc310ac5e7fe1122e4ee464f10b9d4db2a3e1114`与`controller_flow.f-final.host.manifest.json:8`一致；来源配置SHA4105fd…、F map SHA3534c0…也一致，assignments与F来源完全相同。general.1..4的agentWritable=false/externallyProtected=true/step1实际在host JSON137–186；general.5..7仍可显示写且step1，在189–225。`attended_flow.validate_binding:338–372`先核schema4/F artifact、保护配置哈希、公开ready/write、hardware source、原生mapping，之后才允许平台栈。未采用F neutral默认可远程写命令参数的配置来绕过保护。

## 只读证明与限制

`build/i/a/pipe-check/public-source-snapshot.json`列25个白名单公开文件的路径/size/行数/SHA；只有`hardware-real.env.example`被读，实际`hardware-real.env`与任何凭据文件未读。`static-pin-and-binding-comparisons.json`保存10项pin比较、实际owned配置哈希、7个控件地址/参数对应和B层角色。全部由本窗口标准库AST/JSON/哈希读取产生，未import/exec Pipe源码或执行其`--plan`，未访问平台/MQTT/设备。`end-operation-sheet-and-input-state.json`重查25项，从记录快照到结束0项变化；操作单仍不存在。此证明只覆盖这些公开文件的静态对接，不是Pipe产品审查、H终审或现场/整链运行证明。
