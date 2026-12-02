[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$GameRoot,
    [ValidateRange(0,2147483647)][int]$ProcessId = 0,
    [ValidateSet('Gothic2.exe','GothicStarter.exe','GothicStarter_mod.exe')][string]$Executable = 'Gothic2.exe',
    [ValidateRange(1,30)][int]$IntervalSeconds = 2,
    [ValidateRange(0,86400)][int]$DurationSeconds = 60,
    [ValidateRange(1,300)][int]$StartTimeoutSeconds = 0,
    [string]$OutputPath,
    [switch]$Once
)

$ErrorActionPreference = 'Stop'
function Convert-CimCreationDate($Value) {
    if ($null -eq $Value) { return $null }
    if ($Value -is [DateTime]) { return $Value.ToUniversalTime() }
    return ([Management.ManagementDateTimeConverter]::ToDateTime([string]$Value)).ToUniversalTime()
}
try {
    $resolvedRoot = (Resolve-Path -LiteralPath $GameRoot -ErrorAction Stop).Path
    $expectedPath = [IO.Path]::GetFullPath((Join-Path (Join-Path $resolvedRoot 'System') $Executable))
    if (-not (Test-Path -LiteralPath $expectedPath -PathType Leaf)) { throw "Expected executable does not exist: $expectedPath" }
    $exchangePath = Join-Path $resolvedRoot 'ZenGinDevBridge'
    $configPath = Join-Path $resolvedRoot 'ZenGinDevBridge.config.json'
    if (Test-Path -LiteralPath $configPath -PathType Leaf) {
        $config = Get-Content -LiteralPath $configPath -Raw -Encoding UTF8 | ConvertFrom-Json
        if ($config.exchange_directory) {
            $exchangeName = [string]$config.exchange_directory
            if ([string]::IsNullOrWhiteSpace($exchangeName) -or $exchangeName -in @('.','..') -or $exchangeName -match '[/\\:]') {
                throw 'exchange_directory must be one local folder name.'
            }
            $exchangePath = Join-Path $resolvedRoot $exchangeName
        }
    }
    if ($Once -and $StartTimeoutSeconds -gt 0) { throw '-Once cannot be combined with -StartTimeoutSeconds.' }
    if ($Once) { $endTime = [DateTime]::UtcNow }
    elseif ($DurationSeconds -gt 0) { $endTime = [DateTime]::UtcNow.AddSeconds($DurationSeconds) }
    else { $endTime = [DateTime]::MaxValue }
    $startDeadline = [DateTime]::UtcNow.AddSeconds($StartTimeoutSeconds)
    $identity = $null
    $startedAt = [DateTime]::UtcNow
    $rows = [Collections.Generic.List[object]]::new()

    do {
        $matches = @(Get-CimInstance Win32_Process -Filter "Name='$Executable'" -ErrorAction SilentlyContinue |
            Where-Object { $_.ExecutablePath -and [IO.Path]::GetFullPath($_.ExecutablePath).Equals($expectedPath,[StringComparison]::OrdinalIgnoreCase) })
        if ($ProcessId -gt 0) { $matches = @($matches | Where-Object { $_.ProcessId -eq $ProcessId }) }
        if ($matches.Count -gt 1) { throw "More than one matching process is running; pass -ProcessId to select one: $expectedPath" }
        if ($matches.Count -eq 1) { $identity = $matches[0]; break }
        if ($Once -or [DateTime]::UtcNow -ge $startDeadline) { break }
        Start-Sleep -Seconds $IntervalSeconds
    } while ($true)

    if ($null -eq $identity) {
        $row = [pscustomobject]@{ timestamp_utc=[DateTime]::UtcNow.ToString('o'); state='not_running'; process_id=$null; executable_path=$expectedPath; started_utc=$null; cpu_seconds=$null; working_set_bytes=$null; private_bytes=$null; thread_count=$null; handle_count=$null; responding=$null; plugin_marker_age_seconds=$null; plugin_marker_pid=$null; plugin_marker_relation=$null; plugin_version=$null; plugin_world_ready=$null; plugin_config_valid=$null; note='No process with the selected executable path was observed before the start deadline; no restart was attempted.' }
        $rows.Add($row)
    } else {
        $identityStart = Convert-CimCreationDate $identity.CreationDate
        do {
            $timestamp = [DateTime]::UtcNow
            $current = Get-CimInstance Win32_Process -Filter "ProcessId=$($identity.ProcessId)" -ErrorAction SilentlyContinue
            if ($null -eq $current) {
                $rows.Add([pscustomobject]@{ timestamp_utc=$timestamp.ToString('o'); state='exit_observed'; process_id=[int]$identity.ProcessId; executable_path=$expectedPath; started_utc=if($identityStart){$identityStart.ToString('o')}else{$null}; cpu_seconds=$null; working_set_bytes=$null; private_bytes=$null; thread_count=$null; handle_count=$null; responding=$null; plugin_marker_age_seconds=$null; plugin_marker_pid=$null; plugin_marker_relation=$null; plugin_version=$null; plugin_world_ready=$null; plugin_config_valid=$null; note='The selected PID disappeared. This observation does not determine whether the process exited normally or crashed.' })
                break
            }
            $currentPath = if ($current.ExecutablePath) { [IO.Path]::GetFullPath($current.ExecutablePath) } else { '' }
            $currentStart = Convert-CimCreationDate $current.CreationDate
            if (-not $currentPath.Equals($expectedPath,[StringComparison]::OrdinalIgnoreCase) -or
                ($identityStart -and $currentStart -and $identityStart -ne $currentStart)) {
                $rows.Add([pscustomobject]@{ timestamp_utc=$timestamp.ToString('o'); state='identity_changed'; process_id=[int]$identity.ProcessId; executable_path=$currentPath; started_utc=if($currentStart){$currentStart.ToString('o')}else{$null}; cpu_seconds=$null; working_set_bytes=$null; private_bytes=$null; thread_count=$null; handle_count=$null; responding=$null; plugin_marker_age_seconds=$null; plugin_marker_pid=$null; plugin_marker_relation=$null; plugin_version=$null; plugin_world_ready=$null; plugin_config_valid=$null; note='The PID now identifies a different process instance or executable; monitoring stopped without acting on it.' })
                break
            }
            $process = Get-Process -Id $identity.ProcessId -ErrorAction SilentlyContinue
            $responding = $null
            $cpu = $null; $working = $null; $private = $null; $threads = $null; $handles = $null
            if ($process) {
                try { $cpu = $process.CPU; $working = $process.WorkingSet64; $private = $process.PrivateMemorySize64; $threads = $process.Threads.Count; $handles = $process.HandleCount; if ($process.MainWindowHandle -ne 0) { $responding = [bool]$process.Responding } } catch {}
            }
            $markerPath = Join-Path $exchangePath 'plugin-heartbeat.json'
            $markerAge = $null; $markerPid = $null; $markerVersion = $null; $markerWorldReady = $null; $markerConfigValid = $null
            if (Test-Path -LiteralPath $markerPath -PathType Leaf) {
                $markerAge = [Math]::Round(($timestamp - (Get-Item -LiteralPath $markerPath).LastWriteTimeUtc).TotalSeconds,3)
                try { $marker = Get-Content -LiteralPath $markerPath -Raw -Encoding UTF8 | ConvertFrom-Json; $markerPid=[int]$marker.pid; $markerVersion=[string]$marker.plugin_version; $markerWorldReady=[bool]$marker.world_ready; $markerConfigValid=[bool]$marker.config_valid } catch {}
            }
            $markerRelation = if ($null -eq $markerPid) { 'missing_or_unreadable' } elseif ($markerPid -eq [int]$identity.ProcessId) { 'same_pid' } else { 'different_pid' }
            $state = if ($null -eq $process) { 'process_metrics_unavailable' } elseif ($responding -eq $false) { 'window_not_responding' } else { 'running' }
            $rows.Add([pscustomobject]@{ timestamp_utc=$timestamp.ToString('o'); state=$state; process_id=[int]$identity.ProcessId; executable_path=$expectedPath; started_utc=if($identityStart){$identityStart.ToString('o')}else{$null}; cpu_seconds=$cpu; working_set_bytes=$working; private_bytes=$private; thread_count=$threads; handle_count=$handles; responding=$responding; plugin_marker_age_seconds=$markerAge; plugin_marker_pid=$markerPid; plugin_marker_relation=$markerRelation; plugin_version=$markerVersion; plugin_world_ready=$markerWorldReady; plugin_config_valid=$markerConfigValid; note=if($responding -eq $false){'A Windows window responsiveness check failed; this alone does not establish that the full game process is hung.'}else{'Observation only. The plugin file is a startup marker, not a periodic heartbeat. No process termination or restart is performed.'} })
            if ($Once -or $timestamp -ge $endTime) { break }
            Start-Sleep -Seconds $IntervalSeconds
        } while ($true)
    }

    if ($OutputPath) {
        $outputFull = [IO.Path]::GetFullPath($OutputPath); $parent = Split-Path -Parent $outputFull
        if ($parent -and -not(Test-Path -LiteralPath $parent)) { [void][IO.Directory]::CreateDirectory($parent) }
        $json = ConvertTo-Json -InputObject $rows.ToArray() -Depth 10
        [IO.File]::WriteAllText($outputFull,$json,[Text.UTF8Encoding]::new($false))
    }
    $rows | Select-Object timestamp_utc,state,process_id,executable_path,started_utc,cpu_seconds,working_set_bytes,private_bytes,thread_count,handle_count,responding,plugin_marker_age_seconds,plugin_marker_pid,plugin_marker_relation,plugin_version,plugin_world_ready,plugin_config_valid,note | ConvertTo-Json -Compress -Depth 8
} catch {
    [Console]::Error.WriteLine($_.Exception.Message)
    exit 1
}
