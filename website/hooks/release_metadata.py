"""MkDocs hook: inject live GitHub Release installer cards, tables, and build provenance."""

from __future__ import annotations

from datetime import datetime, timezone
from html import escape
import json
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]
RELEASES_JSON = ROOT / "website" / "assets" / "releases.json"
RELEASES_FALLBACK_URL = "https://github.com/NorthBoundWisdom/AstroController/releases"

MARKER_BADGE = "<!-- ASTRO_RELEASE_BADGE -->"
MARKER_CARDS = "<!-- ASTRO_RELEASE_CARDS -->"
MARKER_TABLE = "<!-- ASTRO_RELEASE_TABLE -->"
MARKER_PROVENANCE = "<!-- ASTRO_BUILD_PROVENANCE -->"


def _load_release() -> dict:
    if RELEASES_JSON.is_file():
        return json.loads(RELEASES_JSON.read_text(encoding="utf-8"))
    return {
        "repository": "NorthBoundWisdom/AstroController",
        "tag_name": None,
        "name": None,
        "published_at": None,
        "html_url": RELEASES_FALLBACK_URL,
        "assets": {},
    }


def _fmt_mb(size_bytes: int) -> str:
    return f"{size_bytes / (1024 * 1024):.1f} MB"


def _fmt_date(iso_str: str | None) -> str:
    if not iso_str:
        return "Latest"
    try:
        dt = datetime.fromisoformat(iso_str.replace("Z", "+00:00"))
        return dt.astimezone(timezone.utc).strftime("%Y-%m-%d")
    except ValueError:
        return iso_str


def render_release_badge(rel: dict) -> str:
    tag = rel.get("tag_name")
    url = rel.get("html_url") or RELEASES_FALLBACK_URL
    if not tag:
        return f'<a class="astro-pill" href="{escape(url)}">Browse Releases</a>'
    date_str = _fmt_date(rel.get("published_at"))
    return (
        f'<a class="astro-pill" href="{escape(url)}">'
        f'Latest release <strong>{escape(tag)}</strong> · {escape(date_str)}'
        f"</a>"
    )


def render_release_cards(rel: dict) -> str:
    tag = rel.get("tag_name")
    assets = rel.get("assets") or {}
    if not tag or not {"macos", "windows", "linux"}.issubset(assets.keys()):
        return (
            '<div class="astro-download-grid">'
            f'<a class="astro-dl-card" href="{escape(RELEASES_FALLBACK_URL)}">'
            '<span class="astro-dl-os">GitHub Releases</span>'
            '<span class="astro-dl-file">Download latest macOS, Windows &amp; Linux installers</span>'
            "</a></div>"
        )

    cards_spec = [
        ("macOS", "Apple Silicon (arm64) · .dmg", assets["macos"]),
        ("Windows", "64-bit Installer (x64) · Setup.exe", assets["windows"]),
        ("Linux", "x86_64 AppImage · Self-contained", assets["linux"]),
    ]
    parts = ['<div class="astro-download-grid">']
    for label, sub, info in cards_spec:
        parts.append(
            f'<a class="astro-dl-card" href="{escape(info["browser_download_url"])}">'
            f'<span class="astro-dl-os">{escape(label)} <small>{escape(tag)}</small></span>'
            f'<span class="astro-dl-sub">{escape(sub)}</span>'
            f'<span class="astro-dl-file">{escape(info["name"])} · {_fmt_mb(info["size"])}</span>'
            "</a>"
        )
    parts.append("</div>")

    checksum = assets.get("checksums")
    if checksum:
        parts.append(
            '<p class="astro-checksum-note">'
            f'Verify integrity with <a href="{escape(checksum["browser_download_url"])}">'
            f'<code>{escape(checksum["name"])}</code></a> · '
            f'<a href="{escape(rel["html_url"])}">Release notes ({escape(tag)})</a>'
            "</p>"
        )
    return "\n".join(parts)


def render_release_table(rel: dict) -> str:
    tag = rel.get("tag_name")
    assets = rel.get("assets") or {}
    if not tag or not {"macos", "windows", "linux"}.issubset(assets.keys()):
        return (
            "| Platform | Package |\n"
            "| --- | --- |\n"
            f"| All platforms | [Download from GitHub Releases]({RELEASES_FALLBACK_URL}) |\n"
        )

    rows = [
        "| Platform | Installer | Size |",
        "| --- | --- | --- |",
    ]
    for label, key in (
        ("macOS (Apple Silicon arm64)", "macos"),
        ("Windows (x64 Setup)", "windows"),
        ("Linux (x86_64 AppImage)", "linux"),
    ):
        info = assets[key]
        rows.append(
            f"| **{label}** | [`{info['name']}`]({info['browser_download_url']}) | {_fmt_mb(info['size'])} |"
        )
    if "checksums" in assets:
        chk = assets["checksums"]
        rows.append(f"| **SHA-256 Checksums** | [`{chk['name']}`]({chk['browser_download_url']}) | {chk['size']} B |")
    return "\n".join(rows) + "\n"


def render_build_provenance(rel: dict) -> str:
    sha = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    short_sha = sha[:7]
    built_at = os.environ.get("ASTRO_SITE_BUILT_AT")
    dt = (
        datetime.fromisoformat(built_at.replace("Z", "+00:00"))
        if built_at
        else datetime.now(timezone.utc)
    )
    stamp = dt.astimezone(timezone.utc).strftime("%Y-%m-%d %H:%M UTC")
    tag = rel.get("tag_name") or "dev"
    commit_url = f"https://github.com/NorthBoundWisdom/AstroController/commit/{sha}"
    return (
        '<aside class="astro-provenance">'
        f'<span>Release <strong>{escape(tag)}</strong></span> · '
        f'<span>Site built {escape(stamp)}</span> · '
        f'<a href="{escape(commit_url)}">commit {escape(short_sha)}</a>'
        "</aside>"
    )


def on_page_markdown(markdown: str, page, config, files) -> str:
    if (
        MARKER_BADGE not in markdown
        and MARKER_CARDS not in markdown
        and MARKER_TABLE not in markdown
        and MARKER_PROVENANCE not in markdown
    ):
        return markdown

    rel = _load_release()
    if MARKER_BADGE in markdown:
        markdown = markdown.replace(MARKER_BADGE, render_release_badge(rel))
    if MARKER_CARDS in markdown:
        markdown = markdown.replace(MARKER_CARDS, render_release_cards(rel))
    if MARKER_TABLE in markdown:
        markdown = markdown.replace(MARKER_TABLE, render_release_table(rel))
    if MARKER_PROVENANCE in markdown:
        markdown = markdown.replace(MARKER_PROVENANCE, render_build_provenance(rel))
    return markdown
