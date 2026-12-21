[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$ReplayDirectory,
    [Parameter(Mandatory)][string]$GameRoot,
    [switch]$AllowMutations,
    [switch]$ConfirmBaselineRestore
)
$ErrorActionPreference='Stop'
Import-Module (Join-Path $PSScriptRoot 'DevBridge.TestArtifacts.psm1') -Force
$root=[IO.Path]::GetFullPath($ReplayDirectory)
$manifest=Read-DevBridgeArtifact (Join-Path $root 'replay.json')
if ($manifest.replay_version -ne 1 -or $manifest.test_id -notmatch '^[A-Za-z0-9][A-Za-z0-9_-]{0,47}$' -or
    $manifest.slot -lt 0 -or $manifest.slot -gt 99 -or $manifest.baseline_sha256 -notmatch '^[A-F0-9]{64}$' -or
    [string]::IsNullOrWhiteSpace([string]$manifest.world_name) -or $manifest.world_name.Length -gt 128) {
    throw 'Invalid replay manifest.'
}
foreach ($pair in @(@('sequence.json',$manifest.sequence_sha256),@('original-result.json',$manifest.original_result_sha256))) {
    if ((Get-FileHash -LiteralPath (Join-Path $root $pair[0]) -Algorithm SHA256).Hash -cne $pair[1]) { throw 'Replay artifact hash mismatch.' }
}
if (-not $AllowMutations -or -not $ConfirmBaselineRestore) {
    throw 'Replay requires explicit mutation and baseline restoration approval.'
}
$run=Join-Path $root 'run'
if (Test-Path -LiteralPath $run) { throw 'Replay output already exists.' }
$suitePath=Join-Path $root ('suite-' + [Guid]::NewGuid().ToString('N') + '.json')
$suite=[ordered]@{suite_version=1;name='Recorded replay';max_duration_seconds=7200
    tests=@(@{id=$manifest.test_id;sequence='sequence.json';repeat=1;parameters=$manifest.parameters
        expected_baseline_sha256=$manifest.baseline_sha256;expected_baseline_world=$manifest.world_name})}
Write-DevBridgeArtifact $suitePath (ConvertTo-Json $suite -Depth 40)
$arguments=@{SuitePath=$suitePath;GameRoot=$GameRoot;ResultDirectory=$run;BaselineSlot=$manifest.slot;AllowMutations=$true;ConfirmBaselineRestore=$true}
if ($manifest.baseline_checks) {
    $arguments.BaselineChecksJson=ConvertTo-Json -InputObject @($manifest.baseline_checks.common) -Compress -Depth 20
    $arguments.BaselineChecksBySlotJson=ConvertTo-Json -InputObject $manifest.baseline_checks.by_slot -Compress -Depth 20
}
& (Join-Path $PSScriptRoot 'Invoke-DevBridgeTestSuite.ps1') @arguments
$suiteExit=$LASTEXITCODE
if (-not (Test-Path -LiteralPath (Join-Path $run 'suite.json'))) { throw 'Replay did not produce a suite report.' }
$comparison=@{BeforePath=(Join-Path $root 'original-suite.json');AfterPath=(Join-Path $run 'suite.json')
    ReportPath=(Join-Path $root 'comparison.json');SummaryPath=(Join-Path $root 'comparison.md')}
& (Join-Path $PSScriptRoot 'Compare-DevBridgeSequenceResults.ps1') @comparison
$comparisonExit=$LASTEXITCODE
if ($suiteExit -ne 0) { exit 1 }
exit $comparisonExit
