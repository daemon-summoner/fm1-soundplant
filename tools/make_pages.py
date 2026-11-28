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
  firmware/soundplant-VERSION-res.bin the resource region beside it (the 909 cymbals, the wavetables, the large type), which the installer
                                writes after it
  firmware/m-bootloader-X.Y.fwsc  m-bootloader (MIT, fm1-base's web/m-bootloader), offered after the firmware

  tools/make_pages.py app/build/soundplant-0.1.fwsc 0.1 OUT_DIR
  tools/make_pages.py --no-release OUT_DIR       before the first release: no firmware, and install/ says so

The package must be a release build (./build.sh --release X.Y): its identity, FM-1_10XXYYZZ, is what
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
# the app's look (app/pages.c THEMES[3], "prism"): its eight track inks, and the site's palette from it: dark is the FM-1's
# screen, near-black with the rainbow, light the same hues deepened on pale paper. Every page of the site wears it
# (dress()), whatever names its own stylesheet gives the colours, with a header to go between them.
TRACKS = [
    "#ff4081",
    "#ff911e",
    "#ffe628",
    "#3cff78",
    "#00e1ff",
    "#3c78ff",
    "#a05cff",
    "#eb40ff",
]
PALETTE = {
    "light": {
        "bg": "#f3f4fb",
        "card": "#ffffff",
        "now": "#e4e7f7",
        "rule": "#d2d6ee",
        "muted": "#545b86",
        "ink": "#0c0e24",
        "accent": "#6a2ee8",
        "on": "#ffffff",
        "teal": "#0a7a46",
        "bad": "#c4162a",
        "focus": "#2f5fd0",
        "wave": "#8a90b8",
    },
    "dark": {
        "bg": "#06070f",
        "card": "#0e1022",
        "now": "#1a1d3a",
        "rule": "#242850",
        "muted": "#8e96cd",
        "ink": "#eef1ff",
        "accent": "#00e1ff",
        "on": "#04050c",
        "teal": "#3cff78",
        "bad": "#ff5a5a",
        "focus": "#7aa8ff",
        "wave": "#5560a0",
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
:root { --panel-lit: #00e1ff; --panel-lit-ink: #04050c; --panel-lit-white: #b4f6ff; --panel-lit-black: #ec40ff;
        --panel-dim: #0f6a7a; --panel-dim-white: #cfeaf0; --panel-dim-black: #d9a0e6; }   /* (the FM-1's lights: fm1panel.js; as app/web/emu) */
:root { %s color-scheme: light; }
@media (prefers-color-scheme: dark) { :root:not([data-theme="light"]) { %s color-scheme: dark; } }
:root[data-theme="dark"] { %s color-scheme: dark; }
.lm-top { max-width: 64rem; margin: 0 auto 28px; display: flex; flex-wrap: wrap; align-items: center; gap: .3rem 1.4rem;
          padding: 14px 0 12px; border-bottom: 1px solid var(--rule); font: 600 1rem/1.4 "Barlow", "Helvetica Neue", Arial, sans-serif; }
.lm-top .lm-brand { display: inline-flex; align-items: center; gap: .55rem; color: var(--ink); text-decoration: none;
                    font: 700 1.35rem/1 "Barlow Semi Condensed", "Barlow", sans-serif; letter-spacing: .02em; }
.lm-top .lm-threads { display: inline-flex; gap: 3px; }
.lm-top .lm-threads i { width: 4px; height: 18px; border-radius: 2px; }
.lm-top nav { display: flex; flex-wrap: wrap; gap: .2rem 1.1rem; margin-left: auto; }
.lm-top nav a { color: var(--muted); text-decoration: none; padding: 2px 0; border-bottom: 2px solid transparent; }
.lm-top nav a:hover, .lm-top nav a:focus-visible { color: var(--ink); }
.lm-top nav a[aria-current="page"] { color: var(--ink); border-bottom-color: var(--accent); }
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
<title>SoundPlant</title>
<meta name="description" content="SoundPlant turns the M-VAVE FM-1 into a pocket groovebox, with eight tracks, a 64-step sequencer with tricks and locks, weave, throws, a conductor and a song.">
<link rel="preconnect" href="https://fonts.googleapis.com">
<link rel="preconnect" href="https://fonts.gstatic.com" crossorigin>
<link rel="stylesheet" href="https://fonts.googleapis.com/css2?family=Barlow:wght@400;600&family=Barlow+Semi+Condensed:wght@600;700&display=swap">
<style>
:root { --ground: #f4f3f1; --ink: #1c1c20; --muted: #66666e; --rule: #dcdbd8; --card: #ffffff; --accent: #c8306f; color-scheme: light; }
@media (prefers-color-scheme: dark) {
  :root:not([data-theme="light"]) { --ground: #000; --ink: #ebebee; --muted: #9a9aa2; --rule: #2e2e34; --card: #141418; --accent: #ff5caa; color-scheme: dark; }
}
:root[data-theme="dark"] { --ground: #000; --ink: #ebebee; --muted: #9a9aa2; --rule: #2e2e34; --card: #141418; --accent: #ff5caa; color-scheme: dark; }
body { background: var(--ground); color: var(--ink); margin: 0; padding-inline: 16px; padding-block: 48px 64px;
       font: 400 17px/1.6 "Barlow", "Helvetica Neue", Arial, sans-serif; }
main { max-width: 42rem; margin: 0 auto; }
h1 { font: 700 3rem/1 "Barlow Semi Condensed", "Barlow", sans-serif; margin: 0 0 .7rem; }
h2 { font: 700 1.4rem "Barlow Semi Condensed", "Barlow", sans-serif; margin: 2.2rem 0 .6rem; }
.threads { display: flex; gap: 6px; margin: 0 0 1.4rem; }
.threads span { flex: 1; height: 6px; border-radius: 3px; }
.lede { font-size: 1.15rem; margin: 0 0 1.6rem; max-width: 36rem; }
.video { aspect-ratio: 16 / 9; margin: 0 0 1.4rem; border-radius: 14px; overflow: hidden; border: 1px solid var(--rule); background: #000; }
.video iframe { width: 100%; height: 100%; border: 0; display: block; }
.shots { display: grid; grid-template-columns: repeat(auto-fit, minmax(150px, 1fr)); gap: 12px; margin: 0 0 1.8rem; }
.shots img { width: 100%; height: auto; border-radius: 14px; image-rendering: pixelated; border: 1px solid var(--rule); }
.status { border: 1px solid var(--rule); background: var(--card); border-radius: 14px; padding: 12px 16px; margin: 0 0 1.6rem; }
.ways { display: grid; gap: 12px; margin: 0 0 1rem; }
.ways a { display: block; text-decoration: none; color: var(--ink); background: var(--card); border: 1px solid var(--rule);
          border-radius: 14px; padding: 14px 18px; }
.ways a:hover, .ways a:focus-visible { border-color: var(--accent); outline: none; }
.ways strong { font: 600 1.25rem "Barlow Semi Condensed", "Barlow", sans-serif; color: var(--accent); display: block; }
.ways span { color: var(--muted); font-size: .95rem; }
ul.feat { padding-left: 1.2rem; }
ul.feat li { margin: 0 0 .5rem; }
p.small { color: var(--muted); font-size: .9rem; }
a { color: var(--accent); }
code { font-size: .9em; }
</style>
</head>
<body>
<main>
<h1>SoundPlant</h1>
<div class="threads" aria-hidden="true">__THREADS__</div>
<p class="lede">SoundPlant turns your M-VAVE FM-1 into a pocket groovebox. Fill eight tracks with synths, samples,
chopped-up breaks or drums, and sequence them over 64 steps, with tricks and parameter locks on any step. Then weave
two patterns together to get a third.</p>
<div class="video"><iframe src="https://www.youtube-nocookie.com/embed/d84QXnfulRE" title="SoundPlant video" loading="lazy"
  allow="accelerometer; autoplay; clipboard-write; encrypted-media; gyroscope; picture-in-picture" allowfullscreen referrerpolicy="strict-origin-when-cross-origin"></iframe></div>
<div class="shots">
  <img src="img/screen-beat-playing.png" width="240" height="240" alt="The Steps page on T1, the kit, playing: kick and snare in pink, the playhead lit">
  <img src="img/screen-arrange.png" width="240" height="240" alt="Arrange: every track's pattern in its own color, the scene number large at the right">
  <img src="img/screen-weave.png" width="240" height="240" alt="The Steps list with WEAVE WITH COPIED picked, its way set to rhythm">
</div>
__STATUS__
<nav class="ways" aria-label="Get SoundPlant">
  <a href="emu/"><strong>Try it in the browser</strong><span>Play it right here, with sound, and watch a night garden grow from your tracks. It runs the same code as the FM-1, so you don't need one.</span></a>
  <a href="manual/"><strong>Read the manual</strong><span>Start with the ten-minute quick start, then look up any page or gesture.</span></a>
  <a href="install/"><strong>Install</strong><span>Connect your FM-1 by USB and install from Chrome or Edge. There's nothing to install on your computer.</span></a>
  <a href="samples/"><strong>Samples</strong><span>Load up to 32 of your own samples onto the FM-1, and rename, reorder or swap them any time.</span></a>
  <a href="presets/"><strong>Presets</strong><span>Send preset packs to the FM-1's 64 user presets.</span></a>
  <a href="project/"><strong>Project</strong><span>Edit a backup of your projects on the computer: the tempo, the steps, the scenes and the song.</span></a>
  <a href="backup/"><strong>Backup</strong><span>Save your projects, presets and samples to a file, and load them back later.</span></a>
  <a href="export/"><strong>Export</strong><span>Make a WAV of a song or a scene from one of your projects, in your browser.</span></a>
__DOWNLOAD__
  <a href="__REPO__"><strong>Source</strong><span>On GitHub under GPL-3.0 (most files are MPL-2.0). Built on fm1-base and felucca-bsp, which grew out of Felucca by Leo Kuroshita (Hügelton Instruments).</span></a>
</nav>

<h2>What's in it</h2>
<ul class="feat">
  <li><b>Eight tracks</b>, each with eight patterns of up to 64 steps. Give a track one of nine synths: knit (an everyday subtractive voice with supersaw unison, oscillator sync, cross-modulation and an analog knob), rayon (FM, with an optional second pair of operators), jacquard (wavetables), bellows (an organ), tartan (Chordism's chords: four voices a key, morphing), lace (a resonator: bars, bells, bowls, glass and strings, struck, blown or bowed), cane and voile (physical models and voices from Mutable Instruments Braids) or acid (a TB-303 bass line, with accent and slide). Or play the sample bank with sample, chop up breaks with slice, spin it into clouds of grains with tulle, put eleven drums on the black keys with the kit, or play another synth over USB or Bluetooth with midi. Start from 169 factory presets, and save 64 of your own (or bring them in as preset packs).</li>
  <li>Add <b>tricks</b> to any step: pulse, hold, multiply, ramps, bends, jumps, skips and more. <b>Lock</b> any knob to its own value on any step.</li>
  <li><b>Weave</b> two patterns together. They can take turns bar by bar or step by step, or one can play its rhythm with the other's notes.</li>
  <li>Use the <b>players</b> to arpeggiate, to strum a recorded chord from a single key, or to hold notes.</li>
  <li>Use <b>the conductor</b> to lead your tracks through a key, a scale and a chord progression.</li>
  <li>Hold a key for a <b>throw</b>: a stutter, an echo, a build-up or another momentary effect, on the drums or the rest of the band. There are twelve for each, and you can record them as you play.</li>
  <li>Mix it with two <b>send effects</b> (the reverb's modes include the PlayStation's own reverbs), EQ and a compressor on the master. Then arrange it into a <b>song</b> of up to thirty-two <b>scenes</b>.</li>
  <li>The FM-1 can read its screen aloud with <a href="https://charlesvestal.github.io/fm1-reader/">FM-1 Screen Reader</a>.</li>
</ul>
<p class="small">To go back to the official firmware, use "Back to the stock firmware" in the installer, or
M-VAVE's own updater, M-UPGRADE, from <a href="https://www.m-vave.com/download">m-vave.com/download</a>. SoundPlant
owes a lot of its way of working to teenage engineering's OP-XY. M-VAVE, FM-1 and OP-XY are trademarks of their
owners; SoundPlant is not affiliated with any of them.</p>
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
    if not re.fullmatch(r"FM-1_10\d{6}", product):
        raise SystemExit(
            f"{pkg}: identity {product!r}: make a release build (./build.sh --release X.Y)"
        )
    if b"FELUCCA-LOADER-1" not in raw:
        raise SystemExit(f"{pkg}: no update loader in it")
    name = f"soundplant-{re.sub(r'[^A-Za-z0-9.-]', '-', version)}.fwsc"
    for d in ("install", "firmware"):
        (out / d).mkdir(parents=True)
    shutil.copy(pkg, out / "firmware" / name)
    # the resource region (the 909 cymbals, the wavetables, the large type: fm1.toml resources), checked, beside it: the installer writes it after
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
        "sounds (the kits' drums, the instruments, the sweep and the vinyl: 77 KB) are no longer built "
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
    (out / "samples" / "index.html").write_text(
        spage.replace("/*LIB*/", slib), encoding="utf-8"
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
            f.read_text(encoding="utf-8").replace('src="img/', 'src="../img/'),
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
