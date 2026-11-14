# X-Touch One 交接

## 2026-11-18 到货前首批开发

- `XTouchOneDev/main` 初始提交 `072ba72493a6a01a237dba1cb44a118e3e70413d` 已推送。依赖锁固定 Kit `b8816867aa978f6b5f07d4b2745f3bc34eeafe5a`。[设备仓提交](https://github.com/NorthBoundWisdom/XTouchOneDev/commit/072ba72493a6a01a237dba1cb44a118e3e70413d) · [Kit 精确 CI](https://github.com/NorthBoundWisdom/ControlSurfaceKit/actions/runs/44235016881)
- Swift 适配器覆盖四种固定 MIDI 模式，生成中性模拟输入和五类显示报文。推子位置与触摸分别报告，电机控制码只用于输入解析。
- 本机 macOS 通过 9 项 Swift 测试，其中固定模式用例覆盖 4 种模式和 35 个按钮地址。工作流语法检查与受管依赖的缺失、非受管目录、本地 Git 获取和脏检出检查通过。
- 固件、物理按键地址、USB 端点和显示渲染均待实机确认。[到货采样清单](../XTouchOneDev/README.md#到货后采样)
- 精确提交的 Checks `44320585139` 中，Linux 的 9 项测试通过，自运行创建到 Linux 作业完成为 55 秒，预算检查通过。截至 22:17（UTC+8），macOS 作业 `134858128312` 已排队逾 11 分钟，尚无执行记录。整轮已超过 300 秒。D41 例外须待 macOS 功能检查实际完成后判断。[精确提交 CI](https://github.com/NorthBoundWisdom/XTouchOneDev/actions/runs/44320585139)
- 同一 CI 随后以 `failure` 结束，从运行创建到结束为 902 秒。macOS 作业被取消且没有执行步骤，因此 D41 例外不成立，macOS CI 验收仍待补。[macOS 作业](https://github.com/NorthBoundWisdom/XTouchOneDev/actions/runs/44320585139/job/134858128312)
