#!/usr/bin/env python3
"""Unified cross-platform Qt6 CMake + FreeCM workflow for AstroController."""

from __future__ import annotations

import argparse
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
if str(REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(REPO_ROOT))

from configs import dependencies  # noqa: E402
from configs.build_environment import (  # noqa: E402
    ensure_local_build_environment,
    use_build_environment,
)

DEFAULT_BUILD_DIR = REPO_ROOT / "build" / "qt"
DEFAULT_PACKAGE_DIR = REPO_ROOT / "build" / "package"
DEFAULT_PACKAGE_STAGING_DIR = REPO_ROOT / "build" / "package-staging"
PRODUCT_NAME = "AstroControllerQt"
ALL_DEVICES = ("faderport", "xtouch-one", "xtouch-compact", "bcr2000", "command8", "mirabox-m18")


def _display_command(cmd: list[str]) -> str:
    if os.name == "nt":
        return subprocess.list2cmdline(cmd)
    return " ".join(cmd)


def _qt_deploy_tool_name() -> str:
    if os.name == "nt":
        return "windeployqt.exe"
    if sys.platform == "darwin":
        return "macdeployqt"
    return "linuxdeployqt"


def _qt_qmake_names() -> tuple[str, ...]:
    return ("qmake.exe",) if os.name == "nt" else ("qmake6", "qmake")


def _run(
    cmd: list[str | Path],
    *,
    cwd: Path = REPO_ROOT,
    env: dict[str, str] | None = None,
) -> None:
    argv = [str(part) for part in cmd]
    print(f"$ {_display_command(argv)}", flush=True)
    completed = subprocess.run(argv, cwd=cwd, env=env, text=True, check=False)
    if completed.returncode != 0:
        raise SystemExit(completed.returncode)


def _resolve_repo_path(value: str | Path) -> Path:
    path = Path(value)
    if not path.is_absolute():
        path = REPO_ROOT / path
    return path


def _cache_value(build_dir: Path, key: str) -> str | None:
    cache = build_dir / "CMakeCache.txt"
    if not cache.exists():
        return None
    prefix = f"{key}:"
    plain = f"{key}="
    for line in cache.read_text(encoding="utf-8", errors="ignore").splitlines():
        if line.startswith(("//", "#")):
            continue
        if line.startswith(prefix) or line.startswith(plain):
            return line.split("=", 1)[1].strip()
    return None


def _split_prefix_path(value: str | None) -> list[str]:
    if not value:
        return []
    separators = [os.pathsep]
    if ";" not in separators:
        separators.append(";")
    pattern = "|".join(re.escape(separator) for separator in separators)
    return [part.strip() for part in re.split(pattern, value) if part.strip()]


def _tool_prefix(tool_name: str) -> Path | None:
    found = shutil.which(tool_name)
    if not found:
        return None
    tool = Path(found).resolve()
    if tool.parent.name.lower() == "bin":
        return tool.parent.parent
    return None


def _normalize_qt_prefix(path: Path) -> Path:
    if path.is_file() and path.name.lower() == "qt6config.cmake":
        path = path.parent
    if (
        path.name.lower() == "qt6"
        and path.parent.name.lower() == "cmake"
        and path.parent.parent.name.lower() == "lib"
    ):
        return path.parent.parent.parent
    if path.name.lower() == "bin":
        return path.parent
    return path


def _looks_like_qt_prefix(path: Path) -> bool:
    config = path / "lib" / "cmake" / "Qt6" / "Qt6Config.cmake"
    if config.exists():
        return True
    # Linux distro multiarch layout (e.g. /usr/lib/x86_64-linux-gnu/cmake/Qt6)
    for candidate in path.glob("lib/*/cmake/Qt6/Qt6Config.cmake"):
        if candidate.is_file():
            return True
    return False


def _version_tuple(text: str) -> tuple[int, ...]:
    parts = re.findall(r"\d+", text)
    return tuple(int(p) for p in parts) if parts else (0,)


def _standard_local_qt_prefixes() -> list[tuple[str, Path]]:
    found: list[tuple[str, Path]] = []
    if sys.platform == "darwin":
        roots = [Path.home() / "Qt", Path("/opt/homebrew/opt/qt"), Path("/usr/local/opt/qt")]
        kit_globs = ("macos",)
    elif os.name == "nt":
        roots = [Path("C:/Qt"), Path.home() / "Qt"]
        kit_globs = ("msvc2022_64", "msvc2019_64", "llvm-mingw_64", "mingw_64")
    else:
        roots = [Path.home() / "Qt", Path("/opt/Qt"), Path("/usr")]
        kit_globs = ("gcc_64", "linux_gcc_64")

    for root in roots:
        if not root.exists():
            continue
        if _looks_like_qt_prefix(root):
            found.append((f"standard {root}", root))
            continue
        version_dirs = sorted(
            (p for p in root.iterdir() if p.is_dir() and re.match(r"6\.\d+", p.name)),
            key=lambda p: _version_tuple(p.name),
            reverse=True,
        )
        for version_dir in version_dirs:
            for kit in kit_globs:
                candidate = version_dir / kit
                if candidate.is_dir():
                    found.append((f"standard ~/Qt/{version_dir.name}/{kit}", candidate))
    return found


def _candidate_qt_prefixes(explicit: str | None, build_dir: Path) -> list[tuple[str, Path]]:
    candidates: list[tuple[str, Path]] = []

    def add(source: str, value: str | Path | None) -> None:
        if value is None:
            return
        text = str(value).strip().strip('"')
        if not text:
            return
        candidates.append(
            (source, _normalize_qt_prefix(Path(os.path.expandvars(os.path.expanduser(text)))))
        )

    add("--qt-prefix", explicit)
    add("ASTROCONTROLLER_QT_PREFIX", os.environ.get("ASTROCONTROLLER_QT_PREFIX"))
    add("Qt6_DIR", os.environ.get("Qt6_DIR"))
    for entry in _split_prefix_path(os.environ.get("CMAKE_PREFIX_PATH")):
        add("CMAKE_PREFIX_PATH", entry)
    add("QT_DIR", os.environ.get("QT_DIR"))
    add("QTDIR", os.environ.get("QTDIR"))
    add("Qt6_ROOT", os.environ.get("Qt6_ROOT"))
    add("CMakeCache Qt6_DIR", _cache_value(build_dir, "Qt6_DIR"))
    for entry in _split_prefix_path(_cache_value(build_dir, "CMAKE_PREFIX_PATH")):
        add("CMakeCache CMAKE_PREFIX_PATH", entry)
    deploy_tool = _qt_deploy_tool_name()
    add(f"PATH {deploy_tool}", _tool_prefix(deploy_tool))
    for qmake_name in _qt_qmake_names():
        add(f"PATH {qmake_name}", _tool_prefix(qmake_name))
    candidates.extend(_standard_local_qt_prefixes())
    return candidates


def _find_qt_prefix(explicit: str | None, build_dir: Path) -> Path | None:
    seen: set[str] = set()
    for source, prefix in _candidate_qt_prefixes(explicit, build_dir):
        key = str(prefix).lower()
        if key in seen:
            continue
        seen.add(key)
        if _looks_like_qt_prefix(prefix):
            print(f"AstroController Qt: using Qt prefix from {source}: {prefix}", flush=True)
            return prefix
        if explicit and source == "--qt-prefix":
            raise SystemExit(
                f"AstroController Qt: --qt-prefix does not look like a Qt 6 prefix: {prefix}"
            )
    return None


def _geocontrols_source_root(args: argparse.Namespace) -> Path:
    pin = dependencies.load_pin("GeoControls")
    explicit = args.geocontrols_source or os.environ.get("GEOCONTROLS_SOURCE_ROOT", "").strip()
    if explicit:
        root = _resolve_repo_path(explicit).resolve()
        if root != pin.path:
            return root
    # Reuse sibling checkout when available offline and at the pinned commit.
    sibling = REPO_ROOT.parent / "GeoControls"
    if not pin.path.exists() and (sibling / ".git").exists():
        try:
            head = subprocess.run(
                ["git", "-C", str(sibling), "rev-parse", "HEAD"],
                check=True,
                capture_output=True,
                text=True,
            ).stdout.strip()
            if head == pin.commit:
                print(
                    f"AstroController Qt: reusing sibling GeoControls checkout at {sibling}",
                    flush=True,
                )
                return sibling.resolve()
        except subprocess.CalledProcessError:
            pass
    try:
        return dependencies.prepare(pin)
    except dependencies.DependencyError as error:
        raise SystemExit(f"AstroController Qt: {error}") from error


def _default_generator(explicit: str | None) -> str | None:
    if explicit:
        return explicit
    if shutil.which("ninja") or shutil.which("ninja.exe"):
        return "Ninja"
    return None


_MSVC_ENV_CACHE: dict[str, str] | None = None


def _windows_msvc_env() -> dict[str, str] | None:
    """Loads Visual Studio x64 developer environment on Windows when cl.exe is not in PATH."""
    global _MSVC_ENV_CACHE
    if os.name != "nt":
        return None
    if shutil.which("cl.exe"):
        return None
    if _MSVC_ENV_CACHE is not None:
        return dict(_MSVC_ENV_CACHE)

    pf86 = os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)")
    vswhere = Path(pf86) / "Microsoft Visual Studio" / "Installer" / "vswhere.exe"
    install_path: Path | None = None
    if vswhere.is_file():
        for extra in (
            ["-requires", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64"],
            [],
        ):
            proc = subprocess.run(
                [str(vswhere), "-latest", "-products", "*", *extra, "-property", "installationPath"],
                capture_output=True,
                text=True,
                check=False,
            )
            candidate = proc.stdout.strip().splitlines()
            if proc.returncode == 0 and candidate and candidate[0].strip():
                install_path = Path(candidate[0].strip())
                break

    if install_path is None:
        return None

    vcvars = install_path / "VC" / "Auxiliary" / "Build" / "vcvars64.bat"
    if not vcvars.is_file():
        return None

    print(f"AstroController Qt: loading MSVC x64 environment from {vcvars}", flush=True)
    proc = subprocess.run(
        f'call "{vcvars}" >nul && set',
        shell=True,
        capture_output=True,
        text=True,
        check=False,
    )
    if proc.returncode != 0:
        print(
            f"AstroController Qt: vcvars64 failed (rc={proc.returncode}): {proc.stderr.strip()}",
            file=sys.stderr,
            flush=True,
        )
        return None

    loaded: dict[str, str] = {}
    for line in proc.stdout.splitlines():
        if "=" not in line:
            continue
        key, value = line.split("=", 1)
        if key:
            loaded[key] = value
    if not loaded:
        return None
    _MSVC_ENV_CACHE = loaded
    return dict(loaded)


def _build_env() -> dict[str, str] | None:
    return _windows_msvc_env()


def _runtime_env(
    args: argparse.Namespace,
    build_dir: Path,
    *,
    offscreen: bool,
) -> dict[str, str]:
    env = dict(os.environ)
    if os.name == "nt":
        qt_prefix = _find_qt_prefix(getattr(args, "qt_prefix", None), build_dir)
        if qt_prefix is not None:
            qt_bin = qt_prefix / "bin"
            if qt_bin.is_dir():
                path_key = next((k for k in env if k.upper() == "PATH"), "PATH")
                current_path = env.get(path_key, "")
                if str(qt_bin).lower() not in current_path.lower():
                    env[path_key] = f"{qt_bin}{os.pathsep}{current_path}"
    if offscreen:
        env.setdefault("QT_QPA_PLATFORM", "offscreen")
        env.setdefault("QT_QUICK_BACKEND", "software")
    return env


def _configure(args: argparse.Namespace, build_dir: Path) -> None:
    command: list[str | Path] = [
        "cmake",
        "-S",
        REPO_ROOT,
        "-B",
        build_dir,
        f"-DCMAKE_BUILD_TYPE={args.configuration}",
    ]
    if getattr(args, "release_version", None):
        command.append(f"-DASTROCONTROLLER_RELEASE_VERSION={args.release_version}")
    command.append(f"-DGEOCONTROLS_SOURCE_ROOT={_geocontrols_source_root(args)}")
    explicit_toolchain = os.environ.get("CMAKE_TOOLCHAIN_FILE")
    vcpkg = os.environ.get("VCPKG_ROOT")
    if explicit_toolchain:
        command.append(
            f"-DCMAKE_TOOLCHAIN_FILE={os.path.expandvars(os.path.expanduser(explicit_toolchain))}"
        )
    elif vcpkg:
        toolchain = Path(vcpkg).expanduser() / "scripts/buildsystems/vcpkg.cmake"
        if not toolchain.is_file():
            raise SystemExit("VCPKG_ROOT does not contain scripts/buildsystems/vcpkg.cmake.")
        command.append(f"-DCMAKE_TOOLCHAIN_FILE={toolchain}")
    generator = _default_generator(args.generator)
    if generator:
        command.extend(["-G", generator])
    qt_prefix = _find_qt_prefix(args.qt_prefix, build_dir)
    if qt_prefix is not None:
        command.extend(
            [
                "-UQt6*_DIR",
                "-UQT_FEATURE_*",
                f"-DCMAKE_PREFIX_PATH={qt_prefix}",
            ]
        )
    else:
        print(
            "AstroController Qt: Qt prefix was not auto-detected; relying on CMake search paths. "
            "Set ASTROCONTROLLER_QT_PREFIX or CMAKE_PREFIX_PATH if configure fails.",
            file=sys.stderr,
            flush=True,
        )
    _run(command, env=_build_env())
    marker = REPO_ROOT / "build" / "freecm-configured"
    marker.parent.mkdir(parents=True, exist_ok=True)
    marker.write_text(f"configured={build_dir}\n", encoding="utf-8")


def _build(
    args: argparse.Namespace,
    build_dir: Path,
    *,
    target: str | None = None,
) -> None:
    if not (build_dir / "CMakeCache.txt").exists():
        raise SystemExit(
            f"AstroController Qt: build directory is not configured ({build_dir}). "
            "Run 'config' first: python3 -B configs/qt_workflow.py config"
        )
    cmd: list[str | Path] = [
        "cmake",
        "--build",
        build_dir,
        "--config",
        args.configuration,
        "--parallel",
    ]
    if target:
        cmd.extend(["--target", target])
    _run(cmd, env=_build_env())


def _executable_candidates(build_dir: Path, configuration: str, name: str) -> list[Path]:
    suffix = ".exe" if os.name == "nt" else ""
    executable = f"{name}{suffix}"
    candidates: list[Path] = []
    if sys.platform == "darwin" and name == PRODUCT_NAME:
        bundle_executable = Path(f"{PRODUCT_NAME}.app") / "Contents" / "MacOS" / PRODUCT_NAME
        candidates.extend(
            [
                build_dir / "bin" / configuration / bundle_executable,
                build_dir / "bin" / bundle_executable,
                build_dir / "apps" / "AstroControllerQt" / configuration / bundle_executable,
                build_dir / "apps" / "AstroControllerQt" / bundle_executable,
                build_dir / configuration / bundle_executable,
                build_dir / bundle_executable,
            ]
        )
    candidates.extend(
        [
            build_dir / "bin" / configuration / executable,
            build_dir / "bin" / executable,
            build_dir / "apps" / "AstroControllerQt" / configuration / executable,
            build_dir / "apps" / "AstroControllerQt" / executable,
            build_dir / "apps" / "cli" / configuration / executable,
            build_dir / "apps" / "cli" / executable,
            build_dir / configuration / executable,
            build_dir / executable,
        ]
    )
    return candidates


def _find_executable(build_dir: Path, configuration: str, name: str = PRODUCT_NAME) -> Path:
    for candidate in _executable_candidates(build_dir, configuration, name):
        if candidate.exists():
            return candidate
    expected = "\n  ".join(
        str(path) for path in _executable_candidates(build_dir, configuration, name)
    )
    raise SystemExit(
        f"AstroController Qt: executable '{name}' was not found. Expected one of:\n  {expected}"
    )


def _smoke(args: argparse.Namespace, build_dir: Path) -> None:
    if not args.no_build:
        _build(args, build_dir)
    executable = _find_executable(build_dir, args.configuration, PRODUCT_NAME)
    devices = [args.device] if args.device else list(ALL_DEVICES)
    env = _runtime_env(args, build_dir, offscreen=True)
    for device in devices:
        _run([executable, "--device", device, "--smoke-quit"], env=env)


def _test(args: argparse.Namespace, build_dir: Path) -> None:
    if not args.no_build:
        _build(args, build_dir)
    env = _runtime_env(args, build_dir, offscreen=True)
    _run(
        [
            "ctest",
            "--test-dir",
            build_dir,
            "--output-on-failure",
            "-C",
            args.configuration,
        ],
        env=env,
    )
    if not args.skip_smoke:
        _smoke(args, build_dir)
    if not args.skip_cli:
        mock = _find_executable(build_dir, args.configuration, "astro-mock")
        _run([sys.executable, "-B", REPO_ROOT / "tests" / "test_mock_cli.py", mock], env=env)
    cli_test = REPO_ROOT / "tests" / "test_cli_integration.py"
    if cli_test.is_file() and not args.skip_cli:
        _run(
            [
                sys.executable,
                "-B",
                cli_test,
                "--build-dir",
                build_dir,
                "--configuration",
                args.configuration,
            ],
            env=env,
        )


def _snapshot(args: argparse.Namespace, build_dir: Path) -> None:
    if not args.no_build:
        _build(args, build_dir)
    executable = _find_executable(build_dir, args.configuration, PRODUCT_NAME)
    output_path = _resolve_repo_path(args.output)
    output_path.parent.mkdir(parents=True, exist_ok=True)
    cmd: list[str | Path] = [
        executable,
        "--device",
        args.device,
        "--snapshot",
        output_path,
    ]
    if args.size:
        cmd.extend(["--size", args.size])
    _run(cmd, env=_runtime_env(args, build_dir, offscreen=True))


def _launch(args: argparse.Namespace, build_dir: Path) -> None:
    executable = _find_executable(build_dir, args.configuration, PRODUCT_NAME)
    cmd: list[str | Path] = [executable]
    if args.device:
        cmd.extend(["--device", args.device])
    if args.extra_args:
        cmd.extend(args.extra_args)
    _run(cmd, env=_runtime_env(args, build_dir, offscreen=False))


def _package(args: argparse.Namespace, build_dir: Path) -> None:
    _build(args, build_dir)
    executable = _find_executable(build_dir, args.configuration, PRODUCT_NAME)
    package_dir = _resolve_repo_path(args.package_dir)
    staging_root = _resolve_repo_path(args.package_staging_dir)
    staging_dir = staging_root / PRODUCT_NAME
    if staging_dir.exists():
        shutil.rmtree(staging_dir)
    staging_dir.mkdir(parents=True, exist_ok=True)

    if sys.platform == "darwin" and ".app" in str(executable):
        app_bundle = next(p for p in executable.parents if p.name.endswith(".app"))
        target_app = staging_dir / app_bundle.name
        shutil.copytree(app_bundle, target_app, symlinks=True)
        deploy_tool = shutil.which("macdeployqt")
        if not deploy_tool:
            qt_prefix = _find_qt_prefix(args.qt_prefix, build_dir)
            if qt_prefix and (qt_prefix / "bin" / "macdeployqt").is_file():
                deploy_tool = str(qt_prefix / "bin" / "macdeployqt")
        if deploy_tool:
            _run(
                [
                    deploy_tool,
                    target_app,
                    f"-qmldir={REPO_ROOT / 'apps' / 'AstroControllerQt' / 'qml'}",
                    "-always-overwrite",
                ]
            )
        platform_label = "macOS"
    elif os.name == "nt":
        shutil.copy2(executable, staging_dir / executable.name)
        if _cache_value(build_dir, "ASTRO_MIDI2_RUNTIME_DIR"):
            for name in ("Windows.Devices.Midi2.dll", "Windows.Devices.Midi2.pri"):
                shutil.copy2(executable.parent / name, staging_dir / name)
        deploy_tool = shutil.which("windeployqt.exe")
        if not deploy_tool:
            qt_prefix = _find_qt_prefix(args.qt_prefix, build_dir)
            if qt_prefix and (qt_prefix / "bin" / "windeployqt.exe").is_file():
                deploy_tool = str(qt_prefix / "bin" / "windeployqt.exe")
        if deploy_tool:
            _run(
                [
                    deploy_tool,
                    "--qmldir",
                    REPO_ROOT / "apps" / "AstroControllerQt" / "qml",
                    staging_dir / executable.name,
                ]
            )
        platform_label = "Windows"
    else:
        shutil.copy2(executable, staging_dir / executable.name)
        platform_label = "Linux"

    for cli_name in ("astro-surface", "astro-monitor", "astro-review", "astro-mock"):
        for candidate in _executable_candidates(build_dir, args.configuration, cli_name):
            if candidate.exists():
                shutil.copy2(candidate, staging_dir / candidate.name)
                break

    package_dir.mkdir(parents=True, exist_ok=True)
    archive_base = package_dir / f"{PRODUCT_NAME}_{platform_label}"
    created = shutil.make_archive(
        str(archive_base),
        "zip",
        root_dir=staging_dir.parent,
        base_dir=staging_dir.name,
    )
    print(f"Package: {created}", flush=True)


def _build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description="AstroController Qt6 cross-platform workflow")
    subparsers = parser.add_subparsers(dest="command", required=True)

    def add_common(sub: argparse.ArgumentParser) -> None:
        sub.add_argument("--build-dir", default=str(DEFAULT_BUILD_DIR))
        sub.add_argument("--configuration", default="Release", choices=("Debug", "Release", "RelWithDebInfo"))
        sub.add_argument("--generator", default=None)
        sub.add_argument("--qt-prefix", default=None)
        sub.add_argument("--geocontrols-source", default=None)

    p_cfg = subparsers.add_parser("config", help="Configure the Qt6 CMake build")
    add_common(p_cfg)
    p_cfg.add_argument("--release-version", default=None, help="Numeric release version MAJOR.MINOR.PATCH")

    p_build = subparsers.add_parser("build", help="Build all Qt6 libraries, CLIs, and app")
    add_common(p_build)
    p_build.add_argument("--target", default=None)

    p_test = subparsers.add_parser("test", help="Build and run CTest, smoke, and CLI tests")
    add_common(p_test)
    p_test.add_argument("--device", default=None, choices=ALL_DEVICES)
    p_test.add_argument("--no-build", action="store_true")
    p_test.add_argument("--skip-smoke", action="store_true")
    p_test.add_argument("--skip-cli", action="store_true")

    p_smoke = subparsers.add_parser("smoke", help="Run offscreen QML smoke check for device panels")
    add_common(p_smoke)
    p_smoke.add_argument("--device", default=None, choices=ALL_DEVICES)
    p_smoke.add_argument("--no-build", action="store_true")

    p_snap = subparsers.add_parser("snapshot", help="Render an offscreen PNG snapshot of a device panel")
    add_common(p_snap)
    p_snap.add_argument("--device", required=True, choices=ALL_DEVICES)
    p_snap.add_argument("--output", required=True)
    p_snap.add_argument("--size", default="1360x880")
    p_snap.add_argument("--no-build", action="store_true")

    p_run = subparsers.add_parser("run", help="Build and launch AstroControllerQt")
    add_common(p_run)
    p_run.add_argument("--device", default="faderport", choices=ALL_DEVICES)
    p_run.add_argument("extra_args", nargs="*")

    p_launch = subparsers.add_parser("launch", help="Launch already-built AstroControllerQt")
    add_common(p_launch)
    p_launch.add_argument("--device", default="faderport", choices=ALL_DEVICES)
    p_launch.add_argument("extra_args", nargs="*")

    p_pkg = subparsers.add_parser("package", help="Stage and archive AstroControllerQt")
    add_common(p_pkg)
    p_pkg.add_argument("--package-dir", default=str(DEFAULT_PACKAGE_DIR))
    p_pkg.add_argument("--package-staging-dir", default=str(DEFAULT_PACKAGE_STAGING_DIR))

    return parser


def main(argv: list[str] | None = None) -> int:
    ensure_local_build_environment(REPO_ROOT)
    parser = _build_parser()
    args = parser.parse_args(argv)
    build_dir = _resolve_repo_path(args.build_dir)

    with use_build_environment(REPO_ROOT):
        if args.command == "config":
            _configure(args, build_dir)
        elif args.command == "build":
            _build(args, build_dir, target=args.target)
        elif args.command == "test":
            _test(args, build_dir)
        elif args.command == "smoke":
            _smoke(args, build_dir)
        elif args.command == "snapshot":
            _snapshot(args, build_dir)
        elif args.command == "run":
            _build(args, build_dir)
            _launch(args, build_dir)
        elif args.command == "launch":
            _launch(args, build_dir)
        elif args.command == "package":
            _package(args, build_dir)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
