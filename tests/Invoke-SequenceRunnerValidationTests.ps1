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
switch ($Command) {
  'dialogue_state' { $response.available=$true; $response.active=$false }
  'vob_search' { $response.results=@(@{vob_id='mock-vob-1';class='oCMobInter'}) }
  'vob_interact' { $response.status='submitted' }
  'save_inspect' { $response.available=$true; $response.found=$false; $response.slot=9 }
  'save_create' { $response.status='completed'; $response.slot=9 }
}
$json=ConvertTo-Json -InputObject $response -Compress -Depth 10
[IO.File]::WriteAllText($SaveJsonPath,$json,[Text.UTF8Encoding]::new($false))
Write-Output $json
'@
    [IO.File]::WriteAllText($mockClient,$mockSource,[Text.UTF8Encoding]::new($false))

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

    'PASS: all three sequence examples pass schema validation'
    'PASS: arbitrary script properties are rejected'
    'PASS: duplicate step identifiers are rejected'
    'PASS: deliberately failing assertions are reported as FAIL'
    'PASS: conditional steps skip when their prerequisites are not met'
    'PASS: mutating sequences require explicit authorization'
    'PASS: response references resolve into later request payloads'
} finally {
    $resolvedTemp = [IO.Path]::GetFullPath($tempRoot)
    $systemTemp = [IO.Path]::GetFullPath([IO.Path]::GetTempPath())
    if ($resolvedTemp.StartsWith($systemTemp,[StringComparison]::OrdinalIgnoreCase) -and
        (Split-Path -Parent $resolvedTemp) -eq $systemTemp.TrimEnd([IO.Path]::DirectorySeparatorChar)) {
        Remove-Item -LiteralPath $resolvedTemp -Recurse -Force
    } else { throw 'Refusing to remove validation data outside the system temp directory.' }
}
