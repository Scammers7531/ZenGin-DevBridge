# Shared IPC policy of the bundled PowerShell clients. Dot-source this file; it
# only defines values and functions. Compatible with Windows PowerShell 5.1.

# How long after a request ended (its deadline or its cancellation) a finished
# response may still become visible. The file system can hold the renamed file for
# several seconds, for example while a security scanner inspects it. The running
# client waits this long before it reports an unconfirmed outcome, and a new client
# waits this long before it reclaims the lock of a client that exited. Both limits
# describe the same period, so they must never differ.
$script:DevBridgeResponseGraceSeconds = 10
# Extra time a parent process gives the client to start, report and release its lock.
$script:DevBridgeClientExitMarginSeconds = 8
# The session watcher only sends a read-only ping and reports a missed deadline as an
# observation. It gives up sooner on purpose, so that sampling is not held up.
$script:DevBridgeProbeGraceSeconds = 3

$script:ReadOnlyCommands = @(
    'ping','vob','raycast','raycast_batch','surface_grid','scenario_status','camera_get','vob_search','vob_hierarchy',
    'npc_search','npc_inspect','player_state','player_collision','waypoint_search','waypoint_inspect','waynet_nearest',
    'waynet_local_graph','waynet_check','waynet_route','daedalus_search','daedalus_read','mover_inspect','trigger_search',
    'trigger_inspect','mob_inspect','lock_state','trade_state','trade_items','game_state','menu_state','menu_list','save_list',
    'save_inspect','save_status','dialogue_state','dialogue_choices','dialogue_history','inventory_list','journal_read',
    'events_read','combat_state','damage_history','combat_status','visual_diagnostics','audio_diagnostics','resource_diagnostics'
)

# The longest time a parent process waits for a client with this request timeout.
function Get-DevBridgeClientExitLimit([int]$TimeoutSeconds) {
    return $TimeoutSeconds + $script:DevBridgeResponseGraceSeconds + $script:DevBridgeClientExitMarginSeconds
}

# An unknown deadline never expires, so an incomplete owner record keeps its lock.
function Test-DevBridgeResponseGraceExpired([long]$DeadlineMs, [long]$NowMs) {
    return ($DeadlineMs -gt 0 -and $NowMs -gt $DeadlineMs + 1000L * $script:DevBridgeResponseGraceSeconds)
}

# Commands that stay available while an earlier mutation is unconfirmed: they read the
# state, save a picture of it, or stop an operation that may still be running.
function Test-DevBridgeAllowedWhileUnconfirmed([string]$Command, $Payload) {
    if ($Command -in $script:ReadOnlyCommands) { return $true }
    if ($Command -in @('screenshot','combat_cancel','events_stop','camera_restore')) { return $true }
    $action = if ($null -ne $Payload) { [string]$Payload.action } else { '' }
    if ($Command -eq 'test_setup') { return $action -ceq 'status' }
    if ($Command -eq 'monitor') { return $action -cin @('read','status','stop') }
    if ($Command -eq 'script_trace') { return $action -ceq 'stop' }
    return $false
}

# IDs of state-changing requests whose outcome nobody has confirmed yet.
function Get-DevBridgeUnconfirmedIds([string]$ExchangeDirectory) {
    foreach ($file in @(Get-ChildItem -LiteralPath $ExchangeDirectory -Filter 'unconfirmed.*.json' -File -ErrorAction Stop)) {
        if ($file.Name -cmatch '^unconfirmed\.([a-f0-9]{32})\.json$') { $Matches[1] }
    }
}
