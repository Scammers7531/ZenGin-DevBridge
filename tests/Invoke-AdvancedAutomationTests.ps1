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
    $duplicateJson=Join-Path $root 'duplicate-properties.json'
    [IO.File]::WriteAllText($duplicateJson,'{"nested":{"status":"FAIL","Status":"PASS"}}')
    $rejected=$false
    try { Read-DevBridgeArtifact $duplicateJson | Out-Null } catch { $rejected=$true }
    Check $rejected 'ambiguous JSON property names are rejected'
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
    $clean=Save 'clean.json' @{sequence='sample';status='PASS';sequence_sha256='same';parameters=@{};baseline=@{slot=1};
        environment=@{plugin_version='0.7.0';dll_sha256='old';protocol_version=1};steps=@(@{id='a';status='PASS'},@{id='b';status='PASS'})}
    foreach ($status in @('FAIL','ERROR','PARTIAL','SKIPPED','NOT RUN')) {
        $changed=Save ('status-'+$status.Replace(' ','-')+'.json') @{sequence='sample';status=$status;sequence_sha256='same';parameters=@{};baseline=@{slot=1};
            environment=@{plugin_version='0.7.0';dll_sha256='old';protocol_version=1};steps=@(@{id='a';status=$status},@{id='b';status='PASS'})}
        $report=Join-Path $root ('status-diff-'+$status.Replace(' ','-')+'.json')
        & $compare -BeforePath $clean -AfterPath $changed -ReportPath $report | Out-Null
        $code=$LASTEXITCODE; $delta=Read-DevBridgeArtifact $report
        if ($status -eq 'FAIL') {
            Check ($code -eq 1 -and $delta.regression_count -gt 0) 'PASS to FAIL is a regression'
            & $compare -BeforePath $changed -AfterPath $clean -ReportPath (Join-Path $root 'fix.json') | Out-Null
            $fix=Read-DevBridgeArtifact (Join-Path $root 'fix.json')
            Check ($LASTEXITCODE -eq 0 -and $fix.fixes.Count -gt 0) 'FAIL to PASS is a fix'
        } else {
            Check ($code -eq 2 -and $delta.infrastructure_changes.Count -gt 0 -and -not $delta.comparable) "PASS to $status is incomplete"
        }
    }
    $legacy=Save 'legacy-report.json' @{sequence='sample';status='PASS';steps=@(@{id='a';status='PASS'},@{id='b';status='PASS'})}
    & $compare -BeforePath $clean -AfterPath $legacy | Out-Null
    Check ($LASTEXITCODE -eq 2) 'legacy report without context is not comparable'
    $new=Save 'new.json' @{sequence='sample';status='PASS';sequence_sha256='same';parameters=@{};baseline=@{slot=1};
        environment=@{plugin_version='0.8.0';dll_sha256='new';protocol_version=1};steps=@(@{id='b';status='PASS'},@{id='a';status='PASS'})}
    & $compare -BeforePath $clean -AfterPath $new -ReportPath (Join-Path $root 'order-diff.json') | Out-Null
    $diff=Read-DevBridgeArtifact (Join-Path $root 'order-diff.json')
    Check ($LASTEXITCODE -eq 2 -and $diff.reordered_steps.Count -eq 1 -and $diff.environment_changes.Count -eq 1) 'step order and build changes are reported'
    $sameOrder=Get-Content $new -Raw|ConvertFrom-Json -AsHashtable
    $sameOrder.steps=@($sameOrder.steps[1],$sameOrder.steps[0])
    $buildOnly=Save 'build-only.json' $sameOrder
    & $compare -BeforePath $clean -AfterPath $buildOnly | Out-Null
    Check ($LASTEXITCODE -eq 0) 'build identity alone permits functional comparison'
    $failedRestore=Save 'restore-failed.json' @{suite='suite';results=@(@{id='example';iteration=1;status='ERROR';reason='restore failed';report='clean.json';baseline_before=@{slot=1;fingerprint_sha256='abc'}})}
    $goodRestore=Save 'restore-good.json' @{suite='suite';results=@(@{id='example';iteration=1;status='PASS';report='clean.json';baseline_before=@{slot=1;fingerprint_sha256='abc'}})}
    & $compare -BeforePath $goodRestore -AfterPath $failedRestore -ReportPath (Join-Path $root 'restore-diff.json') | Out-Null
    $diff=Read-DevBridgeArtifact (Join-Path $root 'restore-diff.json')
    Check ($LASTEXITCODE -eq 2 -and $diff.infrastructure_changes.Count -gt 0 -and -not $diff.comparable) 'restore failure cannot be hidden by a passing child'
    $partial=Save 'partial.json' @{sequence='sample';status='UNAVAILABLE';sequence_sha256='same';parameters=@{};
        environment=@{plugin_version='0.8.0'};steps=@(@{id='a';status='SKIPPED'})}
    & $compare -BeforePath $partial -AfterPath $partial | Out-Null
    Check ($LASTEXITCODE -eq 2) 'matching incomplete results are not comparable'
    $repeat=Save 'repeated.json' @{sequence='sample';status='PASS';sequence_sha256='same';parameters=@{};
        environment=@{plugin_version='0.7.0';dll_sha256='old';protocol_version=1};steps=@(@{id='a';status='PASS'},@{id='b';status='PASS'});
        iterations=@(@{iteration=1;status='PASS';steps=@(@{id='a';status='PASS'},@{id='b';status='PASS'})},
            @{iteration=2;status='PASS';steps=@(@{id='a';status='PASS'},@{id='b';status='PASS'})})}
    & $compare -BeforePath $clean -AfterPath $repeat -ReportPath (Join-Path $root 'repeat-diff.json') | Out-Null
    $diff=Read-DevBridgeArtifact (Join-Path $root 'repeat-diff.json')
    Check ($LASTEXITCODE -eq 2 -and $diff.repeat_changes.Count -eq 1 -and $diff.added_steps.Count -eq 2) 'individual repetitions are compared'
    $empty=Save 'empty-pass.json' @{sequence='sample';status='PASS';steps=@()}
    $rejected=$false
    try { & $compare -BeforePath $clean -AfterPath $empty | Out-Null } catch { $rejected=$true }
    Check $rejected 'passing reports without steps are rejected'
    $hidden=Save 'hidden-failure.json' @{sequence='sample';status='PASS';steps=@(@{id='a';status='ERROR'})}
    $rejected=$false
    try { & $compare -BeforePath $clean -AfterPath $hidden | Out-Null } catch { $rejected=$true }
    Check $rejected 'passing reports cannot hide unsuccessful steps'
    $badExport=Save 'bad-export.json' @{suite='suite';results=@(@{id='sample';iteration=1;status='PASS';report='clean.json';
        baseline_before=@{status='confirmed';slot=1;world_name='WORLD';fingerprint_sha256='a'};
        baseline_after=@{status='confirmed';slot=2;world_name='WORLD';fingerprint_sha256='b'}})}
    $rejected=$false
    try { & (Join-Path $clientRoot 'Export-DevBridgeReplay.ps1') -SuiteReportPath $badExport -SequencePath $clean -TestId sample -OutputDirectory (Join-Path $root 'bad-replay') | Out-Null } catch { $rejected=$true }
    Check ($rejected -and -not (Test-Path (Join-Path $root 'bad-replay'))) 'inconsistent baseline cannot be exported'
    $source=Save 'replay-source.json' @{sequence_version=2;name='sample';steps=@()}
    $sourceHash=(Get-FileHash $source -Algorithm SHA256).Hash
    $child=Save 'replay-result.json' @{sequence='sample';status='PASS';sequence_sha256=$sourceHash;parameters=@{};steps=@(@{id='read';status='PASS'})}
    $baseline=@{status='confirmed';slot=1;world_name='WORLD';fingerprint_sha256=('A'*64)}
    $suite=Save 'replay-suite.json' @{suite='sample';results=@(@{id='sample';iteration=1;status='PASS';report='replay-result.json';
        sequence_sha256=$sourceHash;baseline_before=$baseline;baseline_after=$baseline})}
    $bundle=Join-Path $root 'replay-bundle'
    & (Join-Path $clientRoot 'Export-DevBridgeReplay.ps1') -SuiteReportPath $suite -SequencePath $source -TestId sample -OutputDirectory $bundle | Out-Null
    $originalPath=Join-Path $bundle 'original-suite.json'
    $original=Get-Content $originalPath -Raw|ConvertFrom-Json -AsHashtable
    $original.results[0].baseline_before.slot=2
    [IO.File]::WriteAllText($originalPath,(ConvertTo-Json -InputObject $original -Depth 20))
    $rejected=$false
    try { & (Join-Path $clientRoot 'Invoke-DevBridgeReplay.ps1') -ReplayDirectory $bundle -GameRoot $root -AllowMutations -ConfirmBaselineRestore | Out-Null } catch { $rejected=$_.Exception.Message -match 'baseline evidence is inconsistent' }
    Check ($rejected -and -not (Test-Path (Join-Path $bundle 'run'))) 'altered replay evidence is rejected before execution'
    foreach($status in @('FAIL','ERROR','PARTIAL','SKIPPED','NOT RUN','TIMEOUT','CANCELLED','AMBIGUOUS')) {
        $changed=Save ('status-'+($status -replace ' ','-')+'.json') @{
            sequence='sample';status=$status;sequence_sha256='same';parameters=@{};baseline=@{slot=1}
            environment=@{plugin_version='0.8.0';dll_sha256='new';protocol_version=1}
            steps=@(@{id='a';status=$status;failure_kind=if($status -eq 'FAIL'){'mechanic'}else{'transport'}},@{id='b';status='PASS'})
        }
        $diffPath=Join-Path $root ('diff-'+($status -replace ' ','-')+'.json')
        & $compare -BeforePath $clean -AfterPath $changed -ReportPath $diffPath | Out-Null
        $code=$LASTEXITCODE; $diff=Read-DevBridgeArtifact $diffPath
        if($status -eq 'FAIL') { Check ($code -eq 1 -and $diff.regression_count -gt 0) 'functional failure classified' }
        else { Check ($code -eq 2 -and $diff.infrastructure_changes.Count -gt 0 -and $diff.regression_count -eq 0) "incomplete $status classified" }
    }
    $failure=Save 'functional-fail.json' @{sequence='sample';status='FAIL';sequence_sha256='same';parameters=@{};baseline=@{slot=1}
        environment=@{plugin_version='0.7.0';dll_sha256='old';protocol_version=1}
        steps=@(@{id='a';status='FAIL';failure_kind='mechanic'},@{id='b';status='PASS'})}
    & $compare -BeforePath $failure -AfterPath $clean -ReportPath (Join-Path $root 'fixed-diff.json') | Out-Null
    Check ($LASTEXITCODE -eq 0 -and (Read-DevBridgeArtifact (Join-Path $root 'fixed-diff.json')).fixes.Count -gt 0) 'functional recovery classified'
    $transport=Save 'transport-fail.json' @{sequence='sample';status='FAIL';sequence_sha256='same';parameters=@{};baseline=@{slot=1}
        environment=@{plugin_version='0.7.0';dll_sha256='old';protocol_version=1}
        steps=@(@{id='a';status='FAIL';failure_kind='transport'},@{id='b';status='PASS'})}
    & $compare -BeforePath $clean -AfterPath $transport -ReportPath (Join-Path $root 'transport-diff.json') | Out-Null
    Check ($LASTEXITCODE -eq 2 -and (Read-DevBridgeArtifact (Join-Path $root 'transport-diff.json')).regression_count -eq 0) 'transport failure is not a mechanic regression'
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
