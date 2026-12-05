[🇵🇱 Polski](RELEASE-NOTES.md#polski-v040) | [🇬🇧 English](RELEASE-NOTES.en.md#english-v040)

<a id="english-v040"></a>
# ZenGin DevBridge v0.4.0 — local candidate

**Unpublished candidate · Windows x86 · protocol 1 · 79 API commands**

## Scope

- Retained all 57 v0.3.0 commands and added 22: `combat_state`, `damage_history`, `weapon_draw`, `weapon_sheath`, `combat_attack`, `combat_block`, `combat_dodge`, `combat_engage`, `combat_status`, `combat_cancel`, `inventory_equip`, `inventory_unequip`, `item_drop`, `trade_state`, `trade_items`, `trade_transfer`, `trade_commit`, `trade_cancel`, `mob_inspect`, `lock_state`, `trigger_search`, and `trigger_inspect`.
- Added a bounded local test-sequence runner and four generic fixtures. Mutating sequences require `-AllowMutations`; their steps cannot be automatically retried; assertions and conditions distinguish a tested-feature failure from a transport problem.
- Added `Invoke-DevBridgeRoute.ps1`, which combines a WayNet route with successive `player_walk_to` attempts, and passive `Watch-DevBridgeSession.ps1` monitoring for a selected process and plugin marker.
- The event buffer now reports the `oCNpc::OnDamage` hook, combat input attempts/results, and sampled inventory and equipment changes. Capacity is 32–2048 entries, default 256.
- New state-changing operations are gated by the disabled-by-default `allow_combat_control` or existing `allow_world_interactions` setting.

## Verification

- Current local x86 Release candidate: build `57170021`, SHA-256 `57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4`. Results from older DLLs are not attributed to this SHA.
- On the same exact DLL, equipment-change.pl.json passed 7/7 in 15,371 ms, confirming equip/draw/sheath/unequip and the final state. The local drop/pickup sequence passed 5/5 in 12,997 ms: one dagger was dropped (inventory 1→0), found as VOb w2-v2 at distance 107.300, then picked up (0→1), as confirmed by inventory reads. Search returned the expected item but was truncated after 22,144 of 23,695 nodes; it does not prove a complete world scan. All 60 save hashes were retained and no save was issued. The DLL and API command count did not change.
- On this exact DLL, Orlan's actual trade sequence passed 23/23 steps in 58,547 ms. The dagger sale was committed (inventory 1→0, gold 0→1), then one arrow was purchased (NPC stock 21→20, inventory 0→1, gold 1→0); `trade.transaction_confirmed`, a final read showing one arrow, and a follow-up ping confirmed the result. Owned slot 10 and all 60 existing saves remained unchanged. `oCNpc::BeamTo` (18,512.807 units) was used only to position the test setup near Orlan; the conversation and transactions followed the normal game path. This does not prove trade behavior for every merchant configuration.
- On exact DLL `57170021`, a real Gothic route `NW_XARDAS_TOWER_04`→`NW_XARDAS_TOWER_PATH_01` completed all 4/4 segments. After the client change, it ran without overriding `DurationMs`: 3,583.468 units of movement, 38,059 ms, final segment 10,940 ms, HP 40/40, all input released. An earlier attempt with 8,000 ms on the same route stopped on the final segment with `movement_timeout`, 514.589 units from the target; at 15,000 ms the first controlled run's final segment took 11,022 ms. Automated route-helper validation passed 7/7. Event filtering, capacity-32 overflow (7 dropped, 32 retained), search for 130 triggers/2 movers, Xardas inspection, and passive trigger/mover inspections worked. No trigger/mover activation or AI transition was confirmed. This is the current-build evidence; trade, CodeMaster, and other runtime results below are explicitly attributed to earlier builds `8D79A7F7` or `6DAC53FE`.
- On the earlier build `8D79A7F7`, passive CodeMaster inspection in Gothic returned three configured switches with resolved VOb references, activation count 0, a correct event filter, and overflow of 7 records at capacity 32. No trigger or mover was activated. Orlan's trade sequence on that SHA passed 23/23 in 55,243 ms: the dagger sale changed inventory 1→0 and gold 0→1; the arrow purchase changed NPC stock 21→20, inventory 0→1, and gold 1→0; a transaction event and follow-up ping confirmed the result. The other runtime results below are for build `6DAC53FE` and are not attributed to the current SHA.
- Actual B/F runtime on test slot 10: the Orlan sequence passed 23/23 (69,111 ms); dagger sale committed (inventory 1→0, gold 0→1), arrow purchase committed (NPC stock 21→20, player 0→1, gold 1→0). `dialogue_advance` processed one AI frame, released input, and confirmed a text change. Separate runs on this DLL confirmed `item_drop`/`item_pickup` 1→0→1 and the 7/7 equip/draw/sheath/unequip cycle. No game save was changed.
- Actual E runtime: an 18/18 WayNet route reached the touchplate, normal `GAME_ACTION` interaction confirmed switch state 0/0→1/1, and its linked mover completed `closed`→`open`, keyframe 0→1. One `world.mover_callback` was recorded; `world.trigger_callback` did not occur in this scenario, and CodeMaster hooks are not considered runtime-confirmed.
- Actual G runtime: one multi-segment request reached 4/4 targets, with a player-state check after every segment; total movement was 3,478.447 units, without teleportation, damage, or combat. Route death-detection helper validation passed 3/3 (simulated death branches plus a healthy case).
- Actual D/C runtime: exact-type filtering and a capacity-32 event buffer were confirmed; after overflow, 32 entries remained, `dropped_total:44`, `overflow:true`. Two Xardas reads 9.5 s apart on this SHA showed a substate change from `(0) Ref:3` to `(9) Ref:3`, while action `ZS_READ_BOOKSTAND` remained constant and all 15 registered perception callbacks remained present. This confirms an observed state change within that routine, not a full AI history or target-perception history.
- Actual I/H runtime: fallback strafing moved the player 212.278 units left and 212.021 right; direction was correct, orientation restored, and input released. The watcher recorded 6 process samples, 6/6 correlated pings, and `exit_observed`. Lateral motion uses a heading/walk fallback; this does not confirm native `GAME_STRAFELEFT/RIGHT` input.
- Automated checks on current source: routing of 79/79 command names, mock 8/8 groups, sequence-runner validation, and route-helper validation passed; these do not constitute semantic execution of all commands in the engine. A controller-timeout sequence on 6DAC passed 5/5, with input release, a post-check, and a follow-up ping. A separate v0.3.0 runtime compatibility regression on 6DAC passed 7/7 checks: `ping`, `vob`, `raycast`, `raycast_batch`, `surface_grid`, `camera_get`, and `camera_restore`.
- No comparable benchmark was taken for this DLL. The existing local ZIP contains an older DLL and is not a verified package for `57170021`. The candidate is unpublished.

## Historical results — build 72DABD

- Historical local Windows x86 DLL build 72DABD: SHA-256 `72DABDDF982F1CD277BAD4E40D3E4CEB6A0F150433157440F154A6CE280BE303`.

On historical DLL 72DABD, SHA-256 72DABDDF982F1CD277BAD4E40D3E4CEB6A0F150433157440F154A6CE280BE303, isolated controller runtime defeated YGOBBO_GREEN: four confirmed OnDamage events of 5 HP reduced the target from 20 to 0 HP. The run recorded 5 attack attempts, reason:target_dead, 5,662 ms, player health 40/40, input_released:true, and a working follow-up ping. This run made no block attempt. The event buffer returned IDs 1–22 at capacity 512, dropped_total:0, overflow:false.
A separate guard test on earlier DLL 75065B363D216C4F2DBF628E4E42A69C35FD91D2821D037D3AF5F83D39EEC792 started at close range: it submitted 47 GAME_PARADE pulses and 47 EV_PARADE messages, observed 382 target attack frames while defending and 276 within guard range, and the player stayed at 40/40 HP. No hit was recorded as resolving during defense, so this shows state overlap but does not confirm damage reduction. A separate close-start guard test was run on 72DABD: 0 attack attempts, 2 block attempts, 12 GAME_PARADE pulses and 12 EV_PARADE messages, with 185 target attack frames while defending and 143 within guard range. During the second attempt, move 13 occurred at distance 135.3 with player_defending:true; player HP remained 40/40, but no hit or HP change was recorded, and the controller ended as no_progress after 12,058 ms. Input was released and the next ping succeeded. The block effect remains unresolved.
- The last mock before the AI-frame observation hook changed passed routing for all 79 names and selected checks for payloads, JSON types, slot confirmation, deadlines, and cancellation. The mock has not been rerun since that hook change. Backward-compatibility, client-lock, runner-validation, watcher, and snapshot-comparison tests passed in earlier runs. The seven-step read-only `diagnostic-smoke.json` sequence passed in running Gothic.
- This is not semantic execution of all 79 commands in the engine. The diagnostic sequence checked `ping`, `game_state`, `player_state`, `npc_search`, `combat_state`, `trigger_search`, and `trade_state`, among other response assertions.
- An earlier `combat_engage` test against Sheep (`target_vob_id` `w2-v11`) ended with `no_progress`, made 0 attack attempts, and dealt no damage; the player had no equipped weapon and remained at 40/40 HP. On build 46A467 in isolated Gothic (NEWWORLD, owned slot 10, dagger equipped and drawn), `combat_engage` defeated `YGOBBO_GREEN` in 3,602 ms: three `oCNpc::OnDamage` hits lowered target HP 20→15→10→0; result `completed`, `reason=target_dead`, `dead:true`, `input_released:true`, player 40→40 HP and no damage received. A second run on the same build stopped before defeating the target with `minimum_player_health_reached` (target 20→5, player 40→25, 15 attack attempts, 3 hits, input released); the Goblin dealt a further 5 HP after the controller finished. Five observations of defending state did not coincide with any hit resolving as `victim_defending_at_resolution:true`; the successful run did not attempt a block.
- On the earlier build 1108FAC1, `combat_engage` reported `waiting_for_player_recovery` in 3 of 20 status reads, then resumed and defeated the target after 10,198 ms: four 5 HP hits in six attempts; `reason=target_dead`, 118 AI frames, player at 40/40 HP, and `input_released:true`.
- An earlier route-helper test on build 019F6C38 planned three waypoints. The approach to the start waypoint ended with `movement_stalled` after 3,832 ms and 279 AI frames; the player moved 1,308.903 units, remained 824.239 units from the target, and reported `input_released:true`. A later read showed the player dead (0/40 HP) after an attack by `YGOBBO_GREEN`. The test was not repeated in this dangerous area.
- On earlier DLL 50550C81, `combat_engage` defeated the target after 6,991 ms: four hits in four attempts, 100 AI frames, HP 20→0; the player ended at 40/40 HP, took no damage, and input was released. `waiting_for_player_recovery` appeared in 1/15 samples. Historical build D3941B21 processed direct `combat_block` as `GAME_PARADE` but did not observe a defending state; a later hit resolved with `victim_defending_at_resolution:false`. On earlier DLL 5AD6FBB1, the controller dealt 5 HP to the Goblin (20→15), submitted 25 `EV_PARADE` messages, and observed `isDefending` for 160 frames; the opponent did not hit during that guard. Historical DLL 57514702 detected PREHIT: at 160.979 units the player was outside the 160-unit guard limit; 126 ms later, at 148.414, the `before_engine_ai` hook sent 11 `EV_PARADE` messages; `isDefending/PARADE` lasted 177 frames with no hit resolving during the guard. The controller made 1 attempt and landed 0 hits; Goblin remained at 20/20 HP, player at 40/40 HP. It ended after 4,648 ms with `max_attack_attempts` and `input_released:true`; a later `ping` succeeded. That build confirms early detection, submission, and a defending state, but not damage reduction or defeat. Avoiding a specific attack remains unconfirmed. Equipment, trade, locks, triggers, and buffer overflow have not been retested on that build; no comparable benchmark was taken. Earlier builds provide partial runtime confirmation for equipment and trade. Sale rollback requires enough player gold for the reverse transfer. There is no lockpick action; direct trigger activation is not implemented.
- In the latest combat run, all 66 isolated testbed save files retained their SHA-256 values; none was created, overwritten, or deleted. The testbed was restored to its baseline DLL and configuration, with no active process.

## Known limitations

- The combat controller is a bounded state machine, not an autonomous player. It does not create or select weapons, pathfind, automatically dodge, and may finish without an attack attempt.
- `trade_state` reports the active trade view; dedicated commands list rows, stage a transfer, commit it, or attempt to roll it back. Rollback requires the reverse transfer to be possible. `lock_state` does not reveal the lockpick sequence or open the lock. `mob_inspect` is diagnostic.
- `trigger_search` and `trigger_inspect` are passive. Activation history and dynamic script links are unavailable.
- `oCNpc::OnDamage` events confirm HP loss, while other categories are sampled or describe a submitted request; absence of an event does not prove that nothing happened.
- The route helper inherits `player_walk_to` limitations: it does not avoid obstacles or threats, and a graph route does not prove physical traversability. A historical attempt on build `019F6C38` ended with the player dying; the healthy 4/4 route on `57170021` did not test death, stuck movement, or obstacles.
- No benchmark was taken for the final DLL. Older measurements are not attributed to this build.

## Candidate files

- The existing local ZIP `release/ZenGinDevBridge-0.4.0-win32.zip` contains an older DLL with SHA-256 `019F6C38602576D2A78E49FB0FDB154C7B819C5A89EEF664E2639A1B1AEDEFB9`; it is not a verified package for current candidate `57170021` and must be rebuilt and verified.
- The current ZIP SHA-256 is `95F66127D3688618E283DBB949631D7053C43D413E57956DE7B68015673E8C9E`; `release/SHA256SUMS-v0.4.0.txt` still describes the older archive and must be refreshed after acceptance.
- The current candidate has not been published, has no `v0.4.0` tag or public package, and has not been deployed to GO3 or GO3 DEV.

---

# Historical public release v0.3.0

**Pre-release · Windows x86 · protocol 1**

## Changes

- The API grew from 31 to 57 commands while preserving existing request formats and protocol 1.
- New areas include game state and menus, safe save inspection and operations, dialogue and its history, world and inventory interactions, and a bounded runtime event buffer.
- State-changing operations require separate permissions, disabled by default. Loading and overwriting saves require slot confirmation.
- The package contains all 29 required files: the DLL, PowerShell client, PL/EN documentation, utility scripts, and all license notices. The game, testbed, and test saves are not included.

## Verification

- SHA-256 of the verified DLL: `8B7D9904828F206A2895F5B6B423F59D9025E41A91207612EB29261F863539DA`. It was not rebuilt for release preparation.
- The DLL ran in isolated Gothic II 2.6 (fix) with Union 1.0M. The bundled client confirmed communication and `ping` reporting version `0.3.0` and protocol `1`; checks covered menus, operations on test-owned saves, a conversation with Xardas, and control restoration after dialogue.
- The bed interaction used ordinary `GAME_ACTION` input through the player AI hook. Diagnostics confirmed a body-state change and binding to the object; the sleep-choice menu is currently classified as a view associated with `PC_HERO`.
- The automated client and mock-routing test passed all 57 command names, payload fields, JSON types, slot confirmation, deadline, cancellation, and a subsequent `ping`. This is not semantic execution of all 57 commands in the engine. Seven client compatibility checks and the client-lock concurrency test also passed.
- A 22-segment WayNet route was tested on earlier DLL 0A74; it was not repeated on the final DLL. No benchmark was taken for the final build.

## Limitations

- Lateral control remains experimental. `player_walk_to` does not avoid obstacles; a computed route or completed request alone does not confirm traversability.
- Dialogue detection does not yet reliably distinguish the sleep-choice view from an NPC dialogue view.
- Event support is partial: the buffer reports observed world, player, pause, menu, dialogue, save/load changes, and interaction attempts. It does not reliably track all NPC deaths and damage, triggers, mover changes, or journal changes.
- Scans have bounded time budgets, mover inspection is passive, and non-empty VOb hierarchies were not confirmed in the tested scene.
- Earlier performance samples describe older DLLs and do not characterize v0.3.0.

## Release files

- [Download the Windows x86 package](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.3.0/ZenGinDevBridge-0.3.0-win32.zip)
- [SHA-256 checksums](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.3.0/SHA256SUMS-v0.3.0.txt)
- [v0.3.0 release page](https://github.com/Scammers7531/ZenGin-DevBridge/releases/tag/v0.3.0)
