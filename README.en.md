[🇵🇱 Polski](README.md) | [🇬🇧 English](README.en.md)

# ZenGin DevBridge

A local diagnostics and automation plugin for **Gothic II: Night of the Raven (x86)**. It exposes live ZenGin engine data through Union API so modders, scripts and AI agents can inspect the game world and run controlled gameplay tests. Communication uses local JSON files; the plugin opens no network listener and sends no telemetry.

**Latest public release: v0.3.0 (Pre-release). Local v0.4.0 candidate: 79 API commands · protocol 1 · MIT license.** The candidate has not been published.

Release v0.3.0 preserves the 31 commands from v0.2.0 and adds 26. State-changing operations require separate permissions, disabled by default.

[Download ZIP](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.3.0/ZenGinDevBridge-0.3.0-win32.zip) · [Release notes](https://github.com/Scammers7531/ZenGin-DevBridge/releases/tag/v0.3.0) · [ZIP SHA-256](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.3.0/SHA256SUMS-v0.3.0.txt)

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
| Gameplay testing (v0.4.0 candidate) | Combat and damage diagnostics, basic combat actions, interactive-object state, passive trigger inspection, and scripts for test sequences and process monitoring. |

Example uses include diagnosing stair and platform collisions, inspecting NPC and quest state, checking WayNet connectivity, comparing object positions, recording confirmed damage, and running repeatable diagnostic sequences in a test installation.

## Requirements

- Windows 10 or later; Gothic II: Night of the Raven x86 with compatible Union.
- Verified with Gothic II 2.6 (fix) and Union 1.0M. Other configurations need separate testing.
- Windows PowerShell 5.1 or PowerShell 7 for the client; the route helper, sequence runner and watcher require PowerShell 7.
- The ready-to-use DLL does not require a compiler, CMake, Ninja or Git.

## Quick start

1. Download and extract [v0.3.0](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.3.0/ZenGinDevBridge-0.3.0-win32.zip).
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
- Forward walking and target arrival were confirmed. On build `6DAC53FE`, the `lateral_heading_forward` fallback for `strafe_left/right` moved the player 212.278/212.021 units; a separate test cancelled movement after 509 ms and 145.325 units, released input, and restored heading. Native `GAME_STRAFELEFT/RIGHT`, obstacle avoidance, and avoiding a specific combat strike remain unconfirmed.
- Starting a conversation depends on normal engine conditions and NPC availability. On `C4873D82` and `0827D7B3`, asynchronous `dialogue_advance` was confirmed through one player AI frame and an Orlan dialogue-text change; the wait for the next choice depends on the game script. A bed sleep-time choice view is classified by the dialogue API as a view associated with `PC_HERO`.
- Some scans have a bounded time budget and may return incomplete results. On `6DAC53FE`, `trigger_search` found 130 objects; `npc_inspect` returned action, routine, AI state and 15 perception callbacks. Two Xardas snapshots showed an internal state transition while reading, with no change in action or callback list. These are snapshots, not perception history or a complete navigation queue.
- The trade API uses `trade_state`/`trade_items`, `trade_transfer`, `trade_commit`, and `trade_cancel`; on `6DAC53FE`, a 23/23 sequence confirmed a dagger sale and arrow purchase. Drop/pickup passed 5/5, equip/draw/sheath/unequip 7/7, and an unlocked chest interaction confirmed state 0/0→1/1. A locked door without its key was safely rejected; opening a locked object has not been positively confirmed. A sale rollback can fail without enough gold for the reverse transfer. `lock_state` is diagnostic; the API does not perform lockpicking.
- The combat controller is a bounded state machine, not an autonomous player. On `6DAC53FE`, an attack smoke test confirmed a Sheep hit from 10→5 HP; separate cancel and timeout tests confirmed input release and a follow-up ping. Goblin defeat is accepted evidence from earlier build F2A7CD6C, not from the current DLL. Parrying and avoiding a specific strike remain experimental and do not block v0.4.0.
- The route helper calls `player_walk_to` for graph waypoints and checks player state after every reached segment, including when `ObservationWindowMs=0`. On `6DAC53FE`, it physically traversed an outer 4/4 route and, separately, 18/18 segments inside the tower without teleporting. Route-helper tests simulating death and a stalled move (4/4) confirmed route interruption and the correct result; death was not deliberately induced in Gothic. WayNet does not guarantee physical traversal, and automatic obstacle avoidance is absent.
- Event recording is partial. On `6DAC53FE`, the exact-type filter returned requested records; capacity-32 buffers reported overflow and dropped records. Damage, interaction, and mover events were confirmed, but not every planned event family. Missing an event does not prove that nothing happened.
- The watcher observed a real testbed session on `6DAC53FE`: while slot 10 loaded it recorded 89 samples, including 14 `loading_or_transition_observed`, 73 `running`, and a final `exit_observed`; the engine confirmed `save_load` completed after 20,112 ms. Automated watcher checks pass 8/8. A separate session confirmed reading a historical Gothic2.RPT; a live zSpy stream was unavailable; no comparable benchmark has been taken for the final DLL.

## Local v0.4.0 candidate

The candidate retains the 57 existing commands and protocol 1, adding 22 names: `combat_state`, `damage_history`, `weapon_draw`, `weapon_sheath`, `combat_attack`, `combat_block`, `combat_dodge`, `combat_engage`, `combat_status`, `combat_cancel`, `inventory_equip`, `inventory_unequip`, `item_drop`, `trade_state`, `trade_items`, `trade_transfer`, `trade_commit`, `trade_cancel`, `mob_inspect`, `lock_state`, `trigger_search`, and `trigger_inspect`. The protocol mock checked routing for all 79 names, but does not prove that every function works semantically in the engine. In Gothic, trade automation passed 23/23 with a dagger sale and arrow purchase committed; a combat-timeout sequence passed 5/5, including a state check and follow-up ping. The seven-step read-only sequence and a separate intentionally unmet `FAIL` condition are distinct results.

New tools are `Invoke-DevBridgeTestSequence.ps1`, `Invoke-DevBridgeRoute.ps1` and `Watch-DevBridgeSession.ps1`. Sequences use bounded JSON files with assertions; state-changing commands require `-AllowMutations`. The route helper plans without moving by default; execution requires `-Execute -AllowControl` and local `allow_player_control:true`.

```powershell
pwsh -NoProfile -File .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -SequencePath .\tests\sequences\diagnostic-smoke.json -GameRoot $gameRoot -ValidateOnly
pwsh -NoProfile -File .\client\powershell\Invoke-DevBridgeRoute.ps1 -Start 'WP_START' -Target 'WP_TARGET' -GameRoot $gameRoot -PlanOnly
pwsh -NoProfile -File .\client\powershell\Watch-DevBridgeSession.ps1 -GameRoot $gameRoot -ProcessId 1234 -DurationSeconds 30
pwsh -NoProfile -File .\client\powershell\Watch-DevBridgeSession.ps1 -GameRoot $gameRoot -ProcessId 1234 -DurationSeconds 30 -ProbeApi
```

See the [local candidate notes](RELEASE-NOTES.en.md) and [testbed report](docs/TESTBED-STATUS.en.md) for scope and DLL SHA-256. The current compiled x86 DLL from 2026-12-05 has SHA-256 57170021C0EAA91C34310003CB5F57F3860AF1242FEB4B69E47897648B14D5A4 and 79 API commands. In Gothic, Orlan trade passed 23/23 with a committed dagger sale and arrow purchase; the equipment cycle passed 7/7; and drop/pickup passed 5/5. A controlled route passed 4/4 segments alongside movement and cancellation regressions. Passive NPC, trigger, and mover inspections, event filtering, and ring-buffer overflow also returned expected data. The dropped-item search found the expected object but was time-limited and truncated; it does not prove a complete world scan. The client default movement budget is 15 seconds per segment; route-helper validation passed 7/7. Earlier DLL B3F2EEF0 confirmed the touchplate-to-mover path; that result is not attributed to the current build. Automated routing of all 79 names does not prove every command works semantically in the game. The candidate remains local: the existing ZIP does not match this SHA, and there is no tag or public release.

## Public v0.3.0 release

The release adds 26 API commands while preserving the 31 existing commands and protocol 1. It extends game-state reporting outside a world, language-independent menu control, safe save inspection and management, dialogue and its history, world and inventory interactions, and a bounded runtime event buffer. It includes PowerShell tools to capture and compare snapshots before and after loading.

State-changing operations require separate permissions, disabled by default. The protocol test using the bundled client passed all 57 command names, payload fields, JSON types, slot confirmation, request deadline, cancellation, and a subsequent `ping`. The mock test checks client acceptance and command routing, not the full in-engine behavior of all 57 commands. Seven compatibility checks used the ZIP client; a separate lock test checked competing clients. Running-Gothic checks covered installation, `ping`, menus, test-save inspection and operations, a Xardas conversation, and restored control. A 22-segment WayNet route was verified on earlier DLL 0A74; it was not repeated on the final DLL. DLL SHA-256: `8B7D9904828F206A2895F5B6B423F59D9025E41A91207612EB29261F863539DA`. No benchmark was taken for this build; earlier measurements describe only an older build. Lateral movement remains experimental. This release is a pre-release.

## Build from source

Requires Visual Studio 2022 C++ Build Tools x86, Windows 10 SDK, CMake 3.24+, Ninja and Git. Adjust tool paths:

```powershell
git clone --recurse-submodules https://github.com/Scammers7531/ZenGin-DevBridge.git
cd ZenGin-DevBridge
git checkout v0.3.0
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

- [Full API and configuration](docs/API.en.md)
- [Local v0.4.0 candidate notes](RELEASE-NOTES.en.md) · [Polish version](RELEASE-NOTES.md)
- [Changelog](CHANGELOG.en.md)
- [Test environment and results](docs/TESTBED-STATUS.en.md)
- [MIT license](LICENSE) and [third-party notices](THIRD_PARTY_NOTICES.en.md)

The public v0.3.0 tags and assets remain unchanged. Download the public package from the [v0.3.0 release page](https://github.com/Scammers7531/ZenGin-DevBridge/releases/tag/v0.3.0), and verify it with [SHA256SUMS-v0.3.0.txt](https://github.com/Scammers7531/ZenGin-DevBridge/releases/download/v0.3.0/SHA256SUMS-v0.3.0.txt). Candidate v0.4.0 remains local and has no public tag or package.
