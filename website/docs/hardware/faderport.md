# PreSonus FaderPort v2

![PreSonus FaderPort v2 Desktop Panel](../assets/screenshots/faderport.png)

**Device ID**: `faderport`  
**Adapter path**: `src/Devices/FaderPort/`

PreSonus FaderPort v2 is a compact single-channel motorized production controller featuring a 100mm touch-sensitive fader, a pushable rotary encoder, 25 illuminated buttons (8 with RGB LED support), and dedicated transport controls.

---

## Protocol Support

- **Motorized Fader**: 14-bit Pitch Bend (`0xE0`) on Channel 1 (`0..16383`, normalized `0.0..1.0`).
- **Capacitive Fader Touch**: Note `0x68` (`104`) on Channel 1 (`velocity > 0` = touched, `0` = released).
- **Rotary Encoder**: Relative CC `0x10` (MCU V-Pot) and CC `0x3C` (Studio One Native), plus push Note `0x20`.
- **25 Buttons**: Standard Note On/Off messages across channel, automation, navigation, session, and transport rows.
- **RGB LED Feedback**: Native color extensions for `Arm`, `Mute`, `Solo`, `Bypass`, `Touch`, `Write`, `Read`, and `Marker` when output is enabled locally.

---

## Safety Guardrails

- **Capacitive Touch Gate (`INV-02`)**: Outbound motor commands are immediately aborted and suppressed whenever the operator's finger is detected on the fader cap, preventing mechanical fighting.
- **Rate Limit, Deadband & Hysteresis**: Fader recall updates are smoothed and rate-capped by `FaderPortSafetyGate` to avoid motor chatter.
- **Remote Motor Denial (`D35`)**: In `hardware` origin mode, MCP/remote clients cannot trigger motor recall or inject physical input.

---

## Quick Commands

```bash
# Launch desktop console in Mock + Listen-Only mode
AstroControllerQt --device faderport

# Probe connected USB FaderPort endpoints
astro-monitor probe --device faderport --json

# Record a read-only MIDI capture and audit it
astro-monitor record --device faderport --output fp-session.jsonl
astro-review fp-session.jsonl --device faderport --require-complete

# Start an MCP 2025-11-25 simulation session with writes enabled
astro-surface --device faderport --origin simulation --write
```
