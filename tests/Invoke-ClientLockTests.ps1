[CmdletBinding()]
param(
    [string]$ClientScript = (Join-Path $PSScriptRoot '..\client\powershell\Query-DevBridge.ps1')
)

$ErrorActionPreference = 'Stop'
& (Join-Path $PSScriptRoot '..\scripts\Assert-DevBridgeDiskSpace.ps1') `
    -Path @($PSScriptRoot, [IO.Path]::GetTempPath()) -Operation 'test'
$ClientScript = [IO.Path]::GetFullPath($ClientScript)
if (-not (Test-Path -LiteralPath $ClientScript -PathType Leaf)) {
    throw "Client script not found: $ClientScript"
}
$powerShell = (Get-Command pwsh -ErrorAction Stop).Source
$testRoot = Join-Path ([IO.Path]::GetTempPath()) ("ZenGinDevBridge-lock-test-" + [Guid]::NewGuid().ToString('N'))
$exchangePath = Join-Path $testRoot 'exchange'
[void][IO.Directory]::CreateDirectory($exchangePath)

function Start-Client([string]$ExchangeDirectory, [int]$TimeoutSeconds, [string]$CancelFile = '') {
    $start = [Diagnostics.ProcessStartInfo]::new($powerShell)
    $start.UseShellExecute = $false
    $start.RedirectStandardOutput = $true
    $start.RedirectStandardError = $true
    foreach ($argument in @('-NoProfile', '-File', $ClientScript, '-ExchangeDirectory', $ExchangeDirectory, '-Command', 'ping', '-TimeoutSeconds', "$TimeoutSeconds")) {
        [void]$start.ArgumentList.Add($argument)
    }
    if ($CancelFile) { [void]$start.ArgumentList.Add('-CancelFile'); [void]$start.ArgumentList.Add($CancelFile) }
    $process = [Diagnostics.Process]::new()
    $process.StartInfo = $start
    [void]$process.Start()
    $process | Add-Member -NotePropertyName StdoutTask -NotePropertyValue $process.StandardOutput.ReadToEndAsync()
    $process | Add-Member -NotePropertyName StderrTask -NotePropertyValue $process.StandardError.ReadToEndAsync()
    return $process
}
function Read-TestRequest([string]$Path) {
    $until = [DateTime]::UtcNow.AddSeconds(3)
    do {
        try { return (Get-Content -LiteralPath $Path -Raw -Encoding UTF8 | ConvertFrom-Json -ErrorAction Stop) }
        catch { Start-Sleep -Milliseconds 25 }
    } while ([DateTime]::UtcNow -lt $until)
    throw 'The test request could not be read.'
}

try {
    $lockPath = Join-Path $exchangePath 'client.lock'
    $requestPath = Join-Path $exchangePath 'request.json'
    $responsePath = Join-Path $exchangePath 'response.json'

    $owner = Start-Client $exchangePath 30
    $lockDeadline = [DateTime]::UtcNow.AddSeconds(10)
    while (-not (Test-Path -LiteralPath $lockPath) -and [DateTime]::UtcNow -lt $lockDeadline) {
        if ($owner.HasExited) { throw "First client exited before acquiring the lock: $($owner.StderrTask.Result)" }
        Start-Sleep -Milliseconds 25
    }
    if (-not (Test-Path -LiteralPath $lockPath)) { throw 'First client did not create client.lock.' }

    $ownerId = $null
    $readLockDeadline = [DateTime]::UtcNow.AddSeconds(10)
    while ([DateTime]::UtcNow -lt $readLockDeadline) {
        try {
            $ownerId = [IO.File]::ReadAllText($lockPath, [Text.Encoding]::ASCII)
            if ($ownerId) { break }
        } catch [IO.IOException] {
        } catch [UnauthorizedAccessException] {
        }
        Start-Sleep -Milliseconds 25
    }
    if (-not $ownerId) { throw 'First client did not finish writing its lock owner ID.' }
    $requestDeadline = [DateTime]::UtcNow.AddSeconds(10)
    while (-not (Test-Path -LiteralPath $requestPath) -and [DateTime]::UtcNow -lt $requestDeadline) {
        if ($owner.HasExited) { throw "First client exited before publishing its request: $($owner.StderrTask.Result)" }
        Start-Sleep -Milliseconds 25
    }
    if (-not (Test-Path -LiteralPath $requestPath)) { throw 'First client did not publish request.json.' }
    $ownerRequest = Read-TestRequest $requestPath
    if ($ownerRequest.id -ne $ownerId) { throw 'client.lock does not identify the first client request.' }

    $competitor = Start-Client $exchangePath 5
    if (-not $competitor.WaitForExit(10000)) {
        $competitor.Kill($true)
        throw 'Second client did not fail promptly while the first client held the lock.'
    }
    $competitorStdout = $competitor.StdoutTask.Result
    $competitorStderr = $competitor.StderrTask.Result
    if ($competitor.ExitCode -eq 0) {
        throw 'Second client unexpectedly completed while the first client held the lock.'
    }
    if (-not (Test-Path -LiteralPath $lockPath)) {
        throw 'Second client removed client.lock even though it did not acquire the lock.'
    }
    if ([IO.File]::ReadAllText($lockPath, [Text.Encoding]::ASCII) -ne $ownerId) {
        throw 'Second client changed the lock owner ID.'
    }
    $currentRequest = Read-TestRequest $requestPath
    if ($currentRequest.id -ne $ownerId) { throw 'Second client replaced the first client request.' }

    $response = @{
        id = $ownerId; command = 'ping'; ok = $true
        protocol_version = 1; plugin_version = 'mock'
        plugin = 'ZenGinDevBridge'; world_ready = $false
    }
    [IO.File]::WriteAllText($responsePath, ($response | ConvertTo-Json -Compress), [Text.UTF8Encoding]::new($false))
    if (-not $owner.WaitForExit(10000)) {
        $owner.Kill($true)
        throw 'First client did not accept its matching response.'
    }
    if ($owner.ExitCode -ne 0) { throw "First client failed: $($owner.StderrTask.Result)" }
    if (Test-Path -LiteralPath $lockPath) { throw 'Lock owner did not clean up its own lock file.' }

    'PASS: a competing client cannot remove or replace the active client lock/request'
    'PASS: the lock owner completes normally and removes its lock'

    Remove-Item -LiteralPath $requestPath
    Remove-Item -LiteralPath $responsePath
    $owner = Start-Client $exchangePath 10
    $deadline = [DateTime]::UtcNow.AddSeconds(10)
    while (-not (Test-Path -LiteralPath $requestPath) -and [DateTime]::UtcNow -lt $deadline) {
        if ($owner.HasExited) { throw 'Interrupted client exited before publishing.' }
        Start-Sleep -Milliseconds 25
    }
    if (-not (Test-Path -LiteralPath $requestPath)) { throw 'Interrupted client did not publish.' }
    $interrupted = Read-TestRequest $requestPath
    $owner.Kill($true)
    $owner.WaitForExit()
    if (-not (Test-Path -LiteralPath $lockPath)) { throw 'Interrupted lock disappeared before recovery.' }
    # An unprocessed request must remain untouched, even after its client exits.
    $competitor = Start-Client $exchangePath 5
    if (-not $competitor.WaitForExit(10000) -or $competitor.ExitCode -eq 0 -or
        -not (Test-Path -LiteralPath $requestPath)) { throw 'An outstanding request was not preserved.' }
    if (-not (Test-Path -LiteralPath $lockPath)) { throw 'Competing client removed the interrupted lock.' }
    Remove-Item -LiteralPath $requestPath
    [IO.File]::WriteAllText($responsePath, (@{id=$interrupted.id;command='ping';ok=$true;protocol_version=1} |
        ConvertTo-Json -Compress), [Text.UTF8Encoding]::new($false))
    $competitor.Dispose()
    $competitor = Start-Client $exchangePath 5
    $deadline = [DateTime]::UtcNow.AddSeconds(10)
    while (-not (Test-Path -LiteralPath $requestPath) -and [DateTime]::UtcNow -lt $deadline) {
        if ($competitor.HasExited) { throw "Recovery failed: $($competitor.StderrTask.Result)" }
        Start-Sleep -Milliseconds 25
    }
    if (-not (Test-Path -LiteralPath $requestPath)) { throw 'Recovered client did not publish.' }
    $next = Read-TestRequest $requestPath
    if ($next.id -eq $interrupted.id -or -not (Test-Path -LiteralPath (Join-Path $exchangePath "abandoned.$($interrupted.id).json"))) {
        throw "Recovery did not preserve the interrupted outcome. Old=$($interrupted.id) new=$($next.id) files=$((Get-ChildItem -LiteralPath $exchangePath -Name) -join ',')"
    }
    [IO.File]::WriteAllText($responsePath, (@{id=$next.id;command='ping';ok=$true;protocol_version=1} |
        ConvertTo-Json -Compress), [Text.UTF8Encoding]::new($false))
    if (-not $competitor.WaitForExit(10000) -or $competitor.ExitCode -ne 0) { throw 'Recovered client did not complete.' }
    'PASS: interrupted clients preserve pending requests and recover only after the outcome is recorded'

    Remove-Item -LiteralPath $requestPath
    Remove-Item -LiteralPath $responsePath
    $cancelFile = Join-Path $testRoot 'cancel.flag'
    $owner.Dispose()
    $owner = Start-Client $exchangePath 15 $cancelFile
    $deadline = [DateTime]::UtcNow.AddSeconds(10)
    while (!(Test-Path -LiteralPath $requestPath) -and [DateTime]::UtcNow -lt $deadline) {
        if ($owner.HasExited) { throw 'Cancellation fixture client exited early.' }
        Start-Sleep -Milliseconds 25
    }
    if (!(Test-Path -LiteralPath $requestPath)) { throw 'Cancellation fixture did not publish.' }
    $consumed = Read-TestRequest $requestPath
    Remove-Item -LiteralPath $requestPath  # Simulate the engine consuming the request.
    [IO.File]::WriteAllText($cancelFile, '')
    $marker = Join-Path $exchangePath "cancel.$($consumed.id)"
    $deadline = [DateTime]::UtcNow.AddSeconds(2)
    while (!(Test-Path -LiteralPath $marker) -and [DateTime]::UtcNow -lt $deadline) {
        Start-Sleep -Milliseconds 25
    }
    if (!(Test-Path -LiteralPath $marker)) { throw 'Cancellation was not sent after request consumption.' }
    Remove-Item -LiteralPath $marker
    [IO.File]::WriteAllText($responsePath, (@{id=$consumed.id;command='ping';ok=$false;error_code='cancelled';protocol_version=1} |
        ConvertTo-Json -Compress), [Text.UTF8Encoding]::new($false))
    if (!$owner.WaitForExit(10000) -or $owner.ExitCode -ne 2 -or (Test-Path -LiteralPath $lockPath)) {
        throw 'Cancelled client did not release its lock or reported success.'
    }
    'PASS: cancellation reaches an already consumed request and releases the client lock'
} finally {
    foreach ($process in @($owner, $competitor)) {
        if ($null -ne $process) {
            if (-not $process.HasExited) { $process.Kill($true) }
            $process.Dispose()
        }
    }
    $resolvedRoot = [IO.Path]::GetFullPath($testRoot)
    $tempRoot = [IO.Path]::GetFullPath([IO.Path]::GetTempPath())
    if ($resolvedRoot.StartsWith($tempRoot, [StringComparison]::OrdinalIgnoreCase) -and
        (Split-Path -Parent $resolvedRoot) -eq $tempRoot.TrimEnd([IO.Path]::DirectorySeparatorChar)) {
        Remove-Item -LiteralPath $resolvedRoot -Recurse -Force
    } else {
        throw 'Refusing to remove a test directory outside the system temporary directory.'
    }
}
