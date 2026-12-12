[CmdletBinding()]
param(
    [string]$Runner = (Join-Path $PSScriptRoot '..\client\powershell\Invoke-DevBridgeLocalValidation.ps1'),
    [string]$SequenceRunner = (Join-Path $PSScriptRoot '..\client\powershell\Invoke-DevBridgeTestSequence.ps1')
)
# Tests of the master local validation runner with a mock game client (no Gothic needed). They prove the
# infrastructure (selection, safety gates, status mapping, evidence, resume) and say nothing about the game.
$ErrorActionPreference = 'Stop'
$Runner = [IO.Path]::GetFullPath($Runner)
$SequenceRunner = [IO.Path]::GetFullPath($SequenceRunner)
$RealCatalog = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\tests\runtime\catalog.json'))
$PowerShellPath = (Get-Command pwsh -ErrorAction Stop).Source
$root = Join-Path ([IO.Path]::GetTempPath()) ("ZenGinDevBridge-localvalidation-" + [Guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($root)
$failures = 0
function Check([bool]$Ok, [string]$Name) { if ($Ok) { Write-Host "PASS: $Name" } else { Write-Host "FAIL: $Name"; $script:failures++ } }
function Write-Text([string]$Path, [string]$Text) { [IO.File]::WriteAllText($Path, $Text, [Text.UTF8Encoding]::new($false)) }
function Invoke-Pwsh([string[]]$Arguments, [int]$TimeoutMs = 240000) {
    $start = [Diagnostics.ProcessStartInfo]::new($PowerShellPath)
    $start.UseShellExecute = $false; $start.RedirectStandardOutput = $true; $start.RedirectStandardError = $true
    foreach ($argument in (@('-NoProfile','-File') + $Arguments)) { [void]$start.ArgumentList.Add($argument) }
    $process = [Diagnostics.Process]::new(); $process.StartInfo = $start
    try {
        [void]$process.Start(); $out = $process.StandardOutput.ReadToEndAsync(); $err = $process.StandardError.ReadToEndAsync()
        if (-not $process.WaitForExit($TimeoutMs)) { $process.Kill($true); throw 'process exceeded its limit' }
        return [pscustomobject]@{ Code = $process.ExitCode; Out = $out.GetAwaiter().GetResult(); Err = $err.GetAwaiter().GetResult() }
    } finally { $process.Dispose() }
}

# ---- mock game client: behaviour is read from mock.json next to it ----
$mockDir = Join-Path $root 'mock'; [void][IO.Directory]::CreateDirectory($mockDir)
$mock = Join-Path $mockDir 'mock-client.ps1'
Write-Text $mock @'
param([string]$Command,[string]$PayloadJson,[string]$SaveJsonPath,[int]$TimeoutSeconds,[string]$ExchangeDirectory,[string]$GameRoot,[string]$CancelFile)
$dir = $PSScriptRoot
$config = Get-Content -LiteralPath (Join-Path $dir 'mock.json') -Raw | ConvertFrom-Json -AsHashtable
if ($Command -eq 'player_move') { [IO.File]::WriteAllText((Join-Path $dir 'moved.flag'), '1') }
if ($Command -eq 'ping') {
    if ($config.ping_down) { [Console]::Error.WriteLine('no plugin'); exit 1 }
    if ($config.Contains('ping_fails_after_move') -and $config.ping_fails_after_move -and (Test-Path -LiteralPath (Join-Path $dir 'moved.flag'))) { exit 1 }
    $response = [ordered]@{ ok = $true; plugin = 'ZenGinDevBridge'; plugin_version = $config.plugin_version; protocol_version = 1; world_ready = $true; capabilities = $config.capabilities }
} elseif ($config.responses.Contains($Command)) {
    $response = $config.responses[$Command]
} else { $response = @{ ok = $true } }
$json = ConvertTo-Json -InputObject $response -Compress -Depth 20
[IO.File]::WriteAllText($SaveJsonPath, $json)
Write-Output $json
'@
function Set-Mock($Config) { Write-Text (Join-Path $mockDir 'mock.json') (ConvertTo-Json -InputObject $Config -Depth 20) }
function Base-Mock() {
    return @{ ping_down = $false; plugin_version = '1.0.0-rc.cloud.1'
        capabilities = @{ read_only = @{ ping = $true }; mutating = @{ player_move = $true; test_setup = $false } }
        responses = @{ player_state = @{ ok = $true; player = $true; health = @{ current = 100 } } } }
}

# ---- scenario fixtures ----
$seqDir = Join-Path $root 'sequences'; [void][IO.Directory]::CreateDirectory($seqDir)
function Seq([string]$Name, [string]$Json) { Write-Text (Join-Path $seqDir "$Name.json") $Json; return (Join-Path $seqDir "$Name.json") }
$okSeq = Seq 'ok' '{"sequence_version":1,"name":"ok","max_duration_seconds":30,"requires_mutations":false,"steps":[{"id":"ping","command":"ping","timeout_seconds":5,"assertions":[{"path":"ok","equals":true}]}]}'
$mutSeq = Seq 'mut' '{"sequence_version":1,"name":"mut","max_duration_seconds":30,"requires_mutations":true,"steps":[{"id":"move","command":"player_move","timeout_seconds":5,"payload":{"direction":"forward","duration_ms":500}}]}'
$failSeq = Seq 'fail' '{"sequence_version":1,"name":"fail","max_duration_seconds":30,"requires_mutations":false,"steps":[{"id":"state","command":"player_state","timeout_seconds":5,"assertions":[{"path":"health.current","greater_than":500}]}]}'
$preSeq = Seq 'pre' '{"sequence_version":1,"name":"pre","max_duration_seconds":30,"requires_mutations":false,"steps":[{"id":"pre_state","command":"player_state","timeout_seconds":5,"assertions":[{"path":"health.current","greater_than":500}]},{"id":"after","command":"ping","timeout_seconds":5}]}'
$paramSeq = Seq 'param' '{"sequence_version":2,"name":"param","max_duration_seconds":30,"requires_mutations":false,"parameters":{"who":"@CONFIGURE"},"steps":[{"id":"ping","command":"ping","timeout_seconds":5}]}'
$disabledSeq = Seq 'disabled' '{"sequence_version":1,"name":"disabled","max_duration_seconds":30,"requires_mutations":true,"steps":[{"id":"status","command":"test_setup","timeout_seconds":5,"payload":{"action":"status"}}]}'
$okScript = Join-Path $root 'ok-script.ps1'; Write-Text $okScript 'param([string]$GameRoot); exit 0'
$badScript = Join-Path $root 'bad-script.ps1'; Write-Text $badScript 'param([string]$GameRoot); exit 3'
function Entry([string]$Id, [int]$Group, [string]$Kind, [string]$Risk, $Extra = @{}) {
    $entry = [ordered]@{ id = $Id; group = $Group; kind = $Kind; risk = $Risk; profiles = @('readonly'); covers = @(); manual = $false; experimental = $false
        title = @{ pl = "t $Id"; en = "t $Id" }; goal = @{ pl = 'g'; en = 'g' }; prerequisites = @{ pl = @('p'); en = @('p') } }
    foreach ($key in $Extra.Keys) { $entry[$key] = $Extra[$key] }
    return $entry
}
$entries = @(
    (Entry 'RTL-01-01' 1 'sequence' 'read_only' @{ sequence = $okSeq }),
    (Entry 'RTL-02-01' 2 'sequence' 'mutating' @{ sequence = $mutSeq }),
    (Entry 'RTL-03-01' 3 'sequence' 'read_only' @{ sequence = $failSeq }),
    (Entry 'RTL-04-01' 4 'sequence' 'read_only' @{ sequence = $preSeq }),
    (Entry 'RTL-05-01' 5 'sequence' 'read_only' @{ sequence = $okSeq; manual = $true }),
    (Entry 'RTL-06-01' 6 'sequence' 'read_only' @{ sequence = $okSeq; experimental = $true }),
    (Entry 'RTL-07-01' 7 'sequence' 'read_only' @{ sequence = $paramSeq; required_parameters = @('who') }),
    (Entry 'RTL-08-01' 8 'sequence' 'read_only' @{ sequence = $okSeq; manual_checks = @{ pl = @('x'); en = @('x') } }),
    (Entry 'RTL-09-01' 9 'sequence' 'read_only' @{ sequence = $okSeq; blocked_reason = 'NOT_IMPLEMENTED: test' }),
    (Entry 'RTL-10-01' 10 'sequence' 'mutating' @{ sequence = $disabledSeq; requires_disabled = @('test_setup') }),
    (Entry 'RTL-11-01' 11 'manual' 'read_only' @{}),
    (Entry 'RTL-12-01' 12 'script' 'read_only' @{ script = $okScript; script_args = @('-GameRoot', '{GameRoot}') }),
    (Entry 'RTL-13-01' 13 'script' 'read_only' @{ script = $badScript; script_args = @('-GameRoot', '{GameRoot}') })
)
$groups = @(1..13 | ForEach-Object { @{ id = $_; name = @{ pl = "g$_"; en = "g$_" } } })
$catalogPath = Join-Path $root 'catalog.json'
Write-Text $catalogPath (ConvertTo-Json -InputObject @{ catalog_version = 1; strict = $false; groups = $groups; scenarios = $entries } -Depth 20)
$gameRoot = Join-Path $root 'game'; [void][IO.Directory]::CreateDirectory($gameRoot)
$runRoot = Join-Path $root 'runs'
$dll = Join-Path $root 'ZenGinDevBridge.dll'; Write-Text $dll 'not a real dll'
$dllSha = (Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash
function Run-Master([string[]]$Extra) {
    return Invoke-Pwsh (@($Runner, '-Catalog', $catalogPath, '-ClientScript', $mock, '-SequenceRunner', $SequenceRunner, '-GameRoot', $gameRoot, '-RunRoot', $runRoot) + $Extra)
}
function Get-State([string]$RunId) { Get-Content -LiteralPath (Join-Path (Join-Path $runRoot $RunId) 'run-state.json') -Raw | ConvertFrom-Json -AsHashtable }
try {
    # ---- real catalog ----
    $real = Invoke-Pwsh @($Runner, '-Catalog', $RealCatalog, '-ValidateCatalogOnly')
    $summary = $real.Out | ConvertFrom-Json
    Check ($real.Code -eq 0 -and $summary.valid -and $summary.groups -eq 20 -and $summary.scenarios -ge 40) 'the real catalog is valid and covers 20 groups'
    $list = Invoke-Pwsh @($Runner, '-Catalog', $RealCatalog, '-List', '-Profile', 'full')
    Check ($list.Code -eq 0 -and $list.Out -match 'RTL-01-01' -and $list.Out -match 'scenarios selected') '-List prints the catalog'
    $bad = 0
    $catalogDoc = Get-Content -LiteralPath $RealCatalog -Raw | ConvertFrom-Json -AsHashtable
    foreach ($entry in $catalogDoc.scenarios) {
        if ($entry.kind -ne 'sequence') { continue }
        $path = [IO.Path]::GetFullPath((Join-Path (Join-Path $PSScriptRoot '..') $entry.sequence))
        $validation = Invoke-Pwsh @($SequenceRunner, '-SequencePath', $path, '-ValidateOnly')
        if ($validation.Code -ne 0) { Write-Host "  invalid sequence for $($entry.id): $($validation.Err.Trim())"; $bad++ }
        else {
            $info = $validation.Out | ConvertFrom-Json
            if ($entry.risk -eq 'read_only' -and $info.contains_mutations) { Write-Host "  $($entry.id) is read_only but contains mutating steps"; $bad++ }
            if ($entry.risk -eq 'mutating' -and -not $info.contains_mutations) { Write-Host "  $($entry.id) is mutating but contains no mutating step"; $bad++ }
        }
    }
    Check ($bad -eq 0) 'every catalog sequence validates and its risk label matches its steps'

    # ---- dry run: no game needed, no state written ----
    Set-Mock (Base-Mock)
    $dry = Run-Master @('-DryRun', '-Profile', 'full', '-RunId', 'dry1')
    Check ($dry.Code -eq 0 -and -not (Test-Path -LiteralPath (Join-Path (Join-Path $runRoot 'dry1') 'run-state.json'))) 'dry run writes no state'

    # ---- main run ----
    $parameters = '{"RTL-07-01":{"who":"x"}}'
    $r = Run-Master @('-Profile', 'full', '-RunId', 'main', '-DllPath', $dll, '-SourceCommit', 'abc123', '-GothicVersion', '2.6fix', '-UnionVersion', '1.0m')
    $state = Get-State 'main'; $st = $state.scenarios
    Check ($st['RTL-01-01'].status -eq 'PASS') 'read-only scenario passes'
    Check ($st['RTL-02-01'].status -eq 'SKIPPED' -and $st['RTL-02-01'].reason -match 'AllowMutations') 'mutating scenario is skipped without -AllowMutations'
    Check ($st['RTL-03-01'].status -eq 'FAIL' -and $st['RTL-03-01'].reason -match 'state') 'failed assertion gives FAIL naming the step'
    Check ($st['RTL-04-01'].status -eq 'BLOCKED' -and $st['RTL-04-01'].reason -match 'precondition') 'failed pre_ step gives BLOCKED, not FAIL'
    Check ($st['RTL-05-01'].status -eq 'SKIPPED' -and $st['RTL-05-01'].reason -match 'IncludeManual') 'manual scenario is skipped without -IncludeManual'
    Check ($st['RTL-06-01'].status -eq 'SKIPPED' -and $st['RTL-06-01'].reason -match 'IncludeExperimental') 'experimental scenario is skipped without -IncludeExperimental'
    Check ($st['RTL-07-01'].status -eq 'BLOCKED' -and $st['RTL-07-01'].reason -match 'who') 'unconfigured parameter gives BLOCKED'
    Check ($st['RTL-08-01'].status -eq 'PARTIAL') 'manual checks left open give PARTIAL'
    Check ($st['RTL-09-01'].status -eq 'BLOCKED' -and $st['RTL-09-01'].reason -match 'NOT_IMPLEMENTED') 'documented engine blocker gives BLOCKED'
    Check ($st['RTL-10-01'].status -eq 'SKIPPED') 'mutating scenario with requires_disabled is still gated by -AllowMutations'
    Check ($st['RTL-11-01'].status -eq 'SKIPPED' -and $st['RTL-11-01'].reason -match 'manual procedure') 'manual-only scenario is never automated'
    Check ($st['RTL-12-01'].status -eq 'PASS' -and $st['RTL-13-01'].status -eq 'FAIL') 'script scenarios map exit codes'
    Check ($r.Code -eq 1) 'exit code is 1 when a scenario failed'
    $runDir = Join-Path $runRoot 'main'
    Check ((Test-Path (Join-Path $runDir 'environment.json')) -and (Test-Path (Join-Path $runDir 'summary.md')) -and (Test-Path (Join-Path $runRoot 'history.jsonl'))) 'evidence files and history are written'
    Check ($state.environment.dll_sha256 -eq $dllSha -and $state.environment.source_commit -eq 'abc123' -and $state.environment.plugin_version -eq '1.0.0-rc.cloud.1' -and $state.environment.gothic_version -eq '2.6fix') 'results are bound to DLL hash, commit and versions'
    Check (Test-Path (Join-Path $runDir ($st['RTL-01-01'].evidence + '/report.json'))) 'scenario evidence contains the sequence report'

    # ---- resume / retry ----
    $before = $st['RTL-01-01'].attempts
    [void](Run-Master @('-Profile', 'full', '-RunId', 'main', '-Resume'))
    Check ((Get-State 'main').scenarios['RTL-01-01'].attempts -eq $before) '-Resume does not rerun finished scenarios'
    $fixed = Base-Mock; $fixed.responses.player_state.health.current = 900
    Set-Mock $fixed
    [void](Run-Master @('-Profile', 'full', '-RunId', 'main', '-RetryFailed'))
    $after = (Get-State 'main').scenarios
    Check ($after['RTL-03-01'].status -eq 'PASS' -and $after['RTL-03-01'].attempts -eq 2) '-RetryFailed reruns only the failed scenario'
    Check ($after['RTL-01-01'].attempts -eq $before -and $after['RTL-04-01'].status -eq 'BLOCKED') '-RetryFailed leaves PASS and BLOCKED alone'

    # ---- build binding ----
    $changed = Base-Mock; $changed.plugin_version = '9.9.9'
    Set-Mock $changed
    $bound = Run-Master @('-Profile', 'full', '-RunId', 'main', '-Resume')
    Check ($bound.Code -ne 0 -and $bound.Err -match 'bound to one build|plugin') 'resuming against another plugin build is refused'
    Set-Mock (Base-Mock)
    $wrongDll = Run-Master @('-Profile', 'full', '-RunId', 'dll', '-DllPath', $dll, '-ExpectedDllSha256', ('0' * 64))
    Check ($wrongDll.Code -ne 0) 'a DLL that does not match -ExpectedDllSha256 aborts the run'
    $versionMismatch = Run-Master @('-Profile', 'readonly', '-RunId', 'ver', '-ExpectedPluginVersion', '0.4.0')
    Check ($versionMismatch.Code -eq 2 -and (Get-State 'ver').scenarios['RTL-01-01'].status -eq 'BLOCKED') 'unexpected plugin version blocks every scenario'

    # ---- mutating allowed ----
    $allowed = Run-Master @('-Scenario', 'RTL-02-01,RTL-10-01', '-RunId', 'mut', '-AllowMutations')
    $mst = (Get-State 'mut').scenarios
    Check ($mst['RTL-02-01'].status -eq 'PASS') 'mutating scenario runs with -AllowMutations when the permission is on'
    Check ($mst['RTL-10-01'].status -eq 'PASS') 'requires_disabled scenario runs when the capability is off'
    $off = Base-Mock; $off.capabilities.mutating.player_move = $false
    Set-Mock $off
    [void](Run-Master @('-Scenario', 'RTL-02-01', '-RunId', 'perm', '-AllowMutations'))
    $pst = (Get-State 'perm').scenarios
    Check ($pst['RTL-02-01'].status -eq 'BLOCKED' -and $pst['RTL-02-01'].reason -match 'permission off') 'a disabled permission gives BLOCKED and the config is never changed'

    # ---- game stops answering ----
    $crash = Base-Mock; $crash.ping_fails_after_move = $true
    Set-Mock $crash
    Remove-Item -LiteralPath (Join-Path $mockDir 'moved.flag') -ErrorAction SilentlyContinue
    [void](Run-Master @('-Scenario', 'RTL-02-01,RTL-12-01', '-RunId', 'crash', '-AllowMutations'))
    $cst = (Get-State 'crash').scenarios
    Check ($cst['RTL-02-01'].status -eq 'AMBIGUOUS' -and $cst['RTL-12-01'].status -eq 'BLOCKED') 'no ping after a mutating scenario: AMBIGUOUS and the rest is blocked'
    Remove-Item -LiteralPath (Join-Path $mockDir 'moved.flag') -ErrorAction SilentlyContinue

    # ---- plugin not running ----
    $down = Base-Mock; $down.ping_down = $true
    Set-Mock $down
    $downRun = Run-Master @('-Profile', 'readonly', '-RunId', 'down')
    Check ($downRun.Code -eq 2 -and (Get-State 'down').scenarios['RTL-01-01'].status -eq 'BLOCKED') 'unreachable plugin gives exit code 2 and BLOCKED'
} finally {
    $resolved = [IO.Path]::GetFullPath($root); $tempParent = [IO.Path]::GetFullPath([IO.Path]::GetTempPath())
    if ($resolved.StartsWith($tempParent, [StringComparison]::OrdinalIgnoreCase) -and (Split-Path -Parent $resolved) -eq $tempParent.TrimEnd([IO.Path]::DirectorySeparatorChar)) {
        Remove-Item -LiteralPath $resolved -Recurse -Force
    }
}
if ($failures -gt 0) { Write-Host "$failures check(s) failed"; exit 1 }
Write-Host 'All local validation checks passed'
