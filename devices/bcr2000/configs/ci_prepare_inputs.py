#!/usr/bin/env python3
"""Normalize only verified managed Git inputs before CI compilation/cache save."""

from __future__ import annotations

import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
MONOREPO_ROOT = Path(__file__).resolve().parents[3]
for p in (str(ROOT), str(MONOREPO_ROOT / "configs")):
    if p not in sys.path:
        sys.path.insert(0, p)

from monorepo_packages import control_surface_kit_path, surface_plugins_path  # noqa: E402


def ensure_dependency(_root: Path = ROOT, **_kwargs) -> Path:
    return surface_plugins_path(root=MONOREPO_ROOT)


def ensure_kit_dependency(_root: Path = ROOT, **_kwargs) -> Path:
    return control_surface_kit_path(root=MONOREPO_ROOT)


def main():
    for verify in (ensure_dependency, ensure_kit_dependency):
        # Origin, full locked revision, manager ownership and clean worktree are checked first.
        dependency = verify(ROOT, verify_only=True)
        stamp = int(subprocess.check_output(["git", "log", "-1", "--format=%ct", "HEAD"], cwd=dependency))
        paths = subprocess.check_output(["git", "ls-files", "-z"], cwd=dependency).split(b"\0")
        restored = 0
        for raw in paths:
            if not raw:
                continue
            path = dependency / os.fsdecode(raw)
            if path.is_file() and not path.is_symlink():
                os.utime(path, (stamp, stamp))
                restored += 1
        print(f"Verified managed inputs: {dependency.name}; {restored} tracked mtimes; locked commit time {stamp}")
        # The timestamp operation must not alter any Git content or identity.
        verify(ROOT, verify_only=True)


if __name__ == "__main__":
    main()
