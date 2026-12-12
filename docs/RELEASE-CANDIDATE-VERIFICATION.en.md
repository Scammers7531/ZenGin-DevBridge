[🇵🇱 Polski](RELEASE-CANDIDATE-VERIFICATION.md) | [🇬🇧 English](RELEASE-CANDIDATE-VERIFICATION.en.md)

# Development candidate verification (v1.0.0-completion)

This is NOT a stable or published release. The document records what was verified automatically in the cloud and what was not.

## Artifact

| Field | Value |
|-------|-------|
| Branch | `development/v1.0.0-completion-cloud` |
| Source commit of the build | `25420e205dd1bd0feaad689175daadd8950844cf` |
| Actions run | run `48969352155` (workflow `dev-build`), all 3 jobs `success` |
| Artifact | `ZenGinDevBridge-dev-25420e205dd1bd0feaad689175daadd8950844cf` (id `16614852295`, 779,821 B, 14-day retention) |
| SHA-256 `ZenGinDevBridge.dll` (x86, Release) | `AF601C2BEBB4D57AC9BB30920E21CB93009809393EC686F8230D3B44D054A298` (from the `windows-x86-dll` job log) |

Notes: the artifact is not in the repository; download it from the Actions tab. The cloud environment cannot reach the artifact storage host, so the DLL was not downloaded or hashed again here; the SHA-256 comes from the workflow log. Commit `25420e2` is the last one with production code; later changes are documentation and a comment. Later commits (such as this document) start new builds with their own `BUILD-INFO.txt`; when verifying locally, compare the hash with `BUILD-INFO.txt` in the downloaded artifact.

## Automated results (CI PASS for commit `25420e2`)

| Job | Scope | Result |
|-----|-------|--------|
| `portable-tests` | portable g++ tests (CombatControllerCore 32, RouteSupervisor 21, Follow 23, CombatTactics 61, CombatTelemetry 25, BodyState 15, NpcBehavior 25, RoutePlanner 46, SampleStats 14, VisualFindings 33, RequestEnvelope 56, ConfigCheck 13, ScriptTrace 23) and `check_command_catalog.py` (82 commands, parameter catalog current, envelope schemas valid) | success |
| `powershell-tests` | protocol mock, client route re-planning (`Invoke-RouteReplanTests`), sequence and route runner validation, client locks, comparisons, sequences v2, watcher, parsing of every script | success |
| `windows-x86-dll` | MSVC x86 Release build | success |

The portable tests were also run locally with `clang++`.

## What was NOT verified

- Any behaviour in Gothic II NotR (compiling and unit tests do not prove engine behaviour). Procedure: [LOCAL-AGENT-GUIDE.en.md](LOCAL-AGENT-GUIDE.en.md), matrix: [RUNTIME-MATRIX-COMPLETION.en.md](RUNTIME-MATRIX-COMPLETION.en.md) (40 new scenarios) plus the 27 from [V1.0.0-CLOUD-READINESS.en.md](V1.0.0-CLOUD-READINESS.en.md).
- Blocked items (magic, bow, object creation, VDFS and others): [COMPLETION-STATUS.en.md](COMPLETION-STATUS.en.md).
- Assumption for `script_trace`: the `DoStack` argument is the symbol offset (RT-C-06).

Only the owner declares stable v1.0.0, after a report from real tests. No tags or releases were created, and `main` was not changed.
