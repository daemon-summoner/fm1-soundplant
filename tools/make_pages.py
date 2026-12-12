#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Make the SoundPlant site for GitHub Pages (https://daemon-summoner.github.io/fm1-soundplant/):

  index.html                    what SoundPlant is, and the ways in: try, install, download, manual, source
  manual/index.html             docs/MANUAL.md as a page (tools/make_manual.py), its screenshots in img/
  img/                          screenshots (docs/img)
  emu/                          SoundPlant in the browser (app/build/emu, from ./build.sh --web)
  words/                        the screen reader's words files (app/web/words, from app/words.tsv)
  install/index.html            the web installer (fm1-base's web/installer.html, with fm1ports.js, fm1pkg.js, fm1ota.js and
                                the package's metadata inlined; Chrome or Edge, Web MIDI)
  backup/index.html             backup and restore in the browser (fm1-base's web/backup/index.html: the projects and
                                the user presets; the samples, app/web/backup/extras.js, in a section of the file; a card
                                that puts the demo songs into empty slots, app/web/backup/demos.js)
  samples/index.html            the user sample bank in the browser (app/web/samples/: add, replace, rename, reorder,
                                remove; fm1ports.js, soundplant_samples.js and soundplant_prep.js inlined)
  presets/index.html            preset packs into the 64 user presets, in the browser (app/web/presets/: presets.js and
                                convert.js inlined with fm1ports.js and soundplant_samples.js; the simulator's webtables
                                at /*TABLES*/)
  project/index.html            a backup's projects edited in the browser (app/web/project/: tempo, tracks, steps, scenes,
                                song; soundplant_project.js and soundplant_midi.js inlined)
  export/index.html             a project's song or a scene as a WAV, from a backup file or read from the FM-1, in the
                                browser (app/web/export/: the page, worker.js and render.js; extras.js written beside them
                                for the backup's samples; the emulator's app.wasm, fetched from ../emu/app.wasm; "Read from
                                the FM-1": export_lib() inlined)
  fonts/                        Barlow (fm1-base's web/fonts), which emu/ and backup/ load as ../fonts/fonts.css
  firmware/soundplant-VERSION.fwsc    the package the installer writes; also the download
  firmware/soundplant-VERSION-res.bin the resource region beside it, which the installer writes after it
  firmware/m-bootloader-X.Y.fwsc  m-bootloader (MIT, fm1-base's web/m-bootloader), offered after the firmware

  tools/make_pages.py app/build/soundplant-0.1.fwsc 0.1 OUT_DIR
  tools/make_pages.py --no-release OUT_DIR       before the first release: no firmware, and install/ says so

The package must be a release build (./build.sh --release X.Y): its identity, FM-1_57XXYYZZ, is what
the installer checks the download against and what the FM-1 reports after the install. Either way the emulator
(app/build/emu) must be built first. The site is built on GitHub, on every push (.github/workflows/pages.yml)."""

import hashlib
import html
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

SRC = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(SRC / "base" / "tools"))
import make_site as base_site  # noqa: E402  (fm1-base's: the installer, the backup page, the package format)
from make_site import product_of, strip_module  # noqa: E402

REPO = "https://github.com/daemon-summoner/fm1-soundplant"
# SoundPlant's Vivid Cyan (#20DCFF) -> Vibrant Electric Neon Purple (#BD5AFF) identity across the entire site.
TRACKS = [
    "#20dcff",
    "#3cb8ff",
    "#5c94ff",
    "#8277ff",
    "#a264ff",
    "#bd5aff",
    "#e052f5",
    "#28ffb2",
]
PALETTE = {
    "light": {
        "bg": "#f4f6fd",
        "card": "#ffffff",
        "now": "#e6ebfa",
        "rule": "#d3daf2",
        "muted": "#505a84",
        "ink": "#090c1d",
        "accent": "#008ab8",
        "on": "#ffffff",
        "teal": "#088557",
        "bad": "#c41634",
        "focus": "#8a32e8",
        "wave": "#7c89ba",
    },
    "dark": {
        "bg": "#060710",
        "card": "#0d1022",
        "now": "#181c38",
        "rule": "#242a52",
        "muted": "#8e9cd6",
        "ink": "#f0f6ff",
        "accent": "#20dcff",
        "on": "#04050c",
        "teal": "#28ffb2",
        "bad": "#ff4d6d",
        "focus": "#bd5aff",
        "wave": "#5a67a8",
    },
}


def tokens(p):
    """the palette under every name the site's pages use for it (the landing's, the manual's, the installer's, the
    backup's, the emulator's, the samples page's)"""
    names = {
        "bg": ("ground", "bg"),
        "card": ("card", "panel"),
        "now": ("now",),
        "rule": ("rule", "line"),
        "muted": ("muted", "dim"),
        "ink": ("ink", "fg"),
        "accent": ("accent",),
        "on": ("on-accent", "keytext"),
        "teal": ("teal",),
        "bad": ("bad", "red"),
        "focus": ("focus",),
        "wave": ("wave",),
    }
    out = [f"--{n}: {p[k]};" for k, ns in names.items() for n in ns]
    out.append(f"--key: {p['ink']};")
    return " ".join(out)


SITE_CSS = """<style>
:root { --sp-cyan: #20dcff; --sp-purple: #bd5aff; --sp-grad: linear-gradient(100deg, #20dcff 0%%, #6c8eff 50%%, #bd5aff 100%%);
        --panel-lit: #20dcff; --panel-lit-ink: #04050c; --panel-lit-white: #b8f6ff; --panel-lit-black: #bd5aff;
        --panel-dim: #11627c; --panel-dim-white: #cceaf4; --panel-dim-black: #9d68cc; }   /* SoundPlant cyan->purple hardware lights */
:root { %s color-scheme: light; }
@media (prefers-color-scheme: dark) { :root:not([data-theme="light"]) { %s color-scheme: dark; } }
:root[data-theme="dark"] { %s color-scheme: dark; }
.lm-top { max-width: 68rem; margin: 0 auto 28px; display: flex; flex-wrap: wrap; align-items: center; gap: .3rem 1.4rem;
          padding: 14px 0 12px; border-bottom: 1px solid var(--rule); font: 600 1rem/1.4 "Barlow", "Helvetica Neue", Arial, sans-serif; }
.lm-top .lm-brand { display: inline-flex; align-items: center; gap: .55rem; color: var(--ink); text-decoration: none;
                    font: 700 1.4rem/1 "Barlow Semi Condensed", "Barlow", sans-serif; letter-spacing: .02em; }
.lm-top .lm-threads { display: inline-flex; gap: 3px; }
.lm-top .lm-threads i { width: 4px; height: 18px; border-radius: 2px; }
.lm-top nav { display: flex; flex-wrap: wrap; gap: .2rem 1.1rem; margin-left: auto; }
.lm-top nav a { color: var(--muted); text-decoration: none; padding: 2px 0; border-bottom: 2px solid transparent; transition: color .12s, border-color .12s; }
.lm-top nav a:hover, .lm-top nav a:focus-visible { color: var(--ink); }
.lm-top nav a[aria-current="page"] { color: var(--ink); border-bottom-color: var(--sp-cyan); }
@media (max-width: 520px) { .lm-top nav { margin-left: 0; width: 100%%; } }
</style>""" % (
    tokens(PALETTE["light"]),
    tokens(PALETTE["dark"]),
    tokens(PALETTE["dark"]),
)

# (no Mirror: fm1.toml has mirror = false, the firmware does not mirror its screen)
SECTIONS = [
    ("emu/", "Try it"),
    ("manual/", "Manual"),
    ("install/", "Install"),
    ("samples/", "Samples"),
    ("presets/", "Presets"),
    ("project/", "Project"),
    ("backup/", "Backup"),
    ("export/", "Export"),
]


def dress(page, here):
    """a page of the site in the app's colours, with the site's header; here: its section ("" the front page)"""
    up = "../" if here else ""
    threads = "".join(f'<i style="background:{c}"></i>' for c in TRACKS)
    links = "".join(
        f'<a href="{up}{d}"'
        + (' aria-current="page"' if d == here else "")
        + f">{t}</a>"
        for d, t in SECTIONS
    )
    links += f'<a href="{REPO}">Source</a>'
    top = (
        f'<header class="lm-top"><a class="lm-brand" href="{up or "./"}"'
        + (' aria-current="page"' if not here else "")
        + f'><span class="lm-threads" aria-hidden="true">{threads}</span>SoundPlant</a>'
        f'<nav aria-label="SoundPlant">{links}</nav></header>'
    )
    if page.count("</head>") != 1 or not re.search(r"<body[^>]*>", page):
        raise SystemExit(f"dress: {here or 'index'}: no head or body")
    page = page.replace("</head>", SITE_CSS + "</head>")
    return re.sub(r"(<body[^>]*>)", lambda m: m.group(1) + top, page, count=1)


LANDING = """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>SoundPlant — Generative Pocket Groovebox for the M-VAVE FM-1</title>
<meta name="description" content="SoundPlant turns the M-VAVE FM-1 into an OP-XY-inspired generative pocket groovebox with the unified Flora synth, 4-mode generative suite, 8-slot history time machine, and Garden Perform Desk.">
<link rel="preconnect" href="https://fonts.googleapis.com">
<link rel="preconnect" href="https://fonts.gstatic.com" crossorigin>
<link rel="stylesheet" href="https://fonts.googleapis.com/css2?family=Barlow:wght@400;600;700&family=Barlow+Semi+Condensed:wght@600;700&display=swap">
<style>
:root { --sp-cyan: #20dcff; --sp-purple: #bd5aff; --sp-grad: linear-gradient(100deg, #20dcff 0%, #6c8eff 50%, #bd5aff 100%);
        --ground: #f4f6fd; --ink: #090c1d; --muted: #505a84; --rule: #d3daf2; --card: #ffffff; --accent: #008ab8; color-scheme: light; }
@media (prefers-color-scheme: dark) {
  :root:not([data-theme="light"]) { --ground: #060710; --ink: #f0f6ff; --muted: #8e9cd6; --rule: #242a52; --card: #0d1022; --accent: #20dcff; color-scheme: dark; }
}
:root[data-theme="dark"] { --ground: #060710; --ink: #f0f6ff; --muted: #8e9cd6; --rule: #242a52; --card: #0d1022; --accent: #20dcff; color-scheme: dark; }
* { box-sizing: border-box; }
body { background: var(--ground); color: var(--ink); margin: 0; padding-inline: 18px; padding-block: 0 72px;
       font: 400 16.5px/1.55 "Barlow", "Helvetica Neue", Arial, sans-serif; }
main { max-width: 68rem; margin: 0 auto; }
.hero { position: relative; display: grid; grid-template-columns: minmax(0, 1.2fr) minmax(260px, 340px); gap: 2rem; align-items: center;
        padding: 2rem 2.2rem; border-radius: 22px; background: var(--card); border: 1px solid var(--rule);
        box-shadow: 0 0 0 1px rgba(32, 220, 255, .12), 0 24px 64px rgba(0, 0, 0, .28); overflow: hidden; margin-bottom: 1.8rem; }
.hero::before { content: ""; position: absolute; inset: -40% -20% auto auto; width: 480px; height: 340px; pointer-events: none;
                background: radial-gradient(circle, rgba(32, 220, 255, .18), rgba(189, 90, 255, .14) 50%, transparent 72%); }
.eyebrow { display: inline-block; font: 700 .78rem/1 "Barlow Semi Condensed", sans-serif; letter-spacing: .12em; text-transform: uppercase;
           color: var(--sp-cyan); padding: .35rem .7rem; border-radius: 999px; border: 1px solid rgba(32, 220, 255, .35);
           background: rgba(32, 220, 255, .08); margin-bottom: .9rem; }
h1 { font: 700 clamp(2.6rem, 5vw, 3.8rem)/.96 "Barlow Semi Condensed", "Barlow", sans-serif; margin: 0 0 .65rem;
     background: var(--sp-grad); -webkit-background-clip: text; background-clip: text; color: transparent; }
.threads { display: flex; gap: 5px; margin: 0 0 1rem; max-width: 22rem; }
.threads span { flex: 1; height: 5px; border-radius: 3px; }
.lede { font-size: 1.08rem; margin: 0 0 1.4rem; color: var(--muted); max-width: 44ch; }
.lede b { color: var(--ink); }
.ctas { display: flex; flex-wrap: wrap; gap: .65rem; }
.cta { display: inline-flex; align-items: center; gap: .45rem; text-decoration: none; font: 700 1rem/1 "Barlow Semi Condensed", sans-serif;
       letter-spacing: .03em; padding: .8rem 1.35rem; border-radius: 999px; border: 1px solid var(--rule);
       color: var(--ink); background: var(--ground); transition: transform .12s, border-color .15s, box-shadow .15s; }
.cta:hover { transform: translateY(-1px); border-color: var(--sp-cyan); }
.cta.primary { background: var(--sp-grad); color: #05060e; border-color: transparent;
               box-shadow: 0 0 24px rgba(32, 220, 255, .38), 0 0 42px rgba(189, 90, 255, .24); }
.cta.primary:hover { box-shadow: 0 0 32px rgba(32, 220, 255, .58), 0 0 54px rgba(189, 90, 255, .38); }
.hero-demo { position: relative; text-align: center; }
.hero-demo img { width: 100%; max-width: 320px; height: auto; border-radius: 20px; display: block; margin: 0 auto;
                 box-shadow: 0 0 0 2px rgba(32, 220, 255, .45), 0 0 36px rgba(189, 90, 255, .28), 0 18px 44px rgba(0, 0, 0, .55); }
.hero-demo small { display: block; margin-top: .55rem; color: var(--muted); font-size: .84rem; }
.stats { display: grid; grid-template-columns: repeat(4, 1fr); gap: .75rem; margin: 0 0 2rem; }
.stat { padding: .85rem 1rem; border-radius: 14px; background: var(--card); border: 1px solid var(--rule); text-align: center; }
.stat b { display: block; font: 700 1.65rem/1 "Barlow Semi Condensed", sans-serif;
          background: var(--sp-grad); -webkit-background-clip: text; background-clip: text; color: transparent; }
.stat span { font-size: .86rem; color: var(--muted); }
h2 { font: 700 1.65rem/1.1 "Barlow Semi Condensed", "Barlow", sans-serif; margin: 2.2rem 0 .85rem; }
.grid2 { display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 1rem; margin: 0 0 1.8rem; }
.fcard { display: grid; grid-template-columns: 120px minmax(0, 1fr); gap: 1rem; align-items: center;
         padding: 1rem; border-radius: 16px; background: var(--card); border: 1px solid var(--rule);
         transition: border-color .15s, transform .12s; }
.fcard:hover { border-color: rgba(32, 220, 255, .55); transform: translateY(-1px); }
.fcard img { width: 120px; height: 120px; border-radius: 12px; image-rendering: pixelated; border: 1px solid var(--rule); display: block; }
.fcard h3 { font: 700 1.15rem/1.15 "Barlow Semi Condensed", sans-serif; margin: 0 0 .3rem; color: var(--ink); }
.fcard p { margin: 0; color: var(--muted); font-size: .92rem; line-height: 1.45; }
.fcard b { color: var(--ink); }
.status { border: 1px solid rgba(32, 220, 255, .35); background: var(--card); border-radius: 14px; padding: 12px 16px; margin: 0 0 1.4rem; }
.ways { display: grid; grid-template-columns: repeat(auto-fit, minmax(230px, 1fr)); gap: .8rem; margin: 0 0 1.6rem; }
.ways a { display: block; text-decoration: none; color: var(--ink); background: var(--card); border: 1px solid var(--rule);
          border-radius: 14px; padding: 14px 16px; transition: border-color .15s, transform .12s; }
.ways a:hover, .ways a:focus-visible { border-color: var(--sp-cyan); transform: translateY(-1px); outline: none; }
.ways strong { font: 700 1.15rem "Barlow Semi Condensed", "Barlow", sans-serif; color: var(--accent); display: block; margin-bottom: .2rem; }
.ways span { color: var(--muted); font-size: .9rem; line-height: 1.4; display: block; }
p.small { color: var(--muted); font-size: .88rem; margin-top: 1.4rem; }
a { color: var(--accent); }
code { font-size: .9em; }
@media (max-width: 820px) {
  .hero { grid-template-columns: 1fr; padding: 1.4rem; }
  .stats { grid-template-columns: repeat(2, 1fr); }
  .grid2 { grid-template-columns: 1fr; }
}
@media (max-width: 480px) {
  .fcard { grid-template-columns: 92px minmax(0, 1fr); gap: .8rem; }
  .fcard img { width: 92px; height: 92px; }
}
</style>
</head>
<body>
<main>
<section class="hero">
  <div>
    <span class="eyebrow">M-VAVE FM-1 Firmware</span>
    <h1>SoundPlant</h1>
    <div class="threads" aria-hidden="true">__THREADS__</div>
    <p class="lede">An <b>OP-XY-inspired generative pocket groovebox</b>. Every melodic track runs the unified <b>Flora</b> powerhouse synth, paired with a <b>4-mode Generative Suite</b>, <b>9-style Scene &amp; 4-Scene Song Generator</b>, <b>8-slot History Time Machine</b>, and a <b>Garden Perform Desk</b>.</p>
    <div class="ctas">
      <a class="cta primary" href="emu/">Try Live in Browser</a>
      <a class="cta" href="install/">Install on FM-1</a>
      <a class="cta" href="manual/">Read Manual</a>
    </div>
  </div>
  <div class="hero-demo">
    <img src="img/readme-demo.png" width="320" height="320" alt="Real SoundPlant firmware running live: Garden Perform Desk, Flora synths (Acid 303, Wavetable, FM 2-OP, Chord), Gen Contour & Timbre lane, and Arrange">
    <small>Real 44.1 kHz firmware — captured straight from the FM-1 engine</small>
  </div>
</section>

<div class="stats" aria-label="Highlights">
  <div class="stat"><b>6 Worlds</b><span>Unified Flora synth on every track</span></div>
  <div class="stat"><b>4 Modes</b><span>Seed, Turing, Euclid &amp; Contour Gen</span></div>
  <div class="stat"><b>9 Styles</b><span>1-press scene &amp; 4-scene Grow Song</span></div>
  <div class="stat"><b>8× Rewind</b><span>Live rolling generation time machine</span></div>
</div>

__STATUS__

<h2>Why SoundPlant</h2>
<div class="grid2">
  <article class="fcard">
    <img src="img/screen-flora-303.png" width="240" height="240" alt="Flora Acid 303 engine with diode resonance curve">
    <div>
      <h3>Flora Unified Synth + 6 Bespoke UIs</h3>
      <p>Analog/303, Wavetable, 2-OP FM, 4-voice Chord, 6-material Modal, and Sample/Slice/Grain on <b>every melodic track</b> — with Gen 2, 7 filter models, wavefolder, and 23 continuous LFO targets.</p>
    </div>
  </article>
  <article class="fcard">
    <img src="img/screen-garden.png" width="240" height="240" alt="Garden Perform Desk: eight pixel-art track bards fighting on Coral Coast at sunset above the four global macro knobs">
    <div>
      <h3>Garden Perform Desk &amp; Roguelike Incremental RPG</h3>
      <p>Every active track fields a dynamic pixel-art bard in a 6-stage roguelike incremental RPG with relics, Party REPEL waves, and mechanical slot-machine chest rolls — plus 4 live performance macros: <b>ENERGY</b>, <b>EVOLVE</b>, <b>CHORDS</b> conductor, and <b>BLOOM</b>.</p>
    </div>
  </article>
  <article class="fcard">
    <img src="img/screen-gen-contour.png" width="240" height="240" alt="Gen Contour live arch curve and gravity-snapped notes">
    <div>
      <h3>4-Mode Per-Track Generative Suite</h3>
      <p>Generate musical phrases live with <b>Seed</b>, <b>Turing</b> shift registers, rotating <b>Euclid</b> polygons, and chord-gravity <b>Contour</b> curves — then lock any track with <b>1-press Freeze</b>.</p>
    </div>
  </article>
  <article class="fcard">
    <img src="img/screen-garden-history.png" width="240" height="240" alt="Garden 8-slot History Time Machine rewound to H3/4">
    <div>
      <h3>8-Slot Rolling History Time Machine</h3>
      <p>Auto-captures every roll and every 4 bars of live evolution. Turn <b>PRESET</b> on Garden to rewind through your last 8 generations live, audition variations, and hit <b>FREEZE ALL</b>.</p>
    </div>
  </article>
  <article class="fcard">
    <img src="img/screen-gen-timbre.png" width="240" height="240" alt="Timbre Gen 16-step bipolar automation lane">
    <div>
      <h3>Timbre Gen + 9-Style Grow Song</h3>
      <p>Add 16-step generative cutoff, shaper, decay &amp; pan automation — or pick from <b>9 styles</b> and press <b>GROW SONG</b> for an instant 4-scene <b>Intro → Groove → Break → Peak</b> song.</p>
    </div>
  </article>
  <article class="fcard">
    <img src="img/screen-flora-wt.png" width="240" height="240" alt="Flora Wavetable frames drawn as overlapping curves with the scanned one lit">
    <div>
      <h3>1-Tap Personality Switching</h3>
      <p>Switch any track between 9 synth personalities via <code>SYNTH TYPE</code> without wiping FX, sends, LFO, or Gen. Load Serum/Vital wavetables and import Juno-106 or Prophet-5 banks.</p>
    </div>
  </article>
  <article class="fcard">
    <img src="img/screen-arrange.png" width="240" height="240" alt="Arrange screen with 3-char track synth badges">
    <div>
      <h3>256-Step Sequencer, Weave &amp; Throws</h3>
      <p>Step tricks, per-step parameter locks, dedicated MOD lanes, <b>Weave</b> pattern cross-pollination, 24 momentary <b>Throws</b>, 32 scenes, and full USB / Bluetooth / TRS MIDI.</p>
    </div>
  </article>
  <article class="fcard">
    <img src="img/screen-flora-chord.png" width="240" height="240" alt="Flora Chord voicing bars and illuminated 2-octave mini keyboard">
    <div>
      <h3>Laptop-Ready Studio Emulator</h3>
      <p>Run the real 44.1 kHz firmware in Chrome, Safari, Edge, or Firefox with <b>Big Screen / Studio Split</b> zoom, a <b>Quick-Hold Modifier Dock</b> for laptop button chords, and fullscreen WebGL Garden.</p>
    </div>
  </article>
</div>

<h2>Web Studio &amp; Tools</h2>
<nav class="ways" aria-label="Get SoundPlant">
  <a href="emu/"><strong>Live Emulator</strong><span>Play the real firmware in your browser with Studio Big Screen, Laptop Hold Dock, Preset Lab, and Night Garden.</span></a>
  <a href="install/"><strong>Web Installer</strong><span>Connect your FM-1 over USB in Chrome or Edge to flash SoundPlant — or restore stock firmware any time.</span></a>
  <a href="manual/"><strong>Manual</strong><span>Ten-minute quick start, Flora synth guide, Generative Suite, Garden Perform Desk, and every gesture.</span></a>
  <a href="samples/"><strong>Samples &amp; Wavetables</strong><span>Upload up to 32 custom samples and Serum/Vital wavetables to your FM-1, and make drum kits from them.</span></a>
  <a href="presets/"><strong>Presets &amp; Converters</strong><span>Send preset packs and convert Juno-106 / Prophet-5 banks straight into Flora.</span></a>
  <a href="project/"><strong>Project Editor</strong><span>Inspect and edit backed-up projects on desktop: tempo, steps, scenes, and song.</span></a>
  <a href="backup/"><strong>Backup &amp; Restore</strong><span>Save projects, presets, and samples to a file and restore them whenever you want.</span></a>
  <a href="export/"><strong>WAV Export</strong><span>Render a full song, a scene or its stems straight to WAV in your browser via WebAssembly.</span></a>
__DOWNLOAD__
  <a href="__REPO__"><strong>Source on GitHub</strong><span>GPL-3.0 as a whole (most files MPL-2.0). Built on fm1-base and felucca-bsp from Felucca by Leo Kuroshita.</span></a>
</nav>

<p class="small">To return to stock firmware, use "Back to the stock firmware" in the installer or M-UPGRADE from <a href="https://www.m-vave.com/download">m-vave.com/download</a>. SoundPlant's workflow is inspired by teenage engineering's OP-XY; M-VAVE, FM-1, and OP-XY are trademarks of their owners and SoundPlant is not affiliated with any of them. Also supports <a href="https://charlesvestal.github.io/fm1-reader/">FM-1 Screen Reader</a>.</p>
</main>
</body>
</html>
"""

STATUS = """<div class="status"><strong>Version __VERSION__.</strong> You install and remove it like any other fm1-base
firmware, and the installer can always put M-VAVE's own firmware back. Install at your own risk.</div>"""
DOWNLOAD = """  <a href="firmware/__PKG__"><strong>Download __PKG__</strong><span>For the command-line installer: <code>python3 base/tools/fm1_install.py __PKG__</code></span></a>"""
NOT_OUT = """<div class="status"><strong>Not released yet.</strong> The emulator, the manual, the samples, presets, project, backup and export pages
work now. The installer and the download come with the first release.</div>"""
NOT_YET = """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Install SoundPlant</title>
<style>
body { background: var(--ground); color: var(--ink); margin: 0; padding-inline: 16px; padding-block: 0 64px;
       font: 400 17px/1.6 "Barlow", "Helvetica Neue", Arial, sans-serif; }
main { max-width: 42rem; margin: 0 auto; }
h1 { font: 700 2.2rem/1.1 "Barlow Semi Condensed", "Barlow", sans-serif; margin: 0 0 .7rem; }
a { color: var(--accent); }
</style>
</head>
<body>
<main>
<h1>Install SoundPlant</h1>
<p>SoundPlant has no release yet, so there is nothing to install. The installer appears here with the first release.</p>
<p>Until then you can <a href="../emu/">play it in the browser</a>, which runs the same code as the FM-1, or read
<a href="../manual/">the manual</a>.</p>
</main>
</body>
</html>
"""


def export_lib(backup_page=None):
    """the export page's /*LIB*/ (its "Read from the FM-1"): one function, USB, holding fm1-base's web/fm1ports.js and
    app/web/samples/soundplant_samples.js (seekLink, notFound: SoundPlant found as the samples page finds it), the backup page's
    protocol (PB) and its Link, as the filled-in backup page has them (between its "backup protocol" markers: what
    fm1-base tests), its EXTRAS (app/web/backup/extras.js), then app/web/export/usb.js; -> { readFM1, PB }"""
    page = backup_page or backup_tools()["backup/index.html"]
    m = re.search(r"// --- backup protocol: begin[^\n]*\n(.*?)// --- backup protocol: end", page, re.S)
    k = re.findall(r"^// one MIDI in/out pair with a SysEx queue.*?^\}\n", page, re.S | re.M)
    if not m or len(k) != 1 or "const PB = " not in m.group(1):
        raise SystemExit("export_lib: base/web/backup/index.html: no backup protocol markers or no one Link class")
    samples = strip_module((SRC / "app" / "web" / "samples" / "soundplant_samples.js").read_text(encoding="utf-8"))
    return ("const USB = (() => {\n\"use strict\";\n" + base_site.ports_js() + "\n" + samples + "\n" + m.group(1) +
            "const EXTRAS = (() => {\n" + (SRC / "app" / "web" / "backup" / "extras.js").read_text(encoding="utf-8") +
            "})();\nconst QLink = (() => {\n" + k[0] + "return Link;\n})();\n" +
            (SRC / "app" / "web" / "export" / "usb.js").read_text(encoding="utf-8") +
            "return { readFM1, PB };\n})();")


def web_tables():
    """the presets page's tables (app/web/presets/convert.js T): the simulator's webtables (knit's defaults, a preset's
    layout, the converters' parameters and their lists' names), as JSON; the simulator built if it is not"""
    host = SRC / "app" / "build" / "host" / "soundplant_host"
    if not host.exists():
        subprocess.run(["sh", "build.sh", "--host"], cwd=SRC, check=True)
    with tempfile.TemporaryDirectory() as d:
        (Path(d) / "w.xy").write_text(f"wait 50\nwebtables {Path(d) / 't.json'}\n")
        subprocess.run([str(host), str(Path(d) / "w.xy"), d], check=True, capture_output=True,
                       env={**os.environ, "SOUNDPLANT_LOAD": "0"})
        return (Path(d) / "t.json").read_text().strip()


def install_pages(pkg, version, out, conf):
    """the package, its resource region and the installer, in out (firmware/, install/): the package's file name,
    its identity and its size in bytes"""
    raw = pkg.read_bytes()
    product = product_of(raw)
    if not re.fullmatch(r"FM-1_(?:10|57)\d{6}", product):
        raise SystemExit(
            f"{pkg}: identity {product!r}: make a release build (./build.sh --release X.Y)"
        )
    if b"FELUCCA-LOADER-1" not in raw:
        raise SystemExit(f"{pkg}: no update loader in it")
    name = f"soundplant-{re.sub(r'[^A-Za-z0-9.-]', '-', version)}.fwsc"
    for d in ("install", "firmware"):
        (out / d).mkdir(parents=True)
    shutil.copy(pkg, out / "firmware" / name)
    # the resource region (fm1.toml resources), checked, beside it: the installer writes it after
    res_src, res_name = (
        pkg.with_name(pkg.stem + "-res.bin"),
        Path(name).stem + "-res.bin",
    )
    if not res_src.exists():
        raise SystemExit(
            f"make_pages: no {res_src} (./build.sh --release writes it; gh release download it with the package)"
        )
    sys.path.insert(0, str(SRC / "base" / "tools"))
    from fm1_resources import ResError, payload_of

    try:
        payload_of(res_src.read_bytes())
    except ResError as e:
        raise SystemExit(f"make_pages: {res_src}: {e}")
    shutil.copy(res_src, out / "firmware" / res_name)
    # m-bootloader (MIT), which the installer offers after the firmware, with its licence (as fm1-base's sites)
    boot = (
        SRC
        / "base"
        / "web"
        / "m-bootloader"
        / f"fm1-uboot-{base_site.MBOOT_VERSION}.fwsc"
    )
    boot_name = f"m-bootloader-{base_site.MBOOT_VERSION}.fwsc"
    shutil.copy(boot, out / "firmware" / boot_name)
    shutil.copy(
        SRC / "base" / "web" / "m-bootloader" / "LICENSE",
        out / "firmware" / "m-bootloader-LICENSE.txt",
    )
    for lic in sorted(
        (SRC / "base" / "LICENSES").glob("*.txt")
    ):  # fm1-base's parts under other licences (the JieLi
        shutil.copy(
            lic, out / "firmware" / lic.name
        )  # SDK files, the Bluetooth stack's Apache / BSD parts)
    page = (SRC / "base" / "web" / "installer.html").read_text(encoding="utf-8")
    lib = "\n".join(
        strip_module(
            (SRC / "base" / "web" / f).read_text(encoding="utf-8")
        )  # (as fm1-base's make_site)
        for f in ("fm1ports.js", "fm1pkg.js", "fm1ota.js")
    )
    meta = json.dumps(
        {
            "version": version,
            "product": product,
            "pkg": "../firmware/" + name,
            "backup": True,  # (the site's backup page: the installer links it)
            "res": "../firmware/"
            + res_name,  # (the resource region: written after the firmware)
            "boot": {
                "pkg": "../firmware/" + boot_name,
                "version": base_site.MBOOT_VERSION,
                "sha256": hashlib.sha256(boot.read_bytes()).hexdigest(),
            },
        }
    )
    for mark in ("/*LIB*/", "/*META*/"):
        if page.count(mark) != 1:
            raise SystemExit(f"base/web/installer.html must contain {mark} once")
    credits = conf.get("credits", "").replace(
        "Built on fm1-base and felucca-bsp, from Felucca by Leo Kuroshita (Hügelton "
        "Instruments). ",
        "",
    )  # (the page says that part itself)
    for key, val in (
        ("RES", conf["resources_what"]),
        ("RES_JA", conf["resources_what_ja"]),  # (fm1.toml)
        ("NAME", "SoundPlant"),
        ("REPO", REPO),
        ("REPO_SHORT", REPO.replace("https://", "")),
        ("LICENSE", conf.get("licence", "MPL-2.0")),
        ("CREDITS", " " + credits if credits else ""),
    ):
        page = page.replace("{{" + key + "}}", val)
    # since 0.7 the breaks are a pack for the user bank: say so where the firmware is installed
    warn = '<p data-t="warn">'
    if page.count(warn) != 1:
        raise SystemExit(f"base/web/installer.html must contain {warn} once")
    page = page.replace(
        warn,
        '<p class="note"><b>SoundPlant\'s sounds now live in the sample bank.</b> From 0.8, its own '
        "sounds (the kits' drums, the instruments, the sweep, the vinyl and the bowl: 100 KB) are no longer built "
        "into the firmware, to make room for Bluetooth MIDI. The installer adds them to the sample bank "
        "after your samples, which keep their numbers; if your samples leave no room for them, it asks "
        'first. The four breaks (from 0.7) are on <a href="../samples/">the samples page</a>: "Add the '
        'breaks".</p>\n  ' + warn,
    )
    page = page.replace(
        "</style>",
        "  .note { border-left: 4px solid var(--accent); padding: 4px 0 4px 12px; }\n</style>",
        1,
    )
    # the installer's own steps for SoundPlant (base/web/installer.html APP): the factory set into the sample bank
    app_js = (
        "(() => {\n"
        + strip_module(
            (SRC / "app" / "web" / "samples" / "soundplant_samples.js").read_text(
                encoding="utf-8"
            )
        )
        + "\n"
        + (SRC / "app" / "web" / "install_app.js").read_text(encoding="utf-8")
        + "\nreturn { before, after };\n})()"
    )
    if page.count("/*APP*/") != 1:
        raise SystemExit("base/web/installer.html must contain /*APP*/ once")
    (out / "install" / "index.html").write_text(
        page.replace("/*LIB*/", lib)
        .replace("/*META*/", meta)
        .replace("/*APP*/", app_js),
        encoding="utf-8",
    )
    return name, product, len(raw)


def backup_extras():
    """the backup page's own script (its {{EXTRAS_JS}}): the sample bank section (app/web/backup/extras.js on the samples
    page's code) and the demo songs card (app/web/backup/demos.js on the project codec). The codec and the card go first,
    in a function of their own: the two libraries share names (crc32, u32, same ...), and a bare block would let a
    sloppy-mode function declaration in it overwrite the samples library's."""
    app = SRC / "app" / "web"
    return (
        "const EXTRAS = (() => {\n"
        "(() => {\n"
        + strip_module(
            (app / "project" / "soundplant_project.js").read_text(encoding="utf-8")
        )
        + "\n"
        + (app / "backup" / "demos.js").read_text(encoding="utf-8")
        + "})();\n"
        + strip_module(
            (app / "samples" / "soundplant_samples.js").read_text(encoding="utf-8")
        )
        + "\n"
        + (app / "backup" / "extras.js").read_text(encoding="utf-8")
        + "})();"
    )


def backup_tools(conf=None):
    """fm1-base's tool pages filled in for SoundPlant (base_site.tool_pages): the backup page with its sample section and
    its demo songs card (backup_extras)"""
    conf = conf or base_site.read_conf(SRC / "app" / "fm1.toml")
    note = (
        "\n  <li>The samples go in the file too. A restore sends them after SoundPlant has said yes on its screen, which "
        "takes about 20 seconds more. An older backup has no samples, so a restore from it leaves the samples as they "
        "are.</li>\n  <li>To make a WAV of a song or a scene from a backup, use <a href=\"../export/\">the export page</a>.</li>"
    )
    terminal = (
        "You can also do it from a terminal, in SoundPlant's repository: <code>python3 base/tools/fm1_backup.py</code> "
        "for the projects and presets (the same files: it leaves their samples alone), and "
        "<code>python3 tools/soundplant_samples.py backup</code> / <code>restore</code> for the samples (its restore "
        "takes this page's files too)."
    )
    return base_site.tool_pages(
        SRC / "app",
        conf,
        {
            "NAME": "SoundPlant",
            "EXTRAS_JS": backup_extras(),
            "EXTRA": note,
            "TERMINAL": terminal,
        },
    )


def main(pkg, version, out):
    """the site in out; pkg None: no release yet, a page in place of the installer and no download"""
    out = Path(out)
    conf = base_site.read_conf(SRC / "app" / "fm1.toml")
    if out.exists():
        shutil.rmtree(out)
    (out / "backup").mkdir(parents=True)
    if pkg is None:
        (out / "install").mkdir()
        (out / "install" / "index.html").write_text(NOT_YET, encoding="utf-8")
        status, download, made = NOT_OUT, "", "no release"
    else:
        name, product, size = install_pages(Path(pkg), version, out, conf)
        status = STATUS.replace("__VERSION__", html.escape(version))
        download = DOWNLOAD.replace("__PKG__", name)
        made = f"install/ ({product}), firmware/{name} ({size} B)"
    tools = backup_tools(conf)
    (out / "backup" / "index.html").write_text(
        tools["backup/index.html"], encoding="utf-8"
    )
    # the samples page, its bank code (app/web/samples/soundplant_samples.js, then soundplant_prep.js) inlined after
    # fm1-base's web/fm1ports.js (it finds the FM-1 as the installer and the backup page do)
    spage = (SRC / "app" / "web" / "samples" / "index.html").read_text(encoding="utf-8")
    if spage.count("/*LIB*/") != 1:
        raise SystemExit("app/web/samples/index.html must contain /*LIB*/ once")
    samples_lib = (
        base_site.ports_js()
        + "\n"
        + strip_module(
            (SRC / "app" / "web" / "samples" / "soundplant_samples.js").read_text(
                encoding="utf-8"
            )
        )
    )
    slib = (
        samples_lib
        + "\n"
        + strip_module(
            (SRC / "app" / "web" / "samples" / "soundplant_prep.js").read_text(
                encoding="utf-8"
            )
        )
    )
    (out / "samples").mkdir()
    kit_js = "\n".join(  # (the kit maker: presets.js's kit messages, kit.js)
        strip_module((SRC / "app" / "web" / f).read_text(encoding="utf-8"))
        for f in ("presets/presets.js", "samples/kit.js")
    )
    (out / "samples" / "index.html").write_text(
        spage.replace("/*LIB*/", slib + "\n" + kit_js), encoding="utf-8"
    )
    shutil.copy(
        SRC / "app" / "web" / "samples" / "kitdata.json",
        out / "samples" / "kitdata.json",
    )
    # the presets page (app/web/presets/): preset packs into U1 .. U64, through the samples page's Link
    ppage = (SRC / "app" / "web" / "presets" / "index.html").read_text(encoding="utf-8")
    if ppage.count("/*LIB*/") != 1:
        raise SystemExit("app/web/presets/index.html must contain /*LIB*/ once")
    (out / "presets").mkdir()
    (out / "presets" / "index.html").write_text(
        ppage.replace(
            "/*LIB*/",
            samples_lib
            + "\n"
            + strip_module(
                (SRC / "app" / "web" / "presets" / "presets.js").read_text(encoding="utf-8")
            )
            + "\n"
            + strip_module(
                (SRC / "app" / "web" / "presets" / "convert.js").read_text(encoding="utf-8")
            ),
        ).replace("/*TABLES*/", "const T = " + web_tables() + ";"),
        encoding="utf-8",
    )
    # the project editor, its codec (app/web/project/soundplant_project.js, then soundplant_midi.js) inlined
    proj_page = (SRC / "app" / "web" / "project" / "index.html").read_text(encoding="utf-8")
    if proj_page.count("/*LIB*/") != 1:
        raise SystemExit("app/web/project/index.html must contain /*LIB*/ once")
    proj_lib = "\n".join(
        strip_module((SRC / "app" / "web" / "project" / f).read_text(encoding="utf-8"))
        for f in ("soundplant_project.js", "soundplant_midi.js")
    )
    (out / "project").mkdir()
    (out / "project" / "index.html").write_text(
        proj_page.replace("/*LIB*/", proj_lib), encoding="utf-8"
    )
    # the break pack (out of the firmware since 0.7): the samples page's "Add the breaks" fetches these
    import gen_samples
    import sampleio

    # SoundPlant's own sounds (out of the firmware since 0.8): the installer and the samples page add them to the bank
    (out / "samples" / "factory.bin").write_bytes(
        sampleio.user_bank(gen_samples.factory_set())
    )
    (out / "samples" / "breaks").mkdir()
    for brk, f, _, _ in gen_samples.RECORDINGS:
        shutil.copy(
            gen_samples.SAMPLE_DIR / f, out / "samples" / "breaks" / f"{brk}.wav"
        )
    shutil.copytree(SRC / "docs" / "img", out / "img")
    threads = "".join(f'<span style="background:{c}"></span>' for c in TRACKS)
    (out / "index.html").write_text(
        LANDING.replace("__STATUS__", status)
        .replace("__DOWNLOAD__", download)
        .replace("__REPO__", REPO)
        .replace("__THREADS__", threads),
        encoding="utf-8",
    )
    (out / "manual").mkdir()
    subprocess.run(
        [
            sys.executable,
            str(SRC / "tools" / "make_manual.py"),
            str(SRC / "docs" / "MANUAL.md"),
            str(out / "manual" / "index.html"),
        ],
        check=True,
    )
    for f in (
        out / "manual" / "index.html",
    ):  # the manual's pictures are the site's img/
        f.write_text(
            f.read_text(encoding="utf-8")
            .replace('src="img/', 'src="../img/')
            .replace('href="img/', 'href="../img/'),
            encoding="utf-8",
        )
    emu = SRC / "app" / "build" / "emu"
    if not (emu / "app.wasm").exists():
        raise SystemExit(
            "no app/build/emu/app.wasm: run ./build.sh --web (needs Emscripten)"
        )
    shutil.copytree(emu, out / "emu")
    shutil.copytree(SRC / "base" / "web" / "fonts", out / "fonts")
    # the export page: its worker and render.js as they are, and extras.js, the backup page's EXTRAS as a module for the
    # module worker (worker.js imports it: its default export returns them)
    (out / "export").mkdir()
    for f in ("worker.js", "render.js"):
        shutil.copy(SRC / "app" / "web" / "export" / f, out / "export" / f)
    epage = (SRC / "app" / "web" / "export" / "index.html").read_text(encoding="utf-8")
    if epage.count("/*LIB*/") != 1:
        raise SystemExit("app/web/export/index.html must contain /*LIB*/ once")
    (out / "export" / "index.html").write_text(epage.replace("/*LIB*/", export_lib(tools["backup/index.html"])),
                                               encoding="utf-8")
    (out / "export" / "extras.js").write_text(
        "// SPDX-License-Identifier: MPL-2.0\n// written by tools/make_pages.py: app/web/samples/soundplant_samples.js and "
        "app/web/backup/extras.js, as the backup page has them\nexport default () => {\n" +
        strip_module((SRC / "app" / "web" / "samples" / "soundplant_samples.js").read_text(encoding="utf-8")) + "\n" +
        (SRC / "app" / "web" / "backup" / "extras.js").read_text(encoding="utf-8") + "};\n", encoding="utf-8")
    # the screen reader's words files (fm1-reader): every one ever made, for the devices that point at them
    shutil.copytree(SRC / "app" / "web" / "words", out / "words")
    for path, here in (
        ("index.html", ""),
        ("manual/index.html", "manual/"),
        ("install/index.html", "install/"),
        ("backup/index.html", "backup/"),
        ("samples/index.html", "samples/"),
        ("presets/index.html", "presets/"),
        ("project/index.html", "project/"),
        ("export/index.html", "export/"),
        ("emu/index.html", "emu/"),
    ):
        f = out / path
        f.write_text(dress(f.read_text(encoding="utf-8"), here), encoding="utf-8")
    (out / ".nojekyll").write_text("")
    print(
        f"site: {out}: index.html, manual/, backup/, samples/, presets/, project/, export/, emu/, words/, fonts/, {made}"
    )


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "--no-release":
        main(None, None, sys.argv[2])
    elif len(sys.argv) == 4:
        main(*sys.argv[1:4])
    else:
        sys.exit(__doc__)
