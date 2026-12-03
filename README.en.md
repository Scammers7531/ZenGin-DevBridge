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
- Forward walking and target arrival were confirmed. Lateral control remains experimental: in the tested configuration plugin input did not change X/Z, although ordinary keyboard input worked.
- Starting a conversation depends on normal engine conditions and NPC availability. In v0.3.0, response selection, text reading, and dialogue history were confirmed; a bed sleep-time choice view is currently classified by the dialogue API as a view associated with `PC_HERO`.
- Some scans have a bounded time budget and may return incomplete results. Trigger and mover inspection is passive; it neither exposes activation history nor runs mechanisms. NPC AI diagnostics use the available `npc_inspect` fields and do not expose full perception or navigation queues.
- The trade API provides `trade_state`/`trade_items` reads and staged operations through `trade_transfer`, `trade_commit`, and `trade_cancel`; runtime tests on an earlier build confirmed a sale, a purchase, and purchase rollback. Cancelling a sale can fail when the player lacks enough gold for the reverse transfer. `lock_state` is diagnostic; the API does not perform lockpicking. In the testbed, equipping, drawing, sheathing, unequipping after sheathing, and dropping a dagger were confirmed; `inventory_unequip` does not remove a weapon while it remains in the player's hand.
- The combat controller is a bounded state machine, not an autonomous player. On earlier DLL 50550C81 it defeated a Goblin with four hits in four attempts; recovery waiting appeared in 1/15 samples. On earlier DLL 5AD6FBB1 it submitted 25 EV_PARADE messages in a 2.5 s window and observed isDefending for 160 frames, but the opponent did not hit during that window. On current DLL 57514702 it detected PREHIT and sent 11 EV_PARADE messages; isDefending/PARADE lasted 177 frames, but no hit resolved during the guard. The controller made 1 attempt and landed 0 hits; the player had 40/40 HP and the Goblin 20/20 HP. It ended with max_attack_attempts after 4,648 ms and released input. Damage reduction, avoiding a specific hit, and defeating the target on the current SHA remain unconfirmed.
- The route helper calls `player_walk_to` for successive graph waypoints. A single runtime request reached the safe approach and three successive WayNet targets (`target_reached`, `input_released:true`); a separate attempt near a hostile Goblin ended with `movement_stalled` and the player's death. The helper has no physical pathfinding or obstacle avoidance; a graph route does not guarantee safe or physical traversability.
- Event recording is partial. The `oCNpc::OnDamage` hook confirms participant HP changes, but many world changes are sampled periodically or reported as API submissions; a missing event does not prove that nothing happened. Buffer overflow was not tested.
- The watcher observes the selected process, its resources, window responsiveness, and the plugin marker; in a Gothic session it detected the selected PID exiting. By default, it passively correlates pending JSON requests with responses and deadlines, reports timeouts without treating them as confirmed hangs, and can read new lines from optional log paths. Optional `-ProbeApi` sends a periodic read-only `ping` when the exchange is idle; by default the watcher sends no API requests. The 43D4 runtime test confirmed ID correlation, `plugin_version=0.4.0`, `world_ready=true`, and observation of the tracked PID exiting. It does not stop or restart processes. No benchmark was taken for the final DLL.

## Local v0.4.0 candidate

The candidate retains the 57 existing commands and protocol 1, adding 22 names: `combat_state`, `damage_history`, `weapon_draw`, `weapon_sheath`, `combat_attack`, `combat_block`, `combat_dodge`, `combat_engage`, `combat_status`, `combat_cancel`, `inventory_equip`, `inventory_unequip`, `item_drop`, `trade_state`, `trade_items`, `trade_transfer`, `trade_commit`, `trade_cancel`, `mob_inspect`, `lock_state`, `trigger_search`, and `trigger_inspect`. The protocol mock checked routing for all 79 names, but does not prove that every function works semantically in the engine. A seven-step read-only sequence passed in running Gothic; a separate intentionally unmet condition correctly returned `FAIL`.

New tools are `Invoke-DevBridgeTestSequence.ps1`, `Invoke-DevBridgeRoute.ps1` and `Watch-DevBridgeSession.ps1`. Sequences use bounded JSON files with assertions; state-changing commands require `-AllowMutations`. The route helper plans without moving by default; execution requires `-Execute -AllowControl` and local `allow_player_control:true`.

```powershell
pwsh -NoProfile -File .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -SequencePath .\tests\sequences\diagnostic-smoke.json -GameRoot $gameRoot -ValidateOnly
pwsh -NoProfile -File .\client\powershell\Invoke-DevBridgeRoute.ps1 -Start 'WP_START' -Target 'WP_TARGET' -GameRoot $gameRoot -PlanOnly
pwsh -NoProfile -File .\client\powershell\Watch-DevBridgeSession.ps1 -GameRoot $gameRoot -ProcessId 1234 -DurationSeconds 30
pwsh -NoProfile -File .\client\powershell\Watch-DevBridgeSession.ps1 -GameRoot $gameRoot -ProcessId 1234 -DurationSeconds 30 -ProbeApi
```

See the [local candidate notes](RELEASE-NOTES.en.md) and [testbed report](docs/TESTBED-STATUS.en.md) for candidate details, test scope, and DLL SHA-256. The current compiled Windows x86 DLL (2026-12-03) has SHA-256 `57514702A7FE11752674D31BD7E1EF5CDA114A4BBD9CAA76570CB25D23A0086C`. The last mock confirmed routing for all 79 names before the AI-frame observation hook changed; it has not been rerun since that change. In the current runtime, the hook detected PREHIT and, when the Goblin entered guard range, submitted 11 `EV_PARADE` messages; `isDefending/PARADE` was observed for 177 frames. No hit resolved during that window, so damage reduction is unconfirmed. The controller made 1 attack attempt and landed 0 hits; the Goblin remained at 20/20 HP and the player at 40/40 HP. It ended with `max_attack_attempts` after 4,648 ms, released input, and a subsequent `ping` succeeded. A Goblin defeat was confirmed earlier on DLL 5AD6FBB1 (20→0 HP, 2 hits, 3 attempts), but not on the current SHA. `combat_dodge` movement of 3.502 units was confirmed on earlier DLL 46A467; avoiding a specific hit remains unconfirmed. The candidate has no public tag or package.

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
