[🇵🇱 Polski](AUDIT-FINDINGS-V1.0.0.md) | [🇬🇧 English](AUDIT-FINDINGS-V1.0.0.en.md)

# Findings before v1.0.0

Base 323e4777d68d2a3fb14f7d8e69a4b09b0afd20a2. P0 critical, P1 serious, P2 significant quality issue, P3 minor limitation, P4 optional. Confidence applies to the described mechanism or evidence gap. Consequences in the game may still be hypothetical. Locations refer to the Polish reports and local evidence by filename. Links to other IDs indicate related work, not execution order.

## A01 · P1 · Possible replay on uncertain IPC read

**probable** · `src/Plugin.ipp:986–1028,1065–1086,1680–1749` · A11 A15

After execution a transient request read error yields the same false as an ID mismatch. Before publication this produces RequestMismatch, after replacing the response it can produce Published without removing the request.

Both branches clear requestState. Only PublishedRequestRemovalPending sets removalPendingId. If the same file is still valid on the next read, a second mutation is possible. Control flow traced, no double effect observed in game.

Distinguish absence, a different ID and I/O error. Retain the completed ID and result until publication and cleanup are settled. Risk of blocking new work. T01 checks one effect and progress after recovery.

## A02 · P1 · Premature recovery acknowledgment

**confirmed** · `client/powershell/Invoke-DevBridgeTestSuite.ps1:115,180–245,315–320 + Query-DevBridge.ps1:74–80,157–171` · A03 A12

Restore-Baseline passes unresolved operation IDs as acknowledgments on the initial player_state read. The client archives and deletes markers before menu, process, slot and fingerprint checks.

After restore failure this suite stops but the persistent interlock for the next client is gone. File operation ordering confirmed, no evidence of save damage.

Persist recovery state. Allow its owner only necessary reads and a controlled restore. Resolve exact IDs after all checks. Risk of lockout after restart. T02 interrupts each stage and checks the next client.

## A03 · P2 · Result from a different save operation

**confirmed** · `src/Lifecycle.ipp:4827–4846,4895–4902,4959–4969` · A02

A supplied operation_id lacks the automatic kind prefix. Both handlers return the previous record for that key without comparing slot and type.

Within retention a reused ID can return an earlier success for a different intent. No new operation runs. A client checking type and slot can detect the conflict.

Compare kind, slot and relevant parameters with the recorded intent. Reject conflicts. Risk of breaking valid idempotency. T03 covers replay and changed parameters.

## A04 · P2 · Missing required fields

**confirmed** · `docs/api-commands.json:combat_engage,inventory_use,inventory_equip,inventory_unequip,item_drop,trade_transfer + tools/generate-api-schemas.mjs:47–58 + src/Lifecycle.ipp:1691–1692,1741–1745,5521–5523,5570–5577,5806–5816` · A05 A19

The catalog has empty required and no constraints in six entries. The generator then requires only id and command.

All six examples omit operation inputs. combat_engage requires target_vob_id, the extra target list is limited to eight strings. In a valid game state four item actions require instance_id, trade additionally needs side and row_index. A document can pass validation but receive invalid_request from the DLL.

Update the catalog source and regenerate schemas. Risk of rejecting legacy variants. T04 omits each mandatory field in turn and retains valid examples.

## A05 · P2 · Engine rejection outside the response schema

**confirmed** · `src/Lifecycle.ipp:5553–5566,5614–5617 + src/Plugin.ipp:1125–1142,1855,2156 + tools/generate-api-schemas.mjs:59–68` · A04 A12

When CanUse denies use or ReadySpell or UseItem returns zero, the response has ok=false and status rejected. Normal queueResponse adds metadata without error and error_code required by the schema.

This branch differs from an exception handled by queueError. A validator may classify rejection as corrupt transport. The potion trial with ok=true does not exercise this branch.

Model the rejection variant only for confirmed responses. Preserve legacy fields. Risk of overly broad acceptance. T04 tests rejection, exception and incomplete envelopes.

## A06 · P2 · VOb handle lifetime

**probable** · `src/Diagnostics.ipp:1123–1161,1216–1244 + src/Plugin.ipp:2224–2252` · A14

The identifier combines world generation and a counter without distinguishing processes. A new process can produce the same string after a similar allocation sequence.

Resuming from client cache could select another live object. RemoveVob invalidation and load reset operate within the process. No use of freed memory established.

Invalidate client caches on process and generation change. Resolve the target again before mutation. Risk of ID format incompatibility. T05 first requires re-resolution without a format change.

## A07 · P2 · Unreproducible navigation pass count

**confirmed** · `docs/V0.9.5-COMBAT-VALIDATION.md:136–139 + regress-c2.log:199,286–292` · A14

The report states 171/187 on the first run. The 188 a2-v095c2 records contain 187 distinct IDs. Only lifecycle-08 has two attempts, ERROR and PASS.

First results yield 169 PASS, 13 FAIL, 2 ERROR, 2 NOT RUN and 1 PARTIAL. Last results yield 170 PASS. No additional pass was located in that series. Mixing retries cannot explain the whole discrepancy.

Derive the table from IDs and ordering, explain the missing result or publish a correction. Risk of mixing sets. T07 verifies totals and separates retries.

## A08 · P2 · Combat interruption and cancellation have different criteria

**confirmed** · `docs/V0.9.5-COMBAT-VALIDATION.md:29 + control.ps1:36–53,62–100 + control.jsonl + regress-c2.log:109` · A07

Across 45 control.jsonl rows the test accepts outcomes including target_dead. End does not enforce the intended reason. The extra combat_cancel has only a summary record.

37 cancelled, 2 target_dead and one each of timed_out, first_hit, hit_count_reached, minimum_player_health_reached, game_state_blocked, player_dead. All 45 have two clear key samples and ping. Equivalent evidence for 46/46 is missing.

Separate termination reason, input release and API availability. Risk of random completion before cancel. T08 counts early completion separately from actual cancellation.

## A09 · P2 · Healing unconfirmed

**needs verification** · `src/Lifecycle.ipp:5516–5566 + claude-api-enabled.ps1:21 + claude-api-extra.ps1:14 + regress-c2.log:106,119` · A04 A05

After accepting ITPO_HEALTH_01 the result was 1000 HP and one item left. A second test shows no potion consumed but passes the group on food.

The test sets 1000 and expects more without requiring HPmax > HP or asserting a stock delta in the first trial. In-game cause unresolved. UseItem acceptance does not confirm healing.

T06 compares natural and API use from identical states. Change the path only on a reproducible difference. Risk of artificial healing or double use.

## A10 · P2 · Missing transaction completion evidence

**confirmed** · `src/Lifecycle.ipp:5793–5851,6085–6121 + tests/Invoke-TradeRuntimeTests.ps1:21–36 + regress-c2.log:110,120` · A04

Active exchange was not reached. The second trial opened conversation without a trade choice. Both NOT RUN.

Conversation preconditions do not guarantee trade. Participant and row checks in code do not prove restitution. No evidence of lost items.

T06 needs a verified save with an available merchant and balances for both parties. Risk of irreversible commit, use disposable test state only.

## A11 · P2 · IPC fixture instability

**confirmed** · `tests/Invoke-ClientRecoveryTests.ps1:48–57` · A01 A02

Receive-Request checks existence then reads once. Path presence does not guarantee shared access.

Two local PowerShell 7 runs aborted with ReadAllText on busy request.json at different stages. Test ERROR, no grounds to attribute it to the DLL. File owner unknown.

T01 bounds fixture read waits by a deadline and counts executions. Never resend. Risk of masking persistent failure, require a separate permanent-lock trial.

## A12 · P2 · Insufficient response envelope confirmation

**confirmed** · `client/powershell/Query-DevBridge.ps1:157–166,201–236` · A02 A05

An ID match suffices for response handling. For a late reply the same condition resolves the marker without checking command, version and boolean ok.

For an incomplete but parseable record the client can treat an unknown outcome as settled. Confirmed in logic, no documented harm.

T02 requires validating common fields and owner identity before settlement on every path. Risk of rejecting a valid older denial, account for A05.

## A13 · P3 · Slot name changed before final check

**confirmed** · `src/Lifecycle.ipp:4921–4939` · A03

m_Name receives new text before checkRequestControl. No name restoration if the check throws.

If the deadline expires between checks a metadata change may remain in memory. No evidence of disk writes.

T03 prepare text locally and restrict mutation to the actual save. Check name after interruption. Risk of restoring an old name after successful save.

## A14 · P3 · Meaning of follow_completed

**confirmed** · `src/NavigationRuntime.ipp:1005–1045` · A06 A07

Duration expiry ends following before the next 500 ms target check. The condition does not require final proximity.

Treating time completion as arrival gives a false test result, especially on late NPC disappearance. No steering defect established.

Document semantics and measure time within range and target presence in T07. Risk of changing compatible behavior, keep protocol status.

## A15 · P3 · One-shot heartbeat may never appear

**confirmed** · `src/Plugin.ipp:1619–1676` · A01

written is set on enqueue regardless of eventual write success. The worker only updates metrics.

A transient write or replacement failure may leave stale evidence until restart despite a working ping.

T01 separate submission and confirmation, bound retries. Queue flooding risk, require one active job.

## A16 · P2 · Unattributed stalls and handle growth

**needs verification** · `src/Plugin.ipp:1738–1746,2224–2252 + docs/V0.9.5-COMBAT-VALIDATION.md:120–131 + docs/V0.9.0-NAVIGATION-VALIDATION.md:93–112` · A01 A08

Reports show a 3.9 s frame and about three extra handles per load. File removal retry uses a synchronous call in the game loop.

First parry and repeated loads are different conditions. No proof linking either to removal retries, a DLL leak or storage. Long stalls are possible.

T09 separates engine call, game thread and I/O time and handle types. Change only attributed costs. Risk of disturbing IPC ordering.

## A17 · P2 · Conflicting stable release instructions

**confirmed** · `README.md:5,21,86,115,165 + README.en.md:5,19,84,113,163` · A18

The header links 0.9.5, quick start and checkout point to 0.9.0. Status still calls 0.9.0 current.

A new user could download a version without autonomous. Tag and archive predate the main documentation update.

T10 check current links and checkout examples in both languages before packaging. Risk of rewriting history, retain historical links.

## A18 · P3 · DLL provenance and default versions

**confirmed** · `tools/Package-Navigation.ps1:8–14,23–32,61–85` · A17

The script checks ancestry, supplied hash and architecture. Default version is 0.9.0 and base archive is 0.8.5. Git ancestry does not bind bytes to a build.

If sources change between revisions artifacts could be mixed up. No checksum discrepancy found in the audited ZIP.

T10 bind manifest to build output and compare inputs. Risk of rejecting legitimate docs changes, distinguish native inputs.

## A19 · P4 · Static extraction limits

**confirmed** · `tools/native-contract.mjs:4–15,75–113 + tools/check-api-contract.mjs:38–65` · A04 A05

Regular expressions collect the first definition per name from seven files. AutonomousCombatRuntime.ipp is absent. The required list is checked structurally.

Branches and overloads may escape checks. A passing test missed A04 and A05.

T04 add negative examples and explicit input coverage. Risk of coupling to formatting, prefer behavioral checks.

## A20 · P2 · Multi-frame scans and generation

**needs verification** · `src/Plugin.ipp:698–714,1254–1274,1372–1390,2224–2244` · A06 A14

PendingScan stores a world address. The guard compares pointers while the load hook explicitly anticipates address reuse.

If an external load between batches exposes neither a missing nor a different world, the result may combine two states. Not reproduced, serialized client access limits the window.

T05 checks generation change alone. If confirmed stop the scan before publication. Risk of rejecting a trial on duplicate notifications.

## A21 · P2 · Partial change before ledger entry

**probable** · `src/Lifecycle.ipp:6284–6320,6694–6711,6762–6775` · A09 A02

remove_item checks availability up front but removes stacks sequentially. The undo record is created after verifying the entire quantity.

If the engine changes the first stack and rejects the next operation, an exception precedes ledger insertion. restore alone does not establish a baseline. No such game incident observed.

T06 simulate second removal refusal. Retain evidence of partial change and require verified restore. Blind rollback risks duplicating items.

## A22 · P2 · Iteration budget does not bound the full frame

**confirmed** · `src/VisualDiagnostics.ipp:333–360 + src/Diagnostics.ipp:1172–1218,3242–3286` · A16

The budget_ms clock starts after SearchVobListByBaseClass. Result limits and cursor do not slice list construction itself.

Large scenes and successive pages may repeat linear work. Separately, screenshots copy a buffer and write synchronously. No specific freeze attributed to either.

T09 time enumeration, filtering and writing separately. Clarify budget scope. Long caching risks stale objects.

## A23 · P2 · Loss of previous camera flags

**needs verification** · `src/Plugin.ipp:1340–1368,2104–2138,2270–2281` · A06 A20

camera_set clears translate and rotate. A camera mismatch in the hook calls releaseCameraOverride(false), discarding the saved flags as well.

If the camera or its VOb changes in the same world but AI persists, it may retain zero flags. AI persistence in this case needs measurement.

T05 compare both flags on a live instance after replacement and load. Restore only on verified identity. Risk of affecting the new camera.

## A24 · P2 · Counterattack count versus actual HP loss

**confirmed** · `src/Diagnostics.ipp:1039–1056 + src/AutonomousCombatRuntime.ipp:281–306,684 + docs/V0.9.5-COMBAT-VALIDATION.md:86–89` · A08

The hook also passes zero loss. targetHits checks positive loss but counterHits checks the time since defending against that foe outside the loss > 0 condition.

Within 1500 ms zero loss can increment the counter and consume the window. Zero-loss events exist in samples, no specific inflated result established. This does not invalidate win counts.

T08 check zero and positive loss against the same and a different foe. Tie damaging counter counts to positive loss without changing control. Risk of changing historical metric interpretation.
