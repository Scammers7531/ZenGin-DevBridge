[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$build = [IO.Path]::GetFullPath((Join-Path $root 'build'))
$fixture = [IO.Path]::GetFullPath((Join-Path $build ('health-test-' + [guid]::NewGuid().ToString('N'))))
if (-not $fixture.StartsWith($build + [IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)) { throw 'Invalid fixture path' }
$diagnostic = Join-Path $root 'client/powershell/Test-DevBridgeInstallation.ps1'
try {
    New-Item -ItemType Directory -Force -Path (Join-Path $fixture 'System/Autorun') | Out-Null
    $missing = & $diagnostic -GameRoot $fixture -Probe | ConvertFrom-Json
    if ($missing.ok -or 'SKIPPED' -notin $missing.checks.status) { throw 'Missing installation was not detected.' }
    Set-Content -LiteralPath (Join-Path $fixture 'System/Gothic2.exe') -Value 'fixture'
    Set-Content -LiteralPath (Join-Path $fixture 'System/Autorun/ZenGinDevBridge.dll') -Value 'fixture'
    Set-Content -LiteralPath (Join-Path $fixture 'ZenGinDevBridge.config.json') -Value '{"exchange_directory":"../other"}'
    $invalid = & $diagnostic -GameRoot $fixture | ConvertFrom-Json
    if ($invalid.ok -or -not ($invalid.checks | Where-Object { $_.name -eq 'configuration' -and $_.status -eq 'FAIL' })) {
        throw 'Invalid configuration was not detected.'
    }
    Set-Content -LiteralPath (Join-Path $fixture 'ZenGinDevBridge.config.json') -Value '{"exchange_directory":"ZenGinDevBridge"}'
    $wrongHash = & $diagnostic -GameRoot $fixture -ExpectedDllSha256 ('0' * 64) | ConvertFrom-Json
    if ($wrongHash.ok) { throw 'DLL mismatch was not detected.' }
    Set-Content -LiteralPath (Join-Path $fixture 'ZenGinDevBridge.config.json') -Value '{"config_version":2}'
    $wrongConfig = & $diagnostic -GameRoot $fixture | ConvertFrom-Json
    if ($wrongConfig.ok) { throw 'Unsupported configuration version was not detected.' }
    Set-Content -LiteralPath (Join-Path $fixture 'ZenGinDevBridge.config.json') -Value '{"allow_player_control":"true"}'
    if ((& $diagnostic -GameRoot $fixture | ConvertFrom-Json).ok) { throw 'Invalid permission type was not detected.' }
    Set-Content -LiteralPath (Join-Path $fixture 'ZenGinDevBridge.config.json') -Value '{"exchange_directory":"ZenGinDevBridge"}'
    $exchange = Join-Path $fixture 'ZenGinDevBridge'
    New-Item -ItemType Directory -Path $exchange | Out-Null
    $id = 'a' * 32
    Set-Content -LiteralPath (Join-Path $exchange 'client.lock') -Value $id
    $ownerPath = Join-Path $exchange "client-owner.$id.json"
    @{id=$id;pid=$PID;started_ticks=(Get-Process -Id $PID).StartTime.ToUniversalTime().Ticks.ToString()} |
        ConvertTo-Json | Set-Content -LiteralPath $ownerPath
    $active = & $diagnostic -GameRoot $fixture -RequiredPermission allow_player_control | ConvertFrom-Json
    if (($active.checks | Where-Object name -eq 'ipc_lock').detail -notmatch 'running client' -or
        ($active.checks | Where-Object name -eq 'allow_player_control').status -ne 'WARN') { throw 'Active lock or permission not detected.' }
    @{id=$id;pid=2147483647;started_ticks='1'} | ConvertTo-Json | Set-Content -LiteralPath $ownerPath
    $stale = & $diagnostic -GameRoot $fixture -Probe | ConvertFrom-Json
    if (($stale.checks | Where-Object name -eq 'ipc_lock').detail -notmatch 'stale' -or
        -not (Test-Path -LiteralPath (Join-Path $exchange 'client.lock'))) { throw 'Stale lock was not reported safely.' }
    Write-Output 'PASS: installation, configuration, permissions and lock diagnostics.'
} finally {
    if (Test-Path -LiteralPath $fixture) { Remove-Item -LiteralPath $fixture -Recurse -Force }
}
