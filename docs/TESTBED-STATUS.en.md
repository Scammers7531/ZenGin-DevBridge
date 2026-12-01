[🇵🇱 Polski](TESTBED-STATUS.md) | [🇬🇧 English](TESTBED-STATUS.en.md)

# Isolated Runtime Testbed

## v0.3.0 candidate — final local verification

The final local candidate DLL has SHA-256 `F087A6291409CEC358288BD511E0D5780058FE7E7ECE43E2A35BF2F09ED8F06B` (858,624 bytes). It reports version `0.3.0` and protocol `1`. It is unpublished. All game files, saves, and snapshots used below remain in the isolated `build/testbed`.

### API, client, and in-game results

- Protocol and client tests passed for all 31 existing and 26 new command routes, JSON payload types, request deadlines, cancellation, and the ability to issue another `ping`.
- In a running Gothic II, tests confirmed `ping`, `game_state` outside a world, the German main menu, and stable-ID navigation through `MENUITEM_MAIN_SAVEGAME_LOAD` to the save list. An existing save was loaded by slot ID and the active `NEWWORLD`, living player (40/40 HP), and absence of an active dialogue or movement lock were confirmed. No new game was started. All six files in the user's existing save retained their recorded SHA-256 values.
- A separate local test save was created in an unused slot, the player was moved through actual gameplay input, that slot was reloaded, and snapshots were compared. The comparison reported `matched`: 142 matching fields, 16 satisfied expectations, zero differences, and zero unavailable fields. Position returned within a tolerance of 1 world unit; health, world, journal, and selected test data matched expectations.
- On the final DLL, `forward` moved the player 143.49 units in 615 ms; the response reported `reason: duration_elapsed`, `input_released: true`, and 37 control AI frames. A second attempt moved 228.53 units in 907 ms and also released input. This confirms forward movement in this save, not traversability of arbitrary routes.
- Monitoring collected 24 samples over 5.966 s and ended at `sample_limit` without reporting a stall. The event buffer was started, read, and stopped; it recorded runtime initialization and submission of an item-pickup request, not a successful pickup.
- After restoring the default configuration, `ping` reported `config_valid: true`; `player_control_enabled`, `menu_control_enabled`, `dialogue_control_enabled`, `save_operations_enabled`, and `world_interactions_enabled` were disabled. Read-only calls remained available.

### Failed or unconfirmed behavior

- `npc_interact` returned `submitted`, `result_confirmed: false`; no active dialogue manager or confirmed conversation view appeared. Starting a conversation is not considered working. The corrected dialogue-state distinction did not report an active conversation in a no-dialogue scene, but a visible dialogue with a stale participant link was not reproduced as a separate test.
- `item_pickup` started the pickup animation, but the item remained in the world and inventory did not change. The engine rejected `vob_interact` on the tested piece of furniture as unavailable. Inventory use was not tested because the player had no safe test item.
- `menu_back` timed out from gameplay in an earlier iteration. After narrowing the command to active menus, runtime behavior was not retested, so the current result is unconfirmed. Lateral movement was not rerun with the final hash; earlier candidate attempts showed no measurable displacement.
- Screenshot capture was not repeated on the final DLL because that code path did not change after an earlier checked iteration. The complete dialogue, interaction, and item-use demonstration was not completed.

### Measurement and testbed restoration

Indicative samples from the same game process: a 10.043 s idle sample used 6.797 s CPU (67.68% of one logical core) and 435.5 MiB working set. A 5.966 s monitoring sample used 5.5 s CPU (74.64% of one core) and 435.7 MiB. This includes the game, renderer, and client communication; it does not isolate plugin overhead and is not a comparative benchmark.

The running Gothic process was closed after verification. The user's original save remained unchanged. The default configuration and v0.2.0 testbed DLL were restored (SHA-256 `B28E10A4441DA8DE7687C60AF2E99B27B1B7F3B0A8F21E063A737032216D4CC4`); a process check confirmed that no testbed process remains. No testbed file belongs in the repository or release package.

Verification date: 2026-12-01

## v0.2.0 release verification (2026-11-27)

Gothic II 2.6 (fix), x86, Union 1.0M, protocol 1. Final Windows x86 DLL SHA-256: `B28E10A4441DA8DE7687C60AF2E99B27B1B7F3B0A8F21E063A737032216D4CC4`.

- 11/11 runtime checks and 7/7 backward-compatibility checks on the final DLL.
- Forward movement (178.11 units / 713 ms), arrival at two targets and a stall on a steep slope were confirmed; cancellation and timeout released input. Plugin lateral movement was not confirmed despite working manual controls.
- Global int, float, string and array symbols were read; class variables were rejected as queue/status symbols. Turning, teleporting, mover inspection, NPC/mover sampling and a TGA image (800×600×32) were confirmed. Non-empty VOb hierarchy relationships and mover position changes during movement were not confirmed.
- Movement tests require a controllable world outside dialogue. `dialogue.active` may miss a visible dialogue. The cause of the additional 74.646-unit displacement between reads remains unresolved.
- World changes during active movement and conflicts with other plugins were not tested. No comparable benchmark exists for the final DLL; earlier-build measurements are documented in the [changelog](../CHANGELOG.en.md).
- Testbed and saves remain local; test configuration was restored and test processes closed afterward.

See the [public v0.2.0 release](https://github.com/Scammers7531/ZenGin-DevBridge/releases/tag/v0.2.0).

## Historical results (v0.1.1 and v0.1.0)

## Candidate 0.1.1 verification

The test ran in an actually running Gothic II 2.6 (fix) game with Union 1.0M. The candidate DLL was copied only into `build/testbed/System/Autorun`; the previous library was preserved in the local `_rollback` directory. The plugin reported `plugin_version: 0.1.1`, `protocol_version: 1`, and `world_ready: true`.

Regression checks passed for `ping`, `vob` on `PC_HERO`, `raycast`, `camera_get`, `camera_restore` with no active override, and a 3×3 `surface_grid` (9 results). The testbed was returned to its default configuration, with `allow_camera_control` and `allow_scenario_start` disabled.

Daedalus symbol checks used existing game symbols plus one test symbol added only to the testbed. The scalar integer constant `TRUE` was read successfully by `scenario_status` (value 1). Using `TRUE` as the queue returned `configured_symbol_not_writable`. The instance symbol `PC_HERO` was rejected for both status and queue with `configured_symbol_type_mismatch`, before its value was read or written. The test symbol `DEVBRIDGE_TEST_REQUEST` first returned 0, changed to 123 after `scenario_start`, and was read back by `scenario_status`. This one-line fixture remains only in `build/testbed/System/Autorun/DevBridgeTestSymbols.d`; it is not part of the repository or release package.

SHA-256 of the tested Windows x86 DLL:

`C4E8213AE394352550FF31709A83E6FEA8FC6118CCDA7435554BE47AB552644A`

## Local boundary

The Gothic II runtime copy is under `build/testbed` and is excluded by the repository-root `/build/` ignore rule. Game files remain local and are not part of the public source or release package.

## Validated versions

- Gothic II: 2.6 (fix)
- Union: 1.0M
- ZenGin DevBridge: 0.1.0
- DevBridge protocol: 1

Built plugin SHA-256:

`DF60FBF41E927CFFC3F791B50979D64C5743DFD3E9D789FE16BD54EDE3CB9E3A`

## Runtime checks

The baseline launch without DevBridge and the launch with DevBridge both reached the Xardas intro scene with music and sound enabled. With DevBridge loaded from `System/Autorun`, the plugin reported `world_ready: true`.

The PowerShell client's `ping` returned `ok: true`, protocol version 1, and plugin version 0.1.0. Runtime checks passed for `ping`, `vob` on `PC_HERO`, `raycast`, a two-probe `raycast_batch`, and a full 121-sample `surface_grid`. The checked surface samples returned successfully and reported world-floor material data.

With default local settings, `camera_set` and `scenario_start` returned `capability_disabled`; `camera_get` succeeded. `camera_restore` with no active override returned safely without a crash. In a separate testbed-only run with camera control explicitly enabled, `camera_set` applied an override and `camera_restore` restored the saved transform and camera AI flags in the same world. The testbed configuration was reset to both state-changing capabilities disabled afterward.

The mock protocol test passed for protocol-version/deadline handling, matching response IDs, timeout cancellation, and cancellation acknowledgment. No crash was observed during these launch and command smoke checks. World replacement during an active operation was reviewed in the source but was not forced in a runtime test; this is not a long-run stability test.

## Short idle comparison

Two 15.02-second samples were taken in the same intro scene, once without the DevBridge DLL and once with it loaded. Process CPU time was 15.234 seconds without the plugin (101.43% of one logical CPU) and 15.188 seconds with it (101.08%). The observed difference was 0.35 percentage points of one logical CPU, within the noise of a short sample. No idle CPU overhead was measurable in this check. This does not measure active scan cost, other scenes, or long-term behavior.

The local runtime copy measured 2,840,313,904 bytes (2.840314 GB / 2.645248 GiB) at the latest local size check. This size is local-only and can change when the game installation changes.

No consumer or production installation was changed, and no build was deployed during verification.
