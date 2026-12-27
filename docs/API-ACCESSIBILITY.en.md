[🇵🇱 Polski](API-ACCESSIBILITY.md) | [🇬🇧 English](API-ACCESSIBILITY.en.md)

# API access — guide for agents and integrators

The v1.1.0 distribution contains the native v1.1.0 plugin, protocol 1 and 97 commands. The API access tools, added in v0.8.5, run on the client side. Read the plugin version from the response independently of the distribution version.

## First connection

Start Gothic II: Night of the Raven with the plugin in System/Autorun. In PowerShell 7, specify the correct installation root. Diagnostics read files and processes by default. -Probe also sends ping when there is no IPC conflict.

Distribution 1.1.0 contains the 1.1.0 DLL. Diagnostics expect plugin version 1.1.0 by default, and -ExpectedPluginVersion sets another one. -ExpectedDllSha256 checks file identity, and -RequiredPermission identifies permissions needed for a planned operation. A lock warning may identify a running or stale owner. The tool removes nothing.

~~~powershell
$game = 'D:\GothicII'
& .\client\powershell\Test-DevBridgeInstallation.ps1 -GameRoot $game -Probe
& .\client\powershell\Query-DevBridge.ps1 -GameRoot $game -Command ping
& .\client\powershell\Query-DevBridge.ps1 -GameRoot $game -Command player_state
& .\client\powershell\Query-DevBridge.ps1 -GameRoot $game -Command npc_search -PayloadJson '{"limit":10}'
~~~

In ping, check protocol_version, plugin_version, world_ready, and capabilities.read_only and capabilities.mutating. A flag describes configured operation availability and does not guarantee that the world is ready. player_control is an umbrella flag. State-changing operations require the appropriate local settings. Enable them only in an isolated testbed.

## Discovery and requests

The [JSON catalog](api-commands.json) contains names, categories, parameters, permissions, examples and limitations. The [request schema](schemas/request.schema.json) and [response schema](schemas/response.schema.json) use JSON Schema 2020-12. Conditional parameters depend on the action; unknown fields remain allowed. The response schema includes fields and types inferred statically. Complex responses remain open. The catalog and schemas assist integration; the plugin performs final validation. Catalog response examples show envelope excerpts.

~~~json
{"id":"agent-0001","command":"ping","protocol_version":1}
~~~

[ping-request.json](../client/examples/ping-request.json) shows the envelope. For direct IPC, replace id with a unique identifier and follow the locking rules in the [API](API.en.md). For ordinary integration, use the PowerShell client for locking and timeouts.

Send one request at a time. Prefer Query-DevBridge.ps1, which handles locks, IDs, timeouts and cancellation. Check ok in the response and error_code and error on failure. For asynchronous operations, check controller status or an independent effect. After losing a mutation response, do not automatically retry. Inspect the game state and pending request. After a world change, discard old handles and search for objects again.

## Rules for an agent

1. Before moving or interacting, read `game_state.control_blockers` and `player_state.interface`. `container_close` closes an open window, `document_close` a document, `menu_back` a menu, and choosing the last option with `dialogue_select` ends a talk.
2. Tell acceptance from effect. `status:"submitted"` needs a separate read, and `result_confirmed:true` means an observed effect. After `operation_unconfirmed`, read the state first.
3. Use `npc_loot` for dead and unconscious characters, and `npc_interact` for talks. Sheathe the weapon with `weapon_sheath` before a search.
4. The contents of a chest are known only after it was opened. A key in the inventory or successive `lock_pick` movements open a closed lock. Remember the correct movements, because a wrong one resets the progress.
5. After death, open the menu with `menu_open` and load a save. All `vob_id` handles then become invalid.
6. Ordinary play needs neither `allow_test_setup` nor `allow_script_conditions`. They are permissions for tests and mod authors.

| Permission | Purpose |
| --- | --- |
| `allow_player_control` | Movement, navigation and sneaking |
| `allow_world_interactions` | Items, chests, bodies, documents, lockpicks, trade and the return from a transformation |
| `allow_combat_control` | Fighting and finishing off |
| `allow_dialogue_control` | Choosing talk options; starting a talk also needs `allow_world_interactions` |
| `allow_menu_control`, `allow_save_operations` | Game menu, saving and loading |
| `allow_test_setup` | Preparation of test conditions |
| `allow_script_conditions` | Checking dialogue conditions, which runs scripts of the mod |
| `allow_script_tracing` | Tracing script calls |

## Integration and tests

~~~powershell
& .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -SequencePath .\tests\sequences\automated-readonly.json -GameRoot $game
& .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -SequencePath .\tests\sequences\automated-readonly.json -ValidateOnly
~~~

~~~text
python client/examples/devbridge_read.py --game-root D:\GothicII ping
python client/examples/devbridge_read.py --game-root D:\GothicII npc_search --name-contains Guard
~~~

The Python example uses the existing PowerShell 7 client and exposes reads only. Run mutating scenarios only with explicitly approved permissions and the appropriate baseline save. See the [testing guide](ADVANCED-TESTING.en.md).

## Maintaining contracts

The following commands require the source repository. Source analysis tools and contract tests are outside the installation package.

Update the catalog, PL/EN API documentation and client lists when the contract changes. Generate schemas and run the checks from the repository root.

~~~text
node tools/generate-api-schemas.mjs
node tools/check-api-contract.mjs --self-test
node tools/generate-api-schemas.mjs --check
pwsh -NoProfile -File tests/Invoke-ApiAccessibilityTests.ps1
pwsh -NoProfile -File tests/Invoke-InstallationDiagnosticsTests.ps1
~~~

The check compares routes, capabilities, permissions, observed parameters and response fields, clients, and name presence in both API references. Static scanning does not prove engine behavior or full type compatibility. Example schema tests and runtime tests provide separate evidence.

## MCP and historical solutions

An optional MCP adapter could help clients that only support MCP tools. It remains outside this version's scope. Terminal clients can use the existing client, while an additional stdio server would require maintaining permission mapping, lifecycle handling and ambiguous mutation handling. No MCP dependency was added to the DLL or distribution. The [MCP specification](https://modelcontextprotocol.io/specification/) and [MCP project licenses](https://github.com/modelcontextprotocol/modelcontextprotocol/blob/main/LICENSE) are references for a possible future adapter.

The registry comparison idea came from development/v0.9.0-cloud, and the static parameter analysis approach from development/v1.0.0-completion-cloud. The historical 81-command catalog, assumptions in docs/V0.9.0-CLOUD-PLAN.md and heuristic schemas do not directly match the current API. The checks were adapted to 85 routes, current safeguards and clients. The historical branches were not merged.
