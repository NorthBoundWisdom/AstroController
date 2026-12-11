# Architecture

AstroController is a single C++20 + Qt 6 monorepo organized into strict, acyclic layers. The layering rules are not advisory—they are enforced automatically on every local check and CI run by `python3 -B configs/check_boundaries.py`.

---

## Layer Diagram

```text
┌─────────────────────────────────────────────────────────────────────────┐
│  Applications                                                           │
│  apps/AstroControllerQt (Qt Quick/QML + GeoControls)                    │
│  apps/cli (astro-surface, astro-monitor, astro-review)                  │
└───────────────────────────────┬─────────────────────────────────────────┘
                                │
        ┌───────────────────────┴───────────────────────┐
        ▼                                               ▼
┌───────────────────────────┐            ┌──────────────────────────────┐
│  src/ConsoleUI            │            │  src/ConsoleSurfaceHost      │
│  Qt Quick bridge & panels │            │  MCP 2025-11-25 stdio,       │
│  (GeoControlsSetup)       │            │  MonitorCLI, ReviewCLI       │
└─────────────┬─────────────┘            └──────────────┬───────────────┘
              │                                         │
              ▼                                         │
┌───────────────────────────────────────────┐           │
│  src/Devices/ (Strictly Isolated)         │           │
│  FaderPort | XTouchOne | XTouchCompact |  │◄──────────┘
│  BCR2000  (ZERO cross-device imports)     │
└───────┬───────────────────┬───────────────┘
        │                   │
        ▼                   ▼
┌──────────────────┐  ┌──────────────────┐  ┌──────────────────┐
│ src/ConsoleMIDI  │  │src/ConsoleCapture│  │src/ConsoleWorkspace│
│ UMP, Matcher,    │  │ JSONL recorder,  │  │ Bindings, Macros,│
│ CoreMIDI/WinMM/  │  │ Framer, Reviewer │  │ Scenes, Undo/Redo│
│ ALSA, Loopback   │  │ & Motor Auditor  │  │ JSON Persistence │
└────────┬─────────┘  └────────┬─────────┘  └────────┬─────────┘
         │                     │                     │
         └─────────────────────┼─────────────────────┘
                               ▼
    ┌────────────────────────┐   ┌────────────────────────────┐
    │ src/ControlSurfaceKit  │   │ src/SurfacePlugins         │
    │ Qt6::Core ONLY         │ ✕ │ Qt6::Core ONLY             │
    │ Deterministic kernel   │   │ Contracts 1.3/1.4, safety  │
    │ (ZERO domain deps)     │   │ gates, 4 business plugins  │
    └────────────────────────┘   └────────────────────────────┘
                 ▲  NO MUTUAL DEPENDENCY  ▲
```

---

## Module Responsibilities

| Path | Dependencies | Purpose |
| --- | --- | --- |
| `src/SurfacePlugins/` | `Qt6::Core` only | Shared control surface contracts (1.3 simulation, 1.4 hardware), `SurfaceControlSession`, safety gate types, and four synchronous domain plugins (`Agent`, `Robot`, `Chassis`, `ParameterOutput`). Zero UI, MIDI, timer, or clock side effects—timestamps are always injected. |
| `src/ControlSurfaceKit/` | `Qt6::Core` only | Deterministic controller kernel (context runtime, reducer, scheduler, feedback dispatch). Strictly **zero** dependency on `SurfacePlugins` or any hardware adapter. |
| `src/ConsoleMIDI/` | `Qt6::Core` + OS MIDI | Universal MIDI Packet (UMP) codec, `DeviceMatcher`, auto-reconnect monitor, and native backends (`CoreMIDITransport`, `WinMMTransport`, `ALSATransport`, `LoopbackVirtualTransport`). |
| `src/ConsoleCapture/` | `Qt6::Core`, `ConsoleMIDI` | Generic MIDI framing, JSONL session recording, offline replay review, and unauthorized motor output auditing. |
| `src/ConsoleWorkspace/` | `Qt6::Core` | Parameter bindings, bounded macros (≤64 steps), scenes, undo/redo stacks, and JSON workspace persistence. |
| `src/ConsoleSurfaceHost/` | Common layers (never `Devices/` or `ConsoleUI/`) | Device-agnostic MCP 2025-11-25 stdio server (`MCPStdioServer`), `MonitorCLI`, and `ReviewCLI`. |
| `src/Devices/{FaderPort,XTouchOne,XTouchCompact,BCR2000}/` | Common layers only | Four isolated hardware adapters (protocol codec, motor/display safety gate, simulator). Never depend on sibling devices or `ConsoleUI`. |
| `src/ConsoleUI/` & `apps/AstroControllerQt/` | Qt Quick, QML, `GeoControls` | Cross-platform desktop shell, `ConsoleAppController`, and four authentic hardware panels. |
| `packages/` | Pure JSON / Python stdlib | Frozen cross-language contract fixtures (`v1.0`–`v1.4`) and the zero-dependency Python client SDK (`surface_control`). |

---

## Automated Boundary Guardrails

Run the boundary checker locally before opening a pull request:

```bash
python3 -B configs/check_boundaries.py
```

It statically verifies:

1. **Zero cross-device coupling** between `FaderPort`, `XTouchOne`, `XTouchCompact`, and `BCR2000`.
2. **Zero mutual dependency** between `ControlSurfaceKit` and `SurfacePlugins`.
3. **Zero upward dependency** from shared layers (`SurfacePlugins`, `ControlSurfaceKit`, `ConsoleMIDI`, `ConsoleCapture`, `ConsoleWorkspace`, `ConsoleSurfaceHost`) into `src/Devices/` or `src/ConsoleUI/`.
4. **Clean dependency lock**: `NorthBoundWisdom/GeoControls` is pinned to an exact commit SHA in `configs/dependencies.json` and materialized into `build/dependencies/GeoControls` before CMake configure (zero network I/O during CMake configure).

---

## Adding a New Hardware Console

The repository ships a scaffolding script that creates an isolated adapter skeleton under `src/Devices/<Name>/` following all boundary rules:

```bash
python3 -B configs/new_device.py --help
```

To integrate a new console, you only write **device-specific knowledge** (endpoint matching rule, MIDI decoder/encoder, device safety gate, and QML panel)—`ConsoleMIDI`, `ConsoleCapture`, `ConsoleWorkspace`, `ConsoleSurfaceHost`, and the MCP server work automatically without modification.
