# Usage: python3 -B configs/workspace_workflow.py {config,build,run} ...
"""Configure and build the AstroController monorepo, or launch one console's GUI."""

import argparse
import json
import os
from pathlib import Path
import shlex
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
CONFIGURED = ROOT / "build" / "freecm-configured"
MANIFEST = ROOT / "configs" / "manifest.json"


def load_manifest() -> dict:
    return json.loads(MANIFEST.read_text(encoding="utf-8"))


def print_command(label: str, command: list[str]) -> None:
    print(f"[{label}] {shlex.join(command)}", flush=True)


def execute(label: str, path: str, command: list[str], *, stdout=None) -> None:
    print_command(label, command)
    subprocess.run(command, cwd=ROOT / path, stdout=stdout, check=True)


def main() -> int:
    manifest = load_manifest()
    devices = {d["id"]: d for d in manifest["devices"]}
    projects = [*manifest["packages"], *manifest["devices"]]

    parser = argparse.ArgumentParser(description=__doc__)
    actions = parser.add_subparsers(dest="action", required=True)
    actions.add_parser("config")
    actions.add_parser("build")
    launch = actions.add_parser("run")
    launch.add_argument("console", choices=sorted(devices))
    args = parser.parse_args()

    if sys.platform != "darwin":
        parser.error("The full workspace workflow requires macOS.")
    if CONFIGURED.parent.is_symlink():
        raise ValueError("Workspace build directory must be a real directory.")

    if args.action == "config":
        CONFIGURED.unlink(missing_ok=True)
        for project in projects:
            pkg_file = ROOT / project["path"] / "Package.swift"
            if not pkg_file.is_file():
                raise ValueError(f"Missing Swift package in {project['path']}/.")
            execute(
                project["id"],
                project["path"],
                ["swift", "package", "--scratch-path", "build/swiftpm", "dump-package"],
                stdout=subprocess.DEVNULL,
            )
        CONFIGURED.parent.mkdir(exist_ok=True)
        CONFIGURED.touch()
        print("Workspace configuration is ready.")
        return 0

    if not CONFIGURED.is_file():
        raise ValueError("Run workspace Config successfully before Build or Run.")

    if args.action == "build":
        for project in projects:
            execute(
                project["id"],
                project["path"],
                ["swift", "build", "--scratch-path", "build/swiftpm", "--configuration", "debug"],
            )
        return 0

    device = devices[args.console]
    command = list(device["app_command"])
    print_command(device["id"], command)
    os.chdir(ROOT / device["path"])
    os.execvp(command[0], command)


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except subprocess.CalledProcessError as error:
        print(f"error: {error}", file=sys.stderr)
        raise SystemExit(error.returncode if error.returncode > 0 else 128 - error.returncode)
    except (OSError, ValueError) as error:
        print(f"error: {error}", file=sys.stderr)
        raise SystemExit(1)
