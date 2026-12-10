# 归档

这里是已经结束的各轮的计划、规格和记录，以及被取代的旧版文档。**都不是现行文件，不得据此开工。**
现行的只有根目录三份：[AGENTS.md](../AGENTS.md)、[ARCHITECTURE.md](../ARCHITECTURE.md)、[TODO.md](../TODO.md)。

2026-11-15 从根目录移入；文件之间的相对链接已修正。`reports/` 是只追加的记录，里面指向这些文件的旧链接没有改，按文件名到本目录找即可。

| 文件 | 内容 | 轮次 |
|---|---|---|
| `TODO_2026-11-15.md` | 重写之前的待办全文（S0 到 E 轮的逐项记录） | 全部 |
| `ARCHITECTURE_E_STAGE_2026-11-15.md` | 只描述“真实控制台接上 Pipe”这一阶段的架构 | E |
| `SURFACE_BUSINESS_SPEC.md` | 首条业务纵切的规格与需求矩阵 | S0 |
| `SURFACE_DEV_PLAN.md`、`SURFACE_REVIEW_ISSUES.md`、`TODO_REVIEW.md` | 静态审查的问题登记与整改计划（均已关闭） | R4 |
| `SURFACE_NEXT_TASKS.md` | 合同 1.2 的任务规格 | N |
| `SURFACE_ROADMAP.md`、`SURFACE_Q_TASKS.md` | M 至 S 轮路线、合同 1.3 的裁定 | M、P、Q、R |
| `SURFACE_PLAN_NEXT.md` | 符合性检查器、版本规则、发布前的各轮 | T–Z |
| `SURFACE_SIMULATION_DELIVERY.md` | 各轮交付件、发布地址与全部附件哈希 | S3–X |
| `SURFACE_CLEANUP_REVIEW.md`、`DOCUMENTATION_REVIEW.md` | 旧交付目录与文档的清理记录 | T、Y1 |
| `SURFACE_K_PLAN.md`、`SURFACE_L_PLAN.md` | 硬件入口收紧、跨设备词汇验证的方案与结果 | K、L |
| `HARDWARE_CONTRACT_DRAFT.md` | 中性设备词汇草案与两轮纸面验证结果；抽取控制器内核时的依据 | K2 |
| `SURFACE_FV_PLAN.md` | 实机验证方案（结果在 `reports/FV.md`） | FV |
| `reports/G_AUDIT.md`、`reports/H_AUDIT.md`、`reports/I_AUDIT.md` | G、H、I 轮的独立审查（之后由 `reports/J_AUDIT.md` 覆盖）；2026-11-18 从 `reports/` 移入 | G、H、I |
| `reports/J_INPUT_RETENTION_REQUEST.md` | 显式输入保留的合同变更请求，已实现为 SDK 1.5；2026-11-18 移入 | J |
| `SURFACE_E_PLAN.md` | 合同 1.4 的裁定与安全边界；现行文本以 `SurfacePlugins/docs/surface-control.md` 为准 | E |

2026-11-18 另从 `reports/` 删除了五份早期零散记录（R6 硬件 CI 交接及两个补丁、S0 消费方基线、2026-11-12 硬件优先排期），需要时从根仓库历史取回（`git log -- reports/`）。Pipe 文档里指向 `reports/H_AUDIT.md` 的旧链接未改，按文件名到 `archive/reports/` 找。

## 2026-11-18 报告滚动与决定归档

- [reports/J/](reports/J/) 原样保存 O 轮开工前的 A/B/C/K/REVIEW、J_CONT_DECISIONS、J6 专项、J_GUI_PROFILE_REQUEST 和 J_B_DELIVERY。报告字节未改；其中旧相对链接按原 `reports/` 位置理解，按文件名检索归档。
- [AGENTS_DECISIONS_2026-11-18.md](AGENTS_DECISIONS_2026-11-18.md) 保存已结束的七条单轮授权原文，并逐条说明不再现行的原因；不授予新一轮操作。
- [reports/O/](reports/O/) 原样保存已结轮的 A/B/C/K 交接、监督汇总与独立总审。`reports/` 同名入口用于下一轮。
- O-3 交付后，累计差异底稿 [J_CONT_DELIVERY_CHANGES.md](reports/J/J_CONT_DELIVERY_CHANGES.md) 已原样移入 J 轮归档。
- [reports/W/](reports/W/) 原样保存 W 轮收口的 A/B/C/K 交接与监督记录。独立总审继续见 [reports/W_AUDIT.md](../reports/W_AUDIT.md)。

## 2026-12-10 Monorepo 全量重构归档

- [REFACTOR_PROMPT_2026-12-10.md](REFACTOR_PROMPT_2026-12-10.md) 保存单仓化后的 Phase 0–5 架构重构任务书（已完成并归档；对应提交 `683c259` 至 `e07da99`）。
