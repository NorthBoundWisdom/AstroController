# Avid / Digidesign Command|8 Protocol & Bring-Up Baseline

## 1. USB & CoreMIDI Hardware Identity (Live-Verified)

Verified on real hardware connected via USB to macOS (Apple Silicon, class-compliant `AppleUSBAudio` driver, no Avid kernel driver installed):

- **USB Vendor ID / Product ID**: `0x0DBA` / `0x8000` (`Digidesign Inc`, `Command8`, USB Full Speed 12 Mbps, `bcdDevice = 2`)
- **CoreMIDI Endpoints** (`astro-monitor list --json`):
  - Input: `Command8 Port 1` (control surface), `Command8 Port 2` (rear DIN MIDI In)
  - Output: `Command8 Port 1` (control surface), `Command8 Port 2` (rear DIN Out 1), `Command8 Port 3` (rear DIN Out 2)
- **Endpoint Matching Rule**: matches `Command8` / `Command|8` and excludes `Port 2`, `Port 3`, `MIDI 2`, `MIDI 3` so only the control surface port (`Command8 Port 1`) is opened.

## 2. Native Mode Wire Protocol (MIDI Channel 1 on Port 1)

| Subsystem | Wire Format | Live Hardware Status |
|---|---|---|
| Online Handshake / Heartbeat | `90 00 7F` | **Live-verified**: Port 1 echoes `90 00 7F` (~152–160 ms wake from offline, ~3.4–6.7 ms while online); Port 2/3 silent; stays online >16 s without unsolicited beacon spam |
| Motorized Fader (8×, 10-bit) | `B0 ((p & 7) << 3 \| strip) (p >> 3)`, `strip ∈ 0..7`, `p ∈ 0..1023` | Reference-verified across 3 open-source hardware implementations; awaits in-person physical sweep & motor recall test |
| Capacitive Fader Touch (8×) | `90 05 (0x40 \| strip)` touch / `90 05 strip` release | Reference-verified; awaits in-person touch verification |
| Endless Encoders (8×, relative) | `B0 (0x40 + strip) vv` (`0x41` = +1 CW, `0x3F` = -1 CCW) | Reference-verified; awaits in-person encoder turn verification |
| Buttons & Backlit LEDs (81×) | `90 note (0x40 \| subId)` on/down, `90 note subId` off/up | Non-motor TX accepted silently on Port 1; physical key press verification awaits in-person operator |
| Output-Only Strip LEDs | Note `0x01` (green Select LED), Note `0x04` (red Rec-Arm LED) | Non-motor TX accepted silently on Port 1; visual confirmation awaits in-person operator |
| Strip Meters (8×, 6-segment) | `90 (0x40 \| mask6) strip` (`90 40 strip` clears) | Non-motor TX accepted silently on Port 1; visual confirmation awaits in-person operator |
| 11-LED Encoder Rings (8×) | `F0 13 01 00 aa ll F7`, `aa = ((mask >> 7) & 0x0F) << 3 \| strip`, `ll = mask & 0x7F` | Non-motor TX accepted silently on Port 1; visual confirmation awaits in-person operator |
| 2×56-Char LCD Scribble Strip | `F0 13 01 40 cell 7F 00 c1..c7 F7` (top `0x00..0x07`, bottom `0x10..0x17`) | Non-motor TX accepted silently on Port 1; visual confirmation awaits in-person operator |

## 3. Safety Boundaries (INV-01 / INV-03 / D32 / D35)

- Default startup is `Mock` + `listenOnly = true` + `motorRecallEnabled = false` (zero bytes sent to physical hardware).
- In `Hardware` + `observe` / listen-only mode, even the `90 00 7F` heartbeat is NOT transmitted until the operator explicitly enables write output (`--write` or UI `允许发送`).
- Remote paths (`isRemote == true` / MCP `origin=hardware`) unconditionally refuse all motor fader messages (`B0 00..3F vv`, plus Pitch Bend `E0` and Program Change `C0` defense-in-depth).
- Local motorized fader recall enforces per-strip touch gating, deadband (`8/1023`), reversal hysteresis (`16/1023`), and per-strip rate limiting (`10 Hz`).
