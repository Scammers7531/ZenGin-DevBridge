[🇵🇱 Polski](AUDIT-REMEDIATION-PLAN-V1.0.0.md) | [🇬🇧 English](AUDIT-REMEDIATION-PLAN-V1.0.0.en.md)

# Remediation plan for v1.0.0

Baseline `323e4777d68d2a3fb14f7d8e69a4b09b0afd20a2`. The [register](AUDIT-FINDINGS-V1.0.0.en.md) gives locations and evidence, [tests](AUDIT-TEST-PLAN-V1.0.0.en.md) specify acceptance. The order below is for implementation. None of the proposed changes has been applied.

## 1. Stabilize measurement before changing behavior

- A11, A07, A08. Separate test commit. In Receive-Request distinguish busy files from malformed JSON, preserve the original deadline, record elapsed time and exception. Count executions on successful receipt. Add persistent unavailability. No automatic operation retry.
- Prevent aggregation across trials by keying on DLL, matrix, scenario, session and attempt. Keep first result, retry result and retry reason. Separate cancellation request, observed reason and input measurements. Reproduce T07/T08 with existing data before using new results. Do not edit historical files.

## 2. Close both P1s

1. A01 with A15. First test the publication state machine in T01 without the engine. In Plugin.ipp preserve exclusive ownership of the result until file state is settled. Replace ambiguous boolean handling with match, absence, other owner and transient failure. After an effect only result processing and cleanup may be retried. Never remove another request. Bound retry frequency, avoid waiting for disk in the hook. Return work completion separately for the readiness signal. No game pointers in workers.
2. A02 with A12. T02 should first expose the distinction between stopping this suite and locking out a new process. In Query centralize identity and minimum envelope checks on normal and late replies. In TestSuite a state read does not acknowledge mutations. Keep recovery bound to ID and owner through generation, operation, slot and fingerprint checks. Do not settle a marker created later. Keep explicit operator decisions separate.
3. Both carry high regression risk. Separate native and client commits, check old client with new DLL and new client with baseline. Do not promise exactly-once execution across game process loss. Block mutations on uncertainty. Any T01 or T02 failure stops release progression.

## 3. Protect state and contract

- A03, A13, A21 after stage 2. T03 and T06. In Lifecycle.ipp preserve identical operation idempotency, match actual type and slot, separate intent from metadata change. For partial removal retain prior counts and confirmed final state. Uncertainty requires baseline restoration. Never blindly recreate items. High risk of inconsistent state, disposable saves only.
- A04, A05, A19 in parallel after stage 1. Start with T04 counterexamples. Update catalog and generator, compare both API guides, examples and actual rejections. Do not globally tighten additional fields. Agree the minimum error variant with A12. Moderate client compatibility risk.
- A06, A20, A23 after stage 2. T05 confirms or refutes hypotheses. Only adjust pending state validity if confirmed. Do not replace identity checking with dereferencing an old address. High lifecycle change risk.

## 4. Complete evidence and distribution

- A09, A10 after preparing T06. If natural action also fails, correct conditions and retain NOT RUN until a positive control exists. If only API fails on two independent restores, diagnose that handler and rerun. Inventory change risk requires balance checks.
- A14, A24. T07 and T08. Correct interpretation first, then only a confirmed counter discrepancy. Do not change targeting policy, keys, limits or path planning. Compare the same save and variant.
- A16, A22. T09 after freezing native changes. Do not optimize without attribution. A17, A18 and T10 last. Record versions and digests, verify all current PL/EN links and preserve historical tags and packages.

Each change set should identify ID, baseline, reproduction, expectation, before and after test, regression scope, DLL or client hash and decision. Reject any change that worsens safety, restore the last verified variant on the working branch. Neither build cost nor file aesthetics justify mixing fixes with refactoring.
