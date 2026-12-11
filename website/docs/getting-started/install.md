# Install & Build from Source

## Prebuilt Installers

Every official tag release builds, tests, and verifies native installers across **macOS**, **Windows**, and **Linux** inside clean virtual-window CI runners before publishing:

<!-- ASTRO_RELEASE_TABLE -->

### Platform Notes

=== "macOS (Apple Silicon)"

    1. Download and open `AstroController-v*-macOS-arm64.dmg`.
    2. Drag **AstroControllerQt.app** into `/Applications`.
    3. Because releases are ad-hoc signed, right-click the app and choose **Open** on first launch, or run:
       ```bash
       xattr -dr com.apple.quarantine /Applications/AstroControllerQt.app
       ```

=== "Windows (x64)"

    1. Download and run `AstroController-v*-Windows-x64-Setup.exe`.
    2. The installer bundles the Qt 6 runtime, desktop app (`bin\AstroControllerQt.exe`), headless CLIs (`astro-surface.exe`, `astro-monitor.exe`, `astro-review.exe`), and the Microsoft VC++ Redistributable.
    3. Verify USB MIDI visibility from PowerShell:
       ```powershell
       & "C:\Program Files\AstroController\bin\astro-monitor.exe" list --json
       ```

=== "Linux (x86_64 AppImage)"

    1. Download `AstroController-v*-Linux-x86_64.AppImage`.
    2. Make it executable and launch:
       ```bash
       chmod +x AstroController-v*-Linux-x86_64.AppImage
       ./AstroController-v*-Linux-x86_64.AppImage
       ```
    3. Ensure your user has ALSA MIDI access (typically part of the `audio` group).

### Verify Checksums

```bash
# macOS / Linux
shasum -a 256 -c SHA256SUMS.txt

# Windows (PowerShell)
Get-FileHash .\AstroController-v*-Windows-x64-Setup.exe -Algorithm SHA256
```

---

## Build from Source

### Prerequisites

| Component | Requirement |
| --- | --- |
| **Compiler** | C++20: Apple Clang (Xcode 15+), MSVC 2022/2026 (`v143`+), or GCC 11+ |
| **Qt 6** | **Qt 6.8+** (CI uses **6.12.0**) with `qtbase`, `qtdeclarative`, `qtsvg`, `qtshadertools` |
| **Build tools** | CMake 3.24+, Ninja, Python 3.10+, Git |
| **Linux extras** | `libasound2-dev`, `libgl1-mesa-dev`, `libegl1-mesa-dev`, `libxkbcommon-dev`, `libxcb1-dev` |

### Configure, Build, and Test

`configs/qt_workflow.py` automatically discovers local Qt 6 installations, materializes the commit-pinned `NorthBoundWisdom/GeoControls` checkout into `build/dependencies/GeoControls`, and on Windows loads `vcvars64.bat` via `vswhere.exe`.

```bash
git clone https://github.com/NorthBoundWisdom/AstroController.git
cd AstroController

# 1. Check repository architectural boundaries
python3 -B configs/check_boundaries.py

# 2. Configure (optional: pass --qt-prefix /path/to/Qt/6.12.0/<kit>)
python3 -B configs/qt_workflow.py config --configuration Release

# 3. Build all libraries, 4 devices, desktop app, and 3 CLIs
python3 -B configs/qt_workflow.py build --configuration Release

# 4. Run full test suite (CTest + QuickTest + 4-panel QML smoke + CLI integration)
python3 -B configs/qt_workflow.py test --configuration Release --no-build
```

### Build a Local Installer Package

```bash
python3 -B configs/package_release.py package --version 0.1.0 --configuration Release
```

Output artifacts are placed under `build/release/`.
