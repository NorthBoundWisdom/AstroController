---
title: AstroController — Cross-Platform Hardware Control Surface Platform
hide:
  - navigation
  - toc
---

<div class="astro-hero" markdown>

<img class="astro-hero-icon" src="assets/icon.png" alt="AstroController icon">

# AstroController

<p class="astro-hero-lead">
  Turn real or simulated MIDI hardware consoles—motorized faders, rotary encoders, LED rings, and scribble strips—into a deterministic, safety-gated control surface for robotics, automation, and developer workflows.
</p>

<!-- ASTRO_RELEASE_BADGE -->

<div class="astro-cta-row">
  <a class="md-button md-button--primary" href="getting-started/quickstart/">Quick Start</a>
  <a class="md-button" href="getting-started/install/">Install &amp; Build</a>
  <a class="md-button" href="developer/cli-mcp/">CLI &amp; MCP Docs</a>
  <a class="md-button" href="https://github.com/NorthBoundWisdom/AstroController">GitHub</a>
</div>

</div>

## Download Prebuilt Installers

<!-- ASTRO_RELEASE_CARDS -->

## Authentic Console Panels

<figure class="astro-shot-card">
  <img src="assets/screenshots/xtouch-one.png" alt="Behringer X-Touch One console panel in AstroController Qt6">
  <figcaption><strong>Behringer X-Touch One</strong> — Auto-detects MCU (14-bit Pitch Bend) and native MIDI / MidiRel / CChg modes, with live MIDI monitor, inspector, and listen-only safety lock.</figcaption>
</figure>

<div class="astro-shot-grid">
  <figure class="astro-shot-card">
    <img src="assets/screenshots/faderport.png" alt="PreSonus FaderPort v2 panel">
    <figcaption><strong>PreSonus FaderPort v2</strong> — Native &amp; MCU, 8 RGB LEDs, capacitive touch gate, and local motor recall.</figcaption>
  </figure>
  <figure class="astro-shot-card">
    <img src="assets/screenshots/xtouch-compact.png" alt="Behringer X-Touch Compact panel">
    <figcaption><strong>Behringer X-Touch Compact</strong> — 9 motorized faders, Layer A/B tracking, and D32 touch/layer guards.</figcaption>
  </figure>
  <figure class="astro-shot-card">
    <img src="assets/screenshots/bcr2000.png" alt="Behringer BCR2000 panel">
    <figcaption><strong>Behringer BCR2000</strong> — 32 rotary encoders across 4 groups, Factory P1 map, and BCL preset parser.</figcaption>
  </figure>
</div>

## Built for Developers & Safety-Critical Integrators

<div class="astro-feature-grid">
  <div class="astro-feature-card">
    <h3>Safety by Default (INV-01–INV-12)</h3>
    <p>Hardware connections always start <code>listen-only</code> with motor recall disabled and zero unsolicited MIDI output. Remote clients can never inject physical input or move motors (contract 1.4 / D35).</p>
  </div>
  <div class="astro-feature-card">
    <h3>Native macOS · Windows · Linux</h3>
    <p>Single C++20 + Qt 6 Quick/QML monorepo using native CoreMIDI, WinMM (short + SysEx), and ALSA Sequencer—plus an in-process deterministic loopback transport.</p>
  </div>
  <div class="astro-feature-card">
    <h3>Headless CLI &amp; MCP 2025-11-25</h3>
    <p>Drive consoles from Python, agents, or shell scripts via <code>astro-surface</code> (MCP stdio), inspect &amp; record hardware via <code>astro-monitor</code>, and audit traces with <code>astro-review</code>.</p>
  </div>
  <div class="astro-feature-card">
    <h3>Strictly Isolated Hardware Adapters</h3>
    <p>Each console lives in its own isolated target under <code>src/Devices/</code>, enforced by automated boundary checks on every CI run across all three OSes.</p>
  </div>
</div>

## 30-Second Developer Teaser

```bash
# Discover attached hardware without opening or writing to any port
astro-monitor list --json
astro-monitor probe --device xtouch-one --json

# Launch an MCP 2025-11-25 stdio server in simulation mode
astro-surface --device xtouch-one --origin simulation --write
```

<!-- ASTRO_BUILD_PROVENANCE -->
