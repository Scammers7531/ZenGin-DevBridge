[🇵🇱 Polski](TESTBED-STATUS.md) | [🇬🇧 English](TESTBED-STATUS.en.md)

## v0.4.5 candidate validation — 2026-12-16

All trials below use the x86 Release DLL SHA-256 `FC889DF90B0ADA0A8315AD0110D08CB48B45D33A9062273396E742A68535CD1D`. Opponents were spawned in the isolated testbed with original stats and without the immortal flag. Positioning used WayNet. These are controlled trials without a full natural approach.

- Two `BDT_1013_BANDIT_L` bandits (level 3, 40 HP, tactic 2) were defeated in both trials after 20.44 and 23.66 s. Control was released.
- With three such bandits, a 25 s limit stopped two trials after two opponents were defeated. With a 45 s limit both trials defeated all three after 27.23 and 29.58 s and released control.
- The strong `BDT_1006_BANDIT_H` had level 30, 400 HP, strength 125 and tactic 3. The 40 HP hero lost two short trials. With 300 HP and strength 60, one trial ended with `no_progress` without a hit and another won after 15.20 s. Two further attempts did not start combat because of `game_state_blocked`. These results do not establish reliability against a strong NPC.
- No `weapon_not_ready` was recorded in the captured decisions. Completed fights recorded a draw request and control release. An absent event cannot rule out a brief state between samples.
- Routing comparison with v0.4.0 found the same 79 command names. Protocol mock tests and representative in-game reads were checked separately. The semantics of all 79 commands were not revalidated.

## Independent audit — handle cost and safety — 2026-12-15

Rather than accepting the `890f7a1` audit findings without checking them, the current branch reproduced and measured a full world scan on every `resolveVobHandle` call. The comparison used an isolated Gothic II testbed, save slot 10, and the same adaptive Goblin scenario without teleportation. The “before” variant (`87698F73…F224`) used the old full scan with instrumentation added; the final variant (`FC67F890…A40A1`) uses a short-lived snapshot invalidated when a VOb is registered or removed, or the world changes. Neither DLL is an official release.

| Measurement | Full scan, before | 50 ms snapshot, after |
|---|---:|---:|
| QPC frame-interval samples | 720 | 3,360 |
| Average QPC interval / engine time | 16.50 / 16.51 ms | 9.31 / 9.31 ms |
| Maximum interval / intervals >33 ms | 66.59 ms / 2 | 36.57 ms / 1 |
| `resolveVobHandle` calls / average | 6,078 / 894 µs | 27,913 / 75.9 µs |
| Actual full world scans | 6,078 | 505 |
| Average cost per executed scan | 893 µs | 4,159 µs |
| `combat_controller_tick` average | 5,672 µs | 429 µs |
| `target_ai_observer` average | 97.4 µs | 13.6 µs |

The snapshot reduced full enumerations by about 91.7% during the trials and reduced average handle-validation time by about 91.5%. Rebuilding the full scan into a set is still costly, so limiting scan frequency matters more than optimizing one scan. Both trials reached the same `adaptive_waynet_approach` phase; no attacks or damage were recorded, and the runner stopped observation after an API request timed out. This is a real measurement of the active controller and frame pacing while approaching, **not evidence of improved combat**. The different sampling duration and frame count limit comparison of average FPS; hook and handle timings are the more useful adjacent metrics.

The final runtime confirmed that the `0.4.5` DLL loaded and answered `combat_status`; the testbed restored DLL `3A05247F…CA871A`, configuration, and save (no save hash changes). The test-started Gothic process exited. The first attempt reported a path-verification error for an empty process path after shutdown; the local runner was corrected to check PID state first and never close a process without verifying its full path.

The same change selectively ports safety fixes from the cloud branch: pending NPC/MOB interactions refresh handle validation before dereference; a published response whose `request.json` could not be removed will not execute the mutation again; runtime-pump stages have separate error boundaries. The combat controller processes only new damage records from a lightweight index rather than copying all JSON history every frame. When the event buffer is full, result observations and higher-priority events are retained ahead of periodic observations.

The MSVC x86 build succeeded. Tests: combat core 32/32, tactics 71/71, lifecycle regressions 27/27, sequence runner 17/17, route runner 9/9, watcher 8/8, and client lock 2/2. These checks cover compilation and supporting logic; they do not exercise every IPC failure path or verify improved combat. A GitHub Actions run for a revision containing these changes is still required.

## v0.4.5 — gameplay frame pacing and hook latency — 2026-12-13

Real gameplay frame pacing is an acceptance criterion for v0.4.5. Representative trials must measure QPC frame intervals and the time spent in hooks, the runtime pump, request handling, diagnostics, and the combat controller, while distinguishing real time from the engine clock. The no-plugin, plugin-idle, legacy, and adaptive comparison should use a comparable world and interaction state. Repeatable main-thread blocking attributed to DevBridge must be removed; a long engine stall outside the measured hook must be attributed separately. Compilation or automated tests alone do not pass this criterion.

Candidate x86 DLL E407D527A5125E6872C1FBC0302B2834BBAF0F5F5674DB242B7A005D00B08FA1, API version 0.4.5, 79 commands. IPC response publication, previously synchronous inside the game hook, now runs on a worker. Command reads and execution and all ZenGin calls remain on the game thread.

| Condition | Average QPC interval | p95 | Maximum / long intervals |
|---|---:|---:|---|
| No plugin, 30 s, world clock 67–97 s | 16.069 ms | 16.402 ms | 44.141 ms; 3 >33 ms; 0 >50 ms |
| Plugin loaded, idle, 30 s, similar world clock | 19.774 ms | 31.986 ms | 42.238 ms; 2 >33 ms; 0 >50 ms |
| Legacy Goblin fight, 13.649 s | 11.176 ms | ≤16.7 ms | 29.445 ms; 0 >33 ms |
| Adaptive Goblin fight, 26.836 s | 12.861 ms | ≤20 ms | 37.413 ms; 2 >33 ms; 0 >50 ms |

The idle runs are not a one-to-one control: the no-plugin observation showed Xardas dialogue/cutscene, and average frameTimeFloatSecs was 6.236 ms versus 19.706 ms with the DLL (real-interval-to-engine-time ratio 2.577 versus 1.003). The dialogue/scene state was not confirmed identical. These averages do not establish a plugin-caused regression or improvement.

A separate early-world trial with the DLL recorded a 425.886 ms gap during world entry. In that window the render-hook maximum was 2.927 ms, original RenderBlit 2.234 ms, and runtime-pump maximum 0.690 ms; none increased. The source of this stall outside the measured hook is unknown. A no-DLL control attempt during early world entry ended before a save load was confirmed because menu input did not start loading; it was excluded from measurements, and the baseline DLL was restored. Neither of the two combat trials recorded a gap above 50 ms.

Criterion status: the measured IPC-response blocking was fixed and the DLL was verified at runtime, but frame pacing remains an open acceptance gate until comparable states receive further validation and the world-transition stall is explained if it recurs. Exact measurements, limits, and trial identifiers are in a local report kept outside the repository.

# Isolated Runtime Testbed
## Final functional verification — exact DLL 897E0102 — 2026-12-05

x86 Release build `897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770`, protocol 1, 79 API commands; the matrix contains separate runtime evidence for 51 commands. Unless a build is identified otherwise, the results below are from the exact release DLL. Runtime tests used owned slot 10 in an isolated Gothic II testbed; no test used GO3 or GO3 DEV.

- **A — combat:** `combat_engage` defeated `YGOBBO_GREEN` `w2-v5`: target HP 20→0, four confirmed `oCNpc::OnDamage` events, five attack attempts, hero HP 40/40, `reason=target_dead`, `input_released:true`. The controller-cancellation sequence passed 6/6, cancelled before attacking (0 attempts, 0 hits), released input, and left `ping` working. A separate 5-second timeout ended as `timed_out` with `input_released:true`. Parrying and dodging remain experimental.
- **B/F — trade, inventory and sequences:** an earlier trade sequence during this same finalization pass passed 23/23 on this DLL: the normal Orlan dialogue sold a dagger and bought an arrow, with `trade.transaction_confirmed` and state reads confirming both. A separate test staged an arrow purchase, called `trade_cancel`, got `rollback_confirmed:true`, restored gold 0→1 and returned the arrow to NPC stock 20→21; `trade.transfer_rollback` recorded `confirmed:true`. The larger add-on sequence failed only when it tried another transfer without reopening the view closed by `trade_cancel`. Do not treat that invalid step as evidence that the trade session remains open. The equipment sequence passed 7/7 in 15,894 ms; the item drop/pickup sequence passed 5/5 in 18,296 ms, found the dagger as `w2-v2`, and confirmed inventory 1→0→1. Each test passed a follow-up `ping`.
- **B/C/D/E — NPCs, events, interaction and mover:** five Xardas samples produced four filterable `world.npc_state_transition` events; observed signature changes were in the reading substate/elapsed time, with action/routine unchanged. This is not a full AI behavior history. The player physically reached touchplate `w2-v19`; normal interaction triggered `EVT_XARDAS_SECRET_01`, and its mover transitioned `closed`→`opening`→`open`, keyframe 0→1, confirmed by state observation and mob/mover callbacks. The filter returned the three requested events; the capacity-32 ring retained 32, reported `overflow:true` and `dropped_total:54`. CodeMaster activation and other trigger families were not confirmed.
- **F/G/I — sequences and navigation:** on this DLL, the physical 23/23 WayNet route to the touchplate moved 9,430.636 units in 78,214 ms; every segment reported `target_reached` and `input_released:true`. A separate healthy 4/4 route also passed. An auxiliary attempt with an explicit 8-second limit stopped on the final segment with `movement_timeout`, 1,143.473 units moved and 511.336 to the target; input was released. That budget was too short for this route and is not a successful segment. Current route-helper fixtures pass 8/8 for death, unconsciousness, contradictory data, a stall and healthy completion; these failures were not induced in live Gothic. `-CancelFile` was exercised at runtime on a read-only sequence; the API returned `cancelled`, the next step was skipped, and a separate follow-up ping passed.
- **C/H — diagnostics and watcher:** the NPC snapshot returned routine, current/next action and AI state. The watcher recorded 8 rows for the exact-DLL process: 7 running samples and one observed exit; all 7 API probes passed in 194–395 ms. No external live-log source was available in this session.
- **H — watcher during loading on the exact DLL:** after the watcher started, a normal `save_load` of owned slot 10 began. The operation completed with `result_confirmed:true` and `world_ready:true` after 20,024 ms. The report contained 23 rows: 14 `running`, 8 `window_not_responding` classified as `loading_or_transition_observed`, and one `exit_observed`. During the transition, one `ping` probe timed out after 6,264 ms; 10 attempts were skipped as `busy`, and 11 probes returned valid responses. The API responded again after loading. This is evidence of a transient API timeout during loading, not a confirmed game hang. The test save and all 66 existing save files retained their SHA-256 values, the baseline was restored, and no testbed process remained.
- **I — fallback strafing on the exact DLL:** after loading owned slot 10, 250 ms of `player_move` left moved the player 129.107 units (signed lateral projection −128.916), then right moved 127.883 (+127.693). Both used `lateral_heading_forward`, recorded 14/11 AI frames and returned `input_released:true`, `orientation_restored:true`, `world_matched:true`; HP remained 40/40 and the follow-up `ping` passed. This confirms physical heading-and-forward fallback movement, not native `GAME_STRAFELEFT/RIGHT` input.
- **Idle benchmark with no-plugin control:** two fresh sessions each without the plugin and with exact DLL `897E0102`, using the same 15-second warmup and 15-second sample. Average Gothic CPU was 3.23% of logical processors without the plugin and 2.78% with it (−0.44 percentage points); this short series is noise-sensitive and does not establish that the plugin reduces load. Average private memory was about 207.7 MiB without the plugin and 213.0 MiB with it, about +5.3 MiB. Results are for the menu/testbed; FPS and frame time were unavailable.
- **Request and event benchmark:** 15 seconds without requests, then 45 calls (`ping`, `game_state`, `menu_state`) and another 45 with event recording enabled; all 90 reads succeeded. Median end-to-end PowerShell client call was 1,188 ms without recording and 1,174 ms with recording; per-command p95 was 3,879–5,946 ms; phase throughput was 0.51–0.63 calls/s. Latency includes launching a separate PowerShell process and the local file protocol, not plugin dispatch alone. Gothic process CPU was 2.08% and 1.84% in these phases, respectively; the event buffer had capacity 256, one event and no drops.
- **Active controller benchmark:** on the exact DLL, one actual `combat_engage` fight plus 23 `combat_status` reads defeated `YGOBBO_GREEN` (HP 20→0, four confirmed hits, seven attempts, hero HP 40/40, control released). The measured window was 33.096 seconds; game-process CPU was 8.71% of logical processors, working set 463.4–471.1 MiB, private memory 465.5–475.2 MiB, 39 threads and up to 44,942 handles. This is one run in a loaded game world, not a no-plugin fight comparison. FPS/frame-time samples were unavailable.

## v0.4.0 release DLL — build 897E0102

x86 Release DLL SHA-256 `897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770` (built 2026-12-05). The build exited 0; protocol mocks passed 8/8 groups and routed 79/79 command names, with no new API command. The release package contains 43 files: archive and per-entry SHA-256 validation passed, and that exact ZIP was installed in isolated Gothic. Its extracted DLL matched the expected hash; the packaged client passed `ping`, `menu_state=MENU_MAIN`, and a final `ping`, with mutating permissions disabled. Parsing all 10 packaged PowerShell scripts, all 10 sequence JSON files, and `diagnostic-smoke.json` validation using `-ValidateOnly` also passed. The package is attached to the public v0.4.0 release.

## C/D — expanded NPC transition signature on exact DLL 897E0102 — 2026-12-05

- Isolated Gothic II, exact x86 Release DLL SHA-256 `897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770`, plugin 0.4.0/protocol 1. Owned slot 10 loaded with `result_confirmed:true`; the initial `loading` state was resolved by `save_status=completed`. Player control, combat, dialogue and world interactions stayed disabled.
- `npc_search` found living `NONE_100_XARDAS` (`w2-v3`, 760/760 HP). Five `npc_inspect` samples over about 22 seconds observed substate `ZS_READ_BOOKSTAND_LOOP/R/(0) Ref:3` → `(6)` → `(10)` → `(13)` → `(17)`, with the same `ZS_READ_BOOKSTAND` action, `RTN_START_100` routine, `state_id=9692`, and 15 registered perception callbacks.
- Filtered `events_read` returned four `world.npc_state_transition` events (IDs 13, 15, 17, 19; `capture_mode=result_observation`, `observation_method=npc_inspect_sampling`). Both event endpoints include the added `dead`, `unconscious`, `target_position`, `other_npc`, `victim_npc`, `item`, `waypoint_name`, `combat_enemy`, `combat_enemy_hostile`, and `combat_focus` fields. The substate changed in this run; the new context fields remained stable/null. This confirms their comparison/serialization, not a change in target, combat relationship, or a complete AI history.
- `events_stop` returned recording false; the final `ping` succeeded and the world was ready. All 66 files in the saves tree retained their SHA-256, including slot 10 and the `saves/current` copy. The baseline Autorun DLL (`3A05247F…CA871A`) and config (`A3B4D36D…2FA87C`) were restored; the System DLL (`C8FD0166…5C7FA`) was unchanged. No testbed process remained after the session closed.
- Detailed evidence and process records remain local and are excluded from the package. The final-archive smoke installation is described below.

## Release ZIP — smoke install of exact DLL 897E0102 — 2026-12-05

- An earlier 35-entry ZIP smoke test confirmed this DLL ran; the archive was then rebuilt after the documentation refresh. The 43-entry release ZIP was subsequently installed and tested again. Its exact ZIP SHA-256 is in the included `SHA256SUMS-v0.4.0.txt`; the packaged DLL had SHA-256 `897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770`.
- In the final installation, `ping` reported `plugin_version=0.4.0`, `protocol_version=1`, `world_ready=true`; `menu_state` returned `MENU_MAIN`, and the final `ping` passed. Player, menu, save, dialogue, camera, scenario, and world-interaction controls stayed disabled. All 66 save files retained their SHA-256; the baseline DLL/config/System DLL were restored or confirmed unchanged, `saves/current` copies were restored from owned slot 10, and no testbed process remained after cleanup.
- This smoke install confirms package contents, client operation, plugin startup, and basic reads; it is not a full regression of every module. A v0.3.0 compatibility run on the same DLL and archive is described in the next section. The plugin was not deployed to GO3 or GO3 DEV.

## I — backward compatibility on exact DLL 897E0102 — 2026-12-05

- After package installation and loading owned slot 10 through Gothic's normal menu, the compatibility run passed 7/7 checks: `ping`/protocol 1, legacy `vob` for `PC_HERO`, `raycast`, `raycast_batch`, `surface_grid` (9 samples), `camera_get`, and safe `camera_restore`. A final `ping` confirmed the world was ready.
- The run used DLL SHA-256 `897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770` from the final package ZIP. All save files retained their SHA-256; the baseline DLL/config/System DLL were restored or remained unchanged, and the final testbed process count was 0. This is a representative compatibility check, not exhaustive validation of every v0.3.0 behavior.

## G — route-helper fixture for player unconsciousness — earlier DLL 57170021 — 2026-12-05

- `Invoke-DevBridgeRoute.ps1` checks `life.unconscious` in the mandatory observation after an apparently reached waypoint. If the player is unconscious, the segment and route end as `FAILED`, the reason is `player_unconscious`, the result includes `player_unconscious:true`, and no further movement request is sent. The route report distinguishes this state from `player_died`.
- Fixture validation passed 8/8: death from observation, unconsciousness after apparent arrival, contradictory response with HP0 or `player_dead`, death in a movement response, explicit `player_dead`, stalled movement, and healthy completion. The unconscious case returned `FAILED`, `player_died:false`, `player_unconscious:true`, `all_waypoints_reached:false`, and `input_released:true`.
- This is automated helper validation, not a Gothic runtime test of unconsciousness. The helper validation was done with DLL 57170021 (the current candidate at that time), API79; the present build is 897E0102. At that time, the local ZIP had not been smoke-installed after the helper change.

## Earlier 57170021 candidate ZIP — smoke install — 2026-12-05

- `scripts/package.ps1` built a local ZIP with 35 manifest entries, explicitly pinned to DLL SHA-256 `57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4`. Archive validation checked the entry count, SHA-256 values for every file, and the packaged and extracted DLL hashes.
- The extracted DLL was run only in the isolated isolated testbed. Packaged `ping` returned `ok=true`, `plugin_version=0.4.0`, `protocol_version=1`, and `world_ready=true`; state-changing capabilities remained disabled. Packaged `menu_state` returned `MENU_MAIN`.
- Static package checks validated the seven-step diagnostic sequence with no mutations and parsed the client, sequence runner, route helper, and watcher successfully. This was an installation and basic read smoke test, not a full module regression.
- All 60 existing saves retained their SHA-256 values; the baseline DLL, configuration, System DLL, and response state were restored. The temporary exchange channel was archived without a request or lock; zero testbed processes remained after cleanup.
- After adding this entry, the local candidate archive was rebuilt to include the current documents. The smoke install confirms the DLL and client from the preceding archive; their contents and DLL SHA did not change in the rebuild, but the game was not launched again. The package build verified the new archive manifest and file hashes. No publication, push, tag, or deployment occurred; no performance benchmark exists yet.

## I — lateral movement in both directions on exact DLL 57170021 — 2026-12-05

- Isolated Gothic II, owned slot 10, exact x86 Release DLL SHA-256 `57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4`, API79. The plugin was not rebuilt. `allow_player_control` was explicitly enabled only in the local testbed; the probe was noncombat.
- Short `strafe_left`: position `[30673.412,4548.370,-19592.996]`→`[30642.320,4541.945,-19718.943]`, `distance_moved=129.887`, lateral projection −129.700, 17 AI frames, `reason=duration_elapsed`. `strafe_right`: `[30642.320,4541.890,-19718.943]`→`[30672.832,4548.006,-19596.152]`, `distance_moved=126.673`, projection +126.493, 13 AI frames, `reason=duration_elapsed`.
- Both directions had the correct lateral sign, `input_released:true`, `orientation_restored:true`, and `world_matched:true`. HP stayed at 40/40, the player remained alive, and the final `ping` passed. After refreshing the collision probe from the current position, the second direction returned close to the starting point.
- The tested implementation uses the `lateral_heading_forward` fallback: set a lateral heading, move forward, then restore orientation. Native engine input `GAME_STRAFELEFT/RIGHT` remains unconfirmed. All 60 saves retained their SHA-256 values; the baseline DLL/config/System DLL were restored; the fresh exchange channel was archived without a request or lock; testbed process count: 0. No benchmark or package test was run.

## C/D — sampled AI state transition and event runtime on exact DLL 57170021 — 2026-12-05

- Isolated Gothic II, owned slot 10, exact x86 Release DLL SHA-256 `57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4`, API79. The plugin was not rebuilt. The test skipped the route; capabilities confirmed player control remained disabled. It used the menu and `save_load`, without player movement or world interaction.
- `npc_search` found living NPC `NONE_100_XARDAS`. `npc_inspect` returned AI/routine/action and perception diagnostics; 15 registered perception callbacks were read. The NPC had 760/760 HP and remained alive.
- The `world.npc_observed` observation event passed validation, and filtered repeated `npc_inspect` reads detected and emitted `world.npc_state_transition` with `capture_mode=result_observation`, method `npc_inspect_sampling`, and handle `w2-v2`. State changed from `ZS_READ_BOOKSTAND_LOOP/R/(3) Ref:5` to `ZS_READ_BOOKSTAND_LOOP/R/(8) Ref:3`; `state_id` remained 9692, and action `ZS_READ_BOOKSTAND` and routine `RTN_START_100` did not change. This confirms a sampled substate transition, not an action, AI target, or queue change.
- In the same session, `trigger_search` found 130 triggers and three inspections were performed; `vob_search` found two movers and one inspection was performed. Event filtering returned only the requested type; the capacity-32 ring reported overflow and 11 dropped records. `events_stop` and final `ping` passed. No trigger or mover was activated.
- Owned slot 10 and all 60 pre-existing saves retained their SHA-256 values; the baseline DLL/config/System DLL were restored. The fresh exchange channel was archived without a request or lock; final testbed process count: 0. No benchmark or package test was run.

## E/G/D — physical touchplate approach and mover on exact DLL 57170021 — 2026-12-05

- Isolated Gothic II, owned slot 10, exact x86 Release DLL SHA-256 `57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4`, API79. The plugin was not rebuilt. `-SkipRoute -SkipChestInteraction` skipped the separate route-helper probe and unrelated chest test; the physical 23-segment route to the switch still ran.
- The first attempt on the same route used an explicit 8,000 ms limit in the local harness and ended on the second segment with `movement_timeout`: 1,125.781 units moved, 497.804 remaining, `input_released:true`, HP40/40. No interaction was sent. This was the test limit, not a DLL regression. After setting 15,000 ms to match the verified segment budget, the route completed 23/23 `target_reached`, all inputs released, 9,432.470 units in 77,985 ms. Start `[30673.4121,4548.3662,-19592.9961]`, route endpoint `[30259.2676,5247.3618,-14680.6152]`, HP40/40, player alive.
- The final approach to switch w2-v19 moved the player from `[30259.2676,5247.3818,-14680.6152]` to `[30260.9102,5248.9502,-14614.0371]`: 66.617 units, `target_reached`, final target distance 110.406 at tolerance120, `input_released:true`, HP40/40. `vob_interact` returned only `submitted`, `result_confirmed:false`, `result_requires_observation:true`; interaction distance was 110.341.
- A later `world.vob_interaction_confirmed` event and switch inspection confirmed state/target `0/0→1/1`. Normal interaction with the `oCMobSwitch` using the `TOUCHPLATE` scheme invoked `world.mob_trigger_callback`; mover `EVT_XARDAS_SECRET_01` changed from `closed`, keyframe0, Y5140.820 to `open`, keyframe1, Y5720.820 (+580). `world.mover_callback` was also observed; final validation was `touchplate_mover_final_state_confirmed`. This does not prove CodeMaster activation: no CodeMaster callback occurred.
- Diagnostics found 130 triggers and 2 movers; three trigger inspections and one mover inspection were performed. Event filtering passed, the capacity32 ring reported 54 dropped records, and `events_stop` plus final `ping` passed. Xardas was read as a snapshot; this run did not count as a dynamic AI transition.
- Owned slot 10 and all 60 pre-existing saves retained their SHA-256 values; the baseline DLL/config/System DLL were restored. The fresh exchange channel was archived without a request or lock; after window close and Alt+F4 failed, only the verified testbed process was closed. Final testbed process count: 0. No benchmark or package test was run.

## H — `save_load`, transition, and API recovery observation on exact DLL 57170021 — 2026-12-05

- In isolated Gothic, using owned slot 10 and exact x86 Release DLL SHA-256 `57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4`, the watcher collected 26 process samples: 14 `running`, 11 `window_not_responding` during an observed `loading_or_transition`, and 1 `exit_observed`. Watcher validation returned `pass:true`; the watcher exited with code 0.
- `save_load` for slot 10 was accepted with `ok:true`, `status:loading`; a later `save_status` confirmed `status:completed`, `result_confirmed:true`, `world_ready:true` after 24,946 ms. During the transition, one `ping` probe exceeded its deadline, 12 attempts were skipped because the single-request exchange was busy, and 12 probes received matching responses. Later `ping` responses confirmed API availability resumed after the transition; successful probe times were 155–1,129 ms.
- The unresponsive-window signal and the single probe timeout occurred in transition samples. The game later responded again, and `save_status` and `ping` confirmed operation completion and world readiness; there is no evidence of a crash or sustained hang. This short-session telemetry is not a benchmark.
- Owned slot 10 and all 60 pre-existing saves retained their SHA-256 values. The baseline Autorun DLL, configuration, System DLL, and response state were restored; the temporary exchange channel was archived without a request or lock. Window close and directed Alt+F4 failed, so after verifying PID and full path the harness closed only its own Gothic process. No testbed process remained after the run.
- No code or DLL change was made: the API remains at 79 commands and SHA remains `57170021…D5A4`. This confirms process observation, transition classification, API probes, and recovery after loading on this DLL. Runtime cleanup of the watcher's own expired probe exactly after API loss and process exit, and reading a new external log entry, remain open.

## G/I — control timeout during settlement on exact DLL 57170021 — 2026-12-05

- The extended control test ran in isolated Gothic after explicitly enabling `allow_player_control`, using owned slot 10 and exact x86 Release SHA-256 `57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4`. This changes the test script; plugin code and the 79 API commands remained unchanged.
- Ordinary `player_move forward` moved from `[30673.4121,4548.3833,-19592.9961]` to `[30431.5059,4536.5620,-19538.7070]`: 248.205 units, 40 AI frames, `duration_elapsed`, `input_released:true`.
- `player_walk_to` moved from `[30431.5059,4536.5684,-19538.7070]` to `[30467.4180,4540.0952,-19549.9746]`: 37.803 units; it reached the target tolerance (13.717 at tolerance 45), settled for 763 ms, and returned `input_released:true` with HP 40/40. The following `player_state` differed from the response endpoint by 0.013 units.
- The new probe submitted `player_move` with a 450 ms input duration and a 550 ms request deadline. The current DLL returned `error_code/reason=movement_timeout` 17 ms into the settlement phase, before the position reached 200 ms of stability (`position_settled:false`). Movement was 110.517 units from `[30592.3535,4546.9741,-19579.7227]` to `[30700.2813,4546.4658,-19603.5000]`; `input_released:true`. The next `ping` passed, and a state check confirmed the player was neither dead nor unconscious.
- In the same regression, controlled cancellation of `player_move` returned `cancelled`, released input after 244 ms of settlement, and was followed by a passing `ping`. Healthy movement, reaching a target, cancellation, deadline expiry, and API recovery all passed.
- All 60 existing saves retained their SHA-256 values; the baseline DLL/config/System DLL and response were restored, the fresh exchange channel was archived without a request or lock, and zero testbed processes remained. No benchmark or package test was run.

## G/D/C/E — route and diagnostics runtime on exact DLL 57170021 — 2026-12-05

- Isolated Gothic II, owned slot 10, exact x86 Release DLL SHA-256 `57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4`. `Invoke-RouteEventsRuntime-57170021.ps1` passed with a 15,000 ms segment limit. One order planned the WayNet route `NW_XARDAS_TOWER_04`→`NW_XARDAS_TOWER_PATH_01` (graph cost 4,285; the graph does not prove traversability). The player started 377.485 units from the start point and reached the start point plus three following waypoints: 4/4 `target_reached`, all `input_released:true`, movements 246.291, 857.906, 955.706, and 1,525.254 units, 3,585.158 total. The final segment took 11,022 ms. The full run including observations took 37,592 ms; HP stayed 40/40, with no death or combat interruption.
- With the earlier 8,000 ms limit, on the same DLL and route, the first three segments reached their targets, but the fourth returned `movement_timeout` after 8,521 ms, with 514.589 units remaining and `input_released:true`; the player remained at 40/40 HP. Increasing the default segment budget to 15 seconds changes the PowerShell client, not the DLL or protocol. Helper validation checked the value sent in the request.
- After the client change, the same route was repeated without `-DurationMs`, using the new default 15,000 ms. All 4/4 were reached: 246.117, 857.823, 954.342, and 1,525.186 units, 3,583.468 total, 38,059 ms including observations. Segment times were 2,350, 6,720, 7,150, and 10,940 ms. Each returned `target_reached` and `input_released:true`; HP stayed 40/40, status was `COMPLETED`, and `all_waypoints_reached:true`. This directly confirms the new default in running Gothic.
- NPC diagnostics found Xardas; `npc_inspect` returned his current routine/action and AI fields. This is a snapshot, with no AI transition confirmed in this session. `trigger_search` found 130 triggers and 2 movers; three trigger inspections and one mover inspection returned metadata. No trigger or mover was activated. The exact-type filter returned `world.trigger_observed` events. After ring overflow, capacity 32 reported `dropped_total:7`, `oldest_event_id:8`, `latest_event_id:39`, and 32 retained records. `events_stop` and a follow-up `ping` passed.
- Cleanup: slot 10 and all existing saves retained their SHA-256 values. The baseline Autorun DLL, configuration, response, and System DLL were restored; the fresh exchange channel was archived with no request/lock. The game and helper processes were recorded in the private ledger; after normal shutdown and Alt+F4 failed, the testbed process identity was verified and only that process was closed. No testbed process remained afterward. Detailed artifacts remain only in the local ignored evidence directory.
- The 15-second result is positive for this specific route; it does not confirm death, stuck, obstacle, or live route-cancellation handling. The 8-second result remains documented as an earlier failure in this work. No benchmark or package was produced.

## B/F — actual Orlan trade on exact DLL 57170021 — 2026-12-05

- Isolated Gothic II, owned slot 10, x86 Release DLL SHA-256 `57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4`. The `trade-regression-57170021-buy-commit-run1.pl.json` sequence passed 23/23 in 58,547 ms. Orlan's normal dialogue path opened trade; transfers were staged and committed with `trade_commit`.
- Dagger sale (instance ID 6760): before commit, player count 1 and Orlan 0; after commit, player 0, Orlan 1, gold 0→1, `result_confirmed:true`. Arrow purchase (instance ID 7083): NPC stock 21→20, player inventory 0→1, gold 1→0, `transaction_confirmed:true`. The final read contained one `ITRW_ARROW`; `trade.transaction_confirmed` reported `item_confirmed:true`, and the final `ping` returned `ok:true`, `world_ready:true`. The sequence used a setup `player_teleport` through `oCNpc::BeamTo`: start `[30673.4121,4548.4663,-19592.9961]`, actual `[38151.0195,3921.3877,-2669.1619]`, distance 18,512.807; the teleport is not counted as route traversal.
- Owned slot 10 and all 60 existing saves retained their SHA-256 values. After loading, the game created a working `saves/current` copy; the harness compared it with owned slot 10 and archived it. Baseline Autorun DLL (`3A05247F…`), configuration (`A3B4D36D…`), System DLL (`C8FD0166…`), and the previously absent response were restored/verified. The test used a fresh exchange channel and did not touch the historical default channel; the channel was archived without a request/lock. Game and helper processes were logged privately and closed; final testbed process count was 0.
- No API command was added and the DLL did not change: 79 commands, SHA remains `57170021…D5A4`. This confirms trade with one merchant in this slot. Equipment, drop, a positive locked-object test, and other merchandise remain separate criteria. No benchmark or package was produced.

## A/F — first-hit regression on exact DLL B3F2EEF0 — 2026-12-05

- Isolated Gothic, owned slot 10, current x86 Release DLL SHA-256 `B3F2EEF0F69BA78C239A6220B7D0F3E1479D250D3914E1B38B5C0364826EEC76`. The `combat-smoke.pl.json` sequence passed 8/8 in 34,825 ms: state reads, target search, event recording, inventory check, dagger equip and draw, then a bounded `combat_engage` controller.
- Sheep `w2-v2` started at 10 HP. `combat_engage` (`stop_condition:first_hit`) made 1 attack attempt and recorded 1 confirmed hit; target HP fell from 10 to 5 (`target_hp_loss=5`), player HP remained 40/40, `input_released:true`, reason `first_hit`. `events_read` found `combat.damage_resolved` with `capture_mode:engine_hook`, source `oCNpc::OnDamage`, `actual_hp_loss=5`, `health_before=10`, `health_after=5`, and `hp_loss_confirmed:true`. This confirms an actual hit on B3, not target defeat.
- Harness report: `PASS`, 8/8 steps, 0 failures; final `events_stop`, `combat_state`, inventory read, and `ping` passed. Local report: `local evidence directory (excluded from package)`.

## A/F — controller cancellation regression on exact DLL B3F2EEF0 — 2026-12-05

- A separate `combat-cancel.pl.json` sequence in isolated Gothic, owned slot 10, and the same exact B3 DLL passed 6/6 in 10,019 ms. The controller was cancelled before an attack: `status=cancelled`, `reason=cancelled`, 0 attempts and 0 hits; target `w2-v2` remained at 10/10 HP and the player at 40/40 HP. `input_released:true`; the post-cancel state read and follow-up `ping` passed.
- This regression confirms safe cancellation and channel recovery after cancellation. It is not a timeout test or a world-change-during-controller test. Local report: `local evidence directory (excluded from package)`.

Slot 10 was loaded and confirmed in both runs. No game save was written; all 60 existing saves retained their SHA-256 values. Baseline Autorun DLL (`3A05247F…`), configuration (`A3B4D36D…`), System DLL (`C8FD0166…`), and response were restored. Helper processes and Gothic process ID (`[local testbed path]`) were recorded in the private log; after normal close and Alt+F4 failed, only the verified PID/path was closed. Final state: 0 testbed processes, no request/lock in the fresh channel. The old expired request in the default channel was left untouched.

## C/D/G — repeated route-helper, NPC and event runtime on B3F2EEF0 — 2026-12-05

`Invoke-JournalEventsRuntime-B3F2EEF0.ps1` exited 0 on the exact B3 DLL. It used a fresh, one-run exchange directory through local testbed configuration; the previous default request was left untouched. The route helper traversed `NW_XARDAS_TOWER_04`→`NW_XARDAS_TOWER_PATH_01`: 4/4 segments, 3,506.387 units of movement, 10,793 ms, every segment `target_reached` and `input_released:true`, HP 40/40, with no combat interruption. This is a healthy route, not a death or stuck test.

The helper report showed a sampled Xardas substate change from `(43) Ref:3`→`(48) Ref:3`; action `ZS_READ_BOOKSTAND`, routine `RTN_START_100`, and 15 active perception callbacks remained constant. Two explicit journal reads produced two `world.journal_observed` events; the page did not change, so `world.journal_state_transition` was not observed. Event filtering and a capacity-32 ring passed validation, with `dropped_total:12`. Three triggers and one mover were inspected; none was activated in this run.

The corrected harness recorded route helper process ID, its verified full PowerShell path, and exit code 0 in a private sidecar and process log. Gothic process ID at `[local testbed path]` was closed after normal close and Alt+F4 failed; the final check found 0 processes. The config and baseline Autorun DLL were restored to SHA `A3B4D36D…` and `3A05247F…`; all 60 existing saves retained their SHA-256 values. The fresh exchange directory has no request or lock. The earlier expired request in the default directory remains unchanged. Evidence: `local evidence directory (excluded from package)`.

## H — partial watcher runtime on DLL B3F2EEF0 — 2026-12-05

The watcher collected 14 samples: 3 `running`, 10 `loading_or_transition_observed` alongside an unresponsive window, and 1 `exit_observed`. It exited with code 0; 2 probes succeeded and 1 returned `timeout_observed`. The main slot 10 load was accepted (`status=loading`), but the harness did not obtain a final `save_status`: its client query encountered an unprocessed request, which was preserved. The harness as a whole failed, so this is not a full load-cycle PASS.

After the process exited, an expired watcher `ping` request remained without its matching cancellation marker; the previous cleanup rule required both. The game process ID and its full testbed path, watcher process ID, and harness process ID were recorded; all have exited. The SHA-256 values of all 60 saves were unchanged, and the baseline DLL/config/response files were restored, but the request remained. No process or lock remained. A later client fix removes this marker dependency only for the watcher's own expired probe after a confirmed process exit; an automated fixture checks it, not a new Gothic runtime test. Evidence: `local evidence directory (excluded from package)`.

In isolated Gothic runtime on the exact `B3F2EEF0` DLL, owned slot 10 was loaded. While recording, two explicit `journal_read` calls (`section=missions`, `offset=0`, `limit=5`) returned the same single mission, `Das Auge Innos`, with status `running` and one entry. They produced two filterable `world.journal_observed` events with `result_observation` capture mode; event metadata included an entry fingerprint but no entry text. `events_start` returned the `journal_observation` category. The journal page did not change, so this run did not observe `world.journal_state_transition`; runtime emission of that event remains unconfirmed.

The same run confirmed a sampled Xardas substate transition on this DLL (`ZS_READ_BOOKSTAND_LOOP/R/(8) Ref:3`→`.../(12) Ref:3`), three passive trigger inspections, one mover inspection, exact event filtering, and capacity-32 ring overflow (13 dropped records). No trigger or mover was activated; the route was skipped. This is evidence for the listed paths, not a full regression of all commands.

Harness `Invoke-JournalEventsRuntime-B3F2EEF0.ps1 -SkipRoute` exited 0. process ID (`[local testbed path]`) was verified; normal close and directed Alt+F4 failed, so only that process was closed after rechecking its PID and path. All existing save files retained their SHA-256 values. The baseline Autorun DLL `3A05247FEB18F6C282E61CC7B3DBC7420511B59035ED8317E924703259CA871A`, config `A3B4D36DB6200015C6A92FFAC648515493D9D65AFBFFE14726789942AD2FA87C`, System DLL `C8FD0166E418CF7BFC3058CD52D2C4008C48553932B3EC55B3696BBB6685C7FA`, and response were restored; no request/lock remained and the final testbed process count was 0. Local evidence: `local evidence directory (excluded from package)`.

## B/D/F — runtime trade event and equipment runner on DLL B3F2EEF0 — 2026-12-05

Two separate runs in isolated Gothic used the exact `B3F2EEF0` DLL, loaded test slot 10, and did not save the game. The `equipment-change.pl.json` sequence passed 7/7 steps in 22,004 ms: state reads, dagger equip, draw, sheath, unequip, and a final inventory read. Engine reads confirmed each change; draw and sheath reported `input_released:true`, and `inventory_unequip` confirmed its result. The dagger remained in inventory, the weapon was sheathed, and the final `ping` reported a ready world.

Orlan's trade sequence passed 23/23 steps in 62,775 ms. Test setup used player_teleport in the isolated testbed; dialogue and the transactions themselves used normal game operations. Through normal dialogue and the trade interface, it committed a one-dagger sale (inventory 1→0, gold 0→1), then purchased one arrow (NPC stock 21→20, player inventory 0→1, gold 1→0). The `trade.transaction_confirmed` event confirmed the purchase; final inventory held one arrow and no dagger. The final `ping` passed.

After both runs, the baseline DLL, configuration, and System DLL were restored; all 60 existing save files retained their SHA-256 values, no request or lock remained, and the final check found 0 testbed processes. These are direct runtime results for DLL B3, not build 8D.

## Route helper regression — DLL B3F2EEF0 — 2026-12-05

After updating `Invoke-DevBridgeRoute.ps1`, helper tests passed 7/7. Fixtures simulated contradictory `ok:true`, `target_reached:true` responses with `player_health_end:0` and with `error_code=player_dead`, followed by stale `player_state` samples showing a living player; both returned `FAILED`, `player_died:true`, `all_waypoints_reached:false`, `reason=player_dead`, and `input_released:true`. The other death, stall, and healthy-route cases also passed. This is automated validation, not a Gothic simulation.

On the exact `B3F2EEF0` DLL, a healthy route in isolated Gothic passed after one request from `NW_XARDAS_TOWER_04` to `NW_XARDAS_TOWER_PATH_01`: 4/4 segments, 3,514.286 units moved, 22,812 ms, every segment `target_reached`/`input_released:true`, health 40/40, `player_died:false`, and `all_waypoints_reached:true`. The starting position was 377.485 units from the start waypoint. No death was induced; runtime detection of death after a waypoint remains open.

process ID (`[local testbed path]`) was verified; normal close and Alt+F4 failed, so only that process was closed after rechecking its identity. All existing save hashes were unchanged; baseline DLL/config/System DLL/response were restored, request/lock were absent, and the final testbed process count was 0. Evidence: `journal-events-runtime-B3F2EEF0-20261205-032219/`. This earlier run did not record the route-helper PID; the corrected harness and confirmed PID/path/exit record appear in the later run above.

## Previous v0.4.0 build — 8D79A7F7 (local, unpublished)

x86 Release DLL SHA-256 `8D79A7F792BB88110648005D91E2AEECCDC7E31889F30CD242E5139E38F55EE1` (built 2026-12-05 00:18). Build exited 0; existing warnings remain in dependencies and MSVC/Union/Gothic API headers. The API still has 79 commands.

In isolated Gothic runtime on the exact `8D79A7F7` DLL and owned slot 10, passive `trigger_inspect` of CodeMaster `EVT_ORNAMENT_CODEMASTER_BIGFARM_01` (`w2-v3`) returned target `EVT_ORNAMENT_TRIGGER_BIGFARM_01`, three configured switches, and three resolved `oCMobSwitch` VOb references. Flags `order_relevant`, `untrigger_cancels`, and `first_false_is_failure` were false; the activated-slave count was 0 and its handle list was empty. `trigger_search` scanned all 130 triggers without truncation and found six CodeMasters. Three inspections, the exact `world.trigger_observed` filter, capacity-32 ring overflow (7 dropped records), and a follow-up `ping` passed.

The test was passive: no CodeMaster or mover was activated. It confirms the build and the shape/readout of the new fields, but not `OnTrigger`, a trigger effect, or mover movement. In this run, one NPC sample for Xardas (`ZS_READ_BOOKSTAND_LOOP/R/(0) Ref:3`, `ZS_READ_BOOKSTAND`, `RTN_START_100`) was not enough to conclude that AI changed; the later sampled transition is described in a separate section.

On the same `8D79A7F7` SHA, Orlan's trade sequence passed 23/23 in 55,243 ms. The dagger sale was committed (inventory 1→0, gold 0→1), and the one-arrow purchase was also committed (NPC stock 21→20, inventory 0→1, gold 1→0); `trade.transaction_confirmed` identified source `npc`, the final inventory contained only one arrow, and a follow-up `ping` returned `world_ready:true`. The sequence used normal trade/dialogue operations without directly changing gold or inventory; no game save was written. process ID (`[local testbed path]`) was verified and closed; all 60 existing save files retained their SHA-256 values, baseline DLL/config/System DLL/response were restored, no request/lock remained, and the final check found 0 testbed processes.

On the same `8D79A7F7` SHA, the declarative runner sequence `equipment-change.pl.json` passed all 7 steps in 14,703 ms: inventory and initial-state reads, dagger equip (`instance_id:6760`), draw, sheath, unequip, and a final inventory assertion. Engine reads confirmed each change; draw and sheath released input, and `inventory_unequip` returned `result_confirmed:true`. The player ended with one dagger retained, an empty `equipped_weapon`, `weapon_drawn_estimate:false`, and a follow-up `ping` confirmed `world_ready:true`. The test changed state through normal commands and did not save the game. process ID (`[local testbed path]`) was verified and closed; all 60 save files remained unchanged, baseline DLL/config/System DLL/response were restored, no request/lock remained, and the final check found 0 testbed processes.

On the exact `8D79A7F7` DLL, the natural touchplate `w2-v19` → mover `EVT_XARDAS_SECRET_01` path was also tested. Without teleportation, the player traversed 18/18 waypoints (`target_reached`), covering 3,977.756 units; input was released after each segment, HP stayed at 40/40, and no death was detected. The final approach moved the player 38.120 units; the `vob_interact` response was only `submitted`, so it was not itself proof of success. Subsequent observations confirmed `world.vob_interaction_confirmed`, `player_bound_to_mob:true`, input release, and the touchplate transition from 0/0 to 1/1. The linked mover changed from `closed`, keyframe 0, Y=5140.820 to `open`, keyframe 1, Y=5720.820 (+580); four movement samples and `world.mover_callback` were recorded. This confirms this specific normal interaction chain, not generic CodeMaster activation or every trigger class. No save was written; the baseline was restored.

On the same DLL in a separate run, normal interaction with an already-unlocked `CHESTBIG` (`w2-v16`) changed state/target from 0/0 to 1/1. The `world.vob_interaction_confirmed` event reported `player_bound_to_mob:true` and `input_released:true`. This confirms interaction with an already-unlocked object; it does not test a lock requiring a key or the chest contents. In this run the event ring (capacity 32) reported overflow with 8 dropped records.

Two separate short `player_move` runs were also performed on the exact `8D79A7F7` SHA in slot 10. The `lateral_heading_forward` fallback moved the player sideways: `strafe_left` by 49.991 units (signed lateral −48.795; 15 AI frames), and `strafe_right` by 48.480 units (signed lateral +47.698; 19 AI frames). Both directions had the expected displacement sign, `orientation_restored:true`, `input_released:true`, and `world_matched:true`; HP stayed at 40/40, the player remained alive, and the final `ping` passed. This confirms the fallback in use, not the engine's native `GAME_STRAFELEFT/RIGHT` inputs, combat dodging, or obstacle avoidance.

A watcher test in Gothic on the exact `8D79A7F7` DLL started it before loading owned slot 10. The report contained 24 samples: 14 `running`, 9 `window_not_responding` alongside `loading_or_transition_observed`, 11 successful API probes, 10 probes skipped because the exchange was busy, 2 API timeouts, and 1 `exit_observed`. The 00:41:06 timeout (7,719 ms) occurred in a loading sample; `save_load` later completed with a confirmed `save_status` after 22,424 ms, and subsequent probes responded. The watcher reported an API timeout, not a confirmed hang. Its process/load observation validation returned `pass:true`.

The overall harness later failed because `npc_search` found no living NPC after the slot load; this is not a watcher result or a game failure. Cleanup preserved all save files and restored the baseline, but an expired, cancelled watcher `ping` (`64d32528ae8342a4bb1e2300761d18c8`) remained after the game exited, without a lock. After confirming no testbed or watcher process remained, only that request and its matching cancellation marker were removed; an older unrelated cancellation marker was preserved. This exposed and led to a watcher fix: after confirmed process exit it cleans only its own expired probe, preserving unrelated requests and locks. The new automated process-exit fixture passed with the remaining watcher checks.

After the fix, a second, limited Gothic run used the updated watcher with the same DLL. It collected 8 samples: all 7 API probes succeeded, the process ended with `exit_observed`, and the watcher exited with code 0. However, `save_load` was rejected before a transition/loading state was observed, so no timeout or `loading_or_transition_observed` row occurred. This run does not verify the new runtime cleanup path for a timed-out probe after process exit. The rejection cause was not established; contention on the one-request exchange remains a hypothesis. Saves were unchanged, the baseline was restored, and no request/lock remained.

In the next run, with `save_load` responses persisted, slot 10 was accepted (`ok:true`, `status:loading`) and `save_status` confirmed completion after 13,614 ms. The watcher report contained 19 samples: 10 `running`, 8 `loading_or_transition_observed` alongside `window_not_responding`, and 1 `exit_observed`; 8 probes succeeded and 10 were skipped because the exchange was busy. Watcher validation returned `pass:true`. No owned probe timed out, so timeout/exit cleanup remains unverified in runtime. The post-load player state showed 40/40 HP and no death; the harness's final `ping` failed, but its response was not saved and the cause remains unknown. The harness as a whole failed. process ID was verified and closed after normal shutdown/Alt+F4 failed; save hashes and the baseline were restored, no request/lock remained, and the watcher exited with code 0.

After correcting the harness to retry only a request that had not been written because `client.lock` already existed, a full controlled run passed on the same DLL. `save_load` of slot 10 was accepted; `save_status` confirmed completion after 13,146 ms, the post-load player had 40/40 HP and was alive, and the final `ping` passed after one safe retry caused by the watcher lock. The watcher report had 18 rows: 10 `running`, 7 `loading_or_transition_observed` alongside `window_not_responding`, and 1 `exit_observed`; 8 successful probes, 8 `busy` rows, and 1 `timeout_observed`. The timed-out ping (`f74d1307abf74e34980af78d4b9c0a9e`) did not establish a hang or crash. After confirmed exit of process ID, the watcher returned `removed_owned_expired_probe` for the same ID and removed only its own expired request and matching cancellation marker. Watcher validation returned `pass:true`, exit code was 0, and the full harness exited 0. All save hashes and baseline files were preserved/restored; no request/lock remained and the final check found 0 testbed processes.

Testbed process ID (`[local testbed path]`) was closed after verifying PID/path and after normal shutdown/Alt+F4 failed. All existing save files retained their SHA-256 values; the baseline Autorun DLL, config, System DLL, and response were restored; no request/lock remained; and the final check found 0 testbed processes. No benchmark was run on this DLL. The local v0.4.0 package has not been built/verified for this SHA; the existing ZIP contains an older `019F6C…` DLL.

## C/D — sampled NPC AI transition on build 8D79A7F7 — 2026-12-05

On the exact `8D79A7F792BB88110648005D91E2AEECCDC7E31889F30CD242E5139E38F55EE1` DLL, passive `npc_inspect` samples of the same Xardas (`w2-v2`, `NONE_100_XARDAS`) showed a substate change from `ZS_READ_BOOKSTAND_LOOP/R/(3) Ref:5` to `ZS_READ_BOOKSTAND_LOOP/R/(8) Ref:3`. The plugin emitted `world.npc_state_transition` (event ID 5, `capture_mode:result_observation`, `observation_method:npc_inspect_sampling`) and a matching `world.npc_observed` snapshot. `current_action` and `next_action` remained `ZS_READ_BOOKSTAND`, routine `RTN_START_100`, phase 0, `state_id` 9692, and `perception_active_raw` 15. This confirms a substate change observed between explicit reads; it is not a continuous AI history or evidence of a changed perception target, action queue, movement, dialogue, or combat.

In the same passive run, the `world.trigger_observed` filter returned only the requested type, while the unfiltered read also contained other types. The capacity-32 ring reported overflow, retained 32 events, and reported 11 dropped entries. `trigger_search` found 130 triggers and 3 inspections ran; `vob_search` found 2 movers and 1 inspection ran. The route was skipped; no trigger or mover was activated.

Harness `npc-ai-transition-runtime-8D79A7F7-20261205-023641` exited with code 0; owned slot 10 was loaded. process ID (`[local testbed path]`) was verified. After the run, all pre-existing saves retained their SHA-256 values, the baseline Autorun DLL, config, System DLL, and response were restored, no request/lock remained, and the final check found 0 testbed processes. The DLL and API count of 79 commands did not change; no new build was produced.

## Previous v0.4.0 build — C70A351C (unpublished)

x86 Release DLL SHA-256 `C70A351C63415862D2A49F3C2438455B26F5BF1C3FE4FAE8CF363EF880374BA1` (built 2026-12-04 22:31). The build completed successfully; warnings came from Union/Gothic API dependencies. Protocol mocks exited 0 with 8/8 checks and 79/79 command names.

In Gothic runtime on the exact C70A351C DLL, `npc_inspect` emitted a `world.npc_observed` snapshot, and a filtered read returned `world.npc_state_transition` in `result_observation` mode, event ID 5. It compared Xardas `NONE_100_XARDAS`: `ZS_READ_BOOKSTAND_LOOP/R/(2) Ref:5`→`ZS_READ_BOOKSTAND_LOOP/R/(7) Ref:3`; action `ZS_READ_BOOKSTAND`, routine `RTN_START_100`, phase 0, and all 15 active perception callbacks remained unchanged. This confirms an observed substate change between explicit `npc_inspect` calls; it is not a continuous or complete AI history.

In the same run, the `world.trigger_observed` filter returned 3 records. A capacity-32 ring reported overflow, retained 32 records, and reported 11 dropped (IDs 12–43); 130 triggers and 2 movers were found, with 3 triggers and 1 mover passively inspected. Route execution was skipped; no combat, trade, trigger, or mover action was run. Slot 10 loaded with confirmation after 18,809 ms.

Testbed process ID (`[local testbed path]`) was closed after verifying PID/path and after normal shutdown/Alt+F4 failed. DLL/config/response restoration and save-hash verification passed; no request/lock remained, and the final check found 0 testbed processes. No benchmark was run on C70A351C. The local ZIP from December 2 (SHA `95F66127D3688618E283DBB949631D7053C43D413E57956DE7B68015673E8C9E`) contains DLL `019F6C38602576D2A78E49FB0FDB154C7B819C5A89EEF664E2639A1B1AEDEFB9`, not C70A351C.

The results below are from earlier DLLs and are not a full regression for C70A351C.

## Previous candidate — build 4714A307 (unpublished)

x86 Release DLL SHA-256 `4714A307FA208204845BC4672358E1AB3C30CEEDCD1685949034FE98CD36A435` (built 2026-12-04 22:08). The build completed successfully; protocol mocks passed all 8 groups and routed 79/79 command names. The API command count is unchanged at 79.

In a targeted runtime test on the exact 4714A307 DLL, `npc_inspect` of Xardas recorded `world.npc_observed`; the filtered read returned one matching snapshot in `result_observation` mode (event ID 3), with action `ZS_READ_BOOKSTAND`, 760/760 HP, and 15 perception callbacks. This confirms recording an explicitly requested snapshot, not an automatic AI history. In the same run, the `world.trigger_observed` filter returned 3 records, and a 32-entry ring reported overflow, retained 32 records, and reported 9 dropped; 130 triggers and 2 movers were found, with 3 triggers and 1 mover passively inspected. Route execution was skipped; no trigger or mover was activated.

Owned test slot 10 loaded with `result_confirmed:true` after 19,334 ms. Testbed process ID (`[local testbed path]`) was closed by the harness after normal shutdown and Alt+F4 failed, after verifying PID and path. Baseline DLL/config/response restoration and save-hash verification passed; no request/lock remained, and the final check found 0 testbed processes.

No benchmark was run on 4714A307. The only recorded result is a short historical idle comparison in the intro scene: two 15.02 s samples used 15.234 s of process CPU without the DLL and 15.188 s with the plugin (a 0.35 percentage-point difference, within noise); this does not measure the current DLL or active scans. The local ZIP dated 2026-12-02 has SHA-256 `95F66127D3688618E283DBB949631D7053C43D413E57956DE7B68015673E8C9E`, and its embedded DLL has SHA `019F6C38602576D2A78E49FB0FDB154C7B819C5A89EEF664E2639A1B1AEDEFB9`; it does not contain 4714A307 and is not a publication candidate.

The results below are from the earlier 6DAC53FE DLL and are not regressions on 4714A307.

## Previous v0.4.0 runtime candidate — build 6DAC53FE

x86 Release DLL SHA-256 `6DAC53FE96657F36CC925A85E73A580F418BCDEEF98B501CCADE824597BCE53C` (built 2026-12-04 16:01). The API has 79 command names. The build passed; mock and client-test results apply to the automated layer and do not prove every command's in-engine semantics.

Isolated Gothic runtime on exactly 6DAC confirmed: Orlan trade 23/23 with the sale and purchase committed by the engine; drop/pickup 5/5; equip/draw/sheath/unequip 7/7; unlocked chest state 0/0→1/1; an attack regression (Sheep 10→5 HP), controller cancellation and timeout with `input_released:true` and a follow-up ping. An outer route reached 4/4 segments, and a separate route inside the tower reached 18/18 segments without teleporting. The `lateral_heading_forward` fallback moved the player 212.278/212.021 units in the two directions. Two Xardas runs showed a substate change within the same action (15 perception callbacks remained registered). Event filtering and a 32-entry buffer overflow were confirmed. A normal touchplate interaction changed 0/0→1/1; its linked mover reached `closed`→`open`, keyframe 0→1, and a mover callback was recorded.

Limitations: the attack on this SHA was not a target-defeat run; target defeat remains accepted evidence from a historical build. Parry and dodging remain experimental. A locked door rejected interaction without a key; slot 9 lacked `ITKE_XARDAS`, so the harness did not try the locked chest. CodeMaster hooks and full event/NPC diagnostic coverage remain incomplete. Runtime stuck detection was checked, but route-death detection is confirmed only by automated fixtures. The watcher recognized actual `save_load` activity; a separate test read the historical Gothic2.RPT, and native strafe remains unconfirmed. The core v0.3.0 commands passed 7/7 runtime compatibility checks on 6DAC.

After the progress report, route-helper validation passed 4/4: death observed with a zero-length observation window, death reported by a failed movement response, `movement_stalled`, and a healthy route. The death and stalled cases are automated fixtures. A separate Gothic probe on 6DAC aimed at a point 254.951 units away ended `player_walk_to` with `movement_stalled` after 52.214 units of movement; `input_released:true`, HP 40/40, the player remained alive, and the follow-up ping passed. This confirms stuck detection and input release in this geometry, not obstacle avoidance. A passive C test showed Xardas substate `(0) Ref:3`→`(9) Ref:3` across 9.5 s with `ZS_READ_BOOKSTAND` unchanged and 15 callbacks stable; a repeat with v0.3.0 compatibility checks showed `(14) Ref:3`→`(18) Ref:3`. All 7 compatibility checks passed on 6DAC. A slot 9 run confirmed a successful load, `inventory_list.total=0`, Xardas at 760/760 HP and 15 callbacks; route execution was skipped and no interaction was sent. The event filter returned 3 records, and the 32-entry ring reported overflow and 44 dropped records. All save hashes and baseline files were preserved, and testbed processes were closed.

After explicit handling for `error_code=player_dead` was added, route-helper validation passed 5/5: death after apparent arrival, `player_unavailable` with 0 HP, a direct `player_dead` response, stalled movement, and a healthy route. For a direct death response the report is `status=FAILED`, `player_died:true`, `all_waypoints_reached:false`, and `input_released:true`. This is mock/helper validation; it does not confirm death detection in Gothic runtime.

Started before loading owned slot 10, the watcher recorded 14 `loading_or_transition_observed` samples; Windows reported `window_not_responding` in those samples. A window-responsiveness signal alone does not establish a hang: `save_load` completed with `result_confirmed:true` after 20,112 ms, and the process later produced `exit_observed`. The watcher collected 73 `running` samples; the full report contains 89 rows. No concurrent API probe was run, to avoid contention with the single-request exchange. That run had no zSpy; a separate test on the current SHA read an existing Gothic2.RPT and reported historical possible_error findings, without attributing them to the current session. Automated watcher validation now passes 8/8 groups, including the distinction between an observed `save_status` response with an active `save_load` and an API timeout.

## H — actual external LogPath

During a separate active testbed session, the watcher observed a responsive process with plugin 0.4.0 and read the existing Gothic2.RPT. It returned eight possible_error entries from historical UNHANDLED EXCEPTION headers. The report dated from November 27 and its SHA was unchanged; these entries do not describe an error in the 6DAC session. This confirms reading and classification of an external file. A live zSpy stream or new game-generated log entry was not tested. A separate automated watcher test with a synthetic process exercised repeated polling: a line appended during observation was detected exactly once, while an earlier neutral line was not reported. This verifies incremental helper reads, not a Gothic log stream.

## I — lateral-movement cancellation on the current DLL

On the exact DLL `6DAC53FE96657F36CC925A85E73A580F418BCDEEF98B501CCADE824597BCE53C`, the slot 10 test cancelled `player_move` `strafe_left` after 509 ms and 145.325 units of movement. The response reported `reason=cancelled`, 33 AI/input frames, `input_released:true`, `orientation_restored:true`, and `world_matched:true`; the player remained alive at 40/40 HP, heading dot was 0.99999998, and the next ping passed. The movement method was `lateral_heading_forward`. This confirms cancellation of the fallback on this DLL; native `GAME_STRAFELEFT/RIGHT`, obstacle avoidance, and combat dodging remain unconfirmed. The baseline DLL, configuration, and System DLL were restored to their recorded hashes; all 60 save paths were unchanged, and no request/lock or testbed process remained.

No comparable benchmark has been performed. The v0.4.0 installation package has not been built or verified against 6DAC; the candidate remains local and is not ready to publish.

## Historical v0.4.0 candidate — build BB2CC3D6 (unpublished)

The historical x86 Release DLL had SHA-256 `BB2CC3D65EAC60E575514672674DACB71D0A265BB50C348FC13C201571E6029C`. The build passed (exit code 0); mock routing passed 79/79 commands, sequence validation passed 13/13, and route-helper logic passed 3/3. These are build and automated-test results, not runtime proof for every command.

Runtime in isolated slot 10 confirmed `npc_inspect` and the new `perception` fields for a living Xardas (760/760 HP): `active_raw:15`, 15 registered callbacks, and raw function IDs. Two snapshots 4,011 ms apart showed `active_time_raw` 158→169, `action_elapsed` +4,011 ms, and `ZS_READ_BOOKSTAND_LOOP` moving from `Ref:3` to `Ref:4` while `ZS_READ_BOOKSTAND` remained the action. This observes one NPC while reading; it does not test perception during combat/dialogue or establish a general cause of AI behavior.

On the same SHA, `trigger_search` found 130 objects; passive inspections performed 3 `trigger_inspect` calls and 1 `mover_inspect` out of 2 found movers. The `world.trigger_observed` filter returned only matching records, and a capacity-32 ring reported `overflow:true`, `dropped_total:7`, and retained 32 records after 33 further inspections. Nothing was activated.

The watcher on this build recorded 7 `running` observations (`responding:true`), 7 successful pings for plugin 0.4.0 with the world ready (212–1,206 ms), and one `exit_observed` row for testbed process ID; the watcher itself exited with code 0. Load-vs-hang classification and external log reading have not yet been tested. Session telemetry is not a benchmark. Cleanup passed: saves were unchanged, baseline DLL/config/System DLL and response were restored, no request/lock remained, and no testbed process is running.

The complete route and trade results below belong to the previous DLL `0827D7B3`, not current SHA `BB2CC3D6`. The v0.4.0 installation package has not been updated or verified against `BB2CC3D6`; the candidate remains local and is not ready to publish.

## Previous v0.4.0 candidate — build 0827D7B3

The x86 Release DLL had SHA-256 `0827D7B32428A82970F20921CA650A45B25C184434A9D0FAE6D4B136F658E0F0`; runtime reported plugin `0.4.0`, protocol 1. On this build, Orlan dialogue and a 22/22 sale/commit and buy/cancel sequence were confirmed, as was reading packed inventory through the engine's `UnpackAllItems`.

In isolated slot 10, the route helper moved to `NW_XARDAS_TOWER_04` without teleporting, then reached `_03`, `_02`, and `NW_XARDAS_TOWER_PATH_01`: 4/4 `target_reached`, `input_released:true`, 3,492.605 units total, and HP 40→40. After each segment the helper performed a mandatory `player_state` read; runtime detected no death, health loss, or enemy. Separate route-report logic tests simulated death after an apparent arrival and in the movement response (3/3 tests); no death was deliberately induced in Gothic.

On this build, `trigger_search` found 130 objects; passive trigger/mover inspections generated events that were read with a type filter. The `world.trigger_observed` filter returned the 3 matching records, while the unfiltered read also contained `runtime.initialized` and `world.mover_observed`. After 33 further inspections, a capacity-32 buffer reported `overflow:true`, `dropped_total:7`, and retained 32 records. No trigger or mover was activated; their effects and activation history remain unconfirmed.

An additional runtime test on the same SHA (isolated slot 10, Gothic process ID) found a living `NONE_100_XARDAS` (760/760 HP). `npc_inspect` returned active routine `RTN_START_100`, current/next action `ZS_READ_BOOKSTAND`, and state `ZS_READ_BOOKSTAND_LOOP`; this confirms diagnostic fields for one snapshot, not an AI state change over time. The watcher recorded 5 `running` observations, 4 `ping` responses (229–411 ms) for plugin 0.4.0 with the world ready, and one `exit_observed` row for the selected PID and path. All samples reported `responding:true`. Loading/hang classification and external log analysis have not yet been tested. Memory telemetry in this short session was about 465 MB working set and 476 MB private bytes; it is not a comparable benchmark or a measurement of plugin overhead.

The protocol mock passed routing for 79/79 commands and sequence validation passed 13/13. These automated results are separate from the runtime tests above. The candidate and modified route-helper script remain local; no release was published. The testbed baseline DLL/config/System DLL were restored; prior save files remained unchanged, no request/lock remained, and no testbed process is running.

## Historical v0.4.0 candidate — build B9F0E1E9

The historical x86 DLL had SHA-256 `B9F0E1E9978D3051921331CD09F3989BA48158630BD1DEBDF3A1878FF92DBC96`. In isolated Gothic, the controller made 1 attack and 1 block attempt; the Goblin and player hit each other for 5 HP (20→15, 40→35). Runtime later recorded 51 isDefending/PARADE frames, but the Goblin hit resolved with victim_defending_at_resolution:false. The controller ended after 4,100 ms with max_attack_attempts; input_released:true and a follow-up ping worked. Damage reduction and target defeat are unconfirmed on this SHA.

The source mock test passed routing for 79/79 command names, selected payload fields and JSON types, slot confirmation, deadlines, and cancellation; this is not semantic command execution in the engine. The mock test was not repeated after those AI-hook changes.

The local v0.4.0 ZIP at that time contained the `019F6C38` DLL and did not match candidate `B9F0E1E9`. The candidate remained local; no tag or public package existed. The testbed was restored to its baseline DLL and configuration, saves remained unchanged, and no testbed process remained.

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
- World changes during active movement and conflicts with other plugins were not tested. No comparable benchmark exists for the final DLL; earlier-build measurements are documented in the [changelog](../../../CHANGELOG.en.md).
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

The Gothic II runtime copy is excluded by the repository-root repository ignore rule ignore rule. Game files remain local and are not part of the public source or release package.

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
- Evidence: `local evidence directory (excluded from package)`. process ID (`[local testbed path]`) was closed after normal shutdown and directed Alt+F4 failed, after verifying PID and path. The testbed was restored to baseline Autorun DLL `3A05247FEB18F6C282E61CC7B3DBC7420511B59035ED8317E924703259CA871A`, config `A3B4D36DB6200015C6A92FFAC648515493D9D65AFBFFE14726789942AD2FA87C`, and System DLL `C8FD0166E418CF7BFC3058CD52D2C4008C48553932B3EC55B3696BBB6685C7FA`; all 66 saves were unchanged, request/lock files were absent, and no testbed process remained.

## Module A — armed auto-block on build 5AD6FBB1 (2026-12-03)

- Candidate x86 DLL SHA-256 `5AD6FBB1946162DE396E2F143547D0748CE8164DC27861B57BF3F6E3ACE692EC`; isolated Gothic in NEWWORLD, owned slot 10, dagger equipped and drawn. `BeamTo` moved the player 1,331.811 units only during pre-combat setup.
- The `max_attack_attempts:1` test confirmed that the controller no longer ended immediately after submitting the attack. It made 1 attempt and confirmed 1 hit; Goblin HP fell 20→15 (5 actual HP loss), player remained at 40/40 HP. It ended after 4,836 ms with `reason:max_attack_attempts` and `input_released:true`.
- Auto-guard submitted 25 `oCMsgAttack::EV_PARADE` messages during a 2.5 s window; `isDefending` and fight move `PARADE` were observed for 160 frames. The Goblin dealt no damage during the guard, so damage reduction was not confirmed.
- The follow-up `ping` succeeded. process ID (`[local testbed path]`) was closed after verifying PID and path. The Autorun DLL, config, and System DLL were restored to verified baseline hashes; all 66 saves were unchanged, request/lock files were absent, and no testbed process remained. Evidence: `local evidence directory (excluded from package)`.

## Module A — historical auto-block on build 57514702 (2026-12-03)

- x86 DLL SHA-256 57514702A7FE11752674D31BD7E1EF5CDA114A4BBD9CAA76570CB25D23A0086C; isolated Gothic, owned test slot, dagger equipped and drawn. BeamTo was used only to prepare the position before combat.
- The first PREHIT sample was outside guard range: distance 160.979 against a limit of 160. On the next before_engine_ai hook sample, distance was 148.414; the controller then sent oCMsgAttack::EV_PARADE, 126 ms after the first sample and before the target changed to its next fight move.
- The controller submitted 11 messages. isDefending/PARADE was observed for 177 frames. The player remained at 40/40 HP and the Goblin at 20/20; no damage event occurred during the guard. Result: 1 attack attempt, 0 player hits, reason:max_attack_attempts, 4,648 ms, input_released:true; the next ping worked. This confirms early submission and a defense state, not damage reduction.
- The testbed was restored to baseline DLLs and configuration; all 66 save files were unchanged and the testbed process count was 0. Target defeat was not confirmed on build 57514702.

## Module E — natural touchplate and mover test on exact DLL B3F2EEF0 (2026-12-05)

- Harness `Invoke-TouchplateMoverCompletionRuntime-B3F2EEF0.ps1 -SkipRoute -SkipChestInteraction` exited with code 0. The isolated testbed, owned slot 10, and x86 Release DLL SHA-256 `B3F2EEF0F69BA78C239A6220B7D0F3E1479D250D3914E1B38B5C0364826EEC76` were used.
- The separate route probe was skipped, but the trigger test performed actual traversal without teleportation: the WayNet plan contained 23 waypoints, and the player physically reached 23/23 using `player_walk_to` from `NW_XARDAS_TOWER_04` to `NW_XARDAS_TOWER_IN1_32`. The sum of `distance_moved` across these segments was 8,860.674 units in 29,494 ms; every segment reported `target_reached` and `input_released:true`. Health stayed at 40/40 and the player remained alive. The final approach to the switch moved the player 45.088 units and also released control.
- Switch touchplate `w2-v19`, linked through resolved target `EVT_XARDAS_SECRET_01`, changed state 0→1. The initial `vob_interact` response was `status:"submitted"` and `result_confirmed:false`, so success was not inferred from that response alone. A later `world.vob_interaction_confirmed` event matched the interaction ID, confirmed `player_bound_to_mob:true` and `input_released:true`, and the final switch read confirmed the state change.
- The linked mover `EVT_XARDAS_SECRET_01` changed from `closed`, keyframe 0, Y=5,140.820 to `open`, keyframe 1, Y=5,720.820 (+580). Three `opening` samples and a final `open` sample were observed; one mover callback was recorded, and the harness ended with `confirmed:true`, `reason=touchplate_mover_final_state_confirmed`.
- The event ring with capacity 32 reported overflow and 54 dropped entries. Three inspections emitted filterable `world.trigger_observed` events. The CodeMaster was not activated. Chest setup was explicitly skipped (`-SkipChestInteraction`); a separate chest interaction was not tested in this run.
- Game process ID (`[local testbed path]`) and harness process ID were recorded in the local process log; after verifying PID and path, both were closed. All existing save files retained their SHA-256 values; the baseline Autorun DLL, configuration, System DLL, and response were restored. No request or lock remained, and the final testbed process count was 0. Local evidence: `local evidence directory (excluded from package)`.

## Module B — chest interaction with w2-v16 on exact DLL B3F2EEF0 (2026-12-05)

- Harness `Invoke-WorldInteractionRuntime-B3F2EEF0.ps1 -SkipRoute` exited with code 0. The isolated Gothic used owned slot 10 and x86 Release DLL SHA-256 `B3F2EEF0F69BA78C239A6220B7D0F3E1479D250D3914E1B38B5C0364826EEC76`.
- Diagnostics distinguished locked chest `w2-v15` (`locked:true`, requiring `ITKE_XARDAS`, which was absent from inventory) from accessible, unlocked `w2-v16`. The harness did not submit an interaction to the locked object; it selected `w2-v16` as a safe fallback, initially state/target 0/0, `locked:false`, `player_can_open_estimate:true`.
- `player_teleport` (`oCNpc::BeamTo`) was used for setup, moving the player 4,849.566 units before the actual interaction. Then `player_walk_to` moved the player from `[30259.428,4351.153,-14765.160]` to `[30116.996,4345.695,-14807.963]`: `distance_moved=148.824`, `reason=target_reached`, `target_reached:true`, `input_released:true`, health 40/40. No teleport was used during the interaction itself.
- The `vob_interact` response for `w2-v16` had `status:"submitted"` and `result_confirmed:false`. A later `world.vob_interaction_confirmed` event confirmed actual `GAME_ACTION` use; final `mob_inspect` and `lock_state` showed state/target 1/1 and `locked:false`. The evidence is the observed final state, not the `submitted` response.
- All 60 existing save files retained their SHA-256 values; the game was not saved. Baseline Autorun DLL, configuration, System DLL, and response were restored. Game process ID (`[local testbed path]`) and harness process ID were recorded with paths and closed; no request or lock remained, and the final testbed process count was 0. Locked chest `w2-v15` was not opened. Local artifact: `local evidence directory (excluded from package)`.
- A local inconsistency in `locked-chest-selection.json` was reconciled: the raw file named `w2-v16` as `target_vob_id`, but its `lock` field still described `w2-v15` and its fallback flag was wrong. Raw results were not overwritten; `selection-reconciliation.json` records the correct link among initial inspection, event, and final inspection. The local harness generator was corrected.

## Module H — watcher during loading and lifecycle on exact DLL B3F2EEF0 (2026-12-05)

- In isolated Gothic, using owned test slot 10 and the x86 Release DLL with SHA-256 `B3F2EEF0F69BA78C239A6220B7D0F3E1479D250D3914E1B38B5C0364826EEC76`, `save_load` was accepted and `save_status` confirmed `status:completed`, `result_confirmed:true`, slot 10, and `world_ready:true`. The plugin-reported operation time was 17,558 ms; after loading, the player was alive at 40/40 HP.
- The watcher recorded 23 rows: 11 `running`, 11 `window_not_responding` during transition load, and `exit_observed` for the selected process. `loading_or_transition_observed` appeared 12 times. The report recorded 7 successful probe responses, 13 probes skipped as `busy`, one `response_error`, and one API timeout. The timeout is distinguished from process failure; later responses confirmed API recovery.
- After confirmed process exit, the watcher removed only its own expired `ping` request (`removed_owned_expired_probe`) and matching cancellation marker. The watcher exited with code 0; the harness exited with code 0. This does not show that every probe during loading responds within a short deadline.
- Process observations during this session (not a benchmark): maximum working set 480,391,168 B, private bytes 482,222,080 B, 44,942 handles, and CPU time 24.8125 s. No comparative B3 performance benchmark was run.
- All 60 existing saves retained their SHA-256 values; the baseline DLL, configuration, and System DLL were restored. The default expired request was left untouched; the fresh test channel ended without a request or lock. No testbed process remained after the run. This confirms load/watch/exit cleanup on B3, but game logs were not attached.

## Modules G/I — cancelled lateral movement on exact DLL B3F2EEF0 (2026-12-05)

- Isolated Gothic, owned slot 10; `save_load` completed with `result_confirmed:true` and `world_ready:true`. The test used the current x86 Release DLL, SHA-256 `B3F2EEF0F69BA78C239A6220B7D0F3E1479D250D3914E1B38B5C0364826EEC76`; DLL code was unchanged.
- Two `player_move` lateral actions were cancelled after 750 ms. `strafe_left`: `error_code:cancelled`, method `lateral_heading_forward`, `distance_moved=244.197`, projection on the initial `orientation.right` axis = −244.076. `strafe_right`: `error_code:cancelled`, `distance_moved=188.806`, projection = +188.760. Recomputed vector lengths agree with the API values within 0.00001.
- Both responses had `input_released:true` and `orientation_restored:true`; the player remained alive, and the later `ping` succeeded. This confirms fallback lateral movement and cancellation/input release for short operations on B3. It does not confirm native engine strafe input, behavior during long movement, or traversability of arbitrary routes.
- The harness exited with code 0. Existing saves retained their SHA-256 values, the baseline Autorun DLL/config/System DLL were restored, the alternate test channel ended without a request or lock, and no testbed process remained. No new build or API command was added; the count remains 79. No comparative benchmark has been run.

## Modules B/G/I — limited locked chest without key attempt on exact B3F2EEF0 DLL (2026-12-05)

- Owned slot 10, isolated testbed, x86 Release DLL SHA-256 `B3F2EEF0F69BA78C239A6220B7D0F3E1479D250D3914E1B38B5C0364826EEC76`. Target `w2-v15`, visual `CHESTBIG_NW_NORMAL_LOCKED.MDS`, was selected; `lock_state` reported `locked:true`, required key `ITKE_XARDAS`, no key and no lockpicks in inventory. Before interaction, chest state/target was 0/0.
- In exchange-channel D, the attempt to walk to a safe point in front of the chest ended with `player_walk_to: movement_stalled` after 2,639 ms: `distance_moved=35.800`, `target_distance=43.853`, `target_reached:false`, `input_released:true`, `orientation_restored:true`; the player remained at 40/40 HP. A later `player_state` differed from the controller response's `end_position` by about 63 units, and the distance from the chest returned to 205.944. The cause of this discrepancy is unknown.
- `vob_interact` returned `interaction_unavailable` (“engine rejected interaction with this mob”). The chest remained locked, state/target stayed 0/0; no confirmed or unconfirmed interaction event was recorded; the player remained alive at 40/40 HP. This is evidence of a safe rejection and input release, but it does not pass the full “missing key” path test: movement did not reach its target and the engine error does not state why it refused.
- Two earlier iterations of the same harness were also not counted as positive tests: at a distance of 205.511 the engine returned the same generic error; walking directly into the chest center reported `movement_stalled`, and the player's later state did not match the movement response's end position. The local harness predicate was tightened so these cases no longer pass.
- Testbed and harness processes were logged with PID/path and closed. Baseline DLL/config/System DLL were restored, all existing save hashes were retained, channel D ended without request/lock, the historical default-channel request was left untouched, and no testbed process remained. Private evidence: `local evidence directory (excluded from package)`.
- The candidate DLL and API did not change: B3F2EEF0, 79 commands. This attempt confirmed neither a benchmark nor successful interaction with a locked chest; the earlier successful interaction with an unlocked chest remains separate evidence.

## Modules B/G/I — `player_walk_to` settling and locked chest without a key on exact DLL B0C969C5 (2026-12-05)

- Isolated Gothic II, owned slot 10, exact x86 Release DLL SHA-256 `B0C969C59DD0FEAE4E3748430121CF78927828B8A044E70515FA8D9EC2694BF4`, 79 commands. `player_walk_to` supplied `GAME_SLOW` over 34 AI frames, moved 37.781 units, and completed after 889 ms with `reason:target_reached`, `target_reached:true`, `position_settled:true`, `settlement_ms:727`, and `target_distance:4.690` at tolerance 25. HP remained 40/40 and input was released.
- A separate `player_state` read after the response differed from `end_position` by 0.036 units. This confirms stable completion for this movement attempt at this point; it does not confirm arbitrary route traversability or pathfinding.
- `w2-v15` remained locked (`locked:true`, state/target 0/0); inventory contained neither `ITKE_XARDAS` nor lockpicks. After reaching the approach point, `vob_interact` returned `interaction_unavailable`. No confirmed or unconfirmed interaction event was recorded, and HP remained 40/40. The safe no-key path passed; the generic engine error still does not identify the precise refusal cause.
- For comparison, an earlier run without `GAME_SLOW` on exact DLL B502E63F overshot the same point and returned `target_overshot`, `target_distance:95.245`, and `position_settled:true`. This distinguishes a failed approach from stable response reporting.
- The harness passed; every existing save retained its SHA-256, the baseline Autorun DLL/config/System DLL were restored, the test channel ended without a request or lock, and the Gothic/helper processes were closed. No benchmark was run. Candidate remains local; no publication.

## Modules I/G — player-control and settling-cancellation regression on exact DLL 57170021 (2026-12-05)

- Isolated Gothic II, owned slot 10, x86 Release SHA-256 `57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4`, 79 commands. `Invoke-PlayerControlTests.ps1` passed: `player_move forward` covered 251.155 units over 36 AI frames and ended with `duration_elapsed` and `input_released:true`; player HP was 40/40.
- In the same run, `player_walk_to` used `GAME_SLOW`, processed 8 AI frames, moved 38.299 units, reached tolerance 45 at a final distance of 15.754, and returned `target_reached` with `position_settled:true`. Settling took 700 ms; a separate `player_state` differed from the response endpoint by 0.011 units. There was no HP loss or combat interruption.
- A `player_move forward` request with a 100 ms duration was cancelled 275 ms after publication. The response had `error_code:cancelled`, `settlement_ms:187`, `input_released:true`, and measured movement of 56.296 units. Since cancellation arrived before the 200 ms stability threshold, this confirms cancellation during the settling phase, beyond cancellation during input injection. The next `ping` and `player_state` succeeded, and the player remained alive.
- Harness PASS. Slot 10 and all pre-existing save files retained their SHA-256 values. The game created a six-file working `saves/current` copy; after verifying it matched owned slot 10, it was moved into the private evidence folder. The baseline Autorun DLL/config/response were restored or verified, as was the System DLL. Gothic process ID, full path `[local testbed path]`; graceful close and Alt+F4 failed, so only this process was terminated after rechecking PID/path. Helper PIDs/paths are in `local evidence directory (excluded from package)`; testbed process count afterward: 0.
- No API command was added and no benchmark was run. The no-key chest result on DLL B0C969C5 remains separate historical evidence.

## B/F — equipment and drop/pickup on exact DLL 57170021 — 2026-12-05

- equipment-change.pl.json passed all 7 steps in 15,371 ms. In owned slot 10, one ITMW_1H_VLK_DAGGER (instance6760) was equipped and drawn, then sheathed and unequipped; engine reads confirmed no weapon in hand/equipped and one item retained in inventory. The player stayed at 40/40 HP, and the final ping returned world_ready:true.
- The Drop and pick up the test dagger sequence passed 5/5 in 12,997 ms on the same SHA. item_drop was accepted and inventory reads confirmed 1→0. vob_search found the real dagger oCItem w2-v2 at distance107.300; item_pickup required asynchronous observation, which confirmed 0→1. Final inventory held one item, the weapon was stowed/unequipped, and a follow-up ping confirmed the channel.
- Search found the expected object but reported scan_time_limited:true and scan_truncated:true after 22,144 of 23,695 nodes. This confirms the tested drop/pickup, not a complete world scan.
- All 60 existing save hashes remained unchanged; saves/current copies matching slot10 were archived locally. Baseline DLL, config, System DLL and response were restored/verified; both fresh exchange channels ended without a request/lock. No testbed process remained.
- Both sequences ran against exact DLL 57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4. The API remains at 79 commands. No benchmark or package installation test was performed.

Runtime evidence and exchange copies remain local and ignored: equipment-sequence-57170021-slot10-run1/ and drop-pickup-sequence-57170021-slot10-run1/. Positive interaction with a locked/closed object and complete world scanning remain open.
