#!/usr/bin/env python3
"""Enforce monorepo architectural boundaries, manifest consistency, and zero legacy residue."""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST_PATH = ROOT / "configs" / "manifest.json"
PACKAGE_PATH_RE = re.compile(r'\.package\s*\(\s*path\s*:\s*"([^"]+)"\s*\)')
BASE_PACKAGES = {"SurfacePlugins", "ControlSurfaceKit"}

sys.path.insert(0, str(ROOT / "configs"))
from _vendor.freecm.errors import RepoCommandManifestError  # noqa: E402
from _vendor.freecm.repo_commands import validate_repo_command_manifest  # noqa: E402


def _iter_tracked_dirs(parent: Path) -> set[str]:
    if not parent.is_dir():
        return set()
    return {
        child.name
        for child in parent.iterdir()
        if child.is_dir() and not child.name.startswith(".") and (child / "Package.swift").is_file()
    }


def _package_deps(pkg_dir: Path) -> list[Path]:
    manifest = pkg_dir / "Package.swift"
    if not manifest.is_file():
        return []
    text = manifest.read_text(encoding="utf-8")
    deps: list[Path] = []
    for raw in PACKAGE_PATH_RE.findall(text):
        deps.append((pkg_dir / raw).resolve())
    return deps


def check_manifest_and_dependencies() -> list[str]:
    errors: list[str] = []
    data = json.loads(MANIFEST_PATH.read_text(encoding="utf-8"))
    packages = data.get("packages", [])
    devices = data.get("devices", [])

    pkg_by_dir: dict[str, dict] = {}
    pkg_ids: set[str] = set()
    for item in packages:
        pkg_ids.add(item["id"])
        p = Path(item["path"])
        if len(p.parts) != 2 or p.parts[0] != "packages":
            errors.append(f"Package '{item['id']}' has unexpected path '{item['path']}'")
        else:
            pkg_by_dir[p.parts[1]] = item

    dev_by_dir: dict[str, dict] = {}
    for item in devices:
        p = Path(item["path"])
        if len(p.parts) != 2 or p.parts[0] != "devices":
            errors.append(f"Device '{item['id']}' has unexpected path '{item['path']}'")
        else:
            dev_by_dir[p.parts[1]] = item

    actual_pkgs = _iter_tracked_dirs(ROOT / "packages")
    actual_devs = _iter_tracked_dirs(ROOT / "devices")

    if actual_pkgs != set(pkg_by_dir):
        missing = sorted(actual_pkgs - set(pkg_by_dir))
        extra = sorted(set(pkg_by_dir) - actual_pkgs)
        errors.append(f"packages/ vs manifest.json mismatch: unregistered={missing}, missing_on_disk={extra}")

    if actual_devs != set(dev_by_dir):
        missing = sorted(actual_devs - set(dev_by_dir))
        extra = sorted(set(dev_by_dir) - actual_devs)
        errors.append(f"devices/ vs manifest.json mismatch: unregistered={missing}, missing_on_disk={extra}")

    path_to_id = {
        (ROOT / item["path"]).resolve(): item["id"]
        for item in (*packages, *devices)
    }
    packages_root = (ROOT / "packages").resolve()
    devices_root = (ROOT / "devices").resolve()

    for item in (*packages, *devices):
        for dep_id in item.get("depends_on", []):
            if dep_id not in pkg_ids:
                errors.append(f"Entry '{item['id']}' depends_on unknown or non-package target '{dep_id}'")

        entry_dir = (ROOT / item["path"]).resolve()
        is_device = entry_dir.parent == devices_root
        declared_deps = set(item.get("depends_on", []))
        actual_dep_ids: set[str] = set()

        for dep_path in _package_deps(entry_dir):
            if dep_path == entry_dir:
                errors.append(f"{item['path']}/Package.swift references itself")
                continue
            if dep_path.parent == devices_root:
                if is_device:
                    errors.append(
                        f"Cross-device dependency forbidden: {item['path']} -> {dep_path.relative_to(ROOT)}"
                    )
                else:
                    errors.append(
                        f"Reverse package->device dependency forbidden: {item['path']} -> {dep_path.relative_to(ROOT)}"
                    )
            elif dep_path.parent == packages_root:
                dep_name = dep_path.name
                if not is_device and entry_dir.name in BASE_PACKAGES:
                    errors.append(
                        f"Base package {entry_dir.name} must not depend on sibling package {dep_name}"
                    )
                dep_id = path_to_id.get(dep_path)
                if dep_id is None:
                    errors.append(f"{item['path']} depends on unregistered package {dep_path.relative_to(ROOT)}")
                else:
                    actual_dep_ids.add(dep_id)

        missing_in_manifest = sorted(actual_dep_ids - declared_deps)
        if missing_in_manifest:
            errors.append(
                f"{item['id']} Package.swift depends on {missing_in_manifest} not listed in manifest.json depends_on"
            )

    return errors


def check_legacy_residue() -> list[str]:
    errors: list[str] = []
    for base in (ROOT / "devices", ROOT / "packages"):
        if not base.is_dir():
            continue
        for path in base.rglob("*"):
            if "build" in path.parts or ".build" in path.parts or ".swiftpm" in path.parts:
                continue
            rel = path.relative_to(ROOT)
            if path.is_file() and path.name.endswith(".lock.json"):
                errors.append(f"Residual multi-repo lock file: {rel}")
            if path.is_file() and path.name in {
                "managed_git_dependency.py",
                "surface_plugins_dependency.py",
                "control_surface_kit_dependency.py",
                "bcr_authority_dependency.py",
            }:
                errors.append(f"Residual multi-repo dependency script: {rel}")
            if path.is_dir() and path.name == "workflows" and path.parent.name == ".github":
                errors.append(f"Nested GitHub Actions workflow directory forbidden: {rel}")
            if path.is_dir() and path.name == "freecm" and path.parent.name == "_vendor":
                errors.append(f"Duplicate vendored freecm directory (use root configs/_vendor/freecm): {rel}")
    return errors


def check_freecm_manifests() -> list[str]:
    errors: list[str] = []
    roots = [ROOT, *(p for p in sorted((ROOT / "devices").iterdir()) if (p / "configs/freecm.commands.jsonc").is_file())]
    for target in roots:
        if not (target / "configs/freecm.commands.jsonc").is_file():
            continue
        try:
            validate_repo_command_manifest(target)
        except RepoCommandManifestError as error:
            errors.append(f"Invalid FreeCM manifest in {target.relative_to(ROOT) if target != ROOT else '.'}: {error}")
    return errors


def main() -> int:
    errors = [
        *check_manifest_and_dependencies(),
        *check_legacy_residue(),
        *check_freecm_manifests(),
    ]
    if errors:
        print("Boundary checks FAILED:", file=sys.stderr)
        for err in errors:
            print(f"  - {err}", file=sys.stderr)
        return 1
    print("Monorepo boundary checks passed.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
