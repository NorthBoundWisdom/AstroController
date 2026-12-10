# BCR Agent Console Agent Guide

## Project Contract

- This repository provides a native macOS 14+ BCR2000 console plus optional, independent reference robot and Ackermann chassis simulator modules.
- GUI and headless hosts share versioned MCP/HTTP/SSE provider contracts on IPv4 loopback; consumer business logic remains outside this repository.
- Provider scope is documented in `docs/provider/api-v1.md`, and module ownership in `docs/architecture/shared-plugins.md`; real actuator connections and public releases remain separately authorized.
- The current product milestone is a SwiftUI/CoreMIDI MVP with a deterministic Mock Agent.
- `BCRFoundation` contains host value contracts/localization. `BCRSurfaceDomain` owns surface state; ProviderApplication uses shared RobotPlugin/ChassisPlugin/SimulationContracts values directly. Host UUID creation and legacy Provider error presentation remain at the application/foundation boundary. Shared AgentPlugin owns Mock state/timing; ConfigurationAdapter owns the explicit UI projection and PersistenceAdapter its old archive codec. The retired domain wrapper targets are removed.
- Shared packages (`SurfacePlugins`, `ControlSurfaceKit`, `ConsoleCoreMIDI`, `ConsoleAppKit`) live in-tree at `../../packages/` in the `AstroController` monorepo, enforced by root `configs/check_boundaries.py`. There are no cross-repo lock files or fetch scripts. See `docs/architecture/shared-plugins.md`.
- OutputController directly uses shared ParameterOutputPlugin values and MotionLimit. Date observations, localized OutputDecisionPresentation and explicit BCR OSC prefixes remain outer host adapters; BCRExamples translates shared ExampleParameterSets. There is no second safety gate or codec implementation.
- `BCRPluginRuntime` owns the one canonical RemoteRegistry, epoch and trusted monotonic clock per host. ProviderApplication, Mock host and OutputController inject the same owner; typed updates commit the value and journal event together. `BCRPluginHost` is only the Agent adapter/driver. Temporary independent PluginRegistry was removed. `BCRConfigurationAdapter` owns old binding translation, legacy feedback API extensions and BCR indicator presentation. Shared MCP tools use each binding's strict schemas and raw object result, while all legacy tools retain their data envelope/errors. Domain control/reset/manual-clock policies apply to both old and new calls; output remote enable is denied by default. Both GUI and headless composition inject neutral bindings; the surface engine stores feedback only by `IndicatorID`.
- Workspace D8 retains `agentPrimaryAction`, `triggerAgent`, `onTriggerAgent` and uninjected legacy fallback for old enum patterns. Production routes generic `triggerAction`. External exhaustive `SurfaceEffect` switches must add the new case; old disk JSON and Provider 1.0 remain unchanged.
- `BCRCodexAdapter`, `BCRCoreMIDIDriver`, persistence, MCP and HTTP/SSE are outer adapters. `BCRProviderApplication` owns explicit composition, not transport or UI.
- The BCRAgentCore export facade/product is removed. Callers import their actual modules directly; the historical BCRAgentCoreTests target name remains for inventory continuity. Run python3 configs/check_domain_boundaries.py to enforce the explicit runtime/bridge/device/transport direction.
- `BCRAgentConsole` is the GUI composition host; `BCRProviderService` is the headless host. Both use the same domain and application services. The GUI model forwards observations and intents; `ConsoleDeviceWork` owns device transactions and `ConsolePresentationState` owns UI state/timers. Existing Session/provider/runtime objects remain the canonical business state owners. See `docs/architecture/console-state-ownership.md`.
- OSC policy uses float32 with exact representable actual seeds; JSON/WebSocket/rosbridge use Double. Production OSC/WS/rosbridge stamp monotonic time at actual IO receipt and use bounded handoff; gate/cadence/RTT consume only that channel once. Date remains audit/fixture compatibility, never a production freshness clock. Invalid host clocks reject ordinary writes; only explicit safety close/fault paths use the last trusted time.
- Views render state and emit user intent; they do not own MIDI or Mock business logic.
- Do not guess a user's BCR2000 preset. Keep physical controls behind the persisted Quick Learn profile.
- Port 1 is the preferred BCR2000 control-surface endpoint, with a visible disconnected/error state. Without any
  Port 1, automatic mode accepts only a sole unnumbered `BCR2000` endpoint per direction (PLAN G3).

## Code Rules

- Use Swift 6 with strict concurrency and value types across callback boundaries.
- UI-observed state is `@MainActor`; CoreMIDI callbacks perform only packet decoding and hand-off.
- Keep classes `final`, dependencies explicit, and failures visible. Do not add silent fallbacks.
- Any new state transition or MIDI message shape needs a focused unit test.
- Keep secrets, absolute user paths, generated app bundles, MIDI captures, and local mappings out of git. The designated P1 reference preset and learned map live in `presets/p1-golden/`.
- Develop and verify in the `main` working tree following root [AGENTS.md](../../AGENTS.md): commit with a Conventional Commit message and verify `configs/check_boundaries.py` and CI on `origin/main`; never force-push `main`.
- The working tree may be shared with other developers/agents: check `git status` first and never
  overwrite, stash, reset, or commit someone else's uncommitted changes without confirming.
- Version tags and releases are created or pushed only when explicitly requested.
- Follow `CONTRIBUTING.md` (conventions, pre-commit checks) and `ROADMAP.md` (phase plan).

## Development Commands

```bash
# From the monorepo root:
python3 -B configs/check_boundaries.py
python3 -B configs/workflow.py check bcr2000

# Inside devices/bcr2000/:
python3 -B configs/setup_local_project.py
python3 -B configs/macos_workflow.py build
python3 -B configs/macos_workflow.py test
python3 -B configs/macos_workflow.py run
```

Focused checks:

```bash
python3 -B -m compileall -q configs
python3 -B configs/source_root_workflow.py --help
python3 -B configs/validate_repo_commands.py .
python3 -B configs/check_domain_boundaries.py
python3 -B -m unittest discover -s Tests/BuildWorkflowTests -q
swift test --scratch-path build/swiftpm  # 单独运行须检查全部测试包，或改用上面的 workflow test
git diff --check
```

## Build Configuration and FreeCM Plugin

- FreeCM is not a submodule or build dependency. Do not restore checkout or refresh behavior.
- Preserve optional Config/Build/Run/Test/Package wiring in `configs/freecm.commands.jsonc`.
  `configs/source_root_workflow.py` is only a setup/cleanup adapter, without dependency locks.
- The single MIT-licensed command validator lives at monorepo root `../../configs/_vendor/freecm/`,
  delegated via `configs/validate_repo_commands.py`.
- Version defaults live in `configs/app_build.json`; ignored `build.local.json` holds local
  environment/PATH and signing overrides. Setup creates it only when missing.
- Packaging uses `configs/macos_workflow.py`: signed `.app`, ZIP/DMG, checksums and build records.
  Developer ID packaging must require successful notarization, stapling and Gatekeeper checks.
- Keep credentials in Keychain/local environment. CI defaults to ad-hoc signing, tests final
  universal packages on ARM runners with both architecture slices structurally verified,
  and publishes only explicitly pushed version tags.
- See `docs/release/macos-packaging.md` for local and CI release commands. Do not push version tags or publish
  releases unless asked.
