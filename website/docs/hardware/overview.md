# Supported Hardware Overview

AstroController ships four **strictly isolated** hardware protocol adapters under `src/Devices/`. Each console has its own MIDI decoder, hardware feedback encoder, safety gate, and authentic interactive QML panel—with zero cross-device source dependencies enforced by `configs/check_boundaries.py`.

## Comparison Matrix

| Console | Device ID | Physical Controls | MIDI Modes Supported | Motor Recall | Remote Hardware Policy (D35) |
| --- | --- | --- | --- | --- | --- |
| [**PreSonus FaderPort v2**](faderport.md) | `faderport` | 1× 100mm motorized fader, 1× push encoder, 25 buttons, 8 RGB LEDs | Native & Mackie Control (MCU) | Local operator only (touch-gated) | Remote motor strictly denied |
| [**Behringer X-Touch One**](xtouch-one.md) | `xtouch-one` | 1× 100mm motorized fader, 1× encoder + 13-LED ring, jog wheel, 34 buttons, 8-LED meter, LCD scribble + 12-char 7-seg timecode | Auto-detects **MCU** and native **MIDI / MidiRel / CChg / CChgRel** | Local operator only (touch-gated, mode-aware) | Remote motor & Program Change denied |
| [**Behringer X-Touch Compact**](xtouch-compact.md) | `xtouch-compact` | 9× 100mm motorized faders, 16× encoders with LED rings, 39 illuminated buttons, Dual Layer A/B | Factory **Standard Mode** (Layer A & B, TX Ch 1–16 auto-lock) + read-only **MC Mode** fader/touch | Local operator only (touch-gated, `Unknown` layer blocked) | Remote motor & Program Change denied |
| [**Behringer BCR2000**](bcr2000.md) | `bcr2000` | 32× rotary encoders with 15-LED rings (8 push + 24 group), 20 buttons, 4-digit 7-seg display | Factory **Preset 1** multi-channel CC map + custom `.bcl` presets | None (LED rings + 7-seg SysEx feedback) | Dual-gated display (`write` + `displayPermission`) |

---

## Cross-Platform Native MIDI Transport

All four adapters ride on `ConsoleMIDI`, which converts raw MIDI bytes into Universal MIDI Packets (UMP) and applies deterministic endpoint matching via `DeviceMatcher`:

| OS | Backend | Endpoint Notes |
| --- | --- | --- |
| **macOS** | CoreMIDI (`CoreMIDITransport`) | Uses CoreMIDI client ports with live hot-plug discovery |
| **Windows** | WinMM (`WinMMTransport`) | Explicitly classifies software synths (`Microsoft GS Wavetable Synth`) as `Virtual` so `DeviceMatcher` never confuses them with physical consoles |
| **Linux** | ALSA Sequencer (`ALSATransport`) | Connects directly to ALSA `snd_seq` hardware clients (falls back cleanly when running headless without `snd-seq`) |
| **Testing / CI** | `LoopbackVirtualTransport` | Deterministic in-process virtual transport used by `astro-monitor --loopback` and CTest suites |

---

## Hardware Discovery Without Side Effects

Before opening any MIDI port or writing a single byte, inspect attached devices safely with `astro-monitor`:

```bash
# List all OS MIDI endpoints (read-only; never opens ports)
astro-monitor list --json

# Match connected endpoints against a specific hardware adapter rule
astro-monitor probe --device xtouch-one --json
```

!!! tip "Starting Safely in Hardware Mode"
    In the desktop application, switching from **Mock** to **Hardware** always starts in **Listen-Only (`INV-01`)** with **Motor Recall Gated (`INV-02`)**. Incoming fader, encoder, and button movements are immediately reflected in the UI and MIDI Monitor while every outbound byte remains blocked until you explicitly opt in.
