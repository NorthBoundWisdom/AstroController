# B BCR2000

W 轮已结，全文原样归档于 [archive/reports/W/B.md](../archive/reports/W/B.md)。

## 2026-11-19 第三方 BCR2000 开发资料落地

- BCR2000Dev 提交 `82550fdd03d35373bf0d3cf23b7a9ceaac6dddec` 已推送 `main`。BCL 是设备专属协议，代码放在 BCR 宿主。
- `BCRProfileTool --inspect-preset` 输出地址、模式、位宽、自定义输出位置、重复地址及存储指令。命令行核对了 4 个公开预设文件和损坏输入。
- BCL 写入拒绝和超时显示失败行、命令与已确认行数。补充 Mock 分页闭环、OSC 对端重启与旧数据拒绝回归。
- 本地 Swift 收录 921 项，920 通过，1 项在场实机测试跳过。239 项构建工作流、6 项 Python 客户端、边界与格式检查、隔离 App 的两版 MCP 及模拟设备对齐与恢复通过。
- [精确提交的 CI](https://github.com/NorthBoundWisdom/BCR2000Dev/actions/runs/44485686907) 三项均通过，运行耗时 193 秒。Relative／NRPN 和非当前组灯环的实体资格留待在场测试。

## 2026-11-19 BCR 预设兼容性与回写诊断补齐

- BCR2000Dev 提交 `2c71f9245a8c48912684ef49accbcb889d581ea1` 已推送 `main`。批量按钮学习和预检共用解析，覆盖标准 Note 与历史带零释放值的格式。
- 离线诊断读取整库 SysEx 的 14 位索引回绕，保留绝对行号，并显示全局 `Dead Time` 和 `Transmission Interval`。实机回写时序按开发指南留待在场测试。
- 本地 Swift 收录 924 项，923 通过，1 项在场实机测试跳过。239 项构建工作流、6 项 Python 客户端、边界与格式检查、隔离 App 两版 MCP 通过。
- CLI 验证 32 槽、17,701 帧，在第 16,385 行回绕，且标准 Note 和 CC 均成功暂存。前轮四个公开预设文件继续通过预检。
- [精确提交的 CI](https://github.com/NorthBoundWisdom/BCR2000Dev/actions/runs/44488498326) 三项均通过，总耗时 161 秒。
