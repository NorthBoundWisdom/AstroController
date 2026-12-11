# Quick Start (5 Minutes)

This walkthrough takes you from zero to controlling a simulated or physical console from both the desktop UI and Python/MCP code.

## Step 1: Explore Safely in Mock Mode

Launch the desktop app with any of the four supported surfaces:

```bash
python3 -B configs/qt_workflow.py launch --device xtouch-one
# Other devices: faderport, xtouch-compact, bcr2000
```

- The app always starts in **Mock** mode with **Listen-Only** active and **Motor Recall** disabled (`INV-01` / `INV-02`).
- Drag the fader, rotate encoders, or click buttons on the console panel to inspect live MIDI packets, normalized values, and workspace bindings in the bottom drawer and right-hand Inspector.

## Step 2: Connect Real Hardware (Listen-Only)

1. Plug in your USB MIDI controller (for example, a **Behringer X-Touch One** or **PreSonus FaderPort v2**).
2. Switch the header toggle from **Mock** to **Hardware**.
3. AstroController automatically matches your hardware's USB MIDI endpoints via `DeviceMatcher` and opens them in **Listen-Only** mode—zero bytes are sent to your hardware.
4. Move the physical fader or turn an encoder: the on-screen panel, Values tab, Inspector, and MIDI Monitor follow in real time.

!!! warning "Manual LED & Motor Testing"
    To test LED feedback or local motor fader recall, you must explicitly unlock **Listen-Only** (and separately enable **Motor Recall** for motorized faders) in the header bar. Switching devices or re-entering Hardware mode always resets back to Listen-Only.

## Step 3: Probe & Record from the Command Line

Use `astro-monitor` for strictly read-only discovery and JSONL MIDI capture:

```bash
# List all OS MIDI endpoints without opening any ports
build/qt/bin/astro-monitor list --json

# Match endpoints for a specific hardware console
build/qt/bin/astro-monitor probe --device xtouch-one --json

# Record an incoming listen-only capture (press Ctrl+D / EOF to stop)
build/qt/bin/astro-monitor record --device xtouch-one --output capture.jsonl

# Audit the capture (verifies framing, device identity, and zero unauthorized motor bytes)
build/qt/bin/astro-review capture.jsonl --expected-device xtouch-one --require-complete
```

## Step 4: Integrate with Python via MCP 2025-11-25

`astro-surface` exposes any console as a line-delimited JSON-RPC 2.0 MCP server over `stdin`/`stdout`:

```python
import json
import subprocess

proc = subprocess.Popen(
    [
        "build/qt/bin/astro-surface",
        "--device", "faderport",
        "--origin", "simulation",
        "--write",
    ],
    stdin=subprocess.PIPE,
    stdout=subprocess.PIPE,
    text=True,
)

def call(msg: dict) -> dict:
    proc.stdin.write(json.dumps(msg) + "\n")
    proc.stdin.flush()
    return json.loads(proc.stdout.readline())

# 1. MCP handshake
init = call({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
        "protocolVersion": "2025-11-25",
        "capabilities": {},
        "clientInfo": {"name": "quickstart", "version": "0.1.0"},
    },
})
proc.stdin.write(json.dumps({"jsonrpc": "2.0", "method": "notifications/initialized"}) + "\n")
proc.stdin.flush()

# 2. Discover control profile and concurrency tokens
desc_resp = call({
    "jsonrpc": "2.0",
    "id": 2,
    "method": "tools/call",
    "params": {"name": "surface_control_describe", "arguments": {}},
})
desc = json.loads(desc_resp["result"]["content"][0]["text"])
print("Profile:", desc["profile"]["id"], "version:", desc["contract_version"])

# 3. Inject a simulated fader move (allowed ONLY in --origin simulation --write)
set_resp = call({
    "jsonrpc": "2.0",
    "id": 3,
    "method": "tools/call",
    "params": {
        "name": "surface_control_set_input",
        "arguments": {
            "control_id": "fader",
            "encoding": "scalar",
            "value": 8192,
            "expected": desc["expected"],
            "expected_input_sequence": desc["latest_input_sequence"],
        },
    },
})
print("Set input:", json.loads(set_resp["result"]["content"][0]["text"]))
proc.terminate()
```

Next steps:
- Read the [Hardware Guides](../hardware/overview.md) for device-specific MIDI modes and presets.
- Review [Safety Invariants](../developer/safety.md) before connecting physical hardware to automated pipelines.
- Browse the full [CLI & MCP Reference](../developer/cli-mcp.md).
