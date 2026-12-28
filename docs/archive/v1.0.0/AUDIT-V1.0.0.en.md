[🇵🇱 Polski](AUDIT-V1.0.0.md) | [🇬🇧 English](AUDIT-V1.0.0.en.md)

# Independent audit before v1.0.0

**NO-GO for v1.0.0.** First resolve the risk of a repeated mutation by the DLL (A01) and address premature settlement of unconfirmed actions by the suite (A02). Recovery after failure must also protect the next client. No save loss or P0 crash confirmed. The decision concerns readiness for a new release. It does not change the status of published v0.9.5.

[24 findings](AUDIT-FINDINGS-V1.0.0.en.md) · [Coverage](AUDIT-COVERAGE-V1.0.0.en.md) · [Remediation](AUDIT-REMEDIATION-PLAN-V1.0.0.en.md) · [Test plan](AUDIT-TEST-PLAN-V1.0.0.en.md)

| P0 | P1 | P2 | P3 | P4 |
|---:|---:|---:|---:|---:|
| 0 | 2 | 17 | 4 | 1 |

## Basis and limitations

Audited `main` is `323e4777d68d2a3fb14f7d8e69a4b09b0afd20a2`. It follows merge `6a68494` tagged v0.9.5. [CI #209](https://github.com/Scammers7531/ZenGin-DevBridge/actions/runs/51837013398) passed on the base. This is the starting state. History, Git entries, C++ and PowerShell flows, contracts, tests, reports and retained results were reviewed. The index covers 257 paths including 35 under src, 18 under client and 73 under tests. The matrix distinguishes inventory from individual function review.

Local work covered catalog and schema checks, two client recovery test attempts, archive inspection and recounting data. No game or fresh build was started. About 2.02 GiB free with a 2 GiB floor left too little margin to safely recreate conditions. The floor was kept. Game evidence is historical. Local filenames allow the owner to reproduce the calculations. The public copy excludes private data.

The defensive review covered data protection, type boundaries, permission checks, error handling and protection tests. No offensive probes. Absence of memory errors, deadlocks or undefined behavior has not been proved. Full binary address analysis, heap profiling, handle owner tracing and internal reviews of the SDK and JSON library were not performed. Missing execution evidence means unverified.

## Architecture and lifecycle

`Plugin_g2a.cpp` includes independent algorithm headers before HOOKSPACE, limits the variant to G2A and includes `Plugin.ipp`. This supports tests without the game. The engine layer shares state in one translation unit. `Lifecycle.ipp` (6786 lines) covers events, combat, menus, saves, trade and test setup. `Diagnostics.ipp` (4628) combines handles, observation and control. `Plugin.ipp` (2371) contains file handling, the pump, hooks and dispatch. A concrete consequence of coupling is inconsistent world validity and completion rules, e.g. A20 and A23. Limit changes to shared conditions that demonstrably diverge. There is no basis for rewriting controllers. A missing textual reference does not prove dead code with hooks, callbacks and macros. No code is marked for removal.

In the pinned Gothic API G2A `oGame.h:145–146` identifies LoadGame (0x006C65A0) and LoadSavegame (0x006C67D0), `oWorld.h:44` RemoveVob (0x007800C0). SIGNATURE_OF bridges in Plugin:2224–2252 and Diagnostics:1228–1244 match header arguments with self and auxiliary EDX under x86 __fastcall. Depth distinguishes nested loads. Completion serial advances on normal exit, which alone does not confirm the intended save. Matching declarations do not attest the ABI of every EXE or dynamic vdf_fexists (__cdecl in AudiovisualDiagnostics:13–15).

The two-map registry invalidates removed VObs before the original call, limits the queue to 4096 and clears maps on generation change. There are three resolution levels. Fresh forces enumeration, normal uses a short snapshot, tracked trusts the registry and removal hook. NPC class checking before casting at combat start is visible in Lifecycle:1691–1697. A derived class does not establish an object's role in a custom mod. Alternative removal paths, address reuse, exit with work in flight and ownership of all messages passed to OnMessage remain unverified. T05 requires separate checks at those boundaries.

## IPC and clients

The worker rejects oversized, malformed or invalid-identity requests and attempts removal without a normal reply (Plugin:1503–1553). Silence remains ambiguous to the client. Reads up to 65536 bytes and response publication via a temporary file use workers. Completion flags hand off results to the game thread using release/acquire synchronization. Engine calls stay on the hook side. The pump in Plugin:2169–2222 guards same-thread reentry. It is not a cross-thread lock. Stage exceptions are logged and runStage itself does not release input. Check individual emergency exits. Scans, movement and monitoring take priority over new reads. Combat uses a separate command allowlist. File cancellation and combat_cancel are different paths.

v0.9.5 shares a 10 s grace period after cancellation, 8 s child process margin and 3 s probe allowance. This improves handling of late responses. The old 3 s message in navigation regression is not a measurement of the final client. Query preserves unprocessed requests, checks lock ownership, records an unconfirmed mutation and does not automatically resend it. A01 concerns DLL redispatch. A02 and A12 concern result settlement. Two local fixture ERROR outcomes (A11) do not prove hook failure. A successful 4.2 s delay case does not cover exceptional paths.

Invoke-DevBridgeTestSequence:146–214,386–521,605–631 separates definitions, types and conditions from checking world name and generation. TestSuite:123–168,216–245 stores per-slot fingerprints and checks load results. Route:92–145 bounds segment duration by remaining budget. Replay:23–29 requires a successful original and matching sequence hash. Python delegates three reads to pwsh and checks the ok type. Health, comparison, profile, tracing, export and installation tools were indexed. Not all combinations, resumptions and cancellation paths were run. Crash recovery requires T01–T03 and checks on actual JSON reports.

## API, protection and diagnostics

85 distinct routes, 85 names in the catalog and clients. The 86 capability keys include the player_control umbrella. Protocol 1 is the default when version is absent. Both Node checks passed. Comparison includes names in both API guides, some types, limits and permissions. It does not establish semantic agreement (A04, A05, A19). Example configuration disables ten permissions and permits no test symbols. Conditions combine, e.g. npc_interact requires dialogue and interactions. camera_restore remains available for release. events_start and events_stop change observation. monitor and screenshot require runner opt-in despite read classification. The catalog cannot represent every state check.

- [v0.8.5](../v0.8.5/V0.8.5-EXTENDED-VALIDATION.en.md) uses native v0.8.0. Recounting 85 rows yields 53 with OK, 45 with rejection and 11 with effect descriptions. Categories overlap. The reported 118 of 217 occurrences without strict typing is a historical result. It is not a measurement of current schemas. First installation was confirmed historically and not replayed on the current ZIP.
- C2 (DLL 2D9B68A2) in regress-c2.log L4–88 yields 47 OK, 27 capability_disabled, 1 configured_symbol_missing, 4 vob_not_found, 3 menu_unavailable and 3 invalid_request. All 85 were marked schema compliant. Six additional rejections and a subsequent ping L90–96 confirm session continuity. The restricted set and earlier multi-session matrix have different conditions. The difference between 53 and 47 is not a regression measure.
- C2 L102–120 covers strength change with readback and undo, movement by 276 units, turn submission, camera, apple counts before and after dropping and picking up, weapon state, hit and cancellation. The turn case checks ok without final angle. Aggregate read success does not verify each field's truth. Healing remains FAIL and trade NOT RUN. Neither full functionality nor a definite engine defect follows.

Lifecycle:4742–4780 requires menu confirmations. An occupied slot requires overwrite and a matching number. Load status and metadata must be supplemented by independent game state. test_setup checks configuration, busy controllers, player life, symbol, type, mutability and index (6354–6376,6507–6522). The ledger is limited to 128 and rolls back in reverse. A restore result with ok=true may contain not_restored_setup_ids. Item restoration creates a new instance. Require baseline reload after script effects. A21 concerns failure between changes.

Event capacity defaults to 256, maximum 2048, damage history and index hold 128 each. A missing record after overflow cannot disprove an effect. ScriptDiagnostics:82–144 indexes 512 symbols per batch and bounds time, filter and call count. Monitoring samples state. Sound range, projection and resource presence cannot establish audibility, visibility or correct playback. Raycast and grid use per-frame probe limits. Screenshots derive filenames from IDs, reject existing files and copy a BGRA buffer. Check size arithmetic before multiplication on x86, converter buffer ownership and write errors for supported renderers. No evidence of failure at typical resolution.

PowerShell contract check. Invoke-ApiAccessibilityTests.ps1 passed for 85 example pairs. Test-Json accepted all six envelope-only requests in A04. For the inventory_use refusal reconstructed from source (ok=false, status=rejected, engine_accepted=false, result_confirmed=false) it rejected the result because error_code and error were absent. This checks a synthetic sample, not a fresh game response.

Common guards were identified along the handlers for 33 commands with catalog flags. For trade_transfer, trade_commit and trade_cancel they go through requireActiveTrade (Lifecycle:5217–5234) to both permissions, player presence and active mode checks. player_move additionally requires allow_world_interactions for ladder and spell input (Diagnostics:2942,2993), player_navigate for opening doors (NavigationRuntime:692). script_trace checks its flag on start, test_setup exposes status before checking mutation permissions. CodeMaster (Diagnostics:4442–4464) distinguishes input names, resolution by name, ordering and raw count. Dynamic script links and full history cannot be inferred from this response.

## Navigation and comparison quality

RoutePlanner uses a weighted queue, LocalPlanner expands up to eight neighbors with a bounded probe count. The local heuristic uses horizontal distance. Search cost depends on the graph and discarded queue entries. LocalAvoidance computes minimum clearance over time for the straight direction and eight alternatives. The exception requires actual shallow overlap, increasing separation and a final margin of 12. The previous defect treating improvement alone as safe passage is absent in this path. Floor separation remains approximate. NavigationRuntime:476–619,627–900,1005–1318 separates connectors, doors, ledges, moving targets and stall detection. It compares generation, player and WayNet. Graph construction is sliced. A deadline limits retries but cannot bound an individual engine call. Input-controlled ladder use does not prove automatic route planning over ladders.

- [v0.9.0](../v0.9.0/V0.9.0-NAVIGATION-VALIDATION.en.md). The a2-c25 results.jsonl series has 174/187 PASS. Four additional door cases in c25r give the reported 178. The baseline is 105/147 v085 plus 33/40 v085m with auxiliary move_npc, totaling 138. This comparison requires disclosure of DLL variant and retry rule. The report explicitly changes thresholds before the second matrix. Basic 19/20 and follow 18/20 did not meet original thresholds. This does not invalidate the owner's decision.
- [v0.9.5](../v0.9.5/V0.9.5-COMBAT-VALIDATION.en.md). A07 reconciles 187 IDs. offnet-08 did not reach the starting point, interrupt-04 did not trigger the event. In the separate nine-case study the first result for each session number and scenario pair was used. nr90 has 183 records, session 11 repeats follow-13, follow-17 and special-08 after ERROR. Keeping the first gives 130 PASS, 45 FAIL and 5 ERROR. nr95 gives 134 PASS, 44 FAIL and 2 ERROR. Code in src/navigation and NavigationRuntime.ipp is unchanged between tags. Results support absence of a large regression within this sample. They do not prove equivalence. special-27 drops from 12 to 7 out of 20. Do not count this series as 360 additional distinct requirements.

## Combat and control

`CombatControllerCore` determines termination, `CombatTactics` adaptive rules and `AutonomousCombat` third-mode decisions. Integration retains legacy. NavigationRuntime:901–914 and Lifecycle:1682–1697 reject overlapping actions. AutonomousCombatRuntime:741–765 distinguishes target loss, death, unconsciousness, progress limits and foreground loss over 5 s. An ordinary defeat is not a crash. This checks measurement credibility without re-evaluating strategy.

| DLL / mode | Basic | Hard | Mean HP loss in basic | Excluded |
|---|---:|---:|---:|---:|
| 6FD3889B legacy | 25/100 | 0/20 | 183.08 | 40 |
| 6FD3889B adaptive | 67/100 | 3/20 | 110.83 | 26 |
| 2D9B68A2 autonomous | 100/100 | 18/20 | 16.08 | 0 |

Recount of baseline.jsonl and candidate2.jsonl grouped by valid, class and tactics for matrix 7C6B7482. Of 306 baseline records 240 remain. C2 retains all 120. Wins were checked against hero survival and dead or unconscious targets. All 120 C2 records have input_released=true and control_keys_down=0. A08 accounts for separate interruption trials. Initial conditions occasionally differed, including NPC weapon and starting HP. Five trials per variant in one environment limit generalization to other worlds, mods and setups. Ranged and magic outcome comparisons also involve differences in weapon selection.

Matching combat.blow_resolved to combat_id in C2 yielded 224 blows parried by the hero and 149 parried by enemies. Direction matters. StartParadeEffects concerns the attacker controller, see AutonomousCombatRuntime:310–318 and API:805. Do not sum both sides. All 101 evaded events began within reach, with 89 outside and 12 still within reach at impact. This classification uses maneuver and lack of attributed damage or parry, without proving evasion was the sole cause. There were 79 unresolved. A24 warrants caution when interpreting counters. None of these counts replaces HP accounting.

## Performance and stability

C2, current_or_last_fight, 151,813 QPC intervals between RenderBlit entries. Sample-weighted mean 9.111 ms, maximum 3893.49 ms. The 50 ms threshold was exceeded in 5 of 120 fights. Total combat_controller_tick divided by intervals is 14.09 µs and autonomous_combat_frame 37.96 µs. Individual maxima were 5712.4 and 1337.9 µs. The combined scale of about 0.052 ms per interval agrees with the i5-6300U report. This does not measure total CPU or total DLL overhead. Avoid adding nested hook durations and asynchronous work to frame time.

stability-c2.log confirms 70.8 minutes in one process and restoration according to the harness. Report L127–131 gives 69 fights and loads, private memory from 480 MB at minute five to 577 MB and about 3 additional handles per load. v0.9.0 also showed +3. No module attribution. Earlier idle 9.95 vs 10.08 ms on v0.8.5 had 4% session scatter. Cost below 2% is unconfirmed across configurations.

Idle polling limits read starts to every 200 ms, other pump stages continue. An O(V) live VOb scan rebuilds the set after invalidation or 50 ms. A new handle invalidates the snapshot. Forced resolution, paginated visual diagnostics, full frame copies and JSON allocations merit measurement in T09. Do not change handle lifetimes on complexity alone.

## Build, distribution and documentation

CMake 3.24+, MSVC, 4-byte pointers, C++20, G2A. Gitlinks Gothic API `6e554b0` and Union API `167c557`. The build script accepts CMake, Ninja and output paths. The dev-build workflow tests Linux without the engine and Windows x86 with separate PowerShell processes. CI does not launch Gothic. Historical package scripts are versioned, Backup-DevBridgeTestState calls Rotate-DevBridgeBackups. No rotation or uninstall performed. Bit reproducibility from a clean tool installation remains unmeasured.

Local ZenGinDevBridge-0.9.5-win32.zip. 118 entries without duplicate names, 117/117 matching stream digests, manifest separate. PE Machine 0x014C, protocol 1, 85 commands. source_revision `e10547f722aeefab57196f3694679ca92400f667`, native_source_revision `7006c2c29831394a2fce1326b15e825f9db306d3`. No differences in src, CMakeLists.txt or third_party between native revision and audit base. No fresh download or rebuild.

- ZIP SHA-256 `530FF0B443C12DB4972A14AE9E1C897C2C96BC128CADDD8800E969CBC2A05465`
- DLL SHA-256 `2D9B68A25F7DF890DE50505412C6C390F11FB7945CD902B3B98BDC537DC63D4F`

The package contains the project's MIT LICENSE, both THIRD_PARTY_NOTICES and texts for Detours, Gothic API, Union API, libogg, libvorbis, nlohmann-json and zlib. File presence checked. No legal opinion issued. Documentation identifies Gothic II 2.6 (fix) and Union 1.0M. The basic client supports PowerShell 5.1 or 7 per instructions, automation tools and the Python example require pwsh. A new user may be directed to an old package by A17 and an agent may construct an incomplete request due to A04. No current evidence of a complete install → update → removal cycle.

**Decision.** Preserve existing gameplay mechanisms as the baseline. Start remediation with durable IPC outcomes and recovery verification. Reassessment criteria are in the test plan. No code, configuration or game data changed during the audit.
