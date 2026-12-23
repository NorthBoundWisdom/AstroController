#!/usr/bin/env python3
"""Cross-platform installer packager (macOS DMG, Windows Inno Setup, Linux AppImage)."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import platform
import re
import shutil
import subprocess
import sys
import tarfile
import urllib.request
from pathlib import Path
from xml.etree import ElementTree

REPO_ROOT = Path(__file__).resolve().parent.parent
if str(REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(REPO_ROOT))

from configs.qt_workflow import _build_env, _find_qt_prefix  # noqa: E402

DEFAULT_BUILD_DIR = REPO_ROOT / "build" / "qt"
DEFAULT_STAGE_DIR = REPO_ROOT / "build" / "package-staging"
DEFAULT_OUTPUT_DIR = REPO_ROOT / "build" / "release"
DEFAULT_MATERIALS_DIR = REPO_ROOT / "build" / "release-materials"

VERSION_RE = re.compile(
    r"(?:v)?(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)(?:-([0-9A-Za-z]+(?:[.-][0-9A-Za-z]+)*))?\Z"
)

# Official upstream tooling URLs (ICU 73.2 checksum-pinned for Ubuntu 24.04 + Qt 6.12.0).
VENDORS = {
    "qt_version": "6.12.0",
    "appimagetool": {
        "url": "https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage",
        "sha256": None,
    },
    "appimage_runtime": {
        "url": "https://github.com/AppImage/type2-runtime/releases/download/continuous/runtime-x86_64",
        "sha256": None,
    },
    "icu": {
        "version": "73.2",
        "url": "https://github.com/unicode-org/icu/releases/download/release-73-2/icu4c-73_2-src.tgz",
        "sha256": "818a80712ed3caacd9b652305e01afc7fa167e6f2e94996da44b90c2ab604ce1",
    },
}


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for chunk in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def parse_version(raw: str) -> tuple[str, str]:
    text = raw.strip()
    if text.startswith("refs/tags/"):
        text = text.removeprefix("refs/tags/")
    match = VERSION_RE.fullmatch(text)
    if not match:
        raise SystemExit(
            f"Invalid version '{raw}': expected vMAJOR.MINOR.PATCH (optional -prerelease)."
        )
    numeric = ".".join(match.group(i) for i in (1, 2, 3))
    full = numeric + (f"-{match.group(4)}" if match.group(4) else "")
    return full, numeric


def run_cmd(
    *args: str | Path,
    cwd: Path = REPO_ROOT,
    env: dict[str, str] | None = None,
    timeout: int = 1200,
) -> None:
    argv = [str(part) for part in args]
    print(f"$ {subprocess.list2cmdline(argv) if os.name == 'nt' else ' '.join(argv)}", flush=True)
    subprocess.run(argv, cwd=cwd, env=env, check=True, timeout=timeout)


def download_verified(url: str, destination: Path, expected_sha256: str | None = None) -> Path:
    if not url.startswith("https://"):
        raise ValueError(f"HTTPS required for download: {url}")
    destination.parent.mkdir(parents=True, exist_ok=True)
    if destination.exists() and (expected_sha256 is None or sha256_file(destination) == expected_sha256):
        return destination
    temp = destination.with_suffix(destination.suffix + ".download")
    try:
        headers = {"User-Agent": "AstroController-release/1"}
        if re.fullmatch(r"https://api\.github\.com/repos/[^/]+/[^/]+/releases/assets/[1-9][0-9]*", url):
            headers["Accept"] = "application/octet-stream"
        req = urllib.request.Request(url, headers=headers)
        with urllib.request.urlopen(req, timeout=180) as resp, temp.open("wb") as out:
            shutil.copyfileobj(resp, out)
        if expected_sha256 is not None:
            actual = sha256_file(temp)
            if actual != expected_sha256:
                raise RuntimeError(
                    f"Checksum mismatch for {destination.name}: expected {expected_sha256}, got {actual}"
                )
        temp.replace(destination)
    finally:
        temp.unlink(missing_ok=True)
    return destination


def build_linux_icu(materials_dir: Path, install_prefix: Path) -> None:
    if sys.platform != "linux":
        raise SystemExit("ICU 73.2 build is only needed on Linux.")
    marker = install_prefix / "lib" / "libicuuc.so.73"
    if marker.is_file():
        print(f"AstroController: reusing cached ICU 73.2 at {install_prefix}", flush=True)
    else:
        icu = VENDORS["icu"]
        archive = download_verified(icu["url"], materials_dir / "icu4c-73_2-src.tgz", icu["sha256"])
        src_dir = REPO_ROOT / "build" / "icu-source"
        if src_dir.exists():
            shutil.rmtree(src_dir)
        src_dir.mkdir(parents=True, exist_ok=True)
        with tarfile.open(archive) as tar:
            tar.extractall(src_dir, filter="data")
        configure = src_dir / "icu" / "source" / "configure"
        run_cmd(
            configure,
            f"--prefix={install_prefix}",
            "--disable-tests",
            "--disable-samples",
            cwd=configure.parent,
        )
        jobs = str(max(1, os.cpu_count() or 2))
        run_cmd("make", f"-j{jobs}", cwd=configure.parent)
        run_cmd("make", "install", cwd=configure.parent)
        shutil.rmtree(src_dir, ignore_errors=True)

    github_env = os.environ.get("GITHUB_ENV")
    if github_env:
        lib_dir = install_prefix / "lib"
        existing = os.environ.get("LD_LIBRARY_PATH", "")
        combined = f"{lib_dir}:{existing}" if existing else str(lib_dir)
        with Path(github_env).open("a", encoding="utf-8") as handle:
            handle.write(f"LD_LIBRARY_PATH={combined}\n")


def install_windows_qt(output_dir: Path, cache_dir: Path) -> Path:
    """Install verified official Qt 6.12.0 msvc2022_64 archives directly from download.qt.io."""
    if os.name != "nt":
        raise SystemExit("windows-sdk installation requires Windows.")
    existing = list(output_dir.glob("**/bin/qmake.exe"))
    if len(existing) == 1:
        prefix = existing[0].parent.parent
        print(f"AstroController: reusing cached Windows Qt SDK at {prefix}", flush=True)
    else:
        version = str(VENDORS["qt_version"])
        compact = version.replace(".", "")
        base = (
            f"https://download.qt.io/online/qtsdkrepository/windows_x86/desktop/"
            f"qt6_{compact}/qt6_{compact}_msvc2022_64/"
        )
        metadata = download_verified(base + "Updates.xml", cache_dir / "Updates.xml")
        doc = ElementTree.fromstring(metadata.read_bytes())
        selected = {"qtbase", "qtdeclarative", "qtsvg", "qtshadertools"}
        found: set[str] = set()
        extractor = shutil.which("7z") or str(Path(os.environ.get("ProgramFiles", "")) / "7-Zip" / "7z.exe")
        output_dir.mkdir(parents=True, exist_ok=True)
        for pkg in doc.findall("PackageUpdate"):
            name = pkg.findtext("Name") or ""
            rel = pkg.findtext("Version") or ""
            if ".debug_info." in name:
                continue
            for raw in (pkg.findtext("DownloadableArchives") or "").split(","):
                archive_name = raw.strip()
                if not archive_name:
                    continue
                module = archive_name.split("-", 1)[0]
                if module not in selected:
                    continue
                url = f"{base}{name}/{rel}{archive_name}"
                sha_file = download_verified(url + ".sha256", cache_dir / (archive_name + ".sha256"))
                expected_sha = sha_file.read_text(encoding="utf-8").strip().split()[0]
                archive = download_verified(url, cache_dir / archive_name, expected_sha)
                run_cmd(extractor, "x", archive, f"-o{output_dir}", "-y")
                found.add(module)
        if found != selected:
            raise SystemExit(f"Official Windows Qt SDK missing modules: {sorted(selected - found)}")
        candidates = list(output_dir.glob("**/bin/qmake.exe"))
        if len(candidates) != 1:
            raise SystemExit(f"Expected 1 qmake.exe in {output_dir}, found {len(candidates)}")
        prefix = candidates[0].parent.parent

    github_env = os.environ.get("GITHUB_ENV")
    if github_env:
        with Path(github_env).open("a", encoding="utf-8") as handle:
            handle.write(f"QT_ROOT_DIR={prefix}\nCMAKE_PREFIX_PATH={prefix}\n")
    github_path = os.environ.get("GITHUB_PATH")
    if github_path:
        with Path(github_path).open("a", encoding="utf-8") as handle:
            handle.write(f"{prefix / 'bin'}\n")
    return prefix


def verify_macos_bundle_paths(app_bundle: Path) -> None:
    """Verify no Mach-O inside the .app references external Qt SDK or Homebrew paths."""
    forbidden_prefixes = ("/Users/", "/opt/homebrew/", "/usr/local/opt/", "/home/")
    binaries = [app_bundle / "Contents" / "MacOS" / name for name in ("AstroControllerQt", "astro-mock")]
    for pattern in ("Contents/Frameworks/**/*.dylib", "Contents/PlugIns/**/*.dylib", "Contents/Resources/qml/**/*.dylib"):
        binaries.extend(p for p in app_bundle.glob(pattern) if p.is_file() and not p.is_symlink())
    for fw in (app_bundle / "Contents" / "Frameworks").glob("*.framework"):
        exe = fw / "Versions" / "A" / fw.stem
        if exe.is_file() and not exe.is_symlink():
            binaries.append(exe)

    offenders: list[str] = []
    for binary in binaries:
        proc = subprocess.run(
            ["otool", "-L", str(binary)],
            capture_output=True,
            text=True,
            check=True,
        )
        for line in proc.stdout.splitlines()[1:]:
            dep = line.strip().split(" ", 1)[0]
            if dep == str(binary):
                continue
            if dep.startswith(forbidden_prefixes):
                offenders.append(f"{binary.relative_to(app_bundle)} -> {dep}")
    if offenders:
        raise RuntimeError(
            "Bundled macOS app still references external paths:\n  " + "\n  ".join(offenders[:20])
        )
    print(f"AstroController: verified {len(binaries)} Mach-O binaries have zero external SDK paths.", flush=True)


def adhoc_sign_macos(app_bundle: Path) -> None:
    run_cmd("codesign", "--force", "--deep", "--sign", "-", app_bundle)
    run_cmd("codesign", "--verify", "--deep", "--strict", app_bundle)


def create_macos_dmg(stage_dir: Path, app_bundle: Path, dmg_path: Path) -> None:
    layout = stage_dir.parent / (stage_dir.name + "-dmg")
    if layout.exists():
        shutil.rmtree(layout)
    layout.mkdir(parents=True)
    shutil.copytree(app_bundle, layout / app_bundle.name, symlinks=True)
    (layout / "Applications").symlink_to("/Applications")
    dmg_path.parent.mkdir(parents=True, exist_ok=True)
    if dmg_path.exists():
        dmg_path.unlink()
    run_cmd(
        "hdiutil",
        "create",
        "-volname",
        "AstroController",
        "-srcfolder",
        layout,
        "-ov",
        "-format",
        "UDZO",
        dmg_path,
    )
    shutil.rmtree(layout, ignore_errors=True)


def deploy_linux_icu_libs(stage_dir: Path, qt_prefix: Path | None, icu_prefix: Path) -> None:
    lib_dst = stage_dir / "lib"
    lib_dst.mkdir(parents=True, exist_ok=True)
    search_dirs: list[Path] = []
    if (icu_prefix / "lib").is_dir():
        search_dirs.append(icu_prefix / "lib")
    if qt_prefix is not None and (qt_prefix / "lib").is_dir():
        search_dirs.append(qt_prefix / "lib")

    for name in ("icudata", "icuuc", "icui18n"):
        soname = f"lib{name}.so.73"
        if (lib_dst / soname).exists():
            continue
        copied = False
        for src_dir in search_dirs:
            candidate = src_dir / soname
            if candidate.exists():
                resolved = candidate.resolve()
                shutil.copy2(resolved, lib_dst / resolved.name)
                alias = lib_dst / soname
                if alias.name != resolved.name:
                    if alias.is_symlink() or alias.exists():
                        alias.unlink()
                    alias.symlink_to(resolved.name)
                copied = True
                break
        if not copied:
            print(f"AstroController: note: {soname} not found in search dirs (may not be needed).", flush=True)


def write_build_provenance(asset: Path, version: str) -> Path:
    commit = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=REPO_ROOT, text=True).strip()
    dirty = bool(
        subprocess.check_output(["git", "status", "--porcelain"], cwd=REPO_ROOT, text=True).strip()
    )
    payload = {
        "schema_version": 1,
        "product": "AstroController",
        "version": version,
        "commit": commit,
        "dirty": dirty,
        "system": platform.system(),
        "machine": platform.machine(),
        "asset": asset.name,
        "sha256": sha256_file(asset),
        "size_bytes": asset.stat().st_size,
    }
    proof = asset.with_suffix(asset.suffix + ".build.json")
    proof.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
    return proof


def package_platform(args: argparse.Namespace) -> Path:
    version, numeric = parse_version(args.version)
    build_dir = Path(args.build_dir).resolve()
    stage_dir = Path(args.stage_dir).resolve()
    output_dir = Path(args.output_dir).resolve()
    materials_dir = Path(args.materials_dir).resolve()

    if not (build_dir / "CMakeCache.txt").exists():
        raise SystemExit(f"Build directory is not configured: {build_dir}")

    if stage_dir.exists():
        shutil.rmtree(stage_dir)
    stage_dir.mkdir(parents=True, exist_ok=True)
    output_dir.mkdir(parents=True, exist_ok=True)

    qt_prefix = _find_qt_prefix(args.qt_prefix, build_dir)
    install_env = _build_env() or dict(os.environ)
    if qt_prefix is not None:
        qt_bin = qt_prefix / "bin"
        if qt_bin.is_dir():
            path_key = next((k for k in install_env if k.upper() == "PATH"), "PATH")
            cur = install_env.get(path_key, "")
            if str(qt_bin).lower() not in cur.lower():
                install_env[path_key] = f"{qt_bin}{os.pathsep}{cur}"

    run_cmd(
        "cmake",
        "--install",
        build_dir,
        "--config",
        args.configuration,
        "--prefix",
        stage_dir,
        env=install_env,
    )

    license_dir = stage_dir / "licenses"
    license_dir.mkdir(parents=True, exist_ok=True)
    if (REPO_ROOT / "LICENSE").is_file():
        shutil.copy2(REPO_ROOT / "LICENSE", license_dir / "LICENSE")

    if sys.platform == "darwin":
        app_bundle = stage_dir / "AstroControllerQt.app"
        if not app_bundle.is_dir():
            raise SystemExit(f"Expected macOS app bundle at {app_bundle}")
        verify_macos_bundle_paths(app_bundle)
        res_licenses = app_bundle / "Contents" / "Resources" / "licenses"
        res_licenses.mkdir(parents=True, exist_ok=True)
        if (REPO_ROOT / "LICENSE").is_file():
            shutil.copy2(REPO_ROOT / "LICENSE", res_licenses / "LICENSE")
        adhoc_sign_macos(app_bundle)
        arch_tag = "arm64" if platform.machine().lower() in ("arm64", "aarch64") else "x86_64"
        asset = output_dir / f"AstroController-v{version}-macOS-{arch_tag}.dmg"
        create_macos_dmg(stage_dir, app_bundle, asset)

    elif os.name == "nt":
        shutil.copy2(
            REPO_ROOT / "apps" / "AstroControllerQt" / "resources" / "app-icon.ico",
            stage_dir / "app-icon.ico",
        )
        # Ensure qt.conf inside bin/ points cleanly to ../plugins and ../qml so deployed
        # AstroControllerQt.exe finds bundled Qt runtime without any system PATH/SDK.
        qt_conf = stage_dir / "bin" / "qt.conf"
        if not qt_conf.exists():
            qt_conf.write_text(
                "[Paths]\nPrefix = ..\nPlugins = plugins\nQmlImports = qml\n",
                encoding="utf-8",
            )

        include_vc_redist = False
        if not args.skip_vc_redist:
            redist = download_verified(
                "https://aka.ms/vs/17/release/vc_redist.x64.exe",
                materials_dir / "vc_redist.x64.exe",
            )
            sig_cmd = (
                "$s=Get-AuthenticodeSignature -LiteralPath $env:ASTRO_REDIST; "
                "if($s.Status -ne 'Valid' -or $s.SignerCertificate.Subject -notmatch 'Microsoft Corporation'){exit 1}"
            )
            run_cmd(
                "powershell",
                "-NoProfile",
                "-Command",
                sig_cmd,
                env={**os.environ, "ASTRO_REDIST": str(redist)},
            )
            shutil.copy2(redist, stage_dir / "vc_redist.x64.exe")
            include_vc_redist = True

        iscc = shutil.which("iscc") or shutil.which("ISCC.exe")
        if not iscc:
            candidate = Path(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)")) / "Inno Setup 6" / "ISCC.exe"
            if candidate.is_file():
                iscc = str(candidate)

        if iscc and not args.portable_zip:
            iscc_args: list[str | Path] = [
                iscc,
                f"/DSourceDir={stage_dir}",
                f"/DOutputDir={output_dir}",
                f"/DReleaseVersion={version}",
                f"/DNumericVersion={numeric}",
            ]
            if include_vc_redist:
                iscc_args.append("/DIncludeVCRedist=1")
            iscc_args.append(REPO_ROOT / "configs" / "installers" / "windows.iss")
            run_cmd(*iscc_args)
            asset = output_dir / f"AstroController-v{version}-Windows-x64-Setup.exe"
            if not asset.is_file():
                raise SystemExit(f"Inno Setup did not produce expected installer: {asset}")
        else:
            if not args.portable_zip:
                raise SystemExit("Inno Setup compiler (ISCC.exe) not found on Windows.")
            archive_base = output_dir / f"AstroController-v{version}-Windows-x64-Portable"
            created = shutil.make_archive(
                str(archive_base),
                "zip",
                root_dir=stage_dir,
            )
            asset = Path(created)

    elif sys.platform == "linux":
        deploy_linux_icu_libs(stage_dir, qt_prefix, Path(args.icu_prefix).resolve())

        qt_conf = stage_dir / "bin" / "qt.conf"
        if not qt_conf.exists():
            qt_conf.write_text(
                "[Paths]\nPrefix = ..\nLibraries = lib\nPlugins = plugins\nQmlImports = qml\n",
                encoding="utf-8",
            )

        app_run = stage_dir / "AppRun"
        app_run.write_text(
            "#!/bin/sh\n"
            "set -eu\n"
            'APPDIR_ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)\n'
            'export LD_LIBRARY_PATH="$APPDIR_ROOT/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"\n'
            'export QT_PLUGIN_PATH="$APPDIR_ROOT/plugins"\n'
            'export QML_IMPORT_PATH="$APPDIR_ROOT/qml"\n'
            'exec "$APPDIR_ROOT/bin/AstroControllerQt" "$@"\n',
            encoding="utf-8",
        )
        app_run.chmod(0o755)

        desktop = stage_dir / "AstroControllerQt.desktop"
        desktop.write_text(
            "[Desktop Entry]\n"
            "Type=Application\n"
            "Name=AstroController\n"
            "Comment=Cross-Platform MIDI Control Surface Platform\n"
            "Exec=AstroControllerQt\n"
            "Icon=AstroControllerQt\n"
            "Categories=AudioVideo;Audio;Midi;\n"
            "Terminal=false\n",
            encoding="utf-8",
        )
        shutil.copy2(
            REPO_ROOT / "apps" / "AstroControllerQt" / "resources" / "app-icon.png",
            stage_dir / "AstroControllerQt.png",
        )

        appimagetool = download_verified(
            VENDORS["appimagetool"]["url"],
            materials_dir / "appimagetool",
            VENDORS["appimagetool"]["sha256"],
        )
        appimagetool.chmod(0o755)
        runtime = download_verified(
            VENDORS["appimage_runtime"]["url"],
            materials_dir / "appimage_runtime",
            VENDORS["appimage_runtime"]["sha256"],
        )
        runtime.chmod(0o755)

        asset = output_dir / f"AstroController-v{version}-Linux-x86_64.AppImage"
        if asset.exists():
            asset.unlink()
        run_cmd(
            appimagetool,
            "--appimage-extract-and-run",
            "--no-appstream",
            "--runtime-file",
            runtime,
            stage_dir,
            asset,
            env={**os.environ, "ARCH": "x86_64", "VERSION": version},
        )
        asset.chmod(0o755)

    else:
        raise SystemExit(f"Unsupported packaging platform: {sys.platform}")

    proof = write_build_provenance(asset, version)
    print(f"Packaged asset: {asset} ({asset.stat().st_size} bytes)", flush=True)
    print(f"Provenance    : {proof}", flush=True)
    return asset


def generate_checksums(args: argparse.Namespace) -> None:
    version, _ = parse_version(args.version)
    directory = Path(args.directory).resolve()
    expected_assets = [
        f"AstroController-v{version}-macOS-arm64.dmg",
        f"AstroController-v{version}-Windows-x64-Setup.exe",
        f"AstroController-v{version}-Linux-x86_64.AppImage",
    ]
    expected_commit = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=REPO_ROOT, text=True).strip()
    rows: list[str] = []
    for name in expected_assets:
        asset = directory / name
        if not asset.is_file():
            raise SystemExit(f"Missing expected release asset: {asset}")
        proof_path = asset.with_suffix(asset.suffix + ".build.json")
        if not proof_path.is_file():
            raise SystemExit(f"Missing provenance file: {proof_path}")
        proof = json.loads(proof_path.read_text(encoding="utf-8"))
        actual_sha = sha256_file(asset)
        if proof.get("asset") != name or proof.get("sha256") != actual_sha:
            raise SystemExit(f"Provenance hash mismatch for {name}")
        if proof.get("commit") != expected_commit:
            raise SystemExit(
                f"Provenance commit mismatch for {name}: expected {expected_commit}, got {proof.get('commit')}"
            )
        rows.append(f"{actual_sha}  {name}")

    out_file = directory / "SHA256SUMS.txt"
    out_file.write_text("\n".join(rows) + "\n", encoding="utf-8")
    print(f"Wrote {out_file} ({len(rows)} assets verified for {expected_commit}).", flush=True)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="AstroController 3-platform release packager")
    sub = parser.add_subparsers(dest="command", required=True)

    p_icu = sub.add_parser("icu", help="Build or reuse Linux ICU 73.2 runtime for Qt 6.12")
    p_icu.add_argument("--materials-dir", default=str(DEFAULT_MATERIALS_DIR))
    p_icu.add_argument("--icu-prefix", default=str(REPO_ROOT / "build" / "icu-install"))

    p_winqt = sub.add_parser("windows-sdk", help="Install verified official Windows Qt 6.12.0 SDK")
    p_winqt.add_argument("--output-dir", default=str(REPO_ROOT / "build" / "qt-sdk"))
    p_winqt.add_argument("--cache-dir", default=str(REPO_ROOT / "build" / "qt-downloads"))

    p_pkg = sub.add_parser("package", help="Install, deploy, and package native installer")
    p_pkg.add_argument("--version", default="0.1.0")
    p_pkg.add_argument("--build-dir", default=str(DEFAULT_BUILD_DIR))
    p_pkg.add_argument("--stage-dir", default=str(DEFAULT_STAGE_DIR))
    p_pkg.add_argument("--output-dir", default=str(DEFAULT_OUTPUT_DIR))
    p_pkg.add_argument("--materials-dir", default=str(DEFAULT_MATERIALS_DIR))
    p_pkg.add_argument("--icu-prefix", default=str(REPO_ROOT / "build" / "icu-install"))
    p_pkg.add_argument("--configuration", default="Release")
    p_pkg.add_argument("--qt-prefix", default=None)
    p_pkg.add_argument("--skip-vc-redist", action="store_true")
    p_pkg.add_argument("--portable-zip", action="store_true")

    p_chk = sub.add_parser("checksums", help="Verify all 3 platform installers and write SHA256SUMS.txt")
    p_chk.add_argument("--version", required=True)
    p_chk.add_argument("--directory", default=str(DEFAULT_OUTPUT_DIR))

    args = parser.parse_args(argv)
    if args.command == "icu":
        build_linux_icu(Path(args.materials_dir).resolve(), Path(args.icu_prefix).resolve())
    elif args.command == "windows-sdk":
        install_windows_qt(Path(args.output_dir).resolve(), Path(args.cache_dir).resolve())
    elif args.command == "package":
        package_platform(args)
    elif args.command == "checksums":
        generate_checksums(args)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
