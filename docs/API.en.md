[🇵🇱 Polski](API.md) | [🇬🇧 English](API.en.md)

Version v0.9.0 adds optional `navigation.obstacle_samples`,
`navigation.avoidance_steps` and `navigation.observed_traversal_states` to
`player_navigate`. The latter contains sampled `jump`, `climb`, `swim` and
`dive` state names. Verify position to establish traversal. The
`dynamic_obstacle` result indicates that the obstacle wait expired.
See [navigation](NAVIGATION.en.md).

The [API access guide](API-ACCESSIBILITY.en.md) describes the v0.8.5 machine catalog, schemas and integration examples. The native protocol and commands remain unchanged.

The v0.8.0 client tools compare reports and replay scenarios through the existing API. Protocol 1 and 85 commands remain unchanged. See the [guide](ADVANCED-TESTING.en.md).

`menu_open` with `open_main_menu:true` and `confirm_open_main_menu:true` requests the game menu when no menu is active. It requires `allow_menu_control:true` and a stable world with a living player. A `submitted` response requires a subsequent `menu_state` check. Activating a selected item still requires `confirm_item_id`.

`save_status.last_operation` may contain `engine_load_returned` and `engine_load_method` when the engine load procedure has returned. This observation does not identify the save contents. Check independent state conditions as well.

# DevBridge file API

On timeout the client reports an external observation of the process and window. Run it separately with `Get-DevBridgeRuntimeHealth.ps1 -GameRoot $gameRoot`. The script sends no input and does not change IPC files. A local snapshot reports render-hook and pump ages when the plugin provides data. Engine busy state remains unknown. Do not automatically retry mutations with an unconfirmed outcome.

If a request remains in the IPC directory, the client preserves it and blocks another submission. Wait for a response with the same ID. After the game has closed, check the game state and ensure no client is running before manually removing only the confirmed expired request and its cancellation marker. Do not retry a mutation with an unknown outcome.

## Visual and audio diagnostics v0.7.0

The release exposes 85 commands and protocol 1. `resource_diagnostics` accepts `names` with 1–16 resource names and returns their availability in VDFS. `audio_diagnostics` accepts `limit` from 1 to 32 and optional `expected_sound`; it returns a sample of Miles sounds and music data. Observations do not establish audibility. The [guide](VISUAL-AUDIO-DIAGNOSTICS.en.md) describes the `visual_diagnostics` and `monitor` extensions, examples, limits and interpretation.



## v0.6.5 test_setup extensions

`set_guild` requires a `guild` index from the guild table. `set_daedalus_float` and `set_daedalus_string` require `symbol`, `value` and an optional `element_index` for arrays. As with `set_daedalus_int`, writes require the local `test_setup_symbols` allowlist and a writable global symbol of the matching type. Operations are rejected during active control. `restore` reverses supported ledger entries. [Test automation](AUTOMATED-TESTING.en.md) describes client sequences and suites.

## v0.6.0 diagnostics

The API has 83 commands and protocol 1. The [diagnostics guide](SCRIPT-DIAGNOSTICS.en.md) describes the new `script_trace` and `visual_diagnostics` commands and extensions to `monitor` and `npc_inspect`. Tracing requires `allow_script_tracing:true`. The existing monitor without `action` retains its behavior.

`monitor` with `action:"start"` and `target_type:"journal"` observes the journal in the background. The minimum interval is 1000 ms and the change limit is 16. A sample covers up to 64 topics, 32 entries per topic and 256 entries in total. `truncated` indicates a limited sample. With event recording active, changes emit `world.journal_state_transition`.

## v0.5.5 navigation

The new `player_navigate` command moves the player to coordinates, a waypoint
or a VOb. Optional following requires an NPC target. The command requires
`allow_player_control:true`. See [navigation](NAVIGATION.en.md) for examples,
parameters, cancellation and limitations. The existing 80 commands and protocol 1
remain available. Version v0.5.5 adds one command, for 81 in total.
The `navigation.detour_loop_detected` field in `player_navigate` indicates whether
the controller detected repeated detours without improvement in goal distance.
For an interactive object, `interaction_ready` means readiness was confirmed
after stopping. See [navigation](NAVIGATION.en.md) for approach details.
The response also includes `settlement_max_horizontal_step` and
`settlement_max_vertical_step` for the last settling phase. Object approach may
resume movement after an unstable stop, within the attempt limit.

Protocol version: **1**. This is a local, single-request-at-a-time file protocol. The plugin polls from the Gothic render hook; it does not open a network port.

Release v0.5.0 has 80 commands and protocol 1. The 79 v0.4.5 names are retained. Routing and selected contracts were checked in-game; full behavioral equivalence of every operation remains partially verified. See the [matrix](archive/v0.5.0/V0.5.0-TEST-COVERAGE.en.md).

Historically, release v0.4.0 retains the 57 v0.3.0 commands and adds 22, for 79 total. The matrix documents separate runtime evidence for 51 commands; mock routing 79/79 does not mean every command was semantically tested in Gothic. Results and limitations are assigned to specific builds in the [testbed report](archive/testbed/TESTBED-STATUS.en.md).

## v0.5.0 test setup

The new `test_setup` command is disabled by default. See [Test scenario setup](TEST-SETUP.en.md) for actions, safeguards and profiles. Optional `hit_chance` sets the engine's percentage value for the four combat talents. The set_daedalus_int action accepts an explicit element_index for allowlisted integer arrays. Protocol 1 remains unchanged. There are 80 commands in total.

## v0.5.0 extensions

`weapon_draw` accepts optional `weapon_type:"bow"` or `"crossbow"` to select the equipped ranged weapon. Omitting it preserves the previous behavior. A missing matching weapon returns `weapon_unavailable`. The response's `target_mode_requested` describes the requested mode; verify the effect in the player state.

~~~json
{"command":"weapon_draw","weapon_type":"bow"}
~~~

`inventory_use` with `ready_spell:true` readies a registered rune or scroll through the engine. It requires `allow_world_interactions:true`. If multiple items share the same spell ID, the request returns `ambiguous_spell`. Submission does not confirm a cast. Read the active spell state with `player_state`.

If the item returns `spell_not_registered`, first equip it with `inventory_equip`, wait for the spell book to update, then retry `inventory_use` with `ready_spell:true`. This sequence enabled scroll use in an isolated v0.5.0 trial. A consumed scroll can no longer be removed from inventory with `remove_item`.

`player_state` adds `body_state` with the body state identifier, name, category, flags and modifiers. `progression` contains reads of level, experience, attributes, talents, guild, magic and equipment. Magic and equipment data require in-game verification.

Experimental `player_move` accepts `jump_forward` and `sneak_forward`. The result includes `modifier_effect_observed`, `body_state_before`, `body_state_after` and `body_states_observed`. An unobserved expected state returns `expected_body_state_not_observed`. Check `distance_moved` too.

Direction `keys` requires a `keys` array with one or two names from GAME_UP, GAME_DOWN, GAME_STRAFELEFT, GAME_STRAFERIGHT, GAME_SMOVE, GAME_SNEAK, GAME_SLOW and an `expect_body_state` field with a known state name. Experimental GAME_ACTION requires `allow_world_interactions:true` and either a readied spell or the explicit ladder handle described below. With this input, `expect_mana_decrease:true` can replace the body state. The result includes `mana_before`, `mana_after` and `mana_decrease_observed`. The final observation also includes position settlement after input release. A mana decrease alone does not confirm the spell's effect. Spell input lasts at most 3000 ms. Control requires `allow_player_control:true`. Example request

~~~json
{"command":"player_move","direction":"keys","keys":["GAME_UP","GAME_SNEAK"],"expect_body_state":"sneak","duration_ms":1500}
~~~

For ladder use, supply `ladder_vob_id` from the current `vob_search`, GAME_ACTION and GAME_UP or GAME_DOWN, and `expect_body_state:"climb"`. Both `allow_player_control:true` and `allow_world_interactions:true` are required. The duration is limited to 15000 ms. The plugin checks the ladder class and proximity; the engine decides whether the hero can climb. Input is released on completion. A `climb` state without a height change does not confirm traversal.

Optional `ladder_reverse_after_ms` changes direction within the same operation while holding GAME_ACTION. At least 100 ms must remain on each side of the change. The `ladder_reversed` field reports whether the direction change was sent.

~~~json
{"command":"player_move","direction":"keys","keys":["GAME_ACTION","GAME_UP"],"expect_body_state":"climb","duration_ms":4000,"ladder_vob_id":"w2-v43"}
~~~

During input the plugin focuses the specified ladder. `ladder_interaction_observed` means the engine reported interaction with that ladder, while `other_mob_interaction_observed` detects another object. Switching to another object interrupts the operation. Also check position and `input_released`.

`ladder_interaction_frames`, `ladder_min_y` and `ladder_max_y` describe frames and the height range during interaction with the specified ladder. Optional `ladder_pause_after_ms` and `ladder_pause_ms` pause directional input while retaining GAME_ACTION, then resume it. Both fields are required together and cannot be combined with `ladder_reverse_after_ms`. The `ladder_pause_observed` and `ladder_resumed` flags describe submitted input changes. Verify actual stopping from position.

Optional `player_state.include_ledge_probe:true` provides the engine check, jump kind, ledge geometry and height thresholds in `ledge_probe`. The check alone does not confirm traversal. Experimental `player_move` with `direction:"jump_forward"` and `native_jump:"standing"` or `"forward"` invokes the engine's normal jump action. `ledge_animations_observed` lists observed animations and `native_jump_ledge_kind` contains the engine check result. Optional `include_ledge_animation:true` observes animations without invoking a jump. Check the final position and surface because an animation does not establish arrival at the top.

~~~json
{"command":"player_move","direction":"jump_forward","native_jump":"standing","duration_ms":2000}
~~~

## Exchange files

The default exchange folder is <game-root>\ZenGinDevBridge. A local configuration may choose a different single folder name, relative to the game root.

| File | Purpose |
| --- | --- |
| request.json | One UTF-8 request object, written atomically by the client. |
| response.json | The matching response object. Clients must compare id. |
| cancel.<id> | Empty marker telling the plugin to stop work for that request. |
| plugin-heartbeat.json | Plugin version, protocol version, hook status, and configuration validity. |
| diagnostics.jsonl | Append-only error codes with request ID/command when available; no executable or working-directory paths. |
| client.lock | Created exclusively by the bundled PowerShell client and contains its owner ID. |
| client-owner.<id>.json | The process, deadline and command of the client that holds the lock. |
| unconfirmed.<id>.json | A state change without a confirmed outcome; holds back further state changes of the bundled client. `rejected_response` gives the reason when a response arrived but does not meet the envelope conditions. |
| abandoned.<id>.json | The recorded outcome of a request that its client did not see. |

Send one request at a time. The plugin validates the request ID before using it in a cancellation filename. Requests larger than 64 KiB are rejected. The plugin publishes responses by replacing a temporary file atomically. It treats a request as finished only after the response has been published and the request has been removed. Until then it repeats only these two steps and never runs the command again, also when it temporarily cannot read `request.json`. It does not remove a request of another client.

`client.lock` coordinates only concurrent runs of the bundled PowerShell client. A client removes the file only if it created it and the file still contains its own ID. The plugin and external protocol clients do not use this lock, so they must serialize their requests themselves. If a client crashes, the next client reclaims its lock by the rules below. Before you remove the file manually, verify that no DevBridge client is active.

#### Unconfirmed requests

A finished response can become visible several seconds late. The client therefore waits up to ten seconds for it after a cancellation, and the next client reclaims the lock of an exited process only ten seconds after the request deadline. Both values come from `DevBridgeResponseGraceSeconds` in `client/powershell/DevBridge.IpcPolicy.ps1`.

If no response to a state-changing command arrives, the client creates `unconfirmed.<id>.json`. It is then unknown whether the game executed the command. While the file exists, the bundled client sends no further state changes, and it never repeats the earlier one by itself. Reads, `screenshot` and the stopping commands still work: `combat_cancel`, `camera_restore`, `events_stop`, and the `stop` action of `monitor` and `script_trace`.

One of two events allows state changes again:

1. **A late response with the same `id` arrives.** The client matches it to the right request, also while it handles the next one.
2. **You confirm that you checked the state.** Read the game state, then add `-AcknowledgeUnconfirmed <id>` to the next call.

If the state is wrong, restore a save. `-RecoverUnconfirmed <id>` then allows only `menu_open`, `menu_select`, `menu_back` and `save_load`, and the block stays. Name every unconfirmed ID. After you have checked the loaded world, finish the recovery with a read that carries `-AcknowledgeUnconfirmed <id> -BaselineRestored`. A test suite with `-ConfirmBaselineRestore` takes these steps by itself and lifts the block only after it has checked the slot, the world and the baseline fingerprint.

A response confirms the outcome only when `id` and `command` match, `protocol_version` is 1 and `ok` is a boolean. Otherwise the client treats the outcome as unconfirmed.

The outcome is stored in `abandoned.<id>.json`, in the `outcome` field: `response_received`, `unconfirmed`, `late_response_received`, `acknowledged` or `baseline_restored`. A pending `request.json` is never removed or replaced.

### PowerShell client

The included client runs in Windows PowerShell 5.1 and PowerShell 7; the test scripts require PowerShell 7 (pwsh). -SaveJsonPath saves the full JSON response. -ExportCsvPath exports results rows only for raycast_batch and surface_grid.

    $client = '.\client\powershell\Query-DevBridge.ps1'
    $gameRoot = 'C:\Games\Gothic II'
    $payload = @{ default_flags = 1058; probes = @(@{ start = @(100, 1000, 200); direction = @(0, -1500, 0) }) } | ConvertTo-Json -Depth 4 -Compress
    & $client -GameRoot $gameRoot -Command raycast_batch -PayloadJson $payload -SaveJsonPath '.\raycasts.json' -ExportCsvPath '.\raycasts.csv'

## Request envelope

    {
      "id": "agent-0001",
      "command": "ping",
      "protocol_version": 1,
      "expires_at_unix_ms": 1795700000000
    }

- id: required, 1–80 ASCII letters, digits, period, underscore, or hyphen; period and double-period are invalid.
- command: required; 1–64 UTF-8 bytes with no embedded NUL. An unknown but syntactically valid name receives an unknown_command response.
- protocol_version: optional for older clients; if absent, the request is interpreted as version 1. Other versions receive protocol_version_unsupported.
- expires_at_unix_ms: recommended absolute Unix time in milliseconds. The maximum accepted lifetime is 180 seconds. Older clients may omit it; for those requests, the plugin uses the request-file timestamp and a 120 second maximum age.

At request admission, the plugin first rejects an expired deadline as `timeout`. After processing begins, it checks cancellation and expiry at checkpoints; player-control operations have additional completion codes described below. A client may create `cancel.<id>`; the plugin checks it at safe checkpoints, including between frames during multi-frame scans. If cancellation and expiry are observed in the same check, `cancelled` takes precedence. Cancellation does not interrupt an engine call already in progress. `camera_restore` ignores cancellation markers, but the request still needs a valid envelope and an unexpired deadline.

After its own timeout, the bundled client writes a marker only if `request.json` still contains its ID, then waits up to ten seconds for a response. It does not delete a pending request. If no acknowledgment arrives, it exits with an error and leaves the file state for inspection. [Unconfirmed requests](#unconfirmed-requests) describes the next steps.

## Response envelope and errors

Every response contains id, command, protocol_version, plugin_version, and ok. Error responses also contain:

    {
      "ok": false,
      "error_code": "world_not_ready",
      "error": "no world is currently loaded"
    }

The legacy error string is preserved. Clients should branch on error_code. Since version 1.0.0 every response with `ok:false` has both. When the engine refused or did not confirm the operation and there is no more precise code, `error_code` is derived from the status: `operation_rejected`, `operation_failed` or `operation_unconfirmed`.

| Error code | Meaning |
| --- | --- |
| invalid_request | Invalid request field, type, range, vector, flag, or deadline. Used after a valid envelope is read; some structural failures receive no response, as described below. |
| protocol_version_unsupported | The requested protocol version is unsupported; the response includes `supported_protocol_versions`. |
| request_file_error | The plugin cannot read the request file timestamp for a legacy request without `expires_at_unix_ms`. |
| timeout | The request deadline passed before processing started or completed. |
| cancelled | The plugin observed `cancel.<id>` at a checkpoint; cancellation takes precedence over expiry in that check. |
| world_not_ready | The game world or required parser is unavailable. |
| world_changed | The world changed during a multi-frame scan; partial results were discarded. |
| capability_disabled | A state-changing or configuration-backed command is disabled or unconfigured. |
| unknown_command | The command name is unsupported. |
| unsupported_scenario | The scenario name is not present in the local `scenario_dispatch.scenarios` map. |
| scan_failed | General `raycast_batch` or `surface_grid` execution failure; details are in `error`. |
| parser_unavailable | The Daedalus parser is unavailable. For `script_trace` also when the interpreter code in the game differs from the supported version; the trace then changes nothing. |
| configured_symbol_missing | The configured symbol name was not found in the Daedalus parser. |
| configured_symbol_unavailable | The parser found the symbol index but did not return an available symbol object. |
| configured_symbol_type_mismatch | A configured symbol is not a scalar Daedalus integer variable. |
| configured_symbol_not_writable | The scenario queue symbol is constant and cannot be written. |
| scenario_queue_busy | The configured queue symbol is nonzero, so the previous request has not been consumed. |
| camera_unavailable | The camera or its VOb is unavailable. |
| target_vob_not_found | The VOb named by `target_vob` in `camera_set` was not found. |
| internal_error | Unexpected plugin exception; check `diagnostics.jsonl`. |

### Rejections without `response.json`

The plugin publishes a response only when it can read a valid JSON object with a safe `id` and `command`. Invalid JSON or missing/non-string `id`/`command` fields are logged as `malformed_request`. An invalid `id`, or an empty `command`, a command longer than 64 UTF-8 bytes, or one containing NUL is logged as `invalid_request_identity`. In either case the request is rejected without a response. An unsupported command name that meets the syntax limits returns `unknown_command`. A file larger than 64 KiB is logged as `request_too_large` and removed.

Exchange-folder or request-file access failures (`exchange_directory_unavailable`, `request_file_unavailable`) and response publication failures (`response_write_failed`, `response_request_mismatch`) can also leave no new response. When publication fails, the plugin retries if it is still handling the same request. Always match the `id` in `response.json` and inspect `diagnostics.jsonl` when something goes wrong; an older response file does not confirm the current request.

### Diagnostic codes in `diagnostics.jsonl`

Every error code returned in `error_code` is also written to diagnostics. The following codes concern the file layer, render hook, or heartbeat and are not protocol responses by themselves:

| Diagnostic code | Meaning |
| --- | --- |
| exchange_directory_unavailable | The plugin cannot create or access the exchange folder. |
| request_file_unavailable | The request file cannot be inspected or read, for example while another program holds it. The plugin does not remove such a request and tries again. |
| request_too_large | The request exceeds 64 KiB; the file is removed without a response. |
| malformed_request | The JSON or envelope lacks valid string `id` and `command` fields; the file is rejected without a response. |
| invalid_request_identity | `id` is invalid, or `command` is empty, longer than 64 UTF-8 bytes, or contains NUL; the file is rejected without a response. |
| protocol_version_unsupported | The protocol version is unsupported; in addition to the diagnostic, the client receives an `error_code` response. |
| response_write_failed | Response publication failed; the plugin retries for the active request. |
| response_request_mismatch | `request.json` no longer contains the active `id`; the plugin does not publish a stale response. |
| heartbeat_write_failed | The temporary heartbeat file could not be written. |
| heartbeat_publish_failed | The heartbeat file could not be published. |
| heartbeat_error | An unexpected exception occurred while writing the heartbeat. |
| player_ai_hook_error, npc_damage_hook_error, parade_hook_error | An observation in an engine hook failed. The game goes on, and the active control ends with the reason `controller_error`. |
| render_hook_processing_error | An unexpected exception escaped per-request handling in the render hook. |

## Capabilities

ping returns plugin and protocol versions, world_ready, and capabilities. read_only lists observation commands; mutating reports whether state-changing operations are available. A true value means a capability is enabled or configured; it does not guarantee that the world, camera, or target is available when called. player_control in the mutating group is an umbrella flag, not a command.

Example response with default configuration:

    {
      "plugin": "ZenGinDevBridge",
      "plugin_version": "0.4.0",
      "protocol_version": 1,
      "world_ready": true,
      "capabilities": {
        "read_only": {
          "ping": true,
          "vob": true,
          "raycast": true,
          "raycast_batch": true,
          "surface_grid": true,
          "camera_get": true,
          "vob_search": true,
          "vob_hierarchy": true,
          "npc_search": true,
          "npc_inspect": true,
          "player_state": true,
          "player_collision": true,
          "waypoint_search": true,
          "waypoint_inspect": true,
          "waynet_local_graph": true,
          "waynet_nearest": true,
          "waynet_check": true,
          "waynet_route": true,
          "daedalus_search": true,
          "daedalus_read": true,
          "mover_inspect": true,
          "monitor": true,
          "screenshot": true,
          "scenario_status": false
        },
        "mutating": {
          "camera_set": false,
          "scenario_start": false,
          "player_teleport": false,
          "player_turn": false,
          "player_move": false,
          "player_walk_to": false,
          "player_control": false,
          "camera_restore": true
        },
        "config_valid": true,
        "camera_control_enabled": false,
        "player_control_enabled": false,
        "scenario_dispatch_enabled": false
      }
    }

## Commands

### ping

No additional fields. Returns plugin identity/version, world_ready, stage (retained for older clients), and capabilities.

### vob

    {"command":"vob","name":"PC_HERO"}

Returns found; when found, also returns name, class, matrix, bbox3d_min, bbox3d_max, collision flags, and collision_object_present.

### raycast

    {"command":"raycast","start":[100,1000,200],"direction":[0,-1500,0],"flags":1058}

start and direction are finite [x,y,z] vectors with absolute components no larger than 10,000,000. flags is an integer from 0 to 32,767. The result has hit, ray length, hit position/height/normal, geometry kind, and material/VOb data when available.

Coordinates are Gothic world positions in raw engine units; the plugin does not convert them to meters. X and Z are horizontal axes, and Y is vertical. direction is a displacement vector, not a unit vector: the ray endpoint is start + direction and its length is the vector's magnitude. flags is a bitmask passed to zCWorld::TraceRayNearestHit:

| Value | Flag |
| ---: | --- |
| 1 | zTRACERAY_VOB_IGNORE_NO_CD_DYN |
| 2 | zTRACERAY_VOB_IGNORE |
| 4 | zTRACERAY_VOB_BBOX |
| 8 | zTRACERAY_VOB_OBB |
| 16 | zTRACERAY_STAT_IGNORE |
| 32 | zTRACERAY_STAT_POLY |
| 64 | zTRACERAY_STAT_PORTALS |
| 128 | zTRACERAY_POLY_NORMAL |
| 256 | zTRACERAY_POLY_IGNORE_TRANSP |
| 512 | zTRACERAY_POLY_TEST_WATER |
| 1024 | zTRACERAY_POLY_2SIDED |
| 2048 | zTRACERAY_VOB_IGNORE_CHARACTER |
| 4096 | zTRACERAY_FIRSTHIT |
| 8192 | zTRACERAY_VOB_TEST_HELPER_VISUALS |
| 16384 | zTRACERAY_VOB_IGNORE_PROJECTILES |

The example value 1058 combines zTRACERAY_VOB_IGNORE (2), zTRACERAY_STAT_POLY (32), and zTRACERAY_POLY_2SIDED (1024).

### raycast_batch

    {
      "command":"raycast_batch",
      "default_flags":1058,
      "probes":[
        {"start":[100,1000,200],"direction":[0,-1500,0]},
        {"start":[120,1000,200],"direction":[0,-1500,0],"flags":1058}
      ]
    }

Accepts 1–256 probes. The plugin traces at most 16 probes per frame and returns ordered results after completion.

### surface_grid

    {
      "command":"surface_grid",
      "center":[100,1000,200],
      "radius_x":20,
      "radius_z":20,
      "spacing":20,
      "down_range":2000,
      "include_bbox":false
    }

Radii are 0–5,000, spacing is 10–5,000, down range is 10–100,000, and the generated grid is limited to 121 samples. The plugin processes up to 3 samples per frame. Each row compares visual/static-world/dynamic-VOb raycasts and player floor/water/ceiling support. include_bbox adds a VOb bounding-box trace.

`surface_grid` and `character_support` provide geometry measurements and a current read of the player's collision object. They do not simulate character walking: they do not predict paths, stair traversal, jumps, animation, or AI reactions. Use them to diagnose surfaces and collisions, not as a complete navigation or walkability test.

### camera_get

No additional fields. Reads camera transforms, camera VOb data, and camera AI mode/flags when available.

### camera_set — state-changing, disabled by default

    {"command":"camera_set","position":[100,300,400],"look_at":[0,100,0]}

Provide either look_at as a finite vector or target_vob as a VOb name. The first change saves the original transform and camera AI flags. Further updates keep that original restore point. The plugin applies the transform only while the same camera and world remain current. Call camera_restore when the camera task is complete.

### camera_restore — recovery command

No additional fields and available even when camera control is disabled. The request still needs a valid envelope and an unexpired deadline. The response reports restored, camera_ai_restored, and world_matched. The transform is restored only if the same saved world, camera, and camera VOb are still current. Camera AI flags are restored separately if the original AI object is still present. If there is no active override or the objects changed/became unavailable, the corresponding fields are false; the saved restore point is then cleared and cannot be retried. A world change discards the saved point safely without dereferencing stale pointers.

### scenario_start — state-changing, disabled by default

    {"command":"scenario_start","scenario":"example_step"}

Dispatch is available only when enabled and configured locally. The plugin writes the configured integer into the configured Daedalus symbol; it never calls a parser function from the render hook. The integer must be in the range 1–32,767. The scenario name is a local map key and is not built into the public plugin.

The plugin remembers the last dispatched scenario name/ID pair in the current world. Sending that same pair again returns `ok: true` and `already_dispatched: true`, but does not write it to the queue again—even if the mod has already cleared the queue symbol. A new dispatch is allowed after another scenario is successfully queued, after the world changes or after a save is loaded, also of the same world. This guard prevents accidental duplicates but means that retrying the same scenario in one world needs a planned reset through a different scenario or a world change.

### scenario_status — configuration-backed read

No additional fields. Reads configured Daedalus integer symbols. The response includes a scenario_status object plus flat aliases matching the locally configured keys, which lets existing environment-specific test clients keep their expected response fields.

## Commands added in v0.2.0

This section describes commands in the public [v0.2.0 pre-release](https://github.com/Scammers7531/ZenGin-DevBridge/releases/tag/v0.2.0). The protocol remains at version 1; existing commands keep their request formats.

### VOb search

    {"command":"vob_search","name_contains":"CHEST","class_contains":"zCVob","center":[0,0,0],"radius":5000,"sort_by":"distance","limit":25,"offset":0,"scan_limit":20000}

Optional filters are name_exact, name_contains, and class_contains. Set the reference point with center or center_vob, never both. radius (0–100000) requires a reference point; sort_by supports only distance. limit is 1–100, offset 0–100000, and scan_limit 1–200000. A single request has an internal 15 ms scan budget. The response contains results, nodes_scanned, total_vobs, scan_truncated, and scan_time_limited. offset pages matches from the current scan; the API does not provide a cursor to resume a scan interrupted by the time limit.

### VOb hierarchy

Empty ancestors and children arrays mean that the current world returned no parent or child links for a valid target node. This is not a request error or proof that the entire world has no hierarchy.

    {"command":"vob_hierarchy","name":"PC_HERO","children_depth":3,"max_nodes":128}

name identifies the exact VOb. children_depth is 0–8 (default 2), and max_nodes is 1–256 (default 64). The response contains target, ancestors, children, children_nodes_scanned, and children_truncated. The number of ancestors is capped at 64.

### NPC search and inspection

    {"command":"npc_search","name_contains":"GUARD","instance_contains":"MIL","guild_contains":"GUARD","center_vob":"PC_HERO","radius":5000,"limit":25,"offset":0,"scan_limit":20000}

npc_search filters by name_contains, instance_contains, and guild_contains. Results include a current unique `vob_id` for interaction commands. center or center_vob sorts results by distance; radius (0–100000) requires one of those fields. limit is 1–100, offset 0–100000, scan_limit 1–200000; filters are limited to 128 characters. A scan has a 15 ms time budget. Partial scans are reported through scan_truncated and scan_time_limited.

    {"command":"npc_inspect","name":"NPC_VOB_NAME","inventory_limit":8}

npc_inspect takes the VOb name of an NPC and inventory_limit 0–16 (default 8). It returns available information about its instance, position and orientation, health, life state, guild, AI, routine and current action, movement target, combat, waypoint, animation, dialogue, perception, and inventory. Optional data is omitted or marked unavailable; the plugin does not infer it.

`life.immortal` reads the immortality flag and `life.flags` the raw NPC flags. `combat_profile` contains strength, dexterity, the engine fight tactic ID, and `hit_chance` values. Absence of the flag does not guarantee damage in every situation.

Use `vob_id` from the current `npc_search` instead of `name` when identifying a specific NPC. When both fields are present, `name` takes precedence as in v0.4.5.

The `perception` object contains raw `active_raw`, `active_time_raw`, and `active_delta_raw` fields from `oCNpc`, plus `registered_callbacks`: the IDs of `NPC_PERC_*` entries for which `HasPerception` returns true, together with the raw `function_id` from `GetPerceptionFunc`. `registered_count` reports the number of such entries. `player_state` returns the same object for the player. These are engine fields and callback registrations, not a perception event history, a list of recently noticed objects, or proof that a script function ran.

In the `dialogue` object, `active` means the NPC participates in the active dialogue manager or a visible conversation view. `participant_link_active` separately reports whether `talkOther` points to another character; that link alone does not prove a conversation is in progress. `manager_active` and `conversation_view_visible` expose the evidence sources.

### Player state and collision diagnostics

player_state takes no additional fields. Optional `include_ledge_probe:true` adds `ledge_probe` with `available`, `can_jump_ledge`, `climb_range` and `jump_range`. This calls the engine check at the current position and orientation. The result does not prove a successful climb. Compare position, body state and ground after movement to verify it. It returns the same information groups as npc_inspect for the player, the player flag, available oCAIPlayer data (movement, velocity, foot and head height, ground contact, falling, and sliding), collision_support, and a helper ground_probe.

player_collision takes no additional fields. It returns character_support, four obstacle raycasts: forward and backward for 180 units, left and right for 140 units, plus available movement and collision state. full_character_simulation is false in the response: these are engine reads and probes, not a full collision simulation or proof that the character can traverse a route.

### WayNet

    {"command":"waypoint_search","name_contains":"WP","limit":64,"offset":0}

waypoint_search accepts name_contains and/or exact name; limit is 1–256, offset is 0–100000. waypoint_inspect requires an exact name. Both responses describe the waypoint position and its available connections.

    {"command":"waynet_nearest","position":[0,0,0]}

Alternatively, waynet_nearest accepts a VOb name in vob. waynet_local_graph requires center (a waypoint name) and optionally accepts depth 0–8 (default 2) and max_nodes 1–256 (default 64). waynet_check accepts component_scan_limit 1–100000 (default 100000); it reports waypoint and edge counts, isolated points, dangling edges, and a sample of weakly connected components. Sample lists are bounded.

    {"command":"waynet_route","start":"WP_START","target":"WP_END","max_nodes":20000}

waynet_route runs bounded Dijkstra over WayNet edges. It uses a positive edge cost, or Euclidean distance between points when no cost is available. max_nodes is 1–100000. The response explicitly reports algorithm and physical_walkability_verified:false. A graph route is neither the AI's navigation result nor a guarantee that the character can traverse the world.

### Daedalus reads and mover inspection

daedalus_read can also read constants. Class variables return metadata only with value_available:false because they require an active instance context. Array reads are limited to the range selected by start_index and count.

    {"command":"daedalus_search","name_contains":"TEST","limit":64,"offset":0,"scan_limit":20000}

daedalus_search returns symbol metadata; limit is 1–256, offset 0–100000, scan_limit 1–100000, and the filter is limited to 128 characters. The scan is capped at 15 ms. daedalus_read requires symbol and optionally accepts start_index 0–4095 and count 1–256. Reads support int, float, and string, including arrays within the requested range. Strings are truncated after 4096 bytes. Unsupported types and class variables return value_available:false with value_reason. The plugin does not write arbitrary Daedalus symbols.

For `daedalus_search`, optional `start_index` selects the beginning of the table scan. The response includes `total_symbols` and `next_index`; when the scan is incomplete, a later request can use `next_index` as `start_index`. `offset` skips matches within that scan.

    {"command":"mover_inspect","name":"MOVER_VOB_NAME"}

mover_inspect only reads zCMover state, movement parameters, position, and up to 64 keyframes. related_target is informational only. trigger_invoked is always false; this command does not activate the mover. While event recording is active, each successful call emits world.mover_observed with the same snapshot; this is not continuous monitoring.

### Player control — opt-in

Movement uses an oCAIHuman::DoAI hook, not direct position changes or a custom physics simulation. The hook injects input only for the current living player's AI in the same world. Immediately before the original DoAI call, it sets the selected key, increments control_ai_frames, calls the original AI exactly once, and restores the key state that applied during that frame. The operation saves the previous input state when it begins; when it ends, the plugin restores that state, clears the active operation, and returns input_released:true.

After releasing input, movement operations sample the position asynchronously for up to 1200 ms. `position_settled` means the position remained within a 3-unit radius for at least 200 ms; `settlement_ms` reports the duration of this phase. `player_walk_to` returns `target_reached` only after settling inside the requested tolerance. If the player settles beyond the target, the response uses `target_overshot`; if a stable position inside tolerance is not found within 1200 ms, it uses `movement_unsettled`. Cancellation and the request deadline are checked during settling too. A world change or player loss ends any movement operation; `player_walk_to` also ends if HP drops or a hostile target appears. These paths do not inject input again after it has been released. Walking to a target supplies an additional `GAME_SLOW` input, reported by `movement_modifier`; the field is `null` for other movement operations. `elapsed_ms` includes the settlement wait.

control_ai_frames only confirms that input reached the hook. distance_moved is the actual 3D Euclidean distance in raw Gothic world units. player_walk_to sets a normalized horizontal heading once with SetHeadingAtWorld, then emulates forward input through normal AI processing. It does not use pathfinding, avoid obstacles, or simulate physics or animation.

At render-hook checkpoints, cancellation is checked before the overall request deadline; if both are observed together, cancelled takes precedence. Expiration of the player_move duration returns duration_elapsed even at zero distance. player_walk_to returns target_reached when within tolerance, movement_stalled when progress stops, or movement_timeout when its operation duration expires before arrival. Expiration of the overall request deadline during control also ends the operation as movement_timeout. Cancellation, expiration, world change, player loss, and errors restore input and clear the active control operation.

player_teleport, player_turn, player_move, and player_walk_to are disabled by default. They require allow_player_control:true in local configuration and a ping result with capabilities.mutating.player_control:true. The player_control field in capabilities.mutating is an umbrella availability flag, not a command name.

    {"command":"player_teleport","waypoint":"WP_TARGET","look_at":[0,0,0]}

player_teleport requires position or waypoint; look_at is optional. It returns the previous, requested, and actual positions. It uses SetPositionWorld; the engine revalidates collision on its next movement frame. Teleporting is not a walking test.

    {"command":"player_turn","look_at":[100,0,200]}

player_turn changes the player's horizontal heading. look_at must differ from the player's current position horizontally.

    {"command":"player_move","direction":"forward","duration_ms":1000}

player_move accepts direction: forward, backward, strafe_left, or strafe_right and duration_ms 100–30000 (default 1000). It injects the player's input immediately before that player's AI is processed, then restores the previous key state when it ends. The response includes start and end positions, distance_moved, elapsed_ms, input_released, world_matched, and control_ai_frames—the number of AI frames in which the plugin supplied input. In scripted scenes or when movement is blocked, the command may finish without moving the player; check distance_moved instead of assuming movement from the reason alone.

In earlier build A6107754, control responses also include `direction`, `movement_method`, `orientation_restored`, and `input_state_frames`. The last field counts AI frames in which the state of the injected input read as active; it does not by itself prove movement. `movement_method` is `engine_direction_input` for forward/backward movement, `lateral_heading_forward` for strafe, and `forward_to_target` for `player_walk_to`. `orientation_restored` confirms restoration of a temporarily changed heading; it is also true when a command did not change heading.

In the isolated v0.2.0 testbed (Gothic II 2.6 (fix), Union 1.0M, `useGothic1Controls=1`), a 1,014 ms / 87 AI-frame `strafe_left` test moved 0.092 units, and a 1,014 ms / 83-frame `strafe_right` test moved 0.108 units; X/Z remained unchanged in both cases, and input was released. The tests used an open, supported `NW_NATURE_PATH_05` patch. In that historical build, the code mapped these requests to `GAME_STRAFELEFT` (18) and `GAME_STRAFERIGHT` (19), and the testbed contained `keyStrafeLeft=d3001e00` and `keyStrafeRight=d1002000`.

On earlier build A6107754 (SHA-256 `A6107754FFF3DDBDCC3066311D4735406874CF3805308E40E6DCDF6262BC9D1F`), `player_move` performs strafe by temporarily setting a heading perpendicular to the starting direction and applying `GAME_UP`; it restores the prior heading when the operation ends. In separate runs after freshly loading test slot 10, with a weapon drawn, `strafe_left` moved the character from `[30702.890625,4540.33984375,-19601.953125]` to `[30646.787109375,4546.50830078125,-19840.306640625]`: 244.945 units of total movement and −244.855 units of signed lateral displacement. `strafe_right` moved the character from `[30702.640625,4539.25048828125,-19603.56640625]` to `[30655.12890625,4546.99755859375,-19839.59375]`: 240.886 units of total movement and +240.755 units of signed lateral displacement. Both results had the expected direction sign, `input_state_frames` 59/76, `control_ai_frames` 59/76, `orientation_restored:true`, `input_released:true`, `world_matched:true`, and HP 40→40. On release 897E0102 the fallback was confirmed again: 129.107 units left and 127.883 right, with the expected lateral projection, released input, and restored orientation. Native `GAME_STRAFELEFT/RIGHT` input remains unconfirmed. Report positions and `distance_moved`, since frame counts and `reason=duration_elapsed` do not prove movement.

For comparison, a brief manual hold of the ordinary Strafe Left and Strafe Right keys at the same spot and in the same profile changed the position from `[31345.0,4566.6099,-19282.0]` to `[31695.9531,4579.3496,-19281.4141]` (X +350.9531), and from `[31345.0,4566.5381,-19282.0]` to `[30685.5508,4563.0791,-19280.9531]` (X −659.4492), respectively. Thus the world and normal Gothic keyboard input allowed lateral movement. The historical failure was in the plugin input path; candidate A6107754 uses the fallback method described above. Treat strafe as confirmed for that method on A6107754, not as confirmation of native side-input handling. `player_walk_to` also turns the character and walks forward, but does not measure lateral movement.

An earlier `player_move forward` response ended at `[31554.6699,4557.1162,-19128.9570]`; a separate, later `player_state` read returned `[31538.0820,4564.9063,-19201.3184]`, a position about 74.646 units away. Both code paths use the same VOb world-position source, and the distance is the ordinary Euclidean norm. The delta is almost parallel to the preceding movement direction (cosine 0.99999) and corresponds to about 0.30 seconds at the earlier walking speed. This is consistent with a later world-state read after time passed; because the exact interval and input state were not recorded, the specific cause cannot be established. There is no evidence of a position-source or distance-calculation bug.

    {"command":"player_walk_to","waypoint":"WP_TARGET","duration_ms":5000,"tolerance":100,"stagnation_ms":2500}

player_walk_to requires target coordinates or a waypoint name. It accepts duration_ms 100–30000 (default 5000), tolerance 20–1000 (default 100), and stagnation_ms 500–10000 (default 2500). It sets the heading and supplies forward input together with `GAME_SLOW` while the player's AI is processed. It does not compute obstacle-avoiding paths. The response includes positions, distance, target_distance, target_reached, reason, movement_modifier, position_settled, settlement_ms, input_released, and control_ai_frames. Lack of progress ends the operation with movement_stalled. On timeout, cancellation, world change, or player loss, the plugin releases the input.

### Screenshot and monitoring

screenshot takes no additional fields. After rendering the current frame it saves a 32-bit TGA in the exchange directory using a generated safe name, devbridge-<id>.tga. Existing files are not overwritten. The response returns filename, path, format, bytes, and capture_stage. The plugin supplies the image; the client is responsible for interpreting it.

    {"command":"monitor","target_type":"player","duration_ms":5000,"interval_ms":250,"max_samples":20,"stagnation_ms":1000,"reference_vob":"NPC_VOB_NAME"}

target_type is player, npc, or mover; npc and mover require target with a VOb name. Optional reference_vob adds reference_distance. duration_ms is 100–30000, interval_ms 50–5000, max_samples 1–256, and stagnation_ms 0–10000. The monitor returns position samples and, depending on the target, NPC, movement, or mover keyframe data. It ends on elapsed time, sample limit, or no-progress detection. The request remains subject to its deadline and cancel.<id> marker; timeout/cancellation returns an error and clears the active request. Only one monitor or player-control operation can run at a time.

### Additional error codes

| Error code | Meaning |
| --- | --- |
| vob_search_unavailable | VOb class metadata is unavailable. |
| vob_not_found | The requested VOb or reference point was not found. |
| vob_hierarchy_unavailable | The VOb tree node is unavailable or changed. |
| npc_search_unavailable | NPC class metadata is unavailable. |
| npc_not_found | The NPC was not found. |
| object_not_npc | The requested VOb is not an NPC. |
| player_unavailable | The player is unavailable, dead, or unconscious. |
| waynet_unavailable | The current world's WayNet is unavailable. |
| waypoint_not_found | The waypoint was not found. |
| object_not_mover | The requested VOb is not a zCMover. |
| event_manager_unavailable | The engine does not expose the event queue required by the interaction. |
| input_unavailable | The game input system is unavailable for player control, or the engine does not accept the submitted movement. Most common cause: the game window is not in the foreground. |
| operation_busy | Another monitoring or player-control operation is active. |
| target_not_found | The monitored target disappeared. |
| reference_not_found | The monitor reference object disappeared. |
| player_changed | The active player object changed during monitoring. |
| movement_stalled | The player's position made no required progress; input was released. |
| movement_timeout | The walk attempt did not reach its target before its deadline. |
| movement_failed | An unexpected movement error occurred; input was released. |
| monitor_failed | An unexpected monitoring error occurred. |
| renderer_unavailable | The renderer is unavailable for a screenshot. |
| screenshot_directory_unavailable | The screenshot output directory could not be created. |
| screenshot_exists | The generated screenshot path already exists; the file is not overwritten. |
| screenshot_capture_failed | The frame buffer could not be copied or prepared. |
| screenshot_save_failed | A valid, non-empty TGA could not be written. |
| screenshot_failed | An unexpected screenshot error occurred. |
## Commands added in v0.3.0

This section describes the 26 commands added in the public [v0.3.0 pre-release](https://github.com/Scammers7531/ZenGin-DevBridge/releases/tag/v0.3.0). The release preserves the 31 commands from v0.2.0 and protocol 1, for 57 commands in total.

### Game state and menus

`game_state` works without an active world when the menu or renderer hook is available. It returns `world_ready`, `world_name`, and states for gameplay, menus, dialogue, cutscenes, inventory, saving/loading, world transitions, death, and input lock. Each state includes a `confirmed`, `likely`, `unknown`, or `unavailable` certainty value; `control_blockers` explains why normal control may be unavailable. An inactive dialogue by itself does not prove that controls are available. The `window_active` field reports whether the game window is in the foreground. The engine accepts movement only from the active window, so `player_move`, `player_walk_to` and `player_navigate` end after about one second with `input_unavailable` when the window is inactive. Reads work as before. The `keyboard_focus` field reports whether the game window has the keyboard focus. Without it the engine rejects control even when another window of the same process, such as the Union splash screen, is in the foreground. Movement commands then bring back the game window and its focus themselves and add `keyboard_focus_restored` to the response. They never cover another program's window. A response with `input_unavailable` contains `input_diagnostics` with the state of the window, the focus and the bound keys.

`menu_state` describes the active menu and selected item. `menu_list` returns a page of items with internal identifiers, display text, action type and action, availability, visibility, and selection state. `offset` ranges from 0 to 150 and `limit` from 1 to 100. Engine identifiers do not depend on the interface language; visible text may be German or Polish.

Set `allow_menu_control:true` in local configuration to enable menu control. Read the list first, select an item with `menu_select`, then activate it using `menu_open` with `confirm_item_id` matching the selected stable ID. Actions identified by their IDs as starting a new game, exiting, deleting, or saving also require `confirm_destructive:true`; a load-menu item is not treated as a save/overwrite operation. `menu_back` sends Escape through the engine handler only when a menu is active; without an active menu it returns `menu_unavailable` and does not open the pause menu from gameplay. An activation response confirms that the engine accepted the action, not its final result; read the menu state again.

    {"command":"menu_select","menu_id":"<menu_id>","item_id":"<item_id>"}
    {"command":"menu_open","confirm_item_id":"<selected_item_id>"}
    {"command":"menu_open","confirm_item_id":"<destructive_item_id>","confirm_destructive":true}

The MENUITEM_LEAVE_GAME_YES item in the exit dialog also requires explicit confirmation.

### Game saves

`save_list` returns pages of slots for the active mod (`offset` 0–100, `limit` 1–100), and `save_inspect` reads metadata for a slot (slot 0–99). Availability depends on the engine save manager being initialized; the plugin does not assume that profiles share a `saves` directory.

Set `allow_save_operations:true` in local configuration. `save_create` uses the engine save mechanism and writes only to a slot in the active mod's save manager. An occupied slot requires both `overwrite:true` and `confirm_overwrite_slot` matching its number. `save_load` requires `confirm_load_slot` matching `slot`, the engine's savegame-load menu to be open, and an existing compatible save. The requested slot must have a visible, selectable row; the plugin selects it and activates it through the engine's normal menu handler. If the load menu is not active, open it first with `menu_select` and `menu_open`. `save_create` and `save_load` responses include a top-level `ok` field: it is `true` for `running`, `loading`, and `completed` statuses and `false` for `failed` and `unconfirmed`. Cancellation does not interrupt an ongoing disk write. `operation_id` lets a caller retrieve the same operation's result again without repeating it; `save_status` exposes the latest status. Using the same `operation_id` for another kind of operation, slot, name or overwrite decision returns `operation_id_conflict` and changes nothing. The plugin remembers the last 64 operations until the game closes. Neither `loading` nor an engine transition by itself is success: the result is confirmed only when loading ends with an active world and a changed world or player context. If no such change occurs within 120 seconds, the result is `unconfirmed`; the response also includes `transition_observed`.

    {"command":"save_list","offset":0,"limit":100}
    {"command":"save_inspect","slot":1}
    {"command":"save_create","slot":2,"name":"DevBridge regression"}
    {"command":"save_create","slot":2,"overwrite":true,"confirm_overwrite_slot":2,"name":"DevBridge regression"}
    {"command":"save_load","slot":1,"confirm_load_slot":1,"operation_id":"load-test-001"}
    {"command":"save_status"}

### Dialogue and world interactions

After teaching ends, top-level NPC topics may appear in `DlgChoice` while the previous `Info` remains set. `dialogue_select` marks the topic in the engine's choice view and confirms it the way the Enter key does. Check the subsequent state with `game_state` or `dialogue_choices`, as the result may appear on a later frame.

`dialogue_state` combines the dialogue manager state with the engine's dialogue views. When `oCInformationManager::Info` does not expose a list, `dialogue_choices` reads the current entries from `DlgChoice`; `dialogue_select` requires a current `choice_id`, optionally with the current `topic`, and rejects stale or unavailable entries as `stale_dialogue_choice`. `dialogue_advance` works only when the engine is not waiting for a choice. It queues one frame of standard `GAME_ACTION` input through `oCAIHuman::DoAI` and immediately returns `status:"submitted"`, `operation_id`, and `result_confirmed:false`. The `dialogue.advance_input_dispatched` event confirms that input passed through an AI frame and was released; it does not by itself prove that the engine advanced the dialogue. The `dialogue.advance_confirmed` event confirms a text, topic, waiting-state, or session change after that frame; `dialogue.advance_unconfirmed` reports input not processed, session/topic/wait-state change before input, world/player change, or no engine progress. Before sending the frame, the code rechecks the session, topic, and waiting states and records the live text; it restores the previous input state afterward. The response retains `engine_handled` for compatibility; this asynchronous path sets it to `false`, which does not report the operation result. `dialogue_history` filters the buffer to `dialogue.*` events; text is read from Gothic's conversation view, ordered by line position, and attached to the session through `dialogue_id`. A speaker name is reported only when the first line matches an NPC name known to the engine; otherwise it remains unavailable. A selected player response is not reported again as an NPC utterance.

`player_state` and `npc_inspect` distinguish an active dialogue from a `talkOther` link alone. `dialogue.active` is confirmed when the character participates in the active manager, or when a conversation view is visible and a participant link exists. `participant_link_active` retains the raw link information.

`npc_interact` checks the NPC's normal availability conditions, focuses it as the target, and uses the `oCAIHuman::DoAI` hook to provide one frame of standard `GAME_ACTION` input. It does not call a Daedalus function or bypass story conditions or the NPC's AI state. A response with `status:"submitted"` only means the input was sent; confirmation is reported separately after an active conversation with that NPC is detected. The input is restored after the AI frame. The command requires both `allow_dialogue_control:true` and `allow_world_interactions:true`.

`vob_focus`, `vob_interact`, and `item_pickup` require a `vob_id` returned by current diagnostics. The handle becomes invalid when the world changes, a save is loaded, the object leaves the world or the game restarts. It never points to another object afterwards. A VOb name is not used as the sole identifier. `vob_focus` sets the focus only for a moment: the engine chooses the focus itself from the position and direction of the hero, so the next request usually sees another object despite `result_confirmed:true`. To keep a target in focus, turn the hero towards it with `player_turn`. `vob_interact` requires a class derived from `oCMobInter`, a distance of at most 300 world units, and approval from the engine's `CanInteractWith`. It then focuses the target and supplies standard `GAME_ACTION` input for one AI frame through the `oCAIHuman::DoAI` hook, restoring the previous input state afterward. It does not send `EV_USEMOB` directly, call script functions, or force the object's state. An engine refusal from `CanInteractWith` returns `interaction_unavailable` before input is sent. A response with `status:"submitted"` only means the attempt was submitted; a later `world.vob_interaction_confirmed` or `world.vob_interaction_unconfirmed` event reports the result observed in the engine. Confirmation can come from an object-state change, player-to-object binding, or player body-state change. No confirmation within 3 seconds means the engine did not start a detectable interaction. `item_pickup` also uses the normal engine path, and its effect must be confirmed with `inventory_list`.

On local x86 Release candidate `94670B13` (SHA-256 `94670B13884712DE48718CE633231F6394C34FE316996F32F3FAF17692645C49`), a slot 10 test sequence confirmed the cycle: `item_drop` reduced the dagger inventory read from 1 to 0, `vob_search` found the dropped `oCItem` `ITMW_1H_VLK_DAGGER` 107.272 units from the player, and `item_pickup` plus the final read restored the count from 0 to 1. The sequence passed 5/5 steps; no save was written. The search returned the intended object but reached its time limit after 17,728 nodes (`scan_time_limited:true`, `scan_truncated:true`), so it does not demonstrate a complete world scan. The candidate is local and unpublished.

During v0.3.0 release testing, a real bed interaction was confirmed through a player body-state change and binding to the object, even though the bed's numeric state did not change. The sleep-time choice view was exposed through the dialogue API as a view associated with `PC_HERO`; current diagnostics do not yet distinguish this object menu from an NPC conversation.

`inventory_list` returns a paged inventory view (`offset` 0–100000, `limit` 1–100). `inventory_use` identifies an item by `instance_id`, optionally with `name_id` to reduce the chance of using the wrong item. It requires `allow_world_interactions:true`; the engine's acceptance or rejection is reported, but the effect must be confirmed by reading state again. The plugin uses potions, food and documents the way the game inventory does: the hero plays the animation, and the item disappears when it ends. The `source` field names the engine path, and `reason` gives the cause of a refusal, for example `item_interaction_active` while the hero is still using the previous item. `journal_read` pages actual journal entries (`offset` 0–100000, `limit` 1–64; up to 512 topics and 128 entries per topic) and supports `section:"all"`, `"missions"`, or `"notes"`.

    {"command":"dialogue_choices"}
    {"command":"dialogue_select","choice_id":"<choice_id>","topic":"<topic>"}
    {"command":"npc_interact","vob_id":"<vob_id>"}
    {"command":"item_pickup","vob_id":"<vob_id>"}
    {"command":"inventory_list","offset":0,"limit":100}
    {"command":"inventory_use","instance_id":1001,"name_id":"ITFO_POTION"}
    {"command":"journal_read","section":"missions","offset":0,"limit":25}

### Runtime events

`events_start` begins in-memory recording, `events_read` returns up to 128 events after a non-negative `after_id` (optionally filtered by an exact `type` of up to 64 characters), and `events_stop` ends recording. The buffer holds at most 256 entries; the response provides the ID range and an `overflow` flag if older entries were evicted. Events include `event_id`, `time_unix_ms`, `type`, available world context, and details. The current implementation records observed world, player, player-health and player-death, pause, menu, dialogue, and save/load changes, as well as API-submitted interaction attempts. VOb interaction results are recorded as `world.vob_interaction_confirmed` or `world.vob_interaction_unconfirmed`; `submitted` alone does not confirm engine action. During recording, successful inspections emit `world.npc_observed`, `world.mob_observed`, `world.mover_observed`, and `world.trigger_observed` as `result_observation` events. Each contains the requested inspection snapshot, not a continuous stream of changes. Consecutive `npc_inspect` samples for the same NPC may also emit `world.npc_state_transition` when the observed life state, action, substate, routine, phase, AI target position, NPC/item target identity, waypoint, enemy/focus, or active perception signature changes. This compares explicit reads, so brief states between reads may be missed. Not all trigger/mover activations, NPC deaths and damage, or journal entries are detected automatically. Recording does not write to disk.

`events_start` optionally accepts `combat_trace:true` to record manually controlled player combat as `combat.human_trace`; both `events_start` and `events_read` return `combat_trace_enabled`. The `oCAIHuman::DoAI` hook samples nine mapped `zCInput` actions (`GAME_ACTION`, directions, strafe, `GAME_PARADE`, and `GAME_SLOW`) before engine AI runs; an event is emitted when input or observed combat state changes, or otherwise at most every 100 ms. Details include positions, distance, health, fight move, defense, weapon mode, and body state for the player and selected enemy. `player_can_parade_target` and `player_can_parade_target_raw` record the point-in-time result of `oCAniCtrl_Human::CanParade` for the selected target; null means the animation controller is unavailable or the target is dead/unconscious. This is only the engine-reported eligibility at sample time, not proof of effective defense against a specific strike; A DLL candidate containing these fields has been built, but their recording has not yet been runtime-verified. `target_selection` identifies whether the target came from `player_enemy` or `focus_vob` and records the `enemy` relation in both directions plus the `IsHostile` result. This distinguishes a merely focused target from the engine's selected enemy, but does not by itself establish that an NPC behaved aggressively. Runtime testing confirmed the target-selection fields and also showed that a dead target can remain focused. The current code records the transition to death, then skips repeated samples for that same dead target; recording resumes when the target changes. The recorder skips frames with an active DevBridge control request, runs only during explicit event recording, uses the bounded event buffer, and does not write files. It observes logical game-action states, not physical key identity or raw device input; brief states between AI callbacks may be missed. A failure while creating a trace event disables combat tracing only; `combat_trace_enabled` reports the current state. For a longer duel, set `capacity` to 2048 and read the events after combat with the exact filter `type:"combat.human_trace"`.

Trace samples also include `forward_world` (the facing vector), the raw engine `fight_range` for both characters, and the `player_can_parade_target` result. The meaning of `fight_range` as actual hit range and of `CanParade` for a specific strike requires runtime verification.

The experimental `client/powershell/Record-HumanCombat.ps1` client starts recording, periodically saves all events to a new JSONL file and stops after Enter in its window. It requires `-GameRoot` and `-OutputPath`; it warns about overflow. Previous candidate `73A64CE2` passed a short runtime test of trace recording and dead-target filtering. The new `player_can_parade_target` fields are present in a built candidate but still need an in-game check.

Each sample also contains the active animation channels of both models: name, frame number, frame count and fade-out state. These fields are experimental and require in-game verification; an animation frame is not an automatically identified attack phase.

While tracing is enabled, all buffered events include `qpc_ticks` and `qpc_frequency` from QueryPerformanceCounter, allowing intervals between input, observations and damage to be compared within one game run. Zero values mean the measurement was unavailable.

The `details.input_qpc_ticks` field marks completion of mapped input sampling before the AI call; the event `qpc_ticks` is captured after AI. Both use `qpc_frequency` and do not indicate the exact physical key-press time.

The client summary includes `combat_trace_samples`; zero means no combat samples were saved and the session cannot be used to analyze those samples.

### v0.3.0 permissions and error codes

Permissions added in v0.3.0 are disabled by default: `allow_menu_control`, `allow_save_operations`, `allow_dialogue_control`, and `allow_world_interactions`. They are separate from v0.2.0 permissions. Configuration is cached after game startup; restart the game after changing it.

| Error code | Meaning |
| --- | --- |
| game_state_blocked | The operation is disallowed in the current world, menu, pause, dialogue, scene, or control-lock state. |
| menu_unavailable | There is no active menu. |
| menu_item_not_found / ambiguous_menu_item | The item ID is absent from the active menu or is not unique. |
| stale_menu | The menu changed after it was read. |
| menu_item_unavailable / menu_selection_failed | The item is hidden or disabled, or the engine rejected the selection. |
| menu_action_confirmation_required / destructive_confirmation_required | Explicit confirmation of the selected item or potentially destructive action is missing. |
| save_manager_unavailable / save_slot_unavailable | The manager or slot is unavailable in the active profile. |
| save_not_found / save_incompatible | The save does not exist in the active profile or the engine marked it incompatible. |
| overwrite_confirmation_required / load_confirmation_required | Confirmation identifying the exact slot to overwrite or load is missing. |
| operation_in_progress | A load operation is already being observed. |
| dialogue_not_active / dialogue_not_waiting_for_choice / dialogue_choice_required / dialogue_view_unavailable | The dialogue manager is not in the required state for reading, choosing, or advancing. |
| stale_dialogue_choice | The choice belongs to an earlier topic or dialogue session. |
| stale_vob_id / invalid_target | The handle is stale or points to the wrong target class. |
| target_too_far / interaction_unavailable | The engine or normal interaction constraints prevent the action. |
| inventory_item_not_found | The requested item is no longer in the inventory. |
| world_changed | The world changed during the request. |

### Comparing state before and after a load

`tests/New-DevBridgeStateSnapshot.ps1` captures API state to JSON and accepts NPC, VOb, mover, and Daedalus symbol names to inspect. `tests/Compare-DevBridgeSnapshots.ps1` compares snapshots and supports `ignore_paths`, `numeric_tolerance`, per-path tolerances, and `expected_values`. The report separates matches, differences, and unavailable data. The scripts require PowerShell 7 and do not write game data into the repository.

    pwsh -NoProfile -File .\tests\New-DevBridgeStateSnapshot.ps1 -GameRoot 'C:\Games\Gothic II' -NpcNames NPC_VOB_NAME -MoverNames MOVER_VOB_NAME -DaedalusSymbols GLOBAL_SYMBOL -OutputPath .\before.json
    pwsh -NoProfile -File .\tests\Compare-DevBridgeSnapshots.ps1 -BeforePath .\before.json -AfterPath .\after.json -RulesPath .\comparison-rules.json -ReportPath .\comparison-report.json

This example rule file ignores capture time, sets position tolerances, and checks the expected world and player health:

    {
      "ignore_paths": ["captured_at_utc", "player.ai.action_elapsed"],
      "tolerances": {"player.position.x": 25, "player.position.z": 25},
      "expected_values": {"world.name": "NEWWORLD.ZEN", "player.health.current": 100}
    }

## Commands added in v0.4.0

The released x86 Release DLL `897E0102` has SHA-256 `897E0102C77477AE26E33D5A4086BAFDF3857879DE7DA5C63AFE9B3793387770`. It retains the 57 v0.3.0 commands and the 22 additions below, for 79 names total; protocol remains version 1. The testbed matrix records runtime evidence for 51 commands. Mock routing 79/79 is separate automated evidence and does not mean every command was fully exercised in runtime. See the [testbed report](archive/testbed/TESTBED-STATUS.en.md) for build-specific results and limitations.

### Combat and damage
Recent v0.4.5 adaptive trials add bounded group-target discovery: while the controller is active, the AI hook registers up to 16 hostile NPCs that the engine updates within 1,800 world units. Additional candidates are filtered by life state and hostility; registration alone does not mean an NPC is already attacking. The controller resets its deadlock detector when it changes targets. When an approach loses progress, it may submit 12 frames of forward-plus-side input once at each escalation level. This is an experimental direction correction, not pathfinding or a guarantee of navigating around obstacles.

On local x86 DLL r10 (`6E3C2E8B29EEA18FAEC8E98003AEE1D7F6CCE186E2CF96D124CF65EDC2DA62BD`), a group trial in slot 10 defeated the first Goblin and switched to a second. The hero moved toward it, and recorded distance fell from about 1,127 to 740 units, but the hero dealt no damage to that target and the controller ended with `no_progress`. A trial without an explicit extra-target list also discovered one Goblin automatically within 1,800 units, defeated the first, then stalled on another. In both trials the hero retained HP, input was released, ping worked, and the save remained unchanged. This confirms discovery, one target switch, and physical movement toward a second opponent, but not completion of a multi-enemy fight. The tested scene contained several Goblins, so it was not an isolated 1v1 duel.

The historical local x86 Release candidate `94670B13` (SHA-256 `94670B13884712DE48718CE633231F6394C34FE316996F32F3FAF17692645C49`) compiled; the protocol mock passed 8/8 groups and routed all 79 commands, and sequence-runner validation passed 13/13. In an additional timing-reduced slot 10 runtime, the player had 40/40 HP when the action began. Goblin move 12 was detected at distance 70.258; input was processed for 3 AI frames and moved the player 10.501 units, after which the Goblin dealt 5 HP (40→35, move 13) 32 ms after `input_processed_at`. Input was released, but the dodge was not confirmed. An earlier trial on this SHA processed 32 frames and moved the player 126.301 units, but the player already had 35/40 HP before the request. Both runs confirm control processing/movement; neither proves that a specific strike was avoided. The candidate remains local and unpublished.

In the runtime test on x86 Release build `7E2C5324` (SHA-256 `7E2C5324274F7C60C6A7CE814CAA9CB78724BC591F13DAD88AD8ECDA33422981`), the controller completed a Gothic runtime fight by defeating the Goblin: 4 confirmed 5 HP hits in 5 attempts, 20→0 HP; one input missed. The hero retained 40/40 HP. The controller made 1 block attempt and sent 3 `EV_PARADE` messages, recorded one defense observation, ended with `target_dead` after 11,063 ms, set `input_released:true`, and passed a follow-up `ping`. `combat.block_observed` reported `guard_release_reason:"target_attack_recovered"`. The test confirms the controller can defeat this opponent, but not effective blocking: no `combat.parry_effect` occurred and no player damage was available to classify as blocked. The testbed was restored to its baseline DLLs/config, all 60 saves were unchanged, and no testbed process remained.

On the previous x86 Release build B2EB22D5 (SHA-256 `B2EB22D537FEFA83FE23BFFB1EC5C65882AAD8DE5EA1F8C01B9BCCCF3ABBAD10`), runtime on owned slot 10 dealt 5 HP to the Goblin (20→15) with one hit. The controller made 1 attack attempt and 2 block attempts, sent 15 `EV_PARADE` messages, recorded 2 defense observations and 632 target attack frames while defending (372 in range), then ended with `max_attack_attempts` and `input_released:true`; controller-result player HP was 40/40. A later Goblin hit (40→35 HP) resolved 573 ms after the controller ended with `victim_defending_before_damage:false` and `victim_can_parade_attacker_before_damage:false`. The `combat.parry_effect` hook recorded no call. This test confirms a normal player hit and guard/orientation behavior, but it does not confirm damage reduction or a successful parry.

Before each `oCMsgAttack::EV_PARADE` message, `combat_block` and the `combat_engage` controller turn the hero toward the current target. The controller's `combat.block_message_submitted` event records `player_fight_move_before_message`, `player_can_parade_attacker_before_message`, and `player_facing_dot_to_target_before_message` before submission. These values describe what was presented to the engine; they do not confirm a defense.

In `combat_block(wait_for_attack:true)` mode, the plugin waits without holding input until the selected NPC's AI hook detects an attack directed at the player. The target hook only arms defense for the current cycle; validation and message dispatch happen in the player's own AI hook. The plugin turns the hero toward the attacker, submits at most one `EV_DEFEND` for the cycle, and holds normal `GAME_PARADE` input only during that cycle. It also checks live `CanParade(target)` and submits at most one `EV_PARADE` for the cycle, only when the result is positive. The initial response has `input_released:true` until an attack is detected; the previous input state is restored when the cycle ends, on cancellation, target loss, or error. `combat.block_defend_message_submitted` and `combat.block_parade_message_submitted` distinguish the two attempts; the final response includes `defend_message_submitted`, `parade_message_submitted`, `defense_state_observed`, and `player_can_parade_frames`. An earlier Gothic II test confirmed entry into `isDefending` and a positive `CanParade` result for 27 frames, but the hero still lost 39 HP (40→1); a successful block or parry was not confirmed. This remains an experimental guard attempt, not proof of effectiveness: confirmation requires linking a specific strike to prevented damage or another observed defensive result.

`combat.block_animation_phase` samples the active target and player animations no more than once every 120 ms during a waiting block attempt; `combat.damage_resolved` attaches both actors' animations at the exact damage-resolution hook. These are timing-analysis data, not proof of effective defense.

The `oCNpc::OnDamage` hook emits `combat.damage_resolved` with HP before/after, `actual_hp_loss`, engine `engine_damage_total`/`engine_damage_effective`, damage/weapon modes, victim facing, attacker, and combat state. The hook does not query extra animations, NPC protection, or per-type damage arrays; `actual_hp_loss` remains the confirmed result measured from the real HP change. The bounded record keeps damage-hook work small and does not change game calculations.

If the target exits its attack moves and starts another attack during `combat_block(wait_for_attack:true)`, the plugin re-arms one `EV_DEFEND`/`EV_PARADE` attempt for that new cycle. The `combat.block_attack_cycle` event and `attack_cycles_observed` result field report recognized cycles. The timeout and restoration of the previous `GAME_PARADE` state remain unchanged.

After the frame is processed, combat_state.last_action for combat_dodge includes the player's position before and after the frame, player_position_delta, movement_observed, player_damage_since_submission, and effect_observation_status. After input release, observation remains pending for a full 250 ms; `effect_confirmed:true` means the player moved more than 1 world unit and no player oCNpc::OnDamage event was recorded during that window. If the player takes damage during input, the result completes early with `effect_observation_reason:"player_damaged_during_input"`. Confirmation means movement without damage in this window; it does not by itself prove avoidance of a specific attack. Compare combat state and damage-event ordering.

`combat_dodge` optionally accepts `wait_for_attack:true`, `wait_for_attack_timeout_ms` (100–10000 ms, default 5000), and `direction` (`backward`, `strafe_left`, or `strafe_right`; default `backward`). In this mode, the plugin waits in the game loop for the selected NPC to perform a hostile attack move within `max(GetFightRange(),100)+50`, then rechecks the move, hostility, and distance immediately before the player AI input. After validation, movement input is sent for up to 12 player AI frames and stops if new damage occurs after input begins. Lateral directions combine backward and strafe input; they do not call the native `StrafeLeft/Right` animation or `CanStrafe`. Damage received while waiting no longer cancels the action: if the target is still attacking, input is sent and the result distinguishes `player_damage_before_input` from `player_damage_after_input`. If an earlier hit has already ended the attack window, the plugin updates its baseline and waits for another window. If the selected NPC has dealt damage while its attack phase is still active, the plugin marks that window as resolved before input and does not send a late dodge for the same attack sequence; it waits until the target leaves its attack moves before arming a response to a later window. Damage from other NPCs is not treated as a hit from the selected target. The initial response has `status:"waiting_for_target_attack"`; `combat_state.last_action` exposes the action ID and waiting status. If the deadline expires without a window, the result is `input_not_processed` with reason `attack_window_not_observed` or `attack_window_missed_before_input`. Rejected attack windows and their move IDs are reported separately. `direction` is available only in the wait mode; without `wait_for_attack`, the existing immediate behavior remains unchanged. After input release, the result remains `pending` for a full 250 ms; only then can `effect_confirmed` mean that the player moved and received no damage during that window. `input_released_at_unix_ms` and `effect_observation_started_at_unix_ms` mark the beginning of that window. On the E993 x86 candidate in Gothic II, the action processed 12 frames and moved the player 32.74 world units before releasing input. The player was already at 30/40 HP before the input due to damage during the preceding approach; no further HP loss was recorded in the 250 ms observation after input. This confirms movement input and release, but not avoidance of a specific strike. Movement confirmed during the observation window still does not prove dodge effectiveness.

On candidate `740B784928475C3CAC4C9CF78BBA2136B9B51E3A8346F60F133BA059B576531E`, two trials with the dagger drawn against a Goblin observed `PREHIT` (move 12) immediately before input. Each processed 12 frames; the hero moved 126.83 and 129.00 world units, remained at 35/40 HP, and took no damage during the full 250 ms after input release. In both trials, the Goblin was subsequently observed in `RUN` (move 1), about 223 units away. This is repeatable evidence that backward-plus-lateral movement interrupted the lunge in these two situations, not proof for other opponents or attack angles. Lateral movement still uses `GAME_DOWN` plus strafe input, not a native dodge animation; each test began after the hero had already taken 5 HP during approach.


`combat_dodge(wait_for_attack:true)` now also checks the selected NPC phase in its AI hook before the engine advances it, then uses ordinary player input. On local x86 DLL `54CEE39606B4CEB5352232C74B5F2E6C9474486E581220EA6685F5AFB277C83C`, a real Gothic II test with the weapon drawn against a Goblin observed `PREHIT` (12) after 515 ms at 152.72 units; the action processed 12 frames, moved the hero 128.92 units, and the target advanced to move 13 at 224.84 units. No new damage appeared during the full 250 ms observation window. Input was released, ping succeeded, and the save stayed unchanged. This confirms reaction, movement, and no damage in one observed sequence; it does not prove effectiveness across attacks or angles, nor a native dodge animation.

\n\nOn local x86 DLL `68D730A5293AFCDD061959D850BC614CE859C211E169C07A6C69A6C3D139A7F3`, a `combat_dodge(wait_for_attack)` trial against a Wolf detected move 13 at 159.36 world units after 4,643 ms, processed 12 frames of backward-plus-lateral movement, and moved the hero by 123.97 units. No further damage was recorded in the full 250 ms after input; the hero remained at 20 HP. Two earlier 10 HP Wolf hits were already in the history before input, so this confirms waiting, movement, and input release in that situation, but does not prove avoidance of a specific strike. A separate full adaptive test on this DLL defeated the Wolf (20→0) in 30,898 ms with 4/5 hits; hero HP stayed 30→30 during the controller after 10 HP lost on approach. Thirteen dodge decisions resulted in five dispatched inputs; there was no block or parry.\n\n`combat_state` is a no-payload read or accepts an optional `target_vob_id` from current `npc_search` results. `can_attack_estimate` uses target life, distance relative to `GetFightRange`, and control blockers; it does not account for every animation, equipment, and collision condition and therefore cannot confirm action availability or a hit. `equipped_weapon` describes a weapon equipped or recognized in a hand, while `hands.right` and `hands.left` report the current hand VObs with their `vob_id` handles. `weapon_mode_raw` comes from `oCNpc::GetWeaponMode`; `animation_weapon_mode_raw` is a separate value from the animation controller. `weapon_drawn_estimate` uses the NPC weapon mode: modes 2–7 mean a drawn dagger, one-handed weapon, two-handed weapon, bow, crossbow or magic; 0 and 1 mean no drawn weapon, and an unknown mode returns `null`.

On local x86 DLL `1C9E27F3418C071A6D53CEAF263D18C8F22B90BA44DE7DF5B22453350A5C9108`, an actual `combat_dodge(wait_for_attack)` trial against a Wolf recorded two 10 HP hits during move 13 at distances 267.6 and 199.3—both outside the input range—and only one rejection for that attack window. The action then detected move 12 after 1.911 s, processed 12 frames of backward-plus-lateral movement, and displaced the hero by 120.79 units. No further damage was recorded in the 250 ms after input release, but both hits occurred before input (40→20 HP). This confirms handling a hit outside range, one rejection per window, movement, and input release; it does not prove avoidance of a specific strike or effective blocking or parrying.

`damage_history` accepts `after_event_id` (a non-negative integer, default 0) and `limit` 1–128 (default 64). It returns up to the latest 128 `oCNpc::OnDamage` hook records, including HP before/after, actual HP loss, available attacker, damage modes, weapon and life states. `attacker_distance_at_resolution` reports the distance recorded by the hook between the victim and a recognized NPC attacker; it is `null` when no such NPC is available. `hp_loss_confirmed` means a positive HP change was read after the engine handled damage. The `victim_defending_before_damage`, `victim_fight_move_before_damage` and `victim_can_parade_attacker_before_damage` fields are captured before the engine damage handler runs; the last field comes from `oCAniCtrl_Human::CanParade` for the attacker reported by the engine and is `null` when the attacker or animation controller is unavailable. These fields describe pre-handler state; they do not prove that a hit was blocked. `victim_defending_at_resolution` remains a post-handler state read.

`weapon_draw` and `weapon_sheath` work without payload fields. The optional `weapon_type` is described in the v0.5.0 extensions. They send the player's event manager the normal engine message `oCMsgWeapon::EV_DRAWWEAPON` or `oCMsgWeapon::EV_REMOVEWEAPON`; they do not directly force equipment slots to change. Drawing requires a weapon in an equipment slot; sheathing can use a weapon recognized in a hand. The response confirms message submission (`message_submitted:true`), not animation completion or effect; read `player_state` or `combat_state` again, including `inventory.hands` and `weapon_drawn_estimate`. No weapon returns `weapon_unavailable`; an invalid state returns `weapon_action_unavailable`.

Single `combat_attack`, `combat_block` and `combat_dodge` accept an optional `target_vob_id`, but the selected NPC must already be set as the player target or focus. Melee attack injects `GAME_ACTION` with `GAME_UP` for one AI frame. With a drawn bow or crossbow, `GAME_ACTION` is held for approximately 600 ms before `GAME_UP` is supplied for three AI frames. Confirm hits with `damage_history`. Block sends an `oCMsgAttack::EV_PARADE` message to the player's event manager and queues the ordinary `GAME_PARADE` input for four AI frames; `combat_dodge` without `wait_for_attack` injects one backward movement frame with `GAME_DOWN` without `GAME_ACTION`. Block and dodge optionally accept `wait_for_attack:true` and `wait_for_attack_timeout_ms` (100–10000 ms, default 5000): the plugin waits until the selected NPC is hostile and enters an attack move within `max(GetFightRange(),100)+50`, then checks the phase again before the player AI input. In this mode, block holds `GAME_PARADE` for up to 480 player AI frames and submits `EV_PARADE` only when the current `CanParade(target)` query returns a positive value; it starts a one-shot `EV_DEFEND` attempt when the request is accepted. A prior run sent the message while `CanParade` was 0 and never entered a defending state even though the window opened later. This remains a timing experiment, not a confirmed successful block. Dodge retains its described movement. The initial block response includes `status:"submitted"`, `message_submitted`, `input_frames`, `input_key:"GAME_PARADE"`, `input_released:true`, and `result_requires_observation:true`; while waiting, `status` is `waiting_for_target_attack`, and `message_submitted` remains `false` until an attack window is validated. A later `combat_state.last_action` reports `defense_state_observed:true` if the engine observed `isDefending` during the input, plus `message_submitted`; this confirms the attempt and defending state, but does not prove that a particular hit was stopped or reduced. Initial attack and dodge responses require a later `combat_state` read to check processing and input release. Processing a dodge also does not prove an avoided hit. Assess the result from before and after positions, combat state, HP, and the ordering of `damage_history` events. The plugin does not force hits or HP.

```json
{"command":"combat_attack","target_vob_id":"<current_npc_vob_id>"}
```

```json
{"command":"combat_dodge","target_vob_id":"<current_npc_vob_id>","wait_for_attack":true,"wait_for_attack_timeout_ms":5000,"direction":"strafe_left"}
```

`combat_engage` starts a bounded local controller. It does not need a client request for every frame. The controller maintains focus on the target, tries to approach using forward input, may submit a standard engine message to draw the weapon already equipped by the player, makes a limited number of attack attempts, and tries to block when target diagnostics show an attack move. After an attack is submitted, the controller may open a post-attack guard if the target begins an attack move inside the guard trigger range before the next action. Within a guard window of up to 8 s, it renews `oCMsgAttack::EV_PARADE` every 80 ms only while the target is performing an attack move, is hostile, and remains in range. The guard releases 3 s after the last detected target attack move or when the 8 s limit is reached. When submitting a guard and on each player AI frame, the controller aligns the player horizontally toward the target and keeps `GAME_PARADE` set before the next target AI frame; it holds the key between player AI frames and restores the prior state when the guard window closes or the controller finishes. The controller makes at most one automatic block attempt between player attack attempts. If that guard has been used while the target is still attacking, status sets `action_state:"waiting_for_target_recovery"` and waits for the target's move to end before counterattacking. `block_message_submissions` counts messages, while `block_input_submissions` and `block_input_state_frames` count frames where the controller set `GAME_PARADE` and read it as active; defense state, input, or animation overlap alone does not prove a hit was blocked. After reaching `max_attack_attempts`, the controller sends no further attacks but waits up to 4 s for the final attempt to resolve and its guard window; a success condition, health floor, timeout, or lost target can still end the operation earlier. While the player is in an attack, defense, or hit-recovery animation, the controller sets `action_state:"waiting_for_player_recovery"` and waits before another attempt. It does not select or create a weapon, pathfind, or automatically dodge. On DLL 43D4, the controller defeated `YGOBBO_GREEN` (20→0 HP) with two confirmed hits in 10.573 s; the player ended that fight at 40/40 HP with `input_released:true`. A separate `first_hit` test confirmed a 5 HP Goblin counterattack (40→35), after which the controller stopped and released input. The opponent continued attacking after the operation ended and later killed the player (40→0), so this was not a player-death test during an active controller. On earlier DLL 5AD6FBB1, the armed controller made one attack, submitted 25 guard messages, and observed `isDefending` for 160 frames; the player remained at 40/40 HP, but the Goblin did not hit during the guard. Effective damage reduction is unconfirmed. Local configuration `allow_combat_control:true` is required. In adaptive mode, a duel request with no non-empty `target_vob_ids` list ends when the current target is neutralized. Supplying additional IDs in `target_vob_ids` explicitly enables group continuation and lets the controller choose another target. During group fights, an active guard keeps focus on its live target; if that guarded target disappears, dies, or becomes unconscious, the controller cancels its pending guard message, restores the prior `GAME_PARADE` state, and attempts to select another valid target. A candidate is considered threatening when `IsHostile(player)` is true or its active enemy link points to the player.

On local candidate 2CD77EBC (SHA-256 `2CD77EBC7FB039B646431F9530F0192311285D9A3309B59B274385A9373289FE`), Gothic runtime confirmed defeating `YGOBBO_GREEN`: four 5 HP hits, 7 attack attempts, 20→0 HP, 24,481 ms, player 40→35 HP after one counterattack, and `input_released:true`. The fight recorded 3 block attempts, 3 defense observations, and 448 target attack frames while defending, including 220 in guard range; the only recorded Goblin hit resolved with `victim_defending_at_resolution:false`. Defeat and counterattack are confirmed; effective block mitigation remains unconfirmed.
Runtime on F2A7CD6C (SHA-256 `F2A7CD6C0AD930D881CD0D49213A55EB8AA5649A6AD3254A12F0F1BACC053642`) defeated `YGOBBO_GREEN` in 26.773 s: 7 attempts, 4 confirmed hits, player 40/40 HP. Telemetry recorded 3 guard attempts and 496 target attack frames while defending (226 in range), with no player damage and no `combat.parry_effect`; a specific blocked strike remains unconfirmed. After D378F355, the extra 3 s wait after guard closure was removed; controller updates resume after 50 ms.
On the same DLL, `equipment-change.pl.json` passed all 7 steps in 15.561 s in isolated slot 10. Engine reads confirmed equip, draw, sheath, and `inventory_unequip` with `result_confirmed:true`; the final inventory contained one `ITMW_1H_VLK_DAGGER`, with `equipped_weapon:null` and `weapon_drawn_estimate:false`. The runner saved its report, the follow-up ping passed, and all 60 save files remained unchanged.
The `combat-smoke.pl.json` sequence on F2A7CD6C passed all 8 steps in 30.416 s: `SHEEP` w2-v2 went from 10 to 5 HP after one hit. `combat.damage_resolved` from the `oCNpc::OnDamage` hook confirmed 5 HP; the controller ended with `first_hit`, `input_released:true`, and the player remained at 40/40 HP. Event recording stopped, the follow-up ping passed, and the save files were unchanged.

On the earlier candidate 1108FAC1, the controller set `waiting_for_player_recovery` in 3 of 20 status reads, then resumed attacking. In isolated Gothic, it defeated the target in 10,198 ms: 4 hits of 5 HP each in 6 attempts, reducing target health from 20 to 0; the player ended at 40/40 HP with `input_released:true`. The player took no damage, so the single block attempt did not confirm damage reduction. DLL SHA-256: `1108FAC1AFFC1E4D6256C6BB3D155C4093599354ACE3C0AF6D70403AB3A53F0A`.

On earlier DLL 50550C81, `combat_engage` defeated the target in 6,991 ms: 4 hits in 4 attempts, 100 AI frames, and 20→0 HP; the player remained at 40/40 HP, took no damage, and input was released. `waiting_for_player_recovery` appeared in 1/15 samples. On the previous D3941B21 build, `GAME_PARADE` input was processed but did not enter a defending state. On earlier DLL 5AD6FBB1, the controller submitted 25 `EV_PARADE` messages after its final attack; `isDefending` was observed for 160 frames and the player remained at 40/40 HP. The Goblin did not hit during the guard window, so damage reduction remains unconfirmed. Earlier DLL SHA-256: `5AD6FBB1946162DE396E2F143547D0748CE8164DC27861B57BF3F6E3ACE692EC`.

On build 57514702, isolated Gothic runtime confirmed an early PREHIT observation and EV_PARADE submission from the before_engine_ai hook after the player entered guard range. One attempt sent 11 messages, and the engine reported isDefending for 177 frames; the player remained at 40/40 HP, the Goblin at 20/20 HP, and no hit resolved during the guard. The controller ended after 4,648 ms with reason:max_attack_attempts and input_released:true; a follow-up ping succeeded. This confirms early submission and an observed defense state, but not damage reduction or target defeat on this DLL. SHA-256: 57514702A7FE11752674D31BD7E1EF5CDA114A4BBD9CAA76570CB25D23A0086C.

On historical DLL B9F0E1E9, SHA-256 B9F0E1E9978D3051921331CD09F3989BA48158630BD1DEBDF3A1878FF92DBC96, isolated runtime detected PREHIT at move 12 and sent EV_PARADE before the next AI frame. At move 13/COMBOZONE, the Goblin hit the player for 5 HP and the player hit the Goblin for 5 HP in the same window; the incoming damage resolved with victim_defending_at_resolution:false. Later, runtime recorded 3 EV_PARADE messages, 51 isDefending/PARADE frames, and 0 damage events resolved during defense. Result: 1 attack attempt, 1 block attempt, 4,100 ms, max_attack_attempts, input_released:true; the follow-up ping worked. This does not confirm damage reduction or target defeat.

```json
{"command":"combat_engage","target_vob_id":"<current_npc_vob_id>","max_duration_seconds":45,"max_attack_attempts":20,"required_hits":1,"minimum_player_health":1,"no_progress_seconds":12,"stop_condition":"first_hit"}
```

`max_duration_seconds` is 5–120 (default 45), `max_attack_attempts` is 1–100 (default 20), `required_hits` is 1–50, `minimum_player_health` is 1–100000, and `no_progress_seconds` is 3–30. `stop_condition` accepts `first_hit`, `hit_count`, `target_neutralized`, or `target_defeated`; `target_defeated` is an alias for neutralization, which includes death or unconsciousness. The result separates `attack_attempts`, `confirmed_player_hits`, `target_hp_loss`, target state, player health, `reason`, and `input_released`. Success requires reaching the stop condition; starting the controller or sending input is not success.

`combat_status` with no fields returns the active or last result; optional `combat_id` selects a particular active or last fight. `combat_cancel` optionally accepts `combat_id`; cancellation ends the controller and reports `input_released:true`. When idle it returns `status:"idle"`, `cancelled:false`, and `input_released:true`. Runtime on DLL 43D4 confirmed cancellation of an active fight before any attack (0 attempts and hits, player 40/40 HP, input released; the following `ping` succeeded) and a 5-second timeout after 5.009 s (0 attempts and hits, player 40/40 HP, input released; the next `ping` succeeded).

Before its first attack attempt, the controller performs a short initial observation. The start response and `combat.controller_started` event report `opening_observation_ms`: up to 1500 ms in `legacy`, bounded by half of `no_progress_seconds`, and 0 ms in `adaptive` so the first controller cycle can immediately begin drawing the equipped weapon. Only `legacy` can wait up to 8 s for the target's first attack animation when the weapon is drawn and distance allows it; status reports `action_state:"waiting_for_target_windup"`. Adaptive handles its own `Wait` decisions and does not pass them to this legacy branch. The adaptive `Wait` branch fix was confirmed in two actual trials on x86 DLL `740B784928475C3CAC4C9CF78BBA2136B9B51E3A8346F60F133BA059B576531E`: after detecting a Goblin `PREHIT` (12), backward-plus-lateral input ran for 12 frames and moved the hero by 126.83 and 129.00 units; no additional damage was recorded during the full 250 ms after input release. The hero was at 35/40 HP. This confirms those two movement responses, not a native dodge animation or reliability against other attacks. `combat_status` and the final combat result report `block_incoming_attack_frames_while_defending` and `block_incoming_attack_frames_in_guard_range`. These count observed overlap among target attack frames, player defense, and guard range; they are not counts of blocked hits.

#### `combat_engage` autonomous combat (v0.9.5)

`tactics:"autonomous"` starts a controller that decides in every AI frame of the hero and gives the engine ordinary keys. It requires `allow_combat_control` and the game window in the foreground. `legacy` remains the default mode. The [guide](AUTONOMOUS-COMBAT.en.md) describes the options, how it works, and the results.

```json
{"command":"combat_engage","target_vob_id":"<current_npc_vob_id>","tactics":"autonomous","weapon":"melee","target_vob_ids":["<other_npc_vob_id>"]}
```

- `weapon` (this mode only): `melee` (default), `ranged`, or `magic`. A missing weapon, ammunition, or spell at the start ends the request with `weapon_unavailable`. When ammunition or mana runs out during the fight, the hero changes to the melee weapon or fists, and the plugin records a `combat.weapon_fallback` event with the reason `no_ammunition` or `no_mana`.
- The `target_vob_ids`, `attack_style`, `combo_max_steps`, and `allow_*` fields work as in the `adaptive` mode, but `attack_style` defaults to `alternate` and `combo_max_steps` to 4.
- The start response reports `tactics_status:"autonomous"`. The `tactics` object in `combat_status` and in the final result contains the outcomes of the hero's blows (`own_blows`) and of the foes' blows (`foe_blows`), `counterattack_hits`, damage dealt and taken, shots, spells, and the number of detours and stalls.
- `combat_status` also reports `control_keys_down`: the number of control keys that the engine treats as held at this moment. It should be 0 after the fight ends.
- The end reasons are the same as in the other modes. In addition, `input_unavailable` means that the game window was inactive for more than 5 s.
- Events: `combat.autonomous_maneuver`, `combat.blow_resolved`, `combat.player_parry_confirmed`, `combat.threat_registered`, `combat.approach_stalled`, and `combat.weapon_fallback`.

#### `combat_engage` adaptive tactics (v0.4.5, experimental)

A control variant with `allow_block:true` and `allow_dodge:false` on this DLL ended with the hero dead after 15.243 s: the controller started at hero HP 30/40 and Wolf HP 20; the hero made 2 attacks and hit once (Wolf 20→15), then took three 10 HP hits. One `EV_DEFEND` kept the hero defending during 86 attack frames, but 0 frames were recorded in guard range and 0 parries occurred. The final hit at distance 216.8 dealt the full 10 HP with `isDefending:true` and `CanParade:false`. The save and input were restored, and the post-test ping succeeded. The preceding dodge trial started at 40/40 HP and a different distance, so this is not a paired comparison. This result does not confirm protection against a Wolf and does not replace a parry test against a human opponent.

On x86 DLL `1C9E27F3418C071A6D53CEAF263D18C8F22B90BA44DE7DF5B22453350A5C9108`, an actual adaptive Wolf fight completed after 18.646 s of controller time: Wolf HP 20→0 in 4 attacks and 4 confirmed 5 HP hits, hero HP 40→40, 7 dispatched dodges, with no blocks or parries. Each dodge was sent during `PREHIT` (12) at 223.6–277.3 units; a sample 345–351 ms later showed attack move 13, distance 336.3–389.1, and 119.8–123.8 units of hero displacement. The `oCNpc::OnDamage` history contained no damage to the player. This supports that lateral retreat may have been effective in this duel, but without a paired no-dodge trial it does not prove the dodge caused the misses. Blocking and parrying remain unconfirmed.

The optional `tactics` field accepts `legacy` (default, the existing path unchanged) or `adaptive`. Adaptive remains experimental and requires explicit opt-in. Limited Gothic II validation on DLL SHA-256 `397969EB4B0323EB025FDCC991274232CD875886C8BA6DF97622C2C9CE4E7D6B` covered one Goblin duel, two adaptive Wolf fights, and one legacy Wolf fight. Adaptive won one Wolf fight and lost another to `no_progress`; the hero died in the legacy trial. Approach damage changed HP at controller start, so these are not a strict comparison. No effective block or parry was confirmed; `body_state:BS_RUN` was observed during `adaptive_dodge`, showing movement but not a distinct dodge animation. The single combo submission has no separately attributed confirmed hit. Wolf fights on DLL `7293BD761FD4860B01099AF3D261FE5AA15BD1E6E088A1CDA5B4761F3E8AAF52` remained unsuccessful: without a drawn weapon the controller made 0 attacks and lost 10 HP before `no_progress` after 22.790 s; with the weapon drawn, adaptive dealt 1 hit (20→15 HP) after 32.555 s and ended `no_progress` after 7 dodge decisions. The hero had 40 HP when input was released, then the Wolf dealt 20 HP. A close legacy trial on the same DLL also dealt 1 hit, but the hero died during control after 19.631 s. These are single trials and do not establish superiority. DLL `B6DE082C04DCF0D7D4FFD2C1B4E605FD7A0B112388F663E8935E4011A3AD9B56` drew the equipped weapon after 0.10 s; one Wolf fight recorded 2 hits from 3 attempts, target HP 20→10 and hero HP 40→40 during control. The Wolf survived and `no_progress` ended control after 28.507 s with input released. The native `EV_DODGE` experiment did not confirm an effective dodge: the `CanJumpBack` variant still took two hits, and both experimental changes were reverted. DLL `7F844D877135E1E2C580A77BDAC8EFC430E602079EEC70205E88FC01FCCF1283` limited low-health retreats to one every 3 s, but a single Wolf trial still ended in `no_progress` after 26.896 s (1 confirmed hit, target 20→15 HP, hero 20→10 HP, 5 retreats). Experimental build `228153F86B502BA606CBC9203F1F2F2536DD0AB26C19B2A67ABFE1A42CB912AC`, with one retreat per fight, ended an actual Wolf test with the hero dead after 8.456 s of control (2 attacks, 1 hit, target HP 20→15, hero HP 20→0, 1 retreat and 1 dodge). The earlier `7F844D…` build stayed in control for 26.896 s at 10 HP and recorded 5 retreats. The one-retreat limit was reverted and is not in the current code. The other fields are allowed only with `tactics:"adaptive"`; otherwise the request fails with `invalid_request`.

```json
{"command":"combat_engage","target_vob_id":"<current_npc_vob_id>","tactics":"adaptive","target_vob_ids":["<other_npc_vob_id>"],"attack_style":"forward","combo_max_steps":2,"allow_block":true,"allow_dodge":true,"allow_retreat":true,"allow_strafe":true,"allow_combo":true,"allow_counterattack":true}
```

`attack_style` accepts `forward`, `left`, `right`, or `alternate` (attack direction through `GAME_UP`, `GAME_LEFT`, `GAME_RIGHT`; mapping to engine attacks is unconfirmed). `combo_max_steps` ranges 1–4 (default 2). `target_vob_ids` lists up to 8 additional NPCs; the controller switches target when the current one dies or is knocked out, or when another candidate is clearly better (an enemy attacking the player has priority, 2 s between switches). The remaining `allow_*` flags default to `true` and disable the matching behaviours.

Adaptive treats `GetFightRange()` as a conservative boundary for submitting attacks. Outside it, the controller makes a short approach instead of trying another strike; it submits an extra combo strike only while the player remains inside this boundary. This rule and per-attack-move defense deduplication were present in the tested DLL. In the Goblin duel, 4 of 6 attacks hit in 23.112 s (hero HP 40→35). In the first Wolf fight the hero landed 4/4 hits and defeated the target in 39.392 s, but lost 20 HP during approach before the controller started and another 10 HP during combat. A repeat from 240.7 distance ended as `no_progress` after 28.292 s, with 1 hit from 2 attacks. These are limited observations on one DLL, not a reliability claim.

The newer candidate `595C634EBC4BA70743B1ED171CAF57B639F5F622C116892E7FDD8030FCF6379E` improves this choice: the extended `GetFightRange()+110` threshold is only an attack-start envelope; once inside native fight range, the controller attacks directly. In the Gothic II Goblin trial (native range 110, distance 87.35), it chose the first attack immediately; the target died after 4 confirmed hits from 7 attempts in 4.822 s. In the preceding E993 trial at a similar starting distance, the controller made 20 strafes and one retreat before attacking; the fight lasted 13.041 s and also ended with the Goblin dead after 4 hits. Hero HP at controller start differed (30 vs 35), so this comparison indicates removal of a specific circling loop and a shorter fight, but it is not strictly paired. No block, dodge, or counter occurred in the new trial; one `combo_attack` decision is not a separately confirmed hit. Effective defense remains unconfirmed.

A later experiment in DLL `421F7ABA38EA8BB8917F2923C3B0CACD7F1D986A0CA18376243575919F3D8DB2` shortened automated dodge input to 8 AI frames. In real trials it defeated a Goblin, but the Wolf fight ended with the hero dead; controller-start HP differed between trials, so an improvement over 16 frames was not established. The change was reverted. Observed character movement does not prove that a specific attack was avoided.

The 12-frame AI variant `CE17671E6435E18593996F054D8805AEF244449B9EBD2BAB849FCAF2089BC999` landed 3/3 hits on a Wolf (HP 20→5) but ended as `no_progress` with the hero at 10 HP after 40.978 s. It defeated a Goblin after 19.889 s (2 hits from 7 attempts; hero HP 40→30). These trials did not confirm an effective dodge, block, or parry. The next build `DA052E2BDE87E7904C92C6EB9FA6C357F7FFE20CB0AE87BD8E9FEB76CB924A88` sent pure `GAME_STRAFELEFT/RIGHT` input for adaptive dodge; the Wolf fight ended with the hero dead after 25.943 s, with 1 hit from 3 attempts and 40 HP lost to four 10-HP hits, each resolving with `victim_defending_at_resolution:false`. The lateral-only variant was reverted. Current source returns to a 12-frame diagonal `GAME_DOWN`+strafe input; dodge effectiveness remains unconfirmed.

The local experiment adds an engine-animation dodge path: it checks `oCNpc::CanStrafe(side, -1)` before calling `oCAniCtrl_Human::StrafeLeft/Right`. A safe movement reports `movement_method:"engine_strafe_animation"`; otherwise the existing diagonal input fallback remains. The `combat.adaptive_dodge_dispatched` event includes direction, the `CanStrafe` result, fight move before/after the call, input-frame count, and position. A player fight-move change also produces a `combat.target_ai_frame_observed` sample with position. On DLL `855F7E7FA3EC1D878DB4E82493917A4A25115BCA426B4A7E4C178189A30E6392`, runtime returned `CanStrafe=true`, changed the fight move from ID 14 to 5, and a later player-position sample differed by about 74 units after 246 ms; this confirms lateral movement, not an evaded hit. The Wolf trial ended after 17,730 ms with `no_progress`, 0 attacks, hero at 10 HP and Wolf at 20 HP. Windup→strike triggered two lateral steps 246 ms apart. Current source latches defense until the continuous attack-move sequence ends to avoid restarting the same step across windup→strike; The next build, `0EB9AE407D90D11919996F30CB97193E394BF06CD646CBB25B0FC492DDB952B4` (source `386f876`), held one native step per attack sequence. In the Wolf fight (hero at 40 HP when control started), it ended after 20,182 ms with `no_progress`: 0 attacks, hero 40→30 HP, Wolf 20 HP; subsequent target moves 12 and 13 did not restart defense. The same DLL defeated a Goblin after 15,567 ms: 4/6 hits, target HP 20→0, hero 40→30, and two lateral steps. Two 5 HP Goblin hits resolved without a defending state, so they do not prove a successful dodge. The latch prevented duplicate animation but did not solve losing distance to the Wolf; Experiment DLL `8A0839708FF8C6796CE01C882290878FEF20DC08625B2BF6195BBCDB6848966E` extended adaptive approach to 16 frames and shortened the delay to 100 ms. In the Wolf trial (hero at 20 HP, starting distance 134.6), control ended as `player_dead` after 3,789 ms: 0 attacks, hero 20→0 HP, Wolf 20 HP; two 10 HP hits resolved at 237.5 and 277.3 units. With no demonstrated improvement, the variant was reverted; current source returns to 8/150 ms. A new experiment reduces only the adaptive defense margin from 100 to 50 units (Wolf envelope 300→250); the legacy block margin remains unchanged. On DLL `82066E9398F5F752B176AE4EAF23559F41BC0B01F829B0FC34AD0A74F6339D56`, a real Wolf fight (hero at 30 HP, starting distance 170.7) used the 250-unit envelope for one lateral step at 201.2; the Wolf hit the hero for 10 HP at 232.5, and combat ended `no_progress` after 15,825 ms (0 attacks, hero 30→20 HP, Wolf 20 HP). This does not prove improvement over the 300-unit envelope because starting conditions differed; the defense still did not prevent that hit.

The start response reports `tactics` and `tactics_status:"experimental_unverified"`. `combat_status` and the final result contain a `tactics` object with `target_switches`, `combo_attacks`, `counterattacks`, `dodges`, `retreats`, `strafes`, `deadlock_escalations`, plus `last_decision` and `last_decision_reason`. New events: `combat.tactical_decision`, `combat.target_switched`, `combat.deadlock_suspected`. `combat.adaptive_defense_routed` reports `low_health_retreat_cooldown_active`. Experimental build `228153F8…` also reported `low_health_retreat_already_used`, but the one-retreat-per-fight limit was reverted after an early hero death during testing. The current code retains the 3-second low-health retreat cooldown. A deadlock (no change in hits, HP, or distance within a window of one third of `no_progress_seconds`) escalates first to circling and then to retreat; the existing `no_progress` limit still ends the fight. The live `oCAniCtrl_Human::CanParade(target)` result is recorded but is not treated as a static attack classification. The current adaptive profile chooses a diagonal backward-and-side input against beasts; it uses `EV_DEFEND` against humanoids. Effective damage reduction from blocking or parrying remains unconfirmed. On candidate `3FC5D277598693E849D53A4E2CE316993E0BF0434E8AEBEB93D94E647819B79D`, the one-handed attack-start threshold was raised to `GetFightRange()+110`, based on retained human-controlled dagger hits; the engine still resolves hits. Two runtime Wolf trials defeated the target (20→0 HP): 4/6 hits in 41,113 ms and 4/7 in 30,979 ms, with hero HP 40→30. Each recorded hit dealt 5 HP. Before the range change, the same adaptive test made no attacks and ended `no_progress`. Both wins had zero block and parry attempts; movement followed the dodge input, but the trace does not prove that it caused an enemy miss. The 10 HP hero health delta has no corresponding player-victim event in the returned damage history. These two fights confirm the result only for this DLL; they do not prove superiority to legacy or reliability. The API command count (79) and protocol 1 are unchanged.

A local adaptive experiment checks the target in its AI hook before the engine advances it. When the target is in `NPC_FIGHTMOVE_POSTHIT`, the player is alive with a drawn weapon and is not performing another action, and distance is within `GetFightRange()+200`, the controller submits one ordinary `GAME_ACTION` input with an attack direction. This reaction can bypass the normal attack interval while retaining the attack budget, active-animation guard, one-frame input, and a separate 900 ms counter cooldown. The engine still determines movement, animation, and hits; no damage is synthesized. `combat.counter_window_attack_routed` means an attempt was submitted, not that it hit; `combat.counter_window_rejected` reports why a window was skipped.

On local x86 candidate `E2C6DB977C0837DAA8F318417DF404175EBF023EF04F4199B60693A765FA13A5`, one counter attempt was routed from Wolf POSTHIT at distance 258.34. The Wolf was defeated from 20 to 0 HP in 16.841 s; the controller made 8 attempts and confirmed 4 hits for 5 HP each, the hero ended at 30 HP, and input was released. `OnDamage` confirms four hits, but none can be attributed to the counter attempt itself—the first occurred after a later ordinary attack. A Goblin regression on the same candidate defeated the target from 20 to 0 HP in 5.521 s, with 4/7 confirmed hits; the hero retained 40 HP, and no counter was submitted. Two windows were skipped while the player was attacking. This confirms runtime routing of a single counter attempt and retention of the basic Goblin fight, but not a successful counter hit or effective blocking/parrying. The API remains at 79 commands; protocol 1. This local candidate is not a release.

Repeats on the same `E2C6…13A5` candidate, slot 10 save, and procedure also defeated both targets: Wolf 20→0 in 12.751 s (6 attempts, four 5 HP hits, hero 40/40 HP; one counter attempt routed during POSTHIT at distance 300.09), Goblin 20→0 in 1.302 s (2 attempts, 2 hits for 15 and 5 HP, hero 40/40 HP, no counter). Across this candidate's trials: Wolf 2/2 wins, Goblin 2/2; duration and attempt counts varied. These runs support repeatability of victory in these controlled trials, not counter effectiveness—no hit was conclusively attributed to the counter input. All four trials released input, passed the post-test ping, left saves unchanged, and restored the testbed DLL and configuration.

On x86 candidate `0433BDE1D8FAB9D2A95160A5D39FB495FCB5CDCDFCA042D3FBB8EB5C6ACB443B`, an actual Wolf test showed that an `EV_DEFEND` attempt can leave `isDefending` active while still allowing 10 HP of damage with no parry effect. `combat.adaptive_guard_failed` was emitted with `next_cycle_action:dodge`; however, the configured safety threshold ended the fight at 20 HP before the next cycle, so a physical dodge after this fallback was not confirmed. In this hit, `defending_before_damage` was `true`; the specific case fixed by this change, where it is `false`, still needs separate runtime confirmation. The save was unchanged, post-test ping succeeded, input was released, and the testbed was restored.

In two normal adaptive trials on this candidate, using slot 1 with the same equipment and a 20 HP Wolf, the target was defeated in both: the first fight took 38,023 ms, with 4 hits from 8 attempts, 16 dodge decisions, 6 dispatched movements, and hero HP 40→30; the second took 21,784 ms, with 4 hits from 5 attempts, 8 decisions, 8 dispatched movements, and hero HP 40/40. Neither fight used a block or parry. In the first fight, damage history recorded a 10 HP Wolf hit on move 13 at distance 295.75 while the hero was not defending (`CanParade:false`); no hit on the player was recorded in the second. The cause of the variation between stochastic runs is not isolated, so these results do not prove superiority or that each dodge was effective. During the first fight, the mean frame interval was 9.58 ms, the maximum was 28.68 ms; `combat_controller_tick` averaged 1.17 ms with a 5.29 ms maximum.

On DLL F2A7CD6C, `combat-cancel.en.json` cancelled the active controller before its first attack: `combat_cancel` returned `cancelled:true`, `input_released:true`, 0 attempts, and 0 hits; the player remained at 40/40 HP. A later `combat_status` returned `status:"cancelled"` and `input_released:true` with `ok:false` because the combat objective was not reached. The `combat_cancel` response itself has `ok:true`; a sequence client can assert its nested `result`.

On DLL F2A7CD6C, a controller with `max_duration_seconds:5` against a live sheep ended after 5,011 ms with `status:"timed_out"`, `reason:"timed_out"`, 2 attempts, and 0 hits. The sheep remained at 10/10 HP, the player at 40/40 HP, `input_released:true`, and the next `ping` succeeded.

#### Frame pacing and hook timing diagnostics

`combat_status` appends a `performance` object without adding an API command. It contains `current_or_last_fight`, reset when the next fight starts, and `process_lifetime`. Each dataset reports real-time intervals measured by `QueryPerformanceCounter` between entries to the `oCGame::RenderBlit` hook, approximate p50/p95 upper bounds from a histogram, the maximum, and counts of gaps over 33, 50, and 100 ms. These are hook intervals, not GPU presentation times.

`engine_frame_time` attempts to read `ztimer->frameTimeFloatSecs` at hook entry and compares its average with the average QPC interval. It is not a direct world clock: the value can depend on pausing, time scaling, and where it is sampled. This ratio is not a direct FPS measurement or proof that a frame was displayed. To compare world-clock speed, separately measure changes in `total_time_ms` in the same game state.

`hook_time` reports sample count, average and maximum in microseconds, and counts above 1, 5, and 16 ms. It separately measures the render hook, runtime pump, menu hook, combat-controller tick, IPC request handling, response publication, lifecycle diagnostics, target AI observer, AI/damage/parry hooks, and screenshot capture. `ipc_request_dispatch` measures validation and command execution on the game thread. Request-file reading and parsing (`ipc_request_read_parse`) and configuration reading and parsing (`configuration_read_parse`) run on workers; their durations are not time spent blocking a hook. `ipc_cancel_check_queue` measures completion handling or queueing an asynchronous cancellation-marker check. `ipc_response_write` measures the time from queueing a response until a worker publishes it, including queue and filesystem delay; it is not time spent blocking a hook. `diagnostic_write` and `heartbeat_write` measure data preparation and queueing on the game thread. A separate `background_file_io` object reports worker durations and failures for `diagnostic_write`, `heartbeat_write`, and `cancel_marker_check`. All ZenGin pointers and calls remain on the game thread; workers receive only local paths and text/JSON data. Fields named `*_hook_total` include the original engine function; corresponding `*_engine_original` values help estimate the plugin-added portion. Samples are aggregated in memory, without a per-frame file write and without stopping or scaling game time. QPC measurement adds a small overhead; compare builds and trials with the same diagnostics setting.

`vob_handle_resolve` measures total handle-validation time, while `vob_handle_world_scan` measures only an actual rebuild of the live-VOb list. The list snapshot is limited to 50 ms and the current world generation; registering a new VOb, removing one from the world, or changing worlds invalidates it. Pending NPC/MOB interactions force a fresh enumeration before dereferencing a retained pointer. As with any address-based validation, these metrics cannot rule out a hypothetical engine address-reuse (ABA) case.

### Equipment, trade, and interactive objects

`inventory_equip`, `inventory_unequip`, and `item_drop` accept `instance_id` from `inventory_list` and optional `name_id` as an additional identity check. They require `allow_world_interactions:true`. `inventory_equip` and `item_drop` use the standard `oCMsgManipulate::EV_EQUIPITEM` and `oCMsgManipulate::EV_DROPVOB` messages; `inventory_unequip` calls `oCNpc::UnequipItem`. Check the change with `inventory_list`, `player_state`, or a VOb search. Equipping respects `CanUse`. Before unequipping a drawn weapon, use `weapon_sheath`; `inventory_unequip` does not remove an item from the hands.

`item_drop` rejects multiple separate entries of the same instance with `ambiguous_inventory_item`. The engine can free the wrong entry during a drop. A single stack remains supported. Establish an unambiguous inventory state before retrying.

```json
{"command":"inventory_equip","instance_id":1001,"name_id":"ITMW_TEST_SWORD"}
```

`trade_state` reads whether the view is active, its section, transfer count, participants, player gold, and any pending transfer. `item_rows_available` and `transaction_controls_available` describe engine-view availability; separate trade commands perform the operations. `trade_items` returns paginated rows with `row_index`, `instance_id`, `name_id`, name, amount, value, and selection state; `side` is `npc` or `player`, while `offset` and `limit` bound the result. Before reading the player side, the API expands any inventory left in the save’s packed representation with the engine’s `UnpackAllItems`; `trade_transfer` does the same before validating a row. `trade_transfer` requires `side`, `row_index`, and `instance_id`, optionally `name_id`, and `amount`; it validates row identity and stages one transfer. Call `trade_commit` or `trade_cancel` before staging another transfer. `trade_commit` confirms the item-count change from inventory state; `trade_cancel` attempts to reverse a pending transfer and sends Escape to the engine to close the trade view. `trade_active_after` is an immediate observation of the dialogue manager and may be transitional; read `trade_state` again before another operation, and reopen trade through the normal dialogue path if the view is closed. Transfer, commit, and cancel require `allow_dialogue_control:true` and `allow_world_interactions:true`; do not retry them automatically.

After reversing a transfer, `trade_cancel` checks item counts and restores the recorded gold balance if the reverse transfer used a different price. When reversing a sale and the engine cannot buy the item back with the current balance, the API may temporarily fund the purchase up to the item value. The funding limit is 1,000,000. The original balance is restored after confirmation, and nonstandard engine prices may prevent rollback. If the engine changes neither items nor gold, `trade_transfer` returns `trade_transfer_rejected` without creating a pending transaction.

Runtime in Gothic with Orlan on build 43D4 confirmed a dagger sale and commit: player inventory 1→0, gold 0→1, NPC offer 1→2. Buying one arrow changed NPC stock 21→20, player inventory 0→1, and gold 1→0; trade_cancel rolled the purchase back (NPC 20→21, player 1→0, gold 0→1) and closed the trade. On earlier build 883D, sale cancellation failed because the player lacked gold for the reverse transfer, after which commit confirmed the sale. Sale rollback should be checked with enough gold available. Trade was not retested on B9F0E1E9. Later runtime on candidate 6DAC53FE passed the Orlan sequence 23/23: committed dagger sale (1→0, gold 0→1) and committed arrow purchase (NPC stock 21→20, player 0→1, gold 1→0). Sale rollback was not tested on that DLL.

`mob_inspect` and `lock_state` require exactly one of `name` or `vob_id`. `mob_inspect` reads state, scheme, state functions, occupancy, users, and availability for an `oCMobInter`. It also reports `configured_trigger_target`, `resolved_trigger_target`, and `trigger_target_resolution` (`not_configured`, `resolved_by_name`, or `unresolved`). A successful inspection emits `world.mob_observed` with that snapshot while event recording is active. `lock_state` requires an `oCMobLockable`-derived object and also reports its locked state, required key, and `CanOpen` estimate. `pick_sequence_disclosed` is always `false`; the API does not reveal the lock combination or perform lockpicking. Interaction history is unavailable.

### Triggers

`trigger_search` accepts `name_contains` and `class_contains` up to 128 characters, `limit` 1–100 (default 25), `offset` 0–100000, and `scan_limit` 1–200000 (default 20000). The scan has an internal 15 ms limit and may return partial results (`scan_truncated`, `scan_time_limited`). Results contain the VOb handle, name, class, position, and configured target.

`trigger_inspect` requires exactly one of `name` or `vob_id`. For triggers it reports available filters, counters, and delays, but `activation_history_available:false` and `dynamic_script_links_enumerated:false`. For `zCCodeMaster`, the `code_master` field contains the failure target name, the `order_relevant`, `untrigger_cancels`, and `first_false_is_failure` flags, a `configured_slaves` list with each index, name, resolved VOb reference, and name-lookup result, and the `num_slaves_configured`, `num_slaves_triggered_raw`, and `num_slaves_triggered_clamped` counts. `triggered_slave_vob_ids` reports the engine's handle slots. When `order_relevant:false`, all slots are read, including empty (`null`) ones; the raw counter tracks ordered progress and may remain zero. In ordered mode the list is bounded by the counter. `triggered_list_truncated` signals a count outside the safe range. Other classes return `code_master:null`. These are configuration and state snapshots, not activation history; dynamic script links are still not enumerated. A successful inspection emits a `world.trigger_observed` snapshot while event recording is active. Inspection is passive: it does not activate a trigger or mover. There is no direct trigger-activation command.

### Events in v0.4.0

While event recording is active, each successful explicit `journal_read` emits `world.journal_observed` as a `result_observation`. The event contains page bounds and topic metadata: title, section, status, entry count, and `entries_fingerprint`; it does not contain entry text. The first page read establishes a baseline. A change to the same page emits `world.journal_state_transition` with `before`, `after`, and `observation_method:"journal_read_sampling"`. The cache keys pages by world, section, `offset`, and `limit`, retains at most 64 pages per session, and resets at `events_start`/`events_stop`. The `journal_observation` category is returned by `events_start`. Runtime in Gothic on the earlier `B3F2EEF0` DLL confirmed two filterable observation events from two reads of the same page. The page did not change, so transition-event emission remains unconfirmed. These are explicit samples, so changes between `journal_read` calls may be missed; entry text can be retrieved with a separate read. No API command was added.

The `oCAniCtrl_Human::StartParadeEffects` hook emits `combat.parry_effect` for each observed call on the player's animation controller. The callback alone does not establish whether the player defended or the opponent parried the player's strike. The event includes `player_defensive_attribution_confirmed` and `attacker_in_parade_move`; the `parry_effects` counter in `combat_state` and the controller result increments only when the player's defending state/parade move is observed before or after the callback and the tracked opponent is not in `NPC_FIGHTMOVE_PARADE`. Even an attributed effect does not prove damage was avoided; inspect HP and `combat.damage_resolved` separately. The v0.9.5 audit established that the engine calls this function on the attacker's controller, so the event describes the hero's blow parried by a foe. `combat.player_parry_confirmed` confirms a parry made by the hero.

`combat.block_observed` and `combat.block_unconfirmed` events include `guard_release_reason`. `target_attack_recovered` means the controller closed the guard after 3 s without a target fight move in an attack phase, removed its own queued parade message, and resumed controller updates after 50 ms; `guard_window_elapsed` means the full guard window expired. These describe why a guard attempt ended; they do not confirm a successful parry.

`events_start` optionally accepts `capacity` from 32 to 2048; the default is 256. Its response includes `supported_categories`, including `npc_ai_observation`. `events_read` still returns up to 128 records after `after_id` and can filter by exact `type`. Events include runtime/world lifecycle, sampled player health, death, inventory and equipment changes, menu, pause, save/load and dialogue changes, API-submitted attempts, confirmed or unconfirmed VOb interactions, processed combat attempts, and `combat.damage_resolved` records from the engine hook. A damage event includes `attacker_distance_at_resolution`, measured while the hook is handled. While a controller is active, changes in the selected target fight move can emit `combat.target_ai_frame_observed` as an AI-frame observation; the sample includes the hook phase and guard qualification state. Successful `npc_inspect`, `mob_inspect`/`lock_state`, `mover_inspect`, and `trigger_inspect` calls while recording emit `world.npc_observed`, `world.mob_observed`, `world.mover_observed`, and `world.trigger_observed` with the inspection snapshot in `result_observation` mode. If an NPC's AI signature changes between consecutive snapshots during the current recording session, `npc_inspect` also emits `world.npc_state_transition` with `before`, `after`, and `observation_method=npc_inspect_sampling`. The signature includes life state, state ID/name, routine, current/next action, phase, available target position, other NPC/item identity, waypoint, enemy/focus, and active perception. Reference identity uses name and class, not the referenced object's moving position. Comparison state holds baselines for up to 512 NPCs per session and evicts the oldest baseline when full. It resets at `events_start`/`events_stop`. These are on-demand reads and sampled comparisons, not continuous or complete AI history. The `zCCodeMaster::OnTrigger` and `OnUntrigger` hooks emit `world.codemaster_callback` with the count and handles of activated elements before and after the callback (`engine_hook`). The hooks only run while recording; their implementation alone does not confirm touchplate activation or trigger effects. `damage_history` has a separate 128-record buffer.

`capture_mode` distinguishes `engine_hook`, `engine_frame_observation`, `controller_action_submission`, `periodic_state_observation`, `api_submission`, `result_observation`, and `plugin_observation`. Sampled events can miss brief states; an API submission is not confirmation of an effect. The buffer does not automatically track every AI/routine change, trade transaction, item pickup or drop, trigger/mover activation, journal entry, or combat event. Events can be filtered by type. Overflow and the dropped-record count were confirmed in an isolated runtime test, but this does not imply exhaustive event coverage.

The combat.target_ai_frame_observed event may also contain player_defending, player_fight_move_id, and player_health. These distinguish target-frame observations and player state from a confirmed damage event.

### Test sequences, routes, and the watcher

`Invoke-DevBridgeTestSequence.ps1` reads JSON with `sequence_version:1` and 1–64 steps. Each step has a unique safe `id`, a client-supported command, and `timeout_seconds` from 1 to 120. The sequence has global `max_duration_seconds` from 1 to 1800 and boolean `requires_mutations`. The runner also supports `trade_items`, `trade_transfer`, `trade_commit`, and `trade_cancel`; `trade_items` can be used as a read in `wait_for`, while transfer, commit, and cancel require `-AllowMutations` and cannot be retried automatically. A step may include an object `payload`, assertions (`equals`, `not_equals`, `exists`, `contains`, `greater_than`, `less_than`, `truthy`), `expect_error_code`, `run_if`, `continue_on_failure`, and up to two retries on transport failure. Mutating steps cannot be retried automatically. `run_if` and objects like `{"$ref":"stepId.path"}` conditionally refer to earlier responses; arbitrary code is not executed. In `wait_for`, terminal `combat_status` results (`completed`, `cancelled`, `timed_out`, or `failed`) are checked against the configured assertions even when the response has `ok:false`; an expected state can pass, while an unexpected terminal state ends the step as `FAIL`. The `-CancelFile` parameter cancels a sequence when an external process creates the specified file. The signal is forwarded to the active request; any received response remains in the report, and subsequent steps are skipped. If cancellation wins the race against the engine response, the step is marked `CANCELLED`; if the request does not respond within 3 seconds, the runner ends the current step and reports cancellation. The signal file is not removed automatically, and the runner does not decide the result of a game action that did not respond. Step results include `PASS`, `FAIL`, `TIMEOUT`, `CANCELLED`, `SKIPPED`, `UNAVAILABLE`, and `ERROR`; the concise summary also includes a `cancelled` count.

```powershell
pwsh -NoProfile -File .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -SequencePath .\tests\sequences\diagnostic-smoke.json -GameRoot 'C:\Games\Gothic II' -ValidateOnly
pwsh -NoProfile -File .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -SequencePath .\tests\sequences\diagnostic-smoke.json -GameRoot 'C:\Games\Gothic II' -ResultPath .\diagnostic-report.json
pwsh -NoProfile -File .\client\powershell\Invoke-DevBridgeTestSequence.ps1 -SequencePath .\tests\sequences\diagnostic-smoke.json -GameRoot 'C:\Games\Gothic II' -CancelFile .\cancel-sequence.flag -ResultPath .\diagnostic-report.json
```

To cancel, create `cancel-sequence.flag` from another process; the runner and client do not remove the signal file.

`world-interaction-and-save.json` conditionally creates a save in slot 9 if the slot is empty. Run it only in a dedicated testbed where slot 9 is reserved for testing. `combat-smoke-template.json` contains a placeholder target and is not ready to run until a specific safe NPC is selected. Validate every sequence with `-ValidateOnly`; mutations also require `-AllowMutations`.

`Invoke-DevBridgeRoute.ps1` first checks `ping`, `game_state`, `player_state`, menus, and waypoints, then plans a route through `waynet_route`. `-PlanOnly` does not move the character. Execution requires `-Execute -AllowControl`, local `allow_player_control:true`, and available game control. If the player is farther than `Tolerance` from the start waypoint, the script first tries to reach it. Limits: `MaximumWaypoints` 1–32 (default 12), `DurationMs` 100–30000 (default 15000), `Tolerance` 20–1000, `StagnationMs` 500–10000, and total duration 1–900 s. After each apparently reached segment, it performs a mandatory `player_state` read, including when `ObservationWindowMs=0`; detected player death or unconsciousness, health loss, or combat start fails the segment. A movement response with `error_code=player_dead` or a successful `target_reached` response with `player_health_end` equal to zero also fails the segment and sets `player_died:true`, even if the following state sample does not report death. The route result includes `player_died` and `player_unconscious`; neither death nor unconsciousness can count as route completion. At the first unreachable segment, timeout, or error, the script stops the route and records positions, distance, reason, AI frames, and `input_released`; it does not retry the segment.

`Watch-DevBridgeSession.ps1` monitors one process by its selected path under `System`, optionally narrowed by `ProcessId`. `-Once` takes a single sample; `-DurationSeconds`, `-IntervalSeconds`, and `-StartTimeoutSeconds` bound monitoring. It reports PID/path, CPU time, memory, responsiveness, and plugin marker age. By default, it passively correlates the current `request.json` and `response.json` by `id`, the `expires_at_unix_ms` deadline, and a cancellation marker; it reports `request_pending`, `response_observed`, `cancellation_requested`, or `timeout_observed`. A `save_load` timeout is described as possible loading/transition, not a confirmed hang. `game_activity_state` separates explicitly observed state from an uncertain possibility. Optional `-LogPath` accepts one or more log paths and reports appended lines as possible errors or loading/transition hints; `-MaxLogBytes` bounds reads to 1 KiB–1 MiB per sample (64 KiB by default). The watcher sends no API requests by default. `-ProbeApi` enables a periodic read-only `ping`; `-ProbeIntervalSeconds` sets the interval (10 s by default), and `-ProbeTimeoutSeconds` sets the response deadline (3 s by default). A probe uses the normal client lock and does not overwrite an existing request or response. It reports `api_probe_state`, `api_probe_request_id`, `api_probe_response_relation`, `api_probe_ok`, `api_probe_plugin_version`, `api_probe_world_ready`, `api_probe_elapsed_ms`, and `api_probe_note`. On timeout, it sends a cancellation marker and waits 3 s for a result; if the request is still pending, it preserves the request and marker for the plugin to resolve. After `exit_observed` for the selected PID/path and confirmation that no other process with that path is running, the watcher may remove only its own expired protocol v1 `ping` request and matching cancellation marker under the exchange lock; unrelated requests and locks are preserved. Cleanup is reported in `api_probe_cleanup_state`, `api_probe_cleanup_request_id`, and `api_probe_cleanup_note`. A timeout still does not prove the game is hung. The watcher does not close or restart processes and sends no telemetry. A stale plugin marker or missing response alone does not prove a game failure.

### Errors added in v0.4.0

| Error code | Meaning |
| --- | --- |
| combat_target_unavailable | The handle does not identify an available, living NPC in the active world. |
| combat_target_not_focused | A single combat action names a target that is not the active enemy or player focus. |
| combat_not_found | `combat_id` identifies neither the active nor most recent fight. |
| weapon_unavailable / weapon_action_unavailable | No equipped weapon, or an incompatible engine state for draw/sheath. |
| object_not_mob / object_not_lockable | The VOb is not interactive or does not support lock diagnostics. |
| trigger_search_unavailable | Trigger class metadata is unavailable in the engine. |

Other input, permission, control-blocker, and busy-operation errors are described above and in the v0.3.0 error table.


## Commands added in v1.1.0

Version 1.1.0 adds 12 commands, for a total of 97. Protocol 1 and the existing commands, request fields and response fields are unchanged.
New state-changing commands answer only after their effect was observed: `result_confirmed:true` means that it happened.
When the effect is not visible within the time limit, the response has `ok:false`, `error_code:"operation_unconfirmed"`
and `action_submitted:true`. Read the state then, and do not repeat the action without checking.

Ordinary player actions need `allow_world_interactions`, `allow_player_control` or `allow_combat_control`.
Test preparation has the separate permission `allow_test_setup`, and running dialogue conditions has `allow_script_conditions`.

| Command | Kind | Permission | Effect |
| --- | --- | --- | --- |
| `item_inspect` | read | — | Properties of an item |
| `container_state` | read | — | Contents of the open chest, body or inventory window |
| `container_transfer` | player action | `allow_world_interactions` | Takes items out or puts them in |
| `container_close` | player action | `allow_world_interactions` | Closes the chest, body or inventory window |
| `npc_loot` | player action | `allow_world_interactions` | Searches a dead or unconscious character |
| `document_state` | read | — | Text of the open map, letter, book or tablet |
| `document_close` | player action | `allow_world_interactions` | Closes the document and leaves a book stand |
| `transform_end` | player action | `allow_world_interactions` | Returns from an animal transformation |
| `lock_pick` | player action | `allow_world_interactions` | One lockpick movement |
| `player_sneak` | player action | `allow_player_control` | Lasting sneaking |
| `combat_finish` | player action | `allow_combat_control` | Finishes off an unconscious character |
| `game_options` | read | — | Game options from the memory of the engine |

### Chests and bodies

`vob_interact` opens a chest, and `npc_loot` opens a dead or unconscious character. The hero must stand next to it with a sheathed weapon.
An open window blocks movement: `player_move`, `player_walk_to` and `player_navigate` then return `player_movement_locked`.

```json
{"id":"loot-1","command":"npc_loot","protocol_version":1,"vob_id":"w1-v2"}
{"id":"loot-2","command":"container_state","protocol_version":1}
{"id":"loot-3","command":"container_transfer","protocol_version":1,"direction":"take","instance_id":6709,"amount":2}
{"id":"loot-4","command":"container_transfer","protocol_version":1,"all":true}
{"id":"loot-5","command":"container_close","protocol_version":1}
```

`container_state` returns `open`, `kind` (`chest`, `corpse`, `unconscious`, `inventory` or `steal`), `container_id`,
`owner_vob_id`, `empty` and `items`. A `container_id` passed to `container_transfer` prevents the use of another window (`stale_container`).
`container_transfer` returns the amounts before and after for every item, separately for the hero and the container.
`all:true` takes everything. An emptied body closes its window by itself, as in the game. An empty body returns `status:"empty"` and opens no window.
Worn armor and equipped weapons stay on the body under the rules of the engine. Animal trophies depend on the skills of the hero and the scripts.

`npc_interact` is only for talking. For dead and unconscious characters it returns `target_not_talkable`.
Walking to a character ends 150 units in front of them, and `tolerance` is added to that distance. A talk reaches 300 units, so use a `tolerance` of up to 100 before it.
After the walk, `navigation.interaction_ready:false` means that the character cannot be addressed now, for example because a book stand is in the way. Approach from another side then.

### Interactions with objects

`vob_interact` still answers at once with `status:"submitted"`. With `wait_for_result:true` it waits until the engine starts the interaction
and returns `status:"started"` or the error `interaction_not_started`. Before the interaction, walk to the object with `player_navigate` and its `vob_id`,
and check the result. `interaction_ready` means that the hero stands in the right place. After `movement_unsettled` or `interaction_unavailable`
the hero is still slowing down or stands in the wrong place: repeat the approach first, and only then the interaction. In such a place the engine also refuses a key press. An object with `use_with_item` needs an item from the inventory.
The engine moves it into the hand as soon as it checks whether the interaction is possible, also with `include_interaction_position`.

### Documents

`inventory_use` opens maps, letters, books and tablets, and `vob_interact` opens a book stand. `document_state` returns `open`
and `documents` with `kind` (`map` or `text`), the `level` of a map, `page_count` and `pages` with the text shown in the game.
`document_close` closes the document, and at a book stand the hero steps back from it.

### Items

`item_inspect` accepts the `vob_id` of an item in the world, the `instance_id` of an inventory item, or `instance`, the name in the scripts.
It returns the category, value, damage and protection by type, requirements, attribute changes, the description of the game, the spell and the script functions.
`inventory_list` also returns `equipped`, `spell_slot` and `category_name`. `inventory_unequip` also takes off rings,
amulets, belts and runes. For an equipped item, `inventory_equip` returns `status:"already_equipped"` and changes nothing. `item_drop` accepts an optional `amount`; without it the whole stack is dropped.

### Lockpicks

The hero must know the skill, carry `ITKE_LOCKPICK` and hold the lock after `vob_interact`. `lock_pick` with `direction` equal to `left` or `right`
makes one movement through the normal input of the game. `outcome` is `correct`, `wrong` or `unlocked`. A wrong movement resets the progress,
and the lockpick can break (`lockpick_broken`). The combination of the lock is not revealed.

### Sneaking, finishing off and transformation

`player_sneak` with `enabled:true` starts sneaking that lasts through later movement and navigation until `enabled:false`.
`player_move`, `player_walk_to` and `player_navigate` also accept `sneak:true`: sneaking then lasts only for that operation,
and `sneak_kept` tells whether the engine kept it the whole time. Without the skill the engine refuses (`sneak_unavailable`). The refusal can also be momentary: the engine starts sneaking only for a standing or running hero while no other animation is playing, for example putting a letter away. The sneak key works the same way. Repeat the command after half a second.

`combat_finish` needs a drawn melee weapon and an unconscious character next to the hero. `weapon_draw` accepts `weapon_type:"fist"`,
and `weapon_sheath` also ends a fist fight.

Casting a transformation scroll with `player_move` ends with the reason `player_transformed`. `transform_end` restores the human form
and returns the new handle of the hero in `player_vob_id`.

### Death of the hero

`menu_open` with `open_main_menu:true` and `confirm_open_main_menu:true` also works after the death of the hero. The normal path follows:
`menu_select`, `menu_open` and `save_load`.

With an open window or document the menu does not open, and the response has `game_state_blocked`. Use `container_close` or `document_close` first.

### Talks

`dialogue_choices` returns all options of the talk, up to 64, also those below the visible part of the list, and the field `waiting_for_selection`. The value `false` means that a line is being spoken and the list is from the previous choice.
Wait for `true` before `dialogue_select`.

### Data for mod authors

`game_state` returns `time` (`day`, `hour`, `minute`, `night`) and `weather` (`state`, `intensity`, `precipitation_blocked`).
`player_state` returns `protection` and `interface`: the transformation, walk mode, breath, open window, document and availability of control.

`npc_inspect` accepts additional boolean fields:

| Field | Adds |
| --- | --- |
| `include_details` | Attributes, protection, level, talents, `aivar` variables with names, and the attitude towards the hero |
| `include_routine` | The daily routine: hours, function, waypoint and the current entry |
| `include_full_inventory` | The whole inventory without unpacking it; limited by `full_inventory_limit` |
| `evaluate_conditions` | The condition result of every dialogue entry and `offered_now`; requires `include_dialogue_infos:true` |

`evaluate_conditions` runs condition functions from the scripts of the mod. A condition can change the game state, so it needs the separate
permission `allow_script_conditions`. The other fields are plain reads.

`game_options` without `section` returns the section names, and with `section` and optional `keys` their values. `file` selects `gothic` or `mod`. Blank lines and comments of the option file are left out, and of names that differ only in case the first one is kept.

### Extensions of test_setup

`set_attribute`, `set_guild`, `give_item` and `remove_item` accept an optional `vob_id` of another character.
`give_item` also accepts the `vob_id` of a chest and puts the item in without opening it, even when it is locked. New actions:

| Action | Fields | Notes |
| --- | --- | --- |
| `set_attitude` | `vob_id`, `attitude`: `hostile`, `angry`, `neutral` or `friendly` | Scripts of the character may change the attitude again |
| `remove_npc` | `vob_id`, `confirm_remove:true` | Undoing it requires loading the world again |
| `set_weather` | `weather`: `rain` or `clear` | The sky changes gradually; `game_state.weather` shows the effect |

`set_talent` also knows `foreign_language` and `wisp_detector`. `restore` also undoes changes of other characters.

### Errors added in v1.1.0

| Error code | Meaning |
| --- | --- |
| container_not_open / document_not_open | No window or document is open. |
| stale_container / stale_container_item | Another window is open, or the item is no longer in it. |
| container_transfer_unconfirmed / container_transfer_rejected | The amounts afterwards do not match the request, or the engine refused. |
| target_not_talkable / target_not_lootable | The character is dead or unconscious for a talk, or alive for a search. |
| weapon_drawn / player_busy | Put the weapon, fists or spell away with `weapon_sheath` first, or wait until the hero stands. |
| target_not_unconscious / target_already_dead / melee_weapon_required | The conditions for finishing off are not met. |
| not_transformed | The hero is not transformed. |
| sneak_unavailable | The engine does not allow sneaking now. |
| lock_not_engaged / lock_requires_key / lock_already_open / lockpick_required / skill_required | The conditions for using a lockpick are not met. |
| item_equipped / insufficient_items / inventory_full | The item is equipped, there are too few, or the hero cannot carry it. |
| interaction_not_started | The engine did not start the interaction; approach again, stand in front of the object, facing it, and repeat. |
| focus_not_kept | The engine selected another focus than the one named in `vob_focus`. |
| player_movement_locked | An open window, document or dialogue blocks movement. |
| operation_unconfirmed | The action was submitted, but its effect was not observed in time. |
| option_section_not_found / weather_unavailable | The option section is missing, or the world has no weather. |

## Local configuration

scenario_dispatch.request_symbol must map to a writable scalar global int variable. Each status_symbols entry must be a scalar global int; a constant is allowed for read-only status, but not for the queue. Class variables, arrays, and non-int types are rejected before GetValue or SetValue with configured_symbol_type_mismatch. A constant queue returns configured_symbol_not_writable. daedalus_read can read constants but cannot read class-variable values without an instance context.

Create <game-root>\ZenGinDevBridge.config.json only when you need a non-default exchange folder or state-changing command. The file is limited to 16 KiB and supports:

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
      "allow_combat_control": false,
      "scenario_dispatch": {
        "request_symbol": "BRIDGE_SCENARIO_REQUEST",
        "scenarios": {"example_step": 1},
        "status_symbols": {"queue_value": "BRIDGE_QUEUE_VALUE"}
      }
    }

exchange_directory must be one folder name under the game root; absolute paths and parent traversal are rejected. Camera and scenario changes default to disabled. Scenario names, IDs, and Daedalus symbols belong in this local file; do not commit environment-specific mappings. If the file cannot be parsed or validated, mutating capabilities are disabled and the reason is reported by ping/heartbeat.

The plugin loads and caches configuration when its render hook first runs after game startup. Changes to the file are not applied to an already running process; exit and restart the game after every edit. Restarting only the PowerShell client is not sufficient.

When `scenario_start` needs to enqueue a new request, the plugin resolves the configured queue symbol in the parser and checks that it is a scalar integer variable (`zPAR_TYPE_INT`, one element) before reading or writing it. On every `scenario_status` read, the plugin checks each configured status symbol in the same way. The queue `request_symbol` must also be writable, meaning it cannot be a constant. A wrong type or array returns `configured_symbol_type_mismatch`; a constant queue returns `configured_symbol_not_writable`. `ping` confirms that the configuration file and mappings are valid, but it does not confirm that the symbols exist or have the right type in the currently loaded parser.

## Agent usage pattern

1. Call ping and inspect protocol_version, world_ready, and capabilities.
2. Use vob, raycast, raycast_batch, or surface_grid for observation.
3. Before `camera_set`, `scenario_start`, `player_teleport`, `player_turn`, `player_move`, or `player_walk_to`, check the corresponding capability and obtain explicit authorization from the user or calling system. `player_state` and `player_collision` are diagnostic commands.
4. Use a unique request ID, include an expiry, and wait for the response with that ID.
5. On client timeout, write cancel.<id> and wait for the cancellation response before sending another request.
6. After camera movement, call camera_restore and check its restored result.

For a current expiry value, calculate the Unix time in milliseconds at request creation and add the chosen timeout duration. Do not reuse the example timestamp from this document.

## v0.4.5 compatibility with v0.4.0

The candidate retains all 79 command names from v0.4.0 and protocol 1. Requests without `protocol_version` still mean version 1. Additional diagnostic response fields describe controller state and execution time. Clients should ignore unknown fields. Adaptive mode in `combat_engage` is experimental. State changes require the corresponding permissions, disabled by default.

The optional `include_interaction_position:true` field in `mob_inspect` and `lock_state` adds `interaction_position` (vector or null) and `can_interact_now` according to CanInteractWith. The position may be unavailable from farther away. `available_for_player` describes a different condition and does not guarantee interaction. The engine may consider required items and script conditions.

Object top-level menu choices are passed to the engine information manager. A recipe effect can occur later, so check inventory after processing completes.
