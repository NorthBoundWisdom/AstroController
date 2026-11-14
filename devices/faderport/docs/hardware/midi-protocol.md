# PreSonus FaderPort v2 (`PreSonus FP2`) MIDI 协议参考

> 状态：**2026-12-10 macOS 实机验证通过（Native 模式）**。全部 25 个按键、蓝色旋钮（`B0 10`）、14-bit 推子（`E0`，满程 `0...16383`）、推子触摸（`90 68`）、单色常亮/闪烁 LED、RGB 通道（`0x91/0x92/0x93`）与受门禁保护的电动推子召回均已在真机 `PreSonus FP2` 上确认。外接脚踏开关（`0x66`）尚未接入实机。

## USB 与 CoreMIDI 识别

- 厂商：`PreSonus`（USB VID `0x194f`）
- 型号：`PreSonus FP2`（USB PID `0x0205`）
- 端点：1 个 CoreMIDI Source（`PreSonus FP2`）与 1 个 CoreMIDI Destination（`PreSonus FP2`）

## 模式与通道

- `Native`（Studio One 原生模式）：通道 1（`0x90` / `0xB0` / `0xE0`）承载按键、单色 LED、编码器、脚踏与电动推子；通道 2/3/4（`0x91` / `0x92` / `0x93`）承载 8 个 RGB 按键的红/绿/蓝 7-bit 亮度。
  - 进入 Native 模式（手册）：按住 **Next** 通电，随后按 **Solo**。
- `MCU`（Mackie Control Universal 模式）：通道 1 承载同组按键、单色 LED、编码器、脚踏与电动推子，不包含 Native RGB 颜色写入。

## 连续与开关控件

| 控件 | 元素 ID | 方向 | 报文 | 说明 |
|---|---|---|---|---|
| 电动推子 | `fader` | 输入 / 本地召回 | `E0 <lsb> <msb>` | 14-bit Pitch Bend（`0...16383`，1024 级硬件步进）；出站仅限本机 `recallFader` |
| 推子触摸 | `fader` (`contactBegan`/`contactEnded`) | 仅输入 | `90 68 7F` / `90 68 00` | 电容触摸 |
| 旋转编码器 | `encoder.turn` | 仅输入 | `B0 10 <val>`（兼容 `B0 3C <val>`） | 相对增量：bit 6 为方向标志（`0x01..0x3F` 正向，`0x41..0x7F` 反向） |
| 脚踏开关 | `foot-switch` | 仅输入 | `90 66 7F` / `90 66 00` | 外接脚踏 |

## 按键与背光地址表（通道 1 Note `0x90`）

按下发 `7F`，松开发 `00`；LED 写 `00`（灭）、`01`（闪）、`7F`（亮）。标有 RGB 的 8 个按键在 `Native` 模式下额外支持 `91 <id> <r>`、`92 <id> <g>`、`93 <id> <b>`（`00..7F`）。

| 组 | 标签 | Hex | Dec | LED |
|---|---|---:|---:|---|
| 通道条 | SOLO | `0x08` | 8 | 单色（琥珀/黄） |
| 通道条 | MUTE | `0x10` | 16 | 单色（红） |
| 通道条 | ARM | `0x00` | 0 | 单色（红） |
| 通道条 | SHIFT | `0x46` | 70 | 单色（白） |
| 自动化 | BYPASS | `0x03` | 3 | **RGB** |
| 自动化 | TOUCH | `0x4D` | 77 | **RGB** |
| 自动化 | WRITE | `0x4B` | 75 | **RGB** |
| 自动化 | READ | `0x4A` | 74 | **RGB** |
| 导航模式 1 | LINK | `0x05` | 5 | **RGB** |
| 导航模式 1 | PAN | `0x2A` | 42 | **RGB** |
| 导航模式 1 | CHANNEL | `0x36` | 54 | **RGB** |
| 导航模式 1 | SCROLL | `0x38` | 56 | **RGB** |
| 导航模式 2 | MASTER | `0x3A` | 58 | 单色（蓝） |
| 导航模式 2 | CLICK | `0x3B` | 59 | 单色（蓝） |
| 导航模式 2 | SECTION | `0x3C` | 60 | 单色（蓝） |
| 导航模式 2 | MARKER | `0x3D` | 61 | 单色（蓝） |
| 导航 | PREV | `0x2E` | 46 | 单色（白） |
| 导航 | ENCODER PUSH | `0x20` | 32 | 无 LED |
| 导航 | NEXT | `0x2F` | 47 | 单色（白） |
| 走带 1 | LOOP | `0x56` | 86 | 单色（蓝） |
| 走带 1 | REW | `0x5B` | 91 | 单色（白） |
| 走带 1 | FWD | `0x5C` | 92 | 单色（白） |
| 走带 2 | STOP | `0x5D` | 93 | 单色（琥珀） |
| 走带 2 | PLAY | `0x5E` | 94 | 单色（绿） |
| 走带 2 | REC | `0x5F` | 95 | 单色（红） |
