# Releases

<!-- ASTRO_RELEASE_BADGE -->

Official releases are automatically built, regression-tested, packaged, and verified inside clean virtual-window runners on **macOS**, **Windows**, and **Linux** whenever a `v*` tag is pushed to `NorthBoundWisdom/AstroController`.

## Latest Official Installers

<!-- ASTRO_RELEASE_TABLE -->

## Release Verification Guarantees

Before any tag release is published, the CI pipeline verifies all three platforms:

1. **Full Monorepo Build & Regression Suite**:
   - `configs/check_boundaries.py` architectural guardrail check
   - C++20 + Qt 6.12.0 Release build (zero warnings)
   - All 6 CTest suites (`SurfacePlugins`, `ControlSurfaceKit`, `ConsoleMIDI`/`ConsoleCapture`, `ConsoleWorkspace`/`ConsoleSurfaceHost`, all 4 isolated `Devices`, and `QtQuickTest` UI panels)
   - All 4 console panels `--smoke-quit` + end-to-end Python CLI integration suite
   - Frozen Python contract & conformance suites
2. **Clean-Runner Packaged Virtual-Window Startup**:
   - Separate runner jobs with **no Qt SDK, no compiler, and no build tree** download the final `.dmg`, `-Setup.exe`, and `.AppImage`
   - Mount/install/extract the payload, strip all Qt/SDK environment variables, launch all 4 console panels in a virtual/offscreen window, and verify a real non-empty PNG frame renders cleanly with zero QML warnings
3. **Provenance & Checksums**:
   - Every asset's `.build.json` provenance is checked against the tagged commit SHA and bundled into `SHA256SUMS.txt`.

Browse full release history and release notes on [GitHub Releases](https://github.com/NorthBoundWisdom/AstroController/releases).

<!-- ASTRO_BUILD_PROVENANCE -->
