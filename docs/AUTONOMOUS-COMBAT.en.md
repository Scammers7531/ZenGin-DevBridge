# Autonomous combat (v0.9.5)

[🇵🇱 Polski](AUTONOMOUS-COMBAT.md) | [🇬🇧 English](AUTONOMOUS-COMBAT.en.md)

Since version 0.9.5 the `combat_engage` command has a third mode: `"tactics":"autonomous"`. The hero approaches the opponent, attacks, parries, jumps back and counterattacks alone. The controller gives the engine the same keys that a player would use. Gothic II alone resolves hits, parries and damage. The controller runs locally in the plugin, without a language model, external services or a GPU.

The `legacy` (default) and `adaptive` modes are unchanged.

## Usage

The `allow_combat_control` permission is required in the local configuration. The game window must be in the foreground, because the engine accepts keys only then.

```json
{"command":"combat_engage","target_vob_id":"<current_npc_vob_id>","tactics":"autonomous","weapon":"melee","max_duration_seconds":90,"max_attack_attempts":100}
```

| Field | Meaning in the `autonomous` mode |
| --- | --- |
| `weapon` | `melee` (default: the equipped melee weapon, or fists without one), `ranged` (an equipped bow or crossbow with ammunition) or `magic` (the selected spell of the spell book). |
| `target_vob_ids` | Up to 8 more opponents. The fight ends when all the named ones are beaten. |
| `attack_style` | `alternate` (default: alternating side blows), `left`, `right` or `forward`. |
| `combo_max_steps` | The longest chain of blows, 1–4 (default 4). The hero's skill can shorten it. |
| `allow_block`, `allow_dodge`, `allow_strafe`, `allow_retreat`, `allow_combo`, `allow_counterattack` | Switch off single behaviours. All are on by default. |

The limits for time, attempts and missing progress, the stop conditions, and the `combat_status` and `combat_cancel` commands work as in the other modes. An enemy that attacks the hero during the fight is considered in the defence, but does not extend the goal of the fight.

When ammunition or mana runs out, the hero changes to the melee weapon or fists. If the game window is inactive for more than 5 s, the fight ends with `input_unavailable`.

## What is confirmed

A submitted key or a defence animation does not prove an effective defence. The controller follows every blow from its first frame until the engine resolves it, and records one outcome:

| Outcome | Evidence |
| --- | --- |
| `hit` | The engine called `oCNpc::OnDamage` for this blow. |
| `parried` | The engine itself accepted the parade and called `StartParadeEffects`. |
| `evaded` | When the blow started, the hero was within the foe’s range extended by 90 units for its forward step, a jump back or side step was running at the hit frame, and the engine reported no damage and no parry. `gap_at_start` and `foe_range` let you select the blows that reached the hero from the start. |
| `out_of_reach` | The blow did not reach the hero, or missed without a defensive maneuver. It does not count as a defence. |
| `interrupted` | A hit by the hero interrupted the opponent's blow before its hit frame. |
| `unresolved` | The swing ended before its hit frame and the hero did not interrupt it. Usually the foe gave up the blow itself, for example to parry. It does not count as a defence. |

The hero's own blows have the outcomes `hit`, `parried` (the opponent parried), `missed` and `aborted`. A counterattack is counted only when it hits and takes health within 1.5 s after a parried or evaded blow of the same opponent.

Events: `combat.autonomous_maneuver` (a started maneuver with its reason), `combat.blow_resolved` (the outcome of a blow) and `combat.player_parry_confirmed` (the hero parried; works in every mode and outside the controller). A full event buffer drops informational entries such as `combat.autonomous_maneuver` first; blow outcomes (`combat.blow_resolved`) and confirmed parries are important entries and stay longer. The counters are in the `tactics` object of `combat_status` and of the final result.

## Why the earlier modes defended poorly

An audit of the code and an analysis of the engine's behaviour found concrete causes:

1. **The parade key does nothing.** With the controls of the first Gothic (`useGothic1Controls=1`) the engine never reads `GAME_PARADE`. A parade is the action key together with “back”, and “back” alone gives a jump back.
2. **An ordinary parade does not stop animals.** Against them the engine accepts only a jump back, and only in the right frame.
3. **Side blows did not hit.** The engine first runs the AI of all characters and only then the attack messages of the same frame. A side blow is resolved only when the action key is still held at that moment, and the earlier modes released it before.
4. **The parry counter measured the other side.** The engine calls `StartParadeEffects` on the controller of the attacker. The `parry_effects` field and the `combat.parry_effect` event in the `legacy` and `adaptive` modes therefore described parries by the opponent. They keep working the same way for compatibility, and `combat.player_parry_confirmed` describes confirmed parries by the hero.
5. **Tempo and range were fixed.** The distance was measured between the centres of the characters and blows were sent at fixed intervals. Now the engine's own range test (`IsInFightRange`) and the current animation frame decide.

## Results

In the frozen matrix the hero won 100 of 100 basic fights, and the `adaptive` mode of v0.9.0 won 67. It also took 85% less damage. It won 18 of 20 fights that are uneven on purpose. The controller takes about 0.05 ms per frame on average on an i5-6300U processor. The [validation](archive/v0.9.5/V0.9.5-COMBAT-VALIDATION.en.md) describes the method, the results of single scenarios and the limitations.

The mode does not guarantee a win. The weakest result is the fight against three snappers at once (3 of 5), and a caster can be wounded when the opponent comes close.

## Architecture

| Solution | Advantages | Why not alone |
| --- | --- | --- |
| State machine (FSM) | Cheap, predictable, easy to tie to an animation phase. | With several opponents and weapons the number of transitions grows quickly. |
| Behavior tree | A clear division into behaviours. | It does not know the phases of a blow; windows of a few frames need separate handling anyway. |
| Utility AI | Compares targets and positions well. | A rating in every frame easily interrupts a started blow. |
| **Hybrid (chosen)** | A state machine follows the engine's phases, a score chooses the target only while the hero is free, and defence has priority. | — |

The core (`src/combat/AutonomousCombat.*`) knows no engine types: it receives a description of the situation and returns the keys for one frame, so it can be tested without the game. The adapter (`src/AutonomousCombatRuntime.ipp`) reads the facts from the engine, passes the keys and accounts for the blows.

The approach uses the same terrain checks as navigation: the straight way, then a local detour, and finally the waypoint network. The separate navigation controller is not started, so the two controllers never steer the hero at the same time. The hero turns with a limited speed.
