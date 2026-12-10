#!/usr/bin/env python3
"""Verify in-tree monorepo packages, FreeCM commands, and the Swift package."""

import json
import subprocess
import sys
from pathlib import Path

import validate_repo_commands

ROOT = Path(__file__).resolve().parents[1]
MONOREPO_ROOT = Path(__file__).resolve().parents[3]
if str(MONOREPO_ROOT / "configs") not in sys.path:
    sys.path.insert(0, str(MONOREPO_ROOT / "configs"))

from monorepo_packages import control_surface_kit_path, monorepo_revision, surface_plugins_path  # noqa: E402

MARKER = ROOT / "build" / "configured.json"


def main() -> int:
    # A failed reconfiguration must not leave an earlier success marker behind.
    MARKER.unlink(missing_ok=True)
    if validate_repo_commands.main():
        return 1
    control_surface_kit_path(root=MONOREPO_ROOT)
    surface_plugins_path(root=MONOREPO_ROOT)
    revision = monorepo_revision(MONOREPO_ROOT)
    revisions = {"ControlSurfaceKit": revision, "SurfacePlugins": revision}
    subprocess.run(
        ["swift", "package", "--scratch-path", "build/swiftpm", "dump-package"],
        cwd=ROOT,
        check=True,
        stdout=subprocess.DEVNULL,
    )
    MARKER.parent.mkdir(parents=True, exist_ok=True)
    MARKER.write_text(json.dumps({"schema_version": 1, "dependencies": revisions}, indent=2) + "\n")
    print("XTouchOneDev local configuration is ready.")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f"error: {error}", file=sys.stderr)
        raise SystemExit(1)
