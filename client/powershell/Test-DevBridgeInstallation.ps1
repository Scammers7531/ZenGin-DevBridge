[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$GameRoot,
    [switch]$Probe,
    [string]$ExpectedPluginVersion,
    [ValidatePattern('^$|^[0-9A-Fa-f]{64}$')][string]$ExpectedDllSha256
)
$ErrorActionPreference = 'Stop'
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
        $settings = Get-Content -LiteralPath $configPath -Raw -Encoding UTF8 | ConvertFrom-Json
        if ($settings -isnot [System.Management.Automation.PSCustomObject]) { throw 'Configuration must be an object.' }
        if ($settings.exchange_directory) { $exchangeName = [string]$settings.exchange_directory }
        if ([string]::IsNullOrWhiteSpace($exchangeName) -or $exchangeName -in @('.','..') -or $exchangeName -match '[/\\:]') {
            throw 'exchange_directory must be a single folder name.'
        }
        Add-Check 'configuration' 'PASS' 'Local JSON and exchange directory name are valid.' ''
    } catch {
        $validConfig = $false
        Add-Check 'configuration' 'FAIL' $_.Exception.Message 'Correct the local configuration and restart the game.'
    }
} else { Add-Check 'configuration' 'PASS' 'No local configuration; defaults apply.' '' }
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
        if ((Test-Path -LiteralPath (Join-Path $exchange 'client.lock')) -or
            (Test-Path -LiteralPath (Join-Path $exchange 'request.json'))) {
            Add-Check 'ipc_lock' 'WARN' 'A client lock or request exists.' 'Wait for the owning client; inspect the request before manual recovery.'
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
@{game_root=$root;checks=@($checks);ok=(@($checks | Where-Object status -eq 'FAIL').Count -eq 0)} |
    ConvertTo-Json -Depth 15
