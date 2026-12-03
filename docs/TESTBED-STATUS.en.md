[🇵🇱 Polski](TESTBED-STATUS.md) | [🇬🇧 English](TESTBED-STATUS.en.md)

# Isolated Runtime Testbed
## Current v0.4.0 candidate — build 57514702 (unpublished)

The current x86 DLL has SHA-256 57514702A7FE11752674D31BD7E1EF5CDA114A4BBD9CAA76570CB25D23A0086C. In isolated Gothic, the target hook observed PREHIT before and after the AI frame. When the Goblin entered guard range, the controller submitted 11 EV_PARADE messages; isDefending/PARADE lasted 177 frames. The player remained at 40/40 HP and the Goblin at 20/20; no hit resolved during the guard window, so damage reduction is unconfirmed. The controller ended after 4,648 ms with reason:max_attack_attempts, input_released:true, and a successful follow-up ping. Goblin defeat was confirmed on earlier DLL 5AD6FBB1, not on this SHA.

The source mock test passed routing for 79/79 command names, selected payload fields and JSON types, slot confirmation, deadlines, and cancellation; this is not semantic command execution in the engine. The mock test was not repeated after the current AI-hook changes.

The local v0.4.0 ZIP still contains the earlier 019F6C38 DLL and does not match candidate 57514702. The candidate remains local, with no tag or public package. The testbed was restored to its baseline DLL and configuration, all 66 save files remained unchanged, and no testbed process remained.

## Historical v0.4.0 candidate — build 019F6C38

The earlier candidate Windows x86 DLL had SHA-256 `019F6C38602576D2A78E49FB0FDB154C7B819C5A89EEF664E2639A1B1AEDEFB9`. This section records tests on historical build 019F6C38; it does not describe the current 57514702 candidate.

### Automated and diagnostic tests

- The mock-routing and client test accepted all 75 command names, their dispatch, payload fields, and JSON types. Client-lock, session-watcher, snapshot-comparison, and sequence-validation tests also passed; seven client compatibility checks and ten runtime-smoke checks completed successfully.
- The `diagnostic-smoke.json` sequence passed in running Gothic: 7/7 reads, including `ping`, `game_state`, `player_state`, `npc_search`, `combat_state`, `trigger_search`, and `trade_state` outside an active trade. The engine did not semantically execute all 75 commands.
- `combat_state` returned `null` for an unknown weapon mode instead of a misleading `false`. `trade_state` outside an active trade conversation did not read inactive, uninitialized state. The event buffer recorded actual player damage.

### Failed control attempts and limitations

- `combat_engage` against a sheep with 10 HP ended with `no_progress`, `attack_attempts:0`, and `confirmed_player_hits:0`; the player had no equipped weapon. No hit, block, dodge, or target defeat was confirmed.
- The route helper passed its planning and rejection-without-explicit-authorization checks. An execution attempt in the testbed did not reach the first waypoint: the segment ended with `movement_stalled` after the player moved 1,308.903 units. A hostile `YGOBBO_GREEN` was nearby; the event log recorded eight hits of 5 HP and the player's death. This is not a successful traversability test. The attempt was not repeated in that hostile area.
- The attempt did not save the game; the 54-file save manifest retained its sizes and SHA-256 values. The game session was closed. Route movement remains unconfirmed on this build, obstacle avoidance is absent, and lateral control is experimental.
- No performance measurement was taken for the final DLL. Successful trade, combat, equip, and drop operations were not runtime-tested. The candidate remains local and unpublished.
- Package installation test: the DLL and PowerShell client were extracted only from the v0.4.0 ZIP; the installed library hash matches `019F6C38602576D2A78E49FB0FDB154C7B819C5A89EEF664E2639A1B1AEDEFB9`. The ZIP client returned `ping` v0.4.0/protocol 1, read menu and save-slot lists, then loaded the existing `DevBridge-Control-Test` (`savegame1`) through `Spiel laden`. No new game was started and no game state was saved.
- After loading, reads from the ZIP client confirmed `NEWWORLD`, active gameplay, a living player at 40/40 HP with no dialogue or control blockers, 10 `npc_search` results, 130 `trigger_search` objects, an inactive `trade_state` with inactive fields set to `null`, and `weapon_drawn_estimate:null` for an unknown weapon mode.
- After the test closed, the testbed DLL (`3A05247FEB18F6C282E61CC7B3DBC7420511B59035ED8317E924703259CA871A`) and config (`A3B4D36DB6200015C6A92FFAC648515493D9D65AFBFFE14726789942AD2FA87C`) were restored. The final check found 0 active testbed processes and 0 differences across the 54 save-manifest files.

## v0.3.0 release verification — final DLL 8B7D9904

The final Windows x86 DLL has SHA-256 `8B7D9904828F206A2895F5B6B423F59D9025E41A91207612EB29261F863539DA`. Loading from `System/Autorun` in the isolated testbed was confirmed in Gothic II 2.6 (fix) with Union 1.0M; `ping` reported version `0.3.0` and protocol `1`. No comparable performance measurement was taken for this build.

### Loading and reaching the test point

- In the isolated testbed, started profile `GothicGame.ini` and loaded the prepared checkpoint through `Spiel laden` and the API; `save_load` completed for world `NEWWORLD`. No new game was started and no existing save was overwritten.
- A 22-segment WayNet route (8,897.69 units, every segment `target_reached` and `input_released:true`) was tested on earlier DLL 0A74. It was not repeated on final DLL 8B7D9904 and must not be treated as a movement result for the final file.
- `npc_search` found Xardas (`NONE_100_XARDAS`) within normal interaction reach. The interaction started from normal range; the prepared checkpoint remained unchanged.

### Actual NPC conversation

- `npc_interact` started a real conversation with Xardas through standard `GAME_ACTION` input processed by `oCAIHuman::DoAI`. `dialogue.interaction_confirmed` recorded one AI frame and `input_released:true`; `dialogue.started` confirmed active session `d1`. No script functions were called and no story conditions were bypassed.
- `dialogue_choices` read current engine-view choices. Two responses were selected, and Xardas's text was read from `game_conversation_view`. A nonexistent identifier and an identifier from the previous view were rejected as `stale_dialogue_choice`.
- `dialogue_history` recorded the start, choices, utterances, and end of the session. Selected player responses were not recorded again as NPC utterances. Selecting `ENDE` ended the session; `dialogue_state` reported `active:false`, and `game_state` returned an empty `control_blockers` list with normal control available.

### Actual object interaction

- `vob_interact` succeeded on a bed (`w2-v126`, visual `BEDHIGH_NW_NORMAL_01.ASC`). The `world.vob_interaction_confirmed` event showed the player's body state changing from 0 to 12 and binding to the object (`npcsCurrent` 0→1, `player_bound_to_mob:true`). The bed's numeric state remained 0; the plugin did not force object state.
- The plugin focused the target and supplied `GAME_ACTION` for one frame through the normal player AI hook, then released input. This follows the engine path used by ordinary player action; a separate manual keyboard attempt at that same bed was not performed in this session.
- The bed displayed a sleep-time choice menu. Current diagnostics exposed it through the dialogue API as a view associated with `PC_HERO`; selecting `ENDE` closed the view. `game_state` confirmed normal control was restored. This is a known view-classification limitation, not evidence of an NPC conversation.
- An earlier attempt on a cupboard returned `interaction_unavailable` because `CanInteractWith` refused that target in that state. It did not show that all VOb interactions are unavailable; the successful bed attempt confirms normal object handling.

### Regression and limitations

- The final protocol test used the client from the final ZIP and source-based mock routing: all 31 earlier and 26 new command names passed, together with payload, JSON-type, slot-confirmation, deadline, cancellation, and subsequent-`ping` checks. Seven compatibility checks passed with the bundled ZIP client. This is not semantic execution of all 57 commands in the game.
- The package was extracted into the testbed, and both its DLL and client were installed from that ZIP; their DLL hashes matched. With that installation, checks covered `ping`, the main and load menus, save-slot listing, loading the agent-owned checkpoint, creating and reading a save in an empty slot, and a real Xardas dialogue ending with control restored. Existing saves were unchanged.
- The earlier archive contained 29 files and the interim archive 24: the interim ZIP omitted six scripts, including `New-DevBridgeStateSnapshot.ps1` and `Compare-DevBridgeSnapshots.ps1`, which the API documents; it added `RELEASE-NOTES.md`. The v0.3.0 distribution package has 29 files, includes seven test utilities documented or useful to testbed users, and contains all seven license texts. `Invoke-MockProtocolTests.ps1` is excluded because it requires `src/*.ipp`; the documentation says to run it from a full source checkout.
- An audit checkpoint was created in an empty test-owned save slot and remains local in the testbed. It is not in the ZIP or repository.
- Plugin lateral movement remains experimental. No performance measurement is attributed to DLL 8B7D9904; samples from DLL 0A74 below are historical.

### Testbed restoration

After a normal close attempt did not exit Gothic within six seconds, the PID and full path were checked and only the Gothic and GothicStarter processes started from the testbed were closed; the final check found no active testbed process. The default configuration (SHA-256 `A3B4D36DB6200015C6A92FFAC648515493D9D65AFBFFE14726789942AD2FA87C`) and baseline `System/Autorun` DLL (SHA-256 `3A05247FEB18F6C282E61CC7B3DBC7420511B59035ED8317E924703259CA871A`) were restored. The `saves/current` directory was also restored. All 48 files in the pre-test manifest across `current` and slots `savegame1`–`savegame7` match their original SHA-256 values. The audit checkpoint remains local in the testbed; game files, saves, and logs are not part of the repository or package.

Verification date: 2026-12-01
## Historical v0.3.0 development stage — build 0A74

The DLL from this earlier candidate stage reports version `0.3.0` and protocol `1`; SHA-256: `0A74B8CFEA964E71D9DE3BFE4293B21CAAA03DED559AA3FFA2BC9AA2A5EE1A82`. The results below describe an earlier development stage. Game files, saves, and runtime tests remain in the isolated environment.

### API, client, and in-game results

- Protocol and client tests passed for all 31 existing and 26 new command names, JSON value types, request deadlines, cancellation, and a subsequent `ping`.
- On this DLL, tests confirmed `ping` v0.3.0/protocol 1, the German menu, and stable navigation through `MENUITEM_MAIN_SAVEGAME_LOAD` to `MENU_SAVEGAME_LOAD`. The list showed slot 1 as a test checkpoint; `save_load` confirmed `NEWWORLD`, a living player (40/40 HP), no active dialogue, and no control blockers. No new game was selected and no save was written.
- `menu_back` in `MENU_SAVEGAME_LOAD` returned `engine_handled:true`; the next `menu_state` confirmed the transition to `MENU_MAIN`.
- The movement hook worked on this DLL: actual game input took the player through 22 consecutive WayNet nodes, from `NW_XARDAS_TOWER_03` to `NW_XARDAS_TOWER_IN1_28`. Every request ended with `target_reached` and `input_released:true`; segment movement ranged from 91 to 1,492 world units. This confirms that route and the hook, not arbitrary world traversability.
- `vob_search` scanned 23,693 nodes; the full response was neither time-limited nor truncated. `monitor` collected 24 samples in 5.956 s, ended at `sample_limit`, and detected no stall.
- `npc_interact` for Xardas at 191.8 units returned `submitted`, `result_confirmed:false`. After `EV_ASK` was sent to the NPC event queue, dialogue remained inactive, there were no choices, and the NPC AI remained in `ZS_READ_BOOKSTAND`; a `talkOther` link alone does not confirm a conversation.
- An agent-owned save in `savegame5` was loaded and `ITPL_MUSHROOM_01` (`vob_id=w2-v14`) was found. `player_walk_to` moved from `[31540.902, 4563.521, -19188.496]` to `[31305.279, 4555.894, -19148.766]`: `distance_moved=239.071`, 28 AI frames, 941 ms, `reason=target_reached`, `input_released=true`. `item_pickup` returned `submitted`; a later `inventory_list` confirmed `Dunkelpilz` (`amount:1`).
- `inventory_use` with only `instance_id=7019` returned `engine_accepted:true`; the next `inventory_list` confirmed an empty inventory. A request specifying `name_id=ITPL_MUSHROOM_01` was rejected because the item's reported `name_id` was empty. `journal_read` returned one active quest entry. The changed state was not saved.
- On this save, `npc_search` found 11 NPCs: animals and hostile creatures were nearest to the player, and Xardas was 4,452 units away. No nearby NPC had an available conversation; no dialogue was forced. `vob_interact` on the tested nearby piece of furniture returned `interaction_unavailable` because the engine rejected `CanInteractWith`.
- On final DLL 0A74, an agent-owned test save was created in the empty `savegame6` slot (test save). After saving, the player moved 261.793 units (`player_move forward`, 61 AI frames, 1,010 ms, `input_released:true`). The save was then loaded from the main menu and the pre-save snapshot was compared with the post-load snapshot: `matched`, 125 matches, 0 differences, 0 unavailable fields, and 12 satisfied expectations. Dynamic fields such as NPC positions and velocity were ignored. The comparison confirmed restoration of world `NEWWORLD`, player position within 1 unit, 40/40 HP, an empty inventory, one journal entry, collision support, and no active dialogue. The user's save in `savegame1` was not changed.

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

The test ran in an actually running Gothic II 2.6 (fix) game with Union 1.0M. The DLL was copied only into the testbed `System/Autorun` directory; the previous library was preserved in a local backup. The plugin reported `plugin_version: 0.1.1`, `protocol_version: 1`, and `world_ready: true`.

Regression checks passed for `ping`, `vob` on `PC_HERO`, `raycast`, `camera_get`, `camera_restore` with no active override, and a 3×3 `surface_grid` (9 results). The testbed was returned to its default configuration, with `allow_camera_control` and `allow_scenario_start` disabled.

Daedalus symbol checks used existing game symbols plus one test symbol added only to the testbed. The scalar integer constant `TRUE` was read successfully by `scenario_status` (value 1). Using `TRUE` as the queue returned `configured_symbol_not_writable`. The instance symbol `PC_HERO` was rejected for both status and queue with `configured_symbol_type_mismatch`, before its value was read or written. The test request symbol first returned 0, changed to 123 after `scenario_start`, and was read back by `scenario_status`. This one-line Daedalus fixture remains only in the isolated testbed; it is not part of the repository or release package.

SHA-256 of the tested Windows x86 DLL:

`C4E8213AE394352550FF31709A83E6FEA8FC6118CCDA7435554BE47AB552644A`

## Local boundary

The Gothic II runtime copy is excluded by the repository-root `/build/` ignore rule. Game files remain local and are not part of the public source or release package.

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
## Module A — combat_dodge on build 46A467 (2026-12-03)

- Candidate x86 DLL: SHA-256 46A4678477FCF5799E9B244308143EE0E0CBF647537E15FDA47EEACDB78117B9. Isolated Gothic test, world NEWWORLD, owned slot 10 confirmed through the standard menu.
- combat_dodge sent GAME_DOWN; the player AI hook processed one frame and released input. During the short post-processing observation window, position changed by 3.501811 world units; movement_observed:true, player_damage_since_submission:false, effect_confirmed:true.
- This confirms backward movement. It does not confirm avoiding a specific attack: no attack-like fight move was observed at submission. A Goblin OnDamage event (fight_move_id 13) for 5 HP was recorded 2,330 ms later; player HP changed 40→35, victim_defending_at_resolution:false.
- The testbed was restored to its verified baseline DLL and configuration. All 66 save files remained unchanged; no testbed process remained.

## Module A — combat_engage on build 46A467 (2026-12-03)

- The test ran in isolated Gothic in NEWWORLD after loading owned slot 10 through the standard menu; the dagger was equipped and drawn. Candidate DLL SHA-256: `46A4678477FCF5799E9B244308143EE0E0CBF647537E15FDA47EEACDB78117B9`.
- The first bounded run (45 s, at most 20 attacks, player health floor 25) stopped after 19,751 ms with `reason=minimum_player_health_reached`: 15 attack attempts, 3 hits confirmed by `oCNpc::OnDamage`, Goblin 20→5 HP, player 40→25 HP, `input_released:true`. Five block attempts submitted 35 messages; `isDefending` was observed five times, but every resolved hit had `victim_defending_at_resolution:false`. A further 5 HP of damage (25→20) was recorded after the controller finished.
- In the next run (45 s, at most 24 attacks, player health floor 15), `combat_engage` defeated `YGOBBO_GREEN` in 3,602 ms: all 3/3 attempts hit, target HP fell 20→15→10→0 (the last hit dealt 10 HP), `dead:true`, `reason=target_dead`, `input_released:true`. The player retained 40/40 HP and took no damage. No block was attempted in this fight.
- This confirms Goblin defeat under these conditions, while the two attempts on the same build showed different outcomes. Block effectiveness and avoiding a specific incoming attack remain unconfirmed.
- The testbed was restored to its verified baseline DLL and configuration. All 66 save files remained unchanged; no testbed process remained active.

## Module A — recovery wait in `combat_engage` on build 1108FAC1 (2026-12-03)

- Candidate x86 SHA-256 `1108FAC1AFFC1E4D6256C6BB3D155C4093599354ACE3C0AF6D70403AB3A53F0A`; isolated Gothic in NEWWORLD; owned slot 10 loaded through the standard menu (`result_confirmed:true`), dagger equipped and drawn. `BeamTo` moved the player 1,203.426 units only to prepare the position before combat.
- `combat_engage` completed with `target_dead` after 10,198 ms and 118 AI frames. `YGOBBO_GREEN` w2-v3 died after four confirmed 5 HP hits (20→15→10→5→0) in six attempts. The player remained at 40/40 HP, took no damage, and `input_released:true`.
- Across 20 status samples the controller reported `waiting_for_player_recovery` three times, then returned to approach and attacks. Runtime confirms that the guard waited during a combat animation and allowed attacks to continue after recovery.
- One block attempt submitted seven parry messages and a defending state was observed once. Because the player took no damage, block effectiveness is undetermined. This run did not test dodging or damage after the controller ended.
- The testbed was restored to baseline DLL/config/System DLL hashes. All 66 save files remained unchanged; no testbed process remained.

## Module A — target defeat and block probes on historical build 50550C81 (2026-12-03)

- Candidate x86 DLL SHA-256 `50550C81BC341B2C195ABEF96BC17F487B6A18EA36CDAF964DF173225401CD9A`; isolated testbed, owned slot 10. `combat_engage` ended with `target_dead` after 6,991 ms and 100 AI frames: four confirmed hits in four attempts, target HP 20→0. The player remained at 40/40 HP, took no damage, and `input_released:true`. `waiting_for_player_recovery` appeared in 1/15 status samples.
- A repeated block window submitted 23 `EV_PARADE` messages over 2.5 s. Two opponent hits reduced player health from 40→30; both resolved with `victim_defending_at_resolution:false`, and no defending state was observed. Armed probes ended before a block submission was confirmed. Damage reduction from blocking is not confirmed.
- No game save was created or changed. The testbed was restored to baseline DLLs and configuration; all 66 saves retained their SHA-256 values, request and lock files were removed, and no testbed process remained.

## Module A — direct `combat_block` on previous build D3941B21 (2026-12-03)

- x86 DLL SHA-256 `D3941B2185BA579F1030182818B29ECDE5D1BB2A31027BC274161C853EB92EBF`; isolated Gothic in NEWWORLD, owned slot 10 loaded through the standard menu, dagger equipped and drawn. Preparatory `BeamTo` moved the player 1,332.455 units before combat; no teleport was used during combat.
- `combat_engage` with `stop_condition:first_hit` completed as `completed/first_hit`: 1 attempt, 1 confirmed hit, 419 ms, target `YGOBBO_GREEN` 20→5 HP (15 HP loss), player 40/40 HP, `input_released:true`.
- After a Goblin counterattack the player was at 35/40 HP. The observer read target fight move 12 (`PREHIT`) at 131.316 units and submitted `combat_block`. The initial response had `status:"submitted"`, `input:25` (`GAME_PARADE`); `combat_state.last_action` confirmed `status:"input_processed"`, 4 AI frames, `player_defending_observed:false`, no HP change during the action window, and `input_released:true`.
- The next `oCNpc::OnDamage` event confirmed a 5 HP Goblin hit (35→30), `attacker_fight_move_id:13`, and `victim_defending_at_resolution:false`. This confirms input handling and release, not effective blocking. `ping` worked after the action; `events_read` returned 13 events.
- Evidence: `build/_local-v0.4.0/combat-input-block-D3941B21-slot10-goblin`. PID 15332 (`D:\DevBridge\build\testbed\System\Gothic2.exe`) was closed after normal shutdown and directed Alt+F4 failed, after verifying PID and path. The testbed was restored to baseline Autorun DLL `3A05247FEB18F6C282E61CC7B3DBC7420511B59035ED8317E924703259CA871A`, config `A3B4D36DB6200015C6A92FFAC648515493D9D65AFBFFE14726789942AD2FA87C`, and System DLL `C8FD0166E418CF7BFC3058CD52D2C4008C48553932B3EC55B3696BBB6685C7FA`; all 66 saves were unchanged, request/lock files were absent, and no testbed process remained.

## Module A — armed auto-block on build 5AD6FBB1 (2026-12-03)

- Candidate x86 DLL SHA-256 `5AD6FBB1946162DE396E2F143547D0748CE8164DC27861B57BF3F6E3ACE692EC`; isolated Gothic in NEWWORLD, owned slot 10, dagger equipped and drawn. `BeamTo` moved the player 1,331.811 units only during pre-combat setup.
- The `max_attack_attempts:1` test confirmed that the controller no longer ended immediately after submitting the attack. It made 1 attempt and confirmed 1 hit; Goblin HP fell 20→15 (5 actual HP loss), player remained at 40/40 HP. It ended after 4,836 ms with `reason:max_attack_attempts` and `input_released:true`.
- Auto-guard submitted 25 `oCMsgAttack::EV_PARADE` messages during a 2.5 s window; `isDefending` and fight move `PARADE` were observed for 160 frames. The Goblin dealt no damage during the guard, so damage reduction was not confirmed.
- The follow-up `ping` succeeded. PID 18628 (`D:\DevBridge\build\testbed\System\Gothic2.exe`) was closed after verifying PID and path. The Autorun DLL, config, and System DLL were restored to verified baseline hashes; all 66 saves were unchanged, request/lock files were absent, and no testbed process remained. Evidence: `build/_local-v0.4.0/combat-auto-block-armed-floor25-5AD6FBB1-slot10-goblin`.

## Module A — early auto-block on build 57514702 (2026-12-03)

- x86 DLL SHA-256 57514702A7FE11752674D31BD7E1EF5CDA114A4BBD9CAA76570CB25D23A0086C; isolated Gothic, owned test slot, dagger equipped and drawn. BeamTo was used only to prepare the position before combat.
- The first PREHIT sample was outside guard range: distance 160.979 against a limit of 160. On the next before_engine_ai hook sample, distance was 148.414; the controller then sent oCMsgAttack::EV_PARADE, 126 ms after the first sample and before the target changed to its next fight move.
- The controller submitted 11 messages. isDefending/PARADE was observed for 177 frames. The player remained at 40/40 HP and the Goblin at 20/20; no damage event occurred during the guard. Result: 1 attack attempt, 0 player hits, reason:max_attack_attempts, 4,648 ms, input_released:true; the next ping worked. This confirms early submission and a defense state, not damage reduction.
- The testbed was restored to baseline DLLs and configuration; all 66 save files were unchanged and the testbed process count was 0. Target defeat was not confirmed on build 57514702.
