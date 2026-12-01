[🇵🇱 Polski](TESTBED-STATUS.md) | [🇬🇧 English](TESTBED-STATUS.en.md)

# Isolated Runtime Testbed

## v0.3.0 candidate — final local build E356, unpublished

The final local Windows x86 DLL has SHA-256 `E356C43677ADA84DB9992AB669EE85DDD7F0F84CF930E08FAC1F5B37D3595D91`. Loading from `build/testbed/System/Autorun` was confirmed in Gothic II 2.6 (fix) with Union 1.0M; `ping` reported version `0.3.0`, protocol `1`, and a ready world. Results below apply to this DLL unless stated otherwise.

### Actual NPC conversation

- The agent-owned checkpoint in `savegame7` was loaded through the menu and `save_load` API; no new game was started and no game was saved. The user's save in `savegame1` was not loaded during this final attempt.
- `npc_search` found Xardas (`NONE_100_XARDAS`, `w2-v2`) 164.25 units from the player. `npc_interact` supplied standard `GAME_ACTION` input through `oCAIHuman::DoAI` without calling script functions. `dialogue.interaction_confirmed` recorded one AI frame and `input_released:true`; `dialogue.started` then confirmed session `d1`.
- `dialogue_choices` returned four actual entries from the engine choice view. After a question was selected, the engine displayed three Xardas utterances; `dialogue_history` recorded them from `game_conversation_view`, with speaker `Xardas` and the same `dialogue_id`.
- Selecting `ENDE` was handled by the engine. After the short asynchronous shutdown, `dialogue_state` confirmed `active:false`, `game_state` returned an empty `control_blockers` list, and history contained `dialogue.ended` for `d1`. No synthetic utterance appeared after the dialogue ended.
- Current choices and text read from `DlgChoice` and the engine conversation view worked in this complete run. Rejection of stale and unavailable choice identifiers had been checked at an earlier candidate stage, but was not repeated in this final session after switching to the engine choice view.

### Object interaction

- `vob_search` scanned 23,688 VObs without a time limit and found 17 interactive mobs within 1,800 units. The nearest `oCMobInter` was `w2-v3`, visual `BOOK_NW_CITY_CUPBOARD_01.ASC`, at 221.08 units.
- `vob_interact` on that target returned `interaction_unavailable`: the engine's `CanInteractWith` check refused the interaction. The code did not send `EV_USEMOB` and did not change the object's state. A successful object interaction was not confirmed in this scene.
- An attempt to load another save after the menu was closed returned `menu_unavailable` from `menu_select`; it did not change game or save state. The attempt was not repeated by starting a new game automatically.

### Other limitations

- Plugin lateral movement remains experimental. No new performance measurement was taken on final build E356; results from 0A74 below are historical and do not describe this DLL.
- The full 57-command suite and save/load regression were not repeated in this final attempt. Those results are from earlier build 0A74 and remain historical.

### Testbed restoration

After final verification, the default configuration and plugin files were restored from the pre-test copies. The test checkpoint was retained. User-save manifests were checked against the pre-test copies. Testbed processes were closed; details of the checks are in the local progress log outside the public repository.

Verification date: 2026-12-01

## Earlier v0.3.0 candidate stage — local build 0A74, historical results

The latest local candidate DLL reports version `0.3.0` and protocol `1`; SHA-256: `0A74B8CFEA964E71D9DE3BFE4293B21CAAA03DED559AA3FFA2BC9AA2A5EE1A82`. It is unpublished. All game files, saves, and results remain in the isolated `build/testbed`.

### API, client, and in-game results

- Protocol and client tests passed for all 31 existing and 26 new command names, JSON value types, request deadlines, cancellation, and a subsequent `ping`.
- On this DLL, tests confirmed `ping` v0.3.0/protocol 1, the German menu, and stable navigation through `MENUITEM_MAIN_SAVEGAME_LOAD` to `MENU_SAVEGAME_LOAD`. The list showed slot 1 as `DevBridge-Control-Test`; `save_load` confirmed `NEWWORLD`, a living player (40/40 HP), no active dialogue, and no control blockers. No new game was selected and no save was written.
- `menu_back` in `MENU_SAVEGAME_LOAD` returned `engine_handled:true`; the next `menu_state` confirmed the transition to `MENU_MAIN`.
- The movement hook worked on this DLL: actual game input took the player through 22 consecutive WayNet nodes, from `NW_XARDAS_TOWER_03` to `NW_XARDAS_TOWER_IN1_28`. Every request ended with `target_reached` and `input_released:true`; segment movement ranged from 91 to 1,492 world units. This confirms that route and the hook, not arbitrary world traversability.
- `vob_search` scanned 23,693 nodes; the full response was neither time-limited nor truncated. `monitor` collected 24 samples in 5.956 s, ended at `sample_limit`, and detected no stall.
- `npc_interact` for Xardas at 191.8 units returned `submitted`, `result_confirmed:false`. After `EV_ASK` was sent to the NPC event queue, dialogue remained inactive, there were no choices, and the NPC AI remained in `ZS_READ_BOOKSTAND`; a `talkOther` link alone does not confirm a conversation.
- An agent-owned save in `savegame5` was loaded and `ITPL_MUSHROOM_01` (`vob_id=w2-v14`) was found. `player_walk_to` moved from `[31540.902, 4563.521, -19188.496]` to `[31305.279, 4555.894, -19148.766]`: `distance_moved=239.071`, 28 AI frames, 941 ms, `reason=target_reached`, `input_released=true`. `item_pickup` returned `submitted`; a later `inventory_list` confirmed `Dunkelpilz` (`amount:1`).
- `inventory_use` with only `instance_id=7019` returned `engine_accepted:true`; the next `inventory_list` confirmed an empty inventory. A request specifying `name_id=ITPL_MUSHROOM_01` was rejected because the item's reported `name_id` was empty. `journal_read` returned one active quest entry. The changed state was not saved.
- On this save, `npc_search` found 11 NPCs: animals and hostile creatures were nearest to the player, and Xardas was 4,452 units away. No nearby NPC had an available conversation; no dialogue was forced. `vob_interact` on the tested nearby piece of furniture returned `interaction_unavailable` because the engine rejected `CanInteractWith`.
- On final DLL 0A74, an agent-owned test save was created in the empty `savegame6` slot (`DB v0.3.0 0A74 roundtrip`). After saving, the player moved 261.793 units (`player_move forward`, 61 AI frames, 1,010 ms, `input_released:true`). The save was then loaded from the main menu and the pre-save snapshot was compared with the post-load snapshot: `matched`, 125 matches, 0 differences, 0 unavailable fields, and 12 satisfied expectations. Dynamic fields such as NPC positions and velocity were ignored. The comparison confirmed restoration of world `NEWWORLD`, player position within 1 unit, 40/40 HP, an empty inventory, one journal entry, collision support, and no active dialogue. The user's save in `savegame1` was not changed.

### Limitations and measurement

- The NPC conversation did not start: in the Xardas attempt, `talkOther` did not lead to an active dialogue, and the separate save had no nearby NPC with an available conversation. `vob_interact` depends on the engine's decision and was rejected in the tested case. Plugin lateral movement has no runtime confirmation on DLL 0A74.
- Screenshot capture was checked in an earlier iteration whose code path was identical. One paired sample was taken in the main menu after a 30-second warmup: without the DLL, the Gothic process used 2.203 s CPU over 30.005 s (7.34% of one logical core); with DLL 0A74, it used 2.375 s over 30.002 s (7.92%). The increase was 0.172 s CPU per 30 s, or 0.58 percentage points of one core. Private bytes changed from 218,611,712 to 218,456,064 without the DLL, and from 224,100,352 to 223,866,880 with it; the final value with the DLL was 5,410,816 bytes higher. This is a single whole-game process sample in the menu; it does not isolate plugin cost or measure active monitoring. An earlier, unwarmed pair was discarded because game initialization was still changing memory. Older F087 measurements remain historical.

### Testbed restoration

After verification, the Gothic process started for the test was closed; the final check found no Gothic or GothicStarter process from the testbed. The default config and baseline v0.2.0 testbed DLL were restored (SHA-256 `B28E10A4441DA8DE7687C60AF2E99B27B1B7F3B0A8F21E063A737032216D4CC4`). All 30 files in saves `savegame1`–`savegame5` retained their original sizes and SHA-256 values. The agent-owned test save in `savegame6` was intentionally retained locally. No testbed file belongs in the repository or package.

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
