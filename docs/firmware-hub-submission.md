# The Firmware Hub Submission Reference (SoundPlant 2.1)

Everything is built, tested, and validated for **SoundPlant 2.1** (`v2.1.0`) on The Firmware Hub (`https://thefirmwarehub.com/submit/`).

## Live Release & Links

- **Release tag**: `v2.1.0` (built from `main`, attested via `zvenson/fm1-build@v1` by `.github/workflows/release.yml`)
- **GitHub Releases**: https://github.com/daemon-summoner/fm1-soundplant/releases
- **Web Installer**: https://daemon-summoner.github.io/fm1-soundplant/install/
- **Web Emulator**: https://daemon-summoner.github.io/fm1-soundplant/emu/
- **Project Editor**: https://daemon-summoner.github.io/fm1-soundplant/project/
- **Manual / Cheat Sheet**: https://daemon-summoner.github.io/fm1-soundplant/manual/
- **Firmware Identity Prefix**: `FM-1_57` (release ID `FM-1_57020100` for `v2.1.0`)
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

> Major v2.1.0 release of SoundPlant — a powerhouse fork of LOOM-8 by Charles Vestal (built on fm1-base and felucca-bsp, synced with all core non-SD LOOM-8 0.30+ MIDI/workflow upgrades). Turns the M-VAVE FM-1 into both a 9-genre Algorithmic Beat Machine and a 6-stage Roguelike 8-Bard Band RPG, powered by one unified Flora super-synth (216 studio presets, 25 built-in drum kits in `res.bin`). Key 2.1 highlights: 8-preset editable Auto-Silk Master Bus (Boutique, Analog Glue, Club Punch, Tape Warmth, LoFi Vinyl with signal-gated record dust, SP Grit, Dream Silk + live Tone/Drive/Width/Dust trims); MIDI sustain pedal (CC 64), CC 113–116 current-page knobs, Setup OTHER CHANNELS ignore, GM kit notes 36–46, latched REC + CLEAR STEP, SEL+PLAY instant panic choke, sample-knob empty-slot skip, per-sample quality/KB & web preset rename; expanded `0x9F000` app slot with ~35 KB free flash via whole-cold sequencer and DSP-control size optimization.

## Listing Text (the same in `firmware.json`, `app/fm1.toml`, and `fmhub.json`)

- **Tagline**: `All-in-one FM-1 super-synth, beat lab & bard RPG`
- **What it is (`fmhub.json` `what`, <= 300 chars)**: Ultimate FM-1 studio: playable super-synth (216 presets, arps, Chord Studio), 8-track beat lab where every track runs Flora (25 kits), 9-genre algorithmic beat machine, Glitch Lab, 6-stage RPG, 8-preset Auto-Silk/LoFi master & 10-ch USB/BLE. Jam, design, perform, produce. Proudly forked from LOOM-8.
- **Description (`firmware.json` `description`, <= 600 chars)**: SoundPlant 2.1 is the ultimate all-in-one FM-1 studio for sound designers, beatmakers, performers, and songwriters. Play a deep super-synth with arps, Chord Studio, and 4-mode generators, or run a full 8-track beat lab where every melodic track gets its own unified Flora synth (216 presets, 25 kits). Build beats from scratch, load 9-genre algorithmic templates (full or groove-only) with live lock/fill/swap/break keys, perform with 24-key Glitch Lab, 256-step sequencer, 8-preset Auto-Silk & LoFi Vinyl master, 10-ch USB/BLE, and a 6-stage Roguelike 8-Bard RPG. Proudly forked from LOOM-8.

`tests/host/fmhub_test.py` checks every Hub character/image/prefix limit and ensures `firmware.json`, `app/fm1.toml`, and `fmhub.json` agree.

## Hardware Test Record (v2.0.0)

Tested on physical M-VAVE FM-1 hardware (`FM-1_57`, 396 MHz optional clock + SRAM-hot DSP optimization):

- **Upgraded `Demo: Night Club` (88 bars, 126 BPM, 6-track House arrangement + Scene 6/7/8 drum fills)**: `37.7%–40.5%` average CPU, `58%–62%` worst block, `0` overload guard trips, `0` missed audio blocks, `0` crashes.
- **House Beat Machine Template (5 active tracks + live 8-Bard RPG)**: `46.0%–47.1%` average CPU, `67%–69%` worst block, `0` guard trips, `0` missed blocks.
- **Synthwave Beat Machine Template (full Juno pads + arps + lead + bass + gated drums + live 8-Bard RPG)**: `60.8%–63.3%` average CPU, `81%–88%` worst block, `0` guard trips, `0` missed blocks.
- **Crash history**: `crashes: none saved` across all hardware soak runs.
- **Host test & simulator suite**: 11/11 C/Python unit suites (`synth_test`, `osc_test`, `half_test`, `fx_test`, `drumline_test`, `out_test`, `master_late_test`, `slew_test`, `gen_test`, `garden_test`, `res_test`) + 7/7 simulator scenarios (`garden.xy`, `gen.xy`, `beat.xy`, `bass.xy`, `kits.xy`, `guard.xy`, `migrate.xy`) + `fmhub_test.py` all green.

## Flash and RAM Headroom (`v2.1.0`)

From `./build.sh --release 2.1.0` (`FM-1_57020100`):

- **App slot**: `595,440 B / 630,716 B` (`35,276 B` free; `app_end = 0x9F000`, whole-cold sequencer & DSP-control size pass)
- **Resource region (`res.bin`)**: `123,840 B / 126,976 B` (`3,136 B` free at `0xB3000` — holds 909 cymbals, 36 KB wavetables, 216 Flora presets, 24 factory drum kits, and large/UI fonts)
- **SRAM**: `488,136 B / 490,240 B` (`2,104 B` free, of which `1,656 B` is kept spare via `pool_spare`)

## Automatic Hub Updates

- `fmhub.json` already carries `"verify": "hub-590bdb1d"`.
- Pushing tag `v2.1.0` runs `.github/workflows/release.yml`, which builds, runs the full test suite, signs provenance via `zvenson/fm1-build@v1`, publishes the GitHub Release, and updates the Web Installer via `.github/workflows/pages.yml`.
- The Firmware Hub polls GitHub Releases and picks up `v2.1.0`, the updated `fmhub-card.png`, and the refreshed `what` / `description` automatically.
