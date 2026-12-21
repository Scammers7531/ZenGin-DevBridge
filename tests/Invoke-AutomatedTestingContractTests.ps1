$ErrorActionPreference = 'Stop'
$runner = Join-Path $PSScriptRoot '../client/powershell/Invoke-DevBridgeTestSequence.ps1'
$suite = Join-Path $PSScriptRoot '../client/powershell/Invoke-DevBridgeTestSuite.ps1'
$root = Join-Path ([IO.Path]::GetTempPath()) ('DevBridge-contract-' + [Guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($root)
$pwsh = (Get-Command pwsh).Source
function Write-Json([string]$Name, $Value) {
    $path = Join-Path $root $Name
    [IO.File]::WriteAllText($path,(ConvertTo-Json -InputObject $Value -Depth 30),[Text.UTF8Encoding]::new($false))
    return $path
}
function Check-Exit([string[]]$Arguments, [bool]$Success, [string]$Name) {
    & $pwsh -NoProfile @Arguments 2>$null | Out-Null
    if (($LASTEXITCODE -eq 0) -ne $Success) { throw "Unexpected exit status for $Name." }
    Write-Host "PASS: $Name"
}
try {
    $client = Join-Path $root 'client.ps1'
    [IO.File]::WriteAllText($client,@'
param([string]$Command,[string]$PayloadJson,[string]$SaveJsonPath,[int]$TimeoutSeconds)
$value = if ($Command -eq 'ping') { 1.25 } else { 2.5 }
$json = @{ok=$true;value=$value} | ConvertTo-Json -Compress
[IO.File]::WriteAllText($SaveJsonPath,$json)
Write-Output $json
'@)
    $base = @{sequence_version=2;name='contract';max_duration_seconds=30;requires_mutations=$false
        steps=@(@{id='a';command='ping';phase='precheck';timeout_seconds=5},
                @{id='b';command='game_state';phase='verify';timeout_seconds=5
                  assertions=@(@{path='value';approximately=@{value=2.49;tolerance=0.02}},@{path='value';changed_from='a.value'})})}
    $path = Write-Json 'valid.json' $base
    $result = Join-Path $root 'result.json'
    Check-Exit @('-File',$runner,'-SequencePath',$path,'-ClientScript',$client,'-ResultPath',$result) $true 'numeric and change assertions'
    $report = Get-Content -Raw $result | ConvertFrom-Json
    if ($report.status -ne 'PASS' -or $report.evidence.verification.Count -ne 1) { throw 'Evidence summary mismatch.' }
    Check-Exit @('-File',$runner,'-SequencePath',$path,'-ClientScript',$client,'-ResultPath',$result) $false 'existing reports cannot be overwritten'
    $base.steps[1].assertions=@(@{path='value';changed_from='future.value'})
    $badReference=Write-Json 'forward.json' $base
    Check-Exit @('-File',$runner,'-SequencePath',$badReference,'-ValidateOnly') $false 'forward references are rejected before execution'
    $base.steps[1].assertions=@(@{path='value';approximately=@{value='2.5';tolerance=0.1}})
    $badType=Write-Json 'numeric-string.json' $base
    Check-Exit @('-File',$runner,'-SequencePath',$badType,'-ValidateOnly') $false 'numeric strings cannot satisfy numeric assertions'
    $base.steps[1].assertions=@(@{path='value';approximately=@{value=2.49;tolerance=0.02}},@{path='value';changed_from='a.value'})
    $base.steps[1].command='player_move'
    $base.requires_mutations=$true
    $path = Write-Json 'unsafe.json' $base
    Check-Exit @('-File',$runner,'-SequencePath',$path,'-ValidateOnly') $false 'verification cannot mutate'
    $base.steps[1].phase='action'
    $base.steps[1].retry_on_transport_error=1
    $path = Write-Json 'retry.json' $base
    Check-Exit @('-File',$runner,'-SequencePath',$path,'-ValidateOnly') $false 'mutations cannot be retried'
    $base.steps[1].retry_on_transport_error=0
    $path = Write-Json 'mutating.json' $base
    Check-Exit @('-File',$runner,'-SequencePath',$path,'-ClientScript',$client) $false 'mutations require consent'
    Check-Exit @('-File',$runner,'-SequencePath',$path,'-ClientScript',$client,'-AllowMutations','-Resume','-CheckpointPath',(Join-Path $root 'checkpoint.json')) $false 'mutating resume is forbidden'
    $spec = @{suite_version=1;name='suite';max_duration_seconds=60;tests=@(@{id='a';sequence='valid.json';repeat=2})}
    $suitePath = Write-Json 'suite.json' $spec
    Check-Exit @('-File',$suite,'-SuitePath',$suitePath,'-ResultDirectory',(Join-Path $root 'out'),'-BaselineSlot','1','-ValidateOnly') $true 'suite validation'
    Check-Exit @('-File',$suite,'-SuitePath',$suitePath,'-ResultDirectory',(Join-Path $root 'out'),'-ValidateOnly','-BaselineChecksJson','[{"command":"save_load","path":"ok","equals":true}]') $false 'baseline checks cannot execute mutations'
    $spec.tests[0].sequence='../outside.json'
    $suitePath = Write-Json 'bad-suite.json' $spec
    Check-Exit @('-File',$suite,'-SuitePath',$suitePath,'-ResultDirectory',(Join-Path $root 'out'),'-ValidateOnly') $false 'suite rejects path traversal'
    $guardClient = Join-Path $root 'guard-client.ps1'
    [IO.File]::WriteAllText($guardClient,@'
param([string]$Command,[string]$PayloadJson,[string]$SaveJsonPath,[int]$TimeoutSeconds,[string]$GameRoot)
$answer = @{ok=$true}
if ($Command -eq 'player_state') { $answer.vob_id='w1-v1' }
if ($Command -eq 'game_state') {
    $countFile = Join-Path $PSScriptRoot 'guard-count'
    $count = if (Test-Path $countFile) { [int](Get-Content $countFile -Raw) } else { 0 }
    $count++
    [IO.File]::WriteAllText($countFile,[string]$count)
    $answer = @{ok=$true;game_running=$true;world_ready=$true;player_ready=$true;world_name=if ($count -eq 1) {'A'} else {'B'}}
}
$json = $answer | ConvertTo-Json -Compress
[IO.File]::WriteAllText($SaveJsonPath,$json)
Write-Output $json
'@)
    $guardSequence = @{sequence_version=2;name='guard';max_duration_seconds=40;requires_mutations=$true
        steps=@(@{id='change';command='test_setup';timeout_seconds=5;payload=@{action='set_attribute'}},
                @{id='later';command='ping';timeout_seconds=5})
        cleanup_steps=@(@{id='restore';command='test_setup';timeout_seconds=5;payload=@{action='restore'}})}
    $path=Write-Json 'guard.json' $guardSequence
    $result=Join-Path $root 'guard-result.json'
    Check-Exit @('-File',$runner,'-SequencePath',$path,'-ClientScript',$guardClient,'-GameRoot',$root,'-ResultPath',$result,'-AllowMutations') $false 'world change interrupts mutations'
    $report=Get-Content -Raw $result | ConvertFrom-Json
    if ($report.status -ne 'ERROR' -or $report.cleanup[0].status -ne 'SKIPPED') { throw 'World guard cleanup mismatch.' }
    Remove-Item -LiteralPath (Join-Path $root 'guard-count')
    $generationClient=Join-Path $root 'generation-client.ps1'
    $guardSource=Get-Content -LiteralPath $guardClient -Raw
    $guardSource=$guardSource.Replace("world_name=if (`$count -eq 1) {'A'} else {'B'}", "world_name='A'")
    $guardSource=$guardSource.Replace("`$answer.vob_id='w1-v1'", "`$n=[int](Get-Content (Join-Path `$PSScriptRoot 'guard-count') -Raw); `$answer.vob_id='w'+`$n+'-v1'")
    [IO.File]::WriteAllText($generationClient,$guardSource)
    $result=Join-Path $root 'generation-result.json'
    Check-Exit @('-File',$runner,'-SequencePath',$path,'-ClientScript',$generationClient,'-GameRoot',$root,'-ResultPath',$result,'-AllowMutations') $false 'same-name world reload interrupts mutations'
    $report=Get-Content -Raw $result | ConvertFrom-Json
    if ($report.status -ne 'ERROR' -or $report.cleanup[0].status -ne 'SKIPPED' -or
        $report.steps[-1].reason -notlike '*generation*') { throw 'World generation guard mismatch.' }
} finally {
    $full=[IO.Path]::GetFullPath($root)
    if ((Split-Path -Parent $full) -eq [IO.Path]::GetFullPath([IO.Path]::GetTempPath()).TrimEnd([IO.Path]::DirectorySeparatorChar) -and
        (Split-Path -Leaf $full) -match '^DevBridge-contract-[0-9a-f]{32}$') {
        Remove-Item -LiteralPath $full -Recurse -Force
    } else { throw 'Refusing to remove unexpected temporary path.' }
}
