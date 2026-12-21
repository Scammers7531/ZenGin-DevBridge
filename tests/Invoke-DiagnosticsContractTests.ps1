$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$plugin = Get-Content -LiteralPath (Join-Path $root 'src/Plugin.ipp') -Raw
$diagnostics = Get-Content -LiteralPath (Join-Path $root 'src/Diagnostics.ipp') -Raw
$trace = Get-Content -LiteralPath (Join-Path $root 'src/ScriptDiagnostics.ipp') -Raw
$client = Get-Content -LiteralPath (Join-Path $root 'client/powershell/Query-DevBridge.ps1') -Raw
$set = [regex]::Match($client, 'ValidateSet\(([^\r\n]+)\)').Groups[1].Value
$commands = @([regex]::Matches($set, "'([a-z_]+)'") | ForEach-Object { $_.Groups[1].Value })
if ($commands.Count -ne 85 -or @($commands | Select-Object -Unique).Count -ne 85) { throw 'Expected 85 unique client commands.' }
foreach ($command in @('script_trace','visual_diagnostics','audio_diagnostics','resource_diagnostics')) {
    if ($plugin -notmatch ('command == "' + $command + '"')) { throw "Missing route: $command" }
}
if ($plugin -notmatch 'config\.value\("allow_script_tracing", false\)') { throw 'Tracing must default to disabled.' }
if ($diagnostics -notmatch 'conditions_evaluated", false') { throw 'Dialogue conditions must remain unevaluated.' }
if ($trace -notmatch 'max_duration_ms' -or $trace -notmatch 'max_calls' -or $trace -notmatch 'limit_or_world_changed') {
    throw 'Trace bounds or lifecycle guard missing.'
}
if ($diagnostics -notmatch '(?s)json codeMasterTriggeredSlaves\(.*?flags\.orderRelevant\s*\?.*?:\s*MAX_SLAVES') {
    throw 'Unordered CodeMaster slots must be inspected independently of the ordered counter.'
}
Write-Output 'PASS: 85 unique client commands, diagnostic routes, defaults and bounds (source contracts only).'
