#!/usr/bin/env python3
"""Shared monorepo package paths and revision helpers (replaces multi-repo lock scripts)."""

from __future__ import annotations

import subprocess
from pathlib import Path

MONOREPO_ROOT = Path(__file__).resolve().parents[1]
PACKAGES_ROOT = MONOREPO_ROOT / "packages"


def package_path(name: str, *, root: Path = MONOREPO_ROOT) -> Path:
    """Return the verified in-tree package path under packages/<name>."""
    target = (root / "packages" / name).resolve()
    if not (target / "Package.swift").is_file():
        raise FileNotFoundError(f"Expected in-tree Swift package at {target}/Package.swift")
    return target


def surface_plugins_path(*, root: Path = MONOREPO_ROOT) -> Path:
    return package_path("SurfacePlugins", root=root)


def control_surface_kit_path(*, root: Path = MONOREPO_ROOT) -> Path:
    return package_path("ControlSurfaceKit", root=root)


def monorepo_revision(cwd: Path = MONOREPO_ROOT) -> str:
    """Return the full 40-char git HEAD revision of the monorepo."""
    return subprocess.check_output(
        ["git", "rev-parse", "HEAD"],
        cwd=cwd,
        text=True,
    ).strip()


def monorepo_dirty(cwd: Path = MONOREPO_ROOT) -> bool:
    """Return True if the monorepo working tree has uncommitted changes."""
    return bool(
        subprocess.check_output(
            ["git", "status", "--porcelain"],
            cwd=cwd,
            text=True,
        ).strip()
    )
