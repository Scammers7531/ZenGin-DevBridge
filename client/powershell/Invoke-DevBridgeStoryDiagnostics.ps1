[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$GameRoot,
    [Parameter(Mandatory)][string[]]$Symbols,
    [Parameter(Mandatory)][string]$OutputPath,
    [Parameter(Mandatory)][scriptblock]$Action,
    [string]$NpcName,
    [switch]$Trace
)

$ErrorActionPreference = 'Stop'
if ($Symbols.Count -lt 1 -or $Symbols.Count -gt 16) { throw 'Provide 1 to 16 global symbols.' }
$client = Join-Path $PSScriptRoot 'Query-DevBridge.ps1'
function Invoke-StoryQuery([string]$Command, [hashtable]$Payload = @{}) {
    $raw = & $client -GameRoot $GameRoot -Command $Command -PayloadJson ($Payload | ConvertTo-Json -Compress -Depth 12) -TimeoutSeconds 60
    return ($raw | ConvertFrom-Json)
}
function Read-StoryState {
    $values = @($Symbols | ForEach-Object { Invoke-StoryQuery 'daedalus_read' @{symbol=$_} })
    $npc = if ($NpcName) { Invoke-StoryQuery 'npc_inspect' @{name=$NpcName;include_dialogue_infos=$true} }
    return @{journal=(Invoke-StoryQuery 'journal_read' @{section='all'});inventory=(Invoke-StoryQuery 'inventory_list' @{limit=100});
        symbols=$values;npc=$npc;game=(Invoke-StoryQuery 'game_state')}
}

$report = [ordered]@{schema_version=1; started_at_utc=[DateTime]::UtcNow.ToString('o'); before=(Read-StoryState);
    after=$null; action_result=@(); watch=$null; trace=$null; events=$null; action_error=$null; cleanup_errors=@()}
$eventsStarted = $false
$watchStarted = $false
$traceStarted = $false
try {
    $r = Invoke-StoryQuery 'events_start' @{capacity=256}
    if (-not $r.ok) { throw 'Event recording could not start.' }
    $eventsStarted = $true
    $r = Invoke-StoryQuery 'monitor' @{action='start';target_type='daedalus';symbols=$Symbols;duration_ms=300000}
    if (-not $r.ok) { throw 'Symbol watch could not start.' }
    $watchStarted = $true
    if ($Trace) {
        $r = Invoke-StoryQuery 'script_trace' @{action='start';max_duration_ms=300000;max_calls=100000}
        if (-not $r.ok) { throw 'Script tracing could not start.' }
        $traceStarted = $true
        $deadline = [DateTime]::UtcNow.AddSeconds(120)
        do {
            $r = Invoke-StoryQuery 'script_trace' @{action='status'}
            if ($r.active) { break }
            if (-not $r.ok -or -not $r.preparing) { throw 'Script tracing stopped before becoming active.' }
            Start-Sleep -Milliseconds 250
        } while ([DateTime]::UtcNow -lt $deadline)
        if (-not $r.active) { throw 'Script tracing did not become active before the deadline.' }
    }
    $query = { param($Command, $Payload = @{}) Invoke-StoryQuery $Command $Payload }
    $report.action_result = @(& $Action $query)
    $report.after = Read-StoryState
} catch {
    $report.action_error = $_.Exception.Message
} finally {
    foreach ($step in @('watch','trace','events')) {
        try {
            if ($step -eq 'watch' -and $watchStarted) { $report.watch = Invoke-StoryQuery 'monitor' @{action='stop'} }
            if ($step -eq 'trace' -and $traceStarted) {
                $null = Invoke-StoryQuery 'script_trace' @{action='stop'}
                $report.trace = Invoke-StoryQuery 'script_trace' @{action='read';limit=64}
            }
            if ($step -eq 'events' -and $eventsStarted) {
                try { $report.events = Invoke-StoryQuery 'events_read' @{limit=128} }
                finally { $null = Invoke-StoryQuery 'events_stop' }
            }
        } catch { $report.cleanup_errors += "$step : $($_.Exception.Message)" }
    }
    $report.finished_at_utc = [DateTime]::UtcNow.ToString('o')
    $full = [IO.Path]::GetFullPath($OutputPath)
    [IO.Directory]::CreateDirectory((Split-Path -Parent $full)) | Out-Null
    $report | ConvertTo-Json -Depth 30 | Set-Content -LiteralPath $full -Encoding utf8NoBOM
}
if ($report.action_error -or $report.cleanup_errors.Count) { throw "Story diagnostics completed with errors. See $OutputPath." }
