# FaderPortDev

AstroController 的 PreSonus FaderPort v2（`PreSonus FP2`，2018 单推子款）设备适配器，使用 ControlSurfaceKit 的中性设备合同和 SurfacePlugins 的控制合同。`Native`（Studio One 原生模式，通道 1）已完成 macOS 在场实机验证。

从[文档目录](docs/README.md)进入 MIDI 协议参考与实机采样记录。

## 构建与测试

使用 Swift 6、Python 3 和 Git。最低 macOS 版本为 14，CI 也在 Linux 上运行。本设备位于 AstroController 单仓 `devices/faderport/`，直接通过相对路径引用同仓 `packages/` 中的公共包（无需跨仓锁文件或拉锁脚本）：

```sh
# 从单仓根目录运行完整测试与集成校验
python3 -B configs/workflow.py check faderport

# 或在 devices/faderport/ 内直接运行
swift test --scratch-path build/swiftpm
```

| 目标 / 公共包 | 内容 | 平台 |
|---|---|---|
| `FaderPortAdapter` | 编解码、能力声明、分帧、覆盖统计、推子保护与会话 | macOS、Linux |
| `FaderPortSurface` | 接到 SurfacePlugins 控制合同的实体与模拟 surface | macOS、Linux |
| `FaderPortCapture`、`faderport-review` | 设备捕获规格（复用 `ConsoleCapture` 与 `ConsoleSurfaceHost`） | macOS、Linux |
| `faderport-monitor` | 端点列出、监听、录制与 JSON 会话 CLI（复用 `ConsoleCoreMIDI`、`ConsoleSurfaceHost`） | 仅 macOS |
| `faderport-surface` | 标准输入输出上的 MCP 模拟与实体 Surface 服务（复用 `ConsoleSurfaceHost`） | 模拟 macOS、Linux；实体 macOS |
| `FaderPortPanel` | 面板布局、应用背后的控制台状态与工作区（复用 `ConsoleWorkspace`） | macOS、Linux |
| `FaderPortApp` | SwiftUI 面板应用（复用 `ConsoleAppKit` 外壳） | 仅 macOS |
| `FaderPortSimulator` | 按文档独立实现的设备模型，供测试和应用的模拟来源使用 | macOS、Linux |

## 离线适配器与协议

- 支持 `Native`（Studio One 原生模式，含 8 个 RGB 按键通道）与 `MCU` 两种固定通道 1 模式。
- 25 个按键（24 个带背光按键 + 编码器按压 `0x20`）使用通道 1 Note On（`0x90`，`0x7F` 按下、`0x00` 松开）。
- 8 个 RGB 按键（`Bypass`、`Touch`、`Write`、`Read`、`Link`、`Pan`、`Channel`、`Scroll`）在 `Native` 模式下支持 `0x91`/`0x92`/`0x93` 7-bit 红/绿/蓝亮度写入。
- 100 mm 电动推子使用通道 1 14-bit Pitch Bend（`0xE0 <lsb> <msb>`，范围 `0...16383`），电容触摸使用 Note On `0x90 0x68`（`0x7F`/`0x00`）。
- 旋转编码器使用相对 CC（`0xB0 0x10` / `0xB0 0x3C`），脚踏开关使用 Note On `0x90 0x66`。
- 电动推子 Pitch Bend（`0xE0`）永远不属于显示负载；远程合同与显示路径无法表达电机目标，电机召回仅限本机 `recallFader(to:at:)` 显式调用并受触摸门禁、死区/滞回和限频保护。

## 面板应用

`FaderPortApp` 的界面结构、配色和工作区（数值、按键灯、MIDI 监视、参数、组织、Agent、录制）与 `XTouchOneDev` 保持一致；左侧面板按 PreSonus FaderPort v2 正面布局绘制，含 24 个背光/RGB 按键、Session Navigator 旋钮和 100 mm 电动推子。

```sh
python3 -B configs/workflow.py app
```

截图命令（不打开窗口和 MIDI 端点）：

```sh
build/app/FaderPortApp.app/Contents/MacOS/FaderPortApp --snapshot panel.png --sample
```

## 命令行

```sh
swift run --scratch-path build/swiftpm faderport-monitor list
swift run --scratch-path build/swiftpm faderport-monitor probe --input <id> --seconds 10
swift run --scratch-path build/swiftpm faderport-monitor record --input <id> --mode Native --channel 1 \
    --source hardware --out capture.jsonl
swift run --scratch-path build/swiftpm faderport-review --require-complete capture.jsonl
```

### MCP 客户端入口

```sh
build/swiftpm/debug/faderport-surface --mode Native --write --agent-sim --robot-sim --chassis-sim --output-sim
```

macOS 实体入口：

```sh
build/swiftpm/debug/faderport-surface --mode Native --hardware-input <id> [--hardware-output <id> --write]
```

CoreMIDI 回环测试仅使用测试自建的虚拟端点，默认跳过，可通过 `python3 -B configs/workflow.py test --coremidi-loopback`（内部以 `CONSOLE_COREMIDI_TESTS=1` 运行 `ConsoleCoreMIDITests`）开启。

## 在场实机验证记录（2026-12-10，macOS）

- **设备**：`PreSonus FP2`（USB VID `0x194f` / PID `0x0205` / `bcdDevice 0x0343`，序列号 `FP2C19010209`），切换至 **Native（Studio One 原生）模式**（按住 `Next` 通电后按 `Solo`）。
- **输入采样**：全部 25 个物理按键（50/50 按下与松开，含 `SHIFT` 与全部灰区导航键、编码器按压 `0x20`）、蓝色旋钮顺逆时针（`B0 10 01`/`41` 及快转多步 `04`）、推子电容触摸（`90 68 7F`/`00`）与全 14-bit 连续 Pitch Bend 行程（`0...16383`）均 100% 实机吻合、0 条未识别报文（外接脚踏未接入，未采样）。
- **单色与 RGB 灯光**：目视确认 `Play` 绿灯常亮、`Solo` 闪烁、`Link` 紫红、`Pan` 纯红、`Read` 蓝色，随后全部熄灭。
- **电动推子召回**：实机确认未确认松手前门禁拒发（`contactUnknown`）；确认松手后平滑动位 `6000 → 11500 → 8192`，重复目标与 128 步死区抑制正常，且确认电机运动后硬件不回传位置报文。
- **MCP 实体服务**：`faderport-surface --hardware-input ... --hardware-output ... --write` 实机连接成功，远程输入与远程推子电机反馈均被拒绝，按键灯反馈正常。
- **未验证项**：外接脚踏开关（`0x66`）、MCU 模式专有映射、显示吞吐上限及断开重连订阅前报文。
