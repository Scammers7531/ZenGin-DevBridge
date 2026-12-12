[🇵🇱 Polski](D5-INTERACTIONS.md) | [🇬🇧 English](D5-INTERACTIONS.en.md)

# D5: Locks, lockpicks, ladders, swimming, climbing, doors, crafting

Status: RESEARCH. Rule: use game mechanisms (`vob_interact`, dialogue, input); do not bypass them by calling engine methods directly.

| Area | What exists | What is missing | Decision |
| --- | --- | --- | --- |
| Locks and lockpicks | `lock_state` (read), `vob_focus` + `vob_interact` | Direct `PickLock/Unlock` (bypasses the mechanic) | Do not expose. A lockpick goes through ordinary object interaction; observe `lock_state` before/after. |
| Ladders | `oCMobLadder` recognised in `scanPassages`; `body_state.name` = `climb` in `player_state` | Controlled climbing | Navigation reports ladders as passages (Door/Ladder) and does not try to climb; climbing through `vob_interact`/input to be confirmed. |
| Swimming, diving | `body_state` (`swim`, `dive`) | Water control | Observation only; movement through `player_move` in water to be confirmed (RT-V05-03). |
| Climbing a ledge | `body_state` (`climb`) | The initiating input | `jump_forward` is experimental; climbing comes from the game. |
| Doors | `oCMobDoor` in `scanPassages`, `vob_interact` | A guarantee of opening | Do not assume routes through doors are walkable; `route_blocked_by_passage` + `vob_interact` + walk again (RT-C-37). |
| Crafting (anvil, alchemy) | `vob_interact` on `oCMobInter`, dialogues | Recipe selection | Through the game UI; assert on an inventory change (`inventory_list` before/after). |

## Hypotheses (UNVERIFIED)
- Lockpick: interacting with a locked chest while holding lockpicks starts a minigame driven by `GAME_LEFT/RIGHT`; automating it needs the input protocol measured.
- Ladder: entering `oCMobLadder` through `vob_interact` moves the hero into the climbing animation.

## Experiment for the local agent (RT-D5)
1. Locked chest: `lock_state` (record), `vob_focus` + `vob_interact` without lockpicks, then with; after each, `lock_state` and `inventory_list`.
2. Ladder: `mob_inspect` on an `oCMobLadder`, `player_walk_to` to its foot, `vob_interact`; meanwhile a player `monitor` and `player_state.body_state.name`.
3. Water: enter a lake manually, `player_state.body_state` (swim/dive), then `player_move` forward in water: position change.
4. Anvil: `vob_interact` on the anvil, craft manually, `inventory_list` before/after.
Expected data: `lock_state`/`player_state` responses before/during/after and the time of each action. Results map to RT-C-13, RT-C-37, RT-V05-03.
