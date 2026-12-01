[🇵🇱 Polski](TESTBED-STATUS.md) | [🇬🇧 English](TESTBED-STATUS.en.md)

# Isolated Runtime Testbed

## v0.3.0 candidate — local build 0A74, unpublished

The latest local candidate DLL reports version `0.3.0` and protocol `1`; SHA-256: `0A74B8CFEA964E71D9DE3BFE4293B21CAAA03DED559AA3FFA2BC9AA2A5EE1A82`. It is unpublished. All game files, saves, and results remain in the isolated `build/testbed`.

### API, client, and in-game results

- Protocol and client tests passed for all 31 existing and 26 new command names, JSON value types, request deadlines, cancellation, and a subsequent `ping`.
- On this DLL, tests confirmed `ping` v0.3.0/protocol 1, the German menu, and stable navigation through `MENUITEM_MAIN_SAVEGAME_LOAD` to `MENU_SAVEGAME_LOAD`. The list showed slot 1 as `DevBridge-Control-Test`; `save_load` confirmed `NEWWORLD`, a living player (40/40 HP), no active dialogue, and no control blockers. No new game was selected and no save was written.
- `menu_back` in `MENU_SAVEGAME_LOAD` returned `engine_handled:true`; the next `menu_state` confirmed the transition to `MENU_MAIN`.
- The movement hook worked on this DLL: actual game input took the player through 22 consecutive WayNet nodes, from `NW_XARDAS_TOWER_03` to `NW_XARDAS_TOWER_IN1_28`. Every request ended with `target_reached` and `input_released:true`; segment movement ranged from 91 to 1,492 world units. This confirms that route and the hook, not arbitrary world traversability.
- `vob_search` scanned 23,605 nodes and found a nearby `oCMobInter`; the response was neither time-limited nor truncated. `monitor` collected 24 samples in 5.956 s, ended at `sample_limit`, and detected no stall.
- `npc_interact` for Xardas at 191.8 units returned `submitted`, `result_confirmed:false`. After `EV_ASK` was sent to the NPC event queue, dialogue remained inactive, there were no choices, and the NPC AI remained in `ZS_READ_BOOKSTAND`; a `talkOther` link alone does not confirm a conversation.
- An agent-owned save in `savegame5` was loaded and `ITPL_MUSHROOM_01` (`vob_id=w2-v4`) was found. `player_walk_to` moved from `[31540.902, 4563.460, -19188.496]` to `[31303.682, 4555.930, -19148.369]`: `distance_moved=240.708`, 28 AI frames, 945 ms, `reason=target_reached`, `input_released=true`. `item_pickup` returned `submitted`; a later `inventory_list` confirmed `Dunkelpilz` (`amount:1`). The post-pickup state was not saved.
- `vob_interact` on a nearby piece of furniture returned `interaction_unavailable` because the engine rejected `CanInteractWith`. `inventory_use` was not tested.
- Snapshot comparison, creation/reload of a separate test save, and a short movement test from other runs belong to build F087 and remain historical; they are not attributed to the new hash.

### Limitations and measurement

- The NPC conversation did not start in this scenario despite range, line of sight, and an `EV_ASK` submission. A `talkOther` state does not prove a dialogue. `vob_interact` depends on the engine's decision. `inventory_use` and plugin lateral movement have no runtime confirmation on DLL 0A74.
- Screenshot capture was checked in an earlier iteration whose code path was identical. No comparable CPU/memory benchmark was collected for DLL 0A74: an attempted process counter read returned a zero CPU delta and was discarded as unreliable. Earlier process measurements on F087 are historical only and include the game, renderer, and client.

### Testbed restoration

After verification, the Gothic process started for the test was closed; the final check found no Gothic or GothicStarter process from the testbed. The default config and baseline v0.2.0 testbed DLL were restored (SHA-256 `B28E10A4441DA8DE7687C60AF2E99B27B1B7F3B0A8F21E063A737032216D4CC4`). All 12 files in saves `savegame1` and `savegame5` retained their original sizes and SHA-256 values; no game save was written. No testbed file belongs in the repository or package.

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
