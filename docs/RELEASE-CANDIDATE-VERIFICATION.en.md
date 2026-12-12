[🇵🇱 Polski](RELEASE-CANDIDATE-VERIFICATION.md) | [🇬🇧 English](RELEASE-CANDIDATE-VERIFICATION.en.md)

# Development candidate verification (v1.0.0-completion)

This is NOT a stable or published release. The document records what was verified automatically in the cloud and what was not.

## Artifact

| Field | Value |
|-------|-------|
| Branch | `development/v1.0.0-completion-cloud` |
| Source commit of the build | `789476bb27ad83accfb9668dd64972983206a7a6` |
| Actions run | run `48967098910` (workflow `dev-build`), all 3 jobs `success` |
| Artifact | `ZenGinDevBridge-dev-789476bb27ad83accfb9668dd64972983206a7a6` (id `16613423779`, 758,694 B, 14-day retention) |
| SHA-256 `ZenGinDevBridge.dll` (x86, Release) | `94812E2C8E25491494A326B1F875386ACAE07F3099C020CB4285971332B62BAA` (from the `windows-x86-dll` job log) |

Notes: the artifact is not in the repository; download it from the Actions tab. The cloud environment cannot reach the artifact storage host, so the DLL was not downloaded or hashed again here; the SHA-256 comes from the workflow log. Later commits (such as this document) start new builds with their own `BUILD-INFO.txt`; when verifying locally, compare the hash with `BUILD-INFO.txt` in the downloaded artifact.

## Automated results (CI PASS for commit `789476b`)

| Job | Scope | Result |
|-----|-------|--------|
| `portable-tests` | portable g++ tests (CombatControllerCore 32, CombatTactics 61, CombatTelemetry 25, BodyState 15, NpcBehavior 25, RoutePlanner 46, SampleStats 14, VisualFindings 33, RequestEnvelope 56, ConfigCheck 13, ScriptTrace 23) and `check_command_catalog.py` (82 commands, parameter catalog current, envelope schemas valid) | success |
| `powershell-tests` | protocol mock, sequence and route runner validation, client locks, comparisons, sequences v2, watcher, parsing of every script | success |
| `windows-x86-dll` | MSVC x86 Release build | success |

The portable tests were also run locally with `clang++`.

## What was NOT verified

- Any behaviour in Gothic II NotR (compiling and unit tests do not prove engine behaviour). Procedure: [LOCAL-AGENT-GUIDE.en.md](LOCAL-AGENT-GUIDE.en.md), matrix: [RUNTIME-MATRIX-COMPLETION.en.md](RUNTIME-MATRIX-COMPLETION.en.md) (34 new scenarios) plus the 27 from [V1.0.0-CLOUD-READINESS.en.md](V1.0.0-CLOUD-READINESS.en.md).
- Blocked items (magic, bow, object creation, VDFS and others): [COMPLETION-STATUS.en.md](COMPLETION-STATUS.en.md).
- Assumption for `script_trace`: the `DoStack` argument is the symbol offset (RT-C-06).

Only the owner declares stable v1.0.0, after a report from real tests. No tags or releases were created, and `main` was not changed.
