# CLI & MCP 2025-11-25 Reference

AstroController builds three standalone, zero-GUI headless executables alongside `AstroControllerQt`:

- **`astro-surface`** — MCP 2025-11-25 JSON-RPC 2.0 server over stdio
- **`astro-monitor`** — MIDI endpoint discovery, probing, state inspection, JSONL capture, and interactive JSON sessions
- **`astro-review`** — Offline JSONL capture validator and motor-output auditor

---

## `astro-surface` (MCP 2025-11-25 Server)

```bash
astro-surface [options]
```

| Option | Default | Description |
| --- | --- | --- |
| `--device <id>` | `faderport` | Target surface: `faderport`, `xtouch-one`, `xtouch-compact`, `bcr2000` |
| `--origin <origin>` | `simulation` | Immutable session origin: `simulation` (contract 1.3) or `hardware` (contract 1.4) |
| `--write` | off | Enable write tools (`set_input`, `hold_input`, `release_input`) in **simulation** mode only |
| `--admin` | off | Enable `surface_control_reset` in **simulation** mode (requires `--write`) |
| `--hardware-output <policy>` | `observe` | Hardware output policy: `observe` (read-only) or `write` |
| `--allow-display-feedback` | off | Authorize remote-safe display feedback (must be combined with `--hardware-output write`) |
| `--agent-sim` | off | Enable simulated `Agent` business plugin |
| `--robot-sim` | off | Enable simulated `Robot` business plugin |
| `--chassis-sim` | off | Enable simulated `Chassis` business plugin |
| `--output-sim` | off | Enable simulated `ParameterOutput` business plugin |

### Core MCP Tools (`surface_control_*`)

| Tool Name | Availability | Purpose |
| --- | --- | --- |
| `surface_control_describe` | Always | Returns `instance_id`, `origin`, contract version, `epoch`, `mapping_revision`, and full control profile |
| `surface_control_state` | Always | Returns current snapshot, `latest_sequence`, `latest_input_sequence`, active holds, and all control values |
| `surface_control_events` | Always | Polls bounded event journal entries after a caller-supplied `after_sequence` cursor |
| `surface_control_set_input` | `simulation` + `--write` | Applies a normalized/discrete control input with optional optimistic concurrency (`expected`) |
| `surface_control_hold_input` | `simulation` + `--write` | Begins or renews a bounded hold (`max_hold_s`) that returns cleanly to `rest_value` on expiry |
| `surface_control_release_input` | `simulation` + `--write` | Releases an active hold immediately |
| `surface_control_reset` | `simulation` + `--write --admin` | Resets simulation state and increments `epoch` |

### Optional Simulated Business Plugin Tools

When launched with `--robot-sim`, `--chassis-sim`, or `--output-sim`, `astro-surface` additionally exposes:

- `surface_robot_snapshot`
- `surface_chassis_snapshot`
- `surface_output_snapshot`, `surface_output_enable`, `surface_output_disable`

### Minimal MCP Stdio Handshake (JSON-RPC 2.0)

```bash
printf '%s\n' \
  '{"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-11-25","capabilities":{},"clientInfo":{"name":"cli","version":"0.1"}}}' \
  '{"jsonrpc":"2.0","method":"notifications/initialized"}' \
  '{"jsonrpc":"2.0","id":2,"method":"tools/list","params":{}}' \
  '{"jsonrpc":"2.0","id":3,"method":"tools/call","params":{"name":"surface_control_describe","arguments":{}}}' \
| build/qt/bin/astro-surface --device xtouch-one --origin simulation
```

---

## `astro-monitor`

```bash
astro-monitor <subcommand> [options]
```

| Subcommand | Description |
| --- | --- |
| `list` | Enumerate OS MIDI endpoints (read-only; never opens ports or writes bytes) |
| `probe` | Match endpoints against the selected `--device` matching rule |
| `show` | Print device descriptor, control/workspace profiles, and initial state snapshot |
| `record` | Record read-only incoming MIDI frames to a `.jsonl` capture file |
| `session` | Run an interactive line-delimited JSON control session over stdin/stdout |

Common flags:

```bash
--device <faderport|xtouch-one|xtouch-compact|bcr2000>
--origin <simulation|hardware>
--loopback                       # Deterministic in-process LoopbackVirtualTransport
--output, --out <path.jsonl>     # Destination file for `record`
--input <endpoint-id>            # Explicit MIDI input endpoint ID for `record`
--mode <label>                   # Capture mode label (default: observe)
--include-virtual                # Include virtual OS endpoints in probe/record
--write                          # Allow set_input during simulation `session`
--json                           # Machine-readable JSON output
```

---

## `astro-review`

```bash
astro-review <capture.jsonl> [options]
```

| Option | Description |
| --- | --- |
| `--device <id>` | Assert capture metadata matches the expected hardware device ID |
| `--require-complete` | Fail if the capture file lacks a clean completion marker / footer |
| `--allow-motor-output` | Allow authorized local-operator motor frames during review |
| `--json` | Emit structured review summary and violation diagnostics as JSON |
