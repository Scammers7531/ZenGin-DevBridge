[CmdletBinding()]
param(
    [string]$Runner = (Join-Path $PSScriptRoot '..\client\powershell\Invoke-DevBridgeTestSequence.ps1'),
    [string]$FixtureDirectory = (Join-Path $PSScriptRoot 'sequences')
)

$ErrorActionPreference = 'Stop'
$repoRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
& (Join-Path $repoRoot 'scripts\Assert-DevBridgeDiskSpace.ps1') `
    -Path @($repoRoot, [IO.Path]::GetTempPath()) -Operation 'test'
$Runner = [IO.Path]::GetFullPath($Runner)
$FixtureDirectory = [IO.Path]::GetFullPath($FixtureDirectory)
$PowerShellPath = (Get-Command pwsh -ErrorAction Stop).Source
$tempRoot = Join-Path ([IO.Path]::GetTempPath()) ("ZenGinDevBridge-sequence-validation-" + [Guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($tempRoot)

function Invoke-Validation([string]$Path) {
    $start = [Diagnostics.ProcessStartInfo]::new($PowerShellPath)
    $start.UseShellExecute = $false; $start.RedirectStandardOutput = $true; $start.RedirectStandardError = $true
    foreach ($argument in @('-NoProfile','-File',$Runner,'-SequencePath',$Path,'-ValidateOnly')) { [void]$start.ArgumentList.Add($argument) }
    $process = [Diagnostics.Process]::new(); $process.StartInfo = $start
    try {
        [void]$process.Start(); $stdout = $process.StandardOutput.ReadToEndAsync(); $stderr = $process.StandardError.ReadToEndAsync()
        if (-not $process.WaitForExit(15000)) { $process.Kill($true); throw 'Sequence validation exceeded 15 seconds.' }
        return [pscustomobject]@{ ExitCode=$process.ExitCode; Stdout=$stdout.GetAwaiter().GetResult(); Stderr=$stderr.GetAwaiter().GetResult() }
    } finally { $process.Dispose() }
}

function Invoke-Runner([string]$SequencePath, [string]$ClientPath, [string]$ReportPath, [switch]$Allow, [string]$CancelFile = '') {
    $start = [Diagnostics.ProcessStartInfo]::new($PowerShellPath)
    $start.UseShellExecute = $false; $start.RedirectStandardOutput = $true; $start.RedirectStandardError = $true
    foreach ($argument in @('-NoProfile','-File',$Runner,'-SequencePath',$SequencePath,'-ClientScript',$ClientPath,'-ResultPath',$ReportPath)) { [void]$start.ArgumentList.Add($argument) }
    if ($Allow) { [void]$start.ArgumentList.Add('-AllowMutations') }
    if ($CancelFile) { [void]$start.ArgumentList.Add('-CancelFile'); [void]$start.ArgumentList.Add($CancelFile) }
    $process = [Diagnostics.Process]::new(); $process.StartInfo = $start
    try {
        [void]$process.Start(); $stdout = $process.StandardOutput.ReadToEndAsync(); $stderr = $process.StandardError.ReadToEndAsync()
        if (-not $process.WaitForExit(30000)) { $process.Kill($true); throw 'Sequence execution test exceeded 30 seconds.' }
        return [pscustomobject]@{ ExitCode=$process.ExitCode; Stdout=$stdout.GetAwaiter().GetResult(); Stderr=$stderr.GetAwaiter().GetResult() }
    } finally { $process.Dispose() }
}

try {
    $fixtures = @(Get-ChildItem -LiteralPath $FixtureDirectory -Filter '*.json' -File)
    if ($fixtures.Count -lt 3) { throw 'Expected three checked-in sequence examples.' }
    foreach ($fixture in $fixtures) {
        $definition = Get-Content -LiteralPath $fixture.FullName -Raw -Encoding UTF8 | ConvertFrom-Json
        if ($definition.PSObject.Properties['suite_version']) {
            & $PowerShellPath -NoProfile -File (Join-Path $repoRoot 'client/powershell/Invoke-DevBridgeTestSuite.ps1') -SuitePath $fixture.FullName -ResultDirectory (Join-Path $tempRoot 'unused') -BaselineSlot 1 -ValidateOnly | Out-Null
            if ($LASTEXITCODE -ne 0) { throw "Suite fixture '$($fixture.Name)' did not validate." }
            continue
        }
        $result = Invoke-Validation $fixture.FullName
        if ($result.ExitCode -ne 0) { throw "Fixture '$($fixture.Name)' did not validate: $($result.Stderr)" }
        $summary = $result.Stdout | ConvertFrom-Json
        if (-not $summary.valid -or $summary.steps -lt 1) { throw "Fixture '$($fixture.Name)' returned invalid validation output." }
    }

    $invalidPath = Join-Path $tempRoot 'invalid.json'
    [IO.File]::WriteAllText($invalidPath,'{"sequence_version":1,"name":"bad","max_duration_seconds":10,"requires_mutations":false,"steps":[{"id":"bad","command":"ping","timeout_seconds":1,"script":"Write-Host unsafe"}]}',[Text.UTF8Encoding]::new($false))
    $invalid = Invoke-Validation $invalidPath
    if ($invalid.ExitCode -eq 0) { throw 'Unknown executable/script fields were accepted.' }

    $duplicatePath = Join-Path $tempRoot 'duplicate.json'
    [IO.File]::WriteAllText($duplicatePath,'{"sequence_version":1,"name":"duplicate","max_duration_seconds":10,"requires_mutations":false,"steps":[{"id":"same","command":"ping","timeout_seconds":1},{"id":"same","command":"ping","timeout_seconds":1}]}',[Text.UTF8Encoding]::new($false))
    $duplicate = Invoke-Validation $duplicatePath
    if ($duplicate.ExitCode -eq 0) { throw 'Duplicate step identifiers were accepted.' }

    $unsafeWaitPath = Join-Path $tempRoot 'unsafe-wait.json'
    $unsafeWaitSource = @'
{"sequence_version":1,"name":"unsafe wait","max_duration_seconds":10,"requires_mutations":false,"steps":[{"id":"ping","command":"ping","timeout_seconds":2,"wait_for":{"command":"player_move","timeout_seconds":1,"assertions":[{"path":"ok","equals":true}]}}]}
'@
    [IO.File]::WriteAllText($unsafeWaitPath,$unsafeWaitSource,[Text.UTF8Encoding]::new($false))
    $unsafeWait = Invoke-Validation $unsafeWaitPath
    if ($unsafeWait.ExitCode -eq 0 -or $unsafeWait.Stderr -notmatch 'read-only') { throw 'A mutating polling command was accepted in wait_for.' }

    $tradeWaitPath = Join-Path $tempRoot 'trade-read-wait.json'
    $tradeWaitSource = @'
{"sequence_version":1,"name":"trade read wait","max_duration_seconds":10,"requires_mutations":false,"steps":[{"id":"state","command":"trade_state","timeout_seconds":2,"wait_for":{"command":"trade_items","timeout_seconds":2,"payload":{"side":"npc","limit":10},"assertions":[{"path":"ok","equals":true}]}}]}
'@
    [IO.File]::WriteAllText($tradeWaitPath,$tradeWaitSource,[Text.UTF8Encoding]::new($false))
    $tradeWait = Invoke-Validation $tradeWaitPath
    if ($tradeWait.ExitCode -ne 0) { throw "Read-only trade_items polling was rejected: $($tradeWait.Stderr)" }

    $tradeMutationPath = Join-Path $tempRoot 'trade-mutation.json'
    $tradeMutationSource = @'
{"sequence_version":1,"name":"trade mutation gate","max_duration_seconds":10,"requires_mutations":true,"steps":[{"id":"transfer","command":"trade_transfer","timeout_seconds":5,"payload":{"side":"npc","row_index":0,"amount":1}}]}
'@
    [IO.File]::WriteAllText($tradeMutationPath,$tradeMutationSource,[Text.UTF8Encoding]::new($false))
    $tradeMutationValidation = Invoke-Validation $tradeMutationPath
    if ($tradeMutationValidation.ExitCode -ne 0) { throw "Trade mutation command was not recognized: $($tradeMutationValidation.Stderr)" }

    $waitTimeoutPath = Join-Path $tempRoot 'wait-timeout.json'
    $waitTimeoutSource = @'
{"sequence_version":1,"name":"wait timeout","max_duration_seconds":5,"requires_mutations":false,"steps":[{"id":"ping","command":"ping","timeout_seconds":2,"wait_for":{"command":"player_state","timeout_seconds":1,"interval_ms":100,"assertions":[{"path":"life.dead","equals":true}]}}]}
'@
    [IO.File]::WriteAllText($waitTimeoutPath,$waitTimeoutSource,[Text.UTF8Encoding]::new($false))
    $waitTimeoutValidation = Invoke-Validation $waitTimeoutPath
    if ($waitTimeoutValidation.ExitCode -ne 0) { throw 'A bounded wait timeout did not pass schema validation.' }

    $retryLimitPath = Join-Path $tempRoot 'retry-limit.json'
    $retryLimitSource = @'
{"sequence_version":1,"name":"retry limit","max_duration_seconds":10,"requires_mutations":false,"steps":[{"id":"ping","command":"ping","timeout_seconds":2,"retry_on_transport_error":3}]}
'@
    [IO.File]::WriteAllText($retryLimitPath,$retryLimitSource,[Text.UTF8Encoding]::new($false))
    $retryLimitValidation = Invoke-Validation $retryLimitPath
    if ($retryLimitValidation.ExitCode -eq 0 -or $retryLimitValidation.Stderr -notmatch 'between 0 and 2') { throw 'Retry limits above two were accepted.' }

    $mutatingRetryPath = Join-Path $tempRoot 'mutating-retry.json'
    $mutatingRetrySource = @'
{"sequence_version":1,"name":"mutating retry","max_duration_seconds":10,"requires_mutations":true,"steps":[{"id":"drop","command":"item_drop","timeout_seconds":2,"retry_on_transport_error":1,"payload":{"instance_id":6760}}]}
'@
    [IO.File]::WriteAllText($mutatingRetryPath,$mutatingRetrySource,[Text.UTF8Encoding]::new($false))
    $mutatingRetryValidation = Invoke-Validation $mutatingRetryPath
    if ($mutatingRetryValidation.ExitCode -eq 0 -or $mutatingRetryValidation.Stderr -notmatch 'cannot be retried automatically') { throw 'A non-idempotent mutation was accepted for automatic retry.' }

    $failedAssertionPath = Join-Path $tempRoot 'failed-assertion.json'
    $failedAssertionSource = @'
{"sequence_version":1,"name":"expected assertion failure","max_duration_seconds":10,"requires_mutations":false,"steps":[{"id":"ping","command":"ping","timeout_seconds":2,"assertions":[{"path":"ok","equals":false}]}]}
'@
    [IO.File]::WriteAllText($failedAssertionPath,$failedAssertionSource,[Text.UTF8Encoding]::new($false))
    $failedAssertionValidation = Invoke-Validation $failedAssertionPath
    if ($failedAssertionValidation.ExitCode -ne 0) { throw 'Deliberately failing sequence did not validate before execution.' }

    $mockClient = Join-Path $tempRoot 'mock-client.ps1'
    $mockSource = @'
param([string]$Command,[string]$PayloadJson,[string]$SaveJsonPath,[int]$TimeoutSeconds,[string]$ExchangeDirectory,[string]$GameRoot,[string]$CancelFile)
$response = @{ ok=$true; command=$Command }
if ($CancelFile -and (Test-Path -LiteralPath (Join-Path $PSScriptRoot 'exercise-cancel.flag'))) {
  [IO.File]::WriteAllText((Join-Path $PSScriptRoot 'cancel-client-started.flag'),'started',[Text.UTF8Encoding]::new($false))
  $cancelDeadline=[DateTime]::UtcNow.AddSeconds(15)
  while (-not (Test-Path -LiteralPath $CancelFile -PathType Leaf) -and [DateTime]::UtcNow -lt $cancelDeadline) { Start-Sleep -Milliseconds 25 }
  if (Test-Path -LiteralPath $CancelFile -PathType Leaf) {
    if (Test-Path -LiteralPath (Join-Path $PSScriptRoot 'cancel-without-response.flag') -PathType Leaf) {
      [Console]::Error.WriteLine('mock request cancelled without an API response')
      exit 9
    }
    $response.ok=$false; $response.error_code='cancelled'; $response.error='request cancelled by sequence signal'
    $json=ConvertTo-Json -InputObject $response -Compress -Depth 10
    [IO.File]::WriteAllText($SaveJsonPath,$json,[Text.UTF8Encoding]::new($false))
    Write-Output $json
    exit 2
  }
}
if ($PayloadJson) { [IO.File]::WriteAllText((Join-Path $PSScriptRoot ("payload-"+$Command+".json")),$PayloadJson,[Text.UTF8Encoding]::new($false)) }
$statePath=Join-Path $PSScriptRoot 'equipment-state.json'
$state=[ordered]@{desired_equipped=$false;observed_equipped=$false;desired_drawn=$false;observed_drawn=$false;poll_count=0}
if (Test-Path -LiteralPath $statePath) { $state=Get-Content -LiteralPath $statePath -Raw | ConvertFrom-Json -AsHashtable }
switch ($Command) {
  'ping' {
    $retryFlag=Join-Path $PSScriptRoot 'fail-first-two-pings.flag'
    if (Test-Path -LiteralPath $retryFlag) {
      $retryStatePath=Join-Path $PSScriptRoot 'retry-count.txt'
      $retryCount=0
      if (Test-Path -LiteralPath $retryStatePath) { $retryCount=[int](Get-Content -LiteralPath $retryStatePath -Raw) }
      $retryCount++
      [IO.File]::WriteAllText($retryStatePath,[string]$retryCount,[Text.UTF8Encoding]::new($false))
      if ($retryCount -le 2) { [Console]::Error.WriteLine('simulated transport failure'); exit 7 }
    }
  }
  'dialogue_state' { $response.available=$true; $response.active=$false }
  'vob_search' { $response.results=@(@{vob_id='mock-vob-1';class='oCMobInter'}) }
  'vob_interact' { $response.status='submitted' }
  'save_inspect' { $response.available=$true; $response.found=$false; $response.slot=9 }
  'save_create' { $response.status='completed'; $response.slot=9 }
  'inventory_list' { $response.total=1; $response.items=@(@{instance_id=6760;instance='ITMW_1H_VLK_DAGGER';amount=1}) }
  'inventory_equip' { $response.status='submitted'; $response.engine_accepted=$true; $state.desired_equipped=$true; $state.poll_count=0 }
  'inventory_unequip' { $response.status='completed'; $response.result_confirmed=$true; $state.desired_equipped=$false; $state.poll_count=0 }
  'weapon_draw' { $response.status='submitted'; $response.message_submitted=$true; $response.input_released=$true; $state.desired_drawn=$true; $state.poll_count=0 }
  'weapon_sheath' { $response.status='submitted'; $response.message_submitted=$true; $response.input_released=$true; $state.desired_drawn=$false; $state.poll_count=0 }
  'combat_state' {
    $state.poll_count++
    if ($state.poll_count -ge 2) {
      $state.observed_equipped=$state.desired_equipped
      $state.observed_drawn=$state.desired_drawn
    }
    $equipped=$null
    $rightHand=$null
    if ($state.observed_equipped) { $equipped=@{instance='ITMW_1H_VLK_DAGGER';amount=1} }
    if ($state.observed_drawn) { $rightHand=@{instance='ITMW_1H_VLK_DAGGER';amount=1} }
    $response.player=@{equipped_weapon=$equipped;hands=@{right=$rightHand};weapon_drawn_estimate=[bool]$state.observed_drawn;weapon_mode_raw=$(if($state.observed_drawn){3}else{0})}
  }
  'combat_engage' { $response.status='running'; $response.combat_id='mock-combat-1' }
  'combat_status' { $response.ok=$false; $response.status='timed_out'; $response.reason='timed_out'; $response.input_released=$true; $response.combat_id='mock-combat-1' }
}
$stateJson=ConvertTo-Json -InputObject $state -Compress -Depth 10
[IO.File]::WriteAllText($statePath,$stateJson,[Text.UTF8Encoding]::new($false))
$json=ConvertTo-Json -InputObject $response -Compress -Depth 10
[IO.File]::WriteAllText($SaveJsonPath,$json,[Text.UTF8Encoding]::new($false))
Write-Output $json
'@
    [IO.File]::WriteAllText($mockClient,$mockSource,[Text.UTF8Encoding]::new($false))

    $tradeMutationBlocked = Invoke-Runner $tradeMutationPath $mockClient (Join-Path $tempRoot 'trade-blocked.json')
    if ($tradeMutationBlocked.ExitCode -eq 0 -or $tradeMutationBlocked.Stderr -notmatch 'AllowMutations') { throw 'Trade transfer did not require the explicit AllowMutations switch.' }

    $dialogueReport = Join-Path $tempRoot 'dialogue-result.json'
    $dialogueRun = Invoke-Runner (Join-Path $FixtureDirectory 'dialogue-inspection.json') $mockClient $dialogueReport
    if ($dialogueRun.ExitCode -ne 0) { throw "Read-only sequence execution failed: $($dialogueRun.Stderr)" }
    $dialogueResult = Get-Content -LiteralPath $dialogueReport -Raw -Encoding UTF8 | ConvertFrom-Json
    if ($dialogueResult.status -ne 'UNAVAILABLE' -or $dialogueResult.steps[1].status -ne 'SKIPPED') { throw 'Conditional dialogue inspection did not report the absent dialogue as skipped/unavailable.' }

    $failedAssertionReport = Join-Path $tempRoot 'failed-assertion-result.json'
    $failedAssertionRun = Invoke-Runner $failedAssertionPath $mockClient $failedAssertionReport
    if ($failedAssertionRun.ExitCode -eq 0) { throw 'A deliberately false assertion incorrectly passed.' }
    $failedAssertionResult = Get-Content -LiteralPath $failedAssertionReport -Raw -Encoding UTF8 | ConvertFrom-Json
    if ($failedAssertionResult.status -ne 'FAIL' -or $failedAssertionResult.steps[0].status -ne 'FAIL') { throw 'A failed assertion was not reported as FAIL.' }

    $mutationFixture = Join-Path $FixtureDirectory 'world-interaction-and-save.json'
    $blocked = Invoke-Runner $mutationFixture $mockClient (Join-Path $tempRoot 'blocked.json')
    if ($blocked.ExitCode -eq 0 -or $blocked.Stderr -notmatch 'AllowMutations') { throw 'Mutating sequence did not require the explicit AllowMutations switch.' }

    $mutationReport = Join-Path $tempRoot 'world-result.json'
    $mutationRun = Invoke-Runner $mutationFixture $mockClient $mutationReport -Allow
    if ($mutationRun.ExitCode -ne 0) { throw "Mock world sequence failed: $($mutationRun.Stderr)" }
    $mutationResult = Get-Content -LiteralPath $mutationReport -Raw -Encoding UTF8 | ConvertFrom-Json
    if ($mutationResult.status -ne 'PASS' -or @($mutationResult.steps | Where-Object status -ne 'PASS').Count -ne 0) { throw 'Mock world sequence did not pass all guarded steps.' }
    $resolvedPayload = Get-Content -LiteralPath (Join-Path $tempRoot 'payload-vob_interact.json') -Raw -Encoding UTF8 | ConvertFrom-Json
    if ($resolvedPayload.vob_id -ne 'mock-vob-1') { throw 'Runner did not resolve a prior response reference in a later request.' }

    $equipmentFixture = Join-Path $FixtureDirectory 'equipment-change.pl.json'
    $equipmentReport = Join-Path $tempRoot 'equipment-result.json'
    $equipmentRun = Invoke-Runner $equipmentFixture $mockClient $equipmentReport -Allow
    if ($equipmentRun.ExitCode -ne 0) { throw "Wait-for sequence failed: $($equipmentRun.Stderr)" }
    $equipmentResult = Get-Content -LiteralPath $equipmentReport -Raw -Encoding UTF8 | ConvertFrom-Json
    if ($equipmentResult.status -ne 'PASS' -or @($equipmentResult.steps | Where-Object status -ne 'PASS').Count -ne 0) {
        throw 'Equipment sequence did not pass its state-observation assertions.'
    }
    $equipStep = @($equipmentResult.steps | Where-Object id -eq 'equip_dagger')[0]
    $drawStep = @($equipmentResult.steps | Where-Object id -eq 'draw_dagger')[0]
    if ($equipStep.wait_for.status -ne 'PASS' -or $equipStep.wait_for.polls -lt 2 -or
        $drawStep.wait_for.status -ne 'PASS' -or $drawStep.wait_for.polls -lt 2 -or
        $drawStep.response.wait_response.player.weapon_drawn_estimate -ne $true) {
        throw 'Runner did not poll, capture, or report a later engine-state observation.'
    }

    $cancelSequencePath = Join-Path $tempRoot 'cancel-sequence.json'
    $cancelSequenceSource = @'
{"sequence_version":1,"name":"cancel between bounded steps","max_duration_seconds":30,"requires_mutations":false,"steps":[{"id":"active_ping","command":"ping","timeout_seconds":10,"assertions":[{"path":"ok","equals":true}]},{"id":"must_not_run","command":"game_state","timeout_seconds":5}]}
'@
    [IO.File]::WriteAllText($cancelSequencePath,$cancelSequenceSource,[Text.UTF8Encoding]::new($false))
    $cancelFile = Join-Path $tempRoot 'cancel-sequence.flag'
    [IO.File]::WriteAllText((Join-Path $tempRoot 'exercise-cancel.flag'),'enabled',[Text.UTF8Encoding]::new($false))
    $cancelReport = Join-Path $tempRoot 'cancel-sequence-result.json'
    $cancelStart = [Diagnostics.ProcessStartInfo]::new($PowerShellPath)
    $cancelStart.UseShellExecute=$false; $cancelStart.RedirectStandardOutput=$true; $cancelStart.RedirectStandardError=$true
    foreach ($argument in @('-NoProfile','-File',$Runner,'-SequencePath',$cancelSequencePath,'-ClientScript',$mockClient,'-ResultPath',$cancelReport,'-CancelFile',$cancelFile)) { [void]$cancelStart.ArgumentList.Add($argument) }
    $cancelProcess=[Diagnostics.Process]::new(); $cancelProcess.StartInfo=$cancelStart
    try {
        [void]$cancelProcess.Start()
        $cancelStdout=$cancelProcess.StandardOutput.ReadToEndAsync(); $cancelStderr=$cancelProcess.StandardError.ReadToEndAsync()
        $cancelStartDeadline=[DateTime]::UtcNow.AddSeconds(10)
        $mockStarted=Join-Path $tempRoot 'cancel-client-started.flag'
        while (-not (Test-Path -LiteralPath $mockStarted -PathType Leaf) -and [DateTime]::UtcNow -lt $cancelStartDeadline -and -not $cancelProcess.HasExited) { Start-Sleep -Milliseconds 25 }
        if (-not (Test-Path -LiteralPath $mockStarted -PathType Leaf)) { throw 'Sequence runner did not start its bounded client request for the cancellation test.' }
        [IO.File]::WriteAllText($cancelFile,'cancel',[Text.UTF8Encoding]::new($false))
        if (-not $cancelProcess.WaitForExit(15000)) { $cancelProcess.Kill($true); throw 'Sequence cancellation test exceeded 15 seconds.' }
        $cancelOutText=$cancelStdout.GetAwaiter().GetResult(); $cancelErrorText=$cancelStderr.GetAwaiter().GetResult()
        if ($cancelProcess.ExitCode -eq 0) { throw 'A cancelled sequence incorrectly exited successfully.' }
        if (-not (Test-Path -LiteralPath $cancelReport -PathType Leaf)) { throw "Cancelled sequence did not write its final report: $cancelErrorText $cancelOutText" }
        $cancelResult=Get-Content -LiteralPath $cancelReport -Raw -Encoding UTF8 | ConvertFrom-Json
        if ($cancelResult.status -ne 'CANCELLED' -or $cancelResult.steps[0].status -ne 'CANCELLED' -or $cancelResult.steps[1].status -ne 'SKIPPED') {
            throw 'Sequence cancellation did not preserve the active-step outcome and skip remaining steps.'
        }
    } finally { $cancelProcess.Dispose() }

    $noResponseMode = Join-Path $tempRoot 'cancel-without-response.flag'
    [IO.File]::WriteAllText($noResponseMode,'enabled',[Text.UTF8Encoding]::new($false))
    Remove-Item -LiteralPath (Join-Path $tempRoot 'cancel-client-started.flag') -Force
    $cancelNoResponseFile = Join-Path $tempRoot 'cancel-sequence-no-response.flag'
    $cancelNoResponseReport = Join-Path $tempRoot 'cancel-sequence-no-response-result.json'
    $cancelNoResponseStart = [Diagnostics.ProcessStartInfo]::new($PowerShellPath)
    $cancelNoResponseStart.UseShellExecute=$false; $cancelNoResponseStart.RedirectStandardOutput=$true; $cancelNoResponseStart.RedirectStandardError=$true
    foreach ($argument in @('-NoProfile','-File',$Runner,'-SequencePath',$cancelSequencePath,'-ClientScript',$mockClient,'-ResultPath',$cancelNoResponseReport,'-CancelFile',$cancelNoResponseFile)) { [void]$cancelNoResponseStart.ArgumentList.Add($argument) }
    $cancelNoResponseProcess=[Diagnostics.Process]::new(); $cancelNoResponseProcess.StartInfo=$cancelNoResponseStart
    try {
        [void]$cancelNoResponseProcess.Start()
        $noResponseStdout=$cancelNoResponseProcess.StandardOutput.ReadToEndAsync(); $noResponseStderr=$cancelNoResponseProcess.StandardError.ReadToEndAsync()
        $noResponseStartDeadline=[DateTime]::UtcNow.AddSeconds(10)
        while (-not (Test-Path -LiteralPath (Join-Path $tempRoot 'cancel-client-started.flag') -PathType Leaf) -and [DateTime]::UtcNow -lt $noResponseStartDeadline -and -not $cancelNoResponseProcess.HasExited) { Start-Sleep -Milliseconds 25 }
        if (-not (Test-Path -LiteralPath (Join-Path $tempRoot 'cancel-client-started.flag') -PathType Leaf)) { throw 'Sequence runner did not start its no-response cancellation request.' }
        [IO.File]::WriteAllText($cancelNoResponseFile,'cancel',[Text.UTF8Encoding]::new($false))
        if (-not $cancelNoResponseProcess.WaitForExit(15000)) { $cancelNoResponseProcess.Kill($true); throw 'No-response sequence cancellation test exceeded 15 seconds.' }
        $noResponseOutText=$noResponseStdout.GetAwaiter().GetResult(); $noResponseErrorText=$noResponseStderr.GetAwaiter().GetResult()
        if ($cancelNoResponseProcess.ExitCode -eq 0 -or -not (Test-Path -LiteralPath $cancelNoResponseReport -PathType Leaf)) { throw "No-response cancellation did not write a terminal report: $noResponseErrorText $noResponseOutText" }
        $noResponseResult=Get-Content -LiteralPath $cancelNoResponseReport -Raw -Encoding UTF8 | ConvertFrom-Json
        if ($noResponseResult.status -ne 'CANCELLED' -or $noResponseResult.steps[0].status -ne 'CANCELLED' -or $noResponseResult.steps[1].status -ne 'SKIPPED') {
            throw 'Sequence runner did not report CANCELLED and skip remaining steps when the API gave no response.'
        }
    } finally {
        $cancelNoResponseProcess.Dispose()
        Remove-Item -LiteralPath $noResponseMode -Force -ErrorAction SilentlyContinue
        Remove-Item -LiteralPath (Join-Path $tempRoot 'exercise-cancel.flag') -Force -ErrorAction SilentlyContinue
    }

    $waitTimeoutReport = Join-Path $tempRoot 'wait-timeout-result.json'
    $waitTimeoutRun = Invoke-Runner $waitTimeoutPath $mockClient $waitTimeoutReport
    if ($waitTimeoutRun.ExitCode -eq 0) { throw 'A wait condition that never became true incorrectly passed.' }
    $waitTimeoutResult = Get-Content -LiteralPath $waitTimeoutReport -Raw -Encoding UTF8 | ConvertFrom-Json
    if ($waitTimeoutResult.status -ne 'TIMEOUT' -or $waitTimeoutResult.steps[0].wait_for.status -ne 'TIMEOUT') {
        throw 'An unmet wait condition was not reported as TIMEOUT.'
    }

    $terminalWaitPath = Join-Path $tempRoot 'terminal-combat-wait.json'
    $terminalWaitSource = @'
{"sequence_version":1,"name":"expected combat timeout","max_duration_seconds":10,"requires_mutations":true,"steps":[{"id":"engage","command":"combat_engage","timeout_seconds":2,"assertions":[{"path":"status","equals":"running"}],"wait_for":{"command":"combat_status","timeout_seconds":2,"interval_ms":100,"payload":{"combat_id":{"$ref":"engage.combat_id"}},"assertions":[{"path":"status","equals":"timed_out"},{"path":"reason","equals":"timed_out"},{"path":"input_released","equals":true}]}}]}
'@
    [IO.File]::WriteAllText($terminalWaitPath,$terminalWaitSource,[Text.UTF8Encoding]::new($false))
    $terminalWaitReport = Join-Path $tempRoot 'terminal-combat-wait-result.json'
    $terminalWaitRun = Invoke-Runner $terminalWaitPath $mockClient $terminalWaitReport -Allow
    if ($terminalWaitRun.ExitCode -ne 0) { throw "Expected combat terminal result did not pass wait_for: $($terminalWaitRun.Stderr)" }
    $terminalWaitResult = Get-Content -LiteralPath $terminalWaitReport -Raw -Encoding UTF8 | ConvertFrom-Json
    if ($terminalWaitResult.status -ne 'PASS' -or $terminalWaitResult.steps[0].wait_for.status -ne 'PASS' -or
        $terminalWaitResult.steps[0].response.wait_response.status -ne 'timed_out' -or
        $terminalWaitResult.steps[0].response.wait_response.input_released -ne $true) {
        throw 'Expected timed_out combat_status response was not asserted and captured.'
    }

    $unexpectedTerminalPath = Join-Path $tempRoot 'unexpected-combat-terminal.json'
    $unexpectedTerminalSource = $terminalWaitSource.Replace('"timed_out"','"completed"')
    [IO.File]::WriteAllText($unexpectedTerminalPath,$unexpectedTerminalSource,[Text.UTF8Encoding]::new($false))
    $unexpectedTerminalReport = Join-Path $tempRoot 'unexpected-combat-terminal-result.json'
    $unexpectedTerminalRun = Invoke-Runner $unexpectedTerminalPath $mockClient $unexpectedTerminalReport -Allow
    if ($unexpectedTerminalRun.ExitCode -eq 0) { throw 'An unexpected terminal combat status incorrectly passed wait_for.' }
    $unexpectedTerminalResult = Get-Content -LiteralPath $unexpectedTerminalReport -Raw -Encoding UTF8 | ConvertFrom-Json
    if ($unexpectedTerminalResult.steps[0].wait_for.status -ne 'FAIL' -or $unexpectedTerminalResult.steps[0].wait_for.reason -notmatch 'ended with status') {
        throw 'An unexpected terminal combat status was not reported as FAIL.'
    }

    $retrySequencePath = Join-Path $tempRoot 'bounded-retry.json'
    $retrySequenceSource = @'
{"sequence_version":1,"name":"bounded read retry","max_duration_seconds":20,"requires_mutations":false,"steps":[{"id":"ping","command":"ping","timeout_seconds":2,"retry_on_transport_error":2,"assertions":[{"path":"ok","equals":true}]}]}
'@
    [IO.File]::WriteAllText($retrySequencePath,$retrySequenceSource,[Text.UTF8Encoding]::new($false))
    [IO.File]::WriteAllText((Join-Path $tempRoot 'fail-first-two-pings.flag'),'enabled',[Text.UTF8Encoding]::new($false))
    $retryReport = Join-Path $tempRoot 'bounded-retry-result.json'
    $retryRun = Invoke-Runner $retrySequencePath $mockClient $retryReport
    if ($retryRun.ExitCode -ne 0) { throw "Bounded read-only retry failed: $($retryRun.Stderr)" }
    $retryResult = Get-Content -LiteralPath $retryReport -Raw -Encoding UTF8 | ConvertFrom-Json
    $retryCount = [int](Get-Content -LiteralPath (Join-Path $tempRoot 'retry-count.txt') -Raw)
    if ($retryResult.status -ne 'PASS' -or $retryResult.steps[0].attempt -ne 3 -or $retryCount -ne 3) { throw 'Runner did not stop after two retries or preserve the final attempt count.' }

    "PASS: all $($fixtures.Count) checked-in sequence examples pass schema validation"
    'PASS: arbitrary script properties are rejected'
    'PASS: duplicate step identifiers are rejected'
    'PASS: deliberately failing assertions are reported as FAIL'
    'PASS: conditional steps skip when their prerequisites are not met'
    'PASS: mutating sequences require explicit authorization'
    'PASS: response references resolve into later request payloads'
    'PASS: wait_for rejects mutating poll commands'
    'PASS: wait_for polls a read-only command, captures its response, and asserts the observed state'
    'PASS: wait_for reports TIMEOUT when its observation condition is not met'
    'PASS: wait_for asserts and captures expected non-ok terminal combat results'
    'PASS: wait_for fails immediately on an unexpected terminal combat result'
    'PASS: sequence cancellation is forwarded to the active bounded request and remaining steps are skipped'
    'PASS: sequence cancellation without an API response reports CANCELLED and skips remaining steps'
    'PASS: transport retries are bounded and the final attempt is reported'
    'PASS: mutating commands cannot be retried automatically'
    'PASS: retry counts above two are rejected'
} finally {
    $resolvedTemp = [IO.Path]::GetFullPath($tempRoot)
    $systemTemp = [IO.Path]::GetFullPath([IO.Path]::GetTempPath())
    if ($resolvedTemp.StartsWith($systemTemp,[StringComparison]::OrdinalIgnoreCase) -and
        (Split-Path -Parent $resolvedTemp) -eq $systemTemp.TrimEnd([IO.Path]::DirectorySeparatorChar)) {
        Remove-Item -LiteralPath $resolvedTemp -Recurse -Force
    } else { throw 'Refusing to remove validation data outside the system temp directory.' }
}
