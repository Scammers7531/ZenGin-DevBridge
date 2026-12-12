🇵🇱 [Polski](PERFORMANCE-ANALYSIS.md) | 🇬🇧 English

# Performance and stability analysis (stage E, cloud candidate)

**Status:** static code analysis plus measurement procedures. **No FPS/CPU/RAM measurement was taken** (no Gothic II in the cloud). This document contains no in-game performance numbers; every number below is a limit written in the code.

## 1. Where the plugin spends time

| Source | When active | Cost (from code) | Bound |
|---|---|---|---|
| IPC pump (`pumpBridgeRuntime`) | every frame in render/menu hooks | one request-file existence check, no work without a request | one request at a time, request lifetime 180 s |
| JSON parsing | on request | request size bounded (client rejects >65536 B) | malformed files are not executed |
| Event log | continuously when events occur | ring buffer `kMaximumRuntimeEventCapacity = 2048` | bounded memory, disk does not grow unboundedly |
| Event hooks (OnTrigger, Mover, MobInter, OnDamage, Parade…) | always after load | narrow path: write to the event buffer | no disk I/O in hooks |
| `PlayerHuman::DoAI` hook | always; work only while `player_*` is active | immediate return otherwise | `allow_player_control=false` by default |
| `zCParser::DoStack` hook (`script_trace`) | **hook always installed**; work only while tracing | inactive: read a flag and return | requires `allow_script_tracing`; auto-stop (`max_duration_ms` 1000–600000, default 60000); bounded buffers (stack depth, fixed-size `recent_` deque) |
| `monitor` (npc/vob/daedalus/performance) | up to `duration_ms` (100–30000) | sampling every `interval_ms` (50–5000), `max_samples` 1–256 | one monitor at a time |
| `scan_*` / `visual_diagnostics scan` | on request | per-frame time budget `budget_ms` 1–50 ms, resume cursor, `partial`/`budget_exhausted` | a scan does not block a frame beyond its budget |
| Vob lookup by id (`resolveVobHandle`) | on request | **fixed in the audit:** shared live-vob snapshot per frame (same world, same time, ≤50 ms) instead of a full world scan per call | snapshot invalidated on world change |
| Route planning (`RoutePlanner`, `RouteSupervisor`) | on request / on re-plan | Dijkstra on the waynet graph; passage scan flagged `passage_scan_truncated` | re-plan count bounded (`-MaximumReplans`/`max_replans`) |
| Combat controller | only while active | telemetry observed per frame (simple counters) | `allow_combat_control=false` by default; time limits |
| Performance telemetry (`monitor performance`) | on request | frame time, process memory, process CPU (psapi) | CPU samples equal to 0 ignored |

## 2. Static fixes made in this stage

- Shared live-vob snapshot (previously a full world walk on every handle resolution).
- Performance monitor no longer reports a false CPU spike when `processCpuTime100ns()==0`.
- Visual scan counts actually iterated objects and checks the budget even with a `class_contains` filter.
- `script_trace`: automatic stop, overflow counter instead of unbounded stack growth.
- Runtime pump guarded per stage (an exception in one stage does not stop the others).

## 3. Known unresolved risks (REQUIRE IN-GAME MEASUREMENT)

1. Overhead of the inactive `DoStack` hook (it cannot be cheaply uninstalled). If the A/B measurement (scenario 3 below) shows a noticeable cost, evaluate detaching the hook.
2. Cost of `visual_diagnostics scan` and `scan_*` in large worlds at a 50 ms budget.
3. Route planning time on large waynets.
4. Whether `frameTimeFloat` is scaled by the motion factor (affects frame-time interpretation; consider `ztimer->frameTime`).

## 4. Comparison scenarios (to run locally)

| # | Scenario | Purpose | Tool |
|---|---|---|---|
| 1 | Gothic without DevBridge (DLL removed from the testbed) | baseline | `monitor performance` unavailable; use an external tool (Task Manager/PresentMon) for the same duration and scene |
| 2 | DevBridge loaded, no clients | cost of loading/pump alone | as above |
| 3 | `script_trace` active vs inactive | DoStack hook cost | RTL-17-03 + RTL-11-xx |
| 4 | Basic diagnostics (`ping`, `player_state`) every 250 ms | IPC cost | `Measure-DevBridgeLatency.ps1` |
| 5 | Active monitor (`monitor npc`, `interval_ms 50`) | sampling cost | only one monitor at a time, so measure externally |
| 6 | Intensive scanning (`visual_diagnostics scan`, `budget_ms 50`) | scan cost | frame time from an external tool |
| 7 | Combat controller (adaptive `combat_start`) | controller cost | RTL-06-xx + external measurement |
| 8 | Navigation (`player_walk_to route`, follow) | planning/re-plan cost | RTL-07-xx |

Measurement rules: same scene, same save, ≥3 repetitions, ≥30 s per variant, discard the first 5 s, report median and p95 with the DLL version/SHA. Store the result in the runner's run directory (`build/validation-runs/<RunId>/`). Do not present results as performance "in general": they describe one machine and one scene.

## 5. Measurement tools

- `monitor` with `target_type:"performance"` (`duration_ms`, `interval_ms`, `max_samples`): frame time, RAM, process CPU.
- `client/powershell/Measure-DevBridgeLatency.ps1 -Count N [-Command ping] [-SummaryPath ...]`: client path latency (includes PowerShell start; it describes the whole path, not the plugin alone).
- Runner scenarios: RTL-17-01..03, RTL-18-01.

## 6. Disk and memory

The plugin writes only request/response/state files (overwritten) in the exchange directory, no growing logs. The validation run history is created client-side in `build/validation-runs` (grows with the number of runs; clean it manually, the scripts never delete anything automatically).
