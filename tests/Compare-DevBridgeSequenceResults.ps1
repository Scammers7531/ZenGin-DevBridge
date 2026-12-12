<#
.SYNOPSIS
Compares two result files produced by Invoke-DevBridgeTestSequence.ps1 (v0.8.0).
.DESCRIPTION
Reports per-step regressions (PASS -> anything else), fixes, new and removed steps, and duration
changes, e.g. between two plugin builds. Reads files only; never talks to the game.
Exit code 1 when at least one regression is found (or, with -FailOnUnavailable, an UNAVAILABLE step
appears that was PASS before).
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$BeforePath,
    [Parameter(Mandatory=$true)][string]$AfterPath,
    [string]$ReportPath,
    [ValidateRange(0, 3600000)][int]$DurationToleranceMs = 0
)
$ErrorActionPreference = 'Stop'

function Read-Result([string]$Path) {
    $full = [IO.Path]::GetFullPath($Path)
    if (-not (Test-Path -LiteralPath $full -PathType Leaf)) { throw "Result file not found: $full" }
    $item = Get-Item -LiteralPath $full
    if ($item.Length -gt 33554432) { throw "Result file is too large: $full" }
    try { $result = Get-Content -LiteralPath $full -Raw -Encoding UTF8 | ConvertFrom-Json -AsHashtable }
    catch { throw "Result is not valid JSON: $full" }
    if ($result -isnot [System.Collections.IDictionary] -or $result.steps -isnot [array] -or [string]::IsNullOrWhiteSpace([string]$result.status)) {
        throw "File is not a sequence result (needs status and steps): $full"
    }
    $byId = [ordered]@{}
    foreach ($step in $result.steps) {
        $id = [string]$step.id
        if ([string]::IsNullOrWhiteSpace($id) -or $byId.Contains($id)) { throw "Result has a missing or duplicate step id: '$id'" }
        $byId[$id] = $step
    }
    return [pscustomobject]@{ Result = $result; Steps = $byId }
}

$before = Read-Result $BeforePath
$after = Read-Result $AfterPath
$regressions = @(); $fixes = @(); $changed = @(); $added = @(); $removed = @(); $slower = @()
foreach ($id in $before.Steps.Keys) {
    if (-not $after.Steps.Contains($id)) { $removed += $id; continue }
    $was = [string]$before.Steps[$id].status; $now = [string]$after.Steps[$id].status
    if ($was -ceq $now) {
        $delta = [int]$after.Steps[$id].duration_ms - [int]$before.Steps[$id].duration_ms
        if ($DurationToleranceMs -gt 0 -and $delta -gt $DurationToleranceMs) {
            $slower += [ordered]@{ id = $id; before_ms = [int]$before.Steps[$id].duration_ms; after_ms = [int]$after.Steps[$id].duration_ms }
        }
        continue
    }
    $row = [ordered]@{ id = $id; before = $was; after = $now; reason = [string]$after.Steps[$id].reason }
    if ($was -eq 'PASS') { $regressions += $row }
    elseif ($now -eq 'PASS') { $fixes += $row }
    else { $changed += $row }
}
foreach ($id in $after.Steps.Keys) { if (-not $before.Steps.Contains($id)) { $added += $id } }

$report = [ordered]@{
    before_status = [string]$before.Result.status
    after_status = [string]$after.Result.status
    regressions = $regressions; fixes = $fixes; other_status_changes = $changed
    added_steps = $added; removed_steps = $removed; slower_steps = $slower
    regression_count = $regressions.Count
}
$json = $report | ConvertTo-Json -Depth 6
if ($ReportPath) {
    $out = [IO.Path]::GetFullPath($ReportPath); $parent = Split-Path -Parent $out
    if ($parent -and -not (Test-Path -LiteralPath $parent)) { [void][IO.Directory]::CreateDirectory($parent) }
    [IO.File]::WriteAllText($out, $json, [Text.UTF8Encoding]::new($false))
}
$json
if ($regressions.Count -gt 0) { exit 1 }
