[🇵🇱 Polski](D2-RANGED.md) | [🇬🇧 English](D2-RANGED.en.md)

# D2: Bow and crossbow (modes, aiming, shot, observation)

Status: RESEARCH, NOT IMPLEMENTED. DevBridge only reads state (`player_state.progression.ranged`: ranged weapon equipped, ammunition).

## Confirmed in the headers
- `oCNpc`: `FightAttackBow()` @0x0067F700, `EquipFarWeapon(oCItem*)` @0x0073A310, `IsMunitionAvailable(oCItem*)` @0x0073C6E0, `HasMunitionInHand(oCItem*)` @0x00744040, virtual `DoShootArrow(int)` @0x007446B0, `DoInsertMunition(zSTRING const&)`, `DoRemoveMunition()`, `SetWeaponMode(int)`.
- Attack messages (`oNpcMessages.h`, `oCMsgAttack`): `EV_ATTACKRUN`, `EV_AIMAT`, `EV_SHOOTAT`, `EV_ATTACKBOW`.
- Input: `GAME_ACTION` (shot/attack), `GAME_WEAPON` (draw), `GAME_UP` and others in `zInput_Const.h`.
- Weapon modes: `WMODE_*` constants (already used by the combat controller for melee and magic).

## Hypotheses (UNVERIFIED)
1. Drawing a ranged weapon: `weapon_draw` with a ranged weapon active gives `WMODE_BOW`/`WMODE_CBOW` (constant name to confirm in this version).
2. Aiming works through the enemy `focus` (`SetFocusVob`) and holding `GAME_ACTION`; releasing fires. Draw time depends on the animation.
3. A hit can be observed through the target's `damage_history` or damage events, and ammunition use through the `amount` drop in the inventory.

## Risks
- Calling `DoShootArrow` directly bypasses the animation and the game: do not use it. The game mechanism (input) is preferred.
- No arrow in the quiver: behave like the game (no shot); report as `no_ammunition`.

## Proposed implementation
`combat_engage` with `tactics:"ranged"` (opt-in): target selection through focus, `GAME_ACTION` as a pulse whose length is measured in the experiment, ending after `N` shots or when ammunition runs out. Observation: `ammo_before/after`, `damage_history`. No fabricated hit result.

## Experiment for the local agent (RT-D2)
Needs: a hero with a bow and 20 arrows, a target (sheep) 800–1500 units away in open terrain, `allow_combat_control:true`.
1. `weapon_draw` (if the command takes a mode), then `player_state`: `ranged.munition_in_hand`, `weapon_mode` (record the numbers).
2. Manually: aim at the sheep and fire once. Meanwhile `events_read` and a player `monitor`: record the `weapon_mode` change, draw time, the target `damage_history`, ammunition loss.
3. Repeat 3 times with different manual hold times. Result: hold time → shot relation.
4. Only with those numbers design the `GAME_ACTION` pulse and an experimental controller (new build, maintainer approval).
Expected data: a table (attempt, hold time, `weapon_mode` before/during/after, ammunition, damage).
