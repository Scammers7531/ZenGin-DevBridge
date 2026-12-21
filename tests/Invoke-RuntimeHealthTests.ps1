[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$root = Join-Path ([IO.Path]::GetTempPath()) ('DevBridge-health-test-' + [Guid]::NewGuid().ToString('N'))
$exchange = Join-Path $root 'exchange'
$script = Join-Path $PSScriptRoot '../client/powershell/Get-DevBridgeRuntimeHealth.ps1'
[void][IO.Directory]::CreateDirectory($exchange)
try {
    # Exercise the same named-section layout used by the native plugin.
    $null = & $script -GameRoot $root -ExchangeDirectory $exchange
    $tokens = $null; $parseErrors = $null
    $ast = [Management.Automation.Language.Parser]::ParseFile($script, [ref]$tokens, [ref]$parseErrors)
    if ($parseErrors.Count) { throw 'Health script did not parse.' }
    $definition = $ast.Find({param($node)
        $node -is [Management.Automation.Language.FunctionDefinitionAst] -and $node.Name -eq 'Read-RuntimeHealthSnapshot'
    }, $true)
    if (-not $definition) { throw 'Health snapshot reader missing.' }
    . ([scriptblock]::Create($definition.Extent.Text))
    $mapping = [IO.MemoryMappedFiles.MemoryMappedFile]::CreateNew("Local\ZenGinDevBridgeHealth-$PID", 40)
    try {
        $view = $mapping.CreateViewAccessor(0, 40)
        try {
            $view.Write(0, [int]0x44424831); $view.Write(4, [int]$PID)
            $tick = [BitConverter]::ToInt32([BitConverter]::GetBytes([DevBridgeWindowHealth]::GetTickCount()), 0)
            $view.Write(8, $tick); $view.Write(32, [int]2); $view.Write(36, [int]1)
            $snapshot = Read-RuntimeHealthSnapshot $PID
            if ($null -eq $snapshot.render_age_ms -or $snapshot.render_age_ms -gt 5000 -or
                $snapshot.active_workers -ne 2 -or $snapshot.active_pump -ne 1) {
                throw 'Snapshot layout was not read correctly.'
            }
            $view.Write(4, [int]0)
            if ($null -ne (Read-RuntimeHealthSnapshot $PID)) { throw 'Mismatched snapshot PID was accepted.' }
        } finally { $view.Dispose() }
    } finally { $mapping.Dispose() }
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
