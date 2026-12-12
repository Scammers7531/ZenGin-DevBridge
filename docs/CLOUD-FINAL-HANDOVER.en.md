🇵🇱 [Polski](CLOUD-FINAL-HANDOVER.md) | 🇬🇧 English

# Cloud work handover (CLOUD-FINAL-HANDOVER)

The last cloud stage. **The candidate is not a stable release.** No tag, release or change to `main` was made; there was no force push or history rewrite. Behaviour in Gothic II NotR has **not been verified** (no game in the cloud): green CI only means the MSVC x86 build, the portable tests and the PowerShell tests pass.

## 1. Project state

| Field | Value |
|---|---|
| Branch | `development/v1.0.0-completion-cloud` (contains the earlier branches `development/v0.4.5-cloud` … `v1.0.0-cloud`, all kept) |
| Last code/CI commit | `a69c15a67a26386165d63b5af2c06ea7d6c72482`; later commits are documentation only and start their own CI runs |
| Candidate version | `1.0.0-rc.cloud.1` (`ping.plugin_version`; CMake variable `DEVBRIDGE_VERSION_STRING`) |
| API commands | 82 (79 inherited from v0.4.0 with unchanged names; +3: `test_setup`, `visual_diagnostics`, `script_trace`); 46 read-only, 36 state-changing; protocol 1 |
| CI workflow | `dev-build`, run `48978076576`: `portable-tests`, `powershell-tests`, `windows-x86-dll`, `dev-package` — all `success` |
| Artifacts | `ZenGinDevBridge-dev-package-<sha>` (package, 30-day retention, expires 2027-01-11) and `ZenGinDevBridge-dev-<sha>` (bare DLL, 14 days, expires 2026-12-26); the artifact host is unreachable from the cloud, so the file was not downloaded or re-hashed |
| SHA-256 `ZenGinDevBridge.dll` (from the `windows-x86-dll` log) | `E03C05F7E038D3D3BD57CE11DA846D0B5A7D8EA5DE8A57D3BADA56BA604AB7F8` |
| SHA-256 of the package `.zip` (from the `dev-package` log) | `AFD41610121E7960E865F5B8F968617F69E1D80BBCFC80C0AD0DA01EE156772A` |
| Rollback point | official v0.4.0, DLL SHA-256 `897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770` |

Later CI runs (after documentation commits) build the same sources, but an identical DLL hash is not guaranteed (binary reproducibility has not been checked); always compare with the `BUILD-INFO.txt`/`MANIFEST.json` of the artifact you install.

## 2. What was done

- **Independent audit (A1–A5):** memory/pointers, controller interplay, Gothic API/Union integration (`script_trace`/`DoStack`), IPC and API security, compatibility with v0.4.0. Results: 0 P0 bugs, no confirmed regression in the 79 inherited commands. 21 findings fixed (by my own classification: 0 P0, 6 P1, 10 P2, 5 P3), among them: route aiming in the `DoAI` hook, world change during a route, per-stage guarded runtime pump, request removal retried without re-execution, function mapping in `script_trace` (`GetStackPos`), `test_setup` restore after a world change, shared live-vob snapshot, parameter validation and automatic stop for `script_trace`, suppression of CPU noise in the performance monitor, one-way passages in the scan, UTF-8-safe error messages, client-side validation of `exchange_directory` and request size. Full list in `CHANGELOG.en.md` and the commit history.
- **New tests:** portable layers (394 deterministic checks in 13 suites + 65,651 property/mutation iterations), ASan+UBSan runs, strict warnings + clang-tidy, catalogue checks (`check_command_catalog.py`, `check_runtime_catalog.py`), 2 new PowerShell test scripts (local runner with a mock client; testbed deployment/rollback), a deployment check of the real package in CI. Fuzz iteration counts are not a number of independent tests.
- **Runtime scenarios for the local agent:** `tests/runtime/catalog.json`: 59 scenarios in 20 groups (41 sequences, 3 scripts, 15 manual; 30 read-only, 29 state-changing; 8 experimental; 3 explicitly blocked) plus the master runner `Invoke-DevBridgeLocalValidation.ps1`. All NOT RUN in the game.
- **Blocker research:** `docs/research/D1…D5` (magic, bow/crossbow, object creation, VDFS, locks/ladders/swimming/crafting): header-confirmed facts, hypotheses, risks, an exact local experiment, expected data. Nothing was implemented by guessing.
- **Performance:** [PERFORMANCE-ANALYSIS.en.md](PERFORMANCE-ANALYSIS.en.md): costs, static fixes, measurement procedures; no measured numbers at all.
- **Agent ergonomics:** [AGENT-QUICKSTART.en.md](AGENT-QUICKSTART.en.md), the 82-command catalogue, parameter catalogue, envelope schemas.
- **Local environment and package:** `scripts/New-DevPackage.ps1`, `Test-DevPackage.ps1`, `Update-DevTestbed.ps1`, `Restore-DevTestbed.ps1`, configuration samples, the `dev-package` job (manifest with full SHA, branch, run, compiler, dependencies, file list with checksums; content and checksum verification; source archive).

## 3. What remains

- **Needs the engine (BLOCKED):** magic (`ReadySpell`), bow/crossbow, scenario object creation, VDFS name mapping: [docs/research](research/D1-MAGIC.en.md) and `blocked_reason` in the catalogue.
- **Code needing in-game validation (everything new):** `player_*` extensions, the combat controller with tactics, routes/follow, `test_setup`, `script_trace`, `visual_diagnostics`, monitors. In particular: whether `GetStackPos` returns correct function positions (if `top[0].function` is always `null` → P1 bug), side-attack key mapping, releasing the item after `RemoveFromInv`, scaling of `frameTimeFloat`.
- **Partial/documented limitations:** the `DoStack` hook is always installed (inactive = cheap path, overhead unmeasured); no recovery of a stale `client.lock`; malformed request files get no response (diagnostics in `diagnostics.jsonl`); `combat_status.tactics` may be a string or an object; sequence runner behaviour changes vs v0.4.0 (a timeout of a state-changing operation → `AMBIGUOUS`).
- **Deliberately deferred:** anything requiring guesses about engine behaviour; new commands; another roadmap.

## 4. Work order for the local agent

1. Read [LOCAL-VALIDATION-PLAN.en.md](LOCAL-VALIDATION-PLAN.en.md) and [AGENT-QUICKSTART.en.md](AGENT-QUICKSTART.en.md).
2. Download the `ZenGinDevBridge-dev-package-<sha>` package (or build from the pinned commit if it expired), check the SHA-256 against `MANIFEST.json`.
3. Prepare the isolated testbed (not GO3/GO3 DEV), `Update-DevTestbed.ps1 -InitializeMarker` with a configuration sample; ensure the v0.4.0 rollback point.
4. Phases 1–2 (`-Profile smoke`, `compat`, `readonly`), phase 3, then 4 with `-AllowMutations` and scenario parameters, phase 5, phase 6 manually per `docs/research`, phase 7 with performance measurements.
5. Record results in `build/validation-runs/` and in `docs/COMPLETION-STATUS.en.md` (RUNTIME PASS/FAIL).

## 5. Criteria

- **Next test candidate:** phases 1–3 PASS, no P0/P1 FAIL in phase 4, every FAIL described and fixed or accepted.
- **Public (preview) release:** phases 1–5 with no open P0/P1, v0.4.0 regression PASS, performance measured, documentation with results, explicit owner consent.
- **Stable v1.0.0:** additionally phase 7 PASS, phase 6 features resolved or explicitly disabled, separate owner consent. Not published.
