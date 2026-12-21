[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$SuiteReportPath,
    [Parameter(Mandatory)][string]$SequencePath,
    [Parameter(Mandatory)][string]$TestId,
    [ValidateRange(1,10)][int]$Iteration=1,
    [Parameter(Mandatory)][string]$OutputDirectory
)
$ErrorActionPreference='Stop'
Import-Module (Join-Path $PSScriptRoot 'DevBridge.TestArtifacts.psm1') -Force
$suite=Read-DevBridgeArtifact $SuiteReportPath
$rows=@($suite.results | Where-Object { $_.id -ceq $TestId -and $_.iteration -eq $Iteration })
if ($rows.Count -ne 1 -or -not $rows[0].report -or -not $rows[0].baseline_before.fingerprint_sha256) {
    throw 'One result with a confirmed baseline is required.'
}
$row=$rows[0]
if ($row.report -notmatch '^[A-Za-z0-9][A-Za-z0-9._-]*\.json$') { throw 'Unsafe report reference.' }
$resultPath=Join-Path (Split-Path -Parent ([IO.Path]::GetFullPath($SuiteReportPath))) $row.report
$result=Read-DevBridgeArtifact $resultPath
$sequenceHash=(Get-FileHash -LiteralPath $SequencePath -Algorithm SHA256).Hash
if ($sequenceHash -cne $result.sequence_sha256 -or $sequenceHash -cne $row.sequence_sha256) {
    throw 'Sequence does not match the recorded run.'
}
$out=[IO.Path]::GetFullPath($OutputDirectory)
if (Test-Path -LiteralPath $out) { throw 'Replay directory must not already exist.' }
[void][IO.Directory]::CreateDirectory($out)
[IO.File]::Copy([IO.Path]::GetFullPath($SequencePath),(Join-Path $out 'sequence.json'),$false)
[IO.File]::Copy($resultPath,(Join-Path $out 'original-result.json'),$false)
$original=[ordered]@{ suite=$suite.suite; results=@(@{id=$TestId;iteration=1;status=$row.status;report='original-result.json';baseline_before=$row.baseline_before}) }
Write-DevBridgeArtifact (Join-Path $out 'original-suite.json') (ConvertTo-Json $original -Depth 40)
$manifest=[ordered]@{
    replay_version=1; test_id=$TestId; original_iteration=$Iteration; sequence_sha256=$sequenceHash
    original_result_sha256=(Get-FileHash -LiteralPath $resultPath -Algorithm SHA256).Hash
    slot=[int]$row.baseline_before.slot; baseline_sha256=$row.baseline_before.fingerprint_sha256
    world_name=$row.baseline_before.world_name; baseline_checks=$suite.baseline_checks
    parameters=$result.parameters; plugin_version=$suite.plugin_version; dll_sha256=$suite.dll_sha256
}
Write-DevBridgeArtifact (Join-Path $out 'replay.json') (ConvertTo-Json $manifest -Depth 40)
@{directory=$out;test=$TestId;slot=$manifest.slot} | ConvertTo-Json -Compress
