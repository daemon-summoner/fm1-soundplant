#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Seam tests for tools/publish_release.py and .github/workflows/release.yml wiring.

Mocks only HTTP and filesystem boundaries; exercises the real publisher core, manifest
preflight, OIDC request builder, altstrument YAML updater, submission generator, and
workflow contract.
"""

from __future__ import annotations

import base64
import json
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import publish_release as pr  # noqa: E402

bad = 0


def check(what: str, ok: bool) -> None:
    global bad
    print(f"  {'ok  ' if ok else 'FAIL'} {what}")
    bad += not ok


SAMPLE_ALTSTRUMENT_YAML = """device: m-vave-fm-1
name: SoundPlant
summary: >-
  Old summary.
description: >-
  Old description.
status: active
versions:
- version: 2.0.0
  date: 2026-12-11
  url: https://github.com/daemon-summoner/fm1-soundplant/releases/tag/v2.0.0
  notes: Initial 2.0 release.
"""


def test_version_parsing() -> None:
    check("parse_stable_version accepts bare semver", pr.parse_stable_version("2.1.0") == ("v2.1.0", "2.1.0"))
    check("parse_stable_version accepts v-prefixed semver", pr.parse_stable_version("v2.1.0") == ("v2.1.0", "2.1.0"))
    check("parse_stable_version accepts X.Y", pr.parse_stable_version("v2.2") == ("v2.2", "2.2"))
    for bad_ver in ("v2.1.0-beta1", "2.1.0-rc.1", "main", ""):
        threw = False
        try:
            pr.parse_stable_version(bad_ver)
        except pr.PublishError:
            threw = True
        check(f"parse_stable_version rejects '{bad_ver}'", threw)


def test_preflight() -> None:
    errs = pr.preflight_release(ROOT, "2.1.0")
    check(f"repo manifests pass preflight ({errs})", errs == [])

    with tempfile.TemporaryDirectory() as tmp:
        assets = Path(tmp)
        for fname in ("soundplant-2.1.0.fwsc", "soundplant-2.1.0-res.bin", "soundplant-2.1.0.rfm1", "firmware.json"):
            (assets / fname).write_bytes(b"payload")
        errs_ok = pr.preflight_release(ROOT, "v2.1.0", assets)
        check(f"valid assets pass preflight ({errs_ok})", errs_ok == [])

        (assets / "soundplant-2.1.0.rfm1").unlink()
        errs_miss = pr.preflight_release(ROOT, "2.1.0", assets)
        check("preflight rejects missing .rfm1 asset", any(".rfm1" in e for e in errs_miss))

        (assets / "soundplant-2.1.0.rfm1").write_bytes(b"")
        errs_empty = pr.preflight_release(ROOT, "2.1.0", assets)
        check("preflight rejects empty asset", any("empty" in e for e in errs_empty))

    errs_pre = pr.preflight_release(ROOT, "v2.1.0-beta1")
    check("preflight rejects prerelease tag", any("prerelease" in e for e in errs_pre))


def test_mutant_cloud_publish() -> None:
    # Dry-run does not require OIDC env or HTTP.
    dry = pr.publish_mutant_cloud("v2.1.0", dry_run=True, name="SoundPlant", devices="fm1")
    check(
        "mutant-publish dry-run builds exact payload",
        dry["dry_run"] is True
        and dry["endpoint"] == "https://mutant.cloud/api/publish"
        and dry["payload"] == {"tag": "v2.1.0", "listing": {"name": "SoundPlant", "devices": ["fm1"]}},
    )

    # Missing OIDC env fails loudly.
    threw = False
    try:
        pr.publish_mutant_cloud("v2.1.0", env={})
    except pr.PublishError as exc:
        threw = "id-token: write" in str(exc)
    check("mutant-publish fails loud when OIDC env missing", threw)

    # Full OIDC token exchange + /api/publish call with injected HTTP seam.
    calls: list[tuple[str, str, dict[str, str], bytes | None]] = []

    def fake_http(method, url, headers, body, timeout):
        calls.append((method, url, dict(headers), body))
        if method == "GET" and "audience=mutant.cloud" in url:
            return 200, json.dumps({"value": "oidc-jwt-123"}).encode()
        if method == "POST" and url == "https://mutant.cloud/api/publish":
            return 200, json.dumps({"ok": True, "created": False, "id": "fm1-soundplant", "url": "https://mutant.cloud/#/p/fm1-soundplant", "versions": 4}).encode()
        return 404, b'{"error":"unexpected"}'

    res = pr.publish_mutant_cloud(
        "2.1.0",
        env={
            "ACTIONS_ID_TOKEN_REQUEST_URL": "https://oidc.example/token?foo=1",
            "ACTIONS_ID_TOKEN_REQUEST_TOKEN": "req-tok",
            "GITHUB_TOKEN": "ghs_testtoken",
        },
        http_fn=fake_http,
    )
    check("mutant-publish returns listing URL on HTTP 200", res.get("url") == "https://mutant.cloud/#/p/fm1-soundplant")
    check(
        "mutant-publish requests OIDC with audience=mutant.cloud and bearer header",
        len(calls) == 2
        and calls[0][0] == "GET"
        and calls[0][1] == "https://oidc.example/token?foo=1&audience=mutant.cloud"
        and calls[0][2]["Authorization"] == "bearer req-tok",
    )
    check(
        "mutant-publish POSTs tag with OIDC Bearer, X-GitHub-Token, and User-Agent",
        calls[1][0] == "POST"
        and calls[1][2]["Authorization"] == "Bearer oidc-jwt-123"
        and calls[1][2]["X-GitHub-Token"] == "ghs_testtoken"
        and calls[1][2].get("User-Agent") == "soundplant-release-pipeline"
        and json.loads(calls[1][3].decode()) == {"tag": "v2.1.0"},
    )

    # HTTP error from mutant.cloud fails loudly with server error detail (JSON or raw WAF text).
    def fail_http(method, url, headers, body, timeout):
        if method == "GET":
            return 200, json.dumps({"value": "oidc-jwt-123"}).encode()
        return 403, json.dumps({"error": "listing is locked"}).encode()

    threw_403 = False
    try:
        pr.publish_mutant_cloud(
            "v2.1.0",
            env={
                "ACTIONS_ID_TOKEN_REQUEST_URL": "https://oidc.example/token",
                "ACTIONS_ID_TOKEN_REQUEST_TOKEN": "req-tok",
                "GITHUB_TOKEN": "ghs_testtoken",
            },
            http_fn=fail_http,
        )
    except pr.PublishError as exc:
        threw_403 = "403" in str(exc) and "listing is locked" in str(exc)
    check("mutant-publish propagates HTTP 403 error message", threw_403)

    def fail_waf_http(method, url, headers, body, timeout):
        if method == "GET":
            return 200, json.dumps({"value": "oidc-jwt-123"}).encode()
        return 403, b"error code: 1010\n"

    threw_waf = False
    try:
        pr.publish_mutant_cloud(
            "v2.1.0",
            env={
                "ACTIONS_ID_TOKEN_REQUEST_URL": "https://oidc.example/token",
                "ACTIONS_ID_TOKEN_REQUEST_TOKEN": "req-tok",
                "GITHUB_TOKEN": "ghs_testtoken",
            },
            http_fn=fail_waf_http,
        )
    except pr.PublishError as exc:
        threw_waf = "403" in str(exc) and "error code: 1010" in str(exc)
    check("mutant-publish surfaces raw non-JSON HTTP 403 text instead of None", threw_waf)


def test_altstrument_sync() -> None:
    updated, changed = pr.update_altstrument_yaml(
        SAMPLE_ALTSTRUMENT_YAML,
        version="v2.1.0",
        date_str="2026-12-12",
        notes="Adds 8-preset Auto-Silk master bus: LoFi Vinyl, CC 64 sustain, and 0x9F000 app slot.",
        summary="New 2.1 summary.",
        description="New 2.1 full description.",
    )
    check("altstrument-sync reports changed=True for new version", changed is True)
    check(
        "altstrument-sync prepends 2.1.0 directly before 2.0.0",
        updated.index("- version: 2.1.0") < updated.index("- version: 2.0.0"),
    )
    check(
        "altstrument-sync safely quotes notes containing colon",
        'notes: "Adds 8-preset Auto-Silk master bus: LoFi Vinyl, CC 64 sustain, and 0x9F000 app slot."' in updated,
    )
    check("altstrument-sync updates summary block", "New 2.1 summary." in updated and "Old summary." not in updated)
    check("altstrument-sync updates description block", "New 2.1 full description." in updated and "Old description." not in updated)

    # Idempotency: running again with same version changes nothing.
    again, changed2 = pr.update_altstrument_yaml(
        updated,
        version="2.1.0",
        date_str="2026-12-12",
        notes="Duplicate run",
    )
    check("altstrument-sync is idempotent on duplicate version", changed2 is False and again == updated)

    # Malformed YAML without versions: fails loudly.
    threw = False
    try:
        pr.update_altstrument_yaml("device: m-vave-fm-1\nname: SoundPlant\n", version="2.1.0", date_str="2026-12-12", notes="x")
    except pr.PublishError:
        threw = True
    check("altstrument-sync rejects YAML missing versions: block", threw)

    # Test open_altstrument_pr idempotency when PR already exists.
    def fake_pr_http(method, url, headers, body, timeout):
        if url.endswith("/user"):
            return 200, json.dumps({"login": "daemon-summoner"}).encode()
        if "/pulls?state=open" in url:
            return 200, json.dumps([{"number": 42, "html_url": "https://github.com/philmillman/altstrument/pull/42"}]).encode()
        return 500, b"{}"

    pr_res = pr.open_altstrument_pr(updated, version="v2.1.0", token="ghp_fake", http_fn=fake_pr_http)
    check("open_altstrument_pr skips creating duplicate PR", pr_res == {"status": "exists", "pr_url": "https://github.com/philmillman/altstrument/pull/42", "number": 42})

    # Test full PR creation path on mocked GitHub API.
    seen_methods: list[tuple[str, str]] = []

    def fake_create_pr(method, url, headers, body, timeout):
        seen_methods.append((method, url))
        if url.endswith("/user"):
            return 200, json.dumps({"login": "daemon-summoner"}).encode()
        if "/pulls?state=open" in url:
            return 200, b"[]"
        if url.endswith("/git/ref/heads/main"):
            return 200, json.dumps({"object": {"sha": "deadbeef"}}).encode()
        if url.endswith("/repos/daemon-summoner/altstrument"):
            return 404, b"{}"
        if url.endswith("/repos/philmillman/altstrument/forks"):
            return 202, json.dumps({"full_name": "daemon-summoner/altstrument"}).encode()
        if url.endswith("/git/refs"):
            return 201, b"{}"
        if "/contents/src/content/firmwares/m-vave-fm-1/soundplant.yaml" in url and method == "GET":
            return 200, json.dumps({"sha": "cafebabe", "content": base64.b64encode(SAMPLE_ALTSTRUMENT_YAML.encode()).decode()}).encode()
        if "/contents/src/content/firmwares/m-vave-fm-1/soundplant.yaml" in url and method == "PUT":
            return 200, json.dumps({"commit": {"sha": "1234"}}).encode()
        if url.endswith("/repos/philmillman/altstrument/pulls") and method == "POST":
            return 201, json.dumps({"number": 99, "html_url": "https://github.com/philmillman/altstrument/pull/99"}).encode()
        return 404, b"{}"

    opened = pr.open_altstrument_pr(updated, version="2.1.0", token="ghp_fake", http_fn=fake_create_pr)
    check("open_altstrument_pr forks, commits, and opens PR", opened["status"] == "opened" and opened["number"] == 99)


def test_submissions_and_summary() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        files = pr.render_submissions(ROOT, Path(tmp), version="2.1.0")
        names = {p.name for p in files}
        check(
            "render-submissions writes all 5 onboarding packets",
            names == {
                "mutant-cloud-claim.md",
                "remotefm1fw-issue.md",
                "awesome-fm-1-entry.md",
                "aroum-custom-fw-entry.md",
                "fmdb-submission.md",
            },
        )
        rfm = (Path(tmp) / "remotefm1fw-issue.md").read_text(encoding="utf-8")
        awe = (Path(tmp) / "awesome-fm-1-entry.md").read_text(encoding="utf-8")
        check("remotefm1fw packet references soundplant-2.1.0.rfm1", "soundplant-2.1.0.rfm1" in rfm)
        check("awesome-fm-1 packet uses roguelike incremental RPG wording", "roguelike incremental RPG" in awe)

    summary = pr.render_step_summary(
        "v2.1.0",
        {
            "mutant_cloud": {"ok": True, "url": "https://mutant.cloud/#/p/fm1-soundplant"},
            "altstrument": {"status": "opened", "pr_url": "https://github.com/philmillman/altstrument/pull/99"},
        },
    )
    check("step-summary includes mutant.cloud URL and altstrument PR URL", "mutant.cloud/#/p/fm1-soundplant" in summary and "pull/99" in summary)


def test_workflow_wiring() -> None:
    wf = (ROOT / ".github" / "workflows" / "release.yml").read_text(encoding="utf-8")
    check("release.yml defines publish-sites job", "  publish-sites:\n" in wf)
    check("publish-sites runs after verify", "needs: verify" in wf)
    check("publish-sites gates on stable v* non-prerelease tags", "startsWith(github.ref, 'refs/tags/v') && !contains(github.ref_name, '-')" in wf)
    check("publish-sites requests id-token: write for mutant.cloud OIDC", "id-token: write" in wf.split("publish-sites:", 1)[1])
    check("publish-sites invokes preflight, mutant-publish, altstrument-sync, step-summary", all(
        cmd in wf for cmd in (
            "tools/publish_release.py preflight",
            "tools/publish_release.py mutant-publish",
            "tools/publish_release.py altstrument-sync",
            "tools/publish_release.py step-summary",
        )
    ))


def test_ecosystem_status() -> None:
    def fake_status_http(method, url, headers, body, timeout):
        if "mutant.cloud/catalog.json" in url:
            return 200, json.dumps({"firmwares": [{"id": "fm1-soundplant", "repo": "daemon-summoner/fm1-soundplant", "version": "2.1.0"}]}).encode()
        if "thefirmwarehub.com/catalog.json" in url:
            return 200, json.dumps({"items": [{"id": "soundplant", "repo": "daemon-summoner/fm1-soundplant", "ident": "FM-1_57020100"}]}).encode()
        if "philmillman/altstrument/contents/" in url:
            return 200, json.dumps({"sha": "abc", "content": base64.b64encode(SAMPLE_ALTSTRUMENT_YAML.encode()).decode()}).encode()
        if "FMDB_FM1_FirmwareDatabase/feed.json" in url:
            return 200, json.dumps({"items": []}).encode()
        if "/contents/README.md" in url:
            txt = "SoundPlant listed" if "awesome-fm-1" in url else "Other firmwares"
            return 200, json.dumps({"content": base64.b64encode(txt.encode()).decode()}).encode()
        return 404, b"{}"

    rows = {r["id"]: r for r in pr.check_ecosystem_status(target_version="2.1.0", http_fn=fake_status_http)}
    check("status unwraps dict-wrapped mutant.cloud catalog.json", rows["mutant-cloud"]["listed"] is True and rows["mutant-cloud"]["version"] == "2.1.0")
    check("status unwraps thefirmwarehub.com catalog.json", rows["the-firmware-hub"]["listed"] is True)
    check("status reads latest version from altstrument YAML", rows["altstrument"]["version"] == "2.0.0")
    check("status detects listed vs unlisted GitHub READMEs", rows["awesome-fm-1"]["listed"] is True and rows["remotefm1fw"]["listed"] is False)


def main() -> int:
    print("-- FM-1 multi-site release pipeline tests")
    test_version_parsing()
    test_preflight()
    test_mutant_cloud_publish()
    test_altstrument_sync()
    test_submissions_and_summary()
    test_workflow_wiring()
    test_ecosystem_status()
    if bad:
        print(f"FAILED: {bad} release pipeline check(s)")
        return 1
    print("release pipeline tests passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
