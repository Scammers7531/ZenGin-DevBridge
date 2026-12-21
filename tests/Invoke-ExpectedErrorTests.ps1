[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$parent=Join-Path $root 'build'
[void][IO.Directory]::CreateDirectory($parent)
$temp=Join-Path $parent ('expected-error-tests-'+[Guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($temp)
$runner=Join-Path $root 'client/powershell/Invoke-DevBridgeTestSequence.ps1'
$pwsh=(Get-Command pwsh).Source
try {
    $client=Join-Path $temp 'client.ps1'
    [IO.File]::WriteAllText($client,@'
param($Command,$PayloadJson,$SaveJsonPath,$TimeoutSeconds)
$mode=($PayloadJson|ConvertFrom-Json).mode
if($mode -eq 'transport'){exit 3}
$answer=if($mode -eq 'success'){@{ok=$true;command=$Command}}else{@{ok=$false;command=$Command;error_code='capability_disabled'}}
$json=ConvertTo-Json -InputObject $answer -Compress
[IO.File]::WriteAllText($SaveJsonPath,$json)
Write-Output $json
'@)
    foreach($case in @(
        @{mode='denied';code='capability_disabled';status='PASS'},
        @{mode='denied';code='other_error';status='FAIL'},
        @{mode='success';code='capability_disabled';status='FAIL'},
        @{mode='transport';code='capability_disabled';status='ERROR'},
        @{mode='denied';code=42;status='INVALID'}
    )){
        $id=[Guid]::NewGuid().ToString('N')
        $sequence=Join-Path $temp ($id+'.json')
        $result=Join-Path $temp ($id+'.result.json')
        $spec=@{sequence_version=2;name='Expected error';max_duration_seconds=20;requires_mutations=$false
            steps=@(@{id='probe';phase='verify';command='ping';timeout_seconds=5;payload=@{mode=$case.mode};expect_error_code=$case.code})}
        [IO.File]::WriteAllText($sequence,(ConvertTo-Json -InputObject $spec -Depth 10))
        & $pwsh -NoProfile -File $runner -SequencePath $sequence -ClientScript $client -ResultPath $result 2>$null | Out-Null
        $exit=$LASTEXITCODE
        if($case.status -eq 'INVALID'){
            if($exit -eq 0 -or (Test-Path -LiteralPath $result)){throw 'Invalid error code was accepted.'}
        }else{
            $report=Get-Content -LiteralPath $result -Raw|ConvertFrom-Json
            if($report.status -ne $case.status -or (($exit -eq 0) -ne ($case.status -eq 'PASS'))){throw "Unexpected result for $($case.mode)/$($case.code)."}
        }
    }
    Write-Output 'PASS: expected error, mismatch, unexpected success, transport failure and invalid code.'
} finally {
    $full=[IO.Path]::GetFullPath($temp)
    if((Split-Path -Parent $full) -ne $parent -or (Split-Path -Leaf $full) -notmatch '^expected-error-tests-[0-9a-f]{32}$'){throw 'Unexpected temporary path.'}
    Remove-Item -LiteralPath $full -Recurse -Force
}
