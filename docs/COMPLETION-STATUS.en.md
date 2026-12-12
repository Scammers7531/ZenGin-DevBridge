[🇵🇱 Polski](COMPLETION-STATUS.md) | [🇬🇧 English](COMPLETION-STATUS.en.md)

# Completion work status (branch `development/v1.0.0-completion-cloud`)

Working document, updated after each major step. Labels: IMPLEMENTED, INTEGRATED, BUILD PASS (MSVC x86 in Actions), UNIT PASS, CI PASS, RUNTIME REQUIRED (Gothic II), PARTIAL, BLOCKED, NOT IMPLEMENTED. A successful build does not prove in-game behaviour.

Base: `development/v1.0.0-cloud` contains every branch from v0.4.5 to v0.9.0 (checked with `git merge-base --is-ancestor`). API commands: 82 (v0.4.0: 79).

## Initial audit (by stage)

| Stage | Implemented and integrated | Partial | Documentation only / missing | Notes |
|-------|----------------------------|---------|------------------------------|-------|
| A combat | `CombatControllerCore`, `CombatTactics` wired into `combat_engage` (opt-in `tactics:"adaptive"`): dodge, retreat, strafe, combos, counter, target switching, deadlock | enemy attack phases from move classification, decision telemetry | block/dodge outcome telemetry, multi-enemy threat scoring, 1H/2H profiles beyond weapon class | RUNTIME REQUIRED |
| B mechanics | `body_state`, `progression`, `player_move` jump/sneak | talent/magic/ranged stats read-only | swimming, climbing, bow/crossbow, magic, doors/chests/keys/lockpicks as actions, teaching, crafting | lockpicks: normal game mechanic only |
| C navigation | `RoutePlanner` (Dijkstra, alternatives), `waynet_route` opt-in | `RouteTracker` only in tests | client re-planning, obstacles, doors, ladders, follow/escort | |
| D scripts/story | `npc_inspect` dialogue infos, Daedalus `monitor` | scalar monitor | change history, journal, NPC routines, function calls | |
| E test_setup | `set_time`, `set_attribute`, `give_item`, ledger | | item removal, Daedalus variables, creating NPCs/objects, undo | |
| F visual | `visual_diagnostics` inspect/scan | model, animations | lights, particles, sounds, VDFS, camera, time budget | |
| G automation | runner v1, result comparison, PowerShell tests in CI | | schema v2, repeats, checkpoints | |
| H API | name catalog and consistency check | | JSON schemas, side effects, IPC robustness, benchmarks | |
| I candidate | | | audit, artifact, local-agent guide | |

## Progress (state: see branch history; all items are BUILD PASS and CI PASS for the last code commit unless noted)

Labels: I = IMPLEMENTED/INTEGRATED, B = BUILD PASS (MSVC x86 in Actions), U = UNIT PASS (portable tests in CI), R = RUNTIME REQUIRED. No feature has been verified in Gothic II.

| Stage | Feature | Status | Where |
|-------|---------|--------|-------|
| A | Combat decision and outcome telemetry (`combat.telemetry`, event `combat.action_outcome`, results `hit_confirmed`, `animation_no_hit`, `block_*`, `hit_despite_evasion`, `interrupted`), each with an `inference` field | I, B, U (25), R | `src/combat/CombatTelemetry` |
| B | `player_state`: guild, spell book, ammunition/weapon mode; `player_move` `direction:"keys"` and `expect_body_state` | I, B, U (BodyState), R | `Diagnostics.ipp` |
| C | `player_walk_to` with `route` (RouteTracker, no teleport, `route_off_route`/`route_stuck`, terrain probe), terrain and slope classification | I, B, U (46), R | `src/navigation/RoutePlanner` |
| D | `script_trace` (`zCParser::DoStack` hook: counters, time, tracepoints, stack), NPC behaviour analyzer in `monitor` (standing still, oscillation, state cycling), journal: `journal_read` plus observation events (pre-existing) | I, B, U (23 + 25), R | `src/script/ScriptTrace`, `src/gameplay/NpcBehavior` |
| E | `test_setup`: `remove_item`, `set_daedalus_int` (allowlist), `restore` (undo ledger) | I, B, R | `Lifecycle.ipp` |
| F | `visual_diagnostics`: lights, sounds, particles, camera distance, materials and textures of static meshes, scan time budget with cursor | I, B, U (33), R | `src/visual/VisualFindings` |
| G | Sequences v2: parameters, repeats, checkpoints and resume, `cleanup_steps`, `AMBIGUOUS`, `failure_kind`, Markdown report, 4 examples | I, CI (PowerShell tests), R | `Invoke-DevBridgeTestSequence.ps1` |
| H | Request envelope validation (IPC), generated parameter catalog (`docs/api-command-params.json`) and envelope schemas, config warnings, `monitor` `performance` (frame/RAM/CPU), latency tool | I, B, U (56 + 13 + 14), CI, R | `src/protocol`, `src/diagnostics`, `tools/` |
| I | Code audit (below), extended RT matrix (34 scenarios), local agent guide | I (documentation) | `docs/RUNTIME-MATRIX-COMPLETION.en.md`, `docs/LOCAL-AGENT-GUIDE.en.md` |

### Audit results (stage I)

- Portable layer: every public function is used by the plugin or within its own unit; no dead code. `.ipp` files: no function is defined and unused.
- Pointer lifetimes: `PendingNpcInteraction` and `PendingVobInteraction` dereferenced the target pointer without re-checking that the object still exists in the world; fixed (the handle must still resolve to the same object). The other pending operations (`PendingCombatController`, `PendingCombatAction`) already checked the handle; the monitor looks the target up by name every step; trade dialog pointers are only compared.
- Backward compatibility: the 79 v0.4.0 commands remain in the catalog; new fields are optional; `check_command_catalog.py` guards consistency of catalog, dispatcher, capabilities, docs and client.
- Mutations: all new state-changing operations have separate config flags (`allow_test_setup`, `allow_script_tracing`, `allow_player_control`, `allow_combat_control`), off by default.
- The candidate is NOT a stable v1.0.0.

## Final stage (audit, local validation, package)

Details: [CLOUD-FINAL-HANDOVER.en.md](CLOUD-FINAL-HANDOVER.en.md). Independent audit A1–A5 (0 P0; 21 fixes), a catalogue of 59 runtime scenarios and the master runner ([LOCAL-VALIDATION-PLAN.en.md](LOCAL-VALIDATION-PLAN.en.md)), blocker research `docs/research/D1…D5`, [performance analysis](PERFORMANCE-ANALYSIS.en.md), [agent quick-start](AGENT-QUICKSTART.en.md), a development package verified in CI. Everything on the game side: RUNTIME NOT RUN.

## Blocked or not done (with reason and experiment for the local agent)

| Item | Status | Technical reason | Experiment |
|------|--------|------------------|------------|
| Spell casting, magic readiness (`ReadySpell`) | BLOCKED | `oCNpc::ReadySpell(int,int)` exists in the headers, but the meaning of the second argument and its effect on the book are undocumented; spell slot keys are plain keyboard keys absent from zinput `GAME_*`; guessing could leave the book inconsistent | On a test copy: a temporary developer command calls `ReadySpell(nr,0)` and `ReadySpell(nr,1)` for a known rune; read `GetSelectedSpellNr`, `GetWeaponMode`, `book_active`; `UnreadySpell()`; then inject `GAME_ACTION` for N frames and observe `Spell_InCast`, `manaInvested`. Only a consistent result justifies `magic_ready`/`magic_cast` |
| Bow and crossbow: draw and shoot | BLOCKED | Existing `weapon_draw` uses `EV_DRAWWEAPON` for the equipped weapon; it is unconfirmed that it selects ranged mode; shooting needs `GAME_ACTION` held in aiming mode | Equip bow and arrows, `weapon_draw`, read `ranged.weapon_mode`; inject `GAME_ACTION` for 1 frame and read the change in arrow count and `combat.damage_resolved` |
| Swim, dive, climb, ladders as dedicated actions | PARTIAL | Body state observation and key control exist (`player_move` `keys` with `expect_body_state`); dedicated actions would add nothing, and ladders are `oCMobLadder` handled by `vob_interact` | RT-V05-03 and RT-C-14 in water and on a ladder |
| Doors, chests, keys, lockpicks, levers, beds, alchemy tables | PARTIAL | Calling `PickLock`/`Unlock` directly would bypass game mechanics (deliberate decision); the normal path is `lock_state`, `vob_interact`, dialogues | Sequence: `lock_state` → `vob_interact` → `lock_state`, compare state |
| Creating and removing test NPCs/objects | BLOCKED | Needs a confirmed way to insert objects into the world (object factory, `AddVob`, external `Wld_InsertNpc`); a mistake corrupts the world; cannot be checked in the cloud | On an empty test world: insert an NPC through a Daedalus external via `parser->CallFunc`, read `npc_search`, remove it; check the save game |
| Breakpoints and variable watchpoints (debugger) | NOT IMPLEMENTED (justified) | Pausing the interpreter would block the main game thread; instead `script_trace` (statistics, tracepoints with stack) and Daedalus `monitor` | RT-C-06: verify the assumption that the `DoStack` argument is the symbol offset |
| VDFS resource availability | BLOCKED | The headers have `zFILE_VDFS::Exists(zSTRING const&)`, but a visual name (`ORC.MDL`, `ITMI_GOLD.3DS`) differs from the compiled resource names inside the archives (different extension, `_compiled` directory); checking the exact name would give false "missing". The mapping is not confirmed | For a few visible visuals construct `zFILE_VDFS(name)` and check `Exists()` for the `GetVisualName()` value and compiled variants (`.MRM`, `.MDL`, `-C`); once the rule is established add a `resource_exists` field |
| Route re-planning (client and plugin) | IMPLEMENTED, U (21), CI, R | `-MaximumReplans` in `Invoke-DevBridgeRoute.ps1` (mock test in CI) and `replan` in `player_walk_to` (portable `RouteSupervisor`, simulated graphs) | RT-C-35, RT-C-36 |
| Follow, escort analysis, doors and ladders in navigation | IMPLEMENTED, U (23 + 21), B, R | Doors and ladders are detected geometrically and reported (`route_blocked_by_passage`, `vob_interact`); the plugin does not open them itself, to avoid bypassing game mechanics. Escort is observation, because the bridge does not command NPCs | RT-C-37…40 |

## API commands: 82 (v0.4.0: 79); latest: `script_trace`.
