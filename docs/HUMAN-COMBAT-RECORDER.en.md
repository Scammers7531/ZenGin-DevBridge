[🇵🇱 Polski](HUMAN-COMBAT-RECORDER.md) | 🇬🇧 English

# Human combat recorder

The recorder captures combat observations while the player controls the game normally. The trace can help compare input timing, animations, and engine responses while tuning a controller. It does not control the character or change game state.

## Requirements and limits

- Gothic II must be running with the DevBridge plugin, and local configuration must point to the correct IPC exchange directory.
- Recording is explicit and starts through `events_start` with `combat_trace:true`. The event buffer is bounded; overflow means earlier samples were lost.
- The hook reads logical `zCInput` action states in `oCAIHuman::DoAI`. It does not record physical key identity or raw device input.
- Samples are produced while the hero has an enemy or a hostile focused target. Only one current target is sampled.
- The recorder skips frames where DevBridge is applying its own controls. Each sample pairs input read before engine AI with character state read after it runs.
- Events contain positions, facing, distance, health, fight and defense states, weapon mode, active animations, logical input, the target-selection source (`player_enemy` or `focus_vob`), and hostility relations read from the engine. The `player_can_parade_target` field records the result of `oCAniCtrl_Human::CanParade` for the current target at sample time; `null` means the animation controller is unavailable or the target is dead/unconscious. This is a point-in-time engine eligibility result, not proof that a later defensive input could block a specific strike. Target source and relations help distinguish an engine-selected enemy from an NPC merely focused in view; they alone do not prove aggressive behavior. Short input states between AI callbacks may be missed.
- Runtime in the isolated Gothic testbed confirmed emission of target source and hostility relations. It also exposed that a dead NPC can remain focused; candidate `73A64CE2` records the transition to death once and skips later samples for that same dead target. A short test confirmed this: 63 samples without overflow, one Goblin sample in the dead state, and no later samples for that target. This confirms recorder filtering, not combat effectiveness or every engine diagnostic.
- Three retained, non-overflowed recordings contain 788 combat samples in total (507, 218, and 63) and 12 damage events. The main 507-sample trace confirms four player hits on a Goblin for 5 HP each and two Goblin hits on the player for 5 HP each. None of the three recordings contains `GAME_PARADE`, `player_can_parade_target:true`, `player.defending:true`, or a `combat.block_observed`, `combat.block_unconfirmed`, or `combat.parry_effect` event. The data can inform attack cadence, distance, and HP changes, but cannot establish defense rules. The lack of these observations does not prove a recorder defect; the captures contain no visible defensive attempt. Effective defense remains unconfirmed.

## Record a duel

Run Gothic II in the isolated testbed, load a controllable save, and position the hero and opponent safely. Before starting, the script checks `game_running`, `player_ready`, and `normal_control_likely_available`; it rejects the main menu, loading screens, and other states without normal control. `world_ready=true` alone is not sufficient. If `game_state` still reports `dialogue` or `player_movement_locked` even when no dialogue text is visible, do not bypass the check—finish the conversation or load another controllable save and retry. On refusal, the script includes detailed `dialogue_state` flags when that query is available. The script requires an interactive PowerShell window because Enter stops the session. From the project directory, run:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\client\powershell\Record-HumanCombat.ps1 -GameRoot '.\build\testbed' -OutputPath '.\build\testbed\human-combat-01.jsonl'
```

When the recorder reports that it has started, return to the game and fight normally. Return to PowerShell and press Enter to stop. The script stops event recording, drains the remaining buffer, and closes the JSONL file. Do not run a second event recorder at the same time.

After recording, export the samples to CSV:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\client\powershell\Analyze-HumanCombatTrace.ps1 -TracePath '.\build\testbed\human-combat-01.jsonl' -CsvPath '.\build\testbed\human-combat-01.csv'
```

The main CSV contains QPC timestamps, the interval between input sampling and event capture, logical inputs, positions and facing, raw fight-move IDs, active animation names, full animation-channel data (`channel`, `frame`, `frame_count`, `fading_out`) in JSON columns, distance, fight states, HP changes between samples, target-selection source, hostility relations, and the point-in-time `player_can_parade_target` result. Numeric values use a decimal point so commas remain unambiguous column separators on systems with Polish regional settings. Older traces without these fields leave the corresponding columns empty. When present, the analyzer also creates a neighboring `*.combat-events.csv` with exact timestamps for `combat.damage_resolved`, parry, block, and hero damage or death events. For each event it matches a preceding sample within 250 ms in `preceding_trace_event_id`, `preceding_trace_age_ms`, and `preceding_trace_sample_json`. When available, it also includes the nearest following sample within 250 ms in `following_trace_event_id`, `following_trace_age_ms`, and `following_trace_sample_json`. The full input, animation, and engine-state records on both sides preserve event ordering but are not interpolation or proof of causality. This is temporal alignment only; it does not prove that the matched input caused the hit or defense. For `combat.damage_resolved`, the export also flattens the attacker, victim, HP loss, weapon, combat and defense states, `CanParade` result, and distance into columns. When a trace sample exists within 250 ms before the event, it adds the player logical input states, target source, and point-in-time `CanParade` result from that sample; the full `details_json` is preserved. A missing final summary or `overflow_detected=true` means the capture is incomplete.

The analyzer summary also reports the number of samples containing attack, parade, and strafe input, samples with observed HP changes, the number of targets, and distinct observed fight moves. A separate table breaks these counts down by target ID and reports its initial HP, HP in the last sample, dead/unconscious samples, selection sources, sampled hostility relations, and `CanParade` true/false/unknown sample counts. For older traces without `target_selection` or `player_can_parade_target`, the value remains unknown rather than `false`. `observed_span_seconds` is the time span of samples for that target, not the duel duration. Candidate `73A64CE2` skips repeated samples for the same dead or unconscious target after recording the transition; older DLLs may still emit them. A warning that no HP loss was observed does not invalidate a duel: attacks may have missed or been defended. Treat these counts as clues for judging trace coverage, not as a score of player effectiveness.

## Check the recording

The file is JSON Lines: each line is a `start`, `event`, `stop`, or `summary` record. Before analysis, check that:

1. `start.response.combat_trace_enabled` is `true`.
2. `summary.combat_trace_samples` is greater than zero and `summary.overflow_detected` is `false`.
3. `combat.human_trace` samples cover the duel, include input and engine-state transitions, and retain stable hero and target IDs.
4. Health and position changes match what was visible in the game. Do not treat a recorded input by itself as proof that the engine performed that action.

Keep recordings and screenshots only in the local testbed or research folder. Before using a trace to design a controller, align samples with visible animations and damage events; mark ambiguous segments instead of deriving rules from them.
