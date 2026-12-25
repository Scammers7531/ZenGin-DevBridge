# Late responses, exited clients and lock recovery, without Gothic. The test itself plays
# the plugin one step at a time, in the same file order as the DLL: publish response.json,
# then remove request.json. Every "executed" request ID is recorded.
[CmdletBinding()]
param(
    [string]$ClientDirectory = (Join-Path $PSScriptRoot '../client/powershell'),
    # 'all' runs the parts in separate processes and directories.
    [ValidateSet('all','ps7','ps51','runner')][string]$Part = 'all'
)

$ErrorActionPreference = 'Stop'
& (Join-Path $PSScriptRoot '../scripts/Assert-DevBridgeDiskSpace.ps1') -Path @($PSScriptRoot, [IO.Path]::GetTempPath()) -Operation 'test'
$ClientDirectory = [IO.Path]::GetFullPath($ClientDirectory)
$client = Join-Path $ClientDirectory 'Query-DevBridge.ps1'
$runner = Join-Path $ClientDirectory 'Invoke-DevBridgeTestSequence.ps1'
. (Join-Path $ClientDirectory 'DevBridge.IpcPolicy.ps1')
$pwsh = (Get-Command pwsh -ErrorAction Stop).Source
$testRoot = Join-Path ([IO.Path]::GetTempPath()) ('ZenGinDevBridge-recovery-test-' + [Guid]::NewGuid().ToString('N'))
$utf8 = [Text.UTF8Encoding]::new($false)
$started = [Collections.Generic.List[object]]::new()

function Assert($Condition, [string]$Message) { if (-not $Condition) { throw $Message } }
function Get-NowMs { [DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds() }
function Wait-Until([scriptblock]$Condition, [string]$Message, [int]$Seconds = 30) {
    $until = [DateTime]::UtcNow.AddSeconds($Seconds)
    while (-not (& $Condition)) {
        if ([DateTime]::UtcNow -ge $until) { throw $Message }
        Start-Sleep -Milliseconds 25
    }
}
function Start-Script([string]$Shell, [string[]]$Arguments) {
    $info = [Diagnostics.ProcessStartInfo]::new($Shell)
    $info.UseShellExecute = $false; $info.RedirectStandardOutput = $true; $info.RedirectStandardError = $true
    if ($Shell -ne $pwsh) { [void]$info.Environment.Remove('PSModulePath') }   # Windows PowerShell needs its own modules
    foreach ($argument in $Arguments) { [void]$info.ArgumentList.Add($argument) }
    $process = [Diagnostics.Process]::Start($info)
    $started.Add($process)
    $process | Add-Member StdoutTask $process.StandardOutput.ReadToEndAsync()
    $process | Add-Member StderrTask $process.StandardError.ReadToEndAsync()
    return $process
}
function Start-Client([string]$Command, [int]$Timeout = 60, [string[]]$Extra = @()) {
    Start-Script $script:shell (@('-NoProfile','-ExecutionPolicy','Bypass','-File',$client,'-ExchangeDirectory',$script:exchange,
        '-Command',$Command,'-TimeoutSeconds',"$Timeout") + $Extra)
}
function Wait-Client($Process, [int]$Seconds = 40) {
    Assert ($Process.WaitForExit($Seconds * 1000)) 'The client did not exit in time.'
    # Error text can be wrapped and colored; compare it without white space.
    $text = ($Process.StderrTask.GetAwaiter().GetResult() -replace '\x1b\[[0-9;]*m', '') -replace '[\s|]', ''
    return @{ code = $Process.ExitCode; out = $Process.StdoutTask.GetAwaiter().GetResult(); err = $text }
}
function Path([string]$Name) { Join-Path $script:exchange $Name }
function Exists([string]$Name) { Test-Path -LiteralPath (Path $Name) -PathType Leaf }
function Read-Json([string]$Name) { [IO.File]::ReadAllText((Path $Name)) | ConvertFrom-Json }
function Write-Json([string]$Name, $Value) { [IO.File]::WriteAllText((Path $Name), (ConvertTo-Json $Value -Compress -Depth 10), $utf8) }
# Another process (a security scanner, an indexer) may hold a file for a moment. Only that
# is waited for, up to one deadline; nothing is sent or executed again. A lasting lock is
# reported as a test error with the time and the last exception.
function Invoke-WhenFree([scriptblock]$Action, [string]$What, [int]$Milliseconds = 10000) {
    $watch = [Diagnostics.Stopwatch]::StartNew()
    while ($true) {
        try { return (& $Action) }
        catch {
            $cause = $_.Exception; while ($cause.InnerException) { $cause = $cause.InnerException }
            $busy = ($cause -is [IO.IOException] -and $cause -isnot [IO.FileNotFoundException] -and
                $cause -isnot [IO.DirectoryNotFoundException]) -or $cause -is [UnauthorizedAccessException]
            if (-not $busy) { throw }
            if ($watch.ElapsedMilliseconds -ge $Milliseconds) {
                throw "TEST ERROR: $What stayed busy for $($watch.ElapsedMilliseconds) ms: $($cause.GetType().Name) $($cause.Message)"
            }
        }
        Start-Sleep -Milliseconds 25
    }
}
# The plugin takes the pending request and executes it once.
function Receive-Request($Process, [int]$BusyMilliseconds = 10000) {
    Wait-Until { (Exists 'request.json') -or $Process.HasExited } 'The client did not publish a request.'
    if (-not (Exists 'request.json')) { throw "The client exited before publishing: $((Wait-Client $Process).err)" }
    $text = Invoke-WhenFree {
        $stream = [IO.File]::Open((Path 'request.json'), [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]'ReadWrite, Delete')
        try { [IO.StreamReader]::new($stream, $utf8).ReadToEnd() } finally { $stream.Dispose() }
    } 'request.json' $BusyMilliseconds
    # The client publishes the request with one rename, so partial text is a client fault.
    try { $request = $text | ConvertFrom-Json } catch { throw "The published request is malformed: $text" }
    Assert ([string]$request.id -cmatch '^[a-f0-9]{32}$') "The published request has no valid ID: $text"
    $script:executed.Add([string]$request.id)
    return $request
}
function Publish-Response($Request, [bool]$RemoveRequest = $true) {
    Write-Json 'response.tmp' @{ id = $Request.id; command = $Request.command; ok = $true; protocol_version = 1; plugin_version = 'mock' }
    [void](Invoke-WhenFree { [IO.File]::Move((Path 'response.tmp'), (Path 'response.json'), $true) } 'response.json')
    if ($RemoveRequest) { [void](Invoke-WhenFree { [IO.File]::Delete((Path 'request.json')) } 'request.json') }
}
function Complete-Request($Process) {
    $request = Receive-Request $Process
    Publish-Response $request
    $result = Wait-Client $Process
    Assert ($result.code -eq 0) "The client failed: $($result.err)"
    Assert (($result.out | ConvertFrom-Json).id -ceq $request.id) 'The client returned a response with a different ID.'
    return [string]$request.id
}
function Assert-Refused($Process, [string]$Pattern, [string]$Message) {
    $result = Wait-Client $Process
    Assert ($result.code -ne 0 -and $result.err -match $Pattern -and -not (Exists 'request.json')) "$Message Exit=$($result.code) $($result.err)"
}
function Assert-ExecutedOnce { Assert (@($script:executed | Sort-Object -Unique).Count -eq $script:executed.Count) 'A request was executed more than once.' }
function New-Exchange([string]$Name) {
    $script:exchange = Join-Path $testRoot "$($script:label)-$Name"
    $script:executed = [Collections.Generic.List[string]]::new()
    [void][IO.Directory]::CreateDirectory($script:exchange)
}
# A lock left by a client whose process no longer exists.
function New-AbandonedLock([hashtable]$Owner) {
    $id = [Guid]::NewGuid().ToString('N')
    [IO.File]::WriteAllText((Path 'client.lock'), $id, [Text.Encoding]::ASCII)
    $record = @{ id = $id; pid = 2147483000; started_ticks = '1' }
    foreach ($key in $Owner.Keys) { $record[$key] = $Owner[$key] }
    Write-Json "client-owner.$id.json" $record
    return $id
}

if ($Part -eq 'all') {
    $names = @('ps7', 'runner') + $(if ($IsWindows) { 'ps51' })
    # Two at a time: a loaded computer would make the timing checks undecidable.
    $results = $names | ForEach-Object -ThrottleLimit 2 -Parallel {
        $text = & $using:pwsh -NoProfile -File $using:PSCommandPath -ClientDirectory $using:ClientDirectory -Part $_ 2>&1 | Out-String
        [pscustomobject]@{ name = $_; code = $LASTEXITCODE; text = $text.TrimEnd() }
    }
    $results | ForEach-Object text
    $failed = @($results | Where-Object code -NE 0)
    if ($failed.Count -or @($results).Count -ne $names.Count) { throw "Client recovery tests failed: $($failed.name -join ', ')" }
    return
}

$passed = $false
try {
    $graceMs = 1000 * $DevBridgeResponseGraceSeconds
    if ($Part -eq 'runner') {
    # Exact limits, with the clock as a parameter.
    Assert ($DevBridgeResponseGraceSeconds -eq 10) 'The documented response grace is ten seconds.'
    foreach ($case in @(@(3001,$false),@(4200,$false),@(($graceMs-1),$false),@($graceMs,$false),@(($graceMs+1),$true))) {
        Assert ((Test-DevBridgeResponseGraceExpired 1000000 (1000000 + $case[0])) -eq $case[1]) "Wrong grace decision $($case[0]) ms after the deadline."
    }
    Assert (-not (Test-DevBridgeResponseGraceExpired 0 (Get-NowMs))) 'An unknown deadline must never expire.'
    Assert ((Get-DevBridgeClientExitLimit 5) -gt 5 + $DevBridgeResponseGraceSeconds) 'A parent would terminate the client during the response grace.'
    foreach ($file in @($client, $runner, (Join-Path $ClientDirectory 'Invoke-DevBridgeRoute.ps1'))) {
        $source = Get-Content -LiteralPath $file -Raw
        Assert ($source -match 'DevBridge\.IpcPolicy\.ps1' -and $source -notmatch 'deadline_ms\s*\+\s*\d' -and
            $source -notmatch 'cancelDeadline\s*=\s*\$now\.AddSeconds\(\d') "$file does not use the shared response grace."
    }
    'PASS: the running client and the lock recovery share one response grace with exact limits'
    }

    $hosts = @{ ps7 = $pwsh; ps51 = "$env:SystemRoot\System32\WindowsPowerShell\v1.0\powershell.exe" }
    foreach ($label in @($Part | Where-Object { $_ -ne 'runner' })) {
        $script:label = $label; $script:shell = $hosts[$label]

        # 0. A busy request file is neither a missing request nor a second execution.
        New-Exchange 'busy'
        $process = Start-Client 'inventory_use'
        Wait-Until { Exists 'request.json' } 'The client did not publish a request.'
        $holder = Invoke-WhenFree { [IO.File]::Open((Path 'request.json'), 'Open', 'Read', 'None') } 'request.json'
        try {
            $busyError = ''
            try { [void](Receive-Request $process 300) } catch { $busyError = $_.Exception.Message }
            Assert ($busyError -match '^TEST ERROR: request\.json stayed busy') "A lasting lock was not reported as a test error: $busyError"
            Assert ($script:executed.Count -eq 0 -and -not $process.HasExited) 'An unread request was counted as executed.'
        } finally { $holder.Dispose() }
        [void](Complete-Request $process)
        Assert ($script:executed.Count -eq 1) 'The request was not executed exactly once.'
        "PASS: [$label] a busy request file delays the mock, a lasting lock is a test error, and the request runs once"

        # 1. The client exits after the game took a mutation and before the response is visible.
        New-Exchange 'exited'
        $first = Start-Client 'inventory_use'
        $request = Receive-Request $first
        [IO.File]::Delete((Path 'request.json'))
        $first.Kill($true); $first.WaitForExit()
        $id = [string]$request.id
        Assert (-not (Exists 'response.json') -and (Exists "client-owner.$id.json")) 'The exited client left unexpected files.'
        Assert-Refused (Start-Client 'ping') 'client\.lock' 'A lock was reclaimed before the deadline.'
        # Move the deadline instead of waiting. 3.5 s is past the former 3 s limit.
        $owner = Read-Json "client-owner.$id.json"
        for ($try = 1; $true; $try++) {
            $owner.deadline_ms = (Get-NowMs) - 3500
            Write-Json "client-owner.$id.json" $owner
            $result = Wait-Client (Start-Client 'ping' 1)
            if ((Get-NowMs) -le $owner.deadline_ms + $graceMs) { break }
            Assert ($try -lt 3 -and (Exists 'client.lock')) 'The lock was reclaimed during the response grace, or this computer is too slow to tell.'
        }
        Assert ($result.code -ne 0 -and [IO.File]::ReadAllText((Path 'client.lock')) -ceq $id) 'The lock was reclaimed during the response grace.'
        $owner.deadline_ms = (Get-NowMs) - $graceMs - 1
        Write-Json "client-owner.$id.json" $owner
        Assert-Refused (Start-Client 'inventory_use') "unconfirmed\($id\)" 'A mutation followed an unconfirmed mutation.'
        Assert ((Read-Json "abandoned.$id.json").outcome -ceq 'unconfirmed' -and (Exists "unconfirmed.$id.json") -and
            -not (Exists 'client.lock') -and -not (Exists "client-owner.$id.json")) 'The recovery did not record the unconfirmed outcome.'
        "PASS: [$label] an abandoned lock is reclaimed only after the response grace, and mutations stay blocked"

        # 2. Inspection and release commands still work.
        foreach ($command in @('player_state', 'combat_cancel')) { [void](Complete-Request (Start-Client $command)) }
        Assert (Exists "unconfirmed.$id.json") 'A read-only command cleared the unconfirmed mutation.'
        # 3. The late response arrives while the next request is running.
        $next = Start-Client 'player_state'
        $nextRequest = Receive-Request $next
        Assert ($nextRequest.id -cne $id) 'A request ID was reused.'
        Publish-Response $request $false
        Wait-Until { -not (Exists "unconfirmed.$id.json") } 'The late response did not settle its own request.'
        Assert (-not $next.HasExited -and (Read-Json 'request.json').id -ceq $nextRequest.id) 'A late response completed or removed a different request.'
        Publish-Response $nextRequest
        $result = Wait-Client $next
        Assert ($result.code -eq 0 -and ($result.out | ConvertFrom-Json).id -ceq $nextRequest.id) 'The next request returned a foreign response.'
        $archive = Read-Json "abandoned.$id.json"
        Assert ($archive.outcome -ceq 'late_response_received' -and $archive.response.id -ceq $id) 'The late response was not archived.'
        $mutation = Complete-Request (Start-Client 'inventory_use')
        Assert ($mutation -cne $id) 'The earlier mutation was sent again.'
        Assert-ExecutedOnce
        "PASS: [$label] a late response settles only its own request, IDs are kept and nothing runs twice"

        # 4. The response becomes visible 4.2 s after the cancellation.
        New-Exchange 'delayed'
        $process = Start-Client 'inventory_use' 1
        $request = Receive-Request $process
        Wait-Until { Exists "cancel.$($request.id)" } 'The client did not send its cancellation.'
        Start-Sleep -Milliseconds 4200
        Publish-Response $request
        $result = Wait-Client $process
        Assert ($result.code -eq 0 -and ($result.out | ConvertFrom-Json).id -ceq $request.id) "A response delayed by 4.2 s was lost: $($result.err)"
        Assert (-not (Exists 'client.lock') -and -not (Exists "unconfirmed.$($request.id).json")) 'A delivered response left a lock or an unconfirmed record.'
        "PASS: [$label] a response delayed by 4.2 s is delivered"

        # 5. The response arrives after more than 10 s.
        $process = Start-Client 'inventory_use' 1
        $request = Receive-Request $process
        $id = [string]$request.id
        Wait-Until { Exists "cancel.$id" } 'The client did not send its cancellation.'
        $waited = [Diagnostics.Stopwatch]::StartNew()
        [IO.File]::Delete((Path 'request.json'))
        $result = Wait-Client $process
        Assert ($result.code -ne 0 -and $result.err -match 'unconfirmed' -and $waited.Elapsed.TotalSeconds -gt 9) "The client gave up too early: $($waited.Elapsed.TotalSeconds) s."
        Assert (-not (Exists 'client.lock') -and (Exists "unconfirmed.$id.json")) 'A missing response was not recorded as unconfirmed.'
        Assert-Refused (Start-Client 'inventory_use') "unconfirmed\($id\)" 'A mutation followed a timed-out mutation.'
        Publish-Response $request
        [void](Complete-Request (Start-Client 'inventory_use'))
        Assert ((Read-Json "abandoned.$id.json").outcome -ceq 'late_response_received' -and -not (Exists "unconfirmed.$id.json")) 'A response after 10 s did not settle the request.'
        Assert-ExecutedOnce
        "PASS: [$label] a response after more than 10 s settles the request before the next mutation"

        # 6. Documented recovery when no response ever arrives.
        New-Exchange 'acknowledge'
        $id = New-AbandonedLock @{ deadline_ms = 1; command = 'inventory_use'; changes_state = $true }
        [void](Complete-Request (Start-Client 'player_state'))
        Assert-Refused (Start-Client 'inventory_use' 60 @('-AcknowledgeUnconfirmed', ('0' * 32))) 'Nounconfirmedrequest' 'An unknown ID was acknowledged.'
        Assert (Exists "unconfirmed.$id.json") 'A wrong acknowledgement cleared the record.'
        [void](Complete-Request (Start-Client 'inventory_use' 60 @('-AcknowledgeUnconfirmed', $id)))
        Assert ((Read-Json "abandoned.$id.json").outcome -ceq 'acknowledged' -and -not (Exists "unconfirmed.$id.json")) 'The acknowledgement was not recorded.'
        Assert-ExecutedOnce
        "PASS: [$label] only an explicit acknowledgement of the exact ID reopens mutations"

        # 7. Records that decide nothing, or cannot be trusted.
        New-Exchange 'records'
        $id = New-AbandonedLock @{ deadline_ms = 1; command = 'ping'; changes_state = $false }
        [void](Complete-Request (Start-Client 'inventory_use'))
        Assert (-not (Exists "unconfirmed.$id.json")) 'A lost read-only response blocked mutations.'
        $id = New-AbandonedLock @{ deadline_ms = 1 }   # written by an older client
        Assert-Refused (Start-Client 'inventory_use') "unconfirmed\($id\)" 'An older record was treated as harmless.'
        [void](Complete-Request (Start-Client 'inventory_use' 60 @('-AcknowledgeUnconfirmed', $id)))
        $id = New-AbandonedLock @{ command = 'inventory_use'; changes_state = $true }
        Assert-Refused (Start-Client 'ping') 'client\.lock' 'A lock without a deadline was reclaimed.'
        Assert ([IO.File]::ReadAllText((Path 'client.lock')) -ceq $id) 'A lock without a deadline was removed.'
        Write-Json "client-owner.$id.json" @{ id = $id; pid = 2147483000; started_ticks = '1'; deadline_ms = 1; changes_state = $true }
        Write-Json 'request.json' @{ id = $id; command = 'inventory_use'; protocol_version = 1; expires_at_unix_ms = 1 }
        $result = Wait-Client (Start-Client 'inventory_use')
        Assert ($result.code -ne 0 -and (Read-Json 'request.json').id -ceq $id -and (Exists 'client.lock')) 'A pending request or its lock was replaced.'
        "PASS: [$label] incomplete records and pending requests are preserved"

        # 8. A readable but incomplete response is no outcome, in any path that could settle one.
        $good = @{ command = 'inventory_use'; ok = $true; protocol_version = 1 }
        $variants = [ordered]@{
            'ok is text' = @{ ok = 'true' }; 'ok is missing' = @{ ok = $null }; 'other command' = @{ command = 'ping' }
            'protocol is missing' = @{ protocol_version = $null }; 'protocol is text' = @{ protocol_version = '1' }; 'protocol 2' = @{ protocol_version = 2 }
        }
        New-Exchange 'envelope'
        foreach ($name in $variants.Keys) {
            $bad = $good.Clone()
            foreach ($key in $variants[$name].Keys) { if ($null -eq $variants[$name][$key]) { $bad.Remove($key) } else { $bad[$key] = $variants[$name][$key] } }
            $process = Start-Client 'inventory_use'
            $request = Receive-Request $process
            $id = [string]$request.id; $bad.id = $id
            Write-Json 'response.json' $bad
            [void](Invoke-WhenFree { [IO.File]::Delete((Path 'request.json')) } 'request.json')
            $result = Wait-Client $process
            Assert ($result.code -ne 0 -and $result.err -match 'incomplete' -and -not $result.out) "[$name] was accepted as an outcome."
            Assert ((Exists "unconfirmed.$id.json") -and (Read-Json "unconfirmed.$id.json").rejected_response.id -ceq $id) "[$name] did not leave an unconfirmed record."
            # The same text as a late response must not settle the request either.
            Write-Json 'response.json' $bad
            Assert-Refused (Start-Client 'inventory_use') "unconfirmed\($id\)" "[$name] settled the request as a late response."
            $late = $good.Clone(); $late.id = $id; Write-Json 'response.json' $late
            [void](Complete-Request (Start-Client 'inventory_use'))
            Assert (-not (Exists "unconfirmed.$id.json")) "[$name] a complete late response did not settle the request."
        }
        # An abandoned lock with an incomplete response stays unconfirmed, too.
        $id = New-AbandonedLock @{ deadline_ms = 1; command = 'inventory_use'; changes_state = $true }
        Write-Json 'response.json' @{ id = $id; command = 'inventory_use'; ok = 'true'; protocol_version = 1 }
        Assert-Refused (Start-Client 'inventory_use') "unconfirmed\($id\)" 'Lock recovery trusted an incomplete response.'
        [void](Complete-Request (Start-Client 'inventory_use' 60 @('-AcknowledgeUnconfirmed', $id)))
        # A refusal of an older plugin has no error_code and is still a known outcome.
        $process = Start-Client 'inventory_use'
        $request = Receive-Request $process
        Write-Json 'response.json' @{ id = $request.id; command = 'inventory_use'; ok = $false; status = 'rejected'; protocol_version = 1 }
        [void](Invoke-WhenFree { [IO.File]::Delete((Path 'request.json')) } 'request.json')
        $result = Wait-Client $process
        Assert ($result.code -eq 2 -and -not (Exists "unconfirmed.$($request.id).json")) 'A refusal without error_code was not accepted.'
        Assert-ExecutedOnce
        "PASS: [$label] incomplete responses settle nothing, complete refusals do"

        # 9. A failed export is reported at once and does not turn a known outcome into an unknown one.
        $process = Start-Client 'inventory_use' 60 @('-SaveJsonPath', (Join-Path $script:exchange 'missing/folder/out.json'))
        $request = Receive-Request $process
        Publish-Response $request
        $result = Wait-Client $process 20
        Assert ($result.code -eq 1 -and ($result.out | ConvertFrom-Json).id -ceq $request.id -and -not (Exists "unconfirmed.$($request.id).json")) "A failed export hid the response: $($result.code) $($result.err)"
        # 10. The next client waits for a moment while the plugin still removes the answered request.
        Write-Json 'request.json' @{ id = $request.id; command = 'inventory_use'; protocol_version = 1; expires_at_unix_ms = 1 }
        $process = Start-Client 'player_state'
        Wait-Until { @(Get-ChildItem -LiteralPath $script:exchange -Filter 'client-owner.*.json').Count } 'The next client did not start.'
        Start-Sleep -Milliseconds 700
        Assert (-not $process.HasExited -and (Read-Json 'request.json').id -ceq $request.id) 'The next client did not wait for the clean-up.'
        [IO.File]::Delete((Path 'request.json'))
        [void](Complete-Request $process)
        "PASS: [$label] export errors stay visible and a delayed clean-up only delays the next request"

        # 11. Recovery steps are possible only for exactly the known requests, and settle nothing.
        New-Exchange 'recovery'
        $id = New-AbandonedLock @{ deadline_ms = 1; command = 'inventory_use'; changes_state = $true }
        [void](Complete-Request (Start-Client 'player_state'))
        Assert-Refused (Start-Client 'save_load') "unconfirmed\($id\)" 'A save was loaded without a declared recovery.'
        Assert-Refused (Start-Client 'inventory_use' 60 @('-RecoverUnconfirmed', $id)) 'onlyallows' 'A recovery allowed an unrelated mutation.'
        Assert-Refused (Start-Client 'save_load' 60 @('-RecoverUnconfirmed', ('0' * 32))) 'anotherrequest' 'A recovery ignored an unknown request.'
        [void](Complete-Request (Start-Client 'save_load' 60 @('-RecoverUnconfirmed', $id)))
        Assert (Exists "unconfirmed.$id.json") 'A recovery step settled the request before the check.'
        $later = '1' * 32; Write-Json "unconfirmed.$later.json" @{ owner = @{ id = $later; command = 'menu_open' } }
        Assert-Refused (Start-Client 'save_load' 60 @('-RecoverUnconfirmed', $id)) "anotherrequest.*$later" 'A recovery ignored a later unconfirmed request.'
        [void](Complete-Request (Start-Client 'ping' 60 @('-AcknowledgeUnconfirmed', $id, '-BaselineRestored')))
        Assert ((Read-Json "abandoned.$id.json").outcome -ceq 'baseline_restored' -and (Exists "unconfirmed.$later.json")) 'The restore settled the wrong request.'
        Assert-ExecutedOnce
        "PASS: [$label] a recovery handles exactly the known requests and keeps them until the confirmation"
    }

    if ($Part -eq 'runner') {
    # 12. The sequence runner lets its client use the whole response grace.
    $script:label = 'runner'; New-Exchange 'late'
    $sequence = Join-Path $testRoot 'late.json'; $report = Join-Path $testRoot 'late-report.json'
    [IO.File]::WriteAllText($sequence, '{"sequence_version":1,"name":"late response","max_duration_seconds":60,"requires_mutations":false,"steps":[{"id":"read","command":"ping","timeout_seconds":1}]}', $utf8)
    $process = Start-Script $pwsh @('-NoProfile','-File',$runner,'-SequencePath',$sequence,'-ExchangeDirectory',$script:exchange,'-ResultPath',$report)
    $request = Receive-Request $process
    Wait-Until { Exists "cancel.$($request.id)" } 'The runner client did not send its cancellation.'
    Start-Sleep -Milliseconds 8500
    Publish-Response $request
    $result = Wait-Client $process
    $step = (Get-Content -LiteralPath $report -Raw | ConvertFrom-Json).steps[0]
    Assert ($step.status -ceq 'PASS' -and $step.response.id -ceq $request.id -and -not (Exists 'client.lock')) "The runner stopped its client during the response grace: $($step.status) $($step.reason)"
    'PASS: the sequence runner waits for the whole response grace of its client'
    }
    $passed = $true
} finally {
    foreach ($process in $started) { if (-not $process.HasExited) { try { $process.Kill($true) } catch {} }; $process.Dispose() }
    if (-not $passed) { Get-ChildItem -LiteralPath $testRoot -Recurse -File -ErrorAction SilentlyContinue | ForEach-Object { "left: $($_.FullName.Substring($testRoot.Length))" } }
    $resolved = [IO.Path]::GetFullPath($testRoot); $temp = [IO.Path]::GetFullPath([IO.Path]::GetTempPath())
    if ((Split-Path -Parent $resolved) -ne $temp.TrimEnd([IO.Path]::DirectorySeparatorChar)) { throw 'Refusing to remove a directory outside the temporary directory.' }
    if (Test-Path -LiteralPath $resolved) { Remove-Item -LiteralPath $resolved -Recurse -Force }
}
