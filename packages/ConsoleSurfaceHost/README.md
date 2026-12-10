# ConsoleSurfaceHost

Shared headless service and CLI host layer for AstroController devices.

- **Components**:
  - `ConsoleMCPStdioServer` & `ConsoleSurfaceCLI`: MCP 2025-11-25 JSON-RPC 2.0 stdio server, permission gating (read-only default, `--write`, `--admin`), and optional simulation modules (`--agent-sim`, `--robot-sim`, `--chassis-sim`, `--output-sim`).
  - `ConsoleHardwareSurfaceRuntime` (`#if canImport(CoreMIDI)`): hardware stdio projection over `ConsoleCoreMIDI`, enforcing display-only remote writes and non-blocking stdin handling.
  - `ConsoleReviewCLI`: shared offline capture-review CLI (`--require-complete`).
  - `ConsoleMonitorCLI` & `ConsoleControlSession`: shared `list` / `probe` / `record` / `show` / JSON `session` CLI framework.
- **Platforms**: macOS 14+ & Linux (Swift 6).
- **Checks**:
  ```bash
  python3 -B configs/workflow.py check console-surface-host
  ```
