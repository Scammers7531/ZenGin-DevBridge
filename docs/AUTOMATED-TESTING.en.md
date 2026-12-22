[🇵🇱 Polski](AUTOMATED-TESTING.md) | [🇬🇧 English](AUTOMATED-TESTING.en.md)

The [v0.8.0 guide](ADVANCED-TESTING.en.md) covers comparison, statistics, checkpoints and replay.

## Strict comparisons and restoration

Comparisons preserve JSON types. Numbers, strings and booleans are distinct. A missing field does not satisfy `equals`, `not_equals` or `truthy`; use `exists` to check it. Numeric operators require finite numbers. Null, false, zero, empty strings and empty collections are false for `truthy`. Invalid forward references and malformed assertion definitions are rejected before execution.

The suite checks the operation ID, slot, world generation change and load confirmation, then compares attributes, guild and inventory with the first confirmed state for that slot. Optional `-BaselineChecksJson` accepts a common array of objects with `command`, `payload`, `path` and `equals`. `-BaselineChecksBySlotJson` accepts an object mapping slot numbers to arrays of these checks. The fingerprint is stored only after the checks pass. The first read alone cannot establish the save's contents. A mismatch stops the suite. The game-local API opens the menu in the marked testbed. Restoration fails if the menu does not open.

```powershell
-BaselineChecksBySlotJson '{"1":[{"command":"player_state","path":"progression.attributes.strength","equals":10}],"2":[{"command":"player_state","path":"progression.attributes.strength","equals":35}]}'
```

The scenario's `initial_save_slot` must match `-BaselineSlot` when both are supplied. Without a global slot, each mutating scenario must specify its own. `-ValidateOnly` checks structure and slot conflicts without starting the game.

After an error the sequence skips unsafe cleanup operations. Reversing `test_setup` after an ordinary failed assertion requires a fresh world check. Reload the baseline after an ambiguous mutation or world change. Reports do not overwrite existing files.

# Automated mod testing

The PowerShell 7 client executes sequences. The plugin still handles one IPC request at a time. Running a sequence needs no active AI agent. Use an isolated Gothic II copy and a dedicated baseline save. State-changing operations require plugin configuration and explicit client consent.

## First run

Start the testbed game, load a controllable world and check `ping`. In these examples `$gameRoot` points to the isolated game and `$results` to a new empty results directory.

```powershell
& .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -SequencePath .\tests\sequences\automated-readonly.json -GameRoot $gameRoot -ResultPath .\build\readiness.json
& .\client\powershell\Invoke-DevBridgeTestSuite.ps1 -SuitePath .\tests\sequences\automated-suite.json -ResultDirectory $results -GameRoot $gameRoot -AllowMutations -BaselineSlot 1 -ConfirmBaselineRestore
```

In the second example slot 1 must be an existing dedicated test save. The suite loads it before and after each state-changing test. It does not save the game. Review the sequence first. `-ValidateOnly` checks the format without connecting to the game. `-CancelFile` stops subsequent steps when the specified file is created.

The suite opens the load menu through the game API in a marked, isolated testbed. It stops if it cannot confirm the process or menu. It requires `allow_menu_control` and `allow_save_operations`. Do not run it during normal gameplay.

## Format

Version 1 remains supported. Version 2 adds parameters, repetition, conditions, waiting and cleanup. Commands are restricted to the API. Parameters replace values, never command names or step IDs.

Optional `required_world` checks the name returned by `game_state`. `initial_save_slot` identifies the suite baseline. For a direct run, load the save first and confirm with `-BaselineRestored`. Repeat mutating sequences through a suite's `repeat` setting so every run starts from the baseline.

```json
{
  "sequence_version": 2,
  "name": "Readiness",
  "max_duration_seconds": 45,
  "requires_mutations": false,
  "parameters": { "expected": 1 },
  "repeat": { "count": 2, "stop_on_failure": true },
  "steps": [
    { "id": "ping", "phase": "precheck", "command": "ping", "timeout_seconds": 8,
      "assertions": [{ "path": "protocol_version", "equals": "${expected}" }] }
  ]
}
```

`phase` identifies `prepare`, `precheck`, `action`, `verify` or `cleanup`. `precheck` and `verify` steps must be read-only. Place cleanup in `cleanup_steps`. Command acceptance alone does not confirm an effect. Check the effect with a separate read. `test_setup` denotes artificial preparation and does not prove a natural quest progression.

A value of `"${name}"` retains the parameter type. An object `{"$ref":"step.path"}` retrieves a value from a previous response. `run_if` checks an earlier response using `equals`, `not_equals`, `greater_than`, `less_than`, `contains`, `exists` or `truthy`. Conditions can be combined with `all` and `any`.

A false condition skips the step. A skipped conditional step makes the scenario `UNAVAILABLE`. The report distinguishes a false condition from missing data.

Assertions support those operators plus `approximately` with `value` and a nonnegative `tolerance`, and `changed_from` with a `step.path` reference. `wait_for` contains a read-only command, `timeout_seconds`, optional `interval_ms`, `payload` and `assertions`. The sequence deadline bounds waiting. `expect_error_code` checks an expected rejection.

## Preparation and story

`test_setup` is disabled by default. Enable `allow_test_setup` in the isolated configuration. [Test setup](TEST-SETUP.en.md) describes profiles and actions. Set attributes, talents, progression, guild and items as initial conditions. `set_daedalus_int`, `set_daedalus_float` and `set_daedalus_string` require an explicit local `test_setup_symbols` allowlist. Arrays require `element_index`. Only matching nonconstant global variables can be written. Strings must be representable in Windows-1250.

Read dialogue conditions with `npc_inspect` and `dialogue_choices`. Select a current topic with `dialogue_select` and check effects using `journal_read`, `daedalus_read` and `inventory_list`. `script_trace`, `monitor` and `events_read` provide additional evidence. Changing a variable does not execute dependent scripts and may not reconstruct the full story state. Do not set the tested quest outcome during preparation.

Use `spawn_npc` with confirmation, a valid instance and a waypoint to replace dedicated test NPCs. Spawned NPCs and dialogue effects require loading the baseline save. General deletion of story NPCs and ZEN editing are unsupported.

Example of reading a variable and the journal in base Gothic II

```powershell
& .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -SequencePath .\tests\sequences\automated-story-observe.json -GameRoot $gameRoot -ResultPath .\build\story-observe.json
```

The example reads `CONSTANTINO_TEACHALCHEMY` and the journal. Pass `-ParametersJson` to select another symbol. Reading does not establish natural quest completion. That requires dialogue, action and a separate assertion of the effect.

## Results and safety

JSON reports contain step responses, timing, failure categories, phases and available build information. Repeated runs include statistics. Suites write `suite.json`, `suite.md` and individual reports. Suite results include PASS, FAIL, PARTIAL, SKIPPED, ERROR and NOT RUN. Transport or setup failures do not establish a mod defect. Absence from a bounded event buffer does not prove an event never occurred.

Mutations require `-AllowMutations`. A mutating suite also requires an explicit slot and `-ConfirmBaselineRestore`. Mutations with unknown outcomes are never automatically retried. Mutating sequences cannot automatically resume from a checkpoint. `test_setup restore` reverses supported entries and reports skipped operations. After an irreversible action, world change or ambiguous result, load the baseline save. Never overwrite user saves. Suite restoration stops after an unconfirmed load.

Cancellation or a deadline signals the active IPC client and gives it a short period to release its lock. An unknown outcome of a state-changing operation is marked `AMBIGUOUS`. Read-only status observations during loading can be retried within the deadline.

Mutating v2 sequences check player availability, death, loading, world name and player handle generation before steps. A transition between samples can be missed. Use a baseline and verify effects independently. Resuming a read-only sequence may include older observations.

Limits include 64 steps, 16 cleanup steps, 20 sequence repetitions, 32 suite entries and 64 suite executions. Scenario files have a size limit. Do not put system code in scenario data. Reports may contain private mod data. Keep them locally outside the public repository.
