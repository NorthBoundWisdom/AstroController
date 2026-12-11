# Behringer X-Touch Compact

![Behringer X-Touch Compact Desktop Panel](../assets/screenshots/xtouch-compact.png)

**Device ID**: `xtouch-compact`  
**Adapter path**: `src/Devices/XTouchCompact/`

Behringer X-Touch Compact provides 9 motorized 100mm faders (8 channel strips + 1 Main), 16 rotary encoders with LED rings, 39 illuminated buttons, and two hardware layers (**Layer A** and **Layer B**).

---

## Protocol Support & Layer Tracking

- **Factory Standard Mode (Primary)**:
  - **Layer A & Layer B**: Full CC/Note mapping for all 9 faders, 9 fader touch sensors, 16 encoders + push switches, and 39 buttons.
  - **TX Channel Auto-Lock**: Automatically locks onto the console's configured global MIDI channel (`1..16`) from valid incoming traffic without requiring manual channel configuration.
  - **Strict `Unknown` Layer State**: On startup or reconnect, the active hardware layer begins as `Unknown` until confirmed by hardware traffic or an explicit operator selection.
- **MC Mode (Read-Only Observation)**:
  - Incoming Mackie Control fader Pitch Bend (`0xE0..0xE8`) and fader touch (`Note 104..112`) frames are decoded for live observation and UI synchronization without emitting conflicting Standard Mode motor commands.

---

## Safety Guardrails (`D32` & `D35`)

- **Touch-Release Mismatch Persistence (`D32`)**: Releasing a fader does **not** clear a layer mismatch fault. Layer-switch assertions enforce the full touch gate across every path so a stale layer can never trigger an unexpected motor jump.
- **Touch-Gated Motor Recall**: Outbound motor CCs are blocked per-channel while any fader is touched, while the layer is `Unknown`, or while Listen-Only / Motor Gated is active.
- **Remote Restrictions (`D35`)**: Hardware origin remote sessions cannot emit motorized fader CCs or `Program Change` messages.

---

## Quick Commands

```bash
# Launch desktop console for X-Touch Compact
AstroControllerQt --device xtouch-compact

# Probe connected endpoints
astro-monitor probe --device xtouch-compact --json

# Record and audit a hardware capture
astro-monitor record --device xtouch-compact --output xtc-session.jsonl
astro-review xtc-session.jsonl --device xtouch-compact --require-complete
```
