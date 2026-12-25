[🇵🇱 Polski](ADVANCED-TESTING.md) | [🇬🇧 English](ADVANCED-TESTING.en.md)

# Comparison, checkpoints and replay

The PowerShell 7 tools run locally. Reports may contain world data and API responses. Keep them outside public repositories and packages. Run scenarios in an isolated testbed with separate saves.

The `config/ZenGinDevBridge.config.example.json` example disables mutation permissions. If needed, copy it to the isolated game root as `ZenGinDevBridge.config.json` and enable only the required permissions before starting the game.

## Comparison

```powershell
& .\client\powershell\Compare-DevBridgeSequenceResults.ps1 -BeforePath .\build\before\suite.json -AfterPath .\build\after\suite.json -ReportPath .\build\comparison.json -SummaryPath .\build\comparison.md -DurationToleranceMs 100
```

Inputs are sequence or suite reports. Suite comparison matches test IDs and iteration numbers, then steps. The report separates functional regressions, infrastructure issues, fixes, and changes to assertions, timing and structure. Changes in parameters, baseline fingerprints and environment produce warnings. Different DLL versions are expected when comparing releases and require a comparability review. Older reports may lack baseline evidence. Exit code 1 means a regression was found, 2 means the comparison is incomplete, and 0 means no regression was found with available matching context. New tests and steps are listed separately.

Comparison includes step order, individual repetitions and cleanup. A restore failure takes precedence over the child report. A changed version or DLL identity is informational when the remaining context matches. Incomplete and ambiguous results cannot establish the absence of regressions. Files with duplicate property names are rejected.

Repeated runs retain individual responses. Aggregation reports statuses, PASS rate, failure reasons, failing steps, median and nearest-rank percentiles. P90 requires 10 samples, P95 20 and P99 100. Variation does not establish a cause. Failed attempts remain in the report.

## Checkpoint

```powershell
& .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -SequencePath .\tests\sequences\advanced-observe.json -GameRoot $gameRoot -CheckpointPath .\build\checkpoint.json -StopAfterStep world
& .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -SequencePath .\tests\sequences\advanced-observe.json -GameRoot $gameRoot -CheckpointPath .\build\checkpoint.json -Resume
```

Controlled stopping returns CANCELLED. A v2 checkpoint records parameters, scenario hash, slot, observed world, generation, progression, inventory, completed steps and in-flight operation state. Resume checks the checksum and current state, re-reads completed steps and checks their assertions. Steps with wait_for can cause a safe refusal. A checkpoint is unsigned and does not replace a save. Resume is limited to completed reads. After a mutation starts or its response is lost, restore the baseline and start again. v1 checkpoints require a new run. Mutating cleanup and repetitions are unsupported with checkpoints.

## Replay

```powershell
& .\client\powershell\Export-DevBridgeReplay.ps1 -SuiteReportPath .\build\after\suite.json -SequencePath .\tests\sequences\automated-player-setup.json -TestId setup -OutputDirectory .\build\replay
& .\client\powershell\Invoke-DevBridgeReplay.ps1 -ReplayDirectory .\build\replay -GameRoot $gameRoot -AllowMutations -ConfirmBaselineRestore
```

Export requires matching source and a confirmed slot. Replay loads the slot through the suite, checks the world, progression and inventory fingerprint, then executes the scenario and compares reports. The fingerprint does not cover every story variable or the entire world. Add baseline checks to the original suite and verify the save before replay for important conditions. Reports can be examined offline with the comparator. Replay cannot reproduce every frame or AI decision. It does not retry ambiguous mutations. Client and plugin permissions and a separate test save are required.

Export requires matching fingerprints, slot and world before and after the run. A lost response or unconfirmed effect of an accepted mutation stops further actions. Restore and verify the save before another attempt. The client manages protocol envelope fields, including the request ID and deadline, which payloads cannot override.

After a client crash, a new client can recover a recognized lock belonging to an exited process. A pending request is preserved. When the response is missing, recovery waits until ten seconds after the request deadline. The outcome is recorded as unconfirmed in a local `abandoned.<id>.json` file, and the client holds back further mutations until it is [resolved](API.en.md#unconfirmed-requests). Legacy locks without owner information require manual inspection.
