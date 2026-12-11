# Safety Invariants

Hardware control surfaces with motorized faders and connected automation consumers require deterministic, fail-closed safety guarantees. AstroController enforces these invariants in code, tests, and offline capture audits.

---

## Core Invariants

### `INV-01` — Listen-Only by Default

- Every desktop session and hardware CLI defaults to **Listen-Only** (`--hardware-output observe`).
- Outbound MIDI writes are blocked at the transport/safety-gate boundary until an operator explicitly unlocks output locally.
- Read-only discovery (`astro-monitor list`, `astro-monitor probe`) never opens MIDI output ports or transmits any bytes.

### `INV-02` — Touch-Gated Motorized Faders

- Motorized fader recall is **gated by default** and never fires automatically on startup or device reconnect (`D33`).
- Whenever a fader's capacitive touch sensor reports contact (`touched = true`), outbound motor commands for that fader are immediately cancelled and suppressed.
- Releasing a fader on a multi-layer console (`X-Touch Compact`) does **not** clear a layer mismatch fault (`D32`); the operator must confirm the active layer explicitly.

### `D35` — Strict `simulation` vs. `hardware` Origin Boundary

Every control session declares an immutable `origin`:

| Capability | `--origin simulation` (Contract `1.3`) | `--origin hardware` (Contract `1.4`) |
| --- | --- | --- |
| Read state & event journal (`describe`, `state`, `events`) | Allowed | Allowed |
| Remote input injection (`set_input`, `hold_input`, `release_input`) | Opt-in via `--write` | **Permanently forbidden** |
| Remote session reset (`reset`) | Opt-in via `--write --admin` | **Permanently forbidden** |
| Remote motorized fader / Program Change output | Simulated only | **Permanently forbidden** |
| Remote hardware display feedback (BCR2000 LED rings / 7-seg) | Simulated only | Requires **both** `--hardware-output write` **and** `--allow-display-feedback` |

!!! warning "No Real Actuators"
    AstroController treats simulated domain plugins (`--agent-sim`, `--robot-sim`, `--chassis-sim`, `--output-sim`) strictly as rehearsal targets. Connecting a physical robot or chassis actuator requires an independent safety review on the execution side and is outside the scope of this repository.

---

## Domain Safety Gates (`D11` – `D15`)

When running domain control loops via `SurfacePlugins`:

- **Freshness & Heartbeat (`D11`)**: Outbound commands are rejected unless a fresh, trusted actual observation exists. Remote clients can never inject fake actuals.
- **Strict Finite Validation (`D13`)**: Non-finite values (`NaN`, `±Infinity`) trigger an `invalidActual` fault and disarm output until a valid actual and explicit off/on cycle occur. No epsilon relaxation is permitted.
- **Deterministic Monotonic Clocks (`D14`, `D15`)**: Control sessions accept injected monotonic timestamps; realtime sessions reject manual time advance (`advance`), and catch-up stalls exceeding 2 seconds automatically fault, revoke write authority, and freeze output.

---

## Auditing Hardware Captures Offline

Use `astro-review` to verify that a recorded hardware MIDI capture contains **zero** unauthorized motor traffic:

```bash
# Record a hardware session
astro-monitor record --device xtouch-one --output run.jsonl

# Audit the capture (exits non-zero if any unexpected motor output is present)
astro-review run.jsonl --device xtouch-one --require-complete --json
```

If you intentionally ran a local operator motor-recall test and want `astro-review` to account for authorized motor frames, pass `--allow-motor-output` explicitly.
