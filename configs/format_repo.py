#!/usr/bin/env python3
"""Format Swift and Python sources across the AstroController monorepo."""

from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SWIFT_CONFIG = ROOT / "configs" / ".swiftformat"
RUFF_CONFIG = ROOT / "configs" / "ruff.toml"

SHARED_SWIFT_TARGETS = [
    "packages/SurfacePlugins",
    "packages/ControlSurfaceKit",
    "packages/ConsoleCoreMIDI",
    "packages/ConsoleCapture",
    "packages/ConsoleAppKit",
    "packages/ConsoleSurfaceHost",
    "devices/faderport",
    "devices/xtouch-one",
]

SHARED_PYTHON_TARGETS = [
    "configs",
    "packages/SurfacePlugins",
    "packages/ControlSurfaceKit",
    "devices/faderport/configs",
    "devices/xtouch-one/configs",
]


def run(command: list[str], cwd: Path = ROOT) -> None:
    subprocess.run(command, cwd=cwd, check=True)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Check formatting without modifying files.")
    args = parser.parse_args()

    for tool in ("swiftformat", "ruff"):
        if shutil.which(tool) is None:
            print(f"{tool} is required to format the monorepo.", file=sys.stderr)
            return 2

    tracked_swift = subprocess.check_output(
        [
            "git",
            "ls-files",
            "--",
            *[f"{t}/*.swift" for t in SHARED_SWIFT_TARGETS],
            *[f"{t}/**/*.swift" for t in SHARED_SWIFT_TARGETS],
        ],
        cwd=ROOT,
        text=True,
    ).splitlines()
    swift_cmd = ["swiftformat", *tracked_swift, "--config", str(SWIFT_CONFIG), "--quiet"]
    if args.check:
        swift_cmd.append("--lint")
    run(swift_cmd)

    ruff_fmt = ["ruff", "format", "--config", str(RUFF_CONFIG), *SHARED_PYTHON_TARGETS]
    if args.check:
        ruff_fmt.append("--check")
    run(ruff_fmt)

    # Devices with custom formatter configs run their own canonical formatters.
    run(
        ["python3", "-B", "configs/format_repo.py", *(["--check"] if args.check else [])],
        cwd=ROOT / "devices" / "xtouch-compact",
    )
    run(
        ["python3", "-B", "configs/format_repo.py", "--all", *(["--check"] if args.check else [])],
        cwd=ROOT / "devices" / "bcr2000",
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
