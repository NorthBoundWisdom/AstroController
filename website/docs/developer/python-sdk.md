# Python SDK (`surface_control`)

AstroController ships a zero-dependency, standard-library-only Python client SDK under `packages/SurfacePlugins/clients/python/surface_control/` supporting Surface Control contracts **1.0 through 1.5**, explicit `simulation`/`hardware` source allowlisting, monotonic cursor tracking, and deterministic edge extraction.

---

## Design Principles

- **Standard Library Only**: Zero third-party Python dependencies (`json`, `urllib`, `time`, `math`, `re`).
- **No Automatic Command Retries**: Transport failures raise `SurfaceError` and leave write outcomes explicitly unknown rather than silently re-sending commands.
- **Snapshots Are Cursors, Not Intents**: `bootstrap()` initializes sequence cursors from a snapshot; only subsequent, fresh, accepted input edges emit user intents.
- **Explicit Source Allowlisting (`D35`)**: `Client(..., accepted_sources=("simulation",))` rejects hardware endpoints unless `"hardware"` is explicitly opted in.

---

## Running the Built-in SDK Test Suite

The Python SDK and cross-language conformance fixtures come with 161 automated `unittest` cases:

```bash
python3 -m unittest discover -s packages/SurfacePlugins/clients/python/tests -v
```

You can also validate all JSON schemas and frozen contract fixtures directly:

```bash
python3 -B packages/SurfacePlugins/scripts/validate_surface_control_schemas.py
```

---

## Quick Usage

Add `packages/SurfacePlugins/clients/python` to `PYTHONPATH` (or import it directly from your automation project):

```python
import sys
sys.path.insert(0, "packages/SurfacePlugins/clients/python")

from surface_control import (
    Client,
    CommandCursor,
    InputEventCursor,
    SurfaceError,
    mapping_revision,
)

# 1. Pin to a loopback HTTP MCP surface endpoint and explicit instance ID
client = Client(
    url="http://127.0.0.1:18421/mcp",
    token="your-session-token",
    instance_id="astro-instance-01",
    accepted_sources=("simulation",),  # add "hardware" only when intentionally consuming physical hardware
)

# 2. Discover profile, contract version, and mapping_revision
profile = client.discover()
print("Profile:", profile["id"], "Mapping revision:", mapping_revision(profile))

# 3. Bootstrap an InputEventCursor from the initial snapshot
cursor = InputEventCursor(client, max_age=2.0)
cursor.bootstrap(client.snapshot())

# 4. Poll fresh accepted input events
for event in cursor.poll():
    if cursor.fresh(event):
        print(event["control_id"], event["value"], event["sequence"])
```

---

## Key Classes & Helpers

| Symbol | Purpose |
| --- | --- |
| `Client` | Loopback MCP HTTP client pinned to `url`, `token`, `instance_id`, and `accepted_sources`. Exposes `discover()`, `snapshot()`, `input(...)`, `feedback(...)`, `renew(...)`, and `reset()`. |
| `EventCursor` | Tracks `latest_sequence` across `surface_control_events` polls, enforces monotonic `epoch` / `mapping_revision` identity, and checks event freshness (`max_age`). |
| `InputEventCursor` | Subclass of `EventCursor` tracking `latest_input_sequence` for contract 1.3+ input-only consumption. |
| `BinaryRoleCursor` / `CommandCursor` | Maps discrete control IDs onto caller-supplied business roles and emits rising/falling command edges only after fresh verification. |
| `mapping_revision(profile)` | Computes the canonical SHA-256 revision of a control profile's mapping-relevant fields (byte-for-byte identical to the C++ implementation in `SurfacePlugins`). |
| `SurfaceError` | Raised on contract violations, stale CAS sequences, rejected sources, or transport errors (`err.code`). |

---

## Talking to Local `astro-surface` Over Stdio

For local process-to-process integration without an HTTP bridge, spawn `astro-surface` directly over stdio using JSON-RPC 2.0:

```python
import json
import subprocess

proc = subprocess.Popen(
    [
        "build/qt/bin/astro-surface",
        "--device", "xtouch-one",
        "--origin", "simulation",
        "--write",
    ],
    stdin=subprocess.PIPE,
    stdout=subprocess.PIPE,
    text=True,
)

def rpc(payload):
    proc.stdin.write(json.dumps(payload) + "\n")
    proc.stdin.flush()
    return json.loads(proc.stdout.readline())

rpc({
    "jsonrpc": "2.0",
    "id": 1,
    "method": "initialize",
    "params": {
        "protocolVersion": "2025-11-25",
        "capabilities": {},
        "clientInfo": {"name": "python-demo", "version": "0.1"},
    },
})
proc.stdin.write(json.dumps({"jsonrpc": "2.0", "method": "notifications/initialized"}) + "\n")
proc.stdin.flush()

state = rpc({
    "jsonrpc": "2.0",
    "id": 2,
    "method": "tools/call",
    "params": {"name": "surface_control_state", "arguments": {}},
})
print(json.loads(state["result"]["content"][0]["text"]))
proc.terminate()
```

---

## Reference Packages & Fixtures

- **Client SDK**: [`packages/SurfacePlugins/clients/python/surface_control/`](https://github.com/NorthBoundWisdom/AstroController/tree/main/packages/SurfacePlugins/clients/python/surface_control)
- **Frozen Contract Fixtures (`v1.0`–`v1.4`)**: [`packages/SurfacePlugins/fixtures/`](https://github.com/NorthBoundWisdom/AstroController/tree/main/packages/SurfacePlugins/fixtures)
- **Protocol & Conformance Specs**: [`packages/SurfacePlugins/docs/`](https://github.com/NorthBoundWisdom/AstroController/tree/main/packages/SurfacePlugins/docs)
