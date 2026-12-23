<p align="center"><img src="website/docs/assets/icon.png" width="88" alt="AstroController icon"></p>

<h1 align="center">AstroController</h1>

<p align="center">
  <b>Cross-platform hardware control surface platform built with C++20, Qt 6, and MCP</b><br>
  macOS · Windows · Linux · CoreMIDI · WinMM · ALSA · MCP 2025-11-25
</p>

<p align="center">
  <a href="https://northboundwisdom.github.io/AstroController/">Website</a> ·
  <a href="https://northboundwisdom.github.io/AstroController/getting-started/quickstart/">Quick Start</a> ·
  <a href="https://northboundwisdom.github.io/AstroController/developer/cli-mcp/">CLI &amp; MCP</a> ·
  <a href="https://github.com/NorthBoundWisdom/AstroController/releases">Downloads</a> ·
  <a href="ARCHITECTURE.md">Architecture</a> ·
  <a href="LICENSE">MIT License</a>
</p>

<p align="center">
  <a href="https://github.com/NorthBoundWisdom/AstroController/actions/workflows/ci.yml"><img src="https://github.com/NorthBoundWisdom/AstroController/actions/workflows/ci.yml/badge.svg" alt="Build"></a>
  <a href="https://github.com/NorthBoundWisdom/AstroController/actions/workflows/website-pages.yml"><img src="https://github.com/NorthBoundWisdom/AstroController/actions/workflows/website-pages.yml/badge.svg" alt="Website"></a>
  <a href="https://github.com/NorthBoundWisdom/AstroController/releases/latest"><img src="https://img.shields.io/github/v/release/NorthBoundWisdom/AstroController" alt="Latest Release"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="MIT License"></a>
</p>

**AstroController** turns real or simulated MIDI hardware consoles—motorized faders, rotary encoders, LED rings, scribble strips, and illuminated buttons—into a safe, deterministic, programmatic control surface for robotics, creative tools, agent workflows, and automation.

Built as a single cross-platform **C++20 + Qt 6 Quick/QML + [GeoControls](https://github.com/NorthBoundWisdom/GeoControls)** monorepo, it ships a native desktop console alongside headless CLIs (`astro-mock`, `astro-surface`, `astro-monitor`, `astro-review`) and a frozen **MCP 2025-11-25** stdio + Python SDK contract.

---

## Screenshots

![Behringer X-Touch One console panel in AstroController Qt6](website/docs/assets/screenshots/xtouch-one.png)

| PreSonus FaderPort v2 | Behringer X-Touch Compact |
| --- | --- |
| ![PreSonus FaderPort v2 motorized single-fader surface](website/docs/assets/screenshots/faderport.png) | ![Behringer X-Touch Compact 9-fader Layer A/B surface](website/docs/assets/screenshots/xtouch-compact.png) |

<details>
<summary>More: Behringer BCR2000 32-encoder rotary matrix</summary>

![Behringer BCR2000 rotary encoder matrix panel](website/docs/assets/screenshots/bcr2000.png)

</details>

---

## Highlights

- **Four isolated hardware consoles** — PreSonus **FaderPort v2**, Behringer **X-Touch One** (MCU + native MIDI / MidiRel / CChg auto-detection), Behringer **X-Touch Compact** (Factory Standard Layer A/B + read-only MC observation), and Behringer **BCR2000** (Factory Preset 1 hardware map + `.bcl` preset parser).
- **Hardware output** — The desktop app enables local feedback when an output opens. Editing a fader position creates a draft. Click **发送位置** to request movement, subject to the device's safety checks. Remote clients cannot inject physical input or actuate motorized faders.
- **Native MIDI on all three desktop OSes** — CoreMIDI on macOS, WinMM (short messages + SysEx) on Windows, ALSA Sequencer on Linux, plus an in-process deterministic loopback transport for CI and headless testing.
- **Headless CLI + MCP 2025-11-25 server** — Integrate consoles into scripts, daemons, or AI agent workflows over stdio JSON-RPC (`astro-surface`), capture and audit JSONL MIDI traces (`astro-monitor`, `astro-review`), or use the frozen Python contract clients.
- **Zero-network CMake builds** — Managed dependencies (`GeoControls`) are commit-pinned in `configs/dependencies.json` and materialized ahead of CMake configure; every PR and tag is verified on macOS, Windows, and Linux including clean-runner packaged virtual-window startup tests.

---

## Quick Start

### 1. Download a Prebuilt Installer

Grab the latest verified installer from [GitHub Releases](https://github.com/NorthBoundWisdom/AstroController/releases/latest) (or see the [Install Guide](https://northboundwisdom.github.io/AstroController/getting-started/install/)):

| Platform | Installer | Included |
| --- | --- | --- |
| **macOS (Apple Silicon)** | `AstroController-v<ver>-macOS-arm64.dmg` | Signed `.app` bundle (drag to Applications) |
| **Windows (x64)** | `AstroController-v<ver>-Windows-x64-Setup.exe` | Desktop app, CLIs, Qt 6 runtime, VC++ Redistributable |
| **Linux (x86_64)** | `AstroController-v<ver>-Linux-x86_64.AppImage` | Self-contained AppImage with Qt 6 & ICU runtime |

> **macOS note**: Releases are ad-hoc signed. On first launch, right-click **AstroControllerQt.app → Open** (or clear quarantine with `xattr -dr com.apple.quarantine /Applications/AstroControllerQt.app`).
>
> **Linux note**: Run `chmod +x AstroController-v*.AppImage && ./AstroController-v*.AppImage`.

### 2. Build from Source

**Prerequisites**: C++20 compiler (Xcode Clang / MSVC 2022+ / GCC 11+), **Qt 6.8+ (tested with 6.12.0)** (`qtbase`, `qtdeclarative`, `qtsvg`, `qtshadertools`), CMake 3.24+, Ninja, Python 3.10+. On Linux also install `libasound2-dev` and OpenGL/XCB dev headers.

```bash
git clone https://github.com/NorthBoundWisdom/AstroController.git
cd AstroController

# 1. Configure (auto-detects local Qt 6 and fetches pinned GeoControls)
python3 -B configs/qt_workflow.py config --configuration Release

# 2. Build all libraries, device adapters, desktop app, and 4 CLIs
python3 -B configs/qt_workflow.py build --configuration Release

# 3. Run the regression suite (CTest, six-panel QML smoke, CLI integration)
python3 -B configs/qt_workflow.py test --configuration Release --no-build

# 4. Launch in Mock mode with all devices powered off
python3 -B configs/qt_workflow.py launch --device xtouch-one
```

On Windows, `qt_workflow.py` automatically discovers Visual Studio via `vswhere.exe`, loads `vcvars64.bat`, and injects Qt `bin/` into `PATH`—no manual Developer Prompt required.

### Connect a Mock surface to a DAW

1. In **Mock**, use the power button on a left-hand device tab. Selecting a tab only changes the view. Other powered devices keep running.
2. In the DAW's control surface settings, select the same Astro device for MIDI input and output. Rescan if the DAW was already running. Choose the protocol matching the simulated surface.
3. Move a control in AstroController and check the DAW. Send supported LED or fader feedback from the DAW and check the surface. Disable MIDI thru on this route to avoid echoes.

FaderPort v2, X-Touch One, X-Touch Compact, BCR2000 and Command|8 each publish their own ports. Mirabox M18 simulates USB HID locally. Switching to **Hardware** powers down all Mock devices in that process and removes their ports.

| Platform | Virtual MIDI requirements |
|---|---|
| macOS | CoreMIDI, included with the OS |
| Linux | ALSA build with access to the sequencer (`/dev/snd/seq`) |
| Windows | Build with the Windows MIDI Services SDK, then run with its [Virtual Device transport](https://microsoft.github.io/MIDI/kb/virtual-device-app/) and WinMM compatibility enabled |

On Windows, set `ASTRO_MIDI2_INCLUDE_DIR` before configuring the build. Point it at the C++/WinRT projection root containing `winrt/Windows.Devices.Midi2.Transports.Virtual.h`. To reproduce the SDK build, extract `ref/native/Windows.Devices.Midi2.winmd` from the [Microsoft preview 15 SDK package](https://github.com/microsoft/MIDI/releases/tag/inbox-preview-15) and run the following in a Visual Studio developer shell from the directory containing the metadata file.

```powershell
cppwinrt.exe -in sdk -in Windows.Devices.Midi2.winmd -out projected
$env:ASTRO_MIDI2_INCLUDE_DIR = (Resolve-Path projected).Path
```

Return to the repository root in the same shell and run the configure and build steps above. CMake uses local headers. Builds without these headers still support local simulation and WinMM hardware connections. When publication fails, the power indicator turns amber. Check the error in the header and retry after resolving the problem.

The SDK headers alone do not provide WinRT activation. For app-local deployment, set `ASTRO_MIDI2_RUNTIME_DIR` before configuration to the extracted runtime directory for the target architecture (for example, `runtimes/win-x64/native`). The build copies both `Windows.Devices.Midi2.dll` and `Windows.Devices.Midi2.pri` beside the executables. Windows MIDI Services and its virtual device transport must also be available on the host.

To diagnose Windows startup without opening the desktop app, run the native test in PowerShell. The default device creation timeout is five seconds. A longer diagnostic window lets the service finish its own retries. Set these variables only for the diagnostic process or shell.

```powershell
$env:ASTRO_MIDI_TRACE = "1"
$env:ASTRO_MIDI_OPEN_TIMEOUT_MS = "25000"
build/qt/bin/astro-mock.exe self-test
```

**Before entering Hardware mode**, be aware that the desktop app can connect to matching physical devices automatically. Opening an output enables sending, including on reconnect. Command|8 starts its heartbeat immediately and repeats it every four seconds. Mirabox M18 initializes the keypad, synchronizes its key faces and starts keepalive. Input-only MIDI connections cannot send.

To test with two processes, leave the first in **Mock**. In the second, select the same model in **Hardware**, open the MIDI connection dialog and enable connections to other AstroController instances. Manually select both ports of the same simulated device. The connection remains a simulation. Self-connections and mixed physical/Mock pairs are blocked. Disable the option to disconnect. The option resets on restart.

For native integration tests, set `ASTRO_TEST_VIRTUAL_MIDI=1` and `ASTRO_TEST_MOCK_MIDI=1` when running the test workflow. These tests publish temporary system ports and only open test-owned endpoints. Other MIDI applications can see the ports while the tests run.

### 3. Use the Headless CLIs & MCP Server

#### Run a virtual surface without opening a window

```bash
# Exercise local simulation on a machine without a MIDI service
build/qt/bin/astro-mock self-test --local

# Verify real system ports with two processes, without a DAW or physical device
build/qt/bin/astro-mock self-test
```

The native test launches a temporary FaderPort simulation, finds its own child's ports, checks fader data and LED feedback, then verifies removal. Inspect the JSON result and process exit code in automation. A native failure returns a nonzero exit code. A passing local check only covers simulation.

For scripted control, run `astro-mock serve` and send one JSON object per line on standard input. Read one JSON response per command. Keep stdin open while a DAW is using the ports. Use `serve --local` to exercise controls without publishing any ports.

```jsonl
{"op":"list"}
{"op":"power","device":"faderport","on":true}
{"op":"fader","device":"faderport","index":0,"value":0.75}
{"op":"button","device":"faderport","id":"button.94","pressed":true}
{"op":"button","device":"faderport","id":"button.94","pressed":false}
{"op":"encoder","device":"faderport","index":0,"delta":1}
{"op":"state","device":"faderport"}
{"op":"power","device":"faderport","on":false}
{"op":"shutdown"}
```

Use device IDs from `list` and control IDs from `state`. Indices start at zero and fader positions range from 0 to 1. Power is independent per device. Mirabox M18 simulates HID locally. The server accepts simulation commands only. Shutdown and end of input release its ports.

#### Monitor and review MIDI

```bash
# Discover connected USB MIDI hardware (strictly read-only; never opens ports)
build/qt/bin/astro-monitor list --json
build/qt/bin/astro-monitor probe --device xtouch-one --json

# Record a listen-only JSONL MIDI session and audit for unauthorized motor traffic
build/qt/bin/astro-monitor record --device xtouch-one --output session.jsonl
build/qt/bin/astro-review session.jsonl --expected-device xtouch-one --require-complete

# Start an MCP 2025-11-25 stdio server (simulation mode with write enabled)
build/qt/bin/astro-surface --device faderport --origin simulation --write
```

### 4. Talk to `astro-surface` from Python (MCP stdio)

```python
import json, subprocess

proc = subprocess.Popen(
    ["build/qt/bin/astro-surface", "--device", "xtouch-one", "--origin", "simulation", "--write"],
    stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True,
)

def rpc(payload):
    proc.stdin.write(json.dumps(payload) + "\n")
    proc.stdin.flush()
    return json.loads(proc.stdout.readline())

print(rpc({"jsonrpc": "2.0", "id": 1, "method": "initialize",
           "params": {"protocolVersion": "2025-11-25", "capabilities": {}, "clientInfo": {"name": "demo", "version": "0.1"}}}))
proc.stdin.write(json.dumps({"jsonrpc": "2.0", "method": "notifications/initialized"}) + "\n")
proc.stdin.flush()

desc = rpc({"jsonrpc": "2.0", "id": 2, "method": "tools/call",
            "params": {"name": "surface_control_describe", "arguments": {}}})
print(json.loads(desc["result"]["content"][0]["text"])["profile"]["id"])
proc.terminate()
```

See the [CLI & MCP Reference](https://northboundwisdom.github.io/AstroController/developer/cli-mcp/) and [Python SDK Guide](https://northboundwisdom.github.io/AstroController/developer/python-sdk/) for full schemas, optimistic concurrency (`expected` / `input_sequence`), and business plugins (`--agent-sim`, `--robot-sim`, `--chassis-sim`, `--output-sim`).

---

## Supported Hardware

| Console | Protocols Supported | Motor / Feedback Safety |
| --- | --- | --- |
| **PreSonus FaderPort v2** | Native & MCU (14-bit Pitch Bend fader, CC `0x10`/`0x3C` encoder, 25 buttons, 8 RGB LEDs) | Capacitive touch gate, rate limit, deadband & hysteresis; remote motor strictly denied |
| **Behringer X-Touch One** | Auto-detects **MCU** (14-bit Pitch Bend) and native **MIDI / MidiRel / CChg / CChgRel** (`CC 70` fader, `Note/CC 110` touch, `CC 80` abs/rel encoder, `CC 88` jog, `CC 64` footswitch) | Mode-aware motor classifier; remote motor & Program Change strictly denied |
| **Behringer X-Touch Compact** | Factory Standard Mode **Layer A & B** (auto-locks TX channel 1–16) + read-only **MC mode** fader/touch observation | Strict `Unknown` layer gate, touch-release mismatch persistence (D32), remote motor & Program Change denied (D35) |
| **Behringer BCR2000** | Factory **Preset 1** multi-channel CC map (`p1-golden/hardware-map.json`), custom `.bcl` presets (CC + Note), 4-digit 7-seg SysEx | Dual-gated hardware display (`write` + `displayPermission`), post-acceptance echo window (D33) |

---

## Architecture & Repository Layout

```text
AstroController/
├── src/
│   ├── SurfacePlugins/        # Qt6::Core only: contracts 1.3/1.4, safety gates, 4 business plugins
│   ├── ControlSurfaceKit/     # Qt6::Core only (zero domain deps): deterministic controller kernel
│   ├── ConsoleMIDI/           # UMP codec, DeviceMatcher, CoreMIDI / WinMM / ALSA + loopback
│   ├── ConsoleCapture/        # MIDI framer, JSONL recorder, offline reviewer & motor output audit
│   ├── ConsoleWorkspace/      # Bindings, macros (≤64 steps), scenes, undo/redo, JSON persistence
│   ├── ConsoleSurfaceHost/    # Device-agnostic MCP 2025-11-25 stdio server, MonitorCLI, ReviewCLI
│   ├── Devices/{FaderPort,XTouchOne,XTouchCompact,BCR2000}/  # Strictly isolated hardware adapters
│   └── ConsoleUI/             # Qt Quick bridge (GeoControlsSetup, ConsoleAppController)
├── apps/
│   ├── AstroControllerQt/     # Cross-platform Qt Quick/QML desktop console
│   └── cli/                   # astro-mock, astro-surface, astro-monitor, astro-review
├── packages/                  # Frozen cross-language JSON fixtures & Python SDK (161 tests)
├── configs/                   # FreeCM manifest, qt_workflow.py, package_release.py, check_boundaries.py
├── tests/                     # CTest C++ suites, QuickTest panel tests, Python CLI integration
└── website/                   # MkDocs Material website & documentation (GitHub Pages)
```

Architectural boundaries are enforced automatically on every build via `python3 -B configs/check_boundaries.py` (no cross-device imports, no `ControlSurfaceKit` ↔ `SurfacePlugins` coupling, no upward dependency into `Devices/` or `ConsoleUI/`).

---

## Documentation & Contributing

- **Official Website & Docs**: [northboundwisdom.github.io/AstroController](https://northboundwisdom.github.io/AstroController/)
- **Repository Docs**: [ARCHITECTURE.md](ARCHITECTURE.md) · [FREECM.md](FREECM.md) · [TODO.md](TODO.md) · [Hardware Baseline Docs](devices/)
- **Local Verification**: Run `python3 -B configs/check_boundaries.py`, `python3 -B configs/qt_workflow.py test --configuration Release`, and `python3 -B configs/format_repo.py` before opening a PR.
- **Issues & Feature Requests**: Open an [Issue](https://github.com/NorthBoundWisdom/AstroController/issues) with OS, console model/firmware mode, and reproduction steps (please omit credentials or private traces).

## License

Licensed under the [MIT License](LICENSE).

## More from NorthBoundWisdom

- [**Immivio**](https://northboundwisdom.github.io/immivio/) — Free, open-source VR video player for PICO and Meta Quest.
- [**SonaFolio**](https://northboundwisdom.github.io/sonafolio/) — Local transcription, Codex summaries, and portable knowledge library for podcasts and media.
