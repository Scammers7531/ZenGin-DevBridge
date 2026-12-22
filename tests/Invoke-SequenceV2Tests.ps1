[CmdletBinding()]
param(
    [string]$Runner = (Join-Path $PSScriptRoot '..\client\powershell\Invoke-DevBridgeTestSequence.ps1')
)
# Tests for sequence_version 2 (parameters, repeat, richer run_if, cleanup, checkpoints, failure kinds).
# Uses a mock client; no game is needed.
$ErrorActionPreference = 'Stop'
$Runner = [IO.Path]::GetFullPath($Runner)
$PowerShellPath = (Get-Command pwsh -ErrorAction Stop).Source
$root = Join-Path ([IO.Path]::GetTempPath()) ("ZenGinDevBridge-sequence-v2-" + [Guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($root)
$failures = 0
function Check([bool]$Ok, [string]$Name) {
    if ($Ok) { Write-Host "PASS: $Name" } else { Write-Host "FAIL: $Name"; $script:failures++ }
}
function Write-Text([string]$Path, [string]$Text) { [IO.File]::WriteAllText($Path, $Text, [Text.UTF8Encoding]::new($false)) }
function Invoke-Runner([string[]]$Arguments) {
    $start = [Diagnostics.ProcessStartInfo]::new($PowerShellPath)
    $start.UseShellExecute = $false; $start.RedirectStandardOutput = $true; $start.RedirectStandardError = $true
    foreach ($argument in (@('-NoProfile','-File',$Runner) + $Arguments)) { [void]$start.ArgumentList.Add($argument) }
    $process = [Diagnostics.Process]::new(); $process.StartInfo = $start
    try {
        [void]$process.Start(); $stdout = $process.StandardOutput.ReadToEndAsync(); $stderr = $process.StandardError.ReadToEndAsync()
        if (-not $process.WaitForExit(60000)) { $process.Kill($true); throw 'Runner exceeded 60 seconds.' }
        return [pscustomobject]@{ Code=$process.ExitCode; Out=$stdout.GetAwaiter().GetResult(); Err=$stderr.GetAwaiter().GetResult() }
    } finally { $process.Dispose() }
}
$mock = Join-Path $root 'mock-client.ps1'
Write-Text $mock @'
param([string]$Command,[string]$PayloadJson,[string]$SaveJsonPath,[int]$TimeoutSeconds,[string]$ExchangeDirectory,[string]$GameRoot,[string]$CancelFile)
$dir = $PSScriptRoot
$countPath = Join-Path $dir ("calls-$Command.txt")
$count = 0; if (Test-Path -LiteralPath $countPath) { $count = [int](Get-Content -LiteralPath $countPath -Raw) }
$count++; [IO.File]::WriteAllText($countPath, [string]$count)
if ($PayloadJson) { [IO.File]::WriteAllText((Join-Path $dir "payload-$Command.json"), $PayloadJson) }
$response = @{ ok=$true; command=$Command; value=7 }
if ($Command -eq 'game_state') {
    $response.game_running=$true; $response.world_ready=$true; $response.player_ready=$true
    $response.world_name='TEST'
    if (Test-Path -LiteralPath (Join-Path $dir 'changed-world.flag')) { $response.world_name='OTHER' }
}
if ($Command -eq 'player_state') {
    $response.vob_id='w1-v1'; $response.progression=@{guild=1}
    if (Test-Path -LiteralPath (Join-Path $dir 'changed-player.flag')) { $response.progression.guild=2 }
}
if ($Command -eq 'inventory_list') { $response.available=$true; $response.total=0; $response.items=@() }
if ($Command -eq 'ping' -and (Test-Path -LiteralPath (Join-Path $dir 'fail-second-ping.flag')) -and $count -eq 2) { $response.ok=$false; $response.error_code='boom' }
if ($Command -eq 'ping' -and (Test-Path -LiteralPath (Join-Path $dir 'fail-all-pings.flag'))) { $response.ok=$false; $response.error_code='boom' }
if ($Command -eq 'ping' -and (Test-Path -LiteralPath (Join-Path $dir 'lose-ping.flag'))) { [Console]::Error.WriteLine('lost read response'); exit 7 }
if ($Command -eq 'test_setup' -and (Test-Path -LiteralPath (Join-Path $dir 'hang-test-setup.flag'))) { [Console]::Error.WriteLine('simulated lost response'); exit 7 }
if ($Command -eq 'player_move' -and (Test-Path -LiteralPath (Join-Path $dir 'wait-cancel.flag'))) {
    $until=[DateTime]::UtcNow.AddSeconds(12)
    while ($CancelFile -and -not (Test-Path -LiteralPath $CancelFile) -and [DateTime]::UtcNow -lt $until) { Start-Sleep -Milliseconds 50 }
    if ($CancelFile -and (Test-Path -LiteralPath $CancelFile)) { [IO.File]::WriteAllText((Join-Path $dir 'cancel-observed.txt'),'yes') }
    exit 7
}
$json = ConvertTo-Json -InputObject $response -Compress
[IO.File]::WriteAllText($SaveJsonPath, $json)
Write-Output $json
'@
function Reset-Mock { Get-ChildItem -LiteralPath $root -Filter '*.flag' | Remove-Item -Force; Get-ChildItem -LiteralPath $root -Filter 'calls-*.txt' | Remove-Item -Force; Get-ChildItem -LiteralPath $root -Filter 'payload-*.json' | Remove-Item -Force }
function Seq([string]$Name, [string]$Json) { $path = Join-Path $root "$Name.json"; Write-Text $path $Json; return $path }
function Run([string]$Path, [string[]]$Extra = @()) {
    $report = Join-Path $root ("report-" + [Guid]::NewGuid().ToString('N') + '.json')
    $result = Invoke-Runner (@('-SequencePath',$Path,'-ClientScript',$mock,'-ResultPath',$report) + $Extra)
    $parsed = $null; if (Test-Path -LiteralPath $report) { $parsed = Get-Content -LiteralPath $report -Raw | ConvertFrom-Json }
    return [pscustomobject]@{ Code=$result.Code; Err=$result.Err; Out=$result.Out; Report=$parsed }
}
function Validate([string]$Path, [string[]]$Extra = @()) { return Invoke-Runner (@('-SequencePath',$Path,'-ValidateOnly') + $Extra) }
try {
    # JSON property names must not shadow PowerShell dictionary members.
    Reset-Mock
    $keysPayload = Seq 'keys-payload' '{"sequence_version":2,"name":"keys payload","max_duration_seconds":30,"requires_mutations":true,"steps":[{"id":"move","phase":"action","command":"player_move","timeout_seconds":5,"payload":{"direction":"keys","keys":["GAME_ACTION","GAME_UP"],"expect_mana_decrease":true}}]}'
    $x = Run $keysPayload @('-AllowMutations')
    $sent = Get-Content -LiteralPath (Join-Path $root 'payload-player_move.json') -Raw | ConvertFrom-Json
    Check ($x.Code -eq 0 -and $sent.direction -ceq 'keys' -and @($sent.keys).Count -eq 2 -and
        $sent.keys[0] -ceq 'GAME_ACTION' -and $sent.keys[1] -ceq 'GAME_UP' -and $sent.expect_mana_decrease -eq $true) 'keys payload survives dictionary expansion'
    Reset-Mock
    $readWatch = Seq 'read-watch' '{"sequence_version":2,"name":"read watch","max_duration_seconds":30,"requires_mutations":false,"steps":[{"id":"read","phase":"verify","command":"monitor","timeout_seconds":5,"payload":{"action":"read"}}]}'
    $r = Invoke-Runner @('-SequencePath',$readWatch,'-ValidateOnly')
    Check ($r.Code -eq 0) 'monitor read is accepted in a read-only phase'
    $startWatch = Seq 'start-watch' '{"sequence_version":2,"name":"start watch","max_duration_seconds":30,"requires_mutations":false,"steps":[{"id":"start","phase":"verify","command":"monitor","timeout_seconds":5,"payload":{"action":"start","target_type":"audio"}}]}'
    $r = Invoke-Runner @('-SequencePath',$startWatch,'-ValidateOnly')
    Check ($r.Code -ne 0 -and $r.Err -match 'read-only') 'monitor start remains a mutation'
    Reset-Mock
    # ---- validation ----
    $v2 = Seq 'v2-valid' '{"sequence_version":2,"name":"v2","max_duration_seconds":30,"requires_mutations":false,"parameters":{"limit":5,"who":"goblin"},"repeat":{"count":3},"steps":[{"id":"p","command":"ping","timeout_seconds":5}]}'
    $r = Validate $v2
    $summary = $r.Out | ConvertFrom-Json
    Check ($r.Code -eq 0 -and $summary.sequence_version -eq 2 -and $summary.repeat -eq 3) 'v2 sequence validates and reports its repeat count'
    $bad = Seq 'v1-repeat' '{"sequence_version":1,"name":"v1","max_duration_seconds":30,"requires_mutations":false,"repeat":{"count":2},"steps":[{"id":"p","command":"ping","timeout_seconds":5}]}'
    $r = Validate $bad; Check ($r.Code -ne 0 -and $r.Err -match 'requires sequence_version 2') 'v1 rejects v2-only keys'
    $bad = Seq 'repeat-21' '{"sequence_version":2,"name":"v2","max_duration_seconds":30,"requires_mutations":false,"repeat":{"count":21},"steps":[{"id":"p","command":"ping","timeout_seconds":5}]}'
    $r = Validate $bad; Check ($r.Code -ne 0 -and $r.Err -match 'between 1 and 20') 'repeat count above 20 is rejected'
    $bad = Seq 'param-command' '{"sequence_version":2,"name":"v2","max_duration_seconds":30,"requires_mutations":false,"parameters":{"c":"ping"},"steps":[{"id":"p","command":"${c}","timeout_seconds":5}]}'
    $r = Validate $bad; Check ($r.Code -ne 0 -and $r.Err -match 'not allowed in step id or command') 'parameters cannot choose the command'
    $r = Invoke-Runner @('-SequencePath',$v2,'-ValidateOnly','-ParametersJson','{"nope":1}')
    Check ($r.Code -ne 0 -and $r.Err -match 'Unknown parameter override') 'unknown parameter overrides are rejected'
    $bad = Seq 'unknown-ref' '{"sequence_version":2,"name":"v2","max_duration_seconds":30,"requires_mutations":false,"steps":[{"id":"p","command":"ping","timeout_seconds":5,"payload":{"x":"${missing}"}}]}'
    $r = Validate $bad; Check ($r.Code -ne 0 -and $r.Err -match 'Unknown parameter reference') 'unknown parameter references are rejected'
    $deep = '{"all":[{"any":[{"all":[{"step":"a","path":"ok","equals":true}]}]}]}'
    $bad = Seq 'deep-run-if' ('{"sequence_version":2,"name":"v2","max_duration_seconds":30,"requires_mutations":false,"steps":[{"id":"a","command":"ping","timeout_seconds":5},{"id":"b","command":"ping","timeout_seconds":5,"run_if":' + $deep + '}]}')
    $r = Validate $bad; Check ($r.Code -ne 0 -and $r.Err -match 'nested too deeply') 'run_if nesting deeper than two levels is rejected'

    # ---- parameters substitution ----
    Reset-Mock
    $p = Seq 'params' '{"sequence_version":2,"name":"params","max_duration_seconds":30,"requires_mutations":false,"parameters":{"limit":5,"who":"goblin"},"steps":[{"id":"s","command":"npc_search","timeout_seconds":5,"payload":{"limit":"${limit}","name":"npc ${who}"}}]}'
    $r = Invoke-Runner @('-SequencePath',$p,'-ClientScript',$mock,'-ParametersJson','{"limit":9,"who":"orc"}')
    $payload = Get-Content -LiteralPath (Join-Path $root 'payload-npc_search.json') -Raw | ConvertFrom-Json
    Check ($r.Code -eq 0 -and $payload.limit -eq 9 -and $payload.limit -is [long] -and $payload.name -eq 'npc orc') 'parameters are substituted with their own types'
    Reset-Mock
    $r = Invoke-Runner @('-SequencePath',$p,'-ClientScript',$mock)
    $payload = Get-Content -LiteralPath (Join-Path $root 'payload-npc_search.json') -Raw | ConvertFrom-Json
    Check ($payload.limit -eq 5 -and $payload.name -eq 'npc goblin') 'parameter defaults apply without overrides'

    # ---- repeat and aggregation ----
    Reset-Mock
    $rep = Seq 'repeat3' '{"sequence_version":2,"name":"rep","max_duration_seconds":60,"requires_mutations":false,"repeat":{"count":3},"steps":[{"id":"a","command":"ping","timeout_seconds":5},{"id":"b","command":"game_state","timeout_seconds":5}]}'
    $x = Run $rep
    Check ($x.Code -eq 0 -and $x.Report.aggregate.completed -eq 3 -and $x.Report.aggregate.pass_rate -eq 1 -and $x.Report.iterations.Count -eq 3) 'repeat runs all iterations and aggregates a pass rate'
    Check (@($x.Report.aggregate.flaky_steps).Count -eq 0 -and $x.Report.steps.Count -eq 2) 'a stable sequence has no flaky steps and keeps a steps array'
    Reset-Mock; Write-Text (Join-Path $root 'fail-second-ping.flag') '1'
    $x = Run $rep
    Check ($x.Code -ne 0 -and $x.Report.status -eq 'FAIL' -and @($x.Report.aggregate.flaky_steps) -contains 'a' -and [Math]::Abs($x.Report.aggregate.pass_rate - 0.667) -lt 0.01) 'a step that fails in one iteration is reported as flaky'
    Check ($x.Report.failure_kinds.plugin -eq 1) 'plugin rejections are counted in failure_kinds'
    Reset-Mock; Write-Text (Join-Path $root 'fail-all-pings.flag') '1'
    $stop = Seq 'repeat-stop' '{"sequence_version":2,"name":"rep","max_duration_seconds":60,"requires_mutations":false,"repeat":{"count":5,"stop_on_failure":true},"steps":[{"id":"a","command":"ping","timeout_seconds":5}]}'
    $x = Run $stop
    Check ($x.Report.aggregate.completed -eq 1 -and $x.Report.aggregate.requested -eq 5) 'stop_on_failure ends the repetition early'

    # ---- richer run_if ----
    Reset-Mock
    $cond = Seq 'conditions' '{"sequence_version":2,"name":"cond","max_duration_seconds":30,"requires_mutations":false,"steps":[{"id":"a","command":"ping","timeout_seconds":5},{"id":"runs","command":"game_state","timeout_seconds":5,"run_if":{"all":[{"step":"a","path":"ok","equals":true},{"step":"a","path":"value","greater_than":3},{"step":"a","path":"command","contains":"pin"}]}},{"id":"skipped","command":"game_state","timeout_seconds":5,"run_if":{"any":[{"step":"a","path":"value","less_than":3},{"step":"a","path":"ok","not_equals":true}]}}]}'
    $x = Run $cond
    Check ($x.Report.status -eq 'UNAVAILABLE' -and $x.Report.steps[1].status -eq 'PASS' -and $x.Report.steps[2].status -eq 'SKIPPED') 'all/any with greater_than, less_than, contains, not_equals select steps correctly'
    $unknown = Seq 'unknown-condition' '{"sequence_version":2,"name":"unknown","max_duration_seconds":30,"requires_mutations":false,"steps":[{"id":"a","command":"ping","timeout_seconds":5},{"id":"b","command":"game_state","timeout_seconds":5,"run_if":{"step":"a","path":"missing","equals":true}}]}'
    $x=Run $unknown
    Check ($x.Report.status -eq 'UNAVAILABLE' -and $x.Report.steps[1].status -eq 'SKIPPED') 'missing condition evidence remains unavailable'

    # ---- cleanup runs after a failure ----
    Reset-Mock
    $clean = Seq 'cleanup' '{"sequence_version":2,"name":"cleanup","max_duration_seconds":30,"requires_mutations":false,"steps":[{"id":"a","command":"ping","timeout_seconds":5,"assertions":[{"path":"ok","equals":false}]},{"id":"never","command":"game_state","timeout_seconds":5}],"cleanup_steps":[{"id":"tidy","command":"game_state","timeout_seconds":5}]}'
    $x = Run $clean
    Check ($x.Report.status -eq 'FAIL' -and $x.Report.steps[1].status -eq 'SKIPPED' -and $x.Report.cleanup[0].status -eq 'PASS' -and $x.Report.steps[0].failure_kind -eq 'mechanic') 'cleanup steps run after a failed main step; assertion failures are mechanic'

    # ---- ambiguous mutating step ----
    Reset-Mock; Write-Text (Join-Path $root 'hang-test-setup.flag') '1'
    $amb = Seq 'ambiguous' '{"sequence_version":2,"name":"amb","max_duration_seconds":30,"requires_mutations":true,"steps":[{"id":"setup","command":"test_setup","timeout_seconds":5,"payload":{"action":"set_time","hour":8,"minute":0}},{"id":"after","command":"game_state","timeout_seconds":5}],"cleanup_steps":[{"id":"tidy","command":"game_state","timeout_seconds":5}]}'
    $x = Run $amb @('-AllowMutations')
    Check ($x.Code -ne 0 -and $x.Report.status -eq 'AMBIGUOUS' -and $x.Report.steps[0].status -eq 'AMBIGUOUS' -and $x.Report.steps[1].status -eq 'SKIPPED' -and $x.Report.cleanup[0].status -eq 'PASS') 'a mutating step without a response is AMBIGUOUS, stops the sequence, and still runs cleanup'
    Check ($x.Report.steps[0].failure_kind -eq 'transport') 'ambiguous steps are classified as transport'

    Reset-Mock; Write-Text (Join-Path $root 'lose-ping.flag') '1'
    $unsafeContinue=Seq 'unsafe-continue' '{"sequence_version":2,"name":"stop on transport loss","max_duration_seconds":30,"requires_mutations":true,"steps":[{"id":"read","command":"ping","timeout_seconds":5,"continue_on_failure":true},{"id":"mutate","command":"test_setup","timeout_seconds":5,"payload":{"action":"set_time","hour":8,"minute":0}}]}'
    $x=Run $unsafeContinue @('-AllowMutations')
    Check ($x.Report.status -eq 'ERROR' -and $x.Report.steps[1].status -eq 'SKIPPED' -and
        -not (Test-Path (Join-Path $root 'calls-test_setup.txt'))) 'transport loss stops later mutations even with continue_on_failure'

    Reset-Mock
    $uncertainWait = Seq 'uncertain-wait' '{"sequence_version":2,"name":"uncertain effect","max_duration_seconds":30,"requires_mutations":true,"steps":[{"id":"mutate","command":"test_setup","timeout_seconds":5,"payload":{"action":"set_time","hour":8,"minute":0},"continue_on_failure":true,"wait_for":{"command":"ping","timeout_seconds":1,"interval_ms":100,"assertions":[{"path":"value","equals":999}]}},{"id":"later","command":"test_setup","timeout_seconds":5,"payload":{"action":"set_time","hour":9,"minute":0}}]}'
    $x=Run $uncertainWait @('-AllowMutations')
    Check ($x.Report.status -eq 'AMBIGUOUS' -and $x.Report.steps[0].status -eq 'AMBIGUOUS' -and
        $x.Report.steps[1].status -eq 'SKIPPED' -and (Get-Content (Join-Path $root 'calls-test_setup.txt') -Raw).Trim() -eq '1') 'unconfirmed mutation effect prevents further mutations'

    $envelope = Seq 'envelope' '{"sequence_version":2,"name":"invalid envelope","max_duration_seconds":30,"requires_mutations":true,"steps":[{"id":"first","command":"test_setup","timeout_seconds":5,"payload":{"action":"set_time","hour":8,"minute":0}},{"id":"bad","command":"ping","timeout_seconds":5,"payload":{"expires_at_unix_ms":9999999999999}}]}'
    Reset-Mock
    $r=Invoke-Runner @('-SequencePath',$envelope,'-ClientScript',$mock,'-AllowMutations','-ValidateOnly')
    Check ($r.Code -ne 0 -and $r.Err -match 'request envelope' -and -not (Test-Path (Join-Path $root 'calls-test_setup.txt'))) 'reserved request fields are rejected before mutations'

    # ---- checkpoint and resume ----
    Reset-Mock; Write-Text (Join-Path $root 'fail-second-ping.flag') '1'
    $cp = Seq 'checkpoint' '{"sequence_version":2,"name":"cp","max_duration_seconds":30,"requires_mutations":false,"steps":[{"id":"s1","command":"game_state","timeout_seconds":5},{"id":"s2","command":"ping","timeout_seconds":5},{"id":"s3","command":"ping","timeout_seconds":5}]}'
    $ckpt = Join-Path $root 'cp.json'
    $x = Run $cp @('-CheckpointPath',$ckpt)
    Check ($x.Report.status -eq 'FAIL' -and (Test-Path -LiteralPath $ckpt)) 'a failed run leaves a checkpoint'
    Remove-Item -LiteralPath (Join-Path $root 'fail-second-ping.flag') -Force
    $x = Run $cp @('-CheckpointPath',$ckpt,'-Resume')
    Check ($x.Code -eq 0 -and $x.Report.steps[0].status -eq 'RESUMED' -and $x.Report.steps[1].status -eq 'RESUMED' -and $x.Report.steps[2].status -eq 'PASS' -and $x.Report.status -eq 'PASS') 'resume skips completed passing steps and reruns the failed one'
    $changed = Seq 'checkpoint-changed' '{"sequence_version":2,"name":"cp changed","max_duration_seconds":30,"requires_mutations":false,"steps":[{"id":"s1","command":"game_state","timeout_seconds":5},{"id":"s2","command":"ping","timeout_seconds":5},{"id":"s3","command":"ping","timeout_seconds":5}]}'
    $r = Invoke-Runner @('-SequencePath',$changed,'-ClientScript',$mock,'-CheckpointPath',$ckpt,'-Resume')
    if ($r.Err -notmatch 'SHA-256 mismatch') { Write-Host "Checkpoint refusal: $($r.Err)" }
    Check ($r.Code -ne 0 -and $r.Err -match 'SHA-256 mismatch') 'resume refuses a checkpoint from a different sequence file'
    Reset-Mock; Write-Text (Join-Path $root 'hang-test-setup.flag') '1'
    $ckpt2 = Join-Path $root 'cp2.json'
    $null = Run $amb @('-AllowMutations','-CheckpointPath',$ckpt2)
    Remove-Item -LiteralPath (Join-Path $root 'hang-test-setup.flag') -Force
    $r = Invoke-Runner @('-SequencePath',$amb,'-ClientScript',$mock,'-AllowMutations','-CheckpointPath',$ckpt2,'-Resume')
    if ($r.Err -notmatch 'cannot be resumed automatically') { Write-Host "Mutation refusal: $($r.Err)" }
    Check ($r.Code -ne 0 -and $r.Err -match 'cannot be resumed automatically') 'resume refuses after an ambiguous mutating step'
    $r = Invoke-Runner @('-SequencePath',$rep,'-ClientScript',$mock,'-CheckpointPath',$ckpt)
    Check ($r.Code -ne 0 -and $r.Err -match 'without repeat') 'checkpoints cannot be combined with repeat'

    Reset-Mock
    $cancelObserved=Join-Path $root 'cancel-observed.txt'
    if (Test-Path -LiteralPath $cancelObserved) { Remove-Item -LiteralPath $cancelObserved }
    Write-Text (Join-Path $root 'wait-cancel.flag') '1'
    $deadlineSeq=Seq 'deadline-cancel' '{"sequence_version":2,"name":"deadline","max_duration_seconds":4,"requires_mutations":true,"steps":[{"id":"move","command":"player_move","timeout_seconds":20}]}'
    $x=Run $deadlineSeq @('-AllowMutations')
    Check ((Test-Path -LiteralPath $cancelObserved) -and $x.Report.steps[0].status -eq 'AMBIGUOUS') 'deadline signals the active client before terminating and marks mutation ambiguous'

    # ---- summary ----
    Reset-Mock
    $summaryPath = Join-Path $root 'summary.md'
    $x = Run $cp @('-SummaryPath',$summaryPath)
    $text = Get-Content -LiteralPath $summaryPath -Raw
    Check ($text -match '\| s1 \| game_state \| PASS' -and $text -match 'Status: \*\*PASS\*\*') 'markdown summary lists steps and status'
} finally {
    $full = [IO.Path]::GetFullPath($root)
    if ($full.StartsWith([IO.Path]::GetFullPath([IO.Path]::GetTempPath()), [StringComparison]::OrdinalIgnoreCase) -and $full -match 'ZenGinDevBridge-sequence-v2-') {
        Remove-Item -LiteralPath $full -Recurse -Force
    }
}
if ($failures -gt 0) { Write-Host "$failures check(s) failed"; exit 1 }
Write-Host 'All sequence v2 checks passed'
exit 0
