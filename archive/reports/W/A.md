# A 共享合同

O 轮已结，全文原样归档于 [archive/reports/O/A.md](../archive/reports/O/A.md)。

## W-6.2 与 W-6.3 · 2026-11-18

- `handoff/P8.md` 明确移交并允许供应方退役。Pipe `85ab97756420105bc33cbda3d5f8f82e278321b0` 含迁移提交 `3d24056` 和三个迁移路径。两份待删代码的 SHA-256 与 P8 记录一致。用该 Pipe 提交的隔离归档复验 CLI `--help` 和 taskless 单测，25 项通过。
- SP 从 `5ffbac79699505a76298172e8e6f28f7de3df88b` 提交并推送 `8d64f8422cf8a432dc1916dde8fb3ad640752c94`。删 Pipe 专用三文件、README 两处及 macOS/Linux 各一个旧测试步骤，共 5 路径、增加 1 行、删除 828 行。共享 workflow 字节仅有上述两处删除，全仓旧路径/命令引用为零。
- 本地 Swift build 与 162 项 XCTest、SDK 137 项单测（其中 conformance 14 项另行执行）、默认四份生成物字节比较、可选 1.5 的四份生成物和七个类型示例、schema/报告/边界验证均通过。系统 Python 缺 `jsonschema`，schema 检查切到 SP 已有 CI venv 后通过。
- 精确推送 [CI 44235573765](https://github.com/NorthBoundWisdom/SurfacePlugins/actions/runs/44235573765) 所有 macOS/Linux 步骤成功。工作流 74 秒含排队，macOS 工作 68 秒，Linux 工作 71 秒。证据 `build/w/a/`。冻结候选补丁 SHA-256 `91ecba6a91edf6e5c2241c9c435a8fa2c6056bf83711684cb03f9147ba3adf61`。
- [Provider 1.0 迁移盘点](W_PROVIDER10_MIGRATION.md) 记录调用、版本白名单及退役门。缺少原生诊断回读和通用就绪/路由证明。若现有宿主或部署证据无法满足既有安全门，可裁定添加只读证明。这一轮的验证范围限于软件。
