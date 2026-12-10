# ConsoleAppKit

Shared desktop workspace state and SwiftUI console shell for AstroController macOS apps.

- **Products**:
  - `ConsoleWorkspace` (macOS + Linux): device-agnostic parameter bindings, macros, scenes, undo/redo, JSON configuration library, and persistent `ConsoleWorkspaceStore`.
  - `ConsoleAppKit` (macOS SwiftUI + Linux stub): shared dark console theme (`ConsoleTheme`), bar/panel/section primitives (`BarMetrics`, `BarButtonStyle`, `PanelStyle`, `SectionTitle`, `OverflowScrollView`), mode/header bars, connection settings, MIDI monitor, parameters/organize/agents/capture workspaces, and offscreen `ConsoleSnapshotRunner`.
- **Checks**:
  ```bash
  python3 -B configs/workflow.py check console-appkit
  ```
