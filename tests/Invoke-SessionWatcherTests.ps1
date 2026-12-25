[CmdletBinding()]
param(
    [string]$Watcher = (Join-Path $PSScriptRoot '..\client\powershell\Watch-DevBridgeSession.ps1')
)

$ErrorActionPreference = 'Stop'
& (Join-Path $PSScriptRoot '..\scripts\Assert-DevBridgeDiskSpace.ps1') `
    -Path @($PSScriptRoot, [IO.Path]::GetTempPath()) -Operation 'test'
$Watcher = [IO.Path]::GetFullPath($Watcher)
$PowerShellPath = (Get-Command pwsh -ErrorAction Stop).Source
$tempRoot = Join-Path ([IO.Path]::GetTempPath()) ("ZenGinDevBridge-session-watch-test-" + [Guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory((Join-Path $tempRoot 'System'))
[IO.File]::WriteAllBytes((Join-Path $tempRoot 'System\Gothic2.exe'),[byte[]](0x4D,0x5A))
$fakeGameProcess = $null

function Stop-OwnedFakeGameProcess([Diagnostics.Process]$Process,[string]$ExpectedPath) {
    if ($Process.HasExited) { return }
    [void]$Process.CloseMainWindow()
    if ($Process.WaitForExit(1000)) { return }
    $owned = Get-CimInstance Win32_Process -Filter "ProcessId=$($Process.Id)" -ErrorAction SilentlyContinue
    if ($owned -and $owned.ExecutablePath -and [IO.Path]::GetFullPath($owned.ExecutablePath).Equals([IO.Path]::GetFullPath($ExpectedPath),[StringComparison]::OrdinalIgnoreCase)) {
        Stop-Process -Id $Process.Id -Force
        if (-not $Process.WaitForExit(5000)) { throw 'The verified isolated process fixture did not exit after it was stopped.' }
    } else { throw 'The isolated fixture process changed identity; refusing to stop it.' }
}

try {
    $outputPath = Join-Path $tempRoot 'watch.json'
    $start = [Diagnostics.ProcessStartInfo]::new($PowerShellPath)
    $start.UseShellExecute = $false; $start.RedirectStandardOutput = $true; $start.RedirectStandardError = $true
    foreach ($argument in @('-NoProfile','-File',$Watcher,'-GameRoot',$tempRoot,'-Once','-OutputPath',$outputPath)) { [void]$start.ArgumentList.Add($argument) }
    $process = [Diagnostics.Process]::new(); $process.StartInfo = $start
    try {
        [void]$process.Start(); $stdout = $process.StandardOutput.ReadToEndAsync(); $stderr = $process.StandardError.ReadToEndAsync()
        if (-not $process.WaitForExit(15000)) { $process.Kill($true); throw 'One-shot watcher test exceeded 15 seconds.' }
        if ($process.ExitCode -ne 0) { throw "One-shot watcher failed: $($stderr.GetAwaiter().GetResult())" }
        $rows = Get-Content -LiteralPath $outputPath -Raw -Encoding UTF8 | ConvertFrom-Json
        if (@($rows).Count -ne 1 -or $rows[0].state -ne 'not_running') { throw 'Watcher did not report the absent Gothic process as not_running.' }
        if (-not $rows[0].executable_path.Equals((Join-Path $tempRoot 'System\Gothic2.exe'),[StringComparison]::OrdinalIgnoreCase)) { throw 'Watcher reported an unexpected executable path.' }
    } finally { $process.Dispose() }

    $source = Get-Content -LiteralPath $Watcher -Raw -Encoding UTF8
    if ($source -match '(?i)Stop-Process|Start-Process|\.Kill\(') { throw 'Watcher source contains a process control operation.' }
    'PASS: watcher reports an absent process without starting or stopping anything'
    'PASS: watcher targets the canonical executable under the selected game root'

    # The game can write to the log while the watcher reads it. Every line counts once.
    $watcherAst = [Management.Automation.Language.Parser]::ParseInput($source,[ref]$null,[ref]$null)
    $reader = $watcherAst.Find({ param($node) $node -is [Management.Automation.Language.FunctionDefinitionAst] -and $node.Name -eq 'Get-ExternalLogFindings' },$true)
    . ([scriptblock]::Create($reader.Extent.Text))
    $growingLog = Join-Path $tempRoot 'growing.log'
    $write = { param($text) [IO.File]::AppendAllText($growingLog,$text,[Text.UTF8Encoding]::new($false)) }
    $offsets = @{}
    & $write "Startup complete`r`nERROR: first`r`n"
    $before = (Microsoft.PowerShell.Management\Get-Item -LiteralPath $growingLog).Length
    & $write "ERROR: written during the read`r`n"
    # The size that a file system query returns can be older than the content that a read returns.
    function Get-Item { param($LiteralPath) [pscustomobject]@{ Length=$before } }
    $found = @(Get-ExternalLogFindings @($growingLog) $offsets 65536)
    Remove-Item Function:\Get-Item
    $found += @(Get-ExternalLogFindings @($growingLog) $offsets 65536)
    if (($found.text -join '|') -ne 'ERROR: first|ERROR: written during the read') { throw "A line written during the read was lost or repeated: $($found.text -join '|')" }
    & $write 'ERR'
    $found = @(Get-ExternalLogFindings @($growingLog) $offsets 65536)
    & $write "OR: written in two parts`r`nERROR: no line end"
    $found += @(Get-ExternalLogFindings @($growingLog) $offsets 65536)
    if (($found.text -join '|') -ne 'ERROR: written in two parts') { throw "A line written in two parts was split: $($found.text -join '|')" }
    $found = @(Get-ExternalLogFindings @($growingLog) $offsets 65536 -Final)
    if (($found.text -join '|') -ne 'ERROR: no line end') { throw 'The last call lost a line without a line end.' }
    [IO.File]::WriteAllText($growingLog,"ERROR: new file`r`n",[Text.UTF8Encoding]::new($false))
    if (@(Get-ExternalLogFindings @($growingLog) $offsets 65536).text -ne 'ERROR: new file') { throw 'A replaced log was not read from its start.' }
    'PASS: lines written during a read are reported once, also when they arrive in parts'

    $fakeGamePath = Join-Path $tempRoot 'System\Gothic2.exe'
    $pingExePath = Join-Path $env:windir 'System32\PING.EXE'
    if (-not (Test-Path -LiteralPath $pingExePath -PathType Leaf)) { throw 'Windows ping executable was not found for the isolated process fixture.' }
    Copy-Item -LiteralPath $pingExePath -Destination $fakeGamePath -Force
    $exchangePath = Join-Path $tempRoot 'ZenGinDevBridge'
    [void][IO.Directory]::CreateDirectory($exchangePath)
    $requestId = 'watcher-timeout-fixture'
    $expired = ([DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds()) - 1000
    $request = [ordered]@{ command='save_load'; id=$requestId; protocol_version=1; slot=10; expires_at_unix_ms=$expired }
    [IO.File]::WriteAllText((Join-Path $exchangePath 'request.json'),($request | ConvertTo-Json -Compress),[Text.UTF8Encoding]::new($false))
    [IO.File]::WriteAllText((Join-Path $exchangePath 'response.json'),'{"command":"ping","id":"previous-response","ok":true,"world_ready":true}',[Text.UTF8Encoding]::new($false))
    $requestHash = (Get-FileHash (Join-Path $exchangePath 'request.json') -Algorithm SHA256).Hash
    $logPath = Join-Path $tempRoot 'System\zSpyLog.log'
    $logText = 'Loading world transition in progress' + [Environment]::NewLine + 'ERROR: access violation sample' + [Environment]::NewLine
    [IO.File]::WriteAllText($logPath,$logText,[Text.UTF8Encoding]::new($false))

    $gameStart = [Diagnostics.ProcessStartInfo]::new($fakeGamePath)
    $gameStart.WorkingDirectory = Join-Path $tempRoot 'System'
    $gameStart.UseShellExecute = $false; $gameStart.CreateNoWindow = $true
    foreach ($argument in @('127.0.0.1','-n','90')) { [void]$gameStart.ArgumentList.Add($argument) }
    $fakeGameProcess = [Diagnostics.Process]::new(); $fakeGameProcess.StartInfo = $gameStart
    [void]$fakeGameProcess.Start()
    $fixtureIdentity = Get-CimInstance Win32_Process -Filter "ProcessId=$($fakeGameProcess.Id)" -ErrorAction Stop
    if (-not $fixtureIdentity.ExecutablePath.Equals($fakeGamePath,[StringComparison]::OrdinalIgnoreCase)) { throw 'The isolated fixture process path did not match its game root.' }

    $timeoutOutputPath = Join-Path $tempRoot 'timeout-watch.json'
    $watchArgs = @('-NoProfile','-File',$Watcher,'-GameRoot',$tempRoot,'-ProcessId',[string]$fakeGameProcess.Id,'-Once','-LogPath',$logPath,'-OutputPath',$timeoutOutputPath)
    $watch = [Diagnostics.ProcessStartInfo]::new($PowerShellPath)
    $watch.UseShellExecute = $false; $watch.RedirectStandardOutput = $true; $watch.RedirectStandardError = $true
    foreach ($argument in $watchArgs) { [void]$watch.ArgumentList.Add($argument) }
    $process = [Diagnostics.Process]::new(); $process.StartInfo = $watch
    try {
        [void]$process.Start(); $stdout = $process.StandardOutput.ReadToEndAsync(); $stderr = $process.StandardError.ReadToEndAsync()
        if (-not $process.WaitForExit(15000)) { $process.Kill($true); throw 'Watcher timeout-fixture test exceeded 15 seconds.' }
        if ($process.ExitCode -ne 0) { throw "Watcher timeout-fixture failed: $($stderr.GetAwaiter().GetResult())" }
        $rows = Get-Content -LiteralPath $timeoutOutputPath -Raw -Encoding UTF8 | ConvertFrom-Json
        $row = @($rows)[0]
        if ($row.api_request_state -ne 'timeout_observed' -or $row.api_command -ne 'save_load' -or -not $row.api_deadline_passed) {
            throw 'Watcher did not report the expired API request and command.'
        }
        if ($row.api_response_relation -ne 'different_request' -or $row.game_activity_state -ne 'loading_or_transition_possible') {
            throw 'Watcher did not distinguish an expired load request from an observed loading state.'
        }
        if ($row.api_note -notmatch 'not a confirmed game hang') { throw 'Watcher timeout note overstated the process state.' }
        if (@($row.external_log_findings | Where-Object { $_.category -eq 'possible_error' }).Count -lt 1 -or
            @($row.external_log_findings | Where-Object { $_.category -eq 'loading_or_transition_hint' }).Count -lt 1) {
            throw 'Watcher did not report both the external error and loading log hints.'
        }
        if ((Get-FileHash (Join-Path $exchangePath 'request.json') -Algorithm SHA256).Hash -ne $requestHash) {
            throw 'Watcher modified the pending request while observing it.'
        }
        if ($fakeGameProcess.HasExited) { throw 'Watcher stopped the observed process.' }
    } finally { $process.Dispose() }

    $liveLogPath = Join-Path $tempRoot 'System\zSpyLiveAppend.log'
    [IO.File]::WriteAllText($liveLogPath,'Startup complete' + [Environment]::NewLine,[Text.UTF8Encoding]::new($false))
    $liveOutputPath = Join-Path $tempRoot 'live-log-watch.json'
    $liveWatchArgs = @('-NoProfile','-File',$Watcher,'-GameRoot',$tempRoot,'-ProcessId',[string]$fakeGameProcess.Id,
        '-DurationSeconds','4','-IntervalSeconds','1','-LogPath',$liveLogPath,'-OutputPath',$liveOutputPath)
    $liveWatchStart = [Diagnostics.ProcessStartInfo]::new($PowerShellPath)
    $liveWatchStart.UseShellExecute = $false; $liveWatchStart.RedirectStandardOutput = $true; $liveWatchStart.RedirectStandardError = $true
    foreach ($argument in $liveWatchArgs) { [void]$liveWatchStart.ArgumentList.Add($argument) }
    $liveWatchProcess = [Diagnostics.Process]::new(); $liveWatchProcess.StartInfo = $liveWatchStart
    try {
        [void]$liveWatchProcess.Start(); $liveWatchStdout = $liveWatchProcess.StandardOutput.ReadToEndAsync(); $liveWatchStderr = $liveWatchProcess.StandardError.ReadToEndAsync()
        Start-Sleep -Milliseconds 1400
        [IO.File]::AppendAllText($liveLogPath,'ERROR: appended during active watcher' + [Environment]::NewLine,[Text.UTF8Encoding]::new($false))
        if (-not $liveWatchProcess.WaitForExit(15000)) { $liveWatchProcess.Kill($true); throw 'Live-log watcher fixture exceeded 15 seconds.' }
        $null = $liveWatchStdout.GetAwaiter().GetResult()
        $liveWatchErrorText = $liveWatchStderr.GetAwaiter().GetResult()
        if ($liveWatchProcess.ExitCode -ne 0) { throw "Live-log watcher fixture failed: $liveWatchErrorText" }
        $liveRows = @(Get-Content -LiteralPath $liveOutputPath -Raw -Encoding UTF8 | ConvertFrom-Json)
        $liveFindings = @($liveRows | ForEach-Object { $_.external_log_findings } | Where-Object { $_.category -eq 'possible_error' -and $_.text -like '*appended during active watcher*' })
        if ($liveRows.Count -lt 2 -or $liveFindings.Count -ne 1) {
            throw "Watcher did not capture exactly one newly appended error line across multiple polls (rows=$($liveRows.Count), findings=$($liveFindings.Count))."
        }
        if (@($liveRows | ForEach-Object { $_.external_log_findings } | Where-Object { $_.text -eq 'Startup complete' }).Count -ne 0) {
            throw 'Watcher incorrectly classified a neutral historical line as a finding.'
        }
    } finally { $liveWatchProcess.Dispose() }

    $loadRequestId = 'watcher-load-state-fixture'
    $loadRequest = [ordered]@{ command='save_status'; id=$loadRequestId; protocol_version=1; expires_at_unix_ms=([DateTimeOffset]::UtcNow.AddSeconds(30).ToUnixTimeMilliseconds()) }
    $loadResponse = [ordered]@{
        ok=$true; id=$loadRequestId; command='save_status'; protocol_version=1; plugin_version='0.4.0'
        last_operation=@{type='save_load';operation_id='watcher-load-operation';status='loading';result_confirmed=$false}
        loading_or_saving=$true; world_transition=$false; world_ready=$true
    }
    [IO.File]::WriteAllText((Join-Path $exchangePath 'request.json'),($loadRequest | ConvertTo-Json -Compress -Depth 6),[Text.UTF8Encoding]::new($false))
    [IO.File]::WriteAllText((Join-Path $exchangePath 'response.json'),($loadResponse | ConvertTo-Json -Compress -Depth 8),[Text.UTF8Encoding]::new($false))
    $loadStateOutputPath = Join-Path $tempRoot 'load-state-watch.json'
    $loadStateArgs = @('-NoProfile','-File',$Watcher,'-GameRoot',$tempRoot,'-ProcessId',[string]$fakeGameProcess.Id,'-Once','-OutputPath',$loadStateOutputPath)
    $loadStateStart = [Diagnostics.ProcessStartInfo]::new($PowerShellPath)
    $loadStateStart.UseShellExecute = $false; $loadStateStart.RedirectStandardOutput = $true; $loadStateStart.RedirectStandardError = $true
    foreach ($argument in $loadStateArgs) { [void]$loadStateStart.ArgumentList.Add($argument) }
    $loadStateProcess = [Diagnostics.Process]::new(); $loadStateProcess.StartInfo = $loadStateStart
    try {
        [void]$loadStateProcess.Start(); $loadStateStderr = $loadStateProcess.StandardError.ReadToEndAsync()
        if (-not $loadStateProcess.WaitForExit(10000)) { $loadStateProcess.Kill($true); throw 'Watcher load-state fixture exceeded 10 seconds.' }
        if ($loadStateProcess.ExitCode -ne 0) { throw "Watcher load-state fixture failed: $($loadStateStderr.GetAwaiter().GetResult())" }
        $loadStateRow = @(Get-Content -LiteralPath $loadStateOutputPath -Raw -Encoding UTF8 | ConvertFrom-Json)[0]
        if ($loadStateRow.api_request_state -ne 'response_observed' -or $loadStateRow.api_command -ne 'save_status' -or
            $loadStateRow.game_activity_state -ne 'loading_or_transition_observed' -or
            $loadStateRow.api_response_relation -ne 'matching_request') {
            throw 'Watcher did not distinguish an observed loading operation from an API timeout.'
        }
        if ($loadStateRow.api_note -match 'confirmed game hang|confirmed crash') { throw 'Watcher mislabeled an observed load state as a confirmed game failure.' }
        if ($fakeGameProcess.HasExited) { throw 'Watcher stopped the process during observed loading.' }
    } finally { $loadStateProcess.Dispose() }

    Remove-Item -LiteralPath (Join-Path $exchangePath 'request.json') -Force
    Remove-Item -LiteralPath (Join-Path $exchangePath 'response.json') -Force -ErrorAction SilentlyContinue
    $probeOutputPath = Join-Path $tempRoot 'probe-watch.json'
    $probeArgs = @('-NoProfile','-File',$Watcher,'-GameRoot',$tempRoot,'-ProcessId',[string]$fakeGameProcess.Id,'-Once','-ProbeApi','-ProbeTimeoutSeconds','3','-OutputPath',$probeOutputPath)
    $probeStart = [Diagnostics.ProcessStartInfo]::new($PowerShellPath)
    $probeStart.UseShellExecute = $false; $probeStart.RedirectStandardOutput = $true; $probeStart.RedirectStandardError = $true
    foreach ($argument in $probeArgs) { [void]$probeStart.ArgumentList.Add($argument) }
    $probeProcess = [Diagnostics.Process]::new(); $probeProcess.StartInfo = $probeStart
    try {
        [void]$probeProcess.Start(); $probeStdout = $probeProcess.StandardOutput.ReadToEndAsync(); $probeStderr = $probeProcess.StandardError.ReadToEndAsync()
        $probeRequestPath = Join-Path $exchangePath 'request.json'
        $probeDeadline = [DateTime]::UtcNow.AddSeconds(10)
        while (-not (Test-Path -LiteralPath $probeRequestPath -PathType Leaf) -and [DateTime]::UtcNow -lt $probeDeadline) { Start-Sleep -Milliseconds 50 }
        if (-not (Test-Path -LiteralPath $probeRequestPath -PathType Leaf)) { throw 'Watcher did not publish its opt-in ping request.' }
        $probeRequest = $null
        while (-not $probeRequest -and [DateTime]::UtcNow -lt $probeDeadline) {
            try { $probeRequest = Get-Content -LiteralPath $probeRequestPath -Raw -Encoding UTF8 | ConvertFrom-Json }
            catch [System.IO.IOException] { Start-Sleep -Milliseconds 50 }
        }
        if (-not $probeRequest) { throw 'Watcher request could not be read before the deadline.' }
        if ($probeRequest.command -ne 'ping' -or $probeRequest.protocol_version -ne 1 -or [string]::IsNullOrWhiteSpace([string]$probeRequest.id)) { throw 'Watcher probe did not publish a protocol v1 ping request.' }
        $probeResponse = [ordered]@{ ok=$true; id=[string]$probeRequest.id; command='ping'; protocol_version=1; plugin_version='0.4.0'; world_ready=$true }
        [IO.File]::WriteAllText((Join-Path $exchangePath 'response.json'),($probeResponse | ConvertTo-Json -Compress),[Text.UTF8Encoding]::new($false))
        Remove-Item -LiteralPath $probeRequestPath -Force -ErrorAction SilentlyContinue
        if (-not $probeProcess.WaitForExit(10000)) { $probeProcess.Kill($true); throw 'Watcher API probe fixture exceeded 10 seconds.' }
        if ($probeProcess.ExitCode -ne 0) { throw "Watcher API probe fixture failed: $($probeStderr.GetAwaiter().GetResult())" }
        $probeRows = Get-Content -LiteralPath $probeOutputPath -Raw -Encoding UTF8 | ConvertFrom-Json
        $probeRow = @($probeRows)[0]
        if ($probeRow.api_probe_state -ne 'response_observed' -or $probeRow.api_probe_response_relation -ne 'matching_request' -or
            $probeRow.api_probe_request_id -ne $probeRequest.id -or $probeRow.api_probe_ok -ne $true -or
            $probeRow.api_probe_plugin_version -ne '0.4.0' -or $probeRow.api_probe_world_ready -ne $true) {
            throw 'Watcher did not correlate and report the matching ping response.'
        }
        if ((Test-Path -LiteralPath $probeRequestPath) -or (Test-Path -LiteralPath (Join-Path $exchangePath 'client.lock'))) {
            throw 'Watcher left its completed probe request or client lock behind.'
        }
    } finally { $probeProcess.Dispose() }

    $busyRequestPath = Join-Path $exchangePath 'request.json'
    $busyRequest = [ordered]@{ command='save_load'; id='watcher-busy-request'; protocol_version=1; slot=10; expires_at_unix_ms=([DateTimeOffset]::UtcNow.AddSeconds(30).ToUnixTimeMilliseconds()) }
    [IO.File]::WriteAllText($busyRequestPath,($busyRequest | ConvertTo-Json -Compress),[Text.UTF8Encoding]::new($false))
    $busyRequestHash = (Get-FileHash $busyRequestPath -Algorithm SHA256).Hash
    $busyResponseHash = (Get-FileHash (Join-Path $exchangePath 'response.json') -Algorithm SHA256).Hash
    $busyOutputPath = Join-Path $tempRoot 'busy-watch.json'
    $busyArgs = @('-NoProfile','-File',$Watcher,'-GameRoot',$tempRoot,'-ProcessId',[string]$fakeGameProcess.Id,'-Once','-ProbeApi','-OutputPath',$busyOutputPath)
    $busyStart = [Diagnostics.ProcessStartInfo]::new($PowerShellPath)
    $busyStart.UseShellExecute = $false; $busyStart.RedirectStandardOutput = $true; $busyStart.RedirectStandardError = $true
    foreach ($argument in $busyArgs) { [void]$busyStart.ArgumentList.Add($argument) }
    $busyProcess = [Diagnostics.Process]::new(); $busyProcess.StartInfo = $busyStart
    try {
        [void]$busyProcess.Start(); $busyStderr = $busyProcess.StandardError.ReadToEndAsync()
        if (-not $busyProcess.WaitForExit(10000)) { $busyProcess.Kill($true); throw 'Watcher busy-request fixture exceeded 10 seconds.' }
        if ($busyProcess.ExitCode -ne 0) { throw "Watcher busy-request fixture failed: $($busyStderr.GetAwaiter().GetResult())" }
        $busyRow = @(Get-Content -LiteralPath $busyOutputPath -Raw -Encoding UTF8 | ConvertFrom-Json)[0]
        if ($busyRow.api_probe_state -ne 'busy' -or $busyRow.api_probe_request_id -or
            (Get-FileHash $busyRequestPath -Algorithm SHA256).Hash -ne $busyRequestHash -or
            (Get-FileHash (Join-Path $exchangePath 'response.json') -Algorithm SHA256).Hash -ne $busyResponseHash) {
            throw 'Watcher did not preserve existing exchange files when the API was busy.'
        }
    } finally { $busyProcess.Dispose() }
    Remove-Item -LiteralPath $busyRequestPath -Force

    $lockPath = Join-Path $exchangePath 'client.lock'
    [IO.File]::WriteAllText($lockPath,'another-client',[Text.Encoding]::ASCII)
    $lockHash = (Get-FileHash $lockPath -Algorithm SHA256).Hash
    $lockOutputPath = Join-Path $tempRoot 'locked-watch.json'
    $lockArgs = @('-NoProfile','-File',$Watcher,'-GameRoot',$tempRoot,'-ProcessId',[string]$fakeGameProcess.Id,'-Once','-ProbeApi','-OutputPath',$lockOutputPath)
    $lockStart = [Diagnostics.ProcessStartInfo]::new($PowerShellPath)
    $lockStart.UseShellExecute = $false; $lockStart.RedirectStandardOutput = $true; $lockStart.RedirectStandardError = $true
    foreach ($argument in $lockArgs) { [void]$lockStart.ArgumentList.Add($argument) }
    $lockProcess = [Diagnostics.Process]::new(); $lockProcess.StartInfo = $lockStart
    try {
        [void]$lockProcess.Start(); $lockStderr = $lockProcess.StandardError.ReadToEndAsync()
        if (-not $lockProcess.WaitForExit(10000)) { $lockProcess.Kill($true); throw 'Watcher client-lock fixture exceeded 10 seconds.' }
        if ($lockProcess.ExitCode -ne 0) { throw "Watcher client-lock fixture failed: $($lockStderr.GetAwaiter().GetResult())" }
        $lockRow = @(Get-Content -LiteralPath $lockOutputPath -Raw -Encoding UTF8 | ConvertFrom-Json)[0]
        if ($lockRow.api_probe_state -ne 'busy' -or
            (Get-FileHash $lockPath -Algorithm SHA256).Hash -ne $lockHash -or
            (Get-FileHash (Join-Path $exchangePath 'response.json') -Algorithm SHA256).Hash -ne $busyResponseHash) {
            throw 'Watcher did not preserve the existing client lock and response.'
        }
    } finally { $lockProcess.Dispose() }
    Remove-Item -LiteralPath $lockPath -Force
    Remove-Item -LiteralPath (Join-Path $exchangePath 'response.json') -Force -ErrorAction SilentlyContinue

    $timeoutOutputPath = Join-Path $tempRoot 'probe-timeout-watch.json'
    $timeoutArgs = @('-NoProfile','-File',$Watcher,'-GameRoot',$tempRoot,'-ProcessId',[string]$fakeGameProcess.Id,'-Once','-ProbeApi','-ProbeTimeoutSeconds','1','-OutputPath',$timeoutOutputPath)
    $timeoutStart = [Diagnostics.ProcessStartInfo]::new($PowerShellPath)
    $timeoutStart.UseShellExecute = $false; $timeoutStart.RedirectStandardOutput = $true; $timeoutStart.RedirectStandardError = $true
    foreach ($argument in $timeoutArgs) { [void]$timeoutStart.ArgumentList.Add($argument) }
    $timeoutProcess = [Diagnostics.Process]::new(); $timeoutProcess.StartInfo = $timeoutStart
    try {
        [void]$timeoutProcess.Start(); $timeoutStderr = $timeoutProcess.StandardError.ReadToEndAsync()
        if (-not $timeoutProcess.WaitForExit(10000)) { $timeoutProcess.Kill($true); throw 'Watcher probe-timeout fixture exceeded 10 seconds.' }
        if ($timeoutProcess.ExitCode -ne 0) { throw "Watcher probe-timeout fixture failed: $($timeoutStderr.GetAwaiter().GetResult())" }
        $timeoutRow = @(Get-Content -LiteralPath $timeoutOutputPath -Raw -Encoding UTF8 | ConvertFrom-Json)[0]
        $timeoutRequestPath = Join-Path $exchangePath 'request.json'
        $timeoutCancelPath = Join-Path $exchangePath ("cancel." + [string]$timeoutRow.api_probe_request_id)
        if ($timeoutRow.api_probe_state -ne 'timeout_observed' -or $timeoutRow.api_probe_response_relation -ne 'missing' -or
            -not (Test-Path -LiteralPath $timeoutRequestPath -PathType Leaf) -or
            -not (Test-Path -LiteralPath $timeoutCancelPath -PathType Leaf) -or
            (Test-Path -LiteralPath (Join-Path $exchangePath 'client.lock'))) {
            throw 'Watcher did not preserve its timed-out request and cancellation marker while releasing its lock.'
        }
        $timeoutRequest = Get-Content -LiteralPath $timeoutRequestPath -Raw -Encoding UTF8 | ConvertFrom-Json
        if ([string]$timeoutRequest.id -ne [string]$timeoutRow.api_probe_request_id) { throw 'Watcher timeout fixture left a request it did not own.' }
        Remove-Item -LiteralPath $timeoutRequestPath -Force
        Remove-Item -LiteralPath $timeoutCancelPath -Force
    } finally { $timeoutProcess.Dispose() }

    $unrelatedCancelPath = Join-Path $exchangePath 'cancel.unrelated-preserved-fixture'
    [IO.File]::WriteAllText($unrelatedCancelPath,'preserve-this',[Text.UTF8Encoding]::new($false))
    $exitProbeOutputPath = Join-Path $tempRoot 'probe-exit-watch.json'
    $monitoredGameId = $fakeGameProcess.Id
    $exitProbeArgs = @('-NoProfile','-File',$Watcher,'-GameRoot',$tempRoot,'-ProcessId',[string]$monitoredGameId,
        '-DurationSeconds','30','-IntervalSeconds','1','-ProbeApi','-ProbeIntervalSeconds','1','-ProbeTimeoutSeconds','1','-OutputPath',$exitProbeOutputPath)
    $exitProbeStart = [Diagnostics.ProcessStartInfo]::new($PowerShellPath)
    $exitProbeStart.UseShellExecute = $false; $exitProbeStart.RedirectStandardOutput = $true; $exitProbeStart.RedirectStandardError = $true
    foreach ($argument in $exitProbeArgs) { [void]$exitProbeStart.ArgumentList.Add($argument) }
    $exitProbeProcess = [Diagnostics.Process]::new(); $exitProbeProcess.StartInfo = $exitProbeStart
    try {
        [void]$exitProbeProcess.Start()
        $exitProbeStdout = $exitProbeProcess.StandardOutput.ReadToEndAsync(); $exitProbeStderr = $exitProbeProcess.StandardError.ReadToEndAsync()
        $exitRequestPath = Join-Path $exchangePath 'request.json'
        $exitRequest = $null
        $exitCancelPath = $null
        $exitProbeDeadline = [DateTime]::UtcNow.AddSeconds(12)
        do {
            if (Test-Path -LiteralPath $exitRequestPath -PathType Leaf) {
                try {
                    $candidateRequest = Get-Content -LiteralPath $exitRequestPath -Raw -Encoding UTF8 | ConvertFrom-Json
                    if ($candidateRequest.command -eq 'ping') {
                        $candidateCancelPath = Join-Path $exchangePath ("cancel." + [string]$candidateRequest.id)
                        if (Test-Path -LiteralPath $candidateCancelPath -PathType Leaf) {
                            $exitRequest = $candidateRequest; $exitCancelPath = $candidateCancelPath; break
                        }
                    }
                } catch {}
            }
            Start-Sleep -Milliseconds 50
        } while ([DateTime]::UtcNow -lt $exitProbeDeadline)
        if (-not $exitRequest -or [string]::IsNullOrWhiteSpace([string]$exitRequest.id)) { throw 'Watcher did not produce its own timed-out ping before process-exit cleanup.' }
        # Exercise recovery when a timeout probe's cancellation marker is missing.
        # Ownership is established by the in-memory request ID, and cleanup also verifies
        # the selected process exit, request type/version, expiry, process path, and lock.
        Remove-Item -LiteralPath $exitCancelPath -Force
        Stop-OwnedFakeGameProcess $fakeGameProcess $fakeGamePath
        $fakeGameProcess.Dispose(); $fakeGameProcess = $null
        if (-not $exitProbeProcess.WaitForExit(15000)) { throw 'Watcher did not observe the selected process exit in time.' }
        if ($exitProbeProcess.ExitCode -ne 0) { throw "Watcher process-exit cleanup fixture failed: $($exitProbeStderr.GetAwaiter().GetResult())" }
        $exitProbeRows = @(Get-Content -LiteralPath $exitProbeOutputPath -Raw -Encoding UTF8 | ConvertFrom-Json)
        $exitRow = @($exitProbeRows | Where-Object { $_.state -eq 'exit_observed' -and $_.process_id -eq $monitoredGameId } | Select-Object -Last 1)
        if ($exitRow.Count -ne 1 -or $exitRow[0].api_probe_cleanup_state -ne 'removed_owned_expired_probe' -or
            $exitRow[0].api_probe_cleanup_request_id -ne [string]$exitRequest.id -or
            (Test-Path -LiteralPath $exitRequestPath) -or (Test-Path -LiteralPath $exitCancelPath) -or
            (Test-Path -LiteralPath (Join-Path $exchangePath 'client.lock')) -or
            -not (Test-Path -LiteralPath $unrelatedCancelPath -PathType Leaf)) {
            throw 'Watcher did not remove only its expired probe after process exit while preserving unrelated exchange markers.'
        }
    } finally {
        if (-not $exitProbeProcess.HasExited) {
            $ownedWatcher = Get-CimInstance Win32_Process -Filter "ProcessId=$($exitProbeProcess.Id)" -ErrorAction SilentlyContinue
            if ($ownedWatcher -and $ownedWatcher.ExecutablePath -and
                [IO.Path]::GetFullPath($ownedWatcher.ExecutablePath).Equals([IO.Path]::GetFullPath($PowerShellPath),[StringComparison]::OrdinalIgnoreCase) -and
                $ownedWatcher.CommandLine.Contains($Watcher,[StringComparison]::OrdinalIgnoreCase)) {
                $exitProbeProcess.Kill($true)
            } else { throw 'Watcher fixture identity changed; refusing to stop it.' }
        }
        $exitProbeProcess.Dispose()
    }
    'PASS: watcher detects an expired API request without calling it a confirmed game hang'
    'PASS: watcher reports external loading and error log lines without modifying the exchange request'
    'PASS: watcher detects a newly appended external log error once across repeated polls'
    'PASS: watcher recognizes an observed save_load status separately from an API timeout'
    'PASS: opt-in ping probe correlates its response by ID and reports plugin version and world readiness'
    'PASS: opt-in ping probe preserves an existing request, client lock, and response'
    'PASS: opt-in ping probe preserves its timed-out request and cancellation marker while releasing the lock'
    'PASS: watcher removes only its expired ping after the selected game process exits, even when its cancellation marker is absent'
} finally {
    if ($fakeGameProcess) {
        try {
            Stop-OwnedFakeGameProcess $fakeGameProcess (Join-Path $tempRoot 'System\Gothic2.exe')
        } finally { $fakeGameProcess.Dispose() }
    }
    $resolvedTemp = [IO.Path]::GetFullPath($tempRoot)
    $systemTemp = [IO.Path]::GetFullPath([IO.Path]::GetTempPath())
    if ($resolvedTemp.StartsWith($systemTemp,[StringComparison]::OrdinalIgnoreCase) -and
        (Split-Path -Parent $resolvedTemp) -eq $systemTemp.TrimEnd([IO.Path]::DirectorySeparatorChar)) {
        Remove-Item -LiteralPath $resolvedTemp -Recurse -Force
    } else { throw 'Refusing to remove watcher test data outside the system temp directory.' }
}
