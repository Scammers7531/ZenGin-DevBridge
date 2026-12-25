# T02: a baseline restore that is interrupted at any stage must keep blocking later clients.
# The test plays the plugin itself. No Gothic, no real save.
[CmdletBinding()]
param(
    [ValidateSet('all','stops','faults','rules')][string]$Part = 'all',
    [string]$ClientDirectory = (Join-Path $PSScriptRoot '../client/powershell')
)

$ErrorActionPreference = 'Stop'
& (Join-Path $PSScriptRoot '../scripts/Assert-DevBridgeDiskSpace.ps1') -Path @($PSScriptRoot, [IO.Path]::GetTempPath()) -Operation 'test'
$clients = [IO.Path]::GetFullPath($ClientDirectory)
$pwsh = (Get-Command pwsh -ErrorAction Stop).Source
$testRoot = Join-Path ([IO.Path]::GetTempPath()) ('ZenGinDevBridge-suite-recovery-' + [Guid]::NewGuid().ToString('N'))
$utf8 = [Text.UTF8Encoding]::new($false)
$started = [Collections.Generic.List[object]]::new()
$id = 'a' * 32
$state = $null

function Assert($Condition, [string]$Message) { if (-not $Condition) { throw $Message } }
function Write-Json([string]$Path, $Value) { [IO.File]::WriteAllText($Path, (ConvertTo-Json $Value -Compress -Depth 20), $utf8) }
function Path([string]$Name) { Join-Path $script:exchange $Name }
function Exists([string]$Name) { Test-Path -LiteralPath (Path $Name) -PathType Leaf }
function Start-Script([string[]]$Arguments) {
    $info = [Diagnostics.ProcessStartInfo]::new($pwsh)
    $info.UseShellExecute = $false; $info.RedirectStandardOutput = $true; $info.RedirectStandardError = $true
    foreach ($argument in $Arguments) { [void]$info.ArgumentList.Add($argument) }
    $process = [Diagnostics.Process]::Start($info); $started.Add($process)
    $process | Add-Member StdoutTask $process.StandardOutput.ReadToEndAsync()
    $process | Add-Member StderrTask $process.StandardError.ReadToEndAsync()
    return $process
}
function New-Game([string]$Name, [string]$UnconfirmedCommand = 'item_drop') {
    $script:game = Join-Path $testRoot $Name
    $script:exchange = Join-Path $script:game 'ZenGinDevBridge'
    [void][IO.Directory]::CreateDirectory($script:exchange)
    $script:state = @{ generation = 1; last = $null; strength = 10; log = [Collections.Generic.List[string]]::new() }
    Write-Json (Path "unconfirmed.$id.json") @{ owner = @{ id = $id; command = $UnconfirmedCommand; changes_state = $true } }
}
function Start-Suite([string]$Suite = $suitePath, [string[]]$Extra = @('-BaselineChecksJson', $checks)) {
    Start-Script (@('-NoProfile','-File',(Join-Path $clients 'Invoke-DevBridgeTestSuite.ps1'),'-SuitePath',$Suite,'-ResultDirectory',(Join-Path $script:game 'out'),
        '-GameRoot',$script:game,'-AllowMutations','-ConfirmBaselineRestore') + $Extra)
}
function Get-Answer($Request) {
    $answer = @{ id = $Request.id; command = $Request.command; ok = $true; protocol_version = 1; plugin_version = 'mock' }
    switch ($Request.command) {
        player_state { $answer.vob_id = "w$($state.generation)-v1"; $answer.progression = @{ guild = @{ guild = 0 }; attributes = @{ strength = $state.strength } } }
        inventory_list { $answer.available = $true; $answer.total = 1; $answer.items = @(@{ instance = 'ITEM'; amount = 1 }) }
        menu_state { $answer.active = $true; $answer.menu_id = 'MENU_LOAD' }
        game_state { $answer.game_running = $true; $answer.world_ready = $true; $answer.player_ready = $true; $answer.active_menu = $false; $answer.world_name = 'WORLD' }
        save_load { $state.generation++; $state.strength = 10; $state.last = @{ operation_id = $Request.operation_id; slot = $Request.slot; status = 'completed'; result_confirmed = $true; engine_load_returned = $true } }
        save_status { $answer.last_operation = $state.last }
        test_setup { $state.strength = 99 }
    }
    return $answer
}
# Serves requests until the process ends. The hook may change the answer, return 'stop' to end
# the process at this point without an answer, or 'stop_after' to end it after the answer.
function Serve($Process, [scriptblock]$Hook = {}, [int]$Seconds = 120) {
    $until = [DateTime]::UtcNow.AddSeconds($Seconds)
    while (-not $Process.HasExited) {
        if ([DateTime]::UtcNow -ge $until) { throw "The process did not end in time. Commands: $($state.log -join ' ')" }
        $text = $null
        if (Exists 'request.json') { try { $text = [IO.File]::ReadAllText((Path 'request.json')) } catch [IO.IOException] {} }
        if (-not $text) { Start-Sleep -Milliseconds 15; continue }
        $request = $text | ConvertFrom-Json
        $state.log.Add($request.command)
        $answer = Get-Answer $request
        $action = & $Hook $request $answer
        if ($action -ceq 'stop') {
            $Process.Kill($true); $Process.WaitForExit()
            [IO.File]::Delete((Path 'request.json')); return
        }
        for ($try = 0; $true; $try++) {
            try {
                Write-Json (Path 'response.tmp') $answer
                [IO.File]::Move((Path 'response.tmp'), (Path 'response.json'), $true)
                [IO.File]::Delete((Path 'request.json')); break
            } catch { if ($try -ge 200) { throw }; Start-Sleep -Milliseconds 25 }
        }
        if ($action -ceq 'stop_after') { $Process.Kill($true); $Process.WaitForExit(); return }
    }
    $Process.WaitForExit()
}
# A stopped client leaves its lock. Move its deadline into the past instead of waiting.
function Expire-Lock {
    foreach ($file in @(Get-ChildItem -LiteralPath $script:exchange -Filter 'client-owner.*.json')) {
        $owner = Get-Content -LiteralPath $file.FullName -Raw | ConvertFrom-Json; $owner.deadline_ms = 1; Write-Json $file.FullName $owner
    }
}
function Assert-Blocked([string]$Stage) {
    Expire-Lock
    Assert (Exists "unconfirmed.$id.json") "${Stage}: the record disappeared."
    $before = $state.log.Count
    $process = Start-Script @('-NoProfile','-File',(Join-Path $clients 'Query-DevBridge.ps1'),'-ExchangeDirectory',$script:exchange,'-Command','item_drop','-TimeoutSeconds','20')
    Serve $process
    $errorText = ($process.StderrTask.GetAwaiter().GetResult() -replace '\x1b\[[0-9;]*m', '') -replace '[\s|]', ''
    Assert ($process.ExitCode -ne 0 -and $errorText -match $id -and $state.log.Count -eq $before) "${Stage}: a new client could change the game. $errorText"
}
function Read-Summary { Get-Content -LiteralPath (Join-Path $script:game 'out/suite.json') -Raw | ConvertFrom-Json }

if ($Part -eq 'all') {
    # Independent parts, two at a time.
    $names = 'stops', 'faults', 'rules'
    $results = $names | ForEach-Object -ThrottleLimit 2 -Parallel {
        $text = & $using:pwsh -NoProfile -File $using:PSCommandPath -Part $_ -ClientDirectory $using:clients 2>&1 | Out-String
        [pscustomobject]@{ name = $_; code = $LASTEXITCODE; text = $text.TrimEnd() }
    }
    $results | ForEach-Object text
    $failed = @($results | Where-Object code -NE 0)
    if ($failed.Count -or @($results).Count -ne $names.Count) { throw "Suite recovery tests failed: $($failed.name -join ', ')" }
    return
}

$passed = $false
try {
    [void][IO.Directory]::CreateDirectory($testRoot)
    $suitePath = Join-Path $testRoot 'suite.json'
    $checks = '[{"command":"player_state","path":"progression.attributes.strength","equals":10}]'
    Write-Json (Join-Path $testRoot 'step.json') @{ sequence_version = 2; name = 'step'; initial_save_slot = 1; max_duration_seconds = 60; requires_mutations = $true
        steps = @(@{ id = 'mutate'; phase = 'action'; command = 'test_setup'; timeout_seconds = 5; payload = @{ action = 'set_attribute'; attribute = 'strength'; value = 99 } }) }
    Write-Json $suitePath @{ suite_version = 1; name = 'recovery'; max_duration_seconds = 120; tests = @(@{ id = 't'; sequence = 'step.json' }) }
    $number = 0

    if ($Part -eq 'stops') {
        # The client process ends at each stage of the recovery.
        $stops = [ordered]@{
            'after the first read' = { param($q) if ($q.command -ceq 'player_state') { 'stop_after' } }
            'while the load is requested' = { param($q) if ($q.command -ceq 'save_load') { 'stop' } }
            'after the load was accepted' = { param($q) if ($q.command -ceq 'save_load') { 'stop_after' } }
            'before the fingerprint' = { param($q) if ($q.command -ceq 'inventory_list') { 'stop' } }
            'before the confirmation' = { param($q) if ($q.command -ceq 'ping' -and $state.last) { 'stop' } }
        }
        foreach ($stage in $stops.Keys) {
            New-Game "stop$((++$number))"
            Serve (Start-Suite) $stops[$stage]
            Assert ($state.log -notcontains 'test_setup') "${stage}: the scenario ran after an interrupted recovery."
            if ($stage -eq 'before the confirmation') {
                # The restore was verified; its record is written before the last request is sent.
                Assert ((Get-Content -LiteralPath (Path "abandoned.$id.json") -Raw | ConvertFrom-Json).outcome -ceq 'baseline_restored') 'The verified restore was not recorded.'
                continue
            }
            Assert-Blocked $stage
        }
        'PASS: a recovery interrupted at any stage keeps later clients blocked'
    }

    if ($Part -eq 'faults') {
        # The game answers, but the restore is not proven.
        $faults = [ordered]@{
            'wrong state' = { param($q, $a) if ($q.command -ceq 'player_state' -and $state.last) { $a.progression.attributes.strength = 11 } }
            'old generation' = { param($q, $a) if ($q.command -ceq 'player_state') { $a.vob_id = 'w1-v1' } }
            'ok as text' = { param($q, $a) if ($q.command -ceq 'inventory_list') { $a.ok = 'true' } }
            'other command' = { param($q, $a) if ($q.command -ceq 'menu_state') { $a.command = 'ping' } }
            'protocol 2' = { param($q, $a) if ($q.command -ceq 'save_load') { $a.protocol_version = 2 } }
            'refused load' = { param($q, $a) if ($q.command -ceq 'save_load') { $a.ok = $false; $state.last = $null } }
        }
        foreach ($stage in $faults.Keys) {
            New-Game "fault$((++$number))"
            $process = Start-Suite; Serve $process $faults[$stage]
            $summary = Read-Summary
            Assert ($process.ExitCode -ne 0 -and $summary.stopped -and $state.log -notcontains 'test_setup') "${stage}: the suite continued after an unproven restore."
            Assert-Blocked $stage
        }
        $wrongPath = Join-Path $testRoot 'wrong.json'
        Write-Json $wrongPath @{ suite_version = 1; name = 'recovery'; max_duration_seconds = 120; tests = @(@{ id = 't'; sequence = 'step.json'; expected_baseline_sha256 = '0' * 64 }) }
        New-Game 'expected'
        Serve (Start-Suite $wrongPath)
        Assert-Blocked 'expected fingerprint'
        'PASS: an unproven restore settles nothing and stops the suite'
    }

    if ($Part -eq 'rules') {
        # A lost save_create may have changed the save itself, so an independent reference is required.
        New-Game 'save' 'save_create'
        Serve (Start-Suite $suitePath @())
        Assert ($state.log -notcontains 'save_load') 'A possibly changed save was loaded as a trusted baseline.'
        Assert-Blocked 'unconfirmed save'

        # A request that becomes unconfirmed during a recovery is not settled by it. It blocks the
        # scenario, and only the next complete restore, which starts after it, may settle it.
        New-Game 'later'
        $later = 'b' * 32; $state.laterAtLoad = @()
        Serve (Start-Suite) {
            param($q)
            if ($q.command -ceq 'inventory_list' -and $state.laterAtLoad.Count -eq 1) { Write-Json (Path "unconfirmed.$later.json") @{ owner = @{ id = $later; command = 'item_drop' } } }
            if ($q.command -ceq 'save_load') { $state.laterAtLoad += (Exists "unconfirmed.$later.json") }
        }
        Assert (($state.laterAtLoad -join ',') -ceq 'False,True') "A later request was settled by an earlier recovery: $($state.laterAtLoad -join ',')"
        Assert ($state.log -notcontains 'test_setup') 'The scenario changed the game beside an unconfirmed request.'
        'PASS: possibly changed saves need a reference and later requests are not settled'

        # The complete recovery settles exactly the known request and then runs the scenario.
        New-Game 'good'
        $process = Start-Suite; Serve $process
        $summary = Read-Summary
        Assert ($process.ExitCode -eq 0 -and $summary.counts.PASS -eq 1) "The recovery failed: $($summary.results[0].reason) $($process.StderrTask.GetAwaiter().GetResult())"
        Assert (-not (Exists "unconfirmed.$id.json") -and (Get-Content -LiteralPath (Path "abandoned.$id.json") -Raw | ConvertFrom-Json).outcome -ceq 'baseline_restored') 'The verified restore was not recorded.'
        Assert (@($summary.results[0].baseline_before.acknowledged_unconfirmed) -contains $id) 'The report does not name the settled request.'
        Assert ($state.log.IndexOf('test_setup') -gt $state.log.IndexOf('save_load') -and @($state.log | Where-Object { $_ -eq 'test_setup' }).Count -eq 1) 'The scenario did not run once after the restore.'
        'PASS: a verified restore settles exactly the known request'
    }
    $passed = $true
} finally {
    foreach ($process in $started) { if (-not $process.HasExited) { try { $process.Kill($true) } catch {} }; $process.Dispose() }
    if (-not $passed -and $state) { Write-Warning "Commands: $($state.log -join ' ')" }
    $resolved = [IO.Path]::GetFullPath($testRoot); $temp = [IO.Path]::GetFullPath([IO.Path]::GetTempPath())
    if ((Split-Path -Parent $resolved) -ne $temp.TrimEnd([IO.Path]::DirectorySeparatorChar)) { throw 'Refusing to remove a directory outside the temporary directory.' }
    if (Test-Path -LiteralPath $resolved) { Remove-Item -LiteralPath $resolved -Recurse -Force }
}
