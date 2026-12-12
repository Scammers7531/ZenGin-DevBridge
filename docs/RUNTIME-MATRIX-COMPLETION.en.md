[🇵🇱 Polski](RUNTIME-MATRIX-COMPLETION.md) | [🇬🇧 English](RUNTIME-MATRIX-COMPLETION.en.md)

# Extended in-game test matrix (v1.0.0-completion)

Complements the 27 scenarios in [V1.0.0-CLOUD-READINESS.en.md](V1.0.0-CLOUD-READINESS.en.md). None of the scenarios below has been run in the game: compiling and unit tests do not prove engine behaviour. The local agent marks each row `PASS`, `FAIL` or `INCONCLUSIVE` and attaches the raw JSON responses.

Required configuration: `allow_player_control`, `allow_combat_control`, `allow_test_setup`, `allow_script_tracing` set to `true` only in an isolated test installation; `test_setup_symbols` with explicitly listed variables.

| ID | Scenario | Expected result | Notes |
|---|---|---|---|
| RT-C-01 | `ping` with a typo in the config (`allow_player_contol`) | `config_warnings[0].suggestion == "allow_player_control"`, `config_valid:true` | Stage H |
| RT-C-02 | `monitor` `target_type:"performance"` for 5 s in a quiet scene | `performance.frames_observed` > 0, `frame_time_ms.p50` > 0, `working_set_bytes.max` > 0 | Is `frameTimeFloat` in ms (compare with in-game FPS). |
| RT-C-03 | Same during combat | frame p95 does not drop by an order of magnitude versus RT-C-02 without cause | Monitor cost: repeat without the monitor and compare by hand. |
| RT-C-04 | `monitor` on a guarding NPC (`target_type:"npc"`, 10 s) | `behavior_analysis.classification` `stationary_state_unchanged` or `stationary_state_changing`, finding with `inference` | Motion or stillness matches visual observation. |
| RT-C-05 | `monitor` on an NPC walking a routine | `moving`, `path_length` > 0 | |
| RT-C-06 | `script_trace` `start` with `tracepoints:["ZS_ASSESSPLAYER"]` (an existing function name) | `status` shows `active:true`, after 10 s `read` has `calls` > 0 for a function called in the scene | Key question: is the `DoStack` argument the symbol offset (assumption R). If names do not match: `INCONCLUSIVE` and report the argument. |
| RT-C-07 | `script_trace` with `allow_script_tracing:false` | `capability_disabled` | |
| RT-C-08 | `script_trace` `stop` and no overhead afterwards | hook collects no statistics (`read` is frozen) | |
| RT-C-09 | `test_setup` `set_daedalus_int` outside `test_setup_symbols` | `capability_disabled` or `invalid_request`, value unchanged | |
| RT-C-10 | `test_setup` `set_daedalus_int` on a listed symbol, then `restore` | value returns to the original, `testsetup.restored` in events | |
| RT-C-11 | `test_setup` `remove_item` after `give_item` | amount returns to the initial state | |
| RT-C-12 | `player_walk_to` with `route` from `waynet_route` on a short stretch | `route.status` `completed`, `teleported:false`, successive points reached | Does the character really follow the route, not just arrive. |
| RT-C-13 | `player_walk_to` with `route` blocked by an obstacle | `route_stuck` or `route_off_route` with `route.terrain_probe` | The terrain probe is a heuristic. |
| RT-C-14 | `player_move` `direction:"keys"` with `GAME_SNEAK`+`GAME_UP` and `expect_body_state:"sneak"` | `modifier_effect_observed:true` | |
| RT-C-15 | `player_move` with an `expect_body_state` that does not match the effect | `expected_body_state_not_observed` | No false success. |
| RT-C-16 | `player_state` with a spell book (character with runes) | `progression.magic.spells` matches the inventory, `book_active` correct after drawing magic | |
| RT-C-17 | `player_state` after drawing a bow with ammunition | `ranged.munition_in_hand`, `weapon_mode` match the game | |
| RT-C-18 | `player_state.progression.guild` for the hero in different guilds | `guild`/`true_guild`/`name` match `Hero_Guild` in scripts | |
| RT-C-19 | `combat_engage` with `tactics:"adaptive"` on `YGOBBO_GREEN` | in `combat.telemetry` every decision has an outcome; `combat.action_outcome` events | Check that `inference` does not attribute a block without proof. |
| RT-C-20 | `combat_engage` adaptive with two enemies | `target_switches` > 0 or the absence of switches is justified | |
| RT-C-21 | `visual_diagnostics` `inspect` on a torch (zCVobLight) | `effect.kind:"light"`, `range` > 0, `turned_on` matches the image | |
| RT-C-22 | `visual_diagnostics` `inspect` on a `zCVobSound` | `effect.kind:"sound"`, sound name, radius | |
| RT-C-23 | `visual_diagnostics` `scan` with `budget_ms:5` in a large world | `partial:true`, `next_cursor` set; resuming finishes the scan | Check for no hitching. |
| RT-C-24 | Sequence v2 `v2-repeat-diagnostics.json` (3 repetitions) | `aggregate.pass_rate` 1.0 | |
| RT-C-25 | Sequence v2 with a checkpoint: interrupt and resume (`-Resume`) | resumes after the checkpoint step, matching SHA-256 | |
| RT-C-26 | Sequence `v2-combat-fixture-cleanup.json` | after the fight `cleanup_steps` restore inventory/attributes | |
| RT-C-27 | Request file truncated in the middle | no response, `malformed_request` entry in `diagnostics.jsonl`, the next request works | |
| RT-C-28 | Request with `expires_at_unix_ms` in the past | `timeout` error | |
| RT-C-29 | Request > 64 KiB | `request_too_large` in diagnostics, file removed | |
| RT-C-30 | World change (loading a save) during `monitor` | `world_changed`, no game crash | |
| RT-C-31 | Closing the game during a request, then restarting | no stale response for the new `id` | |
| RT-C-32 | `Measure-DevBridgeLatency.ps1 -Count 50` | `failures:0`, p95 reported | Informational, no threshold. |
| RT-C-33 | Backward compatibility: the 79 v0.4.0 commands with v0.4.0 requests | same response fields | `Invoke-BackwardCompatibilityTests.ps1` plus manual review. |
| RT-C-34 | `ping` → compare `capabilities` with `docs/api-commands.json` | match for all 82 commands | |
| RT-C-35 | `waynet_route` with `include_passages:true` on a route through a known door | `passages` contains the door with `kind:"door"`, `vob_id`, `step_index` matching the route | Geometric association: check for false matches. |
| RT-C-36 | `player_walk_to` with `route` and `replan` with a blocked passage (for example a closed gate) | `route.replans` non-empty, the new route avoids the edge, no teleporting; with `passage_policy:"report"` on a door `route_blocked_by_passage` | |
| RT-C-37 | After `route_blocked_by_passage`: `vob_interact` on the door and walking the same route again | the walk ends with `target_reached` | |
| RT-C-38 | `player_walk_to` with `follow` after a walking NPC, `duration_ms` 15000 | `follow_completed`, `follow.walk_ms` > 0, final distance ≤ `max_distance` | Does the hold state really release the movement key. |
| RT-C-39 | `follow` after an NPC that disappears or dies | `follow_target_lost` | |
| RT-C-40 | `monitor` on an NPC (`reference_vob` = player) during an in-game escort | `escort_analysis.verdict` matches the observation | |

## Blocked items and experiments

See [COMPLETION-STATUS.en.md](COMPLETION-STATUS.en.md), section "Blocked": each item lists the technical reason, options considered and the exact experiment for the local agent.
