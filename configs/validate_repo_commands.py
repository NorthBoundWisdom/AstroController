#!/usr/bin/env python3
"""Validate a FreeCM command manifest using the hoisted root _vendor/freecm library."""

from __future__ import annotations

import argparse
import sys
from collections.abc import Sequence
from pathlib import Path

MONOREPO_CONFIGS = Path(__file__).resolve().parent
if str(MONOREPO_CONFIGS) not in sys.path:
    sys.path.insert(0, str(MONOREPO_CONFIGS))

from _vendor.freecm.errors import RepoCommandManifestError  # noqa: E402
from _vendor.freecm.repo_commands import validate_repo_command_manifest  # noqa: E402


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Validate configs/freecm.commands.jsonc without Node or npm.")
    parser.add_argument("repo_root", nargs="?", default=".")
    args = parser.parse_args(argv)
    try:
        summary = validate_repo_command_manifest(Path(args.repo_root))
    except RepoCommandManifestError as error:
        print(error, file=sys.stderr)
        return 1
    print(
        f"Validated {summary.manifest_path} ({summary.configuration_count} Configs, {summary.variant_count} variants)"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
