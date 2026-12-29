[🇵🇱 Polski](RELEASE-NOTES.md#polski-v111) | [🇬🇧 English](#english-v111)

<a id="english-v111"></a>

## v1.1.1 — stable maintenance release

**Windows x86 · native DLL 1.1.1 · protocol 1 · 97 commands**

A fix for mods with the Ikarus and LeGo script libraries. In v1.1.0 the game closed when starting the world or loading a save of such a mod, even with permissions disabled. The reason was a permanent hook of the script interpreter, which only `script_trace` needs.

The hook is now created only during a trace and does not disturb these libraries. Function tracing also works in mods. The commands, permissions and clients are unchanged, so replacing the DLL is enough. Tests confirmed GO3 and base Gothic II: Night of the Raven startup; one mod using Ikarus and LeGo 2.3.2 was tested, which does not imply universal compatibility with every mod.

[Download the Windows x86 package](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.1.1/ZenGinDevBridge-1.1.1-win32.zip) · [SHA-256 sums](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.1.1/SHA256SUMS-v1.1.1.txt)

[Cause and test report](docs/V1.1.1-PARSER-COMPATIBILITY.en.md) · [Changelog](CHANGELOG.en.md)

<a id="english-v110"></a>

## v1.1.0 — stable release

**Windows x86 · native DLL 1.1.0 · protocol 1 · 97 commands**

An agent can perform the basic actions of a player without a keyboard. The hero searches bodies and chests, reads and closes letters, maps and books, uses lockpicks, returns from an animal transformation, finishes off unconscious characters, sneaks, and loads a save after death. Mod authors read the time, weather, daily routine, full inventory and attitude of NPCs, item properties, game options and dialogue conditions.

Existing protocol 1 clients work unchanged. The new refusals need attention: `npc_interact` for bodies, interactions with a ready weapon, movement with an open window, and the game menu over an open chest or letter. `inventory_equip` no longer takes off an equipped item.

The new permission `allow_script_conditions` is off by default. It allows checking dialogue conditions, which runs scripts of the mod.

[Download Windows x86 package](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.1.0/ZenGinDevBridge-1.1.0-win32.zip) · [SHA-256 sums](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.1.0/SHA256SUMS-v1.1.0.txt)

[Commands](docs/API.en.md#commands-added-in-v110) · [Test report](docs/V1.1.0-IMPLEMENTATION-REPORT.en.md) · [Mechanics matrix](docs/V1.1.0-FEATURE-MATRIX.en.md) · [Changelog](CHANGELOG.en.md)

<a id="english-v100"></a>

## v1.0.0 — Stable Release

**Windows x86 · native DLL 1.0.0 · protocol 1 · 85 commands**

[Download package](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.0.0/ZenGinDevBridge-1.0.0-win32.zip) · [SHA-256 sums](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v1.0.0/SHA256SUMS-v1.0.0.txt)

A stabilization release after an independent audit. It adds no commands and changes neither the combat tactics nor the navigation algorithms. It removes defects through which a state change could run twice or the client could take an unknown outcome for a confirmed one. Potions and food now work as in the game inventory, and a conversation no longer freezes after a trade.

Existing protocol 1 clients work without changes. Two things may need attention: `vob_id` handles also become invalid after a loaded save and a restart of the game, and every refusal now has an `error_code`.

[Register of fixes](docs/archive/v1.0.0/V1.0.0-STABILIZATION.en.md) · [Validation and limitations](docs/archive/v1.0.0/V1.0.0-VALIDATION.en.md) · [Independent audit](docs/archive/v1.0.0/V1.0.0-FINAL-AUDIT.en.md) · [Changelog](CHANGELOG.en.md)

<a id="english-v095"></a>

## v0.9.5 — stable release

**Windows x86 · native DLL 0.9.5 · protocol 1 · 85 commands**

The hero can fight alone: `combat_engage` with `tactics:"autonomous"` attacks, parries, jumps back and counterattacks, and also shoots a bow and a crossbow and casts spells. The game engine resolves all hits. It requires `allow_combat_control:true` and the game window in the foreground. The existing modes are unchanged.

In the frozen matrix the hero won 100 of 100 basic fights, against 67 with v0.9.0, and took 85% less damage. It won 18 of 20 fights that are uneven on purpose. The version completed a 70-minute stability test. [Validation and limitations](docs/archive/v0.9.5/V0.9.5-COMBAT-VALIDATION.en.md) · [Guide](docs/AUTONOMOUS-COMBAT.en.md)

A win is not guaranteed. The tests ran on one computer, in the NEWWORLD world, and of the spells only the firebolt and the icebolt were checked. Trade was not tested.

DLL SHA-256 `2D9B68A25F7DF890DE50505412C6C390F11FB7945CD902B3B98BDC537DC63D4F`.

[ZIP](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.9.5/ZenGinDevBridge-0.9.5-win32.zip) · [SHA-256 sums](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.9.5/SHA256SUMS-v0.9.5.txt)

<a id="english-v090"></a>

## v0.9.0 — stable release

**Windows x86 · native DLL 0.9.0 · protocol 1 · 85 commands**

Autonomous navigation combines the WayNet with local search. It goes around moving characters, opens doors for which the hero has a key, and safely refuses unreachable goals. It requires `allow_player_control:true`, and opening doors also requires `allow_world_interactions`. Ledge climbing is experimental.

The version passed 178 of 187 cases in the frozen matrix, and v0.8.5 passed 138. It completed a 66-minute stability session. Ladders, jumps across gaps and moving platforms remain out of scope. [Validation and limitations](docs/archive/v0.9.0/V0.9.0-NAVIGATION-VALIDATION.en.md) · [Guide](docs/NAVIGATION.en.md)

Trade was not tested in this version, and its code has not changed since v0.8.5. A frame-time impact below 2% has no formal confirmation. The tests ran on one computer, in the NEWWORLD world.

Known problems: `inventory_use` does not consume the healing potion, the same as in v0.8.5. The process handle count grows by three on every world load, and the cause was not established. At a cramped start, detour selection can take over ten seconds.

[ZIP](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.9.0/ZenGinDevBridge-0.9.0-win32.zip) · [Checksums](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.9.0/SHA256SUMS-v0.9.0.txt)

DLL SHA-256 `6FD3889BD125E0643014FCB26A60083073908C4D59EFB3D023D1670EBF161CDD`. The checksum file gives the ZIP hash.

<a id="english-v085"></a>

## v0.8.5 — stable release

**Windows x86 · distribution 0.8.5 · native DLL 0.8.0 · protocol 1 · 85 commands**

The 85-command catalog, JSON schemas, CI contract checks and installation diagnostics simplify integration. An agent guide and Python, PowerShell and JSON examples were added. The native DLL is identical to v0.8.0.

Gothic II received calls to 85 commands. 53 returned a successful response and 45 had controlled rejections, with some overlap. Not all effects and variants were confirmed. The new-user test passed. P2 includes 118 open response field occurrences and unconfirmed variants. The MCP adapter remains outside scope as P3.

[Report](docs/archive/v0.8.5/V0.8.5-EXTENDED-VALIDATION.en.md) · [Matrix](docs/archive/v0.8.5/V0.8.5-API-MATRIX.en.md) · [ZIP](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.8.5/ZenGinDevBridge-0.8.5-win32.zip) · [Checksums](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.8.5/SHA256SUMS-v0.8.5.txt)

DLL SHA-256 `B6EAED634E0B3DF07DFB5E8752F6E9169AA7B17349DA65ACBC72051F15E2BE42` · ZIP `81C4438DD39821399A83D4A014B86B51747A3415058D199D16A04762C29D68BD`.

<a id="english-v080"></a>
## v0.8.0 — stable release

Report comparison, run aggregation, checkpoints and replay with baseline restoration have been extended. The tools use 85 API commands and protocol 1. Checkpoints resume verified reads only. Replay cannot guarantee identical AI behavior or full world state. [Guide](docs/ADVANCED-TESTING.en.md) · [Validation](docs/archive/v0.8.0/V0.8.0-VALIDATION.en.md) · [Extended validation](docs/archive/v0.8.0/V0.8.0-EXTENDED-VALIDATION.en.md)

Validation covered two sessions of 31 trials each, with 30 PASS and one intentional FAIL per session. P2/P3 limitations remain, including variable IPC latency and partial runtime evidence for separate entries of the same item instance.

<a id="english-v070"></a>
## v0.7.0 — stable release

**Windows x86 · protocol 1 · 85 API commands**

Model, animation, texture, material, effect, light and camera projection inspection has been extended. The new `audio_diagnostics` and `resource_diagnostics` commands provide active audio and music samples and VDFS resource availability. The monitor supports bounded audiovisual observation and automated diagnostic scenarios.

Independent save-slot baseline fingerprints were corrected. Ambiguous item drops are guarded after a confirmed engine access violation. A local hook, pump and IPC worker snapshot helps diagnose loss of responsiveness.

The previous 83 commands are retained. Six linked visual and dialogue runs and about 20 minutes of measurements were confirmed in game. The long phase averaged 16.6357 ms per frame, with no material frame-pacing regression in the measured conditions. Sampling can miss brief events. Full visibility, audibility and recovery from an arbitrary hang remain unconfirmed. A single cause for all historical window shrinking cases was not established.

[Guide](docs/VISUAL-AUDIO-DIAGNOSTICS.en.md) · [Validation](docs/archive/v0.7.0/V0.7.0-EXTENDED-VALIDATION.en.md) · [ZIP](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.7.0/ZenGinDevBridge-0.7.0-win32.zip) · [Checksums](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.7.0/SHA256SUMS-v0.7.0.txt)

DLL SHA-256 `40A14896D5B67314096A58848BA0CEA2A6DCD002C9B1EA46D6020BF285DC591C` · ZIP `E34B3C5FA17D2F96AF8DC84B8175B7EDCD0D1D5CEFF1C28D3F44D937C9BBE8B8`.

<a id="english-v065"></a>
## v0.6.5 — stable release

**Windows x86 · protocol 1 · 83 API commands**

- Repeatable sequences and test suites with assertions, bounded waiting, cancellation and baseline save restoration.
- Extended guild setup and writable global Daedalus values. State-changing operations require explicit consent.
- The [extended validation](docs/archive/v0.6.5/V0.6.5-EXTENDED-VALIDATION.en.md) separates game results from automated tests. Restoring individual values does not guarantee restoration of the entire story.

[ZIP](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.6.5/ZenGinDevBridge-0.6.5-win32.zip) · [Checksums](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.6.5/SHA256SUMS-v0.6.5.txt)

B9 DLL SHA-256 `8DC0BA8DFDC41AC3EF7354D2F74157A08A1226F2598728CED1DA7DEEB8C1148D`.

---

<a id="english-v060"></a>
## v0.6.0 — stable release

**Windows x86 · protocol 1 · 83 API commands**

- `script_trace` traces Daedalus calls with a bounded buffer and filters. `visual_diagnostics` provides inspection and bounded object scanning.
- `monitor` observes variables, array elements, NPC states and the journal. Dialogue metadata and the quest diagnostics workflow were extended.
- Events include observed state and variable changes and CodeMaster, trigger and mover callbacks. Unordered CodeMaster slot readout, exit confirmation and handle management were corrected.
- Earlier combat and navigation features are retained. State-changing operations require permissions that are disabled by default.

The [extended validation report](docs/archive/v0.6.0/V0.6.0-EXTENDED-VALIDATION.en.md) distinguishes evidence from each DLL. Gothic II confirmed two CodeMaster inputs, the target list and both movers. The full farm scenario effect was not confirmed. Sampling can miss short states, dialogue inspection does not execute conditions, and API comparisons cover selected runtime behaviors.

[ZIP](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.6.0/ZenGinDevBridge-0.6.0-win32.zip) · [Checksums](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.6.0/SHA256SUMS-v0.6.0.txt)

SHA-256 DLL `C1F52CE7AFEED750115BC4783FC9109B0E3E49879B293003ACA62E1C5CB8D16B`.

<a id="english-v055"></a>
# ZenGin DevBridge v0.5.5

**Stable release · Windows x86 · protocol 1 · 81 API commands**

The `player_navigate` command supports WayNet routes, local obstacle avoidance,
following and object approaches. Protocol 1 retains the previous 80 commands
and adds one, for 81 in total. Player control is disabled by default.

The [validation report](docs/archive/v0.5.5/V0.5.5-NAVIGATION-VALIDATION.en.md) records 20 PASS
and 1 PARTIAL. Two of three switch approaches completed the interaction.
The third safely released input. The controller cannot find every route.
See the [navigation guide](docs/NAVIGATION.en.md) for details.

The x86 DLL has SHA-256 `AC764E066859B41EBBDBA48E8551F4FB2BB7B69367DC9E881048D5EA5D25EAA6`.
[ZIP](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.5.5/ZenGinDevBridge-0.5.5-win32.zip) · [Checksums](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.5.5/SHA256SUMS-v0.5.5.txt)

---

[🇵🇱 Polski](RELEASE-NOTES.md) | [🇬🇧 English](#english-v050)

<a id="english-v050"></a>
# ZenGin DevBridge v0.5.0

**Stable release · Windows x86 · protocol 1 · 80 API commands**

## What's new

- Expanded movement, swimming, diving, surfacing, ledge pull-ups and ladders.
- Bow, crossbow, rune and scroll support, with ammunition, mana and effect observations.
- Teacher interactions, skill training, smithing, alchemy and unlocking.
- Expanded world interactions and movement diagnostics.
- The default-off test_setup command and six character profiles. The 79 existing names and protocol 1 are retained.
- The v0.4.5 combat controller is retained. Defense, parries and dodges remain experimental.

## Validation and limitations

The matrix covers 159 requirements, including 157 PASS, 2 PARTIAL and 0 FAIL. Evidence comes from B5 and focused B6 trials. Spell effects and mana use were confirmed, but BS_CASTING was not captured. 78 v0.4.5 and B6 requests were compared, including rejections and validation. Full equivalence of all behaviors remains unconfirmed. Short benchmarks showed similar frame times, slightly higher B6 IPC handling cost and variable client latency.

[Matrix](docs/archive/v0.5.0/V0.5.0-TEST-COVERAGE.en.md) · [Validation](docs/archive/v0.5.0/V0.5.0-RUNTIME-VALIDATION.en.md) · [Installation](README.en.md#quick-start) · [ZIP](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.5.0/ZenGinDevBridge-0.5.0-win32.zip) · [Checksums](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.5.0/SHA256SUMS-v0.5.0.txt)

SHA-256 of B6 DLL CE7D0EED7F54734DC81345C89FFB8E678A468D7C7874E8157F5402C0C406DDA2.

---

[🇵🇱 Polski](RELEASE-NOTES.md) | [🇬🇧 English](#english-v045)
<a id="english-v045"></a>
# ZenGin DevBridge v0.4.5

**Public release · Windows x86 · protocol 1 · 79 API commands**

## Changes

- The adaptive controller supports groups, target changes, recovery of initiative and basic defensive actions. Legacy mode remains available.
- Damage, combat-state and plugin timing observations were expanded. File operations moved off the game thread while ZenGin calls remain on it.
- Situation evaluation resumes sooner after a dodge request, and duel completion is distinguished from group combat.
- All 79 v0.4.0 command names and protocol 1 are retained. New diagnostic fields are additive response fields.

## Limitations

Adaptive is experimental. Blocking, parrying and dodging depend on animation state and have not been confirmed in every situation. Navigation depends on world geometry and WayNet. Native strafing remains unconfirmed and a fallback is available. Test results apply to the specified builds and conditions.

## v0.4.5 results and limitations

The DLL identified below was tested in isolated Gothic II. Controlled groups of two and three mortal bandits were defeated twice each. A 25 s limit stopped three-opponent fights after two defeats, while a 45 s limit allowed both trials to finish. These trials used controlled scene preparation.

A strong mortal NPC produced mixed results. With a 300 HP, 60 strength hero, one trial won and another ended with `no_progress`. Two further attempts were blocked by game state. Reliable success against strong NPCs has not been established.

Blocking, parrying and dodging remain experimental. Reliable behavior has not been established. Navigation depends on geometry and WayNet, and native strafing remains unconfirmed. No `weapon_not_ready` was observed in recorded decisions. See the [testbed report](docs/archive/testbed/TESTBED-STATUS.en.md) for details.
## Release build

x86 Release DLL SHA-256 `FC889DF90B0ADA0A8315AD0110D08CB48B45D33A9062273396E742A68535CD1D`. Installation and configuration are described in [README.en.md](README.en.md). Remaining work is listed in the [roadmap](docs/ROADMAP.en.md).

---
[🇵🇱 Polski](RELEASE-NOTES.md#polski-v040) | [🇬🇧 English](RELEASE-NOTES.en.md#english-v040)

<a id="english-v040"></a>
# ZenGin DevBridge v0.4.0

**Public release · Windows x86 · protocol 1 · 79 API commands**

## Scope

- Retained all 57 v0.3.0 commands and added 22: `combat_state`, `damage_history`, `weapon_draw`, `weapon_sheath`, `combat_attack`, `combat_block`, `combat_dodge`, `combat_engage`, `combat_status`, `combat_cancel`, `inventory_equip`, `inventory_unequip`, `item_drop`, `trade_state`, `trade_items`, `trade_transfer`, `trade_commit`, `trade_cancel`, `mob_inspect`, `lock_state`, `trigger_search`, and `trigger_inspect`.
- Added a bounded local test-sequence runner and four generic fixtures. Mutating sequences require `-AllowMutations`; their steps cannot be automatically retried; assertions and conditions distinguish a tested-feature failure from a transport problem.
- Added `Invoke-DevBridgeRoute.ps1`, which combines a WayNet route with successive `player_walk_to` attempts, and passive `Watch-DevBridgeSession.ps1` monitoring for a selected process and plugin marker.
- The event buffer now reports the `oCNpc::OnDamage` hook, combat input attempts/results, and sampled inventory and equipment changes. Capacity is 32–2048 entries, default 256.
- New state-changing operations are gated by the disabled-by-default `allow_combat_control` or existing `allow_world_interactions` setting.

## Release verification — 897E0102

- Current x86 Release DLL `897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770`; build exited 0. The API remains at 79 commands, protocol 1. Protocol mocks route all 79 names but do not prove semantic execution of every command.
- In isolated Gothic, the combat controller defeated `YGOBBO_GREEN`: target HP 20→0, four confirmed damage events, five attempts, player HP 40/40 and `input_released:true`. Controller cancellation passed 6/6 before attacking; a separate 5-second timeout ended as `timed_out` and released control. Parrying and dodging remain experimental.
- Trade on this DLL: Orlan buy/sell sequence passed 23/23 with both transactions committed. A separate test confirmed `trade_cancel`, arrow-purchase rollback, restored gold, and `trade.transfer_rollback` with `confirmed:true`. A further transfer without reopening the closed view was rejected; this is not evidence that trade remains active after cancel. Equipment passed 7/7 (15,894 ms); drop/pickup passed 5/5 (18,296 ms, found as `w2-v2`, inventory 1→0→1).
- Route to the touchplate passed all 23/23 segments, 9,430.636 units, 78,214 ms; no teleportation was used, and every segment reported `target_reached` and `input_released:true`. A separate healthy route passed 4/4. Interaction with `w2-v19` activated mover `EVT_XARDAS_SECRET_01` from `closed` to `open`, keyframe 0→1; mob/mover callbacks were recorded. An auxiliary attempt with an 8-second budget ended with `movement_timeout` on the last segment and released input. That budget was too short for this path and is not evidence of a completed segment.
- Lateral fallback on the same exact DLL moved the player left 129.107 units (signed lateral projection −128.916) and right 127.883 (+127.693), with 250 ms per direction. `lateral_heading_forward` returned restored orientation, released input, a matching world and 40/40 HP in both directions; the follow-up ping passed. Native `GAME_STRAFELEFT/RIGHT` input remains unconfirmed.
- Five Xardas samples produced four filterable substate-transition events; action and routine stayed constant, so this is not full dynamic-AI diagnostics. Event filtering returned the expected records; the 32-entry ring reported `overflow:true`, `dropped_total:54`. Two watcher runtimes on this DLL confirmed API probes, process exit and loading: the slot-10 load session had 23 rows (14 running, 8 loading/transition, 1 exit); one ping probe timed out after 6,264 ms, then the API responded again and `save_status` confirmed loading after 20,024 ms. A timeout during loading does not confirm a game hang. No external live-log source was supplied, and CodeMaster/other trigger families were not activated.
- Route-helper validation passed 8/8; watcher and sequence-runner mocks passed. Runtime `-CancelFile` passed on a read-only sequence, and a separate ping passed after cancellation. Death/stuck/unconscious route cases are fixtures, not failures induced in Gothic.
- Idle benchmark against the no-plugin control: two fresh runs per configuration, with the same 15-second warmup and 15-second sample. Average Gothic CPU was 3.23% without the plugin and 2.78% with DLL 897E0102 (−0.44 pp; this short sample should not be read as a load reduction). Average private memory was about 207.7 MiB without the plugin and 213.0 MiB with the plugin (+5.3 MiB). FPS and frame time were unavailable.
- Read/event phase on the same DLL: 45 read-only calls and 45 with event recording, 90/90 successful; median client call 1,188/1,174 ms, p95 3,879–5,946 ms, throughput 0.51–0.63/s. Timings include launching the PowerShell client and file protocol, not only the plugin. Game CPU was 2.08%/1.84%; capacity-256 buffer had one event and no drops.
- Active-controller phase on the exact DLL: actual `combat_engage` defeated `YGOBBO_GREEN` (20→0 HP, four confirmed hits, seven attempts, hero HP 40/40, control released), with 23 `combat_status` reads. The 33.096-second window used 8.71% of logical processors; working set was 463.4–471.1 MiB; private memory 465.5–475.2 MiB; 39 threads and up to 44,942 handles. This is one measurement in a loaded game world, with no no-plugin fight control.
- Benchmark cleanup restored the current-save copies from owned slot 10 after their matching pre-test SHA-256 values were confirmed; all 66 files retained the expected hashes. Baseline DLL/config/System DLL were restored and the owned process closed.
- Runtime and performance results apply only to this DLL. The final release package has 43 entries, its manifest validates every file hash, and this exact archive was installed in isolated Gothic: the packaged DLL hash matched, all 10 packaged PowerShell scripts and 10 sequence JSON files parsed, the diagnostic sequence passed `-ValidateOnly`, and the game returned `ping`, `MENU_MAIN`, and a follow-up `ping` with mutating permissions disabled. The package was published as v0.4.0; it was not deployed to GO3 or GO3 DEV.

## Historical verification details from earlier builds

The following entries preserve pre-publication checkpoint status. References to local or unpublished candidates apply only to those historical builds.

- Previous local x86 Release candidate: build `57170021`, SHA-256 `57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4`. The following results remain assigned to their stated builds, not to the current `897E0102` DLL.
- On the same exact DLL, equipment-change.pl.json passed 7/7 in 15,371 ms, confirming equip/draw/sheath/unequip and the final state. The local drop/pickup sequence passed 5/5 in 12,997 ms: one dagger was dropped (inventory 1→0), found as VOb w2-v2 at distance 107.300, then picked up (0→1), as confirmed by inventory reads. Search returned the expected item but was truncated after 22,144 of 23,695 nodes; it does not prove a complete world scan. All 60 save hashes were retained and no save was issued. The DLL and API command count did not change.
- On this exact DLL, Orlan's actual trade sequence passed 23/23 steps in 58,547 ms. The dagger sale was committed (inventory 1→0, gold 0→1), then one arrow was purchased (NPC stock 21→20, inventory 0→1, gold 1→0); `trade.transaction_confirmed`, a final read showing one arrow, and a follow-up ping confirmed the result. Owned slot 10 and all 60 existing saves remained unchanged. `oCNpc::BeamTo` (18,512.807 units) was used only to position the test setup near Orlan; the conversation and transactions followed the normal game path. This does not prove trade behavior for every merchant configuration.
- On exact DLL `57170021`, a real Gothic route `NW_XARDAS_TOWER_04`→`NW_XARDAS_TOWER_PATH_01` completed all 4/4 segments. After the client change, it ran without overriding `DurationMs`: 3,583.468 units of movement, 38,059 ms, final segment 10,940 ms, HP 40/40, all input released. An earlier attempt with 8,000 ms on the same route stopped on the final segment with `movement_timeout`, 514.589 units from the target; at 15,000 ms the first controlled run's final segment took 11,022 ms. Automated route-helper validation passed 7/7. Event filtering, capacity-32 overflow (7 dropped, 32 retained), search for 130 triggers/2 movers, Xardas inspection, and passive trigger/mover inspections worked. No trigger/mover activation or AI transition was confirmed. This is the current-build evidence; trade, CodeMaster, and other runtime results below are explicitly attributed to earlier builds `8D79A7F7` or `6DAC53FE`.
- On the earlier build `8D79A7F7`, passive CodeMaster inspection in Gothic returned three configured switches with resolved VOb references, activation count 0, a correct event filter, and overflow of 7 records at capacity 32. No trigger or mover was activated. Orlan's trade sequence on that SHA passed 23/23 in 55,243 ms: the dagger sale changed inventory 1→0 and gold 0→1; the arrow purchase changed NPC stock 21→20, inventory 0→1, and gold 1→0; a transaction event and follow-up ping confirmed the result. The other runtime results below are for build `6DAC53FE` and are not attributed to the current SHA.
- Actual B/F runtime on test slot 10: the Orlan sequence passed 23/23 (69,111 ms); dagger sale committed (inventory 1→0, gold 0→1), arrow purchase committed (NPC stock 21→20, player 0→1, gold 1→0). `dialogue_advance` processed one AI frame, released input, and confirmed a text change. Separate runs on this DLL confirmed `item_drop`/`item_pickup` 1→0→1 and the 7/7 equip/draw/sheath/unequip cycle. No game save was changed.
- Actual E runtime: an 18/18 WayNet route reached the touchplate, normal `GAME_ACTION` interaction confirmed switch state 0/0→1/1, and its linked mover completed `closed`→`open`, keyframe 0→1. One `world.mover_callback` was recorded; `world.trigger_callback` did not occur in this scenario, and CodeMaster hooks are not considered runtime-confirmed.
- Actual G runtime: one multi-segment request reached 4/4 targets, with a player-state check after every segment; total movement was 3,478.447 units, without teleportation, damage, or combat. Route death-detection helper validation passed 3/3 (simulated death branches plus a healthy case).
- Actual D/C runtime: exact-type filtering and a capacity-32 event buffer were confirmed; after overflow, 32 entries remained, `dropped_total:44`, `overflow:true`. Two Xardas reads 9.5 s apart on this SHA showed a substate change from `(0) Ref:3` to `(9) Ref:3`, while action `ZS_READ_BOOKSTAND` remained constant and all 15 registered perception callbacks remained present. This confirms an observed state change within that routine, not a full AI history or target-perception history.
- Actual I/H runtime: fallback strafing moved the player 212.278 units left and 212.021 right; direction was correct, orientation restored, and input released. The watcher recorded 6 process samples, 6/6 correlated pings, and `exit_observed`. Lateral motion uses a heading/walk fallback; this does not confirm native `GAME_STRAFELEFT/RIGHT` input.
- Automated checks on current source: routing of 79/79 command names, mock 8/8 groups, sequence-runner validation, and route-helper validation passed; these do not constitute semantic execution of all commands in the engine. A controller-timeout sequence on 6DAC passed 5/5, with input release, a post-check, and a follow-up ping. A separate v0.3.0 runtime compatibility regression on 6DAC passed 7/7 checks: `ping`, `vob`, `raycast`, `raycast_batch`, `surface_grid`, `camera_get`, and `camera_restore`.
- No comparable benchmark was taken for this DLL. The existing local ZIP contains an older DLL and is not a verified package for `57170021`. The candidate is unpublished.

## Historical results — build 72DABD

- Historical local Windows x86 DLL build 72DABD: SHA-256 `72DABDDF982F1CD277BAD4E40D3E4CEB6A0F150433157440F154A6CE280BE303`.

On historical DLL 72DABD, SHA-256 72DABDDF982F1CD277BAD4E40D3E4CEB6A0F150433157440F154A6CE280BE303, isolated controller runtime defeated YGOBBO_GREEN: four confirmed OnDamage events of 5 HP reduced the target from 20 to 0 HP. The run recorded 5 attack attempts, reason:target_dead, 5,662 ms, player health 40/40, input_released:true, and a working follow-up ping. This run made no block attempt. The event buffer returned IDs 1–22 at capacity 512, dropped_total:0, overflow:false.
A separate guard test on earlier DLL 75065B363D216C4F2DBF628E4E42A69C35FD91D2821D037D3AF5F83D39EEC792 started at close range: it submitted 47 GAME_PARADE pulses and 47 EV_PARADE messages, observed 382 target attack frames while defending and 276 within guard range, and the player stayed at 40/40 HP. No hit was recorded as resolving during defense, so this shows state overlap but does not confirm damage reduction. A separate close-start guard test was run on 72DABD: 0 attack attempts, 2 block attempts, 12 GAME_PARADE pulses and 12 EV_PARADE messages, with 185 target attack frames while defending and 143 within guard range. During the second attempt, move 13 occurred at distance 135.3 with player_defending:true; player HP remained 40/40, but no hit or HP change was recorded, and the controller ended as no_progress after 12,058 ms. Input was released and the next ping succeeded. The block effect remains unresolved.
- The last mock before the AI-frame observation hook changed passed routing for all 79 names and selected checks for payloads, JSON types, slot confirmation, deadlines, and cancellation. The mock has not been rerun since that hook change. Backward-compatibility, client-lock, runner-validation, watcher, and snapshot-comparison tests passed in earlier runs. The seven-step read-only `diagnostic-smoke.json` sequence passed in running Gothic.
- This is not semantic execution of all 79 commands in the engine. The diagnostic sequence checked `ping`, `game_state`, `player_state`, `npc_search`, `combat_state`, `trigger_search`, and `trade_state`, among other response assertions.
- An earlier `combat_engage` test against Sheep (`target_vob_id` `w2-v11`) ended with `no_progress`, made 0 attack attempts, and dealt no damage; the player had no equipped weapon and remained at 40/40 HP. On build 46A467 in isolated Gothic (NEWWORLD, owned slot 10, dagger equipped and drawn), `combat_engage` defeated `YGOBBO_GREEN` in 3,602 ms: three `oCNpc::OnDamage` hits lowered target HP 20→15→10→0; result `completed`, `reason=target_dead`, `dead:true`, `input_released:true`, player 40→40 HP and no damage received. A second run on the same build stopped before defeating the target with `minimum_player_health_reached` (target 20→5, player 40→25, 15 attack attempts, 3 hits, input released); the Goblin dealt a further 5 HP after the controller finished. Five observations of defending state did not coincide with any hit resolving as `victim_defending_at_resolution:true`; the successful run did not attempt a block.
- On the earlier build 1108FAC1, `combat_engage` reported `waiting_for_player_recovery` in 3 of 20 status reads, then resumed and defeated the target after 10,198 ms: four 5 HP hits in six attempts; `reason=target_dead`, 118 AI frames, player at 40/40 HP, and `input_released:true`.
- An earlier route-helper test on build 019F6C38 planned three waypoints. The approach to the start waypoint ended with `movement_stalled` after 3,832 ms and 279 AI frames; the player moved 1,308.903 units, remained 824.239 units from the target, and reported `input_released:true`. A later read showed the player dead (0/40 HP) after an attack by `YGOBBO_GREEN`. The test was not repeated in this dangerous area.
- On earlier DLL 50550C81, `combat_engage` defeated the target after 6,991 ms: four hits in four attempts, 100 AI frames, HP 20→0; the player ended at 40/40 HP, took no damage, and input was released. `waiting_for_player_recovery` appeared in 1/15 samples. Historical build D3941B21 processed direct `combat_block` as `GAME_PARADE` but did not observe a defending state; a later hit resolved with `victim_defending_at_resolution:false`. On earlier DLL 5AD6FBB1, the controller dealt 5 HP to the Goblin (20→15), submitted 25 `EV_PARADE` messages, and observed `isDefending` for 160 frames; the opponent did not hit during that guard. Historical DLL 57514702 detected PREHIT: at 160.979 units the player was outside the 160-unit guard limit; 126 ms later, at 148.414, the `before_engine_ai` hook sent 11 `EV_PARADE` messages; `isDefending/PARADE` lasted 177 frames with no hit resolving during the guard. The controller made 1 attempt and landed 0 hits; Goblin remained at 20/20 HP, player at 40/40 HP. It ended after 4,648 ms with `max_attack_attempts` and `input_released:true`; a later `ping` succeeded. That build confirms early detection, submission, and a defending state, but not damage reduction or defeat. Avoiding a specific attack remains unconfirmed. Equipment, trade, locks, triggers, and buffer overflow have not been retested on that build; no comparable benchmark was taken. Earlier builds provide partial runtime confirmation for equipment and trade. Sale rollback requires enough player gold for the reverse transfer. There is no lockpick action; direct trigger activation is not implemented.
- In the latest combat run, all 66 isolated testbed save files retained their SHA-256 values; none was created, overwritten, or deleted. The testbed was restored to its baseline DLL and configuration, with no active process.

## Known limitations

- The combat controller is a bounded state machine, not an autonomous player. It does not create or select weapons, pathfind, automatically dodge, and may finish without an attack attempt.
- `trade_state` reports the active trade view; dedicated commands list rows, stage a transfer, commit it, or attempt to roll it back. Rollback requires the reverse transfer to be possible. `lock_state` does not reveal the lockpick sequence or open the lock. `mob_inspect` is diagnostic.
- `trigger_search` and `trigger_inspect` are passive. Activation history and dynamic script links are unavailable.
- `oCNpc::OnDamage` events confirm HP loss, while other categories are sampled or describe a submitted request; absence of an event does not prove that nothing happened.
- The route helper inherits `player_walk_to` limitations: it does not avoid obstacles or threats, and a graph route does not prove physical traversability. A historical attempt on build `019F6C38` ended with the player dying; the healthy 4/4 route on `57170021` did not test death, stuck movement, or obstacles.
- The final DLL was measured in two no-plugin/plugged idle repetitions, read/event phases, and one active-controller run. FPS/frame time were unavailable, and the active fight has no no-plugin control. Short CPU values are noisy; client latency includes the file protocol.

## Release files

- [Download the Windows x86 package](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.4.0/ZenGinDevBridge-0.4.0-win32.zip).
- [Download the SHA-256 checksums](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.4.0/SHA256SUMS-v0.4.0.txt) or [open the release page](https://github.com/Scammers7531/ZenGin-DevBridge/releases/tag/v0.4.0).
- [Follow-up backlog](docs/ROADMAP.en.md).
- This release has not been deployed to GO3 or GO3 DEV.

---

# Historical public release v0.3.0

**Pre-release · Windows x86 · protocol 1**

## Changes

- The API grew from 31 to 57 commands while preserving existing request formats and protocol 1.
- New areas include game state and menus, safe save inspection and operations, dialogue and its history, world and inventory interactions, and a bounded runtime event buffer.
- State-changing operations require separate permissions, disabled by default. Loading and overwriting saves require slot confirmation.
- The package contains all 29 required files: the DLL, PowerShell client, PL/EN documentation, utility scripts, and all license notices. The game, testbed, and test saves are not included.

## Verification

- SHA-256 of the verified DLL: `8B7D9904828F206A2895F5B6B423F59D9025E41A91207612EB29261F863539DA`. It was not rebuilt for release preparation.
- The DLL ran in isolated Gothic II 2.6 (fix) with Union 1.0M. The bundled client confirmed communication and `ping` reporting version `0.3.0` and protocol `1`; checks covered menus, operations on test-owned saves, a conversation with Xardas, and control restoration after dialogue.
- The bed interaction used ordinary `GAME_ACTION` input through the player AI hook. Diagnostics confirmed a body-state change and binding to the object; the sleep-choice menu is currently classified as a view associated with `PC_HERO`.
- The automated client and mock-routing test passed all 57 command names, payload fields, JSON types, slot confirmation, deadline, cancellation, and a subsequent `ping`. This is not semantic execution of all 57 commands in the engine. Seven client compatibility checks and the client-lock concurrency test also passed.
- A 22-segment WayNet route was tested on earlier DLL 0A74; it was not repeated on the final DLL. No benchmark was taken for the final build.

## Limitations

- Lateral control remains experimental. `player_walk_to` does not avoid obstacles; a computed route or completed request alone does not confirm traversability.
- Dialogue detection does not yet reliably distinguish the sleep-choice view from an NPC dialogue view.
- Event support is partial: the buffer reports observed world, player, pause, menu, dialogue, save/load changes, and interaction attempts. It does not reliably track all NPC deaths and damage, triggers, mover changes, or journal changes.
- Scans have bounded time budgets, mover inspection is passive, and non-empty VOb hierarchies were not confirmed in the tested scene.
- Earlier performance samples describe older DLLs and do not characterize v0.3.0.

## Release files

- [Download the Windows x86 package](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.3.0/ZenGinDevBridge-0.3.0-win32.zip)
- [SHA-256 checksums](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.3.0/SHA256SUMS-v0.3.0.txt)
- [v0.3.0 release page](https://github.com/Scammers7531/ZenGin-DevBridge/releases/tag/v0.3.0)
