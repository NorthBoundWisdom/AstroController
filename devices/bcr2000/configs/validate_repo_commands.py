#!/usr/bin/env python3
# Usage: python3 configs/validate_repo_commands.py [repo_root]
"""Thin shim delegating to the monorepo root configs/validate_repo_commands.py."""

from __future__ import annotations

import sys
from pathlib import Path

MONOREPO_CONFIGS = Path(__file__).resolve().parents[3] / "configs"
if str(MONOREPO_CONFIGS) not in sys.path:
    sys.path.insert(0, str(MONOREPO_CONFIGS))

from validate_repo_commands import main  # noqa: E402

if __name__ == "__main__":
    raise SystemExit(main())
