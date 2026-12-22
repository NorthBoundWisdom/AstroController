#!/usr/bin/env python3
"""Enforce AstroController Qt6 C++20 monorepo architectural boundaries."""

from __future__ import annotations

import re
import sys
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
if str(REPO_ROOT / "configs") not in sys.path:
    sys.path.insert(0, str(REPO_ROOT / "configs"))

from _vendor.freecm.errors import RepoCommandManifestError  # noqa: E402
from _vendor.freecm.repo_commands import validate_repo_command_manifest  # noqa: E402

DEVICES = ("FaderPort", "XTouchOne", "XTouchCompact", "BCR2000", "Command8", "MiraboxM18")
SHARED_LAYERS = (
    "SurfacePlugins",
    "ControlSurfaceKit",
    "ConsoleMIDI",
    "ConsoleCapture",
    "ConsoleWorkspace",
    "ConsoleSurfaceHost",
)

INCLUDE_RE = re.compile(r'^\s*#\s*include\s*[<"]([^">]+)[">]', re.MULTILINE)
ASTRO_LINK_RE = re.compile(r"\bAstro::([A-Za-z0-9_]+)\b")


def _iter_code_files(directory: Path) -> list[Path]:
    if not directory.is_dir():
        return []
    exts = {".h", ".hpp", ".cpp", ".mm", ".cc"}
    return sorted(p for p in directory.rglob("*") if p.is_file() and p.suffix in exts)


def _check_layer_isolation(errors: list[str]) -> None:
    rules: dict[str, set[str]] = {
        "SurfacePlugins": {
            "ControlSurfaceKit",
            "ConsoleMIDI",
            "ConsoleCapture",
            "ConsoleWorkspace",
            "ConsoleSurfaceHost",
            "ConsoleUI",
            *DEVICES,
        },
        "ControlSurfaceKit": {
            "SurfacePlugins",
            "ConsoleMIDI",
            "ConsoleCapture",
            "ConsoleWorkspace",
            "ConsoleSurfaceHost",
            "ConsoleUI",
            *DEVICES,
        },
        "ConsoleMIDI": {
            "SurfacePlugins",
            "ControlSurfaceKit",
            "ConsoleCapture",
            "ConsoleWorkspace",
            "ConsoleSurfaceHost",
            "ConsoleUI",
            *DEVICES,
        },
        "ConsoleCapture": {
            "SurfacePlugins",
            "ControlSurfaceKit",
            "ConsoleWorkspace",
            "ConsoleSurfaceHost",
            "ConsoleUI",
            *DEVICES,
        },
        "ConsoleWorkspace": {
            "SurfacePlugins",
            "ControlSurfaceKit",
            "ConsoleMIDI",
            "ConsoleCapture",
            "ConsoleSurfaceHost",
            "ConsoleUI",
            *DEVICES,
        },
        "ConsoleSurfaceHost": {
            "ConsoleUI",
            *DEVICES,
        },
    }

    for layer, forbidden in rules.items():
        layer_dir = REPO_ROOT / "src" / layer
        cmake_file = layer_dir / "CMakeLists.txt"
        if cmake_file.is_file():
            text = cmake_file.read_text(encoding="utf-8")
            for linked in ASTRO_LINK_RE.findall(text):
                if linked in forbidden:
                    errors.append(f"src/{layer}/CMakeLists.txt links forbidden target Astro::{linked}")
        for code_file in _iter_code_files(layer_dir):
            text = code_file.read_text(encoding="utf-8", errors="ignore")
            for inc in INCLUDE_RE.findall(text):
                for bad in forbidden:
                    if f"AstroController/{bad}/" in inc or f"AstroController/Devices/{bad}/" in inc:
                        rel = code_file.relative_to(REPO_ROOT)
                        errors.append(f"{rel} includes forbidden header '{inc}'")


def _check_device_isolation(errors: list[str]) -> None:
    for dev in DEVICES:
        dev_dir = REPO_ROOT / "src" / "Devices" / dev
        others = {other for other in DEVICES if other != dev}
        forbidden_targets = others | {"ConsoleUI"}
        cmake_file = dev_dir / "CMakeLists.txt"
        if cmake_file.is_file():
            text = cmake_file.read_text(encoding="utf-8")
            for linked in ASTRO_LINK_RE.findall(text):
                if linked in forbidden_targets:
                    errors.append(
                        f"src/Devices/{dev}/CMakeLists.txt links forbidden target Astro::{linked}"
                    )
        for code_file in _iter_code_files(dev_dir):
            text = code_file.read_text(encoding="utf-8", errors="ignore")
            for inc in INCLUDE_RE.findall(text):
                for bad in others:
                    if f"Devices/{bad}/" in inc:
                        rel = code_file.relative_to(REPO_ROOT)
                        errors.append(f"{rel} cross-includes another device header '{inc}'")
                if "AstroController/ConsoleUI/" in inc:
                    rel = code_file.relative_to(REPO_ROOT)
                    errors.append(f"{rel} includes forbidden UI header '{inc}'")


def _check_repo_hygiene(errors: list[str]) -> None:
    # No duplicate _vendor/freecm outside root configs/
    for vendor in REPO_ROOT.rglob("_vendor/freecm"):
        rel = vendor.relative_to(REPO_ROOT).as_posix()
        if rel != "configs/_vendor/freecm" and not rel.startswith(("build/", "deliveries/", "archive/")):
            errors.append(f"Duplicate _vendor/freecm directory found at {rel}")

    # No residual cross-repo lock files in active directories
    for root_name in ("src", "apps", "configs", "cmake"):
        root_dir = REPO_ROOT / root_name
        if root_dir.is_dir():
            for lock in root_dir.rglob("*.lock.json"):
                errors.append(f"Residual cross-repo lock file: {lock.relative_to(REPO_ROOT)}")

    # No retired Swift package manifests in active packages/ or devices/
    for root_name in ("packages", "devices", "src", "apps"):
        root_dir = REPO_ROOT / root_name
        if root_dir.is_dir():
            for pkg in root_dir.rglob("Package.swift"):
                errors.append(f"Retired Swift Package.swift still present: {pkg.relative_to(REPO_ROOT)}")

    # Validate FreeCM command manifest
    try:
        validate_repo_command_manifest(REPO_ROOT)
    except RepoCommandManifestError as error:
        errors.append(f"FreeCM manifest validation failed: {error}")


def main() -> int:
    errors: list[str] = []
    _check_layer_isolation(errors)
    _check_device_isolation(errors)
    _check_repo_hygiene(errors)

    if errors:
        print("Boundary check FAILED:", file=sys.stderr)
        for err in errors:
            print(f"  - {err}", file=sys.stderr)
        return 1

    print(
        f"Boundary check PASSED ({len(SHARED_LAYERS)} shared layers, "
        f"{len(DEVICES)} isolated devices, FreeCM manifest valid)."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
