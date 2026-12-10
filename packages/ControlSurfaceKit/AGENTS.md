# ControlSurfaceKit rules

Organization: NorthBoundWisdom. License: MIT. Lives in-tree at `packages/ControlSurfaceKit/` in the
`AstroController` monorepo; root [AGENTS.md](../../AGENTS.md) applies.

This package owns deterministic device-neutral value types and pure functions.
Production code imports only Foundation and earlier targets in the enforced DAG.
Every exposed value must be Sendable. Time and endpoint identities are supplied
by the caller. No I/O, clocks, timers, callbacks, mutable globals or device names,
addresses, counts, layouts, protocol codecs or device safety policies in Sources.
Never store a second parameter authority or reimplement SurfacePlugins parameter
quantization, business plugins, or control-contract sessions. Neither base package
depends on the other; hosts and mid-layer packages compose opaque IDs.

`SurfaceDeviceConformance` is test support, forbidden as a production dependency.
Device-specific safety remains in device adapters. No real hardware is connected by this package.

Before committing from the monorepo root:
```bash
python3 -B configs/check_boundaries.py
python3 -B configs/workflow.py check control-surface-kit
```
And inside `packages/ControlSurfaceKit/`:
```bash
python3 -B scripts/check_boundaries.py
python3 -B -m unittest discover -s scripts/tests -q
```
