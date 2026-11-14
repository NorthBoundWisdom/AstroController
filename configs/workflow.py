#!/usr/bin/env python3
"""Unified monorepo workflow for shared packages and hardware devices."""

from __future__ import annotations

import argparse
import json
import shlex
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "configs" / "manifest.json"
SCRATCH = ["--scratch-path", "build/swiftpm"]


def load_entries() -> list[dict]:
    data = json.loads(MANIFEST.read_text(encoding="utf-8"))
    entries = []
    for kind in ("packages", "devices"):
        for item in data[kind]:
            entries.append({**item, "kind": kind[:-1]})
    return entries


def resolve_targets(names: list[str], entries: list[dict]) -> list[dict]:
    if not names or names == ["all"]:
        return entries
    by_id = {e["id"]: e for e in entries}
    selected = []
    for name in names:
        if name == "packages":
            selected.extend(e for e in entries if e["kind"] == "package")
        elif name == "devices":
            selected.extend(e for e in entries if e["kind"] == "device")
        elif name in by_id:
            selected.append(by_id[name])
        else:
            valid = ", ".join(["all", "packages", "devices", *by_id.keys()])
            raise SystemExit(f"Unknown target '{name}'. Valid targets: {valid}")
    # Preserve manifest order without duplicates.
    seen = set()
    ordered = []
    for item in selected:
        if item["id"] not in seen:
            seen.add(item["id"])
            ordered.append(item)
    return ordered


def run_cmd(label: str, command: list[str], cwd: Path) -> int:
    print(f"[{label}] {shlex.join(command)}", flush=True)
    return subprocess.run(command, cwd=cwd).returncode


def main() -> int:
    entries = load_entries()
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="action", required=True)

    sub.add_parser("list", help="List all registered packages and hardware devices.")

    p_build = sub.add_parser("build", help="Run swift build for one or more targets.")
    p_build.add_argument("targets", nargs="*", default=["all"])
    p_build.add_argument("--configuration", choices=("debug", "release"), default="debug")

    p_test = sub.add_parser("test", help="Run swift test for one or more targets.")
    p_test.add_argument("targets", nargs="*", default=["all"])

    p_check = sub.add_parser("check", help="Run swift test plus registered extra checks.")
    p_check.add_argument("targets", nargs="*", default=["all"])

    p_app = sub.add_parser("app", help="Build/launch a device GUI app.")
    p_app.add_argument("device", choices=[e["id"] for e in entries if e["kind"] == "device"])
    p_app.add_argument("arguments", nargs=argparse.REMAINDER)

    args = parser.parse_args()

    if args.action == "list":
        for e in entries:
            plats = ",".join(e.get("platforms", []))
            print(f"{e['kind']:8s} {e['id']:20s} {e['path']:28s} [{plats}] {e['name']}")
        return 0

    if args.action == "app":
        device = next(e for e in entries if e["id"] == args.device)
        cmd = [*device["app_command"], *args.arguments]
        return run_cmd(device["id"], cmd, ROOT / device["path"])

    targets = resolve_targets(args.targets, entries)
    for target in targets:
        cwd = ROOT / target["path"]
        if args.action == "build":
            rc = run_cmd(target["id"], ["swift", "build", *SCRATCH, "--configuration", args.configuration], cwd)
            if rc:
                return rc
        elif args.action in ("test", "check"):
            rc = run_cmd(target["id"], ["swift", "test", *SCRATCH], cwd)
            if rc:
                return rc
            if args.action == "check" and target.get("extra_checks"):
                current_platform = "macos" if sys.platform == "darwin" else "linux"
                checks = []
                for entry in target["extra_checks"]:
                    if isinstance(entry, dict):
                        if current_platform in entry.get("platforms", [current_platform]):
                            checks.append(entry["command"])
                    else:
                        checks.append(entry)
                if checks:
                    rc = run_cmd(target["id"], ["swift", "build", *SCRATCH], cwd)
                    if rc:
                        return rc
                    for check_cmd in checks:
                        rc = run_cmd(target["id"], check_cmd, cwd)
                        if rc:
                            return rc
    return 0


if __name__ == "__main__":
    sys.exit(main())
