#!/usr/bin/env python3
"""Thin shim delegating to the monorepo root configs/validate_repo_commands.py."""

from __future__ import annotations

import sys
from collections.abc import Sequence
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MONOREPO_CONFIGS = Path(__file__).resolve().parents[3] / "configs"
if str(MONOREPO_CONFIGS) not in sys.path:
    sys.path.insert(0, str(MONOREPO_CONFIGS))

from validate_repo_commands import main as _root_main  # noqa: E402


def main(argv: Sequence[str] | None = None) -> int:
    return _root_main([str(ROOT)] if argv is None else argv)


if __name__ == "__main__":
    raise SystemExit(main())
