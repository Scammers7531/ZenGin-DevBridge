[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Join-Path ([IO.Path]::GetTempPath()) ('DevBridge-advanced-tests-' + [Guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($root)
$clientRoot=Join-Path $PSScriptRoot '../client/powershell'
$runner=Join-Path $clientRoot 'Invoke-DevBridgeTestSequence.ps1'
$compare=Join-Path $clientRoot 'Compare-DevBridgeSequenceResults.ps1'
Import-Module (Join-Path $clientRoot 'DevBridge.TestArtifacts.psm1') -Force
function Save([string]$Name,$Value) {
    $path=Join-Path $root $Name
    [IO.File]::WriteAllText($path,(ConvertTo-Json -InputObject $Value -Depth 40),[Text.UTF8Encoding]::new($false))
    return $path
}
function Check([bool]$Condition,[string]$Name) {
    if (-not $Condition) { throw "FAIL: $Name" }
    Write-Host "PASS: $Name"
}
try {
    $stamp=Save 'timestamp.json' @{ value='2026-12-21T20:01:02.1234560Z' }
    Check ((Read-DevBridgeArtifact $stamp).value -ceq '2026-12-21T20:01:02.1234560Z') 'timestamps retain their exact representation'
    $stats=Get-DevBridgeDurationStats @(1..20)
    Check ($stats.median -eq 10.5 -and $stats.p90 -eq 18 -and $stats.p95 -eq 19 -and $null -eq $stats.p99) 'percentiles and median'
    $runs=Get-DevBridgeRunStats @(@{status='PASS';duration_ms=10},@{status='FAIL';duration_ms=20;steps=@(@{id='check';status='FAIL';reason='assertion'})})
    Check ($runs.pass_rate -eq .5 -and $runs.failure_pattern -eq 'intermittent' -and $runs.failing_steps.check -eq 1) 'run aggregation preserves failures'
    $suiteRuns=Get-DevBridgeRunStats @(
        @{status='FAIL';steps=@(@{id='check';status='FAIL';reason='assertion'},@{id='later';status='SKIPPED'})},
        @{status='ERROR';reason='restore failed';steps=@()}
    )
    Check ($suiteRuns.failure_reasons.assertion -eq 1 -and $suiteRuns.failure_reasons['restore failed'] -eq 1 -and
        $suiteRuns.failing_steps.check -eq 1 -and -not $suiteRuns.failing_steps.Contains('later')) 'suite reasons retain failures without counting skipped steps'
    $before=Save 'before.json' @{sequence='example';status='PASS';sequence_sha256='same';parameters=@{};environment=@{version='a'};baseline=@{slot=1};steps=@(@{id='a';status='PASS';duration_ms=10;assertions=@(@{passed=$true})},@{id='removed';status='PASS'})}
    $after=Save 'after.json' @{sequence='example';status='FAIL';sequence_sha256='same';parameters=@{};environment=@{version='b'};baseline=@{slot=2};steps=@(@{id='a';status='FAIL';duration_ms=30;assertions=@(@{passed=$false})},@{id='new';status='ERROR'})}
    $out=Join-Path $root 'diff.json'
    & $compare -BeforePath $before -AfterPath $after -ReportPath $out | Out-Null
    $code=$LASTEXITCODE
    $diff=Read-DevBridgeArtifact $out
    Check ($code -eq 1 -and $diff.regression_count -eq 1 -and $diff.added_steps.Count -eq 1 -and
        $diff.removed_steps.Count -eq 1 -and $diff.assertion_changes.Count -eq 1 -and
        $diff.timing_changes.Count -eq 1 -and -not $diff.comparable) 'regression, structural and context changes'
    $infra=Save 'infra.json' @{sequence='example';status='ERROR';sequence_sha256='same';parameters=@{};environment=@{version='a'};baseline=@{slot=1};steps=@(@{id='a';status='TIMEOUT'},@{id='removed';status='PASS'})}
    & $compare -BeforePath $before -AfterPath $infra -ReportPath (Join-Path $root 'infra-diff.json') | Out-Null
    $diff=Read-DevBridgeArtifact (Join-Path $root 'infra-diff.json')
    Check ($LASTEXITCODE -eq 2 -and $diff.regression_count -eq 0 -and $diff.infrastructure_changes.Count -gt 0) 'infrastructure is separate'
    $duplicate=Save 'duplicate.json' @{sequence='example';status='PASS';steps=@(@{id='a';status='PASS'},@{id='a';status='PASS'})}
    $rejected=$false
    try { & $compare -BeforePath $before -AfterPath $duplicate | Out-Null } catch { $rejected=$true }
    Check $rejected 'duplicate step IDs rejected'
    $s1=Save 'suite1.json' @{suite='suite';results=@(@{id='example';iteration=1;status='PASS';report='before.json';baseline_before=@{slot=1;fingerprint_sha256='abc'}})}
    $s2=Save 'suite2.json' @{suite='suite';results=@(@{id='example';iteration=1;status='FAIL';report='after.json';baseline_before=@{slot=1;fingerprint_sha256='abc'}})}
    & $compare -BeforePath $s1 -AfterPath $s2 | Out-Null
    Check ($LASTEXITCODE -eq 1) 'suite child reports compared'
    $mock=Join-Path $root 'mock.ps1'
    @'
param($Command,$PayloadJson,$SaveJsonPath,$TimeoutSeconds,$GameRoot,$ExchangeDirectory,$CancelFile)
$r=@{ok=$true;command=$Command}
if ($Command -eq 'game_state') {
    $r.game_running=$true; $r.world_ready=$true; $r.player_ready=$true; $r.world_name='WORLD'
    if (Test-Path (Join-Path $PSScriptRoot 'world-change')) { $r.world_name='OTHER' }
}
if ($Command -eq 'player_state') {
    $r.vob_id='w1-v1'; $r.progression=@{guild=1}
    if (Test-Path (Join-Path $PSScriptRoot 'player-change')) { $r.progression.guild=2 }
}
if ($Command -eq 'inventory_list') { $r.available=$true; $r.total=0; $r.items=@() }
if ($Command -eq 'test_setup') { exit 7 }
[IO.File]::WriteAllText($SaveJsonPath,(ConvertTo-Json $r -Compress))
'@ | Set-Content -LiteralPath $mock -Encoding utf8
    $sequence=Save 'sequence.json' @{sequence_version=2;name='checkpoint';max_duration_seconds=120;requires_mutations=$false;steps=@(
        @{id='first';command='ping';timeout_seconds=5},@{id='second';command='ping';timeout_seconds=5})}
    $checkpoint=Join-Path $root 'checkpoint.json'
    & $runner -SequencePath $sequence -ClientScript $mock -CheckpointPath $checkpoint -StopAfterStep first | Out-Null
    Check ($LASTEXITCODE -ne 0 -and (Test-Path $checkpoint)) 'controlled stop records checkpoint'
    $resumeReport=Join-Path $root 'resume-report.json'
    $resumeOutput = & $runner -SequencePath $sequence -ClientScript $mock -CheckpointPath $checkpoint -Resume -ResultPath $resumeReport 2>&1
    $resumeCode = $LASTEXITCODE
    if ($resumeCode -ne 0) { $resumeOutput | Out-Host; if (Test-Path $resumeReport) { Get-Content $resumeReport -Raw | Out-Host } }
    Check ($resumeCode -eq 0) 'verified read-only checkpoint resumes'
    & $runner -SequencePath $sequence -ClientScript $mock -CheckpointPath (Join-Path $root 'changed.json') -StopAfterStep first | Out-Null
    [IO.File]::WriteAllText((Join-Path $root 'player-change'),'1')
    $rejected=$false
    try { & $runner -SequencePath $sequence -ClientScript $mock -CheckpointPath (Join-Path $root 'changed.json') -Resume | Out-Null } catch { $rejected=$true }
    Check ($rejected -or $LASTEXITCODE -ne 0) 'changed player prevents resumption'
    Remove-Item -LiteralPath (Join-Path $root 'player-change')
    [IO.File]::WriteAllText((Join-Path $root 'world-change'),'1')
    $rejected=$false
    try { & $runner -SequencePath $sequence -ClientScript $mock -CheckpointPath (Join-Path $root 'changed.json') -Resume | Out-Null } catch { $rejected=$true }
    Check ($rejected -or $LASTEXITCODE -ne 0) 'changed world prevents resumption'
    Remove-Item -LiteralPath (Join-Path $root 'world-change')
    [IO.File]::AppendAllText((Join-Path $root 'changed.json'),'garbage')
    $rejected=$false
    try { & $runner -SequencePath $sequence -ClientScript $mock -CheckpointPath (Join-Path $root 'changed.json') -Resume | Out-Null } catch { $rejected=$true }
    Check ($rejected -or $LASTEXITCODE -ne 0) 'corrupt checkpoint rejected'
    $mutating=Save 'mutating.json' @{sequence_version=2;name='mutation';max_duration_seconds=120;requires_mutations=$true;steps=@(
        @{id='change';command='test_setup';timeout_seconds=5;payload=@{action='set_attribute'}})}
    $ambiguous=Join-Path $root 'ambiguous.json'
    & $runner -SequencePath $mutating -ClientScript $mock -CheckpointPath $ambiguous -AllowMutations | Out-Null
    $rejected=$false
    try { & $runner -SequencePath $mutating -ClientScript $mock -CheckpointPath $ambiguous -AllowMutations -Resume | Out-Null } catch { $rejected=$true }
    Check ($rejected -or $LASTEXITCODE -ne 0) 'ambiguous mutation cannot be resumed'
} finally {
    $resolved=[IO.Path]::GetFullPath($root)
    if ((Split-Path -Parent $resolved) -eq [IO.Path]::GetTempPath().TrimEnd([IO.Path]::DirectorySeparatorChar) -and
        (Split-Path -Leaf $resolved) -match '^DevBridge-advanced-tests-[a-f0-9]{32}$') {
        Remove-Item -LiteralPath $resolved -Recurse -Force
    }
}
