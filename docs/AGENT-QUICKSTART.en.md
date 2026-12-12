🇵🇱 [Polski](AGENT-QUICKSTART.md) | 🇬🇧 English

# Agent quick-start (provider independent)

For any agent (LLM, script, human) that is to drive DevBridge. It requires no particular model or network service. Protocol: JSON files in the `ZenGinDevBridge\` folder under the game root, protocol 1.

## 1. Discovery (no game state change)

1. `Query-DevBridge.ps1 -Command ping` – `ok`, `plugin_version`, `config_valid`, `config_warnings`, `capabilities.read_only.<cmd>` and `capabilities.mutating.<cmd>` (`true` = command allowed by this configuration).
2. `docs/api-commands.json` – catalogue of 82 commands (mode: read-only / mutating, description).
3. `docs/api-command-params.json` – command parameters (generated; `bounded_int` ranges exact, other types heuristic).
4. `docs/schemas/request-envelope.schema.json` and `response-envelope.schema.json` – envelopes.
5. `docs/API.md` – full description; `tests/runtime/catalog.json` – ready-made scenarios.

## 2. Safe working rules

- Start with read-only commands. State-changing commands (`player_*`, `combat_*`, `vob_interact`, `test_setup`, `script_trace`, `save_*`, `menu_*`, `scenario_start`…) are disabled by default; a human enables them in `ZenGinDevBridge.config.json`. The agent does not change the configuration.
- Check `capabilities` before using a command. A `capability_disabled` answer means no consent, not an error to work around.
- One request at a time. Do not assume `ok:true` means "worked in the game": verify state (`player_state`, `inventory_list`, `combat_status`).
- After every state-changing series: `combat_cancel`, `test_setup` `restore`, `script_trace` `stop`.
- Never touch production installs or the GO3 DEV project. Use only the isolated testbed (`docs/LOCAL-VALIDATION-PLAN.en.md`).

## 3. Errors

An error response has `ok:false`, `error_code`, `error` (readable text). Common codes: `invalid_request`, `unknown_command`, `timeout`, `protocol_version_unsupported`, `request_cancelled`, `operation_busy`; commands also have their own (e.g. `capability_disabled`, `world_changed`, `world_not_ready`, `game_state_blocked`, `monitor_failed`). Guidance: `operation_busy` – wait and retry; `timeout` – check the game is running with a world (`game_state`); `invalid_request` – fix parameters per `api-command-params.json`; do not retry a state-changing command in a loop without checking state. The client rejects requests >65536 B; a request file corrupted on the plugin side gets no response (see `diagnostics.jsonl`).

## 4. Controlling response size

Listing commands have limits (`limit`, `max_results`, `max_samples`, `budget_ms` – ranges in `api-command-params.json`). Start with small values, use `partial`/`budget_exhausted`/cursors to resume. Defaults never change, to keep compatibility.

## 5. Typical flow

1. `ping` → check `config_valid` and `capabilities`.
2. `game_state` → is a world loaded.
3. Reads: `player_state`, `npc_search`, `waypoint_search`, `waynet_route` (planning without moving).
4. Ready-made scenarios: `Invoke-DevBridgeLocalValidation.ps1 -Profile readonly` (see [LOCAL-VALIDATION-PLAN.en.md](LOCAL-VALIDATION-PLAN.en.md)).
5. Report with evidence (raw JSON) and statuses PASS/FAIL/BLOCKED/SKIPPED/PARTIAL/AMBIGUOUS/NOT RUN; nothing is "PASS" without a run in the game.
