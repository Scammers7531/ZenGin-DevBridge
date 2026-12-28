[🇵🇱 Polski](AUDIT-TEST-PLAN-V1.0.0.md) | [🇬🇧 English](AUDIT-TEST-PLAN-V1.0.0.en.md)

# Validation and regression before the v1.0.0 decision

These are future tests, not results from this audit. IDs refer to the [register](AUDIT-FINDINGS-V1.0.0.en.md). Freeze scenarios, tolerances, deadlines, exclusion rules, criteria and trial counts before the first run. Changes after the start create a separate series.

## Shared preconditions

Use only an isolated environment with sufficient headroom above the script floor. Check baseline save, DLL, configuration and client hashes, record owned process PID and path locally. Never test overwrite on user saves. Restore baseline after each mutation, check operation, slot, generation, hero and inventory. Stop mutations on uncertainty. After the session check hashes, settings, keys, pending requests and locks. Close only owned processes.

Each result records evidence type, revision, attempt number, preconditions, expectation, response, independent effect, duration, termination reason and cleanup state. PASS requires every assertion. FAIL means contradictory effect, ERROR measurement failure, PARTIAL incomplete evidence, NOT RUN missing conditions. Never replace first attempts with retries.

## T01 · A01 A11 A15 · IPC

Use a filesystem double and existing Invoke-ClientLockTests and Invoke-ClientRecoveryTests. Ten repeats each for normal response, 4.2 s delay, read failure before and after publication, temporarily busy file, persistent unavailability, signal write failure and client exit. Distinguish transport errors and a different ID. At most one effect per intent, exactly one if already executed. No deletion of another request. Persistent failure must yield explicit uncertainty. Ping after settlement. Repeat one safe normal and one cancelled trial in game with state readback.

## T02 · A02 A12 · TestSuite

Use mock IPC and a second client. Interrupt recovery after reading state, opening the menu, submitting a load and before checking the fingerprint. Repeat with missing response, wrong ok type, mismatched command and protocol. Require the lock to persist until complete confirmation or explicit operator decision. Then complete a valid restore and check only the relevant IDs are settled. Use Invoke-MultiSlotBaselineTests and A → B → A → B in Gothic II with different fingerprints for the same world.

## T03 · A03 A13 · save_create / save_load

Test client and save manager on doubles, then disposable in-game slots only. An identical request with the same ID returns the same result without another effect. Different kind or slot with that ID requires explicit conflict. Missing or mismatched occupied-slot confirmation, cancellation and timeout leave name and files unchanged. Verify successful loads as in T02.

## T04 · A04 A05 A19 · API

Run `node tools/check-api-contract.mjs --self-test` and `node tools/generate-api-schemas.mjs --check`. For each [matrix](AUDIT-COVERAGE-V1.0.0.en.md) entry execute the example with real IDs, one negative case and the indicated boundary. Account for 85/85 names excluding player_control. Check absent version and version 1, unsupported version, empty list, missing field, null, numeric types and mode conditions. For the six A04 commands compare schema to actual requirements parameter by parameter. For A05 force rejection on a double, verify API error compatibility and rejection of an incomplete result.

In game run a minimal authorized scenario for each safely accessible function. For each mutation check disabled permission with no effect and separately actual change when enabled. Include combined permissions, camera restoration, combat filter, event limits, overflow and missing resources. Repeat critical operations in menus and during transitions. Never count rejection as functional PASS.

## T05 · A06 A20 A23 · ZenGin

Use lifecycle tests and controlled sessions. Distinguish process restart, world change, same-world reload and mid-operation target removal. Include NPC, VOb, multi-frame scan, camera, monitor and tracing. A stale ID must not redirect a mutation to another instance. Scan batches must share a generation or explicitly abort. Compare transform and both AI flags before and after camera switch. Test exit with a pending worker and interruption during processing. No crash, held keys or access to expired objects. Do not force address reuse by altering game memory.

## T06 · A09 A10 A21 · Inventory and trade

Run three pairs of manual and API trials from a shared baseline with a free hand, missing HP greater than the healing value and one potion. Measure HP, maximum, quantity and animation before and after a fixed window. Require one item consumed and HP increase without another source. Evaluate food separately. With two mock stacks simulate refusal of the second removal. Require visible partial state and stop automation until restoration.

Use Invoke-TradeRuntimeTests after confirming a trade choice and active participants. Separate purchase, sale, cancellation, stale row and dialogue closure. Check goods and currency on both sides before, during and after. Cancellation must restore opening balances. No available merchant remains NOT RUN.

## T07 · A07 A14 · Navigation

First reproduce counts of 169/187 and 170/187, 130/180 and 134/180. Then run portable RoutePlanner, LocalPlanner, LocalAvoidance, Follow and supervisor checks. Measure path clearance and response to stalls. In game retain basic paths, moving obstacles, doors with and without a key, off-network target, stairs, ledge, water, unreachable goal, cancel, death and target change just before follow ends. Record start, end, tolerance, real displacement, reason and input release. For follow record time within range and NPC presence separately.

After control changes use the frozen 187 cases and thresholds in [validation](../v0.9.0/V0.9.0-NAVIGATION-VALIDATION.en.md), without choosing favorable retries. For client-only changes run the representative regression above without claiming full matrix results.

## T08 · A08 A24 · Combat and interruption

Reproduce the split of 37 cancellations and 8 other terminations. Counter tests with zero and positive loss at 1499, 1500 and 1501 ms for the same and a different target. Separate parrying side, evasion and HP loss. In Gothic II cover each mode plus group, ranged and magic in autonomous. Check cancellation while approaching, attacking and retreating, lost target, pause, timeout and foreground loss. Each termination must show inactive controller, input_released, zero keys after 120 ms and again 700 ms later and a successful ping. Where control is available verify a subsequent turn through heading change. Early target death requires a separate case. No tactical tuning.

## T09 · A16 A22 · Frame pacing and resources

Agree on a time budget and measurement tolerance on the reference machine before running. Compare clean engine, v0.9.5 and candidate on identical settings, hardware, medium and save. Three blocks each in alternating order, cold and warm starts. Separate idle, first parry, dense scene, subsequent diagnostic pages, capture and regular gameplay. Record QPC, engine time, p50/p95/p99, maximum, frames >33/50/100 ms, CPU, I/O workers, hook and original call duration. Do not subtract unpaired maxima.

Separate 30 successive loads from an equal-duration session without loading. Measure private memory, working set and handles by type after warm-up and after each trial settles. Attribute growth before diagnosing a leak. Repeated candidate-only growth or a hang requires resolution before GO.

## T10 · A17 A18 · Delivery

Build x86 from a clean revision, record tools and gitlinks. Check CI at the exact SHA. Recompute every ZIP entry, check unique names, absence of private files, MIT and dependency notices. Link DLL to validation results. In isolation check installation, update, diagnostics with the game stopped and running, PowerShell and Python reads, a bundled scenario, configuration changes only with consent and return to the initial state. Compare PL/EN, command names, examples, protocol, version, status and current download links.

## Decision

GO requires all conditions below. Otherwise NO-GO.

1. Zero open P0/P1. A01 and A02 closed by test evidence including failure and restart. Zero duplicate mutations, unauthorized changes or unconfirmed restores counted as successful.
2. 85/85 routes accounted for, protocol 1, all mandatory permission, save integrity and input release checks passed. No loss of control, crashes or hangs attributable to the plugin.
3. Each T01–T10 has evidence and a decision. No ERROR or NOT RUN on critical paths. Elsewhere each exception has impact documentation and an explicit owner decision. Limitations do not turn into PASS.
4. Previously agreed regression and performance thresholds met, matching manifest, successful user test, green CI and restored environment. Technical GO does not authorize publication.
