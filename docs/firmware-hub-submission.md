# The Firmware Hub Submission Reference (SoundPlant 2.0)

Everything is built, tested, and validated for **SoundPlant 2.0** (`v2.0.0`) on The Firmware Hub (`https://thefirmwarehub.com/submit/`).

## Live Release & Links

- **Release tag**: `v2.0.0` (built from `main`, attested via `zvenson/fm1-build@v1` by `.github/workflows/release.yml`)
- **GitHub Releases**: https://github.com/daemon-summoner/fm1-soundplant/releases
- **Web Installer**: https://daemon-summoner.github.io/fm1-soundplant/install/
- **Web Emulator**: https://daemon-summoner.github.io/fm1-soundplant/emu/
- **Project Editor**: https://daemon-summoner.github.io/fm1-soundplant/project/
- **Manual / Cheat Sheet**: https://daemon-summoner.github.io/fm1-soundplant/manual/
- **Firmware Identity Prefix**: `FM-1_57` (release ID `FM-1_57020000` for `v2.0.0`)
- **Hub Manifest**: `fmhub.json` + `docs/img/fmhub-card.png` (720×720 PNG, ~114 KB, verified with `"verify": "hub-590bdb1d"` and `tests/host/fmhub_test.py`)

## Pre-Filled Submission Form Values

Submit / update at: https://thefirmwarehub.com/submit/

- **For which device?**: `M-VAVE FM-1`
- **Repository**: `https://github.com/daemon-summoner/fm1-soundplant`
- **Name of the firmware**: `SoundPlant`
- **Your name, as it should appear**: `daemon-summoner`
- **Your address (email)**: `contact@nexussyntegra.com`
- **Real-hardware test checkbox**: Verified on physical M-VAVE FM-1 hardware (see Hardware Test Record below)
- **Sounds rights checkbox**: Checked (matches `sounds` in `fmhub.json` and `LICENSING.md`)
- **Anything Sven should know**:

> Major v2.0.0 release of SoundPlant — a powerhouse fork of LOOM-8 by Charles Vestal (built on fm1-base and felucca-bsp). Turns the M-VAVE FM-1 into both a 9-genre Algorithmic Beat Machine and a 6-stage Roguelike 8-Bard Band RPG, powered by one unified Flora super-synth (expanded to 216 studio presets across Analog/303, Wavetable, 2-op FM, 4-voice Chord, 6-material Modal, and Sample/Slice/Grain + Gen 2) and 25 built-in drum kits (SoundPlant + 24 studio/genre kits), all stored in `res.bin`. Key 2.0 features: 9 curated genre templates (House, DnB, LoFi, Trap, Synthwave, IDM, Atmo, Hyperpop, Chiptune) with Full Template or Groove-Only loading; live Beat Machine performance keys (tap to re-roll a track, hold to lock, instant Fill / Swap Sound / Break-Drop / Roll Beat); Gullfoss-style 4-band Boutique Master Bus with 3.5–4.0 kHz harshness silk dip and auto-engaged dynamic Polish; stage-by-stage Roguelike RPG run across 6 worlds with bosses, 1–3x slot-machine relic rolls, and infinite loop scaling; upgraded Night Club flagship demo; and 396 MHz / SRAM-hot DSP optimization.

## Listing Text (the same in `firmware.json`, `app/fm1.toml`, and `fmhub.json`)

- **Tagline**: `LOOM-8 fork • 9-genre beat machine & bard RPG`
- **What it is (`fmhub.json` `what`, <= 300 chars)**: LOOM-8 fork: 9-genre algorithmic beat machine, unified Flora super-synth (216 presets, 25 drum kits), and 6-stage roguelike 8-Bard RPG. Roll full templates or grooves, lock/fill/break live, sculpt with Chord Studio, 24-key Glitch Lab, Gullfoss-style master bus, 10-ch USB & BLE.
- **Description (`firmware.json` `description`, <= 600 chars)**: SoundPlant 2.0 is a powerhouse LOOM-8 fork turning the M-VAVE FM-1 into an 8-track algorithmic beat machine, unified Flora super-synth (216 presets, 25 drum kits), and 6-stage roguelike 8-Bard RPG. Load 9 genre templates (House, DnB, LoFi, Trap, Synthwave, IDM, Atmo, Hyperpop, Chiptune) full or groove-only, lock tracks, fire fills/breaks/sound-swaps live, and commit straight to a 256-step sequencer. Includes 4-mode Gen Suite, Chord Studio, 24-key Glitch Lab, Gullfoss-style 4-band Boutique master bus + Polish, 10-ch USB audio, BLE audio/MIDI, and custom samples/wavetables.

`tests/host/fmhub_test.py` checks every Hub character/image/prefix limit and ensures `firmware.json`, `app/fm1.toml`, and `fmhub.json` agree.

## Hardware Test Record (v2.0.0)

Tested on physical M-VAVE FM-1 hardware (`FM-1_57`, 396 MHz optional clock + SRAM-hot DSP optimization):

- **Upgraded `Demo: Night Club` (88 bars, 126 BPM, 6-track House arrangement + Scene 6/7/8 drum fills)**: `37.7%–40.5%` average CPU, `58%–62%` worst block, `0` overload guard trips, `0` missed audio blocks, `0` crashes.
- **House Beat Machine Template (5 active tracks + live 8-Bard RPG)**: `46.0%–47.1%` average CPU, `67%–69%` worst block, `0` guard trips, `0` missed blocks.
- **Synthwave Beat Machine Template (full Juno pads + arps + lead + bass + gated drums + live 8-Bard RPG)**: `60.8%–63.3%` average CPU, `81%–88%` worst block, `0` guard trips, `0` missed blocks.
- **Crash history**: `crashes: none saved` across all hardware soak runs.
- **Host test & simulator suite**: 11/11 C/Python unit suites (`synth_test`, `osc_test`, `half_test`, `fx_test`, `drumline_test`, `out_test`, `master_late_test`, `slew_test`, `gen_test`, `garden_test`, `res_test`) + 7/7 simulator scenarios (`garden.xy`, `gen.xy`, `beat.xy`, `bass.xy`, `kits.xy`, `guard.xy`, `migrate.xy`) + `fmhub_test.py` all green.

## Flash and RAM Headroom (`v2.0.0`)

From `./build.sh --release 2.0.0` (`FM-1_57020000`):

- **App slot**: `597,496 B / 597,948 B` (`452 B` free; `app_end = 0x97000`)
- **Resource region (`res.bin`)**: `123,804 B / 126,976 B` (`3,172 B` free — holds 909 cymbals, 36 KB wavetables, 216 Flora presets, 24 factory drum kits, and large/UI fonts)
- **SRAM**: `487,768 B / 490,240 B` (`2,472 B` free, of which `1,656 B` is kept spare via `pool_spare`)

## Automatic Hub Updates

- `fmhub.json` already carries `"verify": "hub-590bdb1d"`.
- Pushing tag `v2.0.0` runs `.github/workflows/release.yml`, which builds, runs the full test suite, signs provenance via `zvenson/fm1-build@v1`, publishes the GitHub Release, and updates the Web Installer via `.github/workflows/pages.yml`.
- The Firmware Hub polls GitHub Releases and picks up `v2.0.0`, the updated `fmhub-card.png`, and the refreshed `what` / `description` automatically.
