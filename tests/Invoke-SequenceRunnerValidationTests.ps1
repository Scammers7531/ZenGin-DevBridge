[CmdletBinding()]
param(
    [string]$Runner = (Join-Path $PSScriptRoot '..\client\powershell\Invoke-DevBridgeTestSequence.ps1'),
    [string]$FixtureDirectory = (Join-Path $PSScriptRoot 'sequences')
)

$ErrorActionPreference = 'Stop'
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

function Invoke-Runner([string]$SequencePath, [string]$ClientPath, [string]$ReportPath, [switch]$Allow) {
    $start = [Diagnostics.ProcessStartInfo]::new($PowerShellPath)
    $start.UseShellExecute = $false; $start.RedirectStandardOutput = $true; $start.RedirectStandardError = $true
    foreach ($argument in @('-NoProfile','-File',$Runner,'-SequencePath',$SequencePath,'-ClientScript',$ClientPath,'-ResultPath',$ReportPath)) { [void]$start.ArgumentList.Add($argument) }
    if ($Allow) { [void]$start.ArgumentList.Add('-AllowMutations') }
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

    $failedAssertionPath = Join-Path $tempRoot 'failed-assertion.json'
    $failedAssertionSource = @'
{"sequence_version":1,"name":"expected assertion failure","max_duration_seconds":10,"requires_mutations":false,"steps":[{"id":"ping","command":"ping","timeout_seconds":2,"assertions":[{"path":"ok","equals":false}]}]}
'@
    [IO.File]::WriteAllText($failedAssertionPath,$failedAssertionSource,[Text.UTF8Encoding]::new($false))
    $failedAssertionValidation = Invoke-Validation $failedAssertionPath
    if ($failedAssertionValidation.ExitCode -ne 0) { throw 'Deliberately failing sequence did not validate before execution.' }

    $mockClient = Join-Path $tempRoot 'mock-client.ps1'
    $mockSource = @'
param([string]$Command,[string]$PayloadJson,[string]$SaveJsonPath,[int]$TimeoutSeconds,[string]$ExchangeDirectory,[string]$GameRoot)
$response = @{ ok=$true; command=$Command }
if ($PayloadJson) { [IO.File]::WriteAllText((Join-Path $PSScriptRoot ("payload-"+$Command+".json")),$PayloadJson,[Text.UTF8Encoding]::new($false)) }
$statePath=Join-Path $PSScriptRoot 'equipment-state.json'
$state=[ordered]@{desired_equipped=$false;observed_equipped=$false;desired_drawn=$false;observed_drawn=$false;poll_count=0}
if (Test-Path -LiteralPath $statePath) { $state=Get-Content -LiteralPath $statePath -Raw | ConvertFrom-Json -AsHashtable }
switch ($Command) {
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

    $waitTimeoutReport = Join-Path $tempRoot 'wait-timeout-result.json'
    $waitTimeoutRun = Invoke-Runner $waitTimeoutPath $mockClient $waitTimeoutReport
    if ($waitTimeoutRun.ExitCode -eq 0) { throw 'A wait condition that never became true incorrectly passed.' }
    $waitTimeoutResult = Get-Content -LiteralPath $waitTimeoutReport -Raw -Encoding UTF8 | ConvertFrom-Json
    if ($waitTimeoutResult.status -ne 'TIMEOUT' -or $waitTimeoutResult.steps[0].wait_for.status -ne 'TIMEOUT') {
        throw 'An unmet wait condition was not reported as TIMEOUT.'
    }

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
} finally {
    $resolvedTemp = [IO.Path]::GetFullPath($tempRoot)
    $systemTemp = [IO.Path]::GetFullPath([IO.Path]::GetTempPath())
    if ($resolvedTemp.StartsWith($systemTemp,[StringComparison]::OrdinalIgnoreCase) -and
        (Split-Path -Parent $resolvedTemp) -eq $systemTemp.TrimEnd([IO.Path]::DirectorySeparatorChar)) {
        Remove-Item -LiteralPath $resolvedTemp -Recurse -Force
    } else { throw 'Refusing to remove validation data outside the system temp directory.' }
}
