[🇵🇱 Polski](SEQUENCES-V2.md) | [🇬🇧 English](SEQUENCES-V2.en.md)

# Test sequences v2

The runner `client/powershell/Invoke-DevBridgeTestSequence.ps1` keeps `sequence_version: 1` unchanged and adds `sequence_version: 2` with the extensions below. All limits are hard and validated before anything runs. Status: IMPLEMENTED, INTEGRATED, CI PASS (`tests/Invoke-SequenceV2Tests.ps1` with a mock client); behaviour with the real plugin is RUNTIME REQUIRED.

## Parameters

`"parameters": {"limit": 5, "who": "goblin"}` (up to 32 scalars). `"${limit}"` works in `payload`, `assertions`, `run_if`, `wait_for` and `expect_error_code` (a whole-string reference keeps its type, an embedded one is inserted as text). Parameters cannot be used in a step `id` or `command`. Override with `-ParametersJson '{"limit":9}'`; unknown names are rejected and an override must match the default's type.

## Repeating and aggregation

`"repeat": {"count": 5, "stop_on_failure": true}` (1 to 20) runs the whole sequence several times. The report has `iterations`, `aggregate` (`pass_rate`, per-step timing statistics, `flaky_steps`) and `steps` from the last iteration, so `Compare-DevBridgeSequenceResults.ps1` keeps working. Engine non-determinism is shown explicitly as flaky steps, never averaged into "PASS".

## Conditions

`run_if` supports `equals`, `not_equals`, `greater_than`, `less_than`, `contains`, `exists`, `truthy` and `all`/`any` (up to 8 conditions, nesting up to 2 levels).

## Cleanup

`"cleanup_steps"` (up to 16) run after the main steps, also after a failure (not after cancellation), and are reported separately in `cleanup`. A cleanup failure turns PASS into FAIL so a leftover fixture is never hidden. Typical use: `test_setup` with `action:"restore"`.

## Failure kinds and ambiguous outcomes

Every step has a `failure_kind`: `none`, `plugin` (the plugin rejected the request), `client`, `transport` (no response), `mechanic` (assertion or condition of the mechanic under test), `unavailable`, `cancelled`, `timeout`. The report counts them in `failure_kinds`. A state-changing command without a trustworthy response gets the status `AMBIGUOUS`: it is never retried, the sequence stops (cleanup still runs), and the overall result is `AMBIGUOUS`.

## Checkpoints

`-CheckpointPath file.json` atomically saves the state after each step (with the SHA-256 of the sequence file and the responses needed for `$ref`). `-Resume` continues after the last PASS step, only when the SHA-256 matches. Resuming is refused if a state-changing step ended with anything but PASS, because its effect in the game is unknown. Checkpoints cannot be combined with `repeat`.

## Human-readable report

`-SummaryPath report.md` writes a Markdown summary (status, failure kinds, step table, cleanup, flaky steps).

## Examples

`tests/sequences/v2-*.json`: repeated diagnostics, parameterized NPC inspection, combat with a fixture and cleanup, navigation with a plugin-tracked route.
