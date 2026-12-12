# SoundPlant Multi-Site Release Pipeline

Every time a stable `vX.Y.Z` tag is pushed to `daemon-summoner/fm1-soundplant`, `.github/workflows/release.yml` builds, tests, attests (`zvenson/fm1-build@v1`), publishes the GitHub Release, and runs `publish-sites` via `tools/publish_release.py`.

## Complete FM-1 Firmware Ecosystem Map

| Resource | Best For | Devices | Automated Update Path | One-Time Setup / Signup |
| --- | --- | --- | --- | --- |
| **mutant.cloud** | Searching everything, JSON/RSS feeds, browser flash | FM-1, SMK-37, Trackers | **Instant CI OIDC push** (`POST https://mutant.cloud/api/publish`, zero secrets) in `release.yml` | Sign in once with GitHub at https://mutant.cloud/#/p/fm1-soundplant to claim & polish listing metadata |
| **The Firmware Hub** (`thefirmwarehub.com`) | Browser Web-MIDI installer | FM-1, SMK-37 Pro | **Auto-polls GitHub Releases** + `fmhub.json` + `firmware.json` (validated in CI `preflight`) | **Already listed** (`verify: hub-590bdb1d`) |
| **Firmware Hub Web Player** | Quick in-browser listening | FM-1 | **Auto-fed** by The Firmware Hub (`fmhub.json` `play` URL + catalog) | None (inherits Firmware Hub listing) |
| **FM-1 Emulator** (`joakimeriksson/fm1-emu`) | Trying firmware without hardware | FM-1 | **Auto-refreshes daily** (05:17 UTC) from The Firmware Hub catalog | **Already listed** (`web/firmwares.json`) |
| **FM-1 Hub iOS app** | Installing from iPhone with backups | FM-1 | **Auto-fed** by The Firmware Hub / `catalog.json` | None (inherits Hub catalog) |
| **fm1buddy** (+ **lilfm1buddy**) | Computer-free DIY touchscreen flasher | FM-1, SMK-37 | **Auto-fed** by `https://mutant.cloud/catalog.json` | None (updated instantly by our `mutant.cloud` OIDC push) |
| **M-Flasher** (`jvitkauskas/m-flasher`) | Cross-platform desktop flasher/backup | FM-1 | **Auto-fed** by `firmware.json` & The Firmware Hub | None (inherits `firmware.json` attached to releases) |
| **altstrument** (`philmillman/altstrument`) | Version history & ratings | FM-1 (+ SMK-37 notes) | **Automated PR** via `tools/publish_release.py altstrument-sync` when `CATALOG_PR_TOKEN` secret is set (else generates ready YAML artifact in release summary) | **Already listed** (`src/content/firmwares/m-vave-fm-1/soundplant.yaml`); add optional `CATALOG_PR_TOKEN` PAT (`public_repo`) for hands-free PRs |
| **RemoteFM1 / RemoteFM1FW** (`Quixotic7/RemoteFM1FW`) | iOS/macOS/Android AUv3 & `remotefm1.com` web player | FM-1 (`.rfm1`) | **Nightly auto-sync** (`author-rfm1-sync.yml`, 03:20 UTC) pulls `soundplant-X.Y.Z.rfm1` from every stable GitHub release | **One-time onboarding** issue/PR on `Quixotic7/RemoteFM1FW` (we already ship `.rfm1` in every release!) |
| **awesome-fm-1** (`cicloid/awesome-fm-1`) | Curated FM-1 reading list | FM-1 | Links to GitHub repo (no per-release updates needed) | **One-time PR** adding SoundPlant |
| **aroum/fm1-custom-fw** | Community FM-1 Resource Hub | FM-1 | Links to GitHub repo & `/releases/latest` | **One-time PR** adding SoundPlant |
| **FMDB** (`stanleygurvich.github.io/FMDB_FM1_FirmwareDatabase/`) | FM-1 Firmware Database (`feed.json`) | FM-1 | Feeds `mutant.cloud` collector & FMDB list | **One-time submission** |
| **2bbb/fm1-firmware-collection** | Automated submodule + CI build archive | FM-1 | **Auto-syncs daily** (03:17 UTC) from GitHub | **Already listed** |
| **FM1 Editor** (`fm1-editor.com/firmware/`) | DX7 patch editor + firmware directory | FM-1 | Directory **auto-tracks** GitHub releases (app itself is a patch editor, not a firmware installer) | **Already listed** on `/firmware/` |
| **SMK-37 Emulator** | Trying SMK-37 builds | SMK-37 Pro only | N/A — SoundPlant targets M-VAVE FM-1 hardware only | N/A |

## How Automatic Publishing Works

1. Tag and push a stable release (`git tag -a v2.2.0 -m "SoundPlant 2.2.0" && git push origin main v2.2.0`).
2. `prepare` creates a draft GitHub Release; `firmware` runs `zvenson/fm1-build@v1`, builds `.fwsc`, `-res.bin`, `-app.bin`, `.rfm1`, and `firmware.json`, runs `tests/run_tests.sh`, and signs SLSA provenance; `verify` verifies checksums & attestations and publishes the release.
3. `publish-sites` runs immediately after `verify` on stable `v*` tags:
   - `tools/publish_release.py preflight` checks manifest alignment and required release assets.
   - `tools/publish_release.py mutant-publish` exchanges a GitHub Actions OIDC token (`audience=mutant.cloud`) and POSTs to `https://mutant.cloud/api/publish`, updating `mutant.cloud`, `fm1buddy`, `lilfm1buddy`, and RSS/JSON feeds immediately.
   - `tools/publish_release.py altstrument-sync` generates the updated `soundplant.yaml` (uploaded as an artifact) and automatically opens a PR against `philmillman/altstrument` if repository secret `CATALOG_PR_TOKEN` is configured.
4. `Site` (`workflow_run`) automatically rebuilds and deploys https://daemon-summoner.github.io/fm1-soundplant/install/ with the newly published `.fwsc` and `-res.bin`.

## Local CLI Commands

```sh
# Check live listing & version status across all FM-1 sites
python3 tools/publish_release.py status --version 2.1.0

# Run manifest & asset preflight locally
python3 tools/publish_release.py preflight --version 2.1.0 --assets-dir app/build

# Generate ready-to-paste onboarding files for one-time signups / PRs
python3 tools/publish_release.py render-submissions --version 2.1.0 --out-dir app/build/submissions

# Preview an altstrument YAML update locally (or pass --open-pr with GH_TOKEN)
python3 tools/publish_release.py altstrument-sync --version 2.1.0 --notes "Release summary..." --sync-meta --write-out app/build/soundplant-altstrument.yaml
```

## Optional Secret for Hands-Free `altstrument` PRs

To let `release.yml` open the `philmillman/altstrument` PR automatically on every full release:

1. Create a fine-grained or classic GitHub PAT with `public_repo` permission on your account.
2. Add it as repository secret **`CATALOG_PR_TOKEN`** in **Settings → Secrets and variables → Actions**.
3. If unset, `publish-sites` still succeeds, uploads `build/soundplant-altstrument.yaml` as a workflow artifact, and prints the status in the GitHub Actions run summary.
