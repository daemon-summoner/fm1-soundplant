# The Firmware Hub Submission Reference (SoundPlant)

Everything is built, attested, and validated for **SoundPlant** on The Firmware Hub (`https://thefirmwarehub.com/submit/`). The FM-1 is on the desk and a development build has been flashed to it and tested, but the package to list is **v1.0.1**, the next release. Lines marked **pending** stay open until v1.0.1 has been tested and measured on the FM-1.

## Live Release & Links

- **Release tag**: `v1.0.1` (next release: cut from `main`, built and attested via `zvenson/fm1-build@v1` by `.github/workflows/release.yml`)
- **Earlier release**: `v1.0.0` (built from commit `378fef1`) was built before `build.sh` turned the machine outliner off (an outlined helper returned into itself and the FM-1 crashed in `pat_loop` at start), so it is not the package to list or test
- **GitHub Releases**: https://github.com/daemon-summoner/fm1-soundplant/releases
- **Web Installer**: https://daemon-summoner.github.io/fm1-soundplant/install/
- **Web Emulator**: https://daemon-summoner.github.io/fm1-soundplant/emu/
- **Project Editor**: https://daemon-summoner.github.io/fm1-soundplant/project/
- **Manual / Cheat Sheet**: https://daemon-summoner.github.io/fm1-soundplant/manual/
- **Firmware Identity Prefix**: `FM-1_57` (found free on The Firmware Hub before `v1.0.0`; release ID `FM-1_57010001` for `v1.0.1`, `FM-1_57010000` was `v1.0.0`)
- **Hub Manifest**: `fmhub.json` + `docs/img/fmhub-card.png` (240×240 PNG, 27 KB; checked by The Firmware Hub validator at `https://thefirmwarehub.com/kb/#fmhub` before `v1.0.0`)

## Pre-Filled Submission Form Values

Submit at: https://thefirmwarehub.com/submit/

- **For which device?**: `M-VAVE FM-1`
- **Repository**: `https://github.com/daemon-summoner/fm1-soundplant`
- **Name of the firmware**: `SoundPlant`
- **Your name, as it should appear**: `daemon-summoner`
- **Your address (email)**: `contact@nexussyntegra.com`
- **Real-hardware test checkbox**: Check **after** flashing and testing the `v1.0.1` package on a physical FM-1 (pending)
- **How you tested it**: Record which firmware was on the FM-1 beforehand (e.g., stock V15), that you flashed `soundplant-1.0.1.fwsc` + resources, tested playback/saving, and successfully switched away to another firmware and back (see the record below).
- **Sounds rights checkbox**: Checked (matches `sounds` in `fmhub.json` and `LICENSING.md`)
- **Anything Sven should know**:

> Fork of LOOM-8 by Charles Vestal (built on fm1-base and felucca-bsp). Key differences: one unified Flora synth engine (53 presets across Analog/303, Wavetable, 2-op FM, 4-voice Chord, 6-material Modal, and Sample/Slice/Grain, plus Gen 2) plays every track's voices from a shared 16-voice pool, in place of the parent's twelve synth engines; 11 factory drum kits (the default and 10 rebuilt ones); Chord Studio split keyboard with hold-to-embellish and progression generator; a 24-key combo-stackable MIDI Glitch Lab with reverse and bake; a per-track generative suite (Seed, Turing, Euclid, Contour); Boutique 5-flavor A/B master bus; and an 8-Bard Band RPG Garden visualizer across 6 worlds.

## Listing Text (the same in `firmware.json`, `app/fm1.toml` and `fmhub.json`)

- **Tagline**: `a pocket groovebox`
- **What it is (`fmhub.json` `what`, at most 300 characters)**: 8-track pocket groovebox where one Flora synth engine plays every track from a shared voice pool (53 presets, 11 drum kits), with Chord Studio, 24-key MIDI Glitch Lab, per-track generative suite, Boutique master bus, 8-Bard Band RPG visualizer, Bluetooth & 10-ch USB audio, and custom samples.
- **Description (`firmware.json` `description`, at most 600 characters)**: SoundPlant turns the M-VAVE FM-1 into an 8-track pocket groovebox. One unified Flora synth engine plays every track from a shared 16-voice pool (53 presets, 11 drum kits), with Chord Studio split keyboard and progression generator, a per-track generative suite (Seed, Turing, Euclid, Contour), 24-key MIDI Glitch Lab, Boutique master bus, an 8-Bard Band RPG Garden visualizer across 6 worlds, and a 256-step sequencer with locks, weaves, scenes, and songs. Streams 10-channel USB audio and Bluetooth audio/MIDI, and loads custom samples and wavetables.

`tests/host/fmhub_test.py` checks the limits and that `firmware.json` and `app/fm1.toml` agree.

## Hardware Test Record (v1.0.1)

Fill these in on the FM-1 with the `v1.0.1` package, then copy them into the form:

- **Firmware on the FM-1 beforehand**: pending
- **Package flashed**: pending (`soundplant-1.0.1.fwsc` + `soundplant-1.0.1-res.bin`). A development build of the working tree (build D875B0FD, `fm1_install.py`) was flashed on 2026-12-06 and tested as below.
- **Boots, plays audio, saves and reloads a project**: development build, 2026-12-06: boots; Project 1 (saved by v1.0.0) and Project 2 load; a tempo edit to the open Project 3 autosaved and came back after loading Project 2 and then Project 3; a generated 4-scene song plays with the profiler running and the crash record empty. Audio itself was not listened to over USB: pending on the release package.
- **Switched away to another firmware (e.g. stock V15) and back**: pending
- **Voices and CPU load on the FM-1**: the voice pool is 16. The overload guard (`app/engine.c`, host-tested in `tests/scenarios/guard.xy`) limits new notes to a budget of 8 typical voices once the average load passes 85 % (a voice counts by its measured cost, so a light sound takes less of the budget than a rich one) and releases the newest held notes above the limit; if the average stays above 92 % for a second, or a block is missed while it is above 85 %, it steps to 6 and then 4 voices, a second apart at the least; once the average has been under 70 % for a second it gives two voices back, and two more each second after that. Measured on the FM-1 with `tools/fm1_drive.py` on 2026-12-06, before the staged guard and the Garden's CPU fit (a build that capped at 8 only): a generated techno song of mostly Flora voices at 144 bpm read 97 to 101 % mean load and 151 % worst block, with the guard holding 4 to 5 voices of the 8 allowed, 3 to 7 missed blocks in 30 to 45 s and the master chain at 15.2 %; the built-in Dark Rage song read 93.1 % mean and 118 % worst, then 94.4 % and 120 % on the build with the staged guard and the voice changes. With the cost-weighted limit (2026-12-07), the built-in Dark Rage song read 77.9 % and 77.5 % mean and 129 % worst block with no missed block and the guard never stepping below 8, in two 75 s runs, against 84.9 % and 84.6 % mean, 137 % worst and one missed block in the first of two runs on the same build with a plain voice count (the guard at 6); the Night Club song read the same either way (83.5 to 85.1 % against 84.9 to 85.9 % mean, 130 to 138 % worst). The master chain's own savings, on one fixed song: 19.1 % before 2026-12-06, 13.8 % after. On the build with the staged guard and the Garden's CPU fit (2026-12-06, build 58911497), a freshly grown techno song at 144 bpm read 88.6 % mean and 132 % worst block with no missed block in 170 s, the guard at its 4-voice floor and 1,047 voice steals (about 6 a second); Dark Rage without the unmute step read 94.4 % mean and 120 % worst with 6 missed blocks in 60 s, unchanged from before. The two techno readings are different generated songs, so the gain is the guard and the Garden's fit together, not either alone.

## Flash and RAM Headroom

From a development build of the working tree (the build's own report); read again from the `v1.0.1` release build before the tag.

- App slot: 597,948 B (`app_end = 0x97000` in `app/fm1.toml`; `app_slot()` in `base/tools/build.py`)
- Image: 594,360 B, so about 3,588 B of flash is free
- SRAM: 15,712 B free, of which 1,656 B is the kept spare (`pool_spare`); cache RAM 8,080 B of 8,192 B

## Steps Once the v1.0.1 Package Exists

1. **Test on real hardware**:
   - Open https://daemon-summoner.github.io/fm1-soundplant/install/ (or flash `soundplant-1.0.1.fwsc` + `soundplant-1.0.1-res.bin` from the `v1.0.1` GitHub Release).
   - Verify SoundPlant boots, plays audio, saves/reloads a project, and that leaving SoundPlant back to another firmware (e.g. stock M-VAVE V15) and returning works cleanly. Fill in the record above.
2. **Submit on The Firmware Hub**:
   - Fill out https://thefirmwarehub.com/submit/ using the values above (plus your hardware test note) and click **"Check and send"**.
3. **Confirm email & enable auto-updates**:
   - Open the confirmation email sent to `contact@nexussyntegra.com` and click the confirmation link (the Hub check starts only after clicking it).
   - Copy the short `"verify"` code shown in the email / status page (format: `hub-xxxxxxxx`) and add it to `fmhub.json`:
     ```json
     "verify": "hub-xxxxxxxx"
     ```
   - Run `python3 tests/host/fmhub_test.py` (already checks the `verify` format), commit, and push to `main`.

## Future Releases (Automatic Updates)

- Every push/PR to `main` is verified automatically by `.github/workflows/ci.yml` (`host-and-wasm`: full DSP, ASan, scenarios, layout sweeps, WASM, `fm1-base` platform tests; `hardware-build`: real `pi32v2-llvm` + `AC79_SDK` `.fwsc` build, stack/RAM/flash checks, `fmhub_test.py`, `ota_test`, `ldr_test`).
- Pushing any new version tag (e.g. `git tag -a v1.0.1 -m "SoundPlant 1.0.1" && git push origin v1.0.1`) runs `.github/workflows/release.yml`, which builds, runs the full test suite (`tests-block: true`), signs build provenance via `zvenson/fm1-build@v1`, publishes the GitHub Release, and triggers `.github/workflows/pages.yml` to update the web installer.
- Once the listing is live with `"verify"` in `fmhub.json`, The Firmware Hub polls GitHub Releases and updates SoundPlant's listing automatically on each new `v*` release.
