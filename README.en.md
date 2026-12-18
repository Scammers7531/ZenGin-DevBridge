[🇵🇱 Polski](README.md) | [🇬🇧 English](README.en.md)

# ZenGin DevBridge

A local diagnostics and automation plugin for **Gothic II: Night of the Raven (x86)**. It exposes live ZenGin engine data through Union API so modders, scripts and AI agents can inspect the game world and run controlled gameplay tests. Communication uses local JSON files; the plugin opens no network listener and sends no telemetry.

**Latest release: v0.4.5 (Latest) · Windows x86 · protocol 1 · 79 API commands · MIT license.**

Release v0.4.5 preserves all 79 v0.4.0 commands. State-changing operations require separate permissions, disabled by default.

[Download v0.4.5 ZIP](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.4.5/ZenGinDevBridge-0.4.5-win32.zip) · [Release notes](https://github.com/Scammers7531/ZenGin-DevBridge/releases/tag/v0.4.5) · [ZIP SHA-256](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.4.5/SHA256SUMS-v0.4.5.txt)

## v0.5.0 development

The local candidate adds default-off test setup and character profiles. Protocol 1 remains in use with 80 API commands. See the [v0.5.0 coverage matrix](docs/V0.5.0-TEST-COVERAGE.en.md) for current evidence, DLL hashes and limitations. The [historical validation](docs/V0.5.0-RUNTIME-VALIDATION.en.md) retains earlier DLL results. See [test setup](docs/TEST-SETUP.en.md) for configuration.

## v0.4.5

The release retains protocol 1 and 79 API commands. It develops combat control, execution timing diagnostics and target changes. Adaptive mode remains experimental. Effective defense and dodges are not guaranteed. See [RELEASE-NOTES.en.md](RELEASE-NOTES.en.md) for details and limitations.

## Capabilities

| Area | What it provides |
| --- | --- |
| World objects | VOb inspection, search and available hierarchy relationships. |
| Geometry and collision | Single and batched raycasts, surface grids, player ground and obstacle probes. |
| NPCs and player | Available position, health, AI, routine, animation, inventory and movement data. |
| WayNet | Waypoint search, graph analysis and graph routes. |
| Daedalus | Symbol search, typed int, float, string and bounded array reads; optional dispatch of configured scenarios. |
| Moving objects | zCMover state, parameters and keyframes. |
| Camera and images | Camera inspection, optional set and restore, and TGA frame capture. |
| Player control | Optional teleport, turn, actual movement attempts and walk-to attempts. |
| Monitoring | Time-bounded sampling of player, NPC or mover state. |
| Combat and automation (v0.4.0) | Combat and damage diagnostics, basic combat actions, interactive-object state, passive trigger inspection, and scripts for test sequences and process monitoring. |

Example uses include diagnosing stair and platform collisions, inspecting NPC and quest state, checking WayNet connectivity, comparing object positions, recording confirmed damage, and running repeatable diagnostic sequences in a test installation.

## Requirements

- Windows 10 or later; Gothic II: Night of the Raven x86 with compatible Union.
- Verified with Gothic II 2.6 (fix) and Union 1.0M. Other configurations need separate testing.
- Windows PowerShell 5.1 or PowerShell 7 for the client; the route helper, sequence runner and watcher require PowerShell 7.
- The ready-to-use DLL does not require a compiler, CMake, Ninja or Git.

## Quick start

1. Download and extract [v0.4.5](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.4.5/ZenGinDevBridge-0.4.5-win32.zip).
2. Close the game and back up the Union configuration and any existing DLL.
3. Copy `ZenGinDevBridge.dll` to `<game-root>\System\Autorun\`.
4. Start the game and load a world. Wait for the exchange folder `<game-root>\ZenGinDevBridge\` to appear.
5. Open PowerShell in the extracted package directory and adjust the game path:

```powershell
$client = '.\client\powershell\Query-DevBridge.ps1'
$gameRoot = 'C:\Games\Gothic II'
& $client -GameRoot $gameRoot -Command ping
& $client -GameRoot $gameRoot -Command player_state
```

Check `ok`, `plugin_version`, `protocol_version`, `world_ready` and `capabilities` in the ping response before further queries. The exchange folder must be writable; the client also accepts `-ExchangeDirectory`.

## Usage examples

```powershell
& $client -GameRoot $gameRoot -Command vob -Name PC_HERO
& $client -GameRoot $gameRoot -Command vob_search -PayloadJson '{"class_contains":"zCMover","limit":20}'
& $client -GameRoot $gameRoot -Command waypoint_search -PayloadJson '{"limit":20}'
& $client -GameRoot $gameRoot -Command daedalus_read -PayloadJson '{"symbol":"TRUE","count":1}'
& $client -GameRoot $gameRoot -Command screenshot
```

Save the complete JSON response using `-SaveJsonPath`; CSV export is intended for `raycast_batch` and `surface_grid`.

```powershell
$payload = @{ default_flags = 1058; probes = @(@{ start = @(100,1000,200); direction = @(0,-1500,0) }) } | ConvertTo-Json -Depth 4 -Compress
& $client -GameRoot $gameRoot -Command raycast_batch -PayloadJson $payload -SaveJsonPath '.\raycasts.json' -ExportCsvPath '.\raycasts.csv'
```

## AI agents

Codex, Claude Code and other tools with local terminal access can call the PowerShell client and analyze its responses. No MCP server is required. Example agent instruction:

> Check the version and capabilities with ping. Read player_state and player_collision and find nearby objects. Interpret the data, distinguish unavailable data from zero values, and do not change game state.

A client or agent sending JSON directly should serialize requests, use unique IDs and fresh deadlines, and wait for the matching response. See the [API](docs/API.en.md).

## Configuration and safety

Place the optional `ZenGinDevBridge.config.json` in the game root next to the `System` folder.

```json
{
  "config_version": 1,
  "exchange_directory": "ZenGinDevBridge",
  "allow_camera_control": false,
  "allow_scenario_start": false,
  "allow_player_control": false,
  "allow_menu_control": false,
  "allow_save_operations": false,
  "allow_dialogue_control": false,
  "allow_world_interactions": false,
  "allow_combat_control": false
}
```

Camera setting, scenario dispatch, player control, menu handling, save operations, dialogue, world interactions and combat are disabled by default. `camera_restore` and `combat_cancel` remain available for safe restoration or termination; read commands do not change game state. `screenshot` writes an image file locally.

Restart the game after configuration changes. Use state-changing operations only with user authorization in a suitable test installation. Example after enabling `allow_player_control`, checking capabilities and completing dialogue scenes:

```powershell
& $client -GameRoot $gameRoot -Command player_move -PayloadJson '{"direction":"forward","duration_ms":1000}'
```

Check actual distance and `input_released`; a completed request does not prove movement. Scenario dispatch requires a separate symbol mapping described in the [API](docs/API.en.md#local-configuration).

## Known limitations

- `player_walk_to` does not avoid obstacles; WayNet routes and collision probes do not guarantee physical traversal.
- Forward walking and target arrival were confirmed on exact DLL `897E0102`. The `lateral_heading_forward` fallback for `strafe_left/right` moved the player 129.107/127.883 units, released input and restored orientation; separate directional tests cancelled after 750 ms and produced signed lateral projections −244.076/+188.760, also restoring heading. Native `GAME_STRAFELEFT/RIGHT`, obstacle avoidance, and avoiding a specific combat strike remain unconfirmed.
- Starting a conversation depends on normal engine conditions and NPC availability. On `C4873D82` and `0827D7B3`, asynchronous `dialogue_advance` was confirmed through one player AI frame and an Orlan dialogue-text change; the wait for the next choice depends on the game script. A bed sleep-time choice view is classified by the dialogue API as a view associated with `PC_HERO`.
- Some scans have a bounded time budget and may return incomplete results. On `6DAC53FE`, `trigger_search` found 130 objects; `npc_inspect` returned action, routine, AI state and 15 perception callbacks. Two Xardas snapshots showed an internal state transition while reading, with no change in action or callback list. These are snapshots, not perception history or a complete navigation queue.
- The trade API uses `trade_state`/`trade_items`, `trade_transfer`, `trade_commit`, and `trade_cancel`; on `6DAC53FE`, a 23/23 sequence confirmed a dagger sale and arrow purchase. Drop/pickup passed 5/5, equip/draw/sheath/unequip 7/7, and an unlocked chest interaction confirmed state 0/0→1/1. A locked door without its key was safely rejected; opening a locked object has not been positively confirmed. A sale rollback can fail without enough gold for the reverse transfer. `lock_state` is diagnostic; the API does not perform lockpicking.
- The combat controller is a bounded state machine, not an autonomous player. On exact DLL `897E0102` in isolated Gothic, it defeated `YGOBBO_GREEN` (target HP 20→0, four confirmed damage events, hero HP 40/40); separate cancel and timeout tests confirmed input release and a follow-up ping. Parrying and dodging specific strikes remain experimental and do not block v0.4.0.
- The route helper calls `player_walk_to` for graph waypoints and checks player state after every reached segment, including when `ObservationWindowMs=0`. On exact DLL `897E0102` in Gothic, without teleportation it physically reached all 23 points on the route to a touchplate (9,430.636 units, 78,214 ms) and completed a separate 4/4 segment route; every movement reported `input_released:true`. Route-helper tests for death, unconsciousness and a stalled move pass, but these failures were not induced in Gothic. WayNet does not guarantee physical traversal, and automatic obstacle avoidance is absent.
- Event recording is partial. On exact DLL `897E0102`, filtering returned only the requested type, the 32-entry ring reported `overflow:true` and 54 dropped records, and the touchplate interaction recorded mob and mover callbacks. These are selected confirmed event families, not full coverage. A missing event does not prove that nothing happened.
- The watcher on exact DLL `897E0102` detected the process, API probes and its exit. In a separate runtime, loading owned slot 10 took 20,024 ms; the watcher classified 8 samples as `loading_or_transition_observed`, recorded one `ping` timeout after 6,264 ms, and then observed API recovery. The timeout coincided with loading and does not confirm a game hang. The DLL benchmark included two idle sessions without the plugin and two with it, 45 read-only calls and 45 with event recording, and one active fight; short CPU samples are noisy, and FPS/frame time were unavailable.

## v0.4.0 release

The release retains the 57 existing commands and protocol 1, adding 22 names: `combat_state`, `damage_history`, `weapon_draw`, `weapon_sheath`, `combat_attack`, `combat_block`, `combat_dodge`, `combat_engage`, `combat_status`, `combat_cancel`, `inventory_equip`, `inventory_unequip`, `item_drop`, `trade_state`, `trade_items`, `trade_transfer`, `trade_commit`, `trade_cancel`, `mob_inspect`, `lock_state`, `trigger_search`, and `trigger_inspect`. The protocol mock checked routing for all 79 names, but does not prove that every function works semantically in the engine. On the current x86 Release DLL `897E0102` (SHA-256 `897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770`), Gothic runtime confirmed Goblin defeat, a 7/7 equipment cycle, 5/5 drop/pickup, buy and sell in a 23/23 trade sequence, and rollback of a cancelled purchase with gold restored in a separate run. The trade view closed after `trade_cancel`; an attempted transfer without reopening that view was rejected and is not counted as evidence that the session remains open. A 23/23 physical route to a touchplate activated a mover, and event observation, filtering, overflow and process watching were exercised on the same DLL. Positive key/lock use, CodeMaster activation, broader AI changes and native lateral engine input remain unconfirmed. Routing all 79 names does not prove that all commands work semantically in Gothic. The release and package are public through the links above.

New tools are `Invoke-DevBridgeTestSequence.ps1`, `Invoke-DevBridgeRoute.ps1` and `Watch-DevBridgeSession.ps1`. Sequences use bounded JSON files with assertions; state-changing commands require `-AllowMutations`. The route helper plans without moving by default; execution requires `-Execute -AllowControl` and local `allow_player_control:true`.

```powershell
pwsh -NoProfile -File .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -SequencePath .\tests\sequences\diagnostic-smoke.json -GameRoot $gameRoot -ValidateOnly
pwsh -NoProfile -File .\client\powershell\Invoke-DevBridgeRoute.ps1 -Start 'WP_START' -Target 'WP_TARGET' -GameRoot $gameRoot -PlanOnly
pwsh -NoProfile -File .\client\powershell\Watch-DevBridgeSession.ps1 -GameRoot $gameRoot -ProcessId 1234 -DurationSeconds 30
pwsh -NoProfile -File .\client\powershell\Watch-DevBridgeSession.ps1 -GameRoot $gameRoot -ProcessId 1234 -DurationSeconds 30 -ProbeApi
```

See the [v0.4.0 release notes](RELEASE-NOTES.en.md) and [testbed report](docs/TESTBED-STATUS.en.md) for scope, benchmark and DLL/ZIP hashes. The current compiled x86 DLL from 2026-12-05 has SHA-256 `897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770` and 79 API commands. Gothic runtime on that DLL confirmed combat defeat, trade purchase/sale and cancelled-transaction rollback, equipment, item drop/pickup, physical routes, touchplate interaction and mover effect, NPC observation, event filtering/overflow and process watching. The tests do not confirm every engine behavior: positive key/lock use, CodeMaster activation, full AI or journal history, routes after death/stall, and external live log streaming remain open. Paired reports record the evidence and limitations. The v0.4.0 release and package are available through the links above.

## Public v0.3.0 release

The release adds 26 API commands while preserving the 31 existing commands and protocol 1. It extends game-state reporting outside a world, language-independent menu control, safe save inspection and management, dialogue and its history, world and inventory interactions, and a bounded runtime event buffer. It includes PowerShell tools to capture and compare snapshots before and after loading.

State-changing operations require separate permissions, disabled by default. The protocol test using the bundled client passed all 57 command names, payload fields, JSON types, slot confirmation, request deadline, cancellation, and a subsequent `ping`. The mock test checks client acceptance and command routing, not the full in-engine behavior of all 57 commands. Seven compatibility checks used the ZIP client; a separate lock test checked competing clients. Running-Gothic checks covered installation, `ping`, menus, test-save inspection and operations, a Xardas conversation, and restored control. A 22-segment WayNet route was verified on earlier DLL 0A74; it was not repeated on the final DLL. DLL SHA-256: `8B7D9904828F206A2895F5B6B423F59D9025E41A91207612EB29261F863539DA`. No benchmark was taken for this build; earlier measurements describe only an older build. Lateral movement remains experimental. This release is a pre-release.

## Build from source

Requires Visual Studio 2022 C++ Build Tools x86, Windows 10 SDK, CMake 3.24+, Ninja and Git. Adjust tool paths:

The build script and `tests/Invoke-*.ps1` checks preflight free space on the volumes they use. The default threshold is 2 GiB and can be changed with `DEVBRIDGE_MIN_FREE_GIB`. The `tests/cloud/Invoke-CombatCoreTests.sh` test uses the corresponding KiB threshold through `DEVBRIDGE_MIN_FREE_KIB`. The check stops before configuration/build or fixture creation when space is too low.

```powershell
git clone --recurse-submodules https://github.com/Scammers7531/ZenGin-DevBridge.git
cd ZenGin-DevBridge
git checkout v0.4.0
git submodule update --init --recursive
.\scripts\build.ps1 `
  -ToolchainRoot 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools' `
  -WindowsSdkRoot 'C:\Program Files (x86)\Windows Kits\10' `
  -CMakePath 'C:\Program Files\CMake\bin\cmake.exe' `
  -NinjaPath 'C:\Program Files\CMake\bin\ninja.exe'
```

Output: `build\g2a-release\ZenGinDevBridge.dll`. The script does not install the DLL. Protocol and client checks:

```powershell
pwsh -NoProfile -File .\tests\Invoke-MockProtocolTests.ps1
pwsh -NoProfile -File .\tests\Invoke-ClientLockTests.ps1
```

`Invoke-MockProtocolTests.ps1` reads source files under `src/*.ipp`, so it requires a full repository checkout and cannot run from the binary ZIP alone. The client-lock test uses the bundled PowerShell client and can be run from an extracted package.

Run runtime and player-control tests only in an isolated game installation, after scenes that block movement have ended. See the [test report](docs/TESTBED-STATUS.en.md).

## Documentation and license

- [v0.5.0 test coverage](docs/V0.5.0-TEST-COVERAGE.en.md)


- [Full API and configuration](docs/API.en.md)
- [v0.4.0 release notes](RELEASE-NOTES.en.md) · [Polish version](RELEASE-NOTES.md)
- [Changelog](CHANGELOG.en.md)
- [Test environment and results](docs/TESTBED-STATUS.en.md)
- [Follow-up backlog](docs/ROADMAP.en.md)
- [MIT license](LICENSE) and [third-party notices](THIRD_PARTY_NOTICES.en.md)

Earlier releases, including v0.3.0, remain unchanged. The v0.4.0 package and notes are available through the release links above.
