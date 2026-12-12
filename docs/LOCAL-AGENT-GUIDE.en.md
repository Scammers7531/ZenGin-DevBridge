[🇵🇱 Polski](LOCAL-AGENT-GUIDE.md) | [🇬🇧 English](LOCAL-AGENT-GUIDE.en.md)

# Guide for the local agent verifying in Gothic II

> **Current work order:** [LOCAL-VALIDATION-PLAN.en.md](LOCAL-VALIDATION-PLAN.en.md) (phases 1–7, master runner, testbed deployment, rollback), [AGENT-QUICKSTART.en.md](AGENT-QUICKSTART.en.md), [CLOUD-FINAL-HANDOVER.en.md](CLOUD-FINAL-HANDOVER.en.md). The text below remains as the manual path.

Goal: check in the real game what is only compiled and unit-tested in the cloud. The candidate is NOT a stable release; do not create tags or releases and do not change `main`.

## 1. Preparation

1. Download the dev artifact from GitHub Actions (job `windows-x86-dll`, artifact `ZenGinDevBridge-dev-<sha>`). `BUILD-INFO.txt` holds the DLL SHA-256 and the source commit SHA. Compute `Get-FileHash` locally and compare; a mismatch ends the procedure.
2. Use an isolated copy of Gothic II NotR (separate directory, separate save slot). Do not test on your only copy of saves.
3. Copy the DLL to `System\Autorun\`. Create `ZenGinDevBridge.config.json` in the game root. For the full matrix:
   ```json
   {"config_version":1,"allow_player_control":true,"allow_combat_control":true,"allow_world_interactions":true,
    "allow_dialogue_control":true,"allow_test_setup":true,"allow_script_tracing":true,
    "test_setup_symbols":["<list of Daedalus variables for tests>"]}
   ```
   Mutating permissions are off by default; enable only what a matrix row needs.
4. Start the game, load a world and call `Query-DevBridge.ps1 -Command ping`. Check: `ok:true`, `plugin_version`, `config_valid:true`, no `config_warnings`, `capabilities` matching `docs/api-commands.json`.

## 2. Order of tests

1. Regression and compatibility: RT-01…RT-08 from [V1.0.0-CLOUD-READINESS.en.md](V1.0.0-CLOUD-READINESS.en.md), then RT-V*.
2. Extended matrix: [RUNTIME-MATRIX-COMPLETION.en.md](RUNTIME-MATRIX-COMPLETION.en.md) (RT-C-01…40).
3. Sequences: `tests/sequences/*.json` through `client/powershell/Invoke-DevBridgeTestSequence.ps1` (v2: `-ParametersJson`, `-CheckpointPath`, `-SummaryPath`).
4. Build comparison: `tests/Compare-DevBridgeSequenceResults.ps1`.
5. Latency: `client/powershell/Measure-DevBridgeLatency.ps1 -Count 50`; game performance: `monitor` with `target_type:"performance"`.

## 3. Rules

- One request at a time; exchange files live in `ZenGinDevBridge\`. After a game crash delete stale `request.json`/`response.json` before the next run.
- Never push game files, saves or private mods to the repository. Paste only raw JSON responses and bridge logs.
- After each matrix row record: ID, `PASS`/`FAIL`/`INCONCLUSIVE`, response, DLL version (SHA-256), date. Describe failures: expected vs actual, reproduction steps.
- Do not mark a feature as working based on `ok:true` alone; compare with what the game shows (image, inventory, HP). Treat `inference` results in telemetry and behaviour analysis as heuristics.
- `test_setup` and `script_trace` change state or add a hook: use them only on the test copy and call `test_setup restore` and `script_trace stop` afterwards.

## 4. Report

Template: table `ID | result | notes | evidence (JSON file)`, section "Discrepancies with documentation", section "New defects". Then update the status in `docs/COMPLETION-STATUS.en.md` with RUNTIME PASS/FAIL labels. Only the owner declares stable v1.0.0, after reviewing the report.

## 5. Troubleshooting

- No response: check `diagnostics.jsonl` in the exchange directory (`malformed_request`, `request_too_large`, `invalid_request_identity`).
- `capability_disabled`: a config flag is missing or validation failed (`config_error` in `ping`).
- `config_warnings`: typo in a config key.
- Suspected overhead: compare `performance` with and without `script_trace` running.
