[🇵🇱 Polski](CHANGELOG.md) | [🇬🇧 English](CHANGELOG.en.md)

# Changelog

## v0.4.0 — local candidate (unpublished)

- A combat_dodge result reports player position and damage in an observation window of up to 250 ms after the frame is processed. effect_confirmed means movement over 1 world unit without damage in that window; it does not confirm that a specific attack was avoided.
- Separated dodging from parrying: `combat_dodge` now sends one backward movement frame with `GAME_DOWN` without `GAME_ACTION`. Input acceptance alone does not confirm that damage was avoided.
- `combat_engage` waits before another attempt when the player's fight move shows an attack, defense, or hit-recovery animation; `action_state:"waiting_for_player_recovery"` exposes this state, and waiting does not consume an attack attempt. Runtime on earlier DLL 50550C81 defeated the Goblin in four hits over four attempts, in 6.991 s and 100 AI frames; the player remained at 40/40 HP and input was released. Recovery appeared in 1/15 status samples.
- Direct `combat_block` and the combat controller now use `oCMsgAttack::EV_PARADE` again because `GAME_PARADE` did not enter a defending state in the previous runtime test. Current DLL 5AD6FBB1 observed `isDefending` for 160 frames after one attack, with 25 parry messages submitted. The attack limit now waits up to 2.5 s for the final attempt to resolve and for defense. The opponent did not hit during the observed defense window, so damage reduction remains unconfirmed.
- Expanded the API from 57 to 75 commands while preserving protocol 1 and existing request formats. Added combat and damage-history diagnostics, combat actions, the bounded `combat_engage` controller, trade and interactive-object state reads, trigger inspection, and equipment/drop operations.
- Added a local test-sequence runner with JSON validation, assertions, references to prior responses, time limits, and mutation gating unless `-AllowMutations` is supplied. The runner also supports trade commands; transfer, commit, and cancel are explicitly gated by `-AllowMutations`.
- Added the client-side `Invoke-DevBridgeRoute.ps1` to traverse a graph route segment by segment with explicit `-Execute -AllowControl`, a waypoint cap, and movement measurements. It does not provide physical pathfinding or obstacle avoidance.
- Extended `Watch-DevBridgeSession.ps1` with passive API request/response ID and deadline correlation, cancellation/timeout reporting, and optional log hints. `-ProbeApi` enables periodic read-only `ping` requests while respecting the client lock and existing requests; without it, the watcher remains passive. The 43D4 runtime test confirmed a matching-ID response with version 0.4.0 and `world_ready:true` in 575 ms, and detection of the tracked PID exiting. A `save_load` or ping timeout is reported as an API timeout, not a confirmed hang; the watcher does not control the process.
- Extended the event buffer with the `oCNpc::OnDamage` hook, combat action attempts and outcomes, and sampled inventory and equipment changes. Capacity is configurable from 32 to 2048 entries (default 256); event capture remains partial.
- While recording, successful `mob_inspect`/`lock_state`, `mover_inspect`, and `trigger_inspect` calls emit `world.mob_observed`, `world.mover_observed`, and `world.trigger_observed` in `result_observation` mode. `mob_inspect` reports a mob's configured trigger target and whether name resolution succeeded. These are on-demand snapshots; no API commands were added and there is no continuous monitoring.
- Added the disabled-by-default `allow_combat_control`. Direct trigger activation, lockpicking, complete NPC perception queues, and autonomous obstacle avoidance remain out of scope.
- Automated tests passed for routing and compatibility of all 75 command names, backward compatibility, client locking, runner validation, watcher tests, and snapshot comparison. In running Gothic the read-only sequence passed 7/7; a separate intentionally unsatisfied assertion returned the expected `FAIL`. This is not semantic execution of all commands in the engine.
- On the earlier 3A2E DLL (`3A2E0E89E05F7F3F9D9C20F1260D54E187FF4A2E3DB19BE637D5A54799D48113`), `combat_engage` defeated a Goblin: 20→0 HP through four confirmed hits in 22 attempts; the player survived at 25 HP from 40. On current DLL 43D4, the controller defeated `YGOBBO_GREEN` (20→0) in two hits and two attempts over 10.573 s; the player stayed at 40/40, `input_released:true`, and `oCNpc::OnDamage` confirmed 15 HP and 5 HP of damage. A separate `first_hit` test on 43D4 confirmed a 5 HP Goblin counterattack; after the controller ended, the opponent landed eight hits in total and killed the player (40→0). No damage record resolved with `victim_defending_at_resolution:true`, so block effectiveness remains unconfirmed. On 43D4, `combat-smoke.pl.json` passed 8/8: one dagger hit reduced SHEEP from 10→5 HP, `reason:first_hit`, 249 AI frames, and input released. On 43D4, active-controller cancellation before an attack and a 5-second timeout both ended with `input_released:true`, unchanged 40/40 HP, and a working subsequent `ping`. Dodge remains unconfirmed.
- Earlier testbed runs confirmed equipping, drawing, sheathing, unequipping a sheathed dagger, and dropping it; `inventory_unequip` cannot unequip a weapon while it remains in the player's hand. On 43D4, `equipment-change.pl.json` passed 7/7: equip, draw, sheath, and unequip were confirmed through engine state reads, and the final inventory still contained one dagger. No game save was written.
- One route with two successive WayNet segments ended with `target_reached` on both segments and `input_released:true`. A separate attempt in the goblin area ended with `movement_stalled`; a graph route does not guarantee physical traversability or safety.
- The watcher was confirmed observing a live session and the exit of the tracked PID. An isolated fixture regression confirmed expired-request detection, separation of possible loading from observed state, and external error/loading log hints; the watcher left the request unchanged. In the running testbed, a normal `GAME_ACTION` interaction with a touchplate opened its linked mover: `mob_inspect` confirmed the `EVT_XARDAS_SECRET_01` target, an event confirmed the player/object binding, and the mover reached keyframe 1/1 after a 580-unit movement. The event log held snapshots from before and after interaction; no game save was written. Trade supports transfers and commit/cancel; cancelling a sale can be unavailable if the received gold is insufficient to reverse the transfer.
- Current compiled local Windows x86 candidate (2026-12-03): SHA-256 `5AD6FBB1946162DE396E2F143547D0748CE8164DC27861B57BF3F6E3ACE692EC`. Runtime on this DLL confirmed one attack (`YGOBBO_GREEN` 20→15 HP), one guard attempt, 25 `EV_PARADE` messages, and an `isDefending` observation lasting 160 frames; the player remained at 40/40 HP, but the opponent did not hit during the guard. The one-attempt limit waited the full 2.5 s window and released input. A `combat_engage` target defeat was confirmed on earlier DLL 50550C81. `combat_dodge` movement of 3.502 units was confirmed on earlier DLL 46A467; avoiding a specific attack remains unconfirmed. Validation of the remaining modules continues. No comparable benchmark was taken.
- The candidate and package remain local; no public tag or release was created.

## v0.3.0 — 2026-12-01 (Pre-release)

- Expanded the API from 31 to 57 commands while preserving protocol 1 and existing request compatibility. New areas include game state and menus, safe save operations, dialogue and its history, world and inventory interactions, and a runtime event buffer.
- State-changing operations require separate permissions, disabled by default. Loading and overwriting saves require slot confirmation.
- Verified Windows x86 DLL: SHA-256 `8B7D9904828F206A2895F5B6B423F59D9025E41A91207612EB29261F863539DA`. Loading and `ping` reporting version `0.3.0` and protocol `1` were confirmed in isolated Gothic II 2.6 (fix) with Union 1.0M.
- The automated protocol test, using the bundled client and source-based mock routing, passed all 57 command names, payload fields, JSON types, slot confirmation, deadline, cancellation, and a subsequent `ping`. This is not semantic execution of all 57 commands in the engine. Seven client compatibility checks and the client-lock concurrency test also passed.
- Installation directly from the package in the testbed confirmed communication, menus, reading and operating on test-owned saves, a real conversation with Xardas, and control restoration. The bed interaction was checked through the normal player AI hook; diagnostics confirmed a body-state change and binding to the object.
- A 22-segment WayNet route was tested on earlier DLL 0A74. It was not repeated on the final DLL, so that result is not attributed to this build.
- The distribution package contains all 29 required files: complete PL/EN documentation, the client, utility scripts, and all license notices. The mock test requiring `src/*.ipp` remains available only in the source checkout.
- Limitations: lateral control is experimental; `player_walk_to` does not avoid obstacles; sleep-choice menus can be misclassified as a `PC_HERO` view. Event support is partial and does not reliably track all NPC deaths/damage, triggers, mover changes, or journal changes.
- No benchmark was taken for the final DLL. Earlier measurements describe older builds and do not characterize this build's performance.

## Historical v0.3.0 development stage — build 0A74

- Expanded the API from 31 to 57 commands while preserving protocol 1 and existing request formats.
- Added game-state diagnostics outside a world, language-independent menu inspection and control, save metadata and operations, dialogue inspection/control, world and inventory interactions, and a bounded runtime event buffer.
- New state-changing operations require separate local permissions, disabled by default; loading and overwriting a slot require confirmation of the slot number.
- Added local PowerShell scripts to capture snapshots and compare state before and after a load. Unavailable data is reported separately from differences.
- Improved detection of a visible dialogue view, blocking interactions when player movement is locked, validation of paging parameters and event cursors, and the cost of sampling dialogue text while recording is disabled.
- Aligned the top-level `ok` field in save-operation responses with their status and limited `menu_back` to active menus after an Escape request from gameplay timed out.
- Optimized VOb search: names are converted only when a name filter is present, and distance is calculated only for matching objects. The local DLL scanned 23,605 nodes without hitting its time budget.
- In this earlier build, `npc_interact` sent `EV_ASK` to the NPC queue, but accepting the event alone did not start a dialogue. Later local builds replaced this mechanism with standard `GAME_ACTION` input; the final DLL result is described above.
- DLL from this earlier stage: SHA-256 `0A74B8CFEA964E71D9DE3BFE4293B21CAAA03DED559AA3FFA2BC9AA2A5EE1A82`. Protocol and client tests passed all 31 existing and 26 new command names, JSON payload types, deadlines, cancellation, and ping after cancellation.
- In a running Gothic, the existing `prepared test checkpoint` save was loaded through `Spiel laden` and `savegame1`; no new game was started and no save was written. On this DLL, actual game input took the player through 22 consecutive WayNet nodes; every segment returned `target_reached` and `input_released:true`. Monitoring collected 24 samples over 5.956 s without detecting a stall. The user's save remained unchanged.
- `menu_back` from the save-load menu returned `engine_handled:true`, and the next read confirmed a return to `MENU_MAIN`. An agent-owned test save in `savegame5` was loaded; the player walked 240.708 units to `ITPL_MUSHROOM_01`, and after `item_pickup` the inventory confirmed `Dunkelpilz` (`amount:1`). No changed game state was saved.
- `npc_interact` at 191.8 units established a participant link, but `dialogue_state` remained inactive while Xardas was in `ZS_READ_BOOKSTAND`. The loaded agent-owned `savegame5` had no nearby NPC with an available conversation: the scan found 11 NPCs, including animals and hostile creatures, while Xardas was 4,452 units away. A nearby `vob_interact` returned `interaction_unavailable` from the engine. `journal_read` returned one active quest entry.
- `inventory_use` was tested on a picked-up `ITPL_MUSHROOM_01`: the first request with a mismatched `name_id` was rejected, while the request with only `instance_id` was accepted by the engine (`engine_accepted:true`). A later `inventory_list` confirmed that the sole item was removed; that state was not saved. On final DLL 0A74, a separate save was created in the empty `savegame6` slot, `player_move forward` moved 261.793 units (61 AI frames / 1,010 ms, `input_released:true`), the save was loaded through the main menu, and the snapshots were compared: `matched`, 125 matches, 0 differences, 0 unavailable fields, and 12 satisfied expectations. All 30 files in saves `savegame1`–`savegame5`, including the user's save, remained unchanged.
- In one paired set of warmed main-menu samples (30 s each after a 30 s warmup), the Gothic process used 2.203 s CPU without the DLL and 2.375 s with 0A74 (7.34% vs 7.92% of one logical core). Final private bytes were 218,456,064 without the DLL and 223,866,880 with it. This covers the whole game process and does not isolate plugin cost or active monitoring; plugin lateral movement remains unconfirmed.
- At the time build 0A74 was tested, the release had not yet been published. See the [testbed report](docs/TESTBED-STATUS.en.md) for test scope and limitations.

## 0.2.0 — 2026-11-27 (pre-release)

- Expanded the API with bounded VOb search and hierarchy, NPC diagnostics, and detailed player state and collision reads.
- Added waypoint and local WayNet graph inspection, disconnected/dangling-link detection, and routes computed with bounded Dijkstra. A graph result explicitly does not confirm physical walkability.
- Added Daedalus symbol search and bounded typed reads; the plugin does not write arbitrary variables.
- Added zCMover state reads and bounded monitoring of the player, an NPC, or a mover, with time and sample limits, cancellation, and no-progress handling.
- Added screenshots of the current renderer frame as TGA in the controlled exchange directory.
- Added optional player_teleport, player_turn, player_move, and player_walk_to commands. They are disabled by default and restore the prior input state when an operation ends.
- Movement commands supply input before the player's AI is processed and report the number of AI frames (`control_ai_frames`), so clients can distinguish request handling from actual movement.
- Added a player-control regression script that finds a clear direction and checks actual movement and target arrival in a controllable world.
- Kept protocol version 1 and existing v0.1.1 commands; the PowerShell client accepts the new command names.
- The final source review found that a configured int class variable has no instance context for GetValue/SetValue. Validation in scenario_start and scenario_status now rejects such symbols with configured_symbol_type_mismatch; the queue must still be writable.
- Fixed horizontal heading normalization before SetHeadingAtWorld so a target vector does not distort the player's orientation.
- Final Windows x86 DLL: SHA-256 B28E10A4441DA8DE7687C60AF2E99B27B1B7F3B0A8F21E063A737032216D4CC4. This file passed 11/11 runtime checks and 7/7 backward-compatibility checks.
- On the final DLL, global float, string, and array symbols were read; a classvar was safely rejected as both queue and status; a valid global int worked as queue and status. player_turn changed the heading to [1,0,0] and restored the previous direction; player_teleport moved the hero 100 X units and returned to the starting position.
- mover_inspect returned state for an existing zCMover; the monitor sampled Xardas and a mover over four samples. screenshot saved a valid 800×600×32 TGA image, which was visually checked and removed from the testbed.
- vob_hierarchy returned a valid target but no ancestors or children in the tested world; a non-empty tree relationship was not confirmed.
- The movement hook on the final DLL received input over 74 AI frames in a dialogue scene, but distance_moved was only 0.023 units; input was released. A later test from a loaded outdoor save confirmed player_move forward (178.11 units / 713 ms), player_walk_to reaching two targets, and movement_stalled on a steep slope (188.71 units moved, 96.12 units from target, input_released=true). On open ground, plugin strafe tests over 87 and 83 AI frames did not change X/Z (distance_moved was 0.092 and 0.108 from Y change only); input was released. A manual hold of the ordinary Strafe Left and Strafe Right keys in the same profile and spot moved the hero about +351 and −659 X units respectively. Engine movement worked; the limitation is in the plugin input path, so player_move strafing remains experimental.
- A roughly 74.646-unit discrepancy between the end position in one movement response and a later player_state was checked in source: both commands read the same VOb world position and use the Euclidean norm. The extra vector is almost exactly parallel to the preceding movement and corresponds to about 0.30 seconds of walking at the measured speed. It is consistent with a later world-state read; the exact time gap and input state were not recorded, so a specific cause cannot be confirmed. No measurement bug was found.
- With the default configuration, ping reported player control disabled and player_move returned capability_disabled.
- A long-monitor cancellation test returned timeout, cleared the active request, and left ping operational. The only performance measurements with a complete local log used comparison DLL SHA-256 `89B34B07E6A8F3813B7284D71F8B90FCA300DCA18AB9D0EE230CF8A5311D43F5`, not final DLL B28. In a 15-second idle sample, Gothic used 15.406 s CPU / 15.025 s wall time (102.54% of one core) and memory changed from 392.5 to 393.5 MiB; without the plugin it used 15.031 s / 15.039 s (99.95%) and memory changed from 388.1 to 386.8 MiB. Across eight VOb scans, total elapsed time was 13.347 s, mean 1,662 ms per request, 97.51% of one core, and a mean of 16,816 nodes; request timing included launching a separate PowerShell client. These results do not isolate plugin overhead. No comparable performance measurement is available for DLL B28, so measurements from other runs are not attributed to the final file.
- The final DLL B28 confirmed forward movement, target arrival, and stall detection; ordinary keyboard keys allowed lateral movement, while plugin strafing did not change X/Z. Lateral control remains experimental; the cause of the additional displacement between position reads was not confirmed.
- Published [v0.2.0 as a pre-release](https://github.com/Scammers7531/ZenGin-DevBridge/releases/tag/v0.2.0). The source tag remains pinned to its historical commit; later documentation on `main` and the distribution package are updated without rewriting the tag. The current ZIP checksum is published in `SHA256SUMS-v0.2.0.txt`. The DLL retains SHA-256 `B28E10A4441DA8DE7687C60AF2E99B27B1B7F3B0A8F21E063A737032216D4CC4`.

## 0.1.1 — 2026-11-26 (verified pre-release package)

- Split ready-to-use DLL requirements from source-build requirements; added a direct release link and practical plugin use cases.
- Expanded protocol documentation to cover every error code, rejections without `response.json`, deadlines, cancellation, camera restore, scenario retries, and configuration loading.
- Fixed `client.lock` cleanup so a client that did not acquire the lock cannot remove another process's lock file.
- Added checks that configured Daedalus symbols are one-element integer variables and that the queue symbol is not constant.
- Added a concurrent-client regression test; the `v0.1.0` tag and release remain unchanged.
- Verified the DLL in a running Gothic II 2.6 (fix) game with Union 1.0M: `ping`, `vob`, `raycast`, `surface_grid`, `camera_get`, and safe `camera_restore`; the protocol remains at version 1.
- Daedalus parser checks confirmed reading a scalar `int`, successful write/readback of a test queue, and rejection of a constant and an instance symbol with the expected error codes.
- SHA-256 of the local Windows x86 candidate build: `C4E8213AE394352550FF31709A83E6FEA8FC6118CCDA7435554BE47AB552644A`.

## Documentation update — 2026-11-26

- Set Polish as the default public documentation language and added full English counterparts with language switches.
- Added matching Polish and English API and isolated-testbed documentation.

## 0.1.0 Public Preview — 2026-11-26

- First standalone public preview for Gothic II: Night of the Raven (x86).
- Retained VOb inspection, raycast, batched raycast, surface grid, and camera inspection/control.
- Added protocol version 1, capability reporting, structured error codes, request deadlines, cancellation markers, and diagnostic logs.
- Made camera and scenario changes opt-in through a local game-root configuration file.
- Added world-change checks and safe camera restore behavior for unavailable or replaced worlds/cameras.
- Removed built-in environment-specific scenario names and symbol references.
- Added independent CMake build, installation and API documentation, and third-party notices.

### Known preview limits

- Only Gothic II: Night of the Raven is built and supported.
- Basic runtime behavior was verified on Gothic II 2.6 (fix) with Union 1.0M in an isolated testbed; other game and Union setups still need their own checks.
- A short idle comparison found no measurable overhead in the tested intro scene; it is not a long-run or cross-system performance benchmark.
- Scenario dispatch needs a locally configured Daedalus integer symbol and remains disabled by default.
- Camera control needs explicit local opt-in and can only restore saved transforms while the original world and camera objects remain available.
