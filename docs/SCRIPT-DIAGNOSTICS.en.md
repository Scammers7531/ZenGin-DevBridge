[🇵🇱 Polski](SCRIPT-DIAGNOSTICS.md) | [🇬🇧 English](SCRIPT-DIAGNOSTICS.en.md)

# Script and story diagnostics

`daedalus_search` returns metadata, while `daedalus_read` reads supported global values and array elements. Active-instance-dependent data remains metadata. Missing symbols or invalid indices return an error. Reading a dialogue condition gives its function name without executing it.

## Observation

The examples are JSON request bodies. Replace symbol and NPC names with names from your mod. `monitor` without `action` retains its blocking behavior. The form with `action` permits further requests during observation. One background watch can run at a time.

```json
{"command":"monitor","action":"start","target_type":"daedalus","symbols":[{"symbol":"MY_QUEST_STATE","index":0}],"duration_ms":30000,"interval_ms":500,"max_changes":64}
```

```json
{"command":"monitor","action":"start","target_type":"npc","target":"NPC_VOB_NAME","duration_ms":30000}
```

```json
{"command":"monitor","action":"start","target_type":"journal","duration_ms":30000,"interval_ms":1000,"max_changes":16}
```

Choose one watch. `status` returns counters, `read` returns the latest sample and changes, and `stop` ends observation and returns results. Sampling lasts at most 300 s, at intervals of at least 250 ms. The watch stores up to 128 changes. Changes between samples can be missed. World changes or save loads stop observation.

The journal watch samples at most once per second and stores up to 16 changes. It covers up to 64 topics, 32 entries per topic and 256 entries in total. `truncated` indicates a limited sample. Changes emit `world.journal_state_transition` when event recording is enabled.

```json
{"command":"monitor","action":"read"}
```

## Function tracing

`script_trace` requires local `allow_script_tracing:true` and is disabled by default. A hook inside `zCParser::DoStack` records entries to the interpreter and returns from it. It exists only during a trace: `start` creates it, and `stop`, a limit, a world change or loading a save removes it. It does not change the start of the function or the stack layout, on which the Ikarus and LeGo script libraries depend. Names are mapped from parser stack positions. Internal jumps need not pass through the hook. The stack describes observed nesting. Check `active` after `start` because indexing takes several frames. The call limit includes calls outside the filter.

```json
{"command":"script_trace","action":"start","prefixes":["MY_QUEST_"],"max_duration_ms":30000,"max_calls":10000,"record_recent":true}
```

```json
{"command":"script_trace","action":"read","limit":16}
```

```json
{"command":"script_trace","action":"stop"}
```

Use `functions`, `prefixes` and `tracepoints` as needed. Replace the example prefix with one from the mod. A filter covering more than 4096 positions stops preparation with `filter_limit`; use a narrower prefix or names from `npc_inspect`. Buffers are bounded and responses report dropped functions and hits. Results do not assign functions to NPCs without evidence.

`recent_calls` retains the last 256 selected completed calls in completion order. The timestamp indicates entry. Overwriting this buffer has no separate counter. `dropped_functions` counts skipped calls whose functions cannot be added to the table, and `dropped_hits` counts hits beyond the limit of 32. The hook can return `limit_or_world_changed` for elapsed time, the call limit or a world change. This code alone cannot distinguish the causes.

## Dialogue, journal and world

`npc_inspect` with `include_dialogue_infos:true` returns info metadata, condition and function names, flags and `told`. `conditions_evaluated:false` means dialogue availability has not been evaluated. Use `dialogue_choices` to read current options. `journal_read` reads the journal and, while `events_start` is active, compares successive reads of the same page. Journal events are sampled on reads.

`visual_diagnostics` provides object inspection or a bounded scan. Findings are suggestions for checking in game, with no automatic fixes. Scans limit time and processed objects, although the engine's object-list collection can take longer. Use `next_cursor` to continue.

```json
{"command":"visual_diagnostics","mode":"inspect","name":"PC_HERO"}
```

`elapsed_ms` and `budget_ms` cover the analysis loop after object-list collection. The whole request can take longer even with a small budget. Hook timing also includes list collection and result preparation.

## Investigating a quest

1. Save `journal_read`, `daedalus_read` and `inventory_list` results locally.
2. Start `events_start`, a symbol watch and `script_trace`. Observe an NPC separately or read `npc_inspect`.
3. Navigate to the NPC with `player_navigate`, start `npc_interact`, read `dialogue_choices` and choose the appropriate option through `dialogue_select`.
4. Read `script_trace`, `monitor`, `events_read` and the journal, variables and inventory again. Compare the before and after states.
5. Stop tracing, watching and event recording even after an error. Separate observations from hypotheses in the report. Timing alone does not establish causality.

Use `tests/New-DevBridgeStateSnapshot.ps1` and `tests/Compare-DevBridgeSnapshots.ps1` to compare states. Keep results local. Control requires appropriate permissions and an isolated testbed.

## Running the example

```powershell
$action = {
    param($query)
    & $query 'player_navigate' @{vob_id='CURRENT_NPC_VOB_ID';mode='auto'}
    & $query 'npc_interact' @{vob_id='CURRENT_NPC_VOB_ID'}
    Start-Sleep -Seconds 3
    & $query 'dialogue_choices'
}
./client/powershell/Invoke-DevBridgeStoryDiagnostics.ps1 `
    -GameRoot ./build/testbed -Symbols @('MY_QUEST_STATE') `
    -OutputPath ./build/story-report.json -Action $action -Trace
```

Supply the current NPC handle and a mod symbol. The script writes a local report and stops the observations it started. The example reads the first journal and inventory pages. Control requires permissions, and the caller should own the session.
