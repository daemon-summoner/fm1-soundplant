# The Firmware Hub Submission Reference (SoundPlant)

Everything is built, attested, and validated for **SoundPlant** on The Firmware Hub (`https://thefirmwarehub.com/submit/`). Submission is paused only until physical M-VAVE FM-1 hardware arrives to complete the required real-hardware install/round-trip test.

## Live Release & Links

- **Release tag**: `v1.0.0` (built from commit `378fef1`, attested via `zvenson/fm1-build@v1`)
- **GitHub Release**: https://github.com/daemon-summoner/fm1-soundplant/releases/tag/v1.0.0
- **Web Installer**: https://daemon-summoner.github.io/fm1-soundplant/install/
- **Web Emulator**: https://daemon-summoner.github.io/fm1-soundplant/emu/
- **Project Editor**: https://daemon-summoner.github.io/fm1-soundplant/project/
- **Manual / Cheat Sheet**: https://daemon-summoner.github.io/fm1-soundplant/manual/
- **Firmware Identity Prefix**: `FM-1_57` (confirmed free on The Firmware Hub; release ID `FM-1_57010000`)
- **Hub Manifest**: `fmhub.json` + `docs/img/fmhub-card.png` (240×240 PNG, 27 KB — verified `Fine.` by The Firmware Hub validator at `https://thefirmwarehub.com/kb/#fmhub`)

## Pre-Filled Submission Form Values

Submit at: https://thefirmwarehub.com/submit/

- **For which device?**: `M-VAVE FM-1`
- **Repository**: `https://github.com/daemon-summoner/fm1-soundplant`
- **Name of the firmware**: `SoundPlant`
- **Your name, as it should appear**: `daemon-summoner`
- **Your address (email)**: `contact@nexussyntegra.com`
- **Real-hardware test checkbox**: Check **after** flashing and testing `v1.0.0` on a physical FM-1
- **How you tested it**: Record which firmware was on the FM-1 beforehand (e.g., stock V15), that you flashed `soundplant-1.0.0.fwsc` + resources, tested playback/saving, and successfully switched away to another firmware and back.
- **Sounds rights checkbox**: Checked (matches `sounds` in `fmhub.json` and `LICENSING.md`)
- **Anything Sven should know**:

> Fork of LOOM-8 by Charles Vestal (built on fm1-base and felucca-bsp). Key differences: unified Flora synth engine (53 presets across Analog/303, Wavetable, 2-op FM, 4-voice Chord, 6-material Modal, and Sample/Slice/Grain + Gen 2 + Sub), 10 rebuilt drumline kits, Chord Studio split keyboard with hold-to-embellish and progression generator, 24-key combo-stackable MIDI Glitch Lab with reverse buffer and bake, Boutique 5-flavor A/B master bus, and Night Garden visualizer.

## Steps Once the FM-1 Arrives

1. **Test on real hardware**:
   - Open https://daemon-summoner.github.io/fm1-soundplant/install/ (or flash `soundplant-1.0.0.fwsc` + `soundplant-1.0.0-res.bin` from the `v1.0.0` GitHub Release).
   - Verify SoundPlant boots, plays audio, saves/reloads a project, and that leaving SoundPlant back to another firmware (e.g. stock M-VAVE V15) and returning works cleanly.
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
