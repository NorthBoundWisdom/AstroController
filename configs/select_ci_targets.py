#!/usr/bin/env python3
"""Select monorepo packages and devices affected by changed paths for CI."""

from __future__ import annotations

import argparse
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "configs" / "manifest.json"
GLOBAL_PREFIXES = ("configs/", ".github/workflows/")


def load_manifest() -> dict:
    return json.loads(MANIFEST.read_text(encoding="utf-8"))


def all_entries(manifest: dict) -> list[dict]:
    entries = []
    for kind in ("packages", "devices"):
        for item in manifest[kind]:
            entries.append({**item, "kind": kind[:-1]})
    return entries


def select_targets(changed_paths: list[str], manifest: dict | None = None) -> list[dict]:
    manifest = manifest or load_manifest()
    entries = all_entries(manifest)
    by_id = {e["id"]: e for e in entries}

    if not changed_paths:
        return entries

    normalized = [p.strip().removeprefix("./") for p in changed_paths if p.strip()]
    if any(p.startswith(GLOBAL_PREFIXES) for p in normalized):
        return entries

    selected: set[str] = set()
    for path in normalized:
        for entry in entries:
            prefix = entry["path"].rstrip("/") + "/"
            if path == entry["path"].rstrip("/") or path.startswith(prefix):
                selected.add(entry["id"])

    # Propagate from changed packages to dependent devices/packages.
    changed = True
    while changed:
        changed = False
        for entry in entries:
            if entry["id"] not in selected and any(dep in selected for dep in entry.get("depends_on", [])):
                selected.add(entry["id"])
                changed = True

    return [by_id[e["id"]] for e in entries if e["id"] in selected]


def git_changed_paths(base: str, head: str) -> list[str]:
    result = subprocess.run(
        ["git", "diff", "--name-only", base, head],
        cwd=ROOT,
        check=True,
        capture_output=True,
        text=True,
    )
    return [line.strip() for line in result.stdout.splitlines() if line.strip()]


def build_matrix(targets: list[dict], platform: str | None = None) -> list[dict]:
    rows = []
    for target in targets:
        for plat in target.get("platforms", []):
            if platform and plat != platform:
                continue
            rows.append(
                {
                    "id": target["id"],
                    "name": target["name"],
                    "path": target["path"],
                    "kind": target["kind"],
                    "platform": plat,
                }
            )
    return rows


def run_self_test() -> int:
    manifest = load_manifest()
    all_ids = [e["id"] for e in all_entries(manifest)]

    only_fp = [t["id"] for t in select_targets(["devices/faderport/Sources/FaderPortApp/PanelView.swift"], manifest)]
    assert only_fp == ["faderport"], f"Expected ['faderport'], got {only_fp}"

    only_one = [t["id"] for t in select_targets(["devices/xtouch-one/README.md"], manifest)]
    assert only_one == ["xtouch-one"], f"Expected ['xtouch-one'], got {only_one}"

    kit_change = [t["id"] for t in select_targets(["packages/ControlSurfaceKit/Sources/Foo.swift"], manifest)]
    assert kit_change == [
        "control-surface-kit",
        "console-appkit",
        "console-surface-host",
        "bcr2000",
        "xtouch-compact",
        "xtouch-one",
        "faderport",
    ], f"Unexpected kit fanout: {kit_change}"

    ci_change = [t["id"] for t in select_targets([".github/workflows/ci.yml"], manifest)]
    assert ci_change == all_ids, f"Expected all targets for CI change, got {ci_change}"

    docs_only = [t["id"] for t in select_targets(["README.md"], manifest)]
    assert docs_only == [], f"Expected no targets for root README edit, got {docs_only}"

    print("CI target selector self-tests passed.")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--base", help="Base git ref/SHA for diff.")
    parser.add_argument("--head", default="HEAD", help="Head git ref/SHA for diff.")
    parser.add_argument("--paths", nargs="*", help="Explicit changed paths instead of git diff.")
    parser.add_argument("--platform", choices=("macos", "linux"), help="Filter matrix by platform.")
    parser.add_argument("--all", action="store_true", help="Select all registered targets.")
    parser.add_argument("--self-test", action="store_true", help="Run built-in assertions.")
    args = parser.parse_args()

    if args.self_test:
        return run_self_test()

    manifest = load_manifest()
    if args.all:
        targets = all_entries(manifest)
    elif args.paths is not None:
        targets = select_targets(args.paths, manifest)
    elif args.base:
        targets = select_targets(git_changed_paths(args.base, args.head), manifest)
    else:
        targets = all_entries(manifest)

    print(json.dumps({"include": build_matrix(targets, args.platform)}))
    return 0


if __name__ == "__main__":
    sys.exit(main())
