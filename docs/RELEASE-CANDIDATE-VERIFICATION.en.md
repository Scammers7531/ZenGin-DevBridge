[🇵🇱 Polski](RELEASE-CANDIDATE-VERIFICATION.md) | [🇬🇧 English](RELEASE-CANDIDATE-VERIFICATION.en.md)

# Development candidate verification (`1.0.0-rc.cloud.1`)

This is NOT a stable or published release. The document records what was verified automatically in the cloud and what was not.

## Artifacts

| Field | Value |
|-------|-------|
| Branch | `development/v1.0.0-completion-cloud` |
| Last code commit | `a69c15a67a26386165d63b5af2c06ea7d6c72482` |
| Actions run | run `48978076576` (workflow `dev-build`), 4 jobs `success` |
| DLL artifact | `ZenGinDevBridge-dev-a69c15a67a26386165d63b5af2c06ea7d6c72482` (id `16618089267`, 789,668 B, 14-day retention, expires 2026-12-26) |
| Package artifact | `ZenGinDevBridge-dev-package-a69c15a67a26386165d63b5af2c06ea7d6c72482` (id `16618680626`, 2,147,010 B, 30-day retention, expires 2027-01-11) |
| SHA-256 `ZenGinDevBridge.dll` (x86, Release) | `E03C05F7E038D3D3BD57CE11DA846D0B5A7D8EA5DE8A57D3BADA56BA604AB7F8` (from the `windows-x86-dll` log) |
| SHA-256 of the package `.zip` | `AFD41610121E7960E865F5B8F968617F69E1D80BBCFC80C0AD0DA01EE156772A` (from the `dev-package` log) |

Artifacts are not in the repository; download them from the Actions tab. The cloud environment cannot reach the artifact storage host, so the files were not downloaded or re-hashed; the hashes come from workflow logs. After an artifact expires, build from the pinned commit ([LOCAL-VALIDATION-PLAN.en.md](LOCAL-VALIDATION-PLAN.en.md), section 2). Later (documentation) commits start their own builds with their own `BUILD-INFO.txt`.

## Automated results (CI PASS for commit `a69c15a`)

| Job | Scope | Result |
|-----|-------|--------|
| `portable-tests` | portable g++ tests (394 checks in 13 suites + 65,651 property/mutation iterations), the same under ASan+UBSan, strict warnings and clang-tidy, `check_command_catalog.py` (82 commands), `check_runtime_catalog.py` (59 scenarios, 20 groups) | success |
| `powershell-tests` | protocol mock, routes, client locks, comparisons, sequences v2, watcher, script parsing, local runner with a mock client, testbed deployment/rollback scripts | success |
| `windows-x86-dll` | MSVC x86 Release build | success |
| `dev-package` | package build, `Test-DevPackage.ps1 -CheckDllBytes` (content, manifest, sums, PE x86, version in the DLL), catalogue from the unpacked package, deploying the real package to a throw-away testbed and rolling it back | success |

## What was NOT verified

- Any behaviour in Gothic II NotR (compilation and unit tests do not prove it works in the engine). Procedure: [LOCAL-VALIDATION-PLAN.en.md](LOCAL-VALIDATION-PLAN.en.md), catalogue `tests/runtime/catalog.json`, matrices [RUNTIME-MATRIX-COMPLETION.en.md](RUNTIME-MATRIX-COMPLETION.en.md) and [V1.0.0-CLOUD-READINESS.en.md](V1.0.0-CLOUD-READINESS.en.md).
- Blocked items (magic, bow, object creation, VDFS): [COMPLETION-STATUS.en.md](COMPLETION-STATUS.en.md), [docs/research](research/D1-MAGIC.en.md).
- Assumption for `script_trace`: `DoStack` receives the symbol stack position matching `GetStackPos` (RT-C-06, RTL-11-02).
- Performance: no measurements at all ([PERFORMANCE-ANALYSIS.en.md](PERFORMANCE-ANALYSIS.en.md)).
- Binary reproducibility of the DLL and downloading the artifacts on a local machine.

Stable v1.0.0 is declared only by the owner after a report from real tests. No tags or releases were created and `main` was not changed.
