# Behringer X-Touch One

![Behringer X-Touch One Desktop Panel](../assets/screenshots/xtouch-one.png)

**Device ID**: `xtouch-one`  
**Adapter path**: `src/Devices/XTouchOne/`

Behringer X-Touch One is a single-channel universal control surface with a 100mm motorized fader, push encoder with 13-segment LED ring, weighted jog wheel, 8-LED channel meter, LCD scribble strip, 12-character 7-segment timecode display, and 34 illuminated buttons.

---

## Automatic Protocol Detection

X-Touch One supports multiple boot-time hardware modes (held during power-on). AstroController automatically detects and tracks the active protocol from incoming hardware traffic—no manual reconfiguration required:

| Hardware Mode | Fader | Touch | Encoder | Jog Wheel | Buttons |
| --- | --- | --- | --- | --- | --- |
| **MCU** (`MC Std` / Logic / Pro / Ableton) | 14-bit Pitch Bend (`0xE0`) | Note `104` (`0x68`) | Relative CC `16` (`0x10`) | Relative CC `60` (`0x3C`) | MCU Note map |
| **MIDI / MidiRel** (Native) | 7-bit `CC 70` (Ch 1) | `Note 110` or `CC 110` | `CC 80` (abs or relative) | `CC 88` (relative) | Native Note map + `CC 64` footswitch |
| **CChg / CChgRel** | 7-bit `CC 70` | `CC 110` | `CC 80` | `CC 88` | CC button map |

When a native MIDI `CC 70` / `CC 80` / `CC 88` / `Note 110` frame arrives, the decoder seamlessly switches to native MIDI tracking and updates the on-screen fader, touch indicator, encoder ring, jog angle, and button LEDs in real time.

---

## Mode-Aware Motor & Display Feedback

- **Motor Classifier**: `XTouchOneSafetyGate` classifies **both** Pitch Bend (`0xE0`) and native `CC 70` as motorized fader commands so neither protocol can bypass the motor gate.
- **Display Feedback**: Supports MCU SysEx LCD scribble strip updates (`F0 00 00 66 14 12 ... F7`) and 7-segment assignment/timecode digits (`CC 64..75`) when local hardware output is explicitly unlocked.
- **Remote Restrictions (`D35`)**: In `hardware` origin mode, remote sessions cannot express motorized fader commands (`Pitch Bend`, `CC 70`) or `Program Change` messages.

---

## Quick Commands

```bash
# Launch desktop console targeting X-Touch One
AstroControllerQt --device xtouch-one

# Probe USB MIDI endpoints (works on macOS CoreMIDI, Windows WinMM, Linux ALSA)
astro-monitor probe --device xtouch-one --json

# Record incoming hardware traffic and verify zero unauthorized motor output
astro-monitor record --device xtouch-one --output xto-session.jsonl
astro-review xto-session.jsonl --device xtouch-one --require-complete

# Inspect live control profile and initial state snapshot
astro-monitor show --device xtouch-one --json
```
