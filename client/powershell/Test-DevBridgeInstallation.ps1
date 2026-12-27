[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$GameRoot,
    [switch]$Probe,
    [string]$ExpectedPluginVersion = '1.1.0',
    [ValidateSet('allow_camera_control','allow_scenario_start','allow_player_control','allow_menu_control',
        'allow_save_operations','allow_dialogue_control','allow_world_interactions','allow_combat_control',
        'allow_test_setup','allow_script_tracing','allow_script_conditions')][string[]]$RequiredPermission = @(),
    [ValidatePattern('^$|^[0-9A-Fa-f]{64}$')][string]$ExpectedDllSha256
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'DevBridge.IpcPolicy.ps1')
$checks = [Collections.Generic.List[object]]::new()
function Add-Check([string]$Name,[string]$Status,[string]$Detail,[string]$Remedy) {
    $checks.Add(@{name=$Name;status=$Status;detail=$Detail;remedy=$Remedy})
}
$root = [IO.Path]::GetFullPath($GameRoot)
$exe = [IO.Path]::GetFullPath((Join-Path $root 'System/Gothic2.exe'))
$dll = Join-Path $root 'System/Autorun/ZenGinDevBridge.dll'
$configPath = Join-Path $root 'ZenGinDevBridge.config.json'
$settings = $null
$validConfig = $true
if (Test-Path -LiteralPath $exe -PathType Leaf) { Add-Check 'game' 'PASS' 'Gothic2.exe found.' '' }
else { Add-Check 'game' 'FAIL' 'Gothic2.exe not found.' 'Select the Gothic II installation root.' }
if (Test-Path -LiteralPath $dll -PathType Leaf) {
    $hash = (Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash
    if ($ExpectedDllSha256 -and $hash -ne $ExpectedDllSha256) {
        Add-Check 'dll' 'FAIL' "SHA-256 $hash" 'Check the installed plugin against the intended release.'
    } else { Add-Check 'dll' 'PASS' "SHA-256 $hash" '' }
} else { Add-Check 'dll' 'FAIL' 'Plugin DLL missing from System/Autorun.' 'Install the plugin in System/Autorun.' }
$exchangeName = 'ZenGinDevBridge'
if (Test-Path -LiteralPath $configPath -PathType Leaf) {
    try {
        if ((Get-Item -LiteralPath $configPath).Length -gt 16384) { throw 'Configuration exceeds the native 16384-byte limit.' }
        $settings = Get-Content -LiteralPath $configPath -Raw -Encoding UTF8 | ConvertFrom-Json
        if ($settings -isnot [System.Management.Automation.PSCustomObject]) { throw 'Configuration must be an object.' }
        if ($settings.PSObject.Properties.Name -contains 'config_version' -and
            (($settings.config_version -isnot [long] -and $settings.config_version -isnot [int]) -or $settings.config_version -ne 1)) {
            throw 'Unsupported config_version; expected integer 1.'
        }
        foreach ($key in @('allow_camera_control','allow_scenario_start','allow_player_control','allow_menu_control',
            'allow_save_operations','allow_dialogue_control','allow_world_interactions','allow_combat_control',
            'allow_test_setup','allow_script_tracing','allow_script_conditions')) {
            if ($settings.PSObject.Properties.Name -contains $key -and $settings.$key -isnot [bool]) {
                throw "$key must be a boolean."
            }
        }
        if ($settings.PSObject.Properties.Name -contains 'exchange_directory') {
            if ($settings.exchange_directory -isnot [string]) { throw 'exchange_directory must be a string.' }
            $exchangeName = $settings.exchange_directory
        }
        if ($exchangeName.Length -gt 64 -or $exchangeName -notmatch '^[A-Za-z0-9._-]+$' -or
            $exchangeName -in @('.','..') -or $exchangeName.EndsWith('.')) {
            throw 'exchange_directory must be a valid local folder name of at most 64 ASCII characters.'
        }
        Add-Check 'configuration' 'PASS' 'Local JSON and exchange directory name are valid.' ''
    } catch {
        $validConfig = $false
        Add-Check 'configuration' 'FAIL' $_.Exception.Message 'Correct the local configuration and restart the game.'
    }
} else { Add-Check 'configuration' 'WARN' 'No local configuration; defaults apply.' 'Create a local configuration only if non-default permissions are needed.' }
if ($validConfig) {
    foreach ($permission in $RequiredPermission) {
        if ($settings -and $settings.$permission -eq $true) {
            Add-Check $permission 'PASS' 'Enabled in local configuration.' ''
        } else {
            Add-Check $permission 'WARN' 'Disabled in local configuration.' 'Enable only for an isolated testbed if the operation is required, then restart the game.'
        }
    }
}
$running = @()
foreach ($process in @(Get-Process -Name Gothic2 -ErrorAction SilentlyContinue)) {
    try { if ($process.Path -and [string]::Equals($process.Path,$exe,[StringComparison]::OrdinalIgnoreCase)) { $running += $process.Id } }
    catch { }
    finally { $process.Dispose() }
}
if ($running.Count) { Add-Check 'process' 'PASS' "Matching process IDs: $($running -join ', ')" '' }
else { Add-Check 'process' 'WARN' 'No process matches the specified executable.' 'Start the intended game installation before probing.' }
if ($validConfig) {
    $exchange = Join-Path $root $exchangeName
    if (Test-Path -LiteralPath $exchange -PathType Container) {
        try {
            [void][IO.Directory]::GetFileSystemEntries($exchange)
            Add-Check 'ipc' 'PASS' 'Exchange directory is readable.' ''
        } catch { Add-Check 'ipc' 'FAIL' 'Exchange directory cannot be read.' 'Check directory permissions.' }
        $lockPath = Join-Path $exchange 'client.lock'
        if (Test-Path -LiteralPath $lockPath -PathType Leaf) {
            $detail = 'Lock owner is unknown or uses the legacy format.'
            try {
                $ownerId = (Get-Content -LiteralPath $lockPath -Raw -Encoding ASCII).Trim()
                if ($ownerId -match '^[a-f0-9]{32}$') {
                    $ownerPath = Join-Path $exchange "client-owner.$ownerId.json"
                    if (Test-Path -LiteralPath $ownerPath -PathType Leaf) {
                        $owner = Get-Content -LiteralPath $ownerPath -Raw -Encoding UTF8 | ConvertFrom-Json
                        if ($owner.id -ceq $ownerId -and $owner.pid -gt 0 -and $owner.started_ticks) {
                            $ownerProcess = Get-Process -Id ([int]$owner.pid) -ErrorAction SilentlyContinue
                            try {
                                if ($ownerProcess -and $ownerProcess.StartTime.ToUniversalTime().Ticks.ToString() -ceq [string]$owner.started_ticks) {
                                    $detail = 'Lock belongs to a running client.'
                                } else { $detail = 'Lock owner is no longer running; the lock may be stale.' }
                            } finally { if ($ownerProcess) { $ownerProcess.Dispose() } }
                        }
                    }
                }
            } catch { $detail = 'Lock owner could not be inspected.' }
            Add-Check 'ipc_lock' 'WARN' $detail 'Inspect the owning client and pending request before manual recovery. No files were changed.'
        }
        $unconfirmed = @(Get-DevBridgeUnconfirmedIds $exchange)
        if ($unconfirmed.Count) {
            Add-Check 'ipc_unconfirmed' 'WARN' "Unconfirmed state-changing requests: $($unconfirmed -join ', ')." 'Check the game state, then pass -AcknowledgeUnconfirmed <id> to Query-DevBridge.ps1. If the state is wrong, restore a save as described in docs/API.md.'
        }
        if (Test-Path -LiteralPath (Join-Path $exchange 'request.json')) {
            Add-Check 'ipc_request' 'WARN' 'A pending request exists.' 'Wait for the owning client; do not retry an uncertain mutation.'
        }
    } else { Add-Check 'ipc' 'WARN' 'Exchange directory does not exist.' 'Start the plugin or check the configured directory name.' }
    if ($Probe -and $running.Count -eq 1 -and (Test-Path -LiteralPath $dll -PathType Leaf) -and
        (Test-Path -LiteralPath $exchange -PathType Container) -and
        -not (Test-Path -LiteralPath (Join-Path $exchange 'client.lock')) -and
        -not (Test-Path -LiteralPath (Join-Path $exchange 'request.json'))) {
        try {
            $reply = & (Join-Path $PSScriptRoot 'Query-DevBridge.ps1') -GameRoot $root -Command ping -TimeoutSeconds 10 |
                ConvertFrom-Json
            if (-not $reply.ok) { throw "Ping returned $($reply.error_code)." }
            if ($reply.protocol_version -ne 1) { Add-Check 'protocol' 'FAIL' "Received $($reply.protocol_version)." 'Use a protocol 1 plugin.' }
            else { Add-Check 'protocol' 'PASS' 'Protocol 1.' '' }
            if ($ExpectedPluginVersion -and $reply.plugin_version -ne $ExpectedPluginVersion) {
                Add-Check 'plugin_version' 'FAIL' "Active version $($reply.plugin_version)." 'Check the installed DLL and restart the game.'
            } else { Add-Check 'plugin_version' 'PASS' "Active version $($reply.plugin_version)." '' }
            Add-Check 'capabilities' 'PASS' ($reply.capabilities | ConvertTo-Json -Compress -Depth 10) ''
        } catch { Add-Check 'ping' 'FAIL' $_.Exception.Message 'Check the plugin, game state and IPC files; do not retry an uncertain mutation.' }
    } elseif ($Probe) { Add-Check 'ping' 'SKIPPED' 'Probe prerequisites were not met.' 'Resolve the process, configuration or IPC checks first.' }
}
@{distribution_version='1.1.0';expected_plugin_version=$ExpectedPluginVersion;protocol_version=1;game_root=$root;checks=@($checks);ok=(@($checks | Where-Object status -eq 'FAIL').Count -eq 0)} |
    ConvertTo-Json -Depth 15
