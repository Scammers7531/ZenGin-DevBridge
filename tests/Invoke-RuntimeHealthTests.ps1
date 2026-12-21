[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$root = Join-Path ([IO.Path]::GetTempPath()) ('DevBridge-health-test-' + [Guid]::NewGuid().ToString('N'))
$exchange = Join-Path $root 'exchange'
$script = Join-Path $PSScriptRoot '../client/powershell/Get-DevBridgeRuntimeHealth.ps1'
[void][IO.Directory]::CreateDirectory($exchange)
try {
    $health = & $script -GameRoot $root -ExchangeDirectory $exchange | ConvertFrom-Json
    if ($health.state -ne 'process_not_found' -or $health.ipc_request_present -or
        $health.render_hook_state -ne 'unknown') { throw 'Incorrect absent-process report.' }
    $request = Join-Path $exchange 'request.json'
    [IO.File]::WriteAllText((Join-Path $exchange 'plugin-heartbeat.json'), '{"event":"hook_ready","pid":12345}')
    [IO.File]::WriteAllText($request, '{"id":"test","command":"item_drop","expires_at_unix_ms":1}')
    $before = (Get-FileHash -LiteralPath $request).Hash
    $health = & $script -GameRoot $root -ExchangeDirectory $exchange | ConvertFrom-Json
    if (-not $health.ipc_request_present -or $health.pending_id -ne 'test' -or
        $health.outcome -ne 'unconfirmed_do_not_retry_mutations' -or $health.hook_startup_pid -ne 12345 -or
        $health.hook_startup_matches_process -or $null -eq $health.hook_startup_age_ms -or
        (Get-FileHash -LiteralPath $request).Hash -ne $before) { throw 'Pending mutation was misreported or changed.' }
    [IO.File]::WriteAllText((Join-Path $root 'ZenGinDevBridge.config.json'), '{"exchange_directory":"../other"}')
    $rejected = $false
    try { $null = & $script -GameRoot $root } catch { $rejected = $true }
    if (-not $rejected) { throw 'Unsafe exchange name was accepted.' }
    'PASS: health distinguishes an absent process and preserves pending mutations and unknown states.'
} finally {
    $temp = [IO.Path]::GetFullPath([IO.Path]::GetTempPath()).TrimEnd([IO.Path]::DirectorySeparatorChar)
    if ((Split-Path -Parent $root) -eq $temp -and (Split-Path -Leaf $root) -match '^DevBridge-health-test-[a-f0-9]{32}$') {
        Remove-Item -LiteralPath $root -Recurse -Force
    } else { throw 'Unexpected test directory.' }
}
