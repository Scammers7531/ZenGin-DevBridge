<#
.SYNOPSIS
  Measures the round-trip latency of the DevBridge file protocol (client -> plugin -> client).
.DESCRIPTION
  Sends -Count sequential requests of -Command (default: ping, read-only) through Query-DevBridge.ps1
  and reports min/mean/p50/p95/p99/max in milliseconds. The figures include PowerShell process start,
  file I/O and the plugin's frame-driven polling, so they describe the whole client path, not the plugin
  alone. Requires a running game with the plugin. Does not change game state for read-only commands.
  For frame time, memory and CPU use: Query-DevBridge.ps1 -Command monitor -PayloadJson '{"target_type":"performance"}'
#>
[CmdletBinding()]
param(
    [ValidateRange(1,500)][int]$Count = 20,
    [string]$Command = 'ping',
    [string]$PayloadJson,
    [string]$GameRoot,
    [string]$ExchangeDirectory,
    [string]$QueryScript = (Join-Path $PSScriptRoot 'Query-DevBridge.ps1'),
    [string]$SummaryPath
)
$ErrorActionPreference = 'Stop'
function Get-NearestRank([double[]]$Sorted, [double]$Fraction) {
    if ($Sorted.Count -eq 0) { return 0.0 }
    $rank = [Math]::Ceiling($Fraction * $Sorted.Count)
    $index = [Math]::Max(0, [Math]::Min($Sorted.Count - 1, $rank - 1))
    return [double]$Sorted[$index]
}
function Get-LatencySummary([double[]]$Values) {
    if ($Values.Count -eq 0) { return [ordered]@{ count = 0 } }
    $sorted = @($Values | Sort-Object)
    $mean = ($Values | Measure-Object -Average).Average
    return [ordered]@{
        count = $Values.Count
        min_ms = $sorted[0]; max_ms = $sorted[-1]; mean_ms = [Math]::Round($mean, 3)
        p50_ms = Get-NearestRank $sorted 0.50; p95_ms = Get-NearestRank $sorted 0.95; p99_ms = Get-NearestRank $sorted 0.99
    }
}
$latencies = New-Object System.Collections.Generic.List[double]
$failures = 0
for ($i = 0; $i -lt $Count; $i++) {
    $arguments = @{ Command = $Command }
    if ($PayloadJson) { $arguments.PayloadJson = $PayloadJson }
    if ($GameRoot) { $arguments.GameRoot = $GameRoot }
    if ($ExchangeDirectory) { $arguments.ExchangeDirectory = $ExchangeDirectory }
    $watch = [Diagnostics.Stopwatch]::StartNew()
    try {
        $response = & $QueryScript @arguments
        $watch.Stop()
        if ($response -and $response.ok -eq $false) { $failures++ } else { $latencies.Add($watch.Elapsed.TotalMilliseconds) }
    } catch {
        $watch.Stop()
        $failures++
    }
}
$report = [ordered]@{
    command = $Command; requested = $Count; failures = $failures
    latency = Get-LatencySummary @($latencies)
    note = 'Client-path latency including process start and file I/O; not a plugin-only figure.'
}
if ($SummaryPath) { $report | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $SummaryPath -Encoding UTF8 }
$report | ConvertTo-Json -Depth 6
if ($failures -gt 0) { exit 1 }
