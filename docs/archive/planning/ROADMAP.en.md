[🇵🇱 Polski](ROADMAP.md) | [🇬🇧 English](ROADMAP.en.md)

## v1.1.0 — stable release

[Download Windows x86](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.1.0/ZenGinDevBridge-1.1.0-win32.zip) · [SHA-256 sums](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.1.0/SHA256SUMS-v1.1.0.txt)

The [completeness audit](../../V1.1.0-FUNCTIONAL-AUDIT.en.md) compares the game mechanics with the abilities of v1.0.0.
The [matrix](../../V1.1.0-FEATURE-MATRIX.en.md) gives the state of each one, and the [plan](../v1.1.0/V1.1.0-IMPLEMENTATION-PLAN.en.md) the proposed scope.
The approved P1 and P2 scope is done; the [report](../../V1.1.0-IMPLEMENTATION-REPORT.en.md) gives the results.
The owner accepted the documented deviations and limitations. The plan's P3 and P4 items, including changing options and skipping films, remain outside this release.

## v1.0.0 stabilization — stable release

The first full stable release is published. [Validation](../v1.0.0/V1.0.0-VALIDATION.en.md) gives the results
and accepted deviations; the [independent audit](../v1.0.0/V1.0.0-FINAL-AUDIT.en.md) corrects their interpretation.

## v0.9.5 autonomous combat — stable release

A hybrid controller fights with melee weapons, fists, a bow, a crossbow and spells. The
[validation](../v0.9.5/V0.9.5-COMBAT-VALIDATION.en.md) gives the results and limitations. Possible next
directions are fights against three or more strong beasts, keeping the distance as a caster,
other spells, and opponents that fight from a distance.

## v0.9.0 navigation — stable release

The release contains hybrid navigation with local NPC avoidance. [Research](../v0.9.0/V0.9.0-NAVIGATION-RESEARCH.en.md)
describes the design and limitations. [Validation](../v0.9.0/V0.9.0-NAVIGATION-VALIDATION.en.md)
gives the results and remaining limitations. Possible next directions are faster
detour selection at a cramped start, more reliable climbing, ladders and a NavMesh.

Potions, trade and the growth of the handle count after a world load were resolved in v1.0.0.
A more accurate measurement of the frame-time impact remains to be done.

## v0.8.0 automation — stable release

Comparison, aggregation, checkpoints and replay extend the existing runner. The [guide](../../ADVANCED-TESTING.en.md) describes scope and limitations. More complete world fingerprints and replay of nondeterministic events remain possible research directions.

# Backlog and follow-up research

## v0.8.5 API access — stable release

The [guide](../../API-ACCESSIBILITY.en.md) describes the catalog, schemas, contract checks and client diagnostics. [Validation](../v0.8.5/V0.8.5-EXTENDED-VALIDATION.en.md) documents 118 open field occurrences and unconfirmed variants. An MCP adapter remains an optional direction for clients without terminal access. No further version scope has been set.

## Visual and audio diagnostics v0.7.0

The stable release extends visual inspection and adds resource and audio reads. The [guide](../../VISUAL-AUDIO-DIAGNOSTICS.en.md) describes sampling limits, and [validation](../v0.7.0/V0.7.0-EXTENDED-VALIDATION.en.md) records measurements and responsiveness diagnostics. Further research may cover short-lived events and resource provenance.

## Automated testing v0.6.5 — stable release

The scope includes sequences, suites, assertions and safe save restoration. The [extended validation](../v0.6.5/V0.6.5-EXTENDED-VALIDATION.en.md) describes evidence, same-world reload detection and limitations. Follow-up research may cover more precise observation of short-lived events and long-term memory profiling.

## v0.6.0 diagnostics — stable release

Integration covers `DoStack` tracing, variable, NPC and journal observation, dialogue metadata and visual diagnostics. See the [integration matrix](../v0.6.0/V0.6.0-DIAGNOSTICS-PLAN.en.md) and [guide](../../SCRIPT-DIAGNOSTICS.en.md). The [validation report](../v0.6.0/V0.6.0-VALIDATION.en.md) contains game results and measurements. CodeMaster validation confirmed a chain of two switches, a trigger list and movers. Follow-up research may cover short states between samples and deeper event chains.

## Navigation v0.5.5

Release v0.5.5 includes the navigation controller. The [validation report](../v0.5.5/V0.5.5-NAVIGATION-VALIDATION.en.md)
confirms recovery after a physical stall. Switch approach behind an obstacle
had limited repeatability. Follow-up research includes narrow passages and
dynamic obstacles.

## Status after v0.5.0

The release has 80 commands and protocol 1. Movement, equipment and interactions were expanded, and six test profiles were added. The [matrix](../v0.5.0/V0.5.0-TEST-COVERAGE.en.md) records 157 PASS, 2 PARTIAL and 0 FAIL. Follow-up research includes BS_CASTING observation, broader API behavioral comparisons and performance measurements in other scenes. Defense remains experimental.

## Historical v0.4.0 reference point

Release v0.4.0 retains 79 API commands and protocol 1. Separate runtime artifacts on exact DLL `897E0102` cover 51 commands; mock routing checked 79/79 names but does not confirm that every command works in the engine. Confirmed scenarios and limits are in the [testbed report](../testbed/TESTBED-STATUS.en.md); detailed changes and historical experiments are in the [changelog](../../../CHANGELOG.en.md) and [release notes](../../../RELEASE-NOTES.en.md).

This backlog describes possible improvements for later versions. It does not change the v0.4.0 scope or release claims.

## Backlog

### Defensive combat

- Confirm a parry against a specific strike, a dodge, and a safe counterattack in a controlled test scene.
- Keep distinct the submission of `GAME_PARADE`/`EV_PARADE`, a momentary `CanParade` or `isDefending` observation, and actual damage avoidance.
- In prior attempts, hits often resolved after the guard window closed; `CanParade` and defending state were sometimes already false at damage time, and `combat.parry_effect` did not confirm mitigation. Extending the guard, changing delays, and limiting block attempts did not produce unambiguous evidence of a successful parry. Build SHAs and details remain in the changelog and testbed reports.
- Do not treat better remaining HP or combat completion alone as proof that defense worked.

### Lateral movement

- Investigate native `GAME_STRAFELEFT` and `GAME_STRAFERIGHT` input across AI states and configurations.
- The current `lateral_heading_forward` fallback temporarily sets a perpendicular heading, applies forward movement, and restores orientation; it physically moved the character in both directions. Native lateral input remains unconfirmed. In earlier tests, strafe input alone did not change X/Z position.

### NPC and AI diagnostics

- Expand safe sampled observations to cover target, task queue, behavior, perception, movement, dialogue, and combat changes.
- Current `world.npc_state_transition` events are detected during explicit `npc_inspect` reads; they may miss short-lived states and are not a continuous history. On v0.4.0, runtime confirmed a Xardas reading-substate change while action and routine stayed the same.
- Add representative journal and other AI-transition observations without unbounded per-frame polling.

### Events, triggers, and objects

- Expand event provenance and journal-transition coverage while preserving explicit filtering, bounded capacity, and dropped-entry counts.
- Test `zCCodeMaster` chains, CodeMaster callbacks, and other trigger classes in an isolated scenario, confirming the in-world effect. Touchplate `w2-v19` activating mover `EVT_XARDAS_SECRET_01` is confirmed; CodeMaster and other families are not.
- Add safe interactions with closed objects, including a positive key-use case. `lock_state` remains diagnostic; the API does not perform lockpicking.

### Navigation and failure handling

- Extend physical route tests to controlled obstacles, combat interruption, stalls, death and unconsciousness, and recovery after failure.
- A WayNet route describes a graph and does not guarantee traversability. The helper does not avoid obstacles. Death, unconsciousness and stalls are covered by fixtures but were not induced in live Gothic. A `player_dead` response, zero health, or observed unconsciousness must not count as route completion.

### Sequences, watcher, and performance

- Improve ambiguous outcomes when a mutating operation receives a cancellation signal but the API does not respond; no response does not establish whether the engine applied the change.
- Add an external log source to watcher sessions and characterize API behavior over longer loading transitions. On v0.4.0, the watcher classified loading correctly; one `ping` probe timed out before the API recovered.
- Extend measurements with FPS/frame time and a comparable no-plugin control during an active controller. Current benchmarks include short CPU/memory samples and local client latency with the file protocol.
- Add runtime evidence for remaining commands and engine variants without treating mock routing as Gothic confirmation.

## Follow-up principles

- Preserve protocol 1 backward compatibility, all existing commands, and disabled-by-default state-changing permissions.
- Keep evidence tied to the exact DLL SHA; do not carry results from an older build over to a newer one.
- Test in an isolated testbed, preserve user saves, and close only test processes started for the run.
- Use local symbol mappings and configuration for private scenarios; do not include private content in the public repository or packages.
