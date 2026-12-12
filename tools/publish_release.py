#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Multi-site FM-1 firmware release publisher, preflight verifier, and ecosystem status checker.

Automates distribution of SoundPlant full releases across the FM-1 ecosystem:
  - preflight: validate fmhub.json, app/fm1.toml, firmware.json, and release assets
  - mutant-publish: push release immediately to mutant.cloud via GitHub OIDC (also feeds fm1buddy)
  - altstrument-sync: update philmillman/altstrument soundplant.yaml (optionally opening a PR)
  - status: audit live version/listing status across every FM-1 firmware hub and catalog
  - render-submissions: generate ready-to-file onboarding packets for one-time catalog signups
"""

from __future__ import annotations

import argparse
import base64
import datetime as dt
import json
import os
import re
import sys
import tomllib
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path
from typing import Any, Callable, Mapping

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_REPO = "daemon-summoner/fm1-soundplant"
DEFAULT_MUTANT_HUB = "https://mutant.cloud"
DEFAULT_ALTSTRUMENT_REPO = "philmillman/altstrument"
DEFAULT_ALTSTRUMENT_PATH = "src/content/firmwares/m-vave-fm-1/soundplant.yaml"

STABLE_VER_RE = re.compile(r"^v?(\d{1,2}\.\d{1,2}(?:\.\d{1,2})?)$")
ANY_VER_RE = re.compile(r"^v?(\d{1,2}\.\d{1,2}(?:\.\d{1,2})?(?:-[A-Za-z0-9.]+)?)$")
YAML_SPECIAL_RE = re.compile(r"[:#\[\]{}&*!|>'\"%@`]|^\s|\s$|^- ")

HttpFn = Callable[[str, str, Mapping[str, str], bytes | None, float], tuple[int, bytes]]


class PublishError(RuntimeError):
    """Fail-loud error raised on invalid release inputs or upstream publishing failures."""


# Canonical map of FM-1 ecosystem sites and how each ingests SoundPlant releases.
ECOSYSTEM_SITES: tuple[dict[str, str], ...] = (
    {
        "id": "mutant-cloud",
        "name": "mutant.cloud",
        "url": "https://mutant.cloud/#/p/fm1-soundplant",
        "mode": "ci-oidc-push",
        "signup": "GitHub login at mutant.cloud (claim listing once to lock metadata)",
        "downstream": "fm1buddy, lilfm1buddy, RSS/JSON feeds, embedded FM-1 Emulator",
    },
    {
        "id": "the-firmware-hub",
        "name": "The Firmware Hub",
        "url": "https://thefirmwarehub.com/",
        "mode": "auto-poll-github",
        "signup": "Already listed (verify: hub-590bdb1d)",
        "downstream": "Firmware Hub Web Player, FM-1 Emulator, FM-1 Hub iOS, M-Flasher",
    },
    {
        "id": "altstrument",
        "name": "altstrument",
        "url": "https://altstrument.org/",
        "mode": "ci-pr",
        "signup": "Already listed; auto-PR on release when CATALOG_PR_TOKEN is set",
        "downstream": "Version history, ratings, discovery directory",
    },
    {
        "id": "fm1-emu",
        "name": "FM-1 Emulator",
        "url": "https://joakimeriksson.github.io/fm1-emu/",
        "mode": "downstream-hub",
        "signup": "Already listed; auto-refreshes daily (05:17 UTC) from The Firmware Hub",
        "downstream": "In-browser WebAssembly FM-1 emulator",
    },
    {
        "id": "remotefm1fw",
        "name": "RemoteFM1 / RemoteFM1FW",
        "url": "https://github.com/Quixotic7/RemoteFM1FW",
        "mode": "auto-sync-after-onboarding",
        "signup": "One-time onboarding issue/PR; nightly author-rfm1-sync pulls .rfm1 automatically",
        "downstream": "RemoteFM1 iOS/macOS AUv3, remotefm1.com web player",
    },
    {
        "id": "awesome-fm-1",
        "name": "awesome-fm-1",
        "url": "https://github.com/cicloid/awesome-fm-1",
        "mode": "one-time-pr",
        "signup": "One-time PR adding repo link (no per-release updates needed)",
        "downstream": "Curated FM-1 reading list",
    },
    {
        "id": "aroum-custom-fw",
        "name": "aroum/fm1-custom-fw",
        "url": "https://github.com/aroum/fm1-custom-fw",
        "mode": "one-time-pr",
        "signup": "One-time PR adding SoundPlant to FM-1 Resource Hub directory",
        "downstream": "Community FM-1 resource hub",
    },
    {
        "id": "fmdb",
        "name": "FMDB (FM-1 Firmware Database)",
        "url": "https://stanleygurvich.github.io/FMDB_FM1_FirmwareDatabase/",
        "mode": "one-time-submit",
        "signup": "One-time submission to FMDB (also polled by mutant.cloud)",
        "downstream": "FMDB feed.json",
    },
    {
        "id": "fm1-firmware-collection",
        "name": "2bbb/fm1-firmware-collection",
        "url": "https://github.com/2bbb/fm1-firmware-collection",
        "mode": "auto-poll-github",
        "signup": "Already listed; auto-syncs daily (03:17 UTC) from GitHub",
        "downstream": "Community submodule & CI archive",
    },
    {
        "id": "fm1-editor-dir",
        "name": "FM1 Editor Firmware Directory",
        "url": "https://fm1-editor.com/firmware/",
        "mode": "auto-poll-github",
        "signup": "Already listed (FM1 Editor app itself is a DX7 patch editor)",
        "downstream": "FM1 Editor firmware list",
    },
)


def default_http(
    method: str,
    url: str,
    headers: Mapping[str, str],
    body: bytes | None = None,
    timeout: float = 20.0,
) -> tuple[int, bytes]:
    hdrs = {"User-Agent": "soundplant-release-pipeline", **dict(headers)}
    req = urllib.request.Request(url, data=body, method=method, headers=hdrs)
    try:
        with urllib.request.urlopen(req, timeout=timeout) as resp:
            return int(resp.status), resp.read()
    except urllib.error.HTTPError as exc:
        return int(exc.code), exc.read()
    except urllib.error.URLError as exc:
        raise PublishError(f"HTTP {method} {url} failed: {exc.reason}") from exc


def parse_stable_version(raw: str) -> tuple[str, str]:
    """Validate and normalize a stable release version or tag -> ('vX.Y.Z', 'X.Y.Z')."""
    text = raw.strip()
    m = STABLE_VER_RE.match(text)
    if not m:
        if ANY_VER_RE.match(text):
            raise PublishError(
                f"prerelease '{text}' is not a full release; external hubs only accept stable vX.Y.Z tags"
            )
        raise PublishError(f"invalid release version/tag '{text}' (expected X.Y or X.Y.Z)")
    ver = m.group(1)
    return f"v{ver}", ver


def load_repo_metadata(root: Path) -> tuple[dict[str, Any], dict[str, Any], dict[str, Any]]:
    """Load fmhub.json, app/fm1.toml, and firmware.json from the repository root."""
    try:
        fmhub = json.loads((root / "fmhub.json").read_text(encoding="utf-8"))
        fm1_toml = tomllib.loads((root / "app" / "fm1.toml").read_text(encoding="utf-8"))
        fw_json = json.loads((root / "firmware.json").read_text(encoding="utf-8"))
    except (OSError, ValueError) as exc:
        raise PublishError(f"failed to load repository release manifests: {exc}") from exc
    return fmhub, fm1_toml, fw_json


def preflight_release(root: Path, version: str, assets_dir: Path | None = None) -> list[str]:
    """Verify release manifests and optional built assets before publishing to external hubs.

    Returns a list of error strings (empty list means ready to publish).
    """
    errors: list[str] = []
    try:
        _, ver = parse_stable_version(version)
    except PublishError as exc:
        return [str(exc)]

    try:
        fmhub, fm1_toml, fw_json = load_repo_metadata(root)
    except PublishError as exc:
        return [str(exc)]

    # Verify cross-manifest alignment (Hub + RemoteFM1 + M-Flasher + mutant.cloud).
    what = fmhub.get("what", "")
    if not isinstance(what, str) or not what.strip() or len(what) > 300:
        errors.append(f"fmhub.json 'what' must be 1..300 chars (got {len(str(what))})")
    verify = fmhub.get("verify", "")
    if not isinstance(verify, str) or not re.match(r"^hub-[0-9a-f]{4,}$", verify):
        errors.append("fmhub.json 'verify' must match hub-<hex> ownership token")
    desc = fw_json.get("description", "")
    if not isinstance(desc, str) or not desc.strip() or len(desc) > 600:
        errors.append(f"firmware.json 'description' must be 1..600 chars (got {len(str(desc))})")
    if fm1_toml.get("description") != desc:
        errors.append("firmware.json 'description' disagrees with app/fm1.toml (re-run ./build.sh)")
    if fm1_toml.get("tagline") != fw_json.get("tagline"):
        errors.append("firmware.json 'tagline' disagrees with app/fm1.toml (re-run ./build.sh)")
    if fm1_toml.get("author") != fmhub.get("author") or fm1_toml.get("author") != fw_json.get("author"):
        errors.append("author mismatch across app/fm1.toml, fmhub.json, and firmware.json")
    for key in ("image",):
        rel = fmhub.get(key)
        if not isinstance(rel, str) or not (root / rel).is_file():
            errors.append(f"fmhub.json '{key}' file missing: {rel}")
    shot = fw_json.get("screenshot")
    if not isinstance(shot, str) or not (root / shot).is_file():
        errors.append(f"firmware.json 'screenshot' file missing: {shot}")

    if assets_dir is not None:
        if not assets_dir.is_dir():
            errors.append(f"assets directory does not exist: {assets_dir}")
        else:
            fw_id = str(fw_json.get("id") or fm1_toml.get("name") or "soundplant")
            required = (
                f"{fw_id}-{ver}.fwsc",
                f"{fw_id}-{ver}-res.bin",
                f"{fw_id}-{ver}.rfm1",
                "firmware.json",
            )
            for fname in required:
                fpath = assets_dir / fname
                if not fpath.is_file():
                    errors.append(f"missing required release asset: {fname}")
                elif fpath.stat().st_size == 0:
                    errors.append(f"release asset is empty: {fname}")
    return errors


def publish_mutant_cloud(
    tag: str,
    *,
    hub: str = DEFAULT_MUTANT_HUB,
    env: Mapping[str, str] | None = None,
    http_fn: HttpFn = default_http,
    dry_run: bool = False,
    name: str = "",
    devices: str = "",
) -> dict[str, Any]:
    """Publish a release tag to mutant.cloud via GitHub Actions OIDC (POST /api/publish)."""
    norm_tag, _ = parse_stable_version(tag)
    hub_base = hub.rstrip("/")
    endpoint = f"{hub_base}/api/publish"
    payload: dict[str, Any] = {"tag": norm_tag}
    listing: dict[str, Any] = {}
    if name.strip():
        listing["name"] = name.strip()
    if devices.strip():
        listing["devices"] = [d.strip() for d in devices.split(",") if d.strip()]
    if listing:
        payload["listing"] = listing

    if dry_run:
        return {"ok": True, "dry_run": True, "endpoint": endpoint, "payload": payload}

    environ = os.environ if env is None else env
    oidc_url = environ.get("ACTIONS_ID_TOKEN_REQUEST_URL", "").strip()
    oidc_req_token = environ.get("ACTIONS_ID_TOKEN_REQUEST_TOKEN", "").strip()
    gh_token = environ.get("GITHUB_TOKEN", "").strip()
    if not oidc_url or not oidc_req_token:
        raise PublishError(
            "mutant.cloud publish requires GitHub Actions OIDC "
            "(ACTIONS_ID_TOKEN_REQUEST_URL/TOKEN with 'permissions: id-token: write')"
        )
    if not gh_token:
        raise PublishError("mutant.cloud publish requires GITHUB_TOKEN for release inspection")

    sep = "&" if "?" in oidc_url else "?"
    token_url = f"{oidc_url}{sep}audience=mutant.cloud"
    status, raw = http_fn(
        "GET",
        token_url,
        {"Authorization": f"bearer {oidc_req_token}", "Accept": "application/json"},
        None,
        15.0,
    )
    if status >= 300:
        raise PublishError(f"GitHub OIDC token request failed (HTTP {status}): {raw.decode('utf-8', 'replace')}")
    try:
        jwt = json.loads(raw.decode("utf-8")).get("value", "")
    except ValueError as exc:
        raise PublishError(f"invalid OIDC token response: {exc}") from exc
    if not jwt:
        raise PublishError("GitHub OIDC response contained no 'value' JWT")

    body_bytes = json.dumps(payload).encode("utf-8")
    p_status, p_raw = http_fn(
        "POST",
        endpoint,
        {
            "Authorization": f"Bearer {jwt}",
            "X-GitHub-Token": gh_token,
            "Content-Type": "application/json",
            "Accept": "application/json",
            "User-Agent": "soundplant-release-pipeline",
        },
        body_bytes,
        30.0,
    )
    text = p_raw.decode("utf-8", "replace")
    parsed: Any = None
    if text.strip():
        try:
            parsed = json.loads(text)
        except ValueError:
            parsed = None
    if p_status >= 300:
        err_msg = (parsed.get("error") if isinstance(parsed, dict) else None) or text.strip()[:240]
        raise PublishError(f"mutant.cloud publish failed (HTTP {p_status}): {err_msg}")
    if not isinstance(parsed, dict) or not parsed.get("ok"):
        raise PublishError(f"mutant.cloud publish returned unexpected response: {parsed if parsed is not None else text[:240]}")
    return parsed


def _yaml_scalar(value: str) -> str:
    clean = " ".join(value.split())
    if not clean:
        return '""'
    if YAML_SPECIAL_RE.search(clean):
        escaped = clean.replace("\\", "\\\\").replace('"', '\\"')
        return f'"{escaped}"'
    return clean


def _replace_yaml_block_scalar(yaml_text: str, key: str, value: str) -> str:
    """Replace a top-level YAML scalar or folded/literal block for `key:` while preserving neighbors."""
    lines = yaml_text.splitlines(keepends=True)
    out: list[str] = []
    i = 0
    replaced = False
    prefix = f"{key}:"
    while i < len(lines):
        line = lines[i]
        if not replaced and line.startswith(prefix):
            out.append(f"{key}: >-\n  {' '.join(value.split())}\n")
            i += 1
            while i < len(lines) and (lines[i].startswith("  ") or lines[i].strip() == ""):
                if lines[i].strip() == "" and i + 1 < len(lines) and not lines[i + 1].startswith("  "):
                    break
                i += 1
            replaced = True
            continue
        out.append(line)
        i += 1
    return "".join(out)


def update_altstrument_yaml(
    yaml_text: str,
    *,
    version: str,
    date_str: str,
    notes: str,
    repo: str = DEFAULT_REPO,
    summary: str | None = None,
    description: str | None = None,
) -> tuple[str, bool]:
    """Idempotently prepend a new release to altstrument's soundplant.yaml `versions:` list.

    Returns (updated_yaml_text, changed_bool).
    """
    tag, ver = parse_stable_version(version)
    if not re.match(r"^\d{4}-\d{2}-\d{2}$", date_str):
        raise PublishError(f"invalid release date '{date_str}' (expected YYYY-MM-DD)")
    if not notes.strip():
        raise PublishError("altstrument release notes must be non-empty")

    # Detect duplicate version already recorded in versions[].
    dup_re = re.compile(rf"^\s*-\s+version:\s*['\"]?{re.escape(ver)}['\"]?\s*$", re.MULTILINE)
    if dup_re.search(yaml_text):
        return yaml_text, False

    m = re.search(r"^versions:\s*$", yaml_text, re.MULTILINE)
    if not m:
        raise PublishError("altstrument YAML has no top-level 'versions:' section")

    entry = (
        f"- version: {ver}\n"
        f"  date: {date_str}\n"
        f"  url: https://github.com/{repo}/releases/tag/{tag}\n"
        f"  notes: {_yaml_scalar(notes)}\n"
    )
    insert_at = m.end()
    if insert_at < len(yaml_text) and yaml_text[insert_at] == "\n":
        insert_at += 1
    updated = yaml_text[:insert_at] + entry + yaml_text[insert_at:]

    if summary:
        updated = _replace_yaml_block_scalar(updated, "summary", summary)
    if description:
        updated = _replace_yaml_block_scalar(updated, "description", description)
    return updated, True


def _gh_api_json(
    method: str,
    path: str,
    token: str,
    *,
    body: dict[str, Any] | None = None,
    http_fn: HttpFn = default_http,
) -> tuple[int, Any]:
    url = path if path.startswith("https://") else f"https://api.github.com{path}"
    headers = {
        "Accept": "application/vnd.github+json",
        "User-Agent": "soundplant-release-pipeline",
        "X-GitHub-Api-Version": "2022-11-28",
    }
    if token:
        headers["Authorization"] = f"Bearer {token}"
    raw_body = json.dumps(body).encode("utf-8") if body is not None else None
    if raw_body is not None:
        headers["Content-Type"] = "application/json"
    status, resp = http_fn(method, url, headers, raw_body, 20.0)
    text = resp.decode("utf-8", "replace")
    parsed = json.loads(text) if text.strip() else {}
    return status, parsed


def fetch_altstrument_yaml(
    *,
    upstream: str = DEFAULT_ALTSTRUMENT_REPO,
    file_path: str = DEFAULT_ALTSTRUMENT_PATH,
    token: str = "",
    http_fn: HttpFn = default_http,
) -> tuple[str, str]:
    """Fetch (yaml_text, blob_sha) for SoundPlant's entry in philmillman/altstrument."""
    status, data = _gh_api_json("GET", f"/repos/{upstream}/contents/{file_path}", token, http_fn=http_fn)
    if status != 200 or not isinstance(data, dict) or "content" not in data:
        raise PublishError(f"failed to fetch {upstream}/{file_path} (HTTP {status})")
    text = base64.b64decode(data["content"]).decode("utf-8")
    return text, str(data["sha"])


def open_altstrument_pr(
    updated_yaml: str,
    *,
    version: str,
    token: str,
    upstream: str = DEFAULT_ALTSTRUMENT_REPO,
    file_path: str = DEFAULT_ALTSTRUMENT_PATH,
    http_fn: HttpFn = default_http,
) -> dict[str, Any]:
    """Open (or skip if already open) a PR updating SoundPlant's version in philmillman/altstrument."""
    tag, ver = parse_stable_version(version)
    if not token.strip():
        raise PublishError("opening an altstrument PR requires a GitHub token with public_repo scope")

    # 1. Resolve authenticated user login for the fork.
    st, user = _gh_api_json("GET", "/user", token, http_fn=http_fn)
    if st != 200 or not user.get("login"):
        raise PublishError(f"failed to resolve GitHub user for PR token (HTTP {st})")
    login = user["login"]
    branch = f"soundplant-{tag}"
    head_ref = f"{login}:{branch}"

    # 2. Idempotency: check if an open PR from this branch already exists.
    st, prs = _gh_api_json(
        "GET",
        f"/repos/{upstream}/pulls?state=open&head={urllib.parse.quote(head_ref, safe=':')}",
        token,
        http_fn=http_fn,
    )
    if st == 200 and isinstance(prs, list) and prs:
        return {"status": "exists", "pr_url": prs[0].get("html_url", ""), "number": prs[0].get("number")}

    # 3. Get upstream main SHA & current file SHA.
    st, ref_data = _gh_api_json("GET", f"/repos/{upstream}/git/ref/heads/main", token, http_fn=http_fn)
    if st != 200 or not ref_data.get("object", {}).get("sha"):
        raise PublishError(f"failed to read {upstream} main SHA (HTTP {st})")
    base_sha = ref_data["object"]["sha"]

    # 4. Ensure fork exists (POST /forks is idempotent on GitHub).
    fork_repo = f"{login}/{upstream.split('/', 1)[1]}"
    st, _ = _gh_api_json("GET", f"/repos/{fork_repo}", token, http_fn=http_fn)
    if st == 404:
        st, _ = _gh_api_json("POST", f"/repos/{upstream}/forks", token, body={}, http_fn=http_fn)
        if st not in (200, 201, 202):
            raise PublishError(f"failed to fork {upstream} (HTTP {st})")

    # 5. Create or fast-forward branch on fork.
    st, _ = _gh_api_json(
        "POST",
        f"/repos/{fork_repo}/git/refs",
        token,
        body={"ref": f"refs/heads/{branch}", "sha": base_sha},
        http_fn=http_fn,
    )
    if st == 422:
        st, _ = _gh_api_json(
            "PATCH",
            f"/repos/{fork_repo}/git/refs/heads/{branch}",
            token,
            body={"sha": base_sha, "force": True},
            http_fn=http_fn,
        )
    if st not in (200, 201):
        raise PublishError(f"failed to create/update branch {branch} on {fork_repo} (HTTP {st})")

    # 6. Read file SHA on the branch and commit updated YAML.
    st, file_meta = _gh_api_json(
        "GET",
        f"/repos/{fork_repo}/contents/{file_path}?ref={branch}",
        token,
        http_fn=http_fn,
    )
    if st != 200 or not file_meta.get("sha"):
        raise PublishError(f"failed to read {fork_repo}/{file_path} SHA (HTTP {st})")
    st, _ = _gh_api_json(
        "PUT",
        f"/repos/{fork_repo}/contents/{file_path}",
        token,
        body={
            "message": f"Update SoundPlant to {tag}",
            "content": base64.b64encode(updated_yaml.encode("utf-8")).decode("ascii"),
            "sha": file_meta["sha"],
            "branch": branch,
        },
        http_fn=http_fn,
    )
    if st not in (200, 201):
        raise PublishError(f"failed to commit updated {file_path} (HTTP {st})")

    # 7. Open pull request against upstream.
    st, pr = _gh_api_json(
        "POST",
        f"/repos/{upstream}/pulls",
        token,
        body={
            "title": f"Update SoundPlant to {tag}",
            "head": head_ref,
            "base": "main",
            "body": (
                f"Updates M-VAVE FM-1 firmware **SoundPlant** to `{tag}`.\n\n"
                f"- Release: https://github.com/{DEFAULT_REPO}/releases/tag/{tag}\n"
            ),
        },
        http_fn=http_fn,
    )
    if st not in (200, 201):
        raise PublishError(f"failed to open PR on {upstream} (HTTP {st}): {pr}")
    return {"status": "opened", "pr_url": pr.get("html_url", ""), "number": pr.get("number")}


def check_ecosystem_status(
    *,
    repo: str = DEFAULT_REPO,
    target_version: str | None = None,
    token: str = "",
    http_fn: HttpFn = default_http,
) -> list[dict[str, Any]]:
    """Query live read-only status across FM-1 firmware catalogs."""
    results: list[dict[str, Any]] = []
    hdrs = {"User-Agent": "soundplant-release-pipeline", "Accept": "application/json"}

    # 1. mutant.cloud
    try:
        st, raw = http_fn("GET", f"{DEFAULT_MUTANT_HUB}/catalog.json", hdrs, None, 15.0)
        if st == 200:
            data = json.loads(raw.decode("utf-8"))
            items = data if isinstance(data, list) else data.get("items", data.get("firmwares", []))
            match = [x for x in items if repo.lower() in json.dumps(x).lower()]
            ver = match[0].get("version") if match else None
            results.append({"id": "mutant-cloud", "listed": bool(match), "version": ver, "detail": match[0].get("id") if match else "not listed"})
        else:
            results.append({"id": "mutant-cloud", "listed": None, "version": None, "detail": f"HTTP {st}"})
    except (PublishError, ValueError) as exc:
        results.append({"id": "mutant-cloud", "listed": None, "version": None, "detail": str(exc)})

    # 2. The Firmware Hub
    try:
        st, raw = http_fn("GET", "https://thefirmwarehub.com/catalog.json", hdrs, None, 15.0)
        if st == 200:
            data = json.loads(raw.decode("utf-8"))
            items = data if isinstance(data, list) else data.get("items", data.get("firmwares", []))
            match = [x for x in items if repo.lower() in json.dumps(x).lower()]
            ident = match[0].get("ident") if match else None
            results.append({"id": "the-firmware-hub", "listed": bool(match), "version": ident, "detail": match[0].get("id") if match else "not listed"})
        else:
            results.append({"id": "the-firmware-hub", "listed": None, "version": None, "detail": f"HTTP {st}"})
    except (PublishError, ValueError) as exc:
        results.append({"id": "the-firmware-hub", "listed": None, "version": None, "detail": str(exc)})

    # 3. altstrument
    try:
        yaml_text, _ = fetch_altstrument_yaml(token=token, http_fn=http_fn)
        m = re.search(r"^\s*-\s+version:\s*['\"]?([^'\"\n]+)['\"]?", yaml_text, re.MULTILINE)
        results.append({"id": "altstrument", "listed": True, "version": m.group(1).strip() if m else None, "detail": DEFAULT_ALTSTRUMENT_PATH})
    except PublishError as exc:
        results.append({"id": "altstrument", "listed": False, "version": None, "detail": str(exc)})

    # 4. FMDB feed.json
    try:
        st, raw = http_fn("GET", "https://stanleygurvich.github.io/FMDB_FM1_FirmwareDatabase/feed.json", hdrs, None, 15.0)
        if st == 200:
            data = json.loads(raw.decode("utf-8"))
            items = data if isinstance(data, list) else data.get("items", data.get("firmwares", []))
            match = [x for x in items if "soundplant" in json.dumps(x).lower()]
            results.append({"id": "fmdb", "listed": bool(match), "version": match[0].get("version") if match else None, "detail": f"{len(items)} cataloged"})
        else:
            results.append({"id": "fmdb", "listed": None, "version": None, "detail": f"HTTP {st}"})
    except (PublishError, ValueError) as exc:
        results.append({"id": "fmdb", "listed": None, "version": None, "detail": str(exc)})

    # 5. RemoteFM1FW README check
    try:
        st, data = _gh_api_json("GET", "/repos/Quixotic7/RemoteFM1FW/contents/README.md", token, http_fn=http_fn)
        if st == 200 and data.get("content"):
            txt = base64.b64decode(data["content"]).decode("utf-8", "replace")
            listed = "soundplant" in txt.lower()
            results.append({"id": "remotefm1fw", "listed": listed, "version": "auto (.rfm1)" if listed else None, "detail": "onboarded" if listed else "one-time onboarding needed"})
        else:
            results.append({"id": "remotefm1fw", "listed": None, "version": None, "detail": f"HTTP {st}"})
    except PublishError as exc:
        results.append({"id": "remotefm1fw", "listed": None, "version": None, "detail": str(exc)})

    # 6. awesome-fm-1 README check
    try:
        st, data = _gh_api_json("GET", "/repos/cicloid/awesome-fm-1/contents/README.md", token, http_fn=http_fn)
        if st == 200 and data.get("content"):
            txt = base64.b64decode(data["content"]).decode("utf-8", "replace")
            listed = "soundplant" in txt.lower()
            results.append({"id": "awesome-fm-1", "listed": listed, "version": "repo link" if listed else None, "detail": "listed" if listed else "one-time PR needed"})
        else:
            results.append({"id": "awesome-fm-1", "listed": None, "version": None, "detail": f"HTTP {st}"})
    except PublishError as exc:
        results.append({"id": "awesome-fm-1", "listed": None, "version": None, "detail": str(exc)})

    # 7. aroum/fm1-custom-fw README check
    try:
        st, data = _gh_api_json("GET", "/repos/aroum/fm1-custom-fw/contents/README.md", token, http_fn=http_fn)
        if st == 200 and data.get("content"):
            txt = base64.b64decode(data["content"]).decode("utf-8", "replace")
            listed = "soundplant" in txt.lower()
            results.append({"id": "aroum-custom-fw", "listed": listed, "version": "repo link" if listed else None, "detail": "listed" if listed else "one-time PR needed"})
        else:
            results.append({"id": "aroum-custom-fw", "listed": None, "version": None, "detail": f"HTTP {st}"})
    except PublishError as exc:
        results.append({"id": "aroum-custom-fw", "listed": None, "version": None, "detail": str(exc)})

    if target_version:
        _, ver = parse_stable_version(target_version)
        for row in results:
            row["target"] = ver
    return results


def render_submissions(root: Path, out_dir: Path, *, version: str) -> list[Path]:
    """Generate ready-to-file onboarding packets for every one-time catalog signup/PR."""
    tag, ver = parse_stable_version(version)
    fmhub, fm1_toml, fw_json = load_repo_metadata(root)
    out_dir.mkdir(parents=True, exist_ok=True)
    written: list[Path] = []

    repo_url = fw_json["source"]
    site_url = fw_json["site"]
    install_url = fw_json["install"]
    lic = fw_json["license"]
    desc = fw_json["description"]

    files = {
        "mutant-cloud-claim.md": (
            "# mutant.cloud One-Time Claim & Metadata Polish\n\n"
            "1. Open https://mutant.cloud/#/p/fm1-soundplant and click **Sign in with GitHub**.\n"
            "2. Click **Edit** on `fm1-soundplant` and set:\n"
            f"   - **Name**: `SoundPlant`\n"
            f"   - **License**: `{lic}`\n"
            f"   - **Primary Tag**: `groovebox` (tags: `groovebox`, `synth`, `drums`, `chords`, `sequencer`, `generative`, `game`)\n"
            f"   - **Website**: `{site_url}`\n"
            f"   - **Installer**: `{install_url}`\n"
            f"   - **Play / Emulator**: `{fmhub['play']}`\n"
            f"   - **Editor**: `{fmhub['editor']}`\n"
            f"   - **Image**: `https://raw.githubusercontent.com/{DEFAULT_REPO}/main/{fmhub['image']}`\n"
            f"   - **Description**: {desc}\n"
            "3. Every future release tag pushed to GitHub automatically calls `POST https://mutant.cloud/api/publish` "
            "via GitHub OIDC in `.github/workflows/release.yml` (zero secrets needed), updating `mutant.cloud`, "
            "`fm1buddy`, `lilfm1buddy`, and RSS/JSON feeds immediately.\n"
        ),
        "remotefm1fw-issue.md": (
            f"# Add SoundPlant ({tag}) to RemoteFM1FW\n\n"
            f"- **Repository**: {repo_url}\n"
            f"- **Latest stable release**: {repo_url}/releases/tag/{tag}\n"
            f"- **Author-built `.rfm1` asset**: `{repo_url}/releases/download/{tag}/soundplant-{ver}.rfm1`\n"
            f"- **License**: `{lic}`\n"
            f"- **Description**: {desc}\n\n"
            "Built with `fm1-base` (`./build.sh --rfm1 --release <version>`) and attached unchanged to every stable "
            "GitHub release so nightly `author-rfm1-sync.yml` can keep it up to date automatically.\n"
        ),
        "awesome-fm-1-entry.md": (
            "# PR Entry for cicloid/awesome-fm-1\n\n"
            "Add under **Custom Firmware -> Grooveboxes / Synthesizers**:\n\n"
            f"- [SoundPlant]({repo_url}) - 8-track FM-1 super-synth, 9-genre algorithmic beat machine, "
            "and 6-stage roguelike incremental RPG with 216 Flora presets, 25 kits, 8-preset Auto-Silk "
            f"master bus, and browser emulator by daemon-summoner ({lic}).\n"
        ),
        "aroum-custom-fw-entry.md": (
            "# PR Entry for aroum/fm1-custom-fw\n\n"
            "Add under **Custom & Alternative Firmwares -> Grooveboxes**:\n\n"
            f"- **[SoundPlant]({repo_url})** by daemon-summoner ({lic}) — All-in-one FM-1 studio combining a unified "
            "6-world Flora super-synth (216 presets, 25 kits), 9-genre algorithmic beat machine, 24-key Glitch Lab, "
            "8-preset Auto-Silk & LoFi Vinyl master bus, 6-stage roguelike incremental RPG, and browser studio "
            f"([Web Installer]({install_url}), [Latest Release]({repo_url}/releases/latest)). Supports both "
            "Puya `0x856014` and UC25HQ80 `0xB36014` flash chips.\n"
        ),
        "fmdb-submission.md": (
            "# Submission Details for FMDB (stanleygurvich.github.io/FMDB_FM1_FirmwareDatabase/)\n\n"
            f"- **Name**: SoundPlant\n"
            f"- **Author**: {fw_json['author']}\n"
            f"- **Repository**: {repo_url}\n"
            f"- **Latest Release**: {repo_url}/releases/tag/{tag}\n"
            f"- **Package**: {repo_url}/releases/download/{tag}/soundplant-{ver}.fwsc\n"
            f"- **License**: {lic}\n"
            f"- **Summary**: {fmhub['what']}\n"
        ),
    }

    for fname, content in files.items():
        dest = out_dir / fname
        dest.write_text(content, encoding="utf-8")
        written.append(dest)
    return written


def render_step_summary(version: str, results: Mapping[str, Any]) -> str:
    """Format a Markdown release distribution summary for GitHub Actions $GITHUB_STEP_SUMMARY."""
    tag, ver = parse_stable_version(version)
    mc = results.get("mutant_cloud", {})
    alt = results.get("altstrument", {})
    mc_state = f"Published ({mc.get('url', DEFAULT_MUTANT_HUB)})" if mc.get("ok") else f"Failed ({mc.get('error', 'unknown')})"
    alt_state = alt.get("status", "skipped")
    if alt.get("pr_url"):
        alt_state = f"{alt_state}: {alt['pr_url']}"
    lines = [
        f"## SoundPlant {ver} — Multi-Site Distribution Summary (`{tag}`)",
        "",
        "| Site / Consumer | Sync Mechanism | Status |",
        "| --- | --- | --- |",
        f"| **mutant.cloud** (+ fm1buddy, lilfm1buddy, RSS/JSON) | Direct OIDC push (`POST /api/publish`) | {mc_state} |",
        "| **The Firmware Hub** (+ Web Player, FM-1 Hub iOS, M-Flasher) | Auto-polls GitHub Releases + `fmhub.json` / `firmware.json` | Preflight verified; auto-syncs |",
        "| **FM-1 Emulator** (`joakimeriksson/fm1-emu`) | Daily refresh (05:17 UTC) from The Firmware Hub | Auto-syncs downstream |",
        f"| **altstrument** (`philmillman/altstrument`) | YAML update + auto-PR (`CATALOG_PR_TOKEN`) | {alt_state} |",
        "| **RemoteFM1 / RemoteFM1FW** | Nightly `.rfm1` sync (03:20 UTC) once onboarded | `.rfm1` asset verified |",
        "| **2bbb/fm1-firmware-collection** & **fm1-editor.com/firmware/** | Daily GitHub sync | Auto-syncs from tag |",
        "| **GitHub Pages Site & Web Installer** | `Site` workflow (`workflow_run`) | Triggered automatically |",
    ]
    return "\n".join(lines) + "\n"


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="SoundPlant FM-1 multi-site release pipeline tool")
    sub = parser.add_subparsers(dest="cmd", required=True)

    p_pre = sub.add_parser("preflight", help="Validate release manifests and optional assets directory")
    p_pre.add_argument("--version", required=True, help="Release version or tag (e.g. 2.1.0 or v2.1.0)")
    p_pre.add_argument("--assets-dir", type=Path, default=None, help="Directory holding built release assets")
    p_pre.add_argument("--root", type=Path, default=ROOT, help="Repository root")

    p_mc = sub.add_parser("mutant-publish", help="Push release to mutant.cloud via GitHub Actions OIDC")
    p_mc.add_argument("--tag", required=True, help="Release tag (e.g. v2.1.0)")
    p_mc.add_argument("--hub", default=DEFAULT_MUTANT_HUB, help="mutant.cloud base URL")
    p_mc.add_argument("--name", default="", help="Optional listing display name (first publish only)")
    p_mc.add_argument("--devices", default="", help="Optional comma-separated devices (first publish only)")
    p_mc.add_argument("--dry-run", action="store_true", help="Print payload without making HTTP calls")

    p_alt = sub.add_parser("altstrument-sync", help="Update philmillman/altstrument soundplant.yaml")
    p_alt.add_argument("--version", required=True, help="Release version or tag (e.g. 2.1.0 or v2.1.0)")
    p_alt.add_argument("--date", default=dt.date.today().isoformat(), help="Release date YYYY-MM-DD")
    p_alt.add_argument("--notes", required=True, help="One-paragraph release summary for versions[].notes")
    p_alt.add_argument("--yaml-in", type=Path, default=None, help="Local soundplant.yaml (else fetches from GitHub)")
    p_alt.add_argument("--write-out", type=Path, default=None, help="Write updated YAML to this path")
    p_alt.add_argument("--sync-meta", action="store_true", help="Also refresh summary/description from fmhub.json/firmware.json")
    p_alt.add_argument("--open-pr", action="store_true", help="Open PR on philmillman/altstrument using CATALOG_PR_TOKEN/GH_TOKEN")
    p_alt.add_argument("--root", type=Path, default=ROOT, help="Repository root")

    p_st = sub.add_parser("status", help="Audit live SoundPlant listing/version status across FM-1 sites")
    p_st.add_argument("--version", default=None, help="Target version to compare against (e.g. 2.1.0)")
    p_st.add_argument("--json", action="store_true", dest="as_json", help="Emit JSON instead of a Markdown table")

    p_sub = sub.add_parser("render-submissions", help="Generate onboarding files for one-time catalog signups/PRs")
    p_sub.add_argument("--version", required=True, help="Release version or tag")
    p_sub.add_argument("--out-dir", type=Path, required=True, help="Output directory for generated markdown files")
    p_sub.add_argument("--root", type=Path, default=ROOT, help="Repository root")

    p_sum = sub.add_parser("step-summary", help="Write GitHub Actions distribution summary Markdown")
    p_sum.add_argument("--version", required=True)
    p_sum.add_argument("--results-json", required=True, help="JSON object with mutant_cloud and altstrument results")

    args = parser.parse_args(argv)
    try:
        if args.cmd == "preflight":
            errs = preflight_release(args.root, args.version, args.assets_dir)
            if errs:
                for e in errs:
                    print(f"FAIL: {e}", file=sys.stderr)
                return 1
            print(f"ok: release preflight passed for {args.version}")
            return 0

        if args.cmd == "mutant-publish":
            res = publish_mutant_cloud(
                args.tag,
                hub=args.hub,
                dry_run=args.dry_run,
                name=args.name,
                devices=args.devices,
            )
            print(json.dumps(res, indent=2))
            return 0

        if args.cmd == "altstrument-sync":
            token = os.environ.get("CATALOG_PR_TOKEN") or os.environ.get("GH_TOKEN") or ""
            if args.yaml_in:
                yaml_text = args.yaml_in.read_text(encoding="utf-8")
            else:
                yaml_text, _ = fetch_altstrument_yaml(token=token)
            summary = description = None
            if args.sync_meta:
                fmhub, _, fw_json = load_repo_metadata(args.root)
                summary = fmhub.get("what")
                description = fw_json.get("description")
            updated, changed = update_altstrument_yaml(
                yaml_text,
                version=args.version,
                date_str=args.date,
                notes=args.notes,
                summary=summary,
                description=description,
            )
            if args.write_out:
                args.write_out.parent.mkdir(parents=True, exist_ok=True)
                args.write_out.write_text(updated, encoding="utf-8")
            out: dict[str, Any] = {"changed": changed, "status": "updated" if changed else "already-present"}
            if args.open_pr and changed:
                if not token:
                    out["status"] = "skipped-no-token"
                else:
                    pr = open_altstrument_pr(updated, version=args.version, token=token)
                    out.update(pr)
            print(json.dumps(out, indent=2))
            return 0

        if args.cmd == "status":
            token = os.environ.get("GH_TOKEN") or os.environ.get("GITHUB_TOKEN") or ""
            rows = check_ecosystem_status(target_version=args.version, token=token)
            if args.as_json:
                print(json.dumps(rows, indent=2))
            else:
                print("| Site | Listed | Current Version | Detail |")
                print("| --- | --- | --- | --- |")
                for r in rows:
                    listed = "yes" if r["listed"] is True else ("no" if r["listed"] is False else "unknown")
                    print(f"| {r['id']} | {listed} | {r['version'] or '-'} | {r['detail']} |")
            return 0

        if args.cmd == "render-submissions":
            written = render_submissions(args.root, args.out_dir, version=args.version)
            for p in written:
                print(p)
            return 0

        if args.cmd == "step-summary":
            res = json.loads(args.results_json)
            print(render_step_summary(args.version, res), end="")
            return 0
    except PublishError as exc:
        print(f"publish_release: {exc}", file=sys.stderr)
        return 1
    return 1


if __name__ == "__main__":
    sys.exit(main())
