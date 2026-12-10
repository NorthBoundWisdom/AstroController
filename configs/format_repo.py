#!/usr/bin/env python3
"""Format C++20, QML, and Python sources across the AstroController monorepo."""

from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent

CPP_ROOTS = ("src", "apps", "tests")
CPP_EXTS = {".h", ".hpp", ".cpp", ".mm"}
QML_ROOTS = ("apps/AstroControllerQt/qml", "tests/qt_ui")
PY_ROOTS = ("configs", "tests")


def _collect_files(roots: tuple[str, ...], exts: set[str]) -> list[Path]:
    files: list[Path] = []
    for root in roots:
        base = REPO_ROOT / root
        if not base.is_dir():
            continue
        for path in sorted(base.rglob("*")):
            if not path.is_file() or path.suffix not in exts:
                continue
            parts = set(path.relative_to(REPO_ROOT).parts)
            if parts & {"_vendor", "build", ".git", "__pycache__"}:
                continue
            files.append(path)
    return files


def _run(cmd: list[str], *, check: bool) -> int:
    completed = subprocess.run(cmd, cwd=REPO_ROOT, check=False)
    if check and completed.returncode != 0:
        return completed.returncode
    return completed.returncode


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Format AstroController C++20, QML, and Python files")
    parser.add_argument("--check", action="store_true", help="Check formatting without modifying files")
    args = parser.parse_args(argv)

    status = 0
    clang_format = shutil.which("clang-format")
    cpp_files = _collect_files(CPP_ROOTS, CPP_EXTS)
    if clang_format and cpp_files:
        cmd = [clang_format, "--style=file"]
        if args.check:
            cmd.extend(["--dry-run", "--Werror"])
        else:
            cmd.append("-i")
        cmd.extend(str(p) for p in cpp_files)
        rc = _run(cmd, check=args.check)
        if rc != 0:
            status = rc
        print(f"clang-format: {len(cpp_files)} C++ files ({'check' if args.check else 'formatted'})")
    else:
        print("clang-format: skipped (tool not found or no files)")

    qmlformat = shutil.which("qmlformat")
    qml_files = _collect_files(QML_ROOTS, {".qml"})
    if qmlformat and qml_files and not args.check:
        rc = _run([qmlformat, "-i", *(str(p) for p in qml_files)], check=False)
        if rc != 0:
            status = rc
        print(f"qmlformat: {len(qml_files)} QML files formatted")

    ruff = shutil.which("ruff")
    py_files = _collect_files(PY_ROOTS, {".py"})
    if ruff and py_files:
        cmd = [ruff, "format"]
        if args.check:
            cmd.append("--check")
        cmd.extend(["--config", str(REPO_ROOT / "configs" / "ruff.toml"), *(str(p) for p in py_files)])
        rc = _run(cmd, check=args.check)
        if rc != 0:
            status = rc
        print(f"ruff: {len(py_files)} Python files ({'check' if args.check else 'formatted'})")

    return status


if __name__ == "__main__":
    raise SystemExit(main())
