[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$suiteScript=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../client/powershell/Invoke-DevBridgeTestSuite.ps1'))
$root=Join-Path ([IO.Path]::GetTempPath()) ('DevBridge-slots-test-' + [Guid]::NewGuid().ToString('N'))
$game=Join-Path $root 'game'
$exchange=Join-Path $game 'ZenGinDevBridge'
[void][IO.Directory]::CreateDirectory($exchange)
$pwsh=(Get-Command pwsh).Source
function Write-JsonFile($Path,$Value) {
    [IO.File]::WriteAllText($Path,(ConvertTo-Json -InputObject $Value -Depth 20 -Compress),[Text.UTF8Encoding]::new($false))
}
function Run-Suite($Path,$Out,[string[]]$Extra) {
    $start=[Diagnostics.ProcessStartInfo]::new($pwsh)
    $start.UseShellExecute=$false; $start.RedirectStandardOutput=$true; $start.RedirectStandardError=$true
    foreach($arg in (@('-NoProfile','-File',$suiteScript,'-SuitePath',$Path,'-ResultDirectory',$Out)+$Extra)) {
        [void]$start.ArgumentList.Add([string]$arg)
    }
    $p=[Diagnostics.Process]::new(); $p.StartInfo=$start
    try {
        [void]$p.Start(); $stdout=$p.StandardOutput.ReadToEndAsync(); $stderr=$p.StandardError.ReadToEndAsync()
        if(-not $p.WaitForExit(240000)){throw 'Suite test exceeded its deadline.'}
        return @{code=$p.ExitCode;out=$stdout.GetAwaiter().GetResult();err=$stderr.GetAwaiter().GetResult()}
    } finally { $p.Dispose() }
}
$job=$null;$passed=$false
try {
    foreach($slot in @(1,2)) {
        Write-JsonFile (Join-Path $root "slot$slot.json") @{
            sequence_version=2;name="slot $slot";initial_save_slot=$slot;max_duration_seconds=60;requires_mutations=$true
            steps=@(@{id='mutate';phase='action';command='test_setup';timeout_seconds=5;payload=@{action='set_attribute';attribute='strength';value=99}})
        }
    }
    $spec=@{suite_version=1;name='slots';max_duration_seconds=240;tests=@(
        @{id='a1';sequence='slot1.json'},@{id='b1';sequence='slot2.json'},
        @{id='a2';sequence='slot1.json'},@{id='b2';sequence='slot2.json'})}
    $suite=Join-Path $root 'suite.json'; Write-JsonFile $suite $spec
    $checks='{"1":[{"command":"player_state","path":"progression.attributes.strength","equals":10}],"2":[{"command":"player_state","path":"progression.attributes.strength","equals":35}]}'
    $r=Run-Suite $suite (Join-Path $root 'validate') @('-ValidateOnly','-BaselineChecksBySlotJson',$checks)
    if($r.code -ne 0){throw "Valid multi-slot suite rejected: $($r.err)"}
    $r=Run-Suite $suite (Join-Path $root 'conflict') @('-ValidateOnly','-BaselineSlot','1')
    if($r.code -eq 0 -or $r.err -notmatch 'conflict'){throw 'Global slot conflict accepted.'}
    $r=Run-Suite $suite (Join-Path $root 'bad-check') @('-ValidateOnly','-BaselineChecksBySlotJson','{"2":[{"command":"save_load","path":"ok","equals":true}]}')
    if($r.code -eq 0){throw 'Mutating baseline check accepted.'}
    $r=Run-Suite $suite (Join-Path $root 'duplicate-check') @('-ValidateOnly','-BaselineChecksBySlotJson','{"2":[],"2":[]}')
    if($r.code -eq 0 -or $r.err -notmatch 'Duplicate artifact property'){throw 'Duplicate slot checks accepted.'}
    $duplicateSuite=Join-Path $root 'duplicate-suite.json'
    [IO.File]::WriteAllText($duplicateSuite,'{"suite_version":1,"suite_version":1,"name":"duplicate","max_duration_seconds":60,"tests":[]}')
    $r=Run-Suite $duplicateSuite (Join-Path $root 'duplicate-suite') @('-ValidateOnly')
    if($r.code -eq 0 -or $r.err -notmatch 'Duplicate artifact property'){throw 'Duplicate suite properties accepted.'}
    $job=Start-Job -ArgumentList $root,$exchange -ScriptBlock {
        param($root,$exchange)
        $ErrorActionPreference='Stop'
        $slot=1;$generation=1;$strength=10;$last=$null;$slot2Loads=0;$world='WORLD'
        $requestPath=Join-Path $exchange 'request.json'
        $responsePath=Join-Path $exchange 'response.json'
        while(-not (Test-Path (Join-Path $root 'stop'))) {
            if(-not (Test-Path -LiteralPath $requestPath)){Start-Sleep -Milliseconds 20;continue}
            try {
                $q=[IO.File]::ReadAllText($requestPath)|ConvertFrom-Json
                Add-Content -LiteralPath (Join-Path $root 'calls.txt') -Value $q.command
                $a=@{id=$q.id;command=$q.command;ok=$true;protocol_version=1;plugin_version='mock'}
                switch($q.command) {
                    ping {}
                    player_state {
                        $a.vob_id="w$generation-v1"
                        $a.progression=@{guild=@{guild=0};attributes=@{strength=$strength}}
                    }
                    inventory_list {
                        $a.available=$true;$a.total=1
                        $a.items=@(@{instance=if($slot -eq 1){'ITEM_A'}else{'ITEM_B'};amount=1})
                    }
                    menu_state {$a.active=$true;$a.menu_id='MENU_LOAD'}
                    game_state {$a.game_running=$true;$a.world_ready=$true;$a.player_ready=$true;$a.active_menu=$false;$a.world_name=$world}
                    save_load {
                        $slot=[int]$q.slot;$generation++;$strength=if($slot -eq 1){10}else{35}
                        $world='WORLD'
                        if($slot -eq 2 -and (Test-Path (Join-Path $root 'wrong-world'))) {
                            $slot2Loads++
                            if($slot2Loads -gt 1) {$world='OTHER'}
                        }
                        if($slot -eq 2 -and (Test-Path (Join-Path $root 'bad-slot2'))){$strength=36}
                        $last=@{operation_id=$q.operation_id;slot=$slot;status='completed';result_confirmed=$true;engine_load_returned=$true}
                        Add-Content -LiteralPath (Join-Path $root 'loads.txt') -Value $slot
                    }
                    save_status {$a.last_operation=$last}
                    test_setup {$strength=99;Add-Content -LiteralPath (Join-Path $root 'mutations.txt') -Value $slot}
                    default {$a.ok=$false}
                }
                $tmp=Join-Path $exchange 'mock-response.tmp'
                [IO.File]::WriteAllText($tmp,(ConvertTo-Json $a -Depth 15 -Compress),[Text.UTF8Encoding]::new($false))
                Remove-Item -LiteralPath $requestPath -Force
                [IO.File]::Move($tmp,$responsePath,$true)
            } catch [System.IO.IOException] { Start-Sleep -Milliseconds 30; continue }
            catch { Add-Content -LiteralPath (Join-Path $root 'mock-error.txt') -Value $_.Exception.ToString(); throw }
        }
    }
    $common=@('-GameRoot',$game,'-AllowMutations','-ConfirmBaselineRestore','-BaselineChecksBySlotJson',$checks)
    $out=Join-Path $root 'good'
    $r=Run-Suite $suite $out $common
    if($r.code -ne 0){throw "Multi-slot execution failed: $($r.err) $($r.out); mock=$($job.State) $(Receive-Job $job -Keep -ErrorAction SilentlyContinue)"}
    $summary=Get-Content (Join-Path $out 'suite.json') -Raw|ConvertFrom-Json
    if($summary.counts.PASS -ne 4 -or @($summary.results|Where-Object {$_.baseline_before.status -ne 'confirmed' -or $_.baseline_after.status -ne 'confirmed'}).Count) {throw 'Restore confirmation missing.'}
    if ($summary.aggregate.per_test.a1.attempts -ne 1 -or $summary.aggregate.per_test.b2.passed -ne 1 -or
        $summary.baseline_checks.by_slot.'2'[0].equals -ne 35) { throw 'Per-test aggregation or baseline checks missing.' }
    $loads=@(Get-Content (Join-Path $root 'loads.txt'))
    if(($loads -join ',') -ne '1,1,2,2,1,1,2,2'){throw "Unexpected load order: $loads"}
    [IO.File]::WriteAllText((Join-Path $root 'bad-slot2'),'1')
    $r=Run-Suite $suite (Join-Path $root 'bad') $common
    $summary=Get-Content (Join-Path $root 'bad/suite.json') -Raw|ConvertFrom-Json
    if($r.code -eq 0 -or -not $summary.stopped -or $summary.results[1].status -ne 'ERROR' -or $summary.results[2].status -ne 'NOT RUN') {throw 'Invalid slot state did not stop the suite.'}
    if(@(Get-Content (Join-Path $root 'mutations.txt')).Count -ne 5){throw 'A mutation ran after the failed baseline.'}
    Remove-Item -LiteralPath (Join-Path $root 'bad-slot2')
    [IO.File]::WriteAllText((Join-Path $root 'wrong-world'),'1')
    $r=Run-Suite $suite (Join-Path $root 'wrong-world-out') $common
    $summary=Get-Content (Join-Path $root 'wrong-world-out/suite.json') -Raw|ConvertFrom-Json
    if($r.code -eq 0 -or -not $summary.stopped -or $summary.results[1].status -ne 'ERROR' -or
        $summary.results[1].reason -notmatch 'world differs' -or $summary.results[2].status -ne 'NOT RUN') {
        throw 'A restored slot in the wrong world did not stop the suite.'
    }
    if(@(Get-Content (Join-Path $root 'mutations.txt')).Count -ne 7){throw 'A mutation ran after the wrong world was detected.'}
    Remove-Item -LiteralPath (Join-Path $root 'wrong-world')
    Write-JsonFile (Join-Path $root 'legacy.json') @{
        sequence_version=2;name='legacy';max_duration_seconds=60;requires_mutations=$true
        steps=@(@{id='mutate';phase='action';command='test_setup';timeout_seconds=5;payload=@{action='set_attribute';attribute='strength';value=99}})
    }
    $legacy=Join-Path $root 'legacy-suite.json'
    Write-JsonFile $legacy @{suite_version=1;name='legacy';max_duration_seconds=120;tests=@(@{id='legacy';sequence='legacy.json'})}
    $commonChecks='[{"command":"player_state","path":"progression.attributes.strength","equals":10}]'
    $r=Run-Suite $legacy (Join-Path $root 'legacy-out') @('-GameRoot',$game,'-AllowMutations','-ConfirmBaselineRestore','-BaselineSlot','1','-BaselineChecksJson',$commonChecks)
    if($r.code -ne 0){throw "Legacy single-slot suite failed: $($r.err) $($r.out)"}
    $legacyResult=Get-Content (Join-Path $root 'legacy-out/suite.json') -Raw|ConvertFrom-Json
    if($legacyResult.counts.PASS -ne 1 -or $legacyResult.results[0].baseline_after.status -ne 'confirmed'){throw 'Legacy restoration failed.'}
    'PASS: independent slot fingerprints, A/B/A/B restores, validation and fail-closed behavior.'
    $passed=$true
} finally {
    if($job) {
        [IO.File]::WriteAllText((Join-Path $root 'stop'),'stop')
        Wait-Job $job -Timeout 15|Out-Null
        if($job.State -eq 'Running'){Stop-Job $job}
        Receive-Job $job -ErrorAction SilentlyContinue|Out-Null
        Remove-Job $job -Force
    }
    $temp=[IO.Path]::GetFullPath([IO.Path]::GetTempPath()).TrimEnd([IO.Path]::DirectorySeparatorChar)
    if(-not $passed) { Write-Warning "Test evidence retained at $root" }
    elseif((Split-Path -Parent $root) -eq $temp -and (Split-Path -Leaf $root) -match '^DevBridge-slots-test-[a-f0-9]{32}$') {
        Remove-Item -LiteralPath $root -Recurse -Force
    } else { throw 'Unexpected test directory.' }
}
