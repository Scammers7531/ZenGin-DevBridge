🇵🇱 [Polski](LOCAL-VALIDATION-PLAN.md) | 🇬🇧 English

# Local validation plan (for the local agent)

The cloud candidate `1.0.0-rc.cloud.1` is **not** a stable release. Everything in the game is NOT RUN until executed. Green CI only means: it compiles (MSVC x86) and the portable and PowerShell tests pass.

## 1. Environment (G1–G3)

- Local repository: check state (`git status`, `git log -1`), never reset unsaved changes. The working directory is configurable; scripts use paths relative to the repository.
- **Isolated testbed**: a separate Gothic II NotR copy (e.g. `<repo>\build\testbed`), separate save slot. The "GO3 DEV" project and consumer installs are out of scope and must not be modified.
- Rollback point: official v0.4.0 (tag `v0.4.0`, DLL SHA-256 `897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770`).
- No game files in the repository; no automatic deletion of user data.

## 2. Obtaining the candidate

Option A (CI artifact, 30-day retention for the package `ZenGinDevBridge-dev-package-<sha>`, 14 days for the bare DLL): download from the Actions tab, compare `Get-FileHash` with `MANIFEST.json`/`SHA256SUMS.txt`.
Option B (after the artifact expires): build from the pinned commit: `git clone --recurse-submodules`, `git checkout <SHA from MANIFEST.json>`, `git submodule update --init --recursive`, then `scripts/build.ps1` (parameters `-ToolchainRoot`, `-CMakePath`, `-NinjaPath` or `DEVBRIDGE_*` variables) or `cmake --preset g2a-release` + `cmake --build --preset g2a-release` (output in `build/g2a-release`). Build the package: `scripts/New-DevPackage.ps1 -DllPath <dll> -SourceArchive`, verify: `scripts/Test-DevPackage.ps1 -PackagePath <zip> -CheckDllBytes`. `scripts/package.ps1` is only for the v0.4.0 release package and is not used for the candidate. A locally built DLL has a different SHA-256 than the CI artifact; record both.

## 3. Deploy to the testbed only

```
scripts/Update-DevTestbed.ps1 -TestbedRoot <testbed> -PackagePath <zip> -ExpectedDllSha256 <hash> -ConfigSample validation-testbed [-InitializeMarker]
```
The script requires the `.devbridge-testbed` marker (created explicitly with `-InitializeMarker`), refuses paths containing `GO3`, refuses while a testbed game process runs, verifies the package, PE x86 and SHA-256, backs up the DLL and config to `_devbridge_backups/<timestamp>/` (with hashes) and copies only into `System\Autorun`. Rollback: `scripts/Restore-DevTestbed.ps1 -TestbedRoot <testbed> [-BackupId <id>]` or `-OfficialDll <v0.4.0 dll>` (after checking the official DLL's SHA). No script deletes game saves or kills processes. Dry run: `-WhatIf`.

Config: `config-samples/ZenGinDevBridge.config.safe.json` (everything off) and `...validation-testbed.json` (permissions on, `allow_scenario_start` off, empty `test_setup_symbols`; add symbols per scenario).

## 4. Master runner

`client/powershell/Invoke-DevBridgeLocalValidation.ps1` selects scenarios from `tests/runtime/catalog.json` (59 scenarios, 20 groups, IDs `RTL-GG-NN`), runs them through the existing `Invoke-DevBridgeTestSequence.ps1` and stores evidence in `build/validation-runs/<RunId>/` (`environment.json` with DLL SHA and commit, `run-state.json`, `summary.md`, `history.jsonl`, per scenario: `report.json`, `summary.md`, `meta.json`).

```
# preview without running
pwsh client/powershell/Invoke-DevBridgeLocalValidation.ps1 -GameRoot <testbed> -List
pwsh ... -Profile smoke -GameRoot <testbed> -DllPath <dll> -ExpectedDllSha256 <hash>
pwsh ... -Profile readonly -GameRoot <testbed>
pwsh ... -Profile standard -GameRoot <testbed> -AllowMutations -ScenarioParametersJson '{...}'
pwsh ... -Resume -RunId <id>      # continue, bound to plugin version and DLL SHA
pwsh ... -RetryFailed -RunId <id> # repeat only FAIL/AMBIGUOUS
```
Rules: state-changing scenarios do not run without `-AllowMutations`; manual and experimental need `-IncludeManual`/`-IncludeExperimental`; the runner never changes the game config; required parameters (`@CONFIGURE`: NPC, item, waypoints) are supplied in `-ScenarioParametersJson` after checking they exist in the world (otherwise BLOCKED); after each state-changing scenario the runner pings the plugin (no answer → AMBIGUOUS, the rest BLOCKED).

Statuses: PASS, FAIL, BLOCKED (missing condition/permission/parameter), SKIPPED (deliberately skipped), PARTIAL (automatic part OK, manual checks still required), AMBIGUOUS (state unknown), NOT RUN.

## 5. Phases

| Phase | Scope | Groups | Profile / consent |
|---|---|---|---|
| 1 | Startup: install, ping, config, capabilities | 1, 2 | smoke |
| 2 | v0.4.0 regression (79 inherited commands) | 3, 4 | compat, readonly |
| 3 | New reads (player state, NPC, navigation planning, visual diagnostics, monitoring) | 4, 10, 15, 17 | readonly |
| 4 | New controllers: movement, navigation, follow, combat, dialogue, inventory, objects, triggers, test_setup | 5–9, 12–14, 16 | standard + `-AllowMutations` |
| 5 | Experimental: jump/sneak, adaptive tactics, script_trace, visual diagnostics scan | marked `experimental` | `-IncludeExperimental` |
| 6 | Unresolved mechanics: magic, bow/crossbow, object creation, VDFS | `docs/research/D1…D5` | manual, per the research documents |
| 7 | Long stability, performance (`docs/PERFORMANCE-ANALYSIS.en.md`), cancel/emergencies, world change, save/load, cleanup | 17–20 | full |

Start every phase with `ping` and a `capabilities` check. After phases 4–7 run `test_setup restore`, `combat_cancel`, `script_trace stop` and check the plugin still answers.

## 6. Evidence standard

Per scenario: ID, status, DLL SHA-256, plugin version, commit, Gothic/Union versions, raw JSON report, and for manual checks: an observation (screenshot or description) and who/when. Failure: expected vs actual, reproduction steps, attached `diagnostics.jsonl`. Do not give performance numbers without a measuring tool and a scene description.

## 7. Criteria

- **Next test candidate:** phases 1–3 all PASS, no P0/P1 FAIL in phase 4, every FAIL described.
- **Public (preview) release:** phases 1–5 with no open P0/P1, v0.4.0 regression PASS, performance measured (scenarios 1–4), documentation updated with results.
- **Stable v1.0.0:** additionally phase 7 PASS, phase 6 features resolved or explicitly disabled, owner's consent. Do not publish it without separate consent.
