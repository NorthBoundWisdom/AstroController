#!/usr/bin/env python3
"""Clean-environment packaged installer startup verification (virtual window / offscreen)."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import plistlib
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

ALL_DEVICES = ("faderport", "xtouch-one", "xtouch-compact", "bcr2000", "command8", "mirabox-m18")
PNG_MAGIC = b"\x89PNG\r\n\x1a\n"


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for chunk in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def clean_runtime_env() -> dict[str, str]:
    """Strip all Qt SDK / build-tree variables so missing bundled dependencies fail immediately."""
    env = {
        key: value
        for key, value in os.environ.items()
        if not key.startswith(("QT_", "QML", "DYLD_"))
        and key
        not in {
            "LD_LIBRARY_PATH",
            "LD_PRELOAD",
            "CMAKE_PREFIX_PATH",
            "QTDIR",
            "QT_DIR",
            "QT_ROOT_DIR",
            "ASTROCONTROLLER_QT_PREFIX",
            "APPIMAGE",
            "APPDIR",
            "OWD",
            "APPIMAGE_EXTRACT_AND_RUN",
        }
    }
    if sys.platform == "win32":
        system_root = Path(env.get("SYSTEMROOT") or env.get("SystemRoot") or r"C:\Windows")
        env["PATH"] = os.pathsep.join(
            str(system_root / sub) for sub in ("System32", "", "System32/Wbem")
        )
        # Use bundled qwindows or qoffscreen with software renderer (no GPU required on CI runner).
        env["QT_QPA_PLATFORM"] = "windows" if os.environ.get("GITHUB_ACTIONS") == "true" else "offscreen"
        fonts_dir = system_root / "Fonts"
        if fonts_dir.is_dir():
            env["QT_QPA_FONTDIR"] = str(fonts_dir)
    elif sys.platform == "darwin":
        env["PATH"] = "/usr/bin:/bin:/usr/sbin:/sbin"
        env["QT_QPA_PLATFORM"] = "offscreen"
    elif sys.platform == "linux":
        env["PATH"] = "/usr/bin:/bin:/usr/sbin:/sbin"
        if not env.get("DISPLAY"):
            raise RuntimeError("Linux packaged verification requires a virtual display (xvfb-run).")
        env["QT_QPA_PLATFORM"] = "xcb"
    else:
        raise RuntimeError(f"Unsupported verification platform: {sys.platform}")

    env["QT_QUICK_BACKEND"] = "software"
    # On macOS Qt 6.12, QT_DEBUG_PLUGINS=1 logs plugin unloads inside __cxa_finalize_ranges,
    # triggering an AppleUnifiedLogger crash during exit(); enable plugin debug logging on Linux/Win.
    if sys.platform != "darwin":
        env["QT_DEBUG_PLUGINS"] = "1"
    return env


def run_logged(
    command: list[str],
    workdir: Path,
    env: dict[str, str],
    log_name: str,
    *,
    timeout: int = 90,
    accepted_codes: tuple[int, ...] = (0,),
) -> str:
    log_path = workdir / f"{log_name}.log"
    with log_path.open("w", encoding="utf-8") as log:
        log.write(f"command={command!r}\n")
        log.flush()
        proc = subprocess.run(
            command,
            cwd=workdir,
            env=env,
            stdout=log,
            stderr=subprocess.STDOUT,
            timeout=timeout,
            check=False,
        )
    output = log_path.read_text(encoding="utf-8", errors="replace")
    if proc.returncode not in accepted_codes:
        raise RuntimeError(
            f"{log_name} exited with code {proc.returncode}; see {log_path}\n{output[-8000:]}"
        )
    return output


def prepare_packaged_executable(
    artifact: Path,
    workdir: Path,
    env: dict[str, str],
) -> tuple[list[str], Path | None]:
    """Mount/install/extract the final package and return (base_command, cli_bin_dir)."""
    if sys.platform == "darwin":
        mount = workdir / "mounted"
        mount.mkdir(parents=True)
        try:
            run_logged(
                [
                    "/usr/bin/hdiutil",
                    "attach",
                    "-readonly",
                    "-nobrowse",
                    "-mountpoint",
                    str(mount),
                    str(artifact),
                ],
                workdir,
                env,
                "dmg-mount",
            )
            apps = list(mount.glob("*.app"))
            if len(apps) != 1:
                raise RuntimeError(f"Expected 1 .app inside DMG, found {len(apps)}")
            copied_app = workdir / apps[0].name
            shutil.copytree(apps[0], copied_app, symlinks=True)
        finally:
            run_logged(
                ["/usr/bin/hdiutil", "detach", str(mount)],
                workdir,
                env,
                "dmg-detach",
                accepted_codes=(0, 1),
            )
        run_logged(
            ["/usr/bin/codesign", "--verify", "--deep", "--strict", str(copied_app)],
            workdir,
            env,
            "codesign-verify",
        )
        info = plistlib.loads((copied_app / "Contents" / "Info.plist").read_bytes())
        exe_name = info["CFBundleExecutable"]
        exe = copied_app / "Contents" / "MacOS" / exe_name
        if not exe.is_file():
            raise RuntimeError(f"Missing bundle executable: {exe}")
        return [str(exe)], exe.parent

    if sys.platform == "win32":
        installed = workdir / "installed"
        if artifact.suffix.lower() == ".zip":
            with zipfile.ZipFile(artifact) as zf:
                zf.extractall(installed)
        else:
            if os.environ.get("GITHUB_ACTIONS") != "true" and not os.environ.get("ASTRO_ALLOW_LOCAL_INSTALLER"):
                raise RuntimeError(
                    "Running Windows Setup.exe requires a disposable CI runner (or ASTRO_ALLOW_LOCAL_INSTALLER=1)."
                )
            run_logged(
                [
                    str(artifact),
                    "/VERYSILENT",
                    "/SUPPRESSMSGBOXES",
                    "/NORESTART",
                    f"/DIR={installed}",
                    f"/LOG={workdir / 'installer.log'}",
                ],
                workdir,
                env,
                "inno-install",
                timeout=300,
                accepted_codes=(0, 3010),
            )
        exe = installed / "bin" / "AstroControllerQt.exe"
        if not exe.is_file():
            raise RuntimeError(f"Installed executable missing: {exe}")
        return [str(exe)], installed / "bin"

    if sys.platform == "linux":
        local_appimage = workdir / artifact.name
        shutil.copy2(artifact, local_appimage)
        local_appimage.chmod(local_appimage.stat().st_mode | 0o111)
        return [str(local_appimage), "--appimage-extract-and-run"], None

    raise RuntimeError(f"Unsupported platform: {sys.platform}")


def verify_package(
    artifact: Path,
    workdir: Path,
    evidence_json: Path,
    expected_sha: str | None,
) -> None:
    if workdir.exists():
        shutil.rmtree(workdir)
    workdir.mkdir(parents=True, exist_ok=True)
    evidence_json.parent.mkdir(parents=True, exist_ok=True)

    actual_hash = sha256_file(artifact)
    report: dict[str, object] = {
        "schema_version": 1,
        "asset": artifact.name,
        "sha256": actual_hash,
        "platform": sys.platform,
        "devices_verified": [],
        "snapshot_bytes": 0,
        "success": False,
    }

    try:
        proof_path = artifact.with_suffix(artifact.suffix + ".build.json")
        if proof_path.is_file():
            proof = json.loads(proof_path.read_text(encoding="utf-8"))
            if proof.get("asset") != artifact.name or proof.get("sha256") != actual_hash:
                raise RuntimeError("Package provenance SHA-256 mismatch.")
            if expected_sha and proof.get("commit") != expected_sha:
                raise RuntimeError(
                    f"Package commit mismatch: expected {expected_sha}, got {proof.get('commit')}"
                )

        env = clean_runtime_env()
        base_cmd, cli_bin_dir = prepare_packaged_executable(artifact, workdir, env)

        # 1. Smoke-launch every hardware console panel in the virtual/offscreen window.
        verified_devices: list[str] = []
        for device in ALL_DEVICES:
            log = run_logged(
                [*base_cmd, "--device", device, "--smoke-quit"],
                workdir,
                env,
                f"smoke-{device}",
            )
            if sys.platform != "win32" and "AstroControllerQt: smoke-quit ok." not in log:
                raise RuntimeError(f"Missing smoke-quit confirmation for device '{device}'.")
            verified_devices.append(device)
        report["devices_verified"] = verified_devices

        # 2. Render a real GUI snapshot frame from the packaged binary to prove full QML/Quick/PNG pipeline.
        snap_path = workdir / "packaged-snapshot-xtouch-one.png"
        run_logged(
            [*base_cmd, "--device", "xtouch-one", "--snapshot", str(snap_path), "--size", "1280x800"],
            workdir,
            env,
            "snapshot-xtouch-one",
        )
        if not snap_path.is_file():
            raise RuntimeError("Packaged app did not produce snapshot PNG.")
        png_bytes = snap_path.read_bytes()
        if not png_bytes.startswith(PNG_MAGIC) or len(png_bytes) < 10_000:
            raise RuntimeError(f"Snapshot PNG looks invalid or blank ({len(png_bytes)} bytes).")
        report["snapshot_bytes"] = len(png_bytes)

        # 3. Verify bundled CLI executes cleanly without SDK PATH when deployed alongside bin/.
        if cli_bin_dir is not None:
            mock_exe = cli_bin_dir / ("astro-mock.exe" if sys.platform == "win32" else "astro-mock")
            if mock_exe.is_file():
                out = run_logged([str(mock_exe), "self-test", "--local"], workdir, env, "cli-mock-self-test")
                result = json.loads(next(line for line in out.splitlines() if line.startswith("{")))
                if result.get("ok") is not True or result.get("local") is not True:
                    raise RuntimeError("Bundled astro-mock local self-test failed.")
                report["mock_cli_verified"] = True
            monitor_exe = cli_bin_dir / ("astro-monitor.exe" if sys.platform == "win32" else "astro-monitor")
            if monitor_exe.is_file():
                out = run_logged([str(monitor_exe), "list", "--json"], workdir, env, "cli-monitor-list")
                if '"endpoints"' not in out:
                    raise RuntimeError("Bundled astro-monitor list --json returned unexpected output.")

        report["success"] = True
        print(
            f"PACKAGED VERIFICATION PASSED: {artifact.name} "
            f"(devices={verified_devices}, snapshot={len(png_bytes)} bytes)",
            flush=True,
        )
    except Exception as exc:
        report["error"] = str(exc)
        raise
    finally:
        evidence_json.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Verify packaged AstroController in a clean virtual window")
    parser.add_argument("--package-dir", type=Path, required=True)
    parser.add_argument("--pattern", required=True)
    parser.add_argument("--workdir", type=Path, required=True)
    parser.add_argument("--evidence-json", type=Path, required=True)
    parser.add_argument("--source-sha", default=None)
    args = parser.parse_args(argv)

    matches = sorted(args.package_dir.glob(args.pattern))
    if len(matches) != 1:
        raise SystemExit(
            f"Expected exactly 1 package matching '{args.pattern}' in {args.package_dir}, found {len(matches)}: {matches}"
        )
    verify_package(
        matches[0].resolve(),
        args.workdir.resolve(),
        args.evidence_json.resolve(),
        args.source_sha,
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
