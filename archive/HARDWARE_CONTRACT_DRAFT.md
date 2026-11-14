# 硬件合同词汇草案（K2 纸面验证）

2026-11-14。只检验已生成的Mock trace，不定义Swift类型、包结构或迁移，不授予实体资格。
词汇只有输入事件、观察、效果三组。设备名仅用于示例和验证统计，不是字段、枚举或分支条件。
未知保留null；未声明的可选字段与显式null分开。不根据最近发送、静默、MIDI编码或元件名前缀补知识。

## 1. 输入事件 input

| 字段／位置 | 含义与取值 | BCR2000例子 | X-Touch例子 |
|---|---|---|---|
| 元数据device_instance | 来源明确给出的实例，缺失null；目录名只定位文件 | mock-fixture | 未提供，不伪造 |
| connection_generation | 来源observation明确提供的连接代次，缺失null；也用于效果scope | 1→2 | 未提供 |
| event.element | 宿主声明的稳定物理ID或null，不随上下文改名 | encoder.top.1 | fader.1 |
| event.role | position / rotation / press / touch，未知或无物理输入为null | rotation、press | position、touch |
| event.context | {kind: group或layer, value: 原值或null}；上下文证据不等于当前物理资格 | group=2，硬件未知组为null | layer=a，软件操作为null |
| record | 原操作、注入时间、载荷、输入原字节、来源标签；全部原值原字段名保留 | time=1001、payload=1、messages | injected_time=0.1、raw_messages |
| outcome | 原accepted、拒绝原因、参数提交、动作次数；参数ID不透明 | p1变化、action_count=0 | a.Fader.1变化、rejection_reason |

event三项只复制声明字段，不从record解码；null元素和角色包括不适用与未知，源不区分时脚本也不区分。
时间保留源字段和注入数值，不添加未经来源声明的时钟域，不把步骤时间冒充历史观察时间。
原消息只用于可复核，不解释成额外物理输入。accepted和source都不授予权限。

## 2. 观察 observations

| 字段／位置 | 含义与取值 | BCR2000例子 | X-Touch例子 |
|---|---|---|---|
| items[].declaration.source_field | 宿主声明的原值JSON指针，语法定位而非设备地址表 | /observation/controls/0/last_input | /observation/fader_1_observed |
| declaration.element / target | 可选的不透明物理元件／观察端点，缺失保持未声明 | encoder.row1.1；未知显示为null | 发送声明target=fader.1.motor |
| declaration.state | unknown / observed / stale / sent_only / null；严格复制 | 缺输入unknown；生成记录state=null | 位置输入observed；失效stale；发送sent_only |
| value | 读取source_field对应原值；若声明自带value，校验两者相同 | 80或null | [176,1,80]只是已发送 |
| record | 原宿主状态、控制记录、路线和绑定证据，原形状保留 | connected、binding_revision、controls | host_layer、touched、pending_motor |
| 时间／代次 | 观察条目未提供时不填；快照明确提供的代次留record，不伪造每样本时间 | 当前快照代次1 | 私有状态与时间未知 |

state=observed只复述宿主已接受的输入证据，不是当前物理到位认证。
state=null保持null，不转换成observed；unknown不是零值。stale需要宿主明确声明，sent_only绝不表示设备已到位。
纯host意图、计算簿记和未公开私有状态仍可保留未知。观察声明可指向同一步输出，用sent_only描述传输接受。

## 3. 效果 effects

| 字段／位置 | 含义与取值 | BCR2000例子 | X-Touch例子 |
|---|---|---|---|
| items[].declaration.category | display / motion / management / query / null，严格复制 | display | motion或management |
| declaration.target | 宿主声明的目标端点ID或null；不从消息地址推导 | encoder.top.1.ring | fader.1.motor、device.layer |
| declaration.affected | 宿主声明的稳定物理元件ID列表或null | [encoder.top.1] | 换层列出全部九根推子 |
| declaration.side_effects | 可选的额外类别列表，取值与category一致；不因主类别推导 | 未出现 | management另带[motion] |
| scope | connection_generation、binding_revision，来源快照明确给出才填，否则null | 1 / "1" | null / null |
| value | declaration.source_field所指的原输出字节或处理对象，保持顺序和原值 | [176,81,80] | [192,1]、{reason:touch} |
| disposition / result | 原渠道sent/deferred/rejected/suppressed/failed/cancelled；结果归一sent/deferred/refused | observe为suppressed/refused | touch为deferred；取消为cancelled/refused |
| record | 原输出渠道及其完整明细；空渠道保留 | sent=[]、suppressed=[…] | cancelled、failed、原legacy类别 |

每条非空输出都必须由source_field关联一条中性效果声明；不会用旧raw字段的类别给新声明做别名转换。
传输接受只说明发送成功；触摸暂缓、拒绝、取消的原因留原对象，不能推断执行器动作结果。
跨三组的source_audit是逐叶与空容器定位元数据，不嵌整段原步骤；根metadata保留场景、版本和来源原值。

## 4. 检查口径

- `build/k2b/map_traces.py`只按字段形状定位，元件、角色、类别、影响集合、状态全部只读宿主声明。
- 枚举不一致、遗漏输出声明、无效source_field、声明值冲突分别报告；不做别名映射或设备表补全。
- null单独按设备与声明字段计数，不计不可表达。可选字段缺失不冒充null。
- 原字段留各组record/outcome，语义由declaration表达；保留原字节本身不足以证明语义映射完成。
- 逐源叶值及空容器检查值和类型一致；无信息损失且无四类不可表达项才计完整转写。

## 5. 第一轮（未判定）

监督D33已将第一轮改判为“未判定”：输入缺少宿主中性声明，不能证明可行或不可行。以下为原“验证结果”全文保留；其中原判定不再作为当前结论。

由 `build/k2/report.json` 读取，首轮即停止语义迭代；之后仅机械核对映射结构、字节复现与逐叶覆盖。

| 来源 | 场景 | 步数 | 成功转写步数 |
|---|---:|---:|---:|
| BCR2000Dev | 6 | 34 | 2 |
| XTouchCompactDev | 8 | 20 | 2 |
| 合计 | 14 | 54 | 4 |

- 不可表达项 **254**：草案缺字段 0，需设备专用分支 254，两设备语义冲突 0。
- 源观察 null **229** 项另计，不作为草案问题：包括独立显示读回、尚无输入/反馈样本，以及位置新鲜度、最近已发送电机等。
- 计数单位是每步每个缺失语义要求：物理身份、输入角色、效果类别、影响范围分别计项；同一源消息可有两项。不是 254 个产品缺陷。
- 最重要的三项：`top-group-switch` 步1 `/input/messages` 没有跨组稳定物理身份，不能拿不同 CC 地址替代“同一个旋钮”。
- `01-touch-defers-write` 步1 `/input/raw_messages` 的 receive/CC101 没声明 touch 角色，需设备地址语义才能识别触摸边沿。
- `05-layer-invalidates-observation` 步2 `/output/sent/0` 是 [192,1]，未声明机构副作用与九元件集合；只凭 PC 编码无法确定范围。
- 判定：**当前不具备公共合同的条件**。两边 trace 均在，14 场景无缺项，但不能在不补设备语义资料的前提下完成中性转写。
- 该判定是本批证据不足，不是认定今后永远无法建立中性合同。保留消息字节与源字段完全相同，也不等于已表达它们的物理意义。

只有一边提供非空值的字段/主题（脚本从映射文件统计，不作为设备专用分支）：

- BCR2000Dev：input 的实例、连接代次、role、显式 payload.value；观察的 binding_revision、connection、connection_generation、input_sample、generated_feedback；效果 scope 的连接代次及绑定修订。
- XTouchCompactDev：观察的 position、host_context、observed_context、context_mismatch、pending_intents、touch_set；唯一显式效果 category=mechanism_motion。
- 这反映 trace 的可读性及场景差异，不能推断另一设备不需要这些概念。两边共同拥有时间、上下文、接受结果、参数提交、动作计数和原始消息，但没有共同的中性物理映射证据。

完整逐场景步数、逐步不可表达项及 null 清单见 `build/k2/REPORT.md` / `report.json`；统一结构在 `build/k2/mapped/`。

## 6. 第二轮验证结果

本节数量直接取自`build/k2b/report.json`；首遍无“草案缺字段”，未进行语义迭代。

| 来源 | 场景 | 步数 | 完整转写步数 |
|---|---:|---:|---:|
| BCR2000Dev | 6 | 34 | 34 |
| XTouchCompactDev | 8 | 20 | 20 |
| 合计 | 14 | 54 | 54 |

- 判定：**全部可表达**；不可表达0项。
- 两设备语义冲突：0项。
- 两边声明不一致：0项。
- 草案缺字段：0项。
- 需要设备专用分支：0项。
- 最重要的三条不可表达项：没有。声明null共244项（按设备／字段见报告），作为未知完整保留。
- 共用字段：`input.context.kind`, `input.context.value`, `input.element`, `input.role`, `observation.source_field`, `observation.state`, `output.affected`, `output.category`, `output.source_field`, `output.target`。
- 共用枚举：`{"input.role": ["position", "rotation"], "observation.state": ["observed", "unknown"], "output.category": ["display"]}`。
- BCR2000Dev单边字段：`observation.element`；单边枚举：`{"input.context.kind": ["group"], "input.role": ["press"]}`。
- XTouchCompactDev单边字段：`observation.target`, `observation.value`, `output.side_effects`；单边枚举：`{"input.context.kind": ["layer"], "input.role": ["touch"], "observation.state": ["sent_only", "stale"], "output.category": ["management", "motion"], "output.side_effects": ["motion"]}`。
- 结构交集较大（共用字段10、单边字段4），行为取值交集较小（共用枚举值5、单边枚举值9），只说明此样本，不直接证明公共包有价值。
- 逐叶及空容器保留检查4014项，信息丢失0项；源声明未知不等于产品缺陷。
- 局限：只有14个Mock场景，不覆盖BCL预设事务、真实设备时序、Compact未开发的预置与MC模式、真实固件运动、现场触摸资格或双设备并发仲裁。
- 输出：`build/k2b/map_traces.py`、`mapped/`、`report.json`、`REPORT.md`；脚本搜索命中及机械验证见报告与`verification.json`。
- 本轮不创建公共包，不产生宿主代码，不推送、不连接设备。
