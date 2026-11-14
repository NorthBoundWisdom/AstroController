# 文档清理记录

日期：2026-11-12。范围是本工作区三个检出及根目录文档；未访问旧检出，未改产品代码、设备预设、已学习映射或硬件签收状态。

## 发现与处理

| 位置 | 过时/重复内容 | 处理 |
| --- | --- | --- |
| XTouch TODO | 已完成B/F/N、共享迁移、整改与真正后续混排；旧D3称仅一个写开关 | 原文完整保存为同仓根目录TODO_HISTORY.md；当前TODO只保留现状/未完成/待决策；D3写清已有surface门禁与未来细粒度授权 |
| XTouch implementation plan | seed而非App、远端待创建、P1尚未开始、将来抽SurfaceCore | 改为已交付App/SurfacePlugins与已有部分实机记录；三条固件假设与未完成硬件验收继续保留 |
| XTouch N5 | 普通UDP接收器即可启用OSC、1秒超时 | 改为缺可信actual/独立heartbeat时验拒绝；武装过期用可信fixture，实际0.3秒；五项仍未完成 |
| BCR TODO/ROADMAP | 已提交功能还叫“本机未提交增量”；已完成R3–R6/R8仍像新任务；SSE首版待定 | 修正状态、指向当前清单；保留历史阶段验收细节，明确SSE/stdio和Codex已实现 |
| BCR领域设计 | 共享未推送、两helper逐字相同、旧build路径、推送与Release合并为一个未完成项 | 按现代码更新BCRseed/XTouchdependencies差异，分开已完成main推送与待定版本发布；C03/C05原状态不动 |
| 共享抽取评估 | 仍笼统写push被禁止 | 标明已授权推送main，tag/Release另行决定，继续保留“不扩大引擎共享”的结论 |
| 根目录AGENTS/prompts/TODO_REVIEW | 旧冻结SHA/计数像当前HEAD；完成后还可按prompt重开任务 | 当前入口改指根目录TODO，明确旧表为迁移验收快照，后继BCR edfb01e/XTouch19bc0c4另有证据；原审查/交接历史保留 |

## 证据与边界

本轮读取实际git HEAD、提交正文、lock/helper与相关输出/权限代码，核对现行描述。BCR最新提交报告419 Swift/69工作流/6客户端；XTouch最新提交报告175 Swift/25工作流。这些是已有记录，不是本轮重新运行的结果。旧迁移的408/161与Linux103/84仍作为对应提交的历史证据。

只运行文档相对链接/差异检查，核对C03/C05与硬件清单未被改写；不为文字变更重跑完整Swift或实机测试。新任务统一归入根目录TODO.md，并给出前置与完成标准。历史文档保留日期/原结论，不用最新状态覆盖旧证据。

## 本地交付

三仓纯文档提交：SurfacePlugins `c6be9b1`、BCR2000Dev `812e749`、XTouchCompactDev `da4f479`。三仓工作区干净，本轮未推送；根目录的TODO.md与本记录属于工作区本身（根目录不是Git仓库）。独立仓库中对总计划采用明确的工作区路径说明，避免发布后出现指向仓库外的无效链接。

## 用户调整开发方向

用户明确：本工作区暂不结合硬件验收，面向RobimPipe及更多项目发展Surface硬件模拟。根目录TODO已重写为S0消费需求→S1跨控制台合同/S2场景→S3真实Pipe软件闭环→S4复用交付；先前硬件优先清单归档，未将硬件项目标完成。AGENTS D18与历史prompt入口同步。只读核对Pipe现有Mock、消费者及P4-R01；不重复MOCK-00～06，不改变生产operator bridge拒绝Mock作为人工身份的边界。本轮仅文档，未运行或修改外部项目，未启动产品开发。
