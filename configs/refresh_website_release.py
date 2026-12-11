#!/usr/bin/env python3
"""Refresh website/assets/releases.json from the latest official GitHub Release."""

from __future__ import annotations

import argparse
import json
import os
import re
from pathlib import Path
from urllib.error import HTTPError
from urllib.request import Request, urlopen

REPOSITORY = "NorthBoundWisdom/AstroController"
RELEASES_URL = f"https://github.com/{REPOSITORY}/releases"

PLATFORM_PATTERNS = {
    "macos": re.compile(r"AstroController-v[0-9][A-Za-z0-9._-]*-macOS-[A-Za-z0-9_]+\.dmg$"),
    "windows": re.compile(r"AstroController-v[0-9][A-Za-z0-9._-]*-Windows-x64-Setup\.exe$"),
    "linux": re.compile(r"AstroController-v[0-9][A-Za-z0-9._-]*-Linux-x86_64\.AppImage$"),
    "checksums": re.compile(r"SHA256SUMS\.txt$"),
}


def fetch_latest_release() -> dict | None:
    headers = {
        "Accept": "application/vnd.github+json",
        "User-Agent": "AstroController-website/1",
    }
    token = os.environ.get("GH_TOKEN") or os.environ.get("GITHUB_TOKEN")
    if token:
        headers["Authorization"] = f"Bearer {token}"
    req = Request(f"https://api.github.com/repos/{REPOSITORY}/releases/latest", headers=headers)
    try:
        with urlopen(req, timeout=30) as resp:
            return json.load(resp)
    except HTTPError as err:
        if err.code == 404:
            return None
        raise


def build_snapshot(release: dict | None) -> dict:
    fallback = {
        "repository": REPOSITORY,
        "tag_name": None,
        "name": None,
        "published_at": None,
        "html_url": RELEASES_URL,
        "assets": {},
    }
    if not release or release.get("draft") or release.get("prerelease"):
        return fallback

    tag_name = release.get("tag_name")
    html_url = release.get("html_url") or ""
    if not tag_name or not html_url.startswith(f"{RELEASES_URL}/tag/"):
        return fallback

    matched: dict[str, dict] = {}
    for asset in release.get("assets", []):
        name = asset.get("name", "")
        size = int(asset.get("size", 0))
        url = asset.get("browser_download_url", "")
        if size <= 0 or not url.startswith(f"{RELEASES_URL}/download/"):
            continue
        for key, pattern in PLATFORM_PATTERNS.items():
            if pattern.fullmatch(name):
                matched[key] = {
                    "name": name,
                    "size": size,
                    "browser_download_url": url,
                }
                break

    if not {"macos", "windows", "linux"}.issubset(matched.keys()):
        return fallback

    return {
        "repository": REPOSITORY,
        "tag_name": tag_name,
        "name": release.get("name") or f"AstroController {tag_name}",
        "published_at": release.get("published_at"),
        "html_url": html_url,
        "assets": matched,
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--output",
        type=Path,
        default=Path(__file__).resolve().parents[1] / "website" / "assets" / "releases.json",
    )
    parser.add_argument(
        "--allow-fallback",
        action="store_true",
        help="Keep existing releases.json if the GitHub API is unreachable.",
    )
    args = parser.parse_args(argv)
    args.output.parent.mkdir(parents=True, exist_ok=True)

    try:
        release = fetch_latest_release()
        data = build_snapshot(release)
    except Exception as exc:
        if args.allow_fallback and args.output.is_file():
            print(f"Warning: failed to query GitHub API ({exc}); keeping existing {args.output}")
            return 0
        raise

    args.output.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")
    print(f"Website release metadata updated: {data['tag_name'] or 'fallback'}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
