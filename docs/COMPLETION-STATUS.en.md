[🇵🇱 Polski](COMPLETION-STATUS.md) | [🇬🇧 English](COMPLETION-STATUS.en.md)

# Completion work status (branch `development/v1.0.0-completion-cloud`)

Working document, updated after each major step. Labels: IMPLEMENTED, INTEGRATED, BUILD PASS (MSVC x86 in Actions), UNIT PASS, CI PASS, RUNTIME REQUIRED (Gothic II), PARTIAL, BLOCKED, NOT IMPLEMENTED. A successful build does not prove in-game behaviour.

Base: `development/v1.0.0-cloud` contains every branch from v0.4.5 to v0.9.0 (checked with `git merge-base --is-ancestor`). API commands: 81 (v0.4.0: 79).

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

## Progress

Section extended below after each checkpoint.
