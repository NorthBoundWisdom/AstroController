#!/usr/bin/env python3
"""Verify in-tree monorepo packages and configure the Swift application."""

from __future__ import annotations

import json
from pathlib import Path
import subprocess
import sys

REPO_ROOT = Path(__file__).resolve().parents[1]
MONOREPO_ROOT = Path(__file__).resolve().parents[3]
for p in (str(REPO_ROOT), str(MONOREPO_ROOT / "configs")):
    if p not in sys.path:
        sys.path.insert(0, p)

from configs.app_build import load_app_build_settings  # noqa: E402
from configs.build_environment import ensure_local_build_environment, use_build_environment  # noqa: E402
from configs.validate_repo_commands import main as validate_commands  # noqa: E402
from monorepo_packages import control_surface_kit_path, surface_plugins_path  # noqa: E402


class DependencyError(RuntimeError):
    """Raised when an expected in-tree monorepo package is missing."""


def ensure_dependency(root: Path = REPO_ROOT, **_kwargs) -> Path:
    try:
        return surface_plugins_path(root=MONOREPO_ROOT)
    except FileNotFoundError as exc:
        raise DependencyError(str(exc)) from exc


def ensure_kit_dependency(root: Path = REPO_ROOT, **_kwargs) -> Path:
    try:
        return control_surface_kit_path(root=MONOREPO_ROOT)
    except FileNotFoundError as exc:
        raise DependencyError(str(exc)) from exc


def configure() -> int:
    ensure_local_build_environment(REPO_ROOT)
    with use_build_environment(REPO_ROOT):
        ensure_dependency(REPO_ROOT)
        ensure_kit_dependency(REPO_ROOT)
        settings = load_app_build_settings(REPO_ROOT)
        if validate_commands([str(REPO_ROOT)]) != 0:
            return 1
        subprocess.run(["swift", "package", "dump-package"], cwd=REPO_ROOT, check=True, stdout=subprocess.DEVNULL)
        marker = REPO_ROOT / "build/configured.json"
        marker.parent.mkdir(parents=True, exist_ok=True)
        marker.write_text(json.dumps({"schema_version": 1, "app_build": settings}, indent=2) + "\n")
    print("BCR Agent Console local configuration is ready.")
    return 0


def main() -> int:
    try:
        return configure()
    except (DependencyError, OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f"Local configuration failed: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
